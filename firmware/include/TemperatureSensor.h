#pragma once

#include <Arduino.h>
#include <DallasTemperature.h>
#include <OneWire.h>

class TemperatureSensor {
public:
  explicit TemperatureSensor(uint8_t pin);

  void begin();
  bool read(float &temperatureC);

private:
  OneWire _oneWire;
  DallasTemperature _sensors;
};
