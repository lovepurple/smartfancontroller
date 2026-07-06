#include "TemperatureSensor.h"

TemperatureSensor::TemperatureSensor(uint8_t pin) : _oneWire(pin), _sensors(&_oneWire) {
}

void TemperatureSensor::begin() {
  _sensors.begin();
  _sensors.setResolution(12);
}

bool TemperatureSensor::read(float &temperatureC) {
  _sensors.requestTemperatures();
  const float value = _sensors.getTempCByIndex(0);
  if (value == DEVICE_DISCONNECTED_C || isnan(value) || value < -55.0f || value > 125.0f) {
    return false;
  }

  temperatureC = value;
  return true;
}
