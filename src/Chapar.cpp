#if !defined(ARDUINO) || defined(ARDUINO_ARCH_ESP32)  // other boards use lite/
#include "Chapar.h"

namespace chapar {

#if defined(ARDUINO) || defined(ESP_PLATFORM)
void Chapar::taskMain(void* self) {
  Chapar& c = *static_cast<Chapar*>(self);
  for (;;) {
    { Guard guard(c.mutex_); if (c.stop_) { c.alive_ = false; break; } }
    c.update();
    vTaskDelay(1);
  }
  c.running_ = false;
  vTaskDelete(nullptr);
}
bool Chapar::startBackground() {
  Guard guard(mutex_);
  if (alive_) { stop_ = false; return true; }
  while (running_) vTaskDelay(1);  // old task is finishing
  alive_ = true;
  stop_ = false;
  running_ = true;
  if (xTaskCreate(&Chapar::taskMain, "chapar", 8192, this, 2, &task_) != pdPASS) running_ = alive_ = false;
  return running_;
}
void Chapar::stopBackground() {
  stop_ = true;
  if (xTaskGetCurrentTaskHandle() == task_) return;  // the task ends by itself
  { Guard guard(mutex_); if (updating_) return; }  // in a handler: waiting would deadlock
  while (running_) vTaskDelay(1);
}
#else
bool Chapar::startBackground() {
  Guard guard(mutex_);
  if (alive_) { stop_ = false; return true; }
  if (thread_.joinable()) thread_.join();  // its loop has already exited
  stop_ = false;
  alive_ = true;
  thread_ = std::thread([this] {
    for (;;) {
      { Guard g(mutex_); if (stop_) { alive_ = false; break; } }
      update();
      driver_.idle();
    }
  });
  return true;
}
void Chapar::stopBackground() {
  stop_ = true;
  if (thread_.get_id() == std::this_thread::get_id()) return;
  { Guard guard(mutex_); if (updating_) return; }  // in a handler: waiting would deadlock
  if (thread_.joinable()) thread_.join();
}
#endif

void Chapar::update() {
  Guard guard(mutex_);
  struct Depth { int& d; Depth(int& x) : d(x) { ++d; } ~Depth() { --d; } } depth(updating_);
  protocol_.update();
  if (inUpdate_) return;
  inUpdate_ = true;
  uint32_t now = driver_.millis();
  if (!beaten_ || now - beatAt_ >= 500) {
    beaten_ = true;
    beatAt_ = now;
    protocol_.send(BEAT, nullptr, 0);
  }
  bool alive = isConnected();
  if (alive != wasAlive_) {
    wasAlive_ = alive;
    Task t = alive ? connected_ : disconnected_;
    if (t) t();
  }
  for (size_t i = 0; i < timers_.size(); ++i) {
    if (driver_.millis() - timers_[i].last < timers_[i].period) continue;
    timers_[i].last = driver_.millis();
    Task t = timers_[i].task;
    t();
  }
  inUpdate_ = false;
}

bool Chapar::sendValue(const char* name, const Data& data, bool confirmed) {
  Guard guard(mutex_);
  size_t n = pack(0, name, data);
  if (!n) return false;
  trace(true, name, data.value());
  return transmit(VALUE, n, confirmed);
}

bool Chapar::sendBig(const char* name, const void* data, size_t size) {
  Guard guard(mutex_);
  size_t n = strlen(name);
  if (n == 0 || n > MAX_NAME) return fail("name must be 1..32 characters");
  const uint8_t* p = static_cast<const uint8_t*>(data);
  size_t room = CHAPAR_MAX_PAYLOAD - n - 9, offset = 0;
  do {
    size_t part = size - offset < room ? size - offset : room;
    uint32_t head[2] = {static_cast<uint32_t>(offset), static_cast<uint32_t>(size)};
    out_[0] = static_cast<uint8_t>(n);
    memcpy(out_ + 1, name, n);
    memcpy(out_ + 1 + n, head, 8);
    if (part) memcpy(out_ + 9 + n, p + offset, part);
    if (!transmit(BIG, 9 + n + part, true)) return false;
    offset += part;
  } while (offset < size);
  return true;
}

Data Chapar::get(const char* name) const {
  Guard guard(mutex_);
  auto it = latest_.find(name);
  return it == latest_.end() ? Data() : it->second;
}

Data Chapar::ask(const char* name, const Data& argument, uint32_t timeoutMs) {
  Guard guard(mutex_);
  size_t n = pack(1, name, argument);
  if (!n) return Data();
  out_[0] = ++askId_;
  reply_ = Data();
  replied_ = false;
  waiting_ = true;
  bool sent = transmit(ASK, n, true);
  uint32_t start = driver_.millis();
  while (sent && !replied_ && driver_.millis() - start < timeoutMs) { update(); driver_.idle(); }
  waiting_ = false;
  if (sent) lastError_ = !replied_ ? "no reply" : reply_.ok() ? "" : "other side cannot answer that";
  return reply_;
}

size_t Chapar::pack(size_t skip, const char* name, const Data& data) {
  size_t n = strlen(name);
  size_t len = data.value().rawLength();
  if (n == 0 || n > MAX_NAME) { fail("name must be 1..32 characters"); return 0; }
  if (skip + n + 2 + len > CHAPAR_MAX_PAYLOAD) { fail("too long, use sendBig"); return 0; }
  uint8_t* p = out_ + skip;
  p[0] = static_cast<uint8_t>(n);
  memcpy(p + 1, name, n);
  p[n + 1] = static_cast<uint8_t>(data.type());
  if (len) memcpy(p + n + 2, data.value().rawData(), len);
  return skip + n + 2 + len;
}

bool Chapar::transmit(uint8_t id, size_t n, bool confirmed) {
  // slow speeds need more time: allow for the frame to travel twice
  uint32_t wait = 100 + static_cast<uint32_t>(n + 16) * 20000u / speed_;
  Status s = confirmed ? protocol_.sendAndConfirm(id, out_, n, wait) : protocol_.send(id, out_, n);
  lastError_ = s == Status::Ok ? "" : s == Status::Timeout ? "no answer from other side"
             : s == Status::Busy ? "cannot wait inside a handler" : "could not send";
  return s == Status::Ok;
}

void Chapar::dispatch(uint8_t id, const uint8_t* d, size_t n, void* self) {
  static_cast<Chapar*>(self)->receive(id, d, n);
}

void Chapar::receive(uint8_t id, const uint8_t* d, size_t n) {
  if (id == BIG) { receiveBig(d, n); return; }
  if (id != VALUE && id != ASK && id != REPLY) return;
  uint8_t askId = 0;
  if (id != VALUE) {
    if (!n) return;
    askId = *d++;
    --n;
  }
  if (n < 2 || d[0] == 0 || d[0] > MAX_NAME || n < d[0] + 2u) return;
  std::string name(reinterpret_cast<const char*>(d + 1), d[0]);
  Value v(static_cast<Type>(d[d[0] + 1]), d + d[0] + 2, n - d[0] - 2);
  trace(false, name.c_str(), v);
  if (id == REPLY) {
    if (waiting_ && askId == askId_) {
      replied_ = true;
      if (v.type() != static_cast<Type>(0)) reply_ = Data(v);
    }
  } else if (id == ASK) {
    auto it = answerers_.find(name);
    Answerer f = it == answerers_.end() ? Answerer() : it->second;  // copy: may re-register
    Data result = f ? f(v) : Data();
    size_t len = pack(1, name.c_str(), result);
    if (!len) return;
    out_[0] = askId;
    if (!result.ok()) out_[name.size() + 2] = 0;  // type 0 = no answer
    transmit(REPLY, len, false);
  } else {
    if (latest_.count(name) || latest_.size() < 32) latest_[name] = Data(v);
    auto it = handlers_.find(name);
    if (it != handlers_.end()) { ValueHandler h = it->second; h(v); }
    if (any_) any_(name.c_str(), v);
  }
}

void Chapar::receiveBig(const uint8_t* d, size_t n) {
  if (n < 9 || d[0] == 0 || d[0] > MAX_NAME || n < d[0] + 9u) return;
  std::string name(reinterpret_cast<const char*>(d + 1), d[0]);
  uint32_t head[2];
  memcpy(head, d + 1 + d[0], 8);
  auto it = bigHandlers_.find(name);
  if (it == bigHandlers_.end() || head[1] > maxBig_) return;
  if (head[0] == 0) { big_.clear(); bigName_ = name; }
  size_t part = n - d[0] - 9;
  if (name != bigName_ || head[0] != big_.size() || big_.size() + part > head[1]) return;
  big_.insert(big_.end(), d + d[0] + 9, d + n);
  if (big_.size() == head[1]) {
    std::vector<uint8_t> done;
    done.swap(big_);
    bigName_.clear();
    BigHandler h = it->second;
    h(done.data(), done.size());
  }
}
}
#endif
