/*
 * ch6_timer - STC89C52RC 定时器与中断：按键控制流水灯
 *
 * 芯片：STC89C52RC（8051 内核，11.0592MHz，8KB Flash）
 * 定时器 0 方式 1 每 50ms 中断一次，每 10 次（500ms）移动一位流水灯；
 * 上电默认 D1 亮且静止，按 K1 向左、K2 向右、K3 停止。
 * 构建与烧录步骤见 README.md。
 */
#include "homework.h"

void main(void)
{
    Timer0Init();

    while (1)
    {
        /* 按键只决定方向，流水灯由定时器中断自动推进 */
        KeyScan();
    }
}
