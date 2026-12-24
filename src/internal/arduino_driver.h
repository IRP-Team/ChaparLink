// ESP32 with the Arduino core
#pragma once
#if defined(ARDUINO)
#include <Arduino.h>
#include "driver/uart.h"
#include "driver.h"
namespace chapar {
class ArduinoDriver : public SerialDriver {
 public:
  explicit ArduinoDriver(HardwareSerial& s) : s_(s) {}
  bool begin(const Settings& c, int rx, int tx, int rts = -1, int cts = -1) {
    if (c.dataBits < 5 || c.dataBits > 8) return false;
    static const uint32_t modes[3][2][4] = {
      {{SERIAL_5N1, SERIAL_6N1, SERIAL_7N1, SERIAL_8N1}, {SERIAL_5N2, SERIAL_6N2, SERIAL_7N2, SERIAL_8N2}},
      {{SERIAL_5E1, SERIAL_6E1, SERIAL_7E1, SERIAL_8E1}, {SERIAL_5E2, SERIAL_6E2, SERIAL_7E2, SERIAL_8E2}},
      {{SERIAL_5O1, SERIAL_6O1, SERIAL_7O1, SERIAL_8O1}, {SERIAL_5O2, SERIAL_6O2, SERIAL_7O2, SERIAL_8O2}}};
    s_.end();
    s_.setRxBufferSize(4096);
    s_.setTxBufferSize(2048);
    s_.begin(c.speed, modes[static_cast<int>(c.parity)][c.stopBits == 2][c.dataBits - 5], rx, tx);
    if (c.flowControl) {
      if (!s_.setPins(rx, tx, cts, rts) || !s_.setHwFlowCtrlMode(UART_HW_FLOWCTRL_CTS_RTS)) return false;
    } else if (c.rs485) {
      if (rts < 0 || !s_.setPins(rx, tx, -1, rts) || !s_.setMode(UART_MODE_RS485_HALF_DUPLEX)) return false;
    }
    return true;
  }
  size_t read(uint8_t* b, size_t max) override {
    int ready = s_.available();
    if (ready <= 0) return 0;
    return s_.read(b, static_cast<size_t>(ready) < max ? static_cast<size_t>(ready) : max);
  }
  size_t write(const uint8_t* b, size_t n) override { return s_.write(b, n); }
  uint32_t millis() override { return ::millis(); }
  void idle() override { delay(1); }
  uint32_t random() override { return esp_random(); }
 private:
  HardwareSerial& s_;
};
}
#endif
