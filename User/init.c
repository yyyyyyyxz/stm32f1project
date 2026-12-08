/*
 *-----------------------------------------------------------------------------
 *            (C) Copyright yyyyyyyxz@gmail.com. All Rights Reserved 
 *-----------------------------------------------------------------------------
 * File name   : init.c
 * Description : 初始化代码管理
 * Author      : yyyyyyyxz@gmail.com
 * Update date : 2026.11.17
 *-----------------------------------------------------------------------------
 * Note        :
 *
 *
**/

/*----------------------------------------------------------------------------*/
/*                                 INCLUDES                                   */
/*----------------------------------------------------------------------------*/
#include "init.h"

/*----------------------------------------------------------------------------*/
/*                                DECLARATION                                 */
/*----------------------------------------------------------------------------*/
/* None */

/*----------------------------------------------------------------------------*/
/*                                   DATA                                     */
/*----------------------------------------------------------------------------*/
/* None */

/*----------------------------------------------------------------------------*/
/*                                 FUNCTION                                   */
/*----------------------------------------------------------------------------*/
/**
 * 功能: 系统初始化
 * 参数: None
 * 返回: None
 * 说明: None
 */
void System_Init(void)
{
    HAL_Init();                                           /* HAL       Init */
    SystemClock_Config(RCC_PLL_MUL9);                  	  /* System    Init */
    Delay_Init((uint16_t)(SystemCoreClock / 1000000U)); 	/* Delays    Init */
}

/**
 * 功能: 设备初始化
 * 参数: None
 * 返回: None
 * 说明: None
 */
void Device_Init(void)
{
		if (DEVICE_LED)
			Led_Init();                            /* LED   Init */
		if (DEVICE_KEY)
			Key_Init();                            /* KEY   Init */
		if (DEVICE_USART)
			Usart_Init(9600);			   						   /* USART3 蓝牙遥控 */
		if (DEVICE_VISION)
			Usart2_Init(115200);                   /* USART2 视觉坐标 */
		if (DEVICE_MOTOR)
			Motor_Init();                          /* 四轮电机 */
		if (DEVICE_OLED)
			Oled_Init(OLED_MODE_SOFT, OLED_SOFT_SCL_Pin, OLED_SOFT_SDA_Pin);
		if (DEVICE_HCSR04)
			Hcsr04_Init();
		if (DEVICE_SERVO)
		{
			Sg90_Init();
			Sg90_SetAngle(90U);
		}
}

/*----------------------------------------------------------------------------*/
/*          END OF FLIE         (C) COPYRIGHT yyyyyyyxz@gmail.com             */
/*----------------------------------------------------------------------------*/

