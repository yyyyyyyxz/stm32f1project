/*
 *-----------------------------------------------------------------------------
 *            (C) Copyright yyyyyyyxz@gmail.com. All Rights Reserved
 *-----------------------------------------------------------------------------
 * File name   : vision.c
 * Description : 解析 USART2 上的目标坐标
 * Author      : yyyyyyyxz@gmail.com
 * Update date : 2026.12.07
 *-----------------------------------------------------------------------------
 * Note        : 例：12,80 或 [12,80]。以回车或换行结束
 *
**/

/*----------------------------------------------------------------------------*/
/*                                 INCLUDES                                   */
/*----------------------------------------------------------------------------*/
#include "./BSP/VISION/vision.h"
#include "./BSP/USART/usart.h"

/*----------------------------------------------------------------------------*/
/*                                DECLARATION                                 */
/*----------------------------------------------------------------------------*/
static char s_line[VISION_LINE_LEN];
static uint8_t s_len;
static int16_t s_x = -1;
static int16_t s_y = -1;
static uint32_t s_last_ms;
static uint8_t s_fresh;

static int vision_number(const char **text);
static void vision_parse(void);

/*----------------------------------------------------------------------------*/
/*                                   DATA                                     */
/*----------------------------------------------------------------------------*/
/* None */

/*----------------------------------------------------------------------------*/
/*                                 FUNCTION                                   */
/*----------------------------------------------------------------------------*/
/**
 * 功能: 从文本里读一个整数
 * 参数: text 当前指针，读完后前移
 * 返回: 读到的数；没有数字时返回 -32768
 * 说明: 跳过空格和方括号
 */
static int vision_number(const char **text)
{
    int value = 0;
    int sign = 1;
    uint8_t any = 0U;

    while ((**text == ' ') || (**text == '[') || (**text == ']'))
    {
        (*text)++;
    }
    if (**text == '-')
    {
        sign = -1;
        (*text)++;
    }
    while ((**text >= '0') && (**text <= '9'))
    {
        value = value * 10 + (**text - '0');
        (*text)++;
        any = 1U;
    }
    if (any == 0U)
    {
        return -32768;
    }
    return sign * value;
}

/**
 * 功能: 把一行解析成 x、y
 * 参数: None
 * 返回: None
 * 说明: 两个数都有效才更新
 */
static void vision_parse(void)
{
    const char *text = s_line;
    int x;
    int y;

    s_line[s_len] = '\0';
    x = vision_number(&text);
    while ((*text == ' ') || (*text == ','))
    {
        text++;
    }
    y = vision_number(&text);
    if ((x > -1000) && (x < 1000) && (y > -1000) && (y < 1000) && (x != -32768) && (y != -32768))
    {
        s_x = (int16_t)x;
        s_y = (int16_t)y;
        s_last_ms = HAL_GetTick();
        s_fresh = 1U;
    }
}

/**
 * 功能: 取出 USART2 的字节并维护坐标有效期
 * 参数: None
 * 返回: None
 * 说明: 500ms 没有新行就丢掉旧坐标，避免小车追着旧目标跑
 */
void Vision_Task(void)
{
    uint8_t data;

    while (Usart2_Read(&data) != 0U)
    {
        if ((data == '\n') || (data == '\r'))
        {
            if (s_len > 0U)
            {
                vision_parse();
            }
            s_len = 0U;
        }
        else if (s_len < (VISION_LINE_LEN - 1U))
        {
            s_line[s_len++] = (char)data;
        }
        else
        {
            s_len = 0U;
        }
    }

    if ((s_fresh != 0U) && ((HAL_GetTick() - s_last_ms) > 500U))
    {
        s_x = -1;
        s_y = -1;
        s_fresh = 0U;
    }
}

/**
 * 功能: 读取最近的目标坐标
 * 参数: x、y 可以为 NULL
 * 返回: None
 * 说明: 无效时写入 -1
 */
void Vision_Get(int16_t *x, int16_t *y)
{
    if (x != NULL)
    {
        *x = s_x;
    }
    if (y != NULL)
    {
        *y = s_y;
    }
}

/*----------------------------------------------------------------------------*/
/*          END OF FLIE         (C) COPYRIGHT yyyyyyyxz@gmail.com             */
/*----------------------------------------------------------------------------*/
