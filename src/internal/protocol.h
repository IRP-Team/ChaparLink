// Packet layer: typed messages, CRC, ACK/retry, duplicate filtering, ping.
// Not thread-safe: use one Protocol from one thread/task.
#pragma once
#include "framing.h"
#include "driver.h"
namespace chapar {
enum class Status { Ok, TooLong, WriteFailed, Timeout, Busy };
struct Stats { uint32_t sent, received, crcErrors, overflows, retries, duplicates; };

class Protocol {
 public:
  typedef void (*Handler)(uint8_t type, const uint8_t* data, size_t len, void* user);

  explicit Protocol(SerialDriver& port) : driver_(port) {}
  void onMessage(Handler h, void* user = nullptr) { handler_ = h; user_ = user; }
  const Stats& stats() const { return stats_; }
  bool heardWithin(uint32_t ms) { return heard_ && now() - heardAt_ < ms; }
  uint32_t now();

  Status send(uint8_t type, const void* data, size_t len);          // fire and forget
  Status sendAndConfirm(uint8_t type, const void* data, size_t len,   // waits for ACK
                      uint32_t timeoutMs = 100, uint8_t retries = 3);
  Status ping(uint32_t timeoutMs = 200);
  void update();                                                      // call often

 private:
  enum Kind { DATA = 0, RELIABLE = 1, ACK = 2 };
  static const size_t HEADER = 4;  // kind, session, seq, type
  static const size_t RAW = HEADER + CHAPAR_MAX_PAYLOAD + 2;
  static const size_t WIRE = RAW + RAW / 254 + 3;

  size_t build(uint8_t kind, uint8_t session, uint8_t seq, uint8_t type,
               const void* data, size_t len, uint8_t* out);
  bool put(const uint8_t* p, size_t n) { return driver_.write(p, n) == n; }
  Status reliable(uint8_t type, const void* data, size_t len, uint32_t to, uint8_t retries);
  void handleFrame();

  SerialDriver& driver_;
  Handler handler_ = nullptr;
  void* user_ = nullptr;
  Stats stats_ = Stats();
  uint8_t rx_[WIRE], tx_[WIRE], rel_[WIRE], raw_[RAW];
  size_t rxLen_ = 0;
  bool overflow_ = false, polling_ = false, waiting_ = false, acked_ = false;
  bool haveSession_ = false, haveLast_ = false;
  uint32_t heardAt_ = 0;
  bool heard_ = false;
  uint8_t session_ = 0, seq_ = 0, waitSeq_ = 0, lastSession_ = 0, lastSeq_ = 0;
};
}
