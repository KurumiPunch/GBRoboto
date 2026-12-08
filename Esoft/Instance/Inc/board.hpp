/**
 * @file    board.hpp
 * @brief   板级实例的对外声明：谁存在、叫什么，全工程从这里取。
 *
 * 这是唯一一个会把 cmsis_os2.h 和所有 BSP 头一起拉起来的应用层头。
 * 只有装配处（app_runtime.cpp）和中断分发处（board.cpp）需要它，
 * 底盘、云台这些模块别 include 这里，直接拿实例做参数传进去。
 */

#ifndef __BOARD_HPP
#define __BOARD_HPP

#include <cstdint>

#include "bsp_uart.hpp"
#include "cmsis_os2.h"

/** 板上已经接出来的串口数，也是 g_uarts 数组的长度。 */
constexpr uint8_t kUartCount = 1U;

extern Uart g_debug_uart; /**< UART4，接电脑，921600 */

/** 按 kUartCount 索引，中断分发靠它找实例。 */
extern Uart* const g_uarts[kUartCount];

/**
 * @brief 打开所有外设并绑定接收队列。
 *
 * @param cmd_queue 上位机命令队列，元素类型为 Uart::Frame
 * @note 在 osKernelStart() 之前调用，里面不能有阻塞等待。
 */
void Board_Init(osMessageQueueId_t cmd_queue);

#endif  // __BOARD_HPP
