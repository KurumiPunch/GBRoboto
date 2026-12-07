/**
 * @file    bsp_uart.hpp
 * @brief   串口收发封装：接收用环形 DMA，发送用 DMA，全程不占串口中断。
 *
 * 不挂空闲中断是有意的。环形 DMA 一直转着，读指针由 NDTR 推算，业务侧什么
 * 时候来取都不会丢字节；空闲中断那套每来一帧都要重新挂一次 DMA，挂载失败
 * 还得靠定时器兜底，对 7 ms 一帧的遥控和 1 ms 一拍的调试口都不划算。
 */

#ifndef __BSP_UART_HPP
#define __BSP_UART_HPP

#include <cstdint>

#include "stm32f4xx_hal.h"

/** 单次发送的最大字节数，也是内部发送缓冲的大小。 */
constexpr uint16_t kUartTxBytes = 160U;

/**
 * @brief 一路串口的收发封装。
 */
class Uart
{
public:
    /**
     * @param huart   底层 UART 句柄
     * @param rx_mem   环形接收缓冲，由调用方持有生命周期
     * @param rx_size  缓冲大小，必须是 2 的幂更方便，但这里不强求
     * @param de_port  RS485 方向控制脚所在端口；TTL 直连时传 nullptr
     * @param de_pin   RS485 方向控制脚
     */
    Uart(UART_HandleTypeDef* huart, uint8_t* rx_mem, uint16_t rx_size, GPIO_TypeDef* de_port = nullptr,
         uint16_t de_pin = 0U);

    /** @brief 挂上环形 DMA 接收。CubeMX 里这一路 RX 的 DMA 模式要选 Circular。 */
    void Start(void);

    /** @brief 当前可读字节数。 */
    uint16_t Available(void) const;

    /**
     * @brief 取走最多 max 字节。
     * @return 实际取走的字节数
     */
    uint16_t Read(uint8_t* out, uint16_t max);

    /** @brief 丢弃 count 字节。协议重同步时用，免得逐字节读。 */
    void Drop(uint16_t count);

    /**
     * @brief DMA 发送，不阻塞。
     * @return 是否真的发出去了；上一帧还没发完就返回 false 并丢掉本帧
     * @note 数据先拷进内部缓冲，函数返回后调用方那块内存可以立刻复用。
     */
    bool Send(const uint8_t* data, uint16_t size);

    /**
     * @brief 阻塞发送，用于启动横幅这类丢不起的东西。
     * @return 是否发送成功
     */
    bool SendBlocking(const uint8_t* data, uint16_t size, uint32_t timeout_ms);

    /** @brief 发送通道是否还占着。 */
    bool TxBusy(void) const;

    /** @brief 每拍调一次，负责在发送结束后收回 RS485 总线。 */
    void Service(void);

    UART_HandleTypeDef* Handle(void) const { return huart_; }

private:
    /** @brief DMA 当前写到的位置，由剩余传输数反推。 */
    uint16_t Head(void) const;

    UART_HandleTypeDef* huart_;
    uint8_t* rx_mem_;
    uint16_t rx_size_;
    GPIO_TypeDef* de_port_;
    uint16_t de_pin_;
    uint16_t tail_ = 0U;
    uint8_t tx_buf_[kUartTxBytes] = {};
};

#endif // __BSP_UART_HPP
