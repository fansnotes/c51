#include "lcd1602.h"
#include "delay.h"

/**
 * 写命令：RS=0、RW=0，数据送上 P0 后 EN 下降沿锁存。
 * 普通指令约 37us、清屏/归位约 1.52ms，统一留 2ms 余量。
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

/** 写显示数据：仅 RS=1，与写命令的时序相同。 */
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

void LCDInit(void)
{
    delay_ms(20);               /* 等待 LCD1602 自身复位完成 (>15ms) */

    LCDWriteCommand(0x30U);
    delay_ms(5);
    LCDWriteCommand(0x30U);
    delay_us(150);
    LCDWriteCommand(0x30U);

    LCDWriteCommand(LCD_FUNCTION_SET);
    LCDWriteCommand(LCD_DISPLAY_OFF);
    LCDWriteCommand(LCD_CLEAR_DISPLAY);
    delay_ms(10);
    LCDWriteCommand(LCD_ENTRY_MODE);
    LCDWriteCommand(LCD_RETURN_HOME);
    LCDWriteCommand(LCD_DISPLAY_ON);
}

void LCDSetCursor(uint8_t line, uint8_t col)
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

void LCDSetDisplayMode(uint8_t mode)
{
    LCDWriteCommand(mode);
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

    if (len > 5U)
    {
        len = 5U;
    }

    for (i = 0U; i < len; i++)
    {
        digits[i] = (uint8_t)(num % 10U);
        num /= 10U;
    }

    LCDSetCursor(line, col);
    while (len > 0U)
    {
        len--;
        LCDWriteData((uint8_t)('0' + digits[len]));
    }
}
