// ============================================================================
// E72DeepHwProbe v1.0 — 100% READ-ONLY Deep Hardware & PMIC/L220/SDRC Probe
// Target: Nokia E72 (RM-530, firmware 091.004, RapuYama ARM1176JZF-S)
// Safety: ZERO writes to ANY hardware config register (PMIC/PLL/L220/SDRC).
//         Only uses OverDrive-proven patcherShadow.ldd + dvfs_interface.ldd
//         for read-only MMIO/CP15 inspection and OS-native karap.dll CbusRead,
//         restoring exact ROM bytes & FreeShadow() cleanly before exit.
// Log:    E:\E72_DeepProbe.txt (fallback: C:\data\E72_DeepProbe.txt)
// ============================================================================

#include <e32std.h>
#include <e32base.h>
#include <f32file.h>
#include <hal.h>

// ---- Minimal LDD channel wrappers (identical to OverDrive v68) ----
_LIT(KPatcherFile, "patcherShadow.ldd");
_LIT(KPatcherName, "RomPatcherPlus.Driver");
_LIT(KDvfsFile,    "dvfs_interface.ldd");
_LIT(KDvfsName,    "dvfs_interface");

class RPatcherChannel : public RBusLogicalChannel
    {
public:
    TInt Open()
        {
        return DoCreate(KPatcherName, TVersion(0, 0, 0), KNullUnit, NULL, NULL, EOwnerProcess);
        }
    TInt WriteBytes(TUint32& aAddr, const TDesC8& aBytes)
        {
        return DoControl(105, (TAny*)&aAddr, (TAny*)&aBytes);
        }
    TInt FreeShadow(TUint32& aAddr, TUint32& aLen)
        {
        return DoControl(100, (TAny*)&aAddr, (TAny*)&aLen);
        }
    };

class RDvfsChannel : public RBusLogicalChannel
    {
public:
    TInt Open()
        {
        return DoCreate(KDvfsName, TVersion(0, 0, 0), KNullUnit, NULL, NULL, EOwnerProcess);
        }
    TInt Call(TUint32 aArg)
        {
        return DoControl(1, (TAny*)aArg);
        }
    };

// ---- ROM addresses & exact verified signatures (RM-530 091.004) ----
static const TUint32 KBodyAddr      = 0x8011e138u;
static const TUint32 KHelperAddr    = 0x8011e190u;
static const TUint32 KCbusReadAddr  = 0x8009da64u;
static const TUint32 KSetPllAddr    = 0x800adee8u;
static const TUint32 KDvfsQuantAddr = 0x8011a990u;
static const TUint32 KDvfsMaxAddr   = 0x8011ab44u;

static const TUint32 KBodyOrig[8] =
    {
    0xe92d4010u, 0xe1a04000u, 0xeb0000f9u, 0xe3a0100au,
    0xeb0000e1u, 0xe594106cu, 0xe8bd4010u, 0xea0000e2u
    };

static const TUint32 KHelperOrig[32] =
    {
    0xe92d4038u, 0xe3a03000u, 0xe1a04000u, 0xe58d3000u,
    0xe5900068u, 0xe3a01006u, 0xeb0000ddu, 0xe1a05000u,
    0xe5940058u, 0xe58d0000u, 0xe594005cu, 0xe3a02000u,
    0xe1a0100du, 0xeb000094u, 0xe1a00005u, 0xe8bd8038u,
    0xe92d4038u, 0xe3510000u, 0xe59dc010u, 0xe3a04000u,
    0x1a000004u, 0xe5802058u, 0xe1a0200cu, 0xe1a01003u,
    0xebffffe6u, 0xea000004u, 0xe58d2000u, 0xe590005cu,
    0xe3e02005u, 0xe1a0100du, 0xeb000083u, 0xe1a00004u
    };

static const TUint32 KCbusReadSig[4] =
    { 0xe92d4ff0u, 0xe24dd01cu, 0xe3a04000u, 0xe1a05001u };

// Linked & verified ARMv6ZK read-only kernel dispatcher:
//   KProbeBody   @ 0x8011e138 (exact 8 words = 32 bytes: 0x8011e138..0x8011e157)
//   KProbeHelper @ 0x8011e190 (exact 32 words = 128 bytes: 0x8011e190..0x8011e20f)
// Modes via DoControl(1, arg):
//   arg >= 0x80000000  : safe 32-bit read *(TUint32*)arg
//   arg == 0           : self-test -> returns 0x5A
//   arg == 0x1000..0x1003 : CP15 read (0=MIDR, 1=CTR, 2=SCTLR, 3=ACTLR)
//   arg == 0x2000..0x203F : karap.dll CbusRead(client=1, idx=arg&0x3F, &val)
//                           returns (err << 16) | (val & 0xFFFF)
static const TUint32 KProbeBody[8] =
    {
    0xe3510102u, 0x25910000u, 0x212fff1eu, 0xe3510000u,
    0x03a0005au, 0x012fff1eu, 0xea00000eu, 0xe12fff1eu
    };

static const TUint32 KProbeHelper[32] =
    {
    0xe3510a02u, 0x2a00000du, 0xe201000fu, 0xe3500003u,
    0x83e00000u, 0x812fff1eu, 0xe08ff180u, 0xe1a00000u,
    0xee100f10u, 0xe12fff1eu, 0xee100f30u, 0xe12fff1eu,
    0xee110f10u, 0xe12fff1eu, 0xee110f30u, 0xe12fff1eu,
    0xe92d4010u, 0xe24dd008u, 0xe3a00000u, 0xe58d0000u,
    0xe201103fu, 0xe3a00001u, 0xe1a0200du, 0xe59f4018u,
    0xe12fff34u, 0xe59d1000u, 0xe1a01801u, 0xe1a01821u,
    0xe1810800u, 0xe28dd008u, 0xe8bd8010u, 0x8009da64u
    };

// karap.dll CBUS register table metadata (dumped from 0x800a1cec in RM-530 091.004)
struct SCbusEntry { TUint8 iIdx; TUint8 iDev; TUint8 iReg; TUint8 iPerm; };
static const SCbusEntry KCbusTable[] =
    {
    {  1, 1, 0x00, 1 }, {  2, 1, 0x01, 2 }, {  3, 1, 0x02, 0 }, {  4, 1, 0x03, 0 },
    {  5, 1, 0x04, 1 }, {  6, 1, 0x05, 0 }, {  7, 1, 0x06, 0 }, {  8, 1, 0x08, 0 },
    {  9, 1, 0x09, 0 }, { 10, 1, 0x0a, 0 }, { 11, 1, 0x0d, 0 }, { 12, 1, 0x0e, 0 },
    { 13, 1, 0x0f, 0 }, { 14, 1, 0x10, 0 }, { 15, 1, 0x11, 0 }, { 16, 1, 0x13, 0 },
    { 17, 1, 0x14, 0 }, { 18, 1, 0x16, 1 }, { 19, 1, 0x17, 0 }, { 20, 1, 0x1c, 0 },
    { 21, 1, 0x1d, 0 }, { 22, 1, 0x1e, 0 },
    { 23, 2, 0x00, 1 }, { 24, 2, 0x01, 2 }, { 25, 2, 0x02, 1 }, { 26, 2, 0x03, 0 },
    { 27, 2, 0x04, 0 }, { 28, 2, 0x05, 0 }, { 29, 2, 0x06, 0 }, { 30, 2, 0x07, 0 },
    { 31, 2, 0x08, 0 }, { 32, 2, 0x09, 0 }, { 33, 2, 0x0a, 0 }, { 34, 2, 0x0c, 0 },
    { 35, 2, 0x0d, 1 }, { 36, 2, 0x0e, 0 }, { 37, 2, 0x0f, 0 }, { 38, 2, 0x10, 0 },
    { 39, 2, 0x11, 0 }
    };
static const TInt KCbusTableCount = (TInt)(sizeof(KCbusTable) / sizeof(KCbusTable[0]));

// ---- Helpers (zero static constructors — stack-safe for -nostdlib!) ----
static void WordsToBytes(const TUint32* aW, TInt aN, TDes8& aOut)
    {
    aOut.Zero();
    for (TInt i = 0; i < aN; ++i)
        {
        const TUint32 w = aW[i];
        aOut.Append((TUint8)(w & 0xffu));
        aOut.Append((TUint8)((w >> 8) & 0xffu));
        aOut.Append((TUint8)((w >> 16) & 0xffu));
        aOut.Append((TUint8)((w >> 24) & 0xffu));
        }
    }

static TBool IsRomSpan(TUint32 aAddr, TInt aWords)
    {
    TBool r1 = EFalse, r2 = EFalse;
    if (User::IsRomAddress(r1, (TAny*)aAddr) != KErrNone || !r1) return EFalse;
    if (User::IsRomAddress(r2, (TAny*)(aAddr + (TUint32)(aWords * 4 - 4))) != KErrNone || !r2) return EFalse;
    return ETrue;
    }

static TBool RomEquals(TUint32 aAddr, const TUint32* aRef, TInt aWords)
    {
    if (!IsRomSpan(aAddr, aWords)) return EFalse;
    const volatile TUint32* p = (const volatile TUint32*)aAddr;
    for (TInt i = 0; i < aWords; ++i)
        {
        if (p[i] != aRef[i]) return EFalse;
        }
    return ETrue;
    }

static __attribute__((noinline)) TUint32 AsmLoop(TUint32 aIter)
    {
    TUint32 x = 1;
    __asm__ volatile(
        "1:\n\t"
        ".rept 32\n\t"
        "add %1, %1, %1\n\t"
        ".endr\n\t"
        "subs %0, %0, #1\n\t"
        "bne 1b\n\t"
        : "+r"(aIter), "+r"(x)
        :
        : "cc");
    return x;
    }

static TInt MeasureCpuMhzApprox(TUint32 aIter)
    {
    TTime t0, t1;
    t0.UniversalTime();
    AsmLoop(aIter);
    t1.UniversalTime();
    TInt64 us = t1.MicroSecondsFrom(t0).Int64();
    if (us <= 0) us = 1;
    // 33.22 cycles/iter calibrated on real E72 ARM1176JZF-S
    return (TInt)(((TInt64)aIter * 3322) / (us * 100));
    }

static TInt PllMhzFromReg(TUint32 aReg)
    {
    const TInt n = (TInt)(aReg & 0x1fu);
    const TInt m = (TInt)((aReg >> 5) & 0x7ffu);
    return (TInt)(((TInt64)38400 * m + ((n + 1) * 500)) / ((TInt64)(n + 1) * 1000));
    }

// Crash-proof immediate-flush logger (opens/appends/flushes/closes on every write)
struct SLogger
    {
    RFs* iFs;
    TFileName iPath;

    __attribute__((noinline)) void Init(RFs& aFs)
        {
        iFs = &aFs;
        TBuf<32> dir;
        dir.Copy(_L("E:\\E72_DeepProbe\\"));
        TInt mk = iFs->MkDirAll(dir);
        if (mk != KErrNone && mk != KErrAlreadyExists)
            {
            dir.Copy(_L("C:\\data\\E72_DeepProbe\\"));
            iFs->MkDirAll(dir);
            }
        TEntry e;
        TInt runIdx = 1;
        for (runIdx = 1; runIdx <= 99; ++runIdx)
            {
            iPath.Format(_L("%Srun_%02d.txt"), &dir, runIdx);
            if (iFs->Entry(iPath, e) != KErrNone)
                break;
            }
        RFile f;
        if (f.Replace(*iFs, iPath, EFileWrite | EFileStreamText) == KErrNone)
            f.Close();
        }

    __attribute__((noinline)) void Append(const TDesC8& aText)
        {
        if (!iFs) return;
        RFile f;
        TInt err = f.Open(*iFs, iPath, EFileWrite | EFileStreamText);
        if (err == KErrNotFound)
            err = f.Create(*iFs, iPath, EFileWrite | EFileStreamText);
        if (err == KErrNone)
            {
            TInt pos = 0;
            f.Seek(ESeekEnd, pos);
            f.Write(aText);
            f.Flush();
            f.Close();
            }
        }
    };

// Single-session read-only kernel probe harness
struct SProbeSession
    {
    RPatcherChannel iPc;
    RDvfsChannel    iDv;
    TBool           iPcOpen;
    TBool           iDvOpen;
    TBool           iPatched;
    TInt            iPatcherErr;
    TInt            iDvfsErr;
    TUint32         iSelfTest;

    void Reset()
        {
        iPcOpen = EFalse;
        iDvOpen = EFalse;
        iPatched = EFalse;
        iPatcherErr = -999;
        iDvfsErr = -999;
        iSelfTest = 0;
        }

    __attribute__((noinline)) TBool Open()
        {
        Reset();
        User::Heap().Compress();
        (void)User::LoadLogicalDevice(KPatcherFile);
        iPatcherErr = iPc.Open();
        if (iPatcherErr != KErrNone)
            return EFalse;
        iPcOpen = ETrue;

        (void)User::LoadLogicalDevice(KDvfsFile);
        iDvfsErr = iDv.Open();
        if (iDvfsErr != KErrNone)
            {
            Close();
            return EFalse;
            }
        iDvOpen = ETrue;

        TUint32 fsa = KBodyAddr, fsl = 224u;
        iPc.FreeShadow(fsa, fsl);

        TBuf8<128> hb;
        WordsToBytes(KProbeHelper, 32, hb);
        TUint32 ha = KHelperAddr;
        if (iPc.WriteBytes(ha, hb) != KErrNone)
            {
            Close();
            return EFalse;
            }

        TBuf8<32> bb;
        WordsToBytes(KProbeBody, 8, bb);
        TUint32 ba = KBodyAddr;
        if (iPc.WriteBytes(ba, bb) != KErrNone)
            {
            Close();
            return EFalse;
            }
        iPatched = ETrue;

        iSelfTest = (TUint32)iDv.Call(0);
        if (iSelfTest != 0x5Au)
            {
            Close();
            return EFalse;
            }
        return ETrue;
        }

    __attribute__((noinline)) void Close()
        {
        if (iPatched && iPcOpen)
            {
            TBuf8<32> ob;
            WordsToBytes(KBodyOrig, 8, ob);
            TUint32 ba = KBodyAddr;
            iPc.WriteBytes(ba, ob);

            TBuf8<128> oh;
            WordsToBytes(KHelperOrig, 32, oh);
            TUint32 ha = KHelperAddr;
            iPc.WriteBytes(ha, oh);

            TUint32 fsa = KBodyAddr, fsl = 224u;
            iPc.FreeShadow(fsa, fsl);
            iPatched = EFalse;
            }
        if (iDvOpen) { iDv.Close(); iDvOpen = EFalse; }
        if (iPcOpen) { iPc.Close(); iPcOpen = EFalse; }
        }

    TUint32 Read32(TUint32 aAddr)
        {
        return (TUint32)iDv.Call(aAddr);
        }

    TUint32 ReadCp15(TUint32 aIdx)
        {
        return (TUint32)iDv.Call(0x1000u | (aIdx & 0x0fu));
        }

    TUint32 ReadCbusRaw(TUint32 aIdx)
        {
        return (TUint32)iDv.Call(0x2000u | (aIdx & 0x3fu));
        }
    };

// Pointer-chase latency benchmark (32B cache line stride, Knuth permutation)
static __attribute__((noinline)) TInt BenchLatencyNs10(TUint32 aSizeBytes, TUint32 aSteps)
    {
    const TUint32 nLines = aSizeBytes / 32u;
    if (nLines < 8u) return 0;
    TUint32* buf = (TUint32*)User::Alloc(aSizeBytes);
    if (!buf) return -1;

    // Build single cycle via odd coprime stride across 32-byte lines
    // Pick stride ~ 0.618 * nLines, made odd so gcd(stride, power-of-2 nLines) == 1
    TUint32 stride = ((nLines * 5u) / 8u) | 1u;
    if (stride >= nLines) stride = 1u;
    // Ensure coprime to nLines (works for all sizes including non-power-of-2)
    while (stride < nLines)
        {
        TUint32 a = stride, b = nLines;
        while (b) { TUint32 t = a % b; a = b; b = t; }
        if (a == 1u) break;
        stride += 2u;
        }
    for (TUint32 i = 0; i < nLines; ++i)
        {
        TUint32 next = (i + stride) % nLines;
        buf[i * 8u] = next * 8u;
        }

    // Warmup 1 full pass
    TUint32 cur = 0;
    for (TUint32 i = 0; i < nLines; ++i)
        cur = buf[cur];

    TTime t0, t1;
    t0.UniversalTime();
    const TUint32 loops = aSteps / 8u;
    for (TUint32 i = 0; i < loops; ++i)
        {
        cur = buf[cur]; cur = buf[cur]; cur = buf[cur]; cur = buf[cur];
        cur = buf[cur]; cur = buf[cur]; cur = buf[cur]; cur = buf[cur];
        }
    t1.UniversalTime();
    volatile TUint32 sink = cur;
    (void)sink;
    User::Free(buf);

    TInt64 us = t1.MicroSecondsFrom(t0).Int64();
    if (us <= 0) us = 1;
    // return ns * 10 (e.g. 262 = 26.2 ns)
    return (TInt)((us * 10000) / (TInt64)(loops * 8u));
    }

// LDMIA32 / STMIA32 sequential LPDDR bandwidth (1 MB buffer, exceeds 256 KB L2)
static __attribute__((noinline)) void BenchBandwidth(TInt& aReadMBs, TInt& aWriteMBs)
    {
    aReadMBs = 0; aWriteMBs = 0;
    const TUint32 KBytes = 1024u * 1024u;
    TUint32* buf = (TUint32*)User::Alloc(KBytes);
    if (!buf) return;

    // Init pages
    for (TUint32 i = 0; i < KBytes / 4u; i += 1024u)
        buf[i] = i;

    const TInt KPasses = 12;
    TTime t0, t1;

    // Write (STMIA 32B/iter)
    t0.UniversalTime();
    for (TInt p = 0; p < KPasses; ++p)
        {
        TUint32* ptr = buf;
        TUint32 cnt = KBytes / 32u;
        __asm__ volatile(
            "mov r2, #0x55\n\t"
            "mov r3, #0xaa\n\t"
            "mov r4, #0x33\n\t"
            "mov r5, #0xcc\n\t"
            "mov r6, #0x11\n\t"
            "mov r7, #0x22\n\t"
            "mov r8, #0x44\n\t"
            "mov ip, #0x88\n\t"
            "1:\n\t"
            "stmia %0!, {r2-r8, ip}\n\t"
            "subs %1, %1, #1\n\t"
            "bne 1b\n\t"
            : "+r"(ptr), "+r"(cnt)
            :
            : "r2", "r3", "r4", "r5", "r6", "r7", "r8", "ip", "cc", "memory");
        }
    t1.UniversalTime();
    TInt64 usW = t1.MicroSecondsFrom(t0).Int64();
    if (usW <= 0) usW = 1;
    aWriteMBs = (TInt)(((TInt64)KBytes * KPasses * 1000) / (usW * 1024)); // MiB/s * ~1

    // Read (LDMIA 32B/iter)
    TUint32 acc = 0;
    t0.UniversalTime();
    for (TInt p = 0; p < KPasses; ++p)
        {
        const TUint32* ptr = buf;
        TUint32 cnt = KBytes / 32u;
        TUint32 s = 0;
        __asm__ volatile(
            "1:\n\t"
            "ldmia %0!, {r2-r8, ip}\n\t"
            "eor %2, %2, r2\n\t"
            "eor %2, %2, ip\n\t"
            "subs %1, %1, #1\n\t"
            "bne 1b\n\t"
            : "+r"(ptr), "+r"(cnt), "+r"(s)
            :
            : "r2", "r3", "r4", "r5", "r6", "r7", "r8", "ip", "cc");
        acc ^= s;
        }
    t1.UniversalTime();
    volatile TUint32 sink = acc;
    (void)sink;
    TInt64 usR = t1.MicroSecondsFrom(t0).Int64();
    if (usR <= 0) usR = 1;
    aReadMBs = (TInt)(((TInt64)KBytes * KPasses * 1000) / (usR * 1024));

    User::Free(buf);
    }

static __attribute__((noinline)) void DumpClockBlock(SLogger& aLog, SProbeSession& aSes, const TDesC8& aTag)
    {
    TBuf8<256> b;
    const TUint32 p0   = aSes.Read32(0xC6032604u) & 0xffffu;
    const TUint32 p0c  = aSes.Read32(0xC603260Cu) & 0xffffu;
    const TUint32 p1   = aSes.Read32(0xC6032624u) & 0xffffu;
    const TUint32 p1c  = aSes.Read32(0xC603262Cu) & 0xffffu;
    const TUint32 p2   = aSes.Read32(0xC6032644u) & 0xffffu;
    const TUint32 p2c  = aSes.Read32(0xC603264Cu) & 0xffffu;
    const TUint32 p3   = aSes.Read32(0xC6032664u) & 0xffffu;
    const TUint32 p3c  = aSes.Read32(0xC603266Cu) & 0xffffu;
    const TUint32 d3004 = aSes.Read32(0xC6033004u);
    const TUint32 r3080 = aSes.Read32(0xC6033080u);
    const TUint32 r3090 = aSes.Read32(0xC6033090u);
    const TUint32 r30a0 = aSes.Read32(0xC60330A0u);
    const TUint32 r30b0 = aSes.Read32(0xC60330B0u);
    const TUint32 r3100 = aSes.Read32(0xC6033100u);
    const TUint32 r3120 = aSes.Read32(0xC6033120u);
    const TUint32 r3130 = aSes.Read32(0xC6033130u);
    const TUint32 cb04  = aSes.Read32(0xC6030704u);
    const TUint32 cb08  = aSes.Read32(0xC6030708u);

    static const TInt KDivA[4] = { 1, 3, 4, 6 };
    static const TInt KDivB[4] = { 1, 6, 8, 12 };
    const TInt fa = (TInt)((d3004 >> 6) & 3u);
    const TInt fb = (TInt)((d3004 >> 9) & 3u);
    const TInt m0 = PllMhzFromReg(p0);
    const TInt m1 = PllMhzFromReg(p1);
    const TInt m2 = PllMhzFromReg(p2);
    const TInt m3 = PllMhzFromReg(p3);
    const TInt x2 = (r30b0 & 0x400u) ? 2 : 1;
    const TInt cpuSrc = (r3090 & 0x10u) ? 3 : 0; // 0=PLL0, 3=PLL3/192M

    const TPtrC8 srcStr = cpuSrc ? _L8("PLL3/192M") : _L8("PLL0");

    b.Format(_L8("CLK[%S]: PLL0=0x%04x(N=%d,M=%d,%dMHz,x%d) ctl=0x%04x | src=%S\r\n"),
             &aTag, p0, (TInt)(p0 & 0x1fu), (TInt)((p0 >> 5) & 0x7ffu), m0, x2, p0c, &srcStr);
    aLog.Append(b);
    b.Format(_L8("CLK[%S]: PLL1=0x%04x(%dM,ctl=%04x) PLL2=0x%04x(%dM,ctl=%04x) PLL3=0x%04x(%dM,ctl=%04x)\r\n"),
             &aTag, p1, m1, p1c, p2, m2, p2c, p3, m3, p3c);
    aLog.Append(b);
    b.Format(_L8("CLK[%S]: 3004=0x%08x (DomA=/%d=%dMHz DomB=/%d=%dMHz)\r\n"),
             &aTag, d3004, KDivA[fa], (m0 * x2) / KDivA[fa], KDivB[fb], (m0 * x2) / KDivB[fb]);
    aLog.Append(b);
    b.Format(_L8("CLK[%S]: 3080=%08x 3090=%08x 30A0=%08x 30B0=%08x 3100=%08x 3120=%08x 3130=%08x\r\n"),
             &aTag, r3080, r3090, r30a0, r30b0, r3100, r3120, r3130);
    aLog.Append(b);
    b.Format(_L8("CLK[%S]: CBUS_0704=%08x CBUS_0708=%08x\r\n"), &aTag, cb04, cb08);
    aLog.Append(b);
    }

static __attribute__((noinline)) void FormatVCoreLine(TDes8& aOut, const TDesC8& aTag, TUint32 aRawCbus)
    {
    const TInt16 err = (TInt16)((aRawCbus >> 16) & 0xffffu);
    const TUint32 val = aRawCbus & 0xffffu;
    const TInt dac = (TInt)(val & 0x7fu);
    const TInt step = 60 - dac;
    const TInt uv = 750000 + step * 12500;
    const TInt mvWhole = uv / 1000;
    const TInt mvFrac  = (uv >= 0 ? (uv % 1000) : ((-uv) % 1000)) / 100;
    const TInt head1350 = (1350000 - uv) / 1000;
    aOut.Format(_L8("VCORE[%S]: err=%d raw=0x%04x dac=%d step=%d => %d.%d mV (headroom_to_1350mV=%d mV)\r\n"),
                &aTag, (TInt)err, val, dac, step, mvWhole, mvFrac, head1350);
    }

static void RunDeepProbeL()
    {
    RFs fs;
    if (fs.Connect() != KErrNone)
        return;

    SLogger log;
    log.Init(fs);

    TBuf8<256> b;
    log.Append(_L8("========================================================================\r\n"));
    log.Append(_L8(" E72 DEEP HARDWARE PROBE v1.0 (100% READ-ONLY: GAZOO VCORE + L220 + SDRC)\r\n"));
    log.Append(_L8("========================================================================\r\n"));

    // ---- [1/7] HAL, Files & ROM Signatures ----
    TInt uid = 0, cpuSpd = 0, fastHz = 0, ramTot = 0, ramFree = 0;
    HAL::Get(HALData::EMachineUid, uid);
    HAL::Get(HALData::ECPUSpeed, cpuSpd);
    HAL::Get(HALData::EFastCounterFrequency, fastHz);
    HAL::Get(HALData::EMemoryRAM, ramTot);
    HAL::Get(HALData::EMemoryRAMFree, ramFree);

    b.Format(_L8("[1/7 SYSTEM & FILES]\r\nHAL: uid=0x%08x cpuSpd=%dkHz fastHz=%d ram=%dKB free=%dKB\r\n"),
             (TUint32)uid, cpuSpd, fastHz, ramTot / 1024, ramFree / 1024);
    log.Append(b);

    TEntry ent;
    TInt eC = fs.Entry(_L("C:\\sys\\bin\\libgles_cm.dll"), ent);
    TInt szC = (eC == KErrNone) ? ent.iSize : -1;
    TInt eM = fs.Entry(_L("C:\\sys\\bin\\m3gcore.dll"), ent);
    TInt szM = (eM == KErrNone) ? ent.iSize : -1;
    TInt eZ = fs.Entry(_L("Z:\\sys\\bin\\libgles_cm.dll"), ent);
    TInt szZ = (eZ == KErrNone) ? ent.iSize : -1;
    b.Format(_L8("GLES_FILES: C:libgles=%dB C:m3gcore=%dB Z:libgles=%dB\r\n"), szC, szM, szZ);
    log.Append(b);

    const TBool isE72Uid = ((TUint32)uid == 0x20014DD0u);
    const TBool bodyOk   = RomEquals(KBodyAddr, KBodyOrig, 8);
    const TBool helperOk = RomEquals(KHelperAddr, KHelperOrig, 32);
    const TBool cbusOk   = RomEquals(KCbusReadAddr, KCbusReadSig, 4);
    b.Format(_L8("ROM_SIGS: isE72=%d bodyOrig=%d helperOrig=%d cbusReadSig=%d\r\n"),
             isE72Uid ? 1 : 0, bodyOk ? 1 : 0, helperOk ? 1 : 0, cbusOk ? 1 : 0);
    log.Append(b);

    if (IsRomSpan(KSetPllAddr, 8))
        {
        const volatile TUint32* sp = (const volatile TUint32*)KSetPllAddr;
        b.Format(_L8("SETPLL_LIVE @0x800adee8: %08x %08x %08x %08x\r\n"), sp[0], sp[1], sp[2], sp[3]);
        log.Append(b);
        }
    if (IsRomSpan(KDvfsQuantAddr, 2) && IsRomSpan(KDvfsMaxAddr, 2))
        {
        const volatile TUint32* q = (const volatile TUint32*)KDvfsQuantAddr;
        const volatile TUint32* m = (const volatile TUint32*)KDvfsMaxAddr;
        const TBool dvfsLocked = (q[0] == 0xe3a00064u && m[0] == 0xe3a00064u);
        b.Format(_L8("DVFS_HAL_LIVE: quant=%08x max=%08x (OverDrive_DvfsMaxLock=%d)\r\n"),
                 q[0], m[0], dvfsLocked ? 1 : 0);
        log.Append(b);
        }

    TBool kernelOk = EFalse;
    TUint32 vcoreLoadRaw = 0, vcoreIdleRaw = 0;
    TUint32 l2Id = 0, l2Aux = 0, sdrc9c = 0;

    if (isE72Uid && bodyOk && helperOk)
        {
        SProbeSession ses;
        kernelOk = ses.Open();
        b.Format(_L8("\r\n[2/7 KERNEL HARNESS & CP15]\r\nSESSION: ok=%d patcherErr=%d dvfsErr=%d selfTest=0x%02x\r\n"),
                 kernelOk ? 1 : 0, ses.iPatcherErr, ses.iDvfsErr, ses.iSelfTest);
        log.Append(b);

        if (kernelOk)
            {
            // ---- [2/7] CP15 ----
            const TUint32 midr  = ses.ReadCp15(0);
            const TUint32 ctr   = ses.ReadCp15(1);
            const TUint32 sctlr = ses.ReadCp15(2);
            const TUint32 actlr = ses.ReadCp15(3);
            b.Format(_L8("CP15: MIDR=0x%08x CTR=0x%08x SCTLR=0x%08x ACTLR=0x%08x\r\n"), midr, ctr, sctlr, actlr);
            log.Append(b);

            // ---- [3/7] Clock Tree under LOAD ----
            log.Append(_L8("\r\n[3/7 CLOCK TREE & REAL CPU MHZ (LOAD)]\r\n"));
            AsmLoop(2000000u); // warm up DVFS to top OP
            const TInt loadMhz = MeasureCpuMhzApprox(2500000u);
            b.Format(_L8("LOAD_MEASURED: ~%d MHz\r\n"), loadMhz);
            log.Append(b);
            DumpClockBlock(log, ses, _L8("LOAD"));

            // ---- [4/7] GAZOO PMIC VCORE & ALL CBUS REGS (LOAD) ----
            log.Append(_L8("\r\n[4/7 GAZOO PMIC VCORE & CBUS DUMP (LOAD, READ-ONLY)]\r\n"));
            if (cbusOk)
                {
                const TUint32 rId  = ses.ReadCbusRaw(1);   // dev=1, reg=0x00 (ASIC ID)
                const TUint32 r17  = ses.ReadCbusRaw(19);  // dev=1, reg=0x17
                const TUint32 rD2  = ses.ReadCbusRaw(23);  // dev=2, reg=0x00
                vcoreLoadRaw       = ses.ReadCbusRaw(30);  // dev=2, reg=0x07 (Gazoo 0x27 VCore!)

                const TUint32 idv = rId & 0xffffu;
                b.Format(_L8("GAZOO_ID (idx=1 dev1 r00): err=%d raw=0x%04x (asic=0x%02x rev=%d.%d)\r\n"),
                         (TInt)(TInt16)(rId >> 16), idv, (idv >> 8) & 0x1fu, (idv >> 4) & 0xfu, idv & 0xfu);
                log.Append(b);
                b.Format(_L8("GAZOO_R17(idx=19 dev1 r17): err=%d raw=0x%04x (low6=0x%02x)\r\n"),
                         (TInt)(TInt16)(r17 >> 16), r17 & 0xffffu, r17 & 0x3fu);
                log.Append(b);
                b.Format(_L8("GAZOO_D2 (idx=23 dev2 r00): err=%d raw=0x%04x\r\n"),
                         (TInt)(TInt16)(rD2 >> 16), rD2 & 0xffffu);
                log.Append(b);
                FormatVCoreLine(b, _L8("LOAD"), vcoreLoadRaw);
                log.Append(b);

                // Dump ALL 39 entries of karap.dll CBUS table (pure read-only!)
                log.Append(_L8("CBUS_ALL_LOAD:\r\n"));
                for (TInt i = 0; i < KCbusTableCount; ++i)
                    {
                    const SCbusEntry& e = KCbusTable[i];
                    const TUint32 rv = ses.ReadCbusRaw(e.iIdx);
                    const TInt16 er = (TInt16)((rv >> 16) & 0xffffu);
                    b.Format(_L8("  idx=%02d dev=%d reg=0x%02x perm=%d : err=%d val=0x%04x\r\n"),
                             (TInt)e.iIdx, (TInt)e.iDev, (TInt)e.iReg, (TInt)e.iPerm, (TInt)er, rv & 0xffffu);
                    log.Append(b);
                    }
                }
            else
                {
                log.Append(_L8("CBUS_SKIP: karap.dll CbusRead signature mismatch\r\n"));
                }

            // ---- [5/7] IDLE STATE COMPARISON (2.5s sleep -> check if DVFS drops PLL0 & VCore!) ----
            log.Append(_L8("\r\n[5/7 IDLE STATE COMPARISON (after 2.5s sleep)]\r\n"));
            User::After(2500000);
            DumpClockBlock(log, ses, _L8("IDLE"));
            if (cbusOk)
                {
                vcoreIdleRaw = ses.ReadCbusRaw(30);
                FormatVCoreLine(b, _L8("IDLE"), vcoreIdleRaw);
                log.Append(b);

                const TUint32 r17i = ses.ReadCbusRaw(19);
                b.Format(_L8("GAZOO_R17[IDLE]: err=%d raw=0x%04x\r\n"),
                         (TInt)(TInt16)(r17i >> 16), r17i & 0xffffu);
                log.Append(b);

                // Check all dev=2 regs in IDLE to spot any dynamic DVFS voltage regs
                log.Append(_L8("CBUS_DEV2_IDLE:"));
                for (TInt idx = 23; idx <= 39; ++idx)
                    {
                    const TUint32 rv = ses.ReadCbusRaw((TUint32)idx);
                    b.Format(_L8(" %02d=%04x"), idx, rv & 0xffffu);
                    log.Append(b);
                    }
                log.Append(_L8("\r\n"));
                }

            // ---- [6/7] ARM L220 L2 CACHE CONTROLLER (0xC6E00000) ----
            log.Append(_L8("\r\n[6/7 ARM L220 L2 CACHE CONTROLLER @0xC6E00000 (READ-ONLY)]\r\n"));
            l2Id              = ses.Read32(0xC6E00000u);
            const TUint32 l2T = ses.Read32(0xC6E00004u);
            const TUint32 l2C = ses.Read32(0xC6E00100u);
            l2Aux             = ses.Read32(0xC6E00104u);
            const TUint32 l2E = ses.Read32(0xC6E00200u);
            const TUint32 l2D = ses.Read32(0xC6E00900u);
            const TUint32 l2I = ses.Read32(0xC6E00904u);

            b.Format(_L8("L220: ID=0x%08x TYPE=0x%08x CTRL=0x%08x AUX=0x%08x\r\n"), l2Id, l2T, l2C, l2Aux);
            log.Append(b);
            b.Format(_L8("L220: EVCNT_CTRL=0x%08x DLOCK=0x%08x ILOCK=0x%08x\r\n"), l2E, l2D, l2I);
            log.Append(b);

            const TInt dataLat  = (TInt)(l2Aux & 7u) + 1;
            const TInt tagLat   = (TInt)((l2Aux >> 3) & 7u) + 1;
            const TInt dirtyLat = (TInt)((l2Aux >> 6) & 7u) + 1;
            const TInt wrapDis  = (TInt)((l2Aux >> 12) & 1u);
            const TInt assoc16  = (TInt)((l2Aux >> 13) & 1u);
            const TInt waySz    = (TInt)((l2Aux >> 17) & 7u);
            const TInt shrOvr   = (TInt)((l2Aux >> 22) & 1u);
            const TInt fwa      = (TInt)((l2Aux >> 23) & 1u);
            const TInt replRR   = (TInt)((l2Aux >> 25) & 1u);
            const TInt nsLock   = (TInt)((l2Aux >> 26) & 1u);
            const TInt nsInt    = (TInt)((l2Aux >> 27) & 1u);
            b.Format(_L8("L220_AUX_DECODE: DataLat=%dcyc TagLat=%dcyc DirtyLat=%dcyc WrapDis=%d Assoc=%dway WaySzCode=%d\r\n"),
                     dataLat, tagLat, dirtyLat, wrapDis, assoc16 ? 16 : 8, waySz);
            log.Append(b);
            b.Format(_L8("L220_AUX_FLAGS : SharedOvr=%d ForceWriteAlloc=%d RoundRobin=%d NSLock=%d NSInt=%d\r\n"),
                     shrOvr, fwa, replRR, nsLock, nsInt);
            log.Append(b);

            // ---- [7/7] LPDDR / SDRAM CONTROLLER (0xC6010000 & 0xC6011000) ----
            log.Append(_L8("\r\n[7/7 LPDDR / SDRAM CONTROLLER @0xC6010000 & @0xC6011000 (READ-ONLY)]\r\n"));
            static const TUint32 KSdrcOffs[] =
                {
                0x00u, 0x10u, 0x14u, 0x44u, 0x70u,
                0x80u, 0x84u, 0x88u, 0x8cu, 0x90u, 0x94u, 0x98u, 0x9cu, 0xa0u, 0xa4u, 0xa8u, 0xacu,
                0xb0u, 0xb4u, 0xb8u, 0xbcu, 0xc0u, 0xc4u, 0xc8u, 0xccu, 0xd0u, 0xd4u, 0xd8u, 0xdcu
                };
            const TInt sdrcCnt = (TInt)(sizeof(KSdrcOffs) / sizeof(KSdrcOffs[0]));
            TUint32 sdrcA0 = 0, sdrcCC = 0, sdrcD0 = 0;
            for (TInt i = 0; i < sdrcCnt; ++i)
                {
                const TUint32 off = KSdrcOffs[i];
                const TUint32 v = ses.Read32(0xC6010000u + off);
                if (off == 0x9cu) sdrc9c = v;
                if (off == 0xa0u) sdrcA0 = v;
                if (off == 0xccu) sdrcCC = v;
                if (off == 0xd0u) sdrcD0 = v;
                b.Format(_L8("  SDRC+0x%02x = 0x%08x\r\n"), off, v);
                log.Append(b);
                }

            // Decode packed 10-byte timing fields from core.fpsx @0x2805..0x2873
            b.Format(_L8("SDRC_CS0_TIM9C: f0[31:27]=%d f1[26:22]=%d f2[21:18]=%d f3[17:15]=%d f4[14:12]=%d f5[11:9]=%d f6[8:6]=%d f7[5:0]=%d\r\n"),
                     (TInt)((sdrc9c >> 27) & 0x1fu), (TInt)((sdrc9c >> 22) & 0x1fu),
                     (TInt)((sdrc9c >> 18) & 0x0fu), (TInt)((sdrc9c >> 15) & 0x07u),
                     (TInt)((sdrc9c >> 12) & 0x07u), (TInt)((sdrc9c >> 9)  & 0x07u),
                     (TInt)((sdrc9c >> 6)  & 0x07u), (TInt)(sdrc9c & 0x3fu));
            log.Append(b);
            b.Format(_L8("SDRC_CS0_TIMA0: f8[11:0]=%d f9[15:12]=%d hi16=0x%04x\r\n"),
                     (TInt)(sdrcA0 & 0xfffu), (TInt)((sdrcA0 >> 12) & 0xfu), (sdrcA0 >> 16) & 0xffffu);
            log.Append(b);
            b.Format(_L8("SDRC_CS1_TIMCC: f0=%d f1=%d f2=%d f3=%d f4=%d f5=%d f6=%d f7=%d | D0: f8=%d f9=%d\r\n"),
                     (TInt)((sdrcCC >> 27) & 0x1fu), (TInt)((sdrcCC >> 22) & 0x1fu),
                     (TInt)((sdrcCC >> 18) & 0x0fu), (TInt)((sdrcCC >> 15) & 0x07u),
                     (TInt)((sdrcCC >> 12) & 0x07u), (TInt)((sdrcCC >> 9)  & 0x07u),
                     (TInt)((sdrcCC >> 6)  & 0x07u), (TInt)(sdrcCC & 0x3fu),
                     (TInt)(sdrcD0 & 0xfffu), (TInt)((sdrcD0 >> 12) & 0xfu));
            log.Append(b);

            const TUint32 c800_00 = ses.Read32(0xC6011000u);
            const TUint32 c800_10 = ses.Read32(0xC6011010u);
            const TUint32 c800_38 = ses.Read32(0xC6011038u);
            b.Format(_L8("SDRC_0800: +00=0x%08x +10=0x%08x +38=0x%08x\r\n"), c800_00, c800_10, c800_38);
            log.Append(b);

            // Restore exact ROM bytes & FreeShadow BEFORE running user-mode memory microbench!
            ses.Close();
            const TBool restoredOk = RomEquals(KBodyAddr, KBodyOrig, 8) && RomEquals(KHelperAddr, KHelperOrig, 32);
            b.Format(_L8("RESTORE_CHECK: romRestored100pct=%d\r\n"), restoredOk ? 1 : 0);
            log.Append(b);
            }
        }
    else
        {
        log.Append(_L8("\r\n[KERNEL SKIPPED: Non-E72 RM-530 091.004 ROM or shadow already busy]\r\n"));
        }

    // ---- Baseline L1/L2/LPDDR Microbench (100% pure user-mode!) ----
    log.Append(_L8("\r\n[BASELINE L1/L2/LPDDR LATENCY & BANDWIDTH]\r\n"));
    AsmLoop(1500000u);
    const TInt cpuMhzEnd = MeasureCpuMhzApprox(2000000u);
    const TInt lat8k   = BenchLatencyNs10(8u * 1024u,    600000u);
    const TInt lat64k  = BenchLatencyNs10(64u * 1024u,   400000u);
    const TInt lat128k = BenchLatencyNs10(128u * 1024u,  400000u);
    const TInt lat256k = BenchLatencyNs10(256u * 1024u,  300000u);
    const TInt lat1m   = BenchLatencyNs10(1024u * 1024u, 160000u);
    TInt rdMB = 0, wrMB = 0;
    BenchBandwidth(rdMB, wrMB);

    b.Format(_L8("BENCH: CPU~%dMHz | L1(8K)=%d.%dns L2(64K)=%d.%dns L2(128K)=%d.%dns L2(256K)=%d.%dns RAM(1M)=%d.%dns\r\n"),
             cpuMhzEnd, lat8k / 10, lat8k % 10, lat64k / 10, lat64k % 10,
             lat128k / 10, lat128k % 10, lat256k / 10, lat256k % 10, lat1m / 10, lat1m % 10);
    log.Append(b);
    b.Format(_L8("BENCH: LPDDR_READ=%d MiB/s | LPDDR_WRITE=%d MiB/s\r\n"), rdMB, wrMB);
    log.Append(b);
    log.Append(_L8("========================================================================\r\n"));
    log.Append(_L8("# E72 DEEP HARDWARE PROBE COMPLETE\r\n"));

    fs.Close();

    // ---- Show concise on-screen popup via RNotifier ----
    RNotifier notif;
    if (notif.Connect() == KErrNone)
        {
        TBuf<240> msg;
        if (kernelOk)
            {
            const TInt dacL = (TInt)(vcoreLoadRaw & 0x7fu);
            const TInt mvL  = (750000 + (60 - dacL) * 12500) / 1000;
            const TInt dacI = (TInt)(vcoreIdleRaw & 0x7fu);
            const TInt mvI  = (750000 + (60 - dacI) * 12500) / 1000;
            msg.Format(_L("Xong! VCore: %dmV (Load) / %dmV (Idle)\nL220 AUX: 0x%08x\nSDRC 9C: 0x%08x\nLog: %S"),
                       mvL, mvI, l2Aux, sdrc9c, &log.iPath);
            }
        else
            {
            msg.Format(_L("Probe xong (Non-E72/NoDrv)\nCPU ~%d MHz | RD %d MB/s\nLog: %S"),
                       cpuMhzEnd, rdMB, &log.iPath);
            }
        TInt btn = 0;
        TRequestStatus st;
        notif.Notify(_L("E72 Deep HW Probe"), msg, _L("OK"), KNullDesC, btn, st);
        User::WaitForRequest(st);
        notif.Close();
        }
    }

GLDEF_C TInt E32Main();

struct SDaThreadCreateInfo
    {
    TAny* iHandle;
    TInt iType;
    TThreadFunction iFunction;
    TAny* iPtr;
    };
struct SStdEpocThreadCreateInfo;
IMPORT_C TInt DaSetupThreadHeap(TBool, SStdEpocThreadCreateInfo&) asm("_ZN8UserHeap15SetupThreadHeapEiR24SStdEpocThreadCreateInfo");
IMPORT_C void DaExceptionsGlobals(TAny* aThis) asm("_ZN23TCppRTExceptionsGlobalsC1Ev");

extern "C" void DaRunThread(TBool aNotFirst, SDaThreadCreateInfo& aInfo)
    {
    TUint64 exceptionGlobals[64];
    TInt r = DaSetupThreadHeap(aNotFirst, (SStdEpocThreadCreateInfo&)aInfo);
    if (r == KErrNone)
        {
        DaExceptionsGlobals(exceptionGlobals);
        if (aNotFirst)
            r = (*aInfo.iFunction)(aInfo.iPtr);
        else
            {
            User::InitProcess();
            r = E32Main();
            }
        }
    User::Exit(r);
    }

extern "C" void DaInvariant() { User::Invariant(); }
extern "C" void DaHandleException(TAny* aInfo) { User::HandleException(aInfo); }

GLDEF_C TInt E32Main()
    {
    CTrapCleanup* cleanup = CTrapCleanup::New();
    if (!cleanup)
        return KErrNoMemory;
    RunDeepProbeL();
    delete cleanup;
    return KErrNone;
    }
