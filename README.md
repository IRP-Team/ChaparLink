<div align="center">

# 📮 ChaparLink · چاپار

**Named, typed messages over UART — without manual byte parsing.**

[![Version](https://img.shields.io/badge/version-1.1.0-blue)](https://github.com/IRP-Team/ChaparLink)
[![Arduino](https://img.shields.io/badge/Arduino-ESP32%20%7C%20Lite-00979D)](https://github.com/IRP-Team/ChaparLink)
[![Linux](https://img.shields.io/badge/Linux-C%2B%2B%20%7C%20Python-orange)](https://github.com/IRP-Team/ChaparLink)
[![License](https://img.shields.io/badge/license-MIT-green)](LICENSE)

**English** · [فارسی](README.fa.md) · [Full technical guide](docs/GETTING_STARTED.md)

</div>

---

ChaparLink connects microcontrollers and Linux computers over UART. Applications exchange named values such as `temperature` or `motor_rpm` instead of manually parsing a byte stream.

The C++ and Python implementations share a protocol using **COBS framing**, **CRC16**, heartbeat messages, and optional acknowledgement with retries.

> **Security:** ChaparLink does not provide encryption or peer authentication. CRC16 detects accidental corruption; it is not a security feature.

## ✨ Features

- Named, typed messages: booleans, integers, floating-point values, strings, bytes, and numeric lists.
- Event-driven receive callbacks and latest-value access.
- Optional protocol-level ACK and retry through `sendSafe` / `send_safe`.
- Large-payload fragmentation and reassembly in the full C++ and Python implementations.
- Request/reply callbacks (`ask` / `answer`) in the full implementations.
- Heartbeat-based connection detection.
- Manual polling or background task/thread processing.
- Reduced-memory Arduino implementation for non-ESP32 boards.

## 🧭 Implementations

| Target | Implementation | Feature set |
|---|---|---|
| ESP32 Arduino | Full C++ | Full API |
| Linux C++ | Full C++ | Full API |
| Linux Python | Python 3 | Full Python API |
| Non-ESP32 Arduino | ChaparLite | Limited API; see guide |

The Arduino entry header selects the implementation at compile time. `architectures=*` in the Arduino metadata means the package can be discovered for different Arduino architectures; it does **not** mean every board supports every feature.

### Validation status

- `tests/test_chapar.py`: Python ↔ C++ integration over Linux pseudo-terminals (PTYs).
- `tests/test_lite.py`: Lite protocol exercised with a host-side mock Arduino Stream.
- These tests do not constitute physical-board or electrical validation.
- The project reports an ESP32 Arduino Core 2.0.9 compile target. Other board/core combinations should be treated as unverified until tested on the actual toolchain.

## 📦 Installation

### Arduino IDE

1. Download the repository ZIP using GitHub **Code → Download ZIP**.
2. In Arduino IDE, select **Sketch → Include Library → Add .ZIP Library…**.
3. Choose the ZIP and include:

```cpp
#include <ChaparLink.h>
```

If it does not appear in **Include Library**, check the active Sketchbook folder and confirm that `library.properties` is directly inside `libraries/ChaparLink/`. See the [installation and troubleshooting guide](docs/GETTING_STARTED.md#31-arduino-ide).

### Python

```bash
python3 -m pip install "git+https://github.com/IRP-Team/ChaparLink.git#subdirectory=python"
```

### Linux C++ and Python installer

For Debian-based systems (including Raspberry Pi OS and Ubuntu-based Jetson images), inspect and run:

```bash
git clone https://github.com/IRP-Team/ChaparLink.git
cd ChaparLink
sh install.sh
```

The script uses `apt-get` and `sudo`, installs the C++ library, and creates a Python virtual environment at `~/.chaparlink`. See the [full guide](docs/GETTING_STARTED.md) before running it.

## 🚀 Quick start

### ESP32 Arduino — full implementation

```cpp
#include <ChaparLink.h>

Chapar uart;

void setup() {
  Serial.begin(115200); // optional debug console
  pinMode(2, OUTPUT);

  uart.begin(16, 17, 115200); // RX, TX, baud

  uart.on("led", [](const chapar::Value& value) {
    digitalWrite(2, value.toBool() ? HIGH : LOW);
  });

  uart.every(1000, [] {
    uart.send("temperature", 24.7);
  });
}

void loop() {
  uart.update();
}
```

### Non-ESP32 Arduino — Lite implementation

```cpp
#include <ChaparLink.h>

Chapar uart(Serial);

void setup() {
  Serial.begin(115200);
  uart.begin(115200);
  uart.on("led", [](const chapar::Value& value) {
    digitalWrite(LED_BUILTIN, value.toBool());
  });
}

void loop() {
  uart.update();
}
```

### Python — Linux

```python
from chaparlink import Chapar

uart = Chapar("/dev/serial0", speed=115200)
uart.on("temperature", lambda value: print("temperature:", value))
uart.every(1.0, lambda: uart.send("led", True))  # Python interval is seconds
try:
    uart.run()
finally:
    uart.close()
```

More complete examples, API signatures, wiring notes, platform limits, and troubleshooting are in the **[bilingual technical guide](docs/GETTING_STARTED.md)**.

## 🔌 UART wiring

| Device A | Device B |
|---|---|
| TX | RX |
| RX | TX |
| GND | GND |

Use matching serial settings; the recommended default is **115200, 8N1**. ESP32, Raspberry Pi, and Jetson GPIO UARTs use 3.3V logic. Do not connect a 5V Arduino TX directly to a 3.3V RX input. RS-232 requires a transceiver.

## 📏 Important limits

| Limit | Value |
|---|---:|
| Message name | 1–32 bytes |
| Message payload: ESP32 / Linux | 512 bytes |
| Message payload: non-ESP32 Arduino | 256 bytes |
| Message payload: AVR | 64 bytes |
| Lite receive handlers | 6 by default |
| Full C++ large-payload reassembly | 32 KiB by default |
| Python large-payload reassembly | 10 MiB by default |

The message payload includes the name length, name, type identifier, and value. Lite does not expose large-payload transfer, request/reply, timers, or background processing. The guide documents API differences and callback restrictions.

## 🧪 Tests

On Linux, with Python, `pyserial`, and `g++` installed:

```bash
python3 -m pip install pyserial
python3 tests/test_chapar.py
python3 tests/test_lite.py
```

These are virtual-serial / mock-stream tests, not physical hardware qualification.

## 📚 Documentation

- [Full technical guide — English and فارسی](docs/GETTING_STARTED.md)
- [Persian project overview](README.fa.md)
- [Examples](examples/)
- [License](LICENSE)

## 🤝 Contributing

Bug reports and pull requests are welcome. Please include the board/host, Arduino Core or Python version, serial port, baud rate, a minimal reproducer, and the complete error output.

## 📄 License

MIT — see [LICENSE](LICENSE).

<div align="center">

**ChaparLink — bridging embedded devices and Linux, one message at a time.**

</div>
