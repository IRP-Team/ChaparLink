"""ChaparLink for Python (Raspberry Pi / Jetson). Needs: pip install pyserial"""
import binascii
import functools
import os
import threading
import struct
import time
import traceback
import serial

DATA, RELIABLE, ACK = 0, 1, 2
__version__ = "2.0.0"
__all__ = ["Chapar"]

MAX_PAYLOAD = 512


def crc16(data):
    return binascii.crc_hqx(data, 0xFFFF)


def cobs_encode(data):
    out, block = bytearray(), bytearray()
    for b in data:
        if b:
            block.append(b)
        if not b or len(block) == 254:
            out.append(len(block) + 1)
            out += block
            block.clear()
    out.append(len(block) + 1)
    return bytes(out + block)


def cobs_decode(data):
    out, i = bytearray(), 0
    while i < len(data):
        code = data[i]
        if code == 0 or i + code > len(data):
            return b""
        out += data[i + 1:i + code]
        i += code
        if code != 0xFF and i < len(data):
            out.append(0)
    return bytes(out)


class _Protocol:
    def __init__(self, port, baud=115200, **serial_options):
        self._open_args = dict(port=port, baudrate=baud, timeout=0, write_timeout=0.5, **serial_options)
        self.ser = serial.Serial(**self._open_args)
        self._closed = False
        self._retry_at = 0.0
        self.handler = None
        self.crc_errors = 0
        self.heard = None
        self._rx = bytearray()
        self._session = os.urandom(1)[0]
        self._seq = 0
        self._last = None
        self._wait = None
        self._busy = False

    def on_message(self, fn):
        self.handler = fn
        return fn

    def close(self):
        self._closed = True
        self.ser.close()

    def _write(self, data):
        try:
            if self.ser.is_open:
                return self.ser.write(data) == len(data)
        except serial.SerialTimeoutException:
            pass
        except (serial.SerialException, OSError):
            self.ser.close()  # unplugged: _read() reopens it
        return False

    def _read(self):
        try:
            if not self.ser.is_open:
                if self._closed or time.monotonic() < self._retry_at:
                    return b""
                self._retry_at = time.monotonic() + 1
                self.ser = serial.Serial(**self._open_args)
                self._rx.clear()
            return self.ser.read(4096)
        except (serial.SerialException, OSError):
            self.ser.close()
            return b""

    def __enter__(self):
        return self

    def __exit__(self, *exc):
        self.close()

    def _frame(self, kind, session, seq, mtype, payload=b""):
        if len(payload) > MAX_PAYLOAD:
            raise ValueError("payload too long")
        raw = bytes([kind, session, seq, mtype]) + payload
        raw += crc16(raw).to_bytes(2, "little")
        return b"\0" + cobs_encode(raw) + b"\0"

    def send(self, mtype, payload=b""):
        return self._write(self._frame(DATA, 0, 0, mtype, payload))

    def send_and_confirm(self, mtype, payload=b"", timeout=0.1, retries=3):
        if self._busy or self._wait:
            raise RuntimeError("not allowed inside a message handler")
        self._seq = (self._seq + 1) & 0xFF
        frame = self._frame(RELIABLE, self._session, self._seq, mtype, payload)
        self._wait = (self._session, self._seq)
        try:
            for _ in range(retries + 1):
                self._write(frame)
                end = time.monotonic() + timeout
                while time.monotonic() < end:
                    self.update()
                    if self._wait is None:
                        return True
                    time.sleep(0.001)
            return False
        finally:
            self._wait = None

    def ping(self, timeout=0.2):
        return self.send_and_confirm(0, b"", timeout, 0)

    def update(self):
        if self._busy:
            return
        self._busy = True
        try:
            self._rx += self._read()
            while b"\0" in self._rx:
                frame, _, rest = self._rx.partition(b"\0")
                self._rx = bytearray(rest)
                if frame:
                    self._handle(bytes(frame))
            if len(self._rx) > MAX_PAYLOAD + 16:
                self._rx.clear()
        finally:
            self._busy = False

    def _handle(self, frame):
        raw = cobs_decode(frame)
        if len(raw) < 6 or crc16(raw[:-2]) != int.from_bytes(raw[-2:], "little"):
            self.crc_errors += 1
            return
        self.heard = time.monotonic()
        kind, session, seq, mtype = raw[:4]
        if kind == ACK:
            if self._wait == (session, seq):
                self._wait = None
            return
        if kind == RELIABLE:
            self._write(self._frame(ACK, session, seq, mtype))
            if self._last == (session, seq):
                return
            self._last = (session, seq)
            if mtype == 0:
                return
        if self.handler:
            try:
                self.handler(mtype, raw[4:-2])
            except Exception:  # a failing handler must not break a send or the thread
                traceback.print_exc()


VALUE, BEAT, ASK, REPLY, BIG = 1, 2, 3, 4, 5
BOOL, INT, FLOAT, STRING, BYTES, INT_LIST, FLOAT_LIST = range(1, 8)


def _pack(value):
    if isinstance(value, bool):
        return BOOL, bytes([value])
    if isinstance(value, int):
        return INT, struct.pack("<q", value)
    if isinstance(value, float):
        return FLOAT, struct.pack("<d", value)
    if isinstance(value, str):
        return STRING, value.encode()
    if isinstance(value, (bytes, bytearray)):
        return BYTES, bytes(value)
    if isinstance(value, (list, tuple)):
        if all(isinstance(x, int) and not isinstance(x, bool) for x in value):
            return INT_LIST, struct.pack("<%dq" % len(value), *value)
        if all(isinstance(x, (int, float)) and not isinstance(x, bool) for x in value):
            return FLOAT_LIST, struct.pack("<%dd" % len(value), *value)
        raise TypeError("numeric lists may contain only int or float values")
    raise TypeError("cannot send %s" % type(value).__name__)


def _unpack(kind, data):
    if kind == BOOL:
        if len(data) != 1 or data[0] not in (0, 1):
            raise ValueError("invalid Boolean payload")
        return bool(data[0])
    if kind == INT:
        if len(data) != 8:
            raise ValueError("invalid integer payload length")
        return struct.unpack("<q", data)[0]
    if kind == FLOAT:
        if len(data) != 8:
            raise ValueError("invalid float payload length")
        return struct.unpack("<d", data)[0]
    if kind == STRING:
        return data.decode(errors="replace")
    if kind == BYTES:
        return bytes(data)
    if kind not in (INT_LIST, FLOAT_LIST):
        raise ValueError("unknown value type")
    if len(data) % 8:
        raise ValueError("invalid numeric-list payload length")
    code = {INT_LIST: "q", FLOAT_LIST: "d"}[kind]
    return list(struct.unpack("<%d%s" % (len(data) // 8, code), data))

def _locked(method):
    @functools.wraps(method)
    def run(self, *args, **kwargs):
        with self._lock:
            return method(self, *args, **kwargs)
    return run


class Chapar:
    """Same features and names as C++, in Python style."""

    def __init__(self, port=None, speed=115200, **serial_options):
        ports = [port] if port else ["/dev/serial0", "/dev/ttyTHS1", "/dev/ttyUSB0", "/dev/ttyACM0"]
        for p in ports:
            try:
                self._p = _Protocol(p, speed, **serial_options)
                break
            except serial.SerialException:
                if p == ports[-1]:
                    raise
        self._p.handler = self._receive
        self._speed = speed
        self._named, self._answers, self._bigs, self._latest = {}, {}, {}, {}
        self._any = self._traffic = self._on_connect = self._on_disconnect = None
        self._timers = []
        self._beat = 0.0
        self._alive = self._inside = False
        self._ask_id = 0
        self._waiting = self._reply = None
        self._big = None
        self._lock = threading.RLock()
        self._stop = threading.Event()
        self._thread = None
        self.max_big_size = 10 * 1024 * 1024

    # ---------- loop ----------
    @_locked
    def update(self):
        self._p.update()
        if self._inside:
            return
        self._inside = True
        try:
            now = time.monotonic()
            if now - self._beat >= 0.5:
                self._beat = now
                self._p.send(BEAT)
            alive = self.is_connected()
            if alive != self._alive:
                self._alive = alive
                f = self._on_connect if alive else self._on_disconnect
                if f:
                    f()
            for t in list(self._timers):
                if time.monotonic() - t[1] >= t[0]:
                    t[1] = time.monotonic()
                    t[2]()
        finally:
            self._inside = False

    def run(self):
        while True:
            self.update()
            time.sleep(0.001)

    # ---------- send ----------
    @_locked
    def send(self, name, value, safe=False):
        payload = self._pack(name, value)
        self._trace(True, name, value)
        return self._transmit(VALUE, payload, safe)

    def send_safe(self, name, value):
        """Send a named value and wait for the peer's ACK."""
        return self.send(name, value, safe=True)

    # Descriptive v2 API names; existing names remain compatible.
    def send_value(self, name, value, reliable=False):
        return self.send(name, value, safe=reliable)

    def send_message(self, name, value, reliable=False):
        return self.send_value(name, value, reliable=reliable)

    def send_reliable(self, name, value):
        return self.send_safe(name, value)

    def start_background(self):
        """Run update() in a thread: no loop needed."""
        if self._thread and self._thread.is_alive():
            self._stop.clear()
            return
        self._stop.clear()

        def work():
            while not self._stop.is_set():
                try:
                    self.update()
                except Exception:  # a failing handler must not stop the link
                    traceback.print_exc()
                time.sleep(0.001)

        self._thread = threading.Thread(target=work, daemon=True)
        self._thread.start()

    def stop_background(self):
        self._stop.set()
        if self._thread and self._thread is not threading.current_thread():
            self._thread.join()
            self._thread = None

    @_locked
    def send_big(self, name, data):
        if not isinstance(data, (bytes, bytearray, memoryview)):
            raise TypeError("large payload must be bytes-like")
        data = bytes(data)
        key = self._key(name)
        room = MAX_PAYLOAD - len(key) - 9
        for offset in range(0, max(len(data), 1), room):
            part = data[offset:offset + room]
            payload = bytes([len(key)]) + key + struct.pack("<II", offset, len(data)) + part
            if not self._transmit(BIG, payload, True):
                return False
        return True

    # ---------- receive ----------
    def on(self, name, function=None):
        return self._register(self._named, name, function)

    def on_receive(self, name, function=None):
        """Register a callback for a received named value."""
        return self.on(name, function)

    def receive_on(self, name, function=None):
        return self.on_receive(name, function)

    def on_big(self, name, function=None):
        return self._register(self._bigs, name, function)

    def on_any(self, function):
        self._any = function
        return function

    def on_receive_any(self, function):
        """Register a callback for every received named value."""
        return self.on_any(function)

    def get(self, name, default=None):
        return self._latest.get(name, default)

    def last_received(self, name, default=None):
        return self.get(name, default)

    # ---------- ask and answer ----------
    def answer(self, name, function=None):
        return self._register(self._answers, name, function)

    @_locked
    def ask(self, name, argument=True, timeout=1.0):
        """Returns the reply, or None if there is none."""
        self._ask_id = (self._ask_id + 1) & 0xFF
        payload = bytes([self._ask_id]) + self._pack(name, argument)
        self._waiting, self._reply = self._ask_id, None
        replied = lambda: self._waiting is None
        try:
            if self._transmit(ASK, payload, True):
                end = time.monotonic() + timeout
                while not replied() and time.monotonic() < end:
                    self.update()
                    time.sleep(0.001)
            return self._reply
        finally:
            self._waiting = None

    # ---------- events and tools ----------
    def every(self, seconds, function):
        self._timers.append([seconds, time.monotonic(), function])

    def on_connect(self, function):
        self._on_connect = function
        return function

    def on_disconnect(self, function):
        self._on_disconnect = function
        return function

    def on_traffic(self, function):
        self._traffic = function
        return function

    def is_connected(self):
        return self._p.heard is not None and time.monotonic() - self._p.heard < 2

    def close(self):
        self.stop_background()
        self._p.close()

    def __enter__(self):
        return self

    def __exit__(self, *exc):
        self.close()

    # ---------- internal ----------
    @staticmethod
    def _register(table, name, function):
        def add(f):
            table[name] = f
            return f
        return add(function) if function else add

    @staticmethod
    def _key(name):
        if not isinstance(name, str):
            raise TypeError("message name must be str")
        key = name.encode("utf-8")
        if not 1 <= len(key) <= 32:
            raise ValueError("name must be 1..32 bytes")
        return key

    def _pack(self, name, value):
        key = self._key(name)
        kind, data = _pack(value)
        return bytes([len(key)]) + key + bytes([kind]) + data

    def _transmit(self, mtype, payload, confirm):
        if confirm:
            wait = 0.1 + (len(payload) + 16) * 20 / self._speed
            return self._p.send_and_confirm(mtype, payload, wait)
        return self._p.send(mtype, payload)

    def _trace(self, outgoing, name, value):
        if self._traffic:
            self._traffic(outgoing, name, value)

    def _receive(self, mtype, data):
        try:
            if mtype == BIG:
                self._receive_big(data)
                return
            if mtype not in (VALUE, ASK, REPLY):
                return
            ask_id = None
            if mtype != VALUE:
                ask_id, data = data[0], data[1:]
            n = data[0]
            name = data[1:n + 1].decode()
            kind = data[n + 1]
            value = None if mtype == REPLY and kind == 0 else _unpack(kind, data[n + 2:])
        except (IndexError, KeyError, ValueError, struct.error):
            return
        self._trace(False, name, value)
        if mtype == REPLY:
            if ask_id == self._waiting:
                self._waiting, self._reply = None, value
        elif mtype == ASK:
            f = self._answers.get(name)
            result = f(value) if f else None
            if result is None:
                key = self._key(name)
                reply = bytes([len(key)]) + key + b"\0"
            else:
                reply = self._pack(name, result)
            self._p.send(REPLY, bytes([ask_id]) + reply)
        else:
            self._latest[name] = value
            if name in self._named:
                self._named[name](value)
            if self._any:
                self._any(name, value)

    def _receive_big(self, data):
        if len(data) < 9:
            return
        n = data[0]
        if not 1 <= n <= 32 or len(data) < n + 9:
            return
        name = data[1:n + 1].decode()
        offset, total = struct.unpack("<II", data[n + 1:n + 9])
        if name not in self._bigs or total > self.max_big_size:
            return
        if offset == 0:
            self._big = (name, bytearray())
        if not self._big or self._big[0] != name or offset != len(self._big[1]):
            return
        chunk = data[n + 9:]
        if offset > total or len(chunk) > total - offset:
            self._big = None
            return
        self._big[1].extend(chunk)
        if len(self._big[1]) == total:
            done, self._big = bytes(self._big[1]), None
            self._bigs[name](done)


def _monitor():
    """python3 chaparlink.py [port] [speed]  -> watch traffic, type: name value"""
    import ast
    import select
    import sys
    link = Chapar(sys.argv[1] if len(sys.argv) > 1 else None,
                  int(sys.argv[2]) if len(sys.argv) > 2 else 115200)
    link.on_any(lambda name, value: print("<", name, repr(value)))
    link.on_connect(lambda: print("[connected]"))
    link.on_disconnect(lambda: print("[disconnected]"))
    while True:
        link.update()
        if select.select([sys.stdin], [], [], 0.001)[0]:
            line = sys.stdin.readline()
            if not line:
                return
            name, _, text = line.strip().partition(" ")
            if name and text:
                try:
                    value = ast.literal_eval(text)
                except (ValueError, SyntaxError):
                    value = text
                try:
                    link.send(name, value)
                except (TypeError, ValueError, struct.error) as e:
                    print(e)


if __name__ == "__main__":
    _monitor()
