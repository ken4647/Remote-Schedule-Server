//! Rust FFI bindings for sched_client library

use std::os::raw::{c_int, c_char, c_long};

// 调度策略常量
pub const SCHED_OTHER: c_int = 0;
pub const SCHED_FIFO: c_int = 1;
pub const SCHED_RR: c_int = 2;
pub const SCHED_DEADLINE: c_int = 6;

#[link(name = "sched_client", kind = "dylib")]
extern "C" {
    /// 设置线程调度策略
    pub fn sched_client_set_policy(tid: c_long, policy: c_int, priority: c_int, nice: c_int) -> c_int;
    
    /// 为线程添加标记
    pub fn sched_client_add_tag(tid: c_long, tag: *const c_char) -> c_int;
    
    /// 删除线程的指定标记
    pub fn sched_client_remove_tag(tid: c_long, tag: *const c_char) -> c_int;
    
    /// 清空线程的所有标记
    pub fn sched_client_clear_tags(tid: c_long) -> c_int;
    
    /// 获取线程的所有标记
    pub fn sched_client_get_tags(tid: c_long, buffer: *mut c_char, buffer_size: usize) -> c_int;
    
    /// 获取当前线程的 TID
    pub fn sched_client_gettid() -> c_long;
}

/// Rust 封装结构
pub struct SchedClient;

impl SchedClient {
    /// 设置线程调度策略
    pub fn set_policy(tid: i64, policy: i32, priority: i32, nice: i32) -> Result<(), i32> {
        let result = unsafe {
            sched_client_set_policy(tid as c_long, policy as c_int, priority as c_int, nice as c_int)
        };
        if result == 0 {
            Ok(())
        } else {
            Err(result)
        }
    }
    
    /// 为线程添加标记
    pub fn add_tag(tid: i64, tag: &str) -> Result<(), i32> {
        let c_tag = std::ffi::CString::new(tag).unwrap();
        let result = unsafe {
            sched_client_add_tag(tid as c_long, c_tag.as_ptr())
        };
        if result == 0 {
            Ok(())
        } else {
            Err(result)
        }
    }
    
    /// 删除线程的指定标记
    pub fn remove_tag(tid: i64, tag: &str) -> Result<(), i32> {
        let c_tag = std::ffi::CString::new(tag).unwrap();
        let result = unsafe {
            sched_client_remove_tag(tid as c_long, c_tag.as_ptr())
        };
        if result == 0 {
            Ok(())
        } else {
            Err(result)
        }
    }
    
    /// 清空线程的所有标记
    pub fn clear_tags(tid: i64) -> Result<(), i32> {
        let result = unsafe {
            sched_client_clear_tags(tid as c_long)
        };
        if result == 0 {
            Ok(())
        } else {
            Err(result)
        }
    }
    
    /// 获取线程的所有标记（逗号分隔）
    pub fn get_tags(tid: i64, buffer_size: usize) -> Result<String, i32> {
        let mut buffer = vec![0u8; buffer_size];
        let result = unsafe {
            sched_client_get_tags(tid as c_long, buffer.as_mut_ptr() as *mut c_char, buffer_size)
        };
        if result == 0 {
            // 找到 null terminator
            let len = buffer.iter().position(|&x| x == 0).unwrap_or(buffer_size);
            let tags_str = String::from_utf8_lossy(&buffer[..len]).to_string();
            Ok(tags_str)
        } else {
            Err(result)
        }
    }
    
    /// 获取当前线程的 TID
    pub fn gettid() -> i64 {
        unsafe {
            sched_client_gettid() as i64
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    
    #[test]
    fn test_gettid() {
        let tid = SchedClient::gettid();
        assert!(tid > 0);
    }
}

