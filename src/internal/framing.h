// CRC16-CCITT and COBS framing. No platform code here.
#pragma once
#include <stddef.h>
#include <stdint.h>
namespace chapar {
inline uint16_t crc16(const uint8_t* p, size_t n) {
  static const uint16_t table[16] = {
      0x0000, 0x1021, 0x2042, 0x3063, 0x4084, 0x50A5, 0x60C6, 0x70E7,
      0x8108, 0x9129, 0xA14A, 0xB16B, 0xC18C, 0xD1AD, 0xE1CE, 0xF1EF};
  uint16_t c = 0xFFFF;
  while (n--) {
    uint8_t b = *p++;
    c = static_cast<uint16_t>((c << 4) ^ table[(c >> 12) ^ (b >> 4)]);
    c = static_cast<uint16_t>((c << 4) ^ table[(c >> 12) ^ (b & 0x0F)]);
  }
  return c;
}
// out needs n + n/254 + 1 bytes
inline size_t cobsEncode(const uint8_t* in, size_t n, uint8_t* out) {
  size_t w = 1, codeAt = 0;
  uint8_t code = 1;
  for (size_t i = 0; i < n; ++i) {
    if (in[i]) { out[w++] = in[i]; ++code; }
    if (!in[i] || code == 0xFF) { out[codeAt] = code; codeAt = w++; code = 1; }
  }
  out[codeAt] = code;
  return w;
}
// safe in place (out == in); returns 0 on malformed input
inline size_t cobsDecode(const uint8_t* in, size_t n, uint8_t* out) {
  size_t r = 0, w = 0;
  while (r < n) {
    uint8_t code = in[r++];
    if (!code || r + code - 1 > n) return 0;
    for (uint8_t i = 1; i < code; ++i) out[w++] = in[r++];
    if (code != 0xFF && r < n) out[w++] = 0;
  }
  return w;
}
}
