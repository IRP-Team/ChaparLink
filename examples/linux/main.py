# Install first (install.sh), or keep chaparlink.py next to this file.
from chaparlink import Chapar

uart = Chapar()
uart.on_value_received("temp", lambda v: print("temp =", v))
uart.on_peer_connected(lambda: print("uptime:", uart.request_from_peer("uptime")))
uart.repeat_every(2, lambda: uart.send_value("led", True))
uart.listen_forever()
