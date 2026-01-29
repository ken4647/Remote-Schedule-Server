#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/resource.h>
#include <sched.h>
#include <errno.h>
#include <pthread.h>

// 👇 包含 cJSON（根据路径调整）
#include "cJSON.h"

#define SOCK_PATH "/tmp/sched_center.sock"
#define BUF_SIZE 4096

// 标记节点结构
typedef struct tag_node {
    char *tag;
    struct tag_node *next;
} tag_node_t;

// 线程标记表结构
typedef struct thread_tags {
    pid_t tid;
    tag_node_t *tags;
    struct thread_tags *next;
} thread_tags_t;

// 全局标记表（使用简单的链表，实际生产环境建议用哈希表）
static thread_tags_t *g_tag_table = NULL;
static pthread_mutex_t g_tag_mutex = PTHREAD_MUTEX_INITIALIZER;

// 查找线程标记条目（不创建）
static thread_tags_t* find_thread_tags(pid_t tid) {
    thread_tags_t *entry = g_tag_table;
    
    while (entry) {
        if (entry->tid == tid) {
            return entry;
        }
        entry = entry->next;
    }
    
    return NULL; // 未找到
}

// 查找或创建线程标记条目
static thread_tags_t* find_or_create_thread_tags(pid_t tid) {
    thread_tags_t *entry = find_thread_tags(tid);
    if (entry) {
        return entry;
    }
    
    // 创建新条目
    entry = malloc(sizeof(thread_tags_t));
    if (!entry) return NULL;
    
    entry->tid = tid;
    entry->tags = NULL;
    entry->next = g_tag_table;
    g_tag_table = entry;
    
    return entry;
}

// 验证 tag 格式：只允许大小写英文字母和下划线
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

// 添加标记
static int add_tag_to_thread(pid_t tid, const char *tag) {
    // 验证 tag 格式
    if (!validate_tag_format(tag)) {
        return -1; // 格式无效
    }
    
    pthread_mutex_lock(&g_tag_mutex);
    
    thread_tags_t *entry = find_or_create_thread_tags(tid);
    if (!entry) {
        pthread_mutex_unlock(&g_tag_mutex);
        return -1;
    }
    
    // 检查标记是否已存在
    tag_node_t *node = entry->tags;
    while (node) {
        if (strcmp(node->tag, tag) == 0) {
            pthread_mutex_unlock(&g_tag_mutex);
            return 0; // 已存在
        }
        node = node->next;
    }
    
    // 添加新标记
    tag_node_t *new_node = malloc(sizeof(tag_node_t));
    if (!new_node) {
        pthread_mutex_unlock(&g_tag_mutex);
        return -1;
    }
    
    new_node->tag = strdup(tag);
    new_node->next = entry->tags;
    entry->tags = new_node;
    
    pthread_mutex_unlock(&g_tag_mutex);
    return 0;
}

// 删除标记
static int remove_tag_from_thread(pid_t tid, const char *tag) {
    pthread_mutex_lock(&g_tag_mutex);
    
    thread_tags_t *entry = find_or_create_thread_tags(tid);
    if (!entry) {
        pthread_mutex_unlock(&g_tag_mutex);
        return -1;
    }
    
    tag_node_t **prev = &entry->tags;
    tag_node_t *node = entry->tags;
    
    while (node) {
        if (strcmp(node->tag, tag) == 0) {
            *prev = node->next;
            free(node->tag);
            free(node);
            pthread_mutex_unlock(&g_tag_mutex);
            return 0;
        }
        prev = &node->next;
        node = node->next;
    }
    
    pthread_mutex_unlock(&g_tag_mutex);
    return -1; // 未找到
}

// 清空标记
static int clear_thread_tags(pid_t tid) {
    pthread_mutex_lock(&g_tag_mutex);
    
    thread_tags_t *entry = find_or_create_thread_tags(tid);
    if (!entry) {
        pthread_mutex_unlock(&g_tag_mutex);
        return -1;
    }
    
    tag_node_t *node = entry->tags;
    while (node) {
        tag_node_t *next = node->next;
        free(node->tag);
        free(node);
        node = next;
    }
    entry->tags = NULL;
    
    pthread_mutex_unlock(&g_tag_mutex);
    return 0;
}

// 继承父线程的标记到子线程
static int inherit_tags_from_parent(pid_t parent_tid, pid_t child_tid) {
    pthread_mutex_lock(&g_tag_mutex);
    
    // 查找父线程的标记条目
    thread_tags_t *parent_entry = find_thread_tags(parent_tid);
    if (!parent_entry || !parent_entry->tags) {
        // 父线程没有标记，无需继承
        pthread_mutex_unlock(&g_tag_mutex);
        return 0;
    }
    
    // 获取子线程的标记条目（如果不存在则创建）
    thread_tags_t *child_entry = find_or_create_thread_tags(child_tid);
    if (!child_entry) {
        pthread_mutex_unlock(&g_tag_mutex);
        return -1;
    }
    
    // 遍历父线程的所有标记，复制到子线程
    tag_node_t *parent_node = parent_entry->tags;
    int inherited_count = 0;
    
    while (parent_node) {
        // 检查子线程是否已有该标记
        tag_node_t *child_node = child_entry->tags;
        int exists = 0;
        while (child_node) {
            if (strcmp(child_node->tag, parent_node->tag) == 0) {
                exists = 1;
                break;
            }
            child_node = child_node->next;
        }
        
        // 如果不存在，则添加
        if (!exists) {
            tag_node_t *new_node = malloc(sizeof(tag_node_t));
            if (new_node) {
                new_node->tag = strdup(parent_node->tag);
                new_node->next = child_entry->tags;
                child_entry->tags = new_node;
                inherited_count++;
            }
        }
        
        parent_node = parent_node->next;
    }
    
    pthread_mutex_unlock(&g_tag_mutex);
    
    if (inherited_count > 0) {
        printf("✅ Inherited %d tag(s) from parent TID %d to child TID %d\n", 
               inherited_count, parent_tid, child_tid);
    }
    
    return 0;
}

// 处理设置调度策略
static void handle_set_scheduler(cJSON *json) {
    cJSON *tid_obj = cJSON_GetObjectItemCaseSensitive(json, "tid");
    cJSON *policy_obj = cJSON_GetObjectItemCaseSensitive(json, "policy");
    
    if (!cJSON_IsNumber(tid_obj) || !cJSON_IsString(policy_obj)) {
        fprintf(stderr, "⚠️ Invalid set_scheduler message format\n");
        return;
    }
    
    pid_t tid = (pid_t)tid_obj->valueint;
    const char *policy_str = policy_obj->valuestring;
    
    int policy;
    struct sched_param param = {0};
    
    if (strcmp(policy_str, "OTHER") == 0) {
        policy = SCHED_OTHER;
        cJSON *nice_obj = cJSON_GetObjectItemCaseSensitive(json, "nice");
        if (cJSON_IsNumber(nice_obj)) {
            // 对于 SCHED_OTHER，使用 setpriority
            if (setpriority(PRIO_PROCESS, tid, nice_obj->valueint) == 0) {
                printf("✅ Set TID %d to SCHED_OTHER (nice=%d)\n", tid, nice_obj->valueint);
            } else {
                fprintf(stderr, "❌ Failed to set TID %d nice: %s\n", tid, strerror(errno));
            }
            return;
        }
    } else if (strcmp(policy_str, "FIFO") == 0) {
        policy = SCHED_FIFO;
    } else if (strcmp(policy_str, "RR") == 0) {
        policy = SCHED_RR;
    } else if (strcmp(policy_str, "DEADLINE") == 0) {
        policy = SCHED_DEADLINE;
        // DEADLINE 需要额外参数，这里简化处理
        fprintf(stderr, "⚠️ SCHED_DEADLINE requires additional parameters (not fully implemented)\n");
        return;
    } else {
        fprintf(stderr, "⚠️ Unknown policy: %s\n", policy_str);
        return;
    }
    
    cJSON *priority_obj = cJSON_GetObjectItemCaseSensitive(json, "priority");
    if (cJSON_IsNumber(priority_obj)) {
        param.sched_priority = priority_obj->valueint;
    } else {
        fprintf(stderr, "⚠️ Missing priority for policy %s\n", policy_str);
        return;
    }
    
    if (sched_setscheduler(tid, policy, &param) == 0) {
        printf("✅ Set TID %d to %s (priority=%d)\n", tid, policy_str, param.sched_priority);
    } else {
        fprintf(stderr, "❌ Failed to set TID %d to %s: %s\n", tid, policy_str, strerror(errno));
    }
}

// 处理添加标记
static void handle_add_tag(cJSON *json) {
    cJSON *tid_obj = cJSON_GetObjectItemCaseSensitive(json, "tid");
    cJSON *tag_obj = cJSON_GetObjectItemCaseSensitive(json, "tag");
    
    if (!cJSON_IsNumber(tid_obj) || !cJSON_IsString(tag_obj)) {
        fprintf(stderr, "⚠️ Invalid add_tag message format\n");
        return;
    }
    
    pid_t tid = (pid_t)tid_obj->valueint;
    const char *tag = tag_obj->valuestring;
    
    if (add_tag_to_thread(tid, tag) == 0) {
        printf("✅ Added tag '%s' to TID %d\n", tag, tid);
    } else {
        fprintf(stderr, "❌ Failed to add tag to TID %d\n", tid);
    }
}

// 处理删除标记
static void handle_remove_tag(cJSON *json) {
    cJSON *tid_obj = cJSON_GetObjectItemCaseSensitive(json, "tid");
    cJSON *tag_obj = cJSON_GetObjectItemCaseSensitive(json, "tag");
    
    if (!cJSON_IsNumber(tid_obj) || !cJSON_IsString(tag_obj)) {
        fprintf(stderr, "⚠️ Invalid remove_tag message format\n");
        return;
    }
    
    pid_t tid = (pid_t)tid_obj->valueint;
    const char *tag = tag_obj->valuestring;
    
    if (remove_tag_from_thread(tid, tag) == 0) {
        printf("✅ Removed tag '%s' from TID %d\n", tag, tid);
    } else {
        fprintf(stderr, "⚠️ Tag '%s' not found for TID %d\n", tag, tid);
    }
}

// 处理清空标记
static void handle_clear_tags(cJSON *json) {
    cJSON *tid_obj = cJSON_GetObjectItemCaseSensitive(json, "tid");
    
    if (!cJSON_IsNumber(tid_obj)) {
        fprintf(stderr, "⚠️ Invalid clear_tags message format\n");
        return;
    }
    
    pid_t tid = (pid_t)tid_obj->valueint;
    
    if (clear_thread_tags(tid) == 0) {
        printf("✅ Cleared all tags for TID %d\n", tid);
    } else {
        fprintf(stderr, "❌ Failed to clear tags for TID %d\n", tid);
    }
}

// 获取线程的所有标记（以逗号分隔）
static char* get_thread_tags_string(pid_t tid) {
    pthread_mutex_lock(&g_tag_mutex);
    
    thread_tags_t *entry = find_thread_tags(tid);
    if (!entry || !entry->tags) {
        pthread_mutex_unlock(&g_tag_mutex);
        return strdup(""); // 没有标记，返回空字符串
    }
    
    // 计算总长度
    size_t total_len = 0;
    tag_node_t *node = entry->tags;
    int count = 0;
    while (node) {
        total_len += strlen(node->tag);
        count++;
        node = node->next;
    }
    
    // 添加逗号和空格（count-1 个）
    total_len += (count > 0) ? (count - 1) : 0;
    total_len += 1; // null terminator
    
    char *result = malloc(total_len);
    if (!result) {
        pthread_mutex_unlock(&g_tag_mutex);
        return NULL;
    }
    
    result[0] = '\0';
    node = entry->tags;
    int first = 1;
    while (node) {
        if (!first) {
            strcat(result, ",");
        }
        strcat(result, node->tag);
        first = 0;
        node = node->next;
    }
    
    pthread_mutex_unlock(&g_tag_mutex);
    return result;
}

// 处理获取标记
static char* handle_get_tags(cJSON *json, int client_fd) {
    cJSON *tid_obj = cJSON_GetObjectItemCaseSensitive(json, "tid");
    
    if (!cJSON_IsNumber(tid_obj)) {
        fprintf(stderr, "⚠️ Invalid get_tags message format\n");
        return NULL;
    }
    
    pid_t tid = (pid_t)tid_obj->valueint;
    
    char *tags_str = get_thread_tags_string(tid);
    if (tags_str) {
        printf("✅ Retrieved tags for TID %d: '%s'\n", tid, tags_str);
    } else {
        fprintf(stderr, "❌ Failed to get tags for TID %d\n", tid);
        tags_str = strdup("");
    }
    
    // 构建响应 JSON
    cJSON *response = cJSON_CreateObject();
    cJSON_AddStringToObject(response, "type", "get_tags_response");
    cJSON_AddStringToObject(response, "tags", tags_str);
    
    char *response_str = cJSON_Print(response);
    cJSON_Delete(response);
    free(tags_str);
    
    return response_str;
}

char* handle_message(const char* msg, int client_fd) {
    printf("Received message: %s\n", msg);

    // 使用 cJSON 解析
    cJSON *json = cJSON_Parse(msg);
    if (json == NULL) {
        const char *error_ptr = cJSON_GetErrorPtr();
        if (error_ptr != NULL) {
            fprintf(stderr, "❌ JSON parse error near: %s\n", error_ptr);
        } else {
            fprintf(stderr, "❌ Failed to parse JSON\n");
        }
        return NULL;
    }

    // 检查 type 字段
    cJSON *type = cJSON_GetObjectItemCaseSensitive(json, "type");
    if (!cJSON_IsString(type)) {
        fprintf(stderr, "⚠️ Missing or invalid 'type' field\n");
        cJSON_Delete(json);
        return NULL;
    }

    const char *type_str = type->valuestring;

    if (strcmp(type_str, "parent_relation") == 0) {
        // 提取 ptid 和 tid
        cJSON *ptid_obj = cJSON_GetObjectItemCaseSensitive(json, "ptid");
        cJSON *tid_obj  = cJSON_GetObjectItemCaseSensitive(json, "tid");

        if (cJSON_IsNumber(ptid_obj) && cJSON_IsNumber(tid_obj)) {
            pid_t ptid = (pid_t)ptid_obj->valueint;
            pid_t tid  = (pid_t)tid_obj->valueint;

            // 继承父线程的标记到子线程
            if (inherit_tags_from_parent(ptid, tid) == 0) {
                printf("✅ Processed parent_relation: parent TID %d -> child TID %d\n", ptid, tid);
            } else {
                fprintf(stderr, "❌ Failed to inherit tags from parent TID %d to child TID %d\n", ptid, tid);
            }
        } else {
            fprintf(stderr, "⚠️ Missing or invalid 'ptid'/'tid' in JSON\n");
        }
    } else if (strcmp(type_str, "set_scheduler") == 0) {
        handle_set_scheduler(json);
    } else if (strcmp(type_str, "add_tag") == 0) {
        handle_add_tag(json);
        // 检查 tag 格式是否有效
        cJSON *tag_obj = cJSON_GetObjectItemCaseSensitive(json, "tag");
        if (tag_obj && cJSON_IsString(tag_obj)) {
            const char *tag = tag_obj->valuestring;
            if (!validate_tag_format(tag)) {
                fprintf(stderr, "❌ Invalid tag format: '%s' (only letters and underscore allowed)\n", tag);
            }
        }
    } else if (strcmp(type_str, "remove_tag") == 0) {
        handle_remove_tag(json);
    } else if (strcmp(type_str, "clear_tags") == 0) {
        handle_clear_tags(json);
    } else if (strcmp(type_str, "get_tags") == 0) {
        char *response = handle_get_tags(json, client_fd);
        cJSON_Delete(json);
        return response;
    } else {
        fprintf(stderr, "⚠️ Unknown message type: %s\n", type_str);
    }

    cJSON_Delete(json);
    return NULL; // 不需要响应
}

int main() {
    unlink(SOCK_PATH);

    int server_fd = socket(AF_UNIX, SOCK_DGRAM, 0);
    if (server_fd < 0) {
        perror("socket");
        exit(1);
    }

    struct sockaddr_un addr = {0};
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, SOCK_PATH, sizeof(addr.sun_path) - 1);

    if (bind(server_fd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        perror("bind");
        close(server_fd);
        exit(1);
    }

    printf("Scheduler center listening on %s (DGRAM)\n", SOCK_PATH);

    while (1) {
        char buffer[BUF_SIZE];
        struct sockaddr_un client_addr;
        socklen_t client_len = sizeof(client_addr);
        
        ssize_t n = recvfrom(server_fd, buffer, sizeof(buffer) - 1, 0,
                             (struct sockaddr*)&client_addr, &client_len);
        if (n > 0) {
            buffer[n] = '\0';
            char *response = handle_message(buffer, -1);
            if (response) {
                // 发送响应
                ssize_t ret = sendto(server_fd, response, strlen(response), 0,
                                   (struct sockaddr*)&client_addr, client_len);
                if (ret < 0) {
                    perror("Failed to send response to client");
                }
                free(response);
            }
        } else if (n < 0) {
            if (errno == EINTR) continue;
            perror("recvfrom");
            break;
        }
    }

    close(server_fd);
    unlink(SOCK_PATH);
    return 0;
}
