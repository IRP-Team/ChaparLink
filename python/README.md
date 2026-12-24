# ChaparLink Python 2.0.0

Python 3.8+ / Linux / Raspberry Pi / Jetson

```bash
python3 -m pip install "git+https://github.com/IRP-Team/ChaparLink.git@v2.0.0-dev#subdirectory=python"
```

```python
from chaparlink import Chapar

with Chapar("/dev/serial0", speed=115200) as link:
    @link.on_receive("sensor")
    def receive_sensor(value):
        print("RX sensor:", value)

    link.send_value("hello", "world")
    link.send_reliable("ping", True)
    while True:
        link.update()
```

See the root README for UART wiring and troubleshooting.
