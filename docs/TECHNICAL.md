# Tài liệu kỹ thuật

> **Đính chính & mở rộng ở bản `v69`:** Phần dưới là tài liệu gốc của nhánh `v45–v68`. Từ **`v69`** đã xác minh lại 4 điểm phần cứng then chốt: (1) `0xC6032664` (`299,5 MHz`) là **`PLL3`** cấp xung độc lập cho **LPDDR1 SDRAM + `DISPC`** (còn `0xC6032644` `192 MHz` là `PLL2`); (2) **`Domain A` (`PLL0 / 4`) là bus L3/Interconnect** (ngưỡng nháy `250,0 MHz`), **KHÔNG phải xung RAM**; (3) **`VCore` chỉnh trực tiếp được** qua CBUS Gazoo `0x0D` (`0x8009DA64` / `0x8009DB50`, an toàn `1350 mV` `DAC=12`); (4) chế độ **`2x` (`0xC60330B0` bit 10 `0x400`)** + vá `0x800AE064`/`0x800AE0F4` + `DomB /12` + `SDRC (9C/A0/A4/70)` mở khóa **`998,4 MHz` CPU + `415 MHz` RAM**. Đọc đầy đủ tại **[V69_BREAKTHROUGH_AND_V68_POSTMORTEM.md](V69_BREAKTHROUGH_AND_V68_POSTMORTEM.md)**.

Tài liệu này mô tả phần cứng, cơ chế vá và kiến trúc mã nguồn của OverDrive trên **Nokia E72-1,
ROM RM-530, firmware 091.004, machine UID 0x20014DD0**. Mọi dữ kiện ở đây lấy từ việc đọc ROM
(disassemble) và log đo trên máy thật; chỗ nào là suy luận thì có ghi rõ.

## 1. Máy mục tiêu

- Nền tảng Nokia **Rapido** (không phải OMAP2420 như N95/E90). CPU **ARM1176JZF-S r0p4**
  (MIDR = 0x410fb764), không có GPU (render phần mềm), có FPU. Màn 320×240.
- Cache, dự đoán nhánh và các bit tối ưu CP15 (SCTLR = 0x30e5387d, ACTLR = 0x90000047) đã bật sẵn,
  không còn "tăng tốc miễn phí" ở CP15.
- Mỗi lần khởi động lại, mọi thứ về mặc định (bản vá SetPll nằm trong RAM, PLL nằm trong thanh ghi).

## 2. Cây xung (đọc từ `ecust.dll`, `karap.dll`, `power_resources.dll` và thanh ghi trên máy thật)

Tần số tham chiếu là **38,4 MHz**. Mỗi PLL có thanh ghi cấu hình 16 bit và thanh ghi điều khiển ở
`reg+8`: `f = 38,4 MHz × M / (N+1)`, `N = reg & 0x1F`, `M = (reg >> 5) & 0x7FF`.

| PLL | Thanh ghi | Giá trị đọc | Tần số | Vai trò |
|---|---|---|---|---|
| PLL0 | 0xC6032604 (ctl 0xC603260C) | 0x1188 = N8 M140 | **597,3 MHz** | PLL CPU chính, DVFS thay đổi nó |
| PLL1 | 0xC6032624 | 0x0B8A = N10 M92 | ≈321 MHz | Đang tắt, chưa rõ dùng cho gì |
| PLL2 | 0xC6032664 | 0x04E4 = N4 M39 | ≈299,5 MHz | **Xung màn hình** (`d_display.ldd` đọc thanh ghi này) |
| PLL3 | 0xC6032644 | 0x01E2 = N2 M15 | **192 MHz** | Đặt lúc boot trong `ecust.dll`; là con số 192000 kHz mà HAL/xplore báo |

- **192 MHz (xplore) và 600 MHz (PhoNetInfo) đều đúng** nhưng ở hai trạng thái khác nhau: CPU lúc rảnh
  chạy nguồn PLL3 192 MHz, lúc tải chạy PLL0 ≈ 600 MHz. `HAL::ECPUSpeed` luôn trả 192000, là số tĩnh,
  không phản ánh PLL.
- **Nguồn xung CPU** (`karap.dll@0xddc`): nếu `[0xC6033090] & 0x10` thì nguồn là PLL3 (nếu
  `[0xC6033130] & 0x4000`) hoặc xung tham chiếu 38,4; ngược lại nếu `[0xC6033120] & 2` thì nguồn là PLL0;
  nhân đôi nếu `[0xC60330B0] & 0x400`.
- **Bộ chia** trong `0xC6033004` (= 0x2491 lúc đầu): miền **A** = gốc / {1,3,4,6}[bit 7:6]
  (hiện /4 ≈ 149 MHz ở xung gốc, ≈196 MHz khi K=44); miền **B** = gốc / {1,6,8,12}[bit 10:9]
  (hiện /8 ≈ 75 MHz). **Miền A là xung bộ điều khiển SDRAM** (thử nghiệm đổi A ở cả hai chiều đều làm
  máy chết). Miền B không phải RAM nhưng có trần ≈100 MHz.
- **Các trạng thái DVFS của PLL0:** trên cùng N=8 M=140 (0x1188); giữa N=6 M=82 (0x0A46 ≈ 450 MHz);
  thấp N=1 M=26 (0x0341). OS đổi qua lại theo tải (`dvfs_engine.dll`, policy AVGn/MAW/Boost).
- **Điện áp lõi không chỉnh được** từ phía Symbian (xem mục 5). Trần CPU là giới hạn ở điện áp gốc.
- Khóa PLL: con trỏ tại `0xC8004390` → `base`; `*(base+0x1F0)` bit 3 = PLL đã khóa.
- Chuỗi ghi PLL (giống `ecust.dll@0x1EF4`): ghi cấu hình PLL → ctl `0x9480` → `0xD400` → `0xD480` →
  chờ khóa.

## 3. Cơ chế vá (qua driver kernel `patcherShadow.ldd` của RomPatcher+)

App mở hai kênh: `RPatcherProbeChannel` (tên thiết bị `RomPatcherPlus.Driver`) và kênh của
`dvfs_interface.ldd` (có sẵn trong ROM). Ioctl của patcher: `105 = WriteBytes` (ghi vào ROM qua
shadow), `100 = FreeShadow` (trả trang về ROM thật). **Patcher chỉ ghi theo khối 16 byte.**

### 3.1 Đọc thanh ghi tùy ý

Vá thân hàm `DoControl(1)` của `dvfs_interface.ldd` (tại **0x8011E138**, 32 byte) thành
`cmp r1,#0; ldrne r0,[r1]; moveq r0,#0; bx lr`, rồi gọi `ReadReg(addr)`. `ReadOnce()` áp bản vá, gọi,
khôi phục.

### 3.2 Ghi thanh ghi tùy ý

`WriteOnce(addr,val)`: xin shadow, ghi đoạn mã kernel (6 lệnh: tắt IRQ/FIQ và ép SVC32, nạp địa chỉ,
nạp giá trị, `strh`, khôi phục CPSR, `bx lr`) kèm 2 từ dữ liệu, gọi `ReadReg(0)` để chạy nó, ghi lại thân
hàm gốc, `FreeShadow`. Ghi 16 bit (`strh`) vì trường chia của `0xC6033004` nằm ở 16 bit thấp.

### 3.3 Vá `SetPll` của OS (cơ chế chính để ép xung)

Trong `power_resources.dll` tìm chữ ký 4 từ `e1a01a87 e1a01aa1 e59f6b6c e0800281` (kèm hai lệnh phía
trước `mov r6,r1` và `mov r7,r2`) trong vùng 0x800AB800–0x800AF900. Trên firmware này nó ở
**0x800ADEE8**. Bản vá:

```
cmp   r7,#140
addeq r7,r7,#K
ldr   r6,[pc,...]
add   r0,r0,r7,lsl #5
```

Khi OS tự đặt PLL0 ở mức trên cùng (M == 140), nó dùng **M+K** qua quy trình an toàn của chính nó. Các
mức khác (M=82, M=26…) không bị động tới. Phục hồi bằng cách ghi lại 4 từ gốc. Bản vá tồn tại sau khi
thoát app và mất khi khởi động lại. Sau khi giữ xung, app **không đóng** kênh patcher/dvfs để không làm
rớt bản vá.

### 3.4 Các lớp bảo vệ

- `DoSetPll` từ chối nếu N≠8, M ngoài 120..198, hoặc PLL hiện tại ngoài khoảng (OS đang chuyển mức).
- `RampTo` tăng M từng bước 2, **đọc lại PLL trước mỗi bước**, dừng nếu giá trị khác giá trị mình ghi.
- Không bao giờ hạ xung, hạ bộ chia hay trả lại khi đang chạy.
- Không đưa K>0 lên khi bộ chia miền A không còn /4.
- Cờ "đang thử" ghi xuống đĩa và flush trước khi chạm thanh ghi; lần sau thấy cờ còn thì biết lần trước
  treo (`C:\data\e72oc_state2.txt`).

## 4. Kiến trúc mã nguồn

```
group/E72Oc.mmp, bld.inf      UID3 0xE0A1D4C5, capability PowerMgmt WriteDeviceData ReadDeviceData CommDD
src/E72OcApp.cpp, Document    khung app (không đổi)
src/E72OcAppUi.cpp            AppUi: chuyển view Main / Dev, phím Back (chống nhấn đúp 350 ms)
src/E72OcMainView.cpp         giao diện v44 (từ v43): vẽ tay bằng CWindowGc, 320x240 và 240x320
src/E72OcContainer.cpp        giao diện cũ (v42), nay là chế độ "Dành cho nhà phát triển"
src/E72OcEngine.cpp           toàn bộ logic ép xung, đo, thử nghiệm (~3300 dòng)
src/E72OcStrData.h            67 chuỗi × 3 ngôn ngữ, sinh bởi tools/gen_strings.py
src/E72OcPatchData.h          nội dung Always_Max_CPU_Speed.rmp nhúng vào app
inc/E72OcEngine.h             API công khai của engine
data/E72Oc.rss                resource, caption OverDrive, softkey Select/Back
```

### 4.1 Giao diện v44 *(xem thêm kiến trúc giao diện đa bố cục v47–v68 tại mục 6.6)*

- Vẽ hoàn toàn bằng code (`CWindowGc`), tự xuống dòng, bố cục tính theo kích thước thật nên chạy cả hai
  hướng màn hình. Chuỗi lưu dạng mảng `TUint16` do Python sinh nên không phụ thuộc mã hóa file nguồn.
- Cài đặt (ngôn ngữ, mức mặc định) lưu ở `C:\data\e72oc_ui.txt`.
- Áp dụng xung là **đồng bộ** (gọi `SetRequestedK(K)` rồi `RunAndLogL`), mất khoảng một phút, màn hình
  hiện trang "Đang áp dụng", xong hiện trang kết quả (khóa phím 1,2 giây). Mỗi lần mở app chỉ chạy được
  một lần vì các kênh driver được giữ mở.
- Kết quả: `GetApplyResult` trả trạng thái (giữ được xung / hơi tụt / sập / thất bại).

### 4.2 Engine

Luồng `RunAndLogL` → `Phase2ReadRegsL` (mở patcher + dvfs, tự kiểm tra thân ROM khớp bản gốc, thử NO-OP,
áp bản vá đọc, đọc whitelist thanh ghi) → `SampleLoop` hoặc `Stage3Auto` → rollback bản vá đọc.

`Stage3Auto` theo thứ tự: tìm `SetPll` bằng chữ ký; đọc `state2`; đưa OS lên mức trên cùng (tạo tải CPU);
đo gốc chỉ khi PLL xác nhận N=8 M=140; xử lý K cố định (kẹp theo trần); vá `SetPll` rồi ramp lên
M=140+K; kiểm tra xung thật (`VerifyLockOrDrop`, nếu sập thì hạ ngay về K=44 bằng `DropToK44`);
cập nhật tóm tắt.

Hàm quan trọng: `MeasureMhz`, `MeasureMemMBs`, `MeasureGameLike`, `ReadOnce/WriteOnce`, `DoSetPll`,
`DoSetPllN`, `RampTo`, `WaitPllStable`, `RecoverTop`, `FinalizeToBase`, `StateRead/StateWrite`,
`PllIs`, `PllKHz`, `ClockSnapshot`, `StabilityTestImpl`, `SampleLoop`, `BusExperiment`,
`FindSetPll`, `SetPllWrite`, `SetPllIsOurPatch`, `ExecOnce` (mã kernel đọc CP15/PMU),
`Check3004Safe`, `BestLoopMhz`, `DropToK44`, `VerifyLockOrDrop`, `SpinStart/SpinStop`.

Hằng số quan trọng: `KBody=0x8011E138`, `KPllReg=0xC6032604`, `KPllCtl=0xC603260C`,
`KLockBaseAddr=0xC8004390`, `KMaxK=56`, `KBaseM=140`, `KSetPllOrig[4]`.

API công khai: `SetRequestedK, GetSummary, MaxFixedK, SetSampleSecs, RunStabilityTest, SetAutoAll,
SetBusTest, BusTestLocked, RunAndLogL, LogRaw, SetForceHighK, SampleStatus, SampleAbort,
GetApplyResult, RunLocked, SetRunLock`.

### 4.3 File trạng thái trên máy *(bản v44 dùng `C:\data\`; từ v48+ chuyển vào thư mục riêng `C:\private\e0a1d4c5\`, xem mục 6.6)*

| File | Nội dung |
|---|---|
| `e72oc_log.txt` | Log, ghi nối tiếp mỗi lần chạy |
| `e72oc_state2.txt` | "trần đang_thử strike": K phải < trần; cờ đang thử xóa sau khi xong; chỉ treo/reboot thật mới để lại cờ |
| `e72oc_fixed.txt` | Dự phòng: một số K khi không chọn từ giao diện |
| `e72oc_bus.txt` | "1" = đã/đang thử bus (khóa mục thử bus) |
| `e72oc_ui.txt` | Cài đặt giao diện: ngôn ngữ, xung mặc định, cỡ chữ (v44) |
| `e72oc_expNN.txt`, `e72oc_exp_summary.txt`, `e72oc_expst35.txt` | Log riêng, tóm tắt và trạng thái từng thử nghiệm (chế độ nhà phát triển) |
| `e72oc_timer_off.txt` | Nếu tồn tại: tắt đồng hồ nổi |

### 4.4 Patch RomPatcher+

`patch/Always_Max_CPU_Speed.rmp`, định dạng `SnR:<file>:<hex tìm>:<hex thay>`:

```
SnR:sys\bin\dvfs_hal.dll:F0412DE974609FE574709FE50180A0E1:6400A0E31EFF2FE10000A0E10000A0E1
```

Tìm `push {r4-r8,lr}; ldr r6,[pc,#0x74]; ldr r7,[pc,#0x74]; mov r8,r1`, thay bằng
`mov r0,#100; bx lr; nop; nop`. Chữ ký khớp đúng một chỗ trong `dvfs_hal.dll` (offset 0x9A4). Hàm duyệt
mảng yêu cầu hiệu năng của các policy lấy giá trị lớn nhất; sau khi vá nó luôn trả 100 nên OS luôn ở mức
trên cùng. Chưa chứng minh được đơn vị trả về là phần trăm (engine DVFS dùng 0x64/0x19 như phần trăm, nhưng
chưa lần ra nơi tiêu thụ giá trị); hiệu quả giữ xung được đo bằng thử nghiệm "Đo giữ xung"
(xem [DEVELOPER_MODE.md](DEVELOPER_MODE.md)). Khi dùng chung với bản vá K, OS lên M=140 thì `SetPll` đã vá cộng thêm K.

## 5. Điện áp và bus: những gì đã loại trừ

- `power_resources.dll` chỉ có các regulator phụ (Vaux1/Vaux2/VMEM/eMMC), **không có điều khiển điện áp
  lõi CPU**. `EClockSdram` chỉ là cờ phần mềm (lớp `DPowerSwClock`), không chạm phần cứng.
- Bootloader (`core.fpsx`) có hiệu chuẩn VCore theo từng chip qua PMIC "Gazoo"; điện áp do bootloader và
  modem (qua tin ISI) quản lý, phía Symbian không có đường ghi trực tiếp. Suy luận: trần ≈795–800 MHz là
  điện áp "normal" đã hiệu chuẩn cho 597 MHz.
- Không có thanh ghi SDRAM/EMIF/DDR trong bất kỳ driver nào của ROM; xung và timing RAM do bootloader đặt.
- `0xC6060xxx` là bộ điều khiển ngắt (IRQ), không phải RAM. Khối `0xC6040280..` là GPIO.
- `cpumonitor.dll` chỉ đo tải (đầu vào của DVFS), không đặt xung hay điện áp. `empmIsaIf.dll` gửi tin
  ISI sang modem khi đổi mức hiệu năng (chưa giải mã).
- Kết luận: không còn đường an toàn để ép xung thêm bằng thanh ghi chia/áp; chỉ những viên chip tốt (golden sample) mới có thể thử `K` tuỳ chọn tới `52` (`819 MHz`, Bus RAM `205 MHz`) qua cơ chế kiểm chứng thực tế và tự hạ an toàn của v45.

## 6. Kiến trúc nâng cấp ở bản v45 (Version 2.0)

### 6.1 Khóa PLL0 nguyên tử trong kernel (`CFastKernelSession`)
Ở các bản v14–v44, `DoSetPll` tách rời 4 lệnh ghi (`KPllReg`, `0x9480`, `0xD400`, `0xD480`) thành 4 lần gọi từ user-mode cách nhau `BusyMs(20)` (trong đó `BusyMs` còn gọi `DrawNow() + WsSession().Flush()` giữa lúc `PLL0` và Bus SDRAM đang khóa lại, kèm hàng trăm lần `FreeShadow`/`WriteBytes` và cấp phát buffer `1,5 MB`). Điều này gây **nhoè màn hình** (LCD DMA đọc SDRAM đúng lúc xung miền A chập chờn) và **khởi động lại** khi bộ nhớ vừa chạy tác vụ nặng.

Bản v45 đối chiếu hàm gốc `SetPllDirect` (`0x800ADEC0` trong `power_resources.dll`) và cài đặt `CFastKernelSession`:
- Mở trang shadow duy nhất 1 lần cho phiên làm việc: `KFastBody[8]` tại `0x8011E138` nhảy sang `KFastHelper[32]` (`128 byte` tại `0x8011E190..0x8011E20F`, dừng trước `HandleMsg` ở `0x8011E214`).
- Khi `aArg < 0x80000000`: che toàn bộ ngắt `IRQ + FIQ` (`cpsid if`), kiểm tra thanh ghi `KPllReg` khớp giá trị mong đợi `r1[31:16]`, thực hiện liên hoàn `KPllReg -> delay 128 vòng -> 0x9480 -> delay -> 0xD400 -> delay -> 0xD480`, mở lại `CPSR`, chờ bit khóa `[[0xC8004390]+0x1F0] & 8`, rồi trả kết quả về user-mode.
- Trước khi chạm `PLL0`, giao diện luôn `Flush()` và chờ `40 ms` (> 1 chu kỳ quét màn hình; panel quét `16,53 ms`, số `32,88 ms` ghi trước đây là nhịp khi lỡ một lần quét) để bộ điều khiển LCD hoàn tất khung hình. Thời gian áp dụng giảm từ ~50 giây xuống **~1,5 giây**, 0 nhoè hình.

### 6.2 Vá 2 điểm `dvfs_hal.dll` (`Always_Max_CPU_Speed.rmp` & tích hợp trực tiếp)
Dịch ngược `dvfs_hal.dll` (`code_addr = 0x8011A218`, XIP header `0x78`):
- `UpdatePerformance` (`0x8011AD70`) gọi `QuantizePerf` (`0x8011A990`, file offset `0x7F0`) tính `iQuantized` (`[this+0x54]`), sau đó gọi `HasPerfChanged` (`0x8011ACB8`) so sánh `iQuantized != iLastSetPerf` (`[this+0x50]`) **trước** khi gọi `GetMaxPolicyPerf` (`0x8011AB44`, file offset `0x9A4`).
- Nếu chỉ vá `0x8011AB44` trả `100`, mỗi khi tải CPU < 100% thì `iQuantized` mang giá trị `32` hoặc `75` khác với `iLastSetPerf` (`100`), làm `HasPerfChanged` luôn trả `1` và gọi `SetPerfLevel(100)` (`PRM::ChangeResourceState` + `BTrace`) liên tục ở mọi chu kỳ DVFS.
- Bản v45 vá **đồng thời cả `0x8011A990` và `0x8011AB44`** thành `mov r0, #100; bx lr`: `iQuantized` luôn là `[100, 100]`, sau lần nâng đầu tiên `HasPerfChanged` trả `0` hoàn toàn êm. App tự khóa trực tiếp 2 điểm này trong RAM *trước* khi nâng `PLL0` để tránh nhảy xung lạnh gây sập về ~165 MHz.

### 6.3 Đóng kênh sạch, Đổi mức liên tiếp & Reset 100% về gốc (`ResetToStock`)
Dịch ngược `patcherShadow.ldd` (`0x8358..0x8404`) chứng minh hàm đóng kênh `DLogicalChannelBase::~DLogicalChannelBase` **không** giải phóng các trang `Epoc::AllocShadowPage` đã tạo; chỉ ioctl `100` (`FreeShadow`) mới thu hồi trang shadow. Do đó v45 đóng cả 2 kênh `dv` và `pc` ngay cuối mỗi lệnh, cho phép áp dụng lại không giới hạn số lần và cung cấp `ResetToStock`: hạ êm `PLL0` từng bước `-2` về `M=140` (`597 MHz`), khôi phục nguyên bản `SetPll`, `dvfs_hal.dll`, `dvfs_interface.ldd`, gọi `FreeShadow` cho cả 3 vùng và xác nhận khớp byte ROM XIP 100%.

### 6.4 Các file cấu hình mới ở v45–v46 (`C:\data\`)
- `e72oc_stock.txt`: `<N_gốc> <M_gốc> <div3004_gốc>` — được đọc và lưu tự động ngay bước 1 của bài đo lần đầu (trước khi chạm bất kỳ thanh ghi nào), đảm bảo chức năng **Reset** luôn khôi phục chính xác mức xung mặc định riêng của từng chiếc máy.
- `e72oc_ui45.txt`: `<ngôn_ngữ 0..2> <K_mặc_định> <cỡ_chữ 0..4> <giữ_xung_max 0..1>`
- `e72oc_calib.txt`: `<đã_đo 0..1> <K_đạt_cao_nhất> <trần_lỗi_K> <đang_thử_K> <K_khuyên_dùng>`
- `e72oc_customk.txt`: danh sách các mức `K` (`1..52`) người dùng từng tự nhập.

### 6.5 Chế độ cố ép cao `Turbo N=5` (`800–832 MHz`) & Vá 8 từ `SetPll` ở v46
Ở hệ số gốc `N=8` (`F_pfd = 38,4 / 9 = 4,27 MHz`), bộ so pha của `PLL0` trượt khóa (`~165 MHz`) ở mốc `M>=187` (`798 MHz`), khiến v45 tự hạ các mức `K>=47` về `K=44`. Dựa trên số đo thực tế từ `Exp7` và `Exp17` (`(N=5, M=125) = 800 MHz` và `(N=5, M=126) = 806,4 MHz` chạy sạch không sập), bản v46 bổ sung:
- Với `K = 47..52`: tự chuyển miền chia phụ B trong `0xC6033004` từ `/8` sang `/12` (`0x2491 -> 0x2691`, giữ miền B ở `~67 MHz < 100 MHz`) và đặt `PLL0` sang **`N=5`, `M=125..130`** (`F_pfd = 6,40 MHz`, đạt **`800, 806, 813, 819, 826, 832 MHz`**).
- Bản vá `SetPll` tại `0x800ADEE8` mở rộng lên **8 từ (`32 byte` chẵn khối 16 byte)**: `cmp r7, #stockM; moveq r0, #targetN; ldr r6, [pc, #2924]; moveq r7, #targetM; add r1, r0, r7, lsl #5; ...` hỗ trợ đồng thời cả `N=stockN` lẫn `N=5`.
- Hàm `TryLockLevelNoLag` thử khóa tối đa **4 lần** (kèm chờ hồi pha VCO `640 ms`) và giữ nguyên mức ép xung miễn là tốc độ CPU thực `>= 88%` kỳ vọng (không bị sập lag); chỉ khi thực sự bị lag mới hạ lùi từng nấc 1 (`K-1`, `K-2`...).

### 6.6 Nâng cấp từ v47 đến v68 (Lưu trữ Private, Tự đo `tối đa − 1` & Giao diện đa bố cục Live Preview)
- **Lưu trữ sạch hoàn toàn trong thư mục riêng (`C:\private\e0a1d4c5\`):** Từ v48 trở đi, toàn bộ cấu hình ứng dụng chuyển từ `C:\data\e72oc_*.txt` sang thư mục riêng (có tự động dọn file legacy cũ ở lần khởi chạy đầu tiên), đảm bảo gỡ app sẽ sạch 100%:
  - `ui.cfg` (schema `68`, 8 trường): `<gLang 0..2> <gDefK> <gFontLvl 0..8 -> cỡ 10..18> <gKeepDvfsMax 0..1> <gTheme 0..11 -> C1..C12> <gLayout 0..2 -> L5/L4/L1> <gFontBold 0..1> 68`.
  - `calib.cfg`: `<đã_đo 0..1> <K_tối_đa_đạt> <trần_lỗi_K> <đang_thử_K> <K_khuyên_dùng>`.
  - `stock.cfg`: `<N_gốc> <M_gốc> <div3004_gốc>` đọc ở bước đầu trước khi ghi thanh ghi.
  - `customk.cfg`: danh sách mức `K` (`1..52`) người dùng tự nhập thêm.
- **Thuật toán chốt mức an toàn riêng theo từng lô chip (`ComputeRecommendedK`):** Do sai số silicon và điện áp `VCore` hiệu chuẩn theo từng chiếc E72 (máy chạy ổn định tới `K=44`, máy khác chỉ tới `K=33`), bài tự đo bước qua từng nấc tải thật và chốt **`Mức ổn định nên dùng = Mức tối đa vẫn ổn định − 1`** (thay vì trừ sâu), áp dụng ngay sau khi đo xong. Mức tối đa vẫn ổn định hiển thị đúng nhãn xanh **`Ngưỡng ổn định`** trong màn hình Chọn mức xung; chỉ cảnh báo đỏ từ mức vượt ngưỡng trở lên.
- **Hệ thống giao diện vẽ tay `CWindowGc` v68 (`E72OcMainView.cpp`):**
  - **3 bố cục chuyển đổi trực tiếp:** `L5` (mặc định: đồng hồ 3 màu có vạch chia thể thao + kim mũi tên hướng tâm `K1` viền tương phản cao), `L4` (thanh cockpit ngang trên đỉnh + danh sách 100% chiều rộng), `L1` (cột đôi `35% / 65%`).
  - **12 bảng màu (`C1`–`C12`):** 8 tông sáng dịu + 4 tông tối kỹ thuật, mặc định **`C2` (Trắng sứ tinh khôi)**, cỡ chữ số `10–18` (mặc định **`12`**), **In đậm: `Tắt`** mặc định, **Giữ xung tối đa: `Bật`** mặc định.
  - **Bảng cài đặt nổi trong suốt (Live Preview Dock):** Vẽ phủ bán trong suốt ngay trên giao diện chính thật (`FillSmoothRR` alpha), giúp người dùng đổi bố cục, màu sắc, cỡ chữ, in đậm và ngôn ngữ thấy thay đổi tức thì theo từng phím bấm.
  - **Thanh phân cách `N3` & hiển thị rõ ràng:** Loại bỏ dấu chấm tròn, thay bằng thanh 3 ô có vạch ngăn đổi màu (`XXX MHz │ K=XX │ +XX%`), toàn bộ mức ghi chuẩn `K=XX`, phần Chi tiết tách 2 dòng `Bật` / `Tắt`, hộp xác nhận 2 dòng căn giữa sau cả đo tự động và áp dụng nhanh.
  - **Biểu tượng ứng dụng mới (`gfx/E72Oc_icon.svg` — Icon 11):** Chip CPU 3D bạc-xanh kết hợp đồng hồ tốc độ 3 màu chuẩn SVG Tiny 1.1 tương thích `mifconv` S60v3 FP2.
