// Anything you can send. Built automatically from bool, numbers, text, ...
#pragma once
#include <type_traits>
#include <vector>
#include "Value.h"
#if defined(ARDUINO)
#include <Arduino.h>
#endif

namespace chapar {
class Data {
 public:
  Data() {}  // empty: ok() is false
  template <class T, typename std::enable_if<std::is_same<T, bool>::value, int>::type = 0>
  Data(T v) : ok_(true), type_(Type::Bool), bytes_(1, v ? 1 : 0) {}
  template <class T, typename std::enable_if<std::is_integral<T>::value &&
                                             !std::is_same<T, bool>::value, int>::type = 0>
  Data(T v) : ok_(true), type_(Type::Int) { add(static_cast<int64_t>(v)); }
  template <class T, typename std::enable_if<std::is_floating_point<T>::value, int>::type = 0>
  Data(T v) : ok_(true), type_(Type::Float) { add(static_cast<double>(v)); }
  Data(const char* v) : ok_(true), type_(Type::String), bytes_(v) {}
  Data(const std::string& v) : ok_(true), type_(Type::String), bytes_(v) {}
#if defined(ARDUINO)
  Data(const String& v) : ok_(true), type_(Type::String), bytes_(v.c_str()) {}
#endif
  Data(const Value& v) : ok_(true), type_(v.type()),
      bytes_(reinterpret_cast<const char*>(v.rawData()), v.rawLength()) {}

  template <class T> static Data list(const T* items, size_t count) {
    static_assert(std::is_arithmetic<T>::value, "lists hold numbers");
    typedef typename std::conditional<std::is_floating_point<T>::value, double, int64_t>::type Wire;
    Data d;
    d.ok_ = true;
    d.type_ = std::is_floating_point<T>::value ? Type::FloatList : Type::IntList;
    for (size_t i = 0; i < count; ++i) d.add(static_cast<Wire>(items[i]));
    return d;
  }
  static Data bytes(const void* p, size_t n) {
    Data d;
    d.ok_ = true;
    d.type_ = Type::Bytes;
    d.bytes_.assign(static_cast<const char*>(p), n);
    return d;
  }

  bool ok() const { return ok_; }
  Type type() const { return type_; }
  Value value() const {
    return Value(type_, reinterpret_cast<const uint8_t*>(bytes_.data()), bytes_.size());
  }

 private:
  template <class T> void add(T v) { bytes_.append(reinterpret_cast<const char*>(&v), sizeof(v)); }
  bool ok_ = false;
  Type type_ = Type::Bytes;
  std::string bytes_;
};
}
