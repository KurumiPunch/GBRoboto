/**
 * @file    app_main.cpp
 * @brief   业务入口。N2 只把上位机口跑通，后面的模块依次挂进来。
 */

#include "app_main.h"

#include "board.hpp"
#include "tool_log.hpp"
#include "vofa_plot.hpp"

#include <cmath>
#include <cstring>

#include "cmsis_os.h"

/** 一行命令最多多少字节，超了就整行丢掉。 */
constexpr uint8_t kLineBytes = 24U;

/** 波形演示的周期，10 拍发一帧，对上 100 Hz。 */
constexpr uint32_t kWavePeriod = 10U;

static char s_line[kLineBytes];
static uint8_t s_line_len = 0U;
static bool s_wave = false;
static uint32_t s_loop = 0U;

/**
 * @brief 从串口读到一行完整的命令就返回 true。
 * @note 行尾收到 \r 或 \n 都算结束，同时支持两种换行。
 */
static bool PollLine(void)
{
    uint8_t ch;

    while (g_debug_uart.Read(&ch, 1U) == 1U)
    {
        if ((ch == '\r') || (ch == '\n'))
        {
            s_line[s_line_len] = '\0';

            const bool complete = (s_line_len > 0U);
            s_line_len = 0U;

            if (complete)
            {
                return true;
            }

            continue;
        }

        if (s_line_len < (kLineBytes - 1U))
        {
            s_line[s_line_len] = static_cast<char>(ch);
            s_line_len++;
        }
        else
        {
            s_line_len = 0U; /* 半行废数据，整行扔了免得拼出错命令 */
        }
    }

    return false;
}

void AppInit(void)
{
    Board_Init();
    Log_Bind(&g_debug_uart);
    Log_Printf("boot ok\r\n");
}

void AppLoop(void)
{
    if (PollLine())
    {
        if (std::strcmp(s_line, "PING") == 0)
        {
            Log_Printf("PONG\r\n");
        }
        else if (std::strcmp(s_line, "MODE text") == 0)
        {
            s_wave = false;
            Log_Printf("TEXT\r\n");
        }
        else if (std::strcmp(s_line, "MODE wave") == 0)
        {
            s_wave = true;
        }
        else
        {
            Log_Printf("ERR %s\r\n", s_line);
        }
    }

    /* 波形模式：给 VOFA+ 喂三路，t / sin / cos，先证明这条链路是通的 */
    if (s_wave && ((s_loop % kWavePeriod) == 0U))
    {
        const float t = static_cast<float>(s_loop) * 0.001f;
        const float ch[3] = {t, std::sin(t * 6.28318f), std::cos(t * 6.28318f)};

        Vofa_SendFloats(g_debug_uart, ch, 3U);
    }

    s_loop++;
    osDelay(1);
}
