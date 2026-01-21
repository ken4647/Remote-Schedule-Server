"""
Python bindings for sched_client library
使用 ctypes 调用 C 库
"""

import ctypes
import os
import sys
from ctypes import c_int, c_char_p, c_long

# 调度策略常量
SCHED_OTHER = 0
SCHED_FIFO = 1
SCHED_RR = 2
SCHED_DEADLINE = 6

class SchedClient:
    """调度客户端 Python 接口"""
    
    def __init__(self, lib_path=None):
        """
        初始化客户端
        
        Args:
            lib_path: 库文件路径，如果为 None 则自动查找
        """
        if lib_path is None:
            # 尝试从项目根目录查找
            project_root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
            lib_path = os.path.join(project_root, "build", "libsched_client.so")
            
            # 如果不存在，尝试系统路径
            if not os.path.exists(lib_path):
                lib_path = "libsched_client.so"
        
        try:
            self.lib = ctypes.CDLL(lib_path)
        except OSError as e:
            raise RuntimeError(f"Failed to load library {lib_path}: {e}")
        
        # 设置函数签名
        self._setup_functions()
    
    def _setup_functions(self):
        """设置 C 函数的签名"""
        # sched_client_set_policy
        self.lib.sched_client_set_policy.argtypes = [c_long, c_int, c_int, c_int]
        self.lib.sched_client_set_policy.restype = c_int
        
        # sched_client_add_tag
        self.lib.sched_client_add_tag.argtypes = [c_long, c_char_p]
        self.lib.sched_client_add_tag.restype = c_int
        
        # sched_client_remove_tag
        self.lib.sched_client_remove_tag.argtypes = [c_long, c_char_p]
        self.lib.sched_client_remove_tag.restype = c_int
        
        # sched_client_clear_tags
        self.lib.sched_client_clear_tags.argtypes = [c_long]
        self.lib.sched_client_clear_tags.restype = c_int
        
        # sched_client_get_tags
        self.lib.sched_client_get_tags.argtypes = [c_long, c_char_p, ctypes.c_size_t]
        self.lib.sched_client_get_tags.restype = c_int
        
        # sched_client_gettid
        self.lib.sched_client_gettid.argtypes = []
        self.lib.sched_client_gettid.restype = c_long
    
    def set_policy(self, tid=0, policy=SCHED_OTHER, priority=0, nice=0):
        """
        设置线程调度策略
        
        Args:
            tid: 线程 ID，0 表示当前线程
            policy: 调度策略 (SCHED_OTHER, SCHED_FIFO, SCHED_RR, SCHED_DEADLINE)
            priority: 优先级（用于 FIFO/RR/DEADLINE）
            nice: nice 值（用于 SCHED_OTHER）
        
        Returns:
            0 成功，-1 失败
        """
        return self.lib.sched_client_set_policy(tid, policy, priority, nice)
    
    def add_tag(self, tid=0, tag=""):
        """
        为线程添加标记
        
        Args:
            tid: 线程 ID，0 表示当前线程
            tag: 标记字符串
        
        Returns:
            0 成功，-1 失败
        """
        if not tag:
            return -1
        return self.lib.sched_client_add_tag(tid, tag.encode('utf-8'))
    
    def remove_tag(self, tid=0, tag=""):
        """
        删除线程的指定标记
        
        Args:
            tid: 线程 ID，0 表示当前线程
            tag: 要删除的标记字符串
        
        Returns:
            0 成功，-1 失败
        """
        if not tag:
            return -1
        return self.lib.sched_client_remove_tag(tid, tag.encode('utf-8'))
    
    def clear_tags(self, tid=0):
        """
        清空线程的所有标记
        
        Args:
            tid: 线程 ID，0 表示当前线程
        
        Returns:
            0 成功，-1 失败
        """
        return self.lib.sched_client_clear_tags(tid)
    
    def get_tags(self, tid=0, buffer_size=1024):
        """
        获取线程的所有标记
        
        Args:
            tid: 线程 ID，0 表示当前线程
            buffer_size: 缓冲区大小
        
        Returns:
            标记字符串（逗号分隔），如果失败返回 None
        """
        buffer = ctypes.create_string_buffer(buffer_size)
        if self.lib.sched_client_get_tags(tid, buffer, buffer_size) == 0:
            tags_str = buffer.value.decode('utf-8')
            return tags_str if tags_str else ""
        return None
    
    def gettid(self):
        """
        获取当前线程的 TID
        
        Returns:
            当前线程的 TID
        """
        return self.lib.sched_client_gettid()

