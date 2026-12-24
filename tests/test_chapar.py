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
        link.process_messages(); time.sleep(0.001)
    assert condition()

try:
    time.sleep(0.3)
    wait(link.is_peer_connected)
    for i, v in enumerate([True, -7, 3.25, "سلام", b"\0\1", [1, -2], [1.5]]):
        assert link.send_value_confirmed("echo%d" % i, v)
        wait(lambda: link.get_last_value("echo%d" % i) is not None)
        assert link.get_last_value("echo%d" % i) == v
    assert link.request_from_peer("double", 21) == 42
    assert link.request_from_peer("missing") is None
    big = os.urandom(5000)
    back = []
    link.on_large_data_received("back", back.append)
    assert link.send_large_data("file", big)
    wait(lambda: back)
    assert back[0] == big
    link.on_peer_request("name", lambda _: "python")
    assert link.send_value_confirmed("go", 1)
    wait(lambda: link.get_last_value("answer") is not None and link.get_last_value("temp") is not None)
    assert link.get_last_value("answer") == "python" and link.get_last_value("list") == [1.5, 2.5]
    link.start_listening()
    for i in range(50):
        assert link.send_value_confirmed("echo_bg", i)
    assert link.request_from_peer("double", 8) == 16
    def bad(_):
        raise ValueError("expected test error")
    link.on_value_received("echo_bad", bad)
    assert link.send_value_confirmed("echo_bad", 1)
    time.sleep(0.3)
    assert link.request_from_peer("double", 4) == 8, "thread must survive a failing handler"
    link.stop_listening()
    link._drop()  # simulate unplug
    wait(lambda: link._io is not None)
    assert link.send_value_confirmed("echo_again", 5)
    assert link.send_value_confirmed("stopbg", 1)  # C++ stops its thread from a handler
    time.sleep(0.2)
    assert link.request_from_peer("double", 5) == 10
    # 1.x names still work
    assert link.send("legacy", 1) and link.send_safe("echo_old", 3) and link.ask("double", 6) == 12
    nested = []
    link.on_value_received("echo_nested", lambda v: nested.append(link.request_from_peer("double", v)))
    link.start_listening()
    assert link.send_value_confirmed("echo_nested", 11)
    wait(lambda: nested)
    assert nested == [22], "request_from_peer() inside a handler must work"
    link.stop_listening()
    peer.kill()
    wait(lambda: not link.is_peer_connected())
    print("ALL TESTS PASSED")
finally:
    peer.kill()
