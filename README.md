# NezhaCyberWifiSec

**把一块 ESP32-S3 变成完整的无线安全实验终端。**

`ESP32-S3 N16R8` · `ESP-IDF 5.5.4` · `C11` · `Jetpack Compose` · `Android 10+`

NezhaCyberWifiSec 运行在 ESP32-S3 N16R8 上。设备上电后创建开放热点 `NezhaCyber`（`192.168.4.1`），并提供中文 Web 门户、串口终端与原生 Android 红队操作台。你可以扫描附近 2.4 GHz 无线网络、选择目标发起反认证测试，扫描 BLE 广播并发起连接压制，同时在电脑或手机上查看实时设备日志。

> 请在已取得书面授权、与外界隔离的实验环境中使用。

## 界面

### 串口终端

`make monitor` 直接输出设备事件流：启动、热点、扫描、信道切换、反认证、BLE 与日志客户端接入。不用打开浏览器，也能在实验台前确认设备当前状态。

![NezhaCyberWifiSec 串口终端界面（日志已脱敏）](docs/screenshots/terminal.png)

### Web 门户

浏览器访问 `http://192.168.4.1/`。目标发现、反认证控制、BLE 连接压制与实时日志集中在同一个中文控制台中，适合在电脑上操作和观察完整实验过程。

![NezhaCyber 中文 Web 门户（扫描结果已脱敏）](docs/screenshots/portal.png)

### Android 终端

原生 Jetpack Compose 客户端采用深炭黑、琥珀金与红绿状态色的红队操作台风格：顶部命令标签、链路遥测条、编号章节和等宽字体，覆盖完整的 WLAN、BLE、日志与设备控制流程。

<img src="docs/screenshots/android.png" alt="NezhaCyber 无线终端 Android 客户端（扫描与 BLE 数量已脱敏）" width="340">

> 截图中的 SSID、BSSID、BLE 地址、MAC 地址与扫描结果均已脱敏。完整展示页：[docs/index.html](docs/index.html)。

## 核心能力

- **目标发现**：扫描附近 2.4 GHz 接入点，列出网络名称、接入点地址、信道、信号强度与加密状态。
- **反认证测试**：对全部终端广播，或填写单个终端地址定向发送。支持 5 / 15 / 30 / 60 秒持续时间、立即停止、倒计时与成功/失败帧计数；目标信道与设备当前信道不同时，设备会自动切换到目标信道。
- **BLE 扫描**：低占空比被动扫描附近 BLE 广播，记录设备地址、地址类型、名称与 RSSI，并在日志客户端接入时输出设备快照。
- **BLE 连接压制**：在 Web 门户或 Android 应用中选择可连接设备，发起 5 / 15 / 30 / 60 秒连接压制；实时显示尝试次数、成功连接次数与剩余时间，结束时自动恢复 BLE 扫描。
- **实时日志**：固件捕获 ESP-IDF 日志，通过 `/ws/logs` 推送到 Web 门户与 Android 终端；支持历史回放、自动滚动、暂停、清空与断线重连。
- **设备控制**：两端均提供热重启、复位与 BOOT 下载模式操作，复位后自动恢复连接；板载 WS2812 状态灯同步反馈任务状态。
- **三端协同**：串口终端、Web 门户与 Android 终端共享同一套 JSON 控制接口和日志流，状态、计数与结果保持一致。

## 快速开始

### 1. 烧录固件

```bash
make flash        # 构建并烧录完整固件；自动探测串口
make monitor      # 可选：打开串口终端
```

需要指定串口时：

```bash
make flash PORT=/dev/cu.usbmodemXXXX
```

### 2. 打开 Web 门户

1. 连接开放热点 **NezhaCyber**；若系统提示“无互联网”，选择保持连接。
2. 浏览器访问 `http://192.168.4.1/`。
3. 在「目标发现」点击 **扫描附近网络**，选择目标，按需填写终端地址与持续时间，然后点击 **开始反认证**；需要 BLE 测试时切换到「蓝牙连接压制」。

### 3. 安装 Android 终端

在仓库根目录执行：

```bash
make install-android
```

该目标会自动构建 Android 调试包，探测一台在线的 adb 设备，安装并启动应用。多台设备时使用 `ANDROID_SERIAL=<序列号>` 指定；`ANDROID_LAUNCH=0` 可跳过自动启动。也可以手动构建：

```bash
cd app
./gradlew :app:assembleDebug
adb install -r app/build/outputs/apk/debug/app-debug.apk
```

也可以在 Android Studio 中打开 `app/` 运行。应用包名为 `xin.ctkqiang.cyber.console`。首次连接需要允许“附近的设备”与“位置信息”权限，并在 Android 系统的无线网络确认窗口中选择连接 `NezhaCyber`；连接成功后自动开始扫描附近接入点，切换目标或设备重启后会自动重新请求接入。

## 构建与配置

常用命令：

| 命令 | 说明 |
|---|---|
| `make build` | 构建 ESP32-S3 固件（门户 + 主动发送 + 原始反认证） |
| `make flash` | 构建并烧录固件 |
| `make monitor` | 打开串口终端，输出同时写入日志文件 |
| `make hot-restart` | 电脑已连接 `NezhaCyber` 时，通过设备接口热重启 |
| `make install-android` | 构建 Android 调试包，自动探测 adb 设备并安装、启动 |
| `make test` | 运行宿主机 C11 自测（1053 项检查） |
| `make format` | 按 `.clang-format` 格式化 C/H 源码 |
| `make clean` | 清理固件、宿主机与 Android 构建产物和项目级缓存 |

固件默认构建选项为 `LAB_ENABLE=1`、`ACTIVE_TX=1`、`RAW_DEAUTH=1`，可以在构建时覆盖，例如 `make build RAW_DEAUTH=0` 只保留扫描与选择能力。默认构建会通过 `scripts/patch_raw_backend.sh` 处理本机 IDF 的 `libnet80211.a`，并链接 `platform/esp32s3_raw_frame_override.c` 发送原始反认证帧；脚本支持 `--revert` 恢复备份。

热点名称、初始信道与状态灯参数在 `include/nz_config.h` 中配置：

- `NZ_PORTAL_SSID`：热点名称，默认 `NezhaCyber`
- `NZ_PORTAL_AP_CHANNEL`：门户初始信道，默认 `1`
- `NZ_STATUS_LED_GPIO`、`NZ_STATUS_LED_COUNT`、`NZ_STATUS_LED_BRIGHTNESS`：WS2812 状态灯参数，默认 GPIO48、16 颗、亮度 32

状态灯在空闲时为蓝青色呼吸，扫描时为黄色闪烁，反认证与 BLE 连接压制时为红色快闪，错误时为红色常亮。

## 技术构成

| 部分 | 技术 | 入口 |
|---|---|---|
| 固件 | 纯 C11、ESP-IDF 5.5.4、ESP32-S3 | `platform/`、`src/` |
| 串口终端 | `make monitor` + 实时捕获 | `platform/esp32s3_console.c` |
| Web 门户 | 单文件 HTML、CSS、JavaScript、WebSocket | `src/portal.html` |
| Android 终端 | Kotlin、Jetpack Compose、OkHttp、Android 10+ | `app/` |
| BLE | ESP-IDF NimBLE、观察者 + Central 角色 | `platform/esp32s3_bluetooth_log.c` |
| 文档展示 | HTML + CSS + 原生 JavaScript（shadcn 风格） | `docs/index.html` |
| 宿主机测试 | C11 自测 | `tests/` |

固件在 `80` 端口提供 JSON 控制接口：`/api/status`、`/api/aps`、`/api/scan`、`/api/start`、`/api/stop`、`/api/restart`、`/api/boot`、`/api/ble`、`/api/ble/start`、`/api/ble/stop`；`/ws/logs` 提供按行分隔的实时日志流。Web 门户与 Android 终端共享这套接口。

## 文档

- [界面展示页](docs/index.html)：三种界面、能力、结构与快速开始；打开 HTML 即可预览。
- [Android 客户端说明](app/README.md)：功能、系统无线接入流程、构建方式与代码结构。
