# ch7_uart

基于 `c51_template` 创建的 STC89C52RC 串口通信工程，用于学习 UART 异步串行通信、波特率发生器与串口中断，并完成两个作业。

配套上位机使用网页版 **波特律动串口助手**：<https://serial.keysking.com/#/>（详见"致谢"一节）。串口参数固定为 **9600bps、8 数据位、无校验、1 停止位（8N1）**，收发均选 **HEX** 模式。

## 一、串口基础知识

### 1. 异步串行通信与帧格式

UART 是异步串行通信：收发双方没有共用时钟线，只靠事先约定好的**波特率**对齐每一位。一帧 8N1 数据的组成：

```text
空闲(高) | 起始位(0) | D0 D1 D2 D3 D4 D5 D6 D7 | 停止位(1) | 空闲(高)
```

低位先发。波特率表示每秒传输的位数，9600bps 下每位的时长约为 `104.2us`，一帧 10 位约 `1.04ms`。

### 2. 硬件连接

依据 [`STC89C52RC开发板原理图.pdf`](../reference/开发板原理图/STC89C52RC开发板原理图.pdf)，板载 CH340G USB 转 TTL 芯片直连 UART0：

| 信号 | 连接 | 说明 |
|---|---|---|
| CH340G `TXD-U` | P3.0 / RxD | 电脑发 -> 单片机收 |
| CH340G `RXD-U` | P3.1 / TxD | 单片机发 -> 电脑收 |

注意收发的交叉关系：一方的 TX 接另一方的 RX。程序烧录与串口通信共用同一条 USB 线，无需额外接线。

LED D1~D8 共阳接 P2.0~P2.7，**低电平点亮**：控制字某位为 `0`，对应 LED 亮。

### 3. 波特率发生器与相关寄存器

用定时器 1 的**方式 2（8 位自动重装）**作波特率发生器，溢出脉冲作为串口移位时钟。11.0592MHz / 12T、`SMOD = 0` 时：

```text
波特率 = (2^SMOD / 32) * (fosc / 12) / (256 - TH1)
       = (1 / 32) * 921600 / (256 - 253) = 9600
```

即 `TH1 = TL1 = 0xFD`。选 11.0592MHz 晶振的原因正是它能整除出常见波特率，误差为 0。

与串口相关的主要寄存器：

| 寄存器 | 相关位 | 作用 |
|---|---|---|
| `SCON` | `SM0`/`SM1` | 工作方式：`01` = 方式 1（8 位异步 UART） |
| `SCON` | `REN` | 允许接收，置 1 才收数据 |
| `SCON` | `RI` / `TI` | 接收完成 / 发送完成标志，需软件清零 |
| `SBUF` | — | 发送与接收共用的数据缓冲寄存器（地址都是 0x99） |
| `PCON` | `SMOD` | 波特率倍速位，置 1 翻倍 |
| `IE` | `ES` / `EA` | 串口中断允许 / 总中断允许 |
| `TMOD` | 高 4 位 | T1 方式 2（0x20） |

`UART_Init()` 的关键配置：

```c
TMOD = 0x21U;              /* T0 方式 1 + T1 方式 2 */
TH1 = TL1 = UART_BAUD_TH1; /* 0xFD -> 9600bps */
PCON &= 0x7FU;             /* SMOD = 0 */
SCON = 0x50U;              /* 方式 1，REN = 1 */
ES = 1;
EA = 1;
TR1 = 1;                   /* 启动波特率发生器 */
```

### 4. 中断与发送/接收

STC89C52RC 的串口中断向量号为 `4`，入口地址 `0x0023`（SDCC 宏 `SI0_VECTOR`）。**RI 和 TI 共用同一个中断入口**，所以进入 `UART_ISR()` 后要分别判断两者。

本工程的做法：

- **发送**：`UART_SendByte()` 采用查询 `TI` 的方式，发送期间短暂关闭 `ES`，避免 TI 中断抢先清标志导致查询死循环；9600bps 下发一字节约 1ms。
- **接收**：`UART_ISR()` 在 `RI == 1` 时读取 `SBUF` 并清零 `RI`，记录本帧字节数。
- **帧判定**：串口是字节流，"一次发送了几个字节"需要约定帧边界。本工程用**超时分帧**：连续 100ms（2 个 50ms 节拍）没有新字节就认为一帧结束。定时器 0 每 50ms 中断一次，同时承担 1 秒节拍和帧超时判定。

SDCC 4.5 多文件工程要在 `include/homework.h` 中声明中断函数原型，才能在包含 `main()` 的编译单元里生成 `0x000B`（T0）和 `0x0023`（UART）的向量跳转。

## 二、作业 1：串口自动发送递增数据（仅发送）

函数：`void UART_SendIncrement(void);`

从 `0x00` 开始，**每秒发送 1 字节十六进制数据**，每次加一：`00 01 02 ... FF`，之后 `uint8_t` 自然回绕到 `00` 继续循环。该作业只发送，不处理接收。

```c
if (g_secondReady)
{
    g_secondReady = 0U;
    UART_SendByte(g_txCounter);
    g_txCounter++;
}
```

## 三、作业 2：串口控制 LED 并回写

函数：`void UART_ControlLed(void);`

电脑发送 **1 字节（8 位）** 控制字，直接写入 P2 控制 D1~D8，并将该字节**原样回写**到串口助手；若一帧多于 1 字节（输入超出 8 位），则**什么也不做**——既不改变 LED，也不回写。

| 发送（HEX） | 二进制 | LED 状态（低电平点亮） | 回写 |
|---|---|---|---|
| `FE` | `1111 1110` | D1 亮，D2~D8 灭 | `FE` |
| `00` | `0000 0000` | D1~D8 全亮 | `00` |
| `FF` | `1111 1111` | D1~D8 全灭 | `FF` |
| `55` | `0101 0101` | D1、D3、D5、D7 亮 | `55` |
| `01 00`（2 字节） | 超出 8 位 | 无变化 | 无 |

一帧恰好 1 字节时才执行：

```c
if ((overflow == 0U) && (count == 1U))
{
    LEDs = cmd;          /* 低电平点亮 */
    UART_SendByte(cmd);   /* 回写刚才收到的指令 */
}
```

`main.c` 同时调用了两个作业；因为共用 TX，串口助手接收区会混合每秒递增的计数与指令回显。若想单独验证某一项，注释掉 `main.c` 中另一个调用即可。

## 四、配套串口助手使用方法

打开 [波特律动串口助手](https://serial.keysking.com/#/)：

1. 点击"选择串口设备"，选择与开发板对应的 USB 串口（例如 `/dev/ttyUSB0` 或 `COM3`）；
2. 设置波特率 `9600`、数据位 `8`、校验位 `None`、停止位 `1`；
3. 接收和发送均勾选 **HEX** 模式；
4. 连接后即可看到每秒递增的 `00 01 02 ...`；在发送框输入 `FE` 并发送，可看到 D1 亮且接收区回显 `FE`。

> 若接收区显示乱码，优先核对 HEX/ASCII 模式与波特率；若发送后无回显，确认程序已烧录且串口未被其他程序占用。

## 五、目录结构

```text
ch7_uart/
├── CMakeLists.txt          # 顶层配置（项目名 ch7_uart，引入工具链）
├── include/
│   └── homework.h          # 串口参数宏、接口与 ISR 声明
├── src/
│   ├── CMakeLists.txt      # 固件目标、flash 烧录目标
│   ├── homework.c          # 串口/T0 中断、发送与两个作业实现
│   └── main.c              # 主循环入口
└── build/                  # 构建目录（生成，已 gitignore）
```

共享工具链与烧录补丁位于仓库根 `tools/`，一键环境配置脚本位于 `scripts/setup.py`。

新增源码时：`.c` 放 `src/` 并加入 `src/CMakeLists.txt` 的 `add_executable(main ...)`；`.h` 放 `include/`，源码里直接 `#include "xxx.h"` 即可。

## 六、构建与烧录

```bash
# 首次配置（在激活 stcgal 虚拟环境后）
VIRTUAL_ENV=<你的虚拟环境路径> cmake -S ch7_uart -B ch7_uart/build
cmake --build ch7_uart/build

# 烧录（串口默认 /dev/ttyUSB0，可用 -DSTCGAL_PORT=... 覆盖）
cd ch7_uart/build && make flash
```

产物位于 `build/src/`：`main.ihx`、`main.hex`、`main.bin`。

`make flash` 固定走**手动冷启动**：看到 `Waiting for MCU` 时给板子断电再上电，适用于所有 STC89 板子。参考板（普中 A2）带一键下载电路，可用 `make flash-auto` 自动断电重启；不同批次板子 / CH340 驱动的复位极性也可能不同，可换时序：

```bash
# 参考板：自动断电重启
cd ch7_uart/build && make flash-auto

# 换极性（仅影响 flash-auto）
cmake -S ch7_uart -B ch7_uart/build -DSTCGAL_RESET_MODE=dtr-rising
cd ch7_uart/build && make flash-auto
```

`STCGAL_RESET_MODE` 支持 `dtr-falling`（默认）、`dtr-rising`、`rts-falling`、`rts-rising`、`dtr-rts`，**仅作用于 `flash-auto`**；也可用 `-DSTCGAL_RESET_CMD='<断电上电命令>'` 交给外部命令处理（两个目标都生效）。详见 [`c51_template/README.md`](../c51_template/README.md) 的"两个烧录目标"。

> 烧录前请**关闭串口助手**，否则端口被占用会导致握手失败。

## 七、致谢与资料

### 串口调试工具

- **波特律动串口助手**（网页版，支持串口参数自动识别与 HEX 收发）：<https://serial.keysking.com/#/>。本工程的串口调试使用该助手，在此致谢。

### 工程与资料

- 工程结构参考了 [mgoblin/sdcc8051_cmake](https://github.com/mgoblin/sdcc8051_cmake)，在此致谢。
- 开发板原理图：[`reference/开发板原理图/STC89C52RC开发板原理图.pdf`](../reference/开发板原理图/STC89C52RC开发板原理图.pdf)。
- 芯片手册：[`reference/开发板芯片数据手册/STC89Cxx中文参考手册.pdf`](../reference/开发板芯片数据手册/STC89Cxx中文参考手册.pdf)，UART 与定时器章节。
- 依赖安装、常见问题与教程参考见 [`c51_template/README.md`](../c51_template/README.md)。
