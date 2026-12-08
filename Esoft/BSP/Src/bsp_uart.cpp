/**
 * @file    bsp_uart.cpp
 * @brief   UART 的空闲中断收帧与 DMA 发送。
 */

#include "bsp_uart.hpp"

#include <cstring>

/**
 * @brief 构造，只记句柄。
 *
 * @param huart 底层 UART 句柄
 */
Uart::Uart(UART_HandleTypeDef* huart)
    : huart_(huart)
{
}

/**
 * @brief 绑定接收队列，挂上第一个接收请求。
 *
 * @param rx_queue 接收帧队列，元素类型必须是 Frame
 */
void Uart::Init(osMessageQueueId_t rx_queue)
{
    rx_queue_ = rx_queue;
    HAL_UARTEx_ReceiveToIdle_DMA(huart_, rx_buf_, kUartFrameBytes);
    __HAL_UART_DISABLE_IT(huart_, UART_IT_RXNE);
}

/**
 * @brief 通过 DMA 发送一段字节。
 *
 * @param data 待发送数据
 * @param size 字节数，不得超过 kUartTxBytes
 * @return 是否启动成功
 */
bool Uart::Send(const uint8_t* data, uint16_t size)
{
    if ((data == nullptr) || (size == 0U) || (size > kUartTxBytes))
    {
        return false;
    }
    std::memcpy(tx_buf_, data, size);

    return HAL_UART_Transmit_DMA(huart_, tx_buf_, size) == HAL_OK;
}

/**
 * @brief 把收到的字节打包成 Frame 投给业务，然后重挂 DMA。
 *
 * @param size 本帧字节数
 */
void Uart::OnRxEvent(uint16_t size)
{
    if (size > kUartFrameBytes)
    {
        size = kUartFrameBytes;
    }

    Frame frame{};
    frame.len = size;
    std::memcpy(frame.data, rx_buf_, size);

    if (rx_queue_ != nullptr)
    {
        osMessageQueuePut(rx_queue_, &frame, 0U, 0U);
    }

    HAL_UARTEx_ReceiveToIdle_DMA(huart_, rx_buf_, kUartFrameBytes);
    __HAL_UART_DISABLE_IT(huart_, UART_IT_RXNE);
}
