/**
 * @file demo.cpp
 * @brief C++ 语言示例程序
 * 
 * 编译方法：
 *   g++ -o demo demo.cpp -I../../api/inc -L../../build -lsched_client -lpthread
 * 
 * 运行前需要先启动 schedule_server：
 *   ../../build/sserver
 */

#include <iostream>
#include <thread>
#include <vector>
#include <chrono>
#include <cstring>
#include <sched.h>
#include "sched_client.h"

void worker_thread(int thread_id) {
    pid_t tid = sched_client_gettid();
    
    std::cout << "[Thread " << thread_id << "] TID = " << tid << std::endl;
    
    // 添加标记
    if (sched_client_add_tag(0, "worker_thread") == 0) {
        std::cout << "[Thread " << thread_id << "] Added tag 'worker_thread'" << std::endl;
    }
    
    if (sched_client_add_tag(0, "cpp_thread") == 0) {
        std::cout << "[Thread " << thread_id << "] Added tag 'cpp_thread'" << std::endl;
    }
    
    // 根据线程 ID 设置不同的调度策略
    if (thread_id == 1) {
        // 第一个线程设置为 SCHED_RR
        if (sched_client_set_policy(0, SCHED_RR, 60, 0) == 0) {
            std::cout << "[Thread " << thread_id << "] Set to SCHED_RR with priority 60" << std::endl;
        } else {
            std::cerr << "[Thread " << thread_id << "] Failed to set SCHED_RR" << std::endl;
        }
    } else if (thread_id == 2) {
        // 第二个线程设置为 SCHED_OTHER with nice value
        if (sched_client_set_policy(0, SCHED_OTHER, 0, -5) == 0) {
            std::cout << "[Thread " << thread_id << "] Set to SCHED_OTHER with nice -5" << std::endl;
        } else {
            std::cerr << "[Thread " << thread_id << "] Failed to set SCHED_OTHER" << std::endl;
        }
    }
    
    // 模拟工作
    std::this_thread::sleep_for(std::chrono::seconds(2));
    
    // 删除一个标记
    if (sched_client_remove_tag(0, "cpp_thread") == 0) {
        std::cout << "[Thread " << thread_id << "] Removed tag 'cpp_thread'" << std::endl;
    }
}

int main() {
    std::cout << "=== C++ Demo: Sched Client ===" << std::endl;
    std::cout << "Make sure schedule_server is running!" << std::endl << std::endl;
    
    // 主线程操作
    pid_t main_tid = sched_client_gettid();
    std::cout << "[Main] TID = " << main_tid << std::endl;
    
    if (sched_client_add_tag(0, "main_thread") == 0) {
        std::cout << "[Main] Added tag 'main_thread'" << std::endl;
    }
    
    if (sched_client_add_tag(0, "cpp_main") == 0) {
        std::cout << "[Main] Added tag 'cpp_main'" << std::endl;
    }
    
    // 创建几个工作线程
    std::vector<std::thread> threads;
    
    for (int i = 1; i <= 3; i++) {
        threads.emplace_back(worker_thread, i);
    }
    
    // 等待所有线程完成
    for (auto& t : threads) {
        t.join();
    }
    
    // 清空主线程的标记
    if (sched_client_clear_tags(0) == 0) {
        std::cout << "[Main] Cleared all tags" << std::endl;
    }
    
    std::cout << std::endl << "=== Demo completed ===" << std::endl;
    return 0;
}

