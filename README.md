# OverDrive v68 (Version 2.6.68) — Symbian S60 3rd Edition FP2

**OverDrive** boosts the processor clock of the **Nokia E72** (`RM-530`, firmware `091.004`) at runtime. **Version 2.6.68 (v68)** refines the multi-layout live-preview UI with crisp light porcelain defaults and accurate threshold classification:

1. **3 Switchable Layouts (`L5` default, `L4`, `L1`) & 12 Color Themes (`C2` default):**
   - **`L5` (Default):** Framed sport dial with inner tick marks + high-contrast **`K1` radial arrow pointer** with contrasting rim across Green, Amber, and Red zones.
   - **`L4`:** Compact top horizontal cockpit strip + 100% full-width menu/clock list below.
   - **`L1`:** Classic clean `35% / 65%` two-column split.
   - **12 Themes (`C1` – `C12`):** Default **`C2` (Pure Porcelain)**, numeric font size **`12`**, **Bold: `OFF`**, plus full airy light and dark palettes.
2. **Translucent Live-Preview Overlay Settings:**
   - Adjusting Layout, Color (`C1`–`C12`), **Numeric Font Size (`10 – 18`)**, **Bold Text (`ON` / `OFF`)**, or Language floats a semi-transparent glass dock directly over the live UI for instant preview.
3. **`N3` Segmented Dividers, Green *Stable Threshold*, & `max - 1` Auto-Calibration:**
   - Uses colored vertical dividers & **`N3` 3-cell segmented bars** (`XXX MHz │ K=XX │ +XX%`), formats all levels as `K=XX`, keeps *Hold Max* ON by default, marks the maximum stable level green (*Stable threshold*), splits ON/OFF details onto 2 separate lines, and shows centered 2-line confirmation after both calibration and direct apply.

## Building

Run **`E72Oc_build_auto_v45.bat`** on Windows with S60 3rd FP2 SDK, GCC 15.2.0, and Perl. See [docs/BUILD.md](docs/BUILD.md), [docs/TECHNICAL.md](docs/TECHNICAL.md), and [docs/CHANGELOG.md](docs/CHANGELOG.md).

## License

MIT. See [LICENSE](LICENSE).
