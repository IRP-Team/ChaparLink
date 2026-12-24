// C++ side used by test_chapar.py
#include "ChaparLink.h"
static Chapar uart;
int main(int, char** argv) {
  if (!uart.begin(argv[1], 9600)) return 1;
  uart.onAny([](const char* name, const Value& v) {
    if (strncmp(name, "echo", 4) == 0) uart.send(name, v);
  });
  uart.answer("double", [](const Value& v) -> Data { return v.toInt() * 2; });
  static std::vector<uint8_t> pending;
  uart.onBig("file", [](const uint8_t* d, size_t n) { pending.assign(d, d + n); });
  uart.every(20, [] {
    if (!pending.empty()) { uart.sendBig("back", pending.data(), pending.size()); pending.clear(); }
    if (uart.get("go").ok() && !uart.get("done").ok()) {
      float xs[] = {1.5f, 2.5f};
      uart.sendList("list", xs, 2);
      Data r = uart.ask("name");
      uart.sendSafe("answer", r.ok() ? r.value().toString() : "none");
      uart.send("temp", 23.5);
    }
  });
  uart.on("go", [](const Value& v) { (void)v; });
  uart.on("stopbg", [](const Value&) { uart.stopBackground(); });
  uart.startBackground();
  for (;;) {
    uart.pause();
    uart.update();  // keeps working after stopBackground()
  }
}
