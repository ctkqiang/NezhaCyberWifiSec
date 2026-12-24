#!/usr/bin/env bash
set -uo pipefail

color_enabled=1
case "${MAKE_COLOR:-always}" in
    never|0|no|off|false)
        color_enabled=0
        ;;
    auto)
        if [[ ! -t 1 ]]; then
            color_enabled=0
        fi
        ;;
esac

if [[ "$color_enabled" -eq 1 ]]; then
    color_wait=$'\033[1;36m'
    color_work=$'\033[1;33m'
    color_done=$'\033[1;32m'
    color_fail=$'\033[1;31m'
    color_reset=$'\033[0m'
else
    color_wait=''
    color_work=''
    color_done=''
    color_fail=''
    color_reset=''
fi

usage() {
    printf '用法：%s step <百分比> <状态>｜run [--show] <百分比> <状态> <日志路径> -- <命令...>｜fail <百分比> <状态>\n' "${0##*/}" >&2
    exit 2
}

validate_percent() {
    if ! [[ "$1" =~ ^(100|[1-9]?[0-9])$ ]]; then
        printf '进度百分比必须是 0 到 100 的整数：%s\n' "$1" >&2
        exit 2
    fi
}

percent_color() {
    local percent="$1"

    if (( percent == 100 )); then
        printf '%s' "$color_done"
    elif (( percent >= 50 )); then
        printf '%s' "$color_work"
    else
        printf '%s' "$color_wait"
    fi
}

print_progress() {
    local percent="$1"
    local message="$2"
    local color

    color="$(percent_color "$percent")"
    printf '%s[%3d%% / 100%%] [%s]%s\n' "$color" "$percent" "$message" "$color_reset"
}

print_failure() {
    printf '%s[%3d%% / 100%%] [失败：%s]%s\n' "$color_fail" "$1" "$2" "$color_reset" >&2
}

case "${1:-}" in
    step)
        [[ $# -eq 3 ]] || usage
        validate_percent "$2"
        print_progress "$2" "$3"
        ;;
    fail)
        [[ $# -eq 3 ]] || usage
        validate_percent "$2"
        print_failure "$2" "$3"
        exit 1
        ;;
    run)
        shift
        show_log=0
        if [[ "${1:-}" == "--show" ]]; then
            show_log=1
            shift
        fi
        [[ $# -ge 5 ]] || usage
        percent="$1"
        message="$2"
        log_path="$3"
        shift 3
        [[ "$1" == "--" ]] || usage
        shift
        validate_percent "$percent"

        print_progress "$percent" "$message"
        mkdir -p "$(dirname "$log_path")"
        "$@" >"$log_path" 2>&1
        status=$?
        if [[ $status -eq 0 ]]; then
            if [[ $show_log -eq 1 ]]; then
                cat "$log_path"
            fi
            exit 0
        fi

        print_failure "$percent" "$message"
        printf '  详细日志：%s\n' "$log_path" >&2
        if [[ -s "$log_path" ]]; then
            printf '  原始错误输出末尾（供排错）：\n' >&2
            tail -n 30 "$log_path" >&2
        fi
        exit "$status"
        ;;
    *)
        usage
        ;;
esac
