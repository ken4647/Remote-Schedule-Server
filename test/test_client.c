/**
 * @file test_client.c
 * @brief 测试 sched_client 库的示例程序
 * 
 * 编译方法：
 *   gcc -o test_client test_client.c -I../api/inc -L../build -lsched_client -lpthread
 * 
 * 运行前需要先启动 schedule_server：
 *   ../build/sserver
 */

#define _GNU_SOURCE
#include <stdio.h>
#include <unistd.h>
#include <sched.h>
#include <pthread.h>
#include "sched_client.h"

void* thread_func(void *arg) {
    int thread_id = *(int*)arg;
    pid_t tid = sched_client_gettid();
    
    printf("Thread %d: TID = %d\n", thread_id, tid);
    
    // 测试添加标记
    if (sched_client_add_tag(0, "worker_thread") == 0) {
        printf("Thread %d: Added tag 'worker_thread'\n", thread_id);
    }
    
    if (sched_client_add_tag(0, "high_priority") == 0) {
        printf("Thread %d: Added tag 'high_priority'\n", thread_id);
    }
    
    // 测试设置调度策略
    if (thread_id == 1) {
        // 第一个线程设置为 SCHED_FIFO
        if (sched_client_set_policy(0, SCHED_FIFO, 50, 0) == 0) {
            printf("Thread %d: Set to SCHED_FIFO with priority 50\n", thread_id);
        } else {
            perror("Failed to set SCHED_FIFO");
        }
    } else if (thread_id == 2) {
        // 第二个线程设置为 SCHED_OTHER with nice value
        if (sched_client_set_policy(0, SCHED_OTHER, 0, -10) == 0) {
            printf("Thread %d: Set to SCHED_OTHER with nice -10\n", thread_id);
        } else {
            perror("Failed to set SCHED_OTHER");
        }
    }
    
    // 模拟工作
    sleep(2);
    
    // 测试删除标记
    if (sched_client_remove_tag(0, "high_priority") == 0) {
        printf("Thread %d: Removed tag 'high_priority'\n", thread_id);
    }
    
    // 测试清空标记
    if (thread_id == 2) {
        if (sched_client_clear_tags(0) == 0) {
            printf("Thread %d: Cleared all tags\n", thread_id);
        }
    }
    
    return NULL;
}

int main() {
    printf("=== Sched Client Test ===\n");
    printf("Make sure schedule_server is running!\n\n");
    
    // 测试主线程的标记操作
    printf("Main thread: TID = %d\n", sched_client_gettid());
    
    if (sched_client_add_tag(0, "main_thread") == 0) {
        printf("Main thread: Added tag 'main_thread'\n");
    }
    
    // 创建几个测试线程
    pthread_t threads[3];
    int thread_ids[3] = {1, 2, 3};
    
    for (int i = 0; i < 3; i++) {
        if (pthread_create(&threads[i], NULL, thread_func, &thread_ids[i]) != 0) {
            perror("pthread_create");
            return 1;
        }
    }
    
    // 等待所有线程完成
    for (int i = 0; i < 3; i++) {
        pthread_join(threads[i], NULL);
    }
    
    printf("\n=== Test completed ===\n");
    return 0;
}

