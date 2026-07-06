#pragma once

#include <Arduino.h>
#include "FanConfig.h"

class FanController {
public:
  explicit FanController(ControlConfig &config);

  void setTemperature(float temperatureC, bool sensorOk);
  void setManual(uint8_t duty);
  void setAuto();
  void applyConfig();

  uint8_t duty() const;
  const String &mode() const;
  float temperatureC() const;
  bool sensorOk() const;

private:
  uint8_t computeAutoDuty() const;
  static uint8_t clampDuty(int value);

  ControlConfig &_config;
  float _temperatureC = NAN;
  bool _sensorOk = false;
  uint8_t _duty = 0;
};
