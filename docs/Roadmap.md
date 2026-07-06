# 路线图

## V1.0

- ESP-01 固件可通过 PlatformIO 构建。
- DS18B20 温度读取可用。
- PWM 风扇输出可用。
- REST 状态和配置 API 可用。
- MQTT 可发布状态并接收简单命令。
- 配置以 LittleFS JSON 形式持久化。

## V1.1

- 增加 OTA 更新支持。
- 改进错误处理和串口诊断信息。

## V2

- 考虑支持 ESP32。
- 如果所选风扇和 GPIO 数量允许，增加 RPM 转速反馈。
