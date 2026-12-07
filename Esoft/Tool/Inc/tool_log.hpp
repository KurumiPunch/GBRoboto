/**
 * @file    tool_log.hpp
 * @brief   调试口上的文本输出。整个删掉不影响任何业务逻辑。
 */

#ifndef __TOOL_LOG_HPP
#define __TOOL_LOG_HPP

#include "bsp_uart.hpp"

/**
 * @brief 指定文本输出走哪一路串口。
 * @note 不绑就什么都不输出，不会崩。
 */
void Log_Bind(Uart* uart);

/**
 * @brief 格式化输出，一行不超过 kUartTxBytes。
 * @note 串口正忙时这一句丢掉。日志丢一句无所谓，堵住控制环才是事故。
 */
void Log_Printf(const char* fmt, ...);

#endif // __TOOL_LOG_HPP
