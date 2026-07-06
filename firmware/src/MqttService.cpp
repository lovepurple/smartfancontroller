#include "MqttService.h"

#include <ArduinoJson.h>

MqttService::MqttService(AppConfig &config, ConfigStore &store, FanController &controller)
    : _client(_wifiClient), _config(config), _store(store), _controller(controller) {
}

void MqttService::begin(JsonProvider statusProvider) {
  _statusProvider = statusProvider;
  configure();
}

void MqttService::loop() {
  if (!_config.mqtt.enabled || _config.mqtt.host.length() == 0 || WiFi.status() != WL_CONNECTED) {
    return;
  }

  if (!_client.connected()) {
    reconnect();
  }

  _client.loop();

  const unsigned long now = millis();
  if (_client.connected() && now - _lastPublishAt >= _config.mqtt.publishIntervalMs) {
    publishStatus(true);
  }
}

void MqttService::publishStatus(bool retained) {
  if (!_client.connected() || !_statusProvider) {
    return;
  }

  const String payload = _statusProvider();
  _client.publish(topic("status").c_str(), payload.c_str(), retained);
  _lastPublishAt = millis();
}

bool MqttService::connected() {
  return _client.connected();
}

void MqttService::configure() {
  _client.setServer(_config.mqtt.host.c_str(), _config.mqtt.port);
  _client.setCallback([this](char *topicName, byte *payload, unsigned int length) {
    handleMessage(topicName, payload, length);
  });
}

void MqttService::reconnect() {
  const unsigned long now = millis();
  if (now - _lastReconnectAttempt < 5000) {
    return;
  }
  _lastReconnectAttempt = now;

  configure();
  const String clientId = _config.deviceId + "-" + String(ESP.getChipId(), HEX);
  bool ok;
  if (_config.mqtt.user.length() > 0) {
    ok = _client.connect(clientId.c_str(), _config.mqtt.user.c_str(), _config.mqtt.password.c_str());
  } else {
    ok = _client.connect(clientId.c_str());
  }

  if (!ok) {
    return;
  }

  _client.subscribe(topic("cmd").c_str());
  _client.publish(topic("event").c_str(), "{\"event\":\"online\"}", false);
  publishStatus(true);
}

void MqttService::handleMessage(char *topicName, byte *payload, unsigned int length) {
  (void)topicName;

  StaticJsonDocument<256> doc;
  const DeserializationError error = deserializeJson(doc, payload, length);
  if (error) {
    return;
  }

  const String mode = doc["mode"] | "";
  if (mode == "manual") {
    _controller.setManual(doc["duty"] | _config.control.manualDuty);
    _store.save(_config);
  } else if (mode == "auto") {
    _controller.setAuto();
    _store.save(_config);
  }

  publishStatus(true);
}

String MqttService::topic(const char *suffix) const {
  String prefix = _config.mqtt.prefix;
  prefix.trim();
  if (prefix.endsWith("/")) {
    prefix.remove(prefix.length() - 1);
  }
  return prefix + "/" + _config.deviceId + "/" + suffix;
}
