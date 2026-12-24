# NezhaCyberWifiSec

运行在 ESP32-S3 N16R8 上的 Wi-Fi 实验室固件，使用纯 C11 与 ESP-IDF 5.5.4 编写。设备上电后提供开放热点 **NezhaCyber**，可在中文网页或原生 Android 终端中扫描附近 2.4 GHz 接入点、选择目标并发送反认证；设备日志通过 WebSocket 实时推送到两端，同时用板载 WS2812 状态灯显示工作状态。

> 仅用于你拥有书面授权、并且与外部网络隔离的实验室环境。不要对邻居、公共或未获授权的接入点、终端进行测试。

## 功能

- 开放 SoftAP：网络名称 `NezhaCyber`，无密码，门户地址 `http://192.168.4.1/`。
- 中文 Web 门户：扫描附近 Wi-Fi，显示网络名称、接入点地址、信道、信号强度和加密状态；选择目标；可选填终端地址；5–60 秒反认证；支持立即停止、倒计时、帧计数。
- 原生 Android 终端：Jetpack Compose 界面，自动引导连接 `NezhaCyber` 与 `http://192.168.4.1`，无需填写 IP；采用独立的 CRT 终端视觉，与 Web 门户风格区分。
- 实时日志：固件通过 `/ws/logs` WebSocket 推送完整 ESP 日志，门户与 Android 端同步显示。
- 主动发送：`make build` 默认启用原始帧检查覆盖，烧录后即可在门户中扫描并发送反认证。
- LED 状态灯：`include/led.h`、`src/led.c` 驱动 WS2812；支持空闲呼吸、扫描、攻击和错误状态。
- 调试热重启：门户右上角的“热重启”按钮或 `make hot-restart` 可让 ESP32-S3 软件复位并自动恢复页面。
- 无需源码级白名单，也不依赖 UART 控制口操作；`make test` 提供宿主机纯 C11 自测。

## 硬件

- ESP32-S3 N16R8（8 MB Flash）开发板与可传输数据的 USB 线。
- 常见 N16R8 板载 WS2812 使用 GPIO48；本固件默认 GPIO48、16 颗灯珠。
- 默认工具链为 ESP-IDF 5.5.4 与 Xtensa ESP32-S3 工具链；构建脚本默认使用本机 PlatformIO 的安装路径。

## 快速开始

```bash
make test          # 可选：宿主机 C11 自测
make flash         # 默认完整门户固件；自动探测串口
make monitor       # 可选：查看串口日志；自动探测串口
```

1. 烧录完成后，在手机或电脑的 Wi-Fi 列表中连接 **NezhaCyber**（开放网络，无需密码）。若系统提示“无互联网”，选择保持连接。
2. 浏览器打开 **http://192.168.4.1/**（没有自动弹出页面时手动输入）。
3. 点击“扫描附近 Wi-Fi”，等待扫描完成。
4. 在列表中选择目标接入点；如需只针对某个终端，填写客户端终端地址，留空则为广播反认证。
5. 选择持续时间（5/15/30/60 秒）并点击“开始反认证”；可以点击“停止”提前结束，或等待倒计时结束。
6. 页面会显示攻击状态、剩余时间以及成功/失败帧数。

未指定 `PORT` 时，`make flash` 自动探测 ESP32 串口；如果有多个候选会停止并列出它们，此时用 `PORT=/dev/cu.xxx` 明确指定。`make flash-monitor` 可在烧录后直接打开串口监视器。

Android 客户端位于独立项目 `app/` 中，使用 Jetpack Compose；安装调试包后可跳过手动输入 IP 的步骤，详见下方“Android 客户端”。本次新增的实时日志与 WebSocket 支持需要先重新执行 `make flash` 更新固件。

## 门户使用细节

- **扫描**：扫描 2.4 GHz 全部信道，门户最多展示 16 个接入点，并按信号强度从高到低排序。若没有结果，先确认附近有 2.4 GHz 网络后重新扫描。
- **目标选择**：接入点索引会随重新扫描改变；重新扫描后请在列表中重新选择目标。
- **目标终端**：输入框可填 `aa:bb:cc:dd:ee:ff` 形式的单播终端地址，此时发送定向反认证；留空或填 `ff:ff:ff:ff:ff:ff` 表示广播到该接入点的全部终端。
- **持续时间**：5–60 秒，默认 15 秒；到期自动停止，也可以手动停止。
- **信道切换**：目标接入点不在当前门户信道时，设备会在开始发送前切换到目标信道。切换会短暂切断门户连接；页面会自动重试，重新连接 `NezhaCyber` 后继续查看状态。攻击结束后门户停留在当前信道。
- **失败提示**：信道切换、驱动发送或扫描失败时，页面会显示错误，LED 变为错误状态；同时检查串口日志与 `RAW_DEAUTH` 构建。
- 门户是局域网内无认证 HTTP 服务，默认不做互联网转发；不要在不可信网络上暴露设备。

### HTTP 接口

| 方法 | 路径 | 说明 |
|---|---|---|
| GET | `/` | 中文门户页面 |
| GET | `/api/status` | 扫描/攻击状态、倒计时、帧计数与能力标志 |
| GET | `/api/aps` | 最近一次扫描得到的 接入点列表 |
| GET | `/api/scan` | 开始扫描（异步；随后轮询状态） |
| GET | `/api/start?index=0&station=&seconds=15` | 开始反认证；`station` 可留空表示广播 |
| GET | `/api/stop` | 停止反认证 |
| POST | `/api/restart` | 调试热重启：约 0.2 秒后软件复位 ESP32-S3 |
| WebSocket | `/ws/logs` | 设备实时日志流（文本帧，按行分隔） |

返回均为 UTF-8 JSON。`index` 是 `/api/aps` 返回的 `index`；`seconds` 的有效范围为 5–60。

### 实时日志

固件从应用入口开始捕获 ESP-IDF 的日志输出，并通过 `ws://192.168.4.1/ws/logs` 实时推送。WebSocket 只发送文本帧，每帧包含一条或多条以换行分隔的原始日志；连接建立后先补发保留的历史日志，再持续发送新日志。日志与串口输出同源，因此既包含项目的运行事件，也包含 ESP-IDF 本身的原始输出（系统日志可能为英文）；设备保留最近 128 行。

门户的“实时日志”面板会自动连接、自动滚动并可暂停/清空本地视图；Android 客户端同样通过该 WebSocket 显示完整日志。设备重启或切换信道造成连接中断后，客户端会自动重连。

### 调试热重启

门户右上角的“热重启”按钮会先弹出确认，再向 `POST /api/restart` 发送请求；ESP32-S3 在响应返回约 0.2 秒后通过 `esp_restart()` 复位。正在进行的扫描或反认证会中断。页面会显示“热重启中…”，自动轮询直到设备恢复，再重新同步状态。

电脑已经连接 `NezhaCyber` 时，也可以直接执行：

```bash
make hot-restart
```

默认请求 `http://192.168.4.1/api/restart`，可用 `PORTAL_URL` 覆盖。电脑不在门户网络时命令会失败并提示检查连接。热重启只复位芯片，不重新烧录固件。

## Android 客户端

原生 Android 客户端位于 `app/`，使用 Kotlin 与 Jetpack Compose，包名为 `com.nezha.cyber.console`，应用名称为“NezhaCyber 无线终端”。完整构建、权限与客户端行为说明见 [`app/README.md`](app/README.md)。

- **自动无线引导**：启动时先探测 `http://192.168.4.1/api/status`；无法直连时申请所需权限，通过 `WifiNetworkSpecifier` 请系统接入 `NezhaCyber`，用户确认后自动绑定该网络并读取设备状态，全程没有 IP 输入框。
- **远程操作**：接入点扫描与选择、可选终端地址、5/15/30/60 秒反认证、开始/停止、倒计时、已发送/失败帧数、热重启。
- **实时日志**：连接 `ws://192.168.4.1/ws/logs`，显示设备回放的历史日志和后续日志；支持自动跟随、暂停、清空、未读计数与指数退避重连。
- **链路恢复**：扫描或切换信道导致热点断开时自动重新探测；系统确认窗口可能再次出现，这是 Android 的限制。应用界面与全部可见文案为中文，采用近黑、等宽、方框细线、扫描线的 CRT 终端视觉，与 Web 门户的运维控制台风格区分。

构建与安装（JDK 17 及以上、Android SDK Platform 34、Build-Tools 34.0.0+）：

```bash
cd app
./gradlew :app:assembleDebug
adb install -r app/build/outputs/apk/debug/app-debug.apk
```

产物在 `app/app/build/outputs/apk/debug/app-debug.apk`（从仓库根目录看）。Gradle Wrapper 为 8.9，Android Gradle Plugin 为 8.7.3，Kotlin 为 2.0.21，Compose BOM 为 2024.06.00。Android 10 及以上都会显示系统无线接入确认；应用无法静默加入网络，也不会申请或保存额外密码。

## 构建

不带目标运行 `make` 会显示帮助。

| 变量 | 默认值 | 说明 |
|---|---|---|
| `LAB_ENABLE` | `1` | 初始化 Wi-Fi、门户与 SoftAP；设为 `0` 关闭射频与门户 |
| `ACTIVE_TX` | `1` | 允许门户发送反认证；设为 `0` 时只保存扫描能力 |
| `RAW_DEAUTH` | `1` | 启用 raw 帧检查覆盖；设为 `0` 时不打补丁、反认证 被禁用 |
| `IDF_BUILD_DIR` | `build/esp32s3` | ESP-IDF 构建目录 |
| `PORT` | 自动探测 | 烧录/监视串口；可以显式指定 `/dev/cu.xxx` |

常用命令：

```bash
make build                            # 默认完整门户反认证固件
make build RAW_DEAUTH=0               # 可扫描/选目标，但禁用反认证
make build LAB_ENABLE=0               # 不启用射频与门户
make flash PORT=/dev/cu.usbmodemXXXX  # 指定串口烧录
make hot-restart                      # 无线调试：重启设备（需连接 NezhaCyber）
make test                             # 宿主机 C11 自测
make format                           # 按 .clang-format 排版 C/H 文件
```

ESP-IDF 默认路径来自本机 PlatformIO 安装；如果 IDF 位于别处，可在运行 make 时覆盖 `IDF_PATH`、`IDF_PYTHON`、`IDF_TOOLCHAIN`。固件产物位于 `build/esp32s3/NezhaCyberWifiSec.bin`，命令原始输出与日志位于 `build/logs/`。

### RAW_DEAUTH 与 IDF 补丁

原厂 ESP-IDF 5.5.4 的 `esp_wifi_80211_tx()` 会通过 `ieee80211_raw_frame_sanity_check` 拒绝反认证帧。`RAW_DEAUTH=1` 时，`make build` 会在编译前自动运行：

```bash
scripts/patch_raw_backend.sh "<IDF_PATH>" esp32s3
```

脚本会把本机 IDF 的 `components/esp_wifi/lib/esp32s3/libnet80211.a` 中 `ieee80211_raw_frame_sanity_check` 改弱（原文件备份为 `libnet80211.a.orig`），随后链接 `platform/esp32s3_raw_frame_override.c` 中的强定义，使反认证帧通过检查。脚本可重复运行，只修改当前机器的 IDF 安装，不会把任何二进制库放入仓库。

还原原始库：

```bash
IDF_TOOLCHAIN="$HOME/.platformio/packages/toolchain-xtensa-esp-elf/bin" \
  scripts/patch_raw_backend.sh --revert "$HOME/.platformio/packages/framework-espidf" esp32s3
```

`ACTIVE_TX=0` 或 `RAW_DEAUTH=0` 时不会启用主动反认证；`RAW_DEAUTH=0` 的构建不会执行补丁。

### 主机自测

```bash
make test
```

宿主机用严格 C11 编译并运行 1053 项检查，覆盖 802.11 管理帧构帧/解析、门户状态机与 JSON、日志环形缓冲、接收环与信道调度、旧白名单引擎、串口控制协议等。

当前尚未在实体开发板上验证，因此没有完成空中发射、实际 LED 引脚或完整 SoftAP 的硬件测试；ESP-IDF 5.5.4 编译检查与主机测试通过，上板后请在受控环境实测。

## LED 状态灯

`include/led.h` 提供 `nz_led_init()`、`nz_led_set_mode()` 与 `nz_led_tick()`；`src/led.c` 在 ESP 平台上用 RMT 驱动 WS2812（GRB，800 kHz），在宿主机上为空桩。默认配置位于 `include/nz_config.h`：

| 宏 | 默认值 | 说明 |
|---|---:|---|
| `NZ_STATUS_LED_GPIO` | `48` | 常见 N16R8 板载 WS2812 数据脚；部分板型为 GPIO38 |
| `NZ_STATUS_LED_COUNT` | `16` | 串联 WS2812 数量；只接 1 颗也能工作，灯带更长时调大 |
| `NZ_STATUS_LED_BRIGHTNESS` | `32` | 0–255 亮度上限 |

| 状态 | 颜色/效果 |
|---|---|
| 空闲 | 蓝青色呼吸 |
| 扫描 | 黄色闪烁 |
| 发送反认证 | 红色快速闪烁 |
| 错误 | 红色常亮 |
| 关闭 | 全部熄灭 |

如果灯不亮，请检查板型数据脚、`NZ_STATUS_LED_COUNT` 与供电；修改配置后重新执行 `make flash`。

## 配置

`include/nz_config.h` 还定义了 `NZ_PORTAL_SSID`（默认 `NezhaCyber`）、`NZ_PORTAL_AP_CHANNEL`（默认 `1`）与 `NZ_PORTAL_HTTP_PORT`（默认 `80`）。修改网络名称后请连接新的热点名称；门户 IP 默认是 `192.168.4.1`。

早期基于 UART1 的静态白名单串口引擎仍保留在源码与测试中，但门户的启动与操作不依赖它，也不需要编辑 `src/nz_lab_allowlist.c`。

## 主要文件

```text
include/led.h                         状态灯接口
src/led.c                             WS2812 RMT 状态灯实现
include/nz_portal.h                   门户状态与 JSON 接口
src/nz_portal.c                       门户校验、排序与 JSON 序列化
include/nz_log_ring.h                 实时日志环形缓冲接口
src/nz_log_ring.c                     日志行保留、截断与序号管理
platform/esp32s3_portal.c             HTTP、扫描、信道切换与发送调度
platform/esp32s3_log_stream.c         ESP 日志捕获、WebSocket 广播任务
platform/esp32s3_radio.c              Wi-Fi 初始化、SoftAP 与驱动适配
platform/esp32s3_raw_frame_override.c 原始反认证帧检查强符号
src/portal.html                       中文单页门户（内嵌到固件）
scripts/patch_raw_backend.sh          IDF libnet80211.a 补丁与还原
scripts/hot_restart.py                make hot-restart 的 HTTP 请求脚本
tests/test_portal.c                   门户与反认证构帧测试
tests/test_log_ring.c                 实时日志缓冲测试
app/                                  Jetpack Compose Android 客户端
```

## 已知限制

- 仅支持 2.4 GHz；不提供 5 GHz、握手捕获、evil twin、beacon 洪泛等功能。
- 门户不枚举已关联终端；定向攻击需要手动填写客户端终端地址，否则使用广播反认证。
- Android 客户端尚未在实体热点上验证；系统无线确认、热点信道切换后的再次确认与 `onLost` 最终行为取决于 Android 版本和厂商系统。
- 尚未在实体板上验证；不同 N16R8 板型的 WS2812 引脚可能不同，需要按板修改配置。
- 扫描或切换信道时 SoftAP 可能短暂不可用；部分客户端不会自动重连，重新连接 `NezhaCyber` 后刷新页面即可。
- 反认证的实际效果取决于目标接入点/终端的 802.11 实现、PMF 等保护机制与射频环境。
- 实时日志保留最近 128 行，完整日志同时输出到串口；原始 ESP-IDF 日志中的英文系统标签保持原样，仅作为设备输出显示。
- 所有 Web 接口均无认证，仅适合隔离实验室环境。
