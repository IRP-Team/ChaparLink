# ChaparLink — راهنمای فنی و شروع به کار
# ChaparLink — Technical Guide

[فارسی](#راهنمای-فارسی) · [English](#english-guide)

---

# راهنمای فارسی

## 1. ChaparLink چیست؟

ChaparLink یک کتابخانه ارتباط سریال پیام‌محور است. به‌جای آن‌که در برنامه خود بایت‌ها را بخوانید، جدا کنید و تبدیل کنید، می‌توانید یک مقدار را با نام مشخص ارسال کنید:

```cpp
uart.send("temperature", 24.7);
```

در سمت گیرنده، همان نام و مقدار بازیابی می‌شود. پروتکل مشترک C++ و Python از قاب‌بندی COBS و بررسی CRC16 استفاده می‌کند. برای پیام‌های قابل‌اعتماد، فرستنده منتظر ACK می‌ماند و در صورت نیاز ارسال را تکرار می‌کند.

**ChaparLink رمزنگاری یا احراز هویت ندارد.** CRC فقط خطاهای تصادفی انتقال را تشخیص می‌دهد؛ جایگزین امنیت رمزنگاری‌شده نیست.

## 2. انتخاب پیاده‌سازی

| محیط | پیاده‌سازی | قابلیت‌ها |
|---|---|---|
| ESP32 با Arduino Core | C++ کامل | ارسال/دریافت، ACK، داده حجیم، ask/answer، زمان‌بندی و اجرای پس‌زمینه |
| Linux با C++ | C++ کامل | قابلیت‌های نسخه کامل و درایور سریال لینوکس |
| Linux با Python | Python | ارسال/دریافت، ACK، داده حجیم، ask/answer، زمان‌بندی و اجرای پس‌زمینه |
| Arduino غیر ESP32 | ChaparLite | نسخه کم‌حافظه با قابلیت‌های محدود |

در Arduino، فایل عمومی `src/ChaparLink.h` بر اساس معماری برد، پیاده‌سازی مناسب را انتخاب می‌کند:

- ESP32: نسخه کامل `Chapar.h`
- سایر بردهای Arduino: نسخه کم‌حافظه `lite/ChaparLite.h`

وجود `architectures=*` در metadata به معنی یکسان بودن امکانات همه بردها نیست.

### وضعیت آزمون پلتفرم‌ها

- تست `tests/test_chapar.py` ارتباط Python و C++ را روی pseudo-terminalهای لینوکس (PTY) بررسی می‌کند.
- تست `tests/test_lite.py` نسخه Lite را با یک Arduino Stream ساختگی در محیط میزبان بررسی می‌کند؛ این تست، کامپایلر واقعی AVR یا برد فیزیکی نیست.
- در حال حاضر نباید از این تست‌ها نتیجه گرفت که همه بردها و همه نسخه‌های Arduino Core روی سخت‌افزار واقعی اعتبارسنجی شده‌اند.
- README پروژه برای ESP32 Arduino Core نسخه 2.0.9 وضعیت کامپایل را اعلام می‌کند؛ نسخه Core خود را هنگام گزارش مشکل ذکر کنید.

## 3. نصب

### 3.1 Arduino IDE

1. از صفحه مخزن GitHub گزینه **Code → Download ZIP** را انتخاب کنید.
2. در Arduino IDE گزینه **Sketch → Include Library → Add .ZIP Library…** را باز کنید.
3. فایل ZIP دریافت‌شده را انتخاب کنید.
4. در برنامه از هدر عمومی استفاده کنید:

```cpp
#include <ChaparLink.h>
```

اگر کتابخانه در فهرست Include Library ظاهر نشد، مسیر Sketchbook را در **File → Preferences** بررسی کنید. پس از نصب باید ساختاری شبیه زیر وجود داشته باشد:

```text
<Sketchbook>/libraries/ChaparLink/
├── library.properties
└── src/
    ├── ChaparLink.h
    ├── Chapar.h
    └── lite/
        └── ChaparLite.h
```

فایل `library.properties` باید مستقیماً داخل پوشه `ChaparLink` باشد؛ وجود پوشه تودرتوی اضافی مانند `ChaparLink/ChaparLink/library.properties` معمولاً باعث شناسایی‌نشدن کتابخانه می‌شود.

### 3.2 Python روی Linux

نیازمندی‌ها: Python و pip، به‌علاوه دسترسی به پورت سریال.

نصب مستقیم از مخزن:

```bash
python3 -m pip install "git+https://github.com/IRP-Team/ChaparLink.git#subdirectory=python"
```

در توزیع‌هایی که نصب سراسری pip را محدود می‌کنند، از virtual environment استفاده کنید:

```bash
python3 -m venv .venv
source .venv/bin/activate
python -m pip install "git+https://github.com/IRP-Team/ChaparLink.git#subdirectory=python"
```

سپس:

```python
from chaparlink import Chapar
```

### 3.3 نصب C++ و Python روی Debian / Ubuntu / Raspberry Pi / Jetson

اسکریپت نصب پروژه، بسته‌های ساخت C++ را نصب می‌کند، کتابخانه C++ را می‌سازد و نصب می‌کند و یک محیط مجازی Python در `~/.chaparlink` می‌سازد.

روش قابل‌بررسی‌تر، دریافت مخزن و اجرای اسکریپت است:

```bash
git clone https://github.com/IRP-Team/ChaparLink.git
cd ChaparLink
sh install.sh
```

این اسکریپت از `apt-get` و `sudo` استفاده می‌کند و برای توزیع‌های مبتنی بر Debian طراحی شده است. آن را روی سیستم‌های غیر Debian بدون بازبینی اجرا نکنید.

پس از نصب:

```bash
~/.chaparlink/bin/python -c "from chaparlink import Chapar; print('ChaparLink ready')"
~/.chaparlink/bin/chaparlink-monitor
```

### 3.4 ساخت دستی C++ با CMake

از ریشه مخزن:

```bash
cmake -S . -B build
cmake --build build
sudo cmake --install build
```

در پروژه CMake مصرف‌کننده:

```cmake
find_package(ChaparLink CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE chaparlink)
```

در صورت نصب در prefix غیرپیش‌فرض، مسیر نصب را به CMake معرفی کنید؛ برای مثال با تنظیم `CMAKE_PREFIX_PATH`.

## 4. اتصال سخت‌افزاری UART

| سیگنال | اتصال |
|---|---|
| TX دستگاه A | RX دستگاه B |
| RX دستگاه A | TX دستگاه B |
| GND دستگاه A | GND دستگاه B |

نکات ضروری:

- تنظیم معمول و توصیه‌شده **115200 baud، 8 data bits، no parity، 1 stop bit (8N1)** است.
- دو سمت باید Baud rate و تنظیمات UART یکسان داشته باشند.
- GPIOهای ESP32 و ورودی UART رزبری‌پای/جتسون را با منطق 3.3V راه‌اندازی کنید.
- TX بردهای 5V مانند Uno/Nano/Mega را مستقیماً به RX ورودی 3.3V متصل نکنید؛ از level shifter یا مدار تقسیم ولتاژ مناسب استفاده کنید.
- RS-232 با UART TTL متفاوت است و به ترنسیور مناسب نیاز دارد.
- برای ارتباط پایدار، سیم GND مشترک ضروری است.
- اگر از RTS/CTS یا RS-485 استفاده می‌کنید، تنظیمات دو سمت و سیم‌بندی transceiver را جداگانه بررسی کنید.

### Raspberry Pi

در `sudo raspi-config` به بخش **Interface Options → Serial Port** بروید. کنسول ورود سریال را غیرفعال و سخت‌افزار UART را فعال کنید. نام منوها بسته به نسخه سیستم‌عامل ممکن است تغییر کند.

### NVIDIA Jetson

نام دستگاه UART به مدل و پیکربندی برد وابسته است. ابتدا دستگاه درست را با `ls -l /dev/ttyTHS*` یا مستندات برد شناسایی کنید. اگر سرویس `nvgetty` همان UART را اشغال کرده است، پس از اطمینان از عدم نیاز به کنسول سریال می‌توانید آن را متوقف کنید:

```bash
sudo systemctl disable --now nvgetty
```

این دستور را بدون بررسی روی سامانه‌ای که به کنسول سریال نیاز دارد اجرا نکنید.

### مجوز پورت سریال در Linux

در سیستم‌هایی که گروه `dialout` دارند:

```bash
sudo usermod -aG dialout "$USER"
```

برای اعمال عضویت گروه، یک‌بار از نشست کاربری خارج و دوباره وارد شوید. نام گروه در همه توزیع‌ها یکسان نیست.

## 5. شروع سریع

### 5.1 ESP32 با Arduino Core — نسخه کامل

در این حالت کتابخانه از UART سخت‌افزاری ESP32 استفاده می‌کند. شماره پایه‌ها را مطابق برد خود انتخاب کنید.

```cpp
#include <ChaparLink.h>

Chapar uart;

void setup() {
  Serial.begin(115200);       // پورت لاگ USB، در صورت نیاز
  pinMode(2, OUTPUT);

  // begin(RX, TX, baud)
  if (!uart.begin(16, 17, 115200)) {
    Serial.println("UART initialization failed");
    while (true) delay(1000);
  }

  uart.on("led", [](const chapar::Value& value) {
    digitalWrite(2, value.toBool() ? HIGH : LOW);
  });

  uart.every(1000, [] {
    uart.send("temperature", 24.7);
  });

  uart.onConnect([] {
    Serial.println("ChaparLink peer connected");
  });

  uart.onDisconnect([] {
    Serial.println("ChaparLink peer disconnected");
  });
}

void loop() {
  uart.update();
}
```

در نسخه کامل، `begin(rxPin, txPin, speed)` استفاده می‌شود. فراخوانی `begin(115200)` برای این کلاس امضای معتبری ندارد.

### 5.2 Arduino غیر ESP32 — نسخه Lite

نسخه Lite یک شیء از نوع `Stream` می‌گیرد؛ برای نمونه `Serial` یا `SoftwareSerial`.

```cpp
#include <ChaparLink.h>

Chapar uart(Serial);

void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);
  uart.begin(115200);

  uart.on("led", [](const chapar::Value& value) {
    digitalWrite(LED_BUILTIN, value.toBool() ? HIGH : LOW);
  });
}

void loop() {
  uart.update();

  static unsigned long last = 0;
  if (millis() - last >= 1000) {
    last = millis();
    uart.send("uptime", static_cast<unsigned long>(millis() / 1000));
  }
}
```

**نکته Uno/Nano:** اگر از `Serial` استفاده می‌کنید، همان پورت معمولاً برای USB و آپلود نیز استفاده می‌شود. هنگام آپلود ممکن است لازم باشد اتصال خارجی را جدا کنید؛ برای ارتباط هم‌زمان با Serial Monitor از یک رابط سریال جداگانه و سازگار استفاده کنید.

### 5.3 Python — Linux

```python
from chaparlink import Chapar

# نام پورت را با دستگاه خود جایگزین کنید.
uart = Chapar("/dev/serial0", speed=115200)

uart.on("temperature", lambda value: print("temperature:", value))
uart.on("led", lambda value: print("LED command:", value))

# زمان در Python بر حسب ثانیه است.
uart.every(1.0, lambda: uart.send("heartbeat_app", True))

try:
    uart.run()  # حلقه پردازش؛ تا زمان توقف برنامه اجرا می‌شود
finally:
    uart.close()
```

اگر پورت مشخص نکنید، پیاده‌سازی Python این مسیرها را به‌ترتیب امتحان می‌کند: `/dev/serial0`، `/dev/ttyTHS1`، `/dev/ttyUSB0` و `/dev/ttyACM0`.

## 6. مدل داده و نام پیام

نام پیام باید بین **1 تا 32 بایت** باشد. برای سازگاری بهتر از نام‌های ASCII کوتاه استفاده کنید؛ برای مثال `temperature`، `motor_rpm` و `led`.

| نوع | C++ | Python |
|---|---|---|
| Boolean | `bool` | `bool` |
| Integer | عدد صحیح با نمایش wire شصت‌وچهاربیتی | `int` |
| Float | `float` / `double` با نمایش wire شصت‌وچهاربیتی | `float` |
| String | `const char*`، `std::string` و در Arduino، `String` | `str` |
| Bytes | `Data::bytes(ptr, size)` / `sendBytes` | `bytes` و `bytearray` |
| Numeric list | `Data::list(items, count)` / `sendList` | `list` و `tuple` عددی |

در نسخه Lite، ارسال داده محدودتر است: Boolean، اعداد، رشته C و Arduino String. نسخه Lite قابلیت ارسال لیست و Bytes را در API عمومی ندارد؛ بااین‌حال Value آن می‌تواند انواع لیست دریافتی را بخواند.

### خواندن Value در C++

```cpp
uart.on("temperature", [](const chapar::Value& value) {
  double celsius = value.toFloat();
  // value فقط در طول اجرای callback معتبر است.
});
```

برای نگهداری داده پس از پایان callback، آن را کپی کنید. اشاره‌گرهای `rawData()` به بافر پیام دریافتی وابسته‌اند و نباید برای استفاده بعدی نگه داشته شوند.

## 7. مرجع API

| کار | C++ کامل | Python | Lite |
|---|---|---|---|
| ارسال | `send(name, value)` | `send(name, value)` | `send(name, value)` |
| ارسال با ACK | `sendSafe(name, value)` | `send_safe(name, value)` | `sendSafe(name, value)` |
| دریافت نام‌دار | `on(name, callback)` | `on(name, callback)` | `on(name, callback)` |
| دریافت همه | `onAny(callback)` | `on_any(callback)` | `onAny(callback)` |
| وضعیت اتصال | `isConnected()` | `is_connected()` | `isConnected()` |
| آخرین مقدار | `get(name)` | `get(name)` | — |
| ارسال لیست | `sendList(...)` | `send(name, list)` | — |
| ارسال Bytes | `sendBytes(...)` | `send(name, bytes)` | — |
| داده حجیم | `sendBig` / `onBig` | `send_big` / `on_big` | — |
| درخواست/پاسخ | `ask` / `answer` | `ask` / `answer` | — |
| زمان‌بندی | `every(milliseconds, fn)` | `every(seconds, fn)` | — |
| پردازش پس‌زمینه | `startBackground()` | `start_background()` | — |
| حلقه دستی | `update()` | `update()` | `update()` |

نکته واحد زمان: پارامتر `every` در C++ میلی‌ثانیه و در Python ثانیه است.

### ارسال مطمئن

`sendSafe` در C++ و Lite و `send_safe` در Python منتظر ACK سطح پروتکل می‌مانند. این تأیید فقط دریافت پیام توسط لایه پروتکل مقصد را نشان می‌دهد؛ تضمین نمی‌کند که منطق برنامه مقصد عملیات موردنظر را با موفقیت انجام داده باشد.

### درخواست و پاسخ

در C++ و Python می‌توانید تابعی را با `answer(name, callback)` ثبت کنید و از سمت دیگر با `ask(name, argument, timeout)` پاسخ بگیرید. اگر سمت مقابل تابعی با آن نام ثبت نکرده باشد یا زمان تمام شود، پاسخ معتبر دریافت نمی‌شود. این قابلیت در Lite وجود ندارد.

### داده حجیم

برای C++ از `sendBig(name, data, size)` و `onBig(name, callback)` استفاده کنید. در Python از `send_big(name, data)` و `on_big(name, callback)` استفاده می‌شود.

- C++ به‌صورت پیش‌فرض حداکثر **32 KiB** داده بازسازی‌شده را می‌پذیرد؛ با `maxBigSize(bytes)` قابل تغییر است.
- Python به‌صورت پیش‌فرض حداکثر **10 MiB** را می‌پذیرد؛ با ویژگی `max_big_size` قابل تغییر است.
- محدودیت گیرنده تعیین‌کننده است. اگر Python داده‌ای بزرگ‌تر از سقف C++ بفرستد، گیرنده C++ آن را نمی‌پذیرد مگر سقف را افزایش دهید.
- داده حجیم در حافظه بازسازی می‌شود؛ برای فایل‌های بسیار بزرگ، RAM گیرنده را در نظر بگیرید.
- قابلیت داده حجیم در نسخه Lite وجود ندارد.

## 8. محدودیت‌ها و رفتار مهم

| مورد | مقدار / رفتار |
|---|---|
| طول نام | 1 تا 32 بایت |
| حداکثر payload پیام در ESP32 و Linux | 512 بایت |
| حداکثر payload پیام در Arduino غیر ESP32 | 256 بایت |
| حداکثر payload در AVR | 64 بایت |
| تعداد پیش‌فرض handler در Lite | 6؛ با `CHAPAR_MAX_HANDLERS` قابل تنظیم |
| سقف پیش‌فرض داده حجیم C++ | 32 KiB |
| سقف پیش‌فرض داده حجیم Python | 10 MiB |
| Heartbeat | تقریباً هر 500 ms |
| معیار اتصال | دریافت ترافیک معتبر در بازه حدود 2 ثانیه |

اندازه payload شامل طول نام، نام، شناسه نوع و داده است؛ بنابراین تمام ظرفیت برای مقدار کاربردی در دسترس نیست.

### Callback و عملیات مسدودکننده

در callback دریافت، از عملیات انتظارمحور مانند `sendSafe`، `ask` و `sendBig` استفاده نکنید. این عملیات برای دریافت ACK یا پاسخ، به پردازش مجدد ورودی نیاز دارند و اجرای آن‌ها از داخل callback می‌تواند به وضعیت Busy، خطا یا بن‌بست منجر شود. در Python نیز `send_safe` و `ask` در مسیر پردازش پیام محدودیت بازدرآمدی دارند.

برای ارسال معمولی و غیرمنتظر، `send` مناسب‌تر است.

### زمان‌بندی و Thread safety

- در Arduino، `update()` را مرتب از `loop()` فراخوانی کنید.
- در C++ Linux/ESP32 و Python می‌توانید از حالت پس‌زمینه استفاده کنید؛ در آن حالت `update()` را هم‌زمان از حلقه دیگری اجرا نکنید.
- callbackها ممکن است در زمینه اجرای حلقه یا Thread/Task پس‌زمینه اجرا شوند. دسترسی به داده مشترک برنامه را متناسب با مدل هم‌زمانی محافظت کنید.
- `run()` یک حلقه دائمی است؛ برای برنامه‌ای که باید متوقف شود، حلقه سفارشی با `update()` یا سازوکار توقف مناسب در برنامه خود طراحی کنید.

## 9. تست‌ها

روی Linux، نیاز به Python، pyserial و یک کامپایلر g++ دارید:

```bash
python3 -m pip install pyserial
python3 tests/test_chapar.py
python3 tests/test_lite.py
```

این تست‌ها ارتباط را با PTY و شبیه‌ساز Stream بررسی می‌کنند؛ جایگزین آزمون الکتریکی، آزمون نویز، تست طولانی‌مدت یا اعتبارسنجی روی همه بردهای واقعی نیستند.

## 10. عیب‌یابی

| نشانه | موارد بررسی |
|---|---|
| کتابخانه در Include Library نیست | محل Sketchbook، ZIP اصلی، وجود `library.properties` در ریشه پوشه و نبود پوشه تودرتو |
| `ChaparLink.h` پیدا نمی‌شود | نصب کتابخانه در Sketchbook فعال و انتخاب درست برد/پکیج |
| پورت باز نمی‌شود | نام `/dev/tty...`، مجوز گروه، اشغال پورت توسط سرویس دیگر |
| اتصال برقرار نمی‌شود | TX/RX ضربدری، GND مشترک، سطح ولتاژ، Baud و 8N1 |
| ACK دریافت نمی‌شود | فعال بودن `update()` در هر دو سمت، سیم‌بندی، تطابق پروتکل و عدم اجرای عملیات مسدودکننده در callback |
| داده حجیم دریافت نمی‌شود | ثبت `onBig`، سقف `maxBigSize` یا `max_big_size` و RAM کافی |

برای گزارش باگ، نسخه مخزن، مدل برد، نسخه Arduino Core یا Python، نام پورت، Baud rate، کد حداقلی و متن کامل خطا را ضمیمه کنید.

---

# English Guide

## 1. What is ChaparLink?

ChaparLink is a message-oriented UART library. Instead of manually parsing a byte stream, an application sends a named value:

```cpp
uart.send("temperature", 24.7);
```

The receiving endpoint gets the corresponding name and typed value. The C++ and Python implementations share a wire protocol based on COBS framing and CRC16 checking. Reliable sends wait for a protocol ACK and retry when necessary.

**ChaparLink does not provide encryption or authentication.** CRC detects accidental transmission errors; it is not a cryptographic security mechanism.

## 2. Choose an implementation

| Environment | Implementation | Feature set |
|---|---|---|
| ESP32 with Arduino Core | Full C++ | Send/receive, ACK, large payloads, ask/answer, timers, background task |
| Linux with C++ | Full C++ | Full feature set and Linux serial driver |
| Linux with Python | Python | Send/receive, ACK, large payloads, ask/answer, timers, background thread |
| Non-ESP32 Arduino boards | ChaparLite | Reduced-memory implementation with a smaller API |

The public Arduino header, `src/ChaparLink.h`, selects the implementation at compile time:

- ESP32: full `Chapar.h`
- Other Arduino architectures: `lite/ChaparLite.h`

The metadata value `architectures=*` does not mean every architecture has the same feature set.

### Platform validation status

- `tests/test_chapar.py` exercises Python-to-C++ communication using Linux pseudo-terminals (PTYs).
- `tests/test_lite.py` exercises the Lite implementation using a mock Arduino Stream on the host; it is not a real AVR compiler or physical board test.
- These tests do not establish that every board and Arduino Core version has been validated on physical hardware.
- The project README reports a successful compile with ESP32 Arduino Core 2.0.9. Include your exact core version when reporting a build issue.

## 3. Installation

### 3.1 Arduino IDE

1. On GitHub, select **Code → Download ZIP**.
2. In Arduino IDE, choose **Sketch → Include Library → Add .ZIP Library…**.
3. Select the downloaded ZIP.
4. Include the public header:

```cpp
#include <ChaparLink.h>
```

If the library does not appear in Include Library, check the Sketchbook location under **File → Preferences**. The installed folder should look like this:

```text
<Sketchbook>/libraries/ChaparLink/
├── library.properties
└── src/
    ├── ChaparLink.h
    ├── Chapar.h
    └── lite/
        └── ChaparLite.h
```

The `library.properties` file must be directly inside the `ChaparLink` folder. An extra nested folder such as `ChaparLink/ChaparLink/library.properties` commonly prevents correct library discovery.

### 3.2 Python on Linux

Requirements: Python, pip, and access to a serial device.

Install directly from the repository:

```bash
python3 -m pip install "git+https://github.com/IRP-Team/ChaparLink.git#subdirectory=python"
```

If your distribution restricts system-wide pip installs, use a virtual environment:

```bash
python3 -m venv .venv
source .venv/bin/activate
python -m pip install "git+https://github.com/IRP-Team/ChaparLink.git#subdirectory=python"
```

Then import the client:

```python
from chaparlink import Chapar
```

### 3.3 Install C++ and Python on Debian / Ubuntu / Raspberry Pi / Jetson

The project installer installs C++ build tools, builds and installs the C++ library, and creates a Python virtual environment at `~/.chaparlink`.

Clone the repository and inspect/run the installer:

```bash
git clone https://github.com/IRP-Team/ChaparLink.git
cd ChaparLink
sh install.sh
```

The script uses `apt-get` and `sudo` and is intended for Debian-based systems. Do not run it unchanged on non-Debian distributions.

After installation:

```bash
~/.chaparlink/bin/python -c "from chaparlink import Chapar; print('ChaparLink ready')"
~/.chaparlink/bin/chaparlink-monitor
```

### 3.4 Build the C++ library manually with CMake

From the repository root:

```bash
cmake -S . -B build
cmake --build build
sudo cmake --install build
```

In a consuming CMake project:

```cmake
find_package(ChaparLink CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE chaparlink)
```

If installed to a non-default prefix, provide that prefix through `CMAKE_PREFIX_PATH`.

## 4. UART wiring

| Signal | Connection |
|---|---|
| Device A TX | Device B RX |
| Device A RX | Device B TX |
| Device A GND | Device B GND |

Important notes:

- The recommended default is **115200 baud, 8 data bits, no parity, 1 stop bit (8N1)**.
- Both endpoints must use matching UART settings.
- Use 3.3V logic for direct ESP32 and Raspberry Pi/Jetson GPIO UART connections.
- Do not connect a 5V Uno/Nano/Mega TX directly to a 3.3V-only RX input. Use a suitable level shifter or divider.
- RS-232 is electrically different from TTL UART and requires a suitable transceiver.
- A common ground is required for a stable direct UART connection.
- If using RTS/CTS or RS-485, verify both endpoint settings and transceiver wiring.

### Raspberry Pi

Open `sudo raspi-config` and navigate to **Interface Options → Serial Port**. Disable the serial login shell and enable the UART hardware. Menu labels can vary by OS release.

### NVIDIA Jetson

The UART device name depends on the board model and configuration. Identify the correct device first, for example with `ls -l /dev/ttyTHS*` and the board documentation. If `nvgetty` owns the UART you intend to use, you may stop it only after confirming that the serial console is not required:

```bash
sudo systemctl disable --now nvgetty
```

Do not disable the service blindly on a system that depends on its serial console.

### Linux serial permissions

On distributions using the `dialout` group:

```bash
sudo usermod -aG dialout "$USER"
```

Log out and back in for the group change to take effect. The device group can differ between distributions.

## 5. Quick start

### 5.1 ESP32 with Arduino Core — full implementation

This uses an ESP32 hardware UART. Select pins that are valid for your board.

```cpp
#include <ChaparLink.h>

Chapar uart;

void setup() {
  Serial.begin(115200);       // Optional USB debug console
  pinMode(2, OUTPUT);

  // begin(RX, TX, baud)
  if (!uart.begin(16, 17, 115200)) {
    Serial.println("UART initialization failed");
    while (true) delay(1000);
  }

  uart.on("led", [](const chapar::Value& value) {
    digitalWrite(2, value.toBool() ? HIGH : LOW);
  });

  uart.every(1000, [] {
    uart.send("temperature", 24.7);
  });

  uart.onConnect([] {
    Serial.println("ChaparLink peer connected");
  });

  uart.onDisconnect([] {
    Serial.println("ChaparLink peer disconnected");
  });
}

void loop() {
  uart.update();
}
```

The full ESP32 class uses `begin(rxPin, txPin, speed)`. Calling `begin(115200)` is not a valid overload for this class.

### 5.2 Non-ESP32 Arduino — Lite implementation

Lite accepts an Arduino `Stream`, such as `Serial` or `SoftwareSerial`.

```cpp
#include <ChaparLink.h>

Chapar uart(Serial);

void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);
  uart.begin(115200);

  uart.on("led", [](const chapar::Value& value) {
    digitalWrite(LED_BUILTIN, value.toBool() ? HIGH : LOW);
  });
}

void loop() {
  uart.update();

  static unsigned long last = 0;
  if (millis() - last >= 1000) {
    last = millis();
    uart.send("uptime", static_cast<unsigned long>(millis() / 1000));
  }
}
```

**Uno/Nano note:** The hardware `Serial` port is commonly shared with USB upload and the serial monitor. You may need to disconnect external wiring while uploading. Use a separate supported serial interface if you need simultaneous USB logging.

### 5.3 Python on Linux

```python
from chaparlink import Chapar

# Replace this device path with the port used on your system.
uart = Chapar("/dev/serial0", speed=115200)

uart.on("temperature", lambda value: print("temperature:", value))
uart.on("led", lambda value: print("LED command:", value))

# Python timer intervals are in seconds.
uart.every(1.0, lambda: uart.send("heartbeat_app", True))

try:
    uart.run()  # Processing loop; runs until the program is stopped
finally:
    uart.close()
```

If no port is specified, the Python implementation tries these paths in order: `/dev/serial0`, `/dev/ttyTHS1`, `/dev/ttyUSB0`, and `/dev/ttyACM0`.

## 6. Message names and data types

A message name must be **1 to 32 bytes** long. Short ASCII names are recommended for interoperability, such as `temperature`, `motor_rpm`, and `led`.

| Type | C++ | Python |
|---|---|---|
| Boolean | `bool` | `bool` |
| Integer | Integer encoded as 64-bit on the wire | `int` |
| Float | `float` / `double`, encoded as 64-bit on the wire | `float` |
| String | `const char*`, `std::string`, Arduino `String` | `str` |
| Bytes | `Data::bytes(ptr, size)` / `sendBytes` | `bytes` / `bytearray` |
| Numeric list | `Data::list(items, count)` / `sendList` | Numeric `list` / `tuple` |

Lite has a smaller sending API: Boolean, numbers, C strings, and Arduino Strings. Lite does not expose list or byte-array sending; its Value type can read supported incoming list values.

### Reading a C++ Value

```cpp
uart.on("temperature", [](const chapar::Value& value) {
  double celsius = value.toFloat();
  // value is valid only while this callback is running.
});
```

Copy the data if it must outlive the callback. Pointers returned by `rawData()` refer to the received message buffer and must not be retained for later use.

## 7. API reference

| Task | Full C++ | Python | Lite |
|---|---|---|---|
| Send | `send(name, value)` | `send(name, value)` | `send(name, value)` |
| Send with ACK | `sendSafe(name, value)` | `send_safe(name, value)` | `sendSafe(name, value)` |
| Named receive | `on(name, callback)` | `on(name, callback)` | `on(name, callback)` |
| Receive all | `onAny(callback)` | `on_any(callback)` | `onAny(callback)` |
| Connection state | `isConnected()` | `is_connected()` | `isConnected()` |
| Latest value | `get(name)` | `get(name)` | — |
| Send list | `sendList(...)` | `send(name, list)` | — |
| Send bytes | `sendBytes(...)` | `send(name, bytes)` | — |
| Large payload | `sendBig` / `onBig` | `send_big` / `on_big` | — |
| Request/reply | `ask` / `answer` | `ask` / `answer` | — |
| Timer | `every(milliseconds, fn)` | `every(seconds, fn)` | — |
| Background processing | `startBackground()` | `start_background()` | — |
| Manual processing | `update()` | `update()` | `update()` |

Timer units differ: C++ uses milliseconds; Python uses seconds.

### Reliable send

C++ and Lite use `sendSafe`; Python uses `send_safe`. These methods wait for a protocol-level ACK. An ACK confirms receipt by the remote protocol layer; it does not prove that the remote application completed the requested action.

### Request and reply

Full C++ and Python can register a callback with `answer(name, callback)` and request it from the other endpoint with `ask(name, argument, timeout)`. If no matching function is registered, or the request times out, no valid result is returned. This feature is not available in Lite.

### Large payloads

C++ uses `sendBig(name, data, size)` and `onBig(name, callback)`. Python uses `send_big(name, data)` and `on_big(name, callback)`.

- C++ accepts up to **32 KiB** of reassembled data by default; configure it with `maxBigSize(bytes)`.
- Python accepts up to **10 MiB** by default; configure it with `max_big_size`.
- The receiver's limit is decisive. If Python sends more than the C++ default, increase the C++ limit before expecting the transfer to complete.
- The complete payload is reassembled in memory; account for receiver RAM.
- Large-payload transfer is not available in Lite.

## 8. Limits and runtime behavior

| Item | Value / behavior |
|---|---|
| Message name | 1–32 bytes |
| Maximum message payload on ESP32 and Linux | 512 bytes |
| Maximum message payload on non-ESP32 Arduino | 256 bytes |
| Maximum message payload on AVR | 64 bytes |
| Default Lite handler count | 6; configurable with `CHAPAR_MAX_HANDLERS` |
| Default C++ large-payload limit | 32 KiB |
| Default Python large-payload limit | 10 MiB |
| Heartbeat interval | Approximately 500 ms |
| Connection detection | Valid traffic within approximately 2 seconds |

The message payload includes the name length, name, type identifier, and value. The full capacity is therefore not available for the application value alone.

### Callbacks and blocking operations

Do not call waiting operations such as `sendSafe`, `ask`, or `sendBig` from a receive callback. They need the protocol loop to process ACKs or replies; calling them from inside the callback can result in Busy status, errors, or deadlock. Python also restricts re-entrant `send_safe` and `ask` calls during message handling.

Use ordinary non-waiting `send` when a callback needs to transmit a response without waiting.

### Scheduling and thread safety

- On Arduino, call `update()` regularly from `loop()`.
- On Linux C++/ESP32 and Python, background processing is available. Do not also call `update()` concurrently from another loop.
- Callbacks may run in the main processing loop or a background thread/task. Protect application data shared across execution contexts.
- `run()` is an infinite processing loop. If your application needs a controlled shutdown, use a custom loop around `update()` or implement an appropriate stop mechanism.

## 9. Tests

On Linux, install Python, pyserial, and g++:

```bash
python3 -m pip install pyserial
python3 tests/test_chapar.py
python3 tests/test_lite.py
```

These tests use PTYs and a mock Stream. They are not substitutes for electrical validation, noise testing, long-duration testing, or testing on every physical board.

## 10. Troubleshooting

| Symptom | What to check |
|---|---|
| Library missing from Include Library | Sketchbook path, original ZIP, root-level `library.properties`, no extra nested folder |
| Cannot find `ChaparLink.h` | Active Sketchbook library folder and selected board/package |
| Serial port cannot open | Correct `/dev/tty...` path, user permissions, another process holding the port |
| No connection | Crossed TX/RX, common GND, voltage levels, matching baud and 8N1 |
| No ACK | `update()` running on both endpoints, wiring, protocol compatibility, no blocking operation inside callbacks |
| Large transfer fails | Registered `onBig`, receiver `maxBigSize` / `max_big_size`, sufficient RAM |

When filing an issue, include the repository revision, board model, Arduino Core or Python version, serial device, baud rate, a minimal reproducer, and the complete error output.
