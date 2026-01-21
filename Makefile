# 根目录 Makefile - 定义公共变量并调用子 Makefile

# 编译器配置
CC = gcc
CXX = g++

# 构建输出目录（可通过 BUILD_DIR 环境变量覆盖）
BUILD_DIR ?= build

# 项目根目录
PROJECT_ROOT := $(shell pwd)

# 第三方库路径
THIRD_PARTY_DIR = $(PROJECT_ROOT)/share/third_party
CJSON_DIR = $(THIRD_PARTY_DIR)/cJSON

# API 头文件路径
API_INC = $(PROJECT_ROOT)/api/inc
API_SRC = $(PROJECT_ROOT)/api/src

# 公共头文件路径（用于其他共享代码）
SHARE_INC = $(PROJECT_ROOT)/share/inc
SHARE_SRC = $(PROJECT_ROOT)/share/src

# 编译选项
CFLAGS_BASE = -O2 -g
CFLAGS_COMMON = $(CFLAGS_BASE) -I$(CJSON_DIR) -I$(API_INC) -I$(SHARE_INC)
CFLAGS_SHARED = -fPIC -shared $(CFLAGS_COMMON)

# 链接选项
LDFLAGS_BASE = -pthread
LDFLAGS_SHARED = -ldl $(LDFLAGS_BASE)

# 导出变量供子 Makefile 使用
export CC BUILD_DIR PROJECT_ROOT THIRD_PARTY_DIR CJSON_DIR
export API_INC API_SRC SHARE_INC SHARE_SRC
export CFLAGS_BASE CFLAGS_COMMON CFLAGS_SHARED
export LDFLAGS_BASE LDFLAGS_SHARED

# 默认目标
.PHONY: all clean dymso sserver run_ros libsched demo-c demo-cpp demo-rust

all: libsched dymso sserver

# 创建构建目录
$(BUILD_DIR):
	@mkdir -p $(BUILD_DIR)

# 编译 API 库
libsched: $(BUILD_DIR)
	@$(MAKE) -C api all BUILD_DIR=$(abspath $(BUILD_DIR))

# 调用子 Makefile
dymso: $(BUILD_DIR)
	@$(MAKE) -C hook BUILD_DIR=$(abspath $(BUILD_DIR))

sserver: $(BUILD_DIR)
	@$(MAKE) -C schedule_server BUILD_DIR=$(abspath $(BUILD_DIR))

# 运行测试
run_ros:
	LD_PRELOAD=$(PROJECT_ROOT)/$(BUILD_DIR)/tsched_hook.so python3 test/ros_test.py

run_sserver:
	$(PROJECT_ROOT)/$(BUILD_DIR)/sserver

# 编译 demo
demo-c: libsched
	@echo "Building C demo..."
	@$(CC) -o $(BUILD_DIR)/demo_c demo/c/demo.c \
		-I$(API_INC) -L$(BUILD_DIR) -lsched_client $(LDFLAGS_BASE)
	@echo "✓ Built $(BUILD_DIR)/demo_c"

demo-cpp: libsched
	@echo "Building C++ demo..."
	@$(CXX) -o $(BUILD_DIR)/demo_cpp demo/cpp/demo.cpp \
		-I$(API_INC) -L$(BUILD_DIR) -lsched_client $(LDFLAGS_BASE)
	@echo "✓ Built $(BUILD_DIR)/demo_cpp"

demo-rust: libsched
	@echo "Building Rust demo..."
	@cd demo/rust && \
		RUSTFLAGS="-L $(abspath $(BUILD_DIR))" \
		LD_LIBRARY_PATH=$(abspath $(BUILD_DIR)) \
		cargo build --release
	@echo "✓ Built Rust demo (see demo/rust/target/release/)"

demo-all: demo-c demo-cpp demo-rust
	@echo "✓ All demos built"

# 清理所有构建产物
clean:
	@$(MAKE) -C api clean BUILD_DIR=$(abspath $(BUILD_DIR))
	@$(MAKE) -C hook clean BUILD_DIR=$(abspath $(BUILD_DIR))
	@$(MAKE) -C schedule_server clean BUILD_DIR=$(abspath $(BUILD_DIR))
	@rm -rf $(BUILD_DIR)

# 帮助信息
help:
	@echo "Available targets:"
	@echo "  all       - Build all targets (default)"
	@echo "  libsched  - Build shared client library (api/)"
	@echo "  dymso     - Build hook library (hook/)"
	@echo "  sserver   - Build schedule server executable (schedule_server/)"
	@echo "  demo-c    - Build C demo"
	@echo "  demo-cpp   - Build C++ demo"
	@echo "  demo-rust  - Build Rust demo"
	@echo "  demo-all   - Build all demos"
	@echo "  run_ros   - Run ROS test with LD_PRELOAD"
	@echo "  clean     - Clean all build artifacts"
	@echo "  help      - Show this help message"
	@echo ""
	@echo "Environment variables:"
	@echo "  BUILD_DIR - Build output directory (default: build)"
