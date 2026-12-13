# ch1_led

基于 **CMake + SDCC** 的 STC89C52RC 点灯工程：上电后 RP9 的第 1 颗 LED（D1，接 P2^0，低电平有效）每 500ms 亮灭交替闪烁。

工程结构参考 [mgoblin/sdcc8051_cmake](https://github.com/mgoblin/sdcc8051_cmake)。在 Ubuntu 上验证，同时支持 macOS 与 Windows。本文所有 `<...>` 为占位符，按你的环境替换。

## 目录结构

```
ch1_led/
├── CMakeLists.txt          # 顶层配置（引入工具链、项目定义）
├── toolchain-SDCC.cmake    # SDCC 交叉编译工具链（自动定位 SDCC）
├── cmake/
│   └── pack_ihx.cmake      # 跨平台 .ihx -> .hex/.bin 转换脚本
├── include/                # 头文件目录（预留）
├── src/
│   ├── CMakeLists.txt      # 固件目标、flash 烧录目标（解释器/串口可配置）
│   └── main.c              # 500ms 闪烁源码
├── tools/
│   └── stcgal_patch.py     # stcgal DTR 时序补丁（随工程自带）
└── build/                  # 构建目录（生成，已 gitignore）
```

## 一、安装依赖

需要三样：**CMake**、**SDCC**（编译器）、**Python3 + stcgal + pyserial**（烧录）。

| 依赖 | Ubuntu / Debian | macOS (Homebrew) | Windows |
|------|----------------|------------------|---------|
| CMake | `sudo apt install cmake` | `brew install cmake` | [官网安装包](https://cmake.org/download/)，勾选加入 PATH |
| SDCC | `sudo apt install sdcc` | `brew install sdcc` | [官网安装包](https://sdcc.sourceforge.net/) 或 `scoop install sdcc`，把 `bin` 加入 PATH |
| Python3 | 系统自带 | `brew install python` | [官网安装包](https://www.python.org/)，勾选加入 PATH |
| 烧录库 | `pip3 install --user stcgal pyserial` | `python3 -m pip install stcgal pyserial` | `pip install stcgal pyserial` |
| 串口权限 | `sudo usermod -aG dialout $USER` 后重新登录 | 无需 | 无需 |

> Ubuntu 23.04+ 若 pip 提示 externally-managed-environment，改用虚拟环境：
> `python3 -m venv ~/.venvs/stcgal && source ~/.venvs/stcgal/bin/activate && pip install stcgal pyserial`
> 然后把该环境的 Python 传给 `STCGAL_PYTHON`（见"自定义配置"）。

**验证安装**：

| 命令 | 作用 | 成功表现 |
|------|------|---------|
| `cmake --version` | 检查 CMake | 输出版本号 |
| `sdcc --version` | 检查编译器 | 输出 SDCC 版本与 mcs51 支持 |
| `python3 -c "import stcgal, serial; print('ok')"` | 检查烧录库（Windows 用 `python`） | 输出 `ok` |

## 二、命令速查表

以下命令均在 `ch1_led/` 目录下执行（构建命令在 `build/` 子目录）。

### 构建与烧录命令

| 功能 | 命令 | 说明 |
|------|------|------|
| 进入构建目录 | `cd ch1_led/build` | 首次需先 `mkdir -p ch1_led/build` |
| 首次/重新配置 | `cmake ..` | 生成构建规则；改了 CMake 配置后需重跑 |
| 自定义配置 | `cmake -DSTCGAL_PYTHON=<python> -DSTCGAL_PORT=<串口> ..` | 覆盖解释器与串口（见下节） |
| 编译固件 | `make` | 生成 `build/src/main.hex`、`main.bin` |
| 一键烧录 | `make flash` | 自动先编译，再经 DTR 补丁调用 stcgal 写入 MCU |
| 只重新烧录 | `make flash` | 源码没改时直接烧录已有固件（依赖目标会检查是否需要重编） |
| 改工具链后重配 | `rm -rf build && mkdir build && cd build && cmake ..` | 工具链文件仅在首次配置时加载 |

### 可配置项（CMake 缓存变量，用 `-D` 覆盖，无需改源码）

| 变量 | 功能 | 默认值 | 覆盖示例 |
|------|------|--------|---------|
| `STCGAL_PYTHON` | 装了 stcgal/pyserial 的 Python 解释器 | 自动探测到的 Python3 | `-DSTCGAL_PYTHON=~/.venvs/stcgal/bin/python` |
| `STCGAL_PORT` | 烧录串口 | `/dev/ttyUSB0` | `-DSTCGAL_PORT=COM3` |
| `SDCC_LOCATION` | SDCC 工具目录（可选，通常自动定位） | 从 PATH 中的 sdcc 推导 | `-DSDCC_LOCATION=/opt/sdcc/bin` |

配置写入 `CMakeCache.txt`，后续免重复指定；换配置时重新带 `-D` 即可。

### 串口变量化（串口可能变化）

串口名因系统与设备而异，**不要改源码**，只用 `STCGAL_PORT` 指定：

| 系统 | 常见串口名 | 查看方法 | 配置示例 |
|------|-----------|---------|---------|
| Linux | `/dev/ttyUSB0`、`/dev/ttyUSB1`、`/dev/ttyACM0` | `ls /dev/ttyUSB* /dev/ttyACM*` | `cmake -DSTCGAL_PORT=/dev/ttyUSB1 ..` |
| macOS | `/dev/cu.usbserial-*`、`/dev/cu.wchusbserial*` | `ls /dev/cu.*` | `cmake -DSTCGAL_PORT=/dev/cu.usbserial-1410 ..` |
| Windows | `COM3`、`COM4` … | 设备管理器 → 端口 (COM 和 LPT) | `cmake -DSTCGAL_PORT=COM3 ..` |

换串口后直接 `make flash` 即使用新端口。

## 三、构建

```bash
cd ch1_led/build
cmake ..
make
```

产物位于 `build/src/`：

| 产物 | 说明 |
|------|------|
| `main.ihx` | SDCC 链接输出 |
| `main.hex` | Intel HEX（烧录用） |
| `main.bin` | 二进制镜像 |

## 四、烧录

```bash
cd ch1_led/build
make flash
```

`flash` 目标先确保固件最新（依赖 `main`），再通过 `tools/stcgal_patch.py` 调用 stcgal，自动完成 **DTR 下降沿**冷启动复位——**无需手动按复位键或拔插 USB**。

成功标志（终端依次出现）：

```
Target model:  Name: STC89C52RC/LE52RC
Writing flash: ...
Disconnected!
```

烧录完成后，D1 每 500ms 亮灭交替。

### 为何自带补丁

裸 stcgal 1.10 的 `Stc89Protocol` 使用 DTR 上升沿，而本板（普中一键下载电路）要求 **DTR 下降沿**，裸烧录会卡在 `Waiting for MCU`。`stcgal_patch.py` 在内存中修正时序与一个 `connect()` 传参 bug，不修改已安装的 stcgal 源码，跨平台一致生效。详见同仓库 `../exs/STC89C52RC点灯与烧录经验总结.md`（若随仓库分发）。

## 五、硬件连接

- LED D1 经 RP9 排阻接 P2^0，共阳接法（阳极经排阻接 VCC、阴极接 P2^0），**低电平点亮**。
- 若实测为高电平点亮，将 `src/main.c` 中 `P2 &= 0xFE` 与 `P2 |= 0x01` 对调后重新构建烧录。

## 六、常见问题

| 现象 | 处理 |
|------|------|
| `No module named stcgal` | `STCGAL_PYTHON` 未指向装了 stcgal 的环境，用 `-D` 指定 |
| 卡在 `Waiting for MCU` | 确认补丁被调用（日志有 `DTR falling edge`）；裸 stcgal 才会卡 |
| `Permission denied`（串口） | Linux 执行 `sudo usermod -aG dialout $USER` 后重新登录 |
| 找不到 sdcc / packihx | 确认 SDCC 已加入 PATH，或用 `-DSDCC_LOCATION=<dir>` 指定 |
| 换串口后烧录失败 | 用 `-DSTCGAL_PORT=...` 重新配置（见"串口变量化"） |
| 改了工具链文件不生效 | 删除 `build/` 重新 `cmake ..` |
