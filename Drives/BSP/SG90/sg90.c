/*
 *-----------------------------------------------------------------------------
 *            (C) Copyright yyyyyyyxz@gmail.com. All Rights Reserved
 *-----------------------------------------------------------------------------
 * File name   : sg90.c
 * Description : SG90 舵机，50Hz，0.5ms~2.5ms
 * Author      : yyyyyyyxz@gmail.com
 * Update date : 2026.12.07
 *-----------------------------------------------------------------------------
 * Note        : TIM2 部分重映射后 CH2 在 PB3。CH1 不启动，PA15 仍给超声波
 *
**/

/*----------------------------------------------------------------------------*/
/*                                 INCLUDES                                   */
/*----------------------------------------------------------------------------*/
#include "./BSP/SG90/sg90.h"

/*----------------------------------------------------------------------------*/
/*                                DECLARATION                                 */
/*----------------------------------------------------------------------------*/
static TIM_HandleTypeDef s_tim2;
static uint8_t s_angle = 90U;

/*----------------------------------------------------------------------------*/
/*                                   DATA                                     */
/*----------------------------------------------------------------------------*/
/* None */

/*----------------------------------------------------------------------------*/
/*                                 FUNCTION                                   */
/*----------------------------------------------------------------------------*/
/**
 * 功能: 初始化舵机 PWM
 * 参数: None
 * 返回: None
 * 说明: 上电停在 90 度
 */
void Sg90_Init(void)
{
    GPIO_InitTypeDef gpio = {0};
    TIM_OC_InitTypeDef oc = {0};

    __HAL_RCC_TIM2_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_AFIO_CLK_ENABLE();
    __HAL_AFIO_REMAP_SWJ_NOJTAG();
    __HAL_AFIO_REMAP_TIM2_PARTIAL_1();

    s_tim2.Instance = TIM2;
    s_tim2.Init.Prescaler = 72U - 1U;
    s_tim2.Init.CounterMode = TIM_COUNTERMODE_UP;
    s_tim2.Init.Period = 20000U - 1U;
    s_tim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    s_tim2.Init.RepetitionCounter = 0U;
    s_tim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    HAL_TIM_PWM_Init(&s_tim2);

    oc.OCMode = TIM_OCMODE_PWM1;
    oc.Pulse = 1500U;
    oc.OCPolarity = TIM_OCPOLARITY_HIGH;
    oc.OCFastMode = TIM_OCFAST_DISABLE;
    HAL_TIM_PWM_ConfigChannel(&s_tim2, &oc, TIM_CHANNEL_2);

    gpio.Pin = SG90_PIN;
    gpio.Mode = GPIO_MODE_AF_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(SG90_PORT, &gpio);
    HAL_TIM_PWM_Start(&s_tim2, TIM_CHANNEL_2);
}

/**
 * 功能: 设置舵机角度
 * 参数: angle 为 0~180
 * 返回: None
 * 说明: 0 度对应 0.5ms，180 度对应 2.5ms
 */
void Sg90_SetAngle(uint8_t angle)
{
    uint16_t pulse;

    if (angle > 180U)
    {
        angle = 180U;
    }

    pulse = (uint16_t)(((uint16_t)angle * 2000U) / 180U + 500U);
    s_angle = angle;
    __HAL_TIM_SET_COMPARE(&s_tim2, TIM_CHANNEL_2, pulse);
}

/**
 * 功能: 读取最近一次角度
 * 参数: None
 * 返回: 0~180
 * 说明: 上电默认 90 度
 */
uint8_t Sg90_GetAngle(void)
{
    return s_angle;
}

/*----------------------------------------------------------------------------*/
/*          END OF FLIE         (C) COPYRIGHT yyyyyyyxz@gmail.com             */
/*----------------------------------------------------------------------------*/
