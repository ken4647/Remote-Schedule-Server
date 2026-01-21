#!/usr/bin/env python3
"""
Python 示例程序

运行前需要：
1. 先启动 schedule_server: ../../build/sserver
2. 确保 libsched_client.so 在 LD_LIBRARY_PATH 中或使用绝对路径
"""

import sys
import os
import time
import threading

# 添加 api/python 到路径
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '../../api/python'))

from sched_client import SchedClient, SCHED_FIFO, SCHED_OTHER, SCHED_RR

def worker_thread(thread_id):
    """工作线程函数"""
    client = SchedClient()
    tid = client.gettid()
    
    print(f"[Thread {thread_id}] TID = {tid}")
    
    # 添加标记
    if client.add_tag(0, "worker_thread") == 0:
        print(f"[Thread {thread_id}] Added tag 'worker_thread'")
    
    if client.add_tag(0, "python_thread") == 0:
        print(f"[Thread {thread_id}] Added tag 'python_thread'")
    
    # 根据线程 ID 设置不同的调度策略
    if thread_id == 1:
        # 第一个线程设置为 SCHED_FIFO
        if client.set_policy(0, SCHED_FIFO, 70, 0) == 0:
            print(f"[Thread {thread_id}] Set to SCHED_FIFO with priority 70")
        else:
            print(f"[Thread {thread_id}] Failed to set SCHED_FIFO")
    elif thread_id == 2:
        # 第二个线程设置为 SCHED_OTHER with nice value
        if client.set_policy(0, SCHED_OTHER, 0, -15) == 0:
            print(f"[Thread {thread_id}] Set to SCHED_OTHER with nice -15")
        else:
            print(f"[Thread {thread_id}] Failed to set SCHED_OTHER")
    
    # 模拟工作
    time.sleep(2)
    
    # 删除一个标记
    if client.remove_tag(0, "python_thread") == 0:
        print(f"[Thread {thread_id}] Removed tag 'python_thread'")

def main():
    print("=== Python Demo: Sched Client ===")
    print("Make sure schedule_server is running!\n")
    
    # 创建客户端
    client = SchedClient()
    
    # 主线程操作
    main_tid = client.gettid()
    print(f"[Main] TID = {main_tid}")
    
    if client.add_tag(0, "main_thread") == 0:
        print("[Main] Added tag 'main_thread'")
    
    if client.add_tag(0, "python_main") == 0:
        print("[Main] Added tag 'python_main'")
    
    # 创建几个工作线程
    threads = []
    for i in range(1, 4):
        t = threading.Thread(target=worker_thread, args=(i,))
        threads.append(t)
        t.start()
    
    # 等待所有线程完成
    for t in threads:
        t.join()
    
    # 清空主线程的标记
    if client.clear_tags(0) == 0:
        print("[Main] Cleared all tags")
    
    print("\n=== Demo completed ===")

if __name__ == "__main__":
    main()

