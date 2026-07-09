# SmartFanController

基于 ESP8266 / ESP-01 的智能 PWM 风扇控制器。

本项目用于根据 DS18B20 温度传感器读数自动调节风扇 PWM 占空比，并提供本地 Web 控制台、REST API、MQTT、LittleFS 配置持久化和浏览器 OTA 固件更新能力。

设计目标是：硬件简单、代码结构清楚、功能可复刻，适合作为 ESP-01、WebUI、REST API、LittleFS、MQTT 和 OTA 的学习项目。

## 功能特性

- 读取 DS18B20 温度传感器数据。
- 根据温度阈值自动调节 PWM 风扇占空比。
- 支持自动模式和手动模式。
- 提供本地 Web 控制台，手机浏览器即可配网和控制。
- 提供 REST API，可读取状态、修改配置、控制风扇、重启设备。
- 支持 MQTT 状态发布和简单命令控制。
- 使用 LittleFS 保存 Wi-Fi、MQTT 和风扇控制参数。
- 未配置 Wi-Fi 或连接失败时自动启动备用 AP。
- 支持通过浏览器上传 `firmware.bin` 执行局域网 OTA 更新。

## 适合复刻的硬件

| 硬件 | 说明 |
| --- | --- |
| ESP-01 / ESP8266 | 目标板为 `esp01_1m`，1 MB Flash |
| CP2102N USB 转串口模块 | 用于首次烧录和串口调试，必须使用 3.3V 电平 |
| DS18B20 温度传感器 | 默认接 `GPIO2` |
| 4.7kΩ 电阻 | DS18B20 数据线到 3.3V 的上拉电阻 |
| PWM 风扇或风扇驱动模块 | 默认 PWM 控制信号接 `GPIO0` |
| 3.3V 稳定电源 | ESP-01 对供电稳定性比较敏感 |

> 注意：ESP-01 的 GPIO 很少，且启动电平有限制。正常运行时 `GPIO0` 和 `GPIO2` 都需要保持高电平；烧录固件时需要将 `GPIO0` 拉低后复位。

## 默认引脚

| 功能 | ESP-01 引脚 | 说明 |
| --- | --- | --- |
| DS18B20 数据线 | `GPIO2` | 需要 4.7kΩ 上拉到 3.3V |
| 风扇 PWM 输出 | `GPIO0` | 正常启动时不能被外部电路强拉低 |
| 串口 RX | `RX` | 接 USB-TTL 的 TXD |
| 串口 TX | `TX` | 接 USB-TTL 的 RXD |
| 使能 | `CH_PD / EN` | 拉高到 3.3V |
| 复位 | `RST` | 可接按钮到 GND 复位 |

## 接线图

下面是用于复刻和烧录调试的参考接线图。

```mermaid
flowchart LR
    subgraph USB[CP2102N USB-TTL 3.3V]
        U3V3[3.3V]
        UGND[GND]
        UTX[TXD]
        URX[RXD]
    end

    subgraph ESP[ESP-01 / ESP8266]
        EVCC[VCC]
        EGND[GND]
        ERX[RX]
        ETX[TX]
        EN[CH_PD / EN]
        RST[RST]
        GPIO2[GPIO2]
        GPIO0[GPIO0]
    end

    subgraph TEMP[DS18B20]
        TVCC[VCC]
        TDQ[DQ]
        TGND[GND]
    end

    subgraph FAN[PWM 风扇或风扇驱动模块]
        FVCC[风扇电源]
        FPWM[PWM IN]
        FGND[GND]
    end

    RPU[4.7kΩ 上拉电阻]

    U3V3 --> EVCC
    U3V3 --> EN
    UGND --> EGND
    UTX --> ERX
    URX --> ETX

    U3V3 --> TVCC
    UGND --> TGND
    GPIO2 --> TDQ
    U3V3 --> RPU --> TDQ

    GPIO0 --> FPWM
    UGND --> FGND

    GPIO0 -.烧录时临时接 GND.- UGND
    RST -.可选复位按钮到 GND.- UGND
```

### 接线注意事项

- USB-TTL 必须使用 `3.3V` 电平，不要用 5V 直接连接 ESP-01。
- `CH_PD / EN` 必须拉高到 3.3V。
- `GPIO2` 正常启动时必须为高电平，DS18B20 数据线需要上拉电阻。
- `GPIO0` 正常启动时必须为高电平。
- 烧录时将 `GPIO0` 接 GND，然后复位或重新上电进入 bootloader。
- 烧录完成后断开 `GPIO0` 与 GND，再复位进入正常运行。
- 风扇电源可能不是 3.3V，但风扇 PWM 信号和 ESP-01 必须共地。
- 如果风扇或驱动模块会把 `GPIO0` 拉低，ESP-01 可能无法正常启动。

## 项目结构

```text
.
├── firmware/
│   ├── include/
│   │   ├── FanConfig.h              # 默认硬件、控制、Wi-Fi、MQTT 配置结构
│   │   ├── LocalConfig.example.h    # 本地 Wi-Fi / MQTT 示例配置
│   │   ├── ConfigStore.h            # LittleFS 配置存储
│   │   ├── FanController.h          # 风扇控制逻辑
│   │   ├── MqttService.h            # MQTT 服务
│   │   ├── PwmFanDriver.h           # PWM 输出
│   │   ├── TemperatureSensor.h      # DS18B20 读取
│   │   └── WebApi.h                 # WebUI 和 REST API
│   ├── src/
│   │   ├── main.cpp                 # 启动流程和主循环
│   │   ├── ConfigStore.cpp
│   │   ├── FanController.cpp
│   │   ├── MqttService.cpp
│   │   ├── PwmFanDriver.cpp
│   │   ├── TemperatureSensor.cpp
│   │   └── WebApi.cpp
│   └── platformio.ini               # PlatformIO 构建配置
├── docs/
│   ├── Api.md
│   ├── Architecture.md
│   ├── Development.md
│   ├── Hardware.md
│   ├── Requirement.md
│   └── Roadmap.md
└── README.md
```

## 环境准备

推荐使用 PlatformIO 构建。

如果本机还没有 PlatformIO，可以先安装：

```powershell
python -m pip install platformio
```

进入固件目录：

```powershell
cd firmware
```

构建固件：

```powershell
python -m platformio run
```

构建产物：

```text
firmware/.pio/build/esp01_1m/firmware.bin
```

## 首次烧录

首次使用必须通过 USB-TTL 烧录一次固件。

1. 按照接线图连接 ESP-01 和 USB-TTL。
2. 将 `GPIO0` 临时接 GND。
3. 复位或重新上电 ESP-01，使其进入 bootloader 模式。
4. 在 `firmware/` 目录下执行：

```powershell
python -m platformio run -t upload
```

5. 上传完成后，断开 `GPIO0` 与 GND。
6. 再次复位或重新上电，设备进入正常运行模式。

查看串口日志：

```powershell
python -m platformio device monitor
```

默认串口波特率：

```text
115200
```

## 首次启动和配网

如果设备没有 Wi-Fi 配置，或者连接 Wi-Fi 失败，会自动开启备用 AP。

| 项目 | 值 |
| --- | --- |
| AP 名称 | `SmartFan-<chipId>` |
| AP 密码 | `smartfan123` |
| 默认地址 | `http://192.168.4.1/api/` |

配网流程：

1. 手机或电脑连接 `SmartFan-<chipId>`。
2. 浏览器打开：

```text
http://192.168.4.1/api/
```

3. 进入 `Wi-Fi 配网`。
4. 点击扫描 Wi-Fi。
5. 选择 SSID，输入密码并保存。
6. 点击页面中的重启按钮。
7. 设备重启后会尝试连接路由器。
8. 连接成功后，通过串口日志或路由器后台查看设备 IP。
9. 访问：

```text
http://设备IP/api/
```

## Web 控制台

设备提供轻量 WebUI，不需要额外部署服务器。

| 页面 | 用途 |
| --- | --- |
| `/api/` | 首页，显示当前状态、页面入口和 API 列表 |
| `/api/wifi` | 手机配网，扫描 SSID 并保存 Wi-Fi |
| `/api/control` | 设置自动/手动模式、温度阈值和 PWM 占空比 |
| `/api/update` | 上传 `firmware.bin` 进行 OTA 更新 |
| `/api/reset` | 恢复默认配置，用于换网或重新初始化 |

## REST API 速查

REST API 基础地址：

```text
http://设备IP
```

如果处于备用 AP 模式：

```text
http://192.168.4.1
```

| 方法 | 路径 | 说明 |
| --- | --- | --- |
| `GET` | `/api/v1/status` | 获取温度、风扇、Wi-Fi、MQTT 状态 |
| `GET` | `/api/v1/config` | 获取当前配置，不返回密码明文 |
| `PUT` | `/api/v1/config` | 使用 JSON 更新配置 |
| `POST` | `/api/v1/fan` | 设置自动或手动风扇模式 |
| `GET` | `/api/v1/wifi/scan` | 扫描附近 Wi-Fi |
| `POST` | `/api/v1/wifi` | 表单方式保存 Wi-Fi 配置 |
| `POST` | `/api/v1/control` | 表单方式保存控制参数 |
| `POST` | `/api/v1/update` | 上传 OTA 固件 |
| `POST` | `/api/v1/reset` | 恢复默认配置 |
| `POST` | `/api/v1/restart` | 重启设备 |

### 查看状态

```powershell
Invoke-WebRequest -Method Get -Uri "http://设备IP/api/v1/status"
```

返回示例：

```json
{
  "deviceId": "esp01-xxxxxx",
  "uptimeMs": 123456,
  "temperatureC": 32.5,
  "sensorOk": true,
  "fanDuty": 35,
  "mode": "auto",
  "wifi": {
    "connected": true,
    "apMode": false,
    "ssid": "YourWiFi",
    "ip": "192.168.1.88",
    "rssi": -55
  },
  "mqtt": {
    "enabled": false,
    "connected": false
  }
}
```

### 手动控制风扇

切到手动模式，占空比 60%：

```powershell
Invoke-WebRequest -Method Post -ContentType "application/json" -Uri "http://设备IP/api/v1/fan" -Body '{"mode":"manual","duty":60}'
```

切回自动模式：

```powershell
Invoke-WebRequest -Method Post -ContentType "application/json" -Uri "http://设备IP/api/v1/fan" -Body '{"mode":"auto"}'
```

### 写入 Wi-Fi / MQTT 配置

```powershell
Invoke-WebRequest -Method Put -ContentType "application/json" -Uri "http://192.168.4.1/api/v1/config" -Body '{"wifi":{"ssid":"YOUR_WIFI","password":"YOUR_PASSWORD"},"mqtt":{"enabled":false}}'
```

保存后重启：

```powershell
Invoke-WebRequest -Method Post -Uri "http://192.168.4.1/api/v1/restart"
```

## 配置持久化 LittleFS

当前项目使用 LittleFS 保存运行时配置。默认配置文件路径：

```text
/config.json
```

保存内容包括：

- `deviceId`
- 硬件引脚配置
- 自动/手动模式
- 温度阈值
- PWM 占空比参数
- Wi-Fi SSID 和密码
- MQTT 配置

配置写入来源：

| 操作 | 是否写入 LittleFS |
| --- | --- |
| 首次启动没有配置文件 | 写入默认配置 |
| WebUI 保存 Wi-Fi | 写入 |
| WebUI 保存控制参数 | 写入 |
| `PUT /api/v1/config` | 写入 |
| `POST /api/v1/fan` | 写入 |
| `POST /api/v1/reset` | 写入默认配置 |
| OTA 更新固件 | 不直接修改配置 |

打开重置页面并点击确认：

```text
http://设备IP/api/reset
```

实际执行恢复默认配置的 REST API：

```powershell
Invoke-WebRequest -Method Post -Uri "http://设备IP/api/v1/reset"
```

## OTA 固件更新

OTA 用于在局域网内通过浏览器上传新固件。首次仍然需要 USB-TTL 烧录一次带 OTA 功能的固件。

构建新固件：

```powershell
cd firmware
python -m platformio run
```

浏览器打开：

```text
http://设备IP/api/update
```

上传文件：

```text
firmware/.pio/build/esp01_1m/firmware.bin
```

上传成功后设备会自动重启。

OTA 注意事项：

- 只上传 `firmware.bin`，不要上传 `.elf` 文件。
- OTA 写入期间不要断电。
- OTA 写入期间不要刷新页面。
- ESP-01 1 MB Flash 空间有限，固件过大时 OTA 可能失败。
- OTA 失败时可以重新使用 USB-TTL 烧录恢复。

## MQTT

MQTT 默认关闭，可通过 REST API 或 `LocalConfig.h` 配置启用。当前 WebUI 没有单独的 MQTT 配置表单。

默认 topic 前缀：

```text
smartfan/<deviceId>/
```

| Topic | 方向 | 说明 |
| --- | --- | --- |
| `smartfan/<deviceId>/status` | 设备发布 | retained JSON 状态 |
| `smartfan/<deviceId>/event` | 设备发布 | 非 retained 生命周期事件 |
| `smartfan/<deviceId>/cmd` | 设备订阅 | 接收简单 JSON 命令 |

命令示例：

```json
{"mode":"manual","duty":60}
```

切回自动模式：

```json
{"mode":"auto"}
```

## 本地开发配置

如果不想每次通过页面配置 Wi-Fi/MQTT，可以复制：

```text
firmware/include/LocalConfig.example.h
```

为：

```text
firmware/include/LocalConfig.h
```

然后填入本地 Wi-Fi 和 MQTT 配置。

`LocalConfig.h` 已被 git 忽略，不会提交到仓库。

注意：

- `LocalConfig.h` 是编译进固件的默认值。
- LittleFS `/config.json` 是运行时保存的配置。
- 恢复默认配置会重置 LittleFS 配置，但不会修改 `LocalConfig.h` 文件。

## 默认控制参数

| 参数 | 默认值 |
| --- | --- |
| 控制模式 | `auto` |
| 最低温度 | `30.0°C` |
| 最高温度 | `50.0°C` |
| 最低占空比 | `30%` |
| 最高占空比 | `100%` |
| 手动占空比 | `0%` |
| 传感器失败占空比 | `100%` |
| 温度读取间隔 | `2000ms` |
| Wi-Fi 连接超时 | `15000ms` |
| MQTT 端口 | `1883` |
| MQTT topic 前缀 | `smartfan` |
| MQTT 发布间隔 | `10000ms` |

## 常见问题

### 设备启动后找不到 Wi-Fi

先看串口日志。如果没有 Wi-Fi 配置或连接失败，设备会开启：

```text
SmartFan-<chipId>
```

连接后访问：

```text
http://192.168.4.1/api/
```

### 烧录失败

检查：

- USB-TTL 是否为 3.3V 电平。
- TX/RX 是否交叉连接。
- `GPIO0` 是否在复位/上电时接 GND。
- `GPIO2` 是否保持高电平。
- 供电是否稳定。

### 烧录成功但不能正常启动

检查：

- 是否已经断开 `GPIO0` 与 GND。
- 风扇驱动模块是否把 `GPIO0` 拉低。
- `GPIO2` 是否被 DS18B20 或外部电路拉低。
- `CH_PD / EN` 是否拉高。

### 温度读取失败

检查：

- DS18B20 数据线是否接 `GPIO2`。
- 数据线是否通过 4.7kΩ 电阻上拉到 3.3V。
- DS18B20 供电和 GND 是否正确。

### OTA 失败

检查：

- 是否上传了 `firmware.bin`。
- 固件是否过大。
- Wi-Fi 是否稳定。
- 写入期间是否断电或刷新页面。

## 技术栈

- ESP8266 / ESP-01
- PlatformIO
- Arduino Framework
- C++17
- ESP8266WebServer
- LittleFS
- ArduinoJson
- OneWire
- DallasTemperature
- PubSubClient
- OTA Update

## 更多文档

- [需求说明](docs/Requirement.md)
- [架构说明](docs/Architecture.md)
- [硬件说明](docs/Hardware.md)
- [接口说明](docs/Api.md)
- [开发说明](docs/Development.md)
- [路线图](docs/Roadmap.md)

## License

MIT
