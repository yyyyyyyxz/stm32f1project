/*
 *-----------------------------------------------------------------------------
 *            (C) Copyright yyyyyyyxz@gmail.com. All Rights Reserved
 *-----------------------------------------------------------------------------
 * File name   : app.c
 * Description : 菜单、自动追踪、手动驾驶。原工程的阻塞菜单改成主循环里的状态
 * Author      : yyyyyyyxz@gmail.com
 * Update date : 2026.12.07
 *-----------------------------------------------------------------------------
 * Note        : 超声打开时，太近就不再前进，平移和后退仍可用，方便退出
 *
**/

/*----------------------------------------------------------------------------*/
/*                                 INCLUDES                                   */
/*----------------------------------------------------------------------------*/
#include "app.h"
#include "./BSP/OLED/oled.h"
#include "./BSP/USART/usart.h"
#include "./BSP/CAR/car.h"
#include "./BSP/HCSR04/hcsr04.h"
#include "./BSP/SG90/sg90.h"
#include "./BSP/VISION/vision.h"
#include "./SYSTEM/delay/delay.h"

/*----------------------------------------------------------------------------*/
/*                                DECLARATION                                 */
/*----------------------------------------------------------------------------*/
#define APP_HOME                     0U
#define APP_AUTO                     1U
#define APP_MANUAL                   2U
#define APP_DRIVE                    3U

static uint8_t s_mode;
static uint8_t s_ultra;
static uint8_t s_servo;
static uint8_t s_camera;
static uint8_t s_bt = 1U;
static uint8_t s_dirty = 1U;
static int16_t s_dist = -1;
static Delay_TimerMs s_show;
static Delay_TimerMs s_range;

static uint8_t app_is(uint8_t data, char key);
static uint8_t app_blocked(uint8_t data);
static void app_stop(void);
static void app_auto(void);
static void app_key(uint8_t data);
static void app_put3(char *dst, int16_t value);
static void app_show(void);
static void app_append(char *dst, uint16_t *n, int16_t value);
static void app_report(void);

/*----------------------------------------------------------------------------*/
/*                                   DATA                                     */
/*----------------------------------------------------------------------------*/
/* None */

/*----------------------------------------------------------------------------*/
/*                                 FUNCTION                                   */
/*----------------------------------------------------------------------------*/
/**
 * 功能: 判断按键，不区分大小写
 * 参数: data 收到的字节，key 小写字母
 * 返回: 1 相同
 * 说明: None
 */
static uint8_t app_is(uint8_t data, char key)
{
    if ((data >= 'A') && (data <= 'Z'))
    {
        data = (uint8_t)(data - (uint8_t)('A' - 'a'));
    }
    return (uint8_t)(data == (uint8_t)key);
}

/**
 * 功能: 前方太近时禁止继续前进
 * 参数: data 遥控字节
 * 返回: 1 要丢掉这个前进指令
 * 说明: 后退、平移、旋转仍然放行
 */
static uint8_t app_blocked(uint8_t data)
{
    if ((s_ultra == 0U) || (s_dist < 0) || (s_dist >= HCSR04_NEAR_CM))
    {
        return 0U;
    }
    return (uint8_t)(app_is(data, 'w') || app_is(data, 'f'));
}

/**
 * 功能: 退出运动状态时停车
 * 参数: None
 * 返回: None
 * 说明: None
 */
static void app_stop(void)
{
    Car_StopNow();
    s_dirty = 1U;
}

/**
 * 功能: 按视觉坐标追踪
 * 参数: None
 * 返回: None
 * 说明: 摄像关闭或坐标失效时停车。阈值与原工程一致
 */
static void app_auto(void)
{
    int16_t x;
    int16_t y;

    Vision_Get(&x, &y);
    if (s_servo != 0U)
    {
        if (x < 0)
        {
            Sg90_SetAngle(90U);
        }
        else if (x > 160)
        {
            Sg90_SetAngle(180U);
        }
        else
        {
            Sg90_SetAngle((uint8_t)((uint16_t)x * 180U / 160U));
        }
    }

    if ((s_camera == 0U) || (x < 0) || (y < 0))
    {
        Car_StopNow();
        return;
    }
    if ((s_ultra != 0U) && (s_dist >= 0) && (s_dist < HCSR04_NEAR_CM))
    {
        Car_StopNow();
        return;
    }
    if (x < 70)
    {
        Car_SetMotion(0, 0, -1, 60U);
    }
    else if (x > 90)
    {
        Car_SetMotion(0, 0, 1, 60U);
    }
    else
    {
        Car_SetMotion(0, 1, 0, 70U);
    }
}

/**
 * 功能: 处理一个遥控字节
 * 参数: data 原始字节
 * 返回: None
 * 说明: 驾驶页才把运动键交给底盘。手动页里小写 d 进入驾驶，大写 D 切换舵机
 */
static void app_key(uint8_t data)
{
    if (data == 0x01U)
    {
        s_mode = APP_DRIVE;
        s_dirty = 1U;
        return;
    }
    if (data == 0x02U)
    {
        s_mode = APP_AUTO;
        s_camera = 1U;
        s_servo = 1U;
        s_dirty = 1U;
        return;
    }
    if (data == 0x04U)
    {
        s_ultra = (uint8_t)(s_ultra == 0U);
        s_dirty = 1U;
        return;
    }

    if (s_mode == APP_HOME)
    {
        if (app_is(data, 'a') != 0U)
        {
            s_mode = APP_AUTO;
            s_dirty = 1U;
        }
        else if (app_is(data, 'm') != 0U)
        {
            s_mode = APP_MANUAL;
            s_dirty = 1U;
        }
        return;
    }

    if (app_is(data, 't') != 0U)
    {
        s_mode = (s_mode == APP_DRIVE) ? APP_MANUAL : APP_HOME;
        app_stop();
        return;
    }

    if (s_mode == APP_MANUAL)
    {
        if (app_is(data, 'c') != 0U)
        {
            s_ultra = (uint8_t)(s_ultra == 0U);
        }
        else if (data == 'D')
        {
            s_servo = (uint8_t)(s_servo == 0U);
            if (s_servo == 0U)
            {
                Sg90_SetAngle(90U);
            }
        }
        else if (app_is(data, 'j') != 0U)
        {
            s_camera = (uint8_t)(s_camera == 0U);
        }
        else if (app_is(data, 'l') != 0U)
        {
            s_bt = (uint8_t)(s_bt == 0U);
        }
        else if (data == 'd')
        {
            s_mode = APP_DRIVE;
        }
        else
        {
            return;
        }
        s_dirty = 1U;
        return;
    }

    if (s_mode == APP_DRIVE)
    {
        if (app_blocked(data) != 0U)
        {
            Car_StopNow();
            return;
        }
        Car_Feed(data);
        s_dirty = 1U;
    }
}

/**
 * 功能: 把数字写成三位，负数写成 ---
 * 参数: dst 至少 4 字节，value 数值
 * 返回: None
 * 说明: None
 */
static void app_put3(char *dst, int16_t value)
{
    uint16_t mag;

    if (value < 0)
    {
        dst[0] = '-';
        dst[1] = '-';
        dst[2] = '-';
        dst[3] = '\0';
        return;
    }

    mag = (uint16_t)value;
    if (mag > 999U)
    {
        mag = 999U;
    }
    dst[0] = (char)('0' + (mag / 100U));
    dst[1] = (char)('0' + ((mag / 10U) % 10U));
    dst[2] = (char)('0' + (mag % 10U));
    dst[3] = '\0';
}

/**
 * 功能: 刷新 OLED
 * 参数: None
 * 返回: None
 * 说明: 200ms 一次，按键改变时立刻画
 */
static void app_show(void)
{
    char num[4];
    char line[17];
    int16_t x;
    int16_t y;
    int8_t vx;
    int8_t vy;
    int8_t wz;
    uint8_t i;

    if ((s_dirty == 0U) && (Delay_TimerMsExpired(&s_show) == 0U))
    {
        return;
    }
    s_dirty = 0U;
    Delay_TimerMsStart(&s_show, 200U);
    Oled_Clear();

    if (s_mode == APP_HOME)
    {
        Oled_ShowString(0U, 0U, "1 AUTO", 16U);
        Oled_ShowString(0U, 16U, "key a", 16U);
        Oled_ShowString(0U, 32U, "2 MANUAL", 16U);
        Oled_ShowString(0U, 48U, "key m", 16U);
    }
    else if (s_mode == APP_AUTO)
    {
        Vision_Get(&x, &y);
        Oled_ShowString(0U, 0U, "AUTO  t:back", 16U);
        app_put3(num, x);
        line[0] = 'X';
        line[1] = ':';
        line[2] = num[0];
        line[3] = num[1];
        line[4] = num[2];
        line[5] = ' ';
        line[6] = 'Y';
        line[7] = ':';
        app_put3(num, y);
        line[8] = num[0];
        line[9] = num[1];
        line[10] = num[2];
        line[11] = '\0';
        Oled_ShowString(0U, 16U, line, 16U);
        app_put3(num, s_dist);
        line[0] = 'D';
        line[1] = ':';
        line[2] = num[0];
        line[3] = num[1];
        line[4] = num[2];
        line[5] = ' ';
        line[6] = (s_camera != 0U) ? 'C' : '-';
        line[7] = (s_ultra != 0U) ? 'U' : '-';
        line[8] = (s_servo != 0U) ? 'S' : '-';
        line[9] = '\0';
        Oled_ShowString(0U, 32U, line, 16U);
        if (Car_IsMoving() != 0U)
        {
            Car_GetTwist(&vx, &vy, &wz);
            if (vy > 0)
            {
                Oled_ShowString(0U, 48U, "FORWARD", 16U);
            }
            else if (wz < 0)
            {
                Oled_ShowString(0U, 48U, "TURN R", 16U);
            }
            else if (wz > 0)
            {
                Oled_ShowString(0U, 48U, "TURN L", 16U);
            }
            else
            {
                Oled_ShowString(0U, 48U, "MOVE", 16U);
            }
        }
        else
        {
            Oled_ShowString(0U, 48U, "STOP", 16U);
        }
    }
    else if (s_mode == APP_MANUAL)
    {
        Oled_ShowString(0U, 0U, "MANU  t:back", 16U);
        line[0] = 'B';
        line[1] = (s_bt != 0U) ? '1' : '0';
        line[2] = ' ';
        line[3] = 'U';
        line[4] = (s_ultra != 0U) ? '1' : '0';
        line[5] = ' ';
        line[6] = 'C';
        line[7] = (s_camera != 0U) ? '1' : '0';
        line[8] = '\0';
        Oled_ShowString(0U, 16U, line, 16U);
        line[0] = 'S';
        line[1] = (s_servo != 0U) ? '1' : '0';
        line[2] = '\0';
        Oled_ShowString(0U, 32U, line, 16U);
        Oled_ShowString(0U, 48U, "d:drive", 16U);
    }
    else
    {
        Car_GetTwist(&vx, &vy, &wz);
        Oled_ShowString(0U, 0U, "DRIVE t:back", 16U);
        Oled_ShowString(0U, 16U, "WASD QE X", 16U);
        line[0] = (vx < 0) ? '-' : (vx > 0) ? '+' : '0';
        line[1] = ' ';
        line[2] = (vy < 0) ? '-' : (vy > 0) ? '+' : '0';
        line[3] = ' ';
        line[4] = (wz < 0) ? '-' : (wz > 0) ? '+' : '0';
        line[5] = '\0';
        Oled_ShowString(0U, 32U, line, 16U);
        app_put3(num, s_dist);
        line[0] = 'D';
        line[1] = ':';
        for (i = 0U; i < 3U; i++)
        {
            line[2U + i] = num[i];
        }
        line[5] = '\0';
        Oled_ShowString(0U, 48U, line, 16U);
    }

    Oled_Refresh();
}

/**
 * 功能: 把有符号数追加进上报文本
 * 参数: dst 缓冲，n 当前长度，value 数值
 * 返回: None
 * 说明: 只用于主控板发给体验端的短帧
 */
static void app_append(char *dst, uint16_t *n, int16_t value)
{
    char tmp[6];
    uint8_t i = 0U;
    uint16_t mag;

    if (value < 0)
    {
        dst[(*n)++] = '-';
        mag = (uint16_t)(-(int32_t)value);
    }
    else
    {
        mag = (uint16_t)value;
    }

    do
    {
        tmp[i++] = (char)('0' + (mag % 10U));
        mag = (uint16_t)(mag / 10U);
    } while ((mag != 0U) && (i < (uint8_t)sizeof(tmp)));

    while (i > 0U)
    {
        dst[(*n)++] = tmp[--i];
    }
}

/**
 * 功能: 把云台超声波和角度发给体验端
 * 参数: None
 * 返回: None
 * 说明: 帧为 *距离,角度,太近,模式,避障,云台跟随。距离无效时为 -1
 */
static void app_report(void)
{
    char buf[40];
    uint16_t n = 0U;
    uint8_t near = 0U;

    if ((s_dist >= 0) && (s_dist < HCSR04_NEAR_CM))
    {
        near = 1U;
    }

    buf[n++] = '*';
    app_append(buf, &n, s_dist);
    buf[n++] = ',';
    app_append(buf, &n, (int16_t)Sg90_GetAngle());
    buf[n++] = ',';
    app_append(buf, &n, (int16_t)near);
    buf[n++] = ',';
    app_append(buf, &n, (int16_t)s_mode);
    buf[n++] = ',';
    app_append(buf, &n, (int16_t)s_ultra);
    buf[n++] = ',';
    app_append(buf, &n, (int16_t)s_servo);
    buf[n++] = '\r';
    buf[n++] = '\n';
    Usart_Send((const uint8_t *)buf, n);
}

/**
 * 功能: 菜单、测距、视觉和底盘的一轮处理
 * 参数: None
 * 返回: None
 * 说明: 放在主循环，内部不再死等按键
 */
void App_Task(void)
{
    uint8_t data;

    Vision_Task();
    while (Usart_Read(&data) != 0U)
    {
        app_key(data);
    }

    if (Delay_TimerMsExpired(&s_range) != 0U)
    {
        Delay_TimerMsStart(&s_range, 200U);
        s_dist = Hcsr04_Distance();
        app_report();
        s_dirty = 1U;
    }

    if (s_mode == APP_AUTO)
    {
        app_auto();
    }
    Car_Task();
    app_show();
}

/*----------------------------------------------------------------------------*/
/*          END OF FLIE         (C) COPYRIGHT yyyyyyyxz@gmail.com             */
/*----------------------------------------------------------------------------*/
