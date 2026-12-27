# FoxyLinux OS (`FOXLIGO`)

Ultra-lightweight, **zero-Android** custom Linux framebuffer OS (`1024x600`, OLED-dark) for the 7-inch Allwinner A33 tablet (`AL-AX3-751S_V1.5`) — built to turn a tablet with a cracked touchscreen into a sleek, live USB PC desk display.

## Highlights
- **Boot Time:** ~2–3 seconds (read-only `initramfs`, `FoxyKernel 3.4.39`)
- **RAM Usage:** ~67 MB total (**440 MB free** out of 508 MB; `foxy_gui` uses **~8 MB**)
- **Zero-Touch Control:** Root `adbd` over USB + `START_FOXY_HELPER.bat` PC GUI (zero pip installs!)
- **Ghost-Touch Safe:** `gslX680.ko` is OFF by default and toggleable ON/OFF live from the PC Helper
- **6 Switchable Modes:** `Dashboard`, `Focus Clock`, `Pro Stats`, `Tablet Diag`, `Pomodoro`, `Sticky Note`
- **4 Accent Themes:** `Cyan`, `Emerald`, `Amber`, `Mono`
- **Live PC Stats:** 24-hour clock + cyan seconds, ALL-CAPS date, CPU % + sparkline, RAM % (`used/total GB`), GPU 3D %, all drives, PC uptime, tablet battery & SoC temp

## Repository Layout
- `src/foxy_gui.c` — Double-buffered static ARM C `fb0` dashboard (zero tearing)
- `src/foxy_splash.c` — Phase 1 minimal boot splash binary
- `scripts/build_p2_ramdisk.sh` — Builds the Phase 2 `initramfs` (with `/sbin/linker` + BusyBox runtime)
- `pc_helper/foxy_pc_helper.py` — Built-in `tkinter` PC Helper GUI + live USB stats feeder
- `pc_helper/START_FOXY_HELPER.bat` — 1-click Windows launcher
- `docs/SPEC.md` — Locked master design specification

## Quick Start (PC Helper)
1. Flash `foxy_linux_phase2.fex` from Releases to `/dev/block/nandc` (via TWRP).
2. Run `pc_helper/START_FOXY_HELPER.bat` on Windows.
