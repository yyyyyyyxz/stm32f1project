/*------------------------------------------------------------------------------
 * File name   : led.h
 * Author      : yyyyyyyxz@gmail.com
 * Copyright(C): yyyyyyyxz@gmail.com. All rights reserved.
 *------------------------------------------------------------------------------
 */
#ifndef __LED_H__
#define __LED_H__
/*----------------------------------------------------------------------------*/
/*                                 INCLUDES                                   */
/*----------------------------------------------------------------------------*/
#include "./SYSTEM/sys/sys.h"

/*----------------------------------------------------------------------------*/
/*                                   DATA                                     */
/*----------------------------------------------------------------------------*/
/* 引脚定义 */
#define LED1_Pin                 GPIO_PIN_14
#define LED1_GPIO_Port           GPIOC
#define LED1_GPIO_CLK_ENABLE()   __HAL_RCC_GPIOC_CLK_ENABLE()

#define LED2_Pin                 GPIO_PIN_15
#define LED2_GPIO_Port           GPIOC             
#define LED2_GPIO_CLK_ENABLE()   __HAL_RCC_GPIOC_CLK_ENABLE()

#define LED3_Pin                 GPIO_PIN_0
#define LED3_GPIO_Port           GPIOA
#define LED3_GPIO_CLK_ENABLE()   __HAL_RCC_GPIOA_CLK_ENABLE()

#define LED4_Pin                 GPIO_PIN_1
#define LED4_GPIO_Port           GPIOA           
#define LED4_GPIO_CLK_ENABLE()   __HAL_RCC_GPIOA_CLK_ENABLE()

#define LED5_Pin                 GPIO_PIN_4
#define LED5_GPIO_Port           GPIOA
#define LED5_GPIO_CLK_ENABLE()   __HAL_RCC_GPIOA_CLK_ENABLE()

#define LED6_Pin                 GPIO_PIN_5
#define LED6_GPIO_Port           GPIOA             
#define LED6_GPIO_CLK_ENABLE()   __HAL_RCC_GPIOA_CLK_ENABLE()

#define LED7_Pin                 GPIO_PIN_0
#define LED7_GPIO_Port           GPIOB
#define LED7_GPIO_CLK_ENABLE()   __HAL_RCC_GPIOB_CLK_ENABLE()

#define LED8_Pin                 GPIO_PIN_1
#define LED8_GPIO_Port           GPIOB             
#define LED8_GPIO_CLK_ENABLE()   __HAL_RCC_GPIOB_CLK_ENABLE()

/* 枚举：顺序必须和下面 led_pins[] 数组严格一致 */
typedef enum {
    LED_1 = 0,
    LED_2,
    LED_3,
    LED_4,
    LED_5,
    LED_6,
    LED_7,
    LED_8,
    LED_COUNT        /* 哨兵，等于 8 */
} led_id_t;

/* 引脚信息表 */
typedef struct {
    GPIO_TypeDef *port;
    uint16_t      pin;
} led_pin_t;

/* 带参宏，控制 LED 灯亮灭的宏，可以像内联函数一样使用
 * 若 LED 低电平亮，设置 ON=0，OFF=1;若 LED 高电平亮，设置 ON=1 ，OFF=0
*/
#define LED_ON(id)       HAL_GPIO_WritePin(led_pins[id].port, led_pins[id].pin, GPIO_PIN_SET)
#define LED_OFF(id)      HAL_GPIO_WritePin(led_pins[id].port, led_pins[id].pin, GPIO_PIN_RESET)
#define LED_TOGGLE(id)   HAL_GPIO_TogglePin(led_pins[id].port, led_pins[id].pin)
#define LED_WRITE(id, a) HAL_GPIO_WritePin(led_pins[id].port, led_pins[id].pin, (a))

/*----------------------------------------------------------------------------*/
/*                           FUNCTION DECLARATION                             */
/*----------------------------------------------------------------------------*/
void Led_Init(void);
void Led_SetMask(uint8_t mask);   /* bit0 对应 LED1，1 为亮 */


#endif /* __LED_H__ */

/*----------------------------------------------------------------------------*/
/*          END OF FLIE         (C) COPYRIGHT yyyyyyyxz@gmail.com             */
/*----------------------------------------------------------------------------*/
