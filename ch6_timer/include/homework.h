#ifndef __HOMEWORK_H__
#define __HOMEWORK_H__

#include <mcs51/stc89.h>
#include <stdint.h>
#include "delay.h"

/**
 * 硬件连接（依据 reference/开发板原理图/STC89C52RC开发板原理图.pdf）：
 *
 * LED 模块：D1~D8 阳极共接 VCC，阴极经 RP9/RP10 排阻（471）接 P2.0~P2.7。
 *   共阳接法 -> 低电平点亮：P2.0 = 0 时 D1 亮，P2.7 = 0 时 D8 亮。
 *
 * 独立按键模块：K1~K4 一端接 GND，另一端分别接 P3.1、P3.0、P3.2、P3.3。
 *   低电平表示按下。本工程使用：
 *   K1 -> P3.1：流水灯向左
 *   K2 -> P3.0：流水灯向右
 *   K3 -> P3.2：流水灯停止
 *
 * 说明：P3.2 同时是外部中断 0（INT0）引脚，但本工程未使能 EX0，
 * 因此它作为普通 I/O 使用，不与定时器 0 的中断冲突。
 */
#define LEDs    P2
#define KEY_1   P3_1
#define KEY_2   P3_0
#define KEY_3   P3_2
#define KEY_DOWN 0
#define KEY_UP   1

/* 定时器 0 方式 1（16 位定时）50ms 初值，11.0592MHz / 12T：
 *   机器周期 = 12 / 11.0592MHz ≈ 1.085us
 *   50ms 需计数 46080 次，因此初值 = 65536 - 46080 = 19456 = 0x4C00
 */

#define TIMER0_TH0_INIT 0x4CU
#define TIMER0_TL0_INIT 0x00U

/* 每次流水灯移动间隔：10 * 50ms = 500ms */
#define TIMER0_OVERFLOWS_PER_STEP 10U

/**
 * @brief 初始化定时器 0 并启动中断，同时点亮 D1。
 *
 * 配置：
 *   - TMOD 低 4 位设为 0x01（T0 方式 1，16 位定时，C/T=0，GATE=0）；
 *   - TH0/TL0 装入 0x4C00，对应 50ms 溢出一次；
 *   - ET0 = 1（允许 T0 中断）、EA = 1（开总中断）、TR0 = 1（启动 T0）。
 * 方式 1 不会自动重装初值，中断服务程序中需重新写入 TH0/TL0。
 */
/**
 * @brief 定时器 0 溢出中断服务函数（向量号 TF0_VECTOR = 1，入口 0x000B）。
 *
 * 实现位于 src/homework.c，此处声明原型是为了让 SDCC 在包含 main() 的
 * 编译单元中生成 0x000B 处的中断向量跳转（SDCC 4.5 在启动模块生成向量表）。
 * 用户代码不要直接调用本函数。
 */
void Timer0_ISR(void) __interrupt(TF0_VECTOR);

void Timer0Init(void);

/**
 * @brief 扫描 K1~K3，设置流水灯方向或停止状态。
 *
 * 应在 main() 的无限循环中反复调用。每个按键都做按下消抖、等待松手、松手消抖，
 * 避免一次按键被识别多次。按键只改变方向变量，灯的移动由定时器中断完成；
 * 因此按键消抖期间阻塞等待，也不会影响流水灯节拍。
 *
 *   - K1（P3.1）：向左，D1 -> D8 -> D7 -> ... -> D2 -> D1
 *   - K2（P3.0）：向右，D1 -> D2 -> ... -> D8 -> D1
 *   - K3（P3.2）：停止，保持当前亮灯位置
 */
void KeyScan(void);

#endif
