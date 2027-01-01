#ifndef __HOMEWORK_H__
#define __HOMEWORK_H__

#include <mcs51/stc89.h>
#include <stdint.h>
#include "delay.h"

/* ==========================================================================
 * 硬件映射（普中 A2 / STC89C52RC，依据开发攻略 §13、§15、§16 与原理图）
 *
 * 8x8 LED 点阵：
 *   阳极行由 74HC595(U6) 驱动，阴极列由 P0 直接驱动；
 *   阳极为高电平、阴极为低电平时对应 LED 点亮。
 *   74HC595: SER=P3.4, RCLK=P3.5, SRCLK=P3.6, /OE 由 J24 跳线帽使能。
 *   使用点阵前必须把 J24 黄色跳线帽短接到 GND（见 README 硬件前提）。
 *   列阴极 K1~K8 分别接 P0.7~P0.0（K1 为最左列）。
 *
 * 独立按键（按下为低电平，P3 口上拉）：
 *   K1=P3.1(上), K2=P3.0(下), K3=P3.2(左), K4=P3.3(右)。
 *   注意与点阵的阴极 K1~K8 不是同一组信号。
 *
 * 字模/帧缓冲约定（与 https://led.baud-dance.com/「列行式 + 阳码」一致）：
 *   g_displayBuf[x] 表示从左到右第 x 列（0=最左）；
 *   bit0 = 该列最上方像素，bit7 = 最下方像素；1 = 亮，0 = 灭。
 *   本板 74HC595 先发高位，bit7 最终到 QH=A1（顶行），因此只在
 *   Hardware_ScanColumn() 写 595 前做一次 reverse_bits() 适配硬件位序。
 * ========================================================================== */
#define MATRIX_SER      P3_4   /* 74HC595 串行数据输入 */
#define MATRIX_RCLK     P3_5   /* 74HC595 存储寄存器锁存时钟 */
#define MATRIX_SRCLK    P3_6   /* 74HC595 移位寄存器时钟 */
#define MATRIX_COL_PORT P0     /* 点阵 8 列阴极，P0.7=最左列 */

#define KEY_UP          P3_1   /* K1：向上 */
#define KEY_DOWN        P3_0   /* K2：向下 */
#define KEY_LEFT        P3_2   /* K3：向左 */
#define KEY_RIGHT       P3_3   /* K4：向右 */

/* T0 方式 1，11.0592MHz / 12T 下 1ms 需 922 个机器周期：65536 - 922 = 0xFC66 */
#define TIMER0_TH0_INIT 0xFCU
#define TIMER0_TL0_INIT 0x66U

/* 贪吃蛇方向编码（作业 3 相关） */
typedef enum
{
    SNAKE_DIR_LEFT = 0U,
    SNAKE_DIR_RIGHT,
    SNAKE_DIR_UP,
    SNAKE_DIR_DOWN
} SnakeDirection;

/**
 * @brief 初始化 T0（1ms 节拍）与 74HC595 控制引脚，启动动态列扫描。
 */
void Matrix_Init(void);

/**
 * @brief 作业 1：在 8x8 点阵上循环显示笑脸。
 */
void DisplaySmiley(void);

/**
 * @brief 作业 2：滚动字幕 "HELLO WORLD！"（占满 8 行），从右边缘进入、向左移动。
 */
void ScrollHelloWorld(void);

/**
 * @brief 作业 3：简易贪吃蛇；K1~K4 控制方向，穿墙环绕，
 *        自撞显示分数，铺满 64 格则显示分数并点亮右下角 LED 表示通关。
 */
void PlaySnake(void);

/**
 * @brief 定时器 0 中断服务函数（向量号 1，入口 0x000B），每 1ms 刷新一列点阵。
 *
 * 原型放在头文件里是 SDCC 4.5 多文件中断向量表的要求：
 * 包含 main() 的编译单元必须看到 ISR 声明，才会在 0x000B 生成 LJMP。
 */
void Timer0_ISR(void) __interrupt(TF0_VECTOR);

#endif /* __HOMEWORK_H__ */
