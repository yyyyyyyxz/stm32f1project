/*
 *-----------------------------------------------------------------------------
 *            (C) Copyright yyyyyyyxz@gmail.com. All Rights Reserved
 *-----------------------------------------------------------------------------
 * File name   : tim.c
 * Description : TIM1 四路电机 PWM，引脚沿用原车
 * Author      : yyyyyyyxz@gmail.com
 * Update date : 2026.12.07
 *-----------------------------------------------------------------------------
 * Note        : 72MHz 下预分频 36、周期 100，PWM 约 20kHz
 *
**/

/*----------------------------------------------------------------------------*/
/*                                 INCLUDES                                   */
/*----------------------------------------------------------------------------*/
#include "./BSP/TIM/tim.h"

/*----------------------------------------------------------------------------*/
/*                                DECLARATION                                 */
/*----------------------------------------------------------------------------*/
static TIM_HandleTypeDef s_tim1;

/*----------------------------------------------------------------------------*/
/*                                   DATA                                     */
/*----------------------------------------------------------------------------*/
/* None */

/*----------------------------------------------------------------------------*/
/*                                 FUNCTION                                   */
/*----------------------------------------------------------------------------*/
/**
 * 功能: 打开 TIM1 四路 PWM
 * 参数: None
 * 返回: None
 * 说明: 上电比较值为 0，电机先停着
 */
void TimPwm_Init(void)
{
    GPIO_InitTypeDef gpio = {0};
    TIM_OC_InitTypeDef oc = {0};

    __HAL_RCC_TIM1_CLK_ENABLE();
    __HAL_RCC_GPIOA_CLK_ENABLE();

    s_tim1.Instance = TIM1;
    s_tim1.Init.Prescaler = 36U - 1U;
    s_tim1.Init.CounterMode = TIM_COUNTERMODE_UP;
    s_tim1.Init.Period = TIM_PWM_MAX;
    s_tim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    s_tim1.Init.RepetitionCounter = 0U;
    s_tim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    HAL_TIM_PWM_Init(&s_tim1);

    oc.OCMode = TIM_OCMODE_PWM1;
    oc.Pulse = 0U;
    oc.OCPolarity = TIM_OCPOLARITY_HIGH;
    oc.OCNPolarity = TIM_OCNPOLARITY_HIGH;
    oc.OCFastMode = TIM_OCFAST_DISABLE;
    oc.OCIdleState = TIM_OCIDLESTATE_RESET;
    oc.OCNIdleState = TIM_OCNIDLESTATE_RESET;
    HAL_TIM_PWM_ConfigChannel(&s_tim1, &oc, TIM_CHANNEL_1);
    HAL_TIM_PWM_ConfigChannel(&s_tim1, &oc, TIM_CHANNEL_2);
    HAL_TIM_PWM_ConfigChannel(&s_tim1, &oc, TIM_CHANNEL_3);
    HAL_TIM_PWM_ConfigChannel(&s_tim1, &oc, TIM_CHANNEL_4);

    gpio.Pin = GPIO_PIN_8 | GPIO_PIN_9 | GPIO_PIN_10 | GPIO_PIN_11;
    gpio.Mode = GPIO_MODE_AF_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOA, &gpio);

    HAL_TIM_PWM_Start(&s_tim1, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(&s_tim1, TIM_CHANNEL_2);
    HAL_TIM_PWM_Start(&s_tim1, TIM_CHANNEL_3);
    HAL_TIM_PWM_Start(&s_tim1, TIM_CHANNEL_4);
}

/**
 * 功能: 设置某一路比较值
 * 参数: channel 为 TIM_CHANNEL_1 到 TIM_CHANNEL_4，compare 为 0~100
 * 返回: None
 * 说明: 超出范围时按满幅处理
 */
void TimPwm_Set(uint32_t channel, uint16_t compare)
{
    if (compare > TIM_PWM_MAX)
    {
        compare = TIM_PWM_MAX;
    }

    __HAL_TIM_SET_COMPARE(&s_tim1, channel, compare);
}

/*----------------------------------------------------------------------------*/
/*          END OF FLIE         (C) COPYRIGHT yyyyyyyxz@gmail.com             */
/*----------------------------------------------------------------------------*/
