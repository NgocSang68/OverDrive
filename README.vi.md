# OverDrive — Ép xung CPU trực tiếp cho Nokia E72 (Symbian S60 3rd Edition FP2)

**OverDrive** (`v68` / `Version 2.6.68`) nâng xung nhịp CPU của **Nokia E72** (`RM-530`, firmware `091.004`) ngay lúc máy đang chạy mà không cần sửa hay flash ROM.

> English: see [README.md](README.md) · Tải bản cài mới nhất: [Releases (v68)](https://github.com/NgocSang68/OverDrive/releases/tag/v68)

Tác giả: **Ngọc Sang** (Việt Nam). Ý tưởng ban đầu và các bài học vá DVFS kế thừa từ [1234bpv/SymbianOverclock](https://github.com/1234bpv/SymbianOverclock) (MIT, dành cho N95 8GB / E90 dùng chip OMAP2420). Vì Nokia E72 dùng nền tảng **Nokia Rapido (`ARM1176JZF-S r0p4`)** hoàn toàn khác, toàn bộ địa chỉ thanh ghi, chữ ký ROM, bản vá kernel và số đo trong dự án này đều được dịch ngược và kiểm chứng độc lập trên máy E72 thật.

---

## Ảnh chụp giao diện thực tế (v68 — Nguyên bản 1:1 320×240, Cỡ chữ 12)

![OverDrive v68 — Tổng hợp toàn bộ 25 màn hình & đủ 12 bảng màu](docs/images/OverDrive_v68_Tong_Hop_Giao_Dien.png)

<details>
<summary><b>Xem riêng đủ 12 bảng màu ở giao diện chính (C1–C12)</b></summary>

![OverDrive v68 — Đủ 12 bảng màu giao diện chính C1-C12](docs/images/OverDrive_v68_12_Bang_Mau.png)

</details>

---

## Điểm mới & khác biệt trọng tâm so với bản đầu tiên (v44 → v68)

Ở phiên bản đầu tiên, khi đưa vào sử dụng thực tế trên nhiều máy, phát hiện ra một điểm rất quan trọng: **cùng là Nokia E72 (`RM-530`) nhưng khác lô chip nên ngưỡng chịu xung ổn định của mỗi máy khác nhau** (ví dụ có máy chạy `K=44` vẫn mượt và ổn định, nhưng máy khác chỉ giữ ổn định được tới `K=33`). Vì vậy bản mới (`v68`) tập trung vào các cải tiến và sửa lỗi sau:

- **Tự đo mức ổn định theo từng máy ngay từ lần đầu cài app:** Tự dò từng nấc tải thật để tìm trần chip riêng của máy bạn, chốt `Mức ổn định nên dùng = Mức tối đa vẫn ổn định − 1` (có thể đo lại bất cứ lúc nào).
- **Thoát app vẫn giữ nguyên mức xung đã áp dụng.**
- **Khôi phục về xung gốc (`597 MHz`) ngay trong app:** Khi không dùng nữa chỉ cần mở app bấm **Khôi phục gốc** — bản cũ trước đây bắt buộc phải khởi động lại máy.
- **Giao diện mới hoàn toàn:** 3 bố cục (`L5` mặc định, `L4`, `L1`), 12 bảng màu sáng/tối (`C2` mặc định), đổi kích cỡ chữ theo số (`10–18`, mặc định `12`), bật/tắt in đậm (mặc định tắt) với bảng cài đặt nổi trong suốt xem trước trực tiếp; đổi biểu tượng ứng dụng mới.
- **Chọn được cả các mức xung nhỏ hơn & tự nhập mức xung tùy chọn:** Không còn bị bó cứng ở vài mức cao `K=44..48` như bản đầu; chọn linh hoạt từ xung thấp hơn đến `Turbo N=5` (`800–832 MHz`), đánh dấu xanh rõ ràng **Ngưỡng ổn định** và chỉ báo đỏ khi vượt ngưỡng.
- **Thời gian ép xung nhanh hơn rất nhiều & hết nhoè màn hình:** Giảm từ ~1 phút (bản cũ) xuống chỉ còn **vài giây (~1,5 giây)** và loại bỏ hoàn toàn hiện tượng nhoè/nháy màn hình lúc đang ép xung nhờ cơ chế khóa `PLL0` nguyên tử trong kernel + đồng bộ LCD.
- **Lưu trữ sạch sẽ trong thư mục riêng (`C:\private\e0a1d4c5\`):** Gỡ app là tự xóa sạch cấu hình và dữ liệu đo, không để rác ở `C:\data\`.

---

## Chế độ "Giữ xung tối đa" (không cần bật patch trong RomPatcher+) & Khuyến nghị sử dụng

- **Tích hợp trực tiếp trong app:** Nếu muốn xung luôn được giữ cố định ở mức đã chọn, bạn **không cần chép hay bật file patch `.rmp` trong RomPatcher+** nữa — chỉ cần bật/tắt ngay mục **Giữ xung tối đa** trong OverDrive (mặc định đang **Bật**).
- **Sự khác nhau giữa Bật và Tắt:**
  - **Khi Bật:** Xung CPU luôn giữ ổn định ở đúng mức đã chọn (nhờ vá 2 điểm DVFS trực tiếp trong RAM).
  - **Khi Tắt:** Lúc không dùng gì hoặc gặp tác vụ nhẹ, máy tự hạ về xung gốc; khi gặp tác vụ nặng sẽ tự tăng lên mức đã chọn. Tuy nhiên việc xung thay đổi lên xuống liên tục dễ làm máy load chậm hoặc khựng/lag ở thời điểm chuyển xung.
- **Khuyến nghị dùng hằng ngày:** Nên để **luôn Bật** *Giữ xung tối đa* mỗi khi ép xung. **Lúc nào chơi game hoặc cần hiệu năng cao thì vào app ép xung (bật giữ xung tối đa); khi không dùng nữa chỉ cần mở app bấm Khôi phục gốc (`597 MHz`)** cho mát máy và bền pin/phần cứng.

---

## Trạng thái hỗ trợ

| Hạng mục | Tình trạng |
|---|---|
| Thiết bị mục tiêu | **Nokia E72-1 (`RM-530`, firmware `091.004`, Machine UID `0x20014DD0`)** |
| Lõi khóa `PLL0` nguyên tử + Vá DVFS 2 điểm + Tự đo theo máy + Khôi phục gốc sạch | Đã kiểm chứng trên Nokia E72 thật & trình giả lập |
| Giao diện v68 (`L5`/`L4`/`L1`, 12 màu, cỡ `10–18`, in đậm, 3 ngôn ngữ, Icon 11) | Hoàn thiện & đóng gói (`OverDrive.sis` / `.sisx`) |
| Máy / firmware khác | **Không hỗ trợ** (địa chỉ ROM và cây xung khác). Không thử trên máy khác. |

---

## Cách cài & sử dụng

1. Máy Nokia E72 (`RM-530`, fw `091.004`) cần đã cài sẵn **RomPatcher+** (để có driver kernel `patcherShadow.ldd` / `RomPatcherPlus.Driver`). *Không cần bật thêm patch `Always_Max_CPU_Speed.rmp`.*
2. Tải và cài **`OverDrive.sis`** (hoặc **`OverDrive.sisx`** tự ký) từ [Releases (v68)](https://github.com/NgocSang68/OverDrive/releases/tag/v68).
3. Mở **OverDrive**:
   - **Lần đầu mở:** Chọn ngôn ngữ → chạy **Đo tự động lần đầu**. Khi chạm trần chip máy có thể tự khởi động lại 1 lần (bình thường) — mở lại app là hoàn tất và áp dụng ngay mức an toàn `tối đa − 1`.
   - **Dùng hằng ngày:** Chọn **Áp dụng nhanh** (hoặc **Chọn mức xung** → chọn mức có sẵn / nhập mức tùy chọn → **Áp dụng**), chỉ mất ~1,5 giây.
4. Có thể **thoát app ngay** — mức xung vẫn được giữ nguyên. Khi không cần ép xung nữa, mở lại app bấm **Khôi phục gốc** để về `597 MHz` ngay lập tức mà không cần khởi động lại máy.

---

## An toàn

- **Không ghi vào bộ nhớ flash:** Mọi bản vá chỉ nằm trong shadow RAM và thanh ghi bay hơi. Khởi động lại máy hoặc tháo pin luôn trả về nguyên bản nhà sản xuất.
- **Bảo vệ khi tự đo:** Trước mỗi nấc thử, app ghi và `Flush` cờ trạng thái xuống đĩa; nếu máy reboot ở mức vượt trần, lần mở lại sẽ tự nhận diện và khóa trần an toàn.
- **Tự hạ khi trượt khóa PLL (`TryLockLevelNoLag`):** Đo lại tốc độ CPU thực sau khi khóa; nếu bị sập xung (~165 MHz), app tự động hạ lùi từng nấc (`K-1`, `K-2`…).
- **Khôi phục gốc sạch:** Hạ êm `PLL0` từng bước `-2` về `597 MHz`, ghi trả nguyên vẹn byte ROM gốc ở `SetPll`, `dvfs_hal.dll`, `dvfs_interface.ldd` và gọi `FreeShadow` giải phóng sạch cả 3 trang shadow.
- Tự chịu rủi ro khi sử dụng, không bảo hành (xem [LICENSE](LICENSE)).

---

## Cách hoạt động (Dành cho người muốn tìm hiểu & học kỹ thuật)

1. **Cây xung Nokia Rapido (`PLL0`):** Thạch anh tham chiếu `38,4 MHz`. Thanh ghi `PLL0` (`0xC6032604`, điều khiển `0xC603260C`) chạy theo công thức `f = 38,4 MHz × M / (N + 1)`. Mức DVFS đỉnh gốc là `N=8, M=140` (`597,3 MHz`). Tăng `K` đặt `M = 140 + K` (vd `K=44` → `M=184` → `785,1 MHz`). Với các mức `Turbo N=5` (`K=47..52`), `PLL0` chuyển sang `N=5, M=125..130` (`800–832 MHz`) đồng thời đổi bộ chia miền B ở `0xC6033004` từ `/8` sang `/12` để giữ ngoại vi `< 100 MHz`.
2. **Cầu nối vào Kernel (`patcherShadow.ldd` + `dvfs_interface.ldd`):** Mở kênh `RomPatcherPlus.Driver` (`ioctl 105 = WriteBytes`, `ioctl 100 = FreeShadow`) và mượn 1 trang shadow trên `dvfs_interface.ldd` (`DoControl(1)` tại `0x8011E138` kèm đoạn mã máy trợ giúp `128 byte` tại `0x8011E190`).
3. **Khóa PLL nguyên tử & chống nhoè hình (`CFastKernelSession`):** Trước khi ghi `PLL0`, giao diện `Flush()` và chờ `40 ms` (> 1 khung quét LCD `32,88 ms`), sau đó trong kernel tắt toàn bộ ngắt `IRQ + FIQ` (`cpsid if`), kiểm tra `KPllReg` khớp trạng thái mong đợi, chạy liền mạch chuỗi strobe gốc của `ecust.dll` (`KPllReg` → `0x9480` → `0xD400` → `0xD480`), mở lại `CPSR` và chờ cờ khóa `[[0xC8004390] + 0x1F0] & 8`.
4. **Vá hàm `SetPll` của hệ điều hành (`power_resources.dll`):** Dò động bằng chữ ký 4 từ tại `0x800ADEE8` và vá khối 8 từ để mỗi khi OS đặt mức đỉnh (`M == stockM`), chính hệ điều hành tự khóa vào `(targetN, targetM)` an toàn.
5. **Vá DVFS 2 điểm (`dvfs_hal.dll`):** Vá đồng thời `QuantizePerf` (`0x8011A990`) và `GetMaxPolicyPerf` (`0x8011AB44`) thành `mov r0, #100; bx lr` — giữ `HasPerfChanged` bằng `0` để CPU luôn ổn định ở mức đỉnh mà không gọi lặp `PRM::ChangeResourceState`.

---

## Lộ trình đọc & học từ repo này

Nếu bạn muốn học về **vá kernel Symbian S60, dịch ngược phần cứng ARM1176, hoặc tự vẽ giao diện Symbian không dùng Avkon list**, nên đọc theo thứ tự sau:

| Thứ tự | Tài liệu | Nội dung học được |
|---|---|---|
| 1 | [docs/TECHNICAL.md](docs/TECHNICAL.md) | Cây xung Rapido, thanh ghi MMIO, mã máy `CFastKernelSession`, vá DVFS 2 điểm, `Turbo N=5`, thu hồi shadow sạch và kiến trúc UI v68 |
| 2 | [docs/FINDINGS.md](docs/FINDINGS.md) | Số đo thực tế trên máy E72 (PMU vs vòng lặp, độ trễ DRAM cố định ~90 ns, giải đáp 192 MHz vs 600 MHz, giới hạn điện áp PMIC Gazoo) |
| 3 | [docs/LESSONS.md](docs/LESSONS.md) | Tổng hợp các lỗi thật từng gặp (`USER 23`, canh lề 16 byte của shadow driver, treo khi đổi bộ chia SDRAM miền A, trượt khóa PLL) để tránh lặp lại |
| 4 | [docs/DEVELOPER_MODE.md](docs/DEVELOPER_MODE.md) | Chi tiết 22 thử nghiệm phần cứng, ghi nền DVFS, kiểm tra ổn định kéo dài và chế độ Cứu hộ |
| 5 | [docs/BUILD.md](docs/BUILD.md) | Hướng dẫn build đầy đủ (SDK S60 FP2 + GCC 15.2.0 + Perl), kiểm tra cú pháp trên PC (`hostcheck`), sinh chuỗi UTF-16LE và bộ tool disassemble ARM |
| 6 | [docs/CHANGELOG.md](docs/CHANGELOG.md) | Nhật ký phát triển đầy đủ từ bản thăm dò `v1` đến `v68` |

---

## Cấu trúc mã nguồn

```text
OverDrive/
├── E72Oc_build_auto_v45.bat   Script build 1 cú nhấp trên Windows (tạo MIF/EXE/SIS/SISX)
├── group/                     bld.inf, E72Oc.mmp (UID3 0xE0A1D4C5, capability, cờ GCCE)
├── src/
│   ├── E72OcEngine.cpp        Lõi cầu nối kernel, khóa PLL0 nguyên tử, vá DVFS, tự đo & 22 thử nghiệm
│   ├── E72OcMainView.cpp      Giao diện vẽ tay CWindowGc (L5/L4/L1, 12 màu, cài đặt nổi xem trước)
│   ├── E72OcContainer.cpp     Giao diện Chế độ Nhà phát triển (bảng chẩn đoán từ v42)
│   ├── E72OcAppUi.cpp         Chuyển view (Chính ↔ Nhà phát triển) và xử lý phím Back
│   ├── E72OcStrData.h         Bảng chuỗi UTF-16LE 3 ngôn ngữ sinh tự động (EN / VI / ID)
│   └── E72OcPatchData.h       Dữ liệu nhúng Always_Max_CPU_Speed.rmp (tham khảo / tương thích)
├── inc/                       Header tương ứng và mã chuỗi (E72OcStrIds.h)
├── data/                      Tài nguyên Symbian .rss và cấu hình icon
├── gfx/E72Oc_icon.svg         Nguồn biểu tượng SVG Tiny 1.1 (Icon 11)
├── sis/                       Mẫu đóng gói (E72Oc_template.pkg) & bản cài .sis / .sisx
├── patch/                     File Always_Max_CPU_Speed.rmp rời (không còn bắt buộc từ v45+)
├── tools/
│   ├── gen_strings.py         Script sinh bảng chuỗi UTF-16LE 3 ngôn ngữ
│   ├── armdis.py              Công cụ disassemble ARM theo offset file (Capstone)
│   ├── scan_regs.py           Công cụ quét hằng số thanh ghi 0xC6xxxxxx trong ROM
│   ├── loganalyze.py          Phân tích e72oc_log.txt nhiều phiên và phát hiện treo/reboot
│   └── hostcheck/             Header Symbian giả để kiểm tra cú pháp nhanh trên PC
└── docs/                      Tài liệu kỹ thuật chi tiết & ảnh chụp giao diện (docs/images/)
```

*Tên nội bộ vẫn giữ tiền tố `E72Oc` từ giai đoạn thăm dò ban đầu; tên ứng dụng, biểu tượng và gói cài đặt là **OverDrive**.*

---

## Cách Build

Cần Windows, **S60 3rd Edition FP2 SDK**, **GCC 15.2.0 (`arm-none-symbianelf-g++`)** và **Perl**. Chạy thẳng **`E72Oc_build_auto_v45.bat`** hoặc xem hướng dẫn từng bước và bộ công cụ trên PC tại [docs/BUILD.md](docs/BUILD.md).

---

## Ghi công

- **Ngọc Sang** (Việt Nam) — tác giả, dịch ngược, phát triển lõi ép xung, giao diện và kiểm thử trên Nokia E72.
- [1234bpv/SymbianOverclock](https://github.com/1234bpv/SymbianOverclock) — ý tưởng gốc và các bài học nền tảng về vá DVFS trên máy OMAP2420 (MIT).
- [IlSocio/Symbian-RomPatcherPlus](https://github.com/IlSocio/Symbian-RomPatcherPlus) — RomPatcher+ và driver kernel `patcherShadow.ldd`.

## Giấy phép

MIT. Xem [LICENSE](LICENSE).
