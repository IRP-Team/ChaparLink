# Changelog

## 2.0.0

The wire protocol is unchanged: 2.0 talks to 1.x. All 1.x method names still work.

### Clearer names

| 1.x | 2.0 (Python) | 2.0 (C++) |
|---|---|---|
| send | send_value | sendValue |
| send_safe / sendSafe | send_value_confirmed | sendValueConfirmed |
| send_big / sendBig | send_large_data | sendLargeData |
| on | on_value_received | onValueReceived |
| on_any | on_any_value_received | onAnyValueReceived |
| on_big | on_large_data_received | onLargeDataReceived |
| get | get_last_value | getLastValue |
| ask | request_from_peer | requestFromPeer |
| answer | on_peer_request | onPeerRequest |
| update | process_messages | processMessages |
| run | listen_forever | listenForever |
| start_background | start_listening | startListening |
| stop_background | stop_listening | stopListening |
| every | repeat_every | repeatEvery |
| on_connect | on_peer_connected | onPeerConnected |
| on_disconnect | on_peer_disconnected | onPeerDisconnected |
| is_connected | is_peer_connected | isPeerConnected |
| on_traffic | on_message_log | onMessageLog |

The Arduino Lite version has sendValue, sendValueConfirmed, onValueReceived, onAnyValueReceived, processMessages and isPeerConnected.

### Python (Raspberry Pi / Jetson)
- No dependencies on Linux (pyserial is only needed on Windows).
- No busy loop: it sleeps until bytes arrive. Faster framing.
- `request_from_peer()` and `send_value_confirmed()` now work inside handlers.
- New `wait_until_stopped()` keeps a script alive after `start_listening()`.
- Clear message when the serial port cannot be opened.
- Tested on Python 3.8 to 3.14.

### Install
- `install.sh` installs into the system python3, so `import chaparlink` works (1.x used a private venv).
- Plain `g++ main.cpp -lchaparlink -pthread` now finds `ChaparLink.h`.

### Breaking
- `Chapar()` in Python no longer passes extra keyword arguments to pyserial.
