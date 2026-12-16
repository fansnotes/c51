#include "homework.h"

/**
 * 作业 1：显示二进制键值。
 *
 * 本函数不使用跨调用状态。每次调用都独立完成：
 *   扫描按键 -> 延时消抖 -> 等待松手 -> 把 S1~S16 的编号写到 LED。
 */
void DisplayBinaryKeys(void)
{
    uint8_t row;    /* 当前扫描的行号：0~3，对应 P1.7~P1.4 */
    uint8_t col;    /* 当前匹配的列号：0~3，对应 P1.3~P1.0 */
    uint8_t colBits;/* 读取到的列电平低 4 位；某位为 0 表示该列有键按下 */
    uint8_t mask = 0;  /* 当前列对应的位掩码，用于等待松手 */
    uint8_t key = KEY_NONE; /* 最终得到的按键编号：KEY_S1~KEY_S16，或 KEY_NONE */

    /* 空闲状态：P1 全部输出高电平，避免误判为按键按下 */
    P1 = 0xFF;

    /* 逐行扫描：row=0 拉低 P1.7，row=3 拉低 P1.4 */
    for (row = 0; row < 4; row++)
    {
        /*
         * P1.7~P1.4 作为行线，P1.3~P1.0 作为列线。
         * 每次只拉低当前行：~(1 << (7 - row))。
         * 例如 row=0 时 P1 = 0x7F（P1.7=0），row=3 时 P1 = 0xEF（P1.4=0）。
         */
        P1 = (uint8_t)(~(1U << (7U - row)));

        /* 只取低 4 位列线电平；0x0F 表示四根列线都未按下 */
        colBits = (uint8_t)(P1 & 0x0F);

        /* 第一次读取：本行没有任何列线被拉低，直接进入下一行 */
        if (colBits == 0x0F)
        {
            continue;
        }

        /* 机械按键存在抖动，延时后重读同一行确认按键确实有效 */
        delay_ms(20);
        colBits = (uint8_t)(P1 & 0x0F);

        /* 在确认有按键的行中查找具体是哪一列 */
        for (col = 0; col < 4; col++)
        {
            /*
             * col=0~3 分别对应 P1.3~P1.0，所以掩码为 1 << (3 - col)。
             * 低电平有效：列线与掩码相与为 0，说明该列按键被按下。
             */
            mask = (uint8_t)(1U << (3U - col));

            if ((colBits & mask) == 0)
            {
                /* 行优先编号：S1~S16 对应 key=1~16 */
                key = (uint8_t)(row * 4U + col + 1U);
                break;
            }
        }

        if (key != KEY_NONE)
        {
            /*
             * 当前行仍然处于选中状态，按住按键时对应列线持续为 0。
             * 这里阻塞等待按键松开，避免一次按下被识别多次。
             */
            while ((P1 & mask) == 0)
            {
            }

            /* 松手后再延时消抖，并恢复 P1 空闲电平 */
            delay_ms(20);
            P1 = 0xFF;

            /*
             * S1~S16 的编号直接作为二进制值显示。
             * LED 为低电平点亮，所以按位取反后送 P2。
             */
            LEDs = (uint8_t)(key ^ 0xFFU);
            return;
        }
    }

    /* 四行都扫描完仍未发现按键，恢复空闲电平后返回 */
    P1 = 0xFF;
}

/**
 * 作业 2：矩阵键盘整数计算器。
 *
 * 本节变量分为两类：
 *   - static 变量：计算器的“记忆”，每次按键之间持续保存；
 *   - 局部变量：只服务于本次调用，用来描述“这次按了什么键”。
 *
 * 状态机核心由 entering / afterEqual / errorState 三个标志共同决定：
 *   - entering=1 表示正在输入一个多位数；
 *   - afterEqual=1 表示上一次已经按下等号；
 *   - errorState=1 表示当前处于错误态，只接受数字键重新开始。
 */
void IntegerCalculator(void)
{
    /* ---------- 跨调用状态：计算器的持久记忆 ---------- */
    static int16_t a = 0;           /* 第一个操作数；用 int16_t 避免中间计算先被 uint8_t 截断 */
    static int16_t b = 0;           /* 第二个操作数 */
    static int16_t result = 0;      /* 最近一次计算结果；等号后重复显示或继续运算时使用 */
    static OPTION op = OP_ERR;      /* 当前已选中的运算符 */
    static uint8_t input = 0;       /* 当前正在输入的数字，范围 0~127 */
    static uint8_t entering = 0;    /* 是否处于数字输入过程中 */
    static uint8_t afterEqual = 0;  /* 是否刚按过等号 */
    static uint8_t errorState = 0;  /* 是否处于错误态 */

    /* ---------- 本次调用的临时变量 ---------- */
    uint8_t row;                    /* 当前扫描行，0~3 */
    uint8_t col;                    /* 当前匹配列，0~3 */
    uint8_t colBits;                /* P1 低 4 位列电平 */
    uint8_t mask = 0;               /* 当前列掩码，用于等待松手 */
    uint8_t key = KEY_NONE;         /* 扫描到的按键编号，或 KEY_NONE */
    uint8_t digit = 0;              /* 数字键对应的十进制值 */
    OPTION pressedOp = OP_ERR;      /* 运算符键对应的枚举值 */
    uint8_t isDigit = 0;            /* 本次按键是否为数字键 */
    uint8_t isOperator = 0;         /* 本次按键是否为运算符键 */
    uint8_t isEqual = 0;            /* 本次按键是否为等号键 */
    uint8_t isClear = 0;            /* 本次按键是否为 AC 键 */
    uint8_t logicalValue = 0;       /* 待显示的逻辑值：bit7 符号，bit6~bit0 幅值 */
    int16_t displayValue = 0;       /* 待显示的有符号数值，取值范围 -127~+127 */

    /*
     * 键盘扫描部分：与 DisplayBinaryKeys() 使用同一套行扫描、列读取和消抖方法。
     * 区别是本函数扫描到按键后不直接显示编号，而是交给下面的 switch 转成计算器事件。
     */
    P1 = 0xFF; /* 空闲态：P1 全部拉高 */

    for (row = 0; row < 4; row++)
    {
        /* 拉低第 row 行：row=0 -> P1.7，row=3 -> P1.4 */
        P1 = (uint8_t)(~(1U << (7U - row)));

        /* 读取低 4 位列线；0x0F 表示本行无按键 */
        colBits = (uint8_t)(P1 & 0x0F);

        if (colBits == 0x0F)
        {
            continue;
        }

        /* 20ms 延时消抖后重读，确认不是机械抖动造成的误触发 */
        delay_ms(20);
        colBits = (uint8_t)(P1 & 0x0F);

        for (col = 0; col < 4; col++)
        {
            /* col=0~3 对应 P1.3~P1.0；低电平表示按键按下 */
            mask = (uint8_t)(1U << (3U - col));

            if ((colBits & mask) == 0)
            {
                /* 用统一的行优先公式得到 S1~S16 编号 */
                key = (uint8_t)(row * 4U + col + 1U);
                break;
            }
        }

        if (key != KEY_NONE)
        {
            /* 等待松手，避免一次按下被重复解释为多次输入 */
            while ((P1 & mask) == 0)
            {
            }

            /* 松手消抖，恢复 P1 空闲态，并退出扫描循环 */
            delay_ms(20);
            P1 = 0xFF;
            break;
        }
    }

    /* 没有按键时不做状态更新，直接返回；LED 保持上一次显示 */
    if (key == KEY_NONE)
    {
        P1 = 0xFF;
        return;
    }

    /*
     * 按键语义转换：
     * - 数字键只设置 digit 和 isDigit；
     * - 运算符键只设置 pressedOp 和 isOperator；
     * - AC / 等号分别设置独立标志。
     * 后面的状态机只关心这些语义标志，不再关心具体是 S 几。
     */
    switch (key)
    {
        /* 键盘第一行：7 8 9 ÷ */
        case CALC_KEY_7:   digit = 7; isDigit = 1; break;
        case CALC_KEY_8:   digit = 8; isDigit = 1; break;
        case CALC_KEY_9:   digit = 9; isDigit = 1; break;
        case CALC_KEY_DIV: pressedOp = OP_DIV; isOperator = 1; break;

        /* 键盘第二行：4 5 6 × */
        case CALC_KEY_4:   digit = 4; isDigit = 1; break;
        case CALC_KEY_5:   digit = 5; isDigit = 1; break;
        case CALC_KEY_6:   digit = 6; isDigit = 1; break;
        case CALC_KEY_MUL: pressedOp = OP_MUL; isOperator = 1; break;

        /* 键盘第三行：1 2 3 - */
        case CALC_KEY_1:   digit = 1; isDigit = 1; break;
        case CALC_KEY_2:   digit = 2; isDigit = 1; break;
        case CALC_KEY_3:   digit = 3; isDigit = 1; break;
        case CALC_KEY_SUB: pressedOp = OP_SUB; isOperator = 1; break;

        /* 键盘第四行：AC 0 = + */
        case CALC_KEY_AC:  isClear = 1; break;
        case CALC_KEY_0:   digit = 0; isDigit = 1; break;
        case CALC_KEY_EQ:  isEqual = 1; break;
        case CALC_KEY_ADD: pressedOp = OP_ADD; isOperator = 1; break;

        /* 理论上扫描值只会落在 KEY_S1~KEY_S16，异常的 key 直接忽略 */
        default: return;
    }

    /* AC 键优先级最高：无论当前处于什么状态，都恢复到初始空闲状态 */
    if (isClear)
    {
        a = 0;
        b = 0;
        result = 0;
        op = OP_ERR;
        input = 0;
        entering = 0;
        afterEqual = 0;
        errorState = 0;

        /* LED 低电平点亮，全部输出 1 表示全部熄灭 */
        LEDs = 0xFF;
        return;
    }

    /*
     * 错误态处理：
     * - 除数字键和 AC 外的按键全部忽略；
     * - 数字键视为新一轮计算的第一个数字，因此先清空所有状态。
     */
    if (errorState)
    {
        if (!isDigit)
        {
            return;
        }

        a = 0;
        b = 0;
        result = 0;
        op = OP_ERR;
        input = 0;
        entering = 0;
        afterEqual = 0;
        errorState = 0;
    }

    /*
     * 数字键处理：
     * 1. afterEqual=1 说明上一轮已经按过等号，此时数字键开启新计算；
     * 2. entering=0 表示当前数字是新输入的起点，直接赋值；
     * 3. entering=1 表示正在拼多位数，例如先按 1 再按 2 得到 12；
     * 4. 输入超过 127 时进入错误态，显示“仅 D8 亮”的错误图案。
     */
    if (isDigit)
    {
        if (afterEqual)
        {
            a = 0;
            b = 0;
            result = 0;
            op = OP_ERR;
            input = 0;
            entering = 0;
            afterEqual = 0;
        }

        if (!entering)
        {
            input = digit;
            entering = 1;
        }
        else
        {
            input = (uint8_t)(input * 10U + digit);

            if (input > 127)
            {
                a = 0;
                b = 0;
                result = 0;
                op = OP_ERR;
                input = 0;
                entering = 0;
                afterEqual = 0;
                errorState = 1;

                /* 逻辑值 0x80 -> 取反后 0x7F，仅 D8 点亮 */
                LEDs = (uint8_t)(0x80U ^ 0xFFU);
                return;
            }
        }

        /* 当前输入值按低电平有效规则取反后显示 */
        LEDs = (uint8_t)(input ^ 0xFFU);
        return;
    }

    /*
     * 运算符键处理：
     * - 如果上一轮已经按过等号，当前结果 result 作为新一轮的第一个操作数，
     *   这样支持 12 + 3 = 15 之后继续按 + 4 = 19；
     * - 如果正在输入数字，则把 input 提交给 a；
     * - 记录新运算符后，LED 临时显示 a，方便确认第一个操作数。
     */
    if (isOperator)
    {
        if (afterEqual)
        {
            a = result;
            b = 0;
            input = 0;
            entering = 0;
            afterEqual = 0;
        }
        else if (entering)
        {
            a = input;
            b = 0;
            input = 0;
            entering = 0;
        }

        op = pressedOp;
        displayValue = a;

        /*
         * 有符号值转 LED 逻辑值：
         * - 负数：bit7 置 1，低 7 位放幅值；
         * - 非负数：直接使用数值作为幅值；
         * - 写 P2 前统一取反，适配低电平点亮。
         */
        if (displayValue < 0)
        {
            logicalValue = (uint8_t)(0x80U | (uint8_t)(-displayValue));
        }
        else
        {
            logicalValue = (uint8_t)displayValue;
        }

        LEDs = (uint8_t)(logicalValue ^ 0xFFU);
        return;
    }

    /*
     * 等号键处理：
     * 1. 已经按过等号：只重复显示 result，不重复计算；
     * 2. 没有运算符：把当前输入（若有）记为结果并显示；
     * 3. 有运算符：提交第二操作数 b，然后进入下面的正式计算流程。
     */
    if (isEqual)
    {
        if (afterEqual)
        {
            /* 重复按等号：不再改变任何状态，只刷新显示 */
            displayValue = result;

            if (displayValue < 0)
            {
                logicalValue = (uint8_t)(0x80U | (uint8_t)(-displayValue));
            }
            else
            {
                logicalValue = (uint8_t)displayValue;
            }

            LEDs = (uint8_t)(logicalValue ^ 0xFFU);
            return;
        }

        if (op == OP_ERR)
        {
            /*
             * 只输入了一个数字就按等号：例如输入 7 后按 =，结果就是 7。
             * 若当前没有输入，则沿用上次 result。
             */
            if (entering)
            {
                result = input;
                entering = 0;
                input = 0;
            }

            displayValue = result;

            if (displayValue < 0)
            {
                logicalValue = (uint8_t)(0x80U | (uint8_t)(-displayValue));
            }
            else
            {
                logicalValue = (uint8_t)displayValue;
            }

            LEDs = (uint8_t)(logicalValue ^ 0xFFU);
            afterEqual = 1;
            return;
        }

        /* 有运算符时确定 b：正在输入则用 input，否则视为 0 */
        if (entering)
        {
            b = input;
            entering = 0;
            input = 0;
        }
        else
        {
            b = 0;
        }

        /*
         * 根据已记录运算符执行计算。
         * a、b 最大为 127，乘法最大 16129，使用 int16_t 足够容纳中间结果。
         */
        switch (op)
        {
            case OP_ADD:
                result = a + b;
                break;

            case OP_SUB:
                result = a - b;
                break;

            case OP_MUL:
                result = a * b;
                break;

            case OP_DIV:
                /* 除数为 0 是错误输入，清空状态并显示错误图案 */
                if (b == 0)
                {
                    a = 0;
                    b = 0;
                    op = OP_ERR;
                    afterEqual = 0;
                    errorState = 1;
                    LEDs = (uint8_t)(0x80U ^ 0xFFU);
                    return;
                }
                /* C 语言整数除法向 0 截断，例如 -7/2 得 -3 */
                result = a / b;
                break;

            /* 理论不会出现非法 op；保留兜底以提高健壮性 */
            default:
                a = 0;
                b = 0;
                op = OP_ERR;
                afterEqual = 0;
                errorState = 1;
                LEDs = (uint8_t)(0x80U ^ 0xFFU);
                return;
        }

        /* 一次计算完成后清除运算符，避免重复等号再次执行同一运算 */
        op = OP_ERR;

        /* LED 只能显示 -127~+127，越界统一进入错误态 */
        if (result < -127 || result > 127)
        {
            a = 0;
            b = 0;
            result = 0;
            afterEqual = 0;
            errorState = 1;
            LEDs = (uint8_t)(0x80U ^ 0xFFU);
            return;
        }

        /* 将合法结果编码为“符号位 + 幅值”，再按低电平有效取反显示 */
        displayValue = result;

        if (displayValue < 0)
        {
            logicalValue = (uint8_t)(0x80U | (uint8_t)(-displayValue));
        }
        else
        {
            logicalValue = (uint8_t)displayValue;
        }

        LEDs = (uint8_t)(logicalValue ^ 0xFFU);

        /* 标记已按过等号：之后数字键开新局，运算符键以当前结果继续计算 */
        afterEqual = 1;
    }
}