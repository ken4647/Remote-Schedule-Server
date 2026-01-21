#define _GNU_SOURCE
#include <dlfcn.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/syscall.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#include "cJSON.h"

#define SOCK_PATH "/tmp/sched_center.sock"

static int (*real_pthread_create)(pthread_t*, const pthread_attr_t*, void* (*)(void*), void*) = NULL;

void init_hook() {
    real_pthread_create = dlsym(RTLD_NEXT, "pthread_create");
}

pid_t gettid(void) {
    return syscall(SYS_gettid);
}

typedef void* (*thread_func_t)(void*);
typedef struct hook_thread_arg{
    int ptid;
    // child thread executing
    thread_func_t func;
    void* arg;
} hook_thread_arg;

static void send_to_scheduler(const char* msg) {
    int sock = socket(AF_UNIX, SOCK_STREAM, 0);
    if (sock < 0) return;

    struct sockaddr_un addr = { .sun_family = AF_UNIX };
    strncpy(addr.sun_path, SOCK_PATH, sizeof(addr.sun_path)-1);

    if (connect(sock, (struct sockaddr*)&addr, sizeof(addr)) == 0) {
        ssize_t n = write(sock, msg, strlen(msg));
        if (n < 0) {
            perror("write to scheduler failed");
        } else if ((size_t)n != strlen(msg)) {
            fprintf(stderr, "partial write\n");
        }
    }
    close(sock);
}

void send_parent_relation_message_cjson(int ptid, int tid) {
    char json_str[256];
    cJSON* root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "type", "parent_relation");
    cJSON_AddNumberToObject(root, "ptid", ptid);
    cJSON_AddNumberToObject(root, "tid", tid);

    if (cJSON_PrintPreallocated(root, json_str, sizeof(json_str), 0)) {
        send_to_scheduler(json_str);
    } else {
        fprintf(stderr, "JSON too large for buffer\n");
    }

    cJSON_Delete(root);
}

void* hook_thread_func(void* arg) {
    hook_thread_arg* hook_arg = (hook_thread_arg*)arg;
    int tid = gettid();
    int ptid = hook_arg->ptid;
    thread_func_t entry = hook_arg->func;
    void* carg = hook_arg->arg;
    free(hook_arg);

    send_parent_relation_message_cjson(ptid, tid);

    return entry(carg);
}

int pthread_create(pthread_t* thread, const pthread_attr_t* attr,
                   void* (*start_routine)(void*), void* arg) {

    if (!real_pthread_create) init_hook();

    hook_thread_arg* hook_arg = malloc(sizeof(hook_thread_arg));
    hook_arg->ptid = gettid();
    hook_arg->func = start_routine;
    hook_arg->arg = arg;

    int ret = real_pthread_create(thread, attr, hook_thread_func, (void*)hook_arg);
    if(ret != 0){
        printf("pthread_create failed! ret = %d\n", ret);
        free(hook_arg);
    }

    return ret;
}