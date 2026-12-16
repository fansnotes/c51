# ch4_matrix-keyboard

基于 `c51_template` 创建的 STC89C52RC 矩阵键盘工程，用于 2026-12-16 的矩阵键盘学习与家庭作业整理。当前工程已实现 4x4 矩阵键盘扫描、按键宏映射、二进制键值显示和整数计算器。

构建与烧录方式沿用模板：CMake + SDCC 编译，stcgal 一键烧录，并自带 DTR 时序补丁。

## 当前状态

当前代码以工程实际内容为准：

- `include/homework.h` 集中定义硬件语义、按键宏和函数接口；
- `src/homework.c` 仅保留两个函数：
  - `DisplayBinaryKeys()`：显示 S1~S16 的键值；
  - `IntegerCalculator()`：基于矩阵键盘的整数四则运算；
- `src/main.c` 中两个作业调用都以注释形式保留，默认不启用任何演示；
- `delay.h` / `delay.c` 为工程内部提供的延时模块，本文不展开其内部实现。

如需运行某个作业，取消 `src/main.c` 中对应调用的注释即可：

```c
void main(void)
{
    while (1)
    {
        // 作业1演示
        // DisplayBinaryKeys();

        // 作业2演示
        // IntegerCalculator();
    }
}
```

## 目录结构

```text
ch4_matrix-keyboard/
├── CMakeLists.txt          # 顶层配置（引入工具链、项目定义）
├── toolchain-SDCC.cmake    # SDCC 交叉编译工具链
├── cmake/
│   └── pack_ihx.cmake      # .ihx -> .hex / .bin 转换脚本
├── include/
│   ├── delay.h             # 延时模块接口（工程内部提供）
│   └── homework.h          # 按键宏、作业接口与硬件语义
├── src/
│   ├── CMakeLists.txt      # 固件目标、flash 烧录目标
│   ├── delay.c             # 延时模块实现（工程内部提供）
│   ├── homework.c          # 两个作业的实现
│   └── main.c              # 主循环与演示入口
├── tools/
│   └── stcgal_patch.py     # stcgal DTR 时序补丁
└── build/                  # 构建目录（生成，已忽略）
```

新增源码时：`.c` 放 `src/` 并加入 `src/CMakeLists.txt` 的 `add_executable(main ...)`；`.h` 放 `include/`，源码里直接 `#include "xxx.h"` 即可。

## 硬件与按键映射

4x4 矩阵键盘占用 P1 口的 8 根线：

- 行线：P1.7 ~ P1.4，对应 `row = 0 ~ 3`；
- 列线：P1.3 ~ P1.0，对应 `col = 0 ~ 3`；
- 按键低电平有效：列线读到 0 表示按键按下；
- LED 接在 P2 口，低电平点亮。

按键物理连接如下：

```text
S1(P17,P13) S2(P17,P12) S3(P17,P11) S4(P17,P10)
S5(P16,P13) S6(P16,P12) S7(P16,P11) S8(P16,P10)
S9(P15,P13) S10(P15,P12) S11(P15,P11) S12(P15,P10)
S13(P14,P13) S14(P14,P12) S15(P14,P11) S16(P14,P10)
```

扫描值按行优先计算：

```c
key = row * 4U + col + 1U;
```

为了减少魔法数字，`homework.h` 中定义了两层宏：

```c
#define KEY_NONE 0U
#define KEY_S1   1U
/* ... */
#define KEY_S16 16U

#define CALC_KEY_7   KEY_S1
#define CALC_KEY_DIV KEY_S4
/* ... */
#define CALC_KEY_ADD KEY_S16
```

- `KEY_S1 ~ KEY_S16` 表示软件按键编号；
- `CALC_KEY_*` 表示这些按键在计算器中承担的功能；
- 改键盘布局时优先修改 `CALC_KEY_*`，不必改状态机主体。

## 作业 1：显示二进制键值

函数：

```c
void DisplayBinaryKeys(void);
```

目标：按下 S1~S16 后，LED 以二进制形式显示 1~16。

流程：

1. `P1 = 0xFF`，键盘进入空闲状态；
2. 逐行拉低 P1.7~P1.4；
3. 读取 P1.3~P1.0；
4. 若某列为 0，延时 20ms 后重读消抖；
5. 用 `row * 4 + col + 1` 得到按键编号；
6. 等待按键松手；
7. 将编号按位取反后送 `LEDs`。

关键点：

- 本函数不保存跨调用状态；
- 每次调用只扫描一次键盘；
- 检测到按键后会阻塞等待松手；
- 低电平点亮，所以显示前要 `key ^ 0xFFU`。

## 作业 2：整数计算器

函数：

```c
void IntegerCalculator(void);
```

目标：通过矩阵键盘输入整数并完成四则运算。

### 按键功能表

| 按键 | 功能 | 按键 | 功能 |
|---|---|---|---|
| S1 | 7 | S9 | 1 |
| S2 | 8 | S10 | 2 |
| S3 | 9 | S11 | 3 |
| S4 | ÷ | S12 | - |
| S5 | 4 | S13 | AC |
| S6 | 5 | S14 | 0 |
| S7 | 6 | S15 | = |
| S8 | × | S16 | + |

### 输入与显示范围

- 操作数范围：0~127；
- 结果范围：-127~+127；
- 整数除法向 0 截断；
- 输入超过 127、结果越界或除数为 0 时进入错误态；
- 错误态显示“仅 D8 亮”。

### 显示格式

LED 使用“符号位 + 幅值”格式：

- D8 为符号位；
- D1~D7 为幅值；
- 负数时置逻辑 bit7；
- 写入 P2 前按位取反，适配低电平点亮。

### 状态变量

状态由函数内部 `static` 变量保存：

| 变量 | 含义 |
|---|---|
| `a` | 第一个操作数 |
| `b` | 第二个操作数 |
| `result` | 最近一次计算结果 |
| `op` | 当前运算符 |
| `input` | 当前正在输入的数字 |
| `entering` | 是否正在输入多位数 |
| `afterEqual` | 是否刚按过等号 |
| `errorState` | 是否处于错误态 |

其中：

- `entering` 决定是否把新数字拼接到已有输入；
- `afterEqual` 决定是否开启新计算，或用当前结果继续计算；
- `errorState` 决定非数字键是否应被忽略。

## 代码阅读路线

为了让代码便于人工接手和 review，建议按下面顺序阅读：

1. 先看 `homework.h` 的“矩阵按键模块硬件说明”；
2. 再看 `KEY_Sn` 与 `CALC_KEY_*` 宏；
3. 然后看两个函数的接口注释；
4. 最后看 `homework.c` 中的扫描、消抖和状态机注释。

当前实现遵守一个约束：`homework.c` 只保留 `DisplayBinaryKeys()` 和 `IntegerCalculator()` 两个函数，不额外拆 helper。因此部分显示编码逻辑会有重复，但注释中已经标明原因。

## 今日收获

1. 矩阵键盘要先抽象成行列编号，再映射到 S1~S16。
2. `P1.7~P1.4` 是行线，`P1.3~P1.0` 是列线，方向不能弄反。
3. 按键消抖包括“按下确认”和“松手等待”两部分。
4. 宏定义能把物理按键和计算器功能解耦，显著降低 review 成本。
5. 计算器状态机的关键是 `entering`、`afterEqual`、`errorState`。
6. 有符号结果在 LED 上采用“D8 符号 + D1~D7 幅值”的自定义格式。
7. 详尽中文注释对硬件相关代码非常重要，尤其是有效电平、端口顺序和状态阶段。

## 构建与烧录

依赖 CMake、SDCC、Python3 + stcgal + pyserial，安装说明可参考 `c51_template/README.md`。

在 `ch4_matrix-keyboard/` 目录下执行：

```bash
mkdir -p build
cd build
cmake ..
make
```

生成 `build/src/main.hex`、`main.bin`。烧录：

```bash
make flash
```

烧录用 Python 解释器由 CMake 在配置阶段自动解析，优先使用手动覆盖和虚拟环境，必要时回退系统环境并给出提示。需要手动指定时：

```bash
cmake -DSTCGAL_PYTHON_OVERRIDE=<python路径> -DSTCGAL_PORT=<串口> ..
```

`make flash` 会通过 `tools/stcgal_patch.py` 修正 stcgal 的 DTR 时序，适配本板的冷启动下载电路。
