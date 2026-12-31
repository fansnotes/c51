#!/usr/bin/env python3
"""c51 工程一键环境配置与构建/烧录入口（仅用 Python 标准库）。

支持平台：Windows、macOS、Ubuntu / Debian（Linux 侧仅支持 Ubuntu / Debian，
RedHat / CentOS / Fedora 等未适配，脚本会直接提示不支持）。


新机器上手（以 ch1_led 点灯工程作为验证样例）：
    python3 scripts/setup.py                        # 检测环境 + 创建 .venv 并安装 stcgal/pyserial
    python3 scripts/setup.py --build ch1_led        # 配置并编译验证工程
    python3 scripts/setup.py --flash ch1_led        # 编译并烧录，看板子流水灯

配置成功的判定：ch1_led 烧录后 D1~D8 依次单灯流水（D1→D2→…→D8→D1 循环），
即说明 CMake + SDCC + stcgal + 串口这条完整链路全部打通。

其它用法：
    python3 scripts/setup.py --check                # 只检测，不修改任何文件
    python3 scripts/setup.py --install-system       # 额外尝试自动安装 cmake/sdcc（需权限）
    python3 scripts/setup.py --list                 # 列出可用工程
    python3 scripts/setup.py --flash ch1_led --port /dev/ttyUSB0

烧录复位方式：
    scripts/setup.py --flash <工程>              自动断电重启（flash-auto 目标），
                                                 仅适用于带一键下载电路的板子，如参考板普中 A2
    scripts/setup.py --flash <工程> --no-patch   手动冷启动（flash 目标），通用
    切到子项目 cmake .. && make && make flash    恒为手动冷启动，不受本脚本影响
    详见 tools/stcgal_patch.py 顶部说明与 reference/普中51单片机开发攻略.pdf §6.1.4。
"""
import argparse
import getpass
import glob
import platform
import re
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
VENV = ROOT / ".venv"
MIN_SDCC = (4, 5, 0)
SYSTEM = platform.system()
# 环境验证样例工程：点灯现象最直观，无需串口助手即可判定链路是否打通
DEMO_CHAPTER = "ch1_led"

OK = "[OK]"
MISS = "[MISSING]"
INFO = "[INFO]"
WARN = "[WARN]"


def run(cmd, capture=False, check=False):
    """执行命令；capture=True 时返回 CompletedProcess，失败返回 None 而不抛出。"""
    if capture:
        try:
            return subprocess.run(cmd, capture_output=True, text=True, check=check)
        except OSError:
            return None
    print("  $ " + " ".join(str(c) for c in cmd), flush=True)
    return subprocess.run(cmd, check=check)


def find_version(text, pattern):
    m = re.search(pattern, text)
    return tuple(int(x) for x in m.groups()) if m else None


def ubuntu_like():
    """判断当前 Linux 是否为 Ubuntu / Debian 系（仅此系支持自动安装）。"""
    p = Path("/etc/os-release")
    if not p.exists():
        return False
    text = p.read_text(encoding="utf-8", errors="replace")
    m_id = re.search(r"^ID=(.+)$", text, re.M)
    m_like = re.search(r"^ID_LIKE=(.+)$", text, re.M)
    ids = set()
    for m in (m_id, m_like):
        if m:
            ids.update(m.group(1).strip().strip('"').split())
    return bool(ids & {"ubuntu", "debian"})


def check_cmake():
    exe = shutil.which("cmake")
    if not exe:
        print(f"{MISS} cmake 未找到")
        return False
    r = run([exe, "--version"], capture=True)
    ver = find_version(r.stdout, r"cmake version (\d+)\.(\d+)(?:\.(\d+))?") if r else None
    if ver is None:
        print(f"{WARN} cmake 存在但无法解析版本：{exe}")
        return True
    ver = (ver[0], ver[1], ver[2] or 0)
    if ver < (3, 19, 0):
        print(f"{MISS} cmake {ver[0]}.{ver[1]}.{ver[2]} 过旧，要求 >= 3.19")
        return False
    print(f"{OK} cmake {ver[0]}.{ver[1]}.{ver[2]}：{exe}")
    return True


def check_sdcc():
    exe = shutil.which("sdcc")
    if not exe:
        print(f"{MISS} sdcc 未找到")
        return False
    r = run([exe, "--version"], capture=True)
    ver = find_version(r.stdout, r"SDCC.*? (\d+)\.(\d+)\.(\d+) #") if r else None
    if ver is None:
        print(f"{WARN} sdcc 存在但无法解析版本：{exe}")
        return False
    if ver < MIN_SDCC:
        print(f"{MISS} sdcc {'.'.join(map(str, ver))} 过旧，要求 >= {'.'.join(map(str, MIN_SDCC))}")
        return False
    print(f"{OK} sdcc {'.'.join(map(str, ver))}：{exe}")
    return True


def venv_python():
    if SYSTEM == "Windows":
        return VENV / "Scripts" / "python.exe"
    return VENV / "bin" / "python"


def check_python_deps(py, label):
    if not Path(py).exists() and not shutil.which(str(py)):
        print(f"{MISS} {label} 不存在：{py}")
        return False
    r = run([str(py), "-c", "import stcgal, serial"], capture=True)
    if r and r.returncode == 0:
        print(f"{OK} {label} 可导入 stcgal / pyserial：{py}")
        return True
    print(f"{MISS} {label} 缺少 stcgal 或 pyserial：{py}")
    return False


def check_serial_ports():
    ports = []
    if SYSTEM == "Linux":
        ports = sorted(glob.glob("/dev/ttyUSB*") + glob.glob("/dev/ttyACM*"))
    elif SYSTEM == "Darwin":
        ports = sorted(glob.glob("/dev/cu.usbserial*") + glob.glob("/dev/cu.wchusbserial*"))
    else:
        try:
            import serial.tools.list_ports
            ports = [p.device for p in serial.tools.list_ports.comports()]
        except ImportError:
            pass
    if ports:
        print(f"{OK} 检测到串口：{', '.join(ports)}")
    else:
        print(f"{INFO} 未检测到 USB 串口（烧录前请插上开发板）")

    if SYSTEM == "Linux":
        user = getpass.getuser()
        r = run(["id", "-nG", user], capture=True)
        groups = r.stdout.split() if r else []
        if "dialout" in groups:
            print(f"{OK} 用户 {user} 已在 dialout 组")
        else:
            print(f"{WARN} 用户 {user} 不在 dialout 组，串口烧录可能 Permission denied")
            print(f"       修复：sudo usermod -aG dialout {user} && newgrp dialout")
    return ports


def system_install_hints():
    print("\n系统依赖安装命令（需管理员权限，本脚本默认不自动执行）：")
    if SYSTEM == "Linux":
        print("  sudo apt-get update && sudo apt-get install -y cmake sdcc")
        print(f"  sudo usermod -aG dialout {getpass.getuser()} && newgrp dialout")
    elif SYSTEM == "Darwin":
        print("  brew install cmake sdcc")
    else:
        print("  winget install Kitware.CMake")
        print("  winget install SDCC.SDCC   # 或 scoop install sdcc")
        print("  并将 sdcc 的 bin 目录加入 PATH")


def install_system_deps():
    print("\n[安装系统依赖]")
    if SYSTEM == "Linux":
        if run(["sudo", "apt-get", "update"], check=False) is None:
            return
        run(["sudo", "apt-get", "install", "-y", "cmake", "sdcc"], check=False)
        run(["sudo", "usermod", "-aG", "dialout", getpass.getuser()], check=False)
        print(f"{WARN} dialout 组变更需重新登录或执行 newgrp dialout 生效")
    elif SYSTEM == "Darwin":
        if shutil.which("brew"):
            run(["brew", "install", "cmake", "sdcc"], check=False)
        else:
            print(f"{MISS} 未找到 brew，请先安装 Homebrew")
    else:
        print(f"{INFO} Windows 下请手动安装 CMake 与 SDCC（见上方命令），避免自动弹 UAC")


def setup_venv():
    py = venv_python()
    if not py.exists():
        print(f"\n[创建虚拟环境] {VENV}")
        r = run([sys.executable, "-m", "venv", str(VENV)], check=False)
        if r is None or r.returncode != 0:
            print(f"{MISS} 创建 venv 失败")
            return False
    else:
        print(f"\n[复用虚拟环境] {VENV}")

    print("[按 requirements.txt 安装/校验烧录依赖]")
    r = run([str(py), "-m", "pip", "install", "-r", str(ROOT / "requirements.txt")],
            check=False)
    if r is None or r.returncode != 0:
        print(f"{MISS} pip 安装失败（检查网络或换源后重试）")
        return False
    return check_python_deps(py, "仓库 .venv")


def list_chapters():
    return sorted(p.name for p in ROOT.iterdir()
                  if p.is_dir() and (p / "CMakeLists.txt").exists()
                  and (p / "src" / "main.c").exists())


def cmake_args(chapter, args):
    py = venv_python()
    cmd = ["cmake", "-S", str(ROOT / chapter), "-B", str(ROOT / chapter / "build")]
    if py.exists() and check_python_deps(py, "仓库 .venv"):
        cmd.append(f"-DSTCGAL_PYTHON_OVERRIDE={py}")
    if args.port:
        cmd.append(f"-DSTCGAL_PORT={args.port}")
    if args.reset_cmd:
        cmd.append(f"-DSTCGAL_RESET_CMD={args.reset_cmd}")
    # STCGAL_RESET_MODE 只影响 flash-auto 目标；make flash 恒为手动冷启动，
    # 不受这里写入的值影响，所以切回子项目用 cmake .. && make flash 仍是通用路径。
    if args.reset_mode:
        cmd.append(f"-DSTCGAL_RESET_MODE={args.reset_mode}")
    return cmd


def flash_target(args):
    """setup.py 烧录默认自动断电重启；--no-patch 时退回手动冷启动。"""
    return "flash" if args.no_patch else "flash-auto"


def firmware_path(chapter):
    return ROOT / chapter / "build" / "src" / "main.hex"


def build_chapter(chapter, args):
    if chapter not in list_chapters():
        raise SystemExit(f"未知工程：{chapter}（可用：{', '.join(list_chapters())}）")
    print(f"\n[配置 {chapter}]")
    if run(cmake_args(chapter, args), check=False).returncode != 0:
        raise SystemExit(f"配置 {chapter} 失败")
    print(f"\n[编译 {chapter}]")
    if run(["cmake", "--build", str(ROOT / chapter / "build")], check=False).returncode != 0:
        raise SystemExit(f"编译 {chapter} 失败")

    hex_file = firmware_path(chapter)
    if hex_file.exists():
        print(f"{OK} 固件已生成：{hex_file.relative_to(ROOT)}")
    else:
        print(f"{WARN} 未找到固件 {hex_file.relative_to(ROOT)}，请检查构建输出")


def demo_state_hint(flashed):
    """打印 ch1_led 的现象判据：出现流水灯即视为整套环境配置成功。"""
    print(f"\n[{DEMO_CHAPTER} 状态判定]")
    print("  预期现象：D1~D8 单灯流水，D1→D2→…→D8→D1 循环（约 1 秒一步）")
    if flashed:
        print(f"{OK} 烧录完成，若板子出现上述流水灯，即视为环境配置成功")
        print("     若灯不亮：确认板子已上电、USB 线为数据线，并核对烧录串口")
    else:
        print(f"{INFO} 仅完成编译，烧录后看到上述流水灯才视为环境配置成功")
        print(f"     python3 scripts/setup.py --flash {DEMO_CHAPTER}")


def main():
    parser = argparse.ArgumentParser(description="c51 工程一键环境配置与构建/烧录")
    parser.add_argument("--check", action="store_true", help="只检测环境与依赖，不修改文件")
    parser.add_argument("--install-system", action="store_true",
                        help="额外尝试自动安装 cmake/sdcc（Linux/macOS，需权限）")
    parser.add_argument("--list", action="store_true", help="列出可用工程")
    parser.add_argument("--build", metavar="CHAPTER", help="配置并编译指定工程")
    parser.add_argument("--flash", metavar="CHAPTER", help="配置、编译并烧录指定工程")
    parser.add_argument("--port", help="烧录串口，如 /dev/ttyUSB0 或 COM3")
    parser.add_argument("--reset-mode",
                        choices=["dtr-falling", "dtr-rising", "rts-falling",
                                 "rts-rising", "dtr-rts"],
                        help="自动断电重启的复位时序（默认 dtr-falling，参考板普中 A2 实测可用）")
    parser.add_argument("--reset-cmd", help="外部断电上电命令（优先级高于 --reset-mode）")
    parser.add_argument("--no-patch", action="store_true",
                        help="烧录改为手动冷启动（等同 make flash），适用于无一键下载电路的板子")
    args = parser.parse_args()

    if args.no_patch and args.reset_mode:
        parser.error("--reset-mode 只作用于自动断电重启，与 --no-patch 冲突；"
                     "手动冷启动请直接去掉 --reset-mode")

    if args.list:
        print("可用工程：")
        for c in list_chapters():
            print("  " + c)
        return 0

    if SYSTEM == "Linux" and not ubuntu_like():
        print(f"{MISS} 当前 Linux 发行版不在支持范围内（脚本仅支持 Ubuntu / Debian）")
        print("       RedHat / CentOS / Fedora 等未适配，请手动安装 cmake、sdcc 与串口权限后，")
        print("       直接使用 cmake/make，或参考 c51_template/README.md 手动配置。")
        return 1

    print(f"=== c51 环境检查（{SYSTEM} / Python {sys.version.split()[0]}）===")
    cmake_ok = check_cmake()
    sdcc_ok = check_sdcc()
    py_ok = check_python_deps(venv_python(), "仓库 .venv")
    check_serial_ports()

    if args.check:
        if not (cmake_ok and sdcc_ok and py_ok):
            system_install_hints()
            print("\n提示：运行 python3 scripts/setup.py 可自动配置仓库 .venv")
            return 1
        return 0

    if args.install_system:
        install_system_deps()
        cmake_ok = check_cmake()
        sdcc_ok = check_sdcc()

    if not py_ok:
        if not setup_venv():
            return 1

    if not (cmake_ok and sdcc_ok):
        system_install_hints()
        print(f"\n{WARN} 用户态环境已就绪，但系统依赖未满足，构建/烧录暂不可用")

    chapter = args.flash or args.build
    if chapter:
        build_chapter(chapter, args)
        if args.flash:
            target = flash_target(args)
            print(f"\n[烧录 {chapter}]")
            if args.no_patch:
                print(f"{INFO} 手动冷启动：看到 Waiting for MCU 后，"
                      "请给开发板断电再上电（拔插 USB 或按电源开关）")
            else:
                print(f"{INFO} 自动断电重启（{target}）：仅适用于带一键下载电路的板子，"
                      "如参考板普中 A2；其它板子请加 --no-patch")
            rc = run(["cmake", "--build", str(ROOT / chapter / "build"),
                      "--target", target], check=False).returncode
            if rc != 0:
                print(f"\n{WARN} 烧录失败：先确认串口选对且未被占用、板子已上电；")
                if args.no_patch:
                    print("     确认已在 Waiting for MCU 后手动断电上电")
                else:
                    print("     换复位时序：--reset-mode dtr-rising / rts-falling / dtr-rts")
                    print("     板子若没有一键下载电路，请用 --no-patch 手动冷启动")
                return rc
        if chapter == DEMO_CHAPTER:
            demo_state_hint(bool(args.flash))

    print("\n下一步：")
    print(f"  python3 scripts/setup.py --build {DEMO_CHAPTER}")
    print(f"  python3 scripts/setup.py --flash {DEMO_CHAPTER}             # 自动断电重启（参考板）")
    print(f"  python3 scripts/setup.py --flash {DEMO_CHAPTER} --no-patch  # 手动冷启动（通用）")
    print(f"  或切到子项目：cd {DEMO_CHAPTER} && mkdir -p build && cd build && cmake .. && make && make flash")
    return 0


if __name__ == "__main__":
    sys.exit(main())
