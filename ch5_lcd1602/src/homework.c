#include "homework.h"
#include "delay.h"

/**
 * 辅助函数（内部使用，不在 homework.h 中声明）：向 LCD1602 写入一条命令。
 *
 * 写命令/写数据的公共时序：
 *   RS、RW 建立 -> 数据送上 P0 -> EN 拉高 -> 延时 -> EN 拉低（下降沿锁存）。
 * 指令执行时间：普通指令约 37us，清屏/归位约 1.52ms，
 * 统一延时 2ms 留足余量；清屏后在 LCDInit 中再额外延时。
 */
static void LCDWriteCommand(uint8_t command)
{
    LCD_EN = 0;
    LCD_RS = 0;
    LCD_RW = 0;
    LCD_DP = command;

    delay_us(10);
    LCD_EN = 1;
    delay_us(10);
    LCD_EN = 0;

    delay_ms(2);
}

/**
 * 辅助函数（内部使用，不在 homework.h 中声明）：向 LCD1602 写入一个显示字符。
 *
 * 与 LCDWriteCommand 的差别仅在于 RS=1；RW 仍为 0，
 * 字符写入当前 DDRAM 地址后地址自动加 1。
 */
static void LCDWriteData(uint8_t dat)
{
    LCD_EN = 0;
    LCD_RS = 1;
    LCD_RW = 0;
    LCD_DP = dat;

    delay_us(10);
    LCD_EN = 1;
    delay_us(10);
    LCD_EN = 0;

    delay_ms(1);
}

/**
 * 辅助函数（内部使用，不在 homework.h 中声明）：把行列位置转换为 DDRAM 地址。
 *
 * 把 1~2 行、1~16 列转换为 DDRAM 地址：
 * 行 1 从 0x00 开始，行 2 从 0x40 开始；列号减 1 得到 0~15 的偏移。
 */
static void LCDSetCursor(uint8_t line, uint8_t col)
{
    uint8_t address;

    if (col < 1U)
    {
        col = 1U;
    }
    else if (col > 16U)
    {
        col = 16U;
    }

    address = (uint8_t)((line == 1U ? LCD_ROW1_BASE : LCD_ROW2_BASE) + (col - 1U));
    LCDWriteCommand((uint8_t)(LCD_SET_DDRAM | address));
}

/**
 * 辅助函数（内部使用，不在 homework.h 中声明）：把 0~15 的半字节转换为 ASCII 字符。
 * 直接计算而不查表，避免额外占用内存。
 */
static uint8_t LCDHexDigit(uint8_t value)
{
    return (uint8_t)(value < 10U ? ('0' + value) : ('A' + value - 10U));
}

void LCDInit(void)
{
    /* 上电后等待 LCD1602 自身复位完成（要求 >15ms） */
    delay_ms(20);

    /* 8 位接口初始化流程：连续三次写入 0x30 */
    LCDWriteCommand(0x30U);
    delay_ms(5);
    LCDWriteCommand(0x30U);
    delay_us(150);
    LCDWriteCommand(0x30U);

    /* 功能设置：8 位数据、2 行显示、5x8 点阵字体 */
    LCDWriteCommand(LCD_FUNCTION_SET);
    LCDWriteCommand(LCD_DISPLAY_OFF);
    LCDWriteCommand(LCD_CLEAR_DISPLAY);
    delay_ms(10);               /* 清屏指令最长约 1.52ms */
    LCDWriteCommand(LCD_ENTRY_MODE);
    LCDWriteCommand(LCD_RETURN_HOME);
    LCDWriteCommand(LCD_DISPLAY_ON);
}

void LCDShowChar(uint8_t line, uint8_t col, char ch)
{
    LCDSetCursor(line, col);
    LCDWriteData((uint8_t)ch);
}

void LCDShowString(uint8_t line, uint8_t col, char *str)
{
    LCDSetCursor(line, col);

    while (*str != '\0')
    {
        LCDWriteData((uint8_t)*str);
        str++;
    }
}

void LCDShowNum(uint8_t line, uint8_t col, uint32_t num, uint8_t len)
{
    uint8_t digits[5];
    uint8_t i;

    if (len > 5U)               /* uint32_t 的 5 位十进制足以覆盖题目范围 0~65535 */
    {
        len = 5U;
    }

    /* 先由低位到高位取出 len 位数字 */
    for (i = 0U; i < len; i++)
    {
        digits[i] = (uint8_t)(num % 10U);
        num /= 10U;
    }

    /* 逆序输出，实现右对齐；高位不足时自然显示前导 0 */
    LCDSetCursor(line, col);
    while (len > 0U)
    {
        len--;
        LCDWriteData((uint8_t)('0' + digits[len]));
    }
}

void LCDShowSignedNum(uint8_t line, uint8_t col, int num, uint8_t len)
{
    uint16_t magnitude;

    if (len > 5U)
    {
        len = 5U;
    }

    /*
     * 先固定显示一个符号位：非负显示 '+'，负数显示 '-'。
     * 再显示 len 位幅值（右对齐、前导补 0）；符号位不计入 len。
     */
    LCDSetCursor(line, col);
    if (num < 0)
    {
        /* 先提升到 32 位再取负，避免 -32768 在 16 位 int 上溢出 */
        magnitude = (uint16_t)(-(int32_t)num);
        LCDWriteData('-');
    }
    else
    {
        magnitude = (uint16_t)num;
        LCDWriteData('+');
    }

    LCDShowNum(line, (uint8_t)(col + 1U), magnitude, len);
}

void LCDShowHexNum(uint8_t line, uint8_t col, uint32_t num, uint8_t len)
{
    uint8_t digits[4];
    uint8_t i;

    if (len > 4U)               /* 32 位数值最多 8 位十六进制，题目范围 0~0xFFFF 用 4 位 */
    {
        len = 4U;
    }

    for (i = 0U; i < len; i++)
    {
        digits[i] = (uint8_t)(num & 0x0FU);
        num >>= 4;
    }

    LCDSetCursor(line, col);
    while (len > 0U)
    {
        len--;
        LCDWriteData(LCDHexDigit(digits[len]));
    }
}

void LCDShowBinNum(uint8_t line, uint8_t col, uint32_t num, uint8_t len)
{
    uint8_t bits[16];
    uint8_t i;

    if (len > 16U)
    {
        len = 16U;
    }

    for (i = 0U; i < len; i++)
    {
        bits[i] = (uint8_t)(num & 1U);
        num >>= 1;
    }

    LCDSetCursor(line, col);
    while (len > 0U)
    {
        len--;
        LCDWriteData((uint8_t)('0' + bits[len]));
    }
}
