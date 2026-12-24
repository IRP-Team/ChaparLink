"""Python <-> lite (small boards) version. Run: python3 tests/test_lite.py"""
import os, pty, select, subprocess, sys, threading, time, tty
sys.path.insert(0, "python")
from chaparlink import Chapar

subprocess.check_call("g++ -std=c++11 -Wall -Itests/fake -Isrc -DARDUINO src/internal/protocol.cpp "
                      "tests/lite_peer.cpp -o /tmp/lite_peer", shell=True)
m1, s1 = pty.openpty()
m2, s2 = pty.openpty()
tty.setraw(s1); tty.setraw(s2)

def relay():
    while True:
        for fd in select.select([m1, m2], [], [])[0]:
            os.write(m2 if fd == m1 else m1, os.read(fd, 4096))

threading.Thread(target=relay, daemon=True).start()
link = Chapar(os.ttyname(s1))
peer = subprocess.Popen(["/tmp/lite_peer", os.ttyname(s2)])
try:
    time.sleep(0.3)
    for name, value in [("i", -123456), ("f", 3.5), ("f", -0.25), ("b", True), ("s", "سلام")]:
        link._latest.pop(name + "2", None)
        assert link.send_value_confirmed(name, value)
        end = time.time() + 2
        while link.get_last_value(name + "2") is None and time.time() < end:
            link.process_messages()
        assert link.get_last_value(name + "2") == value, (value, link.get_last_value(name + "2"))
    assert link.is_peer_connected()
    print("LITE TESTS PASSED")
finally:
    peer.kill()
