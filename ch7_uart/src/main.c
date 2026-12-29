/*
 * ch7_uart - STC89C52RC 串口通信：自动发送递增数据 + 串口控制 LED
 *
 * 芯片：STC89C52RC（8051 内核，11.0592MHz，8KB Flash）
 * 串口 0：9600bps，8N1，经板载 CH340G 与电脑通信。
 * 作业 1：每秒发送从 00 开始递增的十六进制字节；
 * 作业 2：接收 1 字节控制 D1~D8 并原样回写，超过 8 位则忽略。
 * 构建与烧录步骤见 README.md。
 */
#include "homework.h"

void main(void)
{
    UART_Init();

    while (1)
    {
        /* 作业 1：仅发送，每秒递增一个十六进制字节 */
        // UART_SendIncrement();

        /* 作业 2：接收 1 字节控制 LED，并回写该指令 */
        // UART_ControlLed();
    }
}
