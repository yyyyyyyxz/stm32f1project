/*
 *-----------------------------------------------------------------------------
 *            (C) Copyright yyyyyyyxz@gmail.com. All Rights Reserved 
 *-----------------------------------------------------------------------------
 * File name   : led.c
 * Description : 
 * Author      : yyyyyyyxz@gmail.com
 * Update date : 2026.11.9
 *-----------------------------------------------------------------------------
 * Note        :
 *
 *
**/

/*----------------------------------------------------------------------------*/
/*                                 INCLUDES                                   */
/*----------------------------------------------------------------------------*/
#include "./BSP/LED/led.h"

/*----------------------------------------------------------------------------*/
/*                                DECLARATION                                 */
/*----------------------------------------------------------------------------*/
/* 引脚信息表：顺序必须与 led_id_t 枚举严格一致 */
const led_pin_t led_pins[LED_COUNT] = {
    { LED1_GPIO_Port, LED1_Pin },   /* LED_1 : PC14 */
    { LED2_GPIO_Port, LED2_Pin },   /* LED_2 : PC15 */
    { LED3_GPIO_Port, LED3_Pin },   /* LED_3 : PA0  */
    { LED4_GPIO_Port, LED4_Pin },   /* LED_4 : PA1  */
    { LED5_GPIO_Port, LED5_Pin },   /* LED_5 : PA4  */
    { LED6_GPIO_Port, LED6_Pin },   /* LED_6 : PA5  */
    { LED7_GPIO_Port, LED7_Pin },   /* LED_7 : PB0  */
    { LED8_GPIO_Port, LED8_Pin },   /* LED_8 : PB1  */
};


/*----------------------------------------------------------------------------*/
/*                                   DATA                                     */
/*----------------------------------------------------------------------------*/
/* None */

/*----------------------------------------------------------------------------*/
/*                                 FUNCTION                                   */
/*----------------------------------------------------------------------------*/
static void led_init_port(GPIO_TypeDef *port, uint16_t pins)
{
    /*定义一个GPIO_InitTypeDef类型的结构体*/
    GPIO_InitTypeDef gpio = {0};

    /*选择要控制的GPIO引脚*/
    gpio.Pin = pins;
    /*设置引脚的输出类型为推挽输出*/
    gpio.Mode = GPIO_MODE_OUTPUT_PP;
    /*设置引脚为无上下拉模式*/
    gpio.Pull = GPIO_NOPULL;
    /*设置引脚速率为高速 */
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    /*调用库函数，使用上面配置的GPIO_InitStructure初始化GPIO*/
    HAL_GPIO_Init(port, &gpio);
}

/**
 * 功能: 按位图点亮 LED
 * 参数: mask 的 bit0 对应 LED1，1 为亮
 * 返回: None
 * 说明: None
 */
void Led_SetMask(uint8_t mask)
{
    uint8_t i;

    for (i = 0; i < LED_COUNT; i++)
    {
        LED_WRITE(i, (mask & (uint8_t)(1U << i)) ? GPIO_PIN_SET : GPIO_PIN_RESET);
    }
}

/**
 * 功能: 初始化LED相关IO口, 并使能时钟
 * 参数: None
 * 返回: None
 * 说明: None
 */
void Led_Init(void)
{
    /*开启LED相关的GPIO外设时钟*/
    LED1_GPIO_CLK_ENABLE();
    LED3_GPIO_CLK_ENABLE();
    LED7_GPIO_CLK_ENABLE();

    /*选择要控制的GPIO引脚*/
    led_init_port(GPIOC, LED1_Pin | LED2_Pin);   /* LED1、LED2 : PC14、PC15 */
    led_init_port(GPIOA, LED3_Pin | LED4_Pin | LED5_Pin | LED6_Pin);
    led_init_port(GPIOB, LED7_Pin | LED8_Pin);

    /*关闭 LED 灯*/
    Led_SetMask(0);
}

/*----------------------------------------------------------------------------*/
/*          END OF FLIE         (C) COPYRIGHT yyyyyyyxz@gmail.com             */
/*----------------------------------------------------------------------------*/

