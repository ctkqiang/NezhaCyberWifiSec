# NezhaCyber 无线终端（Android）

NezhaCyber ESP32-S3 便携热点的原生 Android 现场操作终端。使用 Kotlin 与 Jetpack Compose 编写，不包含 WebView。

应用采用 CRT 终端操作台视觉：近黑底色、等宽字体、方块细边框、ASCII 分隔符、轻微扫描线和克制的光标闪烁。界面文字仅使用中文；`NezhaCyber` 品牌名、设备地址、数值、标准单位以及设备原始日志/数据除外。

## 功能

- 自动发现并接入 `NezhaCyber` 热点，固定使用 `http://192.168.4.1`，没有 IP 输入项。
- 设备链路、网络名称、设备地址、当前信道、原始反认证与主动发送能力状态。
- 扫描附近接入点；接入点列表显示网络名称、接入点地址、信道、信号强度与加密状态，并可选择目标。
- 反认证：可选终端地址（留空为广播）、5/15/30/60 秒持续时间、启动/停止、剩余时间、已发送/失败帧数和上次结果。
- 热重启：中文确认对话框，确认后 `POST /api/restart`，随后自动重新探测并恢复接入。
- 实时日志：`ws://192.168.4.1/ws/logs`，保留并显示设备回放的历史日志和后续实时日志；自动跟随、拖动暂停、手动暂停/继续、本地清空、连接状态与指数退避重连。
- 链路中断与系统网络请求被拒绝时的中文提示、自动恢复与手动重试。
- 竖屏单列（日志固定在底部）与横屏/宽屏双栏布局。

## 构建

环境：JDK 17 及以上（本次使用 JDK 20）、Android SDK Platform 34、Build-Tools 34.0.0+、网络可访问 Maven 仓库。Gradle Wrapper 为 8.9；Android Gradle Plugin 8.7.3；Kotlin 2.0.21；Compose BOM 2024.06.00。

```bash
cd app

export JAVA_HOME=/Users/johnmelodyme/Library/Java/JavaVirtualMachines/openjdk-20.0.1/Contents/Home
export ANDROID_HOME=/Users/johnmelodyme/Library/Android/sdk

./gradlew :app:assembleDebug
```

如果未设置 `ANDROID_HOME`，在本目录的 `local.properties` 中写入 `sdk.dir=/path/to/Android/sdk` 即可。`local.properties`、`.gradle/` 与 `build/` 已被 `.gitignore` 忽略。

产物：

```
app/build/outputs/apk/debug/app-debug.apk
```

安装到已开启调试的设备：

```bash
adb install -r app/build/outputs/apk/debug/app-debug.apk
```

## 自动无线接入与系统限制

Android 10 及以上不允许应用静默连接指定热点。本应用使用 `ConnectivityManager.requestNetwork()`、`WifiNetworkSpecifier`（网络名 `NezhaCyber`、仅 Wi-Fi 传输、移除网络能力 `NET_CAPABILITY_INTERNET`）并调用 `bindProcessToNetwork()`。系统会展示接入确认窗口；应用无法也不应绕过该确认。

处理顺序：

1. 启动时先尝试访问 `http://192.168.4.1/api/status`。若当前链路已可访问设备，直接复用，不发起网络请求，也不要求额外权限。
2. 若不可访问，则请求所需运行时权限：Android 13 及以上为 `NEARBY_WIFI_DEVICES`，Android 10–12 为 `ACCESS_FINE_LOCATION`。授权后发起 `WifiNetworkSpecifier` 请求。
3. `onLost`、`onUnavailable` 或连续两次状态请求失败都会进入中文链路提示与恢复流程：自动重新探测、重新请求网络，并提供“立即重连 / 重新接入”入口。自动恢复最多连续尝试 3 次。
4. 若用户拒绝系统网络确认，应用显示中文未接入状态并保留重试入口。系统确认窗口若在 45 秒内没有结果，应用超时退出等待并提供手动重试。
5. 热重启、攻击或扫描导致的信道切换会断开热点链路。应用将该情况视为可恢复中断；重新请求网络时系统可能再次显示确认窗口，这是平台行为。

权限被拒绝时，界面会显示“权限被拒”状态、原因说明、“重新授权”和“打开系统设置”按钮；从系统设置授权后返回应用会自动重新探测并接入。

## 客户端行为

- 扫描按设备接口约定处理：`/api/scan` 返回成功后不会立即认为扫描结束，而是等待 `scanning` 出现或经过 2.5 秒宽限期；确认扫描结束后再读取 `/api/aps` 并重新启用选择。扫描期间锁定目标选择，保留旧列表时也禁止操作。
- 状态轮询间隔 700 ms。攻击倒计时、帧计数与设备消息来自 `/api/status`。
- 启动参数：`/api/start?index=<索引>&station=<可选终端地址>&seconds=<5|15|30|60>`；终端地址为空即广播。非空地址会先校验为六组两位十六进制加冒号，并统一大写。
- 热重启确认后调用 `POST /api/restart`，清空本地接入点与目标；等待 2.4 秒后自动重新探测/接入。成功恢复后显示“设备已重启并重新上线。”
- 服务端返回的 `message` 会显示为设备消息；为满足界面中文要求，显示前会把常见的 `Deauth`、`Wi-Fi`、`SSID`、`BSSID`、`RSSI`、`MAC` 等术语规范化为对应中文。日志内容保持原始文本，不翻译、不裁剪。
- 日志最多保留 2000 行；自动跟随在用户拖动离开底部时自动暂停并累计未读。日志 WebSocket 断开后按 1 秒、2 秒、4 秒、8 秒封顶的退避重连。
- 明文 HTTP/WS 仅对 `192.168.4.1` 放行（`network_security_config.xml`），同时清单声明 `android:usesCleartextTraffic="true"`。
- 不使用旧版 `WifiManager` 连接接口，不包含 WebView，不包含 IP 输入框。

## 代码结构

```
app/src/main/java/com/nezha/cyber/console/
├── MainActivity.kt                 权限请求、系统设置跳转、Compose 入口
├── core/
│   ├── constants/                  DeviceContract、ConsoleText
│   └── format/                     地址校验、数字/倒计时格式、设备消息规范化、日志级别
├── data/
│   ├── model/                      AccessPoint、DeviceStatus、LogLine 等单类型文件
│   ├── network/                    DeviceServiceClient、DeviceResponseParser、LogStreamClient、WirelessLinkManager
│   └── repository/                 DeviceRepository
└── ui/
    ├── theme/                      ConsolePalette、ConsoleTypography、NezhaTheme、ConsoleTone
    ├── components/                 TerminalButton、ConsolePanel、StatusStrip、AccessPointRow、LogConsole 等
    └── console/                    ConsoleScreen、ConsoleViewModel、ConsoleUiState、状态规则与对话框
```

架构为轻量 MVVM + Kotlin `StateFlow`：`ConsoleViewModel` 负责链路/扫描/攻击/日志协调；`DeviceRepository` 封装 HTTP 与日志流；`WirelessLinkManager` 只处理系统无线网络请求与进程绑定；网络模型由 `DeviceResponseParser` 解析。常量集中在专用对象中，ViewModel 通过 `ConsoleUiStateRules` 与界面共享可操作条件。

## 已知限制

- 尚未在真实 ESP32-S3 热点上验证；系统无线确认、信道切换后的再次确认与 `onLost` 终态可能因 Android 版本和厂商定制而不同。
- Android 10 及以上不允许应用静默加入无线网络，系统确认窗口无法绕过；扫描或重启后可能再次要求确认。
- 不包含自动客户端嗅探；目标终端地址需要手动填写，留空时向所选接入点的全部终端广播。
- 实时日志最多保留 2000 行；原始 ESP-IDF 日志中的英文系统标签保持原样，不翻译、不裁剪。
