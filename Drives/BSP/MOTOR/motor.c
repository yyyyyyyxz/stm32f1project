/*
 *-----------------------------------------------------------------------------
 *            (C) Copyright yyyyyyyxz@gmail.com. All Rights Reserved
 *-----------------------------------------------------------------------------
 * File name   : motor.c
 * Description : 四路麦轮电机。方向脚和正转极性移植自原车
 * Author      : yyyyyyyxz@gmail.com
 * Update date : 2026.12.07
 *-----------------------------------------------------------------------------
 * Note        : 原车把同侧两轮绑在一起。这里拆开，平移和旋转才能各自转
 *
**/

/*----------------------------------------------------------------------------*/
/*                                 INCLUDES                                   */
/*----------------------------------------------------------------------------*/
#include "./BSP/MOTOR/motor.h"
#include "./BSP/TIM/tim.h"

/*----------------------------------------------------------------------------*/
/*                                DECLARATION                                 */
/*----------------------------------------------------------------------------*/
typedef struct
{
    GPIO_TypeDef *port;
    uint16_t pin_a;
    uint16_t pin_b;
    uint8_t a_high_when_positive;
    uint32_t channel;
} MotorWheel;

static void motor_pins(GPIO_TypeDef *port, uint16_t pins);
static void motor_one(const MotorWheel *wheel, int16_t speed);

/*----------------------------------------------------------------------------*/
/*                                   DATA                                     */
/*----------------------------------------------------------------------------*/
/* 正转时的电平与原 LeftMotor_Speed / RightMotor_Speed 的 Speed>0 分支一致 */
static const MotorWheel s_wheel[4] =
{
    {GPIOB, GPIO_PIN_6, GPIO_PIN_7, 0U, TIM_CHANNEL_3}, /* 前左 PB6 低、PB7 高，PA10 */
    {GPIOB, GPIO_PIN_4, GPIO_PIN_5, 0U, TIM_CHANNEL_1}, /* 前右 PB4 低、PB5 高，PA8 */
    {GPIOC, GPIO_PIN_14, GPIO_PIN_15, 1U, TIM_CHANNEL_2}, /* 后左 PC14 高、PC15 低，PA9 */
    {GPIOA, GPIO_PIN_1, GPIO_PIN_0, 0U, TIM_CHANNEL_4}, /* 后右 PA1 低、PA0 高，PA11 */
};

/*----------------------------------------------------------------------------*/
/*                                 FUNCTION                                   */
/*----------------------------------------------------------------------------*/
/**
 * 功能: 把一组方向脚配成推挽输出
 * 参数: port 端口，pins 引脚掩码
 * 返回: None
 * 说明: None
 */
static void motor_pins(GPIO_TypeDef *port, uint16_t pins)
{
    GPIO_InitTypeDef gpio = {0};

    gpio.Pin = pins;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(port, &gpio);
    HAL_GPIO_WritePin(port, pins, GPIO_PIN_RESET);
}

/**
 * 功能: 设置一个轮的方向和占空比
 * 参数: wheel 该轮引脚，speed 为 -100~100，正数表示正转
 * 返回: None
 * 说明: 速度为 0 时两根方向脚都拉低，和原车停车一样
 */
static void motor_one(const MotorWheel *wheel, int16_t speed)
{
    GPIO_PinState a;
    GPIO_PinState b;
    uint16_t pwm;

    if (speed > MOTOR_PWM_MAX)
    {
        speed = MOTOR_PWM_MAX;
    }
    else if (speed < -MOTOR_PWM_MAX)
    {
        speed = -MOTOR_PWM_MAX;
    }

    if (speed > 0)
    {
        a = (wheel->a_high_when_positive != 0U) ? GPIO_PIN_SET : GPIO_PIN_RESET;
        b = (wheel->a_high_when_positive != 0U) ? GPIO_PIN_RESET : GPIO_PIN_SET;
        pwm = (uint16_t)speed;
    }
    else if (speed < 0)
    {
        a = (wheel->a_high_when_positive != 0U) ? GPIO_PIN_RESET : GPIO_PIN_SET;
        b = (wheel->a_high_when_positive != 0U) ? GPIO_PIN_SET : GPIO_PIN_RESET;
        pwm = (uint16_t)(-speed);
    }
    else
    {
        a = GPIO_PIN_RESET;
        b = GPIO_PIN_RESET;
        pwm = 0U;
    }

    HAL_GPIO_WritePin(wheel->port, wheel->pin_a, a);
    HAL_GPIO_WritePin(wheel->port, wheel->pin_b, b);
    TimPwm_Set(wheel->channel, pwm);
}

/**
 * 功能: 初始化四路电机方向脚和 PWM
 * 参数: None
 * 返回: None
 * 说明: 先关 JTAG，否则 PB4 不能当方向脚
 */
void Motor_Init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_AFIO_CLK_ENABLE();
    __HAL_AFIO_REMAP_SWJ_NOJTAG();

    TimPwm_Init();
    motor_pins(GPIOB, GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7);
    motor_pins(GPIOC, GPIO_PIN_14 | GPIO_PIN_15);
    motor_pins(GPIOA, GPIO_PIN_0 | GPIO_PIN_1);
}

/**
 * 功能: 写入四个麦轮速度
 * 参数: wheel 顺序为左前、右前、左后、右后
 * 返回: None
 * 说明: None
 */
void Motor_Write(const int16_t wheel[4])
{
    uint8_t i;

    if (wheel == NULL)
    {
        return;
    }

    for (i = 0U; i < 4U; i++)
    {
        motor_one(&s_wheel[i], wheel[i]);
    }
}

/*----------------------------------------------------------------------------*/
/*          END OF FLIE         (C) COPYRIGHT yyyyyyyxz@gmail.com             */
/*----------------------------------------------------------------------------*/
