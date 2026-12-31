# ch1_led：STC89C52RC 点灯作业工程

本工程基于 `c51_template`，用于完成并记录 2026-12-13 的四道点灯家庭作业。当前 `main.c` 演示作业 4（水流灯），作业 3 的调用以注释形式保留，方便切换。

## 一、硬件前提

D1~D8 分别接在 P2.0~P2.7，LED 采用共阳接法，因此：

- 低电平点亮，高电平熄灭；
- `Dn = 0` 亮，`Dn = 1` 灭；
- `include/homework.h` 中定义 `LIGHT 0`、`DARK 1`。

## 二、家庭作业总览

| 作业 | 函数 | 目标 | 关键点 |
|---|---|---|---|
| 作业 1 | `LightD8(void)` | 点亮一盏灯 D8 | 用 `P2_7` 位寻址，只控制一位 |
| 作业 2 | `LightD1D8Interval(void)` | 交替亮灯 | `P2 = 0xAA`，整体写端口 |
| 作业 3 | `LightFlashAlternately(uint16_t times)` | 两种图案交替闪烁 | `0xAA` / `0x55` 加延时 |
| 作业 4 | `LightWaterfall(uint16_t times)` | D1~D8 流水灯 | `static` 保存状态，单 0 循环左移 |

### 作业 1：点亮一盏灯（D8）

目标是练习位寻址：P2 是 8 位端口，而 `P2_7` 是其中第 7 位，对应 D8。按低电平点亮的前提，要点亮 D8 应输出 `LIGHT`（0）。这里的关键是**只改一位，不影响其他 LED**。

> 注意：`P2` 和 `P2_0` 的地址数值都可能写成 `0xA0`，但前者是字节地址，后者是位地址，不能互换。

### 作业 2：交替亮灯

核心代码：

```c
P2 = 0xAA;
```

`0xAA = 1010 1010`。低电平点亮，所以 P2.0、P2.2、P2.4、P2.6 对应的 D1、D3、D5、D7 亮，其余灭。

这里也说明为什么不能写 `P2_0 = 0xAA;`：`P2_0` 只有 1 位，赋值 `0xAA` 不会写入整个端口，只会按“非零即真”处理并影响 P2.0 一位。

### 作业 3：交替闪烁

函数在不同图案之间切换，并由内部延时模块控制停留时间：

```c
P2 = 0xAA;
delay_ms(times);

P2 = 0x55;
delay_ms(times);
```

`0x55 = 0101 0101`，是 `0xAA` 的反相图案，因此两组灯会轮流亮。

### 作业 4：水流灯

目标状态序列：

```text
0xFE -> 0xFD -> 0xFB -> 0xF7 -> 0xEF -> 0xDF -> 0xBF -> 0x7F -> 0xFE -> ...
```

对应 D1 → D2 → … → D8 → D1 循环。关键实现：

```c
void LightWaterfall(uint16_t times)
{
    static uint8_t s = 0xFF;

    s = (uint8_t)((s << 1) | 1);

    if (s == 0xFF)
    {
        s = 0xFE;
    }

    P2 = s;
    delay_ms(times);
}
```

要点：

- `static uint8_t s` 跨调用保持状态，避免按值参数每次重置；
- `(s << 1) | 1` 保证任意时刻只有一个位为 0，即只亮一盏灯；
- 当 `s == 0xFF` 时重置为 `0xFE`，让 D8 之后回到 D1。

当前 `main.c`：

```c
void main(void)
{
    while (1)
    {
        // 作业3演示
        // LightFlashAlternately(1000);

        // 作业4演示
        LightWaterfall(1000);
    }
}
```

## 三、今日学到的东西

- `uint8_t`、`uint16_t` 等定宽整数类型需要 `<stdint.h>`。
- 要区分端口整体赋值（`P2`）和位赋值（`P2_7`）。
- 低电平点亮的板子，判断位模式必须按“0 亮 1 灭”理解。
- 按值传递的参数无法在函数内部持久化；需要跨调用保存状态时，`static` 是简单有效的办法。
- 作业 4 的状态维护比“记住一个固定值”更重要，要理解状态如何演进和回绕。

## 四、延时模块（内部提供）

`include/delay.h` 和 `src/delay.c` 是工程内部的延时模块，对外提供 `delay_ms()` 和 `delay_us()`，供作业定时使用。它们是阻塞式、近似延时，细节由模块内部封装，这里不展开。作业 3 和作业 4 只需要调用 `delay_ms(times)`。

## 五、目录结构

```text
ch1_led/
├── CMakeLists.txt
├── include/
│   ├── homework.h          # 作业函数声明与 LED 电平宏
│   └── delay.h             # 内部延时接口
├── src/
│   ├── CMakeLists.txt      # 固件目标与 flash 目标
│   ├── main.c              # 演示入口（当前演示作业 4）
│   ├── homework.c          # 作业 1~4 实现
│   └── delay.c             # 内部延时实现
└── build/                  # 构建产物（生成，已忽略）
```

共享工具链与烧录补丁位于仓库根 `tools/`，一键环境配置脚本位于 `scripts/setup.py`。

## 六、构建与烧录

依赖 CMake、SDCC、Python3 + stcgal + pyserial，安装与跨平台说明可参考 `c51_template/README.md`。

在 `ch1_led/` 目录下执行：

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

`make flash` 固定走**手动冷启动**：看到 `Waiting for MCU` 时给板子断电再上电，适用于所有 STC89 板子。本仓库参考板（普中 A2）带一键下载电路，可用 `make flash-auto` 自动断电重启（等同 `python3 scripts/setup.py --flash <工程>`），免去手动操作。串口和设备解释器可用 CMake 变量覆盖：

```bash
cmake -DSTCGAL_PORT=/dev/ttyUSB0 -DSTCGAL_PYTHON=python3 ..
```

## 七、常见问题

| 现象 | 处理 |
|------|------|
| 卡在 `Waiting for MCU` | `make flash` 需在此时给板子断电再上电（冷启动）；参考板可用 `make flash-auto` 自动复位 |
| `No module named stcgal` | 用 `-DSTCGAL_PYTHON=<python>` 指向装有 stcgal 的环境 |
| 串口权限不足 | Linux 执行 `sudo usermod -aG dialout $USER` 后重新登录 |
| 改了工具链不生效 | 删除 `build/` 后重新 `cmake ..` |
