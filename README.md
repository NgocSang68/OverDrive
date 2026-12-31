# OverDrive — Runtime 998.4 MHz CPU & 415 MHz LPDDR1 Overclock for Nokia E72 (Symbian S60v3 FP2)

> **OverDrive v70 — EXPERIMENTAL**
>
> - **What it does:** Overclocks CPU (`597 → 998 MHz`) and RAM at runtime, and raises CPU core voltage (`1187.5 → 1350 mV`). No flashing.
> - **Supported:** Nokia E72 `RM-530`, firmware `091.004` only. Needs RomPatcher+. Tested on two E72 units.
> - **Risks:** Freezes, reboots, extra heat, shorter hardware life. Temperature and long-term stability have not been properly measured. Avoid the red levels (`K=63–65`).
> - **Restore:** Tap **"Reset to stock"**, or reboot the phone.
> - **Disclaimer:** Written with AI; idea and device testing by Ngoc Sang. Use at your own risk. No warranty.

**OverDrive `v69` (Universal 2-Phase)** pushes the **Nokia E72** (`RM-530`, firmware `091.004`) from factory **`597 MHz` CPU / `300 MHz` RAM** up to **`998.4 MHz` CPU (`+67.1%`)** and **`415 MHz` LPDDR1 RAM (`+38.5%`, `222 MiB/s` READ, `+60%`)** at runtime — with **zero ROM flashing**, **0% screen flicker**, and **100% clean in-app Reset to stock**.

> Tiếng Việt: xem [README.vi.md](README.vi.md) · Deep technical post-mortem & porting guide: [docs/V69_BREAKTHROUGH_AND_V68_POSTMORTEM.md](docs/V69_BREAKTHROUGH_AND_V68_POSTMORTEM.md) · Prebuilt packages: [`sis/OverDrive.sisx`](sis/OverDrive.sisx) / [`sis/OverDrive.sis`](sis/OverDrive.sis)

Author: **Ngọc Sang** (Việt Nam). The original DVFS-patching concept came from [1234bpv/SymbianOverclock](https://github.com/1234bpv/SymbianOverclock) (MIT, OMAP2420). Because Nokia E72 runs on the completely different **Nokia RapuYama / Rapido (`ARM1176JZF-S r0p4`, 65nm)** platform, every MMIO register (`PLL0 2x`, `PLL3`, `PRCM`, `SDRC`, `Gazoo CBUS VCore`, `DISPC`), ROM signature, kernel helper, and benchmark in this repository was reverse-engineered and verified on **multiple physical Nokia E72-1 units**.

---

## New in v70: 60 Hz Screen Fix

Games that were stuck at ~30 FPS at 998 MHz can now go above it: 32-bit frames went from `32.92 ms` to `16.54 ms`, and Bruce Lee at low detail from ~30 to 37-49 FPS (real E72, `K=62`). Scenes already below 30 FPS do not change, because CPU and RAM limit them. On by default; turn it off in Display & Language, item 6/6. Details and what is still untested: [docs/V70_60HZ_SCREEN_FIX.md](docs/V70_60HZ_SCREEN_FIX.md).

> The installers in `sis/` are now v70. On a real E72 the fix was confirmed live at both `K=61` and `K=62`. Still not confirmed on a real phone: the v70 first-time calibration and long gaming sessions. Want the older build? [v69 release](https://github.com/NgocSang68/OverDrive/releases/tag/v69).

---

## Real-Hardware Proof — SPMark 3D Benchmark (Stock `597 MHz` vs. OverDrive `v69` `998 MHz`)

![OverDrive v69 Real-Hardware SPMark 3D Proof: Stock 597 MHz (2035 pts / 26.25 fps) vs OverDrive 998 MHz K=61 (3184 pts / 40.80 fps)](docs/images/OverDrive_v69_SPMark_597_vs_998MHz.jpg)

| SPMark for Symbian OS v9 (Real Nokia E72) | Stock (`597 MHz`, `300 MHz` RAM) | OverDrive `v69` `K=61` (`998 MHz`, `407 MHz` RAM) | Real Gain |
|---|---|---|---|
| **SPMark 3D Score** | `2035` | **`3184`** | **`+56.5%`** |
| **3D Game FPS** | `26.25 fps` | **`40.80 fps`** | **`+55.4%`** |
| **3D FillRate** | `7.13 Mtexels/s` | **`11.06 Mtexels/s`** | **`+55.1%`** |
| **3D PolyCount** | `154.76 Ktriangles/s` | **`244.99 Ktriangles/s`** | **`+58.3%`** |

*(Even higher RAM throughput is available on **`K=62` (`998 MHz+`, `415 MHz` LPDDR1, `J9C2 + NoPwd`, `DISPC /3`)**.)*

---

## What Changed in v69 (The Universal 2-Phase Breakthrough vs. v68)

On `v68`, the app appeared to hit a hard wall around `785–794 MHz` (`K=44..46`) on strong units and as low as **`742 MHz` (`K=34`)** on other identical `RM-530` units. Deep ROM reverse engineering (`power_resources.dll`, `karap.dll`, `dvfs_hal.dll`, `d_display.ldd`) and bare-metal hardware probing (`tools/lab_probes/`) proved that **the v68 wall was NOT silicon lottery** — it was caused by running `PLL0` in `1x` VCO mode at locked stock voltage (`1187.5 mV`) with `Domain B /8` nearing its `~100 MHz` ceiling.

**Real-silicon cross-unit proof:** A second physical Nokia E72 that previously crashed above **`K=34 (742 MHz)`** on `v68` jumped straight to **`998 MHz`** on `v69` — matching the author's primary unit!

| Subsystem | Stock (Factory) | OverDrive `v68` | OverDrive `v69` (Universal 2-Phase) |
|---|---|---|---|
| **CPU Clock (`PLL0`)** | `597.3 MHz` (`1x`, `N=8 M=140`) | `742–794 MHz` (`1x`, unit-stuck `K=34..46`) | **`998.4 MHz`** (`2x`, `N=8 M=117`, **`+67.1%`**, VCO runs at just `499 MHz`!) |
| **Experimental Red Tiers** | — | `800–832 MHz` (`N=5` 1x) | **`1005 / 1024 / 1037 MHz`** (`K=63..65`, red warning, `DomA > 250 MHz`) |
| **Core Voltage (`VCore`, Gazoo CBUS `0x0D`)** | `1187.5 mV` (`DAC 25`) | Locked at stock (v68 thought unchangeable) | **`1250 → 1350.0 mV`** (`DAC 20 → 12`, clamped strictly to Nokia cold-boot spec max) |
| **LPDDR1 RAM Clock (`PLL3` `0xC6032664`)** | `300.0 MHz` (`N=4 M=39`) | Untouched (`300 MHz`) | **`407 MHz`** Daily (`K=61`) / **`415 MHz`** Gaming (`K=62`, **`+38.5%`**), per-unit capped |
| **RAM Bandwidth / Latency** | `135–145 MiB/s` / `~260–316 ns` | `153–155 MiB/s` | **`222 MiB/s` READ (`+60%`), `800–888 MiB/s` WRITE, `150–162 ns`** |
| **SDRC LPDDR1 Timing & Errata** | Stock (`9C/A0/A4/70`) | Untouched | **`J9C1`/`J9C2` + `A0Fix (0x13330)` + dynamic `RFR` + `NoPwd (0x351)` (Erratum 1.150)** |
| **L3 Bus (`Domain A = PLL0/4`)** | `149.3 MHz` | `186–198 MHz` | **`249.6 MHz`** (right under the `250.0 MHz` hardware flicker boundary — zero `/6` needed!) |
| **Peripheral Bus (`Domain B`)** | `74.7 MHz` (`/8`) | `93–99 MHz` (`/8`, near crash ceiling) | **`83.2 MHz`** (`PLL0 / 12` in `2x` — *lower* than v68 `K=34`!) |
| **Display Clock (`DISPC`)** | `150 MHz` (`PLL3 / 2`) | `150 MHz` (`/2`) | `204 MHz` (`/2` at `407M`) · **`138 MHz`** (`/3` at `415M` & `K=63..65`, within `<=173 MHz` spec) |
| **Calibration Engine** | 1-phase `1x` walk | Stops at `K=34..46` `1x` VCO wall | **2-Phase 16-Step**: Phase 1 pure `2x` CPU (`300M` stock RAM), Phase 2 independent `PLL3` RAM |
| **Hold Max Clock (`DVFS`)** | Manual toggle | Manual toggle | Auto-**ON** on OC, **locked ON** for `2x` (`K>=47`, prevents idle crash), unlocked for `1x`, auto-**OFF** on Reset |
| **Hardware Telemetry UI** | CPU MHz only | CPU MHz only | **7-Row Stock → Applied Card** (CPU, LPDDR1 RAM + unit max + timing tier, VCore, L3, DomB, DISPC, DVFS) |

---

## Screenshots (UI Foundation & 12 Color Themes)

![OverDrive UI & All 12 Themes](docs/images/OverDrive_v68_Tong_Hop_Giao_Dien.png)

<details>
<summary><b>View all 12 Main Menu Color Themes (C1–C12) side-by-side</b></summary>

![OverDrive All 12 Main Menu Themes C1-C12](docs/images/OverDrive_v68_12_Bang_Mau.png)

</details>

---

## How to Use

1. Ensure **RomPatcher+** (`patcherShadow.ldd` / `RomPatcherPlus.Driver`) is installed on your **Nokia E72-1 (`RM-530`, firmware `091.004`)**. *You do NOT need `Always_Max_CPU_Speed.rmp` enabled.*
2. Install **[`sis/OverDrive.sisx`](sis/OverDrive.sisx)** (v70, self-signed) or **[`sis/OverDrive.sis`](sis/OverDrive.sis)** (unsigned).
3. Open **OverDrive**:
   - **First launch (or after upgrading from v68):** Run **2-Phase Calibration (16 steps)**:
     - **Phase 1 (11 steps):** Probes pure CPU (`597 → 700 → 802..998 MHz` in `2x` mode) while keeping LPDDR1 RAM locked at `300 MHz` stock — completely skipping the fragile `1x` `K=34..46` VCO trap.
     - **Phase 2 (5 steps):** Probes independent LPDDR1 RAM (`PLL3` `353 → 376 → 392 → 407 → 415 MHz`) to find your unit's exact `maxRamM` without ever dragging down your CPU clock.
     - If your phone reboots at a RAM limit during Phase 2, reopen OverDrive — it preserves your full CPU score (`998 MHz`) and caps only RAM to the last clean step!
   - **Daily & Gaming presets:**
     - **`K=61` (`998 MHz`, `407 MHz` RAM, `J9C1`, `DISPC /2`):** Rock-solid daily preset.
     - **`K=62` (`998 MHz+`, `415 MHz` RAM, `J9C2 + NoPwd`, `DISPC /3`):** Maximum gaming throughput (`222 MiB/s` READ).
     - **`K=63..65` (`1005 / 1024 / 1037 MHz`, Red):** Experimental tiers above the `250 MHz` L3 boundary (expect LCD flicker; for enthusiasts testing silicon limits).
4. **Exit the app immediately** — all clocks & timings stay active. When done gaming, open OverDrive and tap **Restore stock** to cleanly unwind `SDRC → PLL3 → DISPC → PLL0 1x → DomB /8 → VCore → DVFS OFF` back to `597 MHz / 300 MHz` with **0 shadow patches left** and no reboot required.

---

## Safety Architecture

- **Zero flash writes:** Every patch lives strictly in volatile shadow RAM and live MMIO registers. Rebooting or pulling the battery always returns the phone to 100% factory state.
- **Cold-boot VCore ceiling:** `VCore` is hard-clamped at `DAC = 12` (`1350.0 mV`) — Nokia's own factory cold-boot voltage specification for Gazoo `0x0D`.
- **Automatic RAM timing fallback (`Apply2xProfile`):** Immediately runs `VerifyRamPatternFast(256 KB)` after tightening `SDRC 0xC601009C`; any single-bit mismatch automatically falls back `J9C2 → J9C1 → Stock`.
- **OS-Idle `2x` protection:** Patches `power_resources.dll` `2x` wake/sleep hooks (`0x800AE064`, `0x800AE0F4`) and locks **Hold max clock ON** whenever `K >= 47` (`2x`), preventing Symbian idle state transitions from crashing the phone.
- **Ordered atomic unwind (`ResetToStock`):** Restores every modified register in strict reverse order and verifies `cleanRom` (zero residual ROM/shadow patches).
- Use at your own risk; no warranty (see [LICENSE](LICENSE)).

---

## Documentation, Lab Probes & Porting Roadmap (For Developers & Learners)

This repository includes **all hardware probe apps, stress-lab apps, and ROM reverse-engineering scripts** so developers can study every mechanism and port the `v69` architecture to other Nokia RapuYama devices (such as **Nokia E5-00**, **E52**, **C5-00**, **6700c**):

| Order | Document / Tool | What you will learn |
|---|---|---|
| 1 | **[docs/V69_BREAKTHROUGH_AND_V68_POSTMORTEM.md](docs/V69_BREAKTHROUGH_AND_V68_POSTMORTEM.md)** | **START HERE for v69:** Complete v69 architecture (`2x` `PLL0`, `PLL3` LPDDR1, `Gazoo CBUS VCore`, `SDRC` JEDEC + Erratum `1.150`, `DISPC /3`), full `K=0..65` table, v68 vs v69 diff, **9 debunked v68 myths**, and porting guide for E5-00 / E52 |
| 2 | [tools/lab_probes/README.md](tools/lab_probes/README.md) | Source code + build scripts for **`E72_DeepHwProbe`**, **`E72_OcLab`**, and **`re_scripts/`** used to discover and benchmark `998.4 MHz` + `415 MHz` RAM on real silicon |
| 3 | [docs/TECHNICAL.md](docs/TECHNICAL.md) | Rapido/RapuYama clock tree, MMIO registers, `CFastKernelSession` kernel bridge, 2-point DVFS hook, and UI/storage architecture (updated with v69 notes) |
| 4 | [docs/FINDINGS.md](docs/FINDINGS.md) | Historical real-device measurements (`v30–v68`) plus v69 real-silicon breakthrough numbers |
| 5 | [docs/LESSONS.md](docs/LESSONS.md) | Real crashes & bugs (`USER 23`, 16-byte shadow alignment, Domain A rules, PLL slip) never to repeat |
| 6 | [docs/DEVELOPER_MODE.md](docs/DEVELOPER_MODE.md) | Built-in 22 hardware experiments, background DVFS sampler, soak tests, and Rescue mode |
| 7 | [docs/BUILD.md](docs/BUILD.md) | Full Windows build setup (S60 FP2 SDK + GCC 15.2.0 + Perl), PC `hostcheck`, UTF-16LE string generator |
| 8 | [docs/CHANGELOG.md](docs/CHANGELOG.md) | Complete engineering log from `v1` probe to `v70` |

---

## Repository Layout

```text
OverDrive/
├── E72Oc_build_auto_v45.bat       One-click Windows build script (MIF / EXE / SIS / SISX)
├── group/                         bld.inf, E72Oc.mmp (UID3 0xE0A1D4C5, capabilities, GCCE flags)
├── src/
│   ├── E72OcEngine.cpp            v69 kernel engine (PLL0 2x, CBUS VCore, PLL3, SDRC, DISPC, 2-Phase Calib)
│   ├── E72OcMainView.cpp          Custom CWindowGc UI (L5/L4/L1, 12 themes, 7-row telemetry, red tiers)
│   ├── E72OcContainer.cpp         Developer Mode UI (22 hardware diagnostic tests)
│   ├── E72OcAppUi.cpp             View routing (Main ↔ Dev) and Back key handling
│   ├── E72OcStrData.h             Generated UTF-16LE trilingual string tables (EN / VI / ID)
│   └── E72OcPatchData.h           Embedded legacy Always_Max_CPU_Speed.rmp payload
├── inc/                           Headers (E72OcEngine.h with TOcTelemetry, E72OcMainView.h, E72OcStrIds.h)
├── data/ & gfx/                   Symbian .rss resources & SVG Tiny 1.1 icon source (Icon 11)
├── sis/                           Package template & prebuilt v70 OverDrive.sis / OverDrive.sisx
├── tools/
│   ├── lab_probes/                Full source of E72_DeepHwProbe, E72_OcLab & ROM re_scripts/
│   ├── gen_strings.py             Trilingual UTF-16LE string generator
│   ├── armdis.py / scan_regs.py   ARM disassembler & 0xC6xxxxxx MMIO scanner
│   ├── loganalyze.py              Multi-run log analyzer & crash detector
│   └── hostcheck/ & hostcheck_ui/ Mock Symbian headers for fast PC syntax checks
└── docs/                          V69 breakthrough post-mortem, technical docs, changelog & UI screenshots
```

---

## Building

Requires Windows, **S60 3rd Edition FP2 SDK**, **GCC 15.2.0 (`arm-none-symbianelf-g++`)**, and **Perl**. Run **`E72Oc_build_auto_v45.bat`** directly or see [docs/BUILD.md](docs/BUILD.md).

## Credits & License

- **Ngọc Sang** (Việt Nam) — author.
- [1234bpv/SymbianOverclock](https://github.com/1234bpv/SymbianOverclock) — original inspiration & OMAP2420 DVFS concepts (MIT).
- [IlSocio/Symbian-RomPatcherPlus](https://github.com/IlSocio/Symbian-RomPatcherPlus) — RomPatcher+ & `patcherShadow.ldd` kernel driver.
- Licensed under **MIT** (see [LICENSE](LICENSE)).
