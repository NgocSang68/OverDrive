# OverDrive — Runtime CPU Overclock for Nokia E72 (Symbian S60 3rd Edition FP2)

**OverDrive** (`v68` / `Version 2.6.68`) boosts the CPU clock of the **Nokia E72** (`RM-530`, firmware `091.004`) at runtime with zero ROM flashing.

> Tiếng Việt: xem [README.vi.md](README.vi.md) · Latest package: [Releases (v68)](https://github.com/NgocSang68/OverDrive/releases/tag/v68)

Author: **Ngọc Sang** (Việt Nam). The initial concept and DVFS-patching lessons come from [1234bpv/SymbianOverclock](https://github.com/1234bpv/SymbianOverclock) (MIT, N95 8GB / E90, OMAP2420). Because the Nokia E72 runs on the completely different **Nokia Rapido (`ARM1176JZF-S r0p4`)** platform, every MMIO register, ROM signature, kernel patch, and hardware measurement here was reverse-engineered and tested independently on real Nokia E72 hardware.

---

## Screenshots (v68 — Real 1:1 320×240, Font Size 12)

![OverDrive v68 — Complete 25-Screen UI & All 12 Themes](docs/images/OverDrive_v68_Tong_Hop_Giao_Dien.png)

<details>
<summary><b>View all 12 Main Menu Color Themes (C1–C12) side-by-side</b></summary>

![OverDrive v68 — All 12 Main Menu Themes C1-C12](docs/images/OverDrive_v68_12_Bang_Mau.png)

</details>

---

## Key Improvements & Fixes vs. First Release (v44 → v68)

Real-world testing across multiple Nokia E72 units after the first release revealed a key hardware fact: **identical Nokia E72 (`RM-530`) phones come from different silicon batches and have different stable overclock ceilings** (for example, one unit stays rock-solid at `K=44`, while another stays stable only up to `K=33`). Version `v68` directly addresses this with major usability and engine upgrades:

- **Automatic per-unit calibration on first install:** Probes your exact phone under load on first launch and locks `Recommended stable = Max stable - 1` (re-runnable anytime).
- **Keeps the applied clock after exiting the app.**
- **Restore stock clock (`597 MHz`) right inside the app:** When you are done, just open OverDrive and tap **Restore stock** — the old version required rebooting the phone.
- **Completely redesigned UI:** 3 switchable layouts (`L5` default, `L4`, `L1`), 12 light/dark color themes (`C2` default), numeric font sizing (`10–18`, default `12`), Bold toggle (default `OFF`) with translucent live-preview controls, and a brand-new app icon.
- **Lower clock steps & custom clock entry:** No longer restricted to high fixed levels (`K=44..48`); choose lower stable steps or enter your own custom `K` level, with green *Stable threshold* indicators and red warnings only above the ceiling.
- **Much faster overclocking & zero screen flicker:** Reduced apply time from ~1 minute down to **a few seconds (~1.5 s)** and completely eliminated screen blur/flicker during switching via atomic kernel `PLL0` locking and LCD frame sync.
- **Clean private storage (`C:\private\e0a1d4c5\`):** Uninstalling OverDrive removes all saved settings and calibration files automatically.

---

## Built-in "Hold Max Clock" (No RomPatcher+ `.rmp` Needed) & Recommended Usage

- **Toggle directly inside OverDrive:** To lock the CPU continuously at your chosen clock, you **no longer need to copy or enable any `.rmp` patch in RomPatcher+** — toggle **Hold max clock** right inside the app (**ON** by default).
- **ON vs. OFF behavior:**
  - **ON:** Keeps the CPU continuously locked at your selected clock via an in-RAM 2-point DVFS patch.
  - **OFF:** Drops back to stock frequency when idle or under light load and ramps up only under heavy load. However, frequent clock hopping can cause slower app loading or micro-stutter during transitions.
- **Recommended daily workflow:** Keep **Hold max clock ON** whenever you overclock (e.g. while gaming). When you finish playing, simply open OverDrive and tap **Restore stock (`597 MHz`)** to keep the phone cool and reduce wear.

---

## Status

| Component | State |
|---|---|
| Target hardware | **Nokia E72-1 (`RM-530`, firmware `091.004`, Machine UID `0x20014DD0`)** |
| Atomic `PLL0` lock + 2-point DVFS + Per-unit calibration + Clean Reset | Verified on real Nokia E72 hardware & emulator |
| v68 UI (`L5`/`L4`/`L1`, 12 themes, font `10–18`, Bold toggle, 3 languages, Icon 11) | Verified & packaged (`OverDrive.sis` / `.sisx`) |
| Other devices / firmware | **Not supported** (different ROM addresses & clock tree). Do not attempt. |

---

## How to Use

1. Ensure **RomPatcher+** (providing `patcherShadow.ldd` / `RomPatcherPlus.Driver`) is installed on your Nokia E72 (`RM-530`, fw `091.004`). *You do NOT need `Always_Max_CPU_Speed.rmp` enabled.*
2. Install **`OverDrive.sis`** (or self-signed **`OverDrive.sisx`**) from [Releases (v68)](https://github.com/NgocSang68/OverDrive/releases/tag/v68).
3. Open **OverDrive**:
   - **First launch:** Pick your language → run **First-Time Calibration**. Your phone may reboot once when hitting its upper silicon ceiling (normal) — reopen OverDrive to finish and auto-apply your safe level (`max - 1`).
   - **Daily use:** Tap **Quick Apply** (or **Choose Clock** → pick any preset or custom `K=XX` → **Apply**). Finishes in ~1.5 seconds.
4. **Exit the app immediately** — the clock stays active. When done, reopen OverDrive and tap **Restore stock** to return cleanly to `597 MHz` without rebooting.

---

## Safety

- **Zero flash writes:** All patches reside purely in shadow RAM and volatile registers. Rebooting or pulling the battery always restores factory behavior.
- **Crash-safe calibration:** Flushes a `trying` flag before every probe step so a hard reboot at the silicon ceiling is detected automatically on next launch.
- **Automatic slip fallback (`TryLockLevelNoLag`):** Verifies actual CPU speed after locking; if `PLL0` slips (~165 MHz), steps down automatically (`K-1`, `K-2`, …).
- **Clean Reset to Stock:** Smoothly steps `PLL0` down `-2` per step to `597 MHz`, restores original ROM bytes across `SetPll`, `dvfs_hal.dll`, and `dvfs_interface.ldd`, and frees all 3 shadow pages via `FreeShadow`.
- Use at your own risk; no warranty (see [LICENSE](LICENSE)).

---

## How It Works (For Developers & Learners)

1. **Nokia Rapido Clock Tree (`PLL0`):** Reference crystal is `38.4 MHz`. `PLL0` (`0xC6032604`, control `0xC603260C`) computes `f = 38.4 MHz × M / (N + 1)`. Stock top DVFS state is `N=8, M=140` (`597.3 MHz`). Adding `K` sets `M = 140 + K` (e.g. `K=44` → `M=184` → `785.1 MHz`). For `Turbo N=5` (`K=47..52`), `PLL0` uses `N=5, M=125..130` (`800–832 MHz`) while shifting Domain B in `0xC6033004` from `/8` to `/12` to keep peripherals `< 100 MHz`.
2. **Kernel Bridge (`patcherShadow.ldd` + `dvfs_interface.ldd`):** Opens `RomPatcherPlus.Driver` (`ioctl 105 = WriteBytes`, `ioctl 100 = FreeShadow`) and maps a single shadow page onto `dvfs_interface.ldd` (`DoControl(1)` at `0x8011E138` + a 128-byte helper at `0x8011E190`).
3. **Atomic PLL Relock & Flicker-Free Switching (`CFastKernelSession`):** Flushes the UI and waits `40 ms` (> 1 LCD frame of `32.88 ms`), then in kernel mode masks `IRQ + FIQ` (`cpsid if`), checks `KPllReg` against the expected state, executes `ecust.dll`'s exact strobe sequence (`KPllReg` → `0x9480` → `0xD400` → `0xD480`), restores `CPSR`, and polls `[[0xC8004390] + 0x1F0] & 8` for lock.
4. **OS `SetPll` Hook (`power_resources.dll`):** Located by 4-word signature at `0x800ADEE8` and patched with 8 words so whenever Symbian OS enters top DVFS (`M == stockM`), the OS itself locks `(targetN, targetM)` safely.
5. **2-Point DVFS Hook (`dvfs_hal.dll`):** Patches both `QuantizePerf` (`0x8011A990`) and `GetMaxPolicyPerf` (`0x8011AB44`) to `mov r0, #100; bx lr`, keeping `HasPerfChanged == 0` so DVFS stays locked quietly at top speed without spamming `PRM::ChangeResourceState`.

---

## Learning Roadmap & Documentation

To study **Symbian S60 kernel patching, ARM1176 reverse engineering, or custom `CWindowGc` UI rendering**, read the docs in this order:

| Order | Document | What you will learn |
|---|---|---|
| 1 | [docs/TECHNICAL.md](docs/TECHNICAL.md) | Rapido clock tree, MMIO registers, `CFastKernelSession` assembly, 2-point DVFS hook, `Turbo N=5`, clean shadow release, and v68 UI/storage architecture |
| 2 | [docs/FINDINGS.md](docs/FINDINGS.md) | Real Nokia E72 measurements (PMU vs timing loop, ~90 ns fixed DRAM latency, 192 MHz vs 600 MHz explained, Gazoo PMIC voltage limits) |
| 3 | [docs/LESSONS.md](docs/LESSONS.md) | Real crashes & bugs (`USER 23`, 16-byte shadow alignment, SDRAM Domain A lockups, PLL slip) and hard rules never to repeat |
| 4 | [docs/DEVELOPER_MODE.md](docs/DEVELOPER_MODE.md) | All 22 hardware experiments, background DVFS sampler, stability soak tests, and Rescue mode |
| 5 | [docs/BUILD.md](docs/BUILD.md) | Full build guide (S60 FP2 SDK + GCC 15.2.0 + Perl), PC syntax-checking (`hostcheck`), UTF-16LE string generator, and ARM disassembly tools |
| 6 | [docs/CHANGELOG.md](docs/CHANGELOG.md) | Complete engineering history from `v1` probe to `v68` |

---

## Repository Layout

```text
OverDrive/
├── E72Oc_build_auto_v45.bat   One-click Windows build script (MIF/EXE/SIS/SISX)
├── group/                     bld.inf, E72Oc.mmp (UID3 0xE0A1D4C5, capabilities, GCCE flags)
├── src/
│   ├── E72OcEngine.cpp        Kernel bridge, atomic PLL0/DVFS hooks, calibration & 22 dev tests
│   ├── E72OcMainView.cpp      Custom CWindowGc UI (L5/L4/L1, 12 themes, live-preview dock)
│   ├── E72OcContainer.cpp     Developer Mode UI (legacy v42 diagnostic console)
│   ├── E72OcAppUi.cpp         View switching (Main ↔ Dev) and Back key routing
│   ├── E72OcStrData.h         Generated UTF-16LE trilingual string tables (EN / VI / ID)
│   └── E72OcPatchData.h       Embedded Always_Max_CPU_Speed.rmp payload (reference/legacy)
├── inc/                       Matching headers and string IDs (E72OcStrIds.h)
├── data/                      Symbian .rss resources and icon toggle includes
├── gfx/E72Oc_icon.svg         SVG Tiny 1.1 icon source (Icon 11)
├── sis/                       Package template (E72Oc_template.pkg) & prebuilt .sis / .sisx
├── patch/                     Standalone Always_Max_CPU_Speed.rmp (no longer required in v45+)
├── tools/
│   ├── gen_strings.py         Trilingual UTF-16LE string generator
│   ├── armdis.py              ARM disassembly helper by file offset (Capstone)
│   ├── scan_regs.py           0xC6xxxxxx MMIO register scanner for ROM binaries
│   ├── loganalyze.py          Multi-run e72oc_log.txt analyzer & crash detector
│   └── hostcheck/             Mock Symbian headers for fast g++ -fsyntax-only checks on PC
└── docs/                      Full technical docs & UI screenshots (docs/images/)
```

*Internal identifiers keep the `E72Oc` prefix from the initial probe; the published app, icon, and packages are named **OverDrive**.*

---

## Building

Requires Windows, **S60 3rd Edition FP2 SDK**, **GCC 15.2.0 (`arm-none-symbianelf-g++`)**, and **Perl**. Run **`E72Oc_build_auto_v45.bat`** directly or follow the step-by-step instructions and PC tooling guide in [docs/BUILD.md](docs/BUILD.md).

---

## Credits

- **Ngọc Sang** (Việt Nam) — author, reverse engineering, kernel engine, custom UI, and real-device testing on Nokia E72.
- [1234bpv/SymbianOverclock](https://github.com/1234bpv/SymbianOverclock) — original inspiration and OMAP2420 DVFS/kernel patching insights (MIT).
- [IlSocio/Symbian-RomPatcherPlus](https://github.com/IlSocio/Symbian-RomPatcherPlus) — RomPatcher+ and `patcherShadow.ldd` kernel driver.

## License

MIT. See [LICENSE](LICENSE).
