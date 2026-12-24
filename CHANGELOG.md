# Changelog

## 2.0.0

The wire protocol is unchanged: 2.0 talks to 1.x. All 1.x method names still work.

### Clearer names

| 1.x | 2.0 (Python) | 2.0 (C++) |
|---|---|---|
| send | send | send |
| send_safe / sendSafe | send_confirmed | sendConfirmed |
| send_big / sendBig | send_large | sendLarge |
| on | on_receive | onReceive |
| on_any | on_receive_any | onReceiveAny |
| on_big | on_receive_large | onReceiveLarge |
| get | last_received | lastReceived |
| ask | request | request |
| answer | on_request | onRequest |
| update | poll | poll |
| run | run_forever | runForever |
| start_background / stop_background | start / stop | start / stop |
| on_traffic | on_log | onLog |

The Arduino Lite version has send, sendConfirmed, onReceive, onReceiveAny and poll.

### Python (Raspberry Pi / Jetson)
- No dependencies on Linux (pyserial is only needed on Windows).
- No busy loop: it sleeps until bytes arrive. Faster framing.
- `request()` and `send_confirmed()` now work inside handlers.
- New `wait()` keeps a script alive after `start()`.
- Clear message when the serial port cannot be opened.
- Tested on Python 3.8 to 3.14.

### Install
- `install.sh` installs into the system python3, so `import chaparlink` works (1.x used a private venv).
- Plain `g++ main.cpp -lchaparlink -pthread` now finds `ChaparLink.h`.

### Breaking
- `Chapar()` in Python no longer passes extra keyword arguments to pyserial.
