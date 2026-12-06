# Build và cài đặt (OverDrive v45)

## Môi trường sử dụng (Windows 10/11)

- **S60 3rd Edition FP2 SDK** (`S60_3rd_FP2_SDK_v1.1_2`), mặc định `C:\S60\devices\S60_3rd_FP2_SDK_v1.1_2`.
- **GCC 15.2.0 cho Symbian** (`arm-none-symbianelf-g++`), mặc định `C:\gcc-15.2.0`. Cờ biên dịch chuẩn cho CPU ARM1176JZF-S r0p4 của Nokia E72:
  `-O2 -marm -march=armv6zk -mtune=arm1176jzf-s -std=gnu++98 -fpermissive -w`.
- **Perl** (cho `bldmake`/`abld`), mặc định `D:\Perl\bin`.

## Cách 1: Build tự động bằng 1 cú nhấp (`E72Oc_build_auto_v45.bat`)

Chạy trực tiếp **`E72Oc_build_auto_v45.bat`** ngay tại thư mục dự án (kể cả khi dự án nằm ở ổ `D:` hay đường dẫn có dấu cách — script sẽ tự đồng bộ tạm sang `C:\e72oc_build_v45`, biên dịch icon SVG `E72Oc_aif.mif`, build `E72Oc.exe`, đóng gói `OverDrive.sis` + `OverDrive.sisx`, rồi chép kết quả về lại `sis\`):

```bat
E72Oc_build_auto_v45.bat
```

Kết quả xuất ra tại thư mục `sis\`:
- **`sis\OverDrive.sis`** — gói cài đặt chính (cài trực tiếp trên máy thật qua RomPatcher+ Install Server).
- **`sis\OverDrive.sisx`** — gói cài đặt tự ký chứng chỉ 2048-bit.

## Cách 2: Sinh lại bảng chuỗi 3 ngôn ngữ

Mọi chuỗi giao diện (English / Tiếng Việt có dấu / Bahasa Indonesia) nằm trong `tools/gen_strings.py`. Khi chỉnh sửa văn bản, chạy:

```bash
python tools/gen_strings.py
```

Script sẽ tự động sinh lại `src/E72OcStrData.h` và `inc/E72OcStrIds.h` dưới dạng mảng `TUint16` UTF-16LE không phụ thuộc bảng mã file nguồn.

## Yêu cầu trên máy thật

- **Nokia E72** (`RM-530`, firmware `091.004`, Machine UID `0x20014DD0`).
- **RomPatcher+** đã cài đặt (cung cấp driver kernel `patcherShadow.ldd`, tên thiết bị `RomPatcherPlus.Driver`) cùng `dvfs_interface.ldd` có sẵn trong ROM.
- Capability của `E72Oc.exe`: `PowerMgmt WriteDeviceData ReadDeviceData CommDD`, UID3/SID `0xE0A1D4C5`.
