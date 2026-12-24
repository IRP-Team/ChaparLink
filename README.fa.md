<div dir="rtl">

# ChaparLink 2.0.0 — چاپار لینک

نسخه توسعه با API واضح‌تر، مستندات به‌روزشده نصب Python/Linux و نام‌های صریح برای ارسال و دریافت.

## نصب روی Raspberry Pi

```bash
sudo apt update
sudo apt install -y python3 python3-venv python3-pip
python3 -m venv .venv
source .venv/bin/activate
python -m pip install --upgrade pip
python -m pip install "git+https://github.com/IRP-Team/ChaparLink.git@v2.0.0-dev#subdirectory=python"
```

## نمونه کامل Python

```python
from chaparlink import Chapar

link = Chapar("/dev/serial0", speed=115200)

@link.on_receive("led")
def receive_led(value):
    print("دریافت فرمان LED:", value)

@link.on_receive_any
def receive_any(name, value):
    print(f"دریافت | {name} = {value!r}")

link.send_value("temperature", 24.6)  # ارسال عادی
link.send_reliable("status", "ready")  # ارسال با ACK

try:
    while True:
        link.update()
except KeyboardInterrupt:
    pass
finally:
    link.close()
```

## نام‌های جدید و سازگاری

- ارسال: `send_value`، `send_message`، `send_reliable`
- دریافت: `on_receive`، `receive_on`، `on_receive_any`
- آخرین داده: `last_received`

نام‌های قبلی `send`، `send_safe`، `on`، `on_any` و `get` برای سازگاری حفظ شده‌اند.

## نکات Raspberry Pi

- TX به RX، RX به TX و GND مشترک
- ولتاژ UART برابر 3.3V؛ 5V مستقیم ممنوع
- فعال بودن UART و آزاد بودن پورت از کنسول سریال را بررسی کن
- کاربر باید مجوز پورت داشته باشد؛ معمولاً گروه `dialout`
- نصب PySerial با همان Python یا venv انجام شود که کد را اجرا می‌کند

این شاخه توسعه است و پیش از انتشار نهایی به تست CI و آزمون روی سخت‌افزار واقعی نیاز دارد.

</div>
