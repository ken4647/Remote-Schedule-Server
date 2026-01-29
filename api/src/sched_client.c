#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/syscall.h>
#include <errno.h>
#include <ctype.h>
#include "cJSON.h"
#include "sched_client.h"

#define SOCK_PATH "/tmp/sched_center.sock"
#define BUF_SIZE 4096

/**
 * @brief 验证 tag 格式：只允许大小写英文字母和下划线
 */
static int validate_tag_format(const char *tag) {
    if (!tag) return 0;
    
    for (const char *p = tag; *p != '\0'; p++) {
        if (!((*p >= 'a' && *p <= 'z') || 
              (*p >= 'A' && *p <= 'Z') || 
              (*p == '_'))) {
            return 0; // 无效字符
        }
    }
    return 1; // 格式正确
}

/**
 * @brief 获取当前线程 TID
 */
pid_t sched_client_gettid(void) {
    return syscall(SYS_gettid);
}

/**
 * @brief 发送 JSON 消息到调度服务器
 */
static int send_message_to_server(const char *json_str) {
    int sock = socket(AF_UNIX, SOCK_DGRAM, 0);
    if (sock < 0) {
        return -1;
    }

    struct sockaddr_un addr = { .sun_family = AF_UNIX };
    strncpy(addr.sun_path, SOCK_PATH, sizeof(addr.sun_path) - 1);

    size_t len = strlen(json_str);
    ssize_t n = sendto(sock, json_str, len, 0, (struct sockaddr*)&addr, sizeof(addr));
    
    close(sock);
    return (n == (ssize_t)len) ? 0 : -1;
}

int sched_client_set_policy(pid_t tid, int policy, int priority, int nice) {
    if (tid == 0) {
        tid = sched_client_gettid();
    }

    cJSON *json = cJSON_CreateObject();
    if (!json) {
        return -1;
    }

    cJSON_AddStringToObject(json, "type", "set_scheduler");
    cJSON_AddNumberToObject(json, "tid", tid);

    // 根据策略设置参数
    const char *policy_str = NULL;
    switch (policy) {
        case SCHED_OTHER:
            policy_str = "OTHER";
            cJSON_AddNumberToObject(json, "nice", nice);
            break;
        case SCHED_FIFO:
            policy_str = "FIFO";
            cJSON_AddNumberToObject(json, "priority", priority);
            break;
        case SCHED_RR:
            policy_str = "RR";
            cJSON_AddNumberToObject(json, "priority", priority);
            break;
        case SCHED_DEADLINE:
            policy_str = "DEADLINE";
            cJSON_AddNumberToObject(json, "priority", priority);
            break;
        default:
            cJSON_Delete(json);
            errno = EINVAL;
            return -1;
    }

    cJSON_AddStringToObject(json, "policy", policy_str);

    char *json_str = cJSON_Print(json);
    if (!json_str) {
        cJSON_Delete(json);
        return -1;
    }

    int ret = send_message_to_server(json_str);
    free(json_str);
    cJSON_Delete(json);

    return ret;
}

int sched_client_add_tag(pid_t tid, const char *tag) {
    if (!tag || strlen(tag) == 0) {
        errno = EINVAL;
        return -1;
    }
    
    // 验证 tag 格式：只允许大小写英文字母和下划线
    if (!validate_tag_format(tag)) {
        errno = EINVAL;
        return -1;
    }

    if (tid == 0) {
        tid = sched_client_gettid();
    }

    cJSON *json = cJSON_CreateObject();
    if (!json) {
        return -1;
    }

    cJSON_AddStringToObject(json, "type", "add_tag");
    cJSON_AddNumberToObject(json, "tid", tid);
    cJSON_AddStringToObject(json, "tag", tag);

    char *json_str = cJSON_Print(json);
    if (!json_str) {
        cJSON_Delete(json);
        return -1;
    }

    int ret = send_message_to_server(json_str);
    free(json_str);
    cJSON_Delete(json);

    return ret;
}

int sched_client_remove_tag(pid_t tid, const char *tag) {
    if (!tag || strlen(tag) == 0) {
        errno = EINVAL;
        return -1;
    }

    if (tid == 0) {
        tid = sched_client_gettid();
    }

    cJSON *json = cJSON_CreateObject();
    if (!json) {
        return -1;
    }

    cJSON_AddStringToObject(json, "type", "remove_tag");
    cJSON_AddNumberToObject(json, "tid", tid);
    cJSON_AddStringToObject(json, "tag", tag);

    char *json_str = cJSON_Print(json);
    if (!json_str) {
        cJSON_Delete(json);
        return -1;
    }

    int ret = send_message_to_server(json_str);
    free(json_str);
    cJSON_Delete(json);

    return ret;
}

int sched_client_clear_tags(pid_t tid) {
    if (tid == 0) {
        tid = sched_client_gettid();
    }

    cJSON *json = cJSON_CreateObject();
    if (!json) {
        return -1;
    }

    cJSON_AddStringToObject(json, "type", "clear_tags");
    cJSON_AddNumberToObject(json, "tid", tid);

    char *json_str = cJSON_Print(json);
    if (!json_str) {
        cJSON_Delete(json);
        return -1;
    }

    int ret = send_message_to_server(json_str);
    free(json_str);
    cJSON_Delete(json);

    return ret;
}

/**
 * @brief 发送请求并接收响应（用于 get_tags）
 */
static int send_and_receive(const char *json_str, char *response, size_t response_size) {
    int sock = socket(AF_UNIX, SOCK_DGRAM, 0);
    if (sock < 0) {
        return -1;
    }

    struct sockaddr_un addr = { .sun_family = AF_UNIX };
    strncpy(addr.sun_path, SOCK_PATH, sizeof(addr.sun_path) - 1);

    // 发送请求
    size_t len = strlen(json_str);
    ssize_t n = sendto(sock, json_str, len, 0, (struct sockaddr*)&addr, sizeof(addr));
    if (n != (ssize_t)len) {
        close(sock);
        return -1;
    }

    // 接收响应
    struct sockaddr_un from_addr;
    socklen_t from_len = sizeof(from_addr);
    ssize_t received = recvfrom(sock, response, response_size - 1, 0,
                                (struct sockaddr*)&from_addr, &from_len);
    
    close(sock);
    
    if (received > 0) {
        response[received] = '\0';
        return 0;
    }
    
    return -1;
}

int sched_client_get_tags(pid_t tid, char *buffer, size_t buffer_size) {
    if (!buffer || buffer_size == 0) {
        errno = EINVAL;
        return -1;
    }
    
    buffer[0] = '\0'; // 初始化为空字符串

    if (tid == 0) {
        tid = sched_client_gettid();
    }

    cJSON *json = cJSON_CreateObject();
    if (!json) {
        return -1;
    }

    cJSON_AddStringToObject(json, "type", "get_tags");
    cJSON_AddNumberToObject(json, "tid", tid);

    char *json_str = cJSON_Print(json);
    if (!json_str) {
        cJSON_Delete(json);
        return -1;
    }

    char response[BUF_SIZE];
    int ret = send_and_receive(json_str, response, sizeof(response));
    free(json_str);
    cJSON_Delete(json);

    if (ret == 0) {
        // 解析响应
        cJSON *resp_json = cJSON_Parse(response);
        if (resp_json) {
            cJSON *tags_obj = cJSON_GetObjectItemCaseSensitive(resp_json, "tags");
            if (cJSON_IsString(tags_obj)) {
                const char *tags_str = tags_obj->valuestring;
                size_t tags_len = strlen(tags_str);
                if (tags_len < buffer_size) {
                    strncpy(buffer, tags_str, buffer_size - 1);
                    buffer[buffer_size - 1] = '\0';
                    ret = 0;
                } else {
                    errno = ENOBUFS;
                    ret = -1;
                }
            } else {
                // 没有标记，返回空字符串
                buffer[0] = '\0';
                ret = 0;
            }
            cJSON_Delete(resp_json);
        } else {
            ret = -1;
        }
    }

    return ret;
}

