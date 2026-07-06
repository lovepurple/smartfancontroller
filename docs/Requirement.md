# Requirements

V1 targets a small but complete ESP-01 smart fan controller.

## Must Have

- Read temperature from a DS18B20 sensor.
- Control a PWM fan from the current temperature and configured thresholds.
- Expose local REST APIs for status, configuration, and manual fan control.
- Publish basic state through MQTT for learning and integration.
- Accept simple MQTT commands for fan mode or target speed.
- Persist configuration as JSON in LittleFS.

## Should Have

- Basic OTA update support after the core fan control path is stable.
- Serial logs for startup, Wi-Fi, sensor, REST, and MQTT events.

## Out of Scope for V1

- RPM feedback.
- Multi-sensor support.
- Complex automation rules.
- Full simulation framework.
