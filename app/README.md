# NezhaCyber 无线终端

NezhaCyber 无线终端是 **NezhaCyberWifiSec** 项目的原生 Android 客户端，包名（applicationId）为 `xin.ctkqiang.cyber.console`。它通过 Jetpack Compose 提供深炭黑、琥珀金与红绿状态色的红队终端操作台界面：顶部命令标签（01 概览 / 02 WLAN / 03 BLE / 04 日志）、链路遥测条、编号章节和等宽字体；连接 ESP32-S3 开放的 `NezhaCyber` 热点，自动探测 `192.168.4.1`，并完成无线网络扫描、反认证测试、BLE 连接压制、设备复位/BOOT 与实时日志查看。应用不包含 WebView，也不是网页的简单封装。

<img src="../docs/screenshots/android.png" alt="NezhaCyber 无线终端" width="300">

## 功能

- 自动探测设备链路；首次接入通过 Android 系统的无线接入提示连接 `NezhaCyber`，不需要输入 IP。
- 若手机已经连接 `NezhaCyber`，应用会直接绑定并复用该网络，不再重复弹出系统选择器。
- 显示设备状态、网络名称、设备地址、当前信道、原始反认证与主动发送能力。
- 扫描附近接入点，并显示网络名称、接入点地址、信道、信号强度与加密状态。
- 连接设备后自动开始扫描附近接入点，无需再手动点击扫描。
- 选择目标接入点；可选填终端地址，留空即广播至全部终端。
- 5、15、30、60 秒反认证，支持开始/停止、倒计时、已发送/失败帧数与上次结果。
- 目标信道与设备当前信道不同时，面板会提前提示 Wi-Fi 将短暂断开并自动恢复。
- 蓝牙 LE 连接压制：列出可连接的 BLE 广播设备，支持 5、15、30、60 秒连接压制，实时显示剩余时间、尝试次数与成功连接次数，并可在压制过程中停止。
- BLE 连接压制的边界：BLE 没有 Wi‑Fi 式可伪造的断开帧；应用会对所选外设反复发起连接并立即断开，用于测试设备的连接抗压能力，不会伪造第三方连接的链路层断开。
- 概览页集中显示链路遥测、设备能力、设备消息和会话快照；顶部标签包含状态提示与实时链路遥测。
- 复位与 BOOT 模式：复位会重启设备并自动恢复接入；BOOT 会重启进入 ROM 下载模式，适合通过 USB 重新烧录固件。
- 实时日志：通过 `ws://192.168.4.1/ws/logs` 接收设备历史日志与实时日志；支持跟随、拖动暂停、手动暂停/继续、本地清空、未读计数与指数退避重连。日志包含设备全部网络地址、已连接客户端地址，以及本机蓝牙地址与附近 BLE 设备地址。
- 竖屏单列与横屏双栏布局，全部界面文字为中文；设备原始日志按原样显示。

## 快速开始

需要 Android 10 及以上设备，并已烧录 NezhaCyberWifiSec 固件。

在仓库根目录可以直接执行：

```bash
make install-android
```

该目标会构建调试包、自动探测一台在线的 adb 设备、安装并启动应用。多台设备时请附上 `ANDROID_SERIAL=<序列号>`，`ANDROID_LAUNCH=0` 可跳过自动启动。

也可以手动构建：

```bash
cd app
./gradlew :app:assembleDebug
adb install -r app/build/outputs/apk/debug/app-debug.apk
```

也可以使用 Android Studio 直接打开 `app/` 项目并运行。

打开应用后：

1. 允许应用请求的“附近的设备”与“位置信息”权限（Android 10–12 为位置信息权限）。
2. 在 Android 系统的无线接入确认窗口中选择连接 `NezhaCyber`。
3. 在“概览”查看设备状态；切到“02 WLAN”标签页选择目标即可开始反认证，切到“03 BLE”标签页可选择 BLE 设备进行连接压制，切到“04 日志”查看实时输出。

Android 系统会为 `NezhaCyber` 显示标准接入确认窗口；在目标信道切换或设备复位后，窗口可能再次出现，应用会自动重新请求接入。也可以提前在系统无线网络设置中手动连接 `NezhaCyber`，应用检测到设备可达后会直接复用当前链路。

## 自动无线接入

应用使用 Android 10 起提供的 `ConnectivityManager.requestNetwork()` 与 `WifiNetworkSpecifier`，仅匹配 Wi-Fi 传输与网络名 `NezhaCyber`，并移除 `NET_CAPABILITY_INTERNET` 能力，以便系统允许无互联网的本地热点。系统确认后，应用通过 `bindProcessToNetwork()` 绑定该网络，所有请求自动发往固定的 `http://192.168.4.1`。

Android 13 及以上系统在选择无线网络时仍需要精确位置权限，因此应用会同时申请 `NEARBY_WIFI_DEVICES` 与 `ACCESS_FINE_LOCATION`；请保持系统定位服务开启。

若 `NezhaCyber` 已经在系统无线网络中连接，应用会直接绑定并复用该网络，不发起新的系统无线选择请求；只有在未连接时才会请求系统确认。

启动顺序：

1. 先尝试请求 `http://192.168.4.1/api/status`；若设备已经可达，直接复用当前链路。
2. 无法直达时，申请所需运行时权限并发起 `WifiNetworkSpecifier` 网络请求。
3. 网络可用后自动读取状态；链路中断、系统拒绝、设备重启或重复失败时进入重试流程，并提供“重新接入”和“立即重连”操作。

应用不申请或保存任何无线密码，也不使用旧版 `WifiManager` 连接接口。明文 HTTP 与 WebSocket 仅对 `192.168.4.1` 放行。

## 构建

环境：JDK 17 及以上、Android SDK Platform 34、Build-Tools 34.0.0+、可访问 Maven 仓库的网络。Gradle Wrapper 为 8.9；Android Gradle Plugin 为 8.7.3；Kotlin 为 2.0.21；Compose BOM 为 2024.06.00。

```bash
cd app
export ANDROID_HOME=/path/to/Android/sdk
./gradlew :app:assembleDebug
```

未设置 `ANDROID_HOME` 时，可以在 `app/local.properties` 中写入 `sdk.dir=/path/to/Android/sdk`。Gradle 构建产物位于 `app/build/outputs/apk/debug/app-debug.apk`（相对本目录）。

## 代码结构

```text
app/src/main/java/xin/ctkqiang/cyber/console/
├── MainActivity.kt               权限请求、系统设置跳转与 Compose 入口
├── core/
│   ├── constants/                DeviceContract、ConsoleText
│   └── format/                   地址校验、数字格式化、消息规范化与日志分级
├── data/
│   ├── model/                    AccessPoint、DeviceStatus、LogLine 等单类型文件
│   ├── network/                  DeviceServiceClient、DeviceResponseParser、LogStreamClient、WirelessLinkManager
│   └── repository/               DeviceRepository
└── ui/
    ├── theme/                    ConsolePalette、ConsoleTypography、NezhaTheme
    ├── components/               TerminalButton、ConsolePanel、StatusStrip、AccessPointRow、LogConsole 等
    └── console/                  ConsoleScreen、ConsoleViewModel、ConsoleUiState 与状态规则
```

界面层由 `ConsoleViewModel` 持有 `StateFlow` 状态，`DeviceRepository` 封装控制接口与日志流，`WirelessLinkManager` 负责系统无线请求与进程网络绑定。常量与界面文案分别集中在 `DeviceContract` 和 `ConsoleText` 中，UI 组件与格式化逻辑拆分为独立文件以便复用。
