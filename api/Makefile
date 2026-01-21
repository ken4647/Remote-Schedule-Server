# api/Makefile - 编译 API 客户端库

# 检查 BUILD_DIR 是否已定义
ifndef BUILD_DIR
$(error BUILD_DIR is not set. Please call from root Makefile)
endif

# 源文件
CLIENT_SRC = src/sched_client.c
CJSON_SRC = $(CJSON_DIR)/cJSON.c

# 输出文件（静态库和共享库）
TARGET_STATIC = libsched_client.a
TARGET_SHARED = libsched_client.so
OUTPUT_STATIC = $(BUILD_DIR)/$(TARGET_STATIC)
OUTPUT_SHARED = $(BUILD_DIR)/$(TARGET_SHARED)

# 对象文件（共享依赖）
CLIENT_OBJ = $(BUILD_DIR)/sched_client.o
CJSON_OBJ = $(BUILD_DIR)/cJSON.o

# 编译对象文件
$(CLIENT_OBJ): $(CLIENT_SRC)
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS_COMMON) -fPIC -c -o $(CLIENT_OBJ) $(CLIENT_SRC)

$(CJSON_OBJ): $(CJSON_SRC)
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS_COMMON) -fPIC -c -o $(CJSON_OBJ) $(CJSON_SRC)

# 编译规则
$(OUTPUT_STATIC): $(CLIENT_OBJ) $(CJSON_OBJ)
	@echo "Building static library: $(OUTPUT_STATIC)"
	ar rcs $(OUTPUT_STATIC) $(CLIENT_OBJ) $(CJSON_OBJ)
	@echo "✓ Built $(OUTPUT_STATIC)"

$(OUTPUT_SHARED): $(CLIENT_OBJ) $(CJSON_OBJ)
	@echo "Building shared library: $(OUTPUT_SHARED)"
	$(CC) -shared -o $(OUTPUT_SHARED) $(CLIENT_OBJ) $(CJSON_OBJ) $(LDFLAGS_BASE)
	@echo "✓ Built $(OUTPUT_SHARED)"

# 默认目标
.PHONY: all clean

all: $(OUTPUT_STATIC) $(OUTPUT_SHARED)

clean:
	@echo "Cleaning client library..."
	@rm -f $(OUTPUT_STATIC) $(OUTPUT_SHARED) $(BUILD_DIR)/sched_client.o $(BUILD_DIR)/cJSON.o

