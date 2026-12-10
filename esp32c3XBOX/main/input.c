/*
 * input.c - 手柄快照的存放与互斥。
 *
 * 写的一方是 BTstack 事件循环（on_controller_data 回调），读的一方是 ibus
 * 任务，两个任务不同，所以整份结构用自旋锁护住。结构才 32 字节，拷一份的
 * 代价可以忽略，犯不上为了粒度再去拆锁。
 */

#include "input.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static input_t s_snapshot;
static portMUX_TYPE s_lock = portMUX_INITIALIZER_UNLOCKED;

void input_init(void)
{
    portENTER_CRITICAL(&s_lock);
    s_snapshot = (input_t){0};
    portEXIT_CRITICAL(&s_lock);
}

// 只在连上/断开时动连接位，不碰摇杆，避免把其他字段冲掉
void input_set_connected(bool connected)
{
    portENTER_CRITICAL(&s_lock);
    s_snapshot.connected = connected;
    portEXIT_CRITICAL(&s_lock);
}

// 回调拿到的是完整一帧，直接整份覆盖
void input_update(const input_t* src)
{
    portENTER_CRITICAL(&s_lock);
    s_snapshot = *src;
    portEXIT_CRITICAL(&s_lock);
}

// 拷出来慢慢用，不占着锁
void input_get(input_t* dst)
{
    portENTER_CRITICAL(&s_lock);
    *dst = s_snapshot;
    portEXIT_CRITICAL(&s_lock);
}
