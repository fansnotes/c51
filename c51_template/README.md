# c51_template

**STC89C52RC 单片机通用工程模板**：CMake + SDCC 构建，stcgal 一键烧录（自带 DTR 时序补丁），跨平台（Ubuntu / macOS / Windows）。工程从一个最小的 `main.c` 空循环开始，在此之上编写你的应用。

**平台支持说明**：本项目目前仅在 **Ubuntu** 下完成编译与实验验证；macOS 与 Windows 按设计（跨平台工具链与脚本）应当也可使用，但尚未经实测，如遇问题请参考"常见问题"一节或按平台调整配置。本文所有 `<...>` 为占位符，按你的环境替换。

## 目录结构

```
c51_template/
├── CMakeLists.txt          # 顶层配置（引入工具链、项目定义）
├── toolchain-SDCC.cmake    # SDCC 交叉编译工具链（自动定位 SDCC）
├── cmake/
│   └── pack_ihx.cmake      # 跨平台 .ihx -> .hex/.bin 转换脚本
├── include/                # 头文件目录（放 .h，已加入搜索路径）
├── src/
│   ├── CMakeLists.txt      # 固件目标、flash 烧录目标（解释器/串口可配置）
│   └── main.c              # 最小空循环入口（含 <mcs51/stc89.h>）
├── tools/
│   └── stcgal_patch.py     # stcgal DTR 时序补丁（随工程自带）
└── build/                  # 构建目录（生成，已 gitignore）
```

新增源码时：`.c` 放 `src/` 并加入 `src/CMakeLists.txt` 的 `add_executable(main ...)`；`.h` 放 `include/`，直接 `#include "xxx.h"` 即可（搜索路径已配置）。

## 一、安装依赖

需要三样：**CMake**、**SDCC**（编译器）、**Python3 + stcgal + pyserial**（烧录）。

| 依赖 | Ubuntu / Debian | macOS (Homebrew) | Windows |
|------|----------------|------------------|---------|
| CMake | `sudo apt install cmake` | `brew install cmake` | [官网安装包](https://cmake.org/download/)，勾选加入 PATH |
| SDCC | `sudo apt install sdcc` | `brew install sdcc` | [官网安装包](https://sdcc.sourceforge.net/) 或 `scoop install sdcc`，把 `bin` 加入 PATH |
| Python3 | 系统自带 | `brew install python` | [官网安装包](https://www.python.org/)，勾选加入 PATH |
| 烧录库 | `pip3 install --user stcgal pyserial` | `python3 -m pip install stcgal pyserial` | `pip install stcgal pyserial` |
| 串口权限 | `sudo usermod -aG dialout $USER` 后重新登录 | 无需 | 无需 |

> Ubuntu / Debian 23.04+ 若 pip 提示 externally-managed-environment，建议改用虚拟环境：
>
> ```bash
> python3 -m venv .venv
> source .venv/bin/activate
> python -m pip install stcgal pyserial
> ```
>
> macOS 建议先用 Homebrew 安装 Python3，再创建项目内虚拟环境：
>
> ```bash
> brew install python        # 若尚未安装 Python3
> python3 -m venv .venv
> source .venv/bin/activate
> python -m pip install stcgal pyserial
> ```
>
> Windows 可创建项目内虚拟环境：
>
> ```powershell
> python -m venv .venv
> .venv\Scripts\activate
> python -m pip install stcgal pyserial
> ```
>
> 也可以创建在固定位置，例如 Linux/macOS 的 `~/.venvs/stcgal`、Windows 的 `%USERPROFILE%\.venvs\stcgal`。只要虚拟环境已经激活，CMake 会自动优先使用它。
>
> Python 官方虚拟环境教程参考：[Python venv 教程（中文）](https://docs.python.org/zh-cn/3.13/tutorial/venv.html)。

**验证安装**：

| 命令 | 作用 | 成功表现 |
|------|------|---------|
| `cmake --version` | 检查 CMake | 输出版本号 |
| `sdcc --version` | 检查编译器 | 输出 SDCC 版本与 mcs51 支持 |
| `python -c "import stcgal, serial; print('ok')"` | 检查当前 Python 是否能用于烧录 | 输出 `ok` |

### Python 解释器与虚拟环境策略（跨平台）

`make flash` 使用的 Python 解释器由 CMake 在**配置阶段**解析并固化到 `STCGAL_PYTHON`。解析优先级如下：

1. `STCGAL_PYTHON_OVERRIDE`：手动指定，优先级最高；
2. 已激活的虚拟环境：`VIRTUAL_ENV` 或 `CONDA_PREFIX`；
3. 项目内 `.venv`：Windows 为 `.venv/Scripts/python.exe`，Ubuntu/Debian 与 macOS 为 `.venv/bin/python`；
4. 系统环境：Windows 查找 `python`，Ubuntu/Debian 与 macOS 查找 `python3` 或 `python`。

每个候选解释器都会被检查是否能同时导入 `stcgal` 和 `serial`，只有真正可用的解释器才会被采用。

macOS 补充说明：Homebrew 安装的 Python3 通常位于 `/opt/homebrew/bin/python3`（Apple Silicon）或 `/usr/local/bin/python3`（Intel）。只要该路径在 `PATH` 中，CMake 就能自动找到；若需要手动指定，可使用 `-DSTCGAL_PYTHON_OVERRIDE=<python路径>`。

行为约定：

- 有可用虚拟环境时，优先使用虚拟环境，配置日志会显示 `Flash Python [virtual environment]`；
- 没有可用虚拟环境但系统 Python 可用时，会使用系统环境，同时输出一条建议：优先使用虚拟环境；
- 虚拟环境存在但缺少依赖时，会先尝试系统环境；
- 如果虚拟环境和系统环境都不可用，CMake 会报错并建议创建/激活虚拟环境并安装 `stcgal pyserial`。

这种方式同时适配 Windows、Ubuntu/Debian 和 macOS，也避免只在终端里激活 venv、但 `make flash` 仍使用旧缓存解释器的问题。

## 二、命令速查表

以下命令均在 `c51_template/` 目录下执行（构建命令在 `build/` 子目录）。

### 构建与烧录命令

| 功能 | 命令 | 说明 |
|------|------|------|
| 进入构建目录 | `cd c51_template/build` | 首次需先 `mkdir -p c51_template/build` |
| 首次/重新配置 | `cmake ..` | 生成构建规则；改了 CMake 配置、切换虚拟环境或改串口后需重跑 |
| 自定义配置 | `cmake -DSTCGAL_PYTHON_OVERRIDE=<python> -DSTCGAL_PORT=<串口> ..` | 手动覆盖解释器与串口（见下节） |
| 编译固件 | `make` | 生成 `build/src/main.hex`、`main.bin` |
| 一键烧录 | `make flash` | 自动先编译，再经 DTR 补丁调用 stcgal 写入 MCU |
| 只重新烧录 | `make flash` | 源码没改时直接烧录已有固件（依赖目标会检查是否需要重编） |
| 改工具链后重配 | `rm -rf build && mkdir build && cd build && cmake ..` | 工具链文件仅在首次配置时加载 |

### 可配置项（CMake 缓存变量，用 `-D` 覆盖，无需改源码）

| 变量 | 功能 | 默认值 | 覆盖示例 |
|------|------|--------|---------|
| `STCGAL_PYTHON_OVERRIDE` | 手动指定烧录用 Python，优先级最高 | 空，表示自动解析 | `-DSTCGAL_PYTHON_OVERRIDE=~/.venvs/stcgal/bin/python` |
| `STCGAL_PYTHON` | 自动解析后的最终解释器，写入 `CMakeCache.txt` | 按上面的策略自动选择 | 不建议手动传，使用 `STCGAL_PYTHON_OVERRIDE` |
| `STCGAL_PORT` | 烧录串口 | `/dev/ttyUSB0` | `-DSTCGAL_PORT=COM3` |
| `SDCC_LOCATION` | SDCC 工具目录（可选，通常自动定位） | 从 PATH 中的 sdcc 推导 | `-DSDCC_LOCATION=/opt/sdcc/bin` |

### CMake 使用注意事项

- **切换虚拟环境后先重新配置**：激活新的 venv 后执行 `cmake ..`，让 CMake 重新解析 `STCGAL_PYTHON`。
- **不要只激活 venv 而不重配**：`make flash` 使用的是 CMakeCache 里的绝对路径，不会因为终端当前 PATH 改变而自动更新。
- **不要直接改 `CMakeCache.txt`**：需要固定解释器时用 `-DSTCGAL_PYTHON_OVERRIDE=<绝对或可用路径>`。
- **取消手动覆盖**：使用 `cmake -U STCGAL_PYTHON_OVERRIDE ..`，之后恢复自动解析。
- **只装了 `py` 启动器的 Windows 环境**：建议创建 `.venv` 并使用其中的 `python.exe`，或通过 `STCGAL_PYTHON_OVERRIDE` 指定一个可导入 `stcgal`、`serial` 的解释器。
- **配置结果可查看**：配置日志会输出 `Flash Python [来源]: 路径`，来源包括 `manual override`、`virtual environment`、`system environment`。

配置写入 `CMakeCache.txt`，后续免重复指定；换配置时重新带 `-D` 或按上面的说明取消覆盖即可。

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
cd c51_template/build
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
cd c51_template/build
make flash
```

`flash` 目标先确保固件最新（依赖 `main`），再通过 `tools/stcgal_patch.py` 调用 stcgal，自动完成 **DTR 下降沿**冷启动复位——**无需手动按复位键或拔插 USB**。

成功标志（终端依次出现）：

```
Target model:  Name: STC89C52RC/LE52RC
Writing flash: ...
Disconnected!
```

### 为何自带补丁

裸 stcgal 1.10 的 `Stc89Protocol` 使用 DTR 上升沿，而本板（普中一键下载电路）要求 **DTR 下降沿**，裸烧录会卡在 `Waiting for MCU`。`stcgal_patch.py` 在内存中修正时序与一个 `connect()` 传参 bug，不修改已安装的 stcgal 源码，跨平台一致生效。

## 五、头文件与硬件

- 源码用 SDCC 提供的 `<mcs51/stc89.h>`（等效于 Keil 的 `<REGX52.h>`，定义 P0~P3 等寄存器）。
- 板上 LED D1 经 RP9 排阻接 P2^0，共阳接法（低电平点亮）：`P2 &= 0xFE` 亮、`P2 |= 0x01` 灭。具体电路以你的原理图为准。

## 六、常见问题

| 现象 | 处理 |
|------|------|
| `No module named stcgal` | `STCGAL_PYTHON` 未指向装了 stcgal 的环境，用 `-D` 指定 |
| 卡在 `Waiting for MCU` | 确认补丁被调用（日志有 `DTR falling edge`）；裸 stcgal 才会卡 |
| `Permission denied`（串口） | Linux 执行 `sudo usermod -aG dialout $USER` 后重新登录 |
| 找不到 sdcc / packihx | 确认 SDCC 已加入 PATH，或用 `-DSDCC_LOCATION=<dir>` 指定 |
| 换串口后烧录失败 | 用 `-DSTCGAL_PORT=...` 重新配置（见"串口变量化"） |
| 改了工具链文件不生效 | 删除 `build/` 重新 `cmake ..` |

## 七、致谢与资料

### 工程结构参考

本工程的 CMake + SDCC 工程结构参考了 [mgoblin/sdcc8051_cmake](https://github.com/mgoblin/sdcc8051_cmake)，在此致谢。

### 开发板资料与社区

- **普中官方论坛**：<https://www.bilibili.com/read/cv23681775/?spm_id_from=333.999.0.0>
  里面有各开发板的配套资料；也可以扫描实验箱盖子内侧的二维码下载对应资料包。
- **普中科技各型号开发板资料链接**：<http://www.prechin.cn/gongsixinwen/208.html>
- 使用上遇到问题时，建议先在论坛里搜索答案——要学会自己找答案；实在找不到的，再到论坛提问。

### 教程参考

1. 江协科技（同样使用普中科技的板子，但基于 Windows + Keil5）：<https://www.bilibili.com/video/BV1Mb411e7re/?spm_id_from=333.337.search-card.all.click>
2. 普中科技官方（上）：<https://www.bilibili.com/video/BV1RB4y1i71i/?spm_id_from=333.337.search-card.all.click>
3. 普中科技官方（下）：<https://www.bilibili.com/video/BV1jt4y1b7io/?spm_id_from=333.788.recommend_more_video.0&trackid=web_related_0.router-related-2589621-48s8n.1797154484372.593>

### 声明

- 作者使用的板子型号：c51 单片机，普中 A2。
- 作者与普中科技没有任何关系。
- `reference/` 中的参考资料均源于购买板子时附赠的资料，如有侵权请联系作者移除。
