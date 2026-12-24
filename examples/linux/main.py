# Install first (install.sh), or keep chaparlink.py next to this file.
from chaparlink import Chapar

uart = Chapar()
uart.on_receive("temp", lambda v: print("temp =", v))
uart.on_connect(lambda: print("uptime:", uart.request("uptime")))
uart.every(2, lambda: uart.send("led", True))
uart.run_forever()
