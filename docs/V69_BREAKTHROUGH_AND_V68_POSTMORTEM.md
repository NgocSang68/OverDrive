# OverDrive v69 (Universal 2-Phase) — Complete Hardware Architecture, v68 Post-Mortem & Porting Guide

> **Verified on real hardware (`[VERIFIED-HW]`):** Tested across **two independent physical Nokia E72-1 (`RM-530`, fw `091.004`) units** — the primary device (`K=46 → 998.4 MHz + 415 MHz LPDDR1`) AND a second device that was previously hard-stuck at **`K=34 (742 MHz)`** on `v68`, which immediately reached **`998 MHz`** on `v69`.
>
> **SPMark 3D Real-Hardware Proof (`K=61`, `998 MHz` + `407 MHz` RAM):** `2035 → 3184` (`+56.5%`), `3D Game: 26.25 → 40.80 fps` (`+55.4%`), `FillRate: 7.13 → 11.06 Mtexels/s` (`+55.1%`), `PolyCount: 154.76 → 244.99 Ktriangles/s` (`+58.3%`). See [`images/OverDrive_v69_SPMark_597_vs_998MHz.jpg`](images/OverDrive_v69_SPMark_597_vs_998MHz.jpg).

---

## 1. The 9 Myths & Mistakes of v68 (Debunked by Real Silicon & Disassembly)

Earlier `v68` documentation (`docs/FINDINGS.md`, `docs/TECHNICAL.md`) concluded that `~785–800 MHz` was the physical limit of Nokia E72 and blamed silicon variation for units stuck at `K=33..34`. Deep ROM disassembly (`power_resources.dll`, `karap.dll`, `dvfs_hal.dll`, `d_display.ldd`) and systematic hardware lab probes (`tools/lab_probes/E72_DeepHwProbe` & `E72_OcLab`) proved **9 major errors** in the v68 model:

1. **Wrong identification of `Domain A` (`PLL0 / 4`) as LPDDR1 RAM clock:**
   - *v68 belief:* `0xC6033004` Domain A (`/4`) clocks SDRAM, so `1 GHz` would push RAM to `250 MHz` unless switching Domain A `/4 → /6` from SRAM with SDRAM Self-Refresh.
   - *Hardware truth:* **LPDDR1 RAM is NOT clocked from `PLL0` at all!** LPDDR1 + `DISPC` are clocked independently from **`PLL3` (`0xC6032664`)**, stock `N=4, M=39 = 299.5 (~300) MHz` (`150 MHz` DDR). `Domain A = PLL0 / 4` is the SoC **L3 / Interconnect / Display bus**. At `998.4 MHz`, `Domain A` remains `/4` (`249.6 MHz`), requiring **zero SRAM Self-Refresh** and **zero `/6` switch**. Its only hard wall is **`250.0 MHz`** — crossing `250.0 MHz` causes immediate LCD flicker (`1005 / 1024 / 1037 MHz`).
2. **Swapped `PLL2` vs `PLL3` labels in old v68 `TECHNICAL.md`:**
   - `0xC6032644` (`0x01E2`, `N=2 M=15 = 192 MHz`) is `PLL2` (idle / HAL dummy speed).
   - **`0xC6032664`** (`0x04E4`, `N=4 M=39 = 300 MHz`) is **`PLL3`** (LPDDR1 SDRAM + `DISPC`).
3. **Blaming "bad silicon lottery" for units stuck at `K=33..34 (738–742 MHz)`:**
   - *Real root cause in v68:* Running `PLL0` in **`1x` mode** (`0xC60330B0` bit 10 `0x400` = `0`) forced the VCO itself to oscillate at `742–800 MHz` at locked factory `VCore (~1187.5 mV)` while `Domain B = PLL0 / 8` crept up to `93–100 MHz` (peripheral crash wall).
   - *v69 fix:* Enabling internal **`2x` clock doubling** (`0xC60330B0` bit 10 `0x400 = 1`) cuts VCO frequency in **half** (`499.2 MHz` for `998.4 MHz` CPU — *lower* than stock `597 MHz`!), raising `VCore` to Nokia's safe cold-boot `1350.0 mV`, and shifting `Domain B` to `/12` (`83.2 MHz` at `998.4 MHz` — *lower* than v68 `K=34`!). Result: the `K=34` unit jumped straight to **`998 MHz`**.
4. **Believing `VCore` was locked behind modem ISI and unreachable from ARM:**
   - *Hardware truth:* ROM functions **`0x8009DA64` (CBUS Read)** and **`0x8009DB50` (CBUS Write)** directly access Gazoo PMIC register **`0x0D` (`VCore`)**. Formula: `VCore (mV) = 1500.0 - 12.5 × DAC` (stock `DAC = 25 = 1187.5 mV`; valid Nokia table `12..32`; cold-boot safe ceiling `DAC = 12 = 1350.0 mV`).
5. **Underestimating independent LPDDR1 RAM overclocking:**
   - Overclocking `PLL3` (`0xC6032664`) independently from `300 → 407 / 415 MHz` (`N=4, M=53..54`) with clean `SDRC` tuning boosts real measured throughput from **`135–145 MiB/s` → `222 MiB/s` READ (`+60%`)**, **`495 → 800–888 MiB/s` WRITE**, and slashes latency from **`~260–316 ns` → `150–162 ns`**. Because E72 has no hardware 3D GPU, software-rendered 3D games gain substantial real FPS (`+7–8 FPS` over v68 in live tests).
6. **Missing JEDEC `ACTIM_B`, Refresh (`RFR`), and `Erratum 1.150` (`SDRC_POWER`) fixes when pushing RAM:**
   - `0xC60100A0` (`SDRC_ACTIM_CTRLB`): Stock `0x00012221` violates `tXP`/`tXSR` above `~380 MHz`. Must relax to **`0x00013330`** (`KSafeSdrcA0`: `tWTR=1, tCKE=3, tXP=3 >= 14ns, tXSR=48 >= 227ns`) *before* raising `PLL3`.
   - `0xC6010070` (`SDRC_POWER`): Stock `0x00000359` leaves bit 3 (`PWDENA`) set, triggering silicon **Erratum 1.150** random power-offs at `415 MHz`. Clearing bit 3 to **`0x00000351`** (`KNoPwdSdrc70`, preserving `PAGEPOLICY=1`) eliminates the crashes completely.
   - `0xC601009C` (`SDRC_ACTIM_CTRLA`): Verified tiers **`KJedecSafe9C1 = 0xBA95C484`** (Daily `407 MHz`) and **`KJedecSafe9C2 = 0xBA55B484`** (Gaming `415 MHz`, `150–162 ns`) with immediate 256 KB pattern verification & auto-fallback `J9C2 → J9C1 → Stock (0xBADDC4C6)`.
   - `0xC60100A4` (`SDRC_RFR_CTRL`): Dynamically recomputed via `ComputeSafeRfrCtrl(gotMhz3)` vs stock `0x00043101`.
7. **Forgetting `DISPC` clock ceiling (`<= 173 MHz`) at `415 MHz` `PLL3`:**
   - At `PLL3 = 415 MHz`, stock `DISPC / 2` pushes `207.5 MHz` into the display pipeline, risking flicker/crashes under load. Setting `0xC6033038` bits `[5:4] = 0x20` (`DISPC / 3`) brings display clock cleanly to **`138 MHz`**.
8. **Not patching `power_resources.dll` `2x` OS-Idle wake/sleep paths:**
   - Enabling `2x` without patching **`0x800AE064`** & **`0x800AE0F4`** (`ldr r0, [r5, #160]` `0xE59500A0` → `mov r0, #1` `0xE3A00001`) AND locking **Hold max clock (`DVFS`) ON** causes Symbian OS idle transitions to corrupt clock state and reboot within seconds.
9. **Why `998.4 MHz` instead of exact `1,000.0 MHz`?**
   - With `38.4 MHz` reference crystal and `f = 2 × 38.4 × M / (N + 1)`, no integer `(N, M)` in the register range produces exact `1,000.0 MHz`. The highest step below the **`DomA = 250.0 MHz`** flicker wall is `N=8, M=117` (`998.4 MHz`, `DomA = 249.6 MHz`, `0%` flicker). The very next step is `N=11, M=157` (`1004.8 MHz`, `DomA = 251.2 MHz` — begins flickering), exposed in v69 as red experimental tiers `K=63..65`.

---

## 2. Exact Hardware Profile Table in v69 (`TargetProfileForK`, `src/E72OcEngine.cpp`)

| Tier | `K` | `(N, M)` & Mode | CPU MHz | `VCore` (`DAC`) | Target `PLL3` (`N=4`) | `DomA` (`L3`) | `DomB` | `DISPC` | `SDRC` Profile |
|---|---|---|---|---|---|---|---|---|---|
| Stock | `0` | `8, 140` (`1x`) | `597` | `1187.5 mV` (`25`) | `300 MHz` (`M=39`) | `149 MHz` | `75 MHz (/8)` | `150 (/2)` | Stock (`0` patches) |
| Classic 1x | `1..46` | `8, 140+K` (`1x`) | `601..794` | Stock (`25`) | `300 MHz` (`M=39`) | `150..198` | `75..99 (/8)` | `150 (/2)` | Stock (DVFS toggle unlocked) |
| 2x Ramp | `47` | `8, 94` (`2x`) | `802` | `1250.0 mV` (`20`) | `353 MHz` (`M=46`) | `201 MHz` | `67 MHz (/12)` | `177 (/2)` | `J9C1 + A0Fix + RFR` |
| 2x Ramp | `48` | `8, 96` (`2x`) | `819` | `1262.5 mV` (`19`) | `361 MHz` (`M=47`) | `205 MHz` | `68 MHz (/12)` | `180 (/2)` | `J9C1 + A0Fix + RFR` |
| 2x Ramp | `49` | `8, 98` (`2x`) | `836` | `1275.0 mV` (`18`) | `369 MHz` (`M=48`) | `209 MHz` | `70 MHz (/12)` | `184 (/2)` | `J9C1 + A0Fix + RFR` |
| 2x Ramp | `50` | `8, 100` (`2x`) | `853` | `1287.5 mV` (`17`) | `376 MHz` (`M=49`) | `213 MHz` | `71 MHz (/12)` | `188 (/2)` | `J9C1 + A0Fix + RFR` |
| 2x Ramp | `51` | `8, 102` (`2x`) | `870` | `1300.0 mV` (`16`) | `384 MHz` (`M=50`) | `218 MHz` | `73 MHz (/12)` | `192 (/2)` | `J9C1 + A0Fix + RFR` |
| 2x Ramp | `52` | `8, 104` (`2x`) | `887` | `1300.0 mV` (`16`) | `392 MHz` (`M=51`) | `222 MHz` | `74 MHz (/12)` | `196 (/2)` | `J9C1 + A0Fix + RFR` |
| 2x Ramp | `53` | `8, 106` (`2x`) | `905` | `1312.5 mV` (`15`) | `392 MHz` (`M=51`) | `226 MHz` | `75 MHz (/12)` | `196 (/2)` | `J9C1 + A0Fix + RFR` |
| 2x Ramp | `54` | `8, 108` (`2x`) | `922` | `1325.0 mV` (`14`) | `399 MHz` (`M=52`) | `230 MHz` | `77 MHz (/12)` | `200 (/2)` | `J9C1 + A0Fix + RFR` |
| 2x Ramp | `55` | `8, 110` (`2x`) | `939` | `1325.0 mV` (`14`) | `399 MHz` (`M=52`) | `235 MHz` | `78 MHz (/12)` | `200 (/2)` | `J9C1 + A0Fix + RFR` |
| 2x Ramp | `56` | `8, 112` (`2x`) | `956` | `1337.5 mV` (`13`) | `407 MHz` (`M=53`) | `239 MHz` | `80 MHz (/12)` | `204 (/2)` | `J9C1 + A0Fix + RFR` |
| 2x Ramp | `57` | `8, 113` (`2x`) | `964` | `1337.5 mV` (`13`) | `407 MHz` (`M=53`) | `241 MHz` | `80 MHz (/12)` | `204 (/2)` | `J9C1 + A0Fix + RFR` |
| 2x Ramp | `58` | `8, 114` (`2x`) | `973` | `1350.0 mV` (`12`) | `407 MHz` (`M=53`) | `243 MHz` | `81 MHz (/12)` | `204 (/2)` | `J9C1 + A0Fix + RFR` |
| 2x Ramp | `59` | `8, 115` (`2x`) | `981` | `1350.0 mV` (`12`) | `407 MHz` (`M=53`) | `245 MHz` | `82 MHz (/12)` | `204 (/2)` | `J9C1 + A0Fix + RFR` |
| 2x Ramp | `60` | `8, 116` (`2x`) | `990` | `1350.0 mV` (`12`) | `407 MHz` (`M=53`) | `247 MHz` | `82 MHz (/12)` | `204 (/2)` | `J9C1 + A0Fix + RFR` |
| **Daily King** | **`61`** | **`8, 117` (`2x`)** | **`998`** | **`1350.0 mV` (`12`)** | **`407 MHz` (`M=53`)** | **`249.6`** | **`83.2 (/12)`** | `204 (/2)` | **`J9C1 + A0Fix + RFR`** |
| **Gaming King** | **`62`** | **`8, 117` (`2x`)** | **`998+`** | **`1350.0 mV` (`12`)** | **`415 MHz` (`M=54`)** | **`249.6`** | **`83.2 (/12)`** | **`138 (/3)`** | **`J9C2 + A0Fix + NoPwd + RFR`** |
| **RED Exp.** | `63` | `11, 157` (`2x`) | `1005` | `1350.0 mV` (`12`) | `407 MHz` (`M=53`) | `251.2` | `83.7 (/12)` | `136 (/3)` | Red warning (`DomA > 250 MHz`) |
| **RED Exp.** | `64` | `5, 80` (`2x`) | `1024` | `1350.0 mV` (`12`) | `407 MHz` (`M=53`) | `256.0` | `85.3 (/12)` | `136 (/3)` | Red warning (visible LCD flicker) |
| **RED Exp.** | `65` | `5, 81` (`2x`) | `1037` | `1350.0 mV` (`12`) | `407 MHz` (`M=53`) | `259.2` | `86.4 (/12)` | `136 (/3)` | Red warning (heavy flicker / high risk) |

*(Note: Target `PLL3 M` is always capped automatically to each phone's Phase-2 verified `gUnitMaxRamM`.)*

---

## 3. Universal 2-Phase Calibration (16 Steps)

```text
Phase 1 (11 steps) — Pure CPU Probe (LPDDR1 RAM held at 300 MHz stock):
  KCpuCand = { 0, 24, 47, 50, 52, 54, 56, 58, 59, 60, 61 }
  -> Skips the fragile 1x VCO wall (K=34..46) completely!

Phase 2 (5 steps) — Independent LPDDR1 RAM Probe (PLL3 N=4):
  KRamCand = { 46 (353M), 49 (376M), 51 (392M), 53 (407M), 54 (415M + DISPC/3) }
  -> Writes separate crash breadcrumb (tryingRamM); a RAM reboot keeps full CPU score intact!
```

---

## 4. Key ROM Addresses & Kernel Hooks (`RM-530` fw `091.004`)

| Symbol / Role | XIP Address (`RM-530 091.004`) | Module / Register | Action in v69 |
|---|---|---|---|
| Kernel helper slot (312 B + 128 B) | `0x8011E000` / `0x8011E190` | `dvfs_interface.ldd` | Hosts 6 atomic kernel helpers (`CBUS`, `PLL0 2x`, `PLL3`, `PRCM 3004/3038`, `SDRC 70/9C/A0/A4`) |
| `DoControl(1)` bridge | `0x8011E138` | `dvfs_interface.ldd` | Dispatches user-mode commands into supervisor mode (`cpsid if`) |
| `SetPll` hook | `0x800ADEE8` | `power_resources.dll` | Redirects top DVFS state (`M == stockM`) to `(targetN, targetM)` |
| `2x` OS-Idle wake / sleep hooks | `0x800AE064`, `0x800AE0F4` | `power_resources.dll` | `0xE59500A0` → `0xE3A00001` (`mov r0, #1`) only while `2x` active; restored on Reset |
| `QuantizePerf` / `GetMaxPolicyPerf` | `0x8011A990`, `0x8011AB44` | `dvfs_hal.dll` | `mov r0, #100; bx lr` (2-point silent DVFS Max lock) |
| Gazoo PMIC CBUS Read / Write | `0x8009DA64`, `0x8009DB50` | `karap.dll` / CBUS | Reads/writes Gazoo register `0x0D` (`VCore`, `DAC 12..32`) |
| `PLL0` / `PLL3` / `PRCM` / `SDRC` | `0xC6032604`, `0xC6032664`, `0xC6033004`, `0xC6033038`, `0xC60330B0`, `0xC6010070/9C/A0/A4` | Hardware MMIO | Controlled atomically in exact safe order (ramp up & reverse unwind) |

---

## 5. Porting Guide for Other RapuYama Devices (`E5-00`, `E52`, `C5-00`, `6700c`)

If you are porting OverDrive to another Symbian RapuYama 65nm device (note: Nokia E5-00 hit the exact same `744 MHz` `1x` wall on v68!):
1. Extract your target device's ROM (`power_resources.dll`, `karap.dll`, `dvfs_hal.dll`, `dvfs_interface.ldd`, `d_display.ldd`).
2. Run the scripts in [`tools/lab_probes/re_scripts/`](../tools/lab_probes/re_scripts/) plus `tools/armdis.py` and `tools/scan_regs.py` to locate the target firmware's exact XIP addresses for:
   - `dvfs_interface.ldd` (`DoControl`, helper slots),
   - `power_resources.dll` (`SetPll`, `2x` wake/sleep flag checks),
   - `dvfs_hal.dll` (`QuantizePerf`, `GetMaxPolicyPerf`),
   - CBUS Read/Write routines for Gazoo/Pearl PMIC.
3. Build and run [`tools/lab_probes/E72_DeepHwProbe/`](../tools/lab_probes/E72_DeepHwProbe/) (read-only!) first on the target phone to verify stock `PLL0`, `PLL3`, `0xC6033004`, `SDRC 70/9C/A0/A4`, and stock `VCore DAC`.
4. Use [`tools/lab_probes/E72_OcLab/`](../tools/lab_probes/E72_OcLab/) to step-verify `2x` CPU ceiling, `DomA` flicker threshold, and `PLL3` LPDDR1 ceiling on the target silicon before updating the profile table in `src/E72OcEngine.cpp`.
