# Demo 示例程序

本目录包含使用不同语言调用 sched_client API 的示例程序。

## 前提条件

1. 确保已编译项目：`make all`
2. 启动 schedule_server：`../../build/sserver`（在另一个终端）

## C 示例

```bash
cd c
gcc -o demo demo.c -I../../api/inc -L../../build -lsched_client -lpthread
LD_LIBRARY_PATH=../../build ./demo
```

## C++ 示例

```bash
cd cpp
g++ -o demo demo.cpp -I../../api/inc -L../../build -lsched_client -lpthread
LD_LIBRARY_PATH=../../build ./demo
```

## Python 示例

```bash
cd python
# 确保 libsched_client.so 在 LD_LIBRARY_PATH 中
export LD_LIBRARY_PATH=../../build:$LD_LIBRARY_PATH
python3 demo.py
```

## Rust 示例

```bash
cd rust
# 已配置 .cargo/config.toml，链接路径已自动设置
cargo build --release
# 运行时需要设置 LD_LIBRARY_PATH
LD_LIBRARY_PATH=../../build cargo run --release
# 或者使用 make demo-rust（会自动设置环境变量）
```

## 功能说明

所有 demo 都演示了以下功能：
1. 获取当前线程 TID
2. 为线程添加标记
3. 设置线程调度策略（SCHED_FIFO、SCHED_OTHER 等）
4. 删除线程标记
5. 清空线程所有标记

