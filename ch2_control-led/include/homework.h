#ifndef __HOMEWORK_H__
#define __HOMEWORK_H__

#include <mcs51/stc89.h> 

#define KEY_1 P3_1      // 按键1
#define KEY_2 P3_0      // 按键2
#define KEY_DOWN 0      // 按键按下
#define KEY_UP 1        // 按键松开
#define LEDs P2         // 八个LED灯
#define LED_D1 P2_0     // 灯1
#define LED_D2 P2_1     // 灯2
#define LED_D3 P2_2     // 灯3
#define LED_D4 P2_3     // 灯4
#define LED_D5 P2_4     // 灯5
#define LED_D6 P2_5     // 灯6
#define LED_D7 P2_6     // 灯7
#define LED_D8 P2_7     // 灯8
#define LIGHT 0         // 灯亮
#define DARK 1          // 灯灭

/**
 * @brief 作业1:控制LED_D1;当按下KEY_1时,LED_D1亮,当松开KEY_1时,LED_D1灭,初始状态:灯光全灭
 * 
 */
void ControlLedD1(void);

/**
 * @brief 作业2:控制LED_D1反转;当按下KEY_1时,LED_D1亮,当再次按下KEY_1时,LED_D1灭,初始状态:灯光全灭
 * 
 */
void ReversalLedD1(void);

/**
 * @brief 作业3:灯光二进制显示;因为当低电平时为亮,故当按下KEY_1时,灯光会从D1开始显示,每按下一次KEY_1,则按下次数按位相加并亮起相应灯;
 * 例如:(就逻辑上说如果以1表示亮,0表示灭)
 *  按下一次:D1亮;相当于1000 0000
 *  按下两次:D2亮;相当于0100 0000
 *  按下三次:D1,D2亮;相当于1100 0000
 *  按下四次:D3亮;相当于0010 0000
 *  按下五次:D1,D3亮;相当于1010 0000
 *  以此类推...
 *  初始状态:D1-D8全灭
 *  但需要注意:在该板子上0表示亮,1表示灭
 * 
 */
void LedBinary(void);

/**
 * @brief 作业4:灯光移动;当按下KEY_1时,灯光往左移动,当按下KEY_2时,灯光往右移动,初始状态:D1亮,D2-D8灭
 * 
 */
void MoveLed(void);

#endif