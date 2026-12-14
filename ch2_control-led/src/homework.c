#include "homework.h"
#include "delay.h"

void ControlLedD1(void)
{
    // 当KEY_1按下
    if(KEY_1 == KEY_DOWN)
    {
        // 当KEY_1按下时进行软件消抖
        delay_ms(20);
        // 判断是否一直处于按下状态,如果一直按下,则进入循环直到按键松开
        while(KEY_1 == KEY_DOWN)
        {
            LED_D1 = LIGHT;
        }
        // 当KEY_1松开时进行软件消抖
        delay_ms(20);
        LED_D1 = DARK;
    }
}
void ReversalLedD1(void)
{
    // 当KEY_1按下
    if(KEY_1 == KEY_DOWN)
    {
        // 当KEY_1按下时进行软件消抖
        delay_ms(20);
        // 判断是否一直处于按下状态,如果一直按下,则进入循环直到按键松开
        while(KEY_1 == KEY_DOWN);
        // 当KEY_1松开时进行软件消抖
        delay_ms(20);
        // LED_D1取反
        LED_D1=!LED_D1;
    }
}
void LedBinary(void)
{
    static uint8_t count = 0;

    /* count 的 bit0 对应 D1，bit7 对应 D8；
     * 板子低电平点亮，所以对 count 按位取反后送 P2。 */
    LEDs = (uint8_t)(count ^ 0xFF);

    if (KEY_1 == KEY_DOWN)
    {
        delay_ms(20);
        while (KEY_1 == KEY_DOWN);
        delay_ms(20);
        count++;
        LEDs = (uint8_t)(count ^ 0xFF);
    }
    // 溢出处理,因为最多支持1111 1111,所以count % 0xFF
    count %= 0xFF;
}
void MoveLed(void)
{
    // 初始状态：D1 亮，其余灭
    // P2.0 = 0 -> D1 亮，所以初值为 0xFE
    static uint8_t state = 0xFE;

    LEDs = state;

    /*
     * KEY_1：灯光往左移动
     * 例如：D1 -> D8 -> D7 -> ... -> D2 -> D1
     *
     * 对 state 做 8 位循环右移：
     * 0xFE -> 0x7F -> 0xBF -> ... -> 0xFD -> 0xFE
     */
    if (KEY_1 == KEY_DOWN)
    {
        delay_ms(20);
        while (KEY_1 == KEY_DOWN);
        delay_ms(20);
        state = (uint8_t)(((state >> 1) | (state << 7)) & 0xFF);
        LEDs = state;
    }

    /*
     * KEY_2：灯光往右移动
     * 例如：D1 -> D2 -> ... -> D8 -> D1
     *
     * 对 state 做 8 位循环左移：
     * 0xFE -> 0xFD -> 0xFB -> ... -> 0x7F -> 0xFE
     */
    else if (KEY_2 == KEY_DOWN)
    {
        delay_ms(20);
        while (KEY_2 == KEY_DOWN);
        delay_ms(20);
        state = (uint8_t)(((state << 1) | (state >> 7)) & 0xFF);
        LEDs = state;
    }
}