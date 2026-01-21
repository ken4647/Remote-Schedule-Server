# hook/Makefile - 编译 hook 库

# 检查 BUILD_DIR 是否已定义
ifndef BUILD_DIR
$(error BUILD_DIR is not set. Please call from root Makefile)
endif

# 源文件
HOOK_SRC = thread_create_hook.c
CJSON_SRC = $(CJSON_DIR)/cJSON.c

# 输出文件
TARGET = tsched_hook.so
OUTPUT = $(BUILD_DIR)/$(TARGET)

# 编译规则
$(OUTPUT): $(HOOK_SRC) $(CJSON_SRC)
	@echo "Building hook library: $(OUTPUT)"
	$(CC) $(CFLAGS_SHARED) -o $(OUTPUT) $(HOOK_SRC) $(CJSON_SRC) $(LDFLAGS_SHARED)
	@echo "✓ Built $(OUTPUT)"

# 默认目标
.PHONY: all clean

all: $(OUTPUT)

clean:
	@echo "Cleaning hook library..."
	@rm -f $(OUTPUT)

