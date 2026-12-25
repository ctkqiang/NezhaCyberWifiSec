# 哪吒无线安全固件（ESP32-S3 纯 C / ESP-IDF + 宿主机 CMake）构建脚本

.DEFAULT_GOAL := help
SHELL := /bin/bash

TARGET        ?= esp32s3
PORT          ?=
PORTAL_URL    ?= http://192.168.4.1
BAUD          ?= 115200
FLASH_BAUD    ?= 460800
CMAKE         ?= cmake
CLANG_FORMAT  ?= clang-format
PRESET        ?= debug
PREFIX        ?= /usr/local
IDF_BUILD_DIR ?= build/$(TARGET)
LAB_ENABLE    ?= 1
ACTIVE_TX     ?= 1
RAW_DEAUTH    ?= 1

LAB_FLAGS := \
	-DNEZHA_ENABLE_LAB=$(if $(filter 1,$(LAB_ENABLE)),ON,OFF) \
	-DNEZHA_ENABLE_ACTIVE_TX=$(if $(filter 1,$(ACTIVE_TX)),ON,OFF) \
	-DNEZHA_ESP32S3_RAW_DEAUTH_BACKEND=$(if $(filter 1,$(RAW_DEAUTH)),ON,OFF)

# ESP-IDF 5.5.4 与 Xtensa ESP32-S3 工具链路径（可通过环境变量覆盖）
IDF_PATH         ?= $(HOME)/.platformio/packages/framework-espidf
IDF_PYTHON       ?= $(HOME)/.platformio/penv/.espidf-5.5.4/bin/python
IDF_TOOLCHAIN    := $(HOME)/.platformio/packages/toolchain-xtensa-esp-elf/bin
IDF_ROM_ELFS_DIR ?= $(HOME)/.platformio/packages/tool-esp-rom-elfs
IDF_ESPTOOL_DIR  ?= $(HOME)/.platformio/packages/tool-esptoolpy
IDF_PENV_SITE    ?= $(HOME)/.platformio/penv/lib/python3.13/site-packages

# Android 客户端构建、自动安装与清理（可通过环境变量覆盖）
ANDROID_DIR            ?= app
ANDROID_MODULE         ?= app
ANDROID_SDK_ROOT       ?= $(if $(ANDROID_HOME),$(ANDROID_HOME),$(HOME)/Library/Android/sdk)
ANDROID_ADB            ?= $(shell command -v adb 2>/dev/null || echo "$(ANDROID_SDK_ROOT)/platform-tools/adb")
ANDROID_JAVA_HOME      ?= $(shell if [ -x /usr/libexec/java_home ]; then /usr/libexec/java_home -v 20 2>/dev/null; else echo "$$JAVA_HOME"; fi)
ANDROID_GRADLEW        ?= $(CURDIR)/$(ANDROID_DIR)/gradlew
ANDROID_APK            ?= $(ANDROID_DIR)/$(ANDROID_MODULE)/build/outputs/apk/debug/app-debug.apk
ANDROID_PACKAGE        ?= xin.ctkqiang.cyber.console
ANDROID_ACTIVITY       ?= .MainActivity
ANDROID_GRADLE_FLAGS   ?= --no-daemon --console=plain
ANDROID_SERIAL         ?=
ANDROID_LAUNCH         ?= 1
ANDROID_CLEAN_DIRS     := $(ANDROID_DIR)/.gradle $(ANDROID_DIR)/.kotlin $(ANDROID_DIR)/build $(ANDROID_DIR)/$(ANDROID_MODULE)/build $(ANDROID_DIR)/.gradle-user-home .gradle .kotlin

IDF_ENV := IDF_PATH="$(IDF_PATH)" \
           ESP_ROM_ELF_DIR="$(IDF_ROM_ELFS_DIR)" \
           PYTHONPATH="$(IDF_ESPTOOL_DIR):$(IDF_PENV_SITE)" \
           PATH="$(IDF_TOOLCHAIN):$(dir $(IDF_PYTHON)):$(PATH)"

PROGRESS := scripts/make_progress.sh
LOG_DIR ?= build/logs

FORMAT_FILES := $(shell find include src platform tests -type f \( -name '*.c' -o -name '*.h' \))
FORMAT_COUNT := $(words $(FORMAT_FILES))

IDF_CONFIGURE := env $(IDF_ENV) $(CMAKE) -G Ninja -B "$(IDF_BUILD_DIR)" \
	-DIDF_TARGET=$(TARGET) \
	-DPYTHON="$(IDF_PYTHON)" \
	-DPYTHON_DEPS_CHECKED=1 \
	-DESP_PLATFORM=1 \
	$(LAB_FLAGS)
IDF_BUILD := env $(IDF_ENV) $(CMAKE) --build "$(IDF_BUILD_DIR)"
DETECT_PORT := env $(IDF_ENV) "$(IDF_PYTHON)" scripts/detect_port.py

.PHONY: all configure build flash upload monitor flash-monitor hot-restart compiledb hooks host test install install-android format clean distclean help

all: build
	@$(PROGRESS) step 100 "全部目标完成"

configure:
	@$(PROGRESS) step 0 "开始配置 $(TARGET) 构建工程"
	@$(PROGRESS) step 15 "检查 ESP-IDF 工具链与路径"
	@if [ ! -d "$(IDF_PATH)" ]; then \
		$(PROGRESS) fail 15 "未找到 ESP-IDF 目录：$(IDF_PATH)"; \
	fi
	@$(PROGRESS) run 30 "正在生成 $(TARGET) 构建配置" "$(LOG_DIR)/configure-$(TARGET).log" -- \
		$(IDF_CONFIGURE)
	@$(PROGRESS) step 100 "构建配置完成"

build:
	@$(PROGRESS) step 0 "开始构建 $(TARGET) 固件"
	@$(PROGRESS) step 10 "检查 ESP-IDF 工具链与路径"
	@if [ ! -d "$(IDF_PATH)" ]; then \
		$(PROGRESS) fail 10 "未找到 ESP-IDF 目录：$(IDF_PATH)"; \
	fi
	@$(PROGRESS) run 20 "正在生成 $(TARGET) 构建配置" "$(LOG_DIR)/configure-$(TARGET).log" -- \
		$(IDF_CONFIGURE)
	@$(PROGRESS) step 35 "构建配置已就绪"
	@if [ "$(RAW_DEAUTH)" = "1" ]; then \
		$(PROGRESS) run 38 "正在启用原始 deauth 帧发送支持" "$(LOG_DIR)/raw-backend-$(TARGET).log" -- \
			env IDF_TOOLCHAIN="$(IDF_TOOLCHAIN)" scripts/patch_raw_backend.sh "$(IDF_PATH)" "$(TARGET)"; \
	else \
		$(PROGRESS) step 38 "未启用原始 deauth 后端（RAW_DEAUTH=0）"; \
	fi
	@$(PROGRESS) run 45 "正在编译 $(TARGET) 固件与引导程序" "$(LOG_DIR)/build-$(TARGET).log" -- \
		$(IDF_BUILD)
	@if [ -f "$(IDF_BUILD_DIR)/compile_commands.json" ]; then \
		ln -sf "$(IDF_BUILD_DIR)/compile_commands.json" compile_commands.json; \
	fi
	@$(PROGRESS) step 80 "正在校验固件产物"
	@if [ ! -f "$(IDF_BUILD_DIR)/NezhaCyberWifiSec.bin" ]; then \
		$(PROGRESS) fail 80 "未找到固件产物：$(IDF_BUILD_DIR)/NezhaCyberWifiSec.bin"; \
	fi
	@$(PROGRESS) step 100 "固件构建完成：$(IDF_BUILD_DIR)/NezhaCyberWifiSec.bin"

flash: upload
	@$(PROGRESS) step 100 "烧录目标完成"

upload: build
	@$(PROGRESS) step 0 "开始烧录 $(TARGET) 固件"
	@$(PROGRESS) step 10 "检查串口与固件产物"
	@if [ ! -f "$(IDF_BUILD_DIR)/NezhaCyberWifiSec.bin" ]; then \
		$(PROGRESS) fail 10 "未找到固件产物：$(IDF_BUILD_DIR)/NezhaCyberWifiSec.bin"; \
	fi
	@port="$(PORT)"; \
	if [ -z "$$port" ] || [ "$$port" = "auto" ]; then \
		$(PROGRESS) step 15 "正在自动探测串口"; \
		if ! port="$$($(DETECT_PORT))"; then \
			$(PROGRESS) fail 15 "串口自动探测失败，请检查连接或设置 PORT=/dev/cu.xxx"; \
			exit 1; \
		fi; \
		$(PROGRESS) step 20 "已自动检测到串口：$$port"; \
	else \
		$(PROGRESS) step 20 "使用指定串口：$$port"; \
	fi; \
	$(PROGRESS) run 25 "正在写入引导程序、分区表与固件" "$(LOG_DIR)/upload-$(TARGET).log" -- \
		env $(IDF_ENV) "$(IDF_PYTHON)" -m esptool --chip $(TARGET) --port "$$port" --baud $(FLASH_BAUD) \
		--before default-reset --after hard-reset write-flash -z \
		--flash-mode dio --flash-freq 80m --flash-size 8MB \
		0x0 "$(IDF_BUILD_DIR)/bootloader/bootloader.bin" \
		0x8000 "$(IDF_BUILD_DIR)/partition_table/partition-table.bin" \
		0x10000 "$(IDF_BUILD_DIR)/NezhaCyberWifiSec.bin"
	@$(PROGRESS) step 100 "固件烧录完成"

monitor:
	@$(PROGRESS) step 0 "检查串口参数"
	@port="$(PORT)"; \
	if [ -z "$$port" ] || [ "$$port" = "auto" ]; then \
		$(PROGRESS) step 15 "正在自动探测串口"; \
		if ! port="$$($(DETECT_PORT))"; then \
			$(PROGRESS) fail 15 "串口自动探测失败，请检查连接或设置 PORT=/dev/cu.xxx"; \
			exit 1; \
		fi; \
		$(PROGRESS) step 20 "已自动检测到串口：$$port"; \
	else \
		$(PROGRESS) step 20 "使用指定串口：$$port"; \
	fi; \
	log_path="$(LOG_DIR)/monitor-$$(date +%Y%m%d-%H%M%S).log"; \
	mkdir -p "$(LOG_DIR)"; \
	ln -sfn "$$(basename "$$log_path")" "$(LOG_DIR)/monitor-latest.log"; \
	$(PROGRESS) step 30 "串口输出同步写入：$$log_path"; \
	$(PROGRESS) step 50 "串口监视器正在运行（按 Ctrl+] 退出）"; \
	set -o pipefail; \
	if env $(IDF_ENV) "$(IDF_PYTHON)" -m serial.tools.miniterm "$$port" "$(BAUD)" | tee -a "$$log_path"; then \
		$(PROGRESS) step 100 "串口监视器已退出，日志：$$log_path"; \
	else \
		status=$$?; \
		$(PROGRESS) fail 50 "串口监视器异常退出，日志：$$log_path"; \
		exit $$status; \
	fi

flash-monitor: upload monitor
	@$(PROGRESS) step 100 "烧录与监视流程完成"

hot-restart:
	@$(PROGRESS) step 0 "开始发送热重启请求"
	@$(PROGRESS) step 20 "请确认电脑已连接 Wi-Fi NezhaCyber"
	@$(PROGRESS) run 50 "正在请求 $(PORTAL_URL)/api/restart" "$(LOG_DIR)/hot-restart.log" -- \
		python3 scripts/hot_restart.py "$(PORTAL_URL)/api/restart"
	@$(PROGRESS) step 100 "热重启请求已发送；设备约 0.2 秒后复位"

compiledb:
	@$(PROGRESS) step 0 "开始刷新编译数据库"
	@$(PROGRESS) step 15 "检查 ESP-IDF 工具链与路径"
	@if [ ! -d "$(IDF_PATH)" ]; then \
		$(PROGRESS) fail 15 "未找到 ESP-IDF 目录：$(IDF_PATH)"; \
	fi
	@$(PROGRESS) run 30 "正在生成 $(TARGET) 构建配置" "$(LOG_DIR)/compiledb-$(TARGET).log" -- \
		$(IDF_CONFIGURE)
	@$(PROGRESS) step 70 "正在更新 compile_commands.json 链接"
	@ln -sf "$(IDF_BUILD_DIR)/compile_commands.json" compile_commands.json
	@$(PROGRESS) step 100 "编译数据库已刷新：compile_commands.json"

hooks:
	@$(PROGRESS) step 0 "开始安装 Git 钩子"
	@$(PROGRESS) run --show 40 "正在写入钩子配置并设置权限" "$(LOG_DIR)/hooks.log" -- \
		bash .githooks/install-hooks.sh
	@$(PROGRESS) step 100 "Git 钩子安装完成"

host:
	@$(PROGRESS) step 0 "开始编译宿主机 C11 程序（$(PRESET)）"
	@$(PROGRESS) step 15 "检查宿主机 CMake 预设"
	@$(PROGRESS) run 30 "正在生成宿主机构建文件" "$(LOG_DIR)/host-configure-$(PRESET).log" -- \
		$(CMAKE) --preset $(PRESET)
	@$(PROGRESS) step 45 "宿主机构建文件已生成"
	@$(PROGRESS) run 55 "正在编译宿主机测试程序" "$(LOG_DIR)/host-build-$(PRESET).log" -- \
		$(CMAKE) --build --preset $(PRESET)
	@$(PROGRESS) step 100 "宿主机 C11 程序编译完成"

test:
	@$(PROGRESS) step 0 "开始运行宿主机纯 C11 自测"
	@$(PROGRESS) step 10 "检查宿主机 CMake 预设"
	@$(PROGRESS) run 20 "正在生成宿主机构建文件" "$(LOG_DIR)/test-configure-$(PRESET).log" -- \
		$(CMAKE) --preset $(PRESET)
	@$(PROGRESS) step 40 "宿主机构建文件已生成"
	@$(PROGRESS) run 50 "正在编译宿主机测试程序" "$(LOG_DIR)/test-build-$(PRESET).log" -- \
		$(CMAKE) --build --preset $(PRESET)
	@$(PROGRESS) step 70 "宿主机测试程序编译完成"
	@$(PROGRESS) run --show 80 "正在执行宿主机 C11 自测" "$(LOG_DIR)/test-$(PRESET).log" -- \
		./build/$(PRESET)/bin/nezha_cyber_wifisec
	@$(PROGRESS) step 100 "宿主机自测全部通过"

format:
	@$(PROGRESS) step 0 "开始格式化 C/H 源码"
	@$(PROGRESS) step 20 "共找到 $(FORMAT_COUNT) 个 C/H 源文件"
	@$(PROGRESS) run 40 "正在按 .clang-format 规则格式化源码" "$(LOG_DIR)/format.log" -- \
		$(CLANG_FORMAT) --style=file -i $(FORMAT_FILES)
	@$(PROGRESS) step 100 "全部 C/H 源码格式化完成"

install:
	@$(PROGRESS) step 0 "开始安装宿主机发布版程序至 $(PREFIX)"
	@$(PROGRESS) step 10 "检查安装参数"
	@$(PROGRESS) run 20 "正在生成 release 构建文件" "$(LOG_DIR)/install-configure.log" -- \
		$(CMAKE) --preset release
	@$(PROGRESS) step 35 "release 构建文件已生成"
	@$(PROGRESS) run 45 "正在编译 release 程序" "$(LOG_DIR)/install-build.log" -- \
		$(CMAKE) --build --preset release
	@$(PROGRESS) step 70 "release 程序编译完成"
	@$(PROGRESS) run 80 "正在安装程序至 $(PREFIX)" "$(LOG_DIR)/install-install.log" -- \
		$(CMAKE) --install build/release --prefix "$(PREFIX)"
	@$(PROGRESS) step 100 "宿主机发布版程序安装完成"

install-android:
	@$(PROGRESS) step 0 "开始构建并安装 Android 客户端"
	@$(PROGRESS) step 10 "检查 Android SDK、ADB 与 JDK"
	@if [ ! -x "$(ANDROID_GRADLEW)" ]; then \
		$(PROGRESS) fail 10 "未找到 Gradle Wrapper：$(ANDROID_GRADLEW)"; \
		exit 1; \
	fi
	@if [ ! -x "$(ANDROID_ADB)" ]; then \
		$(PROGRESS) fail 10 "未找到 adb：$(ANDROID_ADB)"; \
		exit 1; \
	fi
	@if [ -z "$(ANDROID_JAVA_HOME)" ] || [ ! -x "$(ANDROID_JAVA_HOME)/bin/java" ]; then \
		$(PROGRESS) fail 10 "未找到兼容的 JDK；请设置 ANDROID_JAVA_HOME"; \
		exit 1; \
	fi
	@$(PROGRESS) run 25 "正在构建 Android 调试包" "$(LOG_DIR)/android-build.log" -- \
		env JAVA_HOME="$(ANDROID_JAVA_HOME)" ANDROID_HOME="$(ANDROID_SDK_ROOT)" ANDROID_SDK_ROOT="$(ANDROID_SDK_ROOT)" \
		"$(ANDROID_GRADLEW)" -p "$(ANDROID_DIR)" :$(ANDROID_MODULE):assembleDebug $(ANDROID_GRADLE_FLAGS)
	@$(PROGRESS) step 50 "Android 调试包构建完成"
	@if [ ! -f "$(ANDROID_APK)" ]; then \
		$(PROGRESS) fail 50 "未找到 Android 构建产物：$(ANDROID_APK)"; \
		exit 1; \
	fi
	@set -e; serial="$(ANDROID_SERIAL)"; \
	if [ -z "$$serial" ]; then \
		$(PROGRESS) step 55 "正在自动探测 adb 设备"; \
		if ! serial="$$(python3 scripts/detect_android_device.py "$(ANDROID_ADB)")"; then \
			$(PROGRESS) fail 55 "未找到可用的 Android 设备；连接并授权 USB 调试后重试"; \
			exit 1; \
		fi; \
		$(PROGRESS) step 60 "已自动检测到 Android 设备：$$serial"; \
	else \
		$(PROGRESS) step 60 "使用指定 Android 设备：$$serial"; \
	fi; \
	$(PROGRESS) run 70 "正在安装 Android 调试包" "$(LOG_DIR)/android-install.log" -- \
		"$(ANDROID_ADB)" -s "$$serial" install -r "$(ANDROID_APK)"; \
	$(PROGRESS) step 85 "Android 调试包安装完成"; \
	if [ "$(ANDROID_LAUNCH)" = "1" ]; then \
		$(PROGRESS) step 90 "正在启动 Android 客户端"; \
		$(PROGRESS) run 92 "正在打开应用界面" "$(LOG_DIR)/android-launch.log" -- \
			"$(ANDROID_ADB)" -s "$$serial" shell am start -n "$(ANDROID_PACKAGE)/$(ANDROID_ACTIVITY)"; \
	else \
		$(PROGRESS) step 90 "已跳过自动启动（ANDROID_LAUNCH=0）"; \
	fi
	@$(PROGRESS) step 100 "Android 客户端构建与安装流程完成"

clean:
	@$(PROGRESS) step 0 "开始清理全部构建产物与缓存"
	@$(PROGRESS) step 25 "正在删除固件、宿主机构建目录与日志"
	@rm -rf build "$(IDF_BUILD_DIR)" "$(LOG_DIR)"
	@$(PROGRESS) step 55 "正在删除 Android 构建目录与 Gradle/Kotlin 缓存"
	@rm -rf $(ANDROID_CLEAN_DIRS)
	@$(PROGRESS) step 80 "正在删除编译数据库"
	@rm -f compile_commands.json
	@$(PROGRESS) step 100 "全部构建产物与缓存清理完成"

distclean:
	@$(PROGRESS) step 0 "开始彻底清理全部构建产物"
	@$(PROGRESS) step 30 "正在删除 build、固件与 Android 构建缓存"
	@rm -rf build "$(IDF_BUILD_DIR)" "$(LOG_DIR)" $(ANDROID_CLEAN_DIRS)
	@$(PROGRESS) step 60 "正在删除 sdkconfig 与编译数据库"
	@rm -rf sdkconfig sdkconfig.old compile_commands.json
	@$(PROGRESS) step 100 "彻底清理完成"

help:
	@$(PROGRESS) step 0 "正在显示全部 make 目标"
	@echo "哪吒无线安全固件（ESP32-S3 纯 C / ESP-IDF + 宿主机 CMake）"
	@echo ""
	@echo "用法:"
	@echo "  make                显示本帮助菜单（默认目标）"
	@echo "  make <目标> [变量=值]..."
	@echo ""
	@echo "全部目标:"
	@echo "  make all            全量构建；等价于 make build"
	@echo "  make configure      仅刷新 ESP32-S3 构建配置"
	@echo "  make build          编译 ESP32-S3 纯 C ESP-IDF 固件（CMake + Ninja）"
	@echo "  make flash          烧录固件至 ESP32-S3（自动探测串口）"
	@echo "  make upload         烧录固件至 ESP32-S3（同 flash，PORT 可覆盖）"
	@echo "  make monitor        打开串口监视器（自动探测串口；同步写日志）"
	@echo "  make flash-monitor  烧录后立即打开串口监视器"
	@echo "  make hot-restart    通过门户 API 热重启 ESP32-S3（电脑需连接 NezhaCyber）"
	@echo "  make compiledb      重新生成 ESP32-S3 编译数据库 compile_commands.json"
	@echo "  make hooks          安装并激活本地 .githooks 提交质量门禁"
	@echo "  make host           使用 CMake 编译宿主机纯 C11 测试程序"
	@echo "  make test           编译并运行宿主机纯 C 测试程序"
	@echo "  make format         按 .clang-format 统一全部 C/H 源码排版"
	@echo "  make install        构建 release 版并安装至 PREFIX（默认 $(PREFIX)）"
	@echo "  make install-android 构建 Android 客户端，自动探测 adb 设备，安装并启动"
	@echo "  make clean          清理固件、宿主机与 Android 的构建产物和项目级缓存"
	@echo "  make distclean      在 clean 之上再删除 sdkconfig"
	@echo "  make help           显示本帮助"
	@echo ""
	@echo "构建示例:"
	@echo "  make flash              默认构建并烧录：无线门户 + 主动反认证"
	@echo "  make build             仅编译不烧录：LAB_ENABLE=1 ACTIVE_TX=1 RAW_DEAUTH=1 为默认值"
	@echo "  make build RAW_DEAUTH=0 构建可扫描/选目标但不发送的只读门户"
	@echo "  make build LAB_ENABLE=0 关闭射频与门户，仅保留旧串口控制外壳"
	@echo "  无线门户：网络名称 NezhaCyber（开放），浏览器访问 http://192.168.4.1"
	@echo "  make hot-restart   无线调试：已连接 NezhaCyber 时重启设备"
	@echo "  make install-android 构建并安装 Android 终端（自动选择在线 adb 设备）"
	@echo ""
	@echo "进度输出:"
	@echo "  所有目标都显示彩色中文进度：[百分比 / 100%] [当前动作]"
	@echo "  详细输出保存在 $(LOG_DIR)/；失败时自动显示日志末尾"
	@echo "  颜色默认开启；MAKE_COLOR=auto 自动检测终端，MAKE_COLOR=never 关闭"
	@echo ""
	@echo "串口自动探测:"
	@echo "  flash/upload/monitor 省略 PORT 时自动探测 ESP32 串口"
	@echo "  多个候选会停止并列出；请用 PORT=/dev/cu.xxx 明确指定"
	@echo "  PORT=auto 等同于省略 PORT；优先 Espressif 与常见 USB 转串口"
	@echo ""
	@echo "监视日志:"
	@echo "  make monitor 同步写入 $(LOG_DIR)/monitor-时间戳.log"
	@echo "  $(LOG_DIR)/monitor-latest.log 指向最近一次会话"
	@echo ""
	@echo "Android 自动安装:"
	@echo "  make install-android 自动构建 APK，探测在线 adb 设备，安装并启动应用"
	@echo "  仅连接一台在线设备时自动选择；多台设备请设置 ANDROID_SERIAL=<序列号>"
	@echo "  默认通过 java_home 选择 JDK 20；可用 ANDROID_JAVA_HOME=<JDK目录> 覆盖"
	@echo "  ANDROID_LAUNCH=0 可跳过自动启动"
	@echo ""
	@echo "可覆盖参数:"
	@echo "  TARGET=$(TARGET)  PORT=<串口设备，留空自动探测>  PORTAL_URL=$(PORTAL_URL)  BAUD=$(BAUD)  PRESET=debug|release  PREFIX=$(PREFIX)"
	@echo "  LAB_ENABLE=0|1  ACTIVE_TX=0|1  RAW_DEAUTH=0|1  IDF_BUILD_DIR=$(IDF_BUILD_DIR)"
	@echo "  ANDROID_SERIAL=<adb 序列号>  ANDROID_JAVA_HOME=<JDK 目录>  ANDROID_LAUNCH=0|1"
	@$(PROGRESS) step 100 "帮助显示完成"
