#if defined(__linux__) && !defined(ARDUINO) && !defined(ESP_PLATFORM)
#include "linux_driver.h"
#include <errno.h>
#include <fcntl.h>
#include <linux/serial.h>
#include <poll.h>
#include <string.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>
#include <random>
namespace chapar {
static speed_t speedOf(uint32_t b) {
  switch (b) {
    case 1200: return B1200;       case 2400: return B2400;
    case 4800: return B4800;       case 9600: return B9600;
    case 19200: return B19200;     case 38400: return B38400;
    case 57600: return B57600;     case 115200: return B115200;
    case 230400: return B230400;   case 460800: return B460800;
    case 500000: return B500000;   case 921600: return B921600;
    case 1000000: return B1000000; case 1500000: return B1500000;
    case 2000000: return B2000000; case 3000000: return B3000000;
    case 4000000: return B4000000; default: return B0;
  }
}
bool LinuxDriver::fail(const char* what) {
  error_ = std::string(what) + ": " + strerror(errno);
  drop();
  return false;
}
void LinuxDriver::drop() { if (fd_ >= 0) ::close(fd_); fd_ = -1; }
void LinuxDriver::close() { wanted_ = false; drop(); }

bool LinuxDriver::open(const std::string& path, const Settings& cfg) {
  close();
  path_ = path; cfg_ = cfg;
  wanted_ = openFd();
  return wanted_;
}

bool LinuxDriver::openFd() {
  speed_t code = speedOf(cfg_.speed);
  if (code == B0) { error_ = "unsupported speed rate"; return false; }
  fd_ = ::open(path_.c_str(), O_RDWR | O_NOCTTY | O_NONBLOCK | O_CLOEXEC);
  if (fd_ < 0) return fail("open");
  termios t;
  if (tcgetattr(fd_, &t)) return fail("tcgetattr");
  cfmakeraw(&t);
  t.c_cflag &= ~(CSIZE | PARENB | PARODD | CSTOPB | CRTSCTS);
  t.c_cflag |= CLOCAL | CREAD;
  t.c_cflag |= cfg_.dataBits == 5 ? CS5 : cfg_.dataBits == 6 ? CS6 : cfg_.dataBits == 7 ? CS7 : CS8;
  if (cfg_.parity != Parity::None) t.c_cflag |= PARENB;
  if (cfg_.parity == Parity::Odd) t.c_cflag |= PARODD;
  if (cfg_.stopBits == 2) t.c_cflag |= CSTOPB;
  if (cfg_.flowControl) t.c_cflag |= CRTSCTS;
  t.c_iflag &= ~(IXON | IXOFF | IXANY);
  cfsetispeed(&t, code);
  cfsetospeed(&t, code);
  if (tcsetattr(fd_, TCSANOW, &t)) return fail("tcsetattr");
  if (cfg_.rs485) {
    serial_rs485 r;
    memset(&r, 0, sizeof(r));
    r.flags = SER_RS485_ENABLED | SER_RS485_RTS_ON_SEND;
    if (ioctl(fd_, TIOCSRS485, &r)) return fail("rs485 not supported");
  }
  tcflush(fd_, TCIOFLUSH);
  error_.clear();
  return true;
}

size_t LinuxDriver::read(uint8_t* buf, size_t max) {
  if (fd_ < 0) {
    if (!wanted_ || millis() - lastTry_ < 1000) return 0;
    lastTry_ = millis();
    if (!openFd()) return 0;
  }
  pollfd p = {fd_, POLLIN, 0};
  if (::poll(&p, 1, 0) <= 0) return 0;
  if (p.revents & POLLIN) {
    ssize_t n = ::read(fd_, buf, max);
    if (n > 0) return static_cast<size_t>(n);
    if (n < 0 && (errno == EAGAIN || errno == EINTR)) return 0;
  }
  error_ = "device disconnected";
  drop();
  return 0;
}

size_t LinuxDriver::write(const uint8_t* buf, size_t n) {
  size_t done = 0;
  while (fd_ >= 0 && done < n) {
    ssize_t w = ::write(fd_, buf + done, n - done);
    if (w > 0) { done += static_cast<size_t>(w); continue; }
    if (w < 0 && errno == EINTR) continue;
    if (w < 0 && errno != EAGAIN) { fail("write"); break; }
    pollfd p = {fd_, POLLOUT, 0};
    if (::poll(&p, 1, 500) <= 0) break;  // stuck (e.g. CTS held)
  }
  return done;
}

uint32_t LinuxDriver::millis() {
  timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return static_cast<uint32_t>(t.tv_sec * 1000ULL + t.tv_nsec / 1000000);
}
void LinuxDriver::idle() {
  if (fd_ < 0) { usleep(1000); return; }
  pollfd p = {fd_, POLLIN, 0};
  ::poll(&p, 1, 1);
}
uint32_t LinuxDriver::random() { std::random_device r; return r(); }
}
#endif
