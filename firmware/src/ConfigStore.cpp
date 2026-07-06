#include "ConfigStore.h"

#include <ArduinoJson.h>
#include <LittleFS.h>

ConfigStore::ConfigStore(const char *path) : _path(path) {
}

bool ConfigStore::begin() {
  LittleFSConfig fileSystemConfig;
  fileSystemConfig.setAutoFormat(true);
  LittleFS.setConfig(fileSystemConfig);
  return LittleFS.begin();
}

bool ConfigStore::load(AppConfig &config) {
  setDefaults(config);

  if (!LittleFS.exists(_path)) {
    return save(config);
  }

  File file = LittleFS.open(_path, "r");
  if (!file) {
    return false;
  }

  const String json = file.readString();
  file.close();

  String error;
  applyJson(config, json, true, &error);
  return error.length() == 0;
}

bool ConfigStore::save(const AppConfig &config) {
  File file = LittleFS.open(_path, "w");
  if (!file) {
    return false;
  }

  file.print(toJson(config, true));
  file.close();
  return true;
}

bool ConfigStore::reset(AppConfig &config) {
  setDefaults(config);
  return save(config);
}

bool ConfigStore::updateFromJson(AppConfig &config, const String &json, String &error) {
  applyJson(config, json, true, &error);
  if (error.length() > 0) {
    return false;
  }

  return save(config);
}

String ConfigStore::toJson(const AppConfig &config, bool includeSecrets) const {
  StaticJsonDocument<2048> doc;
  doc["deviceId"] = config.deviceId;

  JsonObject hardware = doc.createNestedObject("hardware");
  hardware["temperaturePin"] = config.hardware.temperaturePin;
  hardware["fanPwmPin"] = config.hardware.fanPwmPin;
  hardware["pwmFrequency"] = config.hardware.pwmFrequency;

  JsonObject control = doc.createNestedObject("control");
  control["mode"] = config.control.mode;
  control["minTempC"] = config.control.minTempC;
  control["maxTempC"] = config.control.maxTempC;
  control["minDuty"] = config.control.minDuty;
  control["maxDuty"] = config.control.maxDuty;
  control["manualDuty"] = config.control.manualDuty;
  control["sensorFailDuty"] = config.control.sensorFailDuty;
  control["sensorIntervalMs"] = config.control.sensorIntervalMs;

  JsonObject wifi = doc.createNestedObject("wifi");
  wifi["ssid"] = config.wifi.ssid;
  wifi["passwordSet"] = config.wifi.password.length() > 0;
  wifi["connectTimeoutMs"] = config.wifi.connectTimeoutMs;
  if (includeSecrets) {
    wifi["password"] = config.wifi.password;
  }

  JsonObject mqtt = doc.createNestedObject("mqtt");
  mqtt["enabled"] = config.mqtt.enabled;
  mqtt["host"] = config.mqtt.host;
  mqtt["port"] = config.mqtt.port;
  mqtt["user"] = config.mqtt.user;
  mqtt["passwordSet"] = config.mqtt.password.length() > 0;
  mqtt["prefix"] = config.mqtt.prefix;
  mqtt["publishIntervalMs"] = config.mqtt.publishIntervalMs;
  if (includeSecrets) {
    mqtt["password"] = config.mqtt.password;
  }

  String output;
  serializeJson(doc, output);
  return output;
}

void ConfigStore::setDefaults(AppConfig &config) const {
  config = AppConfig();
  config.deviceId = "esp01-" + String(ESP.getChipId(), HEX);
}

void ConfigStore::applyJson(AppConfig &config, const String &json, bool allowSecrets, String *error) const {
  StaticJsonDocument<2048> doc;
  const DeserializationError jsonError = deserializeJson(doc, json);
  if (jsonError) {
    if (error != nullptr) {
      *error = jsonError.c_str();
    }
    return;
  }

  if (doc["deviceId"].is<const char *>()) {
    config.deviceId = doc["deviceId"].as<String>();
  }

  JsonObjectConst hardware = doc["hardware"];
  if (!hardware.isNull()) {
    config.hardware.temperaturePin = hardware["temperaturePin"] | config.hardware.temperaturePin;
    config.hardware.fanPwmPin = hardware["fanPwmPin"] | config.hardware.fanPwmPin;
    config.hardware.pwmFrequency = hardware["pwmFrequency"] | config.hardware.pwmFrequency;
  }

  JsonObjectConst control = doc["control"];
  if (!control.isNull()) {
    if (control["mode"].is<const char *>()) {
      config.control.mode = control["mode"].as<String>();
    }
    config.control.minTempC = control["minTempC"] | config.control.minTempC;
    config.control.maxTempC = control["maxTempC"] | config.control.maxTempC;
    config.control.minDuty = control["minDuty"] | config.control.minDuty;
    config.control.maxDuty = control["maxDuty"] | config.control.maxDuty;
    config.control.manualDuty = control["manualDuty"] | config.control.manualDuty;
    config.control.sensorFailDuty = control["sensorFailDuty"] | config.control.sensorFailDuty;
    config.control.sensorIntervalMs = control["sensorIntervalMs"] | config.control.sensorIntervalMs;
  }

  JsonObjectConst wifi = doc["wifi"];
  if (!wifi.isNull()) {
    if (wifi["ssid"].is<const char *>()) {
      config.wifi.ssid = wifi["ssid"].as<String>();
    }
    if (allowSecrets && wifi["password"].is<const char *>()) {
      config.wifi.password = wifi["password"].as<String>();
    }
    config.wifi.connectTimeoutMs = wifi["connectTimeoutMs"] | config.wifi.connectTimeoutMs;
  }

  JsonObjectConst mqtt = doc["mqtt"];
  if (!mqtt.isNull()) {
    config.mqtt.enabled = mqtt["enabled"] | config.mqtt.enabled;
    if (mqtt["host"].is<const char *>()) {
      config.mqtt.host = mqtt["host"].as<String>();
    }
    config.mqtt.port = mqtt["port"] | config.mqtt.port;
    if (mqtt["user"].is<const char *>()) {
      config.mqtt.user = mqtt["user"].as<String>();
    }
    if (allowSecrets && mqtt["password"].is<const char *>()) {
      config.mqtt.password = mqtt["password"].as<String>();
    }
    if (mqtt["prefix"].is<const char *>()) {
      config.mqtt.prefix = mqtt["prefix"].as<String>();
    }
    config.mqtt.publishIntervalMs = mqtt["publishIntervalMs"] | config.mqtt.publishIntervalMs;
  }

  if (error != nullptr) {
    error->clear();
  }
}
