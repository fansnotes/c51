#ifndef __HOMEWORK_H__
#define __HOMEWORK_H__

#include <mcs51/stc89.h>
#include <stdint.h>
#include "delay.h"

/* ==========================================================================
 * 蜂鸣器硬件连接（依据 reference/开发板原理图/STC89C52RC开发板原理图.pdf 与
 * reference/普中51单片机开发攻略.pdf 第 10 章）：
 *
 *   P2.5 -> ULN2003(IN5) -> BEEP(OUT12) -> 无源蜂鸣器
 *   ULN2003 为反相驱动：P2.5 输出高时 BEEP 为低，蜂鸣器有电流；
 *                       P2.5 输出低时 BEEP 为高，蜂鸣器关闭。
 *   蜂鸣器为无源压电式，必须输入一定频率的方波才会发声；
 *   11.0592MHz / 12T 下 T0 方式 1 每半周期翻转一次 P2.5 即可得到音频。
 *
 * 注意：P2.5 同时是 LCD1602 的 RW 引脚，本章不使用 LCD1602，不冲突。
 * ========================================================================== */
#define BUZZER_PIN P2_5

/** @brief 提示音频率 1000Hz 与两个作业的时间参数 */
#define BEEP_HINT_FREQ_HZ   1000U
#define BEEP_HINT_ON_MS     200U
#define BEEP_HINT_PERIOD_MS 1000U
#define NOTE_BEAT_MS        240U
#define NOTE_GAP_MS         20U
#define SONG_REST_MS        1000U

/** @brief 初始化 T0（方式 1）与蜂鸣器引脚，默认静音。 */
void Buzzer_Init(void);

/** @brief 按指定频率发声（仅设置 T0 重装值并启动，不阻塞）。 */
void Buzzer_StartTone(uint16_t freqHz);

/** @brief 停止发声：关 T0 中断与定时器，并拉低 P2.5（ULN2003 反相后静音）。 */
void Buzzer_Stop(void);

/**
 * @brief 作业 1：1000Hz 提示音。
 *
 * 每秒响 200ms、停 800ms（周期 1s），循环运行；直接在 while(1) 中反复调用。
 */
void BuzzerHint1000Hz(void);

/**
 * @brief 作业 2：模拟播放《小星星》（Twinkle Twinkle Little Star）。
 *
 * 1=C 大调，8 个音符 C4~C5 + 休止符，每拍 240ms、音符间留 20ms 停顿；
 * 全曲播完后静音 1000ms 再循环。直接在 while(1) 中反复调用。
 */
void BuzzerPlayTwinkle(void);

/**
 * @brief 定时器 0 中断服务函数（向量号 1，入口 0x000B），每半周期翻转一次 P2.5。
 *
 * 原型放在头文件里是 SDCC 4.5 多文件中断向量表的要求：
 * 包含 main() 的编译单元必须看到 ISR 声明，才会在 0x000B 生成 LJMP。
 */
void Timer0_ISR(void) __interrupt(TF0_VECTOR);

#endif /* __HOMEWORK_H__ */
