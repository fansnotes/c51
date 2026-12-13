#include "delay.h"

#include <mcs51/stc89.h> /* SDCC 提供 NOP() 宏 */

/*
 * 11.0592MHz / 12T: 1 machine cycle ~= 1.085us, 1ms needs ~922 cycles.
 * DELAY_NOP_PER_MS 是 1ms 内层循环的 NOP 次数，取值见编译后汇编校准。
 */
#define DELAY_NOP_PER_MS 114U

/*
 * delay_us() 每个微秒单位内的 NOP 次数。
 * 由于循环本身有开销，实际每单位约数微秒，按需调整并用示波器校准。
 */
#define DELAY_US_LOOP 1U

void delay_ms(uint16_t ms)
{
    while (ms--)
    {
        uint16_t i;

        for (i = 0; i < DELAY_NOP_PER_MS; i++)
        {
            NOP();
        }
    }
}

void delay_us(uint16_t us)
{
    while (us--)
    {
        uint8_t i;

        for (i = 0; i < DELAY_US_LOOP; i++)
        {
            NOP();
        }
    }
}