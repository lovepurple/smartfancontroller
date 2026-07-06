#pragma once

#include <Arduino.h>
#include "FanConfig.h"

class ConfigStore {
public:
  explicit ConfigStore(const char *path = "/config.json");

  bool begin();
  bool load(AppConfig &config);
  bool save(const AppConfig &config);
  bool reset(AppConfig &config);
  bool updateFromJson(AppConfig &config, const String &json, String &error);
  String toJson(const AppConfig &config, bool includeSecrets) const;

private:
  void setDefaults(AppConfig &config) const;
  void applyJson(AppConfig &config, const String &json, bool allowSecrets, String *error) const;

  const char *_path;
};
