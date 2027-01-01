#ifndef __LCD1602_H__
#define __LCD1602_H__

#include <mcs51/stc89.h>
#include <stdint.h>

/* ==========================================================================
 * LCD1602 硬件连接（与 ch5_lcd1602 一致，依据原理图 J2/J22/J25）：
 *   LCD_RS -> P2.6，LCD_RW -> P2.5（只写，恒为 0），LCD_EN -> P2.7，
 *   LCD_DP -> P0（8 位并行数据总线，板上 10K 排阻上拉）。
 * ========================================================================== */
#define LCD_RS P2_6
#define LCD_RW P2_5
#define LCD_EN P2_7
#define LCD_DP P0

/* HD44780 常用指令码（8 位数据接口） */
#define LCD_CLEAR_DISPLAY      0x01U
#define LCD_RETURN_HOME        0x02U
#define LCD_ENTRY_MODE         0x06U
#define LCD_DISPLAY_OFF        0x08U
#define LCD_DISPLAY_ON         0x0CU  /* 开显示、关光标与闪烁 */
#define LCD_DISPLAY_CURSOR     0x0EU  /* 开显示 + 下划线光标 */
#define LCD_DISPLAY_BLINK      0x0FU  /* 开显示 + 下划线光标 + 闪烁（编辑模式用） */
#define LCD_FUNCTION_SET       0x38U  /* 8 位、2 行、5x8 点阵 */
#define LCD_SET_DDRAM          0x80U

#define LCD_ROW1_BASE          0x00U
#define LCD_ROW2_BASE          0x40U

/** @brief 初始化 LCD1602（等待上电复位、三次 0x30 同步、功能与显示设置）。 */
void LCDInit(void);

/** @brief 在指定位置显示单个字符，line=1~2，col=1~16。 */
void LCDShowChar(uint8_t line, uint8_t col, char ch);

/** @brief 在指定位置显示字符串，line=1~2，col=1~16。 */
void LCDShowString(uint8_t line, uint8_t col, char *str);

/** @brief 设置光标位置（编辑模式用它把闪烁光标移动到当前字段）。 */
void LCDSetCursor(uint8_t line, uint8_t col);

/** @brief 设置显示/光标模式，如 LCD_DISPLAY_ON 或 LCD_DISPLAY_BLINK。 */
void LCDSetDisplayMode(uint8_t mode);

/** @brief 在指定位置显示 len 位十进制数（右对齐、前导补 0）。 */
void LCDShowNum(uint8_t line, uint8_t col, uint32_t num, uint8_t len);

#endif /* __LCD1602_H__ */
