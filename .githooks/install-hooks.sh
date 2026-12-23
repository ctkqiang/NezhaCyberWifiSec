#!/usr/bin/env bash
# ==============================================================================
# NezhaCyberWifiSec Git 钩子一键安装脚本
# 作用：为 .githooks/ 全部钩子赋予可执行权限并配置 core.hooksPath=.githooks
# ==============================================================================

set -euo pipefail

REPO_ROOT="$(git rev-parse --show-toplevel)"
HOOKS_DIR="${REPO_ROOT}/.githooks"

if [ ! -d "$HOOKS_DIR" ]; then
    echo "【错误】未找到钩子目录：${HOOKS_DIR}" >&2
    exit 1
fi

chmod +x \
    "${HOOKS_DIR}/commit-msg" \
    "${HOOKS_DIR}/pre-commit" \
    "${HOOKS_DIR}/prepare-commit-msg" \
    "${HOOKS_DIR}/pre-push" \
    "${HOOKS_DIR}/install-hooks.sh"

git config core.hooksPath .githooks

echo "================ Git 钩子安装与激活完成 ================"
echo "仓库路径：${REPO_ROOT}"
echo "钩子目录：$(git config --get core.hooksPath)"
echo "已激活钩子："
echo "  - pre-commit         （10 项质量/安全/纯 C 纪律/编译回归门禁）"
echo "  - prepare-commit-msg （自动填充简体中文提交规范模板）"
echo "  - commit-msg         （强制简体中文提交信息与格式校验）"
echo "  - pre-push           （推送前分支保护、提交复核与回归验证）"
echo "========================================================"
