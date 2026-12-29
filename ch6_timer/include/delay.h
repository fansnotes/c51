#ifndef DELAY_H
#define DELAY_H

#include <stdint.h>

/**
 * @brief 阻塞式毫秒延时（纯 NOP 忙等，近似值）。
 * @param ms 延时的毫秒数。
 * @note 11.0592MHz / 12T 下按 DELAY_NOP_PER_MS 校准；
 *       受编译优化影响，换编译器/主频后需重新校准。
 */
void delay_ms(uint16_t ms);

/**
 * @brief 阻塞式微秒级近似延时（纯 NOP 忙等）。
 * @param us 延时的微秒数。
 * @note 11.0592MHz / 12T 下 1 个机器周期约 1.085us，
 *       受 C 循环开销影响，精度为数微秒量级，
 *       可通过 DELAY_US_LOOP 调整。
 */
void delay_us(uint16_t us);

#endif