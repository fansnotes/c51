#include "homework.h"

/* 作业 1：1 秒节拍与递增发送计数 */
static volatile uint8_t g_tick50ms = 0U;
static volatile uint8_t g_secondReady = 0U;
static volatile uint8_t g_txCounter = 0x00U;

/* 作业 2：串口接收帧状态 */
static volatile uint8_t g_rxCount = 0U;       /* 当前帧已收到的字节数 */
static volatile uint8_t g_rxIdleTicks = 0U;   /* 距最近一字节的 50ms 节拍数 */
static volatile uint8_t g_rxFrameReady = 0U;  /* 一帧接收完成 */
static volatile uint8_t g_rxOverflow = 0U;    /* 帧字节数超过 1 */
static volatile uint8_t g_rxCommand = 0U;     /* 帧的首字节（有效控制字） */

/**
 * 定时器 0 中断服务函数：向量号 1（入口 0x000B），每 50ms 触发一次。
 *
 * 方式 1 不自动重装，先重写 TH0/TL0；然后累计 20 次得到 1 秒节拍，
 * 同时为串口接收做帧超时判定：连续 UART_FRAME_IDLE_TICKS 个节拍没有新字节，
 * 就认为一帧已经收完，交由主循环的 UART_ControlLed() 处理。
 */
void Timer0_ISR(void) __interrupt(TF0_VECTOR)
{
    TH0 = TIMER0_TH0_INIT;
    TL0 = TIMER0_TL0_INIT;

    g_tick50ms++;
    if (g_tick50ms >= TIMER0_TICKS_PER_SECOND)
    {
        g_tick50ms = 0U;
        g_secondReady = 1U;
    }

    if (g_rxCount > 0U)
    {
        g_rxIdleTicks++;
        if (g_rxIdleTicks >= UART_FRAME_IDLE_TICKS)
        {
            g_rxFrameReady = 1U;
        }
    }
}

/**
 * 串口 0 中断服务函数：向量号 4（入口 0x0023），RI 或 TI 置位都会进入。
 *
 * RI 为 1 时读取 SBUF 计数：同一帧收到的第 2 个及以后的字节会置 g_rxOverflow，
 * 表示输入超过 8 位；每收到一字节就清零空闲节拍计数。
 * TI 为 1 时清标志（兜底，正常发送由 UART_SendByte 查询处理）。
 */
void UART_ISR(void) __interrupt(SI0_VECTOR)
{
    if (RI)
    {
        uint8_t dat = SBUF;
        RI = 0;

        if (g_rxCount == 0U)
        {
            g_rxOverflow = 0U;
        }

        g_rxCount++;
        if (g_rxCount > 1U)
        {
            g_rxOverflow = 1U;
        }
        else
        {
            g_rxCommand = dat;
        }

        g_rxIdleTicks = 0U;
    }

    if (TI)
    {
        TI = 0;
    }
}

void UART_Init(void)
{
    /* T0 方式 1（低 4 位 = 0x01）+ T1 方式 2 自动重装（高 4 位 = 0x20） */
    TMOD = 0x21U;

    /* T0 50ms 初值；T1 9600bps 初值 */
    TH0 = TIMER0_TH0_INIT;
    TL0 = TIMER0_TL0_INIT;
    TH1 = UART_BAUD_TH1;
    TL1 = UART_BAUD_TH1;

    /* SMOD = 0，波特率不翻倍；串口方式 1、8N1、允许接收 */
    PCON &= 0x7FU;
    SCON = UART_SCON_MODE1;

    /* 启动前清各中断标志：T1 方式 2 的溢出只作波特率时钟，不开 TI 中断 */
    TF0 = 0;
    TF1 = 0;
    RI = 0;
    TI = 0;

    ET0 = 1;   /* 允许 T0 溢出中断 */
    ES = 1;    /* 允许串口中断 */
    EA = 1;    /* 开总中断 */

    TR0 = 1;   /* 启动 T0 */
    TR1 = 1;   /* 启动 T1 波特率发生器 */

    LEDs = 0xFEU;   /* 上电默认 D1 亮、D2~D8 灭 */
}

void UART_SendByte(uint8_t dat)
{
    /*
     * 发送采用查询 TI 的方式；发送期间短暂关闭串口中断，避免 TI 中断抢先
     * 清除标志导致 while(!TI) 一直等待。单字节在 9600bps 下约 1ms。
     */
    ES = 0;
    TI = 0;
    SBUF = dat;
    while (!TI);
    TI = 0;
    ES = 1;
}

void UART_SendIncrement(void)
{
    if (g_secondReady)
    {
        g_secondReady = 0U;
        UART_SendByte(g_txCounter);
        g_txCounter++;   /* uint8_t 自然回绕：0xFF 之后回到 0x00 */
    }
}

void UART_ControlLed(void)
{
    uint8_t count;
    uint8_t overflow;
    uint8_t cmd;

    if (!g_rxFrameReady)
    {
        return;
    }

    /* 临界区：关串口中断后读取并清空帧状态，避免与 UART_ISR 竞争 */
    ES = 0;
    g_rxFrameReady = 0U;
    count = g_rxCount;
    overflow = g_rxOverflow;
    cmd = g_rxCommand;
    g_rxCount = 0U;
    g_rxOverflow = 0U;
    g_rxIdleTicks = 0U;
    ES = 1;

    /* 仅一帧恰好 1 字节（8 位）时有效：控制 LED 并原样回写 */
    if ((overflow == 0U) && (count == 1U))
    {
        LEDs = cmd;          /* 低电平点亮：某位 0 对应 LED 亮 */
        UART_SendByte(cmd);   /* 回写刚才收到的指令 */
    }
    /* 超过 1 字节（输入超出 8 位）：什么也不做，不改 LED、不回写 */
}
