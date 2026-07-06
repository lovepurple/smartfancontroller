#include "PwmFanDriver.h"

void PwmFanDriver::begin(uint8_t pin, uint16_t frequency) {
  _pin = pin;
  pinMode(_pin, OUTPUT);
  analogWriteRange(1023);
  analogWriteFreq(frequency);
  writeDuty(0);
}

void PwmFanDriver::writeDuty(uint8_t duty) {
  _lastDuty = duty > 100 ? 100 : duty;
  analogWrite(_pin, map(_lastDuty, 0, 100, 0, 1023));
}

uint8_t PwmFanDriver::lastDuty() const {
  return _lastDuty;
}
