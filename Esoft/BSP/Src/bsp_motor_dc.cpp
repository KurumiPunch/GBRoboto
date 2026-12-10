//
// Created by Administrator on 2026/12/9.
//

//
// 直流电机驱动实现
//
#include "bsp_motor_dc.hpp"

/*
 * 本板电机绑定：TIM2_CH1 输出 PWM，PA4/PA5 控制方向。
 * 仅本文件可见，不对外暴露。
 */
#define MOTOR_TIM      (&htim2)
#define MOTOR_CHANNEL  TIM_CHANNEL_1
#define MOTOR_PORT     GPIOA
#define MOTOR_PIN_FWD  GPIO_PIN_4
#define MOTOR_PIN_REV  GPIO_PIN_5

/*
 * 注意：GPIOA 宏展开为 reinterpret_cast，不是常量表达式，
 * 因此本实例走动态初始化（startup 阶段的 __libc_init_array 调用构造函数）。
 */
MotorDc g_motor_dc{MOTOR_TIM, MOTOR_CHANNEL, MOTOR_PORT, MOTOR_PIN_FWD, MOTOR_PIN_REV};

void MotorDc::Init(void)
{
    /* CubeMX 只做 HAL_TIM_PWM_Init，通道必须显式 Start 才会有波形 */
    HAL_TIM_PWM_Start(htim_, channel_);

    HAL_GPIO_WritePin(port_, fwd_pin_, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(port_, rev_pin_, GPIO_PIN_RESET);
    __HAL_TIM_SET_COMPARE(htim_, channel_, 0U);
}

void MotorDc::SetSpeed(int32_t speed)
{
    /* 先定方向再给占空比：两个方向脚不会同时为高，不会出现直通 */
    if (speed > 0)
    {
        HAL_GPIO_WritePin(port_, fwd_pin_, GPIO_PIN_SET);
        HAL_GPIO_WritePin(port_, rev_pin_, GPIO_PIN_RESET);
    }
    else if (speed < 0)
    {
        HAL_GPIO_WritePin(port_, fwd_pin_, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(port_, rev_pin_, GPIO_PIN_SET);
        speed = -speed;
    }
    else
    {
        HAL_GPIO_WritePin(port_, fwd_pin_, GPIO_PIN_RESET);
        HAL_GPIO_WritePin(port_, rev_pin_, GPIO_PIN_RESET);
    }

    /* 实时取 ARR，避免 CubeMX 改了 PWM 频率后这里的换算失配 */
    const uint32_t period  = (uint32_t)__HAL_TIM_GET_AUTORELOAD(htim_) + 1U;
    const uint32_t compare = (uint32_t)speed * period / (uint32_t)kMotorDcSpeedMax;

    __HAL_TIM_SET_COMPARE(htim_, channel_, compare);
}

