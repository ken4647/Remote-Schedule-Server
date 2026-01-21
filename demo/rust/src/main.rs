/**
 * Rust 示例程序
 * 
 * 编译和运行：
 *   cd demo/rust
 *   cargo build --release
 *   LD_LIBRARY_PATH=../../build cargo run --release
 * 
 * 运行前需要先启动 schedule_server：
 *   ../../build/sserver
 */

use std::thread;
use std::time::Duration;
use sched_client::{SchedClient, SCHED_FIFO, SCHED_OTHER};

fn worker_thread(thread_id: i32) {
    let tid = SchedClient::gettid();
    println!("[Thread {}] TID = {}", thread_id, tid);
    
    // 添加标记
    if SchedClient::add_tag(0, "worker_thread").is_ok() {
        println!("[Thread {}] Added tag 'worker_thread'", thread_id);
    }
    
    if SchedClient::add_tag(0, "rust_thread").is_ok() {
        println!("[Thread {}] Added tag 'rust_thread'", thread_id);
    }
    
    // 根据线程 ID 设置不同的调度策略
    if thread_id == 1 {
        // 第一个线程设置为 SCHED_FIFO
        match SchedClient::set_policy(0, SCHED_FIFO, 80, 0) {
            Ok(_) => println!("[Thread {}] Set to SCHED_FIFO with priority 80", thread_id),
            Err(e) => println!("[Thread {}] Failed to set SCHED_FIFO: {}", thread_id, e),
        }
    } else if thread_id == 2 {
        // 第二个线程设置为 SCHED_OTHER with nice value
        match SchedClient::set_policy(0, SCHED_OTHER, 0, -20) {
            Ok(_) => println!("[Thread {}] Set to SCHED_OTHER with nice -20", thread_id),
            Err(e) => println!("[Thread {}] Failed to set SCHED_OTHER: {}", thread_id, e),
        }
    }
    
    // 模拟工作
    thread::sleep(Duration::from_secs(2));
    
    // 删除一个标记
    if SchedClient::remove_tag(0, "rust_thread").is_ok() {
        println!("[Thread {}] Removed tag 'rust_thread'", thread_id);
    }
}

fn main() {
    println!("=== Rust Demo: Sched Client ===");
    println!("Make sure schedule_server is running!\n");
    
    // 主线程操作
    let main_tid = SchedClient::gettid();
    println!("[Main] TID = {}", main_tid);
    
    if SchedClient::add_tag(0, "main_thread").is_ok() {
        println!("[Main] Added tag 'main_thread'");
    }
    
    if SchedClient::add_tag(0, "rust_main").is_ok() {
        println!("[Main] Added tag 'rust_main'");
    }
    
    // 创建几个工作线程
    let mut handles = vec![];
    
    for i in 1..=3 {
        let handle = thread::spawn(move || {
            worker_thread(i);
        });
        handles.push(handle);
    }
    
    // 等待所有线程完成
    for handle in handles {
        handle.join().unwrap();
    }
    
    // 清空主线程的标记
    if SchedClient::clear_tags(0).is_ok() {
        println!("[Main] Cleared all tags");
    }
    
    println!("\n=== Demo completed ===");
}

