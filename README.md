# NezhaCyberWifiSec

> 把一块 ESP32-S3 变成完整的无线安全实验终端：开放热点、中文网页控制台、原生 Android 客户端与实时设备日志。

NezhaCyberWifiSec 是一个运行在 **ESP32-S3 N16R8** 上的无线安全实验项目。设备上电后会释放名为 **NezhaCyber** 的开放热点，并提供中文控制台；你可以用浏览器或 Android 应用扫描附近的 2.4 GHz 无线网络、选择目标、启动或停止反认证测试，并实时查看设备、ESP-IDF 与蓝牙 LE 扫描日志。固件同时驱动板载 WS2812 状态灯，并支持一键热重启。

> 请在已取得书面授权、与外界隔离的实验环境中使用。

## 界面预览

**网页控制台**

![NezhaCyber 中文网页控制台](docs/screenshots/portal.png)

**Android 终端**

<img src="docs/screenshots/android.png" alt="NezhaCyber 无线终端 Android 客户端" width="340">

## 这个项目能做什么

- **开放热点与自动发现**：设备启动后创建开放热点 `NezhaCyber`，地址为 `192.168.4.1`。Android 客户端会自动探测设备；若系统已连接 `NezhaCyber` 则直接复用，否则通过系统提示连接，无需填写 IP；连接后会自动开始扫描附近接入点。
- **无线网络扫描**：列出附近 2.4 GHz 接入点，显示网络名称、接入点地址、信道、信号强度与加密状态。
- **反认证测试**：选择目标接入点后，可以留空向全部终端广播，或填写单个终端地址进行定向发送；支持 5、15、30、60 秒持续时间、立即停止、倒计时与成功/失败帧计数。目标接入点与设备当前信道不同时，设备会切换到目标信道，Wi-Fi 会短暂断开并自动恢复。
- **实时日志**：固件捕获 ESP-IDF 日志，通过 `/ws/logs` WebSocket 推送到网页控制台和 Android 应用；支持历史回放、自动滚动、暂停、清空与断线重连。设备启动或日志客户端接入时，会把无线热点、无线终端与已连接客户端的全部 IPv4/IPv6 地址写入日志；客户端获得新地址时也会实时记录。
- **蓝牙 LE 扫描**：ESP32-S3 的 BLE 控制器启动后以低占空比持续被动扫描附近设备，在日志中记录本机蓝牙地址，以及每个设备的蓝牙地址、地址类型、名称与信号强度；日志客户端接入时输出当前设备快照。ESP32-S3 仅支持低功耗蓝牙，不支持经典蓝牙。
- **BLE 连接压制**：网页控制台和 Android 应用会列出可连接的 BLE 广播设备；选择设备后可发起 5、15、30、60 秒的连接压制，反复连接并立即断开，实时显示尝试次数、成功连接次数与剩余时间。BLE 没有 Wi‑Fi 式可伪造的断开帧；该功能是连接请求层面的抗压测试，不会伪造链路层断开，也不是针对第三方已有连接的 deauth。压制期间暂停 BLE 扫描，结束后自动恢复。
- **复位与 BOOT 模式**：网页控制台和 Android 应用都提供“复位”与“BOOT”操作。复位会重启设备并自动重新上线；BOOT 会让设备重启进入 ROM 下载模式，Wi‑Fi 断开，USB 端口重新枚举为下载端口，便于用 `make flash` 重新烧录。
- **状态灯**：板载 WS2812 以颜色和呼吸/闪烁节奏表示空闲、扫描、反认证与错误状态。
- **热重启**：在网页控制台点击“热重启”，或执行 `make hot-restart`，设备会软件复位并自动重新上线。
- **两套界面**：网页控制台采用深石墨配哑金的运维风格，Android 应用采用深炭黑配琥珀、红、绿的红队终端操作台风格，使用编号章节、顶部命令标签、状态遥测条与等宽字体；两者均使用中文界面。

## 快速开始

### 1. 烧录 ESP32-S3 固件

```bash
make flash        # 构建并烧录完整固件；自动探测串口
make monitor      # 可选：打开串口监视器
```

需要指定串口时：

```bash
make flash PORT=/dev/cu.usbmodemXXXX
```

### 2. 打开网页控制台

1. 连接开放热点 **NezhaCyber**；若系统提示“无互联网”，选择保持连接。
2. 浏览器访问 `http://192.168.4.1/`。
3. 在“Wi-Fi”标签页点击“扫描附近网络”，选择目标，按需填写终端地址与持续时间，然后点击“开始反认证”；如需测试 BLE，可切换到“蓝牙”标签页。

### 3. 安装 Android 客户端

在仓库根目录执行：

```bash
make install-android
```

该目标会自动构建 Android 调试包，探测一台在线的 adb 设备，安装并启动应用。只连接一台设备时会自动选择；如果有多台设备，使用 `ANDROID_SERIAL=<序列号>` 指定。默认会自动选择兼容的 JDK，也可以用 `ANDROID_JAVA_HOME=<JDK目录>` 覆盖；设置 `ANDROID_LAUNCH=0` 可跳过自动启动。

也可以手动执行 Gradle 构建与安装：

```bash
cd app
./gradlew :app:assembleDebug
adb install -r app/build/outputs/apk/debug/app-debug.apk
```

也可以直接用 Android Studio 打开 `app/` 项目运行；应用包名为 `xin.ctkqiang.cyber.console`。应用启动后会自动探测设备并接入 `NezhaCyber`；首次连接需要授权和确认 Android 系统的无线接入弹窗。目标信道切换或设备重启导致热点断开后，系统可能再次提示确认，应用会自动重试接入。

## 构建与配置

常用命令：

| 命令 | 说明 |
|---|---|
| `make build` | 构建 ESP32-S3 固件（默认：门户 + 主动发送） |
| `make flash` | 构建并烧录固件 |
| `make monitor` | 串口监视器，输出同时写入日志文件 |
| `make hot-restart` | 电脑已连接 `NezhaCyber` 时，通过设备接口热重启 |
| `make install-android` | 构建 Android 调试包，自动探测 adb 设备并安装、启动 |
| `make test` | 运行宿主机 C11 自测 |
| `make format` | 按 `.clang-format` 格式化 C/H 源码 |
| `make clean` | 清理固件、宿主机与 Android 的构建产物与项目级缓存 |

固件默认开关为 `LAB_ENABLE=1`、`ACTIVE_TX=1`、`RAW_DEAUTH=1`。可以在构建时覆盖，例如 `make build RAW_DEAUTH=0` 只保留扫描与选择能力。默认构建会调用 `scripts/patch_raw_backend.sh` 处理本机 IDF 的 `libnet80211.a`（原文件备份为 `.orig`），并链接 `platform/esp32s3_raw_frame_override.c` 以发送原始反认证帧；脚本也支持 `--revert` 恢复备份。

`make clean` 会删除固件与宿主机 `build/`、日志、`compile_commands.json`，以及 Android 的 `app/.gradle`、`app/.kotlin`、`app/build`、`app/app/build` 等项目级缓存和产物；`make distclean` 还会额外删除 `sdkconfig`。已安装到手机上的应用不会被移除。

热点名称、信道与状态灯参数在 `include/nz_config.h` 中配置：

- `NZ_PORTAL_SSID`：热点名称（默认 `NezhaCyber`）
- `NZ_PORTAL_AP_CHANNEL`：门户信道（默认 `1`）
- `NZ_STATUS_LED_GPIO`、`NZ_STATUS_LED_COUNT`、`NZ_STATUS_LED_BRIGHTNESS`：WS2812 状态灯参数（默认 GPIO48、16 颗、亮度 32）

状态灯在空闲时为蓝青色呼吸，扫描时为黄色闪烁，发送反认证或 BLE 连接压制时为红色快闪，错误时为红色常亮。

## 技术构成

| 部分 | 技术 | 入口 |
|---|---|---|
| 固件 | 纯 C11、ESP-IDF 5.5.4、ESP32-S3 | `platform/`、`src/` |
| 网页控制台 | 单文件 HTML、CSS、JavaScript、WebSocket | `src/portal.html` |
| Android 终端 | Kotlin、Jetpack Compose、OkHttp、Android 10 及以上 | `app/` |
| 蓝牙扫描与 BLE 连接压制 | ESP-IDF NimBLE、BLE 观察者、Central 角色、被动扫描 | `platform/esp32s3_bluetooth_log.c` |
| 主机测试 | C11 自测 | `tests/` |

固件在本机 `80` 端口提供 JSON 控制接口（`/api/status`、`/api/aps`、`/api/scan`、`/api/start`、`/api/stop`、`/api/restart`、`/api/boot`、`/api/ble`、`/api/ble/start`、`/api/ble/stop`），并在 `/ws/logs` 提供按行分隔的实时日志流。网页控制台与 Android 客户端共享这套接口。

Android 客户端的构建、自动接入流程与代码结构说明见 [`app/README.md`](app/README.md)。
