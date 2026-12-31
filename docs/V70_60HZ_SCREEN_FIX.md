# OverDrive v70: 60 Hz screen fix / Sửa nhịp màn hình 60 Hz

Nokia E72 `RM-530`, firmware `091.004` only.

## English

**Problem.** Games stayed at ~30 FPS at 998 MHz even when they had CPU time to spare. The panel scans every 16.53 ms (~60.5 Hz), and a frame only starts on that signal. If sending a frame takes longer than one scan, the next signal is missed and the rate halves to ~30.

**Two causes, both in `d_display.ldd`:**
1. The panel bus write cycle is long. One frame is 230400 bus cycles.
2. For 32-bit windows (`EColor16MU`) the driver computes a pixel clock divider that is too large: `PCD = ceil(k * write time * DISPC clock)` with `k = 3`.

| ROM address | Original | Patched | Effect |
|---|---|---|---|
| `0x8019823C` | `E1A01000` | `E3A01006` (`E3A01005` above 249.7 MHz bus) | Shorter write cycle, 44.0 ns at 998 MHz |
| `0x8019161C` | `E3A05003` | `E3A05002` | `k` = 2 |

Shadow RAM only: a reboot or Restore stock removes both. The driver uses the new values only after the display block sleeps and wakes, so the app waits, reads the live registers (`0xC6025868`, `0xC6024870`) while a frame is being sent, and reports the result.

**Measured on a real E72 at K=62 (998 MHz / 415 MHz):**

| | Before | After |
|---|---|---|
| Frame time, 32-bit window | 32.92 ms | 16.54 ms |
| Bruce Lee, low detail, by map | ~30 FPS | 37-49 FPS |
| Bruce Lee, `MARKET` map, level 4 | 29.7 FPS | 29.6 FPS |

**It removes a ceiling, it does not add speed.** Scenes already below 30 FPS are limited by CPU and RAM and do not change.

**K=61 (998 MHz / 407 MHz) on a real E72:** the fix is live (`WE=11/11 PCD=27/27`, 3 of 3 applies). Game FPS at K=61 has not been measured.

**Not confirmed on a real phone yet:** the v70 first-time calibration, the new waiting screen, and long gaming sessions. One power-off was seen at 998/415 with the faster panel bus after long play; the cause is unknown. Below ~680 MHz the fix does not lift the 30 FPS ceiling.

**Turn it off:** Display & Language, item 6/6 "Screen refresh". **Log:** `E:\E72_OcLab\overdrive_log.txt`; `LIVE` means the live registers match.

## Tiếng Việt

**Vấn đề.** Ở 998 MHz game vẫn kẹt ~30 FPS dù CPU còn dư. Màn quét mỗi 16,53 ms (~60,5 Hz). Gửi một khung lâu hơn một lần quét thì lỡ nhịp, còn một nửa.

**Cách sửa.** Vá 2 từ trong `d_display.ldd` như bảng trên. Bản vá chỉ nằm trong Shadow RAM, khởi động lại hoặc Khôi phục gốc là hết. Sau khi áp dụng, app chờ màn nhận nhịp mới rồi đọc thanh ghi thật để xác nhận.

**Chỉ gỡ trần, không tăng sức máy.** Cảnh vốn dưới 30 FPS bị nghẽn ở CPU và RAM nên không đổi.

**K=61 (998/407) trên E72 thật:** bản sửa có hiệu lực (`WE=11/11 PCD=27/27`, 3/3 lần áp dụng). Chưa đo FPS game ở K=61.

**Chưa xác nhận trên máy thật:** đo lần đầu của v70, màn chờ mới và chơi lâu. Từng có một lần tắt nguồn ở 998/415 với bus màn nhanh sau khi chơi lâu, chưa rõ nguyên nhân.

**Tắt:** Giao diện & Ngôn ngữ, mục 6/6 "Nhịp màn hình".
