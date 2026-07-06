# Architecture

Keep V1 lightweight. The firmware is split by responsibility, not by a large framework.

## Core

Core code owns fan decisions: automatic/manual mode, temperature thresholds, and PWM duty calculation. It should not know about Wi-Fi, REST, MQTT, or LittleFS.

## Drivers

Drivers wrap hardware and storage details:

- DS18B20 temperature reading.
- PWM output.
- LittleFS JSON configuration.

## Interfaces

Interfaces expose the controller to the outside world:

- REST handles local status and configuration.
- MQTT publishes state and receives simple commands.
- Serial logging helps debugging.

MQTT should call the same Core operations as REST. Do not create separate MQTT-only behavior unless there is a clear need.
