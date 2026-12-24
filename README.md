<!-- ChaparLink bilingual documentation: فارسی + English -->

<div align="center">

# ChaparLink | چاپار

### ارتباط سریال پیام‌محور برای سیستم‌های تعبیه‌شده
### Message-oriented UART communication for embedded systems

[![Platform](https://img.shields.io/badge/platform-ESP32%20%7C%20Linux-blue)](https://github.com/IRP-Team/ChaparLink)
[![Languages](https://img.shields.io/badge/languages-C%2B%2B%20%7C%20Python-orange)](https://github.com/IRP-Team/ChaparLink)
[![Interface](https://img.shields.io/badge/interface-UART-lightgrey)](https://github.com/IRP-Team/ChaparLink)
[![License](https://img.shields.io/badge/license-see%20LICENSE-green)](LICENSE)

**[فارسی](#-معرفی-فارسی) · [English](#-overview-english) · [نصب / Installation](#-نصب--installation) · [شروع سریع / Quick start](#-شروع-سریع--quick-start)**

</div>

---

## 🇮🇷 معرفی | فارسی

**ChaparLink** کتابخانه‌ای برای برقراری ارتباط سریال مبتنی بر پیام (Message-Oriented UART) میان میکروکنترلرها و رایانه‌های مبتنی بر لینوکس است. این کتابخانه جزئیات پردازش جریان خام سریال، قاب‌بندی پیام‌ها و تبدیل داده‌ها را مدیریت می‌کند تا توسعه‌دهنده بتواند به‌جای کار با بایت‌های خام، داده‌ها را با نام و نوع مشخص ارسال و دریافت کند.

این پروژه دو پیاده‌سازی اصلی دارد:

- **C++ برای ESP32** با فریم‌ورک Arduino
- **Python برای میزبان‌های Linux** مانند Raspberry Pi و NVIDIA Jetson

### قابلیت‌ها

| قابلیت | توضیح |
|---|---|
| پیام‌های نام‌گذاری‌شده | ارسال داده با شناسه‌هایی مانند temperature و motor_speed |
| داده‌های نوع‌دار | Boolean، عدد صحیح، اعشاری، رشته، بایت و لیست عددی |
| دریافت رویدادمحور | تعریف Callback برای پیام مشخص یا همه پیام‌ها |
| ارسال تأییدشونده | دریافت ACK در سطح پروتکل |
| انتقال داده حجیم | تقسیم داده به قطعات و بازسازی در سمت گیرنده |
| درخواست و پاسخ | فراخوانی توابع ثبت‌شده روی دستگاه مقابل |
| تشخیص اتصال | Heartbeat و رویدادهای اتصال و قطع اتصال |
| اجرای پس‌زمینه | پردازش ارتباط در Task یا Thread پس‌زمینه |
| زمان‌بندی | اجرای دوره‌ای توابع با every() |
| عیب‌یابی | مشاهده وضعیت ارتباط و آمار پروتکل در پیاده‌سازی C++ |
| ارتباط سریال خام | توابع خطی برای تجهیزاتی مانند GPS و مودم؛ جدا از ترافیک پروتکل |

### پلتفرم‌های پشتیبانی‌شده

| بخش | پلتفرم | زبان |
|---|---|---|
| کتابخانه تعبیه‌شده | ESP32 با Arduino Framework | C++ |
| کتابخانه میزبان | Linux، از جمله Raspberry Pi و Jetson | Python 3 |
| درایور بومی | Linux | C++ |

> **توجه:** در فایل library.properties معماری کتابخانه Arduino برابر esp32 تعریف شده است؛ بنابراین این کتابخانه به‌عنوان کتابخانه عمومی برای بردهایی مانند Arduino Uno یا SAMD معرفی نمی‌شود.

### معماری ارتباط

در یک کاربرد معمول، ESP32 و رایانه لینوکسی از طریق UART با یکدیگر تبادل داده می‌کنند. هر سمت می‌تواند هم فرستنده و هم گیرنده باشد.

~~~mermaid
flowchart LR
    A["ESP32<br/>ChaparLink · C++"] <-->|"UART · TX / RX / GND"| B["Linux Host<br/>ChaparLink · Python"]
    A --> C["Sensors / Actuators"]
    B --> D["Application / Robotics / UI"]
~~~

ChaparLink قاب‌بندی پیام، رمزگشایی، تبدیل نوع داده، ACK، Heartbeat و فراخوانی Callbackها را مدیریت می‌کند. هر دو سمت باید از پیاده‌سازی‌های سازگار و تنظیمات سریال یکسان استفاده کنند.

---

## 🇬🇧 Overview | English

**ChaparLink** is a message-oriented UART communication library for exchanging structured data between embedded devices and Linux-based computers. It abstracts common serial-communication tasks—such as frame handling, message decoding, data conversion, acknowledgements, and callback dispatch—so applications can work with named values instead of raw byte streams.

The project currently provides:

- **C++ for ESP32** using the Arduino framework.
- **Python for Linux hosts**, including Raspberry Pi and NVIDIA Jetson.

### Key features

- **Named messages:** exchange values using identifiers such as temperature and motor_speed.
- **Typed values:** booleans, integers, floating-point numbers, strings, byte arrays, and numeric lists.
- **Event-driven reception:** register callbacks for specific message names or all incoming messages.
- **Acknowledged transmission:** request a protocol-level ACK.
- **Large-payload transfer:** split data into chunks and reassemble it on the receiving side.
- **Request/response:** expose named functions on one endpoint and call them from the other.
- **Connection monitoring:** heartbeat-based connection and disconnection events.
- **Background processing:** run communication handling in a task or thread.
- **Periodic callbacks:** schedule recurring functions with every().
- **Diagnostics:** inspect traffic and protocol statistics in the C++ implementation.
- **Raw serial helpers:** line-oriented I/O for GPS receivers and modems. Raw I/O must remain separate from ChaparLink protocol traffic on the same UART stream.

### Platform support

| Component | Platform | Language |
|---|---|---|
| Embedded library | ESP32 with Arduino framework | C++ |
| Host library | Linux, including Raspberry Pi and Jetson | Python 3 |
| Native driver | Linux | C++ |

> **Note:** The Arduino metadata declares architectures=esp32. ChaparLink is not advertised as a generic library for AVR, SAMD, or every Arduino-compatible board.

### Communication architecture

In a typical setup, an ESP32 and a Linux computer exchange messages over UART. Either endpoint can transmit and receive.

~~~mermaid
flowchart LR
    A["ESP32<br/>ChaparLink · C++"] <-->|"UART · TX / RX / GND"| B["Linux Host<br/>ChaparLink · Python"]
    A --> C["Sensors / Actuators"]
    B --> D["Application / Robotics / UI"]
~~~

ChaparLink handles message framing, decoding, type conversion, acknowledgements, heartbeat traffic, and callback dispatch. Both endpoints must use compatible implementations and matching serial settings.

---

## 🔌 سیم‌کشی | Hardware connection

برای اتصال مستقیم UART، پایه TX هر دستگاه را به RX دستگاه مقابل و پایه‌های GND را به یکدیگر متصل کنید.

For a direct UART connection, connect each device's TX to the other device's RX, and connect the grounds.

| ESP32 | مبدل UART / Linux Host |
|---|---|
| TX | RX |
| RX | TX |
| GND | GND |

<details>
<summary><strong>نکات الکتریکی و ایمنی اتصال | Electrical notes</strong></summary>

- از UART با سطح منطقی **3.3V TTL** برای اتصال مستقیم به GPIOهای ESP32 استفاده کنید.
- سیگنال منطقی 5V را مستقیماً به GPIOهای ESP32 متصل نکنید.
- سطح ولتاژ RS-232 با UART منطقی TTL یکسان نیست؛ برای اتصال آن‌ها از مبدل مناسب استفاده کنید.
- نرخ Baud و سایر تنظیمات سریال دو سمت باید یکسان باشند.
- در صورت نیاز از مبدل USB-to-UART سازگار با سطح ولتاژ دستگاه استفاده کنید.

- Use **3.3V TTL UART** for direct ESP32 GPIO connections.
- Never apply 5V logic directly to ESP32 GPIO pins.
- RS-232 voltage levels are not TTL UART levels; use a suitable transceiver.
- Match the baud rate and serial configuration on both endpoints.
- Use a compatible USB-to-UART adapter when required.

</details>

### تنظیمات میزبان لینوکسی | Linux host setup

**Raspberry Pi**

~~~bash
sudo raspi-config
~~~

در بخش **Interface Options → Serial Port**، کنسول ورود از طریق سریال را غیرفعال و سخت‌افزار UART را فعال کنید. نام گزینه‌ها ممکن است با نسخه سیستم‌عامل تفاوت داشته باشد.

Use raspi-config to disable the serial login shell and enable the UART hardware. Menu labels may vary by OS release.

**NVIDIA Jetson**

اگر UART موردنظر توسط سرویس nvgetty اشغال شده است، ابتدا مطمئن شوید این سرویس برای کاربرد شما ضروری نیست؛ سپس در صورت نیاز آن را غیرفعال کنید:

~~~bash
sudo systemctl disable --now nvgetty
~~~

If the target UART is managed by nvgetty, verify that the service is not needed before disabling it.

**دسترسی به پورت سریال | Serial permissions**

در توزیع‌هایی که از گروه dialout استفاده می‌کنند:

~~~bash
sudo usermod -aG dialout $USER
~~~

برای اعمال تغییر، یک‌بار خارج و دوباره وارد حساب کاربری شوید. نام گروه دسترسی ممکن است در توزیع‌های مختلف متفاوت باشد.

On distributions using the dialout group, add your user with the command above, then log out and back in. The device group may differ across distributions.

---

## 📦 نصب | Installation

### Arduino IDE — ESP32

1. مخزن را به‌صورت ZIP از GitHub دریافت کنید.
2. در Arduino IDE مسیر **Sketch → Include Library → Add .ZIP Library…** را انتخاب کنید.
3. فایل ZIP دانلودشده را انتخاب کنید.
4. اگر کتابخانه در فهرست ظاهر نشد، Arduino IDE را ببندید و دوباره اجرا کنید.
5. در برنامه خود هدر عمومی را اضافه کنید:

~~~cpp
#include <ChaparLink.h>
~~~

فایل ورودی عمومی کتابخانه در مسیر src/ChaparLink.h قرار دارد. در نصب دستی، پوشه کتابخانه باید مستقیماً در مسیر libraries مربوط به Sketchbook قرار بگیرد و فایل library.properties باید در ریشه پوشه ChaparLink باشد.

**Arduino IDE installation:**

1. Download the repository as a ZIP archive.
2. Select **Sketch → Include Library → Add .ZIP Library…**
3. Choose the downloaded archive.
4. Restart the IDE if the library does not appear.
5. Include the public header:

~~~cpp
#include <ChaparLink.h>
~~~

The public entry point is src/ChaparLink.h. For a manual installation, place the library folder directly inside your Sketchbook's libraries directory. The library.properties file must be at the root of the ChaparLink folder.

### Python — Linux

ابتدا وابستگی ارتباط سریال را نصب کنید:

~~~bash
python3 -m pip install pyserial
~~~

سپس مخزن را دریافت کنید:

~~~bash
git clone https://github.com/IRP-Team/ChaparLink.git
cd ChaparLink
~~~

پیاده‌سازی Python در مسیر python/chaparlink.py قرار دارد. پوشه python را به مسیر import برنامه اضافه کنید یا برنامه را از همان پوشه اجرا کنید.

Install the serial dependency and clone the repository:

~~~bash
python3 -m pip install pyserial
git clone https://github.com/IRP-Team/ChaparLink.git
cd ChaparLink/python
~~~

The Python implementation is located at python/chaparlink.py. Run your application from that directory or add it to your Python import path.

---

## 🚀 شروع سریع | Quick start

مثال زیر یک ارتباط دوطرفه ساده را نشان می‌دهد: ESP32 مقدار دما را ارسال می‌کند، فرمان LED را دریافت می‌کند و زمان روشن‌بودن خود را به‌صورت یک تابع راه دور ارائه می‌دهد.

The following example demonstrates two-way communication: the ESP32 periodically sends a temperature value, receives an LED command, and exposes its uptime as a remotely callable function.

### ESP32 — C++

~~~cpp
#include <ChaparLink.h>

Chapar uart;

void setup() {
  Serial.begin(115200);
  pinMode(2, OUTPUT);

  // ترتیب آرگومان‌ها: RX، TX، Baud rate
  // Argument order: RX pin, TX pin, baud rate
  if (!uart.begin(16, 17, 115200)) {
    Serial.println("UART initialization failed");
    return;
  }

  // دریافت فرمان LED از میزبان | Receive an LED command
  uart.on("led", [](const Value& value) {
    digitalWrite(2, value.toBool() ? HIGH : LOW);
  });

  // ارائه تابع uptime به دستگاه مقابل | Expose a remote function
  uart.answer("uptime", [](const Value&) -> Data {
    return millis() / 1000;
  });

  // ارسال دما در هر ثانیه | Send temperature every second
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
  // پردازش پیام‌ها، heartbeat و وظایف زمان‌بندی‌شده
  // Process messages, heartbeat, and scheduled tasks
  uart.update();
}
~~~

### Linux Host — Python

فایل زیر را با نام host.py در پوشه python ذخیره کنید. نام پورت را متناسب با سیستم خود تغییر دهید.

Save this as host.py in the python directory. Change the serial device path to match your system.

~~~python
from chaparlink import Chapar
import time

uart = Chapar("/dev/ttyUSB0", speed=115200)

@uart.on("temperature")
def handle_temperature(value):
    print(f"Temperature: {value}")

@uart.answer("host_name")
def get_host_name(_argument):
    return "Linux host"

try:
    uart.start_background()

    # ارسال فرمان به ESP32 | Send a command to the ESP32
    uart.send("led", True)

    # درخواست مقدار از تابع ثبت‌شده روی ESP32
    # Request a value from the function registered on the ESP32
    uptime = uart.ask("uptime", True, timeout=1.0)
    print("ESP32 uptime:", uptime)

    while True:
        time.sleep(1)

except KeyboardInterrupt:
    pass
finally:
    uart.close()
~~~

در Python می‌توانید Handlerها و توابع پاسخ را با Decorator یا با ارسال مستقیم تابع ثبت کنید.

In Python, handlers and answer functions can be registered using decorators or by passing a function directly.

---

## 🧭 مرجع API | API reference

نام متدها در دو پیاده‌سازی تا حد امکان مشابه نگه داشته شده‌اند؛ بااین‌حال امضا و نوع آرگومان‌ها ممکن است متفاوت باشد. برای جزئیات دقیق به فایل‌های هدر C++ و سورس Python مراجعه کنید.

The APIs follow similar naming conventions across languages, but signatures and argument types may differ. Refer to the C++ headers and Python source for exact definitions.

| عملکرد / Capability | C++ | Python |
|---|---|---|
| راه‌اندازی / Initialize | begin(...) | Chapar(port, speed=...) |
| پردازش / Process | update(), run() | update(), run() |
| اجرای پس‌زمینه / Background | startBackground(), stopBackground() | start_background(), stop_background() |
| ارسال مقدار / Send | send(name, data) | send(name, value) |
| ارسال با تأیید / Acknowledged send | sendSafe(name, data) | send_safe(name, value) |
| ارسال لیست / Send list | sendList(name, items, count) | send(name, list_value) |
| ارسال داده حجیم / Large data | sendBig(name, data, size) | send_big(name, data) |
| دریافت پیام / Receive | on(name, handler) | on(name, handler) |
| دریافت همه پیام‌ها / Receive any | onAny(handler) | on_any(handler) |
| دریافت داده حجیم / Receive large data | onBig(name, handler) | on_big(name, handler) |
| آخرین مقدار / Latest value | get(name) | get(name) |
| ثبت تابع پاسخ / Register answer | answer(name, function) | answer(name, function) |
| درخواست راه دور / Remote request | ask(name, argument, timeout) | ask(name, argument, timeout) |
| اجرای دوره‌ای / Periodic task | every(milliseconds, function) | every(seconds, function) |
| وضعیت اتصال / Connection state | isConnected() | is_connected() |
| رویدادهای اتصال / Connection events | onConnect(), onDisconnect() | on_connect(), on_disconnect() |
| مشاهده ترافیک / Traffic callback | onTraffic(handler) | on_traffic(handler) |
| ارتباط خطی خام / Raw line I/O | writeLine(), readLine() | رابط سریال زیرین / Underlying serial interface |

### انواع داده | Data types

- Boolean — مقدار درست یا نادرست
- Integer — عدد صحیح
- Float — عدد اعشاری
- String — رشته متنی
- Bytes — آرایه بایت
- Numeric lists — فهرست اعداد صحیح یا اعشاری

C++ از کلاس‌های Data و Value برای نمایش داده استفاده می‌کند. در Python، مقادیر بومی این زبان توسط کتابخانه تبدیل می‌شوند.

The C++ implementation uses Data and Value. The Python implementation converts native Python values.

### ارسال تأییدشونده | Reliable transmission

در C++ از sendSafe() و در Python از send_safe() استفاده کنید. موفقیت این توابع به معنی دریافت ACK در سطح پروتکل است؛ نه لزوماً اجرای موفق عملیات در برنامه مقصد.

Use sendSafe() in C++ or send_safe() in Python when an acknowledgement is required. A successful return indicates protocol-level acknowledgement, not necessarily successful execution of the receiving application's logic.

### انتقال داده حجیم | Large-payload transfer

برای انتقال داده‌های بزرگ از sendBig() یا send_big() استفاده کنید و در سمت گیرنده Handler متناظر onBig() یا on_big() را ثبت کنید.

Use sendBig() or send_big() to transfer larger payloads in chunks. Register the matching onBig() or on_big() handler on the receiving endpoint.

- سقف پیش‌فرض بازسازی داده در C++ برابر **32 KiB** است و با maxBigSize(bytes) قابل تغییر است.
- سقف پیش‌فرض Python برابر **10 MiB** است و از طریق ویژگی max_big_size قابل تنظیم است.

- The default C++ reassembly limit is **32 KiB**, configurable with maxBigSize(bytes).
- The Python default is **10 MiB**, configurable through max_big_size.

---

## ⚙️ حلقه اصلی و اجرای پس‌زمینه | Main loop and background operation

پردازش ارتباط باید به‌طور منظم اجرا شود:

- در Arduino، متد uart.update() را در loop() فراخوانی کنید.
- در Linux، متد update() را مرتب اجرا کنید یا از start_background() استفاده کنید.
- در C++، برای اجرای پس‌زمینه از startBackground() و برای توقف آن از stopBackground() استفاده کنید.

Communication processing must be serviced regularly:

- In Arduino, call uart.update() from loop().
- On Linux, call update() regularly or use start_background().
- In C++, use startBackground() and stopBackground() to manage background processing.

از تأخیرهای طولانی و عملیات مسدودکننده در حلقه‌ای که update() را اجرا می‌کند پرهیز کنید. اگر Callbackها در Task یا Thread پس‌زمینه اجرا می‌شوند، از داده‌های مشترک میان Threadها به‌درستی محافظت کنید.

Avoid long blocking delays in a manually serviced loop. If callbacks run in a background task or thread, protect data shared with other tasks or threads.

---

## 📏 محدودیت‌ها | Payload limits

| مورد / Item | مقدار / Limit |
|---|---:|
| طول نام پیام / Message name | 1–32 bytes |
| Payload معمولی / Regular protocol payload | حداکثر / Up to 512 bytes |
| بازسازی داده حجیم در C++ / C++ reassembly | 32 KiB پیش‌فرض / default |
| بازسازی داده حجیم در Python / Python reassembly | 10 MiB پیش‌فرض / default |

به‌دلیل وجود نام پیام و سربار پروتکل، ظرفیت واقعی داده کاربردی می‌تواند کمتر از حداکثر اندازه Payload باشد.

The effective application data size may be smaller than the protocol payload limit because message names and protocol metadata also consume space.

---

## 🛠️ عیب‌یابی | Troubleshooting

<details>
<summary><strong>کتابخانه در Include Library نمایش داده نمی‌شود | Library does not appear in Include Library</strong></summary>

- نصب ZIP را از مسیر **Sketch → Include Library → Add .ZIP Library…** انجام دهید.
- مطمئن شوید فایل library.properties مستقیماً در ریشه پوشه کتابخانه قرار دارد.
- برد انتخاب‌شده باید ESP32 باشد؛ معماری اعلام‌شده در metadata برابر esp32 است.
- Arduino IDE را مجدداً اجرا کنید.

- Install the ZIP through **Sketch → Include Library → Add .ZIP Library…**.
- Ensure library.properties is at the library folder's root.
- Select an ESP32 board; the metadata declares architectures=esp32.
- Restart Arduino IDE.

</details>

<details>
<summary><strong>هدر ChaparLink.h پیدا نمی‌شود | Cannot find ChaparLink.h</strong></summary>

- مسیر libraries مربوط به Sketchbook فعال را بررسی کنید.
- از ایجاد پوشه تو در توی اضافی جلوگیری کنید.
- وجود فایل src/ChaparLink.h را بررسی کنید.

- Check the active Sketchbook's libraries directory.
- Make sure the library is not nested inside an extra folder.
- Verify that src/ChaparLink.h exists.

</details>

<details>
<summary><strong>پورت سریال باز نمی‌شود | Cannot open serial port</strong></summary>

- نام دستگاه را با دستورهایی مانند ls /dev/ttyUSB* یا ls /dev/ttyACM* بررسی کنید.
- مجوزهای کاربر و اشغال نبودن پورت توسط برنامه دیگر را بررسی کنید.
- مطمئن شوید UART فعال است و توسط کنسول سیستم اشغال نشده است.

- Check the device path using commands such as ls /dev/ttyUSB* or ls /dev/ttyACM*.
- Check user permissions and ensure no other process owns the port.
- Verify that the UART is enabled and not reserved by a system console.

</details>

<details>
<summary><strong>دو دستگاه با هم ارتباط برقرار نمی‌کنند | Devices cannot communicate</strong></summary>

- TX و RX را به‌صورت ضربدری متصل کنید و GND مشترک داشته باشید.
- سطح ولتاژ و نیاز به مبدل را بررسی کنید.
- Baud rate و تنظیمات سریال دو سمت را یکسان کنید.
- از سازگاری نسخه‌های پروتکل مطمئن شوید.
- بررسی کنید حلقه update() یا پردازش پس‌زمینه فعال باشد.

- Cross TX and RX and connect a common ground.
- Verify voltage levels and any required level conversion.
- Match baud rate and serial settings.
- Ensure both endpoints use compatible protocol implementations.
- Confirm that update() or background processing is running.

</details>

---

## 📁 ساختار مخزن | Repository structure

~~~text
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
~~~

## 🧪 اجرای تست‌ها | Running tests

از ریشه مخزن، تست‌های Python را اجرا کنید:

Run the Python test suite from the repository root:

~~~bash
python3 tests/test_chapar.py
~~~

پیکربندی ساخت C++ بومی نیز در CMakeLists.txt قرار دارد. برای مشاهده Targetها و وابستگی‌های فعلی، همان فایل را بررسی کنید.

The native C++ build configuration is provided in CMakeLists.txt. Refer to that file for the current targets and dependencies.

---

## 🔐 محدودیت‌ها و امنیت | Limitations and security

- ChaparLink ارتباط سریال فراهم می‌کند و **رمزنگاری یا احراز هویت ندارد**.
- پیام ورودی را قابل‌اعتماد فرض نکنید؛ پیش از کنترل سخت‌افزار یا اجرای عملیات حساس، داده‌ها را اعتبارسنجی کنید.
- UART یک رابط الکتریکی نقطه‌به‌نقطه است. برای فاصله زیاد یا محیط پرنویز ممکن است به ترنسیور و حفاظت الکتریکی مناسب نیاز باشد.
- ACK فقط دریافت پیام در سطح پروتکل را تأیید می‌کند، نه تکمیل عملیات برنامه مقصد را.
- توابع ارتباط خام و پروتکل ChaparLink را هم‌زمان روی یک جریان سریال ترکیب نکنید.

- ChaparLink provides serial communication; it does **not** provide encryption or authentication.
- Treat incoming messages as untrusted input. Validate data before controlling hardware or performing sensitive operations.
- UART is a point-to-point electrical interface. Long distances or noisy environments may require suitable transceivers and protection.
- An ACK confirms protocol-level receipt, not completion of the remote application's operation.
- Do not mix raw serial I/O with ChaparLink protocol frames on the same stream.

---

## 🤝 مشارکت | Contributing

گزارش باگ، پیشنهاد قابلیت و Pull Request استقبال می‌شود. برای گزارش مشکل، لطفاً این اطلاعات را ارائه کنید:

Bug reports, feature requests, and pull requests are welcome. When reporting an issue, please include:

- مدل برد یا پلتفرم میزبان و نسخه سیستم‌عامل / Board or host platform and OS version
- نسخه Arduino-ESP32 Core یا Python / Arduino-ESP32 core or Python version
- رابط سریال و Baud rate / Serial interface and baud rate
- نمونه کد حداقلی و متن کامل خطا / Minimal reproducer and complete error output

## 📄 مجوز | License

این پروژه تحت مجوز درج‌شده در فایل [LICENSE](LICENSE) منتشر شده است. پیش از استفاده یا توزیع مجدد، شرایط آن را مطالعه کنید.

This project is distributed under the license included in the repository. Read [LICENSE](LICENSE) for the applicable terms before using or redistributing the project.

---

<div align="center">

**ChaparLink — ساده‌سازی ارتباط میان دنیای Embedded و Linux**

**Bridging embedded devices and Linux, one message at a time.**

[GitHub Repository](https://github.com/IRP-Team/ChaparLink) · [Report an Issue](https://github.com/IRP-Team/ChaparLink/issues)

</div>
