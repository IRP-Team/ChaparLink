#include "protocol.h"
#include <string.h>
namespace chapar {

size_t Protocol::build(uint8_t kind, uint8_t session, uint8_t seq, uint8_t type,
                   const void* data, size_t len, uint8_t* out) {
  raw_[0] = kind; raw_[1] = session; raw_[2] = seq; raw_[3] = type;
  if (len) memcpy(raw_ + HEADER, data, len);
  uint16_t c = crc16(raw_, HEADER + len);
  raw_[HEADER + len] = static_cast<uint8_t>(c & 0xFF);
  raw_[HEADER + len + 1] = static_cast<uint8_t>(c >> 8);
  out[0] = 0;  // leading delimiter flushes line noise
  size_t n = cobsEncode(raw_, HEADER + len + 2, out + 1);
  out[n + 1] = 0;
  return n + 2;
}

Status Protocol::send(uint8_t type, const void* data, size_t len) {
  if (len > CHAPAR_MAX_PAYLOAD) return Status::TooLong;
  size_t n = build(DATA, 0, 0, type, data, len, tx_);
  if (!put(tx_, n)) return Status::WriteFailed;
  ++stats_.sent;
  return Status::Ok;
}

Status Protocol::sendAndConfirm(uint8_t type, const void* data, size_t len,
                          uint32_t timeoutMs, uint8_t retries) {
  if (len > CHAPAR_MAX_PAYLOAD) return Status::TooLong;
  if (polling_ || waiting_) return Status::Busy;  // not allowed inside a handler
  return reliable(type, data, len, timeoutMs, retries);
}

Status Protocol::reliable(uint8_t type, const void* data, size_t len,
                      uint32_t timeoutMs, uint8_t retries) {
  if (!haveSession_) { session_ = static_cast<uint8_t>(driver_.random()); haveSession_ = true; }
  waitSeq_ = ++seq_;
  size_t n = build(RELIABLE, session_, waitSeq_, type, data, len, rel_);
  waiting_ = true;
  acked_ = false;
  Status result = Status::Timeout;
  for (uint32_t attempt = 0; attempt <= retries && !acked_; ++attempt) {
    if (attempt) ++stats_.retries;
    if (!put(rel_, n)) { result = Status::WriteFailed; continue; }
    uint32_t start = driver_.millis();
    do {
      update();
      if (!acked_) driver_.idle();
    } while (!acked_ && driver_.millis() - start < timeoutMs);
  }
  waiting_ = false;
  if (acked_) { ++stats_.sent; return Status::Ok; }
  return result;
}

Status Protocol::ping(uint32_t timeoutMs) {
  if (polling_ || waiting_) return Status::Busy;
  return reliable(0, nullptr, 0, timeoutMs, 0);  // type 0 is reserved for ping
}

void Protocol::update() {
  if (polling_) return;
  polling_ = true;
  uint8_t chunk[64];
  // bounded, so a continuous stream cannot block the caller forever
  for (int round = 0; round < 16; ++round) {
    size_t n = driver_.read(chunk, sizeof(chunk));
    if (!n) break;
    for (size_t i = 0; i < n; ++i) {
      if (chunk[i] == 0) {
        if (overflow_) ++stats_.overflows;
        else if (rxLen_) handleFrame();
        rxLen_ = 0;
        overflow_ = false;
      } else if (rxLen_ < WIRE) {
        rx_[rxLen_++] = chunk[i];
      } else {
        overflow_ = true;
      }
    }
  }
  polling_ = false;
}

uint32_t Protocol::now() { return driver_.millis(); }

void Protocol::handleFrame() {
  size_t n = cobsDecode(rx_, rxLen_, rx_);
  if (n < HEADER + 2 || n > RAW ||
      crc16(rx_, n - 2) != static_cast<uint16_t>(rx_[n - 2] | (rx_[n - 1] << 8))) {
    ++stats_.crcErrors;
    return;
  }
  heard_ = true;
  heardAt_ = driver_.millis();
  uint8_t kind = rx_[0], session = rx_[1], seq = rx_[2], type = rx_[3];
  if (kind == ACK) {
    if (waiting_ && session == session_ && seq == waitSeq_) acked_ = true;
    return;
  }
  if (kind == RELIABLE) {
    uint8_t ack[16];
    size_t m = build(ACK, session, seq, type, nullptr, 0, ack);
    put(ack, m);
    if (haveLast_ && session == lastSession_ && seq == lastSeq_) { ++stats_.duplicates; return; }
    haveLast_ = true; lastSession_ = session; lastSeq_ = seq;
    if (type == 0) return;  // ping
  } else if (kind != DATA) {
    return;
  }
  ++stats_.received;
  if (handler_) handler_(type, rx_ + HEADER, n - HEADER - 2, user_);
}
}
