#pragma once

#include <Arduino.h>
#include <ESP8266WebServer.h>
#include <functional>
#include "ConfigStore.h"
#include "FanController.h"

class WebApi {
public:
  using JsonProvider = std::function<String()>;
  using ConfigChangedCallback = std::function<void()>;

  WebApi(AppConfig &config, ConfigStore &store, FanController &controller);

  void begin(JsonProvider statusProvider, ConfigChangedCallback configChangedCallback);
  void loop();

private:
  void sendHtml(int code, const String &html);
  void sendJson(int code, const String &json);
  void sendError(int code, const String &message);
  void redirect(const String &location);
  String htmlHeader(const String &title) const;
  String htmlFooter() const;
  String escapeHtml(const String &value) const;
  String checked(bool value) const;
  String encryptionName(uint8_t encryptionType) const;

  void handleApiIndex();
  void handleWifiPage();
  void handleControlPage();
  void handleResetPage();
  void handleUpdatePage();
  void handleStatus();
  void handleConfigGet();
  void handleConfigPut();
  void handleFanPost();
  void handleWifiScanGet();
  void handleWifiPost();
  void handleControlPost();
  void handleResetPost();
  void handleRestartPost();
  void handleUpdatePost();
  void handleUpdateUpload();

  ESP8266WebServer _server;
  AppConfig &_config;
  ConfigStore &_store;
  FanController &_controller;
  JsonProvider _statusProvider;
  ConfigChangedCallback _configChangedCallback;
  bool _updateOk = false;
  String _updateError;
};
