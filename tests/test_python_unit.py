"""Hardware-free unit tests for the public Python API."""
import os
import sys
import time
import unittest
from unittest.mock import patch

sys.path.insert(0, os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "python")))
import chaparlink


class FakeSerial:
    def __init__(self, **kwargs):
        self.is_open = True
        self.writes = []

    def write(self, data):
        if not self.is_open:
            raise OSError("port closed")
        self.writes.append(bytes(data))
        return len(data)

    def read(self, size=1):
        return b""

    def close(self):
        self.is_open = False


class ChaparPythonTests(unittest.TestCase):
    def setUp(self):
        self.serial_patch = patch("chaparlink.serial.Serial", FakeSerial)
        self.serial_patch.start()
        self.addCleanup(self.serial_patch.stop)
        self.link = chaparlink.Chapar("fake-port")

    def tearDown(self):
        self.link.close()

    def test_cobs_round_trip(self):
        samples = (b"", b"abc", b"\\0", b"a\\0b", bytes(range(256)))
        for payload in samples:
            self.assertEqual(chaparlink.cobs_decode(chaparlink.cobs_encode(payload)), payload)

    def test_typed_values_round_trip(self):
        values = [True, False, -123, 2**40, 3.125, "سلام", b"\\0\\xff", [1, -2], [1.5, 2]]
        for value in values:
            kind, payload = chaparlink._pack(value)
            self.assertEqual(chaparlink._unpack(kind, payload), value)

    def test_invalid_values_are_rejected(self):
        with self.assertRaises(TypeError):
            chaparlink._pack([True, 1])
        with self.assertRaises(TypeError):
            chaparlink._pack([1, "two"])
        with self.assertRaises(TypeError):
            self.link.send_big("file", "not bytes")
        with self.assertRaises(ValueError):
            self.link._key("")

    def test_explicit_send_and_receive_api(self):
        received = []
        all_received = []
        self.link.on_receive("temperature", received.append)
        self.link.on_receive_any(lambda name, value: all_received.append((name, value)))
        self.assertTrue(self.link.send_value("command", 7))
        self.assertTrue(self.link._p.ser.writes)
        self.link._receive(chaparlink.VALUE, self.link._pack("temperature", 24.5))
        self.assertEqual(received, [24.5])
        self.assertEqual(all_received, [("temperature", 24.5)])
        self.assertEqual(self.link.last_received("temperature"), 24.5)

    def test_background_thread_stops(self):
        self.link.start_background()
        time.sleep(0.02)
        self.link.stop_background()
        self.assertFalse(self.link._thread is not None and self.link._thread.is_alive())


if __name__ == "__main__":
    unittest.main()
