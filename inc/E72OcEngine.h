// OverDrive v45 - E72 OC Engine
// Supports:
//  - Atomic IRQ-masked kernel PLL0 strobe (zero LCD DMA / WSERV blur, single shadow page session)
//  - Built-in 2-point dvfs_hal.dll Max-Speed lock (QuantizePerf + GetMaxPolicyPerf)
//  - Instant multi-apply & 100% clean ResetToStock without rebooting or reopening the app
//  - Safe First-Run Auto-Calibration with reboot breadcrumb recovery
//  - Full backwards compatibility with Developer Mode (v42 experiments & background sampling)

#ifndef E72OCENGINE_H
#define E72OCENGINE_H

#include <e32std.h>
#include <e32base.h>
#include <f32file.h>

const TBool KEnableXipScan = EFalse;

class RPatcherProbeChannel : public RBusLogicalChannel
    {
public:
    TInt Open();
    TInt WriteBytes(TUint32& aAddr, const TDesC8& aBytes)
        { return DoControl(105, (TAny*)&aAddr, (TAny*)&aBytes); }
    TInt FreeShadow(TUint32& aAddr, TUint32& aLen)
        { return DoControl(100, (TAny*)&aAddr, (TAny*)&aLen); }
    };

class RDvfsProbeChannel : public RBusLogicalChannel
    {
public:
    TInt Open();
    TInt ReadReg(TUint32 aAddr) { return DoControl(1, (TAny*)aAddr); }
    };

struct TE72OcResult
    {
    TE72OcResult() { Reset(); }
    void Reset()
        {
        iLoadDriverErr = 0; iOpenPatcherErr = 0; iDvfsPresent = EFalse; iOpenDvfsErr = 0;
        iMachineUid = 0; iFirmware.Zero();
        iHalReportedKhz = 0; iCpuSpeedKhz = 0; iRomDumped = 0; iMeasuredCoreKhz = 0; iMeasureSamples = 0; iMeasureSpreadPct = 0;
        iScanRan = EFalse; iBodyHits = 0; iBodyAddr = 0; iSramHits = 0; iSramAddr = 0;
        }
    TInt     iLoadDriverErr;
    TInt     iOpenPatcherErr;
    TBool    iDvfsPresent;
    TInt     iOpenDvfsErr;

    TUint32  iMachineUid;
    TBuf<32> iFirmware;

    TInt     iCpuSpeedKhz;
    TInt     iRomDumped;
    TInt     iHalReportedKhz;
    TUint32  iMeasuredCoreKhz;
    TInt     iMeasureSamples;
    TInt     iMeasureSpreadPct;

    TBool    iScanRan;
    TInt     iBodyHits;
    TUint32  iBodyAddr;
    TInt     iSramHits;
    TUint32  iSramAddr;
    };

// v45: Live hardware/ROM state (instant user-mode XIP check, 0 driver overhead)
struct TLiveClockState
    {
    TBool iSupported;     // ETrue on Nokia E72 RM-530 (0x20014DD0) with matching ROM signatures
    TBool iActive;        // ETrue if SetPll shadow patch is currently active with K > 0
    TInt  iK;             // Current active K (0 if stock)
    TInt  iMhz;           // Current top PLL0 frequency in MHz
    TInt  iStockMhz;      // Measured factory stock MHz of this specific unit (e.g. 597 MHz)
    TBool iDvfsMaxOn;     // ETrue if dvfs_hal.dll Max-Speed lock is active in shadow RAM
    };

// v45: Result of fast Apply / Reset
enum TFastState
    {
    EFastFail = 0,        // Driver / ROM check failed or could not reach top OP
    EFastOk = 1,          // Applied exact requested K & verified real CPU speed
    EFastDropped = 2,     // Requested K collapsed/failed -> automatically stepped down to safe iAppliedK
    EFastUnstable = 3,    // Could not stabilize -> reverted cleanly to stock 597 MHz
    EFastResetOk = 4      // Restored 100% to fresh-boot stock state (597 MHz, 0 shadow patches)
    };

// v69: Full hardware delta telemetry (Stock vs Applied across CPU, LPDDR1 RAM, VCore, L3/DomB, DISPC, DVFS)
struct TOcTelemetry
    {
    TInt  iStockCpuMhz;
    TInt  iCpuMhz;
    TInt  iMeasuredCpuMhz;
    TBool iIs2x;

    TInt  iStockRamMhz;
    TInt  iRamMhz;
    TInt  iMaxRamMhz;      // Unit's verified max stable LPDDR1 RAM clock (e.g. 392 / 407 / 415 MHz)
    TInt  iRamTimingTier;  // 0 = Stock, 1 = JEDEC+ (J9C1+A0+RFR), 2 = Max (J9C2+A0+NoPwd+RFR)

    TInt  iStockVCoreMv;
    TInt  iVCoreMv;

    TInt  iStockDomAMhz;
    TInt  iDomAMhz;
    TInt  iStockDomBMhz;
    TInt  iDomBMhz;
    TInt  iDomBDiv;

    TInt  iStockDispcMhz;
    TInt  iDispcMhz;
    TInt  iDispcDiv;

    TBool iDvfsMaxOn;
    TBool iDvfsLocked2x;
    TInt  iPanel;          // v70: 0 = off, 1 = 60 Hz panel fix live, 2 = patched but not live yet, -1 = failed
    };

struct TFastApplyResult
    {
    TInt iState;          // TFastState
    TInt iRequestedK;
    TInt iAppliedK;
    TInt iAppliedMhz;
    TInt iMeasuredMhz;    // Real CPU MHz verified via independent RTC timer
    TBool iDvfsMaxOn;
    TInt iPatcherErr;
    TInt iDvfsErr;
    TOcTelemetry iTel;
    };

// v45: First-run calibration result & progress callback
// Progress callback is ONLY invoked between levels while PLL0 is 100% locked & stable!
// v69: aTestingK >= 0 = CPU step (K); aTestingK < 0 = LPDDR1 RAM bus step (-PLL3_M)!
typedef void (*TCalibProgressFn)(TInt aStep, TInt aTotalSteps, TInt aTestingK, TInt aTestingMhz, TAny* aPtr);

struct TCalibResult
    {
    TBool iSuccess;       // ETrue if calibration succeeded (or recovered from reboot breadcrumb)
    TBool iRecoveredFromReboot; // ETrue if previous run rebooted at iCeilingK
    TInt  iStockMhz;      // Measured factory baseline MHz for this phone (saved for exact Reset!)
    TInt  iMaxPassedK;    // Highest K that passed speed + ALU + RAM verification
    TInt  iRecommendedK;  // Optimal safe default K for this unit (with safety margin)
    TInt  iRecommendedMhz;
    TInt  iCeilingK;      // First K that failed/rebooted (999 if passed up to 62)
    TInt  iMaxRamMhz;     // Highest stable LPDDR1 RAM bus clock for this unit (300..415 MHz)
    TInt  iPatcherErr;
    TInt  iDvfsErr;
    TOcTelemetry iTel;
    };

class E72OcEngine
    {
public:
    // --- v69 Fast User-Mode Operations (2x CPU up to 1037M, independent LPDDR1 RAM up to 415M, full telemetry) ---
    static TInt StockMhz();
    static TInt MhzForK(TInt aK);
    static TInt PctForK(TInt aK);
    static TInt UnitMaxRamMhz();
    static void GetProfileTelemetry(TInt aK, TOcTelemetry& aOut);
    static void QueryLiveState(TLiveClockState& aOut);
    static void ApplyClockFast(TInt aK, TBool aKeepDvfsMax, TInt aSafeFallbackK, TFastApplyResult& aOut);
    static void ResetToStock(TFastApplyResult& aOut);
    static TBool SetDvfsMaxLockOnly(TBool aEnable);

    // v70: panel fix for 24/32-bit windows (d_display.ldd words 0x8019823c + 0x8019161c).
    // SetPanelWanted only stores the preference; SetPanelNow also applies it to a running overclock.
    static void SetPanelWanted(TBool aOn);
    static TInt SetPanelNow(TBool aOn); // returns TOcTelemetry::iPanel

    // v45 First-Run Auto-Calibration & Reboot Breadcrumb Recovery
    static TBool CheckCalibrationBreadcrumb(TCalibResult& aOut);
    static void RunCalibration(TCalibProgressFn aProgFn, TAny* aProgPtr, TBool aKeepDvfsMax, TCalibResult& aOut);

    // --- Legacy / Developer Mode API (kept 100% intact) ---
    static void RunAndLogL(TE72OcResult& aOut);
    static void SetRequestedK(TInt aK);
    static void SetForceHighK(TBool aOn);
    static void GetSummary(TDes& aOut);
    static void SetSampleSecs(TInt aSecs);
    static void SampleStatus(TInt& aTag, TInt& aRemain);
    static void SampleAbort();
    static void SetOverlay(TBool aOn);
    static void SpinStart(TInt aMinutes);
    static void SpinStop();
    static TBool SpinRunning();
    static TInt RunStabilityTest(TInt aSecs, TDes& aSummary);
    static void SetAutoAll(TBool aOn);
    static void SetBusTest(TBool aOn);
    static TBool BusTestLocked();
    static void GetApplyResult(TInt& aK, TInt& aMhz, TInt& aState);
    static TBool RunLocked();
    static void SetRunLock(TBool aOn);
    static TInt MaxFixedK();

    static void WriteLogL(const TE72OcResult& aResult, const TDesC8& aStage);
    static void LogRaw(const TDesC8& aText);
    static void SetLogEnabled(TBool aOn);

    static void ExpInit();
    static TInt ExpCount();
    static TInt ExpId(TInt aIdx);
    static TInt ExpRisk(TInt aId);
    static void ExpName(TInt aId, TDes& aOut);
    static TInt ExpStatus(TInt aId);
    static TInt ExpNextId();
    static void RunExperimentL(TInt aId);
    static void ExpResult(TDes& aOut);
    static TBool ExpNeedsReboot();
    static void SetProgressCb(void (*aCb)(TAny*), TAny* aPtr);
    static void KeepAwake();

private:
    static void ProbeReadinessL(TE72OcResult& aOut);
    static void ProbeIdentityL(TE72OcResult& aOut);
    static void MeasureFrequencyL(TE72OcResult& aOut);
    static void ScanXipL(TE72OcResult& aOut);
    static void DumpRomL(TE72OcResult& aOut);
    static void MeasureDvfsL(TE72OcResult& aOut);
    static void Phase2ReadRegsL(TE72OcResult& aOut);
    };

#endif
