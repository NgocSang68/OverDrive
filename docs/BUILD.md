# Build và cài đặt (OverDrive v68 / 2.6.68)

## Môi trường sử dụng (Windows 10/11)

- **S60 3rd Edition FP2 SDK** (`S60_3rd_FP2_SDK_v1.1_2`), mặc định `C:\S60\devices\S60_3rd_FP2_SDK_v1.1_2`.
- **GCC 15.2.0 cho Symbian** (`arm-none-symbianelf-g++`), mặc định `C:\gcc-15.2.0`. Cờ biên dịch tối ưu cho CPU **ARM1176JZF-S r0p4** của Nokia E72:
  `-O2 -marm -march=armv6zk -mtune=arm1176jzf-s -std=gnu++98 -fpermissive -w`.
- **Perl** (cho `bldmake` / `abld`), mặc định `D:\Perl\bin`.
- **Lưu ý ổ đĩa:** Khi build thủ công, thư mục dự án phải nằm **cùng ổ đĩa với SDK** (nếu dùng script tự động bên dưới thì script tự đồng bộ tạm sang `C:\e72oc_build_v45`).

---

## Cách 1: Build tự động bằng 1 cú nhấp (`E72Oc_build_auto_v45.bat`)

Chạy trực tiếp **`E72Oc_build_auto_v45.bat`** ngay tại thư mục dự án (kể cả khi dự án nằm ở ổ `D:` hay đường dẫn có dấu cách). Script tự động:
1. Đồng bộ mã nguồn sang thư mục tạm cùng ổ với SDK (`C:\e72oc_build_v45`).
2. Biên dịch icon SVG Tiny 1.1 (`gfx\E72Oc_icon.svg` → `E72Oc_aif.mif` qua `mifconv`).
3. Chạy `bldmake bldfiles` + `abld build gcce urel` biên dịch `E72Oc.exe`.
4. Điền `@SDK@`, `@PLAT@`, `@VERBUILD@` (`68`) vào `sis\E72Oc_template.pkg`, đóng gói `OverDrive.sis`, tự tạo khóa 2048-bit và ký `OverDrive.sisx`.
5. Chép kết quả về lại thư mục `sis\`.

Kết quả xuất ra tại `sis\`:
- **`sis\OverDrive.sis`** — gói cài đặt chính (cài trực tiếp trên máy đã mở khóa Install Server qua RomPatcher+).
- **`sis\OverDrive.sisx`** — gói cài đặt đã tự ký chứng chỉ 2048-bit.

---

## Cách 2: Build thủ công từng bước (CMD)

Ví dụ SDK ở `C:\S60\devices\S60_3rd_FP2_SDK_v1.1_2`, dự án ở `C:\OverDrive`:

1. **Thiết lập biến môi trường** (`EPOCROOT` **không** được chứa ký tự ổ đĩa và phải kết thúc bằng `\`):
   ```bat
   set SDK=C:\S60\devices\S60_3rd_FP2_SDK_v1.1_2
   set EPOCROOT=\S60\devices\S60_3rd_FP2_SDK_v1.1_2\
   set PATH=C:\gcc-15.2.0\bin;%SDK%\epoc32\gcc\bin;D:\Perl\bin;%SDK%\epoc32\tools;%PATH%
   ```
2. **(Tùy chọn) Biên dịch biểu tượng ứng dụng (Icon 11):**
   ```bat
   mifconv %SDK%\epoc32\data\z\resource\apps\E72Oc_aif.mif /c32 gfx\E72Oc_icon.svg
   copy /Y data\E72Oc_icon_yes.inc data\E72Oc_icon.inc
   ```
   *(Nếu bỏ qua bước này, dùng `data\E72Oc_icon_no.inc` để build không có icon.)*
3. **Biên dịch mã nguồn:**
   ```bat
   cd group
   bldmake bldfiles
   abld reallyclean gcce urel
   abld build gcce urel
   ```
   File thực thi đầu ra: `%SDK%\epoc32\release\gcce\urel\E72Oc.exe`.
   *(Lưu ý: `make` dừng ở lỗi đầu tiên; theo thứ tự trong `E72Oc.mmp`, lỗi ở `E72OcEngine.cpp` chỉ lộ ra sau khi các file giao diện biên dịch xong.)*
4. **Đóng gói `.sis` và tự ký `.sisx`:**
   Sao chép `sis\E72Oc_template.pkg` thành `sis\E72Oc_build.pkg`, thay `@SDK@`, `@PLAT@` (`gcce`), `@VERBUILD@` (`68`), sau đó chạy:
   ```bat
   cd sis
   makesis E72Oc_build.pkg OverDrive.sis
   makekeys -cert -password 12345678 -len 2048 -dname "CN=E72Oc CO=VN" my.key my.cer
   signsis OverDrive.sis OverDrive.sisx my.cer my.key 12345678
   ```

---

## Yêu cầu trên máy thật

- **Nokia E72-1** (`RM-530`, firmware `091.004`, Machine UID `0x20014DD0`). Không hỗ trợ máy/firmware khác.
- **RomPatcher+** đã cài đặt (cung cấp driver kernel `patcherShadow.ldd`, tên thiết bị `RomPatcherPlus.Driver`) cùng `dvfs_interface.ldd` có sẵn trong ROM.
- Cần cài qua **RomPatcher+ Install Server** (hoặc trình cài cho phép gói tự ký vì app dùng các capability mở rộng không có chứng chỉ Symbian Signed).
- **Thông số nhị phân:** `UID3 / SID = 0xE0A1D4C5`, `CAPABILITY PowerMgmt WriteDeviceData ReadDeviceData CommDD`, `EPOCHEAPSIZE 0x20000 0x400000`, `EPOCSTACKSIZE 0x8000`.

---

## Sinh lại bảng chuỗi 3 ngôn ngữ

Mọi chuỗi giao diện (English / Tiếng Việt có dấu / Bahasa Indonesia) nằm trong `tools/gen_strings.py`. Sau khi chỉnh sửa văn bản, chạy:

```bash
python tools/gen_strings.py
```

Script tự động sinh lại `src/E72OcStrData.h` và `inc/E72OcStrIds.h` dưới dạng mảng `TUint16` UTF-16LE nên không phụ thuộc bảng mã nguồn C++98.

---

## Kiểm tra cú pháp nhanh trên PC (không cần SDK)

`tools/hostcheck/` chứa các header Symbian giả lập và hai script dùng `g++ -fsyntax-only` để bắt lỗi cú pháp/thứ tự khai báo trước khi build thật:

```bash
bash tools/hostcheck/check.sh      # kiểm tra E72OcEngine.cpp
bash tools/hostcheck/check_ui.sh   # kiểm tra E72OcMainView, AppUi, Container
```

*(Lưu ý: hostcheck chỉ xác minh cú pháp C++98, không thay thế bản build thật trên SDK S60 FP2.)*

---

## Bộ công cụ dịch ngược & phân tích log (`tools/`)

- **`tools/loganalyze.py <e72oc_log.txt>`** — tóm tắt log chạy nhiều phiên và tự phát hiện phiên nào bị đứt giữa chừng (treo/reboot thật).
- **`tools/armdis.py <file> <đầu_hex> <cuối_hex>`** — disassemble mã máy ARM theo offset file kèm chú thích hằng số `ldr =0x...` (cần `pip install capstone`; tránh đặt tên script Python trùng module chuẩn như `dis.py`).
- **`tools/scan_regs.py <file> [--refs 0x...]`** — quét hằng số thanh ghi MMIO `0xC6xxxxxx` và truy vết hàm tham chiếu trong các file ROM `Sys\Bin`.
