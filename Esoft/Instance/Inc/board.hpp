/**
 * @file    board.hpp
 * @brief   板级装配：哪一路串口接在哪个外设上，只有这里知道。
 */

#ifndef __BOARD_HPP
#define __BOARD_HPP

#include "bsp_uart.hpp"

/** 上位机串口：UART4，921600，收命令、发文本或波形。 */
extern Uart g_debug_uart;

/**
 * @brief 打开所有外设。
 * @note 必须在 CubeMX 的 MX_xxx_Init() 之后、调度器起来之后调用。
 */
void Board_Init(void);

#endif // __BOARD_HPP
