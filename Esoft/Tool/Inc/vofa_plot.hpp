/**
 * @file    vofa_plot.hpp
 * @brief   VOFA+ 的 JustFloat 帧：一串小端 float 再加固定帧尾。
 *
 * 上位机按帧尾认帧，所以通道数可以随时变，只要一帧里别混着别的数据。
 * 波形模式下调试口只发这个，不发文本。
 */

#ifndef __VOFA_PLOT_HPP
#define __VOFA_PLOT_HPP

#include <cstdint>

class Uart;

/** 一帧最多带几个通道。按 921600 波特率和 100 Hz 估算，8 个差不多占三分之二。 */
constexpr uint8_t kVofaMaxChannels = 8U;

/**
 * @brief 发一帧波形。
 *
 * @param port   发到哪一路串口
 * @param values 各通道的值
 * @param count  通道数，超过 kVofaMaxChannels 的部分直接不画
 */
void Vofa_SendFloats(Uart& port, const float* values, uint8_t count);

#endif  // __VOFA_PLOT_HPP
