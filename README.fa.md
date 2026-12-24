<div dir="rtl">

<div align="center">

# 📮 ChaparLink · چاپار

**ارسال داده‌ی نام‌دار و نوع‌دار روی UART، بدون درگیر شدن با بایت‌ها**

![Version](https://img.shields.io/badge/version-1.1.0-blue) ![Arduino](https://img.shields.io/badge/Arduino-AVR%20%7C%20ESP32-00979D) ![Linux](https://img.shields.io/badge/Linux-Raspberry%20Pi%20%7C%20Jetson-orange) ![License](https://img.shields.io/badge/license-MIT-green)

[English](README.md) · **فارسی**

</div>

---

ChaparLink میکروکنترلرها و رایانه‌های لینوکسی را با سیم سریال به هم وصل می‌کند. هر پیام قاب‌بندی (COBS) و بررسی (CRC16) می‌شود و می‌تواند تأیید دریافت داشته باشد. «چاپار» پیک ایران باستان بود.

## ✨ قابلیت‌ها

- **ارسال با یک خط:** `uart.send("temp", 23.5)`
- **نوع همراه داده می‌رود:** bool، int، float، متن، لیست و بایت
- **مطمئن:** CRC، تأیید دریافت، تلاش مجدد، حذف تکراری و وضعیت اتصال
- **یک پروتکل** در C++ و پایتون

## 📦 نصب

### Arduino IDE
از GitHub گزینه‌ی **Code → Download ZIP** و سپس در Arduino IDE گزینه‌ی **Sketch → Include Library → Add .ZIP Library**.

### Linux
```bash
# Python only
pip install "git+https://github.com/IRP-team/ChaparLink.git#subdirectory=python"

# C++ and Python (Raspberry Pi, Jetson, Debian, Ubuntu)
curl -fsSL https://raw.githubusercontent.com/IRP-team/ChaparLink/main/install.sh | sh
```

در نسخه‌های جدید Raspberry Pi OS دستور `pip` را داخل virtualenv اجرا کنید. اسکریپت نصب آن را در `~/.chaparlink` می‌سازد.

### CMake
```cmake
find_package(ChaparLink REQUIRED)
target_link_libraries(my_app chaparlink)
```

## 🚀 شروع سریع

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

## 🔌 سیم‌کشی

| A | B |
|---|---|
| TX | RX |
| RX | TX |
| GND | GND |

> ⚠️ **بردهای Uno، Nano و Mega پنج‌ولتی‌اند.** بین TX آن‌ها و RX برد ESP32، رزبری‌پای یا جتسون مبدل سطح یا مقسم ولتاژ بگذارید. برای RS-232 مبدل لازم است.

- **رزبری‌پای:** `sudo raspi-config` ← Serial Port ← کنسول **خیر**، سخت‌افزار **بله**
- **جتسون:** `sudo systemctl disable --now nvgetty`
- **دسترسی:** `sudo usermod -aG dialout $USER` و ورود دوباره

## 🧩 دستورها

| کار | C++ | پایتون | برد کوچک |
|---|---|---|:---:|
| ارسال | `send` | `send` | ✅ |
| ارسال با تأیید | `sendSafe` | `send_safe` | ✅ |
| دریافت | `on`, `onAny` | `on`, `on_any` | ✅ |
| اتصال | `isConnected` | `is_connected` | ✅ |
| لیست | `sendList` | `send` | فقط دریافت |
| داده‌ی بزرگ | `sendBig`, `onBig` | `send_big`, `on_big` | – |
| پرسش و پاسخ | `ask`, `answer` | `ask`, `answer` | – |
| آخرین مقدار، زمان‌بندی | `get`, `every` | `get`, `every` | – |
| اجرای پس‌زمینه | `startBackground` | `start_background` | – |

## 🖥️ پلتفرم‌ها

| پلتفرم | وضعیت |
|---|---|
| Uno، Mega، Leonardo | کامپایل می‌شود (نسخه‌ی کوچک) |
| ESP32 (هسته‌ی 2.0.9) | کامپایل می‌شود (همه‌ی امکانات) |
| SAMD، RP2040، ESP8266، STM32 و بقیه | نسخه‌ی کوچک، **هنوز بررسی نشده** |
| لینوکس، C++ و پایتون | روی پورت مجازی تست شده |

هنوز روی سخت‌افزار واقعی تست نشده است.

## 📏 محدودیت‌ها

- اندازه‌ی پیام همراه نام: 512 بایت (ESP32 و لینوکس)، 256 (بردهای 32 بیتی دیگر)، **64 روی AVR**. به بردهای کوچک فقط پیام کوتاه بفرستید.
- بردهای کوچک: عدد 32 بیتی و حداکثر 6 تابع `on`.
- داخل تابع دریافت از `sendSafe`، `ask` و `sendBig` استفاده نکنید.
- رمزنگاری ندارد.

## 🧪 تست

```bash
python3 tests/test_chapar.py
python3 tests/test_lite.py
```

MIT © IRP Team · shantiya amiri

</div>
