#include "motion.h"
#include <Wire.h>

namespace {
uint8_t addr = 0;

void writeReg(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

int readReg(uint8_t reg) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return -1;
  if (Wire.requestFrom(addr, (uint8_t)1) != 1) return -1;
  return Wire.read();
}
}

namespace motion {
bool begin(uint8_t threshold) {
  addr = 0;
  for (uint8_t a : {0x18, 0x19}) {
    addr = a;
    if (readReg(0x0F) == 0x33) break;  // WHO_AM_I
    addr = 0;
  }
  if (!addr) return false;

  writeReg(0x20, 0x2F);       // 10 Hz, low power, X/Y/Z on
  writeReg(0x21, 0x01);       // high-pass filter on INT1 (ignores gravity)
  writeReg(0x22, 0x40);       // route interrupt 1 to INT1 pin
  writeReg(0x23, 0x00);       // +/-2 g
  writeReg(0x24, 0x08);       // latch until INT1_SRC is read
  writeReg(0x32, threshold);
  writeReg(0x33, 0x00);
  readReg(0x26);              // reset filter reference
  writeReg(0x30, 0x2A);       // any axis high
  return true;
}

bool triggered() {
  if (!addr) return false;
  int src = readReg(0x31);
  return src >= 0 && (src & 0x40);
}
}
