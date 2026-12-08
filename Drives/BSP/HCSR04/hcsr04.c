/*
 *-----------------------------------------------------------------------------
 *            (C) Copyright yyyyyyyxz@gmail.com. All Rights Reserved
 *-----------------------------------------------------------------------------
 * File name   : hcsr04.c
 * Description : 超声波测距。Echo 用 DWT 计时，避免占用电机和舵机定时器
 * Author      : yyyyyyyxz@gmail.com
 * Update date : 2026.12.07
 *-----------------------------------------------------------------------------
 * Note        : 无回波时最多等 25ms，不会卡死主循环
 *
**/

/*----------------------------------------------------------------------------*/
/*                                 INCLUDES                                   */
/*----------------------------------------------------------------------------*/
#include "./BSP/HCSR04/hcsr04.h"
#include "./SYSTEM/delay/delay.h"

/*----------------------------------------------------------------------------*/
/*                                DECLARATION                                 */
/*----------------------------------------------------------------------------*/
static uint8_t hcsr04_wait(GPIO_PinState level, uint32_t timeout_ms);

/*----------------------------------------------------------------------------*/
/*                                   DATA                                     */
/*----------------------------------------------------------------------------*/
/* None */

/*----------------------------------------------------------------------------*/
/*                                 FUNCTION                                   */
/*----------------------------------------------------------------------------*/
/**
 * 功能: 等 Echo 变成指定电平
 * 参数: level 目标电平，timeout_ms 超时
 * 返回: 1 等到了，0 超时
 * 说明: None
 */
static uint8_t hcsr04_wait(GPIO_PinState level, uint32_t timeout_ms)
{
    uint32_t start = HAL_GetTick();

    while (HAL_GPIO_ReadPin(HCSR04_ECHO_PORT, HCSR04_ECHO_PIN) != level)
    {
        if ((HAL_GetTick() - start) > timeout_ms)
        {
            return 0U;
        }
    }
    return 1U;
}

/**
 * 功能: 初始化超声波引脚
 * 参数: None
 * 返回: None
 * 说明: PA15 默认属于 JTAG，这里关掉 JTAG，SWD 仍可用
 */
void Hcsr04_Init(void)
{
    GPIO_InitTypeDef gpio = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_AFIO_CLK_ENABLE();
    __HAL_AFIO_REMAP_SWJ_NOJTAG();

    gpio.Pin = HCSR04_TRIG_PIN;
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    gpio.Pull = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(HCSR04_TRIG_PORT, &gpio);
    HAL_GPIO_WritePin(HCSR04_TRIG_PORT, HCSR04_TRIG_PIN, GPIO_PIN_RESET);

    gpio.Pin = HCSR04_ECHO_PIN;
    gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_PULLDOWN;
    HAL_GPIO_Init(HCSR04_ECHO_PORT, &gpio);
}

/**
 * 功能: 测量一次距离
 * 参数: None
 * 返回: 厘米，失败返回 -1
 * 说明: 声速按 58us/cm 往返计算
 */
int16_t Hcsr04_Distance(void)
{
    uint32_t start;
    uint32_t cycles;
    uint32_t us;
    uint32_t cm;

    HAL_GPIO_WritePin(HCSR04_TRIG_PORT, HCSR04_TRIG_PIN, GPIO_PIN_SET);
    Delay_us(10U);
    HAL_GPIO_WritePin(HCSR04_TRIG_PORT, HCSR04_TRIG_PIN, GPIO_PIN_RESET);

    if (hcsr04_wait(GPIO_PIN_SET, 25U) == 0U)
    {
        return -1;
    }

    start = DWT->CYCCNT;
    if (hcsr04_wait(GPIO_PIN_RESET, 25U) == 0U)
    {
        return -1;
    }

    cycles = DWT->CYCCNT - start;
    us = cycles / (SystemCoreClock / 1000000U);
    cm = us / 58U;
    if ((cm == 0U) || (cm > 400U))
    {
        return -1;
    }
    return (int16_t)cm;
}

/*----------------------------------------------------------------------------*/
/*          END OF FLIE         (C) COPYRIGHT yyyyyyyxz@gmail.com             */
/*----------------------------------------------------------------------------*/
