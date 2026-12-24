// Works on any Arduino board (Uno, Nano, Mega, SAMD, RP2040, ...) and ESP32.
#include <ChaparLink.h>

#if defined(ARDUINO_ARCH_ESP32)
Chapar uart;  // Serial1
#ifndef LED_BUILTIN
#define LED_BUILTIN 2
#endif
void start() { uart.begin(16, 17); }  // RX, TX
#else
Chapar uart(Serial);  // on Uno/Nano: unplug the wires while uploading
void start() { uart.begin(115200); }
#endif

unsigned long last = 0;

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  start();
  uart.onValueReceived("led", [](const chapar::Value& v) { digitalWrite(LED_BUILTIN, v.toBool()); });
}

void loop() {
  uart.processMessages();
  if (millis() - last >= 1000) {
    last = millis();
    uart.sendValue("uptime", millis() / 1000);
  }
}
