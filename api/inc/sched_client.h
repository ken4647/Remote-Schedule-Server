#ifndef SCHED_CLIENT_H
#define SCHED_CLIENT_H

#include <sys/types.h>
#include <sched.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 设置线程调度策略
 * 
 * @param tid 线程 ID（0 表示当前线程）
 * @param policy 调度策略：SCHED_OTHER, SCHED_FIFO, SCHED_RR, SCHED_DEADLINE
 * @param priority 优先级（用于 FIFO/RR/DEADLINE，范围通常 1-99）
 * @param nice nice 值（用于 SCHED_OTHER，范围 -20 到 19）
 * @return 0 成功，-1 失败（errno 设置）
 * 
 * 注意：对于 SCHED_OTHER，使用 nice 参数；对于其他策略，使用 priority 参数
 */
int sched_client_set_policy(pid_t tid, int policy, int priority, int nice);

/**
 * @brief 为线程添加标记
 * 
 * @param tid 线程 ID（0 表示当前线程）
 * @param tag 标记字符串（不能为空）
 * @return 0 成功，-1 失败
 */
int sched_client_add_tag(pid_t tid, const char *tag);

/**
 * @brief 删除线程的指定标记
 * 
 * @param tid 线程 ID（0 表示当前线程）
 * @param tag 要删除的标记字符串
 * @return 0 成功，-1 失败（标记不存在也返回 -1）
 */
int sched_client_remove_tag(pid_t tid, const char *tag);

/**
 * @brief 清空线程的所有标记
 * 
 * @param tid 线程 ID（0 表示当前线程）
 * @return 0 成功，-1 失败
 */
int sched_client_clear_tags(pid_t tid);

/**
 * @brief 获取线程的所有标记
 * 
 * @param tid 线程 ID（0 表示当前线程）
 * @param buffer 输出缓冲区
 * @param buffer_size 缓冲区大小
 * @return 0 成功，-1 失败。标记以逗号分隔存储在 buffer 中
 * 
 * 注意：如果线程没有标记，buffer 将包含空字符串
 */
int sched_client_get_tags(pid_t tid, char *buffer, size_t buffer_size);

/**
 * @brief 获取当前线程的 TID
 * 
 * @return 当前线程的 TID
 */
pid_t sched_client_gettid(void);

#ifdef __cplusplus
}
#endif

#endif // SCHED_CLIENT_H

