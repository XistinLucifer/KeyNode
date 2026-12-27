#pragma once
#include <Arduino.h>

namespace motion {
bool begin(uint8_t threshold);  // false if no LIS3DH answers
bool triggered();               // true once per movement; clears the latch
}
