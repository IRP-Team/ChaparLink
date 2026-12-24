"""ChaparLink 2 for Python 3 (Raspberry Pi / Jetson / Linux).

No dependencies on Linux. Other systems need: pip install pyserial
"""
import binascii
import collections
import os
import select
import struct
import threading
import time
import traceback

try:
    import termios
except ImportError:  # Windows
    termios = None

__version__ = "2.0.0"
__all__ = ["Chapar", "ChaparError"]

DATA, RELIABLE, ACK = 0, 1, 2
VALUE, BEAT, ASK, REPLY, BIG = 1, 2, 3, 4, 5
BOOL, INT, FLOAT, STRING, BYTES, INT_LIST, FLOAT_LIST = range(1, 8)
MAX_PAYLOAD = 512
DEFAULT_PORTS = ("/dev/serial0", "/dev/ttyTHS1", "/dev/ttyUSB0", "/dev/ttyACM0")

_clock = getattr(time, "monotonic", time.time)  # monotonic: Python 3.3+


class ChaparError(OSError):
    """The serial port could not be opened."""


# ---------- serial port ----------
class _PosixPort(object):
    def __init__(self, path, speed):
        code = getattr(termios, "B%d" % speed, None)
        if code is None:
            raise ValueError("unsupported speed: %s" % speed)
        self.fd = os.open(path, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
        try:
            attr = termios.tcgetattr(self.fd)
            attr[0] = attr[1] = attr[3] = 0  # raw input, output and line mode
            attr[2] = termios.CS8 | termios.CREAD | termios.CLOCAL
            attr[4] = attr[5] = code
            attr[6][termios.VMIN] = 0
            attr[6][termios.VTIME] = 0
            termios.tcsetattr(self.fd, termios.TCSANOW, attr)
            termios.tcflush(self.fd, termios.TCIOFLUSH)
        except Exception as error:
            os.close(self.fd)
            raise OSError(str(error))

    def wait(self, timeout):
        select.select([self.fd], [], [], timeout)

    def read(self):
        if not select.select([self.fd], [], [], 0)[0]:
            return b""
        try:
            data = os.read(self.fd, 4096)
        except BlockingIOError:
            return b""
        if not data:
            raise OSError("device disconnected")
        return data

    def write(self, data):
        end = _clock() + 0.5
        while data:
            left = end - _clock()
            if left <= 0 or not select.select([], [self.fd], [], left)[1]:
                return False
            try:
                data = data[os.write(self.fd, data):]
            except BlockingIOError:
                pass
        return True

    def close(self):
        os.close(self.fd)


class _PySerialPort(object):
    def __init__(self, path, speed):
        try:
            import serial
        except ImportError:
            raise ImportError("on this system run: pip install pyserial")
        self.ser = serial.Serial(path, speed, timeout=0, write_timeout=0.5)

    def wait(self, timeout):
        end = _clock() + timeout
        while not self.ser.in_waiting and _clock() < end:
            time.sleep(0.002)

    def read(self):
        return self.ser.read(4096)

    def write(self, data):
        return self.ser.write(data) == len(data)

    def close(self):
        self.ser.close()


_Port = _PosixPort if termios else _PySerialPort


# ---------- framing ----------
def crc16(data):
    return binascii.crc_hqx(data, 0xFFFF)


def cobs_encode(data):
    out = bytearray()
    parts = bytes(data).split(b"\0")
    for part in parts:
        while len(part) >= 254:
            out.append(255)
            out += part[:254]
            part = part[254:]
        out.append(len(part) + 1)
        out += part
    return bytes(out)


def cobs_decode(data):
    out, i, size = bytearray(), 0, len(data)
    while i < size:
        code = data[i]
        if code == 0 or i + code > size:
            return b""
        out += data[i + 1:i + code]
        i += code
        if code != 0xFF and i < size:
            out.append(0)
    return bytes(out)


def _frame(kind, session, seq, mtype, payload=b""):
    if len(payload) > MAX_PAYLOAD:
        raise ValueError("payload too long, use send_large_data()")
    raw = bytes(bytearray([kind, session, seq, mtype])) + payload
    raw += struct.pack("<H", crc16(raw))
    return b"\0" + cobs_encode(raw) + b"\0"


# ---------- values ----------
def _pack(value):
    if isinstance(value, bool):
        return BOOL, b"\1" if value else b"\0"
    if isinstance(value, str):
        return STRING, value.encode("utf-8")
    if isinstance(value, (bytes, bytearray, memoryview)):
        return BYTES, bytes(value)
    try:
        if isinstance(value, int) or hasattr(value, "__index__") and not hasattr(value, "__len__"):
            return INT, struct.pack("<q", value.__index__())
        if isinstance(value, float) or hasattr(value, "__float__") and not hasattr(value, "__len__"):
            return FLOAT, struct.pack("<d", float(value))
        if isinstance(value, (list, tuple)):
            if all(isinstance(x, int) for x in value):
                return INT_LIST, struct.pack("<%dq" % len(value), *value)
            return FLOAT_LIST, struct.pack("<%dd" % len(value), *value)
    except struct.error as error:
        raise ValueError("cannot send this number: %s" % error)
    raise TypeError("cannot send %s" % type(value).__name__)


def _unpack(kind, data):
    if kind == BOOL:
        return data != b"\0"
    if kind == INT:
        return struct.unpack("<q", data)[0]
    if kind == FLOAT:
        return struct.unpack("<d", data)[0]
    if kind == STRING:
        return data.decode("utf-8", "replace")
    if kind == BYTES:
        return bytes(data)
    code = {INT_LIST: "q", FLOAT_LIST: "d"}[kind]
    return list(struct.unpack("<%d%s" % (len(data) // 8, code), data))


def _key(name):
    key = name.encode("utf-8")
    if not 1 <= len(key) <= 32:
        raise ValueError("name must be 1..32 bytes")
    return key


def _named(name, value):
    kind, data = _pack(value)
    key = _key(name)
    return bytes(bytearray([len(key)])) + key + bytes(bytearray([kind])) + data


class Chapar(object):
    """One UART link.

    Send:     send_value, send_value_confirmed, send_large_data
    Receive:  on_value_received, on_any_value_received, on_large_data_received, get_last_value
    Remote:   request_from_peer, on_peer_request
    Run:      listen_forever, or start_listening / wait_until_stopped / stop_listening
    """

    def __init__(self, port=None, speed=115200):
        errors = []
        self._io = None
        for path in ([port] if port else DEFAULT_PORTS):
            try:
                self._io = _Port(path, speed)
                self.port = path
                break
            except OSError as error:
                errors.append("%s: %s" % (path, error))
        if self._io is None:
            raise ChaparError(
                "no serial port could be opened\n  " + "\n  ".join(errors) +
                "\nRaspberry Pi: run 'sudo raspi-config' > Interface > Serial Port "
                "(login shell: No, hardware: Yes), reboot.\n"
                "Permission denied: sudo usermod -aG dialout $USER, then log in again.")
        self.speed = speed
        self.max_large_size = 10 * 1024 * 1024
        self.crc_errors = 0
        self._rx = bytearray()
        self._heard = None
        self._session = bytearray(os.urandom(1))[0]
        self._seq = self._request_id = 0
        self._last_reliable = None
        self._ack = self._reply_id = self._reply = None
        self._events = collections.deque(maxlen=1000)
        self._on_value, self._on_large, self._on_request = {}, {}, {}
        self._latest = {}
        self._any = self._log = self._on_connect = self._on_disconnect = None
        self._timers = []
        self._beat = self._retry_at = 0.0
        self._alive = False
        self._large = None
        self._read_lock = threading.RLock()
        self._write_lock = threading.Lock()
        self._confirm_lock = threading.RLock()  # one confirmed message at a time
        self._poll_lock = threading.Lock()      # handlers never run twice at once
        self._stop = threading.Event()
        self._thread = None
        self._closed = False

    # ---------- send ----------
    def send_value(self, name, value):
        """Send once, do not wait. True if it was written to the port."""
        payload = _named(name, value)
        self._trace(True, name, value)
        return self._write(_frame(DATA, 0, 0, VALUE, payload))

    def send_value_confirmed(self, name, value, timeout=None, retries=3):
        """Send and wait until the other side confirms. True on success."""
        payload = _named(name, value)
        self._trace(True, name, value)
        return self._deliver(VALUE, payload, timeout, retries)

    def send_large_data(self, name, data):
        """Send bytes of any size in confirmed pieces."""
        key = _key(name)
        data = bytes(data)
        head = bytes(bytearray([len(key)])) + key
        room = MAX_PAYLOAD - len(key) - 9
        with self._confirm_lock:
            for offset in range(0, max(len(data), 1), room):
                payload = head + struct.pack("<II", offset, len(data)) + data[offset:offset + room]
                if not self._deliver(BIG, payload):
                    return False
        return True

    # ---------- receive ----------
    def on_value_received(self, name, function=None):
        return self._register(self._on_value, name, function)

    def on_large_data_received(self, name, function=None):
        return self._register(self._on_large, name, function)

    def on_any_value_received(self, function):
        self._any = function
        return function

    def get_last_value(self, name, default=None):
        return self._latest.get(name, default)

    # ---------- remote functions ----------
    def on_peer_request(self, name, function=None):
        return self._register(self._on_request, name, function)

    def request_from_peer(self, name, argument=True, timeout=1.0):
        """Ask the other side. Returns its reply, or None."""
        with self._confirm_lock:
            self._request_id = (self._request_id + 1) & 0xFF
            payload = bytes(bytearray([self._request_id])) + _named(name, argument)
            self._reply_id, self._reply = self._request_id, None
            try:
                if self._deliver(ASK, payload):
                    self._wait_for(lambda: self._reply_id is None, timeout)
                return self._reply
            finally:
                self._reply_id = None

    # ---------- run ----------
    def process_messages(self, wait=0.0):
        """Read the port and run handlers once. Call often (or use start_listening())."""
        self._pump(wait)
        if not self._poll_lock.acquire(False):
            return  # called from a handler, or another thread is doing it
        try:
            now = _clock()
            if now - self._beat >= 0.5:
                self._beat = now
                self._write(_frame(DATA, 0, 0, BEAT))
            alive = self.is_peer_connected()
            if alive != self._alive:
                self._alive = alive
                self._call(self._on_connect if alive else self._on_disconnect)
            while self._events:
                self._run_event(*self._events.popleft())
            for timer in list(self._timers):
                if _clock() >= timer[1]:
                    timer[1] = _clock() + timer[0]
                    self._call(timer[2])
        finally:
            self._poll_lock.release()

    def listen_forever(self):
        """Block here and handle everything. Ctrl+C to quit."""
        try:
            while not self._closed:
                self.process_messages(0.01)
        except KeyboardInterrupt:
            pass

    def start_listening(self):
        """Handle everything in a background thread."""
        self._stop.clear()
        if not (self._thread and self._thread.is_alive()):
            self._thread = threading.Thread(target=self._background)
            self._thread.daemon = True
            self._thread.start()
        return self

    def wait_until_stopped(self):
        """Keep the program alive after start_listening(), until stop_listening() or Ctrl+C."""
        try:
            while self._thread and self._thread.is_alive():
                self._thread.join(0.2)
        except KeyboardInterrupt:
            pass

    def stop_listening(self):
        self._stop.set()
        if self._thread and self._thread is not threading.current_thread():
            self._thread.join()
            self._thread = None

    # ---------- events ----------
    def repeat_every(self, seconds, function):
        self._timers.append([seconds, _clock() + seconds, function])

    def on_peer_connected(self, function):
        self._on_connect = function
        return function

    def on_peer_disconnected(self, function):
        self._on_disconnect = function
        return function

    def on_message_log(self, function):
        """function(outgoing, name, value) for every message."""
        self._log = function
        return function

    def is_peer_connected(self):
        return self._heard is not None and _clock() - self._heard < 2

    def close(self):
        self._closed = True
        self.stop_listening()
        with self._read_lock, self._write_lock:
            self._drop()

    def __enter__(self):
        return self

    def __exit__(self, *error):
        self.close()

    # ---------- 1.x names (still work) ----------
    def send_safe(self, name, value):
        return self.send_value_confirmed(name, value)

    def send_big(self, name, data):
        return self.send_large_data(name, data)

    def on(self, name, function=None):
        return self.on_value_received(name, function)

    def on_big(self, name, function=None):
        return self.on_large_data_received(name, function)

    def on_any(self, function):
        return self.on_any_value_received(function)

    def get(self, name, default=None):
        return self.get_last_value(name, default)

    def ask(self, name, argument=True, timeout=1.0):
        return self.request_from_peer(name, argument, timeout)

    def answer(self, name, function=None):
        return self.on_peer_request(name, function)

    def on_traffic(self, function):
        return self.on_message_log(function)

    def update(self):
        self.process_messages()

    def run(self):
        self.listen_forever()

    def start_background(self):
        self.start_listening()

    def stop_background(self):
        self.stop_listening()

    def send(self, *args):
        return self.send_value(*args)

    def every(self, *args):
        return self.repeat_every(*args)

    def on_connect(self, *args):
        return self.on_peer_connected(*args)

    def on_disconnect(self, *args):
        return self.on_peer_disconnected(*args)

    def is_connected(self, *args):
        return self.is_peer_connected(*args)

    # ---------- internal ----------
    @staticmethod
    def _register(table, name, function):
        def add(f):
            table[name] = f
            return f
        return add(function) if function else add

    @staticmethod
    def _call(function, *args):
        if function:
            try:
                return function(*args)
            except Exception:  # a failing handler must not break the link
                traceback.print_exc()

    def _trace(self, outgoing, name, value):
        self._call(self._log, outgoing, name, value)

    def _background(self):
        while not self._stop.is_set():
            try:
                self.process_messages(0.01)
            except Exception:
                traceback.print_exc()
                self._stop.wait(0.1)

    def _drop(self):
        if self._io is not None:
            try:
                self._io.close()
            except OSError:
                pass
            self._io = None

    def _write(self, data):
        with self._write_lock:
            if self._io is None:
                return False
            try:
                return self._io.write(data)
            except (OSError, ValueError):
                return False  # the reader notices the unplug and reopens

    def _pump(self, wait):
        io = self._io
        if wait and io is not None:
            try:
                io.wait(wait)  # sleeps until bytes arrive: no busy loop
            except (OSError, ValueError):
                pass
        elif wait:
            time.sleep(wait)
        with self._read_lock:
            if self._closed:
                return
            if self._io is None:
                if _clock() < self._retry_at:
                    return
                self._retry_at = _clock() + 1
                try:
                    self._io = _Port(self.port, self.speed)
                except OSError:
                    return
                del self._rx[:]
            try:
                data = self._io.read()
            except (OSError, ValueError):
                with self._write_lock:
                    self._drop()
                return
            if not data:
                return
            self._rx += data
            if 0 in bytearray(data):
                frames = self._rx.split(b"\0")
                self._rx = frames.pop()
                for frame in frames:
                    if frame:
                        self._handle(frame)
            if len(self._rx) > MAX_PAYLOAD + 16:
                del self._rx[:]

    def _wait_for(self, done, timeout):
        end = _clock() + timeout
        while not done():
            left = end - _clock()
            if left <= 0:
                return False
            self._pump(min(left, 0.005))
        return True

    def _deliver(self, mtype, payload, timeout=None, retries=3):
        if timeout is None:
            timeout = 0.1 + (len(payload) + 16) * 20.0 / self.speed
        with self._confirm_lock:
            self._seq = (self._seq + 1) & 0xFF
            frame = _frame(RELIABLE, self._session, self._seq, mtype, payload)
            self._ack = (self._session, self._seq)
            try:
                for _ in range(retries + 1):
                    self._write(frame)
                    if self._wait_for(lambda: self._ack is None, timeout):
                        return True
                return False
            finally:
                self._ack = None

    def _handle(self, frame):
        raw = cobs_decode(frame)
        if len(raw) < 6 or crc16(raw[:-2]) != struct.unpack("<H", raw[-2:])[0]:
            self.crc_errors += 1
            return
        self._heard = _clock()
        kind, session, seq, mtype = bytearray(raw[:4])
        if kind == ACK:
            if self._ack == (session, seq):
                self._ack = None
            return
        if kind == RELIABLE:
            self._write(_frame(ACK, session, seq, mtype))
            if self._last_reliable == (session, seq):
                return
            self._last_reliable = (session, seq)
        try:
            self._decode(mtype, raw[4:-2])
        except (IndexError, KeyError, ValueError, struct.error):
            self.crc_errors += 1

    def _decode(self, mtype, data):
        """Runs while reading: stores results and queues handler calls."""
        if mtype == BIG:
            self._receive_large(data)
            return
        if mtype not in (VALUE, ASK, REPLY):
            return
        request_id = None
        if mtype != VALUE:
            request_id, data = bytearray(data[:1])[0], data[1:]
        size = bytearray(data[:1])[0]
        name = data[1:size + 1].decode("utf-8")
        kind = bytearray(data[size + 1:size + 2])[0]
        value = None if mtype == REPLY and kind == 0 else _unpack(kind, data[size + 2:])
        if mtype == REPLY:
            if request_id == self._reply_id:
                self._reply, self._reply_id = value, None
        else:
            if mtype == VALUE:
                self._latest[name] = value
            self._events.append((mtype, name, value, request_id))

    def _run_event(self, mtype, name, value, request_id):
        if mtype == BIG:
            self._call(self._on_large.get(name), value)
            return
        self._trace(False, name, value)
        if mtype == VALUE:
            self._call(self._on_value.get(name), value)
            self._call(self._any, name, value)
            return
        result = self._call(self._on_request.get(name), value)
        key = _key(name)
        reply = bytes(bytearray([len(key)])) + key + b"\0"
        if result is not None:
            try:
                reply = _named(name, result)
            except (TypeError, ValueError):
                traceback.print_exc()
        if len(reply) < MAX_PAYLOAD:
            self._write(_frame(DATA, 0, 0, REPLY, bytes(bytearray([request_id])) + reply))

    def _receive_large(self, data):
        size = bytearray(data[:1])[0]
        name = data[1:size + 1].decode("utf-8")
        offset, total = struct.unpack("<II", data[size + 1:size + 9])
        if name not in self._on_large or total > self.max_large_size:
            return
        if offset == 0:
            self._large = (name, bytearray())
        if not self._large or self._large[0] != name or offset != len(self._large[1]):
            return
        self._large[1].extend(data[size + 9:])
        if len(self._large[1]) == total:
            self._events.append((BIG, name, bytes(self._large[1]), None))
            self._large = None


def _monitor():
    """python3 chaparlink.py [port] [speed]  -> watch traffic, type: name value"""
    import ast
    import sys
    link = Chapar(sys.argv[1] if len(sys.argv) > 1 else None,
                  int(sys.argv[2]) if len(sys.argv) > 2 else 115200)
    link.on_any_value_received(lambda name, value: print("<", name, repr(value)))
    link.on_peer_connected(lambda: print("[connected]"))
    link.on_peer_disconnected(lambda: print("[disconnected]"))
    print("[%s] type: name value" % link.port)
    link.start_listening()
    try:
        for line in iter(sys.stdin.readline, ""):
            name, _, text = line.strip().partition(" ")
            if name and text:
                try:
                    value = ast.literal_eval(text)
                except (ValueError, SyntaxError):
                    value = text
                try:
                    link.send_value(name, value)
                except (TypeError, ValueError) as error:
                    print(error)
    except KeyboardInterrupt:
        pass
    finally:
        link.close()


if __name__ == "__main__":
    _monitor()
