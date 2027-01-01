/*
 * ch8_lattice-screen - STC89C52RC 8x8 LED 点阵屏演示入口
 *
 * 硬件：普中 A2 开发板（11.0592MHz，12T），8x8 点阵由 74HC595 驱动行、P0 驱动列；
 *       使用前务必将 J24 黄色跳线帽短接到 GND 一端，使能 74HC595 输出。
 * 三个作业在下面 while(1) 中保留调用，默认启用作业 1，
 * 注释/取消注释即可单独验证其它作业。
 */
#include "homework.h"

void main(void)
{
    Matrix_Init();

    while (1)
    {
        // 作业1演示：8x8 笑脸
        // DisplaySmiley();

        // 作业2演示：滚动字幕 "HELLO WORLD！"（占满 8 行，从右进入、向左移动）
        // ScrollHelloWorld();

        // 作业3演示：简易贪吃蛇（K1上 K2下 K3左 K4右，自撞显示分数（未通关，游戏结束）、铺满显示分数并点亮右下角LED（通关，游戏结束），结束后按任意（key1、key2、key3、key4）重新游玩）
        // PlaySnake();
    }
}
