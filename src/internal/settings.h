#pragma once
#include <stddef.h>
#include <stdint.h>
#ifndef CHAPAR_MAX_PAYLOAD
#define CHAPAR_MAX_PAYLOAD 512   // must be the same or larger on the receiver
#endif
namespace chapar {
enum class Parity { None, Even, Odd };
struct Settings {
  uint32_t speed = 115200;
  uint8_t dataBits = 8;            // 5..8 (packet mode needs 8)
  Parity parity = Parity::None;
  uint8_t stopBits = 1;            // 1 or 2
  bool flowControl = false;             // RTS/CTS
  bool rs485 = false;              // half duplex, RTS drives DE
};
}
