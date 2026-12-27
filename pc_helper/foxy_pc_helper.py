#!/usr/bin/env python3
"""FoxyLinux OS — PC Helper GUI + Live USB Stats Feeder (zero pip installs!)."""
import ctypes
import datetime
import os
import shutil
import subprocess
import tempfile
import threading
import time
import tkinter as tk
from tkinter import ttk

ADB_CANDIDATES = [
    r"C:\Users\Admin\Desktop\platform-tools-latest-windows\adb.exe",
    "adb",
]
ADB = next((p for p in ADB_CANDIDATES if p == "adb" or os.path.isfile(p)), "adb")
NO_WIN = 0x08000000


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


class FoxyHelperApp:
    def __init__(self, root):
        self.root = root
        self.root.title("FoxyLinux OS — PC Helper")
        self.root.geometry("460x560")
        self.root.configure(bg="#07090e")
        self.root.resizable(False, False)

        self.mode = tk.IntVar(value=0)
        self.theme = tk.IntVar(value=0)
        self.note_var = tk.StringVar(value="HELLO FOXYLIGO")
        self.status_var = tk.StringVar(value="CONNECTING...")
        self.metrics_var = tk.StringVar(value="CPU 0%  |  RAM 0%  |  GPU 0%")

        self.pomo_sec = 25 * 60
        self.pomo_running = False
        self.gpu_pct = 0
        self.prev_cpu = None
        self.running = True
        self.tmp_stats = os.path.join(tempfile.gettempdir(), "foxy_stats.txt")
        self.tmp_cfg = os.path.join(tempfile.gettempdir(), "foxy_cfg.txt")

        self._build_ui()
        self.push_cfg()

        threading.Thread(target=self._gpu_loop, daemon=True).start()
        threading.Thread(target=self._feed_loop, daemon=True).start()
        self.root.protocol("WM_DELETE_WINDOW", self._on_close)

    def _build_ui(self):
        fg = "#f1f5f9"
        accent = "#38bdf8"
        card = "#101725"

        hdr = tk.Frame(self.root, bg="#07090e")
        hdr.pack(fill="x", padx=18, pady=(14, 6))
        tk.Label(hdr, text="FOXYLINUX OS", font=("Segoe UI", 16, "bold"), fg=accent, bg="#07090e").pack(side="left")
        tk.Label(hdr, textvariable=self.status_var, font=("Segoe UI", 10, "bold"), fg="#34d399", bg="#07090e").pack(side="right")

        tk.Label(self.root, textvariable=self.metrics_var, font=("Segoe UI", 10), fg="#94a3b8", bg="#07090e").pack(pady=(0, 10))

        # Mode selector
        mf = tk.LabelFrame(self.root, text=" DISPLAY MODE ", fg=accent, bg=card, font=("Segoe UI", 9, "bold"), bd=1, relief="groove")
        mf.pack(fill="x", padx=18, pady=6)
        modes = [
            ("Dashboard", 0), ("Focus Clock", 1), ("Pro Stats", 2),
            ("Tablet Diag", 3), ("Pomodoro", 4), ("Sticky Note", 5),
        ]
        for idx, (label, val) in enumerate(modes):
            r, c = divmod(idx, 3)
            b = tk.Radiobutton(
                mf, text=label, variable=self.mode, value=val, command=self.push_cfg,
                bg=card, fg=fg, selectcolor="#1e293b", activebackground=card, activeforeground=accent,
                font=("Segoe UI", 9),
            )
            b.grid(row=r, column=c, sticky="w", padx=10, pady=4)

        # Theme selector
        tf = tk.LabelFrame(self.root, text=" ACCENT THEME ", fg=accent, bg=card, font=("Segoe UI", 9, "bold"), bd=1, relief="groove")
        tf.pack(fill="x", padx=18, pady=6)
        themes = [("Cyan", 0), ("Emerald", 1), ("Amber", 2), ("Mono", 3)]
        for idx, (label, val) in enumerate(themes):
            b = tk.Radiobutton(
                tf, text=label, variable=self.theme, value=val, command=self.push_cfg,
                bg=card, fg=fg, selectcolor="#1e293b", activebackground=card, activeforeground=accent,
                font=("Segoe UI", 9),
            )
            b.grid(row=0, column=idx, sticky="w", padx=12, pady=6)

        # Sticky note
        nf = tk.LabelFrame(self.root, text=" STICKY NOTE (MODE 5) ", fg=accent, bg=card, font=("Segoe UI", 9, "bold"), bd=1, relief="groove")
        nf.pack(fill="x", padx=18, pady=6)
        e = tk.Entry(nf, textvariable=self.note_var, bg="#1e293b", fg=fg, insertbackground=fg, relief="flat", font=("Segoe UI", 10))
        e.pack(side="left", fill="x", expand=True, padx=10, pady=8)
        tk.Button(nf, text="SEND", command=lambda: (self.mode.set(5), self.push_cfg()), bg=accent, fg="#07090e", font=("Segoe UI", 9, "bold"), relief="flat", padx=10).pack(side="right", padx=10, pady=8)

        # Pomodoro
        pf = tk.LabelFrame(self.root, text=" POMODORO TIMER (MODE 4) ", fg=accent, bg=card, font=("Segoe UI", 9, "bold"), bd=1, relief="groove")
        pf.pack(fill="x", padx=18, pady=6)
        tk.Button(pf, text="Start 25m", command=self._pomo_start, bg="#34d399", fg="#07090e", relief="flat", font=("Segoe UI", 9, "bold"), width=10).pack(side="left", padx=10, pady=8)
        tk.Button(pf, text="Pause", command=self._pomo_pause, bg="#fbbf24", fg="#07090e", relief="flat", font=("Segoe UI", 9, "bold"), width=10).pack(side="left", padx=6, pady=8)
        tk.Button(pf, text="Reset", command=self._pomo_reset, bg="#64748b", fg="#ffffff", relief="flat", font=("Segoe UI", 9, "bold"), width=10).pack(side="left", padx=6, pady=8)

        # Touch toggle
        cf = tk.LabelFrame(self.root, text=" TOUCH DRIVER (gslX680) ", fg=accent, bg=card, font=("Segoe UI", 9, "bold"), bd=1, relief="groove")
        cf.pack(fill="x", padx=18, pady=6)
        tk.Button(cf, text="Touch ON", command=self._touch_on, bg="#1e293b", fg=fg, relief="flat", font=("Segoe UI", 9), width=14).pack(side="left", padx=10, pady=8)
        tk.Button(cf, text="Touch OFF (Safe)", command=self._touch_off, bg="#1e293b", fg="#34d399", relief="flat", font=("Segoe UI", 9, "bold"), width=16).pack(side="right", padx=10, pady=8)

        # System buttons
        sf = tk.Frame(self.root, bg="#07090e")
        sf.pack(fill="x", padx=18, pady=(14, 10))
        tk.Button(sf, text="Reboot", command=lambda: self._adb(["reboot"]), bg="#334155", fg=fg, relief="flat", font=("Segoe UI", 9, "bold"), width=12).pack(side="left", padx=4)
        tk.Button(sf, text="TWRP", command=lambda: self._adb(["reboot", "recovery"]), bg="#475569", fg=fg, relief="flat", font=("Segoe UI", 9, "bold"), width=12).pack(side="left", padx=4)
        tk.Button(sf, text="Power Off", command=lambda: self._adb(["shell", "/sbin/busybox", "poweroff", "-f"]), bg="#ef4444", fg="#ffffff", relief="flat", font=("Segoe UI", 9, "bold"), width=12).pack(side="right", padx=4)

    def _adb(self, args):
        try:
            r = subprocess.run([ADB] + args, capture_output=True, text=True, timeout=4, creationflags=NO_WIN)
            return r.returncode == 0
        except Exception:
            return False

    def _touch_on(self):
        threading.Thread(target=lambda: self._adb(["shell", "/sbin/busybox insmod /sw-device.ko; /sbin/busybox insmod /gslX680.ko"]), daemon=True).start()

    def _touch_off(self):
        threading.Thread(target=lambda: self._adb(["shell", "/sbin/busybox rmmod gslX680; /sbin/busybox rmmod sw_device"]), daemon=True).start()

    def _pomo_start(self):
        self.pomo_running = True
        self.mode.set(4)
        self.push_cfg()

    def _pomo_pause(self):
        self.pomo_running = False

    def _pomo_reset(self):
        self.pomo_running = False
        self.pomo_sec = 25 * 60

    def push_cfg(self):
        def _send():
            txt = f"mode={self.mode.get()}\ntheme={self.theme.get()}\nbright=70\n"
            with open(self.tmp_cfg, "w", encoding="utf-8", newline="\n") as f:
                f.write(txt)
            self._adb(["push", self.tmp_cfg, "/tmp/foxy_cfg.txt"])
        threading.Thread(target=_send, daemon=True).start()

    def _get_cpu(self):
        idle, kernel, user = FILETIME(), FILETIME(), FILETIME()
        ctypes.windll.kernel32.GetSystemTimes(ctypes.byref(idle), ctypes.byref(kernel), ctypes.byref(user))
        i, k, u = _ft(idle), _ft(kernel), _ft(user)
        if self.prev_cpu is None:
            self.prev_cpu = (i, k, u)
            return 0
        pi, pk, pu = self.prev_cpu
        self.prev_cpu = (i, k, u)
        total = (k - pk) + (u - pu)
        if total <= 0:
            return 0
        return int(round(max(0.0, min(100.0, 100.0 * (total - (i - pi)) / total))))

    def _gpu_loop(self):
        ps_cmd = (
            "$ErrorActionPreference='SilentlyContinue';"
            "$u=(Get-Counter '\\GPU Engine(*engtype_3D)\\Utilization Percentage').CounterSamples"
            " | Measure-Object -Property CookedValue -Sum | Select-Object -ExpandProperty Sum;"
            "if($u -eq $null){$u=0}; Write-Output ([math]::Round([math]::Min(100,$u),0))"
        )
        while self.running:
            try:
                r = subprocess.run(["powershell", "-NoProfile", "-Command", ps_cmd], capture_output=True, text=True, timeout=6, creationflags=NO_WIN)
                val = (r.stdout or "").strip()
                if val:
                    self.gpu_pct = int(float(val))
            except Exception:
                pass
            time.sleep(2.5)

    def _feed_loop(self):
        self._get_cpu()
        time.sleep(0.3)
        while self.running:
            try:
                if self.pomo_running and self.pomo_sec > 0:
                    self.pomo_sec -= 1

                mem = MEMORYSTATUSEX()
                mem.dwLength = ctypes.sizeof(MEMORYSTATUSEX)
                ctypes.windll.kernel32.GlobalMemoryStatusEx(ctypes.byref(mem))
                total_gb = mem.ullTotalPhys / (1024 ** 3)
                used_gb = (mem.ullTotalPhys - mem.ullAvailPhys) / (1024 ** 3)

                c_disk = shutil.disk_usage("C:\\")
                c_pct = int(round(100.0 * c_disk.used / c_disk.total))
                drives = []
                for drv in ("C", "D", "E", "F"):
                    rt = f"{drv}:\\"
                    if os.path.exists(rt):
                        try:
                            u = shutil.disk_usage(rt)
                            drives.append(f"{drv}:{int(round(100.0*u.used/u.total))}%")
                        except Exception:
                            pass
                disk_str = " ".join(drives[:3]) if drives else f"C:{c_pct}%"

                ms = ctypes.windll.kernel32.GetTickCount64()
                s = int(ms // 1000)
                up = f"{s//3600}H{(s%3600)//60:02d}M"
                cpu = self._get_cpu()
                now = datetime.datetime.now()
                note = self.note_var.get().upper()[:60]

                content = "\n".join([
                    "online=1",
                    f"time={now.strftime('%H:%M')}",
                    f"sec={now.strftime('%S')}",
                    f"date={now.strftime('%A %d %b %Y').upper()}",
                    f"uptime={up}",
                    f"cpu={cpu}",
                    f"ram={mem.dwMemoryLoad}",
                    f"ram_sub={used_gb:.1f}/{total_gb:.1f} GB",
                    f"gpu={self.gpu_pct}",
                    "gpu_sub=INTEL HD 4600",
                    f"dsk={c_pct}",
                    f"disk={disk_str}",
                    "net=USB LIVE",
                    "topapp=WINDOWS",
                    f"pomo={self.pomo_sec}",
                    f"note={note}",
                ]) + "\n"

                with open(self.tmp_stats, "w", encoding="utf-8", newline="\n") as f:
                    f.write(content)

                ok = self._adb(["push", self.tmp_stats, "/tmp/foxy_stats.txt"])
                self.root.after(0, lambda o=ok, c=cpu, rm=mem.dwMemoryLoad, g=self.gpu_pct: (
                    self.status_var.set("USB LIVE" if o else "SEARCHING..."),
                    self.metrics_var.set(f"CPU {c}%  |  RAM {rm}%  |  GPU {g}%"),
                ))
            except Exception:
                pass
            time.sleep(1.0)

    def _on_close(self):
        self.running = False
        self.root.destroy()


if __name__ == "__main__":
    root = tk.Tk()
    FoxyHelperApp(root)
    root.mainloop()
