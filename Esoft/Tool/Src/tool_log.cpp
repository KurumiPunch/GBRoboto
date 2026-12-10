/**
 * @file    tool_log.cpp
 * @brief   文本调试输出的格式化与发送。
 */

#include "tool_log.hpp"

#include <cstdarg>
#include <cstdio>

/** 输出目标。 */
static Uart* s_uart = nullptr;

/** 格式化缓冲，长度与串口单帧上限一致，超长会被截断。 */
static char s_buf[kUartTxBytes];

void Log_Bind(Uart* uart)
{
    s_uart = uart;
}

void Log_Printf(const char* fmt, ...)
{
    if (s_uart == nullptr)
    {
        return;
    }

    va_list args;
    va_start(args, fmt);
    const int len = std::vsnprintf(s_buf, sizeof(s_buf), fmt, args);
    va_end(args);

    if (len <= 0)
    {
        return;
    }

    const uint16_t size = static_cast<uint16_t>((len < static_cast<int>(sizeof(s_buf))) ? len : (sizeof(s_buf) - 1U));

    s_uart->Send(reinterpret_cast<const uint8_t*>(s_buf), size);
}
