/*
 * ibus.c - 把手柄快照打成 iBus 帧，143 Hz 从 UART1 发给 F407。
 *
 * 帧长 32 字节（飞特 iBus 标准）：
 *   [0]=0x20  [1]=0x40  [2..29]=14 个通道，每个 2 字节小端  [30..31]=校验和
 * 校验和是 0xFFFF 依次减去 [2..29] 剩下的值，低字节在前。
 *
 * 为什么是 143 Hz：F407 那边 200 ms 收不到帧就判失控、切停车，
 * 7 ms 一帧意味着要连丢 28 帧才会触发，平时丢一两帧根本感觉不到。
 */

#include "ibus.h"

#include <string.h>

#include "driver/gpio.h"
#include "driver/uart.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "input.h"

static const char* TAG = "ibus";

/* ---------------------------------------------------------------- 接线 */

#define IBUS_UART UART_NUM_1
/* 一开始定的是 GPIO21，烧进去串口直接报 "GPIO 20 and 21 are used as console
 * UART I/O pins"——那两根是 UART0 的控制台脚，日志就从这儿出。改成 GPIO4。 */
#define IBUS_TX_GPIO 4 // 接 F407 的 USART3_RX（PB11）
#define IBUS_BAUD 115200
#define LED_GPIO 2 // 板载蓝灯，只看状态

/* ------------------------------------------------------------ 通道分配 */

/* 跟《ESP32C3-Xbox遥控实施方案》那张表一致，改这里记得同步改文档：
 *   CH0 转向     右摇杆 X
 *   CH1 油门     左摇杆 Y（前推为正）
 *   CH2 云台 J1  左摇杆 X
 *   CH3 云台 J2  右摇杆 Y
 *   CH4 云台 J3  十字上下
 *   CH5 云台 J4  LB / RB
 *   CH6 使能     START 按住 2000，松开 1000
 *   CH7 夹爪     RT - LT
 *   CH8..13      先留中位，后面接别的机构再用
 */
#define CH_STEER 0
#define CH_THROTTLE 1
#define CH_J1 2
#define CH_J2 3
#define CH_J3 4
#define CH_J4 5
#define CH_ARM 6
#define CH_GRIP 7
#define CH_COUNT 14

#define CH_MIN 1000
#define CH_MID 1500
#define CH_MAX 2000

#define FRAME_BYTES 32
#define FRAME_HZ 143
#define FRAME_PERIOD_MS (1000 / FRAME_HZ) // 约 7 ms

/* 手柄断线，或者 100 ms 没新数据，就当链路死了 */
#define LINK_TIMEOUT_MS 100

// 摇杆 -512..511 线性映射到 1000..2000
static uint16_t axis_to_ch(int32_t v)
{
    if (v > 511)
    {
        v = 511;
    }
    if (v < -512)
    {
        v = -512;
    }
    return (uint16_t)(CH_MID + (v * 500) / 512);
}

// 按当前控制量填满 14 个通道；链路断了就给一组"停车"值
static void build_channels(const input_t* in, bool alive, uint16_t ch[CH_COUNT])
{
    for (int i = 0; i < CH_COUNT; i++)
    {
        ch[i] = CH_MID;
    }

    if (!alive)
    {
        // 油门 1000 是 F407 认的停车值，使能也一起撤掉
        ch[CH_THROTTLE] = CH_MIN;
        ch[CH_ARM] = CH_MIN;
        return;
    }

    ch[CH_STEER] = axis_to_ch(in->steer);
    ch[CH_THROTTLE] = axis_to_ch(in->throttle);
    ch[CH_J1] = axis_to_ch(in->j1);
    ch[CH_J2] = axis_to_ch(in->j2);

    if (in->dpad_up)
    {
        ch[CH_J3] = CH_MAX;
    }
    else if (in->dpad_down)
    {
        ch[CH_J3] = CH_MIN;
    }

    if (in->shoulder_l)
    {
        ch[CH_J4] = CH_MIN;
    }
    else if (in->shoulder_r)
    {
        ch[CH_J4] = CH_MAX;
    }

    ch[CH_ARM] = in->armed ? CH_MAX : CH_MIN;

    // grip 是 -1023..1023，压到 ±500 再叠回中位
    ch[CH_GRIP] = (uint16_t)(CH_MID + (in->grip * 500) / 1023);
}

// 拼帧：帧头 + 14 个通道 + 校验和
static void build_frame(const uint16_t ch[CH_COUNT], uint8_t out[FRAME_BYTES])
{
    out[0] = 0x20;
    out[1] = 0x40;

    for (int i = 0; i < CH_COUNT; i++)
    {
        out[2 + i * 2] = (uint8_t)(ch[i] & 0xFF);
        out[3 + i * 2] = (uint8_t)(ch[i] >> 8);
    }

    uint16_t sum = 0xFFFF;
    for (int i = 2; i < FRAME_BYTES - 2; i++)
    {
        sum -= out[i];
    }
    out[30] = (uint8_t)(sum & 0xFF);
    out[31] = (uint8_t)(sum >> 8);
}

// 灯语：断链 3.5 Hz 快闪，连上没使能 0.5 Hz 慢闪，使能后常亮
static void led_update(bool alive, bool armed, uint32_t tick)
{
    bool on;

    if (!alive)
    {
        on = ((tick / 2) % 2) == 0;
    }
    else if (!armed)
    {
        on = ((tick / 14) % 2) == 0;
    }
    else
    {
        on = true;
    }

    gpio_set_level(LED_GPIO, on ? 1 : 0);
}

/* 7 ms 周期没用 vTaskDelayUntil，是因为默认 tick 是 100 Hz（1 tick = 10 ms），
 * pdMS_TO_TICKS(7) 会算成 0，FreeRTOS 内部那句 assert(xTimeIncrement > 0) 直接
 * 把板子挂了。改成 esp_timer 打点 + 任务通知，周期不跟着 tick 走。 */
static TaskHandle_t s_ibus_task = NULL;
static esp_timer_handle_t s_tick_timer = NULL;

static void frame_tick_cb(void* arg)
{
    (void)arg;
    if (s_ibus_task != NULL)
    {
        xTaskNotifyGive(s_ibus_task);
    }
}

static void ibus_task(void* arg)
{
    (void)arg;

    uint8_t frame[FRAME_BYTES];
    uint16_t ch[CH_COUNT];
    input_t in = {0};
    uint32_t tick = 0;

    for (;;)
    {
        // 睡到下一次打点
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        input_get(&in);

        uint32_t now_ms = (uint32_t)(xTaskGetTickCount() * portTICK_PERIOD_MS);
        bool alive = in.connected && (uint32_t)(now_ms - in.stamp_ms) < LINK_TIMEOUT_MS;

        build_channels(&in, alive, ch);
        build_frame(ch, frame);
        uart_write_bytes(IBUS_UART, (const char*)frame, FRAME_BYTES);

        led_update(alive, in.armed, tick++);
    }
}

void ibus_init(void)
{
    const uart_config_t cfg = {
        .baud_rate = IBUS_BAUD,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };

    ESP_ERROR_CHECK(uart_driver_install(IBUS_UART, 256, 1024, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(IBUS_UART, &cfg));
    // 只用 TX，RX 空着
    ESP_ERROR_CHECK(uart_set_pin(IBUS_UART, IBUS_TX_GPIO, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE,
                                 UART_PIN_NO_CHANGE));

    gpio_config_t io = {
        .pin_bit_mask = 1ULL << LED_GPIO,
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&io));

    ESP_LOGI(TAG, "UART%d TX=GPIO%d @%d，%d Hz", IBUS_UART, IBUS_TX_GPIO, IBUS_BAUD, FRAME_HZ);
}

void ibus_start(void)
{
    xTaskCreate(ibus_task, "ibus", 3072, NULL, 10, &s_ibus_task);

    const esp_timer_create_args_t args = {
        .callback = &frame_tick_cb,
        .name = "ibus_tick",
    };
    ESP_ERROR_CHECK(esp_timer_create(&args, &s_tick_timer));
    ESP_ERROR_CHECK(esp_timer_start_periodic(s_tick_timer, (uint64_t)FRAME_PERIOD_MS * 1000));
}
