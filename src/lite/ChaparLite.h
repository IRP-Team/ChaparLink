// Small version for any Arduino board: no STL, no heap.
// Speaks the same protocol as the ESP32, Linux and Python versions.
#pragma once
#include <Arduino.h>
#include <string.h>
#include "../internal/protocol.h"

#ifndef CHAPAR_MAX_HANDLERS
#define CHAPAR_MAX_HANDLERS 6
#endif

namespace chapar {

enum class Type : uint8_t { Bool = 1, Int, Float, String, Bytes, IntList, FloatList };

// The wire uses 64-bit doubles; AVR has only 32-bit ones, so convert by hand.
inline void packFloat(float f, uint8_t out[8]) {
  uint32_t b;
  memcpy(&b, &f, 4);
  uint32_t e = (b >> 23) & 0xFF, m = b & 0x7FFFFF;
  uint64_t wide = static_cast<uint64_t>(b >> 31) << 63;
  if (e == 0xFF) wide |= (static_cast<uint64_t>(0x7FF) << 52) | (static_cast<uint64_t>(m) << 29);
  else if (e) wide |= (static_cast<uint64_t>(e + 896) << 52) | (static_cast<uint64_t>(m) << 29);
  memcpy(out, &wide, 8);
}
inline float unpackFloat(const uint8_t* in) {
  uint64_t wide;
  memcpy(&wide, in, 8);
  uint32_t sign = static_cast<uint32_t>(wide >> 63) << 31;
  int16_t e = static_cast<int16_t>((wide >> 52) & 0x7FF);
  uint32_t m = static_cast<uint32_t>(wide >> 29) & 0x7FFFFF, b = sign;
  if (e == 0x7FF) b |= 0x7F800000UL | ((wide << 12) ? (m | 0x400000UL) : 0);
  else if (e - 896 >= 0xFF) b |= 0x7F800000UL;
  else if (e - 896 > 0) b |= (static_cast<uint32_t>(e - 896) << 23) | m;
  float f;
  memcpy(&f, &b, 4);
  return f;
}

class Value {
 public:
  Value(Type t, const uint8_t* d, size_t n) : type_(t), data_(d), length_(n) {}
  Type type() const { return type_; }
  size_t size() const {
    if (type_ == Type::IntList || type_ == Type::FloatList) return length_ / 8;
    return type_ == Type::String || type_ == Type::Bytes ? length_ : 1;
  }
  long intAt(size_t i) const {
    if ((type_ == Type::Int || type_ == Type::IntList) && (i + 1) * 8 <= length_) {
      int32_t v;  // low 32 bits, little endian
      memcpy(&v, data_ + i * 8, 4);
      return v;
    }
    return static_cast<long>(floatAt(i));
  }
  float floatAt(size_t i) const {
    if (type_ == Type::Bool) return length_ && data_[0] ? 1 : 0;
    if ((i + 1) * 8 > length_) return 0;
    if (type_ == Type::Float || type_ == Type::FloatList) return unpackFloat(data_ + i * 8);
    if (type_ == Type::Int || type_ == Type::IntList) return static_cast<float>(intAt(i));
    return 0;
  }
  long toInt() const { return intAt(0); }
  float toFloat() const { return floatAt(0); }
  bool toBool() const { return floatAt(0) != 0; }
  // for text messages
  String toString() const {
    if (type_ == Type::String || type_ == Type::Bytes) {
      String s;
      s.reserve(length_);
      for (size_t i = 0; i < length_; ++i) s += static_cast<char>(data_[i]);
      return s;
    }
    return type_ == Type::Float ? String(toFloat()) : String(toInt());
  }

 private:
  Type type_;
  const uint8_t* data_;
  size_t length_;
};

class StreamDriver : public SerialDriver {
 public:
  explicit StreamDriver(Stream& s) : s_(s) {}
  size_t read(uint8_t* b, size_t max) override {
    size_t n = 0;
    while (n < max && s_.available() > 0) b[n++] = static_cast<uint8_t>(s_.read());
    return n;
  }
  size_t write(const uint8_t* b, size_t n) override { return s_.write(b, n); }
  uint32_t millis() override { return ::millis(); }
  void idle() override { yield(); }
  uint32_t random() override { return ::micros(); }

 private:
  Stream& s_;
};

class Chapar {
 public:
  typedef void (*Handler)(const Value&);
  typedef void (*AnyHandler)(const char* name, const Value&);

  // any port: Serial, Serial1, SoftwareSerial, ...
  template <class SerialType>
  explicit Chapar(SerialType& s)
      : port_(&s), start_(&startPort<SerialType>), driver_(s), protocol_(driver_) {
    protocol_.onMessage(&Chapar::receive, this);
  }
  Chapar(const Chapar&) = delete;

  void begin(uint32_t speed = 115200) {
    speed_ = speed;
    start_(port_, speed);
  }
  void update() {
    protocol_.update();
    if (millis() - beatAt_ >= 500) {
      beatAt_ = millis();
      protocol_.send(2 /* heartbeat */, nullptr, 0);
    }
  }
  bool isConnected() { return protocol_.heardWithin(2000); }

  bool send(const char* name, bool v) { uint8_t b = v; return put(name, Type::Bool, &b, 1); }
  bool send(const char* name, int v) { return send(name, static_cast<long>(v)); }
  bool send(const char* name, unsigned int v) { return send(name, static_cast<unsigned long>(v)); }
  bool send(const char* name, long v) { return putInt(name, v); }
  bool send(const char* name, unsigned long v) { return putInt(name, v); }
  bool send(const char* name, double v) {
    uint8_t w[8];
    packFloat(static_cast<float>(v), w);
    return put(name, Type::Float, w, 8);
  }
  bool send(const char* name, const char* v) { return put(name, Type::String, v, strlen(v)); }
  bool send(const char* name, const String& v) { return send(name, v.c_str()); }
  template <class T> bool sendSafe(const char* name, T v) {  // waits for ACK
    safe_ = true;
    return send(name, v);
  }

  // 2.0 names (preferred; the older ones still work)
  template <class T> bool sendValue(const char* name, T v) { return send(name, v); }
  template <class T> bool sendValueConfirmed(const char* name, T v) { return sendSafe(name, v); }
  bool onValueReceived(const char* name, Handler h) { return on(name, h); }
  void onAnyValueReceived(AnyHandler h) { onAny(h); }
  void processMessages() { update(); }
  bool isPeerConnected() { return isConnected(); }

  bool on(const char* name, Handler h) {  // name must stay valid: use a literal
    if (count_ >= CHAPAR_MAX_HANDLERS) return false;
    names_[count_] = name;
    handlers_[count_++] = h;
    return true;
  }
  void onAny(AnyHandler h) { any_ = h; }

 private:
  static const size_t MAX_NAME = 32;
  template <class S> static void startPort(void* p, uint32_t speed) { static_cast<S*>(p)->begin(speed); }

  bool putInt(const char* name, int64_t v) { return put(name, Type::Int, &v, 8); }
  bool put(const char* name, Type t, const void* data, size_t len) {
    bool safe = safe_;
    safe_ = false;
    size_t n = strlen(name);
    if (!n || n > MAX_NAME || n + 2 + len > CHAPAR_MAX_PAYLOAD) return false;
    uint8_t out[CHAPAR_MAX_PAYLOAD];
    out[0] = static_cast<uint8_t>(n);
    memcpy(out + 1, name, n);
    out[n + 1] = static_cast<uint8_t>(t);
    memcpy(out + n + 2, data, len);
    size_t total = n + 2 + len;
    if (!safe) return protocol_.send(1 /* value */, out, total) == Status::Ok;
    uint32_t wait = 100 + static_cast<uint32_t>(total + 16) * 20000UL / speed_;
    return protocol_.sendAndConfirm(1, out, total, wait) == Status::Ok;
  }
  static void receive(uint8_t id, const uint8_t* d, size_t len, void* self) {
    if (id != 1 || len < 2 || !d[0] || d[0] > MAX_NAME || len < d[0] + 2u) return;
    Chapar& c = *static_cast<Chapar*>(self);
    char name[MAX_NAME + 1];
    memcpy(name, d + 1, d[0]);
    name[d[0]] = 0;
    Value v(static_cast<Type>(d[d[0] + 1]), d + d[0] + 2, len - d[0] - 2);
    for (uint8_t i = 0; i < c.count_; ++i)
      if (!strcmp(c.names_[i], name)) c.handlers_[i](v);
    if (c.any_) c.any_(name, v);
  }

  void* port_;
  void (*start_)(void*, uint32_t);
  StreamDriver driver_;
  Protocol protocol_;
  const char* names_[CHAPAR_MAX_HANDLERS];
  Handler handlers_[CHAPAR_MAX_HANDLERS];
  AnyHandler any_ = nullptr;
  uint32_t speed_ = 115200, beatAt_ = 0;
  uint8_t count_ = 0;
  bool safe_ = false;
};
}
using chapar::Chapar;
using chapar::Value;
