#!/usr/bin/env bash
set -euo pipefail

usage() {
    printf '用法：%s [--revert] <IDF_PATH> <TARGET>\n' "${0##*/}" >&2
    printf '作用：为 RAW_DEAUTH 构建将 IDF libnet80211.a 的原始帧检查符号改弱，或从备份恢复。\n' >&2
    exit 2
}

action="apply"
if [[ "${1:-}" == "--revert" ]]; then
    action="revert"
    shift
fi
if [[ $# -ne 2 ]]; then
    usage
fi

idf_path="$1"
target="$2"
archive="${idf_path}/components/esp_wifi/lib/${target}/libnet80211.a"
backup="${archive}.orig"
toolchain="${IDF_TOOLCHAIN:-}"
symbol="ieee80211_raw_frame_sanity_check"

if [[ ! -f "$archive" ]]; then
    printf '找不到 Wi-Fi 后端库：%s\n' "$archive" >&2
    exit 1
fi

if [[ -n "$toolchain" ]]; then
    objcopy="${toolchain}/xtensa-${target}-elf-objcopy"
    nm="${toolchain}/xtensa-${target}-elf-nm"
else
    objcopy="xtensa-${target}-elf-objcopy"
    nm="xtensa-${target}-elf-nm"
fi
if ! command -v "$objcopy" >/dev/null 2>&1 || ! command -v "$nm" >/dev/null 2>&1; then
    printf '找不到 Xtensa 工具链（%s / %s），请设置 IDF_TOOLCHAIN。\n' "$objcopy" "$nm" >&2
    exit 1
fi

symbol_state() {
    "$nm" "$1" 2>/dev/null |
        awk -v symbol="$symbol" '$3 == symbol { print $2; exit }'
}

state="$(symbol_state "$archive")"
if [[ "$action" == "revert" ]]; then
    if [[ ! -f "$backup" ]]; then
        if [[ "$state" == "T" ]]; then
            printf '原始帧检查符号已是强符号，无需恢复。\n'
            exit 0
        fi
        printf '找不到备份文件：%s\n' "$backup" >&2
        exit 1
    fi
    temporary="${archive}.restore.$$"
    cp "$backup" "$temporary"
    mv "$temporary" "$archive"
    state="$(symbol_state "$archive")"
    if [[ "$state" != "T" ]]; then
        printf '恢复后仍未找到强符号 %s。\n' "$symbol" >&2
        exit 1
    fi
    printf '已恢复原始 Wi-Fi 后端库：%s\n' "$archive"
    exit 0
fi

if [[ "$state" == "W" ]]; then
    printf '原始帧检查符号已处于可覆盖状态。\n'
    exit 0
fi
if [[ "$state" != "T" ]]; then
    printf '在 %s 中找不到强符号 %s（当前状态：%s）。\n' "$archive" "$symbol" "${state:-未知}" >&2
    exit 1
fi

if [[ ! -f "$backup" ]]; then
    cp "$archive" "$backup"
fi

temporary="${archive}.patch.$$"
cp "$archive" "$temporary"
if ! "$objcopy" --weaken-symbol="$symbol" "$temporary"; then
    rm -f "$temporary"
    printf 'objcopy 改弱符号失败：%s\n' "$archive" >&2
    exit 1
fi
state="$(symbol_state "$temporary")"
if [[ "$state" != "W" ]]; then
    rm -f "$temporary"
    printf '改弱符号后的校验失败（当前状态：%s）。\n' "${state:-未知}" >&2
    exit 1
fi
mv "$temporary" "$archive"
printf '已启用原始帧发送符号覆盖（备份：%s）。\n' "$backup"
