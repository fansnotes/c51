#include <mcs51/stc89.h>
#include "homework.h"
#include "delay.h"

void LightD8(void)
{
    // 根据原理图知,D8对应P2.7,且当低电平时,D8亮
    // 故设置P2.7为低电平,D8亮
    P2_7 = DARK;
}

void LightD1D8Interval(void)
{
    // 0000 0000 -> 8位对应8个灯
    // 低电平点亮,故置0的位对应的灯亮
    // 根据要求,当1010 1010 ->则是交替亮灯(D1,D8),D1亮,D2灭,D3亮,D4灭...

    //TODO:思考题:此处考虑P2_0 = 0xAA是否可行,为什么,如果使用这条语句会发生什么?
    P2 = 0xAA;
}

void LightFlashAlternately(uint16_t times)
{
    // D1,D3,D5,D7亮,D2,D4,D6,D8灭
    // 对应1010 1010
    P2 = 0xAA;
    delay_ms(times);
    // D2,D4,D6,D8亮,D1,D3,D5,D7灭
    // 对应0101 0101
    P2 = 0x55;
    delay_ms(times);
}

void LightWaterfall(uint16_t times)
{
    static uint8_t s = 0xFF;

    // 只保留一个低电平：0xFE -> 0xFD -> ... -> 0x7F -> 0xFE
    s = (uint8_t)((s << 1) | 1);

    if (s == 0xFF)
    {
        s = 0xFE; // D8 之后回到 D1
    }

    P2 = s;
    delay_ms(times);
}