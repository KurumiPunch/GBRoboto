/**
 * @file    vofa_plot.cpp
 * @brief   组 JustFloat 帧：4 字节小端 float × N，再接 00 00 80 7F。
 */

#include "vofa_plot.hpp"

#include <cstring>

#include "bsp_uart.hpp"

namespace
{

/** JustFloat 的帧尾，值恰好是正无穷，VOFA+ 靠它切帧。 */
constexpr uint8_t kFrameTail[4] = {0x00U, 0x00U, 0x80U, 0x7FU};

}  // namespace

/**
 * @brief 发一帧波形。
 *
 * @param port   发到哪一路串口
 * @param values 各通道的值
 * @param count  通道数
 */
void Vofa_SendFloats(Uart& port, const float* values, uint8_t count)
{
    if (values == nullptr)
    {
        return;
    }

    if (count > kVofaMaxChannels)
    {
        count = kVofaMaxChannels;
    }

    uint8_t frame[kVofaMaxChannels * sizeof(float) + sizeof(kFrameTail)] = {};

    std::memcpy(frame, values, static_cast<std::size_t>(count) * sizeof(float));
    std::memcpy(&frame[count * sizeof(float)], kFrameTail, sizeof(kFrameTail));

    port.Send(frame, static_cast<uint16_t>(count * sizeof(float) + sizeof(kFrameTail)));
}
