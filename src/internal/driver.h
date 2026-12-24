// Hardware abstraction: implement this to add a new platform.
#pragma once
#include "settings.h"
namespace chapar {
class SerialDriver {
 public:
  virtual ~SerialDriver() {}
  virtual size_t read(uint8_t* buf, size_t max) = 0;          // non-blocking
  virtual size_t write(const uint8_t* buf, size_t n) = 0;     // returns bytes written
  virtual uint32_t millis() = 0;
  virtual void idle() = 0;                                     // wait ~1 ms
  virtual uint32_t random() = 0;

  size_t print(const char* s) {
    size_t n = 0;
    while (s[n]) ++n;
    return write(reinterpret_cast<const uint8_t*>(s), n);
  }
  size_t println(const char* s) { size_t n = print(s); return n + print("\n"); }

  // Raw text mode. Returns true when a full line arrived. Partial data is kept.
  bool readLine(char* out, size_t cap, uint32_t timeoutMs = 1000) {
    if (cap == 0) return false;
    uint32_t start = millis();
    for (;;) {
      uint8_t c;
      while (read(&c, 1) == 1) {
        if (c == '\r') continue;
        if (c == '\n') {
          size_t n = lineLen_ < cap - 1 ? lineLen_ : cap - 1;
          for (size_t i = 0; i < n; ++i) out[i] = line_[i];
          out[n] = 0;
          lineLen_ = 0;
          return true;
        }
        if (lineLen_ < sizeof(line_)) line_[lineLen_++] = static_cast<char>(c);
      }
      if (millis() - start >= timeoutMs) return false;
      idle();
    }
  }
 private:
  char line_[128];
  size_t lineLen_ = 0;
};
}
