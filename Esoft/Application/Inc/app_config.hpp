/**
 * @file    app_config.hpp
 * @brief   应用层的几个数：队列深度、控制拍、遥测分频。
 *
 * 这些数调车时会动，所以单独放一处，别散在 .cpp 里。
 */

#ifndef __APP_CONFIG_HPP
#define __APP_CONFIG_HPP

#include <cstdint>

/** 命令队列深度。人手点不了这么快，8 帧压得住一阵连发。 */
constexpr uint8_t kCmdQueueDepth = 8U;

/** 控制拍周期。和将来底盘速度环的节拍保持一致。 */
constexpr uint32_t kControlPeriodMs = 1U;

/** 几拍发一次波形。10 拍 = 100 Hz。 */
constexpr uint8_t kTelemetryDivider = 10U;

/** 命令行最长字符数，超了整行丢掉，免得半个包一直挂在缓冲里。 */
constexpr uint8_t kLineMax = 64U;

#endif  // __APP_CONFIG_HPP
