#!/usr/bin/env python3

import subprocess
import sys


def main() -> int:
    adb = sys.argv[1] if len(sys.argv) > 1 else "adb"
    try:
        result = subprocess.run(
            [adb, "devices"],
            capture_output=True,
            text=True,
            timeout=15,
        )
    except FileNotFoundError:
        print(f"找不到 adb：{adb}", file=sys.stderr)
        return 1
    except subprocess.TimeoutExpired:
        print("adb devices 超时，请检查 adb 服务与 USB 连接。", file=sys.stderr)
        return 1
    except OSError as error:
        print(f"无法执行 adb：{error}", file=sys.stderr)
        return 1

    if result.returncode != 0:
        detail = (result.stderr or result.stdout).strip()
        print(f"adb devices 执行失败：{detail}", file=sys.stderr)
        return 1

    online_serials = []
    blocked_serials = []
    for line in result.stdout.splitlines():
        columns = line.split()
        if len(columns) < 2:
            continue
        serial = columns[0]
        state = columns[1]
        if state == "device":
            online_serials.append(serial)
        elif state in {"unauthorized", "offline", "authorizing", "recovery", "sideload"}:
            blocked_serials.append(f"{serial}（{state}）")

    if len(online_serials) == 1:
        print(online_serials[0])
        return 0
    if len(online_serials) > 1:
        print("检测到多个在线的 Android 设备：", file=sys.stderr)
        for serial in online_serials:
            print(f"  {serial}", file=sys.stderr)
        print("请在 make 命令中通过 ANDROID_SERIAL=<序列号> 指定设备。", file=sys.stderr)
        return 1
    if blocked_serials:
        print("检测到 Android 设备但当前不可用：", file=sys.stderr)
        for item in blocked_serials:
            print(f"  {item}", file=sys.stderr)
        print("请在设备上确认 USB 调试授权，再重新运行命令。", file=sys.stderr)
        return 1

    print("未发现 Android 设备。请连接设备并开启 USB 调试。", file=sys.stderr)
    return 1


if __name__ == "__main__":
    raise SystemExit(main())
