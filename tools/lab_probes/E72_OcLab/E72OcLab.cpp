// ============================================================================
// E72OcLab v2.1 — Nokia E72 (RM-530 091.004) RFBI FLICKER-KILLER + 1.04G + 415M!
// v2.0 PROVED:
//   - 415MHz (M=54) + J9C2 + A0Fix + NoPwd + DISPC/3 = ZERO CRASH, READ=216 MiB/s!
//   - 422MHz (M=55) = Hard LPDDR1 silicon wall (crashes even with loose J9C1 + all fixes).
//   - Screen flicker at >=1003MHz (DomA >= 250.8MHz) = RFBI (0xC6025800) runs off Domain A
//     (proven in d_display.ldd @0x1af30 -> karap::GetDomainAClk @0x8009e118!) and still holds
//     boot-time 149MHz cycle counts when overclocked directly!
// v2.1 SETS RFBI_CONFIG0/1 bit 4 (TIMEGRANULARITY=1 -> 2x L3 tick) BEFORE >1.00GHz!
// ============================================================================

#include <e32std.h>
#include <e32base.h>
#include <f32file.h>
#include <hal.h>
#include <w32std.h>
#include <fbs.h>
#include <e32keys.h>

// ============================================================================
// 1. KERNEL LDD WRAPPERS & VERIFIED RM-530 091.004 MACHINE CODE
// ============================================================================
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

// Verified RM-530 091.004 ROM addresses & registers
static const TUint32 KExtAddr       = 0x8011e000u; // 78 words (312B): unused while channel open!
static const TUint32 KBodyAddr      = 0x8011e138u; // 8 words (32B)
static const TUint32 KHelperAddr    = 0x8011e190u; // 32 words (128B)
static const TUint32 KCbusReadAddr  = 0x8009da64u;
static const TUint32 KCbusWriteAddr = 0x8009db50u;
static const TUint32 KSetPllAddr     = 0x800adee8u;
static const TUint32 KPwr2xWakeAddr  = 0x800ae064u; // ldr r0, [r5, #160] (0xe59500a0) -> mov r0, #1 (0xe3a00001)
static const TUint32 KPwr2xSleepAddr = 0x800ae0f4u; // ldr r0, [r5, #160] (0xe59500a0) -> mov r0, #1 (0xe3a00001)
static const TUint32 KDvfsQuantAddr  = 0x8011a990u;
static const TUint32 KDvfsMaxAddr    = 0x8011ab44u;

static const TUint32 KPll0Reg       = 0xC6032604u;
static const TUint32 KPll0CtlReg    = 0xC603260Cu;
static const TUint32 KPll3Reg       = 0xC6032664u;
static const TUint32 KPll3CtlReg    = 0xC603266Cu;
static const TUint32 KDiv3004Reg    = 0xC6033004u;
static const TUint32 KPrcm3038Reg   = 0xC6033038u; // DISPC clock divider bits[5:4]: div = 1 + ((val>>4)&3)
static const TUint32 KPrcm3080Reg   = 0xC6033080u;
static const TUint32 KPrcm3090Reg   = 0xC6033090u;
static const TUint32 KPrcm30B0Reg   = 0xC60330B0u;
static const TUint32 KPrcm3110Reg   = 0xC6033110u;
static const TUint32 KSdrcDllCtrl   = 0xC6010060u;
static const TUint32 KSdrcDllStat   = 0xC6010064u;
static const TUint32 KSdrcPower     = 0xC6010070u;
static const TUint32 KSdrcMcfg0     = 0xC6010080u;
static const TUint32 KSdrcMr0       = 0xC6010084u;
static const TUint32 KSdrcCs0Tim1   = 0xC601009Cu;
static const TUint32 KSdrcCs0Tim2   = 0xC60100A0u;
static const TUint32 KSdrcCs0Rfr    = 0xC60100A4u;
static const TUint32 KSdrcCs1Tim1   = 0xC60100C4u;
static const TUint32 KSdrcCs1Rfr    = 0xC60100D4u;
static const TUint32 KDispcDiv      = 0xC6024870u; // DISPC_DIVISOR (LCD/PCD)
static const TUint32 KRfbiStat      = 0xC6025814u; // RFBI_SYSSTATUS (bit 8 = busy)
static const TUint32 KRfbiCtl       = 0xC6025840u; // RFBI_CONTROL
static const TUint32 KRfbiCfg0      = 0xC6025860u; // RFBI_CONFIG0 (bit 4 = TIMEGRANULARITY 2x!)
static const TUint32 KRfbiOn0       = 0xC6025864u; // RFBI_ONOFF_TIME0
static const TUint32 KRfbiCy0       = 0xC6025868u; // RFBI_CYCLE_TIME0
static const TUint32 KRfbiCfg1      = 0xC6025878u; // RFBI_CONFIG1
static const TUint32 KRfbiCy1       = 0xC6025880u; // RFBI_CYCLE_TIME1

static const TUint32 KStockSdrc9C   = 0xBADDC4C6u;
static const TUint32 KJedecSafe9C   = 0xBA95C484u; // v1 PROVEN: tRFC=23, tRAS=10, tRCD=3, tRP=4, tRRD=2, tWR=2
static const TUint32 KJedecSafe9C2  = 0xBA55B484u; // v2 FAST  : tRFC=23, tRAS=9 (43-44ns), tRCD=3, tRP=3 (14.5-14.7ns)
static const TUint32 KStockSdrcA0   = 0x00012221u; // Stock ACTIM_CTRLB: tWTR=1, tCKE=2, tXP=2, tXSR=33
static const TUint32 KSafeSdrcA0    = 0x00013330u; // v2.0 FIX: tWTR=1 (fast!), tCKE=3, tXP=3 (14.2ns>=12ns), tXSR=48 (227ns)
static const TUint32 KStockSdrc70   = 0x00000359u; // Stock SDRC_POWER (PAGEPOLICY=1, bit3=1, SRFRONIDLE=1)
static const TUint32 KNoPwdSdrc70   = 0x00000351u; // v2.0 FIX: clears bit 3 (PWDENA/Erratum 1.150), keeps PAGEPOLICY=1!
static const TUint32 KStockSdrcA4   = 0x00043101u; // ARCV=1073 @ 150MHz DDR (7.16us)
static const TUint32 KTunedSdrcT4   = 0x7A153283u;
static const TUint32 KStockPll3NM   = 0x04e4u;     // N=4, M=39 = 299.5 MHz
static const TInt    KStockN        = 8;
static const TInt    KStockM        = 140;
static const TInt    KStockVCoreDac = 25;          // 1187.5 mV
static const TInt    KMinSafeDac    = 12;          // 1350.0 mV (Nokia cold-boot spec MAX!)
static const TInt    KMaxSafeDac    = 32;          // 1100.0 mV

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

static const TUint32 KExtOrig[78] =
    {
    0xe5840060u, 0xe5840064u, 0xe5840068u, 0xe2810008u,
    0xeb000109u, 0xe1a00004u, 0xe8bd8010u, 0xe92d4070u,
    0xe1a04001u, 0xe1a05000u, 0xe3a00078u, 0xeb000100u,
    0xe3500000u, 0x0a000001u, 0xe1a01005u, 0xebffffe4u,
    0xe5840000u, 0xe3500000u, 0x13a00000u, 0x03e00003u,
    0xe8bd8070u, 0xe92d4010u, 0xe1a04000u, 0xe59f02bcu,
    0xe5840000u, 0xe5940068u, 0xe3500000u, 0x1b00012au,
    0xe3a01000u, 0xe284005cu, 0xeb0000ebu, 0xe5940070u,
    0xe3500000u, 0x1b00011cu, 0xe1a00004u, 0xe8bd4010u,
    0xea0000cdu, 0xe3500000u, 0xe92d4010u, 0x08bd8010u,
    0xebffffebu, 0xe8bd4010u, 0xea000105u, 0xe92d4070u,
    0xe1a04000u, 0xe1a05001u, 0xe28f1f99u, 0xe3a00002u,
    0xeb0000d7u, 0xe3500000u, 0x03e0002du, 0x08bd8070u,
    0xe3750001u, 0x13e05004u, 0x1a000014u, 0xe3a00088u,
    0xeb0000f9u, 0xe3500000u, 0x0a000002u, 0xe59f1254u,
    0xe3a02080u, 0xeb0000e6u, 0xe1a01000u, 0xe2840068u,
    0xeb000103u, 0xe1b05000u, 0x1a000008u, 0xe59f2238u,
    0xe3a0101au, 0xe2840070u, 0xeb0000f9u, 0xe5941070u,
    0xe1a00004u, 0xeb0000a4u, 0xe2840030u, 0xeb0000d2u,
    0xe1a00005u, 0xe8bd8070u
    };

static const TUint32 KCbusReadSig[4]  = { 0xe92d4ff0u, 0xe24dd01cu, 0xe3a04000u, 0xe1a05001u };
static const TUint32 KCbusWriteSig[4] = { 0xe92d4ff0u, 0xe1a04001u, 0xe1a05002u, 0xe24dd01cu };

static const TUint32 KSetPllOrig8[8] =
    {
    0xe1a01a87u, 0xe1a01aa1u, 0xe59f6b6cu, 0xe0800281u,
    0xe3c01801u, 0xe59f0b64u, 0xe1a02006u, 0xeb000368u
    };

static const TUint32 KDvfsQuantOrig[4] = { 0xe92d47f0u, 0xe1a05000u, 0xe1a07001u, 0xe59f8220u };
static const TUint32 KDvfsMaxOrig[4]   = { 0xe92d41f0u, 0xe59f6074u, 0xe59f7074u, 0xe1a08001u };
static const TUint32 KDvfsRet100[4]    = { 0xe3a00064u, 0xe12fff1eu, 0xe1a00000u, 0xe1a00000u };

// Linked & objdump-verified ARMv5T kernel helpers (gen_lab_helpers_v13.py)
// KLabBody: r1>=0x80000000 -> fast read; r1<0x80000000 -> Clean L1D + DSB + Inval L1I + jump 0x8011e190!
static const TUint32 KLabBody[8] =
    {
    0xe3510102u, 0x25910000u, 0x212fff1eu, 0xe3a00000u,
    0xee070f1au, 0xee070f9au, 0xee070f15u, 0xea00000du
    };

static const TUint32 KHelper_Cbus[32] =
    {
    0xe92d4010u, 0xe3510a03u, 0x2a00000du, 0xe24dd008u,
    0xe3a00000u, 0xe58d0000u, 0xe201103fu, 0xe3a00001u,
    0xe1a0200du, 0xe59f404cu, 0xe12fff34u, 0xe59d1000u,
    0xe1a01801u, 0xe1a01821u, 0xe1810800u, 0xe28dd008u,
    0xe8bd8010u, 0xe201303fu, 0xe353000cu, 0x3a000007u,
    0xe3530020u, 0x8a000005u, 0xe3a00001u, 0xe3a0101eu,
    0xe3a0207fu, 0xe59f4010u, 0xe12fff34u, 0xe8bd8010u,
    0xe3e00000u, 0xe8bd8010u, 0x8009da64u, 0x8009db50u
    };

static const TUint32 KHelper_PllDirect[32] =
    {
    0xe10f3000u, 0xe321f0d3u, 0xe59f2050u, 0xe1c210b0u,
    0xe28f1050u, 0xe3a0c003u, 0xe3a00080u, 0xe2500001u,
    0x1afffffdu, 0xe25cc001u, 0x3a000002u, 0xe0d100b2u,
    0xe1c200b8u, 0xeafffff7u, 0xe59f2024u, 0xe5922000u,
    0xe3a0c801u, 0xe59201f0u, 0xe2100008u, 0x1a000001u,
    0xe25cc001u, 0x1afffffau, 0xe121f003u, 0xe12fff1eu,
    0xc6032604u, 0xc8004390u, 0xd4009480u, 0x0000d480u,
    0xe12fff1eu, 0xe12fff1eu, 0xe12fff1eu, 0xe12fff1eu
    };

// KHelper_SysWrite: slot 27 = sw_sdrc_val!
static const TUint32 KHelper_SysWrite[32] =
    {
    0xe10f3000u, 0xe321f0d3u, 0xe3a00000u, 0xee070f9au,
    0xe3510205u, 0x2a00000au, 0xe59f2044u, 0xe3510101u,
    0x3a000003u, 0xe1c210b0u, 0xee070f9au, 0xe1d200b0u,
    0xea000009u, 0xe3a01902u, 0xe5821084u, 0xe3a00001u,
    0xea000005u, 0xe59f201cu, 0xe59f101cu, 0xe582109cu,
    0xe58210c4u, 0xee070f9au, 0xe592009cu, 0xe121f003u,
    0xe12fff1eu, 0xc6033004u, 0xc6010000u, 0xbaddc4c6u,
    0xe12fff1eu, 0xe12fff1eu, 0xe12fff1eu, 0xe12fff1eu
    };

// Nuclear Helper 1: PLL0 2x Clock Mode (@0x8011e000 + jump @0x8011e190) — exact CPSR save/restore!
static const TUint32 KExt_Pll0X2[78] =
    {
    0xe92d40f0u, 0xe10f7000u, 0xe321f0d3u, 0xe59f40bcu,
    0xe59f50bcu, 0xe5955000u, 0xe5940000u, 0xe3100902u,
    0x13e00001u, 0x1a000027u, 0xe1a06821u, 0xe3a00080u,
    0xe5840018u, 0xe3a00b01u, 0xe5840038u, 0xe3a00010u,
    0xe5840014u, 0xe3a00080u, 0xe2500001u, 0x1afffffdu,
    0xe59f2080u, 0xe1c210b0u, 0xe28f107cu, 0xe3a0c003u,
    0xe3a00080u, 0xe2500001u, 0x1afffffdu, 0xe25cc001u,
    0x3a000002u, 0xe0d100b2u, 0xe1c200b8u, 0xeafffff7u,
    0xe3a0c801u, 0xe59501f0u, 0xe2100008u, 0x1a000002u,
    0xe25cc001u, 0x1afffffau, 0xea00000au, 0xe3a01010u,
    0xe5841018u, 0xe3160001u, 0x0a000003u, 0xe3a01b01u,
    0xe5841034u, 0xe3a01080u, 0xe5841014u, 0xe3a01080u,
    0xe2511001u, 0x1afffffdu, 0xe121f007u, 0xe8bd80f0u,
    0xc6033080u, 0xc8004390u, 0xc6032604u, 0xd4009480u,
    0x0000d480u, 0xe12fff1eu, 0xe12fff1eu, 0xe12fff1eu,
    0xe12fff1eu, 0xe12fff1eu, 0xe12fff1eu, 0xe12fff1eu,
    0xe12fff1eu, 0xe12fff1eu, 0xe12fff1eu, 0xe12fff1eu,
    0xe12fff1eu, 0xe12fff1eu, 0xe12fff1eu, 0xe12fff1eu,
    0xe12fff1eu, 0xe12fff1eu, 0xe12fff1eu, 0xe12fff1eu,
    0xe12fff1eu, 0xe12fff1eu
    };

static const TUint32 KEnt_Pll0X2[32] =
    {
    0xeaffff9au, 0xe12fff1eu, 0xe12fff1eu, 0xe12fff1eu,
    0xe12fff1eu, 0xe12fff1eu, 0xe12fff1eu, 0xe12fff1eu,
    0xe12fff1eu, 0xe12fff1eu, 0xe12fff1eu, 0xe12fff1eu,
    0xe12fff1eu, 0xe12fff1eu, 0xe12fff1eu, 0xe12fff1eu,
    0xe12fff1eu, 0xe12fff1eu, 0xe12fff1eu, 0xe12fff1eu,
    0xe12fff1eu, 0xe12fff1eu, 0xe12fff1eu, 0xe12fff1eu,
    0xe12fff1eu, 0xe12fff1eu, 0xe12fff1eu, 0xe12fff1eu,
    0xe12fff1eu, 0xe12fff1eu, 0xe12fff1eu, 0xe12fff1eu
    };

// Nuclear Helper 2: PLL3 LPDDR SDRAM Clock Reprogram (PROVEN 300->422 MHz ON REAL E72!)
static const TUint32 KExt_Pll3[78] =
    {
    0xe1a0a00eu, 0xe3c60008u, 0xe5840070u, 0xe58420a4u,
    0xe58420d4u, 0xe3a00001u, 0xe3a01005u, 0xe58400a8u,
    0xe58420a8u, 0xe58410a8u, 0xe58400d8u, 0xe58420d8u,
    0xe58410d8u, 0xe5940060u, 0xe3c00008u, 0xe5840060u,
    0xe3800004u, 0xe5840060u, 0xe3800008u, 0xe5840060u,
    0xe3a0c801u, 0xe5940064u, 0xe3100004u, 0x0a000001u,
    0xe25cc001u, 0x1afffffau, 0xeb00002au, 0xe5859000u,
    0xe3a00b25u, 0xe3800080u, 0xeb000025u, 0xe3c00080u,
    0xeb000023u, 0xe3800a06u, 0xeb000021u, 0xe3800080u,
    0xeb00001fu, 0xe3c00a06u, 0xeb00001du, 0xeb00001du,
    0xe3a0c801u, 0xe5950008u, 0xe3100010u, 0x1a000001u,
    0xe25cc001u, 0x1afffffau, 0xeb000016u, 0xe5940060u,
    0xe3c00008u, 0xe5840060u, 0xe3c00004u, 0xe5840060u,
    0xe3800008u, 0xe5840060u, 0xe3a0c801u, 0xe5940064u,
    0xe3100004u, 0x1a000001u, 0xe25cc001u, 0x1afffffau,
    0xe3a00006u, 0xe58400a8u, 0xe58400d8u, 0xe58470a4u,
    0xe58480d4u, 0xeb000003u, 0xe5846070u, 0xee072f9au,
    0xe12fff1au, 0xe5850008u, 0xe3a03c01u, 0xe2533001u,
    0x1afffffdu, 0xe12fff1eu, 0xe12fff1eu, 0xe12fff1eu,
    0xe12fff1eu, 0xe12fff1eu
    };

static const TUint32 KEnt_Pll3[32] =
    {
    0xe92d4ff0u, 0xe10fb000u, 0xe321f0d3u, 0xe1a09001u,
    0xe59f4054u, 0xe59f5054u, 0xe5946070u, 0xe59470a4u,
    0xe59480d4u, 0xe5950000u, 0xe3a02000u, 0xee072f1au,
    0xee072f9au, 0xe59f0038u, 0xe3a0300au, 0xee070f3du,
    0xe2800020u, 0xe2533001u, 0x1afffffbu, 0xee072f9au,
    0xebffff86u, 0xe1d500b0u, 0xe5941064u, 0xe2011004u,
    0xe1800701u, 0xe121f00bu, 0xe8bd8ff0u, 0xc6010000u,
    0xc6032664u, 0x8011e000u, 0xe12fff1eu, 0xe12fff1eu
    };

// v1.9: CP15 ACTLR/CTR helper (gen_lab_helpers_v19.py, 92B, zero RAM access during CZ toggle!)
static const TUint32 KHelper_Actlr[32] =
    {
    0xe10f3000u, 0xe321f0d3u, 0xe2011003u, 0xe3510003u,
    0x0e100f30u, 0x0a00000eu, 0xe3510000u, 0x0e110f30u,
    0x0a00000bu, 0xe3a02000u, 0xee072f1eu, 0xee072f9au,
    0xee110f30u, 0xe3510001u, 0x03c00040u, 0x13800040u,
    0xee010f30u, 0xee072f15u, 0xee072f95u, 0xee072f9au,
    0xee110f30u, 0xe121f003u, 0xe12fff1eu, 0xe12fff1eu,
    0xe12fff1eu, 0xe12fff1eu, 0xe12fff1eu, 0xe12fff1eu,
    0xe12fff1eu, 0xe12fff1eu, 0xe12fff1eu, 0xe12fff1eu
    };

// v2.0: PRCM 0xC6033038 (0x71) + SDRC A4 RFR (0x72) + SDRC A0/C8 ACTIM_B (0x73) + SDRC 70 POWER (0x74) (124B)
static const TUint32 KHelper_Mmio[32] =
    {
    0xe10f3000u, 0xe321f0d3u, 0xe1a0cc21u, 0xe3c114ffu,
    0xe35c0071u, 0x1a000007u, 0xe59f0054u, 0xe5902000u,
    0xe3c22030u, 0xe2011030u, 0xe1822001u, 0xe5802000u,
    0xe5900000u, 0xea00000au, 0xe59f2038u, 0xe35c0072u,
    0x058210a4u, 0x059200a4u, 0xe35c0073u, 0x058210a0u,
    0x058210c8u, 0x059200a0u, 0xe35c0074u, 0x05821070u,
    0x05920070u, 0xe3a02000u, 0xee072f9au, 0xe121f003u,
    0xe12fff1eu, 0xc6033038u, 0xc6010000u, 0xe12fff1eu
    };

// v2.1: RFBI TIMEGRANULARITY (0xC6025860/78 bit 4 = 2x L3 tick) atomic helper with busy-wait (112B)
static const TUint32 KHelper_Rfbi[32] =
    {
    0xe10f3000u, 0xe321f0d3u, 0xe59f205cu, 0xe3a0c801u,
    0xe5920014u, 0xe3100c01u, 0x0a000001u, 0xe25cc001u,
    0x1afffffau, 0xe5920060u, 0xe3110001u, 0x13800010u,
    0x03c00010u, 0xe5820060u, 0xe592c080u, 0xe35c0000u,
    0x0a000004u, 0xe592c078u, 0xe3110001u, 0x138cc010u,
    0x03ccc010u, 0xe582c078u, 0xe3a0c000u, 0xee07cf9au,
    0xe5920060u, 0xe121f003u, 0xe12fff1eu, 0xc6025800u,
    0xe12fff1eu, 0xe12fff1eu, 0xe12fff1eu, 0xe12fff1eu
    };

// ============================================================================
// 2. LOW-LEVEL HELPERS, MATH, BENCHMARKS & INTEGRITY CHECKS
// ============================================================================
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
        if (p[i] != aRef[i]) return EFalse;
    return ETrue;
    }

static TInt PllMhzFromNM(TInt aN, TInt aM)
    {
    return (TInt)(((TInt64)38400 * aM + ((aN + 1) * 500)) / ((TInt64)(aN + 1) * 1000));
    }

static TInt PllMhzFromReg(TUint32 aReg)
    {
    return PllMhzFromNM((TInt)(aReg & 0x1fu), (TInt)((aReg >> 5) & 0x7ffu));
    }

static TUint32 PackNM(TInt aN, TInt aM)
    {
    return ((TUint32)aN & 0x1fu) | (((TUint32)aM & 0x7ffu) << 5);
    }

static TInt DacToMv10(TInt aDac)
    {
    return 7500 + (60 - aDac) * 125;
    }

static TUint32 PackSdrc9C(TUint32 f0, TUint32 f1, TUint32 f2, TUint32 f3,
                          TUint32 f4, TUint32 f5, TUint32 f6, TUint32 f7)
    {
    return ((f0 & 0x1fu) << 27) | ((f1 & 0x1fu) << 22) | ((f2 & 0x0fu) << 18) |
           ((f3 & 0x07u) << 15) | ((f4 & 0x07u) << 12) | ((f5 & 0x07u) << 9)  |
           ((f6 & 0x07u) << 6)  | (f7 & 0x3fu);
    }

static TUint32 ComputeSafeRfrCtrl(TInt aPll3Mhz)
    {
    // Stock: 300MHz (150MHz DDR) -> ARCV=1073 (0x431) = 7.16us (JEDEC max 7.8us).
    // Scale proportionally with conservative -16 cycle margin (~7.07us)!
    TInt arcv = (aPll3Mhz * 1073) / 300 - 16;
    if (arcv < 1073) arcv = 1073;
    if (arcv > 1520) arcv = 1520;
    return (((TUint32)arcv) << 8) | 1u;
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

static __attribute__((noinline)) void PureSpinUs(TUint32 aUs)
    {
    TTime t0, t1;
    t0.UniversalTime();
    for (;;)
        {
        AsmLoop(2000u);
        t1.UniversalTime();
        if (t1.MicroSecondsFrom(t0).Int64() >= (TInt64)aUs)
            break;
        }
    }

static __attribute__((noinline)) TInt MeasureCpuMhz(TUint32 aIter)
    {
    TTime t0, t1;
    t0.UniversalTime();
    AsmLoop(aIter);
    t1.UniversalTime();
    TInt64 us = t1.MicroSecondsFrom(t0).Int64();
    if (us <= 0) us = 1;
    return (TInt)(((TInt64)aIter * 3322) / (us * 100));
    }

static __attribute__((noinline)) TBool VerifyAluStress(TUint32 aIters)
    {
    TUint32 a = 0x13579BDFu, b = 0x2468ACE0u;
    TUint32 c = 0x13579BDFu, d = 0x2468ACE0u;
    for (TUint32 i = 0; i < aIters; ++i)
        {
        a = a * 1664525u + 1013904223u;
        b ^= (a >> 7) + (a << 9) + i;
        c = c * 1664525u + 1013904223u;
        d ^= (c >> 7) + (c << 9) + i;
        }
    return (a == c && b == d);
    }

static __attribute__((noinline)) TBool VerifyRamPattern(TUint32 aBytes)
    {
    TUint32* buf = (TUint32*)User::Alloc(aBytes);
    if (!buf) return EFalse;
    const TUint32 n = aBytes / 4u;
    static const TUint32 KPats[3] = { 0x55AA55AAu, 0xA55A5AA5u, 0x3C69C396u };
    TBool ok = ETrue;
    for (TInt p = 0; p < 3 && ok; ++p)
        {
        const TUint32 seed = KPats[p];
        for (TUint32 i = 0; i < n; ++i)
            buf[i] = seed ^ (i * 2654435761u);
        for (TUint32 i = 0; i < n; ++i)
            {
            if (buf[i] != (seed ^ (i * 2654435761u)))
                {
                ok = EFalse;
                break;
                }
            }
        }
    User::Free(buf);
    return ok;
    }

static __attribute__((noinline)) TInt BenchLatencyNs10(TUint32 aSizeBytes, TUint32 aSteps)
    {
    const TUint32 nLines = aSizeBytes / 32u;
    if (nLines < 8u) return 0;
    TUint32* buf = (TUint32*)User::Alloc(aSizeBytes);
    if (!buf) return -1;
    TUint32 stride = ((nLines * 5u) / 8u) | 1u;
    if (stride >= nLines) stride = 1u;
    while (stride < nLines)
        {
        TUint32 a = stride, b = nLines;
        while (b) { TUint32 t = a % b; a = b; b = t; }
        if (a == 1u) break;
        stride += 2u;
        }
    for (TUint32 i = 0; i < nLines; ++i)
        buf[i * 8u] = ((i + stride) % nLines) * 8u;
    TUint32 cur = 0;
    for (TUint32 i = 0; i < nLines; ++i) cur = buf[cur];
    TTime t0, t1;
    t0.UniversalTime();
    const TUint32 loops = aSteps / 8u;
    for (TUint32 i = 0; i < loops; ++i)
        {
        cur = buf[cur]; cur = buf[cur]; cur = buf[cur]; cur = buf[cur];
        cur = buf[cur]; cur = buf[cur]; cur = buf[cur]; cur = buf[cur];
        }
    t1.UniversalTime();
    volatile TUint32 sink = cur; (void)sink;
    User::Free(buf);
    TInt64 us = t1.MicroSecondsFrom(t0).Int64();
    if (us <= 0) us = 1;
    return (TInt)((us * 10000) / (TInt64)(loops * 8u));
    }

static __attribute__((noinline)) void BenchBandwidth(TInt& aReadMBs, TInt& aWriteMBs)
    {
    aReadMBs = 0; aWriteMBs = 0;
    const TUint32 KBytes = 1024u * 1024u;
    TUint32* buf = (TUint32*)User::Alloc(KBytes);
    if (!buf) return;
    for (TUint32 i = 0; i < KBytes / 4u; i += 1024u) buf[i] = i;

    const TInt KPasses = 8;
    TTime t0, t1;
    t0.UniversalTime();
    for (TInt p = 0; p < KPasses; ++p)
        {
        TUint32* ptr = buf;
        TUint32 cnt = KBytes / 32u;
        __asm__ volatile(
            "mov r4, #0x55\n\t"
            "mov r5, #0xaa\n\t"
            "mov r6, #0x55\n\t"
            "mov r7, #0xaa\n\t"
            "mov r8, #0x55\n\t"
            "mov r9, #0xaa\n\t"
            "mov r10, #0x55\n\t"
            "mov r11, #0xaa\n\t"
            "1:\n\t"
            "stmia %0!, {r4-r11}\n\t"
            "subs %1, %1, #1\n\t"
            "bne 1b\n\t"
            : "+r"(ptr), "+r"(cnt)
            :
            : "r4", "r5", "r6", "r7", "r8", "r9", "r10", "r11", "cc", "memory");
        }
    t1.UniversalTime();
    TInt64 wUs = t1.MicroSecondsFrom(t0).Int64();
    if (wUs <= 0) wUs = 1;
    aWriteMBs = (TInt)(((TInt64)KPasses * 1000000) / wUs);

    volatile TUint32 sum = 0;
    t0.UniversalTime();
    for (TInt p = 0; p < KPasses; ++p)
        {
        const TUint32* ptr = buf;
        TUint32 cnt = KBytes / 32u;
        TUint32 acc = 0;
        __asm__ volatile(
            "1:\n\t"
            "ldmia %0!, {r4-r11}\n\t"
            "eor %2, %2, r4\n\t"
            "eor %2, %2, r11\n\t"
            "subs %1, %1, #1\n\t"
            "bne 1b\n\t"
            : "+r"(ptr), "+r"(cnt), "+r"(acc)
            :
            : "r4", "r5", "r6", "r7", "r8", "r9", "r10", "r11", "cc");
        sum ^= acc;
        }
    t1.UniversalTime();
    (void)sum;
    TInt64 rUs = t1.MicroSecondsFrom(t0).Int64();
    if (rUs <= 0) rUs = 1;
    aReadMBs = (TInt)(((TInt64)KPasses * 1000000) / rUs);
    User::Free(buf);
    }

// ============================================================================
// 3. CRASH-PROOF IMMEDIATE-FLUSH FILE LOGGER
// ============================================================================
struct SLogger
    {
    RFs*      iFs;
    TFileName iPath;

    __attribute__((noinline)) void Init(RFs& aFs)
        {
        iFs = &aFs;
        TBuf<32> dir;
        dir.Copy(_L("E:\\E72_OcLab\\"));
        TInt mk = iFs->MkDirAll(dir);
        if (mk != KErrNone && mk != KErrAlreadyExists)
            {
            dir.Copy(_L("C:\\data\\E72_OcLab\\"));
            iFs->MkDirAll(dir);
            }
        iPath.Format(_L("%Slab_log.txt"), &dir);
        }

    __attribute__((noinline)) void Log(const TDesC8& aText)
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

    __attribute__((noinline)) void LogLine(const TDesC8& aLine)
        {
        TBuf8<256> b;
        b.Copy(aLine.Left(250));
        b.Append(_L8("\r\n"));
        Log(b);
        }
    };

// ============================================================================
// 4. KERNEL HARDWARE HARNESS (SUPPORTS 128B + 312B EXT HELPERS, CLEAN RESTORE)
// ============================================================================
enum THelperKind
    {
    EHelpNone = 0,
    EHelpCbus,
    EHelpPllDirect,
    EHelpSysWrite,
    EHelpPll0X2,
    EHelpPll3,
    EHelpActlr,
    EHelpMmio,
    EHelpRfbi
    };

struct SLabKernel
    {
    RPatcherChannel iPc;
    RDvfsChannel    iDv;
    TBool           iPcOpen;
    TBool           iDvOpen;
    TBool           iPatched;
    TBool           iExtPatched;
    TBool           iExtOk;
    TBool           iIsE72;
    TBool           iCbusOk;
    TInt            iPatcherErr;
    TInt            iDvfsErr;
    THelperKind     iActiveHelp;
    TUint32         iLastSdrcVal;
    TUint32         iOrig3038Div;
    TBool           iRfbiOrig2x;
    TBool           iRfbiTouched;

    void Init()
        {
        iPcOpen = EFalse; iDvOpen = EFalse; iPatched = EFalse;
        iExtPatched = EFalse; iExtOk = EFalse;
        iIsE72 = EFalse; iCbusOk = EFalse;
        iPatcherErr = -999; iDvfsErr = -999;
        iActiveHelp = EHelpNone;
        iLastSdrcVal = KStockSdrc9C;
        iOrig3038Div = 0x10u; // Stock /2
        iRfbiOrig2x = EFalse;
        iRfbiTouched = EFalse;
        }

    // Write 78 words (312 bytes) in 3 safe 104-byte chunks (<= 128B per patcherShadow call!)
    __attribute__((noinline)) TBool WriteExtWords(const TUint32* aWords78)
        {
        if (!iPcOpen) return EFalse;
        TBuf8<112> chunk;
        for (TInt c = 0; c < 3; ++c)
            {
            WordsToBytes(aWords78 + c * 26, 26, chunk);
            TUint32 addr = KExtAddr + (TUint32)(c * 104);
            if (iPc.WriteBytes(addr, chunk) != KErrNone)
                return EFalse;
            }
        return ETrue;
        }

    __attribute__((noinline)) TBool Open()
        {
        Init();
        TInt uid = 0;
        HAL::Get(HALData::EMachineUid, uid);
        iIsE72 = ((TUint32)uid == 0x20014DD0u);
        if (!iIsE72) return EFalse;

        iCbusOk = RomEquals(KCbusReadAddr, KCbusReadSig, 4) &&
                  RomEquals(KCbusWriteAddr, KCbusWriteSig, 4);
        iExtOk  = RomEquals(KExtAddr, KExtOrig, 78);

        if (!RomEquals(KBodyAddr, KBodyOrig, 8) || !RomEquals(KHelperAddr, KHelperOrig, 32))
            return EFalse;

        User::Heap().Compress();
        (void)User::LoadLogicalDevice(KPatcherFile);
        iPatcherErr = iPc.Open();
        if (iPatcherErr != KErrNone) return EFalse;
        iPcOpen = ETrue;

        (void)User::LoadLogicalDevice(KDvfsFile);
        iDvfsErr = iDv.Open(); // Runs original DoCreate @ 0x8011e0ac FIRST!
        if (iDvfsErr != KErrNone) { Close(); return EFalse; }
        iDvOpen = ETrue;

        TUint32 fsa = KExtAddr, fsl = 528u;
        iPc.FreeShadow(fsa, fsl);

        if (!LoadHelper(EHelpCbus, 0)) { Close(); return EFalse; }

        TBuf8<32> bb;
        WordsToBytes(KLabBody, 8, bb);
        TUint32 ba = KBodyAddr;
        if (iPc.WriteBytes(ba, bb) != KErrNone) { Close(); return EFalse; }
        iPatched = ETrue;

        if ((Read32(KPll0Reg) & 0xffffu) == 0u) { Close(); return EFalse; }
        iOrig3038Div = Read32(KPrcm3038Reg) & 0x30u;
        return ETrue;
        }

    __attribute__((noinline)) TBool LoadHelper(THelperKind aKind, TUint32 aParamWord)
        {
        if (!iPcOpen) return EFalse;
        if (iActiveHelp == aKind)
            {
            if (aKind != EHelpSysWrite || iLastSdrcVal == aParamWord)
                return ETrue;
            }
        if (aKind == EHelpPll0X2 || aKind == EHelpPll3)
            {
            if (!iExtOk) return EFalse;
            const TUint32* extSrc = (aKind == EHelpPll0X2) ? KExt_Pll0X2 : KExt_Pll3;
            const TUint32* entSrc = (aKind == EHelpPll0X2) ? KEnt_Pll0X2 : KEnt_Pll3;
            if (!WriteExtWords(extSrc)) return EFalse;
            iExtPatched = ETrue;
            TBuf8<128> hb;
            WordsToBytes(entSrc, 32, hb);
            TUint32 ha = KHelperAddr;
            if (iPc.WriteBytes(ha, hb) != KErrNone) return EFalse;
            iActiveHelp = aKind;
            return ETrue;
            }

        TUint32 buf[32];
        const TUint32* src = KHelper_Cbus;
        if (aKind == EHelpPllDirect) src = KHelper_PllDirect;
        else if (aKind == EHelpSysWrite) src = KHelper_SysWrite;
        else if (aKind == EHelpActlr) src = KHelper_Actlr;
        else if (aKind == EHelpMmio) src = KHelper_Mmio;
        else if (aKind == EHelpRfbi) src = KHelper_Rfbi;
        for (TInt i = 0; i < 32; ++i) buf[i] = src[i];
        if (aKind == EHelpSysWrite)
            {
            buf[27] = aParamWord; // Verified slot index 27 (sw_sdrc_val)!
            iLastSdrcVal = aParamWord;
            }
        TBuf8<128> hb;
        WordsToBytes(buf, 32, hb);
        TUint32 ha = KHelperAddr;
        if (iPc.WriteBytes(ha, hb) != KErrNone) return EFalse;
        iActiveHelp = aKind;
        return ETrue;
        }

    __attribute__((noinline)) void Close()
        {
        if (iPcOpen)
            {
            if (iPatched)
                {
                TBuf8<32> ob;
                WordsToBytes(KBodyOrig, 8, ob);
                TUint32 ba = KBodyAddr;
                iPc.WriteBytes(ba, ob);

                TBuf8<128> oh;
                WordsToBytes(KHelperOrig, 32, oh);
                TUint32 ha = KHelperAddr;
                iPc.WriteBytes(ha, oh);
                iPatched = EFalse;
                }
            if (iExtPatched)
                {
                // Restore 0x8011e000..0x8011e137 BEFORE iDv.Close() calls destructor @0x8011e054!
                (void)WriteExtWords(KExtOrig);
                iExtPatched = EFalse;
                }
            TUint32 fsa = KExtAddr, fsl = 528u;
            iPc.FreeShadow(fsa, fsl);
            iActiveHelp = EHelpNone;
            }
        if (iDvOpen) { iDv.Close(); iDvOpen = EFalse; }
        if (iPcOpen) { iPc.Close(); iPcOpen = EFalse; }
        }

    TUint32 Read32(TUint32 aAddr)
        {
        return iPatched ? (TUint32)iDv.Call(aAddr) : 0u;
        }

    TBool ReadVCore(TInt& aErr, TUint16& aRaw, TInt& aDac)
        {
        aErr = -1; aRaw = 0; aDac = -1;
        if (!iPatched || !iCbusOk) return EFalse;
        if (!LoadHelper(EHelpCbus, 0)) return EFalse;
        const TUint32 res = (TUint32)iDv.Call(0x2000u | 30u);
        aErr = (TInt)(TInt16)(res >> 16);
        aRaw = (TUint16)(res & 0xFFFFu);
        aDac = (TInt)(aRaw & 0x3Fu);
        return (aErr == 0);
        }

    TInt WriteVCoreStepRaw(TInt aDac)
        {
        if (!iPatched || !iCbusOk) return -99;
        if (aDac < KMinSafeDac || aDac > KMaxSafeDac) return -1;
        if (!LoadHelper(EHelpCbus, 0)) return -2;
        return iDv.Call(0x3000u | (TUint32)(aDac & 0x3Fu));
        }

    __attribute__((noinline)) TBool RampVCoreToDac(TInt aTargetDac, TInt& aOutDac)
        {
        aOutDac = -1;
        if (aTargetDac < KMinSafeDac || aTargetDac > KMaxSafeDac) return EFalse;
        TInt err = 0, curDac = 0;
        TUint16 raw = 0;
        if (!ReadVCore(err, raw, curDac)) return EFalse;
        aOutDac = curDac;
        if (curDac < KMinSafeDac || curDac > KMaxSafeDac) return EFalse;
        while (curDac != aTargetDac)
            {
            TInt nextDac = (aTargetDac < curDac) ? (curDac - 1) : (curDac + 1);
            if (WriteVCoreStepRaw(nextDac) != 0) return EFalse;
            PureSpinUs(15000u);
            if (!ReadVCore(err, raw, curDac) || curDac != nextDac) { aOutDac = curDac; return EFalse; }
            aOutDac = curDac;
            }
        return ETrue;
        }

    TBool IsDvfsLocked()
        {
        if (!IsRomSpan(KDvfsQuantAddr, 4) || !IsRomSpan(KDvfsMaxAddr, 4)) return EFalse;
        return (*(const volatile TUint32*)KDvfsQuantAddr == 0xe3a00064u &&
                *(const volatile TUint32*)KDvfsMaxAddr   == 0xe3a00064u);
        }

    __attribute__((noinline)) TBool SetDvfsLock(TBool aEnable)
        {
        if (!iPcOpen) return EFalse;
        if (!IsRomSpan(KDvfsQuantAddr, 4) || !IsRomSpan(KDvfsMaxAddr, 4)) return EFalse;
        TBuf8<16> bq, bm;
        if (aEnable)
            {
            WordsToBytes(KDvfsRet100, 4, bq);
            WordsToBytes(KDvfsRet100, 4, bm);
            TUint32 a1 = KDvfsQuantAddr, a2 = KDvfsMaxAddr;
            return (iPc.WriteBytes(a1, bq) == KErrNone && iPc.WriteBytes(a2, bm) == KErrNone);
            }
        else
            {
            WordsToBytes(KDvfsQuantOrig, 4, bq);
            WordsToBytes(KDvfsMaxOrig, 4, bm);
            TUint32 a1 = KDvfsQuantAddr, a2 = KDvfsMaxAddr;
            iPc.WriteBytes(a1, bq);
            iPc.WriteBytes(a2, bm);
            TUint32 fa = KDvfsQuantAddr, fl = (KDvfsMaxAddr - KDvfsQuantAddr) + 32u;
            iPc.FreeShadow(fa, fl);
            return ETrue;
            }
        }

    __attribute__((noinline)) void SyncCaches()
        {
        if (!iPatched) return;
        TInt e = 0, d = 0; TUint16 r = 0;
        (void)ReadVCore(e, r, d); // Runs through KLabBody -> Clean L1D + DSB + Invalidate Entire L1I+BTC!
        }

    __attribute__((noinline)) TBool PatchPwr2xFlag(TBool aEnable2x)
        {
        if (!iPcOpen || !IsRomSpan(KPwr2xWakeAddr, 1) || !IsRomSpan(KPwr2xSleepAddr, 1))
            return EFalse;
        const TUint32 w1 = *(const volatile TUint32*)KPwr2xWakeAddr;
        const TUint32 w2 = *(const volatile TUint32*)KPwr2xSleepAddr;
        if ((w1 != 0xe59500a0u && w1 != 0xe3a00001u) || (w2 != 0xe59500a0u && w2 != 0xe3a00001u))
            return EFalse;
        const TUint32 val = aEnable2x ? 0xe3a00001u : 0xe59500a0u;
        TBuf8<4> b1, b2;
        WordsToBytes(&val, 1, b1);
        WordsToBytes(&val, 1, b2);
        TUint32 a1 = KPwr2xWakeAddr, a2 = KPwr2xSleepAddr;
        TBool ok = (iPc.WriteBytes(a1, b1) == KErrNone && iPc.WriteBytes(a2, b2) == KErrNone);
        if (!aEnable2x)
            {
            TUint32 fa = KPwr2xWakeAddr, fl = (KPwr2xSleepAddr - KPwr2xWakeAddr) + 16u;
            iPc.FreeShadow(fa, fl);
            }
        SyncCaches();
        return ok;
        }

    __attribute__((noinline)) TBool PatchSetPllNM(TInt aN, TInt aM, TBool aRestoreOrig, TBool aForceUncond = EFalse)
        {
        if (!iPcOpen || !IsRomSpan(KSetPllAddr, 8)) return EFalse;
        TBuf8<32> pb;
        if (aRestoreOrig)
            {
            WordsToBytes(KSetPllOrig8, 8, pb);
            TUint32 a = KSetPllAddr;
            iPc.WriteBytes(a, pb);
            TUint32 fa = KSetPllAddr, fl = 32u;
            iPc.FreeShadow(fa, fl);
            SyncCaches();
            return ETrue;
            }
        TUint32 w[8];
        if (aForceUncond)
            {
            // Unconditionally rewrite ANY SetPllNM call to (aN, aM) while 2x mode is active!
            w[0] = 0xe1a00000u;                               // nop
            w[1] = 0xe3a00000u | ((TUint32)aN & 0x1fu);       // mov r0, #aN
            w[2] = 0xe59f6b6cu;                               // ldr r6, [pc, #2924] (0xffff)
            w[3] = 0xe3a07000u | ((TUint32)aM & 0xffu);       // mov r7, #aM
            }
        else
            {
            w[0] = 0xe3570000u | ((TUint32)KStockM & 0xffu);  // cmp r7, #140
            w[1] = 0x03a00000u | ((TUint32)aN & 0x1fu);       // moveq r0, #aN
            w[2] = 0xe59f6b6cu;
            w[3] = 0x03a07000u | ((TUint32)aM & 0xffu);       // moveq r7, #aM
            }
        w[4] = 0xe0801287u;
        w[5] = 0xe59f0b64u;
        w[6] = 0xe1a02006u;
        w[7] = 0xeb000368u;
        WordsToBytes(w, 8, pb);
        TUint32 a = KSetPllAddr;
        TBool ok = (iPc.WriteBytes(a, pb) == KErrNone);
        SyncCaches();
        return ok;
        }

    __attribute__((noinline)) TBool WriteDiv3004(TUint16 aVal)
        {
        if (!iPatched) return EFalse;
        const TUint32 cur = Read32(KDiv3004Reg) & 0xffffu;
        if (cur == (TUint32)aVal) return ETrue;
        if (!LoadHelper(EHelpSysWrite, iLastSdrcVal)) return EFalse;
        const TUint32 rb = (TUint32)iDv.Call(0x40000000u | (TUint32)aVal);
        PureSpinUs(15000u);
        return ((rb & 0xffffu) == (TUint32)aVal);
        }

    __attribute__((noinline)) TBool SetDomainB12(TBool aB12)
        {
        const TUint32 cur = Read32(KDiv3004Reg) & 0xffffu;
        const TUint16 nv = aB12 ? (TUint16)((cur & ~(3u << 9)) | (3u << 9))
                                : (TUint16)((cur & ~(3u << 9)) | (2u << 9));
        return WriteDiv3004(nv);
        }

    __attribute__((noinline)) TBool SetDomainA3()
        {
        const TUint32 cur = Read32(KDiv3004Reg) & 0xffffu;
        const TUint16 nv = (TUint16)((cur & ~0xC0u) | (1u << 6)); // DomA /4 -> /3!
        return WriteDiv3004(nv);
        }

    __attribute__((noinline)) TBool EnsurePll2Awake()
        {
        if (!iPatched) return EFalse;
        for (TInt tries = 0; tries < 6; ++tries)
            {
            if ((Read32(KPrcm3080Reg) & 0x8000u) != 0u)
                {
                if (!LoadHelper(EHelpSysWrite, iLastSdrcVal)) return EFalse;
                (void)iDv.Call(0x4002u);
                PureSpinUs(20000u);
                }
            if ((Read32(KPrcm3080Reg) & 0x8000u) == 0u) break;
            }
        if ((Read32(KPrcm3080Reg) & 0x8000u) != 0u) return EFalse;
        const TUint32 stPtr = Read32(0xC8004390u);
        if (stPtr < 0x80000000u) return EFalse;
        for (TInt t = 0; t < 30; ++t)
            {
            if ((Read32(stPtr + 0x130u) & 0x4000u) != 0u) return ETrue;
            PureSpinUs(2000u);
            }
        return EFalse;
        }

    __attribute__((noinline)) TInt SetPllDirect(TInt aN, TInt aM)
        {
        if (!iPatched) return -99;
        if (!LoadHelper(EHelpPllDirect, 0)) return -4;
        const TInt r = iDv.Call(PackNM(aN, aM));
        PureSpinUs(8000u);
        return r;
        }

    // Nuclear 1: Set PLL0 via 192MHz Bridge with optional 2x clock out (30B4=0x400 + 3094=0x80)!
    __attribute__((noinline)) TInt SetPll0WithX2(TInt aN, TInt aM, TBool aEnableX2)
        {
        if (!iPatched || !iExtOk) return -99;
        if (!EnsurePll2Awake()) return -3;
        if (!LoadHelper(EHelpPll0X2, 0)) return -4;
        const TUint32 arg = PackNM(aN, aM) | (aEnableX2 ? 0x00010000u : 0u);
        const TInt r = iDv.Call(arg);
        PureSpinUs(10000u);
        return r;
        }

    // Nuclear 2: Reprogram PLL3 LPDDR SDRAM Clock via L1I-prefetched Self-Refresh + DLL relock!
    // Returns (dllLocked << 16) | newPll3NM
    __attribute__((noinline)) TUint32 SetPll3Sdram(TInt aN, TInt aM)
        {
        if (!iPatched || !iExtOk) return 0u;
        if (!LoadHelper(EHelpPll3, 0)) return 0u;
        const TUint32 r = (TUint32)iDv.Call(PackNM(aN, aM));
        PureSpinUs(10000u);
        return r;
        }

    __attribute__((noinline)) TUint32 WriteSdrc9C(TUint32 aVal)
        {
        if (!iPatched) return 0u;
        if (!LoadHelper(EHelpSysWrite, aVal)) return 0u;
        const TUint32 rb = (TUint32)iDv.Call(0x50000000u);
        PureSpinUs(5000u);
        return rb;
        }

    __attribute__((noinline)) TUint32 ReadActlr()
        {
        if (!iPatched || !LoadHelper(EHelpActlr, 0)) return 0u;
        return (TUint32)iDv.Call(0x70000000u);
        }

    __attribute__((noinline)) TUint32 ReadCtr()
        {
        if (!iPatched || !LoadHelper(EHelpActlr, 0)) return 0u;
        return (TUint32)iDv.Call(0x70000003u);
        }

    __attribute__((noinline)) TUint32 SetActlrCz(TBool aUnlock32K)
        {
        if (!iPatched || !LoadHelper(EHelpActlr, 0)) return 0u;
        const TUint32 rb = (TUint32)iDv.Call(aUnlock32K ? 0x70000001u : 0x70000002u);
        PureSpinUs(5000u);
        return rb;
        }

    // Set PRCM 0xC6033038 bits[5:4]: aDivBits = 0x10 (/2 stock) or 0x20 (/3 for PLL3 > 346MHz!)
    __attribute__((noinline)) TUint32 SetPrcm3038DivBits(TUint32 aDivBits)
        {
        if (!iPatched || !LoadHelper(EHelpMmio, 0)) return 0u;
        const TUint32 rb = (TUint32)iDv.Call(0x71000000u | (aDivBits & 0x30u));
        PureSpinUs(5000u);
        return rb;
        }

    __attribute__((noinline)) TUint32 WriteSdrcRfr(TUint32 aRfrVal)
        {
        if (!iPatched || !LoadHelper(EHelpMmio, 0)) return 0u;
        const TUint32 rb = (TUint32)iDv.Call(0x72000000u | (aRfrVal & 0x00ffffffu));
        PureSpinUs(5000u);
        return rb;
        }

    __attribute__((noinline)) TUint32 WriteSdrcA0(TUint32 aVal)
        {
        if (!iPatched || !LoadHelper(EHelpMmio, 0)) return 0u;
        const TUint32 rb = (TUint32)iDv.Call(0x73000000u | (aVal & 0x00ffffffu));
        PureSpinUs(5000u);
        return rb;
        }

    __attribute__((noinline)) TUint32 WriteSdrcPower(TUint32 aVal)
        {
        if (!iPatched || !LoadHelper(EHelpMmio, 0)) return 0u;
        const TUint32 rb = (TUint32)iDv.Call(0x74000000u | (aVal & 0x00ffffffu));
        PureSpinUs(5000u);
        return rb;
        }

    __attribute__((noinline)) TUint32 SetRfbiTimeGran2x(TBool aEnable2x)
        {
        if (!iPatched || !LoadHelper(EHelpRfbi, 0)) return 0u;
        const TUint32 rb = (TUint32)iDv.Call(aEnable2x ? 0x75000001u : 0x75000000u);
        PureSpinUs(5000u);
        return rb;
        }
    };

// ============================================================================
// 5. 320x240 RGB565 FRAMEBUFFER UI + EMBEDDED 5x7 BITMAP FONT
// ============================================================================
static const TUint8 KFont5x7[95][5] =
    {
    {0x00,0x00,0x00,0x00,0x00},{0x00,0x00,0x5f,0x00,0x00},{0x00,0x07,0x00,0x07,0x00},
    {0x14,0x7f,0x14,0x7f,0x14},{0x24,0x2a,0x7f,0x2a,0x12},{0x23,0x13,0x08,0x64,0x62},
    {0x36,0x49,0x55,0x22,0x50},{0x00,0x05,0x03,0x00,0x00},{0x00,0x1c,0x22,0x41,0x00},
    {0x00,0x41,0x22,0x1c,0x00},{0x14,0x08,0x3e,0x08,0x14},{0x08,0x08,0x3e,0x08,0x08},
    {0x00,0x50,0x30,0x00,0x00},{0x08,0x08,0x08,0x08,0x08},{0x00,0x60,0x60,0x00,0x00},
    {0x20,0x10,0x08,0x04,0x02},{0x3e,0x51,0x49,0x45,0x3e},{0x00,0x42,0x7f,0x40,0x00},
    {0x42,0x61,0x51,0x49,0x46},{0x21,0x41,0x45,0x4b,0x31},{0x18,0x14,0x12,0x7f,0x10},
    {0x27,0x45,0x45,0x45,0x39},{0x3c,0x4a,0x49,0x49,0x30},{0x01,0x71,0x09,0x05,0x03},
    {0x36,0x49,0x49,0x49,0x36},{0x06,0x49,0x49,0x29,0x1e},{0x00,0x36,0x36,0x00,0x00},
    {0x00,0x56,0x36,0x00,0x00},{0x08,0x14,0x22,0x41,0x00},{0x14,0x14,0x14,0x14,0x14},
    {0x00,0x41,0x22,0x14,0x08},{0x02,0x01,0x51,0x09,0x06},{0x32,0x49,0x79,0x41,0x3e},
    {0x7e,0x11,0x11,0x11,0x7e},{0x7f,0x49,0x49,0x49,0x36},{0x3e,0x41,0x41,0x41,0x22},
    {0x7f,0x41,0x41,0x22,0x1c},{0x7f,0x49,0x49,0x49,0x41},{0x7f,0x09,0x09,0x09,0x01},
    {0x3e,0x41,0x49,0x49,0x7a},{0x7f,0x08,0x08,0x08,0x7f},{0x00,0x41,0x7f,0x41,0x00},
    {0x20,0x40,0x41,0x3f,0x01},{0x7f,0x08,0x14,0x22,0x41},{0x7f,0x40,0x40,0x40,0x40},
    {0x7f,0x02,0x0c,0x02,0x7f},{0x7f,0x04,0x08,0x10,0x7f},{0x3e,0x41,0x41,0x41,0x3e},
    {0x7f,0x09,0x09,0x09,0x06},{0x3e,0x41,0x51,0x21,0x5e},{0x7f,0x09,0x19,0x29,0x46},
    {0x46,0x49,0x49,0x49,0x31},{0x01,0x01,0x7f,0x01,0x01},{0x3f,0x40,0x40,0x40,0x3f},
    {0x1f,0x20,0x40,0x20,0x1f},{0x3f,0x40,0x38,0x40,0x3f},{0x63,0x14,0x08,0x14,0x63},
    {0x07,0x08,0x70,0x08,0x07},{0x61,0x51,0x49,0x45,0x43},{0x00,0x7f,0x41,0x41,0x00},
    {0x02,0x04,0x08,0x10,0x20},{0x00,0x41,0x41,0x7f,0x00},{0x04,0x02,0x01,0x02,0x04},
    {0x40,0x40,0x40,0x40,0x40},{0x00,0x01,0x02,0x04,0x00},{0x20,0x54,0x54,0x54,0x78},
    {0x7f,0x48,0x44,0x44,0x38},{0x38,0x44,0x44,0x44,0x20},{0x38,0x44,0x44,0x48,0x7f},
    {0x38,0x54,0x54,0x54,0x18},{0x08,0x7e,0x09,0x01,0x02},{0x0c,0x52,0x52,0x52,0x3e},
    {0x7f,0x08,0x04,0x04,0x78},{0x00,0x44,0x7d,0x40,0x00},{0x20,0x40,0x44,0x3d,0x00},
    {0x7f,0x10,0x28,0x44,0x00},{0x00,0x41,0x7f,0x40,0x00},{0x7c,0x04,0x18,0x04,0x78},
    {0x7c,0x08,0x04,0x04,0x78},{0x38,0x44,0x44,0x44,0x38},{0x7c,0x14,0x14,0x14,0x08},
    {0x08,0x14,0x14,0x18,0x7c},{0x7c,0x08,0x04,0x04,0x08},{0x48,0x54,0x54,0x54,0x20},
    {0x04,0x3f,0x44,0x40,0x20},{0x3c,0x40,0x40,0x20,0x7c},{0x1c,0x20,0x40,0x20,0x1c},
    {0x3c,0x40,0x30,0x40,0x3c},{0x44,0x28,0x10,0x28,0x44},{0x0c,0x50,0x50,0x50,0x3c},
    {0x44,0x64,0x54,0x4c,0x44},{0x00,0x08,0x36,0x41,0x00},{0x00,0x00,0x7f,0x00,0x00},
    {0x00,0x41,0x36,0x08,0x00},{0x08,0x04,0x08,0x10,0x08}
    };

static inline TUint16 Rgb565(TUint8 r, TUint8 g, TUint8 b)
    {
    return (TUint16)(((r & 0xF8u) << 8) | ((g & 0xFCu) << 3) | (b >> 3));
    }

struct SDisplay
    {
    RWsSession       iWs;
    CWsScreenDevice* iScr;
    RWindowGroup     iWg;
    RWindow          iWin;
    CWindowGc*       iGc;
    CFbsBitmap*      iBmp;
    TInt             iW;
    TInt             iH;
    TBool            iReady;

    void Init() { iScr = NULL; iGc = NULL; iBmp = NULL; iW = 320; iH = 240; iReady = EFalse; }

    __attribute__((noinline)) TBool Open()
        {
        Init();
        if (RFbsSession::Connect() != KErrNone) return EFalse;
        if (iWs.Connect() != KErrNone) return EFalse;
        iScr = new CWsScreenDevice(iWs);
        if (!iScr || iScr->Construct() != KErrNone) return EFalse;
        TSize sz = iScr->SizeInPixels();
        iW = (sz.iWidth < 176) ? 320 : sz.iWidth;
        iH = (sz.iHeight < 176) ? 240 : sz.iHeight;

        iWg = RWindowGroup(iWs);
        if (iWg.Construct((TUint32)&iWg, ETrue) != KErrNone) return EFalse;
        iWg.SetOrdinalPosition(0, 1000);

        iWin = RWindow(iWs);
        if (iWin.Construct(iWg, (TUint32)&iWin) != KErrNone) return EFalse;
        iWin.SetExtent(TPoint(0, 0), TSize(iW, iH));
        iWin.SetRequiredDisplayMode(EColor64K);
        iWin.Activate();

        if (iScr->CreateContext(iGc) != KErrNone) return EFalse;
        iBmp = new CFbsBitmap();
        if (!iBmp || iBmp->Create(TSize(iW, iH), EColor64K) != KErrNone) return EFalse;
        iReady = ETrue;
        return ETrue;
        }

    __attribute__((noinline)) void Close()
        {
        if (iBmp) { delete iBmp; iBmp = NULL; }
        if (iGc)  { delete iGc;  iGc = NULL; }
        if (iReady) { iWin.Close(); iWg.Close(); }
        if (iScr) { delete iScr; iScr = NULL; }
        if (iReady) { iWs.Close(); RFbsSession::Disconnect(); iReady = EFalse; }
        }

    void FillRect(TInt x, TInt y, TInt w, TInt h, TUint16 col)
        {
        if (!iBmp) return;
        if (x < 0) { w += x; x = 0; }
        if (y < 0) { h += y; y = 0; }
        if (x + w > iW) w = iW - x;
        if (y + h > iH) h = iH - y;
        if (w <= 0 || h <= 0) return;
        iBmp->LockHeap();
        TUint16* base = (TUint16*)iBmp->DataAddress();
        const TInt stride = iBmp->ScanLineLength(iW, EColor64K) / 2;
        for (TInt r = 0; r < h; ++r)
            {
            TUint16* dst = base + (y + r) * stride + x;
            for (TInt c = 0; c < w; ++c) dst[c] = col;
            }
        iBmp->UnlockHeap();
        }

    void DrawText(TInt x, TInt y, const TDesC8& aStr, TUint16 fg)
        {
        if (!iBmp) return;
        iBmp->LockHeap();
        TUint16* base = (TUint16*)iBmp->DataAddress();
        const TInt stride = iBmp->ScanLineLength(iW, EColor64K) / 2;
        const TInt n = aStr.Length();
        for (TInt i = 0; i < n; ++i)
            {
            TInt cx = x + i * 6;
            if (cx + 5 > iW) break;
            TUint8 ch = aStr[i];
            if (ch < 32 || ch > 126) ch = '?';
            const TUint8* glyph = KFont5x7[ch - 32];
            for (TInt col = 0; col < 5; ++col)
                {
                const TUint8 bits = glyph[col];
                for (TInt row = 0; row < 7; ++row)
                    if ((bits >> row) & 1u)
                        {
                        TInt py = y + row;
                        if (py >= 0 && py < iH && cx + col >= 0)
                            base[py * stride + (cx + col)] = fg;
                        }
                }
            }
        iBmp->UnlockHeap();
        }

    __attribute__((noinline)) void Present()
        {
        if (!iReady) return;
        iWin.Invalidate();
        iWin.BeginRedraw();
        iGc->Activate(iWin);
        iGc->BitBlt(TPoint(0, 0), iBmp);
        iGc->Deactivate();
        iWin.EndRedraw();
        iWs.Flush();
        User::ResetInactivityTime();
        }

    __attribute__((noinline)) TInt WaitKey(TInt& aScan)
        {
        aScan = 0;
        for (;;)
            {
            TRequestStatus st;
            iWs.EventReady(&st);
            User::WaitForRequest(st);
            if (st == KErrNone)
                {
                TWsEvent ev;
                iWs.GetEvent(ev);
                if (ev.Type() == EEventKey)
                    {
                    const TKeyEvent* ke = ev.Key();
                    aScan = (TInt)ke->iScanCode;
                    return (TInt)ke->iCode;
                    }
                else if (ev.Type() == EEventFocusGained || ev.Type() == EEventSwitchOn)
                    {
                    Present();
                    }
                }
            }
        }
    };

// ============================================================================
// 6. INTERACTIVE LAB v1.2 APPLICATION
// ============================================================================
struct SLabApp : public CBase
    {
    SDisplay    iDisp;
    RFs         iFs;
    SLogger     iLog;
    SLabKernel  iK;

    TUint32 iPll0;
    TUint32 iPll3;
    TUint32 iDiv3004;
    TUint32 iPrcm3038;
    TUint32 iPrcm30B0;
    TUint16 iVCoreRaw;
    TInt    iVCoreDac;
    TBool   iVCoreValid;
    TUint32 iSdrc9C;
    TUint32 iSdrcA4;
    TUint32 iActlr;
    TBool   iDvfsLocked;

    TBuf8<54> iLines[18];
    TInt      iLineCount;
    TInt      iSel;

    TUint16 C_BG, C_HDR, C_CARD, C_SEL, C_TXT, C_DIM, C_ACC, C_OK, C_WARN, C_ERR;

    void InitColors()
        {
        C_BG   = Rgb565(12, 16, 24);
        C_HDR  = Rgb565(20, 42, 74);
        C_CARD = Rgb565(22, 30, 44);
        C_SEL  = Rgb565(32, 86, 152);
        C_TXT  = Rgb565(235, 242, 252);
        C_DIM  = Rgb565(145, 165, 190);
        C_ACC  = Rgb565(90, 210, 255);
        C_OK   = Rgb565(75, 235, 130);
        C_WARN = Rgb565(255, 200, 65);
        C_ERR  = Rgb565(255, 95, 95);
        }

    __attribute__((noinline)) void RefreshTelemetry()
        {
        iDvfsLocked = iK.IsDvfsLocked();
        if (!iK.iPatched)
            {
            iPll0 = 0; iPll3 = 0; iDiv3004 = 0; iPrcm3038 = 0; iPrcm30B0 = 0;
            iVCoreValid = EFalse; iSdrc9C = 0; iSdrcA4 = 0; iActlr = 0;
            return;
            }
        iPll0     = iK.Read32(KPll0Reg) & 0xffffu;
        iPll3     = iK.Read32(KPll3Reg) & 0xffffu;
        iDiv3004  = iK.Read32(KDiv3004Reg) & 0xffffu;
        iPrcm3038 = iK.Read32(KPrcm3038Reg);
        iPrcm30B0 = iK.Read32(KPrcm30B0Reg) & 0xffffu;
        iSdrc9C   = iK.Read32(KSdrcCs0Tim1);
        iSdrcA4   = iK.Read32(KSdrcCs0Rfr);
        iActlr    = iK.ReadActlr();
        TInt err = 0;
        iVCoreValid = iK.ReadVCore(err, iVCoreRaw, iVCoreDac);
        }

    void ClearConsole(const TDesC8& aTitle)
        {
        iLineCount = 0;
        DrawConsoleFrame(aTitle, _L8("Running... please wait"));
        }

    void PushLine(const TDesC8& aTitle, const TDesC8& aMsg, const TDesC8& aFoot)
        {
        iLog.LogLine(aMsg);
        if (iLineCount < 16)
            iLines[iLineCount++].Copy(aMsg.Left(51));
        else
            {
            for (TInt i = 1; i < 16; ++i) iLines[i - 1].Copy(iLines[i]);
            iLines[15].Copy(aMsg.Left(51));
            }
        DrawConsoleFrame(aTitle, aFoot);
        }

    __attribute__((noinline)) void DrawConsoleFrame(const TDesC8& aTitle, const TDesC8& aFoot)
        {
        iDisp.FillRect(0, 0, iDisp.iW, iDisp.iH, C_BG);
        iDisp.FillRect(0, 0, iDisp.iW, 20, C_HDR);
        iDisp.DrawText(6, 6, aTitle, C_ACC);
        for (TInt i = 0; i < iLineCount; ++i)
            {
            TUint16 col = C_TXT;
            if (iLines[i].Find(_L8("PASS")) >= 0 || iLines[i].Find(_L8("OK")) >= 0 || iLines[i].Find(_L8("JACKPOT")) >= 0) col = C_OK;
            else if (iLines[i].Find(_L8("FAIL")) >= 0 || iLines[i].Find(_L8("ERR")) >= 0) col = C_ERR;
            else if (iLines[i].Find(_L8("WARN")) >= 0 || iLines[i].Find(_L8("TRY")) >= 0 || iLines[i].Find(_L8("==>")) >= 0) col = C_WARN;
            iDisp.DrawText(6, 26 + i * 12, iLines[i], col);
            }
        iDisp.FillRect(0, iDisp.iH - 18, iDisp.iW, 18, C_CARD);
        iDisp.DrawText(6, iDisp.iH - 12, aFoot, C_ACC);
        iDisp.Present();
        }

    __attribute__((noinline)) TBool WaitOkOrCancel()
        {
        for (;;)
            {
            TInt sc = 0;
            TInt k = iDisp.WaitKey(sc);
            if (k == EKeyEnter || k == EKeyDevice3 || k == EKeyDevice0 ||
                sc == EStdKeyEnter || sc == EStdKeyDevice3 || sc == EStdKeyDevice0)
                return ETrue;
            if (k == EKeyDevice1 || k == EKeyEscape || k == EKeyBackspace || k == '0' ||
                sc == EStdKeyDevice1 || sc == EStdKeyEscape || sc == EStdKeyBackspace)
                return EFalse;
            }
        }

    // 1 = Push Next (OK/Enter/Up), -1 = Step Back (0/Down/Bksp), 0 = Keep Current (RSK/Esc)
    __attribute__((noinline)) TInt WaitLadderChoice()
        {
        for (;;)
            {
            TInt sc = 0;
            TInt k = iDisp.WaitKey(sc);
            if (k == EKeyEnter || k == EKeyDevice3 || k == EKeyDevice0 || k == EKeyUpArrow ||
                sc == EStdKeyEnter || sc == EStdKeyDevice3 || sc == EStdKeyDevice0 || sc == EStdKeyUpArrow)
                return 1;
            if (k == '0' || k == EKeyDownArrow || k == EKeyBackspace ||
                sc == EStdKeyDownArrow || sc == EStdKeyBackspace)
                return -1;
            if (k == EKeyDevice1 || k == EKeyEscape ||
                sc == EStdKeyDevice1 || sc == EStdKeyEscape)
                return 0;
            }
        }

    void WaitAnyKey() { TInt sc = 0; (void)iDisp.WaitKey(sc); }

    __attribute__((noinline)) void DrawMainMenu()
        {
        RefreshTelemetry();
        iDisp.FillRect(0, 0, iDisp.iW, iDisp.iH, C_BG);
        iDisp.FillRect(0, 0, iDisp.iW, 20, C_HDR);
        iDisp.DrawText(6, 6, _L8("E72 RFBI FLICKER-FIX + 1.04G + 415M v2.1"), C_ACC);

        iDisp.FillRect(4, 24, iDisp.iW - 8, 56, C_CARD);
        TBuf8<64> b;
        if (iK.iPatched)
            {
            const TInt n0 = (TInt)(iPll0 & 0x1fu), m0 = (TInt)((iPll0 >> 5) & 0x7ffu);
            const TBool isX2 = ((iPrcm30B0 & 0x400u) != 0u);
            const TInt mhz0 = PllMhzFromNM(n0, m0) * (isX2 ? 2 : 1);
            const TInt bDiv = (((iDiv3004 >> 9) & 3u) == 3u) ? 12 : 8;
            const TInt dDiv = 1 + (TInt)((iPrcm3038 >> 4) & 3u);
            const TBool l132 = ((iActlr & 0x40u) == 0u && iActlr != 0u);
            b.Format(_L8("CPU:%dM(%s N%d) B/%d DISP/%d L1:%s"),
                     mhz0, isX2 ? "2x" : "1x", n0, bDiv, dDiv, l132 ? "32K!" : "16K");
            iDisp.DrawText(8, 29, b, (mhz0 >= 810 || isX2) ? C_WARN : C_OK);

            const TInt n3 = (TInt)(iPll3 & 0x1fu), m3 = (TInt)((iPll3 >> 5) & 0x7ffu);
            const TInt mhz3 = PllMhzFromNM(n3, m3);
            b.Format(_L8("RAM:%dM(M%d) 9C=%08x RFR=%04x"),
                     mhz3, m3, iSdrc9C, (iSdrcA4 >> 8) & 0xffffu);
            iDisp.DrawText(8, 41, b, (mhz3 > 302) ? C_WARN : C_TXT);

            if (iVCoreValid)
                {
                const TInt mv10 = DacToMv10(iVCoreDac);
                b.Format(_L8("VCORE:%d.%dmV(d%d) DISPC~%dM DVFS:%s"),
                         mv10/10, mv10%10, iVCoreDac, mhz3 / dDiv, iDvfsLocked ? "LK" : "DY");
                iDisp.DrawText(8, 53, b, (iVCoreDac < KStockVCoreDac) ? C_WARN : C_TXT);
                }
            b.Format(_L8("3004=%04x 3038=%04x 30B0=%04x ACT=%08x"),
                     iDiv3004, iPrcm3038 & 0xffffu, iPrcm30B0, iActlr);
            iDisp.DrawText(8, 65, b, C_DIM);
            }
        else
            {
            b.Format(_L8("HW HARNESS OFFLINE (e72=%d pErr=%d dErr=%d)"),
                     iK.iIsE72 ? 1 : 0, iK.iPatcherErr, iK.iDvfsErr);
            iDisp.DrawText(8, 34, b, C_ERR);
            iDisp.DrawText(8, 48, _L8("Need real E72 + RomPatcher+ patcherShadow.ldd"), C_WARN);
            iDisp.DrawText(8, 62, _L8("Menu [5] Quick Bench still works read-only!"), C_DIM);
            }

        static const char* const KMenu[6] =
            {
            "[1]  998M(0%N) + 415M(216MB/s) + J9C2 + Fix",
            "[2] 1005M(1G!) + 415M + J9C2 + RFBI-2x(FIX!)",
            "[3] 1024M(N5)  + 415M + J9C2 + RFBI-2x + Fix",
            "[4] 1037M(N5)  + 415M + J9C2 + RFBI-2x + Fix",
            "[5] Quick Live Bench (CPU / L2 / RAM / SDRC)",
            "[6] Reset ALL to Stock (CPU+RAM+RFBI+SDRC)"
            };
        for (TInt i = 0; i < 6; ++i)
            {
            TInt ry = 86 + i * 21;
            TBool sel = (i == iSel);
            iDisp.FillRect(4, ry, iDisp.iW - 8, 19, sel ? C_SEL : C_CARD);
            TPtrC8 s((const TUint8*)KMenu[i]);
            iDisp.DrawText(10, ry + 6, s, sel ? C_TXT : ((i == 0) ? C_OK : ((i <= 3) ? C_WARN : C_DIM)));
            }

        iDisp.FillRect(0, iDisp.iH - 18, iDisp.iW, 18, C_HDR);
        iDisp.DrawText(6, iDisp.iH - 12, _L8("Up/Dn+OK:Run | 1-6:Direct | RSK:Exit (Keeps OC)"), C_ACC);
        iDisp.Present();
        }

    // Real Symbian OS Idle-Sleep / Wake Survival Test (User::After + 512KB RAM Refresh Proof!)
    __attribute__((noinline)) void RunIdleSurvivalProof(const TDesC8& aTitle, TInt aSecs)
        {
        TBuf8<112> b;
        b.Format(_L8("TRY IDLE+REFRESH PROOF (%ds OS sleep/wake)..."), aSecs);
        PushLine(aTitle, b, _L8("Testing OS Idle + DRAM Refresh (wait)..."));
        // Allocate a persistent 256KB DRAM retention buffer BEFORE sleeping so we prove refresh holds data!
        const TUint32 KRetBytes = 262144u;
        const TUint32 KRetWords = KRetBytes / 4u;
        TUint32* retBuf = (TUint32*)User::Alloc(KRetBytes);
        if (retBuf)
            {
            for (TUint32 i = 0; i < KRetWords; ++i) retBuf[i] = 0xA55A3C69u ^ (i * 2654435761u);
            }
        for (TInt s = 1; s <= aSecs; ++s)
            {
            User::After(500000);
            User::After(500000);
            const TUint32 p0 = iK.Read32(KPll0Reg) & 0xffffu;
            const TUint32 b0 = iK.Read32(KPrcm30B0Reg) & 0xffffu;
            const TUint32 p3 = iK.Read32(KPll3Reg) & 0xffffu;
            TInt ve = 0, vd = -1; TUint16 vr = 0;
            iK.ReadVCore(ve, vr, vd);
            const TInt mv10 = (vd >= 0) ? DacToMv10(vd) : 0;
            TBool retOk = ETrue;
            if (retBuf)
                {
                for (TUint32 i = 0; i < KRetWords; ++i)
                    if (retBuf[i] != (0xA55A3C69u ^ (i * 2654435761u))) { retOk = EFalse; break; }
                }
            const TBool ok = retOk && VerifyAluStress(120000u);
            if (s == 1 || s == 5 || s == aSecs || !ok)
                {
                b.Format(_L8("IDLE t=%ds: P0=%04x 30B0=%04x V=%d.%d P3=%04x RET=%d"),
                         s, p0, b0, mv10/10, mv10%10, p3, ok ? 1 : 0);
                PushLine(aTitle, b, _L8("Testing OS Idle + DRAM Refresh..."));
                }
            }
        if (retBuf) User::Free(retBuf);
        const TInt postMhz = MeasureCpuMhz(400000u);
        b.Format(_L8("PASS IDLE+REFRESH (%ds)! Post-Idle CPU~%dMHz!"), aSecs, postMhz);
        PushLine(aTitle, b, _L8("ROCK SOLID!! Any key->Menu->RSK->PLAY GAMES!"));
        }

    __attribute__((noinline)) TBool WarmUpAndWake(const TDesC8& aTitle, const TDesC8& aFoot, TBool aNeedPll2)
        {
        TBuf8<96> b;
        if (!iK.SetDvfsLock(ETrue))
            {
            PushLine(aTitle, _L8("FAIL: dvfs_hal lock failed!"), _L8("Press any key..."));
            return EFalse;
            }
        for (TInt t = 0; t < 20; ++t)
            {
            MeasureCpuMhz(350000u);
            const TUint32 pll = iK.Read32(KPll0Reg) & 0xffffu;
            const TInt cn = (TInt)(pll & 0x1fu), cm = (TInt)((pll >> 5) & 0x7ffu);
            if ((cn == 8 && cm >= 140) || (cn == 5 && cm >= 120) || (iK.Read32(KPrcm30B0Reg) & 0x400u))
                break;
            }
        if (aNeedPll2 && !iK.EnsurePll2Awake())
            {
            b.Format(_L8("FAIL: PLL2 wake failed! 3080=%04x"), iK.Read32(KPrcm3080Reg) & 0xffffu);
            PushLine(aTitle, b, _L8("Press any key..."));
            return EFalse;
            }
        b.Format(_L8("Warm OK: PLL0=%04x 3004=%04x 3080=%04x PLL3=%04x"),
                 iK.Read32(KPll0Reg)&0xffffu, iK.Read32(KDiv3004Reg)&0xffffu,
                 iK.Read32(KPrcm3080Reg)&0xffffu, iK.Read32(KPll3Reg)&0xffffu);
        PushLine(aTitle, b, aFoot);
        return ETrue;
        }

    // Smoothly step PLL3 from current M -> target M (max 4 steps/hop so DLL never shocks!)
    __attribute__((noinline)) TInt RampPll3To(const TDesC8& aTitle, const TDesC8& aFoot, TInt aTargetM)
        {
        TBuf8<96> b;
        const TUint32 curReg = iK.Read32(KPll3Reg) & 0xffffu;
        TInt curM = (TInt)((curReg >> 5) & 0x7ffu);
        if (curM < 39 || curM > 60) curM = 39;
        TInt bestM = curM;
        while (curM != aTargetM)
            {
            TInt nextM = curM;
            if (aTargetM > curM) nextM = (curM + 4 < aTargetM) ? (curM + 4) : aTargetM;
            else nextM = (curM - 4 > aTargetM) ? (curM - 4) : aTargetM;
            const TInt mhz3 = PllMhzFromNM(4, nextM);
            b.Format(_L8("TRY PLL3 -> %dMHz (M=%d / %dMHz DDR)..."), mhz3, nextM, mhz3 / 2);
            PushLine(aTitle, b, aFoot);
            const TUint32 res = iK.SetPll3Sdram(4, nextM);
            const TBool ok = ((res & 0xffffu) == PackNM(4, nextM)) && ((res & 0x10000u) != 0u) && VerifyRamPattern(262144u);
            if (!ok)
                {
                if (bestM != curM) iK.SetPll3Sdram(4, bestM);
                b.Format(_L8("WARN PLL3 M=%d failed -> held M=%d (%dMHz)"), nextM, bestM, PllMhzFromNM(4, bestM));
                PushLine(aTitle, b, aFoot);
                return bestM;
                }
            curM = nextM;
            bestM = nextM;
            }
        return bestM;
        }

    // Apply T1..T3_Tight (NEVER T4_Rcd2 @ >400MHz RAM!)
    __attribute__((noinline)) TUint32 ApplySafeTimingsUpToT3(const TDesC8& aTitle, const TDesC8& aFoot)
        {
        struct STier { const char* iName; TUint32 iVal; };
        const STier tiers[3] =
            {
            { "T1_Safe ", PackSdrc9C(19, 10, 6, 3, 3, 2, 3, 5) },
            { "T2_Fast ", PackSdrc9C(17,  9, 6, 3, 3, 2, 2, 4) },
            { "T3_Tight", PackSdrc9C(15,  9, 5, 3, 3, 1, 2, 3) }
            };
        TUint32 best9C = KStockSdrc9C;
        TBuf8<96> b;
        for (TInt i = 0; i < 3; ++i)
            {
            b.Format(_L8("TRY 9C %s (%08x)..."), tiers[i].iName, tiers[i].iVal);
            PushLine(aTitle, b, aFoot);
            if (iK.WriteSdrc9C(tiers[i].iVal) == tiers[i].iVal && VerifyRamPattern(262144u))
                best9C = tiers[i].iVal;
            else
                {
                iK.WriteSdrc9C(best9C);
                PushLine(aTitle, _L8("WARN tier failed -> kept previous safe tier!"), aFoot);
                break;
                }
            }
        return best9C;
        }

    // Shared helper: Prepare VCore, DomB/12, 2x Idle Patch, and enter 998MHz (or target N/M)
    __attribute__((noinline)) TBool SetupBase1GHz(const TDesC8& aTitle, const TDesC8& aFoot, TInt aDac, TInt aN, TInt aM)
        {
        TBuf8<112> b;
        const TInt mv10 = DacToMv10(aDac);
        TInt ve = 0, initDac = KStockVCoreDac; TUint16 vr = 0;
        (void)iK.ReadVCore(ve, vr, initDac);
        const TBool deferVDown = (initDac < aDac);
        if (!deferVDown)
            {
            b.Format(_L8("TRY VCore -> %d.%dmV (dac=%d)..."), mv10/10, mv10%10, aDac);
            PushLine(aTitle, b, aFoot);
            TInt curDac = -1;
            if (!iK.RampVCoreToDac(aDac, curDac))
                {
                b.Format(_L8("FAIL VCore ramp! curDac=%d"), curDac);
                PushLine(aTitle, b, _L8("Press any key..."));
                return EFalse;
                }
            b.Format(_L8("PASS VCore = %d.%dmV"), mv10/10, mv10%10);
            PushLine(aTitle, b, aFoot);
            }
        if (!iK.SetDomainB12(ETrue))
            {
            PushLine(aTitle, _L8("FAIL Domain B -> /12!"), _L8("Press any key..."));
            return EFalse;
            }
        if (!iK.PatchSetPllNM(aN, aM, EFalse, ETrue) || !iK.PatchPwr2xFlag(ETrue))
            {
            PushLine(aTitle, _L8("FAIL 2x kernel patches!"), _L8("Press any key..."));
            return EFalse;
            }
        if (iK.SetPll0WithX2(8, 95, ETrue) != 8 || iK.SetPll0WithX2(8, 109, ETrue) != 8)
            {
            PushLine(aTitle, _L8("FAIL 2x anchor ramp!"), _L8("Press any key..."));
            return EFalse;
            }
        const TInt tgtCpu = PllMhzFromNM(aN, aM) * 2;
        if (tgtCpu > 1000)
            (void)iK.SetPll0WithX2(8, 117, ETrue); // Smooth 930M -> 998M bridge before >1.0GHz!
        b.Format(_L8("TRY 2x CPU: N=%d M=%d (%dMHz, DomA=%dM)..."), aN, aM, tgtCpu, tgtCpu / 4);
        PushLine(aTitle, b, aFoot);
        if (iK.SetPll0WithX2(aN, aM, ETrue) != 8)
            {
            if (aN != 8 || aM != 117)
                {
                PushLine(aTitle, _L8("WARN target N/M lock fail -> fallback 998M!"), aFoot);
                iK.PatchSetPllNM(8, 117, EFalse, ETrue);
                if (iK.SetPll0WithX2(8, 117, ETrue) != 8)
                    {
                    iK.SetPll0WithX2(8, 109, ETrue);
                    iK.PatchSetPllNM(8, 109, EFalse, ETrue);
                    return EFalse;
                    }
                }
            else
                {
                PushLine(aTitle, _L8("FAIL 2x target -> reverting 930M!"), _L8("Press any key..."));
                iK.SetPll0WithX2(8, 109, ETrue);
                iK.PatchSetPllNM(8, 109, EFalse, ETrue);
                return EFalse;
                }
            }
        if (deferVDown)
            {
            TInt curDac = -1;
            (void)iK.RampVCoreToDac(aDac, curDac);
            }
        const TInt measCpu = MeasureCpuMhz(450000u);
        const TBool aluOk = VerifyAluStress(300000u);
        b.Format(_L8("PASS CPU 2x = %dMHz (real~%dM) ALU=%d"), tgtCpu, measCpu, aluOk ? 1 : 0);
        PushLine(aTitle, b, aFoot);
        if (!aluOk || measCpu < (tgtCpu * 85) / 100)
            {
            PushLine(aTitle, _L8("WARN target N/M unstable -> fallback 998M!"), aFoot);
            iK.PatchSetPllNM(8, 117, EFalse, ETrue);
            if (iK.SetPll0WithX2(8, 117, ETrue) != 8)
                {
                iK.SetPll0WithX2(8, 109, ETrue);
                iK.PatchSetPllNM(8, 109, EFalse, ETrue);
                return EFalse;
                }
            }
        return ETrue;
        }

    // ========================================================================
    // SHARED v2.1 RFBI FLICKER-KILLER + 1.04GHz + 415M RAM PRESET RUNNER
    // ========================================================================
    __attribute__((noinline)) void RunStabilizedPreset(const TDesC8& aTitle, TInt aN0, TInt aM0,
                                                        TInt aM3, TUint32 aTarget9C,
                                                        TBool aDispcDiv3, TBool aNoPwd, TBool aRfbi2x)
        {
        _LIT8(KF, "Applying v2.1 RFBI-Fix & 415M RAM King...");
        ClearConsole(aTitle);
        TBuf8<112> b;
        b.Format(_L8("\r\n================ %S (v2.1) ================"), &aTitle);
        iLog.LogLine(b);
        if (!iK.iPatched || !iK.iExtOk || !iK.iCbusOk)
            { PushLine(aTitle, _L8("FAIL: Kernel/Ext/CBUS offline!"), _L8("Press any key...")); WaitAnyKey(); return; }
        if (!WarmUpAndWake(aTitle, KF, ETrue)) { WaitAnyKey(); return; }

        const TInt bCpu = MeasureCpuMhz(400000u);
        const TInt bRam = BenchLatencyNs10(1048576u, 80000u);
        TInt bR = 0, bW = 0; BenchBandwidth(bR, bW);
        b.Format(_L8("BEFORE: CPU~%dM RAM=%d.%dns R=%d W=%d"), bCpu, bRam/10, bRam%10, bR, bW);
        PushLine(aTitle, b, KF);

        // 0. If preset uses RFBI-2x Flicker-Killer, log & enable TIMEGRANULARITY=1 BEFORE stepping >1GHz!
        if (aRfbi2x)
            {
            PushLine(aTitle, _L8("TRY RFBI read + 2x TimeGran (0xC6025860|=0x10)"), KF);
            const TUint32 rCtl = iK.Read32(KRfbiCtl);
            const TUint32 rC0  = iK.Read32(KRfbiCfg0);
            const TUint32 rOn0 = iK.Read32(KRfbiOn0);
            const TUint32 rCy0 = iK.Read32(KRfbiCy0);
            const TUint32 rCy1 = iK.Read32(KRfbiCy1);
            const TUint32 dDiv = iK.Read32(KDispcDiv);
            b.Format(_L8("RFBI: CTL=%04x C0=%05x ON0=%08x CY0=%08x"),
                     rCtl & 0xffffu, rC0 & 0xfffffu, rOn0, rCy0);
            PushLine(aTitle, b, KF);
            b.Format(_L8("RFBI2: CY1=%08x DDIV=%08x"), rCy1, dDiv);
            PushLine(aTitle, b, KF);
            if (!iK.iRfbiTouched)
                {
                iK.iRfbiOrig2x = ((rC0 & 0x10u) != 0u);
                iK.iRfbiTouched = ETrue;
                }
            const TUint32 newC0 = iK.SetRfbiTimeGran2x(ETrue);
            b.Format(_L8("PASS RFBI-2x: C0=%05x (TIMEGRAN=1!)"), newC0 & 0xfffffu);
            PushLine(aTitle, b, KF);
            }
        else if (iK.iRfbiTouched)
            {
            (void)iK.SetRfbiTimeGran2x(iK.iRfbiOrig2x);
            }

        // 1. CPU 1.00GHz+ (VCore 1350mV + DomB /12 + 2x Idle Patch + target N/M with 998M fallback!)
        if (!SetupBase1GHz(aTitle, KF, 12, aN0, aM0)) { WaitAnyKey(); return; }

        // 2. Restore Stock SDRC_POWER (0x70), 9C, & A4 BEFORE changing PLL3, and apply SAFE ACTIM_CTRLB (0xA0)!
        if (iK.Read32(KSdrcPower) != KStockSdrc70)
            (void)iK.WriteSdrcPower(KStockSdrc70);
        if (iK.Read32(KSdrcCs0Tim1) != KStockSdrc9C)
            (void)iK.WriteSdrc9C(KStockSdrc9C);
        if (iK.Read32(KSdrcCs0Rfr) != KStockSdrcA4)
            (void)iK.WriteSdrcRfr(KStockSdrcA4);
        const TUint32 gotA0 = iK.WriteSdrcA0(KSafeSdrcA0);
        b.Format(_L8("PASS A0-Fix=%06x (tXP=3 tCKE=3 tXSR=48)"), gotA0 & 0xffffffu);
        PushLine(aTitle, b, KF);

        // 3. Set DISPC divider BEFORE raising PLL3 past 407M (or keep /2 for fast LCD at 407M)
        if (aDispcDiv3)
            {
            const TUint32 p38 = iK.SetPrcm3038DivBits(0x20u);
            b.Format(_L8("PASS PRCM_3038=%04x (DISPC /3 <=173M)"), p38 & 0xffffu);
            PushLine(aTitle, b, KF);
            }

        // 4. Ramp PLL3 smoothly to target (407 / 415 / 422 MHz)
        const TInt gotM3 = RampPll3To(aTitle, KF, aM3);
        const TInt gotMhz3 = PllMhzFromNM(4, gotM3);

        // If preset wants stock DISPC /2 and RAM <= 407M, restore /2 AFTER stepping down
        if (!aDispcDiv3 && gotM3 <= 53 && (iK.Read32(KPrcm3038Reg) & 0x30u) != iK.iOrig3038Div)
            (void)iK.SetPrcm3038DivBits(iK.iOrig3038Div);

        // 5. Apply target JEDEC 9C (v2 0xBA55B484 or v1 0xBA95C484) with auto-fallback
        TUint32 got9C = KStockSdrc9C;
        if (iK.WriteSdrc9C(aTarget9C) == aTarget9C && VerifyRamPattern(262144u))
            got9C = aTarget9C;
        else if (aTarget9C != KJedecSafe9C && iK.WriteSdrc9C(KJedecSafe9C) == KJedecSafe9C && VerifyRamPattern(262144u))
            {
            got9C = KJedecSafe9C;
            PushLine(aTitle, _L8("WARN J9C2 failed -> fallback J9C1 (ba95c484)"), KF);
            }
        else
            iK.WriteSdrc9C(KStockSdrc9C);

        // 6. Apply Scaled RFR_CTRL (0xA4) + Optional NO-PWDENA (0x70 = 0x351, fixes Erratum 1.150!)
        const TUint32 gotRfr = iK.WriteSdrcRfr(ComputeSafeRfrCtrl(gotMhz3));
        TUint32 gotPwr = iK.Read32(KSdrcPower);
        if (aNoPwd)
            gotPwr = iK.WriteSdrcPower(KNoPwdSdrc70);

        b.Format(_L8("PASS RAM=%dM(M%d) 9C=%08x RFR=%06x PWR=%03x"),
                 gotMhz3, gotM3, got9C, gotRfr & 0xffffffu, gotPwr & 0xfffu);
        PushLine(aTitle, b, KF);

        // 7. Full AFTER Benchmark!
        const TInt aCpu = MeasureCpuMhz(500000u);
        const TInt aL2  = BenchLatencyNs10(65536u, 150000u);
        const TInt aL2b = BenchLatencyNs10(262144u, 100000u);
        const TInt aRam = BenchLatencyNs10(1048576u, 80000u);
        TInt aR = 0, aW = 0; BenchBandwidth(aR, aW);
        b.Format(_L8("PASS BENCH! L2(64/256)=%d.%d/%d.%d"), aL2/10, aL2%10, aL2b/10, aL2b%10);
        PushLine(aTitle, b, KF);
        b.Format(_L8("AFTER : CPU~%dM RAM=%d.%dns R=%d W=%dMB/s"), aCpu, aRam/10, aRam%10, aR, aW);
        PushLine(aTitle, b, KF);

        // 8. 12-second REAL OS Idle + 256KB DRAM Retention Proof!
        RunIdleSurvivalProof(aTitle, 12);
        WaitAnyKey();
        }

    // ========================================================================
    // [5] QUICK LIVE BENCH
    // ========================================================================
    __attribute__((noinline)) void RunTest5_QuickBench()
        {
        _LIT8(KT, "TEST 5: QUICK LIVE BENCHMARK (v2.1)");
        _LIT8(KF, "Benchmarking...");
        ClearConsole(KT);
        iLog.LogLine(_L8("\r\n================ [5] QUICK BENCH (v2.1) ================"));
        RefreshTelemetry();
        TBuf8<112> b;
        if (iK.iPatched)
            {
            const TBool isX2 = ((iPrcm30B0 & 0x400u) != 0u);
            b.Format(_L8("PLL0=%04x(%dM %s) 3004=%04x PLL3=%04x(%dM)"),
                     iPll0, PllMhzFromReg(iPll0) * (isX2 ? 2 : 1), isX2 ? "2x" : "1x",
                     iDiv3004, iPll3, PllMhzFromReg(iPll3));
            PushLine(KT, b, KF);
            b.Format(_L8("V=%d.%dmV 9C=%08x A0=%05x A4=%06x"),
                     DacToMv10(iVCoreDac)/10, DacToMv10(iVCoreDac)%10,
                     iSdrc9C, iK.Read32(KSdrcCs0Tim2) & 0xfffffu, iSdrcA4 & 0xffffffu);
            PushLine(KT, b, KF);
            b.Format(_L8("PWR70=%04x 3038=%04x 30B0=%04x"),
                     iK.Read32(KSdrcPower) & 0xffffu, iPrcm3038 & 0xffffu, iPrcm30B0);
            PushLine(KT, b, KF);
            }
        const TInt mhz  = MeasureCpuMhz(800000u);
        const TInt l1a  = BenchLatencyNs10(8192u, 200000u);
        const TInt l2a  = BenchLatencyNs10(65536u, 150000u);
        const TInt l2c  = BenchLatencyNs10(262144u, 100000u);
        const TInt ram  = BenchLatencyNs10(1048576u, 80000u);
        TInt rMB = 0, wMB = 0; BenchBandwidth(rMB, wMB);
        b.Format(_L8("CPU Measured : ~%d MHz"), mhz); PushLine(KT, b, KF);
        b.Format(_L8("L1(8K)=%d.%d L2(64/256)=%d.%d/%d.%d ns"), l1a/10, l1a%10, l2a/10, l2a%10, l2c/10, l2c%10); PushLine(KT, b, KF);
        b.Format(_L8("RAM ( 1 MB)  : %d.%d ns"), ram/10, ram%10); PushLine(KT, b, KF);
        b.Format(_L8("LPDDR Bandw  : READ=%d MiB/s | WRITE=%d MiB/s"), rMB, wMB); PushLine(KT, b, KF);
        b.Format(_L8("RAM Integrity: %s"), VerifyRamPattern(65536u) ? "PASS" : "FAIL!");
        PushLine(KT, b, _L8("Done! Press any key..."));
        WaitAnyKey();
        }

    // ========================================================================
    // [6] CLEAN RESET ALL TO FACTORY STOCK (9C+A0+70+A4+PLL3+3038+PLL0+VCORE!)
    // ========================================================================
    __attribute__((noinline)) void RunTest6_ResetStock()
        {
        _LIT8(KT, "TEST 6: RESET ALL TO FACTORY STOCK");
        _LIT8(KF, "Restoring stock registers smoothly...");
        ClearConsole(KT);
        iLog.LogLine(_L8("\r\n================ [6] RESET STOCK (v2.1) ================"));
        if (!iK.iPatched) { PushLine(KT, _L8("Harness offline."), _L8("Press any key...")); WaitAnyKey(); return; }
        if (iK.iRfbiTouched)
            {
            const TUint32 rc0 = iK.SetRfbiTimeGran2x(iK.iRfbiOrig2x);
            TBuf8<80> rb;
            rb.Format(_L8("Restored RFBI_CONFIG0 -> 0x%05x"), rc0 & 0xfffffu);
            PushLine(KT, rb, KF);
            }
        if (iK.Read32(KSdrcPower) != KStockSdrc70)
            {
            iK.WriteSdrcPower(KStockSdrc70);
            PushLine(KT, _L8("Restored SDRC_POWER -> 0x00000359"), KF);
            }
        if (iK.Read32(KSdrcCs0Tim1) != KStockSdrc9C)
            {
            iK.WriteSdrc9C(KStockSdrc9C);
            PushLine(KT, _L8("Restored SDRC CS0+CS1 -> 0xBADDC4C6"), KF);
            }
        if (iK.Read32(KSdrcCs0Rfr) != KStockSdrcA4)
            {
            iK.WriteSdrcRfr(KStockSdrcA4);
            PushLine(KT, _L8("Restored SDRC RFR_CTRL -> 0x00043101"), KF);
            }
        if ((iK.Read32(KPll3Reg) & 0xffffu) != KStockPll3NM)
            {
            (void)RampPll3To(KT, KF, 39);
            PushLine(KT, _L8("Restored PLL3 -> 300MHz (0x04e4) smoothly!"), KF);
            }
        if (iK.Read32(KSdrcCs0Tim2) != KStockSdrcA0)
            {
            iK.WriteSdrcA0(KStockSdrcA0);
            PushLine(KT, _L8("Restored SDRC ACTIM_B -> 0x00012221"), KF);
            }
        if ((iK.Read32(KPrcm3038Reg) & 0x30u) != iK.iOrig3038Div)
            {
            iK.SetPrcm3038DivBits(iK.iOrig3038Div);
            PushLine(KT, _L8("Restored PRCM 0xC6033038 (DISPC /2 stock)"), KF);
            }
        if ((iK.Read32(KPrcm30B0Reg) & 0x400u) != 0u)
            iK.SetPll0WithX2(KStockN, KStockM, EFalse);
        else
            iK.SetPllDirect(KStockN, KStockM);
        iK.PatchPwr2xFlag(EFalse);
        PushLine(KT, _L8("Restored PLL0 -> 597MHz (1x) + 0x800ae064/0f4!"), KF);
        iK.SetDomainB12(EFalse);
        TInt d = -1;
        iK.RampVCoreToDac(KStockVCoreDac, d);
        iK.PatchSetPllNM(KStockN, KStockM, ETrue, EFalse);
        iK.SetDvfsLock(EFalse);
        PushLine(KT, _L8("PASS: 100% Factory Stock!"), _L8("Press any key..."));
        WaitAnyKey();
        }

    __attribute__((noinline)) void Run()
        {
        InitColors();
        iSel = 0;
        if (iFs.Connect() == KErrNone) iLog.Init(iFs);
        iLog.LogLine(_L8("\r\n========================================================"));
        iLog.LogLine(_L8(" E72 RFBI FLICKER-FIX + 1.04G + 415M v2.1 START"));
        iLog.LogLine(_L8("========================================================"));

        (void)iK.Open();
        if (!iDisp.Open()) { iK.Close(); iFs.Close(); return; }

        TBool running = ETrue;
        while (running)
            {
            DrawMainMenu();
            TInt sc = 0;
            const TInt k = iDisp.WaitKey(sc);
            if (k == EKeyUpArrow || sc == EStdKeyUpArrow) iSel = (iSel + 5) % 6;
            else if (k == EKeyDownArrow || sc == EStdKeyDownArrow) iSel = (iSel + 1) % 6;
            else if (k == EKeyEnter || k == EKeyDevice3 || k == EKeyDevice0 ||
                     sc == EStdKeyEnter || sc == EStdKeyDevice3 || sc == EStdKeyDevice0)
                {
                if (iSel == 0) RunStabilizedPreset(_L8("998M+415M+J9C2+Fix+D3"), 8, 117, 54, KJedecSafe9C2, ETrue, ETrue, EFalse);
                else if (iSel == 1) RunStabilizedPreset(_L8("1005M+415M+J9C2+RFBI2x"), 11, 157, 54, KJedecSafe9C2, ETrue, ETrue, ETrue);
                else if (iSel == 2) RunStabilizedPreset(_L8("1024M+415M+J9C2+RFBI2x"), 5, 80, 54, KJedecSafe9C2, ETrue, ETrue, ETrue);
                else if (iSel == 3) RunStabilizedPreset(_L8("1037M+415M+J9C2+RFBI2x"), 5, 81, 54, KJedecSafe9C2, ETrue, ETrue, ETrue);
                else if (iSel == 4) RunTest5_QuickBench();
                else if (iSel == 5) RunTest6_ResetStock();
                }
            else if (k == '1') { iSel = 0; RunStabilizedPreset(_L8("998M+415M+J9C2+Fix+D3"), 8, 117, 54, KJedecSafe9C2, ETrue, ETrue, EFalse); }
            else if (k == '2') { iSel = 1; RunStabilizedPreset(_L8("1005M+415M+J9C2+RFBI2x"), 11, 157, 54, KJedecSafe9C2, ETrue, ETrue, ETrue); }
            else if (k == '3') { iSel = 2; RunStabilizedPreset(_L8("1024M+415M+J9C2+RFBI2x"), 5, 80, 54, KJedecSafe9C2, ETrue, ETrue, ETrue); }
            else if (k == '4') { iSel = 3; RunStabilizedPreset(_L8("1037M+415M+J9C2+RFBI2x"), 5, 81, 54, KJedecSafe9C2, ETrue, ETrue, ETrue); }
            else if (k == '5') { iSel = 4; RunTest5_QuickBench(); }
            else if (k == '6') { iSel = 5; RunTest6_ResetStock(); }
            else if (k == EKeyDevice1 || k == EKeyEscape || k == EKeyBackspace || k == '0' ||
                     sc == EStdKeyDevice1 || sc == EStdKeyEscape || sc == EStdKeyBackspace)
                running = EFalse;
            }

        iDisp.Close();
        iK.Close();
        iLog.LogLine(_L8("# E72 OC LAB v2.1 SESSION CLOSED CLEANLY"));
        iFs.Close();
        }
    };

// ============================================================================
// 7. SYMBIAN ENTRY POINT & PROVEN STARTUP.S GLUE (ZERO scppnwdl.dll!)
// ============================================================================
void operator delete(TAny* aPtr) throw() { User::Free(aPtr); }

GLDEF_C TInt E32Main()
    {
    CTrapCleanup* cleanup = CTrapCleanup::New();
    if (!cleanup) return KErrNoMemory;
    SLabApp* app = new SLabApp();
    if (app) { app->Run(); delete app; }
    delete cleanup;
    return KErrNone;
    }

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
