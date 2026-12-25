#!/usr/bin/env bash
set -euo pipefail

sdk="${ANDROID_HOME:-${ANDROID_SDK_ROOT:-}}"
if [ -z "${sdk}" ] || [ ! -d "${sdk}" ]; then
    for candidate in /usr/local/lib/android/sdk /opt/android-sdk-linux /opt/android-sdk; do
        if [ -d "${candidate}" ]; then
            sdk="${candidate}"
            break
        fi
    done
fi
if [ -z "${sdk}" ] || [ ! -d "${sdk}" ]; then
    printf '未找到 Android SDK；请设置 ANDROID_HOME\n' >&2
    exit 1
fi

sdkmanager="${sdk}/cmdline-tools/latest/bin/sdkmanager"
if [ ! -x "${sdkmanager}" ]; then
    sdkmanager="$(command -v sdkmanager || true)"
fi
if [ -z "${sdkmanager}" ]; then
    printf '未找到 sdkmanager：%s\n' "${sdk}" >&2
    exit 1
fi

yes | "${sdkmanager}" --sdk_root="${sdk}" --licenses >/dev/null 2>&1 || true
"${sdkmanager}" --sdk_root="${sdk}" \
    "platform-tools" "platforms;android-34" "build-tools;34.0.0" >/dev/null

if [ -n "${GITHUB_ENV:-}" ]; then
    printf 'ANDROID_HOME=%s\nANDROID_SDK_ROOT=%s\n' "${sdk}" "${sdk}" >> "${GITHUB_ENV}"
fi

ls -ld "${sdk}/platforms/android-34" "${sdk}/build-tools/34.0.0"
