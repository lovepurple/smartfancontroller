# API

V1 keeps both REST and MQTT small. REST is the primary local control API. MQTT is included for remote state publishing and simple commands.

## REST

- `GET /api/v1/status` returns temperature, fan duty, mode, Wi-Fi, and MQTT state.
- `GET /api/v1/config` returns saved thresholds and MQTT settings.
- `PUT /api/v1/config` updates thresholds and MQTT settings, then saves them to LittleFS.
- `POST /api/v1/fan` sets manual or automatic fan mode.
- `POST /api/v1/restart` restarts the device.

## MQTT

Use a single device prefix, for example `smartfan/<deviceId>/`.

- `smartfan/<deviceId>/status` publishes retained JSON state.
- `smartfan/<deviceId>/event` publishes non-retained lifecycle events.
- `smartfan/<deviceId>/cmd` receives simple JSON commands.

Example command:

```json
{"mode":"manual","duty":60}
```

Avoid adding many topics in V1. Add new fields to the JSON payload before adding new topic types.
