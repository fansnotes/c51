# c51 —— STC89C52RC 学习笔记与工程集合

基于普中 A2 开发板（STC89C52RC，11.0592MHz，12T，8KB Flash）的 CMake + SDCC 学习工程。

## 一、支持的系统

| 系统 | 支持状态 | 说明 |
|---|---|---|
| **Debian系** | 支持并实测 | 当前开发环境为 Ubuntu 26.04，`scripts/setup.py` 可一键配置系统依赖与 `.venv` |
| **macOS** | 按设计支持，未实测 | 需 Homebrew 安装 CMake、SDCC，`setup.py` 可自动执行 `brew install` |
| **Windows** | 按设计支持，未实测 | 需手动安装 CMake、SDCC 并加入 PATH；`setup.py` 只打印安装命令，不自动安装 |
| **RedHat系** | **不支持** | Linux 侧仅支持 Debian 系，`scripts/setup.py` 会直接提示不支持 |

## 二、需要配置的环境

| 依赖 | 版本要求 | 作用 | Debian 系环境配置 |
|---|---|---|---|
| CMake | ≥ 3.19 | 构建系统 | `sudo apt install cmake` |
| SDCC | ≥ 4.5.0 | 8051 交叉编译器（需 `--std-c23` 与 `<mcs51/stc89.h>`） | `sudo apt install sdcc`（注意 22.04/24.04 的 apt 版本低于 4.5.0，需自行安装更新版本） |
| Python 3 | 3.8+ | 运行 `scripts/setup.py` 与烧录工具 | 系统自带 |
| stcgal | 1.10（见 `requirements.txt`） | STC ISP 烧录工具 | 由 `setup.py` 安装到 `.venv` |
| pyserial | 3.5（见 `requirements.txt`） | 串口访问 | 由 `setup.py` 安装到 `.venv` |
| 串口权限 | `dialout` 组 | Linux 访问 `/dev/ttyUSB0` | `sudo usermod -aG dialout $USER && newgrp dialout` |

其它平台安装：

- macOS：`brew install cmake sdcc`（Python 3 可用 `brew install python`）
- Windows：从 [CMake 官网](https://cmake.org/download/)、[SDCC 官网](https://sdcc.sourceforge.net/) 安装并将 `bin` 加入 PATH；Python 3 从 [python.org](https://www.python.org/) 安装并勾选加入 PATH

Python 烧录依赖版本集中在根目录 [`requirements.txt`](requirements.txt)，由 `scripts/setup.py` 安装到仓库根 `.venv/`，与系统 Python 隔离。

## 三、一键配置与上手

在仓库根目录执行（Windows 需要确认 python 安装后，系统环境名称是 `python3` 而不是 `python`）：

```bash
python3 scripts/setup.py                   # 检测环境 + 创建 .venv + 安装 requirements.txt
python3 scripts/setup.py --check           # 只检测，不修改任何文件
python3 scripts/setup.py --build ch1_led   # 配置并编译验证工程
python3 scripts/setup.py --flash ch1_led   # 烧录：自动断电重启（参考板普中 A2）
python3 scripts/setup.py --list            # 列出可用工程
```

**配置成功的判定**：以 `ch1_led` 为验证样例，烧录后板子上 D1~D8 单灯流水（D1→D2→…→D8→D1 循环，约 1 秒一步），即说明 CMake + SDCC + stcgal + 串口这条完整链路已打通。选它而不选串口章节，是因为点灯现象肉眼可见，不依赖串口助手与波特率设置。

### 两条烧录路径

STC89 只在**冷启动瞬间**检测 ISP，所以烧录必须让芯片经历一次断电上电。区别只在于这一步由谁完成：

| 路径 | 命令 | 断电上电 | 适用范围 |
|---|---|---|---|
| **子项目 CMake**（通用） | `cd ch1_led/build && make flash` | **手动**：看到 `Waiting for MCU` 时拔插 USB 或按电源开关 | **所有 STC89 板子** |
| **setup.py**（参考板） | `python3 scripts/setup.py --flash ch1_led` | **自动**：板级补丁触发断电重启 | 仅带**一键自动下载电路**的板子，目前仅在普中 A2 实验通过，其他板子可能不支持，更推荐手动启动 |

`setup.py` 加 `--no-patch` 即退回手动冷启动，适用于其它板子。

自动复位之所以只适用于特定板子：它靠 CH340 的 DTR/RTS 驱动 MOS 管给单片机断电上电，**这是板子的硬件特性，不是芯片的通用能力**。依据见 `reference/普中51单片机开发攻略.pdf` §6.1.4：「本电路是我们自主研发的一键自动下载电路，无需冷启动……控制 CH340 芯片的 RTS 和 DTR 脚输出，进而使 MOS 管 Q3 自动断电后上电」。裸 CH340 模块 + 最小系统没有这个电路，自动复位也不生效，只能手动上电。

### 子项目标准流程

切到任意章节目录，无需任何额外开关：

```bash
cd ch1_led
mkdir -p build && cd build
cmake ..
make
make flash          # 手动冷启动：在 Waiting for MCU 提示时给板子断电再上电
```

这条路径**恒为手动冷启动**，即使之前用 `setup.py` 自动烧录过也不受影响——两者是独立目标（`flash` 与 `flash-auto`），不共享配置期开关。参考板若想在此处也自动复位，用 `make flash-auto`。

切换自动复位时序（不同批次普中板 / CH340 驱动可能有差异，**仅影响 `flash-auto`**）：

```bash
cmake -S ch1_led -B ch1_led/build -DSTCGAL_RESET_MODE=dtr-rising
cd ch1_led/build && make flash-auto
```

`STCGAL_RESET_MODE` 可选值：`dtr-falling`（默认）、`dtr-rising`、`rts-falling`、`rts-rising`、`dtr-rts`；也可用 `-DSTCGAL_RESET_CMD='<断电上电命令>'` 交给外部命令处理（两个目标都生效）。两条路径都有握手超时保护，不会无限卡住。细节见 [`c51_template/README.md`](c51_template/README.md)。

## 四、目录结构

```text
c51/
├── README.md              # 本文件：支持系统与环境配置
├── requirements.txt       # stcgal / pyserial 固定版本
├── scripts/
│   └── setup.py           # 一键环境配置与构建/烧录入口
├── tools/                 # 共享基础设施（各章节只引用，不复制）
│   ├── toolchain-SDCC.cmake
│   ├── pack_ihx.cmake
│   ├── StcgalFlash.cmake
│   ├── stcgal_run.py      # 通用烧录包装器：握手超时 + 排错提示（默认）
│   └── stcgal_patch.py    # 板级可选补丁：仅带一键下载电路的板子
├── c51_template/          # 通用工程模板
├── ch1_xxx                # 各章节工程，xxx 为章节名
├── cnblog/                # 「51单片机学习笔记」博客文章
├── reference/             # 开发板原理图与芯片数据手册
└── exs/                   # 经验总结
```

新增章节时从 `c51_template` 复制顶层 `CMakeLists.txt`（改项目名）、`src/` 与 `include/` 即可，工具链与烧录补丁统一由仓库根 `tools/` 提供。详细的模板说明、Python 解释器策略与常见问题见 [`c51_template/README.md`](c51_template/README.md)。
