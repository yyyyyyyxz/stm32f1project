/*
 *-----------------------------------------------------------------------------
 *            (C) Copyright yyyyyyyxz@gmail.com. All Rights Reserved
 *-----------------------------------------------------------------------------
 * File name   : car.c
 * Description : 串口1麦轮遥控。键盘 WASD 平移，QE 旋转
 * Author      : yyyyyyyxz@gmail.com
 * Update date : 2026.12.07
 *-----------------------------------------------------------------------------
 * Note        : X 型麦轮，从上往下看：
 *               前进四轮同向；左平移为左前-、右前+、左后+、右后-；
 *               逆时针为左前-、右前+、左后-、右后+。
 *
**/

/*----------------------------------------------------------------------------*/
/*                                 INCLUDES                                   */
/*----------------------------------------------------------------------------*/
#include "./BSP/CAR/car.h"
#include "./BSP/USART/usart.h"
#include "./BSP/MOTOR/motor.h"

/*----------------------------------------------------------------------------*/
/*                                DECLARATION                                 */
/*----------------------------------------------------------------------------*/
static int8_t s_vx;
static int8_t s_vy;
static int8_t s_wz;
static uint8_t s_scale = CAR_SPEED;
static uint8_t s_hold;
static uint8_t s_frame;
static uint8_t s_bits;
static uint32_t s_last_ms;

static void car_send(void);
static void car_drive(void);
static void car_apply(int8_t vx, int8_t vy, int8_t wz);
static void car_stop(void);
static void car_apply_bits(uint8_t bits);
static void car_on_byte(uint8_t data);
static uint16_t car_put_i16(char *dst, int16_t value);
static int16_t car_wheel(int8_t sum);

/*----------------------------------------------------------------------------*/
/*                                   DATA                                     */
/*----------------------------------------------------------------------------*/
/* None */

/*----------------------------------------------------------------------------*/
/*                                 FUNCTION                                   */
/*----------------------------------------------------------------------------*/
/**
 * 功能: 把有符号数写成十进制文本
 * 参数: dst 写入位置，value 数值
 * 返回: 写入的字符数
 * 说明: 只服务应答帧，速度不会超过三位数
 */
static uint16_t car_put_i16(char *dst, int16_t value)
{
    char tmp[6];
    uint16_t n = 0U;
    uint16_t mag;
    uint8_t i = 0U;

    if (value < 0)
    {
        dst[n++] = '-';
        mag = (uint16_t)(-(int32_t)value);
    }
    else
    {
        mag = (uint16_t)value;
    }

    do
    {
        tmp[i++] = (char)('0' + (mag % 10U));
        mag /= 10U;
    } while ((mag != 0U) && (i < (uint8_t)sizeof(tmp)));

    while (i > 0U)
    {
        dst[n++] = tmp[--i];
    }

    return n;
}

/**
 * 功能: 把单个轴分量换成车轮速度并限幅
 * 参数: sum 该轮的轴相加结果，范围 -3~3
 * 返回: -CAR_SPEED~CAR_SPEED
 * 说明: 单方向满速。两个方向叠在一起时不超过满速
 */
static int16_t car_wheel(int8_t sum)
{
    int16_t speed = (int16_t)((int16_t)sum * (int16_t)s_scale);

    if (speed > (int16_t)s_scale)
    {
        return (int16_t)s_scale;
    }
    if (speed < (int16_t)(-((int16_t)s_scale)))
    {
        return (int16_t)(-((int16_t)s_scale));
    }
    return speed;
}

/**
 * 功能: 应答当前车体速度和四轮目标
 * 参数: None
 * 返回: None
 * 说明: 格式 #vx,vy,wz,fl,fr,rl,rr。只在方向变化时发送
 */
static void car_send(void)
{
    char buf[40];
    int16_t wheel[4];
    uint16_t n = 0U;
    uint8_t i;

    Car_GetWheel(wheel);
    buf[n++] = '#';
    n = (uint16_t)(n + car_put_i16(&buf[n], s_vx));
    buf[n++] = ',';
    n = (uint16_t)(n + car_put_i16(&buf[n], s_vy));
    buf[n++] = ',';
    n = (uint16_t)(n + car_put_i16(&buf[n], s_wz));
    for (i = 0U; i < 4U; i++)
    {
        buf[n++] = ',';
        n = (uint16_t)(n + car_put_i16(&buf[n], wheel[i]));
    }
    buf[n++] = '\r';
    buf[n++] = '\n';
    Usart_Send((const uint8_t *)buf, n);
}

/**
 * 功能: 把当前四轮目标写到电机
 * 参数: None
 * 返回: None
 * 说明: 方向变化和停车都会走到这里
 */
static void car_drive(void)
{
    int16_t wheel[4];

    Car_GetWheel(wheel);
    Motor_Write(wheel);
}

/**
 * 功能: 写入新的车体速度
 * 参数: vx 右为正，vy 前为正，wz 逆时针为正，各为 -1、0、1
 * 返回: None
 * 说明: 相同指令只刷新掉线计时，不重复应答
 */
static void car_apply(int8_t vx, int8_t vy, int8_t wz)
{
    uint8_t changed;

    changed = (uint8_t)((vx != s_vx) || (vy != s_vy) || (wz != s_wz));
    s_vx = vx;
    s_vy = vy;
    s_wz = wz;
    s_last_ms = HAL_GetTick();
    s_hold = 1U;
    if (changed != 0U)
    {
        car_send();
        car_drive();
    }
}

/**
 * 功能: 停车并应答一次
 * 参数: None
 * 返回: None
 * 说明: 已经停着时不再发送
 */
static void car_stop(void)
{
    s_hold = 0U;
    if ((s_vx == 0) && (s_vy == 0) && (s_wz == 0))
    {
        return;
    }

    s_vx = 0;
    s_vy = 0;
    s_wz = 0;
    car_send();
    car_drive();
}

/**
 * 功能: 按按键位合成速度
 * 参数: bits 见 CAR_BIT_W 等
 * 返回: None
 * 说明: W 与 S、A 与 D、Q 与 E 同时按下时该轴为 0
 */
static void car_apply_bits(uint8_t bits)
{
    int8_t vx = 0;
    int8_t vy = 0;
    int8_t wz = 0;

    if ((bits & CAR_BIT_D) != 0U)
    {
        vx++;
    }
    if ((bits & CAR_BIT_A) != 0U)
    {
        vx--;
    }
    if ((bits & CAR_BIT_W) != 0U)
    {
        vy++;
    }
    if ((bits & CAR_BIT_S) != 0U)
    {
        vy--;
    }
    if ((bits & CAR_BIT_Q) != 0U)
    {
        wz++;
    }
    if ((bits & CAR_BIT_E) != 0U)
    {
        wz--;
    }

    if ((vx == 0) && (vy == 0) && (wz == 0))
    {
        car_stop();
        s_last_ms = HAL_GetTick();
        return;
    }

    car_apply(vx, vy, wz);
}

/**
 * 功能: 处理一个键盘字节
 * 参数: data 原始字节，大小写都可以
 * 返回: None
 * 说明: 一个字母就是一个完整方向，麦轮的平移和旋转分开
 */
static void car_on_key(uint8_t data)
{
    if ((data >= 'a') && (data <= 'z'))
    {
        data = (uint8_t)(data - (uint8_t)('a' - 'A'));
    }

    switch (data)
    {
    case 'W':
    case 'F':
        car_apply(0, 1, 0);
        break;
    case 'S':
    case 'B':
        car_apply(0, -1, 0);
        break;
    case 'A':
        car_apply(-1, 0, 0);
        break;
    case 'D':
        car_apply(1, 0, 0);
        break;
    case 'Q':
    case 'Z':
        car_apply(0, 0, 1);
        break;
    case 'E':
    case 'R':
        car_apply(0, 0, -1);
        break;
    case 'X':
    case ' ':
    case '0':
        car_stop();
        break;
    default:
        break;
    }
}

/**
 * 功能: 解析键盘字母或三字节组合帧
 * 参数: data 串口新字节
 * 返回: None
 * 说明: 帧没收齐时如果又来了字母，丢掉半帧，避免把按键吃掉
 */
static void car_on_byte(uint8_t data)
{
    if (s_frame == 1U)
    {
        s_bits = data;
        s_frame = 2U;
        return;
    }

    if (s_frame == 2U)
    {
        s_frame = 0U;
        if (data == CAR_FRAME_TAIL)
        {
            car_apply_bits(s_bits);
        }
        else
        {
            car_on_key(data);
        }
        return;
    }

    if (data == CAR_FRAME_HEAD)
    {
        s_frame = 1U;
        return;
    }

    car_on_key(data);
}

/**
 * 功能: 读取遥控并在掉线时停车
 * 参数: None
 * 返回: None
 * 说明: 放在主循环里，不要放进中断
 */
void Car_Feed(uint8_t data)
{
    car_on_byte(data);
}

/**
 * 功能: 由自动模式直接指定车体速度
 * 参数: vx、vy、wz 为 -1、0、1，scale 为 0~100
 * 返回: None
 * 说明: 会刷新掉线计时。相同方向不重复应答
 */
void Car_SetMotion(int8_t vx, int8_t vy, int8_t wz, uint8_t scale)
{
    if (scale > CAR_SPEED)
    {
        scale = CAR_SPEED;
    }

    s_scale = scale;
    car_apply(vx, vy, wz);
    car_drive();
}

/**
 * 功能: 立即停车
 * 参数: None
 * 返回: None
 * 说明: 已经停着时不再应答
 */
void Car_StopNow(void)
{
    car_stop();
}

void Car_Task(void)
{
#if CAR_LINK_TIMEOUT_MS > 0U
    if ((s_hold != 0U) && ((HAL_GetTick() - s_last_ms) > CAR_LINK_TIMEOUT_MS))
    {
        car_stop();
    }
#endif
}

/**
 * 功能: 读取车体三个速度方向
 * 参数: vx、vy、wz 可以为 NULL
 * 返回: None
 * 说明: 数值只有 -1、0、1
 */
void Car_GetTwist(int8_t *vx, int8_t *vy, int8_t *wz)
{
    if (vx != NULL)
    {
        *vx = s_vx;
    }
    if (vy != NULL)
    {
        *vy = s_vy;
    }
    if (wz != NULL)
    {
        *wz = s_wz;
    }
}

/**
 * 功能: 把车体速度分解成四个麦轮
 * 参数: wheel 长度至少 4，顺序左前、右前、左后、右后
 * 返回: None
 * 说明: 右为正、前为正、逆时针为正
 */
void Car_GetWheel(int16_t wheel[4])
{
    if (wheel == NULL)
    {
        return;
    }

    wheel[0] = car_wheel((int8_t)(s_vy + s_vx - s_wz));
    wheel[1] = car_wheel((int8_t)(s_vy - s_vx + s_wz));
    wheel[2] = car_wheel((int8_t)(s_vy - s_vx - s_wz));
    wheel[3] = car_wheel((int8_t)(s_vy + s_vx + s_wz));
}

/**
 * 功能: 判断小车是否还在动
 * 参数: None
 * 返回: 1 有速度，0 已停车
 * 说明: None
 */
uint8_t Car_IsMoving(void)
{
    if ((s_vx != 0) || (s_vy != 0) || (s_wz != 0))
    {
        return 1U;
    }
    return 0U;
}

/*----------------------------------------------------------------------------*/
/*          END OF FLIE         (C) COPYRIGHT yyyyyyyxz@gmail.com             */
/*----------------------------------------------------------------------------*/
