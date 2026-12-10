/*
 * ibus.h - 把控制量拼成 iBus 帧，从串口发出去。
 */
#ifndef __IBUS_H
#define __IBUS_H

#ifdef __cplusplus
extern "C" {
#endif

void ibus_init(void);  // 配 UART1（TX）和板载状态灯
void ibus_start(void); // 起发送任务，143 Hz

#ifdef __cplusplus
}
#endif

#endif // __IBUS_H
