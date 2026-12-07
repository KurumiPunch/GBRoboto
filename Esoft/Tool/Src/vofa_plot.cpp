/**
 * @file    vofa_plot.cpp
 * @brief   JustFloat 帧的组帧与发送。
 */

#include "vofa_plot.hpp"

#include <cstring>

/** 帧尾 0x7F800000 的小端字节序，上位机靠它判断一帧结束。 */
static const uint8_t kFrameTail[4] = {0x00U, 0x00U, 0x80U, 0x7FU};

void Vofa_SendFloats(Uart& uart, const float* data, uint8_t count)
{
    if ((data == nullptr) || (count == 0U) || (count > kVofaMaxChannels))
    {
        return;
    }

    /* float 数组本来就是连续小端，原样拷出去就行，不用逐个转字节 */
    uint8_t frame[kVofaMaxChannels * sizeof(float) + sizeof(kFrameTail)];
    const uint16_t payload = static_cast<uint16_t>(count * sizeof(float));

    std::memcpy(frame, data, payload);
    std::memcpy(&frame[payload], kFrameTail, sizeof(kFrameTail));

    uart.Send(frame, static_cast<uint16_t>(payload + sizeof(kFrameTail)));
}
