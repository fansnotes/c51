# ch6_timer

基于 `c51_template` 创建的 STC89C52RC 定时器与中断工程，用于学习定时器 0 的定时中断，并给出按键控制的流水灯示例。

程序上电后 **D1 亮、其余灭且保持静止**；按下 K1 流水灯向左自动循环，按下 K2 向右循环，按下 K3 停止并保持当前亮灯位置。构建与烧录方式沿用模板，详见 [`c51_template/README.md`](../c51_template/README.md)。

## 一、定时器与中断基础知识

### 1. 为什么需要定时器

前面几章的延时都是 `delay_ms()` 之类的**忙等**：CPU 一直在循环里数 NOP，啥也干不了。定时器是芯片内部独立的计数外设，配置好后自己递增，溢出时通过**中断**主动通知 CPU。CPU 在主循环里该干嘛干嘛，到点才被打断去执行中断服务函数（ISR），这就是"后台定时 + 前台响应"。

本工程的按键消抖仍然会阻塞等待松手，但流水灯节拍由定时器中断维持，所以按住按键消抖时灯不会停。

### 2. 时钟与机器周期

STC89C52RC 使用 11.0592MHz 晶振，经典 12T 内核，一个机器周期等于 12 个时钟周期：

`机器周期 = 12 / 11.0592MHz ≈ 1.085us`

定时器每个机器周期加 1。要定时 50ms，需要的计数次数为：

`50ms / 1.085us ≈ 46080`

### 3. 定时器 0 的工作方式

STC89C52RC 有 T0、T1 两个 16 位定时/计数器。与 T0 相关的主要寄存器：

| 寄存器 | 位 | 作用 |
|--------|----|------|
| `TMOD` | 低 4 位 | T0 模式：`GATE`、`C/T`、`M1M0` |
| `TH0` / `TL0` | — | 16 位计数初值的高 / 低字节 |
| `TCON` | `TR0` | 定时器 0 运行控制位，置 1 启动 |
| `TCON` | `TF0` | 定时器 0 溢出标志，溢出时硬件置 1 |
| `IE` | `ET0` | 定时器 0 中断允许位 |
| `IE` | `EA` | 总中断允许位 |

本工程设置 `TMOD` 低 4 位为 `0x0001`：

- `GATE = 0`：只由 `TR0` 控制，不依赖外部引脚；
- `C/T = 0`：对内部机器周期计数，即**定时**模式（为 1 则是对外部脉冲计数）；
- `M1M0 = 01`：**方式 1，16 位定时**，计数范围 0~65535。

16 位定时器向上计数到 65535 后溢出，置 `TF0 = 1`。要定时 50ms，需预装初值：

`初值 = 65536 - 46080 = 19456 = 0x4C00`

即 `TH0 = 0x4C`、`TL0 = 0x00`。方式 1 **不会自动重装初值**，所以每次进入中断都要重新写这两个寄存器；方式 2（8 位自动重装）才不需要手动重装。

### 4. 中断需要配置什么

中断可以理解为"硬件打断当前流程去处理紧急事件"。从计数溢出到执行 ISR，需要三件事：

1. **允许中断**：`ET0 = 1`（允许 T0 中断）、`EA = 1`（开总中断）；
2. **启动计数器**：`TR0 = 1`；
3. **提供入口**：T0 溢出中断向量号为 `1`，入口地址 `0x000B`（SDCC 中可用 `TF0_VECTOR` 宏），编译器会在该地址放一条跳转指令指向 ISR。

STC89C52RC 常见中断源与向量号：

| 中断源 | 向量号 | 入口地址 |
|--------|--------|----------|
| 外部中断 0（INT0，P3.2） | 0 | 0x0003 |
| 定时器 0 溢出（TF0） | 1 | 0x000B |
| 外部中断 1（INT1，P3.3） | 2 | 0x0013 |
| 定时器 1 溢出（TF1） | 3 | 0x001B |
| 串口（RI/TI） | 4 | 0x0023 |

本工程使用 `K3 = P3.2`，虽然该引脚也是 INT0，但并未使能 `EX0`，因此当作普通 I/O 使用，不与 T0 中断冲突。

### 5. SDCC 4.5 多文件工程的中断向量坑

本工程把 ISR 实现放在 `src/homework.c`，CMake 将 `main.c`、`homework.c`、`delay.c` 分别编译再链接。实测 SDCC 4.5.0 下，如果只在 `homework.c` 里定义 `void Timer0_ISR(void) __interrupt(TF0_VECTOR)`，而包含 `main()` 的 `main.c` 看不到该声明，生成的 `0x000B` 处就**不会**有指向 ISR 的跳转，中断永远不会触发。

解决办法是在 `include/homework.h` 中声明 ISR 原型：

```c
void Timer0_ISR(void) __interrupt(TF0_VECTOR);
```

这样 SDCC 在包含 `main()` 的模块中会生成正确的向量表。构建后可用如下方式核对 `0x000B` 的跳转目标：

```bash
python3 -c "
mem = {}
for line in open('ch6_timer/build/src/main.ihx'):
    if not line.startswith(':'): continue
    b = bytes.fromhex(line[1:].strip())
    if b[3] == 0:
        for i, v in enumerate(b[4:4+b[0]]): mem[(b[1]<<8|b[2])+i] = v
v = [mem[0x000B+i] for i in range(3)]
print('0x000B:', ' '.join(f'{x:02X}' for x in v))
"
```

当前固件输出 `02 00 7E`，即 `LJMP 0x007E`，与 `main.map` 中 `_Timer0_ISR` 的地址一致。

## 二、硬件连接（依据原理图）

依据 [`STC89C52RC开发板原理图.pdf`](../reference/开发板原理图/STC89C52RC开发板原理图.pdf)：

| 外设 | 引脚 | 说明 |
|------|------|------|
| LED D1~D8 | P2.0~P2.7 | 共阳接 VCC，经 471 排阻限流，**低电平点亮** |
| K1 | P3.1 | 流水灯向左（按下为低电平） |
| K2 | P3.0 | 流水灯向右（按下为低电平） |
| K3 | P3.2 | 流水灯停止（按下为低电平） |

`0xFE` 的二进制是 `1111 1110`，对应 P2.0 = 0，即 D1 亮、D2~D8 灭。

## 三、程序结构与实现

### 1. `main.c`

```c
void main(void)
{
    Timer0Init();

    while (1)
    {
        /* 按键只决定方向，流水灯由定时器中断自动推进 */
        KeyScan();
    }
}
```

### 2. `Timer0Init()`：初始化定时器并置初态

```c
TMOD = (uint8_t)((TMOD & 0xF0U) | 0x01U);
TH0 = TIMER0_TH0_INIT;   /* 0x4C */
TL0 = TIMER0_TL0_INIT;   /* 0x00 */
TF0 = 0;
ET0 = 1;
EA = 1;
TR0 = 1;
LEDs = ledPattern;       /* 0xFE，D1 亮 */
```

用 `(TMOD & 0xF0U) | 0x01U` 只修改低 4 位，避免影响 T1 的配置。

### 3. `Timer0_ISR()`：中断里推进流水灯

每次溢出先重装 50ms 初值，再将溢出计数加 1；累计 `TIMER0_OVERFLOWS_PER_STEP = 10` 次（500ms）才移动一位：

```c
TH0 = TIMER0_TH0_INIT;
TL0 = TIMER0_TL0_INIT;

overflowCount++;
if (overflowCount >= TIMER0_OVERFLOWS_PER_STEP)
{
    overflowCount = 0U;
    if (flowDirection == FLOW_LEFT)
    {
        ledPattern = (uint8_t)((ledPattern >> 1) | (ledPattern << 7));
        LEDs = ledPattern;
    }
    else if (flowDirection == FLOW_RIGHT)
    {
        ledPattern = (uint8_t)((ledPattern << 1) | (ledPattern >> 7));
        LEDs = ledPattern;
    }
}
```

方向约定延续 `ch2_control-led` 的 `MoveLed()`（D1 在左、D8 在右）：

- **向左**（K1）：D1 → D8 → D7 → … → D2 → D1，即 `ledPattern` 循环右移：`0xFE → 0x7F → 0xBF → … → 0xFD → 0xFE`；
- **向右**（K2）：D1 → D2 → … → D8 → D1，即 `ledPattern` 循环左移：`0xFE → 0xFD → 0xFB → … → 0x7F → 0xFE`；
- **停止**（K3）：`flowDirection = FLOW_STOP`，不改写 `ledPattern`，保持当前亮灯位置。

`flowDirection` 用 `volatile` 修饰：它在主循环写、在中断里读，避免编译器优化导致中断读到旧值。

### 4. `KeyScan()`：按键消抖与方向切换

对每个按键做"按下延时 20ms 确认 → 等待松手 → 松手延时 20ms"，再修改方向变量。主循环只负责设置方向，灯的移动完全由中断驱动。

## 四、目录结构

```text
ch6_timer/
├── CMakeLists.txt          # 顶层配置（项目名 ch6_timer，引入工具链）
├── toolchain-SDCC.cmake    # SDCC 交叉编译工具链
├── cmake/
│   └── pack_ihx.cmake      # .ihx -> .hex / .bin 转换脚本
├── include/
│   ├── homework.h          # 硬件映射、定时器初值、接口与 ISR 声明
│   └── delay.h             # 延时模块接口
├── src/
│   ├── CMakeLists.txt      # 固件目标、flash 烧录目标
│   ├── homework.c          # 定时器初始化、ISR、按键扫描
│   ├── delay.c             # 延时模块实现
│   └── main.c              # 主循环入口
├── tools/
│   └── stcgal_patch.py     # stcgal DTR 时序补丁
└── build/                  # 构建目录（生成，已 gitignore）
```

新增源码时：`.c` 放 `src/` 并加入 `src/CMakeLists.txt` 的 `add_executable(main ...)`；`.h` 放 `include/`，源码里直接 `#include "xxx.h"` 即可。

## 五、构建与烧录

```bash
# 首次配置（在激活 stcgal 虚拟环境后）
VIRTUAL_ENV=<你的虚拟环境路径> cmake -S ch6_timer -B ch6_timer/build
cmake --build ch6_timer/build

# 烧录（串口默认 /dev/ttyUSB0，可用 -DSTCGAL_PORT=... 覆盖）
cd ch6_timer/build && make flash
```

产物位于 `build/src/`：`main.ihx`、`main.hex`、`main.bin`。

若当前虚拟环境的 Python 缺少 `stcgal`/`pyserial`，可用 `-DSTCGAL_PYTHON_OVERRIDE=<python路径>` 指定一个已安装依赖的解释器，具体见 [`c51_template/README.md`](../c51_template/README.md) 的"Python 解释器与虚拟环境策略"。

## 六、参考资料

- 开发板原理图：[`reference/开发板原理图/STC89C52RC开发板原理图.pdf`](../reference/开发板原理图/STC89C52RC开发板原理图.pdf)。
- 芯片手册：[`reference/开发板芯片数据手册/STC89Cxx中文参考手册.pdf`](../reference/开发板芯片数据手册/STC89Cxx中文参考手册.pdf)，定时器 T0/T1 与中断寄存器说明。
- 依赖安装、常见问题与教程参考见 [`c51_template/README.md`](../c51_template/README.md)。
