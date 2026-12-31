# OverDrive — Ép Xung 998.4 MHz CPU & 415 MHz RAM LPDDR1 Cho Nokia E72 (Symbian S60v3 FP2)

> **OverDrive v70 — THỬ NGHIỆM (EXPERIMENTAL)**
>
> - **Chức năng:** Ép xung CPU (`597 → 998 MHz`) và RAM ngay lúc đang chạy, đồng thời tăng điện áp lõi CPU (`1187,5 → 1350 mV`). Không flash ROM.
> - **Hỗ trợ:** Chỉ Nokia E72 `RM-530`, firmware `091.004`. Cần RomPatcher+. Mới kiểm thử thực tế trên 2 máy E72.
> - **Rủi ro:** Có thể gây đơ máy, tự khởi động lại, nóng hơn, giảm tuổi thọ phần cứng. Nhiệt độ và độ ổn định lâu dài chưa được đo đạc đầy đủ. Tránh các mức màu đỏ (`K=63–65`).
> - **Khôi phục:** Bấm **"Khôi phục gốc"**, hoặc khởi động lại điện thoại.
> - **Lưu ý:** Mã nguồn được viết cùng AI; ý tưởng và thử nghiệm trực tiếp trên máy thật bởi Ngọc Sang. Tự chịu rủi ro khi sử dụng, không bảo hành.

**OverDrive `v69` (Universal 2-Phase)** nâng hiệu năng **Nokia E72** (`RM-530`, firmware `091.004`) trực tiếp lúc đang chạy từ mặc định **`597 MHz` CPU / `300 MHz` RAM** lên tới **`998.4 MHz` CPU (`+67,1%`)** và **`415 MHz` RAM LPDDR1 (`+38,5%`, băng thông đọc `222 MiB/s`, `+60%`)** — **không cần flash ROM**, **0% nháy màn hình**, và **khôi phục 100% về gốc ngay trong app**.

> English: see [README.md](README.md) · Phân tích kỹ thuật v69 & tổng kết sai lầm bản cũ: [docs/V69_BREAKTHROUGH_AND_V68_POSTMORTEM.md](docs/V69_BREAKTHROUGH_AND_V68_POSTMORTEM.md) · Bản cài sẵn: [`sis/OverDrive.sisx`](sis/OverDrive.sisx) / [`sis/OverDrive.sis`](sis/OverDrive.sis)

Tác giả: **Ngọc Sang** (Việt Nam). Ý tưởng vá DVFS ban đầu kế thừa từ [1234bpv/SymbianOverclock](https://github.com/1234bpv/SymbianOverclock) (MIT, OMAP2420). Vì Nokia E72 dùng nền tảng **Nokia RapuYama / Rapido (`ARM1176JZF-S r0p4`, 65nm)** hoàn toàn khác, toàn bộ thanh ghi (`PLL0 2x`, `PLL3`, `PRCM`, `SDRC`, `Gazoo CBUS VCore`, `DISPC`), chữ ký ROM, mã máy kernel và số đo đều được dịch ngược và kiểm chứng trên **nhiều máy Nokia E72-1 vật lý thật**.

---

## Mới Ở v70: Sửa Nhịp Màn Hình 60 Hz

Game bị kẹt ~30 FPS ở 998 MHz nay vượt được: khung 32-bit từ `32,92 ms` còn `16,54 ms`, Bruce Lee mức đồ họa thấp từ ~30 lên 37-49 FPS (E72 thật, `K=62`). Cảnh vốn dưới 30 FPS không đổi vì nghẽn ở CPU và RAM. Mặc định bật; tắt ở Giao diện & Ngôn ngữ, mục 6/6. Chi tiết và phần chưa kiểm: [docs/V70_60HZ_SCREEN_FIX.md](docs/V70_60HZ_SCREEN_FIX.md).

> Bản cài trong `sis/` nay là v70. Trên E72 thật, bản sửa đã có hiệu lực ở cả `K=61` và `K=62`. Chưa xác nhận trên máy thật: đo lần đầu của v70 và chơi game lâu. Cần bản cũ: [bản v69](https://github.com/NgocSang68/OverDrive/releases/tag/v69).

---

## Chứng Minh Thực Tế Trên Máy Thật — SPMark 3D (Gốc `597 MHz` vs. OverDrive `v69` `998 MHz`)

![OverDrive v69 Chứng minh SPMark 3D trên Nokia E72 thật: Gốc 597 MHz (2035 điểm / 26.25 fps) vs OverDrive 998 MHz K=61 (3184 điểm / 40.80 fps)](docs/images/OverDrive_v69_SPMark_597_vs_998MHz.jpg)

| SPMark for Symbian OS v9 (Nokia E72 thật) | Gốc (`597 MHz`, RAM `300 MHz`) | OverDrive `v69` `K=61` (`998 MHz`, RAM `407 MHz`) | Mức tăng thực tế |
|---|---|---|---|
| **Điểm SPMark 3D** | `2035` | **`3184`** | **`+56,5%`** |
| **3D Game FPS** | `26,25 fps` | **`40,80 fps`** | **`+55,4%`** |
| **3D FillRate** | `7,13 Mtexels/s` | **`11,06 Mtexels/s`** | **`+55,1%`** |
| **3D PolyCount** | `154,76 Ktriangles/s` | **`244,99 Ktriangles/s`** | **`+58,3%`** |

*(Chưa hết, mức **`K=62` (`998 MHz+`, RAM `415 MHz`, `J9C2 + NoPwd`, `DISPC /3`)** còn đẩy băng thông RAM cao hơn nữa khi chơi game nặng.)*

---

## Đột Phá Của Bản v69 (Universal 2-Phase) So Với v68

Ở bản `v68`, ứng dụng chạm trần cứng quanh `785–794 MHz` (`K=44..46`) trên máy khỏe, còn một số máy E72 khác (cùng `RM-530`, cùng fw `091.004`) lại kẹt cứng ngay ở **`742 MHz` (`K=34`)**. Sau khi dịch ngược sâu ROM gốc (`power_resources.dll`, `karap.dll`, `dvfs_hal.dll`, `d_display.ldd`) và chạy bộ công cụ đo phần cứng thật (`tools/lab_probes/`), chúng tôi chứng minh được: **bức tường `K=34..46` của v68 KHÔNG phải do lô chip yếu**, mà do v68 ép ở chế độ VCO `1x` với điện áp lõi bị khóa gốc (`1187.5 mV`) và bus ngoại vi `Domain B /8` bị đẩy sát trần `~100 MHz`.

**Bằng chứng kiểm chứng trên 2 máy thật:** Một chiếc Nokia E72 khác trước đó bị kẹt cứng tại **`K=34 (742 MHz)`** trên bản `v68`, khi chuyển sang **`v69`** đã vọt thẳng lên **`998 MHz`** mượt mà ngang bằng máy chính!

| Thành phần phần cứng | Gốc nhà máy (Stock) | OverDrive `v68` | OverDrive `v69` (Universal 2-Phase) |
|---|---|---|---|
| **Xung CPU (`PLL0`)** | `597,3 MHz` (`1x`, `N=8 M=140`) | `742–794 MHz` (`1x`, kẹt `K=34..46`) | **`998,4 MHz`** (`2x`, `N=8 M=117`, **`+67,1%`**, VCO chỉ chạy `499 MHz`!) |
| **Các mức đỏ thực nghiệm** | — | `800–832 MHz` (`N=5` 1x) | **`1005 / 1024 / 1037 MHz`** (`K=63..65`, cảnh báo đỏ, `DomA > 250 MHz`) |
| **Điện áp lõi (`VCore`, Gazoo `0x0D`)** | `1187,5 mV` (`DAC 25`) | Khóa cứng gốc (v68 tưởng không chỉnh được) | **`1250 → 1350,0 mV`** (`DAC 20 → 12`, kẹp cứng chuẩn cold-boot của Nokia) |
| **Xung RAM LPDDR1 (`PLL3` `0xC6032664`)** | `300,0 MHz` (`N=4 M=39`) | Giữ nguyên `300 MHz` | **`407 MHz`** Hằng ngày (`K=61`) / **`415 MHz`** Chơi game (`K=62`, **`+38,5%`**), tự kẹp theo từng máy |
| **Băng thông / Độ trễ RAM** | `135–145 MiB/s` / `~260–316 ns` | `153–155 MiB/s` | **`222 MiB/s` ĐỌC (`+60%`), `800–888 MiB/s` GHI, `150–162 ns`** |
| **Timing `SDRC` & Vá lỗi phần cứng** | Gốc (`9C/A0/A4/70`) | Không can thiệp | **`J9C1`/`J9C2` + `A0Fix (0x13330)` + `RFR` động + `NoPwd (0x351)` (vá Erratum 1.150)** |
| **Bus L3 (`Domain A = PLL0/4`)** | `149,3 MHz` | `186–198 MHz` | **`249,6 MHz`** (ngay sát trần nháy `250,0 MHz` — không cần đổi `/6`!) |
| **Bus ngoại vi (`Domain B`)** | `74,7 MHz` (`/8`) | `93–99 MHz` (`/8`, sát ngưỡng sập) | **`83,2 MHz`** (`PLL0 / 12` ở `2x` — còn *nhẹ hơn* cả `K=34` của v68!) |
| **Xung màn hình (`DISPC`)** | `150 MHz` (`PLL3 / 2`) | `150 MHz` (`/2`) | `204 MHz` (`/2` tại `407M`) · **`138 MHz`** (`/3` tại `415M` & `K=63..65`, chuẩn `<=173 MHz`) |
| **Thuật toán đo máy (Calibration)** | 1 pha nối tiếp `1x` | Kẹt tại tường VCO `K=34..46` | **2 Pha 16 bước**: Pha 1 thuần CPU `2x` (RAM giữ gốc `300M`), Pha 2 đo RAM `PLL3` độc lập |
| **Giữ xung tối đa (`DVFS`)** | Tự bật/tắt | Tự bật/tắt | **Tự BẬT** khi ép xung, **khóa cứng BẬT** ở `2x` (`K>=47`, chống đơ/sập), mở ở `1x`, **tự TẮT** khi về gốc |
| **Bảng thông số chi tiết (Telemetry)** | Chỉ hiện MHz CPU | Chỉ hiện MHz CPU | **Thẻ 7 dòng Gốc → Đã áp dụng** (CPU, RAM LPDDR1 + trần máy + Timing, VCore, L3, DomB, DISPC, DVFS) |

---

## Ảnh Chụp Giao Diện & 12 Bảng Màu

![OverDrive — Tổng hợp giao diện & 12 bảng màu](docs/images/OverDrive_v68_Tong_Hop_Giao_Dien.png)

<details>
<summary><b>Xem riêng đủ 12 bảng màu giao diện chính (C1–C12)</b></summary>

![OverDrive — Đủ 12 bảng màu giao diện chính C1-C12](docs/images/OverDrive_v68_12_Bang_Mau.png)

</details>

---

## Cách Cài & Sử Dụng

1. Đảm bảo Nokia E72-1 (`RM-530`, firmware `091.004`) đã cài **RomPatcher+** (`patcherShadow.ldd` / `RomPatcherPlus.Driver`). *Không cần bật thêm patch `Always_Max_CPU_Speed.rmp`.*
2. Cài **`sis/OverDrive.sisx`** (v70, đã tự ký) hoặc **`sis/OverDrive.sis`** (chưa ký).
3. Mở **OverDrive**:
   - **Lần đầu cài (hoặc nâng cấp từ v68):** Chạy **Đo tự động 2 Pha (16 bước)**:
     - **Pha 1 (11 bước):** Đo thuần CPU (`597 → 700 → 802..998 MHz` ở chế độ `2x`), giữ RAM ở `300 MHz` gốc — nhảy qua hoàn toàn vùng kẹt `K=34..46` của bản cũ.
     - **Pha 2 (5 bước):** Đo độc lập RAM LPDDR1 (`PLL3` `353 → 376 → 392 → 407 → 415 MHz`) để tìm trần `maxRamM` chuẩn của riêng máy bạn mà không bao giờ kéo tụt xung CPU.
     - Nếu máy reboot khi chạm trần RAM ở Pha 2, chỉ cần mở lại app — v69 tự giữ nguyên mức CPU đã đạt (`998 MHz`) và tự hạ trần RAM xuống nấc sạch gần nhất!
   - **Các mức khuyến nghị:**
     - **`K=61` (`998 MHz`, `407 MHz` RAM, `J9C1`, `DISPC /2`):** Mức vàng dùng hằng ngày — cực mát, ổn định tuyệt đối.
     - **`K=62` (`998 MHz+`, `415 MHz` RAM, `J9C2 + NoPwd`, `DISPC /3`):** Mức tối đa chơi game (`222 MiB/s` READ).
     - **`K=63..65` (`1005 / 1024 / 1037 MHz`, màu đỏ):** 3 mức thực nghiệm vượt ngưỡng L3 `250 MHz` (có hiện tượng nháy màn hình; dành cho người thích thử nghiệm trần phần cứng).
4. **Thoát app ngay sau khi áp dụng** — toàn bộ mức xung & timing vẫn giữ nguyên. Khi chơi game xong, mở lại OverDrive bấm **Khôi phục gốc** để trả sạch `SDRC → PLL3 → DISPC → PLL0 1x → DomB /8 → VCore → tắt DVFS` về nguyên bản `597 MHz / 300 MHz` (0 shadow patch còn sót, không cần khởi động lại máy).

---

## Cơ Chế An Toàn

- **Không ghi bộ nhớ flash:** Toàn bộ thay đổi chỉ nằm trong shadow RAM và thanh ghi bay hơi. Khởi động lại máy hoặc tháo pin luôn trả về 100% nguyên bản nhà máy.
- **Khóa trần điện áp chuẩn nhà sản xuất:** `VCore` bị kẹp cứng tối đa `DAC = 12` (`1350,0 mV`) — đúng điện áp cold-boot gốc của Nokia trên IC nguồn Gazoo (`0x0D`).
- **Tự hạ tầng timing RAM nếu có lỗi (`Apply2xProfile`):** Ngay sau khi siết thanh ghi `SDRC 0xC601009C`, app chạy `VerifyRamPatternFast(256 KB)`; nếu sai dù chỉ 1 bit, tự động hạ về `J9C1` hoặc `Stock`.
- **Chống sập khi OS vào Idle ở `2x`:** Vá 2 điểm đánh thức/ngủ `2x` trong `power_resources.dll` (`0x800AE064`, `0x800AE0F4`) và khóa cứng **Giữ xung tối đa = BẬT** khi `K >= 47`.
- **Hoàn nguyên đúng thứ tự ngược (`ResetToStock`):** Khôi phục lần lượt từng thanh ghi theo chiều an toàn ngược lại và kiểm tra `cleanRom` sạch 0 patch.
- Tự chịu rủi ro khi sử dụng, không bảo hành (xem [LICENSE](LICENSE)).

---

## Lộ Trình Học Kỹ Thuật, Công Cụ Đo & Port Sang Máy Khác (E5-00 / E52 / C5-00)

Kho mã nguồn này đính kèm **trọn bộ mã nguồn các ứng dụng đo/thăm dò phần cứng thật và script dịch ngược ROM** để bất kỳ ai cũng có thể học chuẩn xác từng thanh ghi và áp dụng sang các máy Nokia dùng chung họ chip **RapuYama**:

| Thứ tự | Tài liệu / Công cụ | Nội dung học được |
|---|---|---|
| 1 | **[docs/V69_BREAKTHROUGH_AND_V68_POSTMORTEM.md](docs/V69_BREAKTHROUGH_AND_V68_POSTMORTEM.md)** | **NÊN ĐỌC ĐẦU TIÊN cho v69:** Toàn bộ kiến trúc v69 (`PLL0 2x`, `PLL3` LPDDR1, `Gazoo CBUS VCore`, `SDRC` + Erratum `1.150`, `DISPC /3`), bảng đủ `K=0..65`, so sánh v68 ↔ v69, **9 sai lầm của v68** & hướng dẫn port sang E5-00 / E52 |
| 2 | [tools/lab_probes/README.md](tools/lab_probes/README.md) | Mã nguồn & script build bộ công cụ **`E72_DeepHwProbe`**, **`E72_OcLab`** và **`re_scripts/`** đã dùng để khám phá và đo kiểm thực tế `998,4 MHz` + `415 MHz` RAM |
| 3 | [docs/TECHNICAL.md](docs/TECHNICAL.md) | Cây xung Rapido/RapuYama, thanh ghi MMIO, cầu nối kernel `CFastKernelSession`, vá DVFS 2 điểm và kiến trúc giao diện (đã kèm ghi chú đính chính v69) |
| 4 | [docs/FINDINGS.md](docs/FINDINGS.md) | Lịch sử các số đo thực tế (`v30–v68`) cùng bổ sung số liệu đột phá v69 |
| 5 | [docs/LESSONS.md](docs/LESSONS.md) | Các lỗi treo/crash thật từng gặp (`USER 23`, canh lề 16 byte shadow driver, bẫy đổi miền A, trượt khóa PLL) |
| 6 | [docs/DEVELOPER_MODE.md](docs/DEVELOPER_MODE.md) | 22 thử nghiệm phần cứng tích hợp sẵn trong Chế độ Nhà phát triển |
| 7 | [docs/BUILD.md](docs/BUILD.md) | Hướng dẫn build trên Windows (S60 FP2 SDK + GCC 15.2.0 + Perl), kiểm tra cú pháp trên PC (`hostcheck`) |
| 8 | [docs/CHANGELOG.md](docs/CHANGELOG.md) | Nhật ký kỹ thuật đầy đủ từ bản thăm dò `v1` đến `v70` |

---

## Cấu Trúc Mã Nguồn

```text
OverDrive/
├── E72Oc_build_auto_v45.bat       Script build 1 cú nhấp trên Windows (MIF / EXE / SIS / SISX)
├── group/                         bld.inf, E72Oc.mmp (UID3 0xE0A1D4C5, capability, cờ GCCE)
├── src/
│   ├── E72OcEngine.cpp            Lõi kernel v69 (PLL0 2x, CBUS VCore, PLL3, SDRC, DISPC, Đo 2 Pha)
│   ├── E72OcMainView.cpp          Giao diện vẽ tay CWindowGc (L5/L4/L1, 12 màu, thẻ 7 dòng, 3 mức đỏ)
│   ├── E72OcContainer.cpp         Giao diện Chế độ Nhà phát triển (22 thử nghiệm phần cứng)
│   ├── E72OcAppUi.cpp             Chuyển view (Chính ↔ Nhà phát triển) và xử lý phím Back
│   ├── E72OcStrData.h             Bảng chuỗi UTF-16LE 3 ngôn ngữ sinh tự động (EN / VI / ID)
│   └── E72OcPatchData.h           Dữ liệu nhúng Always_Max_CPU_Speed.rmp (tham khảo/tương thích)
├── inc/                           Header (E72OcEngine.h với TOcTelemetry, E72OcMainView.h, E72OcStrIds.h)
├── data/ & gfx/                   Tài nguyên Symbian .rss & biểu tượng SVG Tiny 1.1 (Icon 11)
├── sis/                           Mẫu đóng gói & bản cài sẵn v70 OverDrive.sis / OverDrive.sisx
├── tools/
│   ├── lab_probes/                Toàn bộ source E72_DeepHwProbe, E72_OcLab & ROM re_scripts/
│   ├── gen_strings.py             Script sinh bảng chuỗi UTF-16LE 3 ngôn ngữ
│   ├── armdis.py / scan_regs.py   Công cụ disassemble ARM & quét thanh ghi 0xC6xxxxxx
│   ├── loganalyze.py              Phân tích log nhiều phiên & phát hiện crash/reboot
│   └── hostcheck/ & hostcheck_ui/ Header Symbian giả để kiểm tra cú pháp nhanh trên PC
└── docs/                          Phân tích đột phá v69, tài liệu kỹ thuật, nhật ký & ảnh giao diện
```

---

## Cách Build, Ghi Công & Giấy Phép

- **Build:** Cần Windows, **S60 3rd Edition FP2 SDK**, **GCC 15.2.0 (`arm-none-symbianelf-g++`)** và **Perl**. Chạy thẳng **`E72Oc_build_auto_v45.bat`** hoặc xem [docs/BUILD.md](docs/BUILD.md).
- **Ghi công:** **Ngọc Sang** (Việt Nam) — tác giả; [1234bpv/SymbianOverclock](https://github.com/1234bpv/SymbianOverclock) (MIT); [IlSocio/Symbian-RomPatcherPlus](https://github.com/IlSocio/Symbian-RomPatcherPlus).
- **Giấy phép:** **MIT** (xem [LICENSE](LICENSE)).
