// A received value. It knows its own type and converts to what you ask for.
// Valid only inside the handler: copy the result if you need it later.
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>

namespace chapar {

enum class Type : uint8_t { Bool = 1, Int, Float, String, Bytes, IntList, FloatList };

class Value {
 public:
  Value(Type type, const uint8_t* data, size_t length) : type_(type), data_(data), length_(length) {}

  Type type() const { return type_; }
  int64_t toInt() const { return intAt(0); }
  double toFloat() const { return floatAt(0); }
  bool toBool() const { return floatAt(0) != 0; }
  std::string toString() const {
    if (type_ == Type::String || type_ == Type::Bytes)
      return std::string(reinterpret_cast<const char*>(data_), length_);
    std::string out;
    for (size_t i = 0; i < size(); ++i) {
      char b[32];
      if (type_ == Type::Float || type_ == Type::FloatList) snprintf(b, sizeof(b), "%g", floatAt(i));
      else snprintf(b, sizeof(b), "%lld", static_cast<long long>(intAt(i)));
      if (i) out += ",";
      out += b;
    }
    return out;
  }

  // lists: size() items, read with intAt(i) / floatAt(i)
  size_t size() const {
    if (type_ == Type::IntList || type_ == Type::FloatList) return length_ / 8;
    return type_ == Type::String || type_ == Type::Bytes ? length_ : 1;
  }
  int64_t intAt(size_t i) const {
    if (type_ == Type::Int || type_ == Type::IntList) return number<int64_t>(i);
    double d = floatAt(i);
    if (!(d > -9.2e18 && d < 9.2e18)) return 0;  // NaN or too large
    return static_cast<int64_t>(d);
  }
  double floatAt(size_t i) const {
    if (type_ == Type::Float || type_ == Type::FloatList) return number<double>(i);
    if (type_ == Type::Int || type_ == Type::IntList) return static_cast<double>(number<int64_t>(i));
    if (type_ == Type::Bool) return length_ && data_[0] ? 1 : 0;
    return strtod(toString().c_str(), nullptr);
  }

  const uint8_t* rawData() const { return data_; }
  size_t rawLength() const { return length_; }

 private:
  template <class T> T number(size_t i) const {
    T v = 0;
    if ((i + 1) * 8 <= length_) memcpy(&v, data_ + i * 8, 8);  // little endian
    return v;
  }
  Type type_;
  const uint8_t* data_;
  size_t length_;
};
}
