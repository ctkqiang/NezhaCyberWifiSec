#!/usr/bin/env python3
import sys


ESPRESSIF_VID = 0x303A
BRIDGE_VIDS = {0x10C4, 0x1A86, 0x0403, 0x067B}
NAME_HINTS = (
    "usbmodem",
    "usbserial",
    "wchusbserial",
    "slab_usbtouart",
    "cp210",
    "ch340",
    "ch343",
    "ftdi",
    "ttyusb",
    "ttyacm",
)
VIRTUAL_HINTS = ("bluetooth", "debug-console", "wlan-debug", "wireless")


def load_ports():
    try:
        from serial.tools import list_ports
    except ImportError:
        print(
            "当前 Python 环境缺少 pyserial，无法自动检测串口；请使用 PORT=/dev/cu.xxx 手动指定。",
            file=sys.stderr,
        )
        raise SystemExit(2)
    return list_ports.comports()


def port_score(port):
    text = f"{getattr(port, 'name', '') or ''} {getattr(port, 'device', '')}".lower()
    if any(hint in text for hint in VIRTUAL_HINTS):
        return 0

    vid = getattr(port, "vid", None)
    if vid == ESPRESSIF_VID:
        return 3
    if vid in BRIDGE_VIDS:
        return 2
    if any(hint in text for hint in NAME_HINTS):
        return 2
    if vid is not None:
        return 1
    return 0


def describe_port(port):
    description = port.device
    detail = getattr(port, "hwid", None)
    if detail and detail != "n/a":
        description += f"（{detail}）"
    return description


def list_ports_text(ports):
    if not ports:
        print("未发现任何串口。")
        return
    print("全部串口：")
    for port in sorted(ports, key=lambda item: item.device):
        print(f"  {describe_port(port)}")


def main(argv):
    if argv[1:] == ["--list"]:
        list_ports_text(load_ports())
        return 0
    if len(argv) > 1:
        print("用法：detect_port.py [--list]", file=sys.stderr)
        return 2

    ports = load_ports()
    scored_ports = [(port_score(port), port) for port in ports]
    candidates = [(score, port) for score, port in scored_ports if score > 0]
    if not candidates:
        print(
            "未检测到 ESP32 候选串口；请确认开发板已连接并供电，或使用 PORT=/dev/cu.xxx 手动指定。",
            file=sys.stderr,
        )
        if ports:
            print("当前可见串口：" + "、".join(sorted(port.device for port in ports)), file=sys.stderr)
        return 1

    highest_score = max(score for score, _ in candidates)
    best_ports = [port for score, port in candidates if score == highest_score]
    if len(best_ports) != 1:
        print("检测到多个候选串口，无法确定目标，已停止以免烧错设备：", file=sys.stderr)
        for port in sorted(best_ports, key=lambda item: item.device):
            print(f"  {describe_port(port)}", file=sys.stderr)
        print("请使用 PORT=/dev/cu.xxx 或 PORT=/dev/ttyUSBx 明确指定串口。", file=sys.stderr)
        return 1

    print(best_ports[0].device)
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv))
