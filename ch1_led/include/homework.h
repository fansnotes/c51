#ifndef __HOMEWORK_H__
#define __HOMEWORK_H__

// 支持作业3、4,需要uint_16类型
#include <stdint.h>

///
/// 参考原理图可知,当低电平时,灯会亮,高电平时,灯会灭，
/// 即Dn = 0时,灯亮,Dn = 1时,灯灭
///

#define LIGHT 0 // 亮
#define DARK 1 // 灭



/**
 * @brief 作业1:点亮一盏灯(D8)
 * 
 */
void LightD8(void);

/**
 * @brief 作业2:交替亮灯(D1,D8),D1亮,D2灭,D3亮,D4灭...
 * 
 */
void LightD1D8Interval(void);

/**
 * @brief 作业3:交替点亮灯(D1,D8),D1亮,D2灭,D3亮,D4灭...
 * 
 * @param times 交替时间 1000ms
 */
void LightFlashAlternately(uint16_t times);

/**
 * @brief 作业4:水流灯。D1~D8依次亮,D1亮,D2亮,D3亮...
 *
 * @param times 交替时间 1000ms
 */
void LightWaterfall(uint16_t times);

#endif