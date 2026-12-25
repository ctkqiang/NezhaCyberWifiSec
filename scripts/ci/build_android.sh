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

if [ -z "${ANDROID_HOME:-}" ]; then
    for candidate in /opt/android-sdk-linux /opt/android-sdk /usr/local/lib/android/sdk; do
        if [ -d "${candidate}" ]; then
            export ANDROID_HOME="${candidate}"
            break
        fi
    done
fi
if [ -n "${ANDROID_HOME:-}" ]; then
    export ANDROID_SDK_ROOT="${ANDROID_SDK_ROOT:-${ANDROID_HOME}}"
fi

export APP_VERSION="${tag}"
mkdir -p dist

echo "==> 构建 Android release APK（${tag}）"
(
    cd "${repo_root}/app"
    ./gradlew :app:assembleRelease --no-daemon --console=plain
)

apk="${repo_root}/app/app/build/outputs/apk/release/app-release.apk"
if [ ! -s "${apk}" ]; then
    apk="${repo_root}/app/app/build/outputs/apk/release/app-release-unsigned.apk"
fi
if [ ! -s "${apk}" ]; then
    printf '未找到 release APK\n' >&2
    exit 1
fi

target="dist/NezhaCyberWifiSec-${tag}-android.apk"
cp "${apk}" "${target}"
ls -lh "${target}"
