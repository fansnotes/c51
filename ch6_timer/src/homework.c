#include "homework.h"

/**
 * 流水灯方向（内部状态，仅在 homework.c 中使用）。
 *
 * 上电默认 FLOW_STOP，且 LED 初值为 0xFE（D1 亮、D2~D8 灭）。
 * 按 K1 开始向左自动流动，按 K2 改为向右自动流动，按 K3 停止并保持当前位置。
 */
typedef enum
{
    FLOW_STOP = 0,
    FLOW_LEFT,
    FLOW_RIGHT
} FlowDirection;

/*
 * flowDirection 在主循环的 KeyScan() 中写、在定时器中断中读，
 * 因此用 volatile 修饰，提醒编译器不要把它缓存在寄存器里。
 */
static volatile FlowDirection flowDirection = FLOW_STOP;

/* LED 低电平点亮：bit0 对应 D1，bit7 对应 D8；0xFE 表示 D1 亮。 */
static uint8_t ledPattern = 0xFEU;

/* 记录定时器 0 的溢出次数，累计 10 次（500ms）移动一步。 */
static uint16_t overflowCount = 0U;

/**
 * 定时器 0 中断服务函数：向量号 1（地址 0x000B），对应 TF0 溢出中断。
 *
 * 方式 1 是 16 位定时且不会自动重装，所以每次进入中断都要重写 TH0/TL0。
 * 每 50ms 溢出一次，累计 TIMER0_OVERFLOWS_PER_STEP 次后按当前方向移动一位。
 *
 * 方向约定（与 ch2 的 MoveLed() 一致，D1 在左、D8 在右）：
 *   - 向左：D1 -> D8 -> D7 -> ... -> D2 -> D1，即对 ledPattern 循环右移；
 *     0xFE -> 0x7F -> 0xBF -> ... -> 0xFD -> 0xFE
 *   - 向右：D1 -> D2 -> ... -> D8 -> D1，即对 ledPattern 循环左移；
 *     0xFE -> 0xFD -> 0xFB -> ... -> 0x7F -> 0xFE
 */
void Timer0_ISR(void) __interrupt(TF0_VECTOR)
{
    /* 重装 50ms 初值 */
    TH0 = TIMER0_TH0_INIT;
    TL0 = TIMER0_TL0_INIT;

    overflowCount++;
    if (overflowCount >= TIMER0_OVERFLOWS_PER_STEP)
    {
        overflowCount = 0U;

        if (flowDirection == FLOW_LEFT)
        {
            /* 循环右移：点亮位从 D1 跳到 D8，再依次向 D2 方向移动 */
            ledPattern = (uint8_t)((ledPattern >> 1) | (ledPattern << 7));
            LEDs = ledPattern;
        }
        else if (flowDirection == FLOW_RIGHT)
        {
            /* 循环左移：点亮位从 D1 依次向 D8 移动 */
            ledPattern = (uint8_t)((ledPattern << 1) | (ledPattern >> 7));
            LEDs = ledPattern;
        }
        /* FLOW_STOP：不改写 ledPattern，保持当前亮灯位置 */
    }
}

void Timer0Init(void)
{
    /*
     * TMOD 低 4 位控制 T0，高 4 位控制 T1。
     * 0x01 -> GATE=0、C/T=0（定时）、M1M0=01（方式 1，16 位定时）。
     * 用“清低 4 位再置位”的方式，避免改动 T1 的配置。
     */
    TMOD = (uint8_t)((TMOD & 0xF0U) | 0x01U);

    /* 装入 50ms 初值 */
    TH0 = TIMER0_TH0_INIT;
    TL0 = TIMER0_TL0_INIT;

    /* 启动前先清溢出标志，再允许中断、开总中断、启动定时器 */
    TF0 = 0;
    ET0 = 1;
    EA = 1;
    TR0 = 1;

    /* 上电默认状态：D1 亮，其余灭 */
    LEDs = ledPattern;
}

void KeyScan(void)
{
    /* K1：流水灯向左 */
    if (KEY_1 == KEY_DOWN)
    {
        delay_ms(20);
        if (KEY_1 == KEY_DOWN)
        {
            while (KEY_1 == KEY_DOWN)
            {
            }
            delay_ms(20);
            flowDirection = FLOW_LEFT;
        }
    }
    /* K2：流水灯向右 */
    else if (KEY_2 == KEY_DOWN)
    {
        delay_ms(20);
        if (KEY_2 == KEY_DOWN)
        {
            while (KEY_2 == KEY_DOWN)
            {
            }
            delay_ms(20);
            flowDirection = FLOW_RIGHT;
        }
    }
    /* K3：流水灯停止 */
    else if (KEY_3 == KEY_DOWN)
    {
        delay_ms(20);
        if (KEY_3 == KEY_DOWN)
        {
            while (KEY_3 == KEY_DOWN)
            {
            }
            delay_ms(20);
            flowDirection = FLOW_STOP;
        }
    }
}
