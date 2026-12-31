# ch3_led-digit：STC89C52RC 数码管显示工程

本工程基于 `c51_template` 创建，用于 2026-12-15 的数码管显示任务。当前已完成两项作业：数码管单显示与数码管多显示。代码以当前项目源码为准，文档只说明现有实现，不修改源码。

构建与烧录方式沿用模板：CMake + SDCC 编译，`make flash` 手动冷启动（通用），`make flash-auto` 自动断电重启（仅参考板这类带一键下载电路的板子）。

## 一、硬件前提与端口映射

板上有两组数码管，每组 4 位，共 8 位。数码管位选由 74HC138 译码器控制，段选数据由 P0 口输出。

当前 `include/homework.h` 中的端口定义：

```c
#define DECODER_PIN_A P2_2  // 74HC138译码器A口
#define DECODER_PIN_B P2_3  // 74HC138译码器B口
#define DECODER_PIN_C P2_4  // 74HC138译码器C口
#define DECODER_DATA P0     // 数码管数据(8位)
```

位选规则：

- C 为最高位，A 为最低位；
- `CBA = 000 ~ 111` 用于选择 8 个数码管位；
- 74HC138 的使能已由硬件固定，软件无需额外配置。

段选数据：

```c
static uint8_t digitNumberList[] = {
    0x3F, 0x06, 0x5B, 0x4F,
    0x66, 0x6D, 0x7D, 0x07,
    0x7F, 0x6F, 0x77, 0x7C,
    0x39, 0x5E, 0x79, 0x71
};
```

数组下标对应 `0 ~ F`，所以 `digitNumberList[7] = 0x07` 用于显示数字 `7`。

## 二、作业总览

| 作业 | 函数 | 目标 | 关键点 |
|---|---|---|---|
| 作业 1 | `DigitSingleDisplay(uint8_t location, uint8_t number)` | 在任意位置显示一个数字 | location 转译码输入 + 段码输出 |
| 作业 2 | `DigitMultipleDisplay(uint8_t location, uint8_t number)` | 高频刷新显示多个数字 | 显示后延时并消隐 |

### 作业 1：数码管单显示

当前实现：

```c
void DigitSingleDisplay(uint8_t location, uint8_t number)
{
    location = ((location + 8) - 1) % 8;
    number = number % 16;

    DECODER_PIN_C = (location >> 2) & 0x01;
    DECODER_PIN_B = (location >> 1) & 0x01;
    DECODER_PIN_A = location & 0x01;
    DECODER_DATA = digitNumberList[number];
}
```

要点：

- `location` 按 1~8 使用时，先转换为 0~7 的译码输入；
- `((location + 8) - 1) % 8` 避免 `uint8_t` 直接减 1 产生无符号回绕；
- `number % 16` 保证只访问 `0 ~ F` 的段码；
- C/B/A 分别取 `location` 的 bit2/bit1/bit0；
- P0 输出对应段码。

> 注意：当前源码注释中对 `CBA=000` 对应哪一位数码管存在不同表述。文档不替代码下结论，实际使用时以开发板实测结果为准。

### 作业 2：数码管多显示

当前实现：

```c
void DigitMultipleDisplay(uint8_t location, uint8_t number)
{
    DigitSingleDisplay(location, number);

    // 以下两行代码实现消隐,以稳定显示
    delay_ms(1);
    DECODER_DATA = 0x00;
}
```

要点：

- 先调用 `DigitSingleDisplay()` 完成一次位选和段选；
- `delay_ms(1)` 让当前位稳定显示一小段时间；
- `DECODER_DATA = 0x00` 做消隐，减少动态刷新时的串影；
- 多数字显示时应在主循环中高频反复调用该函数。

## 三、当前演示入口

当前 `src/main.c`：

```c
void main(void)
{
    // 作业1演示
    // DigitSingleDisplay(1,3);
    while (1)
    {
        // 以下代码为作业2演示,显示为 9527
        // DigitMultipleDisplay(1,9);
        // DigitMultipleDisplay(2,5);
        // DigitMultipleDisplay(3,2);
        // DigitMultipleDisplay(4,7);
    }
}
```

说明：

- 当前所有演示调用均以注释形式保留，默认没有启用任何显示；
- 若要演示作业 1，取消 `DigitSingleDisplay(1,3);` 前的注释即可；
- 若要演示作业 2，应在 `while (1)` 中循环调用四个 `DigitMultipleDisplay()`。

## 四、延时模块（内部提供）

`include/delay.h` 和 `src/delay.c` 是工程内部延时模块，对外提供 `delay_ms()` 和 `delay_us()`。数码管多显示通过 `delay_ms(1)` 做短暂显示保持；延时模块内部实现这里不展开。

## 五、目录结构

```text
ch3_led-digit/
├── CMakeLists.txt
├── include/
│   ├── homework.h          # 数码管函数声明与端口宏
│   └── delay.h             # 内部延时接口
├── src/
│   ├── CMakeLists.txt      # 固件目标与 flash 目标
│   ├── main.c              # 演示入口，当前调用均注释
│   ├── homework.c          # 数码管显示实现
│   └── delay.c             # 内部延时实现
└── build/                  # 构建产物（生成，已忽略）
```

共享工具链与烧录补丁位于仓库根 `tools/`，一键环境配置脚本位于 `scripts/setup.py`。

新增源码时：`.c` 放 `src/` 并加入 `src/CMakeLists.txt` 的 `add_executable(main ...)`；`.h` 放 `include/`。

## 六、构建与烧录

依赖 CMake、SDCC、Python3 + stcgal + pyserial；安装说明可参考 `c51_template/README.md`。

在 `ch3_led-digit/` 目录下执行：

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

切换虚拟环境后重新执行 `cmake ..` 即可。虚拟环境可参考 [Python venv 教程（中文）](https://docs.python.org/zh-cn/3.13/tutorial/venv.html)。

`make flash` 固定走**手动冷启动**：看到 `Waiting for MCU` 时给板子断电再上电，适用于所有 STC89 板子。本仓库参考板（普中 A2）带一键下载电路，可用 `make flash-auto` 自动断电重启（等同 `python3 scripts/setup.py --flash <工程>`），免去手动操作。
