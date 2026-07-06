#include <Arduino.h>
#include <ArduinoJson.h>
#include <ESP8266WiFi.h>
#include <LittleFS.h>

#include "ConfigStore.h"
#include "FanController.h"
#include "MqttService.h"
#include "PwmFanDriver.h"
#include "TemperatureSensor.h"
#include "WebApi.h"

#if __has_include("LocalConfig.h")
#include "LocalConfig.h"
#endif

AppConfig config;
ConfigStore configStore;
FanController controller(config.control);
TemperatureSensor *temperatureSensor = nullptr;
PwmFanDriver fanDriver;
WebApi webApi(config, configStore, controller);
MqttService mqttService(config, configStore, controller);

unsigned long lastSensorReadAt = 0;

void applyLocalConfig() {
#ifdef SMARTFAN_WIFI_SSID
  if (config.wifi.ssid.length() == 0) {
    config.wifi.ssid = SMARTFAN_WIFI_SSID;
  }
#endif
#ifdef SMARTFAN_WIFI_PASSWORD
  if (config.wifi.password.length() == 0) {
    config.wifi.password = SMARTFAN_WIFI_PASSWORD;
  }
#endif
#ifdef SMARTFAN_MQTT_ENABLED
  config.mqtt.enabled = SMARTFAN_MQTT_ENABLED == 1;
#endif
#ifdef SMARTFAN_MQTT_HOST
  if (config.mqtt.host.length() == 0) {
    config.mqtt.host = SMARTFAN_MQTT_HOST;
  }
#endif
#ifdef SMARTFAN_MQTT_PORT
  config.mqtt.port = SMARTFAN_MQTT_PORT;
#endif
#ifdef SMARTFAN_MQTT_USER
  if (config.mqtt.user.length() == 0) {
    config.mqtt.user = SMARTFAN_MQTT_USER;
  }
#endif
#ifdef SMARTFAN_MQTT_PASSWORD
  if (config.mqtt.password.length() == 0) {
    config.mqtt.password = SMARTFAN_MQTT_PASSWORD;
  }
#endif
}

void startAccessPoint() {
  const String apSsid = "SmartFan-" + String(ESP.getChipId(), HEX);
  WiFi.mode(WIFI_AP);
  WiFi.softAP(apSsid.c_str(), "smartfan123");
  Serial.print(F("AP started: "));
  Serial.print(apSsid);
  Serial.print(F(" ip="));
  Serial.println(WiFi.softAPIP());
}

void connectWifi() {
  if (config.wifi.ssid.length() == 0) {
    startAccessPoint();
    return;
  }

  WiFi.mode(WIFI_STA);
  WiFi.begin(config.wifi.ssid.c_str(), config.wifi.password.c_str());
  Serial.print(F("Connecting Wi-Fi: "));
  Serial.println(config.wifi.ssid);

  const unsigned long startedAt = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startedAt < config.wifi.connectTimeoutMs) {
    delay(250);
    Serial.print('.');
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print(F("Wi-Fi connected ip="));
    Serial.println(WiFi.localIP());
    return;
  }

  Serial.println(F("Wi-Fi connection failed; falling back to AP mode"));
  startAccessPoint();
}

void beginTemperatureSensor() {
  if (temperatureSensor != nullptr) {
    delete temperatureSensor;
  }
  temperatureSensor = new TemperatureSensor(config.hardware.temperaturePin);
  temperatureSensor->begin();
}

String buildStatusJson() {
  StaticJsonDocument<1024> doc;
  doc["deviceId"] = config.deviceId;
  doc["uptimeMs"] = millis();
  if (controller.sensorOk()) {
    doc["temperatureC"] = controller.temperatureC();
  } else {
    doc["temperatureC"] = nullptr;
  }
  doc["sensorOk"] = controller.sensorOk();
  doc["fanDuty"] = controller.duty();
  doc["mode"] = controller.mode();

  JsonObject wifi = doc.createNestedObject("wifi");
  wifi["connected"] = WiFi.status() == WL_CONNECTED;
  wifi["apMode"] = WiFi.getMode() == WIFI_AP || WiFi.getMode() == WIFI_AP_STA;
  wifi["ssid"] = WiFi.status() == WL_CONNECTED ? WiFi.SSID() : WiFi.softAPSSID();
  wifi["ip"] = WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : WiFi.softAPIP().toString();
  wifi["rssi"] = WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : 0;

  JsonObject mqtt = doc.createNestedObject("mqtt");
  mqtt["enabled"] = config.mqtt.enabled;
  mqtt["connected"] = mqttService.connected();

  String output;
  serializeJson(doc, output);
  return output;
}

void onConfigChanged() {
  controller.applyConfig();
  fanDriver.begin(config.hardware.fanPwmPin, config.hardware.pwmFrequency);
  beginTemperatureSensor();
  mqttService.begin(buildStatusJson);
}

void readTemperatureAndDriveFan() {
  float temperatureC = NAN;
  const bool ok = temperatureSensor != nullptr && temperatureSensor->read(temperatureC);
  controller.setTemperature(temperatureC, ok);
  fanDriver.writeDuty(controller.duty());

  Serial.print(F("temperature="));
  if (ok) {
    Serial.print(temperatureC);
  } else {
    Serial.print(F("n/a"));
  }
  Serial.print(F("C duty="));
  Serial.print(controller.duty());
  Serial.print(F("% mode="));
  Serial.println(controller.mode());
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println();
  Serial.println(F("SmartFanController starting"));

  if (!configStore.begin()) {
    Serial.println(F("LittleFS mount failed"));
  }

  if (!configStore.load(config)) {
    Serial.println(F("Config load failed; using defaults"));
  }
  applyLocalConfig();

  controller.applyConfig();
  fanDriver.begin(config.hardware.fanPwmPin, config.hardware.pwmFrequency);
  beginTemperatureSensor();
  connectWifi();

  webApi.begin(buildStatusJson, onConfigChanged);
  mqttService.begin(buildStatusJson);
  readTemperatureAndDriveFan();

  Serial.println(F("HTTP API ready"));
}

void loop() {
  webApi.loop();
  mqttService.loop();

  const unsigned long now = millis();
  if (now - lastSensorReadAt >= config.control.sensorIntervalMs) {
    lastSensorReadAt = now;
    readTemperatureAndDriveFan();
    mqttService.publishStatus(true);
  }
}
