<div dir="rtl">

<div align="center">

# 📮 ChaparLink · چاپار

**کتابخانه ارتباط پیام‌محور از طریق UART برای میکروکنترلرها و سیستم‌های Linux**

[![Version](https://img.shields.io/badge/version-2.0.0-blue)](https://github.com/IRP-Team/ChaparLink)
[![Arduino](https://img.shields.io/badge/Arduino-ESP32%20%7C%20Lite-00979D)](https://github.com/IRP-Team/ChaparLink)
[![Linux](https://img.shields.io/badge/Linux-C%2B%2B%20%7C%20Python-orange)](https://github.com/IRP-Team/ChaparLink)
[![License](https://img.shields.io/badge/license-MIT-green)](LICENSE)

**فارسی** · [راهنمای نصب و آموزش گام‌به‌گام](docs/GETTING_STARTED.md)

</div>

---

## ChaparLink چیست؟

ChaparLink ارتباط سریال را از تبادل دستی بایت‌ها به تبادل پیام‌های نام‌دار و نوع‌دار تبدیل می‌کند. به‌جای آن‌که خودتان جریان داده را تجزیه کنید، می‌توانید مقداری مانند دمای حسگر را با یک نام ارسال کنید:

```cpp
uart.send("temperature", 24.7);
```

در سمت گیرنده، برای همان نام یک تابع دریافت‌کننده ثبت می‌کنید. پیاده‌سازی‌های کامل C++ و Python از پروتکل مشترکی با قاب‌بندی COBS، بررسی CRC16، پیام Heartbeat و تأیید دریافت اختیاری (ACK) استفاده می‌کنند.

> **توجه امنیتی:** این کتابخانه رمزنگاری یا احراز هویت دستگاه مقابل را فراهم نمی‌کند. CRC16 فقط خطاهای تصادفی انتقال را تشخیص می‌دهد.

## ✨ قابلیت‌ها

- ارسال و دریافت پیام‌های نام‌دار و نوع‌دار
- پشتیبانی از Boolean، اعداد، رشته، Bytes و لیست‌های عددی در نسخه‌های کامل
- دریافت رویدادمحور با Callback
- ارسال تأییدشده و انتظار برای ACK
- قطعه‌بندی و بازسازی داده حجیم در نسخه کامل C++ و Python
- درخواست و پاسخ با ask و answer در نسخه‌های کامل
- تشخیص وضعیت ارتباط با Heartbeat
- پردازش دستی یا اجرای پس‌زمینه در نسخه‌های کامل
- نسخه کم‌حافظه ChaparLite برای بردهای Arduino غیر ESP32

## 🧭 کدام نسخه برای من مناسب است؟

| سخت‌افزار / محیط | پیاده‌سازی |
|---|---|
| ESP32 با Arduino Core | C++ کامل |
| Arduino Uno / Nano و بردهای غیر ESP32 | ChaparLite |
| Raspberry Pi / Jetson با Linux و C++ | C++ کامل |
| Raspberry Pi / Jetson با Python | Python |

هدر عمومی Arduino بر اساس معماری انتخاب‌شده، نسخه مناسب را وارد می‌کند. وجود پشتیبانی معماری در metadata به معنی یکسان بودن امکانات همه بردها نیست.

## 📦 نصب سریع

### Arduino IDE

1. از صفحه مخزن گزینه **Code → Download ZIP** را انتخاب کنید.
2. در Arduino IDE به **Sketch → Include Library → Add .ZIP Library…** بروید.
3. فایل ZIP دانلودشده را انتخاب کنید.
4. در برنامه بنویسید:

```cpp
#include <ChaparLink.h>
```

اگر کتابخانه در فهرست Include Library دیده نمی‌شود، مسیر Sketchbook و محل قرارگیری فایل library.properties را بررسی کنید. راهنمای کامل نصب و عیب‌یابی در مستندات آمده است.

### Python در Linux

نسخه توسعه 2.0.0 را می‌توان با دستور زیر نصب کرد:

```bash
python3 -m pip install "git+https://github.com/IRP-Team/ChaparLink.git@v2.0.0-dev#subdirectory=python"
```

API جدید Python: `send_value` برای ارسال عادی، `send_reliable` برای ارسال با ACK، `on_receive` برای دریافت یک نام، `on_receive_any` برای دریافت همه پیام‌ها و `last_received` برای خواندن آخرین مقدار است. نام‌های قبلی همچنان حفظ شده‌اند.

برای نصب مستقیم:

```bash
python3 -m pip install "git+https://github.com/IRP-Team/ChaparLink.git#subdirectory=python"
```

برای سیستم‌هایی که نصب سراسری pip را محدود می‌کنند، از محیط مجازی Python استفاده کنید. دستورها در راهنمای گام‌به‌گام توضیح داده شده‌اند.

### C++ در Linux

برای سیستم‌های مبتنی بر Debian و Ubuntu، نصب‌کننده پروژه در دسترس است:

```bash
git clone https://github.com/IRP-Team/ChaparLink.git
cd ChaparLink
sh install.sh
```

این اسکریپت از apt-get و sudo استفاده می‌کند؛ پیش از اجرا، راهنمای نصب و محتوای اسکریپت را مطالعه کنید.

## 🚀 نمونه کوتاه ESP32

```cpp
#include <ChaparLink.h>

Chapar uart;

void setup() {
  Serial.begin(115200);
  pinMode(2, OUTPUT);

  // ترتیب پایه‌ها: RX، TX، baud
  uart.begin(16, 17, 115200);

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

**توضیح:** در ESP32 نسخه کامل استفاده می‌شود و باید پایه RX و TX را مشخص کنید. در Arduinoهای غیر ESP32، نسخه Lite انتخاب می‌شود و امضای begin متفاوت است.

## 🔌 سیم‌کشی UART

| دستگاه اول | دستگاه دوم |
|---|---|
| TX | RX |
| RX | TX |
| GND | GND |

تنظیم پیشنهادی **115200، 8N1** است. GPIOهای ESP32، Raspberry Pi و Jetson از منطق 3.3V استفاده می‌کنند. خروجی 5V را مستقیم به ورودی 3.3V متصل نکنید. برای RS-232 به ترنسیور مناسب نیاز است.

## 📏 محدودیت‌های مهم

| مورد | مقدار |
|---|---:|
| طول نام پیام | 1 تا 32 بایت |
| حداکثر payload در ESP32 و Linux | 512 بایت |
| حداکثر payload در Arduino غیر ESP32 | 256 بایت |
| حداکثر payload در AVR | 64 بایت |
| تعداد پیش‌فرض Handler در Lite | 6 |
| سقف پیش‌فرض بازسازی داده حجیم C++ | 32 KiB |
| سقف پیش‌فرض بازسازی داده حجیم Python | 10 MiB |

نسخه Lite امکانات داده حجیم، درخواست/پاسخ، زمان‌بندی داخلی و اجرای پس‌زمینه را ارائه نمی‌کند.

## 🧪 وضعیت تست‌ها

- tests/test_chapar.py ارتباط Python و C++ را با پورت‌های مجازی Linux (PTY) بررسی می‌کند.
- tests/test_lite.py نسخه Lite را با Arduino Stream ساختگی در محیط میزبان بررسی می‌کند.
- این تست‌ها معادل اعتبارسنجی روی برد فیزیکی یا آزمون الکتریکی نیستند.
- پروژه وضعیت کامپایل با ESP32 Arduino Core نسخه 2.0.9 را گزارش کرده است؛ سایر ترکیب‌های برد و Core را بدون آزمون، تأییدشده فرض نکنید.

## 📚 مستندات

- [راهنمای فارسی نصب، آموزش دستورها، مثال‌ها و عیب‌یابی](docs/GETTING_STARTED.md)
- [مثال‌های پروژه](examples/)
- [مجوز MIT](LICENSE)

## 🤝 مشارکت و گزارش خطا

برای گزارش مشکل، مدل برد یا میزبان، نسخه Arduino Core یا Python، سیستم‌عامل، نام پورت سریال، Baud rate، کد حداقلی و متن کامل خطا را ارسال کنید.

## 📄 مجوز

این پروژه تحت مجوز MIT منتشر شده است. جزئیات در فایل [LICENSE](LICENSE) قرار دارد.

<div align="center">

**ChaparLink — پیوند ارتباطی میان سیستم‌های تعبیه‌شده و Linux**

</div>

</div>
