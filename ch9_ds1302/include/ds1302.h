#ifndef __DS1302_H__
#define __DS1302_H__

#include <mcs51/stc89.h>
#include <stdint.h>

/* ==========================================================================
 * DS1302 硬件连接（依据 reference/开发板原理图/STC89C52RC开发板原理图.pdf 中 U3，
 * 以及 reference/普中51单片机开发攻略.pdf 第 25 章）：
 *
 *   DS1302_IO    (I/O,  2脚) -> P3.4   双向数据线
 *   DS1302_CE    (CE,   5脚) -> P3.5   片选/复位（高电平有效）
 *   DS1302_SCLK  (SCLK, 7脚) -> P3.6   串行时钟
 *   X1/X2 外接 32.768kHz 晶振 Y1，VCC1 为备用电源（本板默认无外接电池）
 *
 * 注意：P3.4~P3.6 与 ch8 的 74HC595（SER/RCLK/SRCLK）共用同一组引脚，
 * 两者不可在同一程序里同时驱动；本章输出设备是 LCD1602（P0 + P2.5~P2.7），不冲突。
 * ========================================================================== */
#define DS1302_IO    P3_4
#define DS1302_CE    P3_5
#define DS1302_SCLK  P3_6

/* 时钟/日历寄存器读写命令：bit7=1，bit6=0(时钟寄存器)，bit1..5=地址，bit0=1读/0写 */
#define DS1302_CMD_SEC_W   0x80U
#define DS1302_CMD_SEC_R   0x81U
#define DS1302_CMD_MIN_W   0x82U
#define DS1302_CMD_MIN_R   0x83U
#define DS1302_CMD_HOUR_W  0x84U
#define DS1302_CMD_HOUR_R  0x85U
#define DS1302_CMD_DAY_W   0x86U
#define DS1302_CMD_DAY_R   0x87U
#define DS1302_CMD_MONTH_W 0x88U
#define DS1302_CMD_MONTH_R 0x89U
#define DS1302_CMD_WEEK_W  0x8AU
#define DS1302_CMD_WEEK_R  0x8BU
#define DS1302_CMD_YEAR_W  0x8CU
#define DS1302_CMD_YEAR_R  0x8DU
#define DS1302_CMD_WP_W    0x8EU
#define DS1302_CMD_WP_R    0x8FU

#define DS1302_WP_BIT      0x80U   /* 写保护寄存器最高位：1=禁止写 */
#define DS1302_CH_BIT      0x80U   /* 秒寄存器最高位：1=时钟停振，0=运行 */

/**
 * @brief DS1302 日历时间，全部以 BCD 码存储（高 4 位十位、低 4 位个位）。
 *
 * year 为 0~99，表示 2000+year；week 为 1~7（1=周一，7=周日）。
 * 保持在 BCD 域内是为了读写寄存器时无需来回转换；显示/运算时再调用
 * DS1302_BcdToDec() / DS1302_DecToBcd()。
 */
typedef struct
{
    uint8_t sec;    /* BCD 00~59，bit7 为 CH 运行标志 */
    uint8_t min;    /* BCD 00~59 */
    uint8_t hour;   /* BCD 00~23（24 小时制，bit7=0） */
    uint8_t day;    /* BCD 01~31 */
    uint8_t month;  /* BCD 01~12 */
    uint8_t week;   /* BCD 01~07 */
    uint8_t year;   /* BCD 00~99（2000+year） */
} DS1302Time;

/**
 * @brief 初始化 GPIO 与 DS1302 时钟。
 *
 * 先关闭写保护，检查秒寄存器的 CH 位：若时钟停振（首次上电或备份电源耗尽），
 * 写入默认时间 2027-01-01 03:01:01 并启动时钟；若时钟已在运行，保留原时间，
 * 不覆盖真实时间。最后重新打开写保护防止误写。
 */
void DS1302_Init(void);

/** @brief 读取全部 7 个日历/时钟寄存器到 t（自动屏蔽秒寄存器的 CH 位）。 */
void DS1302_ReadTime(DS1302Time *t);

/** @brief 写入全部 7 个日历/时钟寄存器（自动清 CH 位使时钟运行）。 */
void DS1302_WriteTime(const DS1302Time *t);

/** @brief 单字节写：addr 为命令字，dat 为数据。 */
void DS1302_WriteByte(uint8_t addr, uint8_t dat);

/** @brief 单字节读：addr 为命令字（bit0 须为 1）。 */
uint8_t DS1302_ReadByte(uint8_t addr);

/** @brief BCD 转十进制（如 0x59 -> 59）。 */
uint8_t DS1302_BcdToDec(uint8_t bcd);

/** @brief 十进制转 BCD（如 59 -> 0x59）。 */
uint8_t DS1302_DecToBcd(uint8_t dec);

#endif /* __DS1302_H__ */
