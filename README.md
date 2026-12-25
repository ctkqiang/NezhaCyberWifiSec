# 哪吒网络安全

<p align="center">
  <img src="assets/logo.png" alt="哪吒网络安全" width="160">
</p>

<p align="center">
  <code>ESP32-S3 N16R8</code> · <code>ESP-IDF 5.5.4</code> · <code>C11</code> · <code>Jetpack Compose</code> · <code>Android 10+</code>
</p>

<p align="center">
  <a href="https://github.com/ctkqiang/NezhaCyberWifiSec"><img src="https://img.shields.io/badge/GitHub-NezhaCyberWifiSec-181717?logo=github&logoColor=white" alt="GitHub"></a>
  <a href="docs/index.html"><img src="https://img.shields.io/badge/docs-interface%20showcase-d6b16c" alt="docs"></a>
  <a href="https://www.ctkqiang.xin/NezhaCyberWifiSec/install.html"><img src="https://img.shields.io/badge/install-USB%20Web%20Flasher-d6b16c" alt="USB Web Flasher"></a>
  <img src="https://img.shields.io/badge/ESP--IDF-5.5.4-2f6f5e" alt="ESP-IDF">
  <img src="https://img.shields.io/badge/tests-1053%20passed-brightgreen" alt="tests">
</p>

`哪吒网络安全` 是运行在 **ESP32-S3 N16R8** 上的本地无线安全实验终端：开放热点、中文 Web 门户、串口终端与原生 Android 红队操作台，全部围绕一块本地设备完成。

- **一块板，三端操作台**：`make monitor` 串口终端、浏览器 Web 门户和原生 Android 客户端共享同一套 JSON 接口与实时日志流。
- **完整的 WLAN 链路**：扫描附近 2.4 GHz 接入点，查看网络名称、接入点地址、信道、信号强度与加密状态；选择目标后发起广播或定向反认证。
- **BLE 侦察与连接压制**：低占空比被动扫描附近 BLE 广播，选择可连接设备发起 5 / 15 / 30 / 60 秒连接压力，实时显示尝试次数、成功连接次数与剩余时间。
- **能看见的过程**：固件捕获的 ESP-IDF 日志通过 `/ws/logs` 推到 Web 与 Android 两端，支持历史回放、自动滚动、暂停、清空与断线重连。
- **设备控制**：两端均提供热重启、复位与 BOOT 下载模式操作；板载 WS2812 状态灯同步反馈空闲、扫描、发送与错误状态。
- **本地优先**：设备本身提供全部控制接口与中文界面；串口、浏览器和 Android 终端都是第一等入口。

> ⚠️ 仅可用于已取得**书面授权**、与外界隔离的实验环境。扫描、反认证与 BLE 连接压制会发出真实无线流量；使用前请确认授权范围与目标。

---

## 在线安装固件

<p align="center">
  <a href="https://www.ctkqiang.xin/NezhaCyberWifiSec/install.html"><img src="docs/screenshots/installer.png" alt="哪吒网络安全 USB 串口网页刷写器：选择 v1.0.0，下载并校验完整固件，终端实时显示刷写日志" width="880"></a>
</p>

<p align="center">
  <a href="https://www.ctkqiang.xin/NezhaCyberWifiSec/install.html"><strong>打开 USB 串口网页刷写器 →</strong></a><br/>
  <sub>不用编译，在 Chrome / Edge 中选择 GitHub Release 或 GitLab Release 版本，下载并校验固件，连接 USB 串口即可刷写 ESP 芯片；页面终端会实时显示握手与写入过程。</sub>
</p>

打开 **[在线刷写器](https://www.ctkqiang.xin/NezhaCyberWifiSec/install.html)**，按页面步骤操作：

1. 选择 **GitHub Release** 或 **GitLab Release**，挑选要安装的版本。
2. 点击 **下载并校验固件**，自动核对 SHA-256。
3. 点击 **连接 ESP 芯片**，选择 ESP32-S3 对应的 USB 串口。
4. 点击 **写入固件**，在网页终端中查看刷写进度与重启日志。

当前 Release 固件目标为 **ESP32-S3 N16R8**；ESP8266 等其他 ESP 芯片请使用适配的本地 full-flash 镜像。

---

## 界面

<p align="center">
  <a href="docs/screenshots/terminal.png"><img src="docs/screenshots/terminal.png" alt="哪吒网络安全串口终端界面（日志已脱敏）" width="880"></a>
</p>

<p align="center">
  <sub><code>make monitor</code> · 串口终端：启动、热点、扫描、信道切换与反认证事件流（日志已脱敏，点击看大图）</sub>
</p>

<br/>

<p align="center">
  <a href="docs/screenshots/portal.png"><img src="docs/screenshots/portal.png" alt="哪吒网络安全中文 Web 门户（扫描结果已脱敏）" width="880"></a>
</p>

<p align="center">
  <sub><code>http://192.168.4.1/</code> · Web 门户：目标发现、反认证控制、BLE 连接压制与实时日志（扫描结果已脱敏）</sub>
</p>

<br/>

<p align="center">
  <a href="docs/screenshots/android.png"><img src="docs/screenshots/android.png" alt="哪吒网络安全 Android 客户端（扫描与 BLE 数量已脱敏）" width="340"></a>
</p>

<p align="center">
  <sub><code>xin.ctkqiang.cyber.console</code> · Android 终端：红队操作台、链路遥测与实时日志（数量已脱敏）</sub>
</p>

> 截图中的 SSID、BSSID、BLE 地址、MAC 地址与扫描结果均已脱敏。完整展示页见 [`docs/index.html`](docs/index.html)。

---

## 快速开始

> **网页安装：** 不想在本机编译？直接打开 [在线 USB 串口刷写器](https://www.ctkqiang.xin/NezhaCyberWifiSec/install.html)，选择版本后通过 USB 串口安装固件。

### 烧录固件

```bash
make flash        # 构建并烧录完整固件；自动探测串口
make monitor      # 打开串口终端，实时查看设备日志
```

需要指定串口时：

```bash
make flash PORT=/dev/cu.usbmodemXXXX
```

### 打开 Web 门户

1. 连接开放热点 **NezhaCyber**；若系统提示“无互联网”，选择保持连接。
2. 浏览器访问 `http://192.168.4.1/`。
3. 在「目标发现」点击 **扫描附近网络**，选择目标，按需填写终端地址与持续时间，然后点击 **开始反认证**；需要 BLE 测试时切换到「蓝牙连接压制」。

### 安装 Android 终端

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

### 4. 网页 USB 串口刷写

在桌面版 Chrome 或 Edge 中打开 [USB 串口网页刷写器](docs/install.html)：

1. 选择 **GitHub Release** 或 **GitLab Release**，再从列表选择版本。
2. 点击 **下载并校验固件**，页面会下载 `full-flash.bin` 并核对 SHA-256。
3. 点击 **连接 ESP 芯片**，在浏览器弹出的串口选择窗口中选择设备的 USB 串口。
4. 点击 **写入固件**；ROM 握手、Flash 写入、MD5 校验与设备重启日志会实时显示在页面终端中。

网页刷写器支持 ESP8266、ESP32、ESP32-S2/S3/C2/C3/C5/C6/H2/P4 等 esptool-js 可识别的芯片；固件镜像必须与芯片匹配。当前项目 Release 固件面向 ESP32-S3 N16R8；ESP8266 等其他芯片请使用各自对应的本地 full-flash 镜像，通过“本地固件”载入。

---

## 核心能力

### WLAN 与反认证

- 扫描附近 2.4 GHz 接入点，展示网络名称、接入点地址、信道、信号强度与加密状态。
- 选择目标后可以广播给全部终端，或填写单个终端地址定向发送。
- 支持 5 / 15 / 30 / 60 秒持续时间、立即停止、倒计时、成功帧数与失败帧数。
- 目标信道与设备当前信道不同时，自动切换到目标信道。
- 目标结果与实时状态同步显示在 Web 门户、Android 终端和串口日志中。

### BLE 扫描与连接压制

- ESP32-S3 的 BLE 控制器以低占空比持续被动扫描附近设备，记录设备地址、地址类型、名称与 RSSI。
- 日志客户端接入时输出当前 BLE 设备快照；扫描状态与最近设备数量同步到两端界面。
- 选择可连接广播设备后发起 5 / 15 / 30 / 60 秒连接压制，实时显示尝试次数、成功连接次数与剩余时间。
- 压制期间暂停 BLE 扫描，结束后自动恢复。

### 实时日志与设备控制

- 固件捕获 ESP-IDF 日志，通过 `/ws/logs` WebSocket 推送；支持历史回放、自动滚动、暂停、清空与断线重连。
- 串口终端、Web 门户与 Android 终端共享日志流，方便对照界面状态与设备事件。
- 两端均提供热重启、复位与 BOOT 下载模式；复位后自动恢复连接。
- 板载 WS2812 状态灯用颜色与呼吸/闪烁节奏表示空闲、扫描、反认证与错误状态。

---

## 本机接口

固件在 `80` 端口提供 JSON 控制接口，`/ws/logs` 提供按行分隔的实时日志流：

| 接口 | 说明 |
|---|---|
| `/api/status` | 设备状态、当前信道、反认证与 BLE 状态、消息 |
| `/api/aps` | 最近一次扫描的接入点结果 |
| `/api/scan` | 触发附近 2.4 GHz 接入点扫描 |
| `/api/start` / `/api/stop` | 开始 / 停止反认证 |
| `/api/ble` | BLE 设备列表与连接压制状态 |
| `/api/ble/start` / `/api/ble/stop` | 开始 / 停止 BLE 连接压制 |
| `/api/restart` | 热重启设备 |
| `/api/boot` | 重启进入 ROM 下载模式 |
| `/ws/logs` | 历史日志 + 实时日志流 |

Web 门户与 Android 终端调用同一套接口；串口日志输出与设备本身保持同源。

---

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

---

## 技术构成

| 部分 | 技术 | 入口 |
|---|---|---|
| 固件 | 纯 C11、ESP-IDF 5.5.4、ESP32-S3 | `platform/`、`src/` |
| 串口终端 | `make monitor` + 实时捕获 | `platform/esp32s3_console.c` |
| Web 门户 | 单文件 HTML、CSS、JavaScript、WebSocket | `portal/portal.html` |
| Android 终端 | Kotlin、Jetpack Compose、OkHttp、Android 10+ | `app/` |
| BLE | ESP-IDF NimBLE、观察者 + Central 角色 | `platform/esp32s3_bluetooth_log.c` |
| 文档展示 | HTML + CSS + 原生 JavaScript（shadcn 风格） | `docs/index.html` |
| 宿主测试 | C11 自测 | `tests/` |

### 目录结构

```text
NezhaCyberWifiSec/
├── .github/workflows/       # GitHub Actions：C 固件、Android APK 与 Release
├── .gitlab-ci.yml           # GitLab CI/CD：测试、构建与 GitLab Release
├── portal/                  # Web 门户（单文件 HTML/CSS/JavaScript）
├── platform/                # ESP32-S3 适配：门户、BLE、原始帧、日志流
├── src/                     # 纯 C11 核心协议、反认证引擎与门户逻辑
├── include/                 # 公共头文件与项目配置
├── tests/                   # 宿主 C11 自测
├── app/                     # Android 客户端（Kotlin / Jetpack Compose）
├── docs/                    # HTML/CSS 展示页、脱敏截图与捐赠二维码
├── assets/                  # README logo
├── scripts/                 # 构建、刷写与工具脚本
└── makefile                 # 构建、刷写、测试与安装入口
```

---

## 文档

- [界面展示页](docs/index.html)：三种界面、能力、结构与快速开始；打开 HTML 即可预览，或 `python3 -m http.server 8000 --directory docs`。
- [USB 串口网页刷写](docs/install.html)：在 Chrome / Edge 中选择 GitHub 或 GitLab Release 版本，通过 Web Serial 写入匹配的 ESP 芯片（当前 Release 固件目标为 ESP32-S3；其他 ESP 可使用本地 full-flash 镜像），并实时查看串口终端。在线入口：<https://ctkqiang.xin/NezhaCyberWifiSec/install.html>
- 在线展示页：<https://ctkqiang.xin/NezhaCyberWifiSec/>
- GitLab Pages：默认分支的 `pages` job 会把展示页发布到 <https://ctkqiang.gitlab.io/nezhacyberwifisec/>。
- [Android 客户端说明](app/README.md)：功能、系统无线接入流程、构建方式与代码结构。

---

## 发布

推送 `vMAJOR.MINOR.PATCH` tag 会触发两条发布流水线，分别创建 GitHub Release 与 GitLab Release：

| 平台 | 配置 | 发布结果 |
|---|---|---|
| GitHub Actions | [`.github/workflows/release.yml`](.github/workflows/release.yml) | GitHub Release |
| GitLab CI/CD | [`.gitlab-ci.yml`](.gitlab-ci.yml) | GitLab Release · GitLab Pages |

```bash
git tag v1.0.0
git push origin v1.0.0
git push gitlab v1.0.0
```

流水线会先编译并运行宿主 C11 自测，再在 ESP-IDF 5.5.4 容器中构建 C 固件、在 Android SDK 34 环境中构建 release APK，最后生成校验和并发布。GitHub Actions 也可以在 Actions 页面通过 `workflow_dispatch` 指定一个已有 tag 手动发布。

GitHub Release 的 full-flash 固件与校验和会额外镜像到 `docs/firmware/<tag>/`，供浏览器刷写器从同源站点读取；GitLab Release 的固件则直接通过带 CORS 的 GitLab API artifacts 下载。浏览器刷写器位于 [`docs/install.html`](docs/install.html)。

浏览器刷写器按 esptool-js 支持 ESP8266 与 ESP32 系列芯片；当前项目发布流水线只生成 ESP32-S3 固件。连接其他芯片时请选择对应的本地 full-flash 镜像；默认会阻止写入目标芯片不匹配的镜像。

如需为 APK 使用自己的签名证书，在 GitHub Secrets 或 GitLab CI/CD Variables 中设置 `ANDROID_KEYSTORE_BASE64`、`ANDROID_KEYSTORE_PASSWORD`、`ANDROID_KEY_ALIAS` 与 `ANDROID_KEY_PASSWORD`；未设置时使用 Android 调试证书签名。

| 发布资产 | 用途 |
|---|---|
| `NezhaCyberWifiSec-vX.Y.Z-firmware.bin` | C 应用固件（从 `0x10000` 写入） |
| `NezhaCyberWifiSec-vX.Y.Z-full-flash.bin` | ESP32-S3 完整刷写镜像（从 `0x0` 写入） |
| `NezhaCyberWifiSec-vX.Y.Z-android.apk` | Android 10+ 客户端 |
| `NezhaCyberWifiSec-vX.Y.Z-sha256sums.txt` | SHA-256 校验和 |

```bash
esptool.py --chip esp32s3 write_flash 0x0 NezhaCyberWifiSec-vX.Y.Z-full-flash.bin
adb install -r NezhaCyberWifiSec-vX.Y.Z-android.apk
```

---

<div align="center">

<h2>支持</h2>

<p>如果您觉得本项目对您有帮助，欢迎请我喝杯咖啡</p>
<p><sub>您的支持是我持续维护和改进的动力</sub></p>

<br/>

<strong>微信扫码捐赠</strong><br/><br/>
<img src="docs/assets/wechat-donation.png" alt="微信扫码捐赠" width="240" style="border-radius: 12px; box-shadow: 0 4px 12px rgba(0,0,0,0.15);" />

<br/>
<br/>

<sub>© 2027 哪吒网络安全 · 仅限已授权目标使用</sub>

</div>
