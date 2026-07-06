#pragma once

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <PubSubClient.h>
#include <functional>
#include "ConfigStore.h"
#include "FanController.h"

class MqttService {
public:
  using JsonProvider = std::function<String()>;

  MqttService(AppConfig &config, ConfigStore &store, FanController &controller);

  void begin(JsonProvider statusProvider);
  void loop();
  void publishStatus(bool retained);
  bool connected();

private:
  void configure();
  void reconnect();
  void handleMessage(char *topic, byte *payload, unsigned int length);
  String topic(const char *suffix) const;

  WiFiClient _wifiClient;
  PubSubClient _client;
  AppConfig &_config;
  ConfigStore &_store;
  FanController &_controller;
  JsonProvider _statusProvider;
  unsigned long _lastReconnectAttempt = 0;
  unsigned long _lastPublishAt = 0;
};
