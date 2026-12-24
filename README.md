# NezhaCyberWifiSec

面向 **ESP32-S3** 的授权无线安全实验室原型：纯 C11 / ESP-IDF 5.5.4，无 Arduino 封装。
范围是 2.4 GHz 管理帧监听与受控的单播 deauthentication 测试；默认构建保持锁定，不开启射频、不自动扫描、不发送任何帧。

> 仅限经书面授权、隔离的实验室环境。不要对邻居、公共或未获授权的 AP / 终端使用。

## 先说结论：ESP-IDF 5.5.4 的 deauth 限制

原厂 ESP-IDF 5.5.4 的 `esp_wifi_80211_tx()` 公开支持范围是 beacon、probe request/response、action 与非 QoS 数据帧，**不包含 deauth**。本机 IDF 的 `libnet80211.a` 中存在 `ieee80211_raw_frame_sanity_check`，会拒绝帧控制字段为 `0xC0` 的 deauthorization 帧；社区分析也印证了这一点。

因此本仓库的策略是：

- 默认构建 **不初始化 Wi-Fi**；即使开启 `LAB_ENABLE=1`，默认也只启用被动管理帧监听。
- `ACTIVE_TX=1` 只打开本项目的发送门控；若未声明可信后端，`deauth` 会明确返回 `NZ_ERR_BACKEND`，不会伪装成功。
- 不修改、不随仓库分发 Espressif 的预编译 `libnet80211.a`。
- 若你的实验室确有经审计、允许原始 deauth 的 IDF 构建或外部传输后端，可在确认后以 `RAW_DEAUTH=1` 构建，并让该后端实现 `nz_radio_operations_t.transmit_deauth`。在原厂 IDF 上开启它仍会被驱动拒绝。
- 即使设置 `RAW_DEAUTH=1`，`status` 也只显示“原始deauth能力: 已声明（未验证）”；它是编译期声明，不是运行时或空中验证。
- 主机测试使用 `fake radio` 验证构帧、门控、预算与队列，不代表空中可达。

参考：

- [ESP-IDF 5.5.4 Wi-Fi API：`esp_wifi_80211_tx()`](https://docs.espressif.com/projects/esp-idf/en/v5.5.4/esp32s3/api-reference/network/esp_wifi.html)
- [ESP-IDF 驱动原始帧限制的社区分析](https://github.com/OpLumina/Bypassing-ESP-IDF-Driver-Restrictions-on-Transmitting-Raw-802.11-Frames)
- [ESP-IDF 原始帧发送问题与移植记录（社区）](https://github.com/mahdamin/esp-idf-injection-ng)

## 代码风格

仓库根目录的 `.clang-format` 固化了排版，`make format` 可批量应用：

- 4 空格缩进、100 列上限（不可拆分的字符串字面量除外）、K&R 大括号；签名过长时参数逐行展开，返回类型不单独占一行。
- 局部变量、参数、字段与类型名使用完整英文，例如 `receive_ring`、`receive_metadata`、`transmit_frame_bytes`、`profile_id`、`radio_context`、`length`、`result`。
- 自有标识符不使用 `rx_*`/`tx_*`、`ctx`、`ops`、`io`、`len`、`ret`、`tmp`、`cfg` 等缩写，统一写成 `receive_*`/`transmit_*`、`context`、`operations`、`transport`、`length`、`result`、`scratch_frame`、`configuration`。
- 协议与平台通用术语保留惯例缩写：MAC、BSSID、RSSI、UART、GPIO、FCS、Wi-Fi、802.11；ESP-IDF 字段名（如 `rx_ctrl`）保持上游原名。
- 一个变量一行声明；声明块、早期校验与后续状态变更之间留空行；复杂表达式先落到具名局部变量，例如 `fake_transmit_deauth` 先计算 `copied_length` 再复制。
- 本项目的 C/H 不写行内注释，设计与不变量写在 README 与提交说明中。

## 当前实现

### 目录

```text
include/
  nz_config.h              编译期开关、固定容量、串口引脚
  nz_types.h               错误码、MAC 类型与解析
  nz_receive_ring.h        固定槽位 SPSC 环形缓冲接口
  nz_channel_hopper.h      确定性信道调度接口
  nz_80211.h               802.11 管理帧解析与 deauth 构帧接口
  nz_radio.h               射频驱动边界与能力声明
  nz_lab.h                 允许清单、会话状态机与发送门控
  nz_lab_allowlist.h       静态授权数据接口
  nz_engine.h              单线程会话协调器接口
  nz_control.h             行式控制/遥测接口
  nz_telemetry.h           只写遥测接口
  nezha_cyber_wifisec.h    应用入口
src/
  nezha_cyber_wifisec.c    应用组合根、ESP 主循环、主机自测入口
  nz_*.c                   上述模块的纯 C11 实现
  nz_lab_allowlist.c       **唯一的授权数据边界**（默认空表）
platform/
  esp32s3.h                ESP32-S3 平台适配声明
  esp32s3_radio.c          ESP-IDF Wi-Fi / promiscuous / channel / TX 适配
  esp32s3_console.c        UART1 控制端口
tests/
  nz_selftest.c            主机自测入口
  test_*.c                 802.11、环/跳频、门控、引擎、控制协议测试
  fake_radio.c             可注入帧、可注入失败的假射频驱动
scripts/
  make_progress.sh         彩色中文进度输出、命令日志与失败尾部
  detect_port.py           烧录/监视串口的自动探测与候选排序
```

### 边界与数据流

```text
                         UART1 控制字节
                               |
                               v
  ┌────────────────────── nz_control ──────────────────────┐
  │ 行缓冲 / 分词 / 用法检查 / 固定栈缓冲格式化 / 命令分发  │
  └──────────────────────────┬─────────────────────────────┘
                             | nz_engine_* 命令
                             v
  ┌────────────────────── nz_engine ───────────────────────┐
  │ 唯一会话协调者；单线程；状态迁移、TTL、预算、RX 消费   │
  └──────┬─────────────┬──────────────┬────────────┬───────┘
         │             │              │            │
         v             v              v            v
     nz_lab       nz_channel     nz_80211      nz_telemetry
   允许清单/     定时跳频        解析/构帧      只写 key=value
   状态/门控     (只含允许信道)  (纯函数)
         │
         v
     nz_radio_operations_t ──► platform/esp32s3_radio ──► ESP-IDF
         ▲                    │
         │                    │ promiscuous RX 回调（Wi-Fi task）
         │                    v
         │             nz_receive_ring（32 槽 SPSC）
         │                    │
         └──── nz_engine_tick 消费（主循环） ◄── nz_control 输入轮询
```

关键原则：

- **驱动是机制，不是授权。** `platform/esp32s3_radio.c` 只做 Wi-Fi 初始化、信道设置、管理帧混杂接收与原始 TX；授权状态、允许清单、预算在 `nz_lab` 和 `nz_engine`。
- **RX 回调极简。** 回调只去除 FCS、填充元数据并 `nz_receive_ring_push()`；不分配内存、不打印日志、不阻塞。回调来自 Wi-Fi task，消费者只有主循环。
- **控制面与射频面隔离。** `nz_control` 不包含 ESP-IDF / Wi-Fi 头文件，只调用 `nz_engine`；UART 传输在 `platform/esp32s3_console.c`。遥测只写，不反向访问引擎。
- **唯一授权数据源。** 允许清单是 `src/nz_lab_allowlist.c` 的静态数组；没有运行期追加、修改或导入命令。

### 安全门控（从外到内）

1. **编译期总开关**：`NEZHA_ENABLE_LAB=1` 才允许初始化 Wi-Fi；关闭时只给只读控制状态，所有射频命令返回不支持。
2. **编译期发送开关**：`NEZHA_ENABLE_ACTIVE_TX=1` 才可能发 deauth；关闭时引擎和门控都拒绝。
3. **后端能力**：`nz_radio_operations_t.capabilities` 必须声明 `NZ_RADIO_CAP_RAW_DEAUTH_DECLARED`，且 ESP 适配器还要有 `NEZHA_ESP32S3_RAW_DEAUTH_BACKEND=1`；否则返回后端不可用。这个能力位只是**声明**，`status` 显示“已声明（未验证）”，不代表驱动实际会接受。
4. **静态允许清单**：启动时校验；ID / 信道 / BSSID / 终端集合任一非法、重复或不一致，整份清单被拒绝并保持锁定。默认空表。
5. **运行期状态**：只能从 `LOCKED` 进入 `SURVEY`（仅被动巡检）或 `ARMED`（定点武装）；活动状态不能直接切换。两种状态都有 120 秒 TTL。
6. **精确确认武装**：`arm <档案id> <确认BSSID>` 必须同时精确匹配档案 ID 和 BSSID，才进入 `ARMED`。
7. **终端子集**：deauth 目标 DA 必须是当前武装档案 `stations` 中的单播 MAC；禁止广播、组播、全零地址以及与 BSSID 相同的地址。构造器与门控均检查。
8. **发前逐帧复验**：`nz_lab_authorize_deauth()` 重新解析待发帧，要求恰好 26 字节、`FC=0xC0 0x00`、version 0、deauth、fragment 0、reason 7、`source_address` 与 `bssid` 均等于武装 BSSID，`destination_address` 属于允许终端集合。
9. **信道约束**：巡检只跳到允许清单中的信道；武装固定档案信道。发送前引擎检查 `receive_active` 与跟踪信道，ESP 驱动再用 `esp_wifi_get_channel()` 核对实际主信道。
10. **发送预算**：每条 `deauth` 命令只提交 1 帧；距离上一次授权发送至少 250 ms；每次武装最多 16 次尝试。授权即消耗预算，驱动失败也计入。
11. **失效清理**：`disarm` / TTL 到期 / 跳频或启动失败会把状态切回 `LOCKED`，关闭混杂接收；失败关闭会由主循环重试。会话 epoch 会让旧会话残留在环中的帧被丢弃。
12. **链路默认**：不调用 `esp_wifi_scan_start`，不连 AP，不启动 SoftAP，不加载凭据；启动不打开混杂模式。

预算与 TTL 是**每次武装**的限制；`disarm` 后再次 `arm` 会重置。重新武装同样需要精确确认 BSSID，不是隐式续期。

### 信道与时间

- 2.4 GHz 信道默认按 ESP-IDF 世界安全模式 `"01"` 只允许 `1..11`。若你的授权辖区和管制域允许，必须在 `include/nz_config.h` 同时设置 `NZ_WIFI_COUNTRY_CODE` 与 `NZ_LAB_CHANNEL_MAX` 后才可登记更高信道。
- 跳频器校验、排序、去重允许信道；每次 `poll` 只前进一格，长时间停顿后不补跳。初始设置和每次成功切换都经 `nz_radio_operations_t.set_channel`。
- 时间使用 32 位单调毫秒（ESP 上为 `esp_timer_get_time()/1000`），比较对 32 位回绕安全。

## 固定内存与确定性

应用模块不使用 `malloc/free/calloc/realloc`；所有容量、列表、命令缓冲、遥测缓冲、环和引擎状态都是静态或栈上的固定大小对象。

ESP32-S3 实验室构建中实测的静态占用：

| 对象 | 大小 | 说明 |
|---|---:|---|
| `nz_receive_ring_t` | 33,300 B | 32 槽 × 1,040 B（1,024 B 帧 + 元数据）+ 原子索引/计数 |
| `nz_engine_t`（含环） | 33,444 B | 引擎、会话状态、计数、调度器、遥测句柄 |
| `nz_control_t` | 184 B | 160 B 命令缓冲 + 状态 |
| `nz_radio_t` / `nz_telemetry_t` / `nz_control_transport_t` | 8 B 各 | 指针/回调句柄 |
| `g_nz_lab_allowlist` + count | 196 B + 4 B | 最多 4 个档案，每档最多 4 个终端 |
| 主任务栈（`sdkconfig.defaults`） | 6,144 B | 主循环与控制格式化使用 |

应用层约 33,853 B（约 33.1 KiB）固定数据；ESP-IDF 的 Wi-Fi、UART、NVS 等自身初始化仍会调用内部堆分配，这部分不由本项目控制，也不包含在上表中。

`sdkconfig.defaults` 的栈配置在首次生成 `sdkconfig` 时生效；复用已有 `sdkconfig` / 构建目录时请重新生成配置或确认 `CONFIG_ESP_MAIN_TASK_STACK_SIZE` 已是 6144。

其他容量上限：`NZ_LAB_MAX_PROFILES=4`、`NZ_LAB_MAX_STATIONS=4`、`NZ_LAB_MAX_CHANNELS=8`、`NZ_LAB_PROFILE_ID_MAX_LENGTH=16`、命令 160 字节、遥测行 256 字节。

固定性行为：

- RX 环满时**丢弃新帧**并累加 `dropped_frame_count`，绝不覆盖未消费槽位，也绝不扩容。
- 超过 1,024 B 的管理帧保存前 1,024 B 并置 `truncated=1`；`wire_length` 保留原始长度。
- 超长命令整行丢弃；不截断后执行。遥测行长超限时整行不输出，不分配内存。
- 信道/时间/预算都有编译期常量；测试覆盖满环、回绕、超时、预算耗尽、失败清理。

并发模型：Wi-Fi 回调是唯一 RX 生产者，主循环是唯一消费者和唯一引擎/控制状态修改者。SPSC 环用 C11 `_Atomic` 与 acquire/release；回调不接触引擎状态，只写环。`session_epoch` 隔离跨会话残留帧。

## 控制接口与终端

默认控制端口是 **UART1（GPIO17 TX → USB-TTL RX，GPIO18 RX ← USB-TTL TX，共地，115200 8N1）**，与 UART0 日志隔离。若板级接线不同，修改 `include/nz_config.h` 中的 `NZ_CONSOLE_*`。

`make monitor` 在省略 `PORT` 时自动探测串口，默认监视的是日志口（UART0 / USB），**不会**接收 UART1 控制命令；也可用 `PORT=/dev/cu.xxx` 覆盖探测结果。串口输出会同步写入 `build/logs/monitor-<时间戳>.log`，`build/logs/monitor-latest.log` 指向最近一次会话；按 `Ctrl+]` 退出后终端会显示本次日志路径。控制口请直接用串口终端（或 `python -m serial.tools.miniterm /dev/cu.xxx 115200`）。

行式协议：`\r` 或 `\n` 结束；支持退格、Tab 作为空格、CRLF；每行最多 160 个可打印 ASCII 字节。`scan`、`arm`、`deauth`、`disarm`、`watch` 的执行结果以 `OK ` 或 `ERR ` 开头；`help`、`status`、`profiles`、`stats` 和启动欢迎语直接输出只读文本，不带前缀。未知命令不会改变状态。

| 命令 | 作用 |
|---|---|
| `help` | 命令与安全提示 |
| `status` | 构建能力、状态、当前档案/信道、TTL、预算、计数、最近错误 |
| `profiles` | 只读列出编译期允许清单 |
| `scan [dwell_ms]` | 进入 `SURVEY`；只在允许清单信道间被动监听，不发帧；dwell 100..5000，默认 500 |
| `arm <档案id> <确认BSSID>` | 精确确认后进入 `ARMED`，固定到档案信道，120 秒后自动锁定 |
| `deauth <档案id> <终端MAC>` | 在已武装状态下提交 1 帧单播 deauth；受允许清单、预算、限速与后端约束 |
| `disarm` / `stop` | 停止会话、清空预算、关闭混杂接收 |
| `watch on\|off` | 开关允许帧的 RX 遥测（默认 on） |
| `stats` | 累计 RX/TX、每档案 RX、环占用与会话剩余 |

操作顺序示例（BSSID / MAC 仅为格式占位，必须替换为经书面授权且已写入允许清单的目标）：

```text
profiles
scan 500
disarm
arm lab-01 02:00:00:00:00:01
deauth lab-01 02:00:00:00:00:11
disarm
```

`scan` / `arm` / `deauth` 的常见拒绝含义：

- `允许清单为空，拒绝巡检`：没有登记任何档案。
- `确认 BSSID 与档案不匹配`：武装确认失败。
- `已有会话`：先执行 `disarm` / `stop`。
- `目标终端或档案不在当前武装允许范围内`：不在该档案的 `stations` 或档案 ID 不匹配。
- `发送间隔不足` / `本会话发送预算已用尽`：250 ms 间隔 / 每次武装 16 次上限。
- `原始 deauth 后端不可用或驱动拒绝`：当前构建未声明原始 deauth 后端，或驱动不放行。

### 遥测格式

允许清单匹配的 RX 帧会产生一行 `RX`（`watch on` 时）：

```text
RX ts_us=123456 ch=6 rssi=-42 len=26 cap=26 trunc=0 profile=lab-01 mgmt=deauth sa=02:00:00:00:00:01 da=02:00:00:00:00:11 bssid=02:00:00:00:00:01 seq=7 reason=7
```

状态事件：

```text
EVENT event=channel channel=6
EVENT event=session-end reason=disarmed
EVENT event=session-end reason=timeout
EVENT event=session-end reason=hop-error
EVENT event=session-end reason=start-error
```

`RX` 只按 Address 3（BSSID）匹配当前授权档案，并额外要求帧元数据中的接收信道同时等于当前工作信道和该档案配置的信道；否则计入 `filtered`、不输出。跳频切换后残留的旧信道帧、在错误信道收到的其他档案帧都不会污染 `matched_frame_count_by_profile` 或遥测归属。非允许 BSSID 的管理帧会进入环、被主循环丢弃并计入 `filtered`。驱动在允许信道上仍会短暂接收同信道其他管理帧，这是混杂接收的固有属性；不允许的帧不会进入遥测或持久化。

每 tick 最多输出 `NZ_TELEMETRY_MAX_PER_TICK`（默认 4）条 `RX` 遥测，避免 UART 同步输出被管理帧洪水长时间拖住；超过限额的匹配帧仍计数在 `matched` 中，但不输出，并累计到 `telemetry_skipped`。`RX` 遥测仍与主循环同线程，UART 写满时仍会有有界阻塞，控制命令可能短暂延迟。

`TX queued` 只表示驱动接受了提交，**不等于确认空中送达**；没有 ACK/投递确认逻辑。

## 允许清单

唯一可编辑处是 [`src/nz_lab_allowlist.c`](src/nz_lab_allowlist.c)。默认空表，必须写入经书面授权的 **实验室** BSSID、信道与终端；`profiles` 只读。

格式示例（地址必须替换；不要把示例地址当作真实目标）：

```c
const nz_lab_profile_t g_nz_lab_allowlist[NZ_LAB_MAX_PROFILES] = {
    {
        .profile_id = "lab-01",
        .bssid = NZ_MAC_ADDRESS_INITIALIZER(0x02, 0x00, 0x00, 0x00, 0x00, 0x01),
        .channel = 6,
        .station_count = 1,
        .stations = {NZ_MAC_ADDRESS_INITIALIZER(0x02, 0x00, 0x00, 0x00, 0x00, 0x11)},
    },
};
const size_t g_nz_lab_allowlist_count = 1;
```

校验规则：

- `profile_id`：1..16 字符，仅 `a-z`、`0-9`、`_`、`-`；全局唯一。
- `bssid`：非全零的单播 MAC；全局唯一；不能与同档案终端相同。
- `channel`：落在 `NZ_LAB_CHANNEL_MIN..NZ_LAB_CHANNEL_MAX`（默认 1..11）。
- `station_count`：1..4；每个 terminal 为非全零单播 MAC，档案内唯一且不等于 BSSID。
- 超过 4 个档案、重复项或任意非法字段会使整份清单启动失败并保持锁定。

`g_nz_lab_allowlist_count` 必须与实际填写的条目数一致。填了条目却忘记改 count 时清单按 count 解释；这是有意 fail-closed。

## 构建与验证

直接运行 `make`（不带目标）会调用 `make help` 显示完整目标菜单；实际构建请使用 `make build` 或 `make all`。

### 依赖

- ESP32-S3 工具链与 ESP-IDF 5.5.4（`make` 默认使用本机 PlatformIO 的 IDF 路径，可通过 `IDF_PATH` 等变量覆盖）
- CMake ≥ 3.16、Ninja、宿主机 C11 编译器（主机自测）
- Bash（makefile 使用 `/bin/bash` 运行配方，以支持 `pipefail` 监视日志管道）

### 进度输出与日志

所有 phony 目标（含 `make help`、`make format`、`make clean`）都使用中文彩色进度行：

```text
[  0% / 100%] [开始运行宿主机纯 C11 自测]
[ 20% / 100%] [正在生成宿主机构建文件]
[ 50% / 100%] [正在编译宿主机测试程序]
[ 80% / 100%] [正在执行宿主机 C11 自测]
[100% / 100%] [宿主机自测全部通过]
```

- 进度颜色默认开启（青色起始、黄色执行中、绿色完成、红色失败）；`MAKE_COLOR=auto` 改为按终端自动检测，`MAKE_COLOR=never` 关闭。
- 命令的原始输出写入 `build/logs/`；失败时自动显示红色失败进度与日志末尾。
- `make test` 与 `make hooks` 通过 `--show` 展示中文自测摘要或钩子安装信息；其余目标只显示进度，详情查日志。
- `make format` 会按 `.clang-format` 重新格式化 `include/`、`src/`、`platform/`、`tests/` 下全部 C/H 源文件并输出进度。
- `make monitor` 的串口输出写入 `build/logs/monitor-<时间戳>.log`；`build/logs/monitor-latest.log` 指向最近一次会话。

### 串口自动探测

`make flash`、`make upload`、`make monitor` 与 `make flash-monitor` 在未指定 `PORT` 时，会通过 ESP-IDF 的 Python 环境自动探测串口（[`scripts/detect_port.py`](scripts/detect_port.py)）：

- 优先选择 Espressif VID `0x303A`、常见 USB 转串口桥（CP210x / CH34x / FTDI / PL2303）以及 `usbmodem`、`usbserial` 等设备名。
- 忽略 macOS 的蓝牙、调试控制台与 Wireless 等非开发板串口。
- 只有一个最高优先级候选时自动使用；出现多个候选时会停止并列出它们，避免烧错设备，此时请用 `PORT=/dev/cu.xxx` 明确指定。
- `PORT=auto` 等同于省略 `PORT`；显式传入 `PORT=/dev/cu.xxx` 时跳过探测。
- 探测只发生在烧录/监视目标中，不会拖慢 `make`、`make help`、`make format` 等目标。

### 主机自测（无需硬件）

```bash
make test
```

等价于：

```bash
cmake --preset debug
cmake --build --preset debug
./build/debug/bin/nezha_cyber_wifisec
ctest --test-dir build/debug --output-on-failure
```

主机目标以“实验室编译开关开启”构建，用来覆盖授权成功的路径；这不会改变 ESP 固件默认关闭的安全开关。当前 925 项检查全部通过，覆盖：

- 802.11 管理帧解析、尺寸/类型/version 拒绝、26 字节 golden deauth 构帧；
- 32 槽 SPSC 环顺序、满队列丢新、截断、索引回绕；允许信道排序去重与回绕安全时序；
- 允许清单校验、状态机、TTL、精确 BSSID 确认、逐帧复验、限速、预算；
- 引擎启动/停止/失败恢复、陈旧 epoch、跳频、watch、后端不可用；
- 控制行协议、超长行、退格、未知命令、武装/deauth/disarm 流程与错误提示。

### ESP32-S3 构建

```bash
make build
```

默认 `LAB_ENABLE=0 ACTIVE_TX=0 RAW_DEAUTH=0`：不初始化 Wi-Fi。产物在 `build/esp32s3/NezhaCyberWifiSec.bin`。

被动监听实验室构建：

```bash
make build LAB_ENABLE=1 IDF_BUILD_DIR=build/esp32s3-lab
```

开启发送门控但仍使用原厂 IDF（deauth 会被明确拒绝）：

```bash
make build LAB_ENABLE=1 ACTIVE_TX=1 IDF_BUILD_DIR=build/esp32s3-tx
```

仅当已有经审计的原始 deauth 后端时：

```bash
make build LAB_ENABLE=1 ACTIVE_TX=1 RAW_DEAUTH=1 IDF_BUILD_DIR=build/esp32s3-backend
```

烧录/日志示例（未指定 `PORT` 时自动探测串口；控制口 UART1 接独立 USB-TTL）：

```bash
make flash LAB_ENABLE=1 IDF_BUILD_DIR=build/esp32s3-lab
make flash-monitor PORT=/dev/cu.usbserial-XXXX LAB_ENABLE=1 IDF_BUILD_DIR=build/esp32s3-lab
```

验证记录：

- ESP-IDF 5.5.4 / ESP32-S3：默认安全构建、被动实验室构建（`LAB_ENABLE=1`）和主动构建（`LAB_ENABLE=1 ACTIVE_TX=1`，原厂后端）均通过；项目源码无 warning。
- `RAW_DEAUTH=1` 的声明分支用同一 IDF 编译命令做了 `-fsyntax-only` 检查；由于没有真实 deauth 后端，未为它生成完整固件或做空中验证。
- 主机 C11：`-Wall -Wextra -Wpedantic -Werror -Wshadow`，925 checks / 0 failures。
- 串口自动探测：Espressif VID、常见 USB 转串口、仅设备名匹配、多候选歧义与无候选的模拟用例通过；当前环境无开发板，未做自动探测后的实机烧录。
- 监视日志：用伪串口端到端验证 `make monitor` 同时显示串口数据并写入 `build/logs/monitor-*.log`，`monitor-latest.log` 指向最新文件；`Ctrl+]` 正常退出（退出码 0）。真实开发板未验证。
- 本环境没有连接 ESP32-S3 实体板，未做空中发射与实机串口联调；以上是编译与假射频测试结果。

## 已知限制

- 原厂 ESP-IDF 5.5.4 不允许通过 `esp_wifi_80211_tx()` 发送 deauth（见上文）；没有包含绕过补丁。
- 只有管理帧进入 RX 环；不抓取数据帧/控制帧，不导出 pcap，不做 WPA 握手、PMF 绕过或凭据采集。
- 仅 2.4 GHz、仅 20 MHz 主信道语义；不覆盖 5 GHz / 6 GHz。
- `deauth` 目标是精确单播终端；不支持广播 deauth。
- 发送预算/限速是防误操作与限爆的**非密码学**约束；重新武装可重置会话预算。授权边界最终依赖书面授权、隔离实验室和串口物理访问控制。
- 控制串口没有认证/加密；拥有 UART1 物理访问权的人可以发送命令，因此设备必须放在受控环境。
- 应用层静态内存固定；ESP-IDF 自身堆使用不由本项目保证。
- `RAW_DEAUTH=1` 只是声明能力；如果后端实际仍是原厂 IDF，`esp_wifi_80211_tx()` 会失败并映射为 `NZ_ERR_BACKEND`。
- RX 会话隔离依赖 `esp_wifi_set_promiscuous(false)` 返回后不再调度迟到的旧回调；`session_epoch` 会丢弃旧 epoch 帧，但若 IDF 允许跨越 stop/start 的迟到回调读取新 epoch，存在一个理论上的旧帧归属窗口（未实机验证）。
- 当前实现未在实体 ESP32-S3 上实测；上板前请先确认 UART1 引脚、天线、供电与当地无线电法规。
