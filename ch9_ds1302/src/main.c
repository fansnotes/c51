/*
 * ch9_ds1302 - STC89C52RC + DS1302 + LCD1602 电子钟
 *
 * 硬件：普中 A2 开发板（11.0592MHz，12T）；
 *       DS1302 (IO=P3.4, CE=P3.5, SCLK=P3.6)，LCD1602 (P0 + P2.5~P2.7)；
 *       独立按键 K1=P3.1、K2=P3.0、K3=P3.2、K4=P3.3（按下低电平）。
 *
 * 作业 1：显示模式 ClockDisplayMode() —— LCD1602 显示日期与时间；
 * 作业 2：编辑模式 ClockEditMode() —— K1 进出模式、K2 选字段、K3/K4 加减。
 */
#include "homework.h"

void main(void)
{
    ClockInit();

    while (1)
    {
        /* 作业 1：显示模式；按 K1 返回后进入作业 2 */
        ClockDisplayMode();

        /* 作业 2：编辑模式；按 K1 保存并返回后进入作业 1 */
        ClockEditMode();
    }
}
