#include "FanController.h"

FanController::FanController(ControlConfig &config) : _config(config) {
  applyConfig();
}

void FanController::setTemperature(float temperatureC, bool sensorOk) {
  _temperatureC = temperatureC;
  _sensorOk = sensorOk;
  applyConfig();
}

void FanController::setManual(uint8_t duty) {
  _config.mode = "manual";
  _config.manualDuty = clampDuty(duty);
  applyConfig();
}

void FanController::setAuto() {
  _config.mode = "auto";
  applyConfig();
}

void FanController::applyConfig() {
  _config.minDuty = clampDuty(_config.minDuty);
  _config.maxDuty = clampDuty(_config.maxDuty);
  _config.manualDuty = clampDuty(_config.manualDuty);
  _config.sensorFailDuty = clampDuty(_config.sensorFailDuty);

  if (_config.maxTempC <= _config.minTempC) {
    _config.maxTempC = _config.minTempC + 1.0f;
  }

  if (_config.mode == "manual") {
    _duty = _config.manualDuty;
    return;
  }

  _config.mode = "auto";
  _duty = computeAutoDuty();
}

uint8_t FanController::duty() const {
  return _duty;
}

const String &FanController::mode() const {
  return _config.mode;
}

float FanController::temperatureC() const {
  return _temperatureC;
}

bool FanController::sensorOk() const {
  return _sensorOk;
}

uint8_t FanController::computeAutoDuty() const {
  if (!_sensorOk || isnan(_temperatureC)) {
    return _config.sensorFailDuty;
  }

  if (_temperatureC <= _config.minTempC) {
    return 0;
  }

  if (_temperatureC >= _config.maxTempC) {
    return _config.maxDuty;
  }

  const float ratio = (_temperatureC - _config.minTempC) / (_config.maxTempC - _config.minTempC);
  const int duty = static_cast<int>(_config.minDuty + ratio * (_config.maxDuty - _config.minDuty) + 0.5f);
  return clampDuty(duty);
}

uint8_t FanController::clampDuty(int value) {
  if (value < 0) {
    return 0;
  }

  if (value > 100) {
    return 100;
  }

  return static_cast<uint8_t>(value);
}
