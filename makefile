# 哪吒无线安全固件（ESP32-S3 纯 C / ESP-IDF + 宿主机 CMake）构建脚本

TARGET        ?= esp32s3
PORT          ?=
BAUD          ?= 115200
FLASH_BAUD    ?= 460800
CMAKE         ?= cmake
CLANG_FORMAT  ?= clang-format
PRESET        ?= debug
PREFIX        ?= /usr/local
IDF_BUILD_DIR ?= build/$(TARGET)
LAB_ENABLE    ?= 0
ACTIVE_TX     ?= 0
RAW_DEAUTH    ?= 0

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

IDF_ENV := IDF_PATH="$(IDF_PATH)" \
           ESP_ROM_ELF_DIR="$(IDF_ROM_ELFS_DIR)" \
           PYTHONPATH="$(IDF_ESPTOOL_DIR):$(IDF_PENV_SITE)" \
           PATH="$(IDF_TOOLCHAIN):$(dir $(IDF_PYTHON)):$(PATH)"

PORT_FLAG := $(if $(PORT),--port $(PORT),)

.PHONY: all configure build flash upload monitor flash-monitor compiledb hooks host test install format clean distclean help

all: build

configure:
	@echo "==> 正在配置 $(TARGET) 纯 C ESP-IDF 构建工程..."
	$(IDF_ENV) $(CMAKE) -G Ninja -B "$(IDF_BUILD_DIR)" \
		-DIDF_TARGET=$(TARGET) \
		-DPYTHON="$(IDF_PYTHON)" \
		-DPYTHON_DEPS_CHECKED=1 \
		-DESP_PLATFORM=1 \
		$(LAB_FLAGS)

build: configure
	@echo "==> 正在编译 $(TARGET) 纯 C ESP-IDF 固件..."
	$(IDF_ENV) $(CMAKE) --build "$(IDF_BUILD_DIR)"
	@if [ -f "$(IDF_BUILD_DIR)/compile_commands.json" ]; then \
		ln -sf "$(IDF_BUILD_DIR)/compile_commands.json" compile_commands.json; \
	fi
	@echo "==> 固件构建完成: $(IDF_BUILD_DIR)/NezhaCyberWifiSec.bin"

flash: upload

upload: build
	@echo "==> 正在向 $(TARGET) 烧录固件（波特率 $(FLASH_BAUD)）..."
	$(IDF_ENV) "$(IDF_PYTHON)" -m esptool --chip $(TARGET) $(PORT_FLAG) --baud $(FLASH_BAUD) \
		--before default-reset --after hard-reset write-flash -z \
		--flash-mode dio --flash-freq 80m --flash-size 8MB \
		0x0 "$(IDF_BUILD_DIR)/bootloader/bootloader.bin" \
		0x8000 "$(IDF_BUILD_DIR)/partition_table/partition-table.bin" \
		0x10000 "$(IDF_BUILD_DIR)/NezhaCyberWifiSec.bin"

monitor:
	@echo "==> 正在打开串口监视器（波特率 $(BAUD)）..."
	@if [ -z "$(PORT)" ]; then \
		echo "请指定串口设备，例如：make monitor PORT=/dev/cu.usbmodem1101"; \
		exit 1; \
	fi
	$(IDF_ENV) "$(IDF_PYTHON)" -m serial.tools.miniterm "$(PORT)" "$(BAUD)"

flash-monitor: upload monitor

compiledb: configure
	@echo "==> 已刷新 $(TARGET) 编译数据库 compile_commands.json"
	ln -sf "$(IDF_BUILD_DIR)/compile_commands.json" compile_commands.json

hooks:
	@echo "==> 正在安装并激活项目 Git 钩子（.githooks）..."
	bash .githooks/install-hooks.sh

host:
	@echo "==> 正在编译宿主机纯 C11 可执行文件（$(PRESET)）..."
	$(CMAKE) --preset $(PRESET)
	$(CMAKE) --build --preset $(PRESET)

format:
	@echo "==> 正在使用 clang-format 格式化全部 C/H 源码..."
	$(CLANG_FORMAT) --style=file -i $$(find include src platform tests -type f \( -name '*.c' -o -name '*.h' \))
	@echo "==> 格式化完成"

test: host
	@echo "==> 正在运行宿主机纯 C 测试程序..."
	./build/$(PRESET)/bin/nezha_cyber_wifisec

install:
	@echo "==> 正在安装宿主机发布版程序至 $(PREFIX)..."
	$(CMAKE) --preset release
	$(CMAKE) --build --preset release
	$(CMAKE) --install build/release --prefix $(PREFIX)

clean:
	@echo "==> 正在清理编译中间产物..."
	rm -rf "$(IDF_BUILD_DIR)" build/debug build/release

distclean:
	@echo "==> 正在彻底清理 build/、sdkconfig 与 compile_commands.json..."
	rm -rf build sdkconfig sdkconfig.old compile_commands.json

help:
	@echo "哪吒无线安全固件（ESP32-S3 纯 C / ESP-IDF + 宿主机 CMake）"
	@echo ""
	@echo "常用命令:"
	@echo "  make build          编译 ESP32-S3 纯 C ESP-IDF 固件（CMake + Ninja）"
	@echo "  make flash          烧录固件至 ESP32-S3（别名：upload）"
	@echo "  make monitor        打开串口监视器（需传入 PORT=/dev/cu.xxx）"
	@echo "  make flash-monitor  烧录后立即打开串口监视器"
	@echo "  make compiledb      重新生成 ESP32-S3 编译数据库 compile_commands.json"
	@echo "  make hooks          安装并激活本地 .githooks 提交质量门禁"
	@echo "  make host           使用 CMake 编译宿主机纯 C11 测试程序"
	@echo "  make test           编译并运行宿主机纯 C 测试程序"
	@echo "  make format         按 .clang-format 统一全部 C/H 源码排版"
	@echo "  make build LAB_ENABLE=1  构建被动巡检实验室固件（不发送）"
	@echo "  make build LAB_ENABLE=1 ACTIVE_TX=1 RAW_DEAUTH=1 构建显式声明后端的主动测试固件"
	@echo "  make install        构建 release 版并安装至 PREFIX（默认 $(PREFIX)）"
	@echo "  make clean          清理构建输出目录"
	@echo "  make distclean      彻底清理构建目录、sdkconfig 与编译数据库"
	@echo ""
	@echo "可覆盖参数:"
	@echo "  TARGET=$(TARGET)  PORT=<串口设备>  BAUD=$(BAUD)  PRESET=debug|release  PREFIX=$(PREFIX)"
	@echo "  LAB_ENABLE=0|1  ACTIVE_TX=0|1  RAW_DEAUTH=0|1  IDF_BUILD_DIR=$(IDF_BUILD_DIR)"
