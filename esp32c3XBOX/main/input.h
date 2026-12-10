/*
 * input.h - 手柄状态的一份共享副本。
 *
 * 蓝牙那边写，iBus 那边读。这里存的是"控制量"而不是 Bluepad32 的原始字段：
 * 摇杆保持 -512..511 原样，扳机合成一个 grip，按键转成布尔——这样 ibus.c
 * 完全不用碰蓝牙的头文件，以后换手柄库也只改 my_platform.c。
 */
#ifndef __INPUT_H
#define __INPUT_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    bool connected;    // 手柄在线
    bool armed;        // START 按住 = 允许输出油门
    bool dpad_up;      // 十字键上
    bool dpad_down;    // 十字键下
    bool shoulder_l;   // LB
    bool shoulder_r;   // RB
    int32_t steer;     // 右摇杆 X，-512..511
    int32_t throttle;  // 左摇杆 Y，-512..511，前推为正
    int32_t j1;        // 左摇杆 X，-512..511
    int32_t j2;        // 右摇杆 Y，-512..511
    int32_t grip;      // RT - LT，-1023..1023
    uint32_t stamp_ms; // 最后一次更新的时刻，用来判断链路是否超时
} input_t;

void input_init(void);
void input_set_connected(bool connected);
void input_update(const input_t* src);
void input_get(input_t* dst);

#ifdef __cplusplus
}
#endif

#endif // __INPUT_H
