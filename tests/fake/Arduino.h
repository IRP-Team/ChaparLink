// Minimal Arduino stand-in so the lite version can be tested on Linux
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string>
#include <unistd.h>
#include <fcntl.h>
#include <time.h>
struct String : std::string {
  String() {}
  template <class T> explicit String(T v) : std::string(std::to_string(v)) {}
};
inline uint32_t micros() { timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1000000ULL + t.tv_nsec / 1000; }
inline uint32_t millis() { timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1000ULL + t.tv_nsec / 1000000; }
inline void yield() { usleep(200); }
struct Stream {
  int fd = -1, next = -1;
  void begin(uint32_t) {}
  int available() { uint8_t c; if (next < 0 && ::read(fd, &c, 1) == 1) next = c; return next >= 0; }
  int read() { int c = next; next = -1; return c; }
  size_t write(const uint8_t* b, size_t n) { ssize_t w = ::write(fd, b, n); return w > 0 ? w : 0; }
};
