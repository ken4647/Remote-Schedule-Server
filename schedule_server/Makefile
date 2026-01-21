# schedule_server/Makefile - 编译调度服务器可执行文件

# 检查 BUILD_DIR 是否已定义
ifndef BUILD_DIR
$(error BUILD_DIR is not set. Please call from root Makefile)
endif

# 源文件
SERVER_SRC = server.c
CJSON_SRC = $(CJSON_DIR)/cJSON.c

# 输出文件
TARGET = sserver
OUTPUT = $(BUILD_DIR)/$(TARGET)

# 编译规则
$(OUTPUT): $(SERVER_SRC) $(CJSON_SRC)
	@echo "Building scheduler: $(OUTPUT)"
	$(CC) $(CFLAGS_COMMON) -o $(OUTPUT) $(SERVER_SRC) $(CJSON_SRC) $(LDFLAGS_BASE)
	@echo "Setting capabilities for $(OUTPUT)..."
	@sudo setcap cap_sys_nice+ep $(OUTPUT) || echo "Warning: Failed to set capabilities (may need sudo)"
	@echo "✓ Built $(OUTPUT)"

# 默认目标
.PHONY: all clean

all: $(OUTPUT)

clean:
	@echo "Cleaning scheduler..."
	@rm -f $(OUTPUT)

