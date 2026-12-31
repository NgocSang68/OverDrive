# -*- coding: utf-8 -*-
# OverDrive v70 (Version 2.6.70) - 2x 998MHz + 415MHz LPDDR Turbo, L5/L4/L1, 12 mau, Kim K1, Vach ngan N3
import os, sys

T = []  # (ID, en, vi, id)
def S(i, en, vi, idn): T.append((i, en, vi, idn))

# ---- Ten app goc tieng Anh & ngon ngu ----
S('APPNAME',   'OverDrive', 'OverDrive', 'OverDrive')
S('LN0',       'English', 'English', 'English')
S('LN1',       'Vietnamese', 'Vietnamese', 'Vietnamese')
S('LN2',       'Indonesia', 'Indonesia', 'Indonesia')

S('FL_TITLE',  'Select Language', 'Select Language', 'Select Language')
S('FL_SUB',    'Choose display language to continue', 'Chọn ngôn ngữ hiển thị để tiếp tục', 'Pilih bahasa tampilan untuk lanjut')

S('SK_SELECT', 'Select', 'Chọn', 'Pilih')
S('SK_OK',     'OK', 'OK', 'OK')
S('SK_APPLY',  'Apply', 'Áp dụng', 'Terapkan')
S('SK_TOGGLE', 'Toggle', 'Bật / Tắt', 'Ubah')
S('SK_CHANGE', 'Change', 'Đổi', 'Ganti')
S('SK_SCROLL', 'Scroll', 'Cuộn xuống', 'Gulir')
S('SK_START',  'Start', 'Bắt đầu', 'Mulai')
S('SK_EXITAPP','Exit app', 'Thoát app', 'Keluar')
S('SK_BACK',   'Back', 'Quay lại', 'Kembali')
S('SK_EXIT',   'Exit', 'Thoát', 'Keluar')

# ---- Nhan trang thai ngan gon (khong ngoac don, khong RAM, khong dau cham tron) ----
S('ST_OC_ON',    'ACTIVE', 'ĐANG ÉP XUNG', 'AKTIF')
S('ST_STOCK_P',  'STOCK', 'XUNG GỐC', 'STANDAR')
S('ST_UNSUP',    'UNSUPPORTED', 'THIẾU DRIVER', 'TANPA DRIVER')
S('ST_DVFS_ON',  'Hold Max: ON', 'Giữ đỉnh: Bật', 'Tahan Maks: ON')
S('ST_DVFS_OFF', 'Hold Max: OFF', 'Giữ đỉnh: Tắt', 'Tahan Maks: OFF')
S('DEFAULT',     'Default', 'Mặc định', 'Default')
S('ROW_STABLE',  'Stable', 'Ổn định', 'Stabil')
S('ROW_LIMIT',   'Limit', 'Ngưỡng', 'Batas')
S('STOCK',       'Stock', 'Gốc', 'Asli')
S('ACTIVE',      'Running', 'Đang chạy', 'Aktif')
S('GAIN',        'Gain', 'Tăng', 'Naik')
S('ITEM_WORD',   'Item', 'Mục', 'Item')
S('CUR_MHZ',     'MHz current', 'MHz hiện tại', 'MHz saat ini')

# ---- Menu chinh (ben ngoai dung STT vuong bo goc 1..9) ----
S('M_QUICK',     'Quick apply', 'Áp dụng nhanh', 'Terapkan cepat')
S('M_CLOCK',     'Select clock', 'Chọn mức xung', 'Pilih kecepatan')
S('M_RESET',     'Reset to stock', 'Khôi phục gốc', 'Reset ke asli')
S('M_DVFS',      'Hold max clock', 'Giữ xung tối đa', 'Tahan maks')
S('MS_DVFS_ON',  'ON: Always stays at selected clock', 'Bật: Xung luôn luôn giữ ở mức đã chọn', 'ON: Selalu tahan di level terpilih')
S('MS_DVFS_OFF', 'OFF: Light tasks lower, heavy reach peak', 'Tắt: Tác vụ nhẹ tự hạ, nặng tự đạt đỉnh', 'OFF: Tugas ringan turun, berat ke puncak')
S('M_CALIB',     'Re-measure stable', 'Đo lại mức ổn định', 'Ukur ulang stabil')
S('M_LANG',      'Display & Language', 'Giao diện & Ngôn ngữ', 'Tampilan & Bahasa')
S('M_GUIDE',     'User guide', 'Hướng dẫn', 'Panduan')
S('M_ABOUT',     'About', 'Giới thiệu', 'Tentang')
S('M_DEV',       'Developer tools', 'Công cụ nâng cao', 'Alat pengembang')

# ---- Ghi chu ngan gon o hop day khung trai ----
S('MN_N0',       'Apply saved stable level', 'Áp dụng ngay mức ổn định', 'Terapkan level stabil')
S('MN_N0L',      'Apply stable threshold', 'Áp dụng ngưỡng ổn định', 'Terapkan batas stabil')
S('MN_N0D',      'Apply your default level', 'Áp dụng mức mặc định', 'Terapkan level default')
S('MN_N1',       'Choose K=8 to K=65', 'Chọn mức xung K=8 – K=65', 'Pilih level K=8 – K=65')
S('MN_N2',       'Return to factory clock', 'Khôi phục về xung gốc', 'Kembali ke kecepatan asli')
S('MN_N4',       'Auto-find stable level', 'Tự động dò mức ổn định', 'Cari otomatis batas stabil')
S('MN_N5',       'Layout, color, font & language', 'Bố cục, màu, cỡ chữ & ngôn ngữ', 'Tata letak, warna & bahasa')
S('MN_N6',       'Usage tips & notes', 'Cách dùng & lưu ý quan trọng', 'Cara pakai & catatan')
S('MN_N7',       'OverDrive 2.6 Build v70', 'OverDrive 2.6 Bản v70', 'OverDrive 2.6 Build v70')
S('MN_N8',       'Hardware diagnostics', 'Kiểm tra phần cứng', 'Diagnostik perangkat')

# ---- Cai dat Giao dien trong suot truc tiep: Bo cuc + 12 Mau + Co chu so + In dam + Ngon ngu ----
S('LY_LBL',      'Layout', 'Bố cục', 'Tata letak')
S('LY0',         'L5 Sport Dial', 'L5 Đồng hồ vạch chia', 'L5 Dial Sport')
S('LY1',         'L4 Top Strip', 'L4 Thanh ngang trên', 'L4 Bar Atas')
S('LY2',         'L1 Classic Split', 'L1 Cột đôi chuẩn', 'L1 Klasik')
S('LY_S0',       'L5', 'L5', 'L5')
S('LY_S1',       'L4', 'L4', 'L4')
S('LY_S2',       'L1', 'L1', 'L1')

S('THEME',       'Color', 'Màu sắc', 'Warna')
S('DISP_LANG',   'Language', 'Ngôn ngữ', 'Bahasa')
S('FONT',        'Font size', 'Cỡ chữ', 'Ukuran font')
S('FONT_BOLD',   'Bold text', 'In đậm chữ', 'Teks tebal')
S('SET_KEYS_H',  'Up/Down | Left/Right', 'Lên/Xuống | Trái/Phải', 'Atas/Bawah | Kiri/Kanan')

# 12 bang mau C1..C12 (Mac dinh index 10 = C11 Dem xanh ky thuat)
S('TH0',         'Light Sky', 'Xanh trời sáng nhẹ', 'Langit Terang')
S('TH1',         'Pure Porcelain', 'Trắng sứ tinh khôi', 'Porselen Putih')
S('TH2',         'Ice Cyan', 'Xanh băng mát', 'Biru Es')
S('TH3',         'Fresh Mint', 'Ngọc bích sáng', 'Hijau Mint')
S('TH4',         'Soft Lavender', 'Oải hương nhẹ', 'Lavender Lembut')
S('TH5',         'Warm Ivory', 'Kem hổ phách', 'Gading Hangat')
S('TH6',         'Soft Rose', 'Hồng phấn sáng', 'Mawar Lembut')
S('TH7',         'Minimal Silver', 'Xám bạc tối giản', 'Perak Minimalis')
S('TH8',         'Deep Ocean Bar', 'Thanh lam đại dương', 'Bar Biru Laut')
S('TH9',         'Carbon Dial', 'Đồng hồ Carbon', 'Dial Karbon')
S('TH10',        'Midnight Tech', 'Đêm xanh kỹ thuật', 'Malam Biru')
S('TH11',        'Graphite Neon', 'Than chì Neon', 'Grafit Neon')

# ---- Do tu dong lan dau & Do lai muc on dinh ----
S('CAL_TITLE',   'First-Time Calibration', 'Đo tự động lần đầu', 'Kalibrasi Awal')
S('CAL_RE_TITLE','Re-measure Stable Clock', 'Đo lại mức ổn định', 'Ukur Ulang Stabil')
S('CAL_AUTO_SUB','Automatic', 'Tự động', 'Otomatis')
S('CAL_READY',   'Ready to measure', 'Sẵn sàng dò lại', 'Siap mengukur')
S('CAL_FIRST_N', 'One-time setup', 'Đo bắt buộc lần đầu', 'Ukur wajib awal')

S('CAL_P1',      'Phone may restart at high chip limit — this is normal',
                 'Máy có thể tự khởi động lại khi chạm ngưỡng cao',
                 'Ponsel mungkin restart di batas tinggi — ini normal')
S('CAL_P2',      'Steps up gradually to find this phone\'s stable clock',
                 'Tự dò tăng dần để tìm mức ổn định riêng của máy',
                 'Naik bertahap mencari batas stabil khusus ponsel ini')
S('CAL_P3',      'If it restarts, reopen the app to auto-save the result',
                 'Nếu khởi động lại, mở lại app sẽ tự lưu kết quả',
                 'Jika restart, buka lagi aplikasi untuk simpan otomatis')
S('CAL_P4',      'Restarting the phone always restores factory clock',
                 'Tắt nguồn bật lại máy luôn tự về xung gốc ban đầu',
                 'Memulai ulang ponsel selalu kembali ke kecepatan asli')

S('CAL_BTN_LOCK','Scroll to unlock', 'Cuộn xuống mở khóa', 'Gulir untuk buka')
S('CAL_BTN_GO',  'Start auto-calibration', 'Bắt đầu đo tự động', 'Mulai ukur otomatis')
S('CAL_TOAST_LK','Scroll down to read all first', 'Hãy cuộn đọc hết xuống cuối', 'Gulir sampai bawah dulu')

S('CAL_RUN_H',   'Auto-calibrating', 'Đang đo tự động', 'Mengukur otomatis')
S('CAL_STEP_FMT','Step', 'Bước', 'Langkah')
S('CAL_PROG_FMT','Progress', 'Tiến độ', 'Progres')
S('CAL_MEAS_STK','Measuring stock', 'Đang đo xung gốc', 'Ukur asli')
S('CAL_TRY_FMT', 'Testing', 'Đang thử', 'Menguji')
S('CAL_TRY_RAM', 'Testing RAM', 'Đang thử RAM', 'Uji RAM')
S('CAL_RAM_TAG', 'RAM LPDDR1', 'RAM LPDDR1', 'RAM LPDDR1')
S('CAL_PASS',    'Passed', 'Đạt', 'Lulus')
S('CAL_BEST_FMT','Passed', 'Đạt', 'Lulus')
S('CAL_WAIT_N',  'Please wait, do not press keys', 'Vui lòng chờ, không bấm phím', 'Harap tunggu, jangan tekan tombol')

# ---- Man hinh Chon muc xung (ghi K=XX, cham tron dong deu, khong RAM) ----
S('CLK_CUSTOM',     'Custom K', 'Nhập K tuỳ chọn', 'Input K kustom')
S('CLK_CUSTOM_SUB', 'Up to 1037 MHz', 'Tối đa 1037 MHz', 'Hingga 1037 MHz')
S('CLK_RESET_FMT',  'Reset to stock', 'Về xung gốc', 'Ke kecepatan asli')
S('CLK_RESET_SUB',  'Factory clock', 'Mặc định của máy', 'Standar pabrik')

S('TG_REC',     'Optimal', 'Ổn định nhất', 'Optimal')
S('TG_CEIL_OK', 'Stable threshold', 'Ngưỡng ổn định', 'Batas stabil')
S('TG_COOL',    'Cool & Safe', 'Mát & bền', 'Dingin')
S('TG_SAFE',    'Stable', 'Ổn định', 'Stabil')
S('TG_TURBO',   'High Restart Risk', 'Dễ khởi động lại', 'Mudah restart')
S('TG_FORCE',   'Above Stable', 'Vượt mức ổn định', 'Di atas batas')
S('TG_SAVED',   'Saved K', 'K đã lưu', 'K tersimpan')

S('DET_CUSTOM_D','Enter any K from 1 to 65, up to 1037 MHz',
                 'Nhập mức K bất kỳ từ 1 đến 65, tối đa 1037 MHz',
                 'Masukkan K dari 1 sampai 65, maks 1037 MHz')
S('DET_RESET_D', 'Restores factory clock immediately',
                 'Khôi phục ngay về xung mặc định của máy',
                 'Kembalikan kecepatan asli seketika')
S('DET_REC_D',   'Best stable level for this phone',
                 'Mức ổn định nhất của máy này',
                 'Level paling stabil ponsel ini')
S('DET_CEIL_OK', 'Highest stable threshold for this phone',
                 'Ngưỡng tối đa vẫn ổn định của máy này',
                 'Batas tertinggi yang tetap stabil')
S('DET_LOW_D',   'Cooler and saves battery',
                 'Mát máy và tiết kiệm pin',
                 'Lebih dingin & hemat baterai')
S('DET_WARN_REB','WARNING: Above stable limit — may freeze or restart!',
                 'CẢNH BÁO: Vượt mức ổn định — dễ đơ hoặc khởi động lại!',
                 'PERINGATAN: Di atas batas — mudah hang atau restart!')
S('DET_MAX_BUS', 'Peak 2x Turbo: 998 MHz CPU + 415 MHz LPDDR1 RAM & tuned timings',
                 'Chế độ 2x tối đa: CPU 998 MHz + Xung RAM LPDDR1 415 MHz & timing tối ưu',
                 'Mode 2x puncak: CPU 998 MHz + Clock RAM LPDDR1 415 MHz & timing optimal')
S('DET_WARN_RED','EXTREME LEVEL: Above 998 MHz — screen may flicker or phone may restart!',
                 'MỨC VƯỢT TRẦN: Trên 998 MHz — màn hình có thể nháy hoặc máy tự khởi động lại!',
                 'LEVEL EKSTREM: Di atas 998 MHz — layar bisa berkedip atau ponsel restart!')

# ---- Man hinh Nhap K tuy chon ----
S('CK_TITLE',   'Custom K  1 – 65', 'Nhập K tuỳ chọn  1 – 65', 'Input K Kustom  1 – 65')
S('CK_CPU',     'CPU Clock', 'Tốc độ xung', 'Kecepatan CPU')
S('CK_STOCK',   'Stock Clock', 'Xung gốc của máy', 'Kecepatan asli')
S('CK_STATUS',  'Stability', 'Độ ổn định', 'Stabilitas')
S('CK_ST_OK',   'Within stable range', 'Trong ngưỡng ổn định', 'Dalam batas stabil')
S('CK_ST_WARN', 'Easy to restart', 'Dễ khởi động lại', 'Mudah restart')
S('CK_NONE',    'None', 'Chưa có', 'Belum ada')
S('CK_H1',      'Left/Right: -1/+1 | Up/Down: -5/+5',
                'Trái/Phải: -1/+1 | Lên/Xuống: -5/+5',
                'Kiri/Kanan: -1/+1 | Atas/Bawah: -5/+5')
S('CK_H2',      '0-9: Type K | Del: Clear | OK: Apply',
                '0-9: Nhập số | Xoá: Nhập lại | OK: Áp dụng',
                '0-9: Ketik | Hapus: Ulang | OK: Terapkan')

# ---- Popup hanh dong & Toast ----
S('A_APPLY',    'Apply now', 'Áp dụng ngay', 'Terapkan sekarang')
S('A_DEFAULT',  'Set as default', 'Đặt làm mặc định', 'Jadikan default')
S('A_DETAIL',   'Details', 'Chi tiết', 'Detail')
S('A_DEL_K',    'Delete saved K', 'Xoá mức K này', 'Hapus K ini')
S('A_CANCEL',   'Cancel', 'Huỷ', 'Batal')
S('A_RISK',     'WARNING: Above stable limit — phone may freeze or restart when applied!',
                'CẢNH BÁO: Vượt mức ổn định — máy dễ bị đơ hoặc khởi động lại khi áp dụng!',
                'PERINGATAN: Di atas batas stabil — ponsel mudah hang atau restart!')
S('A_DEFSET',   'Default saved', 'Đã lưu mặc định', 'Default disimpan')
S('A_K_DELETED','Deleted saved K', 'Đã xoá mức K', 'K dihapus')
S('A_DVFS_ON',  'Hold Max: ON', 'Giữ tối đa: Bật', 'Tahan Maks: ON')
S('A_DVFS_OFF', 'Hold Max: OFF', 'Giữ tối đa: Tắt', 'Tahan Maks: OFF')
S('A_DVFS_LOCK2X','Hold Max required above 800 MHz', 'Mức trên 800 MHz luôn cần Giữ đỉnh', 'Tahan Maks wajib di atas 800 MHz')
S('A_TH_SET',   'Display saved', 'Đã lưu giao diện', 'Tampilan disimpan')

# ---- Man hinh Dang ap dung / Reset ----
S('AP_TITLE',   'Applying', 'Đang áp dụng', 'Menerapkan')
S('AP_RESET_T', 'Restoring Stock', 'Đang khôi phục gốc', 'Memulihkan')
S('AP_MSG',     'Please wait a moment...', 'Vui lòng chờ giây lát...', 'Harap tunggu sebentar...')

# ---- Man hinh Ket qua (Yeu cau #3 & #7 chuan tung chu, khong cham tron, khong ngoac don) ----
S('R_EXIT_TOP',   'DONE! Exit the app now — your clock stays active in background.',
                  'ĐÃ XONG! Hãy thoát app ngay — mức xung vẫn giữ nguyên chạy ngầm.',
                  'SELESAI! Keluar aplikasi sekarang — kecepatan tetap aktif di latar.')
S('R_MEASURED',   'Measured speed', 'Tốc độ thực đo', 'Kecepatan terukur')
S('R_LBL_STOCK',  'Factory stock',  'Xung gốc của máy', 'Kecepatan asli')
S('R_LBL_HOLD',   'Hold Max mode',  'Giữ xung tối đa', 'Mode Tahan Maks')
S('R_VAL_ON',     'ON',             'Bật',             'ON')
S('R_VAL_AUTO',   'OFF',            'Tắt',             'OFF')
S('R_LBL_OPT',    'Recommended stable', 'Mức ổn định nên dùng', 'Stabil disarankan')
S('R_LBL_PEAK',   'Max still stable',   'Mức tối đa vẫn ổn định', 'Maks tetap stabil')
S('T_HDR_DELTA',  'Changes: Stock → Applied', 'Thay đổi: Gốc → Sau áp dụng', 'Perubahan: Asli → Aktif')
S('T_HDR_STOCK',  'Hardware State: Factory Stock', 'Thông số: Đã về mặc định gốc', 'Status: Standar Pabrik')
S('T_CPU',        'CPU Clock',          'Xung CPU',             'Clock CPU')
S('T_RAM',        'LPDDR1 RAM',         'Xung RAM LPDDR1',      'RAM LPDDR1')
S('T_RAM_MAX',    'Max LPDDR1 RAM',     'Trần RAM LPDDR1',      'Maks RAM LPDDR1')
S('T_TIMING',     'RAM Timing SDRC',    'Độ trễ RAM SDRC',      'Timing RAM SDRC')
S('T_TIM_0',      'Stock',              'Mặc định',             'Standar')
S('T_TIM_1',      'JEDEC Tuned',        'Tối ưu JEDEC',         'Optimal JEDEC')
S('T_TIM_2',      'Max Tuned',          'Tối ưu tối đa',        'Optimal Maks')
S('T_VCORE',      'Core Voltage',       'Điện áp lõi VCore',    'Tegangan VCore')
S('T_BUS_L3',     'L3 System Bus',      'Bus hệ thống L3',      'Bus Sistem L3')
S('T_BUS_B',      'Periph Bus DomB',    'Bus ngoại vi DomB',    'Bus Periferal')
S('T_DISPC',      'Display Clock',      'Xung màn hình',        'Clock Layar')
S('PN_BUSY',      'Adjusting the screen, up to 20 seconds', 'Đang chỉnh màn hình, tối đa 20 giây', 'Menyetel layar, maks. 20 detik')
S('PN_LBL',       'Screen refresh',     'Nhịp màn hình',        'Refresh layar')
S('PN_ON',        '60 Hz fix ON',       'Đã sửa 60 Hz',         'Fix 60 Hz ON')
S('PN_OFF',       'Original',           'Như gốc',              'Asli')
S('PN_WAIT',      'After screen sleep', 'Chờ màn hình ngủ',     'Setelah layar tidur')
S('PN_FAIL',      'Not applied',        'Không áp dụng được',   'Gagal')
S('T_LOCK_2X',    'ON | 2x Lock',       'Bật | Khóa 2x',        'ON | Kunci 2x')
S('R_DVFS_ON_N',  'ON: Clock always stays at your selected level.',
                  'Bật: Xung luôn luôn giữ ở mức đã chọn.',
                  'ON: Selalu tahan di level terpilih.')
S('R_DVFS_OFF_N', 'OFF: Light tasks lower clock, heavy tasks reach peak.',
                  'Tắt: Tác vụ nhẹ tự hạ, nặng tự đạt đỉnh.',
                  'OFF: Tugas ringan turun, berat mencapai puncak.')

S('R_DROP_TOP',   'Adjusted to highest stable speed! Exit the app now — clock stays active.',
                  'Đã giữ ở mức cao nhất không bị đơ lag! Hãy thoát app ngay — xung vẫn giữ ngầm.',
                  'Ditahan di kecepatan tertinggi tanpa lag! Keluar sekarang — tetap aktif.')

S('R_RESET_TOP',  'Restored to factory stock clock!',
                  'Đã khôi phục hoàn toàn về xung gốc của máy!',
                  'Berhasil kembali ke kecepatan asli pabrik!')
S('R_RESET_MSG',  'Processor speed is back to default boot state without restarting.',
                  'Tốc độ xử lý đã trở về đúng mặc định như lúc vừa khởi động máy.',
                  'Kecepatan prosesor kembali ke standar awal tanpa restart.')

S('R_APP_OK_L1',  'Applied successfully! You can exit the app now',
                  'Đã áp dụng xong! Có thể thoát app ngay',
                  'Berhasil diterapkan! Anda bisa keluar sekarang')
S('R_CAL_OK_L1',  'Done and applied! You can exit the app now',
                  'Đã đo và áp dụng xong! Có thể thoát app ngay',
                  'Selesai diterapkan! Anda bisa keluar sekarang')
S('R_CAL_OK_L2',  'Applied clock stays active after exiting the app',
                  'Mức xung đã áp dụng vẫn được giữ khi thoát app',
                  'Kecepatan tetap aktif setelah keluar aplikasi')
S('R_CAL_MSG',    'Saved for future launches. Uninstalling the app clears saved data.',
                  'Đã lưu cho các lần sau. Xoá ứng dụng sẽ tự xoá dữ liệu đo.',
                  'Tersimpan otomatis. Menghapus aplikasi akan mereset data.')

S('R_UNST_T',     'Unstable — Reverted to Stock', 'Không ổn định — Đã về xung gốc', 'Tidak stabil — Kembali ke Asli')
S('R_UNST',       'This chip could not lock at that level; restored factory clock safely.',
                  'Chip không chịu được mức này nên đã tự trả về xung gốc an toàn.',
                  'Chip tidak stabil di level tersebut; dikembalikan ke kecepatan asli.')
S('R_FAIL_T',     'Driver Not Ready', 'Thiếu driver hệ thống', 'Driver Belum Siap')
S('R_FAIL',       'Requires Nokia E72 RM-530 with RomPatcher+ and patcherShadow.ldd installed.',
                  'Cần máy Nokia E72 RM-530 đã cài sẵn RomPatcher+ và driver patcherShadow.ldd.',
                  'Membutuhkan Nokia E72 RM-530 dengan RomPatcher+ dan patcherShadow.ldd.')

# ---- Chi tiet muc xung (EScrLevel) ----
S('PRE_H',   'Hold Max Clock', 'Giữ xung tối đa liên tục', 'Tahan Kecepatan Maks')
S('PRE_P',   'ON: Clock always stays at your selected level. OFF: Lowers on light tasks, reaches peak on heavy tasks.',
             'Bật: Xung luôn luôn giữ ở mức đã chọn. Tắt: Tác vụ nhẹ tự hạ, nặng tự đạt đỉnh.',
             'ON: Selalu tahan di level terpilih. OFF: Tugas ringan turun, tugas berat mencapai puncak.')

# ---- Huong dan su dung ----
S('GT0', 'Quick usage & Background mode', 'Cách dùng nhanh & Chạy ngầm', 'Cara pakai cepat & Latar')
S('GT1', 'High levels & Restart risk', 'Mức xung cao & Cảnh báo khởi động lại', 'Level tinggi & Risiko restart')
S('GT2', 'Hold Max Clock mode', 'Chế độ giữ xung tối đa', 'Mode Tahan Kecepatan Maks')
S('GT3', 'Reset to stock & Reinstall', 'Khôi phục xung gốc & Xoá app', 'Reset ke asli & Hapus aplikasi')

S('GQ_TOP', 'Apply your chosen clock, then EXIT THE APP — overclock stays active in background!',
            'Áp dụng mức xung xong, hãy THOÁT APP — mức xung vẫn giữ nguyên chạy ngầm!',
            'Setelah menerapkan kecepatan, KELUAR APLIKASI — overclock tetap berjalan di latar!')
S('GQ0', 'First launch measures your phone\'s stock speed and optimal stable K once. Future launches open straight to the menu.',
         'Lần đầu mở app sẽ đo một lần để lưu xung gốc và mức ổn định riêng của máy. Từ lần sau mở lên dùng ngay.',
         'Buka pertama mengukur kecepatan asli dan K stabil ponsel 1 kali. Selanjutnya langsung masuk menu.')

S('GL_TOP', 'WARNING: Pushing above your phone\'s stable K can freeze or restart the phone!',
            'CẢNH BÁO: Ép cao hơn mức ổn định của máy rất dễ gây đơ hoặc tự khởi động lại!',
            'PERINGATAN: Memaksa di atas level stabil ponsel mudah menyebabkan hang atau restart!')
S('GL0', 'All clock changes are temporary. If a high custom level restarts the phone, it boots back safely to factory speed.',
         'Mọi thay đổi chỉ có hiệu lực tạm thời. Nếu thử mức quá cao làm máy khởi động lại, máy sẽ tự về lại xung gốc an toàn.',
         'Semua perubahan bersifat sementara. Jika restart karena level terlalu tinggi, ponsel kembali aman ke kecepatan pabrik.')

S('GP_TOP', 'ON: Clock always stays at your selected level. OFF: Light tasks lower clock, heavy tasks reach peak.',
            'Bật: Xung luôn luôn giữ ở mức đã chọn. Tắt: Tác vụ nhẹ tự hạ, nặng tự đạt đỉnh.',
            'ON: Selalu tahan di level terpilih. OFF: Tugas ringan turun, berat mencapai puncak.')
S('GP0', 'Requires RomPatcher+ installed on the phone so its kernel driver patcherShadow.ldd is available.',
         'Chỉ cần trên máy có cài sẵn RomPatcher+ để hệ thống có sẵn driver nhân patcherShadow.ldd.',
         'Hanya memerlukan RomPatcher+ terpasang agar driver patcherShadow.ldd tersedia.')

S('GA_TOP', 'Use Reset to stock anytime to return 100% to factory speed without restarting.',
            'Bấm Khôi phục gốc bất cứ lúc nào để về lại mặc định của máy mà không cần tắt nguồn.',
            'Gunakan Reset ke asli kapan saja untuk kembali ke kecepatan pabrik tanpa restart.')
S('GA0', 'Calibration data is stored inside private app storage — uninstalling the app deletes it automatically.',
         'Dữ liệu đo lưu trong vùng riêng của ứng dụng — nếu xoá app cài lại, máy sẽ tự đo lại từ đầu.',
         'Data kalibrasi disimpan di ruang privat aplikasi — otomatis terhapus jika aplikasi di-uninstall.')

# ---- Gioi thieu (EScrAbout) ----
S('AB_VER', 'OverDrive 2.6  |  Test v70', 'OverDrive 2.6  |  Bản thử v70', 'OverDrive 2.6  |  Uji v70')
S('AB_TOP', '2x CPU & LPDDR1 RAM overclocking utility for Nokia E72 RM-530.',
            'Công cụ ép xung 2x CPU và Xung RAM LPDDR1 cho Nokia E72 RM-530.',
            'Utilitas Overclock 2x CPU & Clock RAM LPDDR1 untuk Nokia E72 RM-530.')
S('AB_P1',  'Author: Ngoc Sang — Vietnam.',
            'Tác giả: Ngọc Sang — Việt Nam.',
            'Pembuat: Ngoc Sang — Vietnam.')
S('AB_P2',  'Higher clocks increase heat and battery drain; reset to stock when not needed.',
            'Ép xung cao làm máy ấm và hao pin hơn; hãy khôi phục xung gốc khi không cần dùng.',
            'Kecepatan tinggi meningkatkan suhu & baterai; reset ke asli bila selesai.')

# Verify zero '(', ')', and zero middot bullet '•' in all user-facing strings!
for sid, en, vi, idn in T:
    for lang_s in (en, vi, idn):
        assert '(' not in lang_s and ')' not in lang_s, f"Parenthesis found in {sid}: {lang_s}"
        assert '\u2022' not in lang_s, f"Middot bullet found in {sid}: {lang_s}"

# ---- Nha phat trien ----
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dev_strings as _d
for _k, (_en, _vi, _id) in sorted(_d.DEV.items()):
    _p = '' if _k in _d.NO_PREFIX else _d.P
    S('V%d' % _k, _p + _en, _p + _vi, _p + _id)
for _k, (_en, _vi, _id) in sorted(_d.EXP.items()):
    S('X%d' % _k, _en, _vi, _id)

ids = [t[0] for t in T]
assert len(ids) == len(set(ids)), 'duplicate id'

pool = []
off = []
ln = []
for (i, en, vi, idn) in T:
    for txt in (en, vi, idn):
        u = txt.encode('utf-16-le')
        units = [u[k] | (u[k+1] << 8) for k in range(0, len(u), 2)]
        off.append(len(pool)); ln.append(len(units)); pool.extend(units)

out = []
out.append('// SINH TU DONG boi tools/gen_strings.py - KHONG sua tay.')
out.append('#ifndef E72OCSTRDATA_H\n#define E72OCSTRDATA_H\n#include "E72OcStrIds.h"\n')
def arr(name, vals, typ):
    lines = []
    row = []
    for v in vals:
        row.append(str(v))
        if len(row) == 20:
            lines.append('    ' + ','.join(row) + ','); row = []
    if row: lines.append('    ' + ','.join(row))
    return 'static const %s %s[] = {\n%s\n    };\n' % (typ, name, '\n'.join(lines))
out.append(arr('KStrPool', pool, 'TUint16'))
out.append(arr('KStrOff', off, 'TInt'))
out.append(arr('KStrLen', ln, 'TInt'))
out.append('#endif')
open(os.path.join(os.path.dirname(__file__), '..', 'src', 'E72OcStrData.h'), 'w').write('\n'.join(out) + '\n')
print('strings:', len(ids), 'pool units:', len(pool))

ids_out = ['// SINH TU DONG boi tools/gen_strings.py - KHONG sua tay.', '#ifndef E72OCSTRIDS_H', '#define E72OCSTRIDS_H', '#include <e32std.h>', 'enum TStrId {']
for k, i in enumerate(ids):
    ids_out.append('    S_%s = %d,' % (i, k))
ids_out.append('    S_COUNT = %d\n    };' % len(ids))
ids_out.append('TPtrC OdTr(TInt aId);')
ids_out.append('TInt OdLang();')
ids_out.append('#endif')
open(os.path.join(os.path.dirname(__file__), '..', 'inc', 'E72OcStrIds.h'), 'w').write('\n'.join(ids_out) + '\n')
