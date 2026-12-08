/**
 * @file    bsp_uart.hpp
 * @brief   一路 UART 的收发封装：接收靠空闲中断切帧，发送走 DMA。
 *
 * 只管 USART 外设本身，不碰任何方向脚。TTL 口直接用；RS485 那种需要
 * 切换收发方向的，在外面包一层 bsp_rs485。
 *
 * 接收的约定是「空闲中断 = 一帧」，帧长不固定，最长 kUartFrameBytes。
 * 调试口上来是一行文本、遥控口上来是 32 字节的 iBUS 帧，都按这一套走：
 * 超长的部分自然切成下一帧，业务层自己拼回去。
 *
 * 空闲那一下进来时 DMA 已经停了，必须就地重挂；要是赶上发送占着 HAL 锁
 * 挂不上，就由 Service() 每拍补一次。
 */

#ifndef __BSP_UART_HPP
#define __BSP_UART_HPP

#include <cstdint>

#include "cmsis_os2.h"
#include "stm32f4xx_hal.h"

/** 单帧最长字节数，也是接收缓冲的大小。 */
constexpr uint16_t kUartFrameBytes = 32U;

/** 单次发送的字节上限，也是内部发送缓冲的大小。 */
constexpr uint16_t kUartTxBytes = 128U;

/**
 * @brief 一路串口的收发封装。
 */
class Uart
{
public:
    /**
     * @brief 一帧收到的数据。
     * @note 进队列的是它，所以长度必须是定值。
     */
    struct Frame
    {
        uint16_t len = 0U;                  /**< 有效字节数 */
        uint8_t data[kUartFrameBytes] = {}; /**< 帧内容 */
    };

    /**
     * @param huart 底层 UART 句柄
     */
    explicit Uart(UART_HandleTypeDef* huart);

    /**
     * @brief 绑定接收队列并挂上第一个接收请求。
     *
     * @param rx_queue 接收帧队列，元素类型必须是 Frame
     */
    void Init(osMessageQueueId_t rx_queue);

    /**
     * @brief 接收通道自愈。
     *
     * 上一次重挂失败（HAL 锁被发送占着）时在这里补挂。串口空闲时
     * RxState 一直是 READY，所以正常情况下它是个空操作。
     */
    bool RxService(void);

    /**
     * @brief DMA 发送一段字节。
     *
     * 先拷进内部缓冲再启动 DMA，函数返回后调用方那块内存可以立刻复用。
     * 串口忙或者上一帧没发完就丢掉本帧——遥测是尽力而为，排队只会让波形滞后。
     *
     * @param data 待发送数据
     * @param size 字节数，超过 kUartTxBytes 直接丢弃
     * @return 有没有真的启动 DMA；RS485 那层靠它决定要不要立刻放总线
     */
    bool Send(const uint8_t* data, uint16_t size);

    /**
     * @brief 空闲中断回调：把这一帧投给业务，然后重挂接收。
     *
     * @param size 本帧字节数
     * @note 队列满就丢帧，业务侧靠超时判断有没有丢。
     */
    void OnRxEvent(uint16_t size);

    UART_HandleTypeDef* Handle(void) const { return huart_; }

private:
    UART_HandleTypeDef* huart_;
    osMessageQueueId_t rx_queue_ = nullptr;
    uint8_t rx_buf_[kUartFrameBytes] = {};
    uint8_t tx_buf_[kUartTxBytes] = {};
};

#endif  // __BSP_UART_HPP
