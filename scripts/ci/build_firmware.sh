#!/usr/bin/env bash
set -euo pipefail

if [ "$#" -lt 1 ]; then
    printf '用法：%s <tag，如 v1.0.0>\n' "${0##*/}" >&2
    exit 2
fi

tag="$1"
if ! printf '%s' "$tag" | grep -Eq '^v[0-9]+\.[0-9]+\.[0-9]+$'; then
    printf '发布 tag 必须形如 vMAJOR.MINOR.PATCH，当前：%s\n' "$tag" >&2
    exit 2
fi

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
cd "${repo_root}"

if [ -z "${IDF_PATH:-}" ] && [ -d /opt/esp/idf ]; then
    export IDF_PATH=/opt/esp/idf
fi

if ! command -v idf.py >/dev/null 2>&1; then
    idf_path="${IDF_PATH:-/opt/esp/idf}"
    if [ ! -f "${idf_path}/export.sh" ]; then
        printf '找不到 ESP-IDF：请设置 IDF_PATH 或使用 espressif/idf:v5.5.4 镜像\n' >&2
        exit 1
    fi
    export IDF_PATH="${idf_path}"
    set +u
    # shellcheck disable=SC1090
    . "${IDF_PATH}/export.sh" >/dev/null
    set -u
fi

if [ -z "${IDF_PATH:-}" ]; then
    printf 'IDF_PATH 未设置，无法应用 raw-frame 后端补丁\n' >&2
    exit 1
fi

export APP_VERSION="${tag}"
export IDF_TARGET="esp32s3"
mkdir -p dist

echo "==> [1/3] 应用 RAW_DEAUTH 后端符号补丁"
toolchain="$(dirname "$(command -v xtensa-esp32s3-elf-objcopy)")"
IDF_TOOLCHAIN="${toolchain}" "${repo_root}/scripts/patch_raw_backend.sh" "${IDF_PATH}" esp32s3

echo "==> [2/3] 构建 ESP32-S3 C 固件（${tag}）"
idf.py -B build/esp32s3 \
    -DIDF_TARGET=esp32s3 \
    -DNEZHA_ENABLE_LAB=ON \
    -DNEZHA_ENABLE_ACTIVE_TX=ON \
    -DNEZHA_ESP32S3_RAW_DEAUTH_BACKEND=ON \
    build

firmware="dist/NezhaCyberWifiSec-${tag}-firmware.bin"
full_flash="dist/NezhaCyberWifiSec-${tag}-full-flash.bin"
cp build/esp32s3/NezhaCyberWifiSec.bin "${firmware}"

echo "==> [3/3] 合并完整刷写镜像"
if ! python -m esptool --chip esp32s3 merge_bin \
        --flash_mode dio --flash_freq 80m --flash_size 8MB \
        -o "${repo_root}/${full_flash}" \
        0x0 build/esp32s3/bootloader/bootloader.bin \
        0x8000 build/esp32s3/partition_table/partition-table.bin \
        0x10000 build/esp32s3/NezhaCyberWifiSec.bin; then
    echo "esptool merge_bin 失败，回退到 idf.py merge-bin"
    idf.py -B build/esp32s3 merge-bin -o "${repo_root}/${full_flash}" -f raw
fi

[ -s "${firmware}" ] || { echo "未找到固件产物：${firmware}" >&2; exit 1; }
[ -s "${full_flash}" ] || { echo "未找到完整刷写镜像：${full_flash}" >&2; exit 1; }

ls -lh "${firmware}" "${full_flash}"
