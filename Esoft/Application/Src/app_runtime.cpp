/**
 * @file    app_runtime.cpp
 * @brief   组合根 + 控制任务循环。整个工程的「装配图」在这里。
 *
 * 这个文件只做三件事：
 *   1. 创建队列，把板级实例装配成命令路由；
 *   2. 提供一个控制任务循环，按固定节拍把各层推进一拍；
 *   3. 波形模式下把遥测发出去。
 *
 * 业务逻辑一律不写在这里——它只负责「谁调谁」。
 */

#include "app_runtime.h"

#include <cmath>

#include "app_config.hpp"
#include "board.hpp"
#include "command.hpp"
#include "cmsis_os2.h"
#include "vofa_plot.hpp"

/* ============================ 全局装配 ============================ */
/* 顺序：板级实例（board.cpp）-> 命令路由。
 * 这里只做「谁依赖谁」的接线，不放任何业务逻辑。 */

static osMessageQueueId_t s_cmd_queue = nullptr; /**< 上位机命令队列 */
static CommandRouter s_router;                   /**< 命令行解析 */

/** VOFA+ 通道：t / 正弦 / 余弦，N3 之后换成真实遥控通道。 */
constexpr uint8_t kTelemetryChannels = 3U;
static float s_telemetry[kTelemetryChannels] = {};

/* ============================ 内部函数 ============================ */

/**
 * @brief 发一帧演示波形，确认上位机链路通到哪一步。
 *
 * @param tick 控制拍计数，用来算时间轴
 */
static void SendTelemetry(uint32_t tick)
{
    const float seconds = static_cast<float>(tick * kControlPeriodMs) * 0.001f;

    s_telemetry[0] = seconds;
    s_telemetry[1] = std::sin(seconds);
    s_telemetry[2] = std::cos(seconds);

    Vofa_SendFloats(g_debug_uart, s_telemetry, kTelemetryChannels);
}

/* ============================ 对外入口 ============================ */

/**
 * @brief 创建队列、装配硬件、初始化各层对象。
 *
 * @note 在 `osKernelStart()` 之前调用一次，因此里面不能有任何阻塞等待。
 */
extern "C" void App_Init(void)
{
    s_cmd_queue = osMessageQueueNew(kCmdQueueDepth, sizeof(Uart::Frame), nullptr);

    s_router.Init(s_cmd_queue);
}

/**
 * @brief 控制任务的循环体，固定节拍推进。
 *
 * 顺序有讲究：先收命令再干活，否则本拍刚下发的命令要到下一拍才生效；
 * 串口自愈放在最前面，尽量早地把掉线的接收重新挂上。
 */
extern "C" void App_ControlTaskLoop(void)
{
    uint32_t wake_tick = osKernelGetTickCount();
    uint32_t tick = 0U;

    for (;;)
    {
        for (Uart* port : g_uarts)
        {
            port->RxService();
        }

        s_router.Poll();

        wake_tick += kControlPeriodMs;
        osDelayUntil(wake_tick);
        ++tick;
    }
}
