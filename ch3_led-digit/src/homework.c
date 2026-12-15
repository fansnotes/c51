#include "homework.h"

// 数码管段码列表{0,1,2,3,4,5,6,7,8,9,A,B,C,D,E,F}
static uint8_t digitNumberList[] = {0x3F,0x06,0x5B,0x4F,0x66,0x6D,0x7D,0x07,0x7F,0x6F,0x77,0x7C,0x39,0x5E,0x79,0x71};

void DigitSingleDisplay(uint8_t location, uint8_t number)
{
    // 确保数字在0~7之间(源于开发板74HC138译码器原理图,当值为0则选中最后一个LED，即LED8),即8个LED使能口
    location = ((location + 8) - 1) % 8;
    // 确保数字在0~15之间(源于digitNumberList个数,当值为0则选中最后一个数,即F),即16个LED状态
    number = number % 16;

    // 使能端口,顺序为C、B、A 其中C为最高位
    DECODER_PIN_C = (location >> 2) & 0x01;
    DECODER_PIN_B = (location >> 1) & 0x01;
    DECODER_PIN_A = location & 0x01;
    DECODER_DATA = digitNumberList[number];
}

void DigitMultipleDisplay(uint8_t location, uint8_t number)
{
    DigitSingleDisplay(location,number);

    // 以下两行代码实现消隐,以稳定显示
    delay_ms(1);
    DECODER_DATA = 0x00;
}