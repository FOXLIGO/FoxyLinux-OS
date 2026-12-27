#!/usr/bin/env python3
"""FoxyLinux OS PC Feeder: pushes live PC stats to /tmp/foxy_stats.txt over USB ADB."""
import ctypes
import datetime
import os
import shutil
import subprocess
import tempfile
import time

START_TS = time.time()


class MEMORYSTATUSEX(ctypes.Structure):
    _fields_ = [
        ("dwLength", ctypes.c_ulong),
        ("dwMemoryLoad", ctypes.c_ulong),
        ("ullTotalPhys", ctypes.c_ulonglong),
        ("ullAvailPhys", ctypes.c_ulonglong),
        ("ullTotalPageFile", ctypes.c_ulonglong),
        ("ullAvailPageFile", ctypes.c_ulonglong),
        ("ullTotalVirtual", ctypes.c_ulonglong),
        ("ullAvailVirtual", ctypes.c_ulonglong),
        ("sullAvailExtendedVirtual", ctypes.c_ulonglong),
    ]


class FILETIME(ctypes.Structure):
    _fields_ = [("dwLowDateTime", ctypes.c_uint32), ("dwHighDateTime", ctypes.c_uint32)]


def _ft(ft):
    return (ft.dwHighDateTime << 32) | ft.dwLowDateTime


_prev_cpu = None


def get_cpu_pct():
    global _prev_cpu
    idle, kernel, user = FILETIME(), FILETIME(), FILETIME()
    ctypes.windll.kernel32.GetSystemTimes(ctypes.byref(idle), ctypes.byref(kernel), ctypes.byref(user))
    i, k, u = _ft(idle), _ft(kernel), _ft(user)
    if _prev_cpu is None:
        _prev_cpu = (i, k, u)
        return 0
    pi, pk, pu = _prev_cpu
    _prev_cpu = (i, k, u)
    total = (k - pk) + (u - pu)
    if total <= 0:
        return 0
    return int(round(max(0.0, min(100.0, 100.0 * (total - (i - pi)) / total))))


def get_uptime_str():
    ms = ctypes.windll.kernel32.GetTickCount64()
    s = int(ms // 1000)
    h, m = s // 3600, (s % 3600) // 60
    return f"{h}H{m:02d}M"


def get_drives():
    parts = []
    for drv in ("C", "D", "E", "F"):
        root = f"{drv}:\\"
        if os.path.exists(root):
            try:
                u = shutil.disk_usage(root)
                pct = int(round(100.0 * u.used / u.total))
                parts.append(f"{drv}:{pct}%")
            except Exception:
                pass
    return parts


def main():
    tmp_path = os.path.join(tempfile.gettempdir(), "foxy_stats.txt")
    print("FoxyLinux PC Feeder started (Ctrl+C to stop)...", flush=True)
    get_cpu_pct()
    time.sleep(0.3)

    while True:
        try:
            mem = MEMORYSTATUSEX()
            mem.dwLength = ctypes.sizeof(MEMORYSTATUSEX)
            ctypes.windll.kernel32.GlobalMemoryStatusEx(ctypes.byref(mem))
            total_gb = mem.ullTotalPhys / (1024 ** 3)
            used_gb = (mem.ullTotalPhys - mem.ullAvailPhys) / (1024 ** 3)

            c_disk = shutil.disk_usage("C:\\")
            c_pct = int(round(100.0 * c_disk.used / c_disk.total))
            drives = get_drives()
            disk_str = " ".join(drives[:3]) if drives else f"C:{c_pct}%"

            now = datetime.datetime.now()
            content = "\n".join([
                "online=1",
                f"time={now.strftime('%H:%M')}",
                f"sec={now.strftime('%S')}",
                f"date={now.strftime('%A %d %b %Y').upper()}",
                f"uptime={get_uptime_str()}",
                f"cpu={get_cpu_pct()}",
                f"ram={mem.dwMemoryLoad}",
                f"ram_sub={used_gb:.1f}/{total_gb:.1f} GB",
                "gpu=0",
                "gpu_sub=INTEL HD 4600",
                f"dsk={c_pct}",
                f"disk={disk_str}",
                "net=USB LIVE",
                "topapp=WINDOWS",
            ]) + "\n"

            with open(tmp_path, "w", encoding="utf-8", newline="\n") as f:
                f.write(content)

            subprocess.run(
                ["adb", "push", tmp_path, "/tmp/foxy_stats.txt"],
                stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=4,
            )
        except Exception:
            pass
        time.sleep(1.0)


if __name__ == "__main__":
    main()
