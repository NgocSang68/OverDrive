# Lịch sử các bản (v1 → v70)

Mã nguồn các bản cũ nằm trong thư mục `archive/`. Mỗi mục ghi: thay đổi, kết quả đo thật trên máy (nếu có)
và lỗi gặp phải. Tên "E72Oc" là tên nội bộ từ thời dự án còn là bản thăm dò cho E72.

## Bảng tóm tắt

| Bản | Nội dung chính | Kết quả thật |
|---|---|---|
| v1–v13 | Giai đoạn 1: thăm dò (HAL, quét ROM, DVFS, đọc thanh ghi) | Xác nhận driver, thân hàm 0x8011E138, whitelist thanh ghi; nhiều lỗi compile/link/crash |
| v14–v16 | Giai đoạn 3: quét K tự động; lớp an toàn | Lần đầu **reboot thật** 2/2; tìm ra lỗi mặt nạ PLL và race |
| v17–v19 | Loại giả thuyết shadow, đổi sang `patcherShadow.ldd`, log từng bước | Khoanh vùng lệnh gây treo |
| v20–v22 | Quét mạnh, nhớ mức treo, vá SetPll (địa chỉ v21 sai, v22 tự tìm bằng chữ ký) | Tìm ra `0x800ADEE8` |
| v23–v24 | Sửa mặt nạ PLL 16 bit, chờ ổn định, phục hồi; sửa link E32Main | Quét chạy được |
| v25 | Sửa quét bị cắt sớm, trần K lên 56, đo RAM, file state2 | K=44 ổn định, K=48 rớt, OC còn sau khi thoát app |
| v26 | Xung cố định (`e72oc_fixed.txt`) | OK |
| v27 | Giao diện chọn mức | OK (lộ bug trần tụt) |
| v28 | Ghi nền, bài đo giống game, đọc cây xung | Lộ DVFS chen ngang và bug trần tụt |
| v29 | Sửa trần tụt, ramp thử lại | Vẫn treo thật (race hạ xung) |
| v30 | Ramp đọc lại PLL, không hạ tay, đo gốc xác nhận, kiểm tra ổn định | **K=44 sạch: 0 lỗi/120 s, RAM +13 %, blit +20 %, pixel +14 %** |
| v31 | Tự động toàn bộ, hiển thị PLL thật, Exit fallback | Build lỗi (`ProcessCommandL`) |
| v32 | Thử tăng bus (opt-in), sửa Exit | Build lỗi (`PllKHz`, `KBaseM`) |
| v33 | Sửa 2 lỗi build, thêm hostcheck | Build + chạy được: K=44,45,46 ổn; K=47 sập; thử bus → reboot |
| v34 | Bộ 12 thử nghiệm (log riêng, sổ nhật ký chống treo), giữ sáng màn hình | Chạy được; lộ lỗi ghi 16 byte |
| v35 | Sửa mã kernel 16 byte (CP15/PMU), tự kiểm tra, soak K=45/46 | Chạy được; CP15/PMU đọc được |
| v36 | Guard 3004, thử nghiệm 16–19 | Chạy được; K≥47 sập ngẫu nhiên |
| v37 | Khóa PLL lại khi chậm, menu K=45…48 | Khóa lại KHÔNG cứu được sập |
| v38 | Hạ ngay về K=44 khi sập, Cứu hộ | Hạ về cứu được 46/46 |
| v39 | Ghi nền có N/M/nguồn CPU, Boost (thread nền) | Chạy được |
| v40 | Đo giữ xung 4 phút (kiểm chứng patch `.rmp`) | App đứng hình khi đo |
| v41 | Đồng hồ nổi góc phải | Bị game che, Home không ra được |
| v42 | Luồng đo riêng, đếm ngược trong app | **Test OK** |
| v43 | Giao diện mới OverDrive, 3 ngôn ngữ, hướng dẫn, patch tự giải nén | Test trên máy: chạy, có 7 điểm cần sửa |
| **v44** | **Sửa theo test v43: Back, dịch menu nhà phát triển, hướng dẫn theo mục, MHz, tiến trình, cỡ chữ** | Đã chạy trên máy; lộ lỗi chờ lâu, nhoè hình, sập sau tải nặng, thiếu đo K theo máy & Reset |
| **v45** | **Khóa PLL nguyên tử ~1,5s (hết nhoè/sập), vá DVFS 2 điểm, tự đo K lần đầu + lưu K tự nhập (1..52), chọn nhiều lần & Reset 100% về gốc 597 MHz, UI đệm kép cuộn toàn diện + icon mới** | Đã test trên máy: cần khử răng cưa nét chữ, thêm Turbo N=5 ép >800 MHz, bắt buộc cuộn đọc + đo cả xung gốc |
| **v46** | **Tên app đa ngôn ngữ (`Ép Xung` / `Overclock` / `Pacu CPU`) + icon chip mới, chữ khử răng cưa `EAntiAliasedGlyphBitmap` 24-bit, bắt buộc cuộn đọc & đo cả xung gốc từng máy, cố ép `Turbo N=5` (`800–832 MHz`) giữ xung nếu không lag, bỏ `.rmp` dư thừa** | Đã test trên máy: cần gọn giao diện, đổi màu đỡ trùng, chạy chữ ngang & lưu vùng riêng |
| **v47** | **Tên `Ép Xung_NS`, mặc định English + chữ Gọn, lưu vùng riêng `C:\private\e0a1d4c5\` (xoá app tự mất sạch), phối màu phân tầng không trùng màu, tiêu đề chữ nhỏ hết cắt nét, menu 1 dòng gọn, `Chọn mức xung` có chữ chạy ngang + chi tiết tự cuộn dọc, thiết kế lại màn hình Nhập K 2 cột & icon phản lực HUD viễn tưởng mới** | Biên dịch sạch + kiểm thử máy ảo cô lập |
| **v48** | **Bản 2.3: mở lần đầu chọn ngôn ngữ trước (`English` / `Vietnamese` / `Indonesia`), giao diện tông sáng tách màu tuyệt đối, tên ngoài Menu không kèm `_NS` (`Ép Xung` / `Overclock` / `Pacu CPU`) & trong app đổi theo ngôn ngữ có `_NS`, xoá sạch giải thích bản cũ/`.rmp`, rút gọn lưu ý đo lần đầu (đưa cảnh báo khởi động lại lên đầu trang thấy ngay), cảnh báo đỏ dễ khởi động lại ở mức cao & icon huy hiệu kim loại đỏ chuẩn Nokia S60v3** | Biên dịch sạch + kiểm thử máy ảo cô lập 0 lỗi |
| **v49** | **Bản 2.4 (`OverDrive`): khôi phục tên gốc tiếng Anh `OverDrive`, đổi icon sang huy hiệu kim loại Titan & mặt kính xanh Sapphire (bỏ màu đỏ), thiết kế lại bảng màu Slate-Glass dịu mắt với thanh trên/dưới là lớp phủ kính mờ trong suốt cùng tông, khử răng cưa `4x4` subpixel cho vòng tròn `1..9` / góc bo / mũi tên, căn tâm số `1..9` chính xác từng pixel, bỏ dấu `+` trước Nhập K tuỳ chọn & căn thẳng hàng toàn bộ bố cục** | Biên dịch sạch + kiểm thử máy ảo cô lập 0 lỗi |
| **v50** | **Bản 2.5 (`OverDrive`): thêm 6 chủ đề màu giao diện cho người dùng tự chọn (mặc định `Xanh nước biển nhạt`), đổi hình icon sang khung vuông bo tròn Titan + mặt kính xanh Sapphire & mũi tên đôi `»»` (giữ nguyên tông màu Sapphire), cập nhật câu giải thích `Giữ xung tối đa liên tục` (`Bật` / `Tắt`) rõ ràng đúng trọng tâm** | Biên dịch sạch + kiểm thử máy ảo cô lập 0 lỗi |
| **v51** | **Bản 2.6 (`OverDrive`): chuyển sang giao diện tách đôi `Mẫu B3-1` (khung trái đồng hồ vòng cung 3 màu Xanh Lá – Vàng – Đỏ, khung phải danh sách phẳng sạch), ngoài Menu chính dùng STT vuông bo góc `1..9`, trong `Chọn mức xung` & `Đo lại ổn định` dùng chấm tròn `●` đồng đều, bỏ sạch dấu ngoặc đơn `( )` & bỏ thông tin RAM, lược bỏ mục `Giữ xung tối đa` trùng lặp trong `Màu & Ngôn ngữ`, đổi sang `Icon 11` (Chip CPU 3D + Đồng hồ tốc độ góc phải)** | Biên dịch sạch + kiểm thử máy ảo cô lập 0 lỗi |
| **v52** | **Bản 2.6.52 (`OverDrive`): kim đồng hồ mũi tên hướng tâm `K1` viền tương phản cao; vách ngăn đổi màu `N3` 3 ô phân vách (bỏ sạch dấu chấm tròn ngăn cách); 12 bảng màu `C1..C12` (mặc định `C11` Đêm xanh kỹ thuật); 3 bố cục `L5` (mặc định đồng hồ vạch chia), `L4` (thanh ngang đỉnh), `L1` (cột đôi chuẩn); cỡ chữ số `10..18` + In đậm (mặc định `12 Bật`); bảng cài đặt nổi trong suốt xem trước trực tiếp trên giao diện thật; mục 5 đổi thành `Đo lại mức ổn định`; chuẩn nhãn `K=XX`; luật đo áp dụng ngay `Mức ổn định nên dùng = mức tối đa − 1` cùng 2 dòng thông báo căn giữa & bảng 3 hàng mới** | Biên dịch sạch + kiểm thử máy ảo cô lập 0 lỗi |
| **v68** | **Bản 2.6.68 (`OverDrive`): mức xung tối đa vẫn ổn định đổi sang nhãn xanh `Ngưỡng ổn định` (không còn báo đỏ `Vượt mức ổn định`); màn hình *Chi tiết* tách riêng 2 dòng `Bật` / `Tắt` dễ đọc; màn hình sau khi *Áp dụng ngay* hiển thị hộp 2 dòng căn giữa `"Đã áp dụng xong! Có thể thoát app ngay"` / `"Mức xung đã áp dụng vẫn được giữ khi thoát app"`; đổi mặc định sang màu `C2` (*Trắng sứ tinh khôi*), cỡ chữ `12`, in đậm `Tắt` (tự động cập nhật mặc định khi nâng cấp từ bản cũ)** | Biên dịch sạch + kiểm thử máy ảo cô lập 0 lỗi |

## Chi tiết

### v1 – v13: thăm dò (Giai đoạn 1)
Mục tiêu: biết E72 có ép xung được không và bằng đường nào. Làm các việc chỉ đọc: HAL, quét ROM XIP,
đo DVFS, đọc thanh ghi qua bản vá thân hàm `DoControl(1)` của `dvfs_interface.ldd`. Xác nhận máy là nền
tảng Rapido (không phải OMAP2420), driver `patcher*.ldd` của RomPatcher+ dùng được, địa chỉ 0x8011E138.
Lỗi đã gặp và bài học xem [LESSONS.md](LESSONS.md) (lỗi `ProtServ`, link `bafl.lib`, panic USER 23 do tràn
descriptor, sai chữ ký `User::IsRomAddress`, app chớp rồi thoát do khởi động nặng…).

### v14 – v16: ghi PLL lần đầu
Quét K tự động. Lần đầu máy **reboot thật** 2/2 lần ở K=2. Chẩn đoán: `DoSetPll` ghi mù thay cả các bit
khác; v15 đọc PLL hiện tại trước khi ghi. v16 thêm `FreeShadow()` phòng ngừa; reboot lần 3 lại xảy ra sớm
hơn, ở bước áp bản vá shadow đầu tiên, không liên quan sửa lỗi trước.

### v17 – v19: driver
v17 chứng minh ghi NO-OP (y nguyên 8 từ gốc) cũng treo máy, tức vấn đề nằm ở hành động xin shadow lần đầu
trong phiên. Người dùng gửi RomPatcher+ 3.1 Plus có ba driver `patcher.ldd`, `patcherShadow.ldd`,
`patcherS3.ldd` cùng đăng ký `RomPatcherPlus.Driver`. v18 đổi sang **`patcherShadow.ldd`** (bản đã sửa lỗi
"patch trang shadow liền kề" và "giải phóng shadow khi gỡ patch"): qua hết 21 thanh ghi và tới được lần
ghi PLL đầu. v19 thêm log sau từng lệnh trong bốn lệnh ghi và tăng chờ giữa các lệnh lên 20 ms: 5/5 lần
chạy sạch.

### v20 – v22: quét và vá SetPll
v20 quét K=2…40 leo dần; reboot ở K=10 khi PLL khóa lại. v21 nhớ mức treo qua reboot (file state), làm
nóng CPU trước khi quét, và **vá `SetPll` của OS** để giữ xung; nhưng địa chỉ patch (0x800AE160) sai nên
bị hủy ngay. v22 tìm `SetPll` bằng chữ ký 4 từ trong vùng 0x800AB800–0x800AF900, ra đúng **0x800ADEE8**.
Công thức đổi địa chỉ `power_resources.dll`: địa chỉ = file offset + 0x800AB878 − 0x7C.

### v23 – v24
v23 sửa mặt nạ PLL (v22 dùng `~0x7FF` chỉ xóa 11 bit trong khi N+M là 16 bit, ghi ra M=206 không khóa);
thêm từ chối ghi khi PLL lạ, chờ ổn định, giữ CPU 100 % lúc chờ, phục hồi về gốc, trần K chỉ tính khi
treo 2 lần cùng K ("strike"). v24 sửa `undefined reference to E32Main()` do `E72OcApp.cpp` rỗng 0 byte.

### v25
Đo lại 3 đợt, lấy mẫu cao nhất ≥92 %, không ghi trần khi chỉ là nhiễu; file `e72oc_state2.txt`; quét tới
K=56; đo RAM MB/s. Kết quả: K≤44 ổn (783…810 MHz theo vòng đo), K=48 rớt 3/3, OC còn sau khi thoát app.

### v26 – v27
v26: `e72oc_fixed.txt` ép K cố định (0 = xung gốc để so A/B). v27: **menu chọn mức** (quét, gốc, K=8…42,
MAX) trong app, chỉ chạy một lần mỗi lần mở app.

### v28 – v29
v28: ghi nền 60 s, bài đo giống game (blit + trộn điểm), đọc cây xung. Lộ ra OS DVFS chen vào lúc ramp
(PLL chuyển N=6 M=82), ramp từ chối đúng nhưng cờ "đang thử" không xóa nên trần tụt 44→43→42 (bug).
v29: từ chối ramp không còn bị tính là treo, ramp thử lại tối đa 6 lần; nhưng vẫn có 4 lần log đứt giữa
chừng = treo thật do ramp tay **hạ** xung (ghi M=162 khi PLL đang M=184).

### v30
Ramp đọc lại PLL trước mỗi bước, **không hạ xung bằng tay**; đo gốc chỉ tính khi PLL xác nhận N=8 M=140;
thêm kiểm tra ổn định 120 s (ALU LCG tiến/lùi nghịch đảo mod 2³² + RAM 512 KB mẫu xorshift). Kết quả:
K=44 sạch, RAM +13 %, blit +20 %, pixel +14 %, 8574 vòng 0 lỗi.

### v31 – v33
v31: "Tự động toàn bộ" (tìm K tối đa), hiển thị PLL thật, phím Exit dự phòng. Build lỗi
`CEikAppUi::ProcessCommandL is protected`. v32: thoát bằng `static_cast<CAknAppUi*>(...)->Exit()`; thử
tăng bus (opt-in); build lỗi `PllKHz`/`KBaseM` dùng trước khi khai báo (make dừng ở lỗi đầu tiên nên
lỗi trong Engine bị che bởi Container). v33: sửa cả hai, thêm `tools/hostcheck`. Chạy được: K=44/45/46
ổn, **K=47 sập**, thử tăng bus (A /4→/3) → màn hình đen và reboot.

### v34 – v36: bộ thử nghiệm
v34: 12 thử nghiệm mỗi cái một log riêng (`e72oc_expNN.txt`), sổ trạng thái chống treo, giữ sáng màn hình
(`KeepAwakeImpl`), bài đo RAM/độ trễ/blit/pixel/nhánh, đọc CP15/PMU, lưới (N,M), bộ chia 3004. Lộ lỗi:
**patcher chỉ ghi theo khối 16 byte** nên mã kernel 8 byte không chạy, MIDR/SCTLR/CCNT đọc ra 0, thử nghiệm
ghi ACTLR ghi đè 0x7 lên toàn bộ → treo máy. v35: `ExecOnce` đếm 16 byte, tự kiểm tra `CheckExec`, giữ
nguyên các bit khác, thêm soak K=45/46 90 s. Phát hiện CPU là ARM1176 và các tối ưu CP15 đã bật. v36:
guard 3004 (A=/4, B=/8 hoặc /12 trước mọi thử nghiệm đổi PLL), thử nghiệm 16–19 (K=47 với B/8 và B/12,
lưới PLL cao, soak K=48, quét K 44…56). Phát hiện K≥47 sập ngẫu nhiên.

### v37 – v38: cố cứu K cao
v37: khóa lại PLL khi đo chậm, menu chính thêm K=45, 46, 47, 48 (47/48 ép qua trần an toàn). Kết quả: khóa
lại **không cứu được**; v37 lại để máy ở M cao khi sập nên người dùng thấy "K=48 lag + nhiễu hình". v38:
`DropToK44`/`VerifyLockOrDrop` (sập thì hạ NGAY về M=184), mục **Cứu hộ**, loại thử nghiệm đã xong.

### v39 – v42: giữ xung
v39: ghi nền ghi N, M, nguồn CPU (60/180 s), Boost (thread nền ưu tiên cao). v40: "Đo giữ xung 4 phút"
(60 s để yên + 3 phút chơi game, kết luận TỐT/KHÁ/KÉM) để kiểm chứng patch `.rmp`. Lỗi: phép đo chạy đồng
bộ trong luồng giao diện nên app đứng hình. v41: đồng hồ nổi bằng cửa sổ riêng, nhưng game che mất. v42:
**luồng đo riêng** + đếm ngược ngay trong app; đồng hồ nổi chuyển thành mục tùy chọn. Test OK.

### v43: OverDrive
Thiết kế lại giao diện cho người dùng thường, đổi tên **OverDrive**, thiết kế lại icon.
- Menu chính 5 mục: Chọn xung, Ngôn ngữ, Hướng dẫn, Giới thiệu, Dành cho nhà phát triển (toàn bộ giao
  diện thử nghiệm cũ chuyển vào mục này).
- Chọn xung K=44…48 kèm MHz, mặc định lưu được, chú thích độ ổn định, nói rõ hiệu năng gần như không đổi.
- 3 ngôn ngữ (English mặc định, Việt có dấu, Indonesia), bố cục 320×240 và 240×320.
- Patch `Always_Max_CPU_Speed.rmp` tự giải nén vào `C:\patches` (và `E:\patches` nếu có).
- Engine không đổi logic, chỉ thêm `GetApplyResult`, `RunLocked`, `SetRunLock`.
- Chưa xác nhận trên máy: icon `.mif`, glyph tiếng Việt, bố cục thật.

### v44: sửa theo thử nghiệm v43 trên máy thật
- **Back (phím mềm phải):** không chặn Back sau khi áp dụng xung, giảm thời gian chống bấm đôi 350 → 150 ms.
  Nguyên nhân gốc chưa tái hiện được; nếu còn lỗi cần biết lỗi ở màn hình nào.
- **Menu Dành cho nhà phát triển** theo ngôn ngữ đã chọn (cả tên 22 thử nghiệm). Các dòng kết quả do engine
  sinh ra khi chạy thử nghiệm vẫn giữ tiếng Việt không dấu.
- **Hướng dẫn** thành danh sách 6 mục xếp theo mức cần dùng (bắt đầu nhanh, chọn mức nào, bật hay tắt patch,
  sau khi áp dụng/khởi động lại, sự cố, vì sao tăng ít), bấm vào mới hiện. Sửa lại: **không cần cài hay bật patch
  trước**; patch tắt thì xung chỉ lên max khi chơi game/cảnh nặng, patch bật thì máy luôn ở max.
- **Chọn xung** chỉ hiện MHz (bỏ `K=`). Mô tả đầy đủ chuyển sang trang chi tiết cuộn được (bấm OK), có phần
  "Trước khi áp dụng" nói rõ không cần bật/tắt patch trước.
- **Áp dụng xung**: thanh tiến trình + phần trăm (theo thời gian, tối đa 99% đến khi xong; engine gọi
  `SetProgressCb` khoảng 4 lần/giây). Xong thì gợi ý bật/tắt patch trong RomPatcher+; thất bại thì gợi ý
  khởi động lại máy.
- **Cỡ chữ** 5 mức (76/88/100/114/128% font hệ thống), mặc định nhỏ nhất, chỉnh ở mục Ngôn ngữ & cỡ chữ,
  lưu trong `e72oc_ui.txt` (cột thứ 3).
- Chưa xác nhận trên máy: `GetNearestFontInTwips` với font co giãn, bố cục các cỡ chữ lớn, độ tin cậy Back.

### v44b: sửa tiếp sau lần test thứ hai
- Back vẫn chết sau v44. Thêm đường nhận phím Back thứ 3 (sự kiện nhấn xuống và `iCode`), thêm nhận lệnh
  Cancel/Close/Done như Back, và **ghi log mọi phím và lệnh nhận được** (`Key:` / `Cmd:` trong `e72oc_log.txt`)
  để lần test sau biết phím mềm phải có tới được app hay không.
- Màn hình kết quả: icon nhỏ lại (38 → 24 px), dòng "muốn chọn mức khác phải thoát và mở lại app" lên đầu.
- Màn hình kết quả: icon nằm cùng dòng với số MHz; câu "Muốn xung luôn ở mức max?" lên ngay dưới, thấy được mà
  không cần cuộn. Mô tả patch tách riêng dòng Bật patch / Không bật patch; sửa câu "(hoặc tắt lại)" thành
  "nếu đang bật sẵn thì tắt đi rồi bật lại" (cả 3 ngôn ngữ).
- Script build chỉ còn xuất `sis/OverDrive.sisx` (bỏ `E72Oc.sis` / `E72Oc.sisx` thừa).
- Kết quả: "Xong! 789 MHz (+31%)" cùng một dòng với icon; "muốn chọn mức khác" nằm trên, câu "muốn xung luôn ở mức max?" màu đỏ ngay dưới.
- **Không ghi log khi dùng bình thường** (nhẹ máy): `E72OcEngine::SetLogEnabled`, mặc định tắt, chỉ bật khi vào
  *Dành cho nhà phát triển* (`e72oc_log.txt` và log thử nghiệm chỉ có ở chế độ này). Bỏ log phím/lệnh thêm ở v44b.
- Script build: quay lại cách ký đã chạy tốt (ký ra `E72Oc.sisx`, copy thành `OverDrive.sisx`, rồi mới xóa file
  trung gian). Cách ký thẳng ra `OverDrive.sisx` ở bản trước làm file chỉ còn 1 KB.
- Script build: in kích thước `.sis`/`.sisx` bằng byte, báo lỗi nếu `.sisx` < 50000 byte và giữ file trung gian (Explorer hay hiện sai kích thước 1 KB cho file vừa tạo, cần F5).
- Script build: file trung gian đặt tên `OverDrive.sis` (không còn `E72Oc.sis`). Kích thước thật của `OverDrive.sisx` ~101 KB; cột Size của Explorer hiện sai "1 KB" cho file vừa tạo.
- Script build: ký ra `OverDrive_tmp.sisx` rồi COPY thành `OverDrive.sisx` (file ký trực tiếp bị Explorer hiện sai 1 KB), in `dir` để thấy kích thước thật.
- Script build: thêm bản sao `out\OverDrive.sisx`, `out\OverDrive_sisx.bin`, `out\OverDrive_sisx.zip` và kiểm tra lại kích thước sau 5 giây (phát hiện file bị đổi sau khi tạo).
- Script build: file để cài là `sis\OverDrive.sis` (giữ lại, không xóa); `.sisx` chỉ là bản phụ vì ký bằng khóa tự tạo trên máy người dùng cho ra file lỗi 1 KB. Bỏ thư mục `out\`.
- Bỏ script build tự động (`E72Oc_build_auto_*.bat`): `docs/BUILD.md` mô tả build thủ công. Giữ `my.key`/`my.cer` trong repo (khóa tự ký, vứt đi được).

### v45 (Version 2.0): nâng cấp toàn diện nhân khóa xung, patch DVFS, tự đo K theo máy, Reset không cần tắt máy & giao diện đệm kép
- **Đánh giá giới hạn ép xung qua dịch ngược ROM (`power_resources.dll`, `karap.dll`, `dvfs_hal.dll`, `core.fpsx`):**
  - CPU `ARM1176JZF-S r0p4` đã bật sẵn toàn bộ cache L1/L2 (~256 KB), branch prediction và return stack (`SCTLR=0x30e5387d`, `ACTLR=0x90000047`).
  - Điện áp lõi VCore (PMIC Gazoo) do bootloader CMT hiệu chuẩn cố định 2 mức (`normal`/`lowfreq`), Symbian không có MMIO tăng thêm áp.
  - Bus RAM là miền A (`0xC6033004` bit `7:6`, `/4`) lấy trực tiếp từ `PLL0 / 4` (`EClockSdram` chỉ là cờ phần mềm `DPowerSwClock`). Tăng `K` đã đồng thời ép xung Bus RAM từ `149,3 MHz` lên `196,3 MHz` ở `K=44` (sát trần `200 MHz` của LPDDR). Cho phép nhập `K` tuỳ chọn tới `52` (`819 MHz`, Bus RAM `205 MHz`) cho máy chip tốt kèm kiểm chứng tốc độ thật & tự hạ an toàn.
- **Sửa triệt để `Always_Max_CPU_Speed.rmp` (vá 2 điểm) & tích hợp khóa DVFS trực tiếp:**
  - Dịch ngược `dvfs_hal.dll` phát hiện `UpdatePerformance` (`0x8011AD70`) gọi `QuantizePerf` (`0x8011A990`) ghi `iQuantized`, rồi kiểm tra `HasPerfChanged` (`0x8011ACB8`) *trước* khi gọi `GetMaxPolicyPerf` (`0x8011AB44`). Bản v40–v44 chỉ vá `0x8011AB44` khiến `iQuantized` tụt về `32`/`75` lúc rảnh, lệch với `iLastSetPerf=100` và gây dội lệnh kernel `SetPerfLevel(100)` ở mọi tick DVFS.
  - Bản v45 vá **cả 2 hàm** (`0x8011A990` và `0x8011AB44`) thành `mov r0, #100; bx lr` (0 dội ngắt kernel), sửa `EnsurePatchFile` dùng `RFile::Replace` để tự cập nhật đè bản `.rmp` cũ trong `C:\patches\` / `E:\patches\`, đồng thời tích hợp sẵn công tắc **Giữ xung tối đa liên tục: BẬT / TỰ ĐỘNG** ngay trong OverDrive.
- **Triệt tiêu 4 lỗi lúc Áp dụng (chờ lâu ~50s, nhoè màn hình, chậm hơn ban đầu, tự khởi động lại sau tải nặng):**
  - Thêm `CFastKernelSession` (ghép `KFastBody[8]` tại `0x8011E138` và `KFastHelper[32]` = 128 byte tại `0x8011E190..0x8011E20F`): thực thi toàn bộ chuỗi 4 ghi `KPllReg -> 0x9480 -> 0xD400 -> 0xD480` nguyên tử trong kernel với `IRQ+FIQ` bị che (`cpsid if`) giống hệt hàm ROM `SetPllDirect` (`0x800ADEC0`), mở trang shadow đúng 1 lần, không cấp phát buffer 1,5 MB và chờ đủ 40 ms (> 1 chu kỳ VSYNC 32,88 ms của LCD E72) trước khi chạm `PLL0` -> áp dụng chỉ ~1,5 giây, không bao giờ nhoè hình hay sập RAM phân mảnh.
  - Khóa `dvfs_hal` ở 100% *trước* khi ramp từng bước +2 và chỉ vá `SetPll` *sau* khi đã kiểm chứng MHz thực qua bộ đếm thời gian độc lập (`VerifyClockQuick`) cho mọi mức `K` -> chấm dứt hoàn toàn lỗi nhảy xung lạnh gây sập về ~165 MHz làm máy chậm hơn ban đầu.
- **Đo tự động lần đầu (`RunCalibration`) + Mức lân cận + Tự nhập & Lưu lịch sử `K` (`1..52`):**
  - Mở lần đầu tự thông báo và đo dải `K=16..48` kèm lưu dấu `C:\data\e72oc_calib.txt` trước mỗi bước (nếu chạm trần tự khởi động lại, mở lại app tự khôi phục chốt mức ổn định ngay). Từ lần mở sau chỉ đọc lại, không đo lại (vẫn có mục "Đo lại mức K" trong menu).
  - Tự sinh dải mức lân cận thấp hơn và cao hơn quanh mức chuẩn (tới `802 MHz`, `K=48`) và cho phép nhập số `K` tuỳ chọn (`1..52`, hỗ trợ cả cụm phím số QWERTY E72 lẫn D-pad), lưu vĩnh viễn vào `C:\data\e72oc_customk.txt`.
- **Reset 100% về mặc định gốc (597 MHz) không cần khởi động lại & Đổi mức nhiều lần:**
  - Dịch ngược `patcherShadow.ldd` xác nhận đóng kênh `Close()` không làm mất trang shadow đã cấp phát. `CFastKernelSession` đóng kênh sạch sau mỗi lần gọi, bỏ hẳn khóa `gRunLock`, cho phép đổi mức bao nhiêu lần tuỳ ý và thêm chức năng **Khôi phục mặc định gốc (Reset)** trả `PLL0=597 MHz` + gỡ toàn bộ patch + `FreeShadow` + kiểm tra khớp byte ROM gốc 100%.
- **Thiết kế lại giao diện toàn màn hình (`CFbsBitmap` 16-bit), cỡ chữ rõ nét, cuộn dọc toàn diện & Icon SVG mới:**
  - Ẩn `StatusPane`/`Cba` ở màn hình chính để dùng trọn `320×240` / `240×320` (khôi phục lại khi vào chế độ Nhà phát triển), sửa triệt để phím mềm Phải (`Back`/`Exit`).
  - Mặc định cỡ chữ Chuẩn (`16/14/13 px`, 5 nấc tuỳ chỉnh), mọi màn hình tràn đều cuộn lên xuống kèm thanh cuộn, thông tin quan trọng nhất đặt trong hộp màu nổi bật ngay đầu trang. Thiết kế lại `gfx/E72Oc_icon.svg` sắc nét và khôi phục `E72Oc_build_auto_v45.bat` hỗ trợ tự đồng bộ ổ đĩa khi build.


### v46 – v48 (Version 2.1 → 2.3): hoàn thiện sản phẩm `Ép Xung_NS`
- **v46 (Version 2.1):** Khử răng cưa nét chữ `EAntiAliasedGlyphBitmap` trên đệm 24-bit `EColor16MU`; bắt buộc cuộn đọc trước khi đo lần đầu & đo luôn xung gốc từng máy; thêm chế độ cố ép `Turbo N=5` (`800–832 MHz`, thử khóa 4 lần, giữ xung nếu không lag); bỏ hẳn file `.rmp` rời vì đã tích hợp sẵn trong ứng dụng.
- **v47 (Version 2.2):** Đổi tên gói thành **`Ép Xung_NS`**, mặc định cỡ chữ `Gọn`, lưu toàn bộ cấu hình vào vùng riêng `C:\private\e0a1d4c5\` kèm cờ `FILENULL` (`FN`) để xoá app tự mất sạch dữ liệu đo; thu nhỏ chữ thanh tiêu đề (`gFh`), rút gọn Menu chính 1 dòng, thêm chữ chạy ngang (`PutTextMarquee`) + khung chi tiết tự cuộn dọc và bảng Nhập K 2 cột.
- **v48 (Version 2.3):**
  - Mở lần đầu hiện màn hình **Chọn ngôn ngữ** trước tiên (`English` / `Vietnamese` / `Indonesia` — ghi đúng `Vietnamese`), sau đó mới sang màn hình đọc lưu ý để bắt đầu đo.
  - Thiết kế lại **bảng màu tông sáng** (`#EAF0F8` / thẻ trắng `#FFFFFF` / chữ mực đậm `#0F172A` / thanh xanh hải quân `#16325C`), tách bạch hoàn toàn màu hộp cảnh báo đỏ nhạt, hộp nội dung trắng viền xanh, nút khóa xám và nút mở khóa xanh ngọc.
  - Tên hiển thị ngoài Menu S60 ngắn gọn không có `_NS` (**`Ép Xung`** / **`Overclock`** / **`Pacu CPU`**), còn thanh tiêu đề trong app tự đổi theo ngôn ngữ kèm `_NS` (**`Ép Xung_NS`** / **`Overclock_NS`** / **`Pacu CPU_NS`**).
  - Xoá toàn bộ giải thích về phiên bản cũ / `.rmp` / `~1.5s`; cô đọng trang lưu ý đo lần đầu còn 3 hộp ngắn, đưa cảnh báo *"Máy có thể tự khởi động lại khi chạm giới hạn chip"* lên ngay đầu trang thấy trước khi cuộn.
  - Cảnh báo đỏ rõ ràng nguy cơ đơ / tự khởi động lại ở mọi mức vượt mức ổn định của máy (hoặc `K ≥ 46`) trong *Chọn mức xung*, *Nhập K tuỳ chọn* và hộp xác nhận áp dụng.
  - Thiết kế mới icon huy hiệu đồng hồ kim loại phay xước & mặt kính đỏ ánh kim chuẩn phong cách Nokia S60v3 (`gfx/E72Oc_icon.svg`).
- **v49 (Version 2.4 — `OverDrive`):**
  - Khôi phục tên gốc tiếng Anh **`OverDrive`** thống nhất ngoài Menu S60, bộ cài `.sisx` và bên trong ứng dụng.
  - Thiết kế mới icon huy hiệu đồng hồ kim loại Titan phay xước & mặt kính xanh Sapphire ánh cyan (`gfx/E72Oc_icon.svg`), bỏ hoàn toàn tông màu đỏ.
  - Chuyển sang bảng màu **Slate-Glass** dịu mắt (`#222D3E` → `#18212F`), vẽ thanh tiêu đề trên cùng và thanh phím mềm dưới cùng bằng lớp phủ trong suốt pha alpha trực tiếp cùng tông màu giao diện.
  - Viết bộ raster `4x4` subpixel (`16` mức khử răng cưa trên `EColor16MU`) cho các hình tròn số thứ tự `1..9` (`19×19`), nút radio, góc thẻ bo tròn, mũi tên vector và biểu tượng kết quả; căn tâm số `1..9` chính xác từng pixel qua khung mực thực `CFont::MeasureText(iBounds)`.
  - Bỏ dấu `"+"` trước mục *Nhập K tuỳ chọn*, đồng bộ lề trái tất cả các dòng trong *Chọn mức xung* và trình bày trang Kết quả dạng bảng 2 cột thẳng hàng.
- **v50 (Version 2.5 — `OverDrive`):**
  - Thêm bộ **6 chủ đề màu giao diện** có xem trước trực tiếp (*Xanh nước biển nhạt*, *Xanh ngọc dịu*, *Trắng ngọc dịu*, *Tím khói nhạt*, *Xanh đen kính mờ*, *Xanh đại dương đậm*), mặc định là **Xanh nước biển nhạt** (`#C3D4F3` / `#B2CAF8` / chữ `#132D6B`).
  - Thiết kế lại hình dáng icon `gfx/E72Oc_icon.svg` sang khung vuông bo tròn (squircle) viền Titan + mặt kính xanh Sapphire + biểu tượng mũi tên đôi tăng tốc `»»` (giữ nguyên bảng màu Sapphire – Bạc – Cyan, bỏ hình mặt đồng hồ).
  - Cập nhật chú thích mục *Giữ xung tối đa liên tục* thành hai trạng thái rõ ràng: **Bật: Xung luôn luôn giữ ở mức đã chọn** / **Tắt: Tác vụ nhẹ tự hạ, nặng tự đạt đỉnh**.
- **v51 (Version 2.6 — `OverDrive`):**
  - Thiết kế mới **`Icon 11`** (`gfx/E72Oc_icon.svg` chuẩn SVG Tiny 1.1 thuần hình học `<path>`/`<polygon>`/`<circle>`, không dùng `<text>` hay `A` arc): chip CPU kim loại 16 chân lõi xanh Sapphire kết hợp đồng hồ tốc độ 3 màu ở góc dưới phải, nền ngoài trong suốt tự nhiên trên lưới ứng dụng Nokia E72.
  - Dựng mới toàn bộ giao diện tách đôi **`Mẫu B3-1`** (mặc định, kèm 6 phối màu `B3-1 → B3-6` trong mục *Màu & Ngôn ngữ*): khung trái vẽ đồng hồ vòng cung bán nguyệt 3 màu khử răng cưa `4x4` subpixel ôm con số MHz lớn + ô chú thích màu theo ngữ cảnh; khung phải gom thành 1 bảng trắng bo góc phẳng sạch.
  - Menu chính bên ngoài sử dụng huy hiệu **STT vuông bo góc `1..9`** căn tâm từng pixel; bên trong *Chọn mức xung*, *Đo lại mức ổn định* (cả màn chuẩn bị lẫn màn đang dò xung trực tiếp), *Màu & Ngôn ngữ* và *Hướng dẫn* dùng **chấm tròn `●` đồng đều 100%**.
  - Loại bỏ hoàn toàn dấu ngoặc đơn `( )`, loại bỏ toàn bộ thông tin RAM khỏi giao diện, và bỏ mục *Giữ xung tối đa* bị lặp lại trong màn *Màu & Ngôn ngữ*.

---

### v69 (Version 2.7.69 — Universal 2-Phase: `998.4 MHz` CPU + `415 MHz` LPDDR1 RAM)
- **Đột phá kiến trúc phần cứng (`src/E72OcEngine.cpp`):**
  - Mở khóa chế độ nhân đôi xung nội **`PLL0 2x` (`0xC60330B0` bit 10 `0x400`)** kết hợp vá 2 điểm đánh thức/ngủ OS-Idle trong `power_resources.dll` (`0x800AE064`, `0x800AE0F4`) và hạ bộ chia bus ngoại vi `Domain B` từ `/8 → /12` (`83,2 MHz` tại `998,4 MHz`).
  - Mở khóa điều khiển trực tiếp điện áp lõi **`VCore`** trên IC nguồn Gazoo (`0x0D`) qua CBUS (`0x8009DA64` / `0x8009DB50`), tự nâng theo bậc `1250 → 1350,0 mV` (`DAC 20 → 12`, kẹp cứng chuẩn cold-boot an toàn của Nokia).
  - Khám phá & ép xung độc lập **RAM LPDDR1 trên `PLL3` (`0xC6032664`)** từ `300 MHz → 407 MHz` (Daily `K=61`) và `415 MHz` (Gaming `K=62`, `+38,5%`), kết hợp tối ưu đủ 4 thanh ghi `SDRC`: `9C` (`J9C1 = 0xBA95C484`, `J9C2 = 0xBA55B484` kèm tự kiểm tra 256 KB & tự hạ fallback), `A0` (`0x00013330`), `A4` (`RFR` động), `70` (`0x00000351` vá Erratum `1.150`), và tự chuyển **`DISPC / 3`** (`0xC6033038`, `138 MHz <= 173 MHz` spec) ở `415 MHz` & các mức đỏ.
  - Băng thông RAM đo thật trên máy E72 vọt lên **`222 MiB/s` READ (`+60%`)**, **`800–888 MiB/s` WRITE**, độ trễ giảm xuống **`150–162 ns`**.
- **Thuật toán Đo Thông Minh 2 Pha (16 bước) & Giải cứu máy kẹt `K=34`:**
  - **Pha 1 (11 bước thuần CPU, RAM giữ gốc `300 MHz`):** Nhảy qua hoàn toàn vùng tường VCO `1x` (`K=34..46`) để vào thẳng `2x` (`K=47..61`, `802..998 MHz`).
  - **Pha 2 (5 bước thuần RAM LPDDR1 `PLL3`):** Dò trần `maxRamM` riêng cho từng máy (`353 → 415 MHz`) với breadcrumb tách biệt — nếu sập khi đo RAM, vẫn bảo toàn 100% mức CPU (`998 MHz`).
  - **Kiểm chứng chéo thực tế:** Máy E72 thứ hai từng kẹt cứng ở `K=34 (742 MHz)` trên v68 đã đạt thẳng **`998 MHz`** mượt mà trên v69.
- **Giao diện, An toàn & Telemetry (`src/E72OcMainView.cpp`, `inc/E72OcEngine.h`):**
  - Thêm thẻ thông số **`TOcTelemetry` 7 dòng Gốc → Đã áp dụng** (CPU, RAM LPDDR1 + trần máy + tầng timing, VCore, L3/DomA, DomB, DISPC, DVFS) trên các màn Đo máy, Áp dụng, Khôi phục gốc và Chi tiết mức.
  - **Khóa cứng `Giữ xung tối đa` = BẬT** ở mọi mức `2x` (`K >= 47`) để chống đơ/sập khi OS vào Idle; tự động BẬT khi ép xung `1x` (vẫn cho tắt/bật tự do) và tự động TẮT khi bấm **Khôi phục gốc**.
  - Bổ sung **3 mức đỏ thực nghiệm** (`K=63..65`: `1005 / 1024 / 1037 MHz`, `DomA > 250 MHz`) cho người thích thử nghiệm trần phần cứng.
  - `ResetToStock` hoàn nguyên theo đúng trình tự ngược toàn bộ `SDRC → PLL3 → DISPC → PLL0 1x → DomB /8 → VCore → tắt DVFS → 0 shadow patch`.
- **Tài liệu & Công cụ nguồn mở:** Đính kèm trọn bộ source `tools/lab_probes/` (`E72_DeepHwProbe`, `E72_OcLab`, `re_scripts/`) và phân tích chi tiết tại `docs/V69_BREAKTHROUGH_AND_V68_POSTMORTEM.md`.

---

### v70 (Version 2.6.70 — Sửa nhịp màn hình 60 Hz)
- Vá 2 từ trong `d_display.ldd` (`0x8019823C`, `0x8019161C`) sau khi áp xung, rồi đọc thanh ghi màn thật để xác nhận. Khôi phục gốc sẽ xóa cả hai.
- Máy thật, K=62: khung 32-bit `32,92 → 16,54 ms`. Cảnh dưới 30 FPS không đổi.
- Thêm mục "Nhịp màn hình" (bật/tắt), một dòng trong bảng kết quả, log `E:\E72_OcLab\overdrive_log.txt`. Đo lần đầu cũng tự bật.
- Chờ màn tối đa 6 lần thử. Lúc kiểm tra, app giữ nguyên hình đang hiện và báo "Đang chỉnh màn hình" thay vì gửi khung đen.
- Máy thật, K=61: bản sửa có hiệu lực 3/3 lần áp dụng (`WE=11/11 PCD=27/27`), chưa đo FPS.
- Bản cài trong `sis/` đã là v70.
- Chưa xác nhận trên máy thật: đo lần đầu, màn chờ mới, chơi lâu. Chi tiết: `V70_60HZ_SCREEN_FIX.md`.
- Sửa nhãn mức xung: "Ổn định" / "Ngưỡng ổn định" nay tính theo kết quả đo máy, không đổi khi đặt mức khác làm mặc định. Mức mặc định ghi "Mặc định"; mặc định cao hơn ngưỡng đo được thì báo đỏ. Đã thử trên máy ảo, chưa thử trên máy thật.
