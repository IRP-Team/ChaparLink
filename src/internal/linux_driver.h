// Raspberry Pi, Jetson and any Linux
#pragma once
#if defined(__linux__) && !defined(ARDUINO) && !defined(ESP_PLATFORM)
#include <string>
#include "driver.h"
namespace chapar {
class LinuxDriver : public SerialDriver {
 public:
  ~LinuxDriver() override { close(); }
  bool open(const std::string& path, const Settings& cfg = Settings());
  void close();
  bool isOpen() const { return fd_ >= 0; }
  const std::string& error() const { return error_; }
  size_t read(uint8_t* buf, size_t max) override;
  size_t write(const uint8_t* buf, size_t n) override;
  uint32_t millis() override;
  void idle() override;
  uint32_t random() override;
 private:
  bool openFd();
  void drop();
  bool fail(const char* what);
  int fd_ = -1;
  bool wanted_ = false;  // reconnect automatically after unplug
  uint32_t lastTry_ = 0;
  std::string path_, error_;
  Settings cfg_;
};
}
#endif
