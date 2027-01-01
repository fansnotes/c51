#include "homework.h"
#include "ds1302.h"
#include "lcd1602.h"
#include "delay.h"

/* ==========================================================================
 * 时钟应用：显示模式（作业 1）与编辑模式（作业 2）
 *
 * 时间全部以 BCD 码保存在 DS1302Time 中，显示时直接拆高/低 4 位成 ASCII，
 * 调整时先 BCD -> 十进制、按字段上下限加减，再十进制 -> BCD 写回。
 * ========================================================================== */
#define KEY_DEBOUNCE_MS  20U
#define POLL_STEP_MS     10U
#define REFRESH_MS       200U
#define FIELD_COUNT      7U

#define KEY_K1  1U
#define KEY_K2  2U
#define KEY_K3  3U
#define KEY_K4  4U

typedef enum
{
    FIELD_YEAR = 0U,
    FIELD_MONTH,
    FIELD_DAY,
    FIELD_HOUR,
    FIELD_MIN,
    FIELD_SEC,
    FIELD_WEEK
} ClockField;

static DS1302Time g_time;

/* 各字段在 LCD1602 上的光标位置（行、列，均从 1 开始；两位字段指向十位） */
static const uint8_t FIELD_CURSOR_LINE[FIELD_COUNT] = {
    1U, 1U, 1U, 2U, 2U, 2U, 2U
};
static const uint8_t FIELD_CURSOR_COL[FIELD_COUNT] = {
    6U, 11U, 14U, 6U, 9U, 12U, 16U
};

/** 读取当前按下的独立按键编号；无按键返回 0。 */
static uint8_t RawKey(void)
{
    if (!KEY_MODE) { return KEY_K1; }
    if (!KEY_NEXT) { return KEY_K2; }
    if (!KEY_DEC)  { return KEY_K3; }
    if (!KEY_INC)  { return KEY_K4; }
    return 0U;
}

/**
 * 在 timeoutMs 内等待一次有效按键：20ms 消抖并阻塞等待松手，
 * 超时返回 0；无需定时器，DS1302 自身持续走时。
 */
static uint8_t KeyWait(uint16_t timeoutMs)
{
    uint16_t waited = 0U;

    while (waited < timeoutMs)
    {
        uint8_t key = RawKey();
        if (key != 0U)
        {
            delay_ms(KEY_DEBOUNCE_MS);
            if (RawKey() == key)
            {
                while (RawKey() != 0U)
                {
                    delay_ms(POLL_STEP_MS);
                }
                return key;
            }
        }
        delay_ms(POLL_STEP_MS);
        waited = (uint16_t)(waited + POLL_STEP_MS);
    }
    return 0U;
}

/**
 * 按 BCD 高/低 4 位直接拼出两位数字字符，省去十进制转换。
 */
static void AppendBcd2(char *dst, uint8_t bcd)
{
    dst[0] = (char)('0' + ((bcd >> 4) & 0x0FU));
    dst[1] = (char)('0' + (bcd & 0x0FU));
}

/**
 * 渲染完整时钟画面：
 *   显示模式：第一行 "DATE YYYY-MM-DD"，第二行 "TIME HH:MM:SS Wn"；
 *   编辑模式：第一行改为 "SET  YYYY-MM-DD"，列位置与显示模式完全一致。
 *   W1~W7 表示周一~周日，对应 DS1302 星期寄存器 1~7。
 */
static void RenderClock(uint8_t editing)
{
    char buf[17];
    uint16_t year;

    buf[0] = editing ? 'S' : 'D';
    buf[1] = editing ? 'E' : 'A';
    buf[2] = editing ? 'T' : 'T';
    buf[3] = editing ? ' ' : 'E';
    buf[4] = ' ';

    year = (uint16_t)(2000U + DS1302_BcdToDec(g_time.year));
    buf[5] = (char)('0' + (year / 1000U));
    buf[6] = (char)('0' + ((year / 100U) % 10U));
    buf[7] = (char)('0' + ((year / 10U) % 10U));
    buf[8] = (char)('0' + (year % 10U));
    buf[9] = '-';
    AppendBcd2(&buf[10], g_time.month);
    buf[12] = '-';
    AppendBcd2(&buf[13], g_time.day);
    buf[15] = '\0';
    LCDShowString(1U, 1U, buf);

    buf[0] = 'T';
    buf[1] = 'I';
    buf[2] = 'M';
    buf[3] = 'E';
    buf[4] = ' ';
    AppendBcd2(&buf[5], g_time.hour);
    buf[7] = ':';
    AppendBcd2(&buf[8], g_time.min);
    buf[10] = ':';
    AppendBcd2(&buf[11], g_time.sec);
    buf[13] = ' ';
    buf[14] = 'W';
    buf[15] = (char)('0' + (g_time.week & 0x0FU));
    buf[16] = '\0';
    LCDShowString(2U, 1U, buf);
}

/** 返回 2000+year 年 month 月的天数（2000~2099 闰年即 year%4==0）。 */
static uint8_t DaysInMonth(uint8_t yearBcd, uint8_t monthBcd)
{
    static const uint8_t DAYS[12] = {
        31U, 28U, 31U, 30U, 31U, 30U, 31U, 31U, 30U, 31U, 30U, 31U
    };
    uint8_t month = DS1302_BcdToDec(monthBcd);
    uint8_t year = DS1302_BcdToDec(yearBcd);

    if (month < 1U)  { month = 1U; }
    if (month > 12U) { month = 12U; }
    if ((month == 2U) && ((year % 4U) == 0U))
    {
        return 29U;
    }
    return DAYS[month - 1U];
}

/** 由年/月/日推算星期（1=周一…7=周日，兼容 2000~2099）。 */
static uint8_t CalcWeekday(uint8_t yearBcd, uint8_t monthBcd, uint8_t dayBcd)
{
    static const uint8_t MONTH_OFFSET[12] = {
        0U, 3U, 2U, 5U, 0U, 3U, 5U, 1U, 4U, 6U, 2U, 4U
    };
    uint16_t year = (uint16_t)(2000U + DS1302_BcdToDec(yearBcd));
    uint8_t month = DS1302_BcdToDec(monthBcd);
    uint8_t day = DS1302_BcdToDec(dayBcd);
    uint8_t w;

    if (month < 3U)
    {
        year--;
    }
    w = (uint8_t)((year + year / 4U - year / 100U + year / 400U +
                   MONTH_OFFSET[month - 1U] + day) % 7U);
    return (w == 0U) ? 7U : w;   /* 公式 0=周日，转成 7=周日 */
}

/** 编辑指定字段 +1 或 -1，到上下限回绕，并同步日期合法性与星期。 */
static void AdjustField(ClockField field, int8_t delta)
{
    uint8_t *target;
    uint8_t minVal = 0U;
    uint8_t maxVal = 0U;
    uint8_t val;

    switch (field)
    {
        case FIELD_YEAR:  target = &g_time.year;  minVal = 0U; maxVal = 99U; break;
        case FIELD_MONTH: target = &g_time.month; minVal = 1U; maxVal = 12U; break;
        case FIELD_DAY:   target = &g_time.day;   minVal = 1U;
                          maxVal = DaysInMonth(g_time.year, g_time.month); break;
        case FIELD_HOUR:  target = &g_time.hour;  minVal = 0U; maxVal = 23U; break;
        case FIELD_MIN:   target = &g_time.min;   minVal = 0U; maxVal = 59U; break;
        case FIELD_SEC:   target = &g_time.sec;   minVal = 0U; maxVal = 59U; break;
        default:          target = &g_time.week;  minVal = 1U; maxVal = 7U;  break;
    }

    val = DS1302_BcdToDec(*target);
    if (delta > 0)
    {
        val = (val >= maxVal) ? minVal : (uint8_t)(val + 1U);
    }
    else
    {
        val = (val <= minVal) ? maxVal : (uint8_t)(val - 1U);
    }
    *target = DS1302_DecToBcd(val);

    /* 改年/月后若日超出新月份天数，钳制到月末 */
    if ((field == FIELD_YEAR) || (field == FIELD_MONTH))
    {
        uint8_t maxDay = DaysInMonth(g_time.year, g_time.month);
        if (DS1302_BcdToDec(g_time.day) > maxDay)
        {
            g_time.day = DS1302_DecToBcd(maxDay);
        }
    }

    if ((field == FIELD_YEAR) || (field == FIELD_MONTH) || (field == FIELD_DAY))
    {
        g_time.week = CalcWeekday(g_time.year, g_time.month, g_time.day);
    }
}

void ClockInit(void)
{
    LCDInit();
    DS1302_Init();
    LCDSetDisplayMode(LCD_DISPLAY_ON);
}

void ClockDisplayMode(void)
{
    LCDSetDisplayMode(LCD_DISPLAY_ON);

    for (;;)
    {
        DS1302_ReadTime(&g_time);
        RenderClock(0U);

        /* 每 10ms 检查一次按键，累计 200ms 刷新一次时钟 */
        if (KeyWait(REFRESH_MS) == KEY_K1)
        {
            return;             /* 切到编辑模式 */
        }
    }
}

void ClockEditMode(void)
{
    ClockField field = FIELD_YEAR;
    uint8_t key;

    LCDSetDisplayMode(LCD_DISPLAY_BLINK);

    for (;;)
    {
        DS1302_ReadTime(&g_time);
        RenderClock(1U);
        LCDSetCursor(FIELD_CURSOR_LINE[field], FIELD_CURSOR_COL[field]);

        key = KeyWait(REFRESH_MS);
        switch (key)
        {
            case KEY_K1:        /* 保存并回到显示模式 */
                DS1302_WriteTime(&g_time);
                return;
            case KEY_K2:        /* 年 -> 月 -> 日 -> 时 -> 分 -> 秒 -> 周 -> 年 */
                field = (ClockField)((field + 1U) % FIELD_COUNT);
                break;
            case KEY_K3:
                AdjustField(field, -1);
                DS1302_WriteTime(&g_time);
                break;
            case KEY_K4:
                AdjustField(field, 1);
                DS1302_WriteTime(&g_time);
                break;
            default:
                break;
        }
    }
}
