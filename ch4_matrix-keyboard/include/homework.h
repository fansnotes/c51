#ifndef __HOMEWORK_H__
#define __HOMEWORK_H__

#include <mcs51/stc89.h>
#include <stdint.h>      
#include "delay.h"       

/**
 * @brief 计算器内部使用的运算符类型。
 *
 */
typedef enum {
    OP_ERR = 0, /* 无有效运算符或错误状态 */
    OP_ADD,     /* 加法：+ */
    OP_SUB,     /* 减法：- */
    OP_MUL,     /* 乘法：× */
    OP_DIV      /* 除法：÷ */
} OPTION;

/**
 * 矩阵按键模块硬件说明：
 *
 * 4x4 矩阵键盘占用 P1 口的 8 根线：
 *   - 行线：P1.7 ~ P1.4，对应代码中的 row = 0 ~ 3；
 *   - 列线：P1.3 ~ P1.0，对应代码中的 col = 0 ~ 3。
 *
 * 按键物理连接如下（Sn 为丝印开关名，(Px, Py) 表示连接 Px 与 Py 两根线）：
 *   S1(P17,P13) S2(P17,P12) S3(P17,P11) S4(P17,P10)
 *   S5(P16,P13) S6(P16,P12) S7(P16,P11) S8(P16,P10)
 *   S9(P15,P13) S10(P15,P12) S11(P15,P11) S12(P15,P10)
 *   S13(P14,P13) S14(P14,P12) S15(P14,P11) S16(P14,P10)
 *
 * 约定：
 *   1. 每次只拉低一行，其余行保持高电平；列线用于读入电平；
 *   2. 本板子是低电平有效：某一列读到 0，说明该行该列的按键被按下；
 *   3. 行、列都从 0 开始编号，最终扫描值按“行优先”计算：
 *      key = row * 4 + col + 1；
 *   4. 因此 S1~S16 是软件编号，不是引脚号，也不是 P1 的位号。
 *
 * 注意：上面例子中的“1/0 使能”仅用于解释矩阵导通条件。本开发板实际逻辑是
 * “低电平表示该按键按下”，因此读取列线时 0 表示按下，1 表示未按下。
 */

/* LED 硬件语义：8 个 LED 接在 P2 口，且低电平点亮。 */
#define LEDs P2         /* 8 个 LED 对应的端口寄存器 */
#define LIGHT 0         /* 输出 0 时 LED 点亮 */
#define DARK 1          /* 输出 1 时 LED 熄灭 */

/**
 * 矩阵按键扫描值宏。
 *
 * KEY_NONE 表示当前没有扫描到有效按键。
 * KEY_S1 ~ KEY_S16 与扫描公式 key = row * 4 + col + 1 一一对应：
 *   KEY_S1  -> row=0, col=0
 *   KEY_S4  -> row=0, col=3
 *   KEY_S13 -> row=3, col=0
 *   KEY_S16 -> row=3, col=3
 *
 */
#define KEY_NONE 0U

#define KEY_S1  1U
#define KEY_S2  2U
#define KEY_S3  3U
#define KEY_S4  4U
#define KEY_S5  5U
#define KEY_S6  6U
#define KEY_S7  7U
#define KEY_S8  8U
#define KEY_S9  9U
#define KEY_S10 10U
#define KEY_S11 11U
#define KEY_S12 12U
#define KEY_S13 13U
#define KEY_S14 14U
#define KEY_S15 15U
#define KEY_S16 16U

/**
 * 计算器语义按键映射。
 *
 * 这些宏把“物理按键”翻译成“计算器的功能含义”。例如 CALC_KEY_DIV 定义为
 * KEY_S4，表示按下 S4 时，计算器应执行除法运算符选择。
 *
 * 如果以后要改键盘布局（比如把“+”换到别的键），原则上只改这里即可，
 * 不需要修改 IntegerCalculator() 里的状态机代码。
 */
#define CALC_KEY_7   KEY_S1   /* S1: 数字 7 */
#define CALC_KEY_8   KEY_S2   /* S2: 数字 8 */
#define CALC_KEY_9   KEY_S3   /* S3: 数字 9 */
#define CALC_KEY_DIV KEY_S4   /* S4: 除号 ÷ */
#define CALC_KEY_4   KEY_S5   /* S5: 数字 4 */
#define CALC_KEY_5   KEY_S6   /* S6: 数字 5 */
#define CALC_KEY_6   KEY_S7   /* S7: 数字 6 */
#define CALC_KEY_MUL KEY_S8   /* S8: 乘号 × */
#define CALC_KEY_1   KEY_S9   /* S9: 数字 1 */
#define CALC_KEY_2   KEY_S10  /* S10: 数字 2 */
#define CALC_KEY_3   KEY_S11  /* S11: 数字 3 */
#define CALC_KEY_SUB KEY_S12  /* S12: 减号 - */
#define CALC_KEY_AC  KEY_S13  /* S13: AC 清除 */
#define CALC_KEY_0   KEY_S14  /* S14: 数字 0 */
#define CALC_KEY_EQ  KEY_S15  /* S15: 等号 = */
#define CALC_KEY_ADD KEY_S16  /* S16: 加号 + */

/**
 * @brief 作业 1：把按下的 S1~S16 以二进制形式显示在 LED 上。
 *
 * 调用方式：
 *   - 在 main() 的无限循环中反复调用；
 *   - 每调用一次，函数只扫描一次 4x4 矩阵键盘。
 *
 * 扫描与消抖流程：
 *   1. 先令 P1 = 0xFF，键盘处于空闲状态；
 *   2. 逐行拉低 P1.7~P1.4，并读取 P1.3~P1.0 的列电平；
 *   3. 若某列读到 0，延时 20ms 后重新读取，用于滤除机械抖动；
 *   4. 确认按键后等待松手，再恢复 P1 = 0xFF。
 *
 * 显示规则：
 *   - S1~S16 按行优先顺序显示数值 1~16；
 *   - 例如按下 S1 显示 1，对应 D1 亮；按下 S16 显示 16，对应 D4 和 D5 亮；
 *   - 板载 LED 为低电平有效，所以逻辑值写入 LEDs 前需要按位取反。
 *
 * 副作用与注意事项：
 *   - 检测到按键后，函数会阻塞等待按键释放；
 *   - 没有按键时函数直接返回，不修改 LED 显示内容；
 *   - 本函数不保存任何跨调用状态。
 */
void DisplayBinaryKeys(void);

/**
 * @brief 作业 2：基于 4x4 矩阵键盘的整数计算器。
 *
 * 总体行为：
 *   - 每次调用扫描一次键盘，并根据本次按键更新内部状态；
 *   - 状态保存在函数内部的 static 变量中，跨调用保持；
 *   - main() 应在无限循环中反复调用本函数。
 *
 * 输入与运算范围：
 *   - 参与运算的操作数 a、b 为 0~127 的非负整数；
 *   - 结果允许为负数，但显示范围限制在 -127~+127；
 *   - 整数除法向 0 截断，例如 7/2 得 3，-7/2 得 -3；
 *   - 输入超过 127、运算结果越界、除数为 0 时进入错误态，LED 仅显示“错误图案”。
 *
 * LED 显示格式（有符号 8 位“符号 + 幅值”）：
 *   - D8 为符号位：1 表示负数，0 表示非负数；
 *   - D1~D7 为幅值位：表示 |value|；
 *   - 因为 LED 低电平点亮，最终写入 P2 前仍需按位取反；
 *   - 错误态使用逻辑值 0x80，即只有 D8 亮。
 *
 * 按键功能映射：
 *   - 数字键：S1~S3、S5~S7、S9~S11、S14，分别对应 7/8/9、4/5/6、1/2/3、0；
 *   - 运算键：S4=÷，S8=×，S12=-，S16=+；
 *   - S13=AC：清空所有状态和显示；
 *   - S15==：执行计算或重复显示上一次结果。
 *
 * 状态机说明：
 *   1. 未输入状态：按下数字键开始新输入；
 *   2. 输入中状态：继续按数字键会拼成多位数，超过 127 进入错误态；
 *   3. 运算符状态：记录当前运算符，等待第二操作数；
 *   4. 等号状态：执行运算，之后按数字键开始新计算，按运算符键则以当前结果继续计算；
 *   5. 错误状态：只接受数字键重新开始，或 AC 清除。
 *
 */
void IntegerCalculator(void);

#endif