#include <ChaparLink.h>

Chapar uart;

void setup() {
  Serial.begin(115200);
  pinMode(2, OUTPUT);
  uart.begin(16, 17);  // RX pin, TX pin

  uart.onReceive("led", [](const Value& v) { digitalWrite(2, v.toBool()); });
  uart.onRequest("uptime", [](const Value&) -> Data { return millis() / 1000; });
  uart.every(1000, [] { uart.send("temp", 23.5); });
  uart.onConnect([] { Serial.println("connected"); });
}

void loop() {
  uart.poll();
}
