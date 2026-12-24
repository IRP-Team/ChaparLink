<div dir="rtl">

# 📮 ChaparLink 2.0.0 — چاپار لینک

کتابخانه ارتباط پیام‌محور UART برای ESP32، Arduino، Raspberry Pi، Jetson و Linux.

**نسخه 2.0.0 در شاخه توسعه:** نام‌های روشن‌تر ارسال/دریافت، بهبود اعتبارسنجی داده‌های Python، بسته‌بندی Python 3 و راهنمای Raspberry Pi.

## نصب Python 3 روی Raspberry Pi

```bash
sudo apt update
sudo apt install -y python3 python3-venv python3-pip
python3 -m venv .venv
source .venv/bin/activate
python -m pip install --upgrade pip
python -m pip install "git+https://github.com/IRP-Team/ChaparLink.git@v2.0.0-dev#subdirectory=python"
```

## نمونه Python — ارسال و دریافت واضح

```python
from chaparlink import Chapar

link = Chapar("/dev/serial0", speed=115200)

@link.on_receive("led")
def receive_led(value):
    print("Received LED command:", value)

@link.on_receive_any
def receive_any(name, value):
    print(f"RX | {name} = {value!r}")

link.send_value("temperature", 24.6)       # ارسال عادی
ok = link.send_reliable("status", "ready") # ارسال با ACK
print("ACK:", ok)

print("Last LED value:", link.last_received("led"))

try:
    while True:
        link.update()
except KeyboardInterrupt:
    pass
finally:
    link.close()
```

## اجرای پس‌زمینه

```python
link.start_background()
link.send_value("temperature", 24.6)
# ...
link.stop_background()
link.close()
```

از `update()` و thread پس‌زمینه هم‌زمان استفاده نکن. callbackها را کوتاه نگه دار؛ برای عملیات طولانی از صف استفاده کن.

## نام‌های API نسخه 2

| کار | نام پیشنهادی |
|---|---|
| ارسال عادی | `send_value(name, value)` |
| ارسال مطمئن با ACK | `send_reliable(name, value)` |
| ارسال پیام | `send_message(name, value, reliable=False)` |
| دریافت یک نام | `on_receive(name, callback)` |
| دریافت همه پیام‌ها | `on_receive_any(callback)` |
| آخرین مقدار دریافت‌شده | `last_received(name, default=None)` |

API قبلی `send`، `send_safe`، `on`، `on_any` و `get` همچنان برای سازگاری حفظ شده‌اند.

## Raspberry Pi UART

- TX به RX، RX به TX و GND مشترک
- منطق UART برابر 3.3V است؛ سیگنال 5V را مستقیم وصل نکن
- UART را در تنظیمات Raspberry Pi فعال و کنسول serial را روی آن غیرفعال کن
- پورت را مشخص کن: `/dev/serial0` یا `/dev/ttyUSB0`
- برای مجوز پورت، عضویت کاربر در گروه `dialout` را بررسی کن
- نصب PySerial را با همان Python/venv انجام بده که برنامه را اجرا می‌کند

## Arduino / ESP32

```cpp
#include <ChaparLink.h>
Chapar link;

void setup() {
  Serial.begin(115200);
  link.begin(16, 17, 115200); // RX, TX
  link.on("command", [](const chapar::Value& value) {
    // handle received command
  });
  link.send("ready", true);
}
void loop() {
  link.update();
}
```

## وضعیت تست

شاخه `v2.0.0-dev` شامل تغییرات API Python، metadata نسخه 2.0.0، راهنمای نصب و GitHub Actions برای آزمون Python 3.8 تا 3.13 است. تست CI یا تست روی سخت‌افزار واقعی باید قبل از انتشار نهایی موفق شود؛ فعلاً این شاخه را release نهایی و تست‌شده روی Raspberry Pi فرض نکن.

</div>
