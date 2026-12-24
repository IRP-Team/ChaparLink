"""Python <-> C++ over virtual serial ports. Run: python3 tests/test_chapar.py"""
import os, pty, select, subprocess, sys, threading, time, tty
sys.path.insert(0, "python")
from chaparlink import Chapar

subprocess.check_call("g++ -std=c++11 -Wall -Isrc -pthread src/*.cpp src/internal/*.cpp tests/peer.cpp -o /tmp/peer", shell=True)
m1, s1 = pty.openpty()
m2, s2 = pty.openpty()
tty.setraw(s1); tty.setraw(s2)

def relay():
    while True:
        for fd in select.select([m1, m2], [], [])[0]:
            os.write(m2 if fd == m1 else m1, os.read(fd, 4096))

threading.Thread(target=relay, daemon=True).start()
link = Chapar(os.ttyname(s1), 9600)
peer = subprocess.Popen(["/tmp/peer", os.ttyname(s2)])

def wait(condition):
    end = time.time() + 5
    while not condition() and time.time() < end:
        link.update(); time.sleep(0.001)
    assert condition()

try:
    time.sleep(0.3)
    wait(link.is_connected)
    for i, v in enumerate([True, -7, 3.25, "سلام", b"\0\1", [1, -2], [1.5]]):
        assert link.send_safe("echo%d" % i, v)
        wait(lambda: link.get("echo%d" % i) is not None)
        assert link.get("echo%d" % i) == v
    assert link.ask("double", 21) == 42
    assert link.ask("missing") is None
    big = os.urandom(5000)
    back = []
    link.on_big("back", back.append)
    assert link.send_big("file", big)
    wait(lambda: back)
    assert back[0] == big
    link.answer("name", lambda _: "python")
    assert link.send_safe("go", 1)
    wait(lambda: link.get("answer") is not None and link.get("temp") is not None)
    assert link.get("answer") == "python" and link.get("list") == [1.5, 2.5]
    link.start_background()
    for i in range(50):
        assert link.send_safe("echo_bg", i)
    assert link.ask("double", 8) == 16
    def bad(_):
        raise ValueError("expected test error")
    link.on("echo_bad", bad)
    assert link.send_safe("echo_bad", 1)
    time.sleep(0.3)
    assert link.ask("double", 4) == 8, "thread must survive a failing handler"
    link.stop_background()
    link._p.ser.close()  # simulate unplug
    wait(lambda: link._p.ser.is_open)
    assert link.send_safe("echo_again", 5)
    assert link.send_safe("stopbg", 1)  # C++ stops its thread from a handler
    time.sleep(0.2)
    assert link.ask("double", 5) == 10
    peer.kill()
    wait(lambda: not link.is_connected())
    print("ALL TESTS PASSED")
finally:
    peer.kill()
