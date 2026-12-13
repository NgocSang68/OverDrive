# OverDrive Hardware Lab Probes & ROM Reverse-Engineering Scripts

This directory contains the complete standalone diagnostic apps and ROM analysis scripts used to reverse-engineer and benchmark **OverDrive v69 (`998.4 MHz` CPU + `415 MHz` LPDDR1 RAM)** on real Nokia E72 hardware — included so developers can verify every hardware claim or port OverDrive to other Nokia RapuYama devices (e.g. **E5-00, E52, C5-00, 6700c**).

## Contents

| Folder | Purpose | Safety |
|---|---|---|
| [`E72_DeepHwProbe/`](E72_DeepHwProbe/) | Standalone Symbian S60v3 hardware dumper (`E72DeepHwProbe.cpp`, `build_deep_probe.py`, `package_sis.py`). Reads live `PLL0/1/2/3`, `PRCM 0xC60330xx`, `SDRC 0xC60100xx`, `DISPC`, CP15 cache/SCTLR/ACTLR, and Gazoo CBUS registers (`VCore` DAC) without modifying anything. | **Read-only** — safe first step on any new device/firmware. |
| [`E72_OcLab/`](E72_OcLab/) | Interactive kernel overclocking laboratory (`E72OcLab.cpp`, `build_oclab.py`, `gen_lab_helpers_v19/20/21.py`, `package_sis.py`). Tests `PLL0 2x` scaling, CBUS `VCore` stepping, `PLL3` LPDDR1 frequency sweeps, `SDRC 9C/A0/A4/70` (`J9C1`/`J9C2`/`A0Fix`/`NoPwd`/`RFR`), `DISPC /3`, OS-Idle `2x` survival (`RET=1`), and measures real `READ/WRITE MiB/s` + random latency (`ns`) into `C:\data\lab_log.txt`. | **Experimental lab tool** — tests boundaries and may trigger reboots when probing silicon ceilings. |
| [`re_scripts/`](re_scripts/) | Python/Capstone ROM disassembly scripts (`re_hw_final.py`, `re_cbus_check.py`, `check_vcore_writers.py`, `check_2x_idle2.py`, `check_all_prcm.py`, `analyze_rfbi.py`) used on unpacked `RM-530 v091.004` ROM binaries to locate `CBUS`, `2x` wake/sleep flags, `PRCM`, `SDRC`, and `DISPC/RFBI` paths. | **Offline PC scripts** (requires Python 3 + `capstone` and extracted Symbian ROM binaries). |

## Quick Porting Workflow (New RapuYama Device)
1. Point `re_scripts/` at your device's extracted ROM (`power_resources.dll`, `karap.dll`, `dvfs_hal.dll`, `dvfs_interface.ldd`, `d_display.ldd`) to resolve XIP addresses.
2. Update addresses in `E72_DeepHwProbe`, build via `python build_deep_probe.py`, and dump live stock clocks, `VCore` DAC, and `SDRC` timings on your device.
3. Validate `2x` CPU + `VCore` + `DomB /12` and independent `PLL3` RAM limits via `E72_OcLab` before integrating into `src/E72OcEngine.cpp`.
