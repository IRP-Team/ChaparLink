#include <cstdio>
#include "ChaparLink.h"

static Chapar uart;

int main() {
  if (!uart.begin()) { puts(uart.portError()); return 1; }
  uart.onReceive("temp", [](const Value& v) { printf("temp = %.1f\n", v.toFloat()); });
  uart.every(2000, [] { uart.send("led", true); });
  uart.runForever();
}
