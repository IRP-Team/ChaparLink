// ChaparLink: the only file you need to include
#pragma once
#if defined(ARDUINO) && !defined(ARDUINO_ARCH_ESP32)
#include "lite/ChaparLite.h"  // AVR, SAMD, RP2040, ESP8266, STM32, ...
#else
#include "Chapar.h"           // ESP32 and Linux: every feature
#endif
