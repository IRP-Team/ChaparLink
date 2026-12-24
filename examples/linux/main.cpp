#include <cstdio>
#include "ChaparLink.h"

static Chapar uart;

int main() {
  if (!uart.begin()) { puts(uart.portError()); return 1; }
  uart.onValueReceived("temp", [](const Value& v) { printf("temp = %.1f\n", v.toFloat()); });
  uart.repeatEvery(2000, [] { uart.sendValue("led", true); });
  uart.listenForever();
}
