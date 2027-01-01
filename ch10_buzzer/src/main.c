/*
 * ch10_buzzer - STC89C52RC 无源蜂鸣器演示
 *
 * 硬件：普中 A2 开发板（11.0592MHz，12T）；
 *       P2.5 -> ULN2003(IN5) -> BEEP(OUT12) -> 无源蜂鸣器（反相驱动）。
 * 两个作业在下面 while(1) 中保留调用，默认启用作业 1，
 * 注释/取消注释即可单独验证其它作业。
 */
#include "homework.h"

void main(void)
{
    Buzzer_Init();

    while (1)
    {
        // 作业1演示：1000Hz 提示音（响 200ms / 停 800ms，每秒一次）
        // BuzzerHint1000Hz();

        // 作业2演示：模拟播放《小星星》（1=C，C4~C5 + 休止符）
        BuzzerPlayTwinkle();
    }
}
