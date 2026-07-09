# 开发

PlatformIO, Arduino, C++17, OOP, GitHub, MIT.

在 `firmware/` 目录下运行命令。

```powershell
python -m platformio run
python -m platformio run -t upload
python -m platformio device monitor
```

如果 `pio` 已加入 PATH，也可以使用简写命令：`pio run`、`pio run -t upload` 和 `pio device monitor`。

## 本地凭据

固件可以在没有提交凭据的情况下启动。如果未配置 Wi-Fi SSID，设备会启动一个访问点：

- SSID: `SmartFan-<chipId>`
- 密码：`smartfan123`
- REST 基础地址：`http://192.168.4.1`

本地开发时，可以将 `firmware/include/LocalConfig.example.h` 复制为 `firmware/include/LocalConfig.h`，并填入 Wi-Fi/MQTT 配置。`LocalConfig.h` 已被 git 忽略。

## 通过 REST 首次配置

连接备用 AP 后，推荐直接用手机浏览器打开：

```text
http://192.168.4.1/api/
```

然后进入 `Wi-Fi 配网` 页面，点击扫描 Wi-Fi，选择 SSID，输入密码并保存。保存后点击页面里的重启按钮，设备会尝试连接新的 Wi-Fi。

也可以用以下命令写入 Wi-Fi/MQTT 设置：

```powershell
Invoke-WebRequest -Method Put -ContentType "application/json" -Uri "http://192.168.4.1/api/v1/config" -Body '{"wifi":{"ssid":"YOUR_WIFI","password":"YOUR_PASSWORD"},"mqtt":{"enabled":false}}'
```

然后重启设备：

```powershell
Invoke-WebRequest -Method Post -Uri "http://192.168.4.1/api/v1/restart"
```

## 换网和数据重置

如果需要换网，有两种方式：

- 设备还能访问时，打开 `http://设备IP/api/reset`，恢复默认配置后重启。
- 设备连不上原 Wi-Fi 时，等待连接超时后会重新开启 `SmartFan-<chipId>` AP，再访问 `http://192.168.4.1/api/` 重新配网。

恢复默认配置会清除已保存的 Wi-Fi、MQTT 和控制参数。编译进固件的 `LocalConfig.h` 不属于运行时保存数据，恢复默认配置不会修改它。

## Web 控制台

设备提供轻量 Web 控制台：

- `/api/`：API 列表和页面入口。
- `/api/wifi`：手机配网。
- `/api/control`：自动/手动模式和温控参数设置。
- `/api/update`：上传 `firmware.bin` 执行局域网 OTA 更新。
- `/api/reset`：恢复默认配置。

## OTA 固件更新

OTA 功能需要先通过 USB-TTL 烧录一次带 OTA 的固件。之后设备只要能连接到局域网，就可以通过浏览器上传新固件。

构建固件：

```powershell
python -m platformio run
```

构建产物位置：

```text
firmware/.pio/build/esp01_1m/firmware.bin
```

浏览器打开：

```text
http://设备IP/api/update
```

选择 `firmware.bin` 上传。上传成功后设备会自动重启。不要上传 `.elf` 文件，也不要在 OTA 写入期间断电或刷新页面。

ESP-01 1 MB Flash 空间有限，OTA 要求 flash 中能临时容纳新固件。如果固件过大导致 OTA 失败，需要继续使用 USB-TTL 烧录。

当前构建使用 `eagle.flash.1m64.ld`，为 LittleFS 保留 64 KB，其余空间优先留给固件和 OTA 临时写入。切换 flash 布局后，首次 USB-TTL 烧录可能导致旧 LittleFS 配置不可读，设备会回到 AP 配网流程。

## 烧录 ESP-01

上传固件前，需要先让 ESP-01 进入 bootloader 模式：

- 将 `GPIO0` 保持低电平。
- 复位或重新上电模块。
- 保持 `GPIO2` 为高电平。
- 运行 `python -m platformio run -t upload`。
- 上传完成后释放 `GPIO0`，再次复位进入正常启动。
