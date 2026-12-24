<div dir="rtl">

<div align="center">

# 📮 ChaparLink · چاپار

**ارسال پیام‌های نام‌دار و نوع‌دار روی UART، بدون پردازش دستی بایت‌ها**

[![Version](https://img.shields.io/badge/version-2.0.0-blue)](https://github.com/IRP-Team/ChaparLink)
[![Arduino](https://img.shields.io/badge/Arduino-ESP32%20%7C%20Lite-00979D)](https://github.com/IRP-Team/ChaparLink)
[![Linux](https://img.shields.io/badge/Linux-C%2B%2B%20%7C%20Python-orange)](https://github.com/IRP-Team/ChaparLink)
[![License](https://img.shields.io/badge/license-MIT-green)](LICENSE)

[English](README.md) · **فارسی** · [راهنمای فنی کامل](docs/GETTING_STARTED.md)

</div>

---

ChaparLink میکروکنترلرها و رایانه‌های لینوکسی را از طریق UART به یکدیگر متصل می‌کند. برنامه‌ها به‌جای پردازش دستی جریان بایت، مقادیر نام‌داری مانند `temperature` یا `motor_rpm` را ارسال و دریافت می‌کنند.

پیاده‌سازی‌های C++ و Python از پروتکل مشترکی با **قاب‌بندی COBS**، **CRC16**، پیام‌های Heartbeat و تأیید دریافت اختیاری همراه با تلاش مجدد استفاده می‌کنند.

> **امنیت:** ChaparLink رمزنگاری یا احراز هویت دستگاه مقابل را فراهم نمی‌کند. CRC16 فقط خرابی تصادفی داده در مسیر انتقال را تشخیص می‌دهد و قابلیت امنیتی رمزنگاری‌شده نیست.

## ✨ قابلیت‌ها

- ارسال پیام‌های نام‌دار و نوع‌دار: Boolean، عدد صحیح، اعشاری، رشته، بایت و لیست عددی
- دریافت رویدادمحور با Callback و دسترسی به آخرین مقدار
- تأیید دریافت در سطح پروتکل و تلاش مجدد با `sendSafe` / `send_safe`
- قطعه‌بندی و بازسازی داده حجیم در نسخه کامل C++ و Python
- درخواست و پاسخ با `ask` / `answer` در پیاده‌سازی‌های کامل
- تشخیص اتصال بر اساس Heartbeat
- پردازش دستی یا اجرای پس‌زمینه در Task/Thread
- نسخه کم‌حافظه Arduino برای بردهای غیر ESP32

## 🧭 پیاده‌سازی‌ها

| هدف | پیاده‌سازی | امکانات |
|---|---|---|
| ESP32 با Arduino | نسخه کامل C++ | API کامل |
| Linux با C++ | نسخه کامل C++ | API کامل |
| Linux با Python | Python 3 | API کامل Python |
| Arduino غیر ESP32 | ChaparLite | API محدود؛ جزئیات در راهنما |

هدر ورودی Arduino در زمان کامپایل پیاده‌سازی مناسب را انتخاب می‌کند. مقدار `architectures=*` در metadata کتابخانه فقط به معنی قابل‌شناسایی بودن بسته برای معماری‌های مختلف Arduino است؛ نه یکسان بودن امکانات تمام بردها.

### وضعیت اعتبارسنجی

- `tests/test_chapar.py`: آزمون ارتباط Python و C++ روی پورت‌های مجازی Linux (PTY).
- `tests/test_lite.py`: آزمون پروتکل Lite با Arduino Stream ساختگی در محیط میزبان.
- این تست‌ها معادل اعتبارسنجی الکتریکی یا آزمون روی برد واقعی نیستند.
- پروژه وضعیت کامپایل با ESP32 Arduino Core نسخه 2.0.9 را گزارش کرده است. سایر ترکیب‌های برد و Core را تا زمان آزمون با ابزار واقعی، تأییدنشده در نظر بگیرید.

## 📦 نصب

### Arduino IDE

1. در GitHub از مسیر **Code → Download ZIP** فایل ZIP مخزن را دریافت کنید.
2. در Arduino IDE مسیر **Sketch → Include Library → Add .ZIP Library…** را انتخاب کنید.
3. فایل ZIP را انتخاب و در برنامه از هدر زیر استفاده کنید:

```cpp
#include <ChaparLink.h>
```

اگر کتابخانه در **Include Library** دیده نمی‌شود، مسیر Sketchbook فعال را بررسی کنید و مطمئن شوید فایل `library.properties` مستقیماً در `libraries/ChaparLink/` قرار دارد. راهنمای [نصب و عیب‌یابی](docs/GETTING_STARTED.md#31-arduino-ide) را ببینید.

### Python

برای دریافت شاخه توسعه 2.0.0:

```bash
python3 -m pip install "git+https://github.com/IRP-Team/ChaparLink.git@v2.0.0-dev#subdirectory=python"
```

API جدید Python شامل `send_value`، `send_reliable`، `on_receive`، `on_receive_any` و `last_received` است. نام‌های قبلی برای سازگاری حفظ شده‌اند.

```bash
python3 -m pip install "git+https://github.com/IRP-Team/ChaparLink.git#subdirectory=python"
```

### نصب‌کننده Linux برای C++ و Python

برای سیستم‌های مبتنی بر Debian مانند Raspberry Pi OS و Ubuntuهای مورد استفاده در Jetson:

```bash
git clone https://github.com/IRP-Team/ChaparLink.git
cd ChaparLink
sh install.sh
```

این اسکریپت از `apt-get` و `sudo` استفاده می‌کند، کتابخانه C++ را نصب می‌کند و محیط مجازی Python را در `~/.chaparlink` می‌سازد. پیش از اجرا، [راهنمای کامل](docs/GETTING_STARTED.md) را مطالعه کنید.

## 🚀 شروع سریع

### ESP32 با Arduino — نسخه کامل

```cpp
#include <ChaparLink.h>

Chapar uart;

void setup() {
  Serial.begin(115200); // پورت اختیاری برای گزارش خطا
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

### Arduino غیر ESP32 — نسخه Lite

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
uart.every(1.0, lambda: uart.send("led", True))  # واحد زمان در Python ثانیه است
try:
    uart.run()
finally:
    uart.close()
```

مثال‌های کامل‌تر، امضای API، سیم‌کشی، محدودیت پلتفرم‌ها و عیب‌یابی در **[راهنمای فنی دوزبانه](docs/GETTING_STARTED.md)** قرار دارند.

## 🔌 سیم‌کشی UART

| دستگاه A | دستگاه B |
|---|---|
| TX | RX |
| RX | TX |
| GND | GND |

تنظیمات سریال دو سمت باید یکسان باشد؛ مقدار پیشنهادی **115200 و 8N1** است. UART پایه‌های GPIO در ESP32، Raspberry Pi و Jetson از منطق 3.3V استفاده می‌کند. TX بردهای 5V را مستقیماً به ورودی 3.3V وصل نکنید. برای RS-232 از ترنسیور استفاده کنید.

## 📏 محدودیت‌های مهم

| محدودیت | مقدار |
|---|---:|
| طول نام پیام | 1 تا 32 بایت |
| payload پیام در ESP32 / Linux | 512 بایت |
| payload پیام در Arduino غیر ESP32 | 256 بایت |
| payload پیام در AVR | 64 بایت |
| تعداد پیش‌فرض Handler در Lite | 6 |
| سقف بازسازی داده حجیم در C++ | 32 KiB پیش‌فرض |
| سقف بازسازی داده حجیم در Python | 10 MiB پیش‌فرض |

payload پیام شامل طول نام، نام، شناسه نوع و مقدار است؛ بنابراین تمام ظرفیت برای داده کاربردی در دسترس نیست. نسخه Lite امکانات داده حجیم، درخواست/پاسخ، زمان‌بندی و اجرای پس‌زمینه را ارائه نمی‌کند. تفاوت API و محدودیت Callbackها در راهنمای فنی توضیح داده شده است.

## 🧪 تست‌ها

در Linux و با نصب Python، بسته `pyserial` و `g++`:

```bash
python3 -m pip install pyserial
python3 tests/test_chapar.py
python3 tests/test_lite.py
```

این آزمون‌ها از پورت مجازی و Stream ساختگی استفاده می‌کنند و تأییدیه سخت‌افزار واقعی محسوب نمی‌شوند.

## 📚 مستندات

- [راهنمای فنی کامل — فارسی و انگلیسی](docs/GETTING_STARTED.md)
- [English README](README.md)
- [مثال‌ها](examples/)
- [مجوز](LICENSE)

## 🤝 مشارکت

گزارش باگ و Pull Request پذیرفته می‌شود. لطفاً مدل برد/میزبان، نسخه Arduino Core یا Python، پورت سریال، Baud rate، کد حداقلی و متن کامل خطا را ضمیمه کنید.

## 📄 مجوز

MIT — جزئیات در فایل [LICENSE](LICENSE) قرار دارد.

<div align="center">

**ChaparLink — پیوندی میان دنیای سیستم‌های تعبیه‌شده و Linux**

</div>

</div>
