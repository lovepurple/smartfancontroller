#pragma once

#include <Arduino.h>

struct HardwareConfig {
  uint8_t temperaturePin = 2;
  uint8_t fanPwmPin = 0;
  uint16_t pwmFrequency = 25000;
};

struct ControlConfig {
  String mode = "auto";
  float minTempC = 30.0f;
  float maxTempC = 50.0f;
  uint8_t minDuty = 30;
  uint8_t maxDuty = 100;
  uint8_t manualDuty = 0;
  uint8_t sensorFailDuty = 100;
  unsigned long sensorIntervalMs = 2000;
};

struct WifiConfig {
  String ssid;
  String password;
  unsigned long connectTimeoutMs = 15000;
};

struct MqttConfig {
  bool enabled = false;
  String host;
  uint16_t port = 1883;
  String user;
  String password;
  String prefix = "smartfan";
  unsigned long publishIntervalMs = 10000;
};

struct AppConfig {
  String deviceId;
  HardwareConfig hardware;
  ControlConfig control;
  WifiConfig wifi;
  MqttConfig mqtt;
};
