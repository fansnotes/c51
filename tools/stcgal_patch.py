"""板级可选补丁：为**带一键自动下载电路**的 STC89 开发板修正 stcgal 1.10 复位时序。

适用范围（重要）
----------------
本补丁不是通用工具，默认不启用。它只在开发板具备「一键自动下载电路」时才有意义：
该电路用 CH340 的 DTR/RTS 引脚驱动 MOS 管，给单片机断电再上电，从而把「手动冷启动」
变成软件可触发的动作。本仓库的参考板即属于这一类：

  reference/普中51单片机开发攻略.pdf  §6.1.4 下载电路：
    「本电路是我们自主研发的一键自动下载电路，无需冷启动。主要依靠上位机软件
      控制 CH340 芯片的 RTS 和 DTR 脚输出，进而使 MOS 管 Q3 自动断电后上电，
      完成冷启动工作。」
  reference/开发板原理图/STC89C52RC开发板原理图.pdf
    USB 转 TTL 下载模块：CH340G 的 DTR#/RTS# 经三极管驱动 Q3 控制单片机电源。

**没有这个电路的板子**（例如裸 CH340 模块 + STC89 最小系统，DTR/RTS 未接到电源
开关）打补丁也不会生效，应当使用 stcgal 原生的手动冷启动：不带 -a 运行，看到
`Waiting for MCU, please cycle power` 时自行拔插 USB 或按电源开关。参考板同样支持
这条通用路径，见 CMake 的 -DSTCGAL_RESET_MODE=manual（默认值）。

启用方式
--------
  cmake -S <工程> -B <工程>/build -DSTCGAL_USE_PATCH=ON -DSTCGAL_RESET_MODE=dtr-falling

修正的两处 stcgal 1.10 问题
--------------------------
  1. Stc89Protocol.reset_device() 用 DTR 上升沿，与参考板要求的下降沿相反
     → 裸烧录卡在 Waiting for MCU。
  2. frontend 向 Stc89AProtocol.connect() 多传 resetpin 参数 → 报参数错误。

均在内存中 monkey-patch，不修改已安装的 stcgal 源码。
复位方式由 --reset-mode（或环境变量 STCGAL_RESET_MODE）选择：
  dtr-falling  DTR 高 -> 低（下降沿，参考板普中 A2 实测可用）
  dtr-rising   DTR 低 -> 高（上升沿，stcgal 原生时序）
  rts-falling  RTS 高 -> 低
  rts-rising   RTS 低 -> 高
  dtr-rts      RTS 先拉低断电、再拉高上电，随后 DTR 下降沿复位
  manual       不操作复位引脚，提示用户手动冷启动（等价于原生路径，另加超时保护）
也可通过 -r '<shell 命令>' 用外部命令断电上电，优先级高于 --reset-mode。

用法：
  python3 -u tools/stcgal_patch.py --reset-mode dtr-falling -P stc89 -p <串口> -a build/src/main.hex
  python3 -u tools/stcgal_patch.py --reset-mode manual -P stc89 -p <串口> build/src/main.hex
（串口按系统填写：Linux /dev/ttyUSB0、macOS /dev/cu.usbserial-*、Windows COMx）
"""
import os
import sys
import time

import serial
from stcgal import protocols
import stcgal.frontend as frontend

RESET_MODES = (
    "dtr-falling",
    "dtr-rising",
    "rts-falling",
    "rts-rising",
    "dtr-rts",
    "manual",
    "native",
)
RESET_MODE = os.environ.get("STCGAL_RESET_MODE", "dtr-falling")
RESET_MODE_EXPLICIT = False
HANDSHAKE_TIMEOUT = 30.0


def _extract_reset_mode(argv):
    """在交给 stcgal CLI 前解析并移除本补丁的自定义参数。"""
    global RESET_MODE, RESET_MODE_EXPLICIT
    out = []
    i = 0
    while i < len(argv):
        arg = argv[i]
        if arg == "--reset-mode" and i + 1 < len(argv):
            RESET_MODE = argv[i + 1]
            RESET_MODE_EXPLICIT = True
            i += 2
            continue
        if arg.startswith("--reset-mode="):
            RESET_MODE = arg.split("=", 1)[1]
            RESET_MODE_EXPLICIT = True
            i += 1
            continue
        out.append(arg)
        i += 1
    # native：只保留 bug 修复，复位交回 stcgal 原生实现
    if RESET_MODE == "native":
        RESET_MODE = "dtr-rising"
        RESET_MODE_EXPLICIT = False
    if RESET_MODE not in RESET_MODES:
        raise SystemExit(
            "Unknown --reset-mode '{}'. Choose from: {}".format(
                RESET_MODE, ", ".join(RESET_MODES)
            )
        )
    return out


def _reset_device(self, resetcmd=False, resetpin=False):
    """按所选模式复位；pyserial 中 False = 引脚高电平，True = 引脚低电平。"""
    if resetcmd:
        # 与 stcgal 上游一致：执行用户通过 -r / -DSTCGAL_RESET_CMD 显式提供的电源控制命令
        print("Cycling power via shell cmd: " + resetcmd)
        sys.stdout.flush()
        os.system(resetcmd)
    else:
        mode = RESET_MODE
        # 兼容 stcgal 原生 -A rts（未显式指定 --reset-mode 时）
        if not RESET_MODE_EXPLICIT and resetpin == "rts":
            mode = "rts-falling"

        ser = self.ser
        print("Cycling power (mode={}): ".format(mode), end="")
        sys.stdout.flush()

        # 各模式只操作所需引脚：默认 dtr-falling 与原补丁逐条等效，不额外触碰 RTS
        if mode == "dtr-falling":
            ser.setDTR(False)
            time.sleep(0.5)
            ser.setDTR(True)
        elif mode == "dtr-rising":
            ser.setDTR(True)
            time.sleep(0.25)
            ser.setDTR(False)
        elif mode == "rts-falling":
            ser.setRTS(False)
            time.sleep(0.5)
            ser.setRTS(True)
        elif mode == "rts-rising":
            ser.setRTS(True)
            time.sleep(0.25)
            ser.setRTS(False)
        elif mode == "dtr-rts":
            ser.setRTS(True)    # 拉低：断电 / 进入复位
            time.sleep(0.5)
            ser.setRTS(False)   # 拉高：上电
            time.sleep(0.1)
            ser.setDTR(True)    # DTR 下降沿触发 ISP
        elif mode == "manual":
            # 不发送复位脉冲。这里刻意不触碰 DTR/RTS：部分板子把这两个脚接到
            # 电源开关或复位电路，任何跳变都可能干扰用户正在进行的手动上电。
            pass

        print("done")
        if mode == "manual":
            print("请手动冷启动开发板（拔插 USB 或按电源开关）", flush=True)

    print("Waiting for MCU: ", end="")
    sys.stdout.flush()


protocols.Stc89Protocol.reset_device = _reset_device


def _handshake_timeout():
    print("\nTimed out waiting for MCU.", flush=True)
    print("可尝试：", flush=True)
    print("  1. 手动冷启动开发板（拔插 USB / 按电源开关）；"
          "无一键下载电路的板子只能用这种方式：-DSTCGAL_RESET_MODE=manual", flush=True)
    print("  2. 参考板（普中 A2）换复位极性："
          "-DSTCGAL_USE_PATCH=ON -DSTCGAL_RESET_MODE=dtr-rising / rts-falling / dtr-rts", flush=True)
    print("  3. 用外部命令断电上电：-DSTCGAL_RESET_CMD='<power-cycle-cmd>'", flush=True)
    print("  4. 确认串口选对（CH340 通常是 /dev/ttyUSB0，不是主板原生 /dev/ttyS0），"
          "且没有其它串口助手占用该端口", flush=True)
    raise SystemExit(1)


def _connect89(self, autoreset=False, resetcmd=False, resetpin=False):
    """修复 connect() 接受 frontend 多传的 resetpin 参数，并给握手加超时提示。"""
    self.ser = serial.Serial(port=self.port, parity=self.PARITY)
    self.ser.baudrate = self.baud_handshake
    self.ser.timeout = 0.5
    self.ser.interCharTimeout = 0.5
    self.ser.flushInput()
    if autoreset:
        self.reset_device(resetcmd, resetpin)
    else:
        print("Waiting for MCU, please cycle power: ", end="")
        sys.stdout.flush()
    self.status_packet = None
    deadline = time.time() + HANDSHAKE_TIMEOUT
    while not self.status_packet:
        # 每轮都判超时：串口若持续收到噪声，pulse() 会立刻返回而不抛异常，
        # 只在 except 分支判超时会永远等下去。
        if time.time() > deadline:
            _handshake_timeout()
        try:
            self.pulse(timeout=1.0)   # 有限超时，否则 MCU 无响应时会一直卡在 pulse()
            self.status_packet = self.get_status_packet()
            if len(self.status_packet) < 23:
                raise protocols.StcProtocolException("status packet too short")
        except (protocols.StcFramingException, serial.SerialTimeoutException):
            if time.time() > deadline:
                _handshake_timeout()
    print("done")
    self.ser.timeout = 15.0
    self.ser.interCharTimeout = 1.0
    self.initialize_model()


protocols.Stc89Protocol.connect = _connect89

_orig_connect89a = protocols.Stc89AProtocol.connect
protocols.Stc89AProtocol.connect = (
    lambda self, autoreset=False, resetcmd=False, resetpin=False:
        _orig_connect89a(self, autoreset=autoreset, resetcmd=resetcmd)
)

sys.argv = ["stcgal"] + _extract_reset_mode(sys.argv[1:])

# 本补丁只针对 STC89 系列的复位时序。其它系列（STC12/15/8 等）协议不同，
# 打补丁不会带来收益，反而可能干扰其原生握手，这里给出明确提示。
_protocol = None
for _i, _a in enumerate(sys.argv):
    if _a in ("-P", "--protocol") and _i + 1 < len(sys.argv):
        _protocol = sys.argv[_i + 1]
    elif _a.startswith("--protocol="):
        _protocol = _a.split("=", 1)[1]
if _protocol and _protocol not in ("stc89", "stc89a"):
    print("[WARN] 本补丁仅适用于 STC89 系列（且仅在普中 A2 实验通过）。"
          "当前协议 -P {} 请改用原生 stcgal："
          "python -m stcgal ...（不带 -a 即为手动冷启动）".format(_protocol),
          flush=True)

sys.exit(frontend.cli())
