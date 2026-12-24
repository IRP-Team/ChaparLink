#include <ChaparLink.h>

Chapar uart;

void setup() {
  Serial.begin(115200);
  pinMode(2, OUTPUT);
  uart.begin(16, 17);  // RX pin, TX pin

  uart.onValueReceived("led", [](const Value& v) { digitalWrite(2, v.toBool()); });
  uart.onPeerRequest("uptime", [](const Value&) -> Data { return millis() / 1000; });
  uart.repeatEvery(1000, [] { uart.sendValue("temp", 23.5); });
  uart.onPeerConnected([] { Serial.println("connected"); });
}

void loop() {
  uart.processMessages();
}
