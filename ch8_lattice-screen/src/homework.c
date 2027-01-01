#include "homework.h"

/* ==========================================================================
 * 点阵动态扫描与全局 1ms 节拍
 *
 * g_displayBuf[x]：从左到右第 x 列，bit0=顶行、bit7=底行，1=亮
 * （与 https://led.baud-dance.com/「列行式 + 阳码」的位序约定一致）。
 * 作业 1 的笑脸为手动逐点编码；作业 2 的字模由波特律动网站生成后裁剪。
 * 本板 74HC595 先移位低位到 QA(A8 底行)、先移位高位到 QH(A1 顶行)，
 * 所以写 595 之前用 reverse_bits() 做唯一一次位序转换。
 * ========================================================================== */
static volatile uint8_t g_displayBuf[8] = {0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U};
static volatile uint8_t g_scanCol = 0U;
static volatile uint16_t g_tick1ms = 0U;

/* -------------------------- 74HC595 底层驱动 ---------------------------- */

/**
 * @brief 8 位反转：适配网站字模(bit0=顶行)与 74HC595(bit7=顶行)的位序差异。
 */
static uint8_t reverse_bits(uint8_t value)
{
    uint8_t result = 0U;
    uint8_t i;

    for (i = 0U; i < 8U; i++)
    {
        result = (uint8_t)((result << 1) | (value & 1U));
        value >>= 1;
    }
    return result;
}

/**
 * @brief 向 74HC595 串行写入 1 字节并锁存输出（先发高位，与官方攻略一致）。
 */
static void HC595_WriteByte(uint8_t dat)
{
    uint8_t i;

    for (i = 0U; i < 8U; i++)
    {
        MATRIX_SER = (dat & 0x80U) ? 1 : 0;
        dat = (uint8_t)(dat << 1);
        MATRIX_SRCLK = 0;
        NOP();
        MATRIX_SRCLK = 1;   /* 上升沿移入一位 */
        NOP();
    }
    MATRIX_RCLK = 0;
    NOP();
    MATRIX_RCLK = 1;        /* 上升沿锁存到并行输出 */
}

/**
 * @brief 动态扫描一列：先关所有列避免串行移位期间的鬼影，再送行数据、开目标列。
 */
static void Matrix_ScanColumn(uint8_t col)
{
    MATRIX_COL_PORT = 0xFFU;    /* P0.7~P0.0 全高，所有列阴极截止 */
    HC595_WriteByte(reverse_bits(g_displayBuf[col]));
    MATRIX_COL_PORT = (uint8_t)~(1U << (7U - col));  /* 选中第 col 列阴极(低) */
}

/**
 * @brief 定时器 0 中断：每 1ms 刷新一列，8ms 扫完一帧（约 125Hz，肉眼无闪烁）。
 */
void Timer0_ISR(void) __interrupt(TF0_VECTOR)
{
    TH0 = TIMER0_TH0_INIT;
    TL0 = TIMER0_TL0_INIT;

    g_tick1ms++;
    Matrix_ScanColumn(g_scanCol);
    g_scanCol = (uint8_t)((g_scanCol + 1U) & 7U);
}

/**
 * @brief 初始化 74HC595 控制引脚、T0 方式 1（1ms）并启动中断。
 */
void Matrix_Init(void)
{
    MATRIX_SRCLK = 0;
    MATRIX_RCLK = 0;
    MATRIX_SER = 0;
    MATRIX_COL_PORT = 0xFFU;    /* 初始全灭 */

    TMOD = (uint8_t)((TMOD & 0xF0U) | 0x01U);  /* T0 方式 1，保留 T1 配置 */
    TH0 = TIMER0_TH0_INIT;
    TL0 = TIMER0_TL0_INIT;
    ET0 = 1;    /* 允许 T0 溢出中断 */
    EA = 1;     /* 开总中断 */
    TR0 = 1;    /* 启动 T0 */
}

/* 读取一次 1ms 计数值；uint16_t 回绕不影响差值计算 */
static uint16_t now_ms(void)
{
    return g_tick1ms;
}

/**
 * @brief 清屏；短暂关 T0 中断，避免 8 列逐列改写时被扫描到半帧。
 */
static void Matrix_Clear(void)
{
    uint8_t x;

    ET0 = 0;
    for (x = 0U; x < 8U; x++)
    {
        g_displayBuf[x] = 0U;
    }
    ET0 = 1;
}

/**
 * @brief 点亮/熄灭指定坐标的像素（网站位序：bit0=顶行）。
 */
static void Matrix_SetPixel(uint8_t x, uint8_t y, uint8_t on)
{
    uint8_t mask = (uint8_t)(1U << y);

    if (on)
    {
        g_displayBuf[x] = (uint8_t)(g_displayBuf[x] | mask);
    }
    else
    {
        g_displayBuf[x] = (uint8_t)(g_displayBuf[x] & (uint8_t)(~mask));
    }
}

/* ==========================================================================
 * 作业 1：显示笑脸（手动逐点编码）
 *
 * 8x8 笑脸按行从上到下、列从左到右直接画出，'#' 表示点亮、'.' 表示熄灭。
 * DisplaySmiley() 再把逐行图样转成 g_displayBuf 的逐列字节（bit0=顶行）。
 * ========================================================================== */
static const char SMILEY_ROWS[8][9] = {
    "..####..",
    ".#....#.",
    "#.#..#.#",
    "#.#..#.#",
    "#......#",
    "#.####.#",
    ".#....#.",
    "..####.."
};

void DisplaySmiley(void)
{
    uint8_t x;
    uint8_t y;

    ET0 = 0;
    for (x = 0U; x < 8U; x++)
    {
        g_displayBuf[x] = 0U;
        for (y = 0U; y < 8U; y++)
        {
            if (SMILEY_ROWS[y][x] == '#')
            {
                g_displayBuf[x] = (uint8_t)(g_displayBuf[x] | (uint8_t)(1U << y));
            }
        }
    }
    ET0 = 1;
}

/* ==========================================================================
 * 作业 2：滚动字幕 "HELLO WORLD！"
 *
 * 字模来自波特律动 LED 字模生成器 https://led.baud-dance.com/ ：
 *   font=wenquanyi_9pt（文泉驿·点阵字 9pt），width=12、height=12，
 *   mode=列行式、color=阳码，text="HELLO WORLD！"。
 * 大写字母在源行 2~9 恰好占满 8 行，故直接取源行 2~9 映射到显示行 0~7，
 * 每字符取 9 列有效列（W 最宽）+ 1 列间隔。
 * 每步把帧缓冲左移一列、从右边缘写入下一列，因此屏幕上文字正序且向左移动；
 * 末尾 8 列全 0 让字幕完整移出屏幕后再循环。
 * ========================================================================== */
#define SCROLL_STEP_MS  120U   /* 每列停留时间，约 8.3 列/秒 */
#define HELLO_COLS_LEN  128U   /* 12 字符 x 10 列 + 末尾 8 列空白 */

static const uint8_t HELLO_WORLD_COLS[HELLO_COLS_LEN] = {
    /* H                   E                   L                   L */
    0xFFU, 0x08U, 0x08U, 0x08U, 0x08U, 0xFFU, 0x00U, 0x00U, 0x00U, 0x00U,
    0xFFU, 0x89U, 0x89U, 0x89U, 0x89U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U,
    0xFFU, 0x80U, 0x80U, 0x80U, 0x80U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U,
    0xFFU, 0x80U, 0x80U, 0x80U, 0x80U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U,
    /* O                   (空格)               W */
    0x3CU, 0x42U, 0x81U, 0x81U, 0x81U, 0x42U, 0x3CU, 0x00U, 0x00U, 0x00U,
    0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U,
    0x07U, 0x38U, 0xC0U, 0x38U, 0x07U, 0x38U, 0xC0U, 0x38U, 0x07U, 0x00U,
    /* O                   R                   L                   D */
    0x3CU, 0x42U, 0x81U, 0x81U, 0x81U, 0x42U, 0x3CU, 0x00U, 0x00U, 0x00U,
    0xFFU, 0x11U, 0x11U, 0x31U, 0x4EU, 0x80U, 0x00U, 0x00U, 0x00U, 0x00U,
    0xFFU, 0x80U, 0x80U, 0x80U, 0x80U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U,
    0xFFU, 0x81U, 0x81U, 0x81U, 0x81U, 0x42U, 0x3CU, 0x00U, 0x00U, 0x00U,
    /* ！                  末尾留白 */
    0x00U, 0x00U, 0x00U, 0x07U, 0xBFU, 0x07U, 0x00U, 0x00U, 0x00U, 0x00U,
    0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U, 0x00U
};

void ScrollHelloWorld(void)
{
    static uint8_t initialized = 0U;
    static uint8_t colIndex = 0U;
    static uint16_t lastStep = 0U;
    uint8_t x;

    if (!initialized)
    {
        Matrix_Clear();
        initialized = 1U;
        lastStep = now_ms();
        return;
    }

    if ((uint16_t)(now_ms() - lastStep) < SCROLL_STEP_MS)
    {
        return;
    }
    lastStep = now_ms();

    /* 整体左移一列，新字模列从右边缘进入 */
    ET0 = 0;
    for (x = 0U; x < 7U; x++)
    {
        g_displayBuf[x] = g_displayBuf[x + 1U];
    }
    g_displayBuf[7U] = HELLO_WORLD_COLS[colIndex];
    ET0 = 1;

    colIndex++;
    if (colIndex >= HELLO_COLS_LEN)
    {
        colIndex = 0U;
    }
}

/* ==========================================================================
 * 作业 3：简易贪吃蛇
 *
 * 规则：
 *   K1 向上、K2 向下、K3 向左、K4 向右（按下为低电平，20ms 消抖）；
 *   撞到 8x8 边界时穿墙环绕，不退出；
 *   结束条件 1：撞到自己身体 → 显示已吃食物数（两位 3x5 数字）；
 *   结束条件 2：蛇铺满 64 格、无法再放置食物 → 通关，显示分数并点亮右下角那一颗 LED；
 *   结束后停留显示结果，按任意键立即重开一局。
 * ========================================================================== */
#define SNAKE_MAX_LEN     64U
#define SNAKE_STEP_MS     300U
#define KEY_DEBOUNCE_MS   20U
#define KEY_NONE          0xFFU

/* 蛇身共 128 字节，放在 STC89C52RC 的 256B 外部 RAM（XRAM）中，
 * 避免挤占 8051 内部 DSEG 的连续空间导致链接失败。 */
static __xdata uint8_t g_snakeX[SNAKE_MAX_LEN];
static __xdata uint8_t g_snakeY[SNAKE_MAX_LEN];
static uint8_t g_head = 0U;
static uint8_t g_tail = 0U;
static uint8_t g_len = 0U;
static uint8_t g_foodX = 0xFFU;
static uint8_t g_foodY = 0xFFU;
static uint8_t g_score = 0U;
static uint8_t g_dir = SNAKE_DIR_RIGHT;
static uint8_t g_gameOver = 0U;
static uint16_t g_lfsr = 0xACE1U;

/* 3x5 数字字模，网站列行式阳码（每列 bit0=顶行） */
static const uint8_t DIGIT_3X5[10][3] = {
    {0x1FU, 0x11U, 0x1FU},  /* 0 */
    {0x12U, 0x1FU, 0x10U},  /* 1 */
    {0x1DU, 0x15U, 0x17U},  /* 2 */
    {0x15U, 0x15U, 0x1FU},  /* 3 */
    {0x07U, 0x04U, 0x1FU},  /* 4 */
    {0x17U, 0x15U, 0x1DU},  /* 5 */
    {0x1FU, 0x15U, 0x1DU},  /* 6 */
    {0x01U, 0x01U, 0x1FU},  /* 7 */
    {0x1FU, 0x15U, 0x1FU},  /* 8 */
    {0x17U, 0x15U, 0x1FU}   /* 9 */
};

static uint16_t NextRandom(void)
{
    g_lfsr ^= (uint16_t)(g_lfsr << 7);
    g_lfsr ^= (uint16_t)(g_lfsr >> 9);
    g_lfsr ^= (uint16_t)(g_lfsr << 8);
    return g_lfsr;
}

static uint8_t Occupied(uint8_t x, uint8_t y)
{
    uint8_t k;
    uint8_t idx;

    for (k = 0U; k < g_len; k++)
    {
        idx = (uint8_t)((g_tail + k) & (SNAKE_MAX_LEN - 1U));
        if (g_snakeX[idx] == x && g_snakeY[idx] == y)
        {
            return 1U;
        }
    }
    return 0U;
}

/** 在空格中随机挑一格放食物；若蛇已占满 64 格则标记无可放位置。 */
static void SpawnFood(void)
{
    uint8_t freeCount = 0U;
    uint8_t target;
    uint8_t x, y;

    for (y = 0U; y < 8U; y++)
    {
        for (x = 0U; x < 8U; x++)
        {
            if (!Occupied(x, y))
            {
                freeCount++;
            }
        }
    }
    if (freeCount == 0U)
    {
        g_foodX = 0xFFU;
        g_foodY = 0xFFU;
        return;
    }

    target = (uint8_t)(NextRandom() % freeCount);
    for (y = 0U; y < 8U; y++)
    {
        for (x = 0U; x < 8U; x++)
        {
            if (!Occupied(x, y))
            {
                if (target == 0U)
                {
                    g_foodX = x;
                    g_foodY = y;
                    return;
                }
                target--;
            }
        }
    }
}

/** 把整条蛇与食物画到帧缓冲。 */
static void RenderSnake(void)
{
    uint8_t k;
    uint8_t idx;

    Matrix_Clear();
    ET0 = 0;
    for (k = 0U; k < g_len; k++)
    {
        idx = (uint8_t)((g_tail + k) & (SNAKE_MAX_LEN - 1U));
        Matrix_SetPixel(g_snakeX[idx], g_snakeY[idx], 1U);
    }
    if (g_foodX < 8U && g_foodY < 8U)
    {
        Matrix_SetPixel(g_foodX, g_foodY, 1U);
    }
    ET0 = 1;
}

/** 游戏结束时在屏幕上居中显示两位分数（3x5 数字 + 1 列间隔，占 7 列 5 行）。 */
static void RenderScore(uint8_t score)
{
    uint8_t tens = (uint8_t)(score / 10U);
    uint8_t ones = (uint8_t)(score % 10U);
    uint8_t i;

    Matrix_Clear();
    ET0 = 0;
    for (i = 0U; i < 3U; i++)
    {
        /* 左移 1 行使 5 行数字落在第 1~5 行，上下各留 1 行空白 */
        g_displayBuf[i]       = (uint8_t)(DIGIT_3X5[tens][i] << 1);
        g_displayBuf[4U + i]  = (uint8_t)(DIGIT_3X5[ones][i] << 1);
    }
    ET0 = 1;
}

/** 通关画面：先显示两位分数，再额外点亮右下角那一颗 LED（第 7 列、第 7 行）。 */
static void RenderWin(uint8_t score)
{
    RenderScore(score);
    ET0 = 0;
    /* 分数占第 0~6 列、第 1~5 行，右下角像素与分数不重叠 */
    Matrix_SetPixel(7U, 7U, 1U);
    ET0 = 1;
}

/** 开新一局：初始 3 节蛇向右，随机放食物。 */
static void Snake_Reset(void)
{
    g_lfsr = (uint16_t)(0xACE1U ^ now_ms());
    if (g_lfsr == 0U)
    {
        g_lfsr = 1U;
    }
    g_tail = 0U;
    g_head = 2U;
    g_len = 3U;
    g_snakeX[0] = 1U; g_snakeY[0] = 4U;
    g_snakeX[1] = 2U; g_snakeY[1] = 4U;
    g_snakeX[2] = 3U; g_snakeY[2] = 4U;
    g_dir = SNAKE_DIR_RIGHT;
    g_score = 0U;
    g_gameOver = 0U;
    SpawnFood();
    RenderSnake();
}

/** 读取当前按下的独立按键；无按键返回 KEY_NONE。 */
static uint8_t ReadKey(void)
{
    if (!KEY_UP)
    {
        return (uint8_t)SNAKE_DIR_UP;
    }
    if (!KEY_DOWN)
    {
        return (uint8_t)SNAKE_DIR_DOWN;
    }
    if (!KEY_LEFT)
    {
        return (uint8_t)SNAKE_DIR_LEFT;
    }
    if (!KEY_RIGHT)
    {
        return (uint8_t)SNAKE_DIR_RIGHT;
    }
    return KEY_NONE;
}

/** 判断新方向是否为当前方向的 180 度反向（禁止掉头咬自己）。 */
static uint8_t IsOpposite(uint8_t a, uint8_t b)
{
    return (uint8_t)(((a == SNAKE_DIR_LEFT)  && (b == SNAKE_DIR_RIGHT)) ||
                     ((a == SNAKE_DIR_RIGHT) && (b == SNAKE_DIR_LEFT))  ||
                     ((a == SNAKE_DIR_UP)    && (b == SNAKE_DIR_DOWN))  ||
                     ((a == SNAKE_DIR_DOWN)  && (b == SNAKE_DIR_UP)));
}

void PlaySnake(void)
{
    static uint8_t initialized = 0U;
    static uint8_t lastRawKey = KEY_NONE;
    static uint8_t stableKey = KEY_NONE;
    static uint8_t pendingDir = KEY_NONE;
    static uint16_t lastKeyChange = 0U;
    static uint16_t lastStep = 0U;

    uint8_t rawKey;
    uint8_t grow;
    uint8_t checkLen;
    uint8_t newHead;
    uint8_t nx, ny;
    uint8_t k;
    uint8_t idx;

    if (!initialized)
    {
        initialized = 1U;
        lastStep = now_ms();
        lastKeyChange = lastStep;
        Snake_Reset();
        return;
    }

    /* ---------- 按键消抖：稳定 KEY_DEBOUNCE_MS 后接受一次新方向 ---------- */
    rawKey = ReadKey();
    if (rawKey != lastRawKey)
    {
        lastRawKey = rawKey;
        lastKeyChange = now_ms();
    }
    if (rawKey == KEY_NONE)
    {
        stableKey = KEY_NONE;
    }
    else if ((rawKey != stableKey) &&
             ((uint16_t)(now_ms() - lastKeyChange) >= KEY_DEBOUNCE_MS))
    {
        stableKey = rawKey;
        pendingDir = rawKey;
    }

    /* ---------- 游戏结束：停留显示分数，按任意键立即重开 ---------- */
    if (g_gameOver)
    {
        if (pendingDir != KEY_NONE)
        {
            pendingDir = KEY_NONE;
            Snake_Reset();
        }
        return;
    }

    /* ---------- 每 SNAKE_STEP_MS 走一步 ---------- */
    if ((uint16_t)(now_ms() - lastStep) < SNAKE_STEP_MS)
    {
        return;
    }
    lastStep = now_ms();

    if (pendingDir != KEY_NONE)
    {
        if (!IsOpposite(pendingDir, g_dir))
        {
            g_dir = pendingDir;
        }
        pendingDir = KEY_NONE;
    }

    newHead = (uint8_t)((g_head + 1U) & (SNAKE_MAX_LEN - 1U));
    nx = g_snakeX[g_head];
    ny = g_snakeY[g_head];
    switch (g_dir)
    {
        case SNAKE_DIR_LEFT:  nx = (uint8_t)((nx + 7U) & 7U); break;
        case SNAKE_DIR_RIGHT: nx = (uint8_t)((nx + 1U) & 7U); break;
        case SNAKE_DIR_UP:    ny = (uint8_t)((ny + 7U) & 7U); break;
        default:              ny = (uint8_t)((ny + 1U) & 7U); break;
    }

    grow = (uint8_t)((g_foodX < 8U) && (nx == g_foodX) && (ny == g_foodY));

    /* 不吃食物时尾巴会让出，故自撞检测排除最后一节尾格；增长时整条身体都要查 */
    checkLen = (uint8_t)(g_len - (grow ? 0U : 1U));
    for (k = 0U; k < checkLen; k++)
    {
        idx = (uint8_t)((g_tail + k) & (SNAKE_MAX_LEN - 1U));
        if (g_snakeX[idx] == nx && g_snakeY[idx] == ny)
        {
            g_gameOver = 1U;
            RenderScore(g_score);
            return;
        }
    }

    g_head = newHead;
    g_snakeX[g_head] = nx;
    g_snakeY[g_head] = ny;

    if (grow)
    {
        g_len++;
        g_score++;
        SpawnFood();
        /* 找不到空格：蛇已铺满全部 64 颗 LED，通关 */
        if (g_foodX >= 8U)
        {
            g_gameOver = 1U;
            RenderWin(g_score);
            return;
        }
    }
    else
    {
        g_tail = (uint8_t)((g_tail + 1U) & (SNAKE_MAX_LEN - 1U));
    }
    RenderSnake();
}
