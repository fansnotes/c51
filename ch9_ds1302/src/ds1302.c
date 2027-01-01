#include "ds1302.h"
#include "delay.h"

/*
 * DS1302 三线同步串行时序（依据官方手册与开发攻略 §25.3.1）：
 *   - CE 由低变高开启一次传输，传输结束拉低 CE；
 *   - 命令字与写数据均在 SCLK 上升沿采样，从低位 bit0 开始；
 *   - 读数据时，写命令第 8 个上升沿后的下降沿即把 D0 送上 IO，
 *     随后每个 SCLK 下降沿依次输出下一位，同样从低位开始。
 *
 * 11.0592MHz / 12T 下单个机器周期约 1.085us，两次 NOP 加上端口操作
 * 可以保证 SCLK 高/低电平宽度满足 DS1302 的 tCH/tCL 最小要求。
 */
#define DS1302_CLOCK_NOP()  do { NOP(); NOP(); } while (0)

void DS1302_WriteByte(uint8_t addr, uint8_t dat)
{
    uint8_t i;

    DS1302_CE = 0;
    DS1302_SCLK = 0;
    NOP();
    DS1302_CE = 1;          /* CE 上升沿开启传输 */
    DS1302_CLOCK_NOP();

    for (i = 0U; i < 8U; i++)
    {
        DS1302_IO = (addr & 0x01U) ? 1 : 0;
        addr >>= 1;
        DS1302_CLOCK_NOP();
        DS1302_SCLK = 1;    /* 上升沿写入命令位 */
        DS1302_CLOCK_NOP();
        DS1302_SCLK = 0;
        DS1302_CLOCK_NOP();
    }

    for (i = 0U; i < 8U; i++)
    {
        DS1302_IO = (dat & 0x01U) ? 1 : 0;
        dat >>= 1;
        DS1302_CLOCK_NOP();
        DS1302_SCLK = 1;    /* 上升沿写入数据位 */
        DS1302_CLOCK_NOP();
        DS1302_SCLK = 0;
        DS1302_CLOCK_NOP();
    }

    DS1302_CE = 0;          /* 拉低 CE 结束本次传输 */
    NOP();
}

uint8_t DS1302_ReadByte(uint8_t addr)
{
    uint8_t i;
    uint8_t value = 0U;

    DS1302_CE = 0;
    DS1302_SCLK = 0;
    NOP();
    DS1302_CE = 1;
    DS1302_CLOCK_NOP();

    for (i = 0U; i < 8U; i++)
    {
        DS1302_IO = (addr & 0x01U) ? 1 : 0;
        addr >>= 1;
        DS1302_CLOCK_NOP();
        DS1302_SCLK = 1;    /* 上升沿写入命令位 */
        DS1302_CLOCK_NOP();
        DS1302_SCLK = 0;    /* 第 8 个下降沿后 D0 已送上 IO */
        DS1302_CLOCK_NOP();
    }

    for (i = 0U; i < 8U; i++)
    {
        if (DS1302_IO)
        {
            value = (uint8_t)(value | (uint8_t)(1U << i));
        }
        DS1302_SCLK = 1;    /* 上升沿使 DS1302 输出下一位 */
        DS1302_CLOCK_NOP();
        DS1302_SCLK = 0;    /* 下降沿数据稳定可读 */
        DS1302_CLOCK_NOP();
    }

    DS1302_CE = 0;
    /*
     * 官方代码强调：P3.4（IO）没有外接上拉电阻，读完后给 IO 一个
     * 由低到高的脉冲，确保 DS1302 释放数据线，避免影响下一次传输。
     */
    DS1302_SCLK = 1;
    NOP();
    DS1302_IO = 0;
    NOP();
    DS1302_IO = 1;
    NOP();

    return value;
}

uint8_t DS1302_BcdToDec(uint8_t bcd)
{
    return (uint8_t)(((bcd >> 4) & 0x0FU) * 10U + (bcd & 0x0FU));
}

uint8_t DS1302_DecToBcd(uint8_t dec)
{
    return (uint8_t)(((dec / 10U) << 4) | (dec % 10U));
}

void DS1302_ReadTime(DS1302Time *t)
{
    t->sec   = (uint8_t)(DS1302_ReadByte(DS1302_CMD_SEC_R)  & 0x7FU); /* 屏蔽 CH */
    t->min   = (uint8_t)(DS1302_ReadByte(DS1302_CMD_MIN_R)  & 0x7FU);
    t->hour  = (uint8_t)(DS1302_ReadByte(DS1302_CMD_HOUR_R) & 0x3FU); /* 24 小时制 */
    t->day   = (uint8_t)(DS1302_ReadByte(DS1302_CMD_DAY_R)  & 0x3FU);
    t->month = (uint8_t)(DS1302_ReadByte(DS1302_CMD_MONTH_R)& 0x1FU);
    t->week  = (uint8_t)(DS1302_ReadByte(DS1302_CMD_WEEK_R) & 0x07U);
    t->year  = DS1302_ReadByte(DS1302_CMD_YEAR_R);
}

void DS1302_WriteTime(const DS1302Time *t)
{
    /* 写之前必须先解除写保护 */
    DS1302_WriteByte(DS1302_CMD_WP_W, 0x00U);

    DS1302_WriteByte(DS1302_CMD_SEC_W,   (uint8_t)(t->sec   & 0x7FU)); /* CH=0 启动时钟 */
    DS1302_WriteByte(DS1302_CMD_MIN_W,   (uint8_t)(t->min   & 0x7FU));
    DS1302_WriteByte(DS1302_CMD_HOUR_W,  (uint8_t)(t->hour  & 0x3FU)); /* 24 小时制 */
    DS1302_WriteByte(DS1302_CMD_DAY_W,   (uint8_t)(t->day   & 0x3FU));
    DS1302_WriteByte(DS1302_CMD_MONTH_W, (uint8_t)(t->month & 0x1FU));
    DS1302_WriteByte(DS1302_CMD_WEEK_W,  (uint8_t)(t->week  & 0x07U));
    DS1302_WriteByte(DS1302_CMD_YEAR_W,  t->year);

    /* 写完重新开启写保护 */
    DS1302_WriteByte(DS1302_CMD_WP_W, DS1302_WP_BIT);
}

void DS1302_Init(void)
{
    uint8_t ch;

    DS1302_CE = 0;
    DS1302_SCLK = 0;
    DS1302_IO = 0;
    delay_ms(2);            /* 上电稳定 */

    DS1302_WriteByte(DS1302_CMD_WP_W, 0x00U);   /* 关闭写保护 */
    ch = DS1302_ReadByte(DS1302_CMD_SEC_R);

    if ((ch & DS1302_CH_BIT) != 0U)
    {
        /* 首次上电 / 时钟停振：写入默认时间 2027-01-01 03:01:01 星期五 */
        DS1302Time defaultTime = {
            0x01U,  /* sec   */
            0x01U,  /* min   */
            0x03U,  /* hour  */
            0x01U,  /* day   */
            0x01U,  /* month */
            0x05U,  /* week: 2027-01-01 为周五 */
            0x27U   /* year: 2027 */
        };
        DS1302_WriteTime(&defaultTime);
    }
    else
    {
        /* 时钟已在运行：保留 DS1302 内部真实时间，只重新打开写保护 */
        DS1302_WriteByte(DS1302_CMD_WP_W, DS1302_WP_BIT);
    }
}
