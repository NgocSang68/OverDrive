# OverDrive v68 (Version 2.6.68) — Symbian S60 3rd Edition FP2

**OverDrive** nâng xung nhịp vi xử lý của **Nokia E72** (`RM-530`, firmware `091.004`) ngay lúc máy đang chạy. Bản **v68 (Version 2.6.68)** hoàn thiện hệ thống giao diện đa bố cục xem trước trực tiếp:

1. **3 bố cục giao diện (`L5` mặc định, `L4`, `L1`) & 12 bảng màu (`C2` mặc định):**
   - **`L5` (Mặc định):** Đồng hồ 3 màu có vạch chia thể thao + khung mặt kính nổi kèm **kim mũi tên hướng tâm `K1`** viền tương phản cao (không bao giờ trùng màu cung).
   - **`L4`:** Thanh cockpit ngang đỉnh + danh sách rộng 100% bên dưới.
   - **`L1`:** Cột đôi sáng gọn `35% / 65%`.
   - **12 bảng màu (`C1` – `C12`):** Mặc định **`C2` (Trắng sứ tinh khôi)**, cỡ chữ **`12`**, **In đậm: `Tắt`** cùng đầy đủ các tông sáng nhẹ và tối.
2. **Cài đặt *Giao diện & Ngôn ngữ* nổi trong suốt xem trước trực tiếp:**
   - Khi đổi Bố cục (`L5`/`L4`/`L1`), Màu sắc (`C1`–`C12`), **Cỡ chữ dạng số `10 – 18`**, **In đậm chữ (`Bật` / `Tắt`)** hoặc Ngôn ngữ, bảng chọn hiện nổi trong suốt ngay trên giao diện thật để vừa đổi vừa thấy kết quả tức thì.
3. **Vách ngăn đổi màu `N3`, phân loại đúng *Ngưỡng ổn định* & luật đo `mức tối đa − 1`:**
   - Bỏ hoàn toàn dấu chấm tròn ngăn cách; dùng **thanh 3 ô phân vách `N3`** (`XXX MHz │ K=XX │ +XX%`) và vách đứng đổi màu; toàn bộ mức xung ghi chuẩn `K=XX`; mặc định luôn bật *Giữ xung tối đa*.
   - **Mức tối đa vẫn ổn định** hiển thị đúng nhãn xanh **`Ngưỡng ổn định`** thay vì báo đỏ; màn hình chi tiết tách riêng 2 dòng `Bật` / `Tắt` dễ đọc; cả màn hình sau khi đo và sau khi áp dụng đều hiển thị hộp 2 dòng căn giữa rõ ràng.

## Cách Build

Chạy trực tiếp **`E72Oc_build_auto_v45.bat`** (tự động đồng bộ ổ đĩa, biên dịch tài nguyên, tạo icon `.mif` và xuất gói cài đặt vào `sis\`). Chi tiết xem [docs/BUILD.md](docs/BUILD.md), [docs/TECHNICAL.md](docs/TECHNICAL.md) và [docs/CHANGELOG.md](docs/CHANGELOG.md).

## Giấy phép

MIT. Xem [LICENSE](LICENSE).
