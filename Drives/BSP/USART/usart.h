/*------------------------------------------------------------------------------
 * File name   : usart.h
 * Author      : yyyyyyyxz@gmail.com
 * Copyright(C): yyyyyyyxz@gmail.com. All rights reserved.
 *------------------------------------------------------------------------------
 */
#ifndef __USART_H__
#define __USART_H__
/*----------------------------------------------------------------------------*/
/*                                 INCLUDES                                   */
/*----------------------------------------------------------------------------*/
#include "stdio.h"
#include "./SYSTEM/sys/sys.h"

/*----------------------------------------------------------------------------*/
/*                                   DATA                                     */
/*----------------------------------------------------------------------------*/
/* 遥控走 USART3。原车 TIM1 的 PA9/PA10 是后左和前左的 PWM，不能再当串口1 */
#define USART_TX_GPIO_PORT                  GPIOB
#define USART_TX_GPIO_PIN                   GPIO_PIN_10
#define USART_TX_GPIO_CLK_ENABLE()          do{ __HAL_RCC_GPIOB_CLK_ENABLE(); }while(0)

#define USART_RX_GPIO_PORT                  GPIOB
#define USART_RX_GPIO_PIN                   GPIO_PIN_11
#define USART_RX_GPIO_CLK_ENABLE()          do{ __HAL_RCC_GPIOB_CLK_ENABLE(); }while(0)

#define USART_UX                            USART3
#define USART_UX_IRQn                       USART3_IRQn
#define USART_UX_IRQHandler                 USART3_IRQHandler
#define USART_UX_CLK_ENABLE()               do{ __HAL_RCC_USART3_CLK_ENABLE(); }while(0)

/* 视觉坐标走 USART2，和原工程一样 */
#define USART2_TX_GPIO_PORT                 GPIOA
#define USART2_TX_GPIO_PIN                  GPIO_PIN_2
#define USART2_RX_GPIO_PORT                 GPIOA
#define USART2_RX_GPIO_PIN                  GPIO_PIN_3

#define VISION_LINE_LEN                     32U

#define USART_REC_LEN               200         /* 定义最大接收字节数 200 */
#define USART_EN_RX                 1           /* 使能（1）/禁止（0）串口1接收 */
#define RXBUFFERSIZE                1           /* 中断里一次收 1 字节，按键才能立刻生效 */
#define USART_RING_SIZE             64          /* 主循环来不及读时暂存在这里 */

extern UART_HandleTypeDef UART_InitStruct;       /* HAL UART句柄 */

extern uint8_t  g_usart_rx_buf[USART_REC_LEN];  /* 接收缓冲,最大USART_REC_LEN个字节.末字节为换行符 */
extern uint16_t g_usart_rx_sta;                 /* 接收状态标记 */
extern uint8_t g_rx_buffer[RXBUFFERSIZE];       /* HAL库UART接收buffer */

/*----------------------------------------------------------------------------*/
/*                           FUNCTION DECLARATION                             */
/*----------------------------------------------------------------------------*/
void Usart_Init(uint32_t bound);                /* USART3，遥控 */
void Usart2_Init(uint32_t bound);               /* USART2，视觉坐标 */
void Usart_Send(const uint8_t *data, uint16_t len); /* 从 USART3 发送 */
uint8_t Usart_Read(uint8_t *data);              /* 读 USART3，1 表示取到 */
uint8_t Usart2_Read(uint8_t *data);             /* 读 USART2，1 表示取到 */


#endif /* __USART_H__ */

/*----------------------------------------------------------------------------*/
/*          END OF FLIE         (C) COPYRIGHT yyyyyyyxz@gmail.com             */
/*----------------------------------------------------------------------------*/
