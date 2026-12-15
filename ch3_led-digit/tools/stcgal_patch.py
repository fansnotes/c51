"""stcgal 1.10 DTR 时序补丁包装器（随工程自带，稳定一键烧录）。

问题背景：
  1. stcgal 1.10 的 Stc89Protocol.reset_device() 使用 DTR 上升沿，
     与普中一键下载电路要求的 DTR 下降沿相反 → 裸烧录卡在 Waiting for MCU。
  2. frontend 向 Stc89AProtocol.connect() 多传 resetpin 参数 → 报参数错误。

本脚本在内存中 monkey-patch 这两处，然后调用 stcgal 标准 CLI，不修改已安装源码。
请用一个已安装 stcgal 与 pyserial 的 Python 解释器运行，例如：
  python3 -u tools/stcgal_patch.py -P stc89 -p <串口> -a build/src/main.hex
（串口按系统填写：Linux /dev/ttyUSB0、macOS /dev/cu.usbserial-*、Windows COMx）
"""
import sys
import time

# 直接从运行本脚本的 Python 环境导入（不硬编码 site-packages 路径）
import serial
from stcgal import protocols
import stcgal.frontend as frontend


def _reset_device_dtr_falling(self, resetcmd=False, resetpin=False):
    """DTR 下降沿复位：先拉高保持 0.5s，再拉低，触发 MCU 进入 ISP。"""
    if not resetcmd:
        print("Cycling power (DTR falling edge): ", end="")
        sys.stdout.flush()
        self.ser.setDTR(False)   # pyserial: False = 引脚高电平
        time.sleep(0.5)
        self.ser.setDTR(True)    # True = 引脚低电平 -> 下降沿触发 ISP
        print("done")
    else:
        import os
        print("Cycling power via shell cmd: " + resetcmd)
        os.system(resetcmd)
    print("Waiting for MCU: ", end="")
    sys.stdout.flush()


protocols.Stc89Protocol.reset_device = _reset_device_dtr_falling


def _connect89(self, autoreset=False, resetcmd=False, resetpin=False):
    """修复 connect() 接受 frontend 多传的 resetpin 参数。"""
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
    while not self.status_packet:
        try:
            self.pulse()
            self.status_packet = self.get_status_packet()
            if len(self.status_packet) < 23:
                raise protocols.StcProtocolException("status packet too short")
        except (protocols.StcFramingException, serial.SerialTimeoutException):
            pass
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

sys.argv = ["stcgal"] + sys.argv[1:]
sys.exit(frontend.cli())
