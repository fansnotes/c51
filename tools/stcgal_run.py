"""通用 stcgal 包装器：给握手加超时与排错提示，**不改变任何复位时序**。

与 stcgal_patch.py 的区别
------------------------
  stcgal_run.py    通用。适用于所有板子、所有 STC 协议。只做两件事：
                   给握手加超时、握手失败时给出排错提示。复位方式完全交给
                   stcgal 原生 CLI（不带 -a 即为手动冷启动）。
  stcgal_patch.py  板级可选。仅适用于带一键自动下载电路的板子（参考板普中 A2），
                   会改写 DTR/RTS 复位时序。默认不启用。

为什么需要超时
--------------
stcgal 1.10 的 StcBaseProtocol.pulse() 默认 timeout=0，即无限循环等待 MCU 应答；
connect() 的 while 循环也没有总时限。板子没上电、串口选错或被占用时，烧录会一直
挂住且没有任何提示。这里在不改动协议行为的前提下补上时限。

实现要点：原生 connect() 内部自带 while 循环并吞掉握手异常，包装 connect 外层
拿不到控制权，因此把总时限判断放进 pulse()——它是每轮握手都会调用的唯一入口。
时限只在 connect() 期间生效，握手完成后的数据传输不受影响。

用法（参数与 stcgal 原生 CLI 完全一致）：
  python3 -u tools/stcgal_run.py -P stc89 -p /dev/ttyUSB0 build/src/main.hex
  python3 -u tools/stcgal_run.py -P stc89 -p /dev/ttyUSB0 -a build/src/main.hex

环境变量 STCGAL_HANDSHAKE_TIMEOUT 可调整握手时限（秒，默认 60）。手动冷启动需要
留给人操作的时间，所以默认值比板级补丁的 30 秒更宽松。
"""
import os
import sys
import time

import serial
from stcgal import protocols
import stcgal.frontend as frontend

HANDSHAKE_TIMEOUT = float(os.environ.get("STCGAL_HANDSHAKE_TIMEOUT", "60"))

_orig_connect = protocols.StcBaseProtocol.connect
_orig_pulse = protocols.StcBaseProtocol.pulse

# 仅在握手阶段生效的截止时刻；None 表示当前不在握手阶段
_deadline = None


def _handshake_timeout():
    print("\nTimed out waiting for MCU.", flush=True)
    print("排查顺序：", flush=True)
    print("  1. 给开发板断电再上电（拔插 USB 或按电源开关）——STC89 只在冷启动瞬间检测 ISP", flush=True)
    print("  2. 确认串口选对：CH340 通常是 /dev/ttyUSB0，不是主板原生 /dev/ttyS0", flush=True)
    print("  3. 关闭占用该串口的串口助手 / 其它烧录程序", flush=True)
    print("  4. 确认 P5 跳线帽已短接（CH340 的 TXD/RXD 需接到单片机 P3.0/P3.1）", flush=True)
    print("  5. 板子若带一键自动下载电路（如普中 A2），可改用板级补丁免手动冷启动：", flush=True)
    print("     -DSTCGAL_USE_PATCH=ON -DSTCGAL_RESET_MODE=dtr-falling", flush=True)
    print("  6. 需要更长的操作时间：STCGAL_HANDSHAKE_TIMEOUT=120", flush=True)
    raise SystemExit(1)


def _pulse(self, character=b"\x7f", timeout=0):
    """握手期间强制有限等待并检查总时限；其余阶段保持原生行为。"""
    if _deadline is not None:
        if time.time() > _deadline:
            _handshake_timeout()
        # 原生 timeout=0 会无限等待；改为有限值让上层循环有机会重试
        timeout = timeout if timeout > 0 else 1.0
    return _orig_pulse(self, character, timeout)


def _connect(self, autoreset=False, resetcmd=False, resetpin=False):
    """复用原生 connect，仅在握手期间启用总时限。"""
    global _deadline
    _deadline = time.time() + HANDSHAKE_TIMEOUT
    try:
        return _orig_connect(self, autoreset=autoreset,
                             resetcmd=resetcmd, resetpin=resetpin)
    finally:
        _deadline = None


protocols.StcBaseProtocol.pulse = _pulse
protocols.StcBaseProtocol.connect = _connect

sys.argv = ["stcgal"] + sys.argv[1:]
sys.exit(frontend.cli())