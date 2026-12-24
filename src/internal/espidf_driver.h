// ESP32 with plain ESP-IDF
#pragma once
#if defined(ESP_PLATFORM) && !defined(ARDUINO)
#include "driver/uart.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver.h"
namespace chapar {
class EspIdfDriver : public SerialDriver {
 public:
  explicit EspIdfDriver(uart_port_t num) : num_(num) {}
  bool begin(const Settings& c, int rx, int tx, int rts = -1, int cts = -1) {
    uart_config_t u = {};
    u.baud_rate = static_cast<int>(c.speed);
    u.data_bits = static_cast<uart_word_length_t>(UART_DATA_5_BITS + (c.dataBits - 5));
    u.parity = c.parity == Parity::None ? UART_PARITY_DISABLE
             : c.parity == Parity::Even ? UART_PARITY_EVEN : UART_PARITY_ODD;
    u.stop_bits = c.stopBits == 2 ? UART_STOP_BITS_2 : UART_STOP_BITS_1;
    u.flow_ctrl = c.flowControl ? UART_HW_FLOWCTRL_CTS_RTS : UART_HW_FLOWCTRL_DISABLE;
    u.rx_flow_ctrl_thresh = 100;
    if (uart_driver_install(num_, 2048, 2048, 0, nullptr, 0) != ESP_OK) return false;
    if (uart_param_config(num_, &u) != ESP_OK) return false;
    if (uart_set_pin(num_, tx, rx, rts, cts) != ESP_OK) return false;
    return !c.rs485 || uart_set_mode(num_, UART_MODE_RS485_HALF_DUPLEX) == ESP_OK;
  }
  size_t read(uint8_t* b, size_t max) override {
    int n = uart_read_bytes(num_, b, max, 0);
    return n > 0 ? static_cast<size_t>(n) : 0;
  }
  size_t write(const uint8_t* b, size_t n) override {
    int w = uart_write_bytes(num_, b, n);
    return w > 0 ? static_cast<size_t>(w) : 0;
  }
  uint32_t millis() override { return static_cast<uint32_t>(esp_timer_get_time() / 1000); }
  void idle() override { vTaskDelay(1); }
  uint32_t random() override { return esp_random(); }
 private:
  uart_port_t num_;
};
}
#endif
