#include "lite/ChaparLite.h"
static Stream port;
static Chapar uart(port);
int main(int, char** argv) {
  port.fd = open(argv[1], O_RDWR | O_NONBLOCK | O_NOCTTY);
  uart.begin();
  uart.on("i", [](const Value& v) { uart.send("i2", v.toInt()); });
  uart.on("f", [](const Value& v) { uart.send("f2", v.toFloat()); });
  uart.on("b", [](const Value& v) { uart.send("b2", v.toBool()); });
  uart.on("s", [](const Value& v) { uart.send("s2", v.toString()); });
  for (;;) { uart.update(); yield(); }
}
