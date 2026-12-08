/**
 * @file    board.cpp
 * @brief   板级实例的定义与初始化。全工程唯一碰 CubeMX 外设头的地方。
 *
 * 这个文件是数据表，不是逻辑：只有对象定义、标定常量和 Init 转发，
 * 没有分支、没有状态机、没有算法。
 */

#include "board.hpp"

#include "usart.h"

/* ============================ 板级标定 ============================ */

/**
 * 调试口波特率。921600 是按 1 kHz 发 8 通道 float 算的：
 * 一帧 36 字节、每秒 36 kB，115200 只有 11.5 kB 装不下，921600 有 92 kB。
 */
constexpr uint32_t kDebugBaud = 921600U;

//串口
Uart g_debug_uart{&huart4}; /**< UART4，PC10 / PC11，接电脑，TTL 直连 */

Uart* const g_uarts[kUartCount] = {&g_debug_uart};








/**
 * @brief 串口空闲/收满回调，转发给对应的那一路实例。
 *
 * @param huart 触发回调的串口句柄
 * @param Size  本次收到的字节数
 */
extern "C" void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef* huart, uint16_t Size)
{
    for (Uart* port : g_uarts)
    {
        if (port->Handle() == huart)
        {
            port->OnRxEvent(Size);
        }
    }
}
