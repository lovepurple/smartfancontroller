# SmartFanController

基于 ESP8266 的智能 PWM 风扇控制器。

项目提供本地 REST 管理接口，并支持可选的 MQTT 状态发布和命令控制。

## 当前固件

V1 固件位于 `firmware/`，目标硬件为 ESP-01 1 MB：

- 读取 DS18B20 温度。
- 根据温度自动控制 PWM 风扇，并支持手动模式。
- 提供状态、配置、风扇控制和重启相关 REST API。
- 通过 MQTT 发布状态，并接收简单命令。
- 使用 LittleFS JSON 持久化配置。
- 未配置 Wi-Fi 时自动启动备用 AP。

在 `firmware/` 目录下构建：

```powershell
python -m platformio run
```

ESP-01 进入 bootloader 模式后上传：

```powershell
python -m platformio run -t upload
```

更多接线、烧录和接口说明见 `docs/Development.md`、`docs/Hardware.md` 和 `docs/Api.md`。
