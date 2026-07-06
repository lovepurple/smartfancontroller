#pragma once

#include <Arduino.h>

class PwmFanDriver {
public:
  void begin(uint8_t pin, uint16_t frequency);
  void writeDuty(uint8_t duty);
  uint8_t lastDuty() const;

private:
  uint8_t _pin = 0;
  uint8_t _lastDuty = 0;
};
