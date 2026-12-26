/*------------------------------------------------------------------------------
 * File name   : menu.h
 * Author      : yyyyyyyxz@gmail.com
 * Copyright(C): yyyyyyyxz@gmail.com. All rights reserved.
 *------------------------------------------------------------------------------
 */
#ifndef __MENU_H__
#define __MENU_H__

#include <stdint.h>

void Menu_Init(void);
void Menu_OnKey(uint8_t key);
void Menu_LedStep(void);
uint16_t Menu_Speed(void);

#endif /* __MENU_H__ */

/*----------------------------------------------------------------------------*/
/*          END OF FLIE         (C) COPYRIGHT yyyyyyyxz@gmail.com             */
/*----------------------------------------------------------------------------*/
