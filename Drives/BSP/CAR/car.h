/*------------------------------------------------------------------------------
 * File name   : car.h
 * Author      : yyyyyyyxz@gmail.com
 * Copyright(C): yyyyyyyxz@gmail.com. All rights reserved.
 *------------------------------------------------------------------------------
 */
#ifndef __CAR_H__
#define __CAR_H__
/*----------------------------------------------------------------------------*/
/*                                 INCLUDES                                   */
/*----------------------------------------------------------------------------*/
#include "./SYSTEM/sys/sys.h"

/*----------------------------------------------------------------------------*/
/*                                   DATA                                     */
/*----------------------------------------------------------------------------*/
/* 串口3（PB10 发送、PB11 接收，9600）遥控麦轮。键盘一次发一个字母，方向互斥：
 *   W 前进    S 后退
 *   A 左平移  D 右平移
 *   Q 逆时针  E 顺时针
 *   X、空格、0 停车
 * 上位机要同时平移和旋转时，发三字节帧：0xAA、按键位、0x55。
 * 按键位：bit0 W，bit1 S，bit2 A，bit3 D，bit4 Q，bit5 E。相反的两位互相抵消。
 * 右为正，前为正，逆时针为正。轮序为左前、右前、左后、右后，范围 -100~100。
 * 按住时请至少每 200ms 重发一次。超过 CAR_LINK_TIMEOUT_MS 没有新指令就停车。
 */
#define CAR_SPEED                    100
#define CAR_LINK_TIMEOUT_MS          800U

#define CAR_FRAME_HEAD               0xAAU
#define CAR_FRAME_TAIL               0x55U
#define CAR_BIT_W                    0x01U
#define CAR_BIT_S                    0x02U
#define CAR_BIT_A                    0x04U
#define CAR_BIT_D                    0x08U
#define CAR_BIT_Q                    0x10U
#define CAR_BIT_E                    0x20U

/*----------------------------------------------------------------------------*/
/*                           FUNCTION DECLARATION                             */
/*----------------------------------------------------------------------------*/
void Car_Task(void);                              /* 掉线超时停车，不读串口 */
void Car_Feed(uint8_t data);                      /* 送入一个遥控字节 */
void Car_SetMotion(int8_t vx, int8_t vy, int8_t wz, uint8_t scale); /* 自动模式直接给速度 */
void Car_StopNow(void);                           /* 立即停车 */
void Car_GetTwist(int8_t *vx, int8_t *vy, int8_t *wz); /* 读当前速度方向，各为 -1、0、1 */
void Car_GetWheel(int16_t wheel[4]);              /* 读四轮目标速度 */
uint8_t Car_IsMoving(void);                       /* 1: 有任一方向在动 */

#endif /* __CAR_H__ */

/*----------------------------------------------------------------------------*/
/*          END OF FLIE         (C) COPYRIGHT yyyyyyyxz@gmail.com             */
/*----------------------------------------------------------------------------*/
