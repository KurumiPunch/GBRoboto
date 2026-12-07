/**
 * @file    vofa_plot.hpp
 * @brief   VOFA+ JustFloat 波形：N 个小端 float + 4 字节帧尾，不需要协议头。
 */

#ifndef __VOFA_PLOT_HPP
#define __VOFA_PLOT_HPP

#include <cstdint>

#include "bsp_uart.hpp"

/** 一帧最多几个通道。上位机里的元素个数要和这里对齐。 */
constexpr uint8_t kVofaMaxChannels = 8U;

/**
 * @brief 发一帧波形。
 * @param uart  发往哪一路，通常就是上位机那路
 * @param data  通道数据，按 float 连续存放
 * @param count 通道数，超过 kVofaMaxChannels 直接返回
 */
void Vofa_SendFloats(Uart& uart, const float* data, uint8_t count);

#endif // __VOFA_PLOT_HPP
