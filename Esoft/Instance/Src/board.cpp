/**
 * @file    board.cpp
 * @brief   板级实例的定义与初始化。
 */

#include "board.hpp"

#include "usart.h"

/* 921600 下一拍大约 92 字节，留 512 字节够协程偶发卡顿 */
static uint8_t s_debug_rx[512];

Uart g_debug_uart(&huart4, s_debug_rx, sizeof(s_debug_rx));

void Board_Init(void)
{
    g_debug_uart.Start();
}
