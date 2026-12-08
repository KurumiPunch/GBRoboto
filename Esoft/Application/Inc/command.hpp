/**
 * @file    command.hpp
 * @brief   上位机命令行：串口收到的字节流拼成一行，按行分发。
 *
 * 调试口上发的是人敲的文本，不是二进制帧，所以这里负责把 Uart 切出来的
 * 一帧一帧拼回整行（一行可能跨好几帧），再决定怎么处理。
 * 命令只有两条：PING 看看链路通不通，MODE 切文本 / 波形输出。
 */

#ifndef __COMMAND_HPP
#define __COMMAND_HPP

#include <cstdint>

#include "app_config.hpp"
#include "bsp_uart.hpp"
#include "cmsis_os2.h"

/**
 * @brief 命令队列的消费者。
 */
class CommandRouter
{
public:
    /**
     * @brief 绑定命令队列。
     * @param rx_queue 由 App_Init() 创建，元素类型是 Uart::Frame
     */
    void Init(osMessageQueueId_t rx_queue);

    /**
     * @brief 把命令队列抽干，拆出来的整行逐条执行。
     * @note 每拍调用一次，一次抽干，保证同拍内的多条命令按到达顺序生效。
     */
    void Poll(void);

    /** @brief 当前是不是波形模式。 */
    bool WaveMode(void) const { return wave_; }

private:
    /**
     * @brief 执行一行命令。
     * @param line 以 0 结尾的一行，前后空白已去掉
     */
    void HandleLine(const char* line);

    osMessageQueueId_t rx_queue_ = nullptr; /**< 命令队列，元素为 Uart::Frame */
    char line_[kLineMax] = {};              /**< 正在拼的这一行 */
    uint8_t line_len_ = 0U;                 /**< 已拼到的位置 */
    bool wave_ = false;                     /**< 波形模式开关，默认关 */
};

#endif  // __COMMAND_HPP
