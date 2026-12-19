# ch5_lcd1602

基于 `c51_template` 创建的 STC89C52RC LCD1602 工程，用于 LCD1602 液晶显示的学习与实验。(PS:当前设备为外设，故仅作扩展了解)

构建与烧录方式沿用模板：CMake + SDCC 编译，stcgal 一键烧录，并自带 DTR 时序补丁。完整的依赖安装、命令速查、虚拟环境与串口配置说明见 [`c51_template/README.md`](../c51_template/README.md)。

## LCD1602演示

程序上电后初始化 LCD1602，并在第一行显示 `hello world`：

```c
void main(void)
{
    LCDInit();
    LCDShowString(1, 1, "hello world");

    while (1)
    {
    }
}
```

显示一次后即保持，无需在循环中反复刷新。对外接口、硬件映射宏与 HD44780 指令码宏集中在 `include/homework.h`，时序与各显示函数的实现在 `src/homework.c`。

## 硬件连接（依据原理图）

依据 [`STC89C52RC开发板原理图.pdf`](../reference/开发板原理图/STC89C52RC开发板原理图.pdf) 中"LCD1602接口"一节，J2 采用 8 位并行方式：

| LCD1602 引脚 | 连接 / 说明 |
|--------------|-------------|
| 1 GND、2 VCC | 电源 |
| 3 VO | 对比度，由板载 RJ1 电位器调节 |
| 4 RS | `LCD_RS` → **P2.6**（0=命令，1=数据） |
| 5 RW | `LCD_RW` → **P2.5**（本工程只写不读，恒为 0） |
| 6 E | `LCD_EN` → **P2.7**（下降沿锁存） |
| 7~14 DB0~DB7 | `LCD_DP` → **P0.0~P0.7**（板上 10K 排阻上拉） |
| 15 BGVCC、16 BGGND | 背光，分别接 VCC 与 GND |

因为不使用读操作，RW 固定输出 0，无需切换 P0 的输入/输出方向。

## 接口函数（`include/homework.h`）

| 函数 | 功能 |
|------|------|
| `LCDInit(void)` | 8 位接口初始化：上电延时、三次 0x30 握手、设置 2 行/5x8、清屏、开显示 |
| `LCDShowChar(line, col, ch)` | 在指定位置显示一个字符 |
| `LCDShowString(line, col, str)` | 从指定位置开始显示以 `'\0'` 结尾的字符串 |
| `LCDShowNum(line, col, num, len)` | 十进制显示，右对齐、高位补 0 |
| `LCDShowSignedNum(line, col, num, len)` | 带符号十进制，先显示 `+`/`-`，再显示 `len` 位幅值 |
| `LCDShowHexNum(line, col, num, len)` | 十六进制显示（大写 A~F） |
| `LCDShowBinNum(line, col, num, len)` | 二进制显示 |

位置参数 `line` 取 1~2（第一/第二行），`col` 取 1~16（对应 DDRAM 地址 0x00+偏移 / 0x40+偏移）。

### 宏定义与内部辅助函数

`include/homework.h` 中集中定义了三类宏：

- 硬件映射：`LCD_RS`(P2.6)、`LCD_RW`(P2.5)、`LCD_EN`(P2.7)、`LCD_DP`(P0)；
- HD44780 指令码：`LCD_CLEAR_DISPLAY`、`LCD_RETURN_HOME`、`LCD_ENTRY_MODE`、`LCD_DISPLAY_OFF`、`LCD_DISPLAY_ON`、`LCD_FUNCTION_SET`、`LCD_SET_DDRAM`；
- DDRAM 行首地址：`LCD_ROW1_BASE`(0x00)、`LCD_ROW2_BASE`(0x40)。

`src/homework.c` 中另有 4 个以 `static` 修饰的辅助函数，仅在文件内部使用、不在头文件中声明：

| 辅助函数 | 作用 |
|----------|------|
| `LCDWriteCommand()` | 写命令：RS=0，按 EN 下降沿时序送出指令，并等待指令执行完成 |
| `LCDWriteData()` | 写字符：RS=1，按同样时序写入当前 DDRAM 地址，地址自动加 1 |
| `LCDSetCursor()` | 把 1~2 行、1~16 列换算成 DDRAM 地址 |
| `LCDHexDigit()` | 把 0~15 的半字节转成 ASCII 字符（0~9 / A~F） |

## 作业

`src/main.c` 中的作业注释：

```
学有余力的同学可考虑一下作业:考虑结合上一期的作业结合LCD1602显示制作一个整数计算器 :)
```

即把上一期 [`ch4_matrix-keyboard`](../ch4_matrix-keyboard/README.md) 的整数计算器，与本期 LCD1602 显示结合，改造成带屏幕显示的整数计算器。

### 当前演示

```c
LCDInit();
LCDShowString(1, 1, "hello world");
```

依据是原理图完成 LCD1602 的 8 位并行驱动：上电延时、三次 0x30 握手、0x38 功能设置、清屏后开显示，再逐字符写入 DDRAM。实现流程与关键点见上文"接口函数""宏定义与内部辅助函数"两节。

### 作业思路（待实现）

上一期计算器的接口与按键映射在 `ch4_matrix-keyboard` 中：

- 函数：`void IntegerCalculator(void)`，内部用 `static` 变量保存操作数、运算符与输入状态；
- 按键：S1~S16 映射为 7/8/9/÷、4/5/6/×、1/2/3/−、AC/0/=/+（详见 ch4 README 的按键功能表）；
- 范围：操作数 0~127，结果 −127~+127，错误态用 LED 图案表示。

移植到本工程时，需要把显示部分从 LED 换成 LCD1602：

1. 复用矩阵键盘扫描（扫描逻辑在 ch4 的 `homework.c`，占用 P1 口）与计算器状态机；
2. 把按键输入、运算符和计算结果分别用 `LCDShowNum` / `LCDShowSignedNum` 显示在 LCD1602 的两行上：
   - 可用 `LCDShowNum(1, 1, num, 5)` 显示操作数；
   - 用 `LCDShowSignedNum(2, 1, result, 5)` 显示带符号结果；
3. 把错误态从 LED 图案改为 LCD1602 上的文字提示；
4. 注意 LED 为低电平点亮（`key ^ 0xFFU`），LCD 直接写字符 ASCII，两者显示逻辑不同。

> LED 显示代码与 LCD 显示代码不要混用同一套取值约定；移植时以各工程 `homework.c` 的实际实现为准。

### 其他显示函数的调用示例

同一工程还提供字符、十进制、有符号十进制、十六进制与二进制显示函数，可用于上述作业的显示部分：

| 函数 | 调用示例 | 显示效果 |
|------|----------|----------|
| `LCDShowChar` | `LCDShowChar(1, 1, 'A')` | 第 1 行第 1 列显示 `A` |
| `LCDShowNum` | `LCDShowNum(1, 1, 123, 5)` | 右对齐显示 `00123` |
| `LCDShowSignedNum` | `LCDShowSignedNum(1, 1, -45, 3)` | 显示 `-045`（符号位不计入长度） |
| `LCDShowHexNum` | `LCDShowHexNum(1, 1, 0x2A, 4)` | 显示 `002A` |
| `LCDShowBinNum` | `LCDShowBinNum(1, 1, 5, 8)` | 显示 `00000101` |

## 目录结构

```text
ch5_lcd1602/
├── CMakeLists.txt          # 顶层配置（项目名 ch5_lcd1602，引入工具链）
├── toolchain-SDCC.cmake    # SDCC 交叉编译工具链
├── cmake/
│   └── pack_ihx.cmake      # .ihx -> .hex / .bin 转换脚本
├── include/
│   ├── homework.h          # 引脚/指令码宏与显示接口声明
│   └── delay.h             # 延时模块接口
├── src/
│   ├── CMakeLists.txt      # 固件目标、flash 烧录目标
│   ├── homework.c          # 4 个辅助函数与各显示函数实现
│   ├── delay.c             # 延时模块实现
│   └── main.c              # 上电显示 "hello world"
├── tools/
│   └── stcgal_patch.py     # stcgal DTR 时序补丁
└── build/                  # 构建目录（生成，已 gitignore）
```

新增源码时：`.c` 放 `src/` 并加入 `src/CMakeLists.txt` 的 `add_executable(main ...)`；`.h` 放 `include/`，源码里直接 `#include "xxx.h"` 即可。

## 构建与烧录

```bash
# 首次配置（在激活 stcgal 虚拟环境后，或从项目根目录指定）
VIRTUAL_ENV=<你的虚拟环境路径> cmake -S ch5_lcd1602 -B ch5_lcd1602/build
cmake --build ch5_lcd1602/build

# 烧录（串口默认 /dev/ttyUSB0，可用 -DSTCGAL_PORT=... 覆盖）
cd ch5_lcd1602/build && make flash
```

产物位于 `build/src/`：`main.ihx`、`main.hex`、`main.bin`。

对比度由板上RJ1电位器调节；若上电后看不到字符，先缓慢旋转RJ1。

## 参考资料

- LCD1602 中文资料：[`reference/开发板芯片数据手册/LCD1602液晶完整中文资料.pdf`](../reference/开发板芯片数据手册/LCD1602液晶完整中文资料.pdf)，随开发板附赠，涵盖引脚、指令集与时序说明。
- 开发板原理图：[`reference/开发板原理图/STC89C52RC开发板原理图.pdf`](../reference/开发板原理图/STC89C52RC开发板原理图.pdf)。
- 其余依赖安装、常见问题与教程参考见 [`c51_template/README.md`](../c51_template/README.md) 的"安装依赖""常见问题""致谢与资料"各节。
