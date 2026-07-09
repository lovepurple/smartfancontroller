# API

V1 中 REST 和 MQTT 都保持精简。REST 是主要的本地控制 API；MQTT 用于远程状态发布和简单命令控制。

## REST

- `GET /api/` 显示 Web 控制台和所有支持的 API。
- `GET /api/wifi` 显示手机配网页面，可扫描 SSID 并保存 Wi-Fi。
- `GET /api/control` 显示风扇控制参数页面。
- `GET /api/update` 显示 OTA 固件上传页面。
- `GET /api/reset` 显示数据重置页面。
- `GET /api/v1/status` 返回温度、风扇占空比、模式、Wi-Fi 和 MQTT 状态。
- `GET /api/v1/config` 返回已保存的阈值和 MQTT 设置。
- `PUT /api/v1/config` 更新阈值和 MQTT 设置，并保存到 LittleFS。
- `POST /api/v1/fan` 设置手动或自动风扇模式。
- `GET /api/v1/wifi/scan` 扫描附近 Wi-Fi。
- `POST /api/v1/wifi` 通过表单保存 Wi-Fi 配置。
- `POST /api/v1/control` 通过表单保存控制参数。
- `POST /api/v1/update` 通过 `multipart/form-data` 上传 `firmware.bin` 并写入新固件。
- `POST /api/v1/reset` 恢复默认配置，清除已保存的 Wi-Fi、MQTT 和控制参数。
- `POST /api/v1/restart` 重启设备。

## MQTT

使用单一设备前缀，例如 `smartfan/<deviceId>/`。

- `smartfan/<deviceId>/status` 发布 retained JSON 状态。
- `smartfan/<deviceId>/event` 发布非 retained 生命周期事件。
- `smartfan/<deviceId>/cmd` 接收简单 JSON 命令。

命令示例：

```json
{"mode":"manual","duty":60}
```

V1 避免增加过多 topic。需要扩展时，优先在 JSON payload 中增加字段，而不是新增 topic 类型。
