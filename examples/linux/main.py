import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), "../../python"))
from chaparlink import Chapar

uart = Chapar()
uart.on("temp", lambda v: print("temp =", v))
uart.on_connect(lambda: print("uptime:", uart.ask("uptime")))
uart.every(2, lambda: uart.send("led", True))
uart.run()
