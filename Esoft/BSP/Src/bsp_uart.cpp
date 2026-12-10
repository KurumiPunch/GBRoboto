/**
 * @file    bsp_uart.cpp
 * @brief   环形 DMA 接收与 DMA 发送的实现。
 */

#include "bsp_uart.hpp"

#include <cstring>

Uart::Uart(UART_HandleTypeDef* huart, uint8_t* rx_mem, uint16_t rx_size, GPIO_TypeDef* de_port, uint16_t de_pin)
    : huart_(huart),
      rx_mem_(rx_mem),
      rx_size_(rx_size),
      de_port_(de_port),
      de_pin_(de_pin)
{
}

void Uart::Start(void)
{
    HAL_UART_Receive_DMA(huart_, rx_mem_, rx_size_);
}

uint16_t Uart::Head(void) const
{
    /* Circular 模式下 NDTR 从 rx_size_ 递减到 0 再自动重装，减一下就是写到的位置 */
    const uint16_t left = static_cast<uint16_t>(huart_->hdmarx->Instance->NDTR);

    return (left >= rx_size_) ? 0U : static_cast<uint16_t>(rx_size_ - left);
}

uint16_t Uart::Available(void) const
{
    const uint16_t head = Head();

    return static_cast<uint16_t>((head >= tail_) ? (head - tail_) : (rx_size_ - tail_ + head));
}

uint16_t Uart::Read(uint8_t* out, uint16_t max)
{
    uint16_t count = Available();

    if (count > max)
    {
        count = max;
    }

    if (count == 0U)
    {
        return 0U;
    }

    /* 数据可能跨过缓冲区末尾，分两段拷 */
    const uint16_t first = static_cast<uint16_t>(rx_size_ - tail_);
    const uint16_t head_bytes = (count < first) ? count : first;

    std::memcpy(out, &rx_mem_[tail_], head_bytes);

    if (count > head_bytes)
    {
        std::memcpy(&out[head_bytes], rx_mem_, static_cast<size_t>(count - head_bytes));
    }

    tail_ = static_cast<uint16_t>((tail_ + count) % rx_size_);

    return count;
}

void Uart::Drop(uint16_t count)
{
    tail_ = static_cast<uint16_t>((tail_ + count) % rx_size_);
}

bool Uart::Send(const uint8_t* data, uint16_t size)
{
    if ((size == 0U) || (size > kUartTxBytes) || TxBusy())
    {
        return false;
    }

    std::memcpy(tx_buf_, data, size);

    if (de_port_ != nullptr)
    {
        HAL_GPIO_WritePin(de_port_, de_pin_, GPIO_PIN_SET);
    }

    if (HAL_UART_Transmit_DMA(huart_, tx_buf_, size) != HAL_OK)
    {
        /* 没启动起来就得马上放总线，否则整条 RS485 被本机拉在半发送态 */
        if (de_port_ != nullptr)
        {
            HAL_GPIO_WritePin(de_port_, de_pin_, GPIO_PIN_RESET);
        }

        return false;
    }

    return true;
}

bool Uart::SendBlocking(const uint8_t* data, uint16_t size, uint32_t timeout_ms)
{
    if ((size == 0U) || (size > kUartTxBytes))
    {
        return false;
    }

    if (de_port_ != nullptr)
    {
        HAL_GPIO_WritePin(de_port_, de_pin_, GPIO_PIN_SET);
    }

    const HAL_StatusTypeDef status = HAL_UART_Transmit(huart_, const_cast<uint8_t*>(data), size, timeout_ms);

    if (de_port_ != nullptr)
    {
        HAL_GPIO_WritePin(de_port_, de_pin_, GPIO_PIN_RESET);
    }

    return status == HAL_OK;
}

bool Uart::TxBusy(void) const
{
    return huart_->gState != HAL_UART_STATE_READY;
}

void Uart::Service(void)
{
    if ((de_port_ != nullptr) && !TxBusy())
    {
        HAL_GPIO_WritePin(de_port_, de_pin_, GPIO_PIN_RESET);
    }
}
