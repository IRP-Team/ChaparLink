<div align="center">

# 📮 ChaparLink · چاپار

**Send named, typed values over UART. No byte parsing.**

![Version](https://img.shields.io/badge/version-1.1.0-blue) ![Arduino](https://img.shields.io/badge/Arduino-AVR%20%7C%20ESP32-00979D) ![Linux](https://img.shields.io/badge/Linux-Raspberry%20Pi%20%7C%20Jetson-orange) ![License](https://img.shields.io/badge/license-MIT-green)

**English** · [فارسی](README.fa.md)

</div>

---

ChaparLink connects microcontrollers and Linux computers over a serial line. Every message is framed (COBS), checked (CRC16) and can be acknowledged. *Chapar* was the courier of ancient Persia.

## ✨ Features

- **One line to send:** `uart.send("temp", 23.5)`
- **Types travel with the data:** bool, int, float, text, lists, bytes
- **Reliable:** CRC, ACK, retries, duplicate filtering, connection status
- **Same protocol** in C++ and Python

## 📦 Installation

### Arduino IDE
**Code → Download ZIP**, then **Sketch → Include Library → Add .ZIP Library**.

### Linux
```bash
# Python only
pip install "git+https://github.com/IRP-team/ChaparLink.git#subdirectory=python"

# C++ and Python (Raspberry Pi, Jetson, Debian, Ubuntu)
curl -fsSL https://raw.githubusercontent.com/IRP-team/ChaparLink/main/install.sh | sh
```

On newer Raspberry Pi OS, run `pip` inside a virtual environment. The install script creates one in `~/.chaparlink`.

### CMake
```cmake
find_package(ChaparLink REQUIRED)
target_link_libraries(my_app chaparlink)
```

## 🚀 Quick start

### Arduino
```cpp
#include <ChaparLink.h>

Chapar uart(Serial);              // any board. ESP32: Chapar uart;

void setup() {
  uart.begin(115200);             // ESP32: uart.begin(16, 17);  (RX, TX)
  uart.on("led", [](const chapar::Value& v) { digitalWrite(LED_BUILTIN, v.toBool()); });
  pinMode(LED_BUILTIN, OUTPUT);
}

void loop() {
  uart.update();
  static unsigned long last = 0;
  if (millis() - last >= 1000) {
    last = millis();
    uart.send("temp", 23.5);
  }
}
```

### Python
```python
from chaparlink import Chapar

uart = Chapar("/dev/serial0")     # Jetson: /dev/ttyTHS1
uart.on("temp", lambda v: print("temp =", v))
uart.every(2, lambda: uart.send("led", True))
uart.run()
```

## 🔌 Wiring

| A | B |
|---|---|
| TX | RX |
| RX | TX |
| GND | GND |

> ⚠️ **Uno, Nano and Mega use 5 V.** Put a level shifter or voltage divider between their TX and the RX of an ESP32, Raspberry Pi or Jetson. RS-232 needs a transceiver.

- **Raspberry Pi:** `sudo raspi-config` → Serial Port → login shell **No**, hardware **Yes**
- **Jetson:** `sudo systemctl disable --now nvgetty`
- **Permission:** `sudo usermod -aG dialout $USER`, then log in again

## 🧩 API

| Task | C++ | Python | Small boards |
|---|---|---|:---:|
| Send | `send` | `send` | ✅ |
| Send with ACK | `sendSafe` | `send_safe` | ✅ |
| Receive | `on`, `onAny` | `on`, `on_any` | ✅ |
| Connection | `isConnected` | `is_connected` | ✅ |
| Lists | `sendList` | `send` | receive only |
| Large data | `sendBig`, `onBig` | `send_big`, `on_big` | – |
| Request / reply | `ask`, `answer` | `ask`, `answer` | – |
| Latest value, timers | `get`, `every` | `get`, `every` | – |
| Background mode | `startBackground` | `start_background` | – |

## 🖥️ Platforms

| Platform | Status |
|---|---|
| Uno, Mega, Leonardo | compiles (small version) |
| ESP32 (Arduino core 2.0.9) | compiles (all features) |
| SAMD, RP2040, ESP8266, STM32, others | small version, **not yet verified** |
| Linux C++ and Python | tested over virtual serial ports |

Not yet tested on physical hardware.

## 📏 Limits

- Message size: 512 bytes (ESP32, Linux), 256 (other 32-bit boards), **64 on AVR**, including the name. Send only short messages to small boards.
- Small boards: 32-bit float and integers, up to 6 `on` handlers.
- Don't call blocking commands (`sendSafe`, `ask`, `sendBig`) inside a receive handler.
- No encryption.

## 🧪 Tests

```bash
python3 tests/test_chapar.py
python3 tests/test_lite.py
```

MIT © IRP Team · shantiya amiri
