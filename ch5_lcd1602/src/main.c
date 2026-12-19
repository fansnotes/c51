#include "homework.h"

void main(void)
{
    /* 初始化后写一次即可，LCD1602 会保持显示内容直到再次改写或掉电 */
    LCDInit();
    // 演示LCD1602的使用
    LCDShowString(1, 1, "hello world");
    // 作业:考虑结合上一期的作业结合LCD1602显示制作一个整数计算器 :)
    while (1)
    {
    }
}
