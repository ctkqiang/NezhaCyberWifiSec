# NezhaCyberWifiSec

运行在 ESP32-S3 N16R8 上的 Wi-Fi 实验室门户固件，使用纯 C11 与 ESP-IDF 5.5.4 编写。设备上电后提供开放热点 **NezhaCyber**，在中文网页里扫描附近 2.4 GHz 接入点、选择目标并发送 deauthentication，同时用板载 WS2812 状态灯显示工作状态。

> 仅用于你拥有书面授权、并且与外部网络隔离的实验室环境。不要对邻居、公共或未获授权的接入点、终端进行测试。

## 功能

- 开放 SoftAP：SSID `NezhaCyber`，无密码，门户地址 `http://192.168.4.1/`。
- 中文 Web 门户：扫描附近 Wi-Fi，显示 SSID、BSSID、信道、RSSI 和加密状态；选择目标；可选填终端 MAC；5–60 秒 Deauth；支持立即停止、倒计时、帧计数。
- 主动发送：`make build` 默认启用 raw deauth 帧覆盖，烧录后即可在门户中扫描并发送 deauth。
- LED 状态灯：`include/led.h`、`src/led.c` 驱动 WS2812；支持空闲呼吸、扫描、攻击和错误状态。
- 调试热重启：门户右上角的“热重启”按钮或 `make hot-restart` 可让 ESP32-S3 软件复位并自动恢复页面。
- 无需源码级 allowlist，也不依赖 UART 控制口操作；`make test` 提供宿主机纯 C11 自测。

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
4. 在列表中选择目标 AP；如需只针对某个终端，填写客户端 MAC，留空则为广播 deauth。
5. 选择持续时间（5/15/30/60 秒）并点击“开始 Deauth”；可以点击“停止”提前结束，或等待倒计时结束。
6. 页面会显示攻击状态、剩余时间以及成功/失败帧数。

未指定 `PORT` 时，`make flash` 自动探测 ESP32 串口；如果有多个候选会停止并列出它们，此时用 `PORT=/dev/cu.xxx` 明确指定。`make flash-monitor` 可在烧录后直接打开串口监视器。

## 门户使用细节

- **扫描**：扫描 2.4 GHz 全部信道，门户最多展示 16 个 AP，并按 RSSI 从高到低排序。若没有结果，先确认附近有 2.4 GHz 网络后重新扫描。
- **目标选择**：AP 索引会随重新扫描改变；重新扫描后请在列表中重新选择目标。
- **目标终端**：输入框可填 `aa:bb:cc:dd:ee:ff` 形式的单播 MAC，此时发送定向 deauth；留空或填 `ff:ff:ff:ff:ff:ff` 表示广播到该 AP 的全部终端。
- **持续时间**：5–60 秒，默认 15 秒；到期自动停止，也可以手动停止。
- **信道切换**：目标 AP 不在当前门户信道时，设备会在开始发送前切换到目标信道。切换会短暂切断门户连接；页面会自动重试，重新连接 `NezhaCyber` 后继续查看状态。攻击结束后门户停留在当前信道。
- **失败提示**：信道切换、驱动发送或扫描失败时，页面会显示错误，LED 变为错误状态；同时检查串口日志与 `RAW_DEAUTH` 构建。
- 门户是局域网内无认证 HTTP 服务，默认不做互联网转发；不要在不可信网络上暴露设备。

### HTTP 接口

| 方法 | 路径 | 说明 |
|---|---|---|
| GET | `/` | 中文门户页面 |
| GET | `/api/status` | 扫描/攻击状态、倒计时、帧计数与能力标志 |
| GET | `/api/aps` | 最近一次扫描得到的 AP 列表 |
| GET | `/api/scan` | 开始扫描（异步；随后轮询状态） |
| GET | `/api/start?index=0&station=&seconds=15` | 开始 Deauth；`station` 可留空表示广播 |
| GET | `/api/stop` | 停止 Deauth |
| POST | `/api/restart` | 调试热重启：约 0.2 秒后软件复位 ESP32-S3 |

返回均为 UTF-8 JSON。`index` 是 `/api/aps` 返回的 `index`；`seconds` 的有效范围为 5–60。

### 调试热重启

门户右上角的“热重启”按钮会先弹出确认，再向 `POST /api/restart` 发送请求；ESP32-S3 在响应返回约 0.2 秒后通过 `esp_restart()` 复位。正在进行的扫描或 Deauth 会中断。页面会显示“热重启中…”，自动轮询直到设备恢复，再重新同步状态。

电脑已经连接 `NezhaCyber` 时，也可以直接执行：

```bash
make hot-restart
```

默认请求 `http://192.168.4.1/api/restart`，可用 `PORTAL_URL` 覆盖。电脑不在门户网络时命令会失败并提示检查连接。热重启只复位芯片，不重新烧录固件。

## 构建

不带目标运行 `make` 会显示帮助。

| 变量 | 默认值 | 说明 |
|---|---|---|
| `LAB_ENABLE` | `1` | 初始化 Wi-Fi、门户与 SoftAP；设为 `0` 关闭射频与门户 |
| `ACTIVE_TX` | `1` | 允许门户发送 Deauth；设为 `0` 时只保存扫描能力 |
| `RAW_DEAUTH` | `1` | 启用 raw 帧检查覆盖；设为 `0` 时不打补丁、Deauth 被禁用 |
| `IDF_BUILD_DIR` | `build/esp32s3` | ESP-IDF 构建目录 |
| `PORT` | 自动探测 | 烧录/监视串口；可以显式指定 `/dev/cu.xxx` |

常用命令：

```bash
make build                            # 默认完整门户 Deauther 固件
make build RAW_DEAUTH=0               # 可扫描/选目标，但禁用 Deauth
make build LAB_ENABLE=0               # 不启用射频与门户
make flash PORT=/dev/cu.usbmodemXXXX  # 指定串口烧录
make hot-restart                      # 无线调试：重启设备（需连接 NezhaCyber）
make test                             # 宿主机 C11 自测
make format                           # 按 .clang-format 排版 C/H 文件
```

ESP-IDF 默认路径来自本机 PlatformIO 安装；如果 IDF 位于别处，可在运行 make 时覆盖 `IDF_PATH`、`IDF_PYTHON`、`IDF_TOOLCHAIN`。固件产物位于 `build/esp32s3/NezhaCyberWifiSec.bin`，命令原始输出与日志位于 `build/logs/`。

### RAW_DEAUTH 与 IDF 补丁

原厂 ESP-IDF 5.5.4 的 `esp_wifi_80211_tx()` 会通过 `ieee80211_raw_frame_sanity_check` 拒绝 deauth 帧。`RAW_DEAUTH=1` 时，`make build` 会在编译前自动运行：

```bash
scripts/patch_raw_backend.sh "<IDF_PATH>" esp32s3
```

脚本会把本机 IDF 的 `components/esp_wifi/lib/esp32s3/libnet80211.a` 中 `ieee80211_raw_frame_sanity_check` 改弱（原文件备份为 `libnet80211.a.orig`），随后链接 `platform/esp32s3_raw_frame_override.c` 中的强定义，使 deauth 帧通过检查。脚本可重复运行，只修改当前机器的 IDF 安装，不会把任何二进制库放入仓库。

还原原始库：

```bash
IDF_TOOLCHAIN="$HOME/.platformio/packages/toolchain-xtensa-esp-elf/bin" \
  scripts/patch_raw_backend.sh --revert "$HOME/.platformio/packages/framework-espidf" esp32s3
```

`ACTIVE_TX=0` 或 `RAW_DEAUTH=0` 时不会启用主动 Deauth；`RAW_DEAUTH=0` 的构建不会执行补丁。

### 主机自测

```bash
make test
```

宿主机用严格 C11 编译并运行 1031 项检查，覆盖 802.11 管理帧构帧/解析、门户状态机与 JSON、接收环与信道调度、旧 allowlist 引擎、串口控制协议等。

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
| 发送 Deauth | 红色快速闪烁 |
| 错误 | 红色常亮 |
| 关闭 | 全部熄灭 |

如果灯不亮，请检查板型数据脚、`NZ_STATUS_LED_COUNT` 与供电；修改配置后重新执行 `make flash`。

## 配置

`include/nz_config.h` 还定义了 `NZ_PORTAL_SSID`（默认 `NezhaCyber`）、`NZ_PORTAL_AP_CHANNEL`（默认 `1`）与 `NZ_PORTAL_HTTP_PORT`（默认 `80`）。修改 SSID 后请连接新的热点名称；门户 IP 默认是 `192.168.4.1`。

早期基于 UART1 的静态 allowlist 串口引擎仍保留在源码与测试中，但门户的启动与操作不依赖它，也不需要编辑 `src/nz_lab_allowlist.c`。

## 主要文件

```text
include/led.h                         状态灯接口
src/led.c                             WS2812 RMT 状态灯实现
include/nz_portal.h                   门户状态与 JSON 接口
src/nz_portal.c                       门户校验、排序与 JSON 序列化
platform/esp32s3_portal.c             HTTP、扫描、信道切换与发送调度
platform/esp32s3_radio.c              Wi-Fi 初始化、SoftAP 与驱动适配
platform/esp32s3_raw_frame_override.c 原始 deauth 帧检查强符号
src/portal.html                       中文单页门户（内嵌到固件）
scripts/patch_raw_backend.sh          IDF libnet80211.a 补丁与还原
scripts/hot_restart.py                make hot-restart 的 HTTP 请求脚本
tests/test_portal.c                   门户与 deauth 构帧测试
```

## 已知限制

- 仅支持 2.4 GHz；不提供 5 GHz、握手捕获、evil twin、beacon 洪泛等功能。
- 门户不枚举已关联终端；定向攻击需要手动填写客户端 MAC，否则使用广播 deauth。
- 尚未在实体板上验证；不同 N16R8 板型的 WS2812 引脚可能不同，需要按板修改配置。
- 扫描或切换信道时 SoftAP 可能短暂不可用；部分客户端不会自动重连，重新连接 `NezhaCyber` 后刷新页面即可。
- deauth 的实际效果取决于目标 AP/终端的 802.11 实现、PMF 等保护机制与射频环境。
- 所有 Web 接口均无认证，仅适合隔离实验室环境。
