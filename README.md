# ChaparLink

**A lightweight, message-oriented UART communication library for ESP32 and Linux-based systems.**

ChaparLink provides a consistent way for embedded devices and Linux computers to exchange typed data over a serial connection. Instead of handling raw byte streams and writing a custom parser for every project, you can send named values, register message handlers, request remote data, and transfer larger payloads through a simple API.

The project includes a **C++ implementation for ESP32** and a **Python implementation for Linux hosts**, including platforms such as Raspberry Pi and NVIDIA Jetson.

---

## Contents

- [Highlights](#highlights)
- [Platform support](#platform-support)
- [How it works](#how-it-works)
- [Hardware connection](#hardware-connection)
- [Installation](#installation)
  - [Arduino IDE](#arduino-ide--esp32)
  - [Python on Linux](#python-on-linux)
- [Quick start](#quick-start)
  - [ESP32 (C++)](#esp32-c)
  - [Linux host (Python)](#linux-host-python)
- [API overview](#api-overview)
- [Main-loop and background operation](#main-loop-and-background-operation)
- [Payload limits](#payload-limits)
- [Troubleshooting](#troubleshooting)
- [Repository layout](#repository-layout)
- [Running tests](#running-tests)
- [Limitations and security](#limitations-and-security)
- [Contributing](#contributing)
- [License](#license)

## Highlights

- **Named messages:** send values using readable message names such as `"temperature"` or `"motor_speed"`.
- **Typed data:** support for booleans, integers, floating-point values, strings, byte arrays, and numeric lists.
- **Message handlers:** register callbacks for specific message names or for all incoming messages.
- **Acknowledged delivery:** use the reliable-send API when the sender needs an acknowledgement.
- **Large-data transfer:** split larger payloads into chunks and receive them through a dedicated callback.
- **Request/response:** expose named functions on one device and call them remotely.
- **Connection events:** detect connection and disconnection events using heartbeat traffic.
- **Periodic tasks:** schedule callbacks without building a separate timer system.
- **Background operation:** run communication processing in a background task or thread.
- **Diagnostics:** inspect traffic, connection state, errors, and protocol statistics in C++.
- **Raw serial access:** use line-oriented serial I/O for devices such as GPS receivers and modems. Raw I/O must not be mixed with ChaparLink protocol traffic on the same stream.

## Platform support

| Component | Platform | Language | Status |
|---|---|---|---|
| Embedded library | ESP32 with Arduino framework | C++ | Supported |
| Host library | Linux-based systems, including Raspberry Pi and NVIDIA Jetson | Python 3 | Supported |
| Native Linux C++ driver | Linux | C++ | Available in source; build and integration requirements depend on the host environment |

The Arduino library metadata currently targets **ESP32** (`architectures=esp32`). It is not advertised as a universal Arduino library for AVR, SAMD, or other unrelated architectures.

## How it works

ChaparLink uses a framed serial protocol to carry named, typed messages between devices. The library handles framing, message decoding, data conversion, acknowledgements, heartbeat messages, and dispatching incoming messages to registered callbacks.

A typical connection looks like this:

```text
+----------------------+       UART       +----------------------+
|       ESP32          | <--------------> |   Linux host          |
|                      |                  | Raspberry Pi / Jetson |
|  ChaparLink (C++)    |                  |  ChaparLink (Python)  |
|                      |                  |                      |
|  send("temperature") |                  |  on("temperature")   |
|  on("led")           |                  |  send("led", True)   |
+----------------------+                  +----------------------+
```

Both endpoints must use compatible ChaparLink protocol implementations and matching serial settings.

## Hardware connection

For a direct UART connection, cross the transmit and receive lines and connect the grounds:

| ESP32 | Linux UART adapter / host |
|---|---|
| TX | RX |
| RX | TX |
| GND | GND |

**Electrical compatibility matters:**

- Use a **3.3 V TTL UART** interface when connecting directly to ESP32 GPIO.
- Do not connect 5 V logic signals directly to ESP32 GPIO.
- Do not connect RS-232 voltage levels directly to a TTL UART. Use an appropriate level converter.
- Make sure both devices use the same baud rate and serial configuration.
- If the host does not expose a suitable 3.3 V UART, use a compatible USB-to-UART adapter.

### Raspberry Pi

Enable the UART hardware and disable the serial login console using:

```bash
sudo raspi-config
```

Under **Interface Options → Serial Port**, disable the login shell over serial and enable the serial hardware. The exact menu wording may vary by Raspberry Pi OS release.

### NVIDIA Jetson

On Jetson systems, the UART may be occupied by a serial console service. If the target UART is managed by `nvgetty`, disable that service only after confirming that it is not needed for your device:

```bash
sudo systemctl disable --now nvgetty
```

### Linux serial-port permissions

On distributions that use the `dialout` group, grant your user access to serial devices:

```bash
sudo usermod -aG dialout $USER
```

Log out and log back in for the group change to take effect. The serial-device group can differ between Linux distributions.

## Installation

### Arduino IDE — ESP32

1. Download the repository as a ZIP archive from GitHub.
2. In Arduino IDE, select **Sketch → Include Library → Add .ZIP Library…**
3. Choose the downloaded ZIP file.
4. Restart Arduino IDE if the library does not appear immediately.
5. Include the public header in your sketch:

```cpp
#include <ChaparLink.h>
```

The public entry point is `src/ChaparLink.h`.

Alternatively, clone the repository and copy the library folder into your Arduino sketchbook's `libraries` directory. Ensure that `library.properties` is directly inside the `ChaparLink` folder.

### Python on Linux

Install the serial dependency:

```bash
python3 -m pip install pyserial
```

Clone the repository:

```bash
git clone https://github.com/IRP-Team/ChaparLink.git
cd ChaparLink
```

The Python implementation is located in `python/chaparlink.py`. Add the `python` directory to your Python import path, or run your application from that directory.

For example:

```bash
cd python
python3 -c "from chaparlink import Chapar; print('ChaparLink import successful')"
```

## Quick start

The following example shows a basic two-way connection. The ESP32 periodically sends a temperature value, receives an LED command, and exposes its uptime as a remote request.

### ESP32 (C++)

```cpp
#include <ChaparLink.h>

Chapar uart;

void setup() {
  Serial.begin(115200);

  pinMode(2, OUTPUT);

  // Arguments: RX pin, TX pin, baud rate
  if (!uart.begin(16, 17, 115200)) {
    Serial.println("UART initialization failed");
    return;
  }

  // Receive a named value from the host.
  uart.on("led", [](const Value& value) {
    digitalWrite(2, value.toBool() ? HIGH : LOW);
  });

  // Expose a function that the host can call remotely.
  uart.answer("uptime", [](const Value&) -> Data {
    return millis() / 1000;
  });

  // Send a temperature value every second.
  uart.every(1000, [] {
    uart.send("temperature", 23.5);
  });

  uart.onConnect([] {
    Serial.println("ChaparLink peer connected");
  });

  uart.onDisconnect([] {
    Serial.println("ChaparLink peer disconnected");
  });
}

void loop() {
  // Process incoming frames, heartbeat messages, and scheduled tasks.
  uart.update();
}
```

### Linux host (Python)

Save this as `host.py` in the `python` directory. Replace `/dev/ttyUSB0` with the serial device used by your system.

```python
from chaparlink import Chapar
import time

uart = Chapar("/dev/ttyUSB0", speed=115200)

@uart.on("temperature")
def handle_temperature(value):
    print(f"Temperature: {value}")

@uart.on("led")
def handle_led(value):
    print(f"LED command: {value}")

@uart.answer("host_name")
def get_host_name(_argument):
    return "Linux host"

try:
    uart.start_background()

    # Send a command to the ESP32.
    uart.send("led", True)

    # Request a value from a function registered on the ESP32.
    # The result is None if no response arrives before the timeout.
    uptime = uart.ask("uptime", True, timeout=1.0)
    print("ESP32 uptime:", uptime)

    while True:
        time.sleep(1)

except KeyboardInterrupt:
    pass
finally:
    uart.close()
```

The Python API uses decorator-style registration for handlers and answer functions. You can also register callbacks by passing the function directly.

## API overview

The table below summarizes the principal methods. Refer to the public headers and Python source for exact signatures and overloads.

| Capability | C++ | Python |
|---|---|---|
| Initialize UART | `begin(...)` | `Chapar(port, speed=...)` |
| Process communication | `update()`, `run()` | `update()`, `run()` |
| Background processing | `startBackground()`, `stopBackground()` | `start_background()`, `stop_background()` |
| Send a named value | `send(name, data)` | `send(name, value)` |
| Send with acknowledgement | `sendSafe(name, data)` | `send_safe(name, value)` |
| Send a numeric list | `sendList(name, items, count)` | `send(name, list_value)` |
| Send large data | `sendBig(name, data, size)` | `send_big(name, data)` |
| Receive a named value | `on(name, handler)` | `on(name, handler)` |
| Receive any named value | `onAny(handler)` | `on_any(handler)` |
| Receive large data | `onBig(name, handler)` | `on_big(name, handler)` |
| Read the latest value | `get(name)` | `get(name)` |
| Register a remote function | `answer(name, function)` | `answer(name, function)` |
| Call a remote function | `ask(name, argument, timeout)` | `ask(name, argument, timeout)` |
| Schedule a periodic task | `every(milliseconds, function)` | `every(seconds, function)` |
| Connection state | `isConnected()` | `is_connected()` |
| Connection callbacks | `onConnect()`, `onDisconnect()` | `on_connect()`, `on_disconnect()` |
| Traffic callback | `onTraffic(handler)` | `on_traffic(handler)` |
| Raw line I/O | `writeLine()`, `readLine()` | Use the underlying serial interface |

### Data types

ChaparLink supports the following value categories:

- Boolean
- Integer
- Floating-point number
- String
- Byte array
- Numeric lists (integer or floating-point)

In C++, values are represented through `Data` and `Value`. In Python, native Python values are converted by the library.

### Reliable messages

Use `sendSafe()` in C++ or `send_safe()` in Python when the sender needs an acknowledgement from the receiving endpoint. A successful return indicates that the protocol acknowledgement was received; it does not guarantee that the receiving application completed its own operation.

### Large-data transfer

Use `sendBig()` / `send_big()` to transmit larger payloads in chunks. Register a matching `onBig()` / `on_big()` handler on the receiver.

On the C++ implementation, the default maximum reassembled payload size is **32 KiB** and can be changed with `maxBigSize(bytes)`. Data exceeding the configured limit is not accepted. The Python implementation has its own configurable `max_big_size` limit, which defaults to **10 MiB**.

## Main-loop and background operation

ChaparLink needs its communication-processing routine to run regularly:

- In an Arduino sketch, call `uart.update()` from `loop()`.
- On Linux, call `update()` regularly or use `start_background()`.
- In C++, `startBackground()` starts the library's background task/thread; stop it with `stopBackground()`.

Avoid long blocking delays in a manually managed loop. If the update routine is not serviced regularly, incoming messages and connection-state detection may be delayed.

When callbacks execute in a background context, protect application data that is shared with other tasks or threads. Do not assume that callback code is automatically synchronized with the rest of your application.

## Payload limits

| Item | Limit |
|---|---:|
| Message name | 1–32 bytes |
| Regular protocol payload | Up to 512 bytes |
| C++ reassembled large payload | 32 KiB by default |
| Python reassembled large payload | 10 MiB by default |

The effective application payload can be smaller than the protocol-frame limit because message names and protocol metadata also occupy space.

## Troubleshooting

**The library does not appear in Arduino IDE's Include Library menu**

- Confirm that the ZIP was installed through **Sketch → Include Library → Add .ZIP Library…**
- Check that the installed folder contains `library.properties` at its top level.
- Confirm that the selected board is an ESP32 board. The library metadata currently declares `architectures=esp32`.
- Restart Arduino IDE and check the library list again.

**The sketch cannot find `ChaparLink.h`**

- Verify that the library is installed in the active sketchbook's `libraries` directory.
- Check that the folder is not nested inside an extra directory.
- Confirm that the public header exists at `src/ChaparLink.h`.

**The Linux application cannot open the serial port**

- Check the device name with `ls /dev/ttyUSB*`, `ls /dev/ttyACM*`, or the platform's UART device path.
- Check user permissions and whether another process is using the port.
- Verify that the selected UART is enabled and is not reserved by a console service.

**The devices do not communicate**

- Cross TX and RX, and connect GND.
- Verify voltage levels and use the correct level converter where necessary.
- Match baud rate and serial settings on both endpoints.
- Confirm that both devices are running compatible ChaparLink implementations.
- Make sure the update loop or background worker is running.

## Repository layout

```text
ChaparLink/
├── examples/
│   └── esp32_arduino/
├── python/
│   └── chaparlink.py
├── src/
│   ├── ChaparLink.h
│   ├── Chapar.h
│   ├── Chapar.cpp
│   ├── Data.h
│   ├── Value.h
│   └── internal/
├── tests/
├── CMakeLists.txt
├── library.properties
├── LICENSE
└── README.md
```

## Running tests

Run the Python test suite from the repository root:

```bash
python3 tests/test_chapar.py
```

The native C++ build configuration is provided through `CMakeLists.txt`. Consult that file for the current build targets and dependencies.

## Limitations and security

- ChaparLink provides serial communication, not encryption or authentication.
- Do not treat an incoming message as trusted input. Validate values before using them to control hardware or perform privileged operations.
- UART is a point-to-point electrical interface; longer distances and electrically noisy environments may require suitable transceivers and protection.
- Reliable-send acknowledgement confirms protocol-level receipt, not application-level execution.
- The raw line-I/O helpers are separate from the framed ChaparLink protocol. Do not interleave raw serial text with protocol frames on the same UART stream.

## Contributing

Bug reports, feature requests, and pull requests are welcome. When reporting an issue, include:

- The board or host platform and operating-system version.
- The Arduino-ESP32 core or Python version, as applicable.
- The serial interface and baud rate.
- A minimal code example and the complete error output.

## License

ChaparLink is distributed under the license included in this repository. See [LICENSE](LICENSE) for the full terms.

---

**Repository:** https://github.com/IRP-Team/ChaparLink
