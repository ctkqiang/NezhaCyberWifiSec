#!/usr/bin/env bash
set -euo pipefail

if [ "$#" -lt 2 ]; then
    printf '用法：%s <tag> <dist 目录>\n' "${0##*/}" >&2
    exit 2
fi

tag="$1"
dist_dir="${2%/}"
dist_dir="$(cd "${dist_dir}" && pwd)"
output="${dist_dir}/NezhaCyberWifiSec-${tag}-sha256sums.txt"
files=(
    "NezhaCyberWifiSec-${tag}-firmware.bin"
    "NezhaCyberWifiSec-${tag}-full-flash.bin"
    "NezhaCyberWifiSec-${tag}-android.apk"
)

if command -v sha256sum >/dev/null 2>&1; then
    hash_command=(sha256sum)
else
    hash_command=(shasum -a 256)
fi

: > "${output}"
for file in "${files[@]}"; do
    if [ ! -s "${dist_dir}/${file}" ]; then
        printf '缺少发布产物：%s\n' "${dist_dir}/${file}" >&2
        exit 1
    fi
    (
        cd "${dist_dir}"
        "${hash_command[@]}" "${file}"
    ) >> "${output}"
done

cat "${output}"
