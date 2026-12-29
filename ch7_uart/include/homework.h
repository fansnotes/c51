#ifndef __HOMEWORK_H__
#define __HOMEWORK_H__

#include <mcs51/stc89.h>
#include <stdint.h>

/**
 * 硬件连接（依据 reference/开发板原理图/STC89C52RC开发板原理图.pdf）：
 *
 * 板载 CH340G USB 转 TTL 芯片直连 STC89C52RC 的 UART0：
 *   CH340G 的 TXD-U -> P3.0 / RxD（单片机接收）
 *   CH340G 的 RXD-U -> P3.1 / TxD（单片机发送）
 * 与程序烧录共用同一条 USB 线，无须外接串口线。
 *
 * LED 模块：D1~D8 阳极共接 VCC，阴极经排阻接 P2.0~P2.7，
 *   共阳接法 -> 低电平点亮，因此控制字某位为 0 时对应 LED 亮。
 */
#define LEDs P2

/* 串口参数：9600bps，8 数据位，无校验，1 停止位（8N1），11.0592MHz / 12T
 * T1 方式 2 作波特率发生器，SMOD = 0：
 *   波特率 = (2^SMOD / 32) * (fosc / 12) / (256 - TH1)
 *           = (1 / 32) * 921600 / (256 - 253) = 9600
 */
#define UART_BAUD_TH1 0xFDU
#define UART_SCON_MODE1 0x50U  /* SM0=0, SM1=1(方式1), REN=1(允许接收) */

/* 定时器 0 方式 1 的 50ms 初值，用于 1 秒节拍与串口帧间隔判定 */
#define TIMER0_TH0_INIT 0x4CU
#define TIMER0_TL0_INIT 0x00U
#define TIMER0_TICKS_PER_SECOND 20U   /* 20 * 50ms = 1s */
#define UART_FRAME_IDLE_TICKS 2U      /* 连续 2 个 50ms 无新字节视为一帧结束 */

/**
 * @brief 初始化串口 0 与定时器 0。
 *
 * 串口：T1 方式 2 自动重装、TH1=TL1=0xFD、SCON=0x50、ES=1、EA=1、TR1=1。
 * 定时器 0：方式 1、50ms 溢出中断，提供 1 秒节拍和接收帧超时判定。
 * 中断服务函数：
 *   - Timer0_ISR() 向量 1（0x000B）
 *   - UART_ISR()   向量 4（0x0023）
 * 在头文件声明原型，以便 SDCC 4.5 在包含 main() 的编译单元生成向量表。
 * 用户代码不要直接调用这两个中断函数。
 */
void Timer0_ISR(void) __interrupt(TF0_VECTOR);
void UART_ISR(void) __interrupt(SI0_VECTOR);

void UART_Init(void);

/**
 * @brief 通过串口发送一个字节（查询 TI，发送期间短暂关闭串口中断）。
 * @param dat 要发送的 8 位数据。
 */
void UART_SendByte(uint8_t dat);

/**
 * @brief 作业 1：自动向电脑发送从 0x00 开始每秒递增的十六进制数据。
 *
 * 每秒发送 1 字节：0x00、0x01、0x02 ... 0xFF，之后回到 0x00 循环。
 * 仅发送，不处理接收；应在 main() 的无限循环中反复调用。
 */
void UART_SendIncrement(void);

/**
 * @brief 作业 2：电脑通过串口控制 LED，并把有效指令原样回写。
 *
 * 仅支持 1 字节（8 位）控制字，直接送 P2：某位为 0 则对应 LED 亮。
 * 例如发送十六进制 FE（1111 1110）时 D1 亮、D2~D8 灭。
 *
 * 帧判定：连续 100ms 没有新字节视为一帧结束。
 *   - 一帧恰好 1 字节：写入 LEDs 并通过串口回写同一字节；
 *   - 一帧多于 1 字节（输入超出 8 位）：视为溢出，什么也不做，
 *     既不改变 LED，也不回写。
 *
 * 应在 main() 的无限循环中反复调用。
 */
void UART_ControlLed(void);

#endif
