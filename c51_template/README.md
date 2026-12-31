# c51_template

**STC89C52RC 单片机通用工程模板**：CMake + SDCC 构建，stcgal 烧录（默认手动冷启动，通用；带一键下载电路的板子（目前仅在普中 A2 板子上实验通过，故为了更通用，更推荐使用手动启动，补丁仅作为参考保留）可选开启仓库根 `tools/stcgal_patch.py` 补丁），跨平台（Debian系 / macOS / Windows）。工程从一个最小的 `main.c` 空循环开始，在此之上编写你的应用。新机器上手可直接运行仓库根 `python3 scripts/setup.py` 一键配置环境。

**平台支持说明**：本项目目前仅在 **Ubuntu** 下完成编译与实验验证；macOS 与 Windows 按设计（跨平台工具链与脚本）应当也可使用，但尚未经实测，如遇问题请参考"常见问题"一节或按平台调整配置。Linux 侧仅支持 **Debian系**，RedHat系 等未适配（`scripts/setup.py` 会直接提示不支持）。本文所有 `<...>` 为占位符，按你的环境替换。

## 目录结构

```
c51_template/
├── CMakeLists.txt          # 顶层配置（引入仓库根 ../tools/toolchain-SDCC.cmake）
├── include/                # 头文件目录（放 .h，已加入搜索路径）
├── src/
│   ├── CMakeLists.txt      # 固件目标，并 include(../tools/StcgalFlash.cmake)
│   └── main.c              # 最小空循环入口（含 <mcs51/stc89.h>）
└── build/                  # 构建目录（生成，已 gitignore）
```

共享基础设施集中在仓库根，不再随每个工程复制：

```
tools/
├── toolchain-SDCC.cmake    # SDCC 工具链（含 SDCC >= 4.5.0 检查）
├── pack_ihx.cmake          # .ihx -> .hex/.bin 转换脚本
├── StcgalFlash.cmake       # Python 解释器解析与 flash 烧录目标
├── stcgal_run.py           # 通用烧录包装器：握手超时 + 排错提示（默认）
└── stcgal_patch.py         # 板级可选补丁：仅带一键下载电路的板子（默认关闭）
scripts/
└── setup.py                # 一键环境配置与构建/烧录入口
```

新增源码时：`.c` 放 `src/` 并加入 `src/CMakeLists.txt` 的 `add_executable(main ...)`；`.h` 放 `include/`，直接 `#include "xxx.h"` 即可（搜索路径已配置）。

## 一、安装依赖

需要三样：**CMake**、**SDCC**（编译器，要求 ≥ 4.5.0）、**Python3 + stcgal + pyserial**（烧录）。

**推荐一键配置**（在仓库根目录执行，自动检测环境、创建 `.venv` 并安装 `stcgal`/`pyserial`）：

```bash
python3 scripts/setup.py                        # 检测 + 配置 .venv
python3 scripts/setup.py --check                # 只检测不修改
python3 scripts/setup.py --install-system       # 可选：额外自动安装 cmake/sdcc（需权限）
python3 scripts/setup.py --build ch1_led        # 配置并编译验证工程
python3 scripts/setup.py --flash ch1_led        # 烧录：自动断电重启（参考板普中 A2）
python3 scripts/setup.py --flash ch1_led --no-patch  # 烧录：手动冷启动（通用板子）
python3 scripts/setup.py --list                 # 列出可用工程
```

也可以完全不用脚本，切到子项目里走标准 CMake 流程（**恒为手动冷启动**）：

```bash
cd ch1_led && mkdir -p build && cd build
cmake .. && make && make flash
```

脚本默认只改用户态（创建仓库根 `.venv`、安装 Python 包），系统级依赖（CMake、SDCC、`dialout` 组）只打印安装命令，不会擅自 `sudo`；若需自动安装可显式加 `--install-system`。下方表格用于手动安装或排查。

| 依赖 | Debian系 | macOS (Homebrew) | Windows |
|------|----------------|------------------|---------|
| CMake | `sudo apt install cmake` | `brew install cmake` | [官网安装包](https://cmake.org/download/)，勾选加入 PATH |
| SDCC | `sudo apt install sdcc` | `brew install sdcc` | [官网安装包](https://sdcc.sourceforge.net/) 或 `scoop install sdcc`，把 `bin` 加入 PATH |
| Python3 | 系统自带 | `brew install python` | [官网安装包](https://www.python.org/)，勾选加入 PATH |
| 烧录库 | `pip3 install --user stcgal pyserial` | `python3 -m pip install stcgal pyserial` | `pip install stcgal pyserial` |
| 串口权限 | `sudo usermod -aG dialout $USER` 后重新登录 | 无需 | 无需 |

> Debian系 23.04+ 若 pip 提示 externally-managed-environment，建议改用虚拟环境：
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

仓库根的一键入口（详见"安装依赖"）：

| 功能 | 命令 |
|------|------|
| 配置环境 + 创建 `.venv` | `python3 scripts/setup.py` |
| 仅检测环境 | `python3 scripts/setup.py --check` |
| 编译 / 烧录 | `python3 scripts/setup.py --build c51_template` / `--flash c51_template` |

以下传统 CMake 命令均在 `c51_template/` 目录下执行（构建命令在 `build/` 子目录）。

### 构建与烧录命令

| 功能 | 命令 | 说明 |
|------|------|------|
| 进入构建目录 | `cd c51_template/build` | 首次需先 `mkdir -p c51_template/build` |
| 首次/重新配置 | `cmake ..` | 生成构建规则；改了 CMake 配置、切换虚拟环境或改串口后需重跑 |
| 自定义配置 | `cmake -DSTCGAL_PYTHON_OVERRIDE=<python> -DSTCGAL_PORT=<串口> ..` | 手动覆盖解释器与串口（见下节） |
| 编译固件 | `make` | 生成 `build/src/main.hex`、`main.bin` |
| 烧录（手动冷启动） | `make flash` | 自动先编译，再调用原生 stcgal；需在提示时手动断电上电 |
| 烧录（自动复位） | `make flash-auto` | 板级补丁自动断电重启，仅参考板这类带一键下载电路的板子 |
| 只重新烧录 | `make flash` | 源码没改时直接烧录已有固件（依赖目标会检查是否需要重编） |
| 改工具链后重配 | `rm -rf build && mkdir build && cd build && cmake ..` | 工具链文件仅在首次配置时加载 |

### 可配置项（CMake 缓存变量，用 `-D` 覆盖，无需改源码）

| 变量 | 功能 | 默认值 | 覆盖示例 |
|------|------|--------|---------|
| `STCGAL_PYTHON_OVERRIDE` | 手动指定烧录用 Python，优先级最高 | 空，表示自动解析 | `-DSTCGAL_PYTHON_OVERRIDE=~/.venvs/stcgal/bin/python` |
| `STCGAL_PYTHON` | 自动解析后的最终解释器，写入 `CMakeCache.txt` | 按上面的策略自动选择 | 不建议手动传，使用 `STCGAL_PYTHON_OVERRIDE` |
| `STCGAL_PORT` | 烧录串口 | `/dev/ttyUSB0` | `-DSTCGAL_PORT=COM3` |
| `STCGAL_RESET_MODE` | **仅** `flash-auto` 的复位时序，见"自动复位时序选择" | `dtr-falling` | `-DSTCGAL_RESET_MODE=dtr-rising` |
| `STCGAL_RESET_CMD` | 外部断电上电命令（代替 DTR/RTS，两个目标都生效） | 空 | `-DSTCGAL_RESET_CMD='uhubctl -a 0 -p 1; sleep .3; uhubctl -a 1 -p 1'` |
| `SDCC_LOCATION` | SDCC 工具目录（可选，通常自动定位） | 从 PATH 中的 sdcc 推导 | `-DSDCC_LOCATION=/opt/sdcc/bin` |

最低 SDCC 版本在 `tools/toolchain-SDCC.cmake` 中由 `SDCC_MIN_VERSION`（`4.5.0`）声明，配置阶段强制校验：低于该版本、找不到 sdcc、或版本号无法解析都会直接 `FATAL_ERROR` 并给出安装指引，不会拖到编译期才报难懂的错误。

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

切到子项目后的标准流程，**无需任何额外开关**：

```bash
cd c51_template
mkdir -p build && cd build
cmake ..
make
make flash
```

`make flash` 先确保固件最新（依赖 `main`），再调用原生 stcgal，**固定为手动冷启动**：看到 `Waiting for MCU, please cycle power` 时给开发板断电再上电（拔插 USB 或按电源开关）。这条路径不依赖任何板载特殊电路，适用于所有 STC89 板子。

### 两个烧录目标

行为由**目标名**决定，不受配置期开关影响：

| 目标 | 复位方式 | 适用范围 | 底层脚本 |
|---|---|---|---|
| `make flash` | **手动冷启动**（不带 `-a`） | **所有 STC89 板子**，通用默认 | `tools/stcgal_run.py` |
| `make flash-auto` | 自动断电重启（板级补丁） | 仅带一键自动下载电路的板子，如参考板普中 A2 | `tools/stcgal_patch.py` |

`scripts/setup.py --flash <工程>` 调用的是 `flash-auto`，所以**只有通过 setup.py 烧录时才会自动断电重启**；加 `--no-patch` 则退回 `flash`。

这样设计的原因：复位方式若做成配置期缓存变量（如 `-DSTCGAL_USE_PATCH=ON`），一旦 setup.py 配置过，之后在同一 build 目录里 `make flash` 也会变成自动复位，与「子项目里 `cmake .. && make && make flash` 是通用手动路径」矛盾。用两个独立目标彻底隔离，**即使刚用 setup.py 自动烧录过，同目录的 `make flash` 仍是手动冷启动**。

成功标志（终端依次出现）：

```
Target model:  Name: STC89C52RC/LE52RC
Writing flash: ...
Disconnected!
```

### 两个烧录包装器的分工

仓库根 `tools/` 下有两个脚本，职责严格分开：

| 脚本 | 性质 | 作用 | 适用范围 |
|---|---|---|---|
| `stcgal_run.py` | **通用**，`flash` 使用 | 只给握手加超时与排错提示，**不改复位时序** | 所有板子、所有 STC 协议 |
| `stcgal_patch.py` | **板级**，`flash-auto` 使用 | 改写 DTR/RTS 复位时序，并修 stcgal 1.10 的两处 bug | 仅带一键自动下载电路的板子 |

之所以要通用包装器：stcgal 1.10 的 `pulse()` 默认 `timeout=0` 会无限等待，`connect()` 也没有总时限，板子没上电或串口选错时会一直挂住且无提示。`stcgal_run.py` 补上 60 秒时限（可用环境变量 `STCGAL_HANDSHAKE_TIMEOUT` 调整）并打印排查顺序，不改动任何协议行为。

### 板级补丁为何只适用于特定板子

`stcgal_patch.py` 能免手动冷启动，前提是**板子上存在一键自动下载电路**。依据见仓库内参考文献：

- `reference/普中51单片机开发攻略.pdf` §6.1.4 下载电路：「本电路是我们自主研发的一键自动下载电路，无需冷启动。主要依靠上位机软件控制 CH340 芯片的 RTS 和 DTR 脚输出，进而使 MOS 管 Q3 自动断电后上电，完成冷启动工作。」
- `reference/开发板原理图/STC89C52RC开发板原理图.pdf`：USB 转 TTL 下载模块中，CH340G 的 `DTR#`/`RTS#` 经三极管驱动 Q3 控制单片机电源。

也就是说，「软件触发断电上电」这件事是**这块板子的硬件特性**，不是 STC89 芯片的通用能力。裸 CH340 模块 + 最小系统这类没有电源开关电路的板子，DTR/RTS 根本没接到电源，用 `flash-auto` 也不会生效，必须用 `make flash` 手动上电。

补丁修正的两处 stcgal 1.10 问题：`Stc89Protocol.reset_device()` 用 DTR 上升沿（参考板要求下降沿），以及 frontend 向 `Stc89AProtocol.connect()` 多传 `resetpin` 参数。均在内存中 monkey-patch，不修改已安装的 stcgal 源码。对非 STC89 协议（`-P stc15` 等）脚本会告警提示改用原生 stcgal。

补丁与 `toolchain-SDCC.cmake`、`pack_ihx.cmake`、解释器/flash 逻辑统一放在仓库根 `tools/`，各章节工程只通过相对路径引用，避免每次复制导致版本漂移。

### 自动复位时序选择（仅影响 flash-auto）

`STCGAL_RESET_MODE` **只作用于 `flash-auto`**，`make flash` 恒为手动冷启动、不接受复位模式：

| `STCGAL_RESET_MODE` | 复位时序 | 适用情况 |
|---|---|---|
| `dtr-falling`（默认） | DTR 高 → 低（下降沿） | 参考板普中 A2 实测可用 |
| `dtr-rising` | DTR 低 → 高（上升沿） | 与 stcgal 原生时序一致 |
| `rts-falling` / `rts-rising` | 操作 RTS | 下载电路由 RTS 控制的板子 |
| `dtr-rts` | RTS 断电上电 + DTR 下降沿 | 经典 CH340 一键下载组合时序 |

不同批次板子 / CH340 驱动的极性可能不同，换时序需**重新配置**（配置阶段固化，不能用 `make flash-auto VAR=...` 临时覆盖）：

```bash
# 参考板换极性
cmake -S c51_template -B c51_template/build -DSTCGAL_RESET_MODE=dtr-rising
cd c51_template/build && make flash-auto

# 或用 setup.py
python3 scripts/setup.py --flash c51_template --reset-mode dtr-rising
```

也可以用 `-DSTCGAL_RESET_CMD='<命令>'` 让外部命令完成断电上电（例如通过 `uhubctl` 控制 USB Hub 端口），该命令优先级高于复位模式，两条路径都支持。等待握手超时会打印排错提示并退出，不会无限卡住。

> `make flash` 与 `make flash-auto` 是两个独立目标，行为由目标名决定，不写入任何配置期开关。因此 `scripts/setup.py` 自动烧录过之后，同一 build 目录里的 `make flash` 依然是手动冷启动，无需清缓存或重新配置。`STCGAL_RESET_MODE` 只影响 `flash-auto`。

## 五、头文件与硬件

- 源码用 SDCC 提供的 `<mcs51/stc89.h>`（等效于 Keil 的 `<REGX52.h>`，定义 P0~P3 等寄存器）。
- 板上 LED D1 经 RP9 排阻接 P2^0，共阳接法（低电平点亮）：`P2 &= 0xFE` 亮、`P2 |= 0x01` 灭。具体电路以你的原理图为准。

## 六、常见问题

| 现象 | 处理 |
|------|------|
| `No module named stcgal` | `STCGAL_PYTHON` 未指向装了 stcgal 的环境，用 `-D` 指定 |
| 卡在 `Waiting for MCU` 或握手超时 | `make flash` 是手动冷启动，需在此时给板子断电再上电；确认串口选对且未被占用。参考板可用 `make flash-auto` 自动复位，再依次试 `-DSTCGAL_RESET_MODE=dtr-rising / rts-falling / dtr-rts` |
| `Permission denied`（串口） | Linux 执行 `sudo usermod -aG dialout $USER` 后重新登录 |
| 找不到 sdcc / packihx | 确认 SDCC 已加入 PATH，或用 `-DSDCC_LOCATION=<dir>` 指定 |
| 报 `SDCC >= 4.5.0 required` | 工具链在配置阶段拦下了旧版本。Ubuntu 22.04/24.04 的 apt 版本偏低，装新版后用 `-DSDCC_LOCATION=<新版 bin 目录>` 指定 |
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
