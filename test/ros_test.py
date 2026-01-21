#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import rclpy
from rclpy.node import Node
from rclpy.executors import MultiThreadedExecutor
from rclpy.callback_groups import ReentrantCallbackGroup
import threading
import time


class MultiThreadNode(Node):
    def __init__(self):
        super().__init__('multi_thread_node')
        
        # 创建一个可重入的回调组（允许多个回调同时进入）
        self.cb_group = ReentrantCallbackGroup()

        # 定时器1：高频（100Hz），模拟控制回路
        self.timer1 = self.create_timer(
            3.0,  # 10ms
            self.fast_callback,
            callback_group=self.cb_group
        )

        # 定时器2：中频（10Hz），模拟感知处理
        self.timer2 = self.create_timer(
            5.0,   # 100ms
            self.medium_callback,
            callback_group=self.cb_group
        )

        # 定时器3：低频（1Hz），模拟日志或状态上报
        self.timer3 = self.create_timer(
            13.0,
            self.slow_callback,
            callback_group=self.cb_group
        )

        self.get_logger().info("MultiThreadNode started with MultiThreadedExecutor")

    def fast_callback(self):
        tid = threading.get_ident()
        self.get_logger().info(f"[FAST]  Thread ID: {tid}, Time: {time.time():.3f}")
        # 模拟短时间工作
        time.sleep(0.005)  # 5ms

    def medium_callback(self):
        tid = threading.get_ident()
        self.get_logger().info(f"[MEDIUM] Thread ID: {tid}, Time: {time.time():.3f}")
        # 模拟中等工作（如YOLO推理）
        time.sleep(0.05)  # 50ms

    def slow_callback(self):
        tid = threading.get_ident()
        self.get_logger().info(f"[SLOW]   Thread ID: {tid}, Time: {time.time():.3f}")
        # 模拟长时间工作（如大模型推理）
        time.sleep(0.8)  # 800ms


def main(args=None):
    rclpy.init(args=args)

    node = MultiThreadNode()

    # 使用 MultiThreadedExecutor（关键！）
    executor = MultiThreadedExecutor(num_threads=4)
    # num_threads=4 表示最多用4个线程处理回调

    try:
        # 将节点加入执行器并运行
        rclpy.spin(node, executor=executor)
    except KeyboardInterrupt:
        pass
    finally:
        node.destroy_node()
        rclpy.shutdown()


if __name__ == '__main__':
    main()