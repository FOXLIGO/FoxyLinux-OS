# FoxyLinux OS (`FOXLIGO`) — Locked Master Specification
**Target Hardware:** Generic 7-inch Allwinner A33 Tablet (`AL-AX3-751S_V1.5`, `1024x600` landscape, cracked `GSL1680` touch glass)
**Last Updated:** 2026-12-28

> [!IMPORTANT]
> **Safety First:** Current `FOXY OS V16 BEAST` (`boot_custom_v16_beast.fex` & `FOXY-OS-V16-BEAST-FINAL.img`) remains **100% untouched** as a 10-second rollback backup.

---

## 1. Boot, Kernel & Hardware Profile
| Setting | Locked Decision |
| :--- | :--- |
| **OS Name / Brand** | **FoxyLinux OS** (`FOXLIGO`, dark tech aesthetic) |
| **Architecture** | **2–3 sec ultra-fast minimal Linux** (`FoxyKernel 3.4.39` + read-only `initramfs` + tiny persistent config, **zero Android**) |
| **CPU / GPU / RAM** | **`1.3 GHz` CPU** / **Full GPU** / **`456 MHz` RAM** (balanced cool/smooth profile) |
| **Power & Battery Care** | Always-on while USB connected; dim to 20% on battery; **low-heat 24/7 USB-first power/charging** (cool battery preservation) |
| **Thermal Safety** | Auto-dim at **`70°C`**, safe shutdown at **`95°C`** |
| **Backlight Fade** | Smooth fade transitions |
| **Startup Bootlogo** | Minimal glowing **`FOXLIGO` + Fox icon** with `1.5s` pulse glow ring (zero boot nerd logs) |
| **Audio / Sound** | **100% Silent** (zero startup/shutdown/alert sounds) |

## 2. Clock, Date & Time Sync
| Setting | Locked Decision |
| :--- | :--- |
| **Format** | **`24-hour` with seconds** (small cyan seconds) |
| **Placement & Style** | Giant center bold sans clock with subtle cyan glow |
| **Date Format** | **ALL CAPS:** `MONDAY 28 DEC 2026` |
| **Time Sync** | **BOTH:** PC auto-sync over USB every connect + manual set from PC Helper |

## 3. Main Dashboard UI & PC Stats Cards
| Setting | Locked Decision |
| :--- | :--- |
| **Visual Theme** | **OLED Dark + Cyan/Indigo Glow** (4 switchable accent presets: Cyan/Indigo, Emerald, Amber, Mono) |
| **Background** | Built-in dark wallpapers (default Cyan/Indigo glass wave) + **switchable/uploadable via PC Helper** (`45%` dark tint) |
| **Card Style** | **Frosted dark glass + thin border (`16px` rounded)** |
| **Top Status Bar** | Thin minimal bar: `FOXY OS` • `USB LIVE` • `Tablet Battery %` • `Temp` • `PC Uptime` |
| **Metrics Shown** | **CPU %** (+ bar + mini sparkline graph), **RAM %** (`used/total GB`), **GPU (3D) % + Temp**, **ALL drives automatically**, **Live Download/Upload speed**, **PC Uptime**, **Tablet Battery % + charging icon**, **Top CPU app name** |
| **Refresh Rate** | **Fastest possible** (smooth sub-second / ~500ms–1s adaptive) |
| **Burn-in & Warnings** | Subtle pixel shift every 5 min + `>80%` load warning colors (amber/red) |

## 4. Orientation, Brightness & Power Sync
| Setting | Locked Decision |
| :--- | :--- |
| **Orientation** | Standard landscape (`1024x600`), **toggleable 180° from PC Helper** |
| **Day Brightness** | **`70%`** default |
| **Night Mode** | Auto-dim **`11 PM – 7 AM` → `15%`** + **warm eye-care tint** |
| **Physical Buttons** | Power short-press = **Screen ON/OFF** • Volume `+/-` = **Brightness Up/Down** |
| **PC Lock / Sleep Sync** | Dim to minimal black clock |
| **Idle Screensaver** | Floating minimal clock after **10 min PC idle** |
| **USB Offline Screen** | Offline clock + tablet battery (**very low brightness at night** — configurable from PC Helper) |

## 5. All 6 Switchable Modes (via PC Helper)
1. **Default Dashboard:** Live PC Stats + Big Digital Clock + Dark Wallpaper
2. **Mode 1 — Minimal Focus Clock:** Giant clock + date only
3. **Mode 2 — Pro Stats:** Larger CPU / RAM / GPU / Disk / Network graphs
4. **Mode 3 — Now Playing:** PC music title & status
5. **Mode 4 — Tablet Diagnostics:** A33 CPU / RAM / Temp / Battery
6. **Mode 5 — Pomodoro / Countdown Timer**
7. **Mode 6 — Sticky Note / Custom Message from PC**

## 6. Peripherals, Connectivity & Safety
| Setting | Locked Decision |
| :--- | :--- |
| **USB Control** | `adbd` + auto-reconnect when USB cable plugged back in |
| **Touch Driver (`gslX680`)** | **Keep available with live ON/OFF toggle from PC Helper** (OFF by default to prevent cracked-glass ghost touches!) |
| **Wi-Fi / Bluetooth** | Keep Wi-Fi **only if useful**, otherwise disable (BT OFF) |
| **USB OTG Mouse** | **Keep enabled** (handy fallback); disable camera, mic, speaker, accelerometer |
| **Filesystem** | **Read-only `initramfs`** (crash/power-cut proof) + tiny persistent config |

## 7. PC Helper App & GitHub Delivery
- **PC Helper App:** Lightweight **PC GUI + System Tray** (auto-start on Windows boot, auto-reconnect)
  - Controls: Theme/accent presets, wallpaper switch, brightness, day/night/offline rules, 180° flip, mode switcher, Pomodoro, sticky note, **`gslX680` touch ON/OFF toggle**, **live screenshot**, **1-click reboot/shutdown**.
- **GitHub Repo:** Create new public repo **`FOXLIGO/FoxyLinux-OS`** once built & verified.

---

## Build Roadmap
```mermaid
flowchart LR
    A["Phase 1: Core Boot (2-3s Linux + adbd + fb0)"] --> B["Phase 2: C/DRM Framebuffer GUI (Clock + 6 Modes)"]
    B --> C["Phase 3: PC Helper GUI + Tray App (USB Live Stats)"]
    C --> D["Phase 4: Polish, Stress Test & FOXLIGO/FoxyLinux-OS Release"]
```
