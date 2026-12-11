#include "bsp_uart_rtos.hpp"
#include "cstring"

void Uart::Init()
{
    HAL_UARTEx_ReceiveToIdle_DMA(huart_, rx_buf_, kUartFrameBytes);
}

void Uart::Send(const uint8_t* data, uint16_t size)
{
    HAL_UART_Transmit_DMA(huart_, data, size);
}

void Uart::OnRxEvent(uint16_t size)
{
    Frame frame{};
    frame.lenth = size;
    std::memcpy(frame.data, rx_buf_, size);

    osMessageQueuePut(rx_queue_, &frame, 0, 0);
    HAL_UARTEx_ReceiveToIdle_DMA(huart_, rx_buf_, kUartFrameBytes);
}
