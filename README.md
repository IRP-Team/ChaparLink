<div dir="rtl">

# ChaparLink 2.0.0 — چاپار لینک

کتابخانه پیام‌محور UART برای ارتباط بین ESP32، Arduino، Raspberry Pi، Jetson و Linux؛ با API روشن برای **ارسال** و **دریافت**.

> شاخه توسعه 2.0.0: تغییرات در حال آماده‌سازی است؛ تست سخت‌افزاری Raspberry Pi و بردها باید جداگانه انجام شود.

## نصب Python 3

پیشنهاد: Python 3.8 یا جدیدتر و محیط مجازی

```bash
sudo apt update
sudo apt install -y python3 python3-venv python3-pip
python3 -m venv .venv
source .venv/bin/activate
python -m pip install --upgrade pip
python -m pip install "git+https://github.com/IRP-Team/ChaparLink.git@v2.0.0-dev#subdirectory=python"
```

اگر از مخزن کلون‌شده نصب می‌کنی:

```bash
git clone https://github.com/IRP-Team/ChaparLink.git
cd ChaparLink/python
python3 -m pip install .
```

## Python API — ارسال و دریافت

```python
from chaparlink import Chapar

link = Chapar("/dev/serial0", speed=115200)

# دریافت پیام مشخص
@link.on_receive("led")
def receive_led(value):
    print("Received LED command:", value)

# دریافت هر پیام
@link.on_receive_any
def receive_any(name, value):
    print(f"RX | {name} = {value!r}")

# ارسال عادی (بدون انتظار ACK)
link.send_value("temperature", 24.6)

# ارسال مطمئن (با انتظار ACK)
ok = link.send_reliable("status", "ready")
print("ACK:", ok)

# مقدار آخر دریافت‌شده
print(link.last_received("led"))

# پردازش پیام‌ها در حلقه برنامه
try:
    while True:
        link.update()
except KeyboardInterrupt:
    pass
finally:
    link.close()
```

### اجرا در پس‌زمینه

```python
link.start_background()
link.send_value("temperature", 24.6)
# ...
link.stop_background()
link.close()
```

**مهم:** از `update()` و اجرای پس‌زمینه به‌صورت هم‌زمان استفاده نکن. تابع‌های callback را کوتاه نگه دار و داخل callback ارسال مطمئن یا `ask()` فراخوانی نکن؛ برای کار طولانی، داده را به صف برنامه منتقل کن.

## API سازگار با نسخه قبل

نام‌های قدیمی همچنان حفظ شده‌اند:

- `send(name, value, safe=False)`
- `send_safe(name, value)`
- `on(name, callback)`
- `on_any(callback)`
- `get(name, default=None)`

نام‌های روشن نسخه 2:

- `send_value(name, value, reliable=False)`
- `send_message(name, value, reliable=False)`
- `send_reliable(name, value)`
- `on_receive(name, callback)`
- `receive_on(name, callback)`
- `on_receive_any(callback)`
- `last_received(name, default=None)`

ثبت callback به شکل decorator یا با پاس دادن تابع قابل استفاده است.

## Raspberry Pi / Jetson: UART

- TX دستگاه اول → RX دستگاه دوم
- RX دستگاه اول → TX دستگاه دوم
- GND مشترک
- UART معمولاً 3.3V است؛ سیگنال 5V را مستقیم متصل نکن.
- روی Raspberry Pi پورت UART را در تنظیمات سیستم فعال کن و از غیرفعال بودن کنسول سریال روی همان پورت مطمئن شو.
- مسیر پورت را مشخص کن: `/dev/serial0` یا پورت USB مانند `/dev/ttyUSB0`.
- مجوز دسترسی: کاربر را به گروه `dialout` اضافه کن و پس از آن دوباره وارد سیستم شو.

## Arduino / C++

```cpp
#include <ChaparLink.h>
Chapar link;

void setup() {
  Serial.begin(115200);
  link.begin(16, 17, 115200); // RX, TX
  link.on("command", [](const chapar::Value& value) {
    // handle received value
  });
  link.send("ready", true);
}
void loop() {
  link.update();
}
```

## نوع داده‌ها

Boolean، integer، float، string، bytes و لیست عددی. نام پیام باید 1 تا 32 بایت UTF-8 باشد. داده حجیم از `send_big` و `on_big` پشتیبانی می‌کند.

## عیب‌یابی Raspberry Pi

1. `python -c "import serial; print(serial.__version__)"`
2. `ls -l /dev/serial0 /dev/ttyUSB0`
3. `groups` و بررسی عضویت در `dialout`
4. مطمئن شو پورت توسط برنامه دیگری باز نشده.
5. از `python3 -m pip install pyserial` استفاده کن؛ نصب را با همان Python اجرا کن که اسکریپت را اجرا می‌کند.
6. برای خطا، مدل Pi، سیستم‌عامل، مسیر UART، baud rate و traceback کامل را ثبت کن.

## وضعیت اعتبارسنجی

تغییرات API و فایل‌های metadata در شاخه v2.0.0-dev اعمال شده‌اند. این commit به معنی تست فیزیکی همه Raspberry Piها، مبدل‌ها یا بردها نیست. پیش از انتشار نهایی باید CI برای Python و تست تبادل Python/C++ و آزمون سخت‌افزاری UART انجام شود.

</div>
