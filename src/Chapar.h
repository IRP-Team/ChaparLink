// The whole public interface.
#pragma once
#include <functional>
#include <map>
#include <mutex>
#include <string.h>
#if !defined(ARDUINO) && !defined(ESP_PLATFORM)
#include <atomic>
#include <thread>
#endif
#include "Data.h"
#include "internal/protocol.h"
#if defined(ARDUINO)
#include "internal/arduino_driver.h"
#elif defined(ESP_PLATFORM)
#include "internal/espidf_driver.h"
#else
#include "internal/linux_driver.h"
#endif

namespace chapar {

class Chapar {
 public:
  typedef std::function<void(const Value&)> ValueHandler;
  typedef std::function<void(const char* name, const Value&)> AnyHandler;
  typedef std::function<Data(const Value&)> Answerer;
  typedef std::function<void(const uint8_t* data, size_t size)> BigHandler;
  typedef std::function<void(bool outgoing, const char* name, const Value&)> TrafficHandler;
  typedef std::function<void()> Task;

  // ---------- start ----------
#if defined(ARDUINO) || defined(ESP_PLATFORM)
#if defined(ARDUINO)
  explicit Chapar(HardwareSerial& serial = Serial1) : driver_(serial), protocol_(driver_) { connect(); }
#else
  explicit Chapar(uart_port_t number = UART_NUM_1) : driver_(number), protocol_(driver_) { connect(); }
#endif
  bool begin(int rxPin, int txPin, uint32_t speed = 115200) {
    Settings s; s.speed = speed;
    return begin(rxPin, txPin, s);
  }
  bool begin(int rxPin, int txPin, const Settings& s, int rtsPin = -1, int ctsPin = -1) {
    speed_ = s.speed;
    return driver_.begin(s, rxPin, txPin, rtsPin, ctsPin);
  }
#else
  Chapar() : protocol_(driver_) { connect(); }
  // no port given: tries Raspberry Pi, Jetson, then USB adapters
  bool begin(const char* port = nullptr, uint32_t speed = 115200) {
    Settings s; s.speed = speed;
    return begin(port, s);
  }
  bool begin(const char* port, const Settings& s) {
    speed_ = s.speed;
    if (port) return driver_.open(port, s);
    for (const char* p : {"/dev/serial0", "/dev/ttyTHS1", "/dev/ttyUSB0", "/dev/ttyACM0"})
      if (driver_.open(p, s)) return true;
    return false;
  }
  const char* portError() const { return driver_.error().c_str(); }
#endif
  Chapar(const Chapar&) = delete;
  ~Chapar() {
    stopBackground();
#if !defined(ARDUINO) && !defined(ESP_PLATFORM)
    if (thread_.joinable()) thread_.join();
#endif
  }

  // ---------- loop ----------
  void update();
  void run() { for (;;) { update(); driver_.idle(); } }  // handy on Linux
  void pause() { driver_.idle(); }

  // ---------- send ----------
  bool send(const char* name, const Data& data) { return sendValue(name, data, false); }
  bool sendSafe(const char* name, const Data& data) { return sendValue(name, data, true); }  // waits for ACK
 private:
  bool sendValue(const char* name, const Data& data, bool confirmed);
 public:
  // run everything in a background task/thread: no update() needed
  bool startBackground();
  void stopBackground();
  template <class T> bool sendList(const char* name, const T* items, size_t count) {
    return send(name, Data::list(items, count));
  }
  bool sendBytes(const char* name, const void* p, size_t n) { return send(name, Data::bytes(p, n)); }

  // large data (files, images): split into pieces, each one confirmed
  bool sendBig(const char* name, const void* data, size_t size);

  // ---------- receive ----------
  void on(const char* name, ValueHandler h) { Guard guard(mutex_); handlers_[name] = h; }
  void onAny(AnyHandler h) { Guard guard(mutex_); any_ = h; }
  void onBig(const char* name, BigHandler h) { Guard guard(mutex_); bigHandlers_[name] = h; }
  void maxBigSize(size_t bytes) { maxBig_ = bytes; }
  // latest received value: if (link.get("temp").ok()) ...
  Data get(const char* name) const;

  // ---------- ask and answer (remote functions) ----------
  void answer(const char* name, Answerer f) { Guard guard(mutex_); answerers_[name] = f; }
  Data ask(const char* name, const Data& argument = Data(true), uint32_t timeoutMs = 1000);

  // ---------- events and tools ----------
  void every(uint32_t ms, Task task) { Guard guard(mutex_); timers_.push_back({ms, driver_.millis(), task}); }
  void onConnect(Task t) { Guard guard(mutex_); connected_ = t; }
  void onDisconnect(Task t) { Guard guard(mutex_); disconnected_ = t; }
  bool isConnected() { Guard guard(mutex_); return protocol_.heardWithin(2000); }
  void onTraffic(TrafficHandler h) { Guard guard(mutex_); traffic_ = h; }  // debugging: see everything
  const char* lastError() const { return lastError_; }
  const Stats& statistics() const { return protocol_.stats(); }

  // ---------- 2.0 names (preferred; the older ones above still work) ----------
  bool sendValueConfirmed(const char* name, const Data& data) { return sendSafe(name, data); }
  bool sendLargeData(const char* name, const void* data, size_t size) { return sendBig(name, data, size); }
  void onValueReceived(const char* name, ValueHandler h) { on(name, h); }
  void onAnyValueReceived(AnyHandler h) { onAny(h); }
  void onLargeDataReceived(const char* name, BigHandler h) { onBig(name, h); }
  void setMaxLargeDataSize(size_t bytes) { maxBigSize(bytes); }
  Data getLastValue(const char* name) const { return get(name); }
  void onPeerRequest(const char* name, Answerer f) { answer(name, f); }
  Data requestFromPeer(const char* name, const Data& argument = Data(true), uint32_t timeoutMs = 1000) {
    return ask(name, argument, timeoutMs);
  }
  void processMessages() { update(); }
  void listenForever() { run(); }
  bool startListening() { return startBackground(); }
  void stopListening() { stopBackground(); }
  void onMessageLog(TrafficHandler h) { onTraffic(h); }
  bool sendValue(const char* name, const Data& data) { return send(name, data); }
  void repeatEvery(uint32_t ms, Task task) { every(ms, task); }
  void onPeerConnected(Task t) { onConnect(t); }
  void onPeerDisconnected(Task t) { onDisconnect(t); }
  bool isPeerConnected() { return isConnected(); }

  // plain text without the protocol (GPS, modems). Don't mix with the above.
  void writeLine(const char* line) { driver_.println(line); }
  bool readLine(char* out, size_t size, uint32_t ms = 1000) { return driver_.readLine(out, size, ms); }

 private:
  enum Id { VALUE = 1, BEAT, ASK, REPLY, BIG };
  static const size_t MAX_NAME = 32;

  // [skip bytes][name length][name][type][value]
  size_t pack(size_t skip, const char* name, const Data& data);
  bool transmit(uint8_t id, size_t n, bool confirmed);
  bool fail(const char* why) { lastError_ = why; return false; }
  void trace(bool out, const char* name, const Value& v) { if (traffic_) traffic_(out, name, v); }

  void connect() { protocol_.onMessage(&Chapar::dispatch, this); }
  static void dispatch(uint8_t id, const uint8_t* d, size_t n, void* self);
  void receive(uint8_t id, const uint8_t* d, size_t n);
  void receiveBig(const uint8_t* d, size_t n);

#if defined(ARDUINO)
  ArduinoDriver driver_;
#elif defined(ESP_PLATFORM)
  EspIdfDriver driver_;
#else
  LinuxDriver driver_;
#endif
  Protocol protocol_;
  typedef std::lock_guard<std::recursive_mutex> Guard;
  mutable std::recursive_mutex mutex_;
#if defined(ARDUINO) || defined(ESP_PLATFORM)
  static void taskMain(void* self);
  volatile bool stop_ = false, running_ = false;
  TaskHandle_t task_ = nullptr;
#else
  std::thread thread_;
  std::atomic<bool> stop_{false};
#endif
  struct Timer { uint32_t period, last; Task task; };
  std::vector<Timer> timers_;
  std::map<std::string, ValueHandler> handlers_;
  std::map<std::string, Answerer> answerers_;
  std::map<std::string, BigHandler> bigHandlers_;
  std::map<std::string, Data> latest_;
  AnyHandler any_;
  TrafficHandler traffic_;
  Task connected_, disconnected_;
  Data reply_;
  int updating_ = 0;     // > 0 while update() runs (handlers are called from it)
  bool alive_ = false;   // background loop has not decided to exit
  std::vector<uint8_t> big_;
  std::string bigName_;
  size_t maxBig_ = 32 * 1024;
  uint32_t speed_ = 115200, beatAt_ = 0;
  const char* lastError_ = "";
  bool waiting_ = false, replied_ = false;
  bool inUpdate_ = false, beaten_ = false, wasAlive_ = false;
  uint8_t askId_ = 0;
  uint8_t out_[CHAPAR_MAX_PAYLOAD];
};
}
using chapar::Chapar;
using chapar::Data;
using chapar::Value;
