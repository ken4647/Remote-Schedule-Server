// 文件名: pthread_example.c
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>

// 线程函数：接收一个 void* 参数，返回 void*
void* thread_function(void* arg) {
    int thread_id = *(int*)arg;
    printf("Hello from thread %d (TID: %lu)\n", thread_id, pthread_self());
    
    // 模拟工作
    sleep(2);
    
    printf("Thread %d is exiting.\n", thread_id);
    int* result = malloc(sizeof(int));
    *result = thread_id * 100;
    return (void*)result;  // 返回动态分配的值（避免返回局部变量地址）
}

int main() {
    const int NUM_THREADS = 3;
    pthread_t threads[NUM_THREADS];
    int thread_ids[NUM_THREADS];
    void* thread_results[NUM_THREADS];


    // 创建多个线程
    for (int i = 0; i < NUM_THREADS; i++) {
        thread_ids[i] = i + 1;
        int ret = pthread_create(
            &threads[i],          // 输出：新线程的 ID
            NULL,                 // 默认属性（joinable, default stack size）
            thread_function,      // 线程入口函数
            &thread_ids[i]        // 传给线程函数的参数
        );

        if (ret != 0) {
            fprintf(stderr, "Error: pthread_create failed with code %d\n", ret);
            exit(EXIT_FAILURE);
        }
        printf("Created thread %d (pthread_t: %lu)\n", i + 1, threads[i]);
    }

    // 等待所有线程结束并获取返回值
    for (int i = 0; i < NUM_THREADS; i++) {
        int ret = pthread_join(threads[i], &thread_results[i]);
        if (ret != 0) {
            fprintf(stderr, "Error: pthread_join failed with code %d\n", ret);
            continue;
        }
        int result = *(int*)thread_results[i];
        printf("Main: Thread %d returned %d\n", i + 1, result);
        free(thread_results[i]);  // 释放线程中 malloc 的内存
    }

    printf("All threads completed. Main thread exiting.\n");
    return 0;
}