#include "homework.h"

/* ==========================================================================
 * 无源蜂鸣器发声：T0 方式 1 每半个周期中断一次并翻转 P2.5
 *
 * 11.0592MHz / 12T：1 个机器周期 = 12 / 11.0592MHz ≈ 1.08507us，
 * 1 秒有 921600 个机器周期。频率 f 的半周期对应机器周期数 = 460800 / f，
 * 因此 T0 重装值 = 65536 - 460800 / f（四舍五入取整）。
 * 例如 1000Hz：460800/1000 = 460.8 → 461，重装 0xFE33，实际 999.57Hz。
 * ========================================================================== */
#define TIMER0_TH0_INIT 0xFEU
#define TIMER0_TL0_INIT 0x33U

static volatile uint8_t g_reloadHi = TIMER0_TH0_INIT;
static volatile uint8_t g_reloadLo = TIMER0_TL0_INIT;

/**
 * @brief 定时器 0 中断：重装半周期并翻转蜂鸣器引脚，产生 50% 占空比方波。
 *
 * 原型在 include/homework.h 中声明，满足 SDCC 4.5 多文件中断向量表要求。
 */
void Timer0_ISR(void) __interrupt(TF0_VECTOR)
{
    TH0 = g_reloadHi;
    TL0 = g_reloadLo;
    BUZZER_PIN = !BUZZER_PIN;
}

/** 设置 T0 半周期重装值；短暂关 ET0 避免改写 16 位重装值时打断当前中断。 */
static void SetToneReload(uint16_t reload)
{
    ET0 = 0;
    g_reloadHi = (uint8_t)(reload >> 8);
    g_reloadLo = (uint8_t)(reload & 0xFFU);
    TH0 = g_reloadHi;
    TL0 = g_reloadLo;
    ET0 = 1;
}

void Buzzer_Init(void)
{
    BUZZER_PIN = 0;             /* ULN2003 反相后 BEEP 输出高，静音 */

    TMOD = (uint8_t)((TMOD & 0xF0U) | 0x01U);  /* T0 方式 1，保留 T1 配置 */
    TH0 = TIMER0_TH0_INIT;
    TL0 = TIMER0_TL0_INIT;
    ET0 = 1;                    /* 允许 T0 中断 */
    EA = 1;                     /* 开总中断 */
    TR0 = 0;                    /* 默认不启动，由 StartTone 打开 */
}

void Buzzer_StartTone(uint16_t freqHz)
{
    uint16_t halfCycles;
    uint16_t reload;

    if (freqHz == 0U)
    {
        Buzzer_Stop();
        return;
    }

    /* 整数运算四舍五入：460800 / freqHz，避免引入浮点库 */
    halfCycles = (uint16_t)((460800UL + (uint32_t)(freqHz / 2U)) / (uint32_t)freqHz);
    reload = (uint16_t)(65536U - halfCycles);
    SetToneReload(reload);

    BUZZER_PIN = 0;             /* 从固定相位起振 */
    TR0 = 1;                    /* 启动 T0，ISR 开始翻转 P2.5 */
}

void Buzzer_Stop(void)
{
    TR0 = 0;
    ET0 = 0;
    BUZZER_PIN = 0;             /* 静音 */
    TH0 = TIMER0_TH0_INIT;
    TL0 = TIMER0_TL0_INIT;
}

/* ==========================================================================
 * 作业 1：1000Hz 提示音
 *
 * 每秒一个周期：响 200ms、停 800ms（即 1000Hz 音调、1 次/秒的提示音）。
 * 发声期间由 T0 中断稳定翻转 P2.5，主循环只做阻塞节奏控制。
 * ========================================================================== */
void BuzzerHint1000Hz(void)
{
    Buzzer_StartTone(BEEP_HINT_FREQ_HZ);
    delay_ms(BEEP_HINT_ON_MS);
    Buzzer_Stop();
    delay_ms(BEEP_HINT_PERIOD_MS - BEEP_HINT_ON_MS);
}

/* ==========================================================================
 * 作业 2：模拟播放《小星星》（1 = C 大调）
 *
 * 音符编码：0=休止，1=C4，2=D4，3=E4，4=F4，5=G4，6=A4，7=B4，8=C5。
 * 下表为 T0 半周期重装值（65536 - 460800/f），对应十二平均律 A4=440Hz：
 *   C4 261.63Hz -> 0xF91F   D4 293.66Hz -> 0xF9DF
 *   E4 329.63Hz -> 0xFA8A   F4 349.23Hz -> 0xFAD9
 *   G4 392.00Hz -> 0xFB68   A4 440.00Hz -> 0xFBE9
 *   B4 493.88Hz -> 0xFC5B   C5 523.25Hz -> 0xFC8F
 * ========================================================================== */
#define NOTE_REST 0U
#define NOTE_COUNT 8U

static const uint16_t NOTE_RELOAD[NOTE_COUNT + 1U] = {
    0x0000U,    /* 0: 休止符 */
    0xF91FU,    /* 1: C4  do  */
    0xF9DFU,    /* 2: D4  re  */
    0xFA8AU,    /* 3: E4  mi  */
    0xFAD9U,    /* 4: F4  fa  */
    0xFB68U,    /* 5: G4  sol */
    0xFBE9U,    /* 6: A4  la  */
    0xFC5BU,    /* 7: B4  si  */
    0xFC8FU     /* 8: C5  do' */
};

/*
 * 1 1 5 5 6 6 5 -     C C G G A A G -
 * 4 4 3 3 2 2 1 -     F F E E D D C -
 * 5 5 4 4 3 3 2 -     G G F F E E D -
 * 5 5 4 4 3 3 2 -     G G F F E E D -
 * 1 1 5 5 6 6 5 -     C C G G A A G -
 * 4 4 3 3 2 2 1 -     F F E E D D C -
 */
#define TWINKLE_LEN 48U
static const uint8_t TWINKLE_NOTES[TWINKLE_LEN] = {
    1U, 1U, 5U, 5U, 6U, 6U, 5U, 0U,
    4U, 4U, 3U, 3U, 2U, 2U, 1U, 0U,
    5U, 5U, 4U, 4U, 3U, 3U, 2U, 0U,
    5U, 5U, 4U, 4U, 3U, 3U, 2U, 0U,
    1U, 1U, 5U, 5U, 6U, 6U, 5U, 0U,
    4U, 4U, 3U, 3U, 2U, 2U, 1U, 0U
};

/** 播放一遍《小星星》，末尾额外静音 SONG_REST_MS 后返回。 */
void BuzzerPlayTwinkle(void)
{
    uint8_t i;

    for (i = 0U; i < TWINKLE_LEN; i++)
    {
        uint8_t note = TWINKLE_NOTES[i];

        if (note == NOTE_REST)
        {
            Buzzer_Stop();
            delay_ms(NOTE_BEAT_MS);
            continue;
        }

        SetToneReload(NOTE_RELOAD[note]);
        BUZZER_PIN = 0;
        ET0 = 1;
        TR0 = 1;
        delay_ms(NOTE_BEAT_MS);

        Buzzer_Stop();          /* 音符间留短暂停顿，区分同音 repeats */
        delay_ms(NOTE_GAP_MS);
    }
    delay_ms(SONG_REST_MS);
}
