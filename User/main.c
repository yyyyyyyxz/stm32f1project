/*
 *-----------------------------------------------------------------------------
 *            (C) Copyright yyyyyyyxz@gmail.com. All Rights Reserved
 *-----------------------------------------------------------------------------
 * File name   : main.c
 * Description : Protects_Templete
 * Author      : yyyyyyyxz@gmail.com
 * Update date : 2026.11.24
 *-----------------------------------------------------------------------------
 * Note        :
 *
 *
**/

/*----------------------------------------------------------------------------*/
/*                                 INCLUDES                                   */
/*----------------------------------------------------------------------------*/
#include "init.h"
#include "menu.h"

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
 * Function: main
 * Params: None
 * Returns: None
 * Notes: None
 */
int main(void)
{
    Delay_TimerMs key_tick;
    Delay_TimerMs led_tick;

    System_Init();      /* 系统初始化 */
    Device_Init();      /* 设备初始化 */
    Menu_Init();        /* 菜单初始化 */
    Delay_TimerMsStart(&key_tick, 10);                 /* 10ms 扫一次按键 */
    Delay_TimerMsStart(&led_tick, Menu_Speed());       /* 灯的节拍 */

    while (1)
    {
        if (Delay_TimerMsExpired(&key_tick))
        {
            Delay_TimerMsStart(&key_tick, 10);
            Menu_OnKey(Key_Scan());
        }

        if (Delay_TimerMsExpired(&led_tick))
        {
            Delay_TimerMsStart(&led_tick, Menu_Speed());
            Menu_LedStep();
        }
    }
}


/*----------------------------------------------------------------------------*/
/*          END OF FLIE         (C) COPYRIGHT yyyyyyyxz@gmail.com             */
/*----------------------------------------------------------------------------*/
