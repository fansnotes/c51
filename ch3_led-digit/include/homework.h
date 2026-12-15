#ifndef __HOMEWORK_H__
#define __HOMEWORK_H__

#include <mcs51/stc89.h> 
#include <stdint.h>
#include "delay.h"

#define DECODER_PIN_A P2_2  // 74HC138译码器A口
#define DECODER_PIN_B P2_3  // 74HC138译码器B口
#define DECODER_PIN_C P2_4  // 74HC138译码器C口
#define DECODER_DATA P0     // 数码管数据(8位)


/**
 * @brief 显示数字
 * @param location 显示位置
 * @param number 显示数字
 * 
 * @note 根据电路原理图知,启用数码管是靠74HC138译码器,启用对应的LEDn端口,则需要设置C、B、A端口,即设置位选。
 * C、B、A端口的值分别为000、001、010、011、100、101、110、111分别对应数码管的LED1-LED8位
 * 其中C口为P2_4,B口为P2_3,A口为P2_2
 * 目前该译码器已经通过VCC供电无需设置
 * 
 * 作业1: 数码管单独显示。目前板子上有两组数码管组,每组有4个数码管。
 * 要求实现一个函数,能够在任意位置显示任意数字。
 *
 */
void DigitSingleDisplay(uint8_t location, uint8_t number);

/**
 * @brief 数码管显示多个数字
 * @param location 显示位置
 * @param number 显示数字
 * @note 主要考虑高频刷新时(应该在循环中调用),数码管的显示效果
 *
 * 作业2： 数码管多显示。基于作业1考虑实现一个函数,能够在任意位置显示任意多个数字。
 * 
 */
void DigitMultipleDisplay(uint8_t location, uint8_t number);

#endif