# ch2_control-led：STC89C52RC 按键控制 LED 作业工程

本工程基于 `c51_template` 创建，用于完成 2026-12-14 的四道按键控制 LED 作业。当前代码已包含作业 1~4 的全部实现；`src/main.c` 中四个调用均以注释形式保留，默认没有启用任何演示。需要演示某个作业时，取消对应函数前的注释即可。

构建与烧录方式沿用模板：CMake + SDCC 编译，`make flash` 手动冷启动（通用），`make flash-auto` 自动断电重启（仅参考板这类带一键下载电路的板子）。

## 一、硬件前提与引脚约定

D1~D8 分别接在 P2.0~P2.7，LED 采用共阳接法，因此：

- 低电平点亮，高电平熄灭；
- `LIGHT 0`，`DARK 1`；
- `KEY_1` 接 `P3_1`，`KEY_2` 接 `P3_0`；
- 按键按下为 `KEY_DOWN 0`，松开为 `KEY_UP 1`。

`include/homework.h` 中集中定义了这些宏：

```c
#define KEY_1 P3_1
#define KEY_2 P3_0
#define KEY_DOWN 0
#define KEY_UP 1
#define LEDs P2
#define LED_D1 P2_0
/* ... */
#define LED_D8 P2_7
#define LIGHT 0
#define DARK 1
```

## 二、作业总览

| 作业 | 函数 | 目标 | 关键点 |
|---|---|---|---|
| 作业 1 | `ControlLedD1(void)` | KEY_1 按住时 D1 亮，松开后 D1 灭 | 按键消抖 + 按住期间持续输出 |
| 作业 2 | `ReversalLedD1(void)` | 每按一次 KEY_1，D1 状态翻转 | `sbit` 翻转用 `!`，不要用 `~` |
| 作业 3 | `LedBinary(void)` | 按键次数以二进制形式点亮 LED | `count` 的 bit0 对应 D1，输出 `count ^ 0xFF` |
| 作业 4 | `MoveLed(void)` | KEY_1 / KEY_2 控制灯光循环移动 | `static` 状态 + 8 位循环移位 |

### 作业 1：按住亮，松开灭

`ControlLedD1()` 检测到 KEY_1 按下后先延时消抖，然后在 `while (KEY_1 == KEY_DOWN)` 中保持 `LED_D1 = LIGHT`；松开后再消抖并置为 `DARK`。

```c
if (KEY_1 == KEY_DOWN)
{
    delay_ms(20);
    while (KEY_1 == KEY_DOWN)
    {
        LED_D1 = LIGHT;
    }
    delay_ms(20);
    LED_D1 = DARK;
}
```

### 作业 2：按键翻转 D1

`ReversalLedD1()` 在按键松开后执行翻转：

```c
LED_D1 = !LED_D1;
```

这里必须使用 `!`。`LED_D1` 是 `P2_0`，属于 SDCC 的 `sbit` 位变量；`~LED_D1` 会先发生整数提升，结果非零再赋回位变量时会被归一化为 `1`，因此不能可靠翻转。

### 作业 3：二进制显示

`LedBinary()` 使用一个 `static uint8_t count` 记录按键次数：

```c
static uint8_t count = 0;

LEDs = (uint8_t)(count ^ 0xFF);

if (KEY_1 == KEY_DOWN)
{
    delay_ms(20);
    while (KEY_1 == KEY_DOWN);
    delay_ms(20);
    count++;
    LEDs = (uint8_t)(count ^ 0xFF);
}

count %= 0xFF;
```

- `count` 的 bit0 对应 D1，bit7 对应 D8；
- 板子低电平点亮，所以对 `count` 按 8 位取反后送 `P2`；
- 例如 `count = 1` 时 `LEDs = 0xFE`，D1 亮；
- `count = 3` 时 `LEDs = 0xFC`，D1、D2 亮。

末尾的 `count %= 0xFF` 用于把计数限制在 `0x00 ~ 0xFE`。

### 作业 4：灯光移动

`MoveLed()` 用一个 `static uint8_t state` 保存当前亮灯位置，初值 `0xFE` 表示 D1 亮、其余灭。

```c
static uint8_t state = 0xFE;

LEDs = state;
```

KEY_1 分支执行 8 位循环右移：

```c
state = (uint8_t)(((state >> 1) | (state << 7)) & 0xFF);
```

对应项目注释中的“往左移动”：

```text
D1 -> D8 -> D7 -> ... -> D2 -> D1
```

KEY_2 分支执行 8 位循环左移：

```c
state = (uint8_t)(((state << 1) | (state >> 7)) & 0xFF);
```

对应项目注释中的“往右移动”：

```text
D1 -> D2 -> ... -> D8 -> D1
```

## 三、当前演示入口

当前 `src/main.c` 默认没有启用任何作业：

```c
void main(void)
{
    while (1)
    {
        // 作业1演示
        // ControlLedD1();

        // 作业2演示
        // ReversalLedD1();

        // 作业3演示
        // LedBinary();

        // 作业4演示
        // MoveLed();
    }
}
```

需要演示某个作业时，只取消对应一行注释即可，例如作业 4：

```c
void main(void)
{
    while (1)
    {
        MoveLed();
    }
}
```

## 四、延时模块（内部提供）

`include/delay.h` 和 `src/delay.c` 是工程内部延时模块，对外提供：

```c
void delay_ms(uint16_t ms);
void delay_us(uint16_t us);
```

它们用于按键消抖和作业定时，属于阻塞式近似延时。工程内部已封装，这里不深入实现细节。

## 五、目录结构

```text
ch2_control-led/
├── CMakeLists.txt
├── include/
│   ├── homework.h          # 作业函数声明与硬件宏
│   └── delay.h             # 内部延时接口
├── src/
│   ├── CMakeLists.txt      # 固件目标与 flash 目标
│   ├── main.c              # 演示入口，当前四个作业均注释
│   ├── homework.c          # 作业 1~4 实现
│   └── delay.c             # 内部延时实现
└── build/                  # 构建产物（生成，已忽略）
```

共享工具链与烧录补丁位于仓库根 `tools/`，一键环境配置脚本位于 `scripts/setup.py`。

## 六、构建与烧录

依赖 CMake、SDCC、Python3 + stcgal + pyserial；安装说明可参考 `c51_template/README.md`。

在 `ch2_control-led/` 目录下执行：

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

烧录用 Python 解释器由 CMake 在配置阶段自动解析，优先级为：

1. `STCGAL_PYTHON_OVERRIDE`；
2. 已激活虚拟环境；
3. 项目内 `.venv`；
4. 系统 Python。

需要手动指定时：

```bash
cmake -DSTCGAL_PYTHON_OVERRIDE=<python路径> -DSTCGAL_PORT=<串口> ..
```

如果回退到系统 Python，CMake 仍会完成配置，但会提示建议优先使用虚拟环境。切换虚拟环境后重新执行 `cmake ..` 即可。

`make flash` 固定走**手动冷启动**：看到 `Waiting for MCU` 时给板子断电再上电，适用于所有 STC89 板子。本仓库参考板（普中 A2）带一键下载电路，可用 `make flash-auto` 自动断电重启（等同 `python3 scripts/setup.py --flash <工程>`），免去手动操作。

## 七、常见问题

| 现象 | 处理 |
|------|------|
| 烧录后没有任何演示效果 | 检查 `src/main.c`，当前四个作业调用默认全部注释 |
| 作业 2 无法翻转 LED | 位变量翻转用 `!LED_D1`，不要用 `~LED_D1` |
| `make flash` 报 Python 依赖错误 | 激活虚拟环境后重新 `cmake ..`，或用 `STCGAL_PYTHON_OVERRIDE` 指定解释器 |
| 换串口后烧录失败 | 用 `-DSTCGAL_PORT=<串口>` 重新配置 |
