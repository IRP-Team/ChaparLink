# ChaparLink (چاپار)

ارتباط سریال ساده و پیشرفته برای ESP32، رزبری‌پای و جتسون (C++ و پایتون).

## سیم‌کشی
TX→RX ، RX→TX ، GND→GND. فقط 3.3 ولت؛ 5 ولت و RS232 را مستقیم وصل نکنید.

- رزبری‌پای: `sudo raspi-config` ← Serial Port ← کنسول خیر، سخت‌افزار بله
- جتسون: `sudo systemctl disable --now nvgetty`
- دسترسی: `sudo usermod -aG dialout $USER` و ورود دوباره
- ESP32: پوشه را در `Arduino/libraries` کپی کنید
- پایتون: `pip install pyserial` و فایل `chaparlink.py` را کنار برنامه بگذارید

## دستورها

| کار | C++ | پایتون |
|---|---|---|
| شروع | `uart.begin(...)` | `uart = Chapar()` |
| ارسال | `uart.send("temp", 23.5)` | `uart.send("temp", 23.5)` |
| ارسال با تأیید | `uart.confirm().send(...)` | `send(..., confirm=True)` |
| لیست | `uart.sendList("xs", arr, n)` | `send("xs", [1,2])` |
| فایل و داده‌ی بزرگ | `sendBig` / `onBig` | `send_big` / `on_big` |
| دریافت | `on` / `onAny` | `on` / `on_any` |
| آخرین مقدار | `uart.get("temp")` | `uart.get("temp")` |
| پرسیدن | `uart.ask("uptime")` | `uart.ask("uptime")` |
| جواب دادن | `uart.answer("x", f)` | `uart.answer("x", f)` |
| زمان‌بندی | `every(1000, f)` میلی‌ثانیه | `every(1, f)` ثانیه |
| اتصال | `onConnect` `onDisconnect` `isConnected` | `on_connect` `on_disconnect` `is_connected` |
| عیب‌یابی | `onTraffic` `lastError` `statistics` | `on_traffic` |
| اجرای پس‌زمینه | `startBackground()` | `start_background()` |
| حلقه | `update()` یا `run()` | `update()` یا `run()` |

مانیتور آماده: `python3 chaparlink.py /dev/ttyUSB0` و سپس تایپ مثلاً `led True`.

## نکته‌های مهم
- `update()` را مرتب صدا بزنید و از `delay` طولانی پرهیز کنید، وگرنه اتصال قطع‌شده دیده می‌شود.
- داخل `on` و `answer` از `ask`، `sendSafe` و `sendBig` استفاده نکنید (داخل `every` مجاز است).
- نام تا 32 بایت، پیام معمولی تا 512 بایت.
- `sendBig`: سقف دریافت در C++ برابر 32 کیلوبایت است (`maxBigSize`). موفقیت یعنی تکه‌ها رسیده‌اند؛ اگر گیرنده `onBig` نداشته باشد یا داده از سقف بزرگ‌تر باشد، دور ریخته می‌شود.
- دستورهای ارسال thread-safe هستند. با `startBackground` تابع‌های دریافت در thread پس‌زمینه اجرا می‌شوند؛ داده‌ی مشترک را محافظت کنید. رمزنگاری ندارد.
- در حالت خام (GPS و مودم): `writeLine` و `readLine`.
- `Settings`: speed، dataBits، parity، stopBits، flowControl، rs485

تست: `python3 tests/test_chapar.py`
