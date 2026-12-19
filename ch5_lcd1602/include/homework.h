#ifndef __HOMEWORK_H__
#define __HOMEWORK_H__

#include <mcs51/stc89.h>
#include <stdint.h>

/**
 * LCD1602 硬件连接（依据 reference/开发板原理图/STC89C52RC开发板原理图.pdf）：
 *
 * 接口 J2 共 16 脚，采用 8 位并行方式：
 *   1 GND、2 VCC、3 VO（对比度由板载 RJ1 电位器调节）、
 *   4 RS、5 RW、6 E、7~14 DB0~DB7、
 *   15 BGVCC（背光正极接 VCC）、16 BGGND（背光地接 GND）。
 *
 * 经主控 J22 / J25 连接到 STC89C52RC：
 *   LCD_RS  -> P2.6          寄存器选择：0=写命令，1=写数据
 *   LCD_RW  -> P2.5          读写选择：0=写，1=读；本工程只写不读，恒为 0
 *   LCD_EN  -> P2.7          使能信号，下降沿锁存
 *   LCD_DP  -> P0            8 位数据总线 P0.0~P0.7
 *
 * P0 口已由板上 10K 排阻上拉到 VCC，可直接作为数据总线；因不使用读操作，
 * RW 固定输出 0，无需切换 P0 的输入/输出方向。
 */
#define LCD_RS P2_6
#define LCD_RW P2_5
#define LCD_EN P2_7
#define LCD_DP P0   // LCD1602 数据引脚

/**
 * HD44780（LCD1602 控制器）常用指令码，按 8 位数据长度配置。
 */
#define LCD_CLEAR_DISPLAY 0x01U  /* 清屏 */
#define LCD_RETURN_HOME   0x02U  /* 光标归位 */
#define LCD_ENTRY_MODE    0x06U  /* 写入后地址自动加 1，显示不整体移动 */
#define LCD_DISPLAY_OFF   0x08U  /* 关显示（光标、闪烁同时关闭） */
#define LCD_DISPLAY_ON    0x0CU  /* 开显示，关光标与闪烁 */
#define LCD_FUNCTION_SET  0x38U  /* 8 位数据、2 行、5x8 点阵字体 */
#define LCD_SET_DDRAM     0x80U  /* 设置 DDRAM 地址（最高位固定为 1） */

/* 两行显示的 DDRAM 起始地址 */
#define LCD_ROW1_BASE 0x00U
#define LCD_ROW2_BASE 0x40U

/**
 * @brief LCD显示初始化
 * 
 */
void LCDInit(void);
/**
  * @brief  在LCD1602指定位置上显示一个字符
  * @param  line 行位置，范围：1~2
  * @param  col 列位置，范围：1~16
  * @param  ch 要显示的字符
  *
  */
void LCDShowChar(uint8_t line,uint8_t col,char ch);

/**
 * @brief 在LCD1602指定位置上显示一个字符串
 * 
 * @param line 行位置，范围：1~2
 * @param col 列位置，范围：1~16
 * @param str 要显示的字符串
 *
 */
void LCDShowString(uint8_t line,uint8_t col,char *str);

/**
  * @brief  在LCD1602指定位置开始显示所给数字
  * @param  line 起始行位置，范围：1~2
  * @param  col 起始列位置，范围：1~16
  * @param  num 要显示的数字，范围：0~65535
  * @param  len 要显示数字的长度，范围：1~5
  *
  */
void LCDShowNum(uint8_t line,uint8_t col,uint32_t num ,uint8_t len);

/**
  * @brief  在LCD1602指定位置开始以有符号十进制显示所给数字
  * @param  line 起始行位置，范围：1~2
  * @param  col 起始列位置，范围：1~16
  * @param  num 要显示的数字，范围：-32768~32767
  * @param  len 要显示数字的长度，范围：1~5
  * 
  */
void LCDShowSignedNum(uint8_t line,uint8_t col,int num ,uint8_t len);

/**
  * @brief  在LCD1602指定位置开始以十六进制显示所给数字
  * @param  line 起始行位置，范围：1~2
  * @param  col 起始列位置，范围：1~16
  * @param  num 要显示的数字，范围：0~0xFFFF
  * @param  len 要显示数字的长度，范围：1~4
  * 
  */
void LCDShowHexNum(uint8_t line,uint8_t col,uint32_t num ,uint8_t len);

/**
  * @brief  在LCD1602指定位置开始以二进制显示所给数字
  * @param  line 起始行位置，范围：1~2
  * @param  col 起始列位置，范围：1~16
  * @param  num 要显示的数字，范围：0~1111 1111 1111 1111
  * @param  len 要显示数字的长度，范围：1~16
  * 
  */
void LCDShowBinNum(uint8_t line,uint8_t col,uint32_t num ,uint8_t len);

#endif