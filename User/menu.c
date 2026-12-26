/*
 *-----------------------------------------------------------------------------
 *            (C) Copyright yyyyyyyxz@gmail.com. All Rights Reserved
 *-----------------------------------------------------------------------------
 * File name   : menu.c
 * Description : 三级菜单。第一级选类别，第二级选花样，第三级跑灯。
 * Author      : yyyyyyyxz@gmail.com
 * Update date : 2026.11.24
 *-----------------------------------------------------------------------------
 * Note        : 字库没有这些汉字，屏幕用英文短名。
 *
**/

#include "menu.h"
#include "./BSP/LED/led.h"
#include "./BSP/KEY/key.h"
#include "./BSP/OLED/oled.h"

#define MENU_LINE_CHARS             21U
#define SPEED_MIN_MS                50U
#define SPEED_MAX_MS                400U
#define SPEED_STEP_MS               50U

typedef enum
{
    PAGE_ROOT = 0,
    PAGE_CHASE,
    PAGE_FLOW,
    PAGE_BLINK,
    PAGE_RUN
} page_t;

typedef enum
{
    PAT_CHASE_TO8 = 0,
    PAT_CHASE_TO1,
    PAT_CHASE_BOUNCE,
    PAT_FLOW_TO8,
    PAT_FLOW_TO1,
    PAT_FLOW_FILL,
    PAT_BLINK_ALL,
    PAT_BLINK_ODD,
    PAT_BLINK_MEET
} pattern_t;

typedef struct
{
    const char *name;
    pattern_t pattern;
} leaf_t;

static const char *const s_root_name[] = {
    "Chase",
    "Flow",
    "Blink"
};

static const leaf_t s_chase[] = {
    { "1 to 8",  PAT_CHASE_TO8 },
    { "8 to 1",  PAT_CHASE_TO1 },
    { "Bounce",  PAT_CHASE_BOUNCE }
};

static const leaf_t s_flow[] = {
    { "Bar to 8", PAT_FLOW_TO8 },
    { "Bar to 1", PAT_FLOW_TO1 },
    { "Fill",     PAT_FLOW_FILL }
};

static const leaf_t s_blink[] = {
    { "All",    PAT_BLINK_ALL },
    { "OddEven", PAT_BLINK_ODD },
    { "Meet",   PAT_BLINK_MEET }
};

static page_t s_page = PAGE_ROOT;
static page_t s_parent = PAGE_CHASE;
static uint8_t s_cursor_root;
static uint8_t s_cursor_sub;
static pattern_t s_pattern = PAT_CHASE_TO8;
static uint8_t s_step;
static int8_t s_dir = 1;
static uint8_t s_phase;
static uint8_t s_paused;
static uint16_t s_speed_ms = 150U;

static void copy_text(char *dst, const char *src)
{
    uint8_t i = 0U;

    while ((src[i] != '\0') && (i < MENU_LINE_CHARS))
    {
        dst[i] = src[i];
        i++;
    }
    while (i < MENU_LINE_CHARS)
    {
        dst[i] = ' ';
        i++;
    }
    dst[MENU_LINE_CHARS] = '\0';
}

static void show_line(uint8_t y, const char *text)
{
    char line[MENU_LINE_CHARS + 1U];

    copy_text(line, text);
    Oled_ShowString(0, y, line, 12);
}

static void append_u16(char *dst, uint16_t value)
{
    char rev[5];
    uint8_t n = 0U;
    uint8_t i;

    if (value == 0U)
    {
        dst[0] = '0';
        dst[1] = '\0';
        return;
    }

    while ((value > 0U) && (n < 5U))
    {
        rev[n] = (char)('0' + (value % 10U));
        n++;
        value = (uint16_t)(value / 10U);
    }
    for (i = 0U; i < n; i++)
    {
        dst[i] = rev[n - 1U - i];
    }
    dst[n] = '\0';
}

static const leaf_t *leaf_table(page_t page)
{
    if (page == PAGE_FLOW)
    {
        return s_flow;
    }
    if (page == PAGE_BLINK)
    {
        return s_blink;
    }
    return s_chase;
}

static const char *page_title(page_t page)
{
    if (page == PAGE_CHASE)
    {
        return "CHASE";
    }
    if (page == PAGE_FLOW)
    {
        return "FLOW";
    }
    if (page == PAGE_BLINK)
    {
        return "BLINK";
    }
    return "MENU";
}

static void pattern_reset(void)
{
    s_step = 0U;
    s_dir = 1;
    s_phase = 0U;
    if (s_pattern == PAT_FLOW_TO1)
    {
        s_step = 5U;
    }
}

static void show_item(uint8_t y, uint8_t selected, const char *name)
{
    char line[MENU_LINE_CHARS + 1U];
    uint8_t n = 0U;

    line[0] = (selected != 0U) ? '>' : ' ';
    while ((name[n] != '\0') && ((uint8_t)(n + 1U) < MENU_LINE_CHARS))
    {
        line[n + 1U] = name[n];
        n++;
    }
    line[n + 1U] = '\0';
    show_line(y, line);
}

static void show_speed(void)
{
    char line[MENU_LINE_CHARS + 1U];
    char num[6];
    const char *prefix = "Speed ";
    uint8_t i = 0U;
    uint8_t k = 0U;

    append_u16(num, s_speed_ms);
    while (prefix[i] != '\0')
    {
        line[i] = prefix[i];
        i++;
    }
    while (num[k] != '\0')
    {
        line[i] = num[k];
        i++;
        k++;
    }
    line[i++] = 'm';
    line[i++] = 's';
    line[i] = '\0';
    show_line(12, line);
}

static void menu_draw(void)
{
    uint8_t i;

    if (s_page == PAGE_RUN)
    {
        const leaf_t *leaf = leaf_table(s_parent);

        show_line(0, leaf[s_cursor_sub].name);
        show_speed();
        show_line(24, (s_paused != 0U) ? "Pause" : "Run");
        show_line(36, (s_paused != 0U) ? "1+ 2- 3Run 4Bk" : "1+ 2- 3Stop 4Bk");
        show_line(48, " ");
        return;
    }

    show_line(0, page_title(s_page));
    if (s_page == PAGE_ROOT)
    {
        for (i = 0U; i < 3U; i++)
        {
            show_item((uint8_t)(12U + i * 12U), (i == s_cursor_root) ? 1U : 0U, s_root_name[i]);
        }
    }
    else
    {
        const leaf_t *leaf = leaf_table(s_page);

        for (i = 0U; i < 3U; i++)
        {
            show_item((uint8_t)(12U + i * 12U), (i == s_cursor_sub) ? 1U : 0U, leaf[i].name);
        }
    }
    show_line(48, "1Up 2Dn 3Ok 4Bk");
}

static uint8_t move_bar(int8_t dir)
{
    uint8_t mask = (uint8_t)(0x07U << s_step);

    if (dir > 0)
    {
        s_step = (s_step >= 5U) ? 0U : (uint8_t)(s_step + 1U);
    }
    else
    {
        s_step = (s_step == 0U) ? 5U : (uint8_t)(s_step - 1U);
    }
    return mask;
}

static void led_step(void)
{
    uint8_t mask = 0U;

    switch (s_pattern)
    {
    case PAT_CHASE_TO8:
        mask = (uint8_t)(1U << s_step);
        s_step = (uint8_t)((s_step + 1U) % LED_COUNT);
        break;

    case PAT_CHASE_TO1:
        mask = (uint8_t)(1U << s_step);
        s_step = (s_step == 0U) ? (uint8_t)(LED_COUNT - 1U) : (uint8_t)(s_step - 1U);
        break;

    case PAT_CHASE_BOUNCE:
        mask = (uint8_t)(1U << s_step);
        if (s_dir > 0)
        {
            s_step++;
            if (s_step >= (LED_COUNT - 1U))
            {
                s_dir = -1;
            }
        }
        else if (s_step == 0U)
        {
            s_dir = 1;
            s_step = 1U;
        }
        else
        {
            s_step--;
            if (s_step == 0U)
            {
                s_dir = 1;
            }
        }
        break;

    case PAT_FLOW_TO8:
        mask = move_bar(1);
        break;

    case PAT_FLOW_TO1:
        mask = move_bar(-1);
        break;

    case PAT_FLOW_FILL:
        if (s_step >= LED_COUNT)
        {
            s_step = 0U;
        }
        mask = (uint8_t)((1U << (s_step + 1U)) - 1U);
        s_step++;
        break;

    case PAT_BLINK_ALL:
        mask = (s_phase != 0U) ? 0xFFU : 0U;
        s_phase ^= 1U;
        break;

    case PAT_BLINK_ODD:
        mask = (s_phase != 0U) ? 0x55U : 0xAAU;
        s_phase ^= 1U;
        break;

    case PAT_BLINK_MEET:
        mask = (uint8_t)((1U << s_step) | (1U << (7U - s_step)));
        if (s_dir > 0)
        {
            s_step++;
            if (s_step >= 3U)
            {
                s_dir = -1;
            }
        }
        else if (s_step == 0U)
        {
            s_dir = 1;
            s_step = 1U;
        }
        else
        {
            s_step--;
            if (s_step == 0U)
            {
                s_dir = 1;
            }
        }
        break;

    default:
        break;
    }

    Led_SetMask(mask);
}

void Menu_Init(void)
{
    menu_draw();
}

uint16_t Menu_Speed(void)
{
    return s_speed_ms;
}

void Menu_LedStep(void)
{
    if ((s_page != PAGE_RUN) || (s_paused != 0U))
    {
        return;
    }
    led_step();
}

static void enter_run(void)
{
    s_pattern = leaf_table(s_page)[s_cursor_sub].pattern;
    s_parent = s_page;
    s_paused = 0U;
    pattern_reset();
    s_page = PAGE_RUN;
    led_step();
}

static void leave_run(void)
{
    s_page = s_parent;
    s_paused = 0U;
    Led_SetMask(0);
}

static void on_root(uint8_t key)
{
    if ((key == KEY1_PRESSED) && (s_cursor_root > 0U))
    {
        s_cursor_root--;
    }
    else if ((key == KEY2_PRESSED) && (s_cursor_root < 2U))
    {
        s_cursor_root++;
    }
    else if (key == KEY3_PRESSED)
    {
        s_cursor_sub = 0U;
        if (s_cursor_root == 0U)
        {
            s_page = PAGE_CHASE;
        }
        else if (s_cursor_root == 1U)
        {
            s_page = PAGE_FLOW;
        }
        else
        {
            s_page = PAGE_BLINK;
        }
    }
}

static void on_list(uint8_t key)
{
    if ((key == KEY1_PRESSED) && (s_cursor_sub > 0U))
    {
        s_cursor_sub--;
    }
    else if ((key == KEY2_PRESSED) && (s_cursor_sub < 2U))
    {
        s_cursor_sub++;
    }
    else if (key == KEY3_PRESSED)
    {
        enter_run();
    }
    else if (key == KEY4_PRESSED)
    {
        s_page = PAGE_ROOT;
    }
}

static void on_run(uint8_t key)
{
    if ((key == KEY1_PRESSED) && (s_speed_ms > SPEED_MIN_MS))
    {
        s_speed_ms = (uint16_t)(s_speed_ms - SPEED_STEP_MS);
    }
    else if ((key == KEY2_PRESSED) && (s_speed_ms < SPEED_MAX_MS))
    {
        s_speed_ms = (uint16_t)(s_speed_ms + SPEED_STEP_MS);
    }
    else if (key == KEY3_PRESSED)
    {
        s_paused ^= 1U;
    }
    else if (key == KEY4_PRESSED)
    {
        leave_run();
    }
}

void Menu_OnKey(uint8_t key)
{
    if (key == KEY_NONE)
    {
        return;
    }

    if (s_page == PAGE_ROOT)
    {
        on_root(key);
    }
    else if (s_page == PAGE_RUN)
    {
        on_run(key);
    }
    else
    {
        on_list(key);
    }
    menu_draw();
}
