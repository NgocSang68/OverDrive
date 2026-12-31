// OverDrive v70 (Version 2.6.70):
//  - 2x CPU up to 998 MHz + VCore up to 1350 mV + 415 MHz LPDDR Turbo + J9C1/J9C2 + A0/70/A4 + DISPC/3
//  - Icon 11: Chip CPU 3D bac-xanh + dong ho toc do 3 mau (SVG Tiny 1.1)
//  - Kim dong ho K1 (mui ten huong tam vien tuong phan) + Vach ngan N3 doi mau (khong cham tron)
//  - 12 bang mau C1..C12 (Mac dinh C2: Trang su tinh khoi)
//  - 3 bo cuc L5 (Mac dinh: Dong ho vach chia), L4 (Thanh ngang tren), L1 (Cot doi chuan)
//  - Co chu dang so 10..18 (Mac dinh 12) + tuy chon In dam chu (Mac dinh Tat)
//  - Cai dat Giao dien & Ngon ngu hien noi trong suot tren giao dien that de xem truoc truc tiep
//  - Menu chinh ben ngoai dung STT vuong bo goc 1..9; ben trong dung cham tron dong deu
//  - Khong dau ngoac don, khong RAM, khong dau cham tron ngan cach; mac dinh Bat giu xung toi da
#include "E72OcMainView.h"
#include "E72OcAppUi.h"
#include "E72OcEngine.h"
#include <eikenv.h>
#include <coemain.h>
#include <gdi.h>
#include <w32std.h>
#include <e32keys.h>
#include <f32file.h>
#include <avkon.hrh>
#include <aknappui.h>

#include "E72OcStrData.h"

// ============================================================================
// 1. VUNG LUU RIENG C:\private\e0a1d4c5\ (XOA APP TU MAT -> CAI LAI BUOC DO MOI!)
// ============================================================================
static TInt  gLang = 0;            // 0 = English, 1 = Vietnamese, 2 = Indonesia
static TInt  gDefK = 61;           // Muc K on dinh da do hoac nguoi dung dat (8..62)
static TInt  gFontLvl = 2;         // 0..8 -> Co chu so 10..18 (Mac dinh 2 = 12)
static TBool gFontBold = EFalse;   // Mac dinh Tat in dam chu
static TBool gPanelFix = ETrue;    // v70: man hinh 60 Hz (vi tri 6 trong Cai dat)
static TBool gKeepDvfsMax = ETrue; // Mac dinh Bat giu xung toi da lien tuc
static TInt  gTheme = 1;           // 0..11 -> C1..C12 (Mac dinh 1 = C2 Trang su tinh khoi)
static TInt  gLayout = 0;          // 0 = L5 (Mac dinh), 1 = L4, 2 = L1

static TInt  gCalibDone = 0;       // 0 = lan dau chua do, 1 = da do xong
static TInt  gCalibMaxK = 62;
static TInt  gCalibCeilK = 999;

static const TInt KMaxCustomSaved = 16;
static TInt gCustomK[KMaxCustomSaved];
static TInt gCustomCount = 0;

_LIT(KUiCfgPath,     "C:\\private\\e0a1d4c5\\ui.cfg");
_LIT(KCalibCfgPath,  "C:\\private\\e0a1d4c5\\calib.cfg");
_LIT(KCustomCfgPath, "C:\\private\\e0a1d4c5\\customk.cfg");

static void PurgeLegacyDataFiles()
    {
    RFs fs;
    if (fs.Connect() != KErrNone) return;
    fs.Delete(_L("C:\\data\\e72oc_ui45.txt"));
    fs.Delete(_L("C:\\data\\e72oc_ui.txt"));
    fs.Delete(_L("C:\\data\\e72oc_calib.txt"));
    fs.Delete(_L("C:\\data\\e72oc_stock.txt"));
    fs.Delete(_L("C:\\data\\e72oc_customk.txt"));
    fs.Delete(_L("C:\\data\\e72oc_state2.txt"));
    fs.Close();
    }

static void SaveSettings()
    {
    RFs fs;
    if (fs.Connect() != KErrNone) return;
    fs.CreatePrivatePath(EDriveC);
    RFile f;
    if (f.Replace(fs, KUiCfgPath, EFileWrite) == KErrNone)
        {
        TBuf8<72> b;
        b.Format(_L8("%d %d %d %d %d %d %d 70 %d\r\n"),
                 gLang, gDefK, gFontLvl, gKeepDvfsMax ? 1 : 0, gTheme, gLayout, gFontBold ? 1 : 0, gPanelFix ? 1 : 0);
        f.Write(b);
        f.Flush();
        f.Close();
        }
    fs.Close();
    }

static void LoadSettings()
    {
    gLang = 0;
    gDefK = 61;
    gFontLvl = 2;        // Co chu 12
    gFontBold = EFalse;  // In dam: Tat
    gKeepDvfsMax = ETrue;// Giu xung toi da: Bat
    gTheme = 1;          // C2: Trang su tinh khoi
    gLayout = 0;         // L5: Dong ho vach chia

    RFs fs;
    if (fs.Connect() != KErrNone) return;
    RFile f;
    if (f.Open(fs, KUiCfgPath, EFileRead) == KErrNone)
        {
        TBuf8<72> b;
        if (f.Read(b) == KErrNone)
            {
            TLex8 lx(b);
            TInt l = 0, k = 45, fl = 2, dm = 1, th = 1, ly = 0, bd = 0, ver = 0;
            lx.SkipSpace();
            if (lx.Val(l) == KErrNone)
                {
                if (l >= 0 && l <= 2) gLang = l;
                lx.SkipSpace();
                if (lx.Val(k) == KErrNone && k >= 1 && k <= 65) gDefK = k;
                lx.SkipSpace();
                const TBool hasFl = (lx.Val(fl) == KErrNone);
                lx.SkipSpace();
                const TBool hasDm = (lx.Val(dm) == KErrNone);
                lx.SkipSpace();
                const TBool hasTh = (lx.Val(th) == KErrNone);
                lx.SkipSpace();
                const TBool hasLy = (lx.Val(ly) == KErrNone);
                lx.SkipSpace();
                const TBool hasBd = (lx.Val(bd) == KErrNone);
                lx.SkipSpace();
                const TBool hasVer = (lx.Val(ver) == KErrNone);
                TInt pf = 1;
                lx.SkipSpace();
                if (hasVer && ver >= 70 && lx.Val(pf) == KErrNone) gPanelFix = (pf != 0);

                if (hasLy && hasBd && hasVer && ver >= 68)
                    {
                    // Dinh dang v68 day du 8 truong
                    if (hasFl && fl >= 0 && fl < 9) gFontLvl = fl;
                    if (hasDm) gKeepDvfsMax = (dm != 0);
                    if (hasTh && th >= 0 && th < 12) gTheme = th;
                    if (ly >= 0 && ly < 3) gLayout = ly;
                    gFontBold = (bd != 0);
                    }
                else
                    {
                    // Nang cap tu ban cu: giu ngon ngu & muc K, ap dung giao dien mac dinh moi v68 (C2, 12, thuong)!
                    if (hasDm) gKeepDvfsMax = (dm != 0);
                    }
                }
            }
        f.Close();
        }
    fs.Close();
    }

static void LoadCalibState()
    {
    gCalibDone = 0;
    gCalibMaxK = 62;
    gCalibCeilK = 999;
    RFs fs;
    if (fs.Connect() != KErrNone) return;
    RFile f;
    if (f.Open(fs, KCalibCfgPath, EFileRead) == KErrNone)
        {
        TBuf8<96> b;
        if (f.Read(b) == KErrNone)
            {
            TLex8 lx(b);
            TInt done = 0, good = 62, ceilK = 999, tryK = 0, recK = 61;
            lx.SkipSpace(); lx.Val(done);
            lx.SkipSpace(); lx.Val(good);
            lx.SkipSpace(); lx.Val(ceilK);
            lx.SkipSpace(); lx.Val(tryK);
            lx.SkipSpace(); lx.Val(recK);
            gCalibDone = (done != 0) ? 1 : 0;
            if (good > 0) gCalibMaxK = good;
            if (ceilK > 0) gCalibCeilK = ceilK;
            }
        f.Close();
        }
    fs.Close();
    }

static TBool IsSavedCustomK(TInt aK)
    {
    for (TInt i = 0; i < gCustomCount; ++i)
        if (gCustomK[i] == aK) return ETrue;
    return EFalse;
    }

static void SaveCustomKList()
    {
    RFs fs;
    if (fs.Connect() != KErrNone) return;
    fs.CreatePrivatePath(EDriveC);
    RFile f;
    if (f.Replace(fs, KCustomCfgPath, EFileWrite) == KErrNone)
        {
        TBuf8<128> b;
        for (TInt i = 0; i < gCustomCount; ++i)
            {
            TBuf8<12> item;
            item.Format((i == 0) ? _L8("%d") : _L8(" %d"), gCustomK[i]);
            b.Append(item);
            }
        b.Append(_L8("\r\n"));
        f.Write(b);
        f.Flush();
        f.Close();
        }
    fs.Close();
    }

static void LoadCustomKList()
    {
    gCustomCount = 0;
    RFs fs;
    if (fs.Connect() != KErrNone) return;
    RFile f;
    if (f.Open(fs, KCustomCfgPath, EFileRead) == KErrNone)
        {
        TBuf8<128> b;
        if (f.Read(b) == KErrNone)
            {
            TLex8 lx(b);
            for (;;)
                {
                lx.SkipSpace();
                if (lx.Eos()) break;
                TInt v = 0;
                if (lx.Val(v) != KErrNone) break;
                if (v >= 1 && v <= 65 && !IsSavedCustomK(v) && gCustomCount < KMaxCustomSaved)
                    gCustomK[gCustomCount++] = v;
                }
            }
        f.Close();
        }
    fs.Close();
    }

static void AddCustomK(TInt aK)
    {
    if (aK < 1 || aK > 65) return;
    if (IsSavedCustomK(aK)) return;
    if (gCustomCount >= KMaxCustomSaved)
        {
        for (TInt i = 1; i < gCustomCount; ++i) gCustomK[i - 1] = gCustomK[i];
        gCustomCount = KMaxCustomSaved - 1;
        }
    gCustomK[gCustomCount++] = aK;
    for (TInt i = 0; i < gCustomCount - 1; ++i)
        for (TInt j = i + 1; j < gCustomCount; ++j)
            if (gCustomK[j] < gCustomK[i])
                { TInt t = gCustomK[i]; gCustomK[i] = gCustomK[j]; gCustomK[j] = t; }
    SaveCustomKList();
    }

static void RemoveCustomK(TInt aK)
    {
    TInt w = 0;
    for (TInt i = 0; i < gCustomCount; ++i)
        if (gCustomK[i] != aK) gCustomK[w++] = gCustomK[i];
    gCustomCount = w;
    SaveCustomKList();
    }

// ============================================================================
// 2. HE THONG 9 CO CHU DANG SO (10..18, MAC DINH 12) + TUY CHON IN DAM (MAC DINH BAT)
// ============================================================================
static TPtrC Tr(TInt aId)
    {
    const TInt i = aId * 3 + gLang;
    return TPtrC(KStrPool + KStrOff[i], KStrLen[i]);
    }

TPtrC OdTr(TInt aId) { return Tr(aId); }
TInt OdLang() { return gLang; }

static inline TInt FontNumber() { return 10 + ((gFontLvl >= 0 && gFontLvl < 9) ? gFontLvl : 2); }

// 9 muc co chu so: 10, 11, 12 (Mac dinh), 13, 14, 15, 16, 17, 18
static const TInt KFontHdrPct[9]  = { 72, 75, 78, 82, 86, 90, 95, 100, 106 };
static const TInt KFontMainPct[9] = { 84, 91, 98, 105, 112, 119, 127, 135, 144 };
static const TInt KFontSubPct[9]  = { 76, 82, 88, 94, 100, 107, 114, 121, 129 };
static const TInt KFontTitPct[9]  = { 80, 84, 88, 93, 98, 104, 110, 116, 124 };
static const TInt KFontBigPct[9]  = { 104, 108, 112, 116, 121, 126, 131, 136, 142 };

static CFont* gF[5] = { NULL, NULL, NULL, NULL, NULL };
static TBool gOwn[5] = { EFalse, EFalse, EFalse, EFalse, EFalse };
static TInt gCapSum[5] = { -10, -11, -9, -13, -16 };
#define gFh   (gF[0])
#define gFn   (gF[1])
#define gFs   (gF[2])
#define gFt   (gF[3])
#define gFBig (gF[4])

static void FreeFonts()
    {
    CEikonEnv* env = CEikonEnv::Static();
    for (TInt i = 0; i < 5; ++i)
        {
        if (gF[i] && gOwn[i]) env->ScreenDevice()->ReleaseFont(gF[i]);
        gF[i] = NULL;
        gOwn[i] = EFalse;
        }
    }

static void LoadFonts()
    {
    FreeFonts();
    CEikonEnv* env = CEikonEnv::Static();
    CWsScreenDevice* dev = env->ScreenDevice();
    const CFont* sysBase[5] = {
        env->NormalFont(),
        env->AnnotationFont(),
        env->AnnotationFont(),
        env->TitleFont(),
        env->TitleFont()
    };
    const TInt lvl = (gFontLvl >= 0 && gFontLvl < 9) ? gFontLvl : 2;
    const TInt pcts[5] = {
        KFontHdrPct[lvl], KFontMainPct[lvl], KFontSubPct[lvl], KFontTitPct[lvl], KFontBigPct[lvl]
    };

    for (TInt i = 0; i < 5; ++i)
        {
        CFont* f = NULL;
        TFontSpec spec = sysBase[i]->FontSpecInTwips();
        spec.iHeight = (spec.iHeight * pcts[i]) / 100;
        if (spec.iHeight < 86) spec.iHeight = 86;
        if (i == 0 || i == 3 || i == 4)
            spec.iFontStyle.SetStrokeWeight(EStrokeWeightBold);
        else
            spec.iFontStyle.SetStrokeWeight(gFontBold ? EStrokeWeightBold : EStrokeWeightNormal);
        spec.iFontStyle.SetBitmapType(EAntiAliasedGlyphBitmap);

        TInt err = dev->GetNearestFontToDesignHeightInTwips(f, spec);
        if (err != KErrNone || !f)
            err = dev->GetNearestFontInTwips(f, spec);
        if (err == KErrNone && f)
            {
            gF[i] = f;
            gOwn[i] = ETrue;
            }
        else
            {
            gF[i] = (CFont*)sysBase[i];
            gOwn[i] = EFalse;
            }

        CFont::TMeasureTextOutput capOut;
        gF[i]->MeasureText(_L("8"), NULL, &capOut);
        if (capOut.iBounds.Height() > 2)
            gCapSum[i] = capOut.iBounds.iTl.iY + capOut.iBounds.iBr.iY;
        else
            gCapSum[i] = -(gF[i]->AscentInPixels() - gF[i]->DescentInPixels());
        }
    }

static TInt CapSumOfFont(const CFont* aFont)
    {
    for (TInt i = 0; i < 5; ++i)
        if (gF[i] == aFont) return gCapSum[i];
    return -(aFont->AscentInPixels() - aFont->DescentInPixels());
    }

// ============================================================================
// 3. HE THONG 12 BANG MAU CAI TIEN C1..C12 (MAC DINH C11 = DEM XANH KY THUAT!)
// ============================================================================
enum TRightTone
    {
    EToneNone = 0,
    EToneGreen,
    EToneBlue,
    EToneAmber,
    EToneRed
    };

struct TB3Theme
    {
    TUint32 iCanvasTop, iCanvasBot;
    TUint32 iBarL, iBarR, iBarTxt, iBarSub, iBarToast;
    TUint32 iLeftCard, iLeftTint, iLeftBrd;
    TUint32 iRightCard, iRightBrd, iLine;
    TUint32 iSelBg, iSelBrd, iSelTxt, iAccent;
    TUint32 iTxt, iSub;
    TUint32 iSttBg, iSttBrd, iSttTxt, iSttSelBg, iSttSelTxt;
    TUint32 iDialFace; // 0 = tu dong theo bo cuc, != 0 = mat dong ho toi
    TUint32 iArc1, iArc2, iArc3, iArcTrack;
    TUint32 iHeroNum;
    TUint32 iGreen, iBgGreen, iBrdGreen;
    TUint32 iBlue,  iBgBlue,  iBrdBlue;
    TUint32 iAmber, iBgAmber, iBrdAmber;
    TUint32 iRed,   iBgRed,   iBrdRed;
    TUint32 iSep1, iSep2;
    TUint32 iPopupBg, iBackdrop;
    TUint32 iSwatchBg, iSwatchAcc;
    TBool   iPillRight;
    TBool   iIsDark;
    };

static const TB3Theme KB3Themes[12] =
    {
    // 0: C1 — Xanh Troi Sang Nhe (sang hon va thoang hon B3-1 cu)
    {
        0xF5F9FFu, 0xEEF5FFu,
        0xE8F2FEu, 0xE3EEFDu, 0x153878u, 0x4E6E9Eu, 0xB45309u,
        0xFFFFFFu, 0xF3F8FFu, 0xD8E6FAu,
        0xFFFFFFu, 0xD8E6FAu, 0xEFF5FCu,
        0xDCEBFEu, 0x93B9F4u, 0x143D99u, 0x2563EBu,
        0x1E293Bu, 0x64748Bu,
        0xEDF4FEu, 0xCEDEF6u, 0x234EA8u, 0x2563EBu, 0xFFFFFFu,
        0u,
        0x10B981u, 0xF59E0Bu, 0xEF4444u, 0xE5EDF7u,
        0x1A46A8u,
        0x0B8E63u, 0xE8FBF3u, 0xA7F3D0u,
        0x2054C8u, 0xEBF3FFu, 0xB6D2FCu,
        0xC96A04u, 0xFFF6DBu, 0xFCD977u,
        0xDC2626u, 0xFEECECu, 0xFECACAu,
        0x3B82F6u, 0x10B981u,
        0xFFFFFFu, 0x142648u,
        0xE8F2FEu, 0x2563EBu,
        EFalse, EFalse
    },
    // 1: C2 — Trang Su Tinh Khoi
    {
        0xF8FAFCu, 0xF1F5F9u,
        0xFFFFFFu, 0xF8FAFCu, 0x0F295Cu, 0x64748Bu, 0xB45309u,
        0xFFFFFFu, 0xF6F9FCu, 0xDDE5F0u,
        0xFFFFFFu, 0xDDE5F0u, 0xF1F5F9u,
        0xE6F0FFu, 0x93C5FDu, 0x1D4ED8u, 0x1D4ED8u,
        0x1E293Bu, 0x64748Bu,
        0xF1F5F9u, 0xCBD5E1u, 0x334155u, 0x1D4ED8u, 0xFFFFFFu,
        0u,
        0x10B981u, 0xF59E0Bu, 0xEF4444u, 0xE2E8F0u,
        0x0F295Cu,
        0x059669u, 0xECFDF5u, 0xA7F3D0u,
        0x1D4ED8u, 0xEFF6FFu, 0xBFDBFEu,
        0xD97706u, 0xFFFBEBu, 0xFDE68Au,
        0xDC2626u, 0xFEF2F2u, 0xFECACAu,
        0x2563EBu, 0x059669u,
        0xFFFFFFu, 0x0F295Cu,
        0xFFFFFFu, 0x1D4ED8u,
        EFalse, EFalse
    },
    // 2: C3 — Xanh Bang Mat
    {
        0xF2FBFEu, 0xE8F7FCu,
        0xE0F4FCu, 0xD8F0FAu, 0x0C4A6Eu, 0x3B7A9Eu, 0xB45309u,
        0xFFFFFFu, 0xECF8FDu, 0xC7E8F6u,
        0xFFFFFFu, 0xC7E8F6u, 0xEAF6FBu,
        0xD4F0FCu, 0x7DD3FCu, 0x075985u, 0x0284C7u,
        0x0F293Au, 0x52758Au,
        0xE6F6FDu, 0xBAE6FDu, 0x0369A1u, 0x0284C7u, 0xFFFFFFu,
        0u,
        0x10B981u, 0xF59E0Bu, 0xEF4444u, 0xDFF0F7u,
        0x0369A1u,
        0x0D9488u, 0xE6FAF7u, 0x99F6E4u,
        0x0284C7u, 0xE6F5FDu, 0x93D7F9u,
        0xD97706u, 0xFFF7DFu, 0xFCD34Du,
        0xDC2626u, 0xFEECECu, 0xFECACAu,
        0x0284C7u, 0x0D9488u,
        0xFFFFFFu, 0x0C3A54u,
        0xE0F4FCu, 0x0284C7u,
        EFalse, EFalse
    },
    // 3: C4 — Ngoc Bich Sang
    {
        0xF3FCF8u, 0xE9F8F2u,
        0xE1F7EEu, 0xD7F3E8u, 0x065F46u, 0x3B806Cu, 0xB45309u,
        0xFFFFFFu, 0xEEFAF4u, 0xC4EBDCu,
        0xFFFFFFu, 0xC4EBDCu, 0xECF8F3u,
        0xD2F4E5u, 0x6EE7B7u, 0x065F46u, 0x059669u,
        0x143026u, 0x4E7366u,
        0xE7F9F1u, 0xB4EBD5u, 0x047857u, 0x059669u, 0xFFFFFFu,
        0u,
        0x10B981u, 0xF59E0Bu, 0xEF4444u, 0xE0F0E9u,
        0x047857u,
        0x059669u, 0xE5FBF1u, 0x86EFACu,
        0x0284C7u, 0xE8F6FEu, 0x93D5FAu,
        0xD97706u, 0xFFF7DFu, 0xFCD34Du,
        0xDC2626u, 0xFEECECu, 0xFECACAu,
        0x059669u, 0x0284C7u,
        0xFFFFFFu, 0x06382Au,
        0xE1F7EEu, 0x059669u,
        EFalse, EFalse
    },
    // 4: C5 — Oai Huong Nhe
    {
        0xF7F5FFu, 0xEFEBFDu,
        0xECE6FEu, 0xE5DDFDu, 0x3730A3u, 0x665EA8u, 0xB45309u,
        0xFFFFFFu, 0xF3F0FFu, 0xDBD3FAu,
        0xFFFFFFu, 0xDBD3FAu, 0xF2EFFDu,
        0xE1D9FEu, 0xA5B4FCu, 0x3730A3u, 0x4F46E5u,
        0x1E1B3Au, 0x65618Au,
        0xEFEBFDu, 0xCFC6F8u, 0x4338CAu, 0x4F46E5u, 0xFFFFFFu,
        0u,
        0x10B981u, 0xF59E0Bu, 0xEF4444u, 0xE7E3F7u,
        0x4338CAu,
        0x059669u, 0xE8FBF2u, 0xA7F3D0u,
        0x4F46E5u, 0xEEF0FFu, 0xC7D2FEu,
        0xD97706u, 0xFFF6DBu, 0xFCD34Du,
        0xDC2626u, 0xFEECECu, 0xFECACAu,
        0x6366F1u, 0x10B981u,
        0xFFFFFFu, 0x241E5Cu,
        0xECE6FEu, 0x4F46E5u,
        EFalse, EFalse
    },
    // 5: C6 — Kem Ho Phach
    {
        0xFDFBF5u, 0xF8F3E6u,
        0xF6EEDBu, 0xF2E7CEu, 0x7C3A06u, 0x9A6733u, 0xB45309u,
        0xFFFFFFu, 0xFBF7ECu, 0xEADBBFu,
        0xFFFFFFu, 0xEADBBFu, 0xF6EFE0u,
        0xFCEBC2u, 0xF5BE4Fu, 0x853D05u, 0xD97706u,
        0x2C1E10u, 0x7A644Bu,
        0xFAF2DFu, 0xE8D2A4u, 0x9A4B06u, 0xD97706u, 0xFFFFFFu,
        0u,
        0x10B981u, 0xF59E0Bu, 0xEF4444u, 0xEFE7D6u,
        0xB45309u,
        0x0D9468u, 0xE6FAF1u, 0xA7F3D0u,
        0x2563EBu, 0xEAF2FFu, 0xBFDBFEu,
        0xC26106u, 0xFFF3CEu, 0xFCD34Du,
        0xDC2626u, 0xFEECECu, 0xFECACAu,
        0xD97706u, 0x0D9468u,
        0xFFFFFFu, 0x422408u,
        0xF6EEDBu, 0xD97706u,
        EFalse, EFalse
    },
    // 6: C7 — Hong Phan Sang
    {
        0xFEF6F8u, 0xFBECEFu,
        0xFCE6ECu, 0xF9DCE5u, 0x881337u, 0x9F4C65u, 0xB45309u,
        0xFFFFFFu, 0xFDF0F3u, 0xF5CED9u,
        0xFFFFFFu, 0xF5CED9u, 0xFBEFF2u,
        0xFCDCE5u, 0xF497B3u, 0x9F1239u, 0xE11D48u,
        0x2B1720u, 0x7D5867u,
        0xFCE9EEu, 0xF3C2D1u, 0xBE123Cu, 0xE11D48u, 0xFFFFFFu,
        0u,
        0x10B981u, 0xF59E0Bu, 0xEF4444u, 0xF4E4E9u,
        0xBE123Cu,
        0x059669u, 0xE6FAF1u, 0xA7F3D0u,
        0x2563EBu, 0xEAF2FFu, 0xBFDBFEu,
        0xD97706u, 0xFFF6DBu, 0xFCD34Du,
        0xDC2626u, 0xFEECECu, 0xFECACAu,
        0xE11D48u, 0x2563EBu,
        0xFFFFFFu, 0x4A0F24u,
        0xFCE6ECu, 0xE11D48u,
        EFalse, EFalse
    },
    // 7: C8 — Xam Bac Toi Gian
    {
        0xF5F7FAu, 0xECEFF4u,
        0xE8ECF2u, 0xE2E7EFu, 0x1E293Bu, 0x5C6B7Eu, 0xB45309u,
        0xFFFFFFu, 0xF3F5F9u, 0xD6DCE6u,
        0xFFFFFFu, 0xD6DCE6u, 0xEEF1F6u,
        0xDCE6F4u, 0x94A9C9u, 0x0F294Au, 0x334155u,
        0x1E293Bu, 0x64748Bu,
        0xECEFF5u, 0xCBD5E1u, 0x334155u, 0x334155u, 0xFFFFFFu,
        0u,
        0x10B981u, 0xF59E0Bu, 0xEF4444u, 0xE2E8F0u,
        0x1E293Bu,
        0x059669u, 0xE6FAF1u, 0xA7F3D0u,
        0x2563EBu, 0xEAF2FFu, 0xBFDBFEu,
        0xD97706u, 0xFFF6DBu, 0xFCD34Du,
        0xDC2626u, 0xFEECECu, 0xFECACAu,
        0x475569u, 0x059669u,
        0xFFFFFFu, 0x1E293Bu,
        0xE8ECF2u, 0x334155u,
        EFalse, EFalse
    },
    // 8: C9 — Thanh Lam Dai Duong
    {
        0xF3F8FEu, 0xEAF2FDu,
        0x1A4B96u, 0x1468AAu, 0xFFFFFFu, 0xCFE5FFu, 0xFDE047u,
        0xFFFFFFu, 0xF0F6FEu, 0xCFE0F7u,
        0xFFFFFFu, 0xCFE0F7u, 0xEDF3FAu,
        0xD7E8FDu, 0x88B4F2u, 0x143B8Au, 0x1D4ED8u,
        0x182438u, 0x5B6E8Au,
        0xEBF3FDu, 0xC4D8F4u, 0x1D4A9Au, 0x1D4ED8u, 0xFFFFFFu,
        0u,
        0x10B981u, 0xF59E0Bu, 0xEF4444u, 0xE2EAF4u,
        0x1846A0u,
        0x0B875Eu, 0xE4FBF0u, 0x9AE6B4u,
        0x1D4ED8u, 0xE6F0FFu, 0x93C5FDu,
        0xC26106u, 0xFFF4D1u, 0xFCD34Du,
        0xDC2626u, 0xFEECECu, 0xFCA5A5u,
        0x2563EBu, 0x10B981u,
        0xFFFFFFu, 0x122444u,
        0x1A4B96u, 0x38BDF8u,
        ETrue, EFalse
    },
    // 9: C10 — Dong Ho Carbon (Mat kinh toi + Nen sang nhe)
    {
        0xF4F7FCu, 0xEBF0F8u,
        0xE5EDF8u, 0xDEE8F6u, 0x152D5Bu, 0x4E688Eu, 0xB45309u,
        0xFFFFFFu, 0xEEF3FAu, 0xCFDCEBu,
        0xFFFFFFu, 0xCFDCEBu, 0xEEF2F8u,
        0xD8E7FCu, 0x8BB3EEu, 0x163B8Au, 0x1E40AFu,
        0x1B2538u, 0x60708Au,
        0xEAF0F9u, 0xC8D6EBu, 0x264886u, 0x1E40AFu, 0xFFFFFFu,
        0x101B2Eu,
        0x22C55Eu, 0xFBBF24u, 0xF87171u, 0x263449u,
        0xFFFFFFu,
        0x0B8E63u, 0xE4FBF1u, 0xA7F3D0u,
        0x2563EBu, 0xE8F1FFu, 0x93C5FDu,
        0xC96A04u, 0xFFF5D6u, 0xFCD34Du,
        0xDC2626u, 0xFEECECu, 0xFECACAu,
        0x3B82F6u, 0x22C55Eu,
        0xFFFFFFu, 0x101B2Eu,
        0x101B2Eu, 0x22C55Eu,
        ETrue, EFalse
    },
    // 10: C11 — MAC DINH: Dem Xanh Ky Thuat (Midnight Slate)
    {
        0x0F172Au, 0x0B1221u,
        0x17253Du, 0x142238u, 0xF1F5F9u, 0x94A3B8u, 0xFDE047u,
        0x162236u, 0x1A2942u, 0x2A3C57u,
        0x162236u, 0x2A3C57u, 0x22324Au,
        0x1E3A64u, 0x4E8AE6u, 0xFFFFFFu, 0x38BDF8u,
        0xE2E8F0u, 0x94A3B8u,
        0x21324Bu, 0x334A6Bu, 0x93C5FDu, 0x38BDF8u, 0x0F172Au,
        0x101B2Eu,
        0x22C55Eu, 0xFBBF24u, 0xF87171u, 0x283952u,
        0xFFFFFFu,
        0x34D399u, 0x12322Au, 0x1E5A4Bu,
        0x60A5FAu, 0x162C4Eu, 0x2B5288u,
        0xFBBF24u, 0x362A14u, 0x664E1Eu,
        0xF87171u, 0x3B1A22u, 0x722C3Au,
        0x38BDF8u, 0x34D399u,
        0x162236u, 0x060A12u,
        0x0F172Au, 0x38BDF8u,
        ETrue, ETrue
    },
    // 11: C12 — Than Chi Neon (Graphite Dark)
    {
        0x111318u, 0x0B0D11u,
        0x1B1F28u, 0x171B23u, 0xF8FAFCu, 0x9CA3AFu, 0xFDE047u,
        0x181C24u, 0x1E232Eu, 0x2D3342u,
        0x181C24u, 0x2D3342u, 0x252B37u,
        0x233044u, 0x2DD4BFu, 0xFFFFFFu, 0x2DD4BFu,
        0xE5E7EBu, 0x9CA3AFu,
        0x242A36u, 0x374151u, 0x5EEAD4u, 0x14B8A6u, 0x0B0D11u,
        0x12161Eu,
        0x2DD4BFu, 0xFBBF24u, 0xFB7185u, 0x2A303Eu,
        0xFFFFFFu,
        0x2DD4BFu, 0x132E2Cu, 0x1F5651u,
        0x60A5FAu, 0x172742u, 0x2A497Au,
        0xFBBF24u, 0x352813u, 0x634A1Cu,
        0xFB7185u, 0x3B1924u, 0x6F283Eu,
        0x2DD4BFu, 0xFBBF24u,
        0x181C24u, 0x050608u,
        0x111318u, 0x2DD4BFu,
        ETrue, ETrue
    }
    };

static inline const TB3Theme& Th()
    {
    const TInt idx = (gTheme >= 0 && gTheme < 12) ? gTheme : 1;
    return KB3Themes[idx];
    }

static inline TRgb RgbHex(TUint32 aHex)
    {
    return TRgb((TInt)((aHex >> 16) & 0xFFu), (TInt)((aHex >> 8) & 0xFFu), (TInt)(aHex & 0xFFu));
    }

#define COL_WHITE  TRgb(255, 255, 255)
#define COL_NAVY   TRgb(15, 23, 42)
#define COL_TEXT   RgbHex(Th().iTxt)
#define COL_SUB    RgbHex(Th().iSub)
#define COL_BLUE   RgbHex(Th().iBlue)
#define COL_GREEN  RgbHex(Th().iGreen)
#define COL_AMBER  RgbHex(Th().iAmber)
#define COL_RED    RgbHex(Th().iRed)

static TRgb ColOf(TInt aIdx)
    {
    switch (aIdx)
        {
        case 1: return COL_SUB;
        case 2: return COL_BLUE;
        case 3: return COL_GREEN;
        case 4: return COL_AMBER;
        case 5: return COL_RED;
        default: return COL_TEXT;
        }
    }

static TInt StockMhzUi() { return E72OcEngine::StockMhz(); }
static TInt MhzOf(TInt aK) { return E72OcEngine::MhzForK(aK); }
static TInt PctOf(TInt aK) { return E72OcEngine::PctForK(aK); }

// Stability labels come only from the calibration result, never from the level the user picked as default.
static TInt MaxStableK()
    {
    return gCalibMaxK;
    }

static TInt StableK() // same rule as ComputeRecommendedK in the engine
    {
    const TInt k = gCalibMaxK - 1;
    return (k < 8) ? 8 : ((k > 61) ? 61 : k);
    }

static TBool IsMaxStableThreshold(TInt aK)
    {
    return (aK == gCalibMaxK && aK > StableK());
    }

static TBool IsHighRestartRisk(TInt aK)
    {
    return (aK > MaxStableK() || aK > 62);
    }

static TRgb LevelCol(TInt aK)
    {
    if (IsHighRestartRisk(aK)) return COL_RED;
    if (aK == StableK() || IsMaxStableThreshold(aK)) return COL_GREEN;
    return COL_BLUE;
    }

static TInt LevelTagId(TInt aK, TBool aIsCustom)
    {
    if (IsHighRestartRisk(aK))
        return (aK >= 64) ? S_TG_TURBO : S_TG_FORCE;
    if (IsMaxStableThreshold(aK)) return S_TG_CEIL_OK;
    if (aK == StableK()) return S_TG_REC;
    if (aK > StableK()) return S_TG_SAFE;
    if (aIsCustom) return S_TG_SAVED;
    return S_TG_COOL;
    }

// ============================================================================
// 4. BO RASTER KHU RANG CUA 4x4 SUBPIXEL TREN EColor16MU (VONG CUNG + KIM K1 + N3!)
// ============================================================================
struct TSurfCtx
    {
    CFbsBitmap* iBmp;
    TBool iBgr;
    TRect iClip;
    };

static TSurfCtx gSurf = { NULL, EFalse, TRect(0, 0, 0, 0) };

static const TInt KSin5Deg1024[19] =
    {
    0, 89, 178, 265, 350, 433, 512, 587, 658, 724,
    784, 839, 887, 928, 962, 989, 1008, 1020, 1024
    };

static TInt Sin1024U(TInt aDeg0To180)
    {
    TInt u = aDeg0To180;
    if (u < 0) u = 0;
    if (u > 180) u = 180;
    if (u > 90) u = 180 - u;
    const TInt idx = u / 5;
    const TInt rem = u - idx * 5;
    if (idx >= 18) return 1024;
    return KSin5Deg1024[idx] + ((KSin5Deg1024[idx + 1] - KSin5Deg1024[idx]) * rem + 2) / 5;
    }

static TInt Cos1024U(TInt aDeg0To180)
    {
    TInt u = aDeg0To180;
    if (u < 0) u = 0;
    if (u > 180) u = 180;
    if (u <= 90) return Sin1024U(90 - u);
    return -Sin1024U(u - 90);
    }

static inline TUint32 PackRgb(TRgb aCol, TBool aBgr)
    {
    const TUint32 r = (TUint32)aCol.Red();
    const TUint32 g = (TUint32)aCol.Green();
    const TUint32 b = (TUint32)aCol.Blue();
    return aBgr ? ((b << 16) | (g << 8) | r) : ((r << 16) | (g << 8) | b);
    }

static inline TUint32 BlendSwar(TUint32 aDst, TUint32 aSrcRB, TUint32 aSrcG, TInt aA256)
    {
    const TUint32 a = (TUint32)aA256;
    const TUint32 inv = (TUint32)(256 - aA256);
    const TUint32 rb = ((aSrcRB * a + (aDst & 0x00FF00FFu) * inv) >> 8) & 0x00FF00FFu;
    const TUint32 g  = ((aSrcG  * a + (aDst & 0x0000FF00u) * inv) >> 8) & 0x0000FF00u;
    return rb | g;
    }

static inline void PlotSwar(TUint8* aBase, TInt aStride, const TRect& aClip, TInt aX, TInt aY,
                            TUint32 aSrcRB, TUint32 aSrcG, TInt aA256)
    {
    if (aA256 <= 0 || aX < aClip.iTl.iX || aX >= aClip.iBr.iX || aY < aClip.iTl.iY || aY >= aClip.iBr.iY)
        return;
    TUint32* p = reinterpret_cast<TUint32*>(aBase + aY * aStride) + aX;
    if (aA256 >= 256)
        *p = aSrcRB | aSrcG;
    else
        *p = BlendSwar(*p, aSrcRB, aSrcG, aA256);
    }

static void FillRect(CBitmapContext& aGc, const TRect& aR, TRgb aCol)
    {
    aGc.SetPenStyle(CGraphicsContext::ENullPen);
    aGc.SetBrushStyle(CGraphicsContext::ESolidBrush);
    aGc.SetBrushColor(aCol);
    aGc.DrawRect(aR);
    }

static void BlendRect(CBitmapContext& aGc, const TRect& aR, TRgb aCol, TInt aAlpha)
    {
    if (aAlpha <= 0 || aR.Width() <= 0 || aR.Height() <= 0) return;
    if (!gSurf.iBmp || gSurf.iBmp->DisplayMode() != EColor16MU)
        {
        if (aAlpha >= 128) FillRect(aGc, aR, aCol);
        return;
        }
    TRect r(aR);
    r.Intersection(gSurf.iClip);
    if (r.Width() <= 0 || r.Height() <= 0) return;

    const TInt a256 = (aAlpha >= 255) ? 256 : (aAlpha + (aAlpha >> 7));
    const TUint32 packed = PackRgb(aCol, gSurf.iBgr);
    const TUint32 sRB = packed & 0x00FF00FFu;
    const TUint32 sG  = packed & 0x0000FF00u;

    gSurf.iBmp->LockHeap();
    TUint8* base = reinterpret_cast<TUint8*>(gSurf.iBmp->DataAddress());
    const TInt stride = gSurf.iBmp->DataStride();
    for (TInt y = r.iTl.iY; y < r.iBr.iY; ++y)
        {
        TUint32* row = reinterpret_cast<TUint32*>(base + y * stride) + r.iTl.iX;
        TUint32* end = row + r.Width();
        if (a256 >= 256)
            {
            while (row < end) *row++ = packed;
            }
        else
            {
            while (row < end)
                {
                *row = BlendSwar(*row, sRB, sG, a256);
                ++row;
                }
            }
        }
    gSurf.iBmp->UnlockHeap();
    }

static void DrawVertGrad(CBitmapContext& aGc, const TRect& aR, TRgb aTop, TRgb aBot)
    {
    const TInt h = aR.Height();
    if (h <= 0 || aR.Width() <= 0) return;
    if (aTop == aBot || !gSurf.iBmp || gSurf.iBmp->DisplayMode() != EColor16MU)
        {
        FillRect(aGc, aR, aTop);
        return;
        }
    TRect r(aR);
    r.Intersection(gSurf.iClip);
    if (r.Width() <= 0 || r.Height() <= 0) return;

    gSurf.iBmp->LockHeap();
    TUint8* base = reinterpret_cast<TUint8*>(gSurf.iBmp->DataAddress());
    const TInt stride = gSurf.iBmp->DataStride();
    const TInt denom = (h > 1) ? (h - 1) : 1;
    for (TInt y = r.iTl.iY; y < r.iBr.iY; ++y)
        {
        const TInt t = y - aR.iTl.iY;
        const TInt cr = aTop.Red()   + ((aBot.Red()   - aTop.Red())   * t) / denom;
        const TInt cg = aTop.Green() + ((aBot.Green() - aTop.Green()) * t) / denom;
        const TInt cb = aTop.Blue()  + ((aBot.Blue()  - aTop.Blue())  * t) / denom;
        const TUint32 px = PackRgb(TRgb(cr, cg, cb), gSurf.iBgr);
        TUint32* row = reinterpret_cast<TUint32*>(base + y * stride) + r.iTl.iX;
        TUint32* end = row + r.Width();
        while (row < end) *row++ = px;
        }
    gSurf.iBmp->UnlockHeap();
    }

static void DrawHorizGrad(CBitmapContext& aGc, const TRect& aR, TRgb aLeft, TRgb aRight)
    {
    const TInt w = aR.Width();
    if (w <= 0 || aR.Height() <= 0) return;
    if (aLeft == aRight || !gSurf.iBmp || gSurf.iBmp->DisplayMode() != EColor16MU)
        {
        FillRect(aGc, aR, aLeft);
        return;
        }
    TRect r(aR);
    r.Intersection(gSurf.iClip);
    if (r.Width() <= 0 || r.Height() <= 0) return;

    TUint32 linePx[360];
    const TInt maxW = (w < 360) ? w : 360;
    const TInt denom = (maxW > 1) ? (maxW - 1) : 1;
    for (TInt x = 0; x < maxW; ++x)
        {
        const TInt cr = aLeft.Red()   + ((aRight.Red()   - aLeft.Red())   * x) / denom;
        const TInt cg = aLeft.Green() + ((aRight.Green() - aLeft.Green()) * x) / denom;
        const TInt cb = aLeft.Blue()  + ((aRight.Blue()  - aLeft.Blue())  * x) / denom;
        linePx[x] = PackRgb(TRgb(cr, cg, cb), gSurf.iBgr);
        }

    gSurf.iBmp->LockHeap();
    TUint8* base = reinterpret_cast<TUint8*>(gSurf.iBmp->DataAddress());
    const TInt stride = gSurf.iBmp->DataStride();
    for (TInt y = r.iTl.iY; y < r.iBr.iY; ++y)
        {
        TUint32* dst = reinterpret_cast<TUint32*>(base + y * stride) + r.iTl.iX;
        for (TInt x = r.iTl.iX; x < r.iBr.iX; ++x)
            {
            TInt idx = x - aR.iTl.iX;
            if (idx < 0) idx = 0;
            if (idx >= maxW) idx = maxW - 1;
            *dst++ = linePx[idx];
            }
        }
    gSurf.iBmp->UnlockHeap();
    }

static void FillSmoothRR(CBitmapContext& aGc, const TRect& aR, TRgb aFill, TInt aFillAlpha,
                         TRgb aLine, TInt aLineAlpha, TInt aRad)
    {
    const TInt w = aR.Width();
    const TInt h = aR.Height();
    if (w <= 0 || h <= 0) return;
    if (!gSurf.iBmp || gSurf.iBmp->DisplayMode() != EColor16MU)
        {
        aGc.SetBrushStyle(CGraphicsContext::ESolidBrush);
        aGc.SetBrushColor(aFill);
        if (aLineAlpha > 0) { aGc.SetPenStyle(CGraphicsContext::ESolidPen); aGc.SetPenColor(aLine); }
        else aGc.SetPenStyle(CGraphicsContext::ENullPen);
        aGc.DrawRoundRect(aR, TSize(aRad, aRad));
        return;
        }

    TInt rad = aRad;
    if (rad * 2 > w) rad = w / 2;
    if (rad * 2 > h) rad = h / 2;
    if (rad < 1)
        {
        BlendRect(aGc, aR, aFill, aFillAlpha);
        return;
        }

    const TBool hasBrd = (aLineAlpha > 0);
    const TInt inset = hasBrd ? 1 : 0;

    if (aFillAlpha > 0)
        {
        BlendRect(aGc, TRect(aR.iTl.iX + inset, aR.iTl.iY + rad, aR.iBr.iX - inset, aR.iBr.iY - rad), aFill, aFillAlpha);
        if (rad > inset)
            {
            BlendRect(aGc, TRect(aR.iTl.iX + rad, aR.iTl.iY + inset, aR.iBr.iX - rad, aR.iTl.iY + rad), aFill, aFillAlpha);
            BlendRect(aGc, TRect(aR.iTl.iX + rad, aR.iBr.iY - rad, aR.iBr.iX - rad, aR.iBr.iY - inset), aFill, aFillAlpha);
            }
        }

    if (hasBrd)
        {
        const TRect edges[4] = {
            TRect(aR.iTl.iX + rad, aR.iTl.iY, aR.iBr.iX - rad, aR.iTl.iY + 1),
            TRect(aR.iTl.iX + rad, aR.iBr.iY - 1, aR.iBr.iX - rad, aR.iBr.iY),
            TRect(aR.iTl.iX, aR.iTl.iY + rad, aR.iTl.iX + 1, aR.iBr.iY - rad),
            TRect(aR.iBr.iX - 1, aR.iTl.iY + rad, aR.iBr.iX, aR.iBr.iY - rad)
        };
        for (TInt e = 0; e < 4; ++e)
            {
            if (aFillAlpha > 0) BlendRect(aGc, edges[e], aFill, aFillAlpha);
            BlendRect(aGc, edges[e], aLine, aLineAlpha);
            }
        }

    const TInt rOut8 = rad * 8;
    const TInt rIn8  = hasBrd ? ((rad - 1) * 8) : rOut8;
    const TInt rOut2 = rOut8 * rOut8;
    const TInt rIn2  = rIn8 * rIn8;

    const TInt fa256 = (aFillAlpha >= 255) ? 256 : (aFillAlpha + (aFillAlpha >> 7));
    const TInt la256 = (aLineAlpha >= 255) ? 256 : (aLineAlpha + (aLineAlpha >> 7));
    const TUint32 fPack = PackRgb(aFill, gSurf.iBgr);
    const TUint32 lPack = PackRgb(aLine, gSurf.iBgr);
    const TUint32 fRB = fPack & 0x00FF00FFu, fG = fPack & 0x0000FF00u;
    const TUint32 lRB = lPack & 0x00FF00FFu, lG = lPack & 0x0000FF00u;

    gSurf.iBmp->LockHeap();
    TUint8* base = reinterpret_cast<TUint8*>(gSurf.iBmp->DataAddress());
    const TInt stride = gSurf.iBmp->DataStride();

    for (TInt iy = 0; iy < rad; ++iy)
        {
        for (TInt ix = 0; ix < rad; ++ix)
            {
            TInt nIn = 0;
            TInt nBrd = 0;
            for (TInt sy = 0; sy < 4; ++sy)
                {
                const TInt qy = rOut8 - (iy * 8 + sy * 2 + 1);
                const TInt qy2 = qy * qy;
                for (TInt sx = 0; sx < 4; ++sx)
                    {
                    const TInt qx = rOut8 - (ix * 8 + sx * 2 + 1);
                    const TInt d2 = qx * qx + qy2;
                    if (d2 <= rIn2) ++nIn;
                    else if (d2 <= rOut2) ++nBrd;
                    }
                }
            const TInt tot = nIn + nBrd;
            if (tot == 0) continue;

            const TInt af = (tot * fa256 + 8) >> 4;
            const TInt al = hasBrd ? ((nBrd * la256 + 8) >> 4) : 0;
            const TInt xs[2] = { aR.iTl.iX + ix, aR.iBr.iX - 1 - ix };
            const TInt ys[2] = { aR.iTl.iY + iy, aR.iBr.iY - 1 - iy };
            for (TInt cy = 0; cy < 2; ++cy)
                {
                for (TInt cx = 0; cx < 2; ++cx)
                    {
                    if (af > 0) PlotSwar(base, stride, gSurf.iClip, xs[cx], ys[cy], fRB, fG, af);
                    if (al > 0) PlotSwar(base, stride, gSurf.iClip, xs[cx], ys[cy], lRB, lG, al);
                    }
                }
            }
        }
    gSurf.iBmp->UnlockHeap();
    }

static void DrawAaDiscRing(CBitmapContext& aGc, TInt aCx, TInt aCy, TInt aROut8, TInt aRIn8, TRgb aCol, TInt aAlpha)
    {
    if (aROut8 <= 0 || aAlpha <= 0) return;
    if (!gSurf.iBmp || gSurf.iBmp->DisplayMode() != EColor16MU)
        {
        const TInt r = (aROut8 + 4) / 8;
        aGc.SetPenStyle(CGraphicsContext::ESolidPen);
        aGc.SetPenColor(aCol);
        if (aRIn8 <= 0) { aGc.SetBrushStyle(CGraphicsContext::ESolidBrush); aGc.SetBrushColor(aCol); }
        else aGc.SetBrushStyle(CGraphicsContext::ENullBrush);
        aGc.DrawEllipse(TRect(aCx - r, aCy - r, aCx + r + 1, aCy + r + 1));
        return;
        }

    const TInt halfSpan = (aROut8 + 11) / 8;
    const TInt rOut2 = aROut8 * aROut8;
    const TInt rIn2  = (aRIn8 > 0) ? (aRIn8 * aRIn8) : -1;
    const TInt a256  = (aAlpha >= 255) ? 256 : (aAlpha + (aAlpha >> 7));
    const TUint32 packed = PackRgb(aCol, gSurf.iBgr);
    const TUint32 sRB = packed & 0x00FF00FFu, sG = packed & 0x0000FF00u;

    gSurf.iBmp->LockHeap();
    TUint8* base = reinterpret_cast<TUint8*>(gSurf.iBmp->DataAddress());
    const TInt stride = gSurf.iBmp->DataStride();

    for (TInt dy = -halfSpan; dy <= halfSpan; ++dy)
        {
        const TInt py = aCy + dy;
        if (py < gSurf.iClip.iTl.iY || py >= gSurf.iClip.iBr.iY) continue;
        for (TInt dx = -halfSpan; dx <= halfSpan; ++dx)
            {
            const TInt px = aCx + dx;
            if (px < gSurf.iClip.iTl.iX || px >= gSurf.iClip.iBr.iX) continue;

            const TInt cx8 = dx * 8, cy8 = dy * 8;
            const TInt cd2 = cx8 * cx8 + cy8 * cy8;
            if (rIn2 < 0 && aROut8 > 10 && cd2 <= (aROut8 - 8) * (aROut8 - 8))
                {
                PlotSwar(base, stride, gSurf.iClip, px, py, sRB, sG, a256);
                continue;
                }
            if (cd2 > (aROut8 + 8) * (aROut8 + 8)) continue;
            if (rIn2 > 64 && aRIn8 > 8 && cd2 < (aRIn8 - 8) * (aRIn8 - 8)) continue;

            TInt cov = 0;
            for (TInt sy = 0; sy < 4; ++sy)
                {
                const TInt qy = cy8 + (sy * 2 - 3);
                const TInt qy2 = qy * qy;
                for (TInt sx = 0; sx < 4; ++sx)
                    {
                    const TInt qx = cx8 + (sx * 2 - 3);
                    const TInt d2 = qx * qx + qy2;
                    if (d2 <= rOut2 && d2 > rIn2) ++cov;
                    }
                }
            if (cov > 0)
                PlotSwar(base, stride, gSurf.iClip, px, py, sRB, sG, (cov * a256 + 8) >> 4);
            }
        }
    gSurf.iBmp->UnlockHeap();
    }

static void DrawAaSegment(CBitmapContext& aGc, TInt aX0_8, TInt aY0_8, TInt aX1_8, TInt aY1_8,
                          TInt aRad8, TRgb aCol, TInt aAlpha)
    {
    if (!gSurf.iBmp || gSurf.iBmp->DisplayMode() != EColor16MU)
        {
        aGc.SetPenStyle(CGraphicsContext::ESolidPen);
        aGc.SetPenColor(aCol);
        aGc.DrawLine(TPoint(aX0_8 / 8, aY0_8 / 8), TPoint(aX1_8 / 8, aY1_8 / 8));
        return;
        }
    const TInt minX = ((aX0_8 < aX1_8 ? aX0_8 : aX1_8) - aRad8 - 8) / 8;
    const TInt maxX = ((aX0_8 > aX1_8 ? aX0_8 : aX1_8) + aRad8 + 8) / 8;
    const TInt minY = ((aY0_8 < aY1_8 ? aY0_8 : aY1_8) - aRad8 - 8) / 8;
    const TInt maxY = ((aY0_8 > aY1_8 ? aY0_8 : aY1_8) + aRad8 + 8) / 8;

    const TInt vx = aX1_8 - aX0_8;
    const TInt vy = aY1_8 - aY0_8;
    const TInt len2 = vx * vx + vy * vy;
    const TInt r2 = aRad8 * aRad8;
    const TInt a256 = (aAlpha >= 255) ? 256 : (aAlpha + (aAlpha >> 7));
    const TUint32 packed = PackRgb(aCol, gSurf.iBgr);
    const TUint32 sRB = packed & 0x00FF00FFu, sG = packed & 0x0000FF00u;

    gSurf.iBmp->LockHeap();
    TUint8* base = reinterpret_cast<TUint8*>(gSurf.iBmp->DataAddress());
    const TInt stride = gSurf.iBmp->DataStride();

    for (TInt py = minY; py <= maxY; ++py)
        {
        if (py < gSurf.iClip.iTl.iY || py >= gSurf.iClip.iBr.iY) continue;
        for (TInt px = minX; px <= maxX; ++px)
            {
            if (px < gSurf.iClip.iTl.iX || px >= gSurf.iClip.iBr.iX) continue;
            TInt cov = 0;
            for (TInt sy = 0; sy < 4; ++sy)
                {
                const TInt qy = py * 8 + (sy * 2 - 3);
                for (TInt sx = 0; sx < 4; ++sx)
                    {
                    const TInt qx = px * 8 + (sx * 2 - 3);
                    TInt nx = aX0_8, ny = aY0_8;
                    if (len2 > 0)
                        {
                        TInt dot = (qx - aX0_8) * vx + (qy - aY0_8) * vy;
                        if (dot < 0) dot = 0;
                        else if (dot > len2) dot = len2;
                        nx = aX0_8 + (vx * dot) / len2;
                        ny = aY0_8 + (vy * dot) / len2;
                        }
                    const TInt dx = qx - nx, dy = qy - ny;
                    if (dx * dx + dy * dy <= r2) ++cov;
                    }
                }
            if (cov > 0)
                PlotSwar(base, stride, gSurf.iClip, px, py, sRB, sG, (cov * a256 + 8) >> 4);
            }
        }
    gSurf.iBmp->UnlockHeap();
    }

// Tam giac khu rang cua 4x4 subpixel cho kim mui ten K1 (khong FPU)
static void DrawAaFilledTri(CBitmapContext& aGc, TInt aX0_8, TInt aY0_8, TInt aX1_8, TInt aY1_8,
                            TInt aX2_8, TInt aY2_8, TRgb aCol, TInt aAlpha)
    {
    TInt x0 = aX0_8, y0 = aY0_8, x1 = aX1_8, y1 = aY1_8, x2 = aX2_8, y2 = aY2_8;
    const TInt area = (x1 - x0) * (y2 - y0) - (y1 - y0) * (x2 - x0);
    if (area == 0 || aAlpha <= 0) return;
    if (area < 0)
        {
        TInt tx = x1, ty = y1;
        x1 = x2; y1 = y2;
        x2 = tx; y2 = ty;
        }

    if (!gSurf.iBmp || gSurf.iBmp->DisplayMode() != EColor16MU)
        {
        TPoint pts[3] = { TPoint(x0 / 8, y0 / 8), TPoint(x1 / 8, y1 / 8), TPoint(x2 / 8, y2 / 8) };
        aGc.SetPenStyle(CGraphicsContext::ENullPen);
        aGc.SetBrushStyle(CGraphicsContext::ESolidBrush);
        aGc.SetBrushColor(aCol);
        aGc.DrawPolygon(pts, 3);
        return;
        }

    TInt minX8 = x0, maxX8 = x0, minY8 = y0, maxY8 = y0;
    if (x1 < minX8) minX8 = x1;
    if (x2 < minX8) minX8 = x2;
    if (x1 > maxX8) maxX8 = x1;
    if (x2 > maxX8) maxX8 = x2;
    if (y1 < minY8) minY8 = y1;
    if (y2 < minY8) minY8 = y2;
    if (y1 > maxY8) maxY8 = y1;
    if (y2 > maxY8) maxY8 = y2;

    const TInt minX = (minX8 - 8) / 8;
    const TInt maxX = (maxX8 + 8) / 8;
    const TInt minY = (minY8 - 8) / 8;
    const TInt maxY = (maxY8 + 8) / 8;

    const TInt e0x = x1 - x0, e0y = y1 - y0;
    const TInt e1x = x2 - x1, e1y = y2 - y1;
    const TInt e2x = x0 - x2, e2y = y0 - y2;

    const TInt a256 = (aAlpha >= 255) ? 256 : (aAlpha + (aAlpha >> 7));
    const TUint32 packed = PackRgb(aCol, gSurf.iBgr);
    const TUint32 sRB = packed & 0x00FF00FFu, sG = packed & 0x0000FF00u;

    gSurf.iBmp->LockHeap();
    TUint8* base = reinterpret_cast<TUint8*>(gSurf.iBmp->DataAddress());
    const TInt stride = gSurf.iBmp->DataStride();

    for (TInt py = minY; py <= maxY; ++py)
        {
        if (py < gSurf.iClip.iTl.iY || py >= gSurf.iClip.iBr.iY) continue;
        for (TInt px = minX; px <= maxX; ++px)
            {
            if (px < gSurf.iClip.iTl.iX || px >= gSurf.iClip.iBr.iX) continue;
            TInt cov = 0;
            for (TInt sy = 0; sy < 4; ++sy)
                {
                const TInt qy = py * 8 + (sy * 2 - 3);
                for (TInt sx = 0; sx < 4; ++sx)
                    {
                    const TInt qx = px * 8 + (sx * 2 - 3);
                    if (e0x * (qy - y0) - e0y * (qx - x0) >= 0 &&
                        e1x * (qy - y1) - e1y * (qx - x1) >= 0 &&
                        e2x * (qy - y2) - e2y * (qx - x2) >= 0)
                        {
                        ++cov;
                        }
                    }
                }
            if (cov > 0)
                PlotSwar(base, stride, gSurf.iClip, px, py, sRB, sG, (cov * a256 + 8) >> 4);
            }
        }
    gSurf.iBmp->UnlockHeap();
    }

// Vong cung ban nguyet khu rang cua 4x4 dau tron muot (aU0, aU1 trong 0..180 do: 0=Trai, 90=Dinh, 180=Phai)
static void DrawAaSemiArc(CBitmapContext& aGc, TInt aCx, TInt aCy, TInt aRadiusPx, TInt aHalfThick8,
                          TInt aU0, TInt aU1, TRgb aCol)
    {
    if (aU1 <= aU0 || aRadiusPx <= 4) return;
    const TInt KSegs = 12;
    TInt vx[KSegs + 1], vy[KSegs + 1];
    const TInt cx8 = aCx * 8;
    const TInt cy8 = aCy * 8;
    const TInt r8  = aRadiusPx * 8;

    TInt minX8 = 999999, maxX8 = -999999, minY8 = 999999, maxY8 = -999999;
    for (TInt i = 0; i <= KSegs; ++i)
        {
        const TInt u = aU0 + ((aU1 - aU0) * i + KSegs / 2) / KSegs;
        const TInt px8 = cx8 - (r8 * Cos1024U(u)) / 1024;
        const TInt py8 = cy8 - (r8 * Sin1024U(u)) / 1024;
        vx[i] = px8;
        vy[i] = py8;
        if (px8 < minX8) minX8 = px8;
        if (px8 > maxX8) maxX8 = px8;
        if (py8 < minY8) minY8 = py8;
        if (py8 > maxY8) maxY8 = py8;
        }

    if (!gSurf.iBmp || gSurf.iBmp->DisplayMode() != EColor16MU)
        {
        aGc.SetPenStyle(CGraphicsContext::ESolidPen);
        aGc.SetPenColor(aCol);
        for (TInt i = 0; i < KSegs; ++i)
            aGc.DrawLine(TPoint(vx[i] / 8, vy[i] / 8), TPoint(vx[i + 1] / 8, vy[i + 1] / 8));
        return;
        }

    const TInt x0 = (minX8 - aHalfThick8 - 10) / 8;
    const TInt x1 = (maxX8 + aHalfThick8 + 10) / 8;
    const TInt y0 = (minY8 - aHalfThick8 - 10) / 8;
    const TInt y1 = (maxY8 + aHalfThick8 + 10) / 8;
    const TInt r2 = aHalfThick8 * aHalfThick8;
    const TInt rNear = (aHalfThick8 + 10) * (aHalfThick8 + 10);

    TInt segDx[KSegs], segDy[KSegs], segL2[KSegs];
    for (TInt i = 0; i < KSegs; ++i)
        {
        segDx[i] = vx[i + 1] - vx[i];
        segDy[i] = vy[i + 1] - vy[i];
        segL2[i] = segDx[i] * segDx[i] + segDy[i] * segDy[i];
        }

    const TUint32 packed = PackRgb(aCol, gSurf.iBgr);
    const TUint32 sRB = packed & 0x00FF00FFu, sG = packed & 0x0000FF00u;

    gSurf.iBmp->LockHeap();
    TUint8* base = reinterpret_cast<TUint8*>(gSurf.iBmp->DataAddress());
    const TInt stride = gSurf.iBmp->DataStride();

    const TInt rInBand  = r8 - aHalfThick8 - 10;
    const TInt rOutBand = r8 + aHalfThick8 + 10;
    const TInt rInBand2  = (rInBand > 0) ? (rInBand * rInBand) : 0;
    const TInt rOutBand2 = rOutBand * rOutBand;

    for (TInt py = y0; py <= y1; ++py)
        {
        if (py < gSurf.iClip.iTl.iY || py >= gSurf.iClip.iBr.iY) continue;
        for (TInt px = x0; px <= x1; ++px)
            {
            if (px < gSurf.iClip.iTl.iX || px >= gSurf.iClip.iBr.iX) continue;
            const TInt cdx = px * 8 - cx8;
            const TInt cdy = py * 8 - cy8;
            const TInt cd2 = cdx * cdx + cdy * cdy;
            if (cd2 < rInBand2 || cd2 > rOutBand2) continue;

            TBool maybe = EFalse;
            const TInt pcx = px * 8, pcy = py * 8;
            for (TInt k = 0; k < KSegs; ++k)
                {
                TInt nx = vx[k], ny = vy[k];
                if (segL2[k] > 0)
                    {
                    TInt dot = (pcx - vx[k]) * segDx[k] + (pcy - vy[k]) * segDy[k];
                    if (dot < 0) dot = 0;
                    else if (dot > segL2[k]) dot = segL2[k];
                    nx = vx[k] + (segDx[k] * dot) / segL2[k];
                    ny = vy[k] + (segDy[k] * dot) / segL2[k];
                    }
                const TInt ddx = pcx - nx, ddy = pcy - ny;
                if (ddx * ddx + ddy * ddy <= rNear) { maybe = ETrue; break; }
                }
            if (!maybe) continue;

            TInt cov = 0;
            for (TInt sy = 0; sy < 4; ++sy)
                {
                const TInt qy = py * 8 + (sy * 2 - 3);
                for (TInt sx = 0; sx < 4; ++sx)
                    {
                    const TInt qx = px * 8 + (sx * 2 - 3);
                    for (TInt k = 0; k < KSegs; ++k)
                        {
                        TInt nx = vx[k], ny = vy[k];
                        if (segL2[k] > 0)
                            {
                            TInt dot = (qx - vx[k]) * segDx[k] + (qy - vy[k]) * segDy[k];
                            if (dot < 0) dot = 0;
                            else if (dot > segL2[k]) dot = segL2[k];
                            nx = vx[k] + (segDx[k] * dot) / segL2[k];
                            ny = vy[k] + (segDy[k] * dot) / segL2[k];
                            }
                        const TInt ddx = qx - nx, ddy = qy - ny;
                        if (ddx * ddx + ddy * ddy <= r2) { ++cov; break; }
                        }
                    }
                }
            if (cov > 0)
                PlotSwar(base, stride, gSurf.iClip, px, py, sRB, sG, (cov * 256 + 8) >> 4);
            }
        }
    gSurf.iBmp->UnlockHeap();
    }

// Tinh goc cung 0..180 do theo muc K (Xanh la: 0..78 | Vang cam: 92..134 | Do: 148..180)
static TInt GaugeAngleForK(TInt aGaugeK)
    {
    if (aGaugeK <= 0) return 18;
    if (aGaugeK > 62)
        {
        TInt u = 154 + (aGaugeK - 63) * 10;
        if (u > 176) u = 176;
        return u;
        }
    const TInt maxSt = MaxStableK();
    if (aGaugeK <= maxSt)
        {
        const TInt denom = (maxSt > 1) ? maxSt : 46;
        TInt u = 24 + (aGaugeK * 54) / denom;
        if (u > 78) u = 78;
        return u;
        }
    if (aGaugeK == maxSt + 1 && aGaugeK < 62)
        return 116;
    TInt u = 152 + (aGaugeK - maxSt - 1) * 6;
    if (u > 176) u = 176;
    return u;
    }

// Ve cung 3 mau + vach chia (khi L5) + KIM MUI TEN K1 TUONG PHAN CAO (KHONG BAO GIO TRUNG MAU!)
static void DrawArcWithK1Pointer(CBitmapContext& aGc, TInt aCx, TInt aCy, TInt aRArc, TInt aThick8,
                                 TInt aGaugeK, TBool aShowTicks, TBool aDarkFace)
    {
    DrawAaSemiArc(aGc, aCx, aCy, aRArc, aThick8, 0, 180, RgbHex(Th().iArcTrack));
    DrawAaSemiArc(aGc, aCx, aCy, aRArc, aThick8, 0, 78, RgbHex(Th().iArc1));
    DrawAaSemiArc(aGc, aCx, aCy, aRArc, aThick8, 92, 134, RgbHex(Th().iArc2));
    DrawAaSemiArc(aGc, aCx, aCy, aRArc, aThick8, 148, 180, RgbHex(Th().iArc3));

    if (aShowTicks && aRArc >= 22)
        {
        const TRgb tickCol = aDarkFace ? COL_WHITE : COL_NAVY;
        const TInt tickAlpha = aDarkFace ? 82 : 55;
        const TInt rIn1 = aRArc * 8 - aThick8 - 10;
        const TInt rIn2 = rIn1 - 22;
        if (rIn2 > 64)
            {
            for (TInt u = 0; u <= 180; u += 18)
                {
                const TInt ux = -Cos1024U(u);
                const TInt uy = -Sin1024U(u);
                const TInt x0 = aCx * 8 + (rIn1 * ux) / 1024;
                const TInt y0 = aCy * 8 + (rIn1 * uy) / 1024;
                const TInt x1 = aCx * 8 + (rIn2 * ux) / 1024;
                const TInt y1 = aCy * 8 + (rIn2 * uy) / 1024;
                DrawAaSegment(aGc, x0, y0, x1, y1, 4, tickCol, tickAlpha);
                }
            }
        }

    // Kim mui ten K1 huong tam chi tu ben trong ra qua cung mau!
    const TInt uTip = GaugeAngleForK(aGaugeK);
    const TInt ux = -Cos1024U(uTip);
    const TInt uy = -Sin1024U(uTip);
    const TInt px = -uy;
    const TInt py =  ux;

    const TInt cx8 = aCx * 8;
    const TInt cy8 = aCy * 8;
    const TInt r8  = aRArc * 8;
    const TBool mini = (aRArc < 24);

    // Kich thuoc mui ten K1 + lop vien tuong phan (Rim)
    const TInt rOutBody  = r8 + (mini ? 30 : 38);
    const TInt rBaseBody = r8 - (mini ? 44 : 56);
    const TInt hwBody    = mini ? 26 : 33;

    const TInt rOutRim   = rOutBody + 15;
    const TInt rBaseRim  = rBaseBody - 11;
    const TInt hwRim     = hwBody + 14;

    const TRgb bodyCol = aDarkFace ? COL_WHITE : COL_NAVY;
    const TRgb rimCol  = aDarkFace ? COL_NAVY  : COL_WHITE;

    // 1. Lop vien (Rim) de tach han khoi 3 mau Xanh la / Vang cam / Do
    const TInt rtX = cx8 + (rOutRim * ux) / 1024;
    const TInt rtY = cy8 + (rOutRim * uy) / 1024;
    const TInt rb1X = cx8 + (rBaseRim * ux + hwRim * px) / 1024;
    const TInt rb1Y = cy8 + (rBaseRim * uy + hwRim * py) / 1024;
    const TInt rb2X = cx8 + (rBaseRim * ux - hwRim * px) / 1024;
    const TInt rb2Y = cy8 + (rBaseRim * uy - hwRim * py) / 1024;
    DrawAaFilledTri(aGc, rtX, rtY, rb1X, rb1Y, rb2X, rb2Y, rimCol, 255);

    // 2. Than mui ten K1
    const TInt btX = cx8 + (rOutBody * ux) / 1024;
    const TInt btY = cy8 + (rOutBody * uy) / 1024;
    const TInt bb1X = cx8 + (rBaseBody * ux + hwBody * px) / 1024;
    const TInt bb1Y = cy8 + (rBaseBody * uy + hwBody * py) / 1024;
    const TInt bb2X = cx8 + (rBaseBody * ux - hwBody * px) / 1024;
    const TInt bb2Y = cy8 + (rBaseBody * uy - hwBody * py) / 1024;
    DrawAaFilledTri(aGc, btX, btY, bb1X, bb1Y, bb2X, bb2Y, bodyCol, 255);
    }

static void PutText(CBitmapContext& aGc, const CFont* aFont, const TRect& aBox, const TDesC& aText, TRgb aCol,
                    CGraphicsContext::TTextAlign aAlign, TInt aMargin)
    {
    if (aBox.Width() <= 0 || aBox.Height() <= 0 || aText.Length() == 0) return;
    aGc.UseFont(aFont);
    aGc.SetPenStyle(CGraphicsContext::ESolidPen);
    aGc.SetPenColor(aCol);
    aGc.SetBrushStyle(CGraphicsContext::ENullBrush);

    const TInt topExtra = (aBox.iTl.iY >= 4) ? 3 : 0;
    const TInt botExtra = 3;
    const TInt capSum = CapSumOfFont(aFont);
    const TInt penY = ((aBox.iTl.iY + aBox.iBr.iY - 1) - (capSum - 1)) / 2;
    const TRect drawBox(aBox.iTl.iX, aBox.iTl.iY - topExtra, aBox.iBr.iX, aBox.iBr.iY + botExtra);
    const TInt base = penY - drawBox.iTl.iY;
    aGc.DrawText(aText, drawBox, base, aAlign, aMargin);
    aGc.DiscardFont();
    }

// Ve 2 cum chu ngan cach boi VACH DUNG DOI MAU (KHONG DUNG DAU CHAM TRON!)
static TInt MeasureSep2Width(const CFont* aFont, const TDesC& aLeft, const TDesC& aRight, TInt aPad)
    {
    if (aRight.Length() == 0)
        return aFont->TextWidthInPixels(aLeft);
    return aFont->TextWidthInPixels(aLeft) + aPad * 2 + 2 + aFont->TextWidthInPixels(aRight);
    }

static void DrawSep2Text(CBitmapContext& aGc, const CFont* aFont, const TRect& aBox,
                         const TDesC& aLeft, TRgb aLeftCol, const TDesC& aRight, TRgb aRightCol,
                         TRgb aSepCol, CGraphicsContext::TTextAlign aAlign, TInt aPad)
    {
    if (aRight.Length() == 0)
        {
        PutText(aGc, aFont, aBox, aLeft, aLeftCol, aAlign, 0);
        return;
        }
    const TInt w1 = aFont->TextWidthInPixels(aLeft);
    const TInt w2 = aFont->TextWidthInPixels(aRight);
    const TInt sepW = aPad * 2 + 2;
    const TInt total = w1 + sepW + w2;

    TInt x = aBox.iTl.iX;
    if (aAlign == CGraphicsContext::ECenter)
        x = aBox.iTl.iX + (aBox.Width() - total) / 2;
    else if (aAlign == CGraphicsContext::ERight)
        x = aBox.iBr.iX - total;
    if (x < aBox.iTl.iX) x = aBox.iTl.iX;

    PutText(aGc, aFont, TRect(x, aBox.iTl.iY, x + w1 + 2, aBox.iBr.iY), aLeft, aLeftCol, CGraphicsContext::ELeft, 0);

    const TInt barX = x + w1 + aPad;
    TInt barH = aFont->HeightInPixels() - 3;
    if (barH < 7) barH = 7;
    if (barH > aBox.Height() - 4) barH = aBox.Height() - 4;
    const TInt barY = aBox.iTl.iY + (aBox.Height() - barH) / 2;
    BlendRect(aGc, TRect(barX, barY, barX + 2, barY + barH), aSepCol, 235);

    PutText(aGc, aFont, TRect(barX + 2 + aPad, aBox.iTl.iY, aBox.iBr.iX, aBox.iBr.iY),
            aRight, aRightCol, CGraphicsContext::ELeft, 0);
    }

// Ve thanh N3 (3 o phan vach doc doi mau can giua, kem bieu tuong trang thai tuy chon)
static TInt DrawN3HeroBar(CBitmapContext& aGc, const TRect& aBox, TInt aBadgeColIdx,
                          const TDesC& aP1, TRgb aC1, const TDesC& aP2, TRgb aC2,
                          const TDesC& aP3, TRgb aC3, TBool aShowBadge)
    {
    const CFont* f = gFt;
    const TInt padX = 7;
    const TInt badgeD = aShowBadge ? 18 : 0;
    const TInt badgeGap = aShowBadge ? 6 : 0;

    const TInt hasP2 = (aP2.Length() > 0) ? 1 : 0;
    const TInt hasP3 = (aP3.Length() > 0) ? 1 : 0;

    TInt w1 = f->TextWidthInPixels(aP1);
    TInt w2 = hasP2 ? f->TextWidthInPixels(aP2) : 0;
    TInt w3 = hasP3 ? f->TextWidthInPixels(aP3) : 0;
    TInt barW = (w1 + padX * 2) + (hasP2 ? (2 + w2 + padX * 2) : 0) + (hasP3 ? (2 + w3 + padX * 2) : 0);
    if (badgeD + badgeGap + barW > aBox.Width() - 4)
        {
        f = gFn;
        w1 = f->TextWidthInPixels(aP1);
        w2 = hasP2 ? f->TextWidthInPixels(aP2) : 0;
        w3 = hasP3 ? f->TextWidthInPixels(aP3) : 0;
        barW = (w1 + padX * 2) + (hasP2 ? (2 + w2 + padX * 2) : 0) + (hasP3 ? (2 + w3 + padX * 2) : 0);
        }
    TInt cellPad = padX;
    if (badgeD + badgeGap + barW > aBox.Width() - 4)
        {
        f = gFs;
        cellPad = 5;
        w1 = f->TextWidthInPixels(aP1);
        w2 = hasP2 ? f->TextWidthInPixels(aP2) : 0;
        w3 = hasP3 ? f->TextWidthInPixels(aP3) : 0;
        barW = (w1 + cellPad * 2) + (hasP2 ? (2 + w2 + cellPad * 2) : 0) + (hasP3 ? (2 + w3 + cellPad * 2) : 0);
        }

    const TInt barH = f->HeightInPixels() + 8;
    const TInt rowH = (barH > 22) ? barH : 22;
    const TInt totalW = (aP1.Length() > 0) ? (badgeD + badgeGap + barW) : badgeD;
    TInt startX = aBox.iTl.iX + (aBox.Width() - totalW) / 2;
    if (startX < aBox.iTl.iX + 2) startX = aBox.iTl.iX + 2;

    const TInt cy = aBox.iTl.iY + rowH / 2;

    if (aShowBadge)
        {
        const TInt bcx = startX + badgeD / 2;
        TRgb badgeCol = COL_GREEN;
        if (aBadgeColIdx == 2) badgeCol = COL_BLUE;
        else if (aBadgeColIdx == 4) badgeCol = COL_AMBER;
        else if (aBadgeColIdx == 5) badgeCol = COL_RED;
        DrawAaDiscRing(aGc, bcx, cy, 70, 0, badgeCol, 255);
        if (aBadgeColIdx == 3 || aBadgeColIdx == 2)
            {
            DrawAaSegment(aGc, (bcx - 4) * 8, cy * 8, (bcx - 1) * 8, (cy + 3) * 8, 8, COL_WHITE, 255);
            DrawAaSegment(aGc, (bcx - 1) * 8, (cy + 3) * 8, (bcx + 4) * 8, (cy - 3) * 8, 8, COL_WHITE, 255);
            }
        else if (aBadgeColIdx == 4)
            {
            DrawAaSegment(aGc, bcx * 8, (cy - 4) * 8, bcx * 8, (cy + 1) * 8, 8, COL_WHITE, 255);
            DrawAaDiscRing(aGc, bcx, cy + 4, 8, 0, COL_WHITE, 255);
            }
        else
            {
            DrawAaSegment(aGc, (bcx - 3) * 8, (cy - 3) * 8, (bcx + 3) * 8, (cy + 3) * 8, 8, COL_WHITE, 255);
            DrawAaSegment(aGc, (bcx + 3) * 8, (cy - 3) * 8, (bcx - 3) * 8, (cy + 3) * 8, 8, COL_WHITE, 255);
            }
        }

    if (aP1.Length() > 0)
        {
        const TInt bx = startX + badgeD + badgeGap;
        const TInt by = cy - barH / 2;
        const TRect barR(bx, by, bx + barW, by + barH);
        FillSmoothRR(aGc, barR, RgbHex(Th().iRightCard), 255, RgbHex(Th().iRightBrd), 245, 6);

        TInt cx = bx;
        const TInt c1W = w1 + cellPad * 2;
        PutText(aGc, f, TRect(cx, by, cx + c1W, by + barH), aP1, aC1, CGraphicsContext::ECenter, 0);
        cx += c1W;

        if (hasP2)
            {
            BlendRect(aGc, TRect(cx, by + 3, cx + 2, by + barH - 3), RgbHex(Th().iSep1), 245);
            cx += 2;
            const TInt c2W = w2 + cellPad * 2;
            PutText(aGc, f, TRect(cx, by, cx + c2W, by + barH), aP2, aC2, CGraphicsContext::ECenter, 0);
            cx += c2W;
            }
        if (hasP3)
            {
            BlendRect(aGc, TRect(cx, by + 3, cx + 2, by + barH - 3), RgbHex(Th().iSep2), 245);
            cx += 2;
            const TInt c3W = w3 + cellPad * 2;
            PutText(aGc, f, TRect(cx, by, cx + c3W, by + barH), aP3, aC3, CGraphicsContext::ECenter, 0);
            }
        }
    return rowH;
    }

// Huy hieu STT VUONG BO GOC dong deu (1..9) cho Menu chinh ben ngoai
static void DrawSquareSttBadge(CBitmapContext& aGc, const CFont* aFont, TInt aLeftX, TInt aRowTopY, TInt aRowH,
                               TInt aNum, TBool aSelected)
    {
    const TInt sz = 17;
    const TInt topY = aRowTopY + (aRowH - sz) / 2;
    const TRect box(aLeftX, topY, aLeftX + sz, topY + sz);

    const TRgb bg  = RgbHex(aSelected ? Th().iSttSelBg : Th().iSttBg);
    const TRgb brd = RgbHex(aSelected ? Th().iSttSelBg : Th().iSttBrd);
    const TRgb fg  = RgbHex(aSelected ? Th().iSttSelTxt : Th().iSttTxt);

    FillSmoothRR(aGc, box, bg, 255, brd, aSelected ? 0 : 235, 5);

    TBuf<4> txt;
    txt.Format(_L("%d"), aNum);

    CFont::TMeasureTextOutput fig8;
    aFont->MeasureText(_L("8"), NULL, &fig8);
    CFont::TMeasureTextOutput cur;
    aFont->MeasureText(txt, NULL, &cur);

    const TInt cx2   = box.iTl.iX + box.iBr.iX - 1;
    const TInt cy2   = box.iTl.iY + box.iBr.iY - 1;
    const TInt midX2 = cur.iBounds.iTl.iX + cur.iBounds.iBr.iX - 1;
    const TInt midY2 = fig8.iBounds.iTl.iY + fig8.iBounds.iBr.iY - 1;
    const TInt penX  = (cx2 - midX2) / 2;
    const TInt penY  = (cy2 - midY2) / 2;

    aGc.UseFont(aFont);
    aGc.SetPenStyle(CGraphicsContext::ESolidPen);
    aGc.SetPenColor(fg);
    aGc.SetBrushStyle(CGraphicsContext::ENullBrush);
    aGc.DrawText(txt, TPoint(penX, penY));
    aGc.DiscardFont();
    }

// Cham tron dong deu cho ben trong Chon muc xung, Do lai, Huong dan
static void DrawUniformDot(CBitmapContext& aGc, TInt aCx, TInt aCy, TRgb aCol)
    {
    DrawAaDiscRing(aGc, aCx, aCy, 26, 0, aCol, 255);
    }

static void PutTextEllip(CBitmapContext& aGc, const CFont* aFont, const TRect& aBox, const TDesC& aText, TRgb aCol,
                         CGraphicsContext::TTextAlign aAlign)
    {
    const TInt maxW = aBox.Width() - 2;
    if (maxW <= 4 || aText.Length() == 0) return;
    if (aFont->TextWidthInPixels(aText) <= maxW)
        {
        PutText(aGc, aFont, aBox, aText, aCol, aAlign, 0);
        return;
        }
    TBuf<96> cut;
    const TInt lim = (aText.Length() < 92) ? aText.Length() : 92;
    cut.Copy(aText.Left(lim));
    while (cut.Length() > 1)
        {
        cut.SetLength(cut.Length() - 1);
        TBuf<96> cand(cut);
        cand.Append(_L(".."));
        if (aFont->TextWidthInPixels(cand) <= maxW)
            {
            PutText(aGc, aFont, aBox, cand, aCol, aAlign, 0);
            return;
            }
        }
    PutText(aGc, aFont, aBox, aText.Left(1), aCol, aAlign, 0);
    }

static TInt DrawRightValue(CBitmapContext& aGc, const CFont* aFont, const TRect& aRow, const TDesC& aText,
                           TInt aTone, TBool aSelected)
    {
    if (aText.Length() == 0) return 0;
    TRgb fg = aSelected ? RgbHex(Th().iSelTxt) : COL_SUB;
    TRgb bg = RgbHex(Th().iBgBlue);
    if (aTone == EToneGreen) { fg = COL_GREEN; bg = RgbHex(Th().iBgGreen); }
    else if (aTone == EToneBlue) { fg = COL_BLUE; bg = RgbHex(Th().iBgBlue); }
    else if (aTone == EToneAmber) { fg = COL_AMBER; bg = RgbHex(Th().iBgAmber); }
    else if (aTone == EToneRed) { fg = COL_RED; bg = RgbHex(Th().iBgRed); }

    const TInt tw = aFont->TextWidthInPixels(aText);
    if (Th().iPillRight)
        {
        const TInt pw = tw + 10;
        const TInt ph = aFont->HeightInPixels() + 4;
        const TInt px = aRow.iBr.iX - 5 - pw;
        const TInt py = aRow.iTl.iY + (aRow.Height() - ph) / 2;
        const TRgb pillFill = (aSelected && aTone == EToneBlue && !Th().iIsDark) ? COL_WHITE : bg;
        FillSmoothRR(aGc, TRect(px, py, px + pw, py + ph), pillFill, 235, fg, 0, ph / 2);
        PutText(aGc, aFont, TRect(px, py, px + pw, py + ph), aText, fg, CGraphicsContext::ECenter, 0);
        return pw + 9;
        }
    const TInt rw = tw + 4;
    PutText(aGc, aFont, TRect(aRow.iBr.iX - 7 - rw, aRow.iTl.iY, aRow.iBr.iX - 7, aRow.iBr.iY),
            aText, fg, CGraphicsContext::ERight, 0);
    return rw + 10;
    }

static TInt WrapTextAlign(CBitmapContext* aGc, const CFont* aFont, const TDesC& aText, TInt aX, TInt aY, TInt aW,
                          TInt aLineH, TRgb aCol, CGraphicsContext::TTextAlign aAlign, const TRect& aClip)
    {
    if (aW < 20) aW = 20;
    const TInt len = aText.Length();
    TInt pos = 0;
    TInt y = aY;
    while (pos < len)
        {
        TInt lineEnd = pos;
        TInt next = pos;
        for (;;)
            {
            TInt wEnd = next;
            while (wEnd < len && aText[wEnd] != ' ') ++wEnd;
            TPtrC cand = aText.Mid(pos, wEnd - pos);
            if (aFont->TextWidthInPixels(cand) <= aW)
                {
                lineEnd = wEnd;
                if (wEnd >= len) break;
                next = wEnd + 1;
                }
            else
                {
                if (lineEnd == pos)
                    {
                    TInt chEnd = pos + 1;
                    while (chEnd < wEnd && aFont->TextWidthInPixels(aText.Mid(pos, chEnd - pos + 1)) <= aW)
                        ++chEnd;
                    lineEnd = chEnd;
                    }
                break;
                }
            }
        if (lineEnd <= pos) lineEnd = pos + 1;
        if (aGc && y + aLineH > aClip.iTl.iY && y < aClip.iBr.iY)
            {
            TPtrC line = aText.Mid(pos, lineEnd - pos);
            PutText(*aGc, aFont, TRect(aX, y, aX + aW, y + aLineH), line, aCol, aAlign, 0);
            }
        y += aLineH;
        pos = lineEnd;
        while (pos < len && aText[pos] == ' ') ++pos;
        }
    return y - aY;
    }

static TInt WrapText(CBitmapContext* aGc, const CFont* aFont, const TDesC& aText, TInt aX, TInt aY, TInt aW,
                     TInt aLineH, TRgb aCol, const TRect& aClip)
    {
    return WrapTextAlign(aGc, aFont, aText, aX, aY, aW, aLineH, aCol, CGraphicsContext::ELeft, aClip);
    }

static TInt DrawCalloutBox(CBitmapContext* aGc, const CFont* aFont, const TDesC& aText, TInt aX, TInt aY, TInt aW,
                           TInt aColIdx, TBool aSoftTint, const TRect& aClip)
    {
    const TInt lh = aFont->HeightInPixels() + 3;
    const TInt innerW = aW - 18;
    const TInt th = WrapText(NULL, aFont, aText, 0, 0, innerW, lh, COL_TEXT, aClip);
    const TInt boxH = th + 10;
    if (aGc && aY + boxH > aClip.iTl.iY && aY < aClip.iBr.iY)
        {
        const TRgb barCol = ColOf(aColIdx);
        TRgb bg = RgbHex(Th().iRightCard);
        TRgb brd = RgbHex(Th().iRightBrd);
        if (aSoftTint)
            {
            if (aColIdx == 3) { bg = RgbHex(Th().iBgGreen); brd = RgbHex(Th().iBrdGreen); }
            else if (aColIdx == 4) { bg = RgbHex(Th().iBgAmber); brd = RgbHex(Th().iBrdAmber); }
            else if (aColIdx == 5) { bg = RgbHex(Th().iBgRed); brd = RgbHex(Th().iBrdRed); }
            else { bg = RgbHex(Th().iBgBlue); brd = RgbHex(Th().iBrdBlue); }
            }
        const TRect br(aX, aY, aX + aW, aY + boxH);
        FillSmoothRR(*aGc, br, bg, 250, brd, 235, 6);
        FillSmoothRR(*aGc, TRect(aX + 3, aY + 4, aX + 6, aY + boxH - 4), barCol, 255, barCol, 0, 1);
        WrapText(aGc, aFont, aText, aX + 11, aY + 5, innerW, lh, (aColIdx == 5) ? COL_RED : COL_TEXT, aClip);
        }
    return boxH;
    }

// Hop 2 dong can giua danh cho ket qua Do lai muc on dinh (Yeu cau #3!)
static TInt DrawCenteredTwoLineBox(CBitmapContext* aGc, const CFont* aFont, const TDesC& aLine1, const TDesC& aLine2,
                                   TInt aX, TInt aY, TInt aW, TInt aColIdx, const TRect& aClip)
    {
    const TInt lh = aFont->HeightInPixels() + 2;
    const TInt innerW = aW - 4;
    const TInt h1 = WrapTextAlign(NULL, aFont, aLine1, 0, 0, innerW, lh, COL_GREEN, CGraphicsContext::ECenter, aClip);
    const TInt h2 = WrapTextAlign(NULL, aFont, aLine2, 0, 0, innerW, lh, COL_TEXT, CGraphicsContext::ECenter, aClip);
    const TInt boxH = h1 + h2 + 10;
    if (aGc && aY + boxH > aClip.iTl.iY && aY < aClip.iBr.iY)
        {
        TRgb bg = RgbHex(Th().iBgGreen), brd = RgbHex(Th().iBrdGreen), fg1 = COL_GREEN;
        if (aColIdx == 4) { bg = RgbHex(Th().iBgAmber); brd = RgbHex(Th().iBrdAmber); fg1 = COL_AMBER; }
        else if (aColIdx == 2) { bg = RgbHex(Th().iBgBlue); brd = RgbHex(Th().iBrdBlue); fg1 = COL_BLUE; }
        FillSmoothRR(*aGc, TRect(aX, aY, aX + aW, aY + boxH), bg, 252, brd, 240, 7);
        WrapTextAlign(aGc, aFont, aLine1, aX + 2, aY + 4, innerW, lh, fg1, CGraphicsContext::ECenter, aClip);
        WrapTextAlign(aGc, aFont, aLine2, aX + 2, aY + 5 + h1, innerW, lh, COL_TEXT, CGraphicsContext::ECenter, aClip);
        }
    return boxH;
    }

static TInt MapKeyToDigit(const TKeyEvent& aKey)
    {
    const TUint c = aKey.iCode;
    if (c >= '0' && c <= '9') return (TInt)(c - '0');
    switch (c)
        {
        case 'r': case 'R': return 1;
        case 't': case 'T': return 2;
        case 'y': case 'Y': return 3;
        case 'f': case 'F': return 4;
        case 'g': case 'G': return 5;
        case 'h': case 'H': return 6;
        case 'v': case 'V': return 7;
        case 'b': case 'B': return 8;
        case 'n': case 'N': return 9;
        case 'm': case 'M': return 0;
        default: break;
        }
    if (aKey.iScanCode >= '0' && aKey.iScanCode <= '9')
        return aKey.iScanCode - '0';
    return -1;
    }

static void CalibProgressBridge(TInt aStep, TInt aTotal, TInt aK, TInt aMhz, TAny* aPtr)
    {
    static_cast<CE72OcMainView*>(aPtr)->OnCalibProgress(aStep, aTotal, aK, aMhz);
    }

// ============================================================================
// 5. VONG DOI, BO DEM 24-BIT & BO NHIP MARQUEE
// ============================================================================
CE72OcMainView::CE72OcMainView()
    : iOffBmp(NULL), iOffDev(NULL), iOffGc(NULL), iBgrOrder(EFalse), iTicker(NULL)
    {
    }

void CE72OcMainView::FreeOffscreen()
    {
    delete iOffGc;  iOffGc = NULL;
    delete iOffDev; iOffDev = NULL;
    delete iOffBmp; iOffBmp = NULL;
    gSurf.iBmp = NULL;
    }

void CE72OcMainView::EnsureOffscreen(const TSize& aSz)
    {
    if (aSz.iWidth <= 0 || aSz.iHeight <= 0) return;
    if (iOffBmp && iOffGc && iOffBmp->SizeInPixels() == aSz) return;
    FreeOffscreen();

    iOffBmp = new CFbsBitmap;
    if (!iOffBmp) return;
    if (iOffBmp->Create(aSz, EColor16MU) != KErrNone)
        {
        if (iOffBmp->Create(aSz, EColor64K) != KErrNone)
            {
            FreeOffscreen();
            return;
            }
        }
    TRAPD(err,
        {
        iOffDev = CFbsBitmapDevice::NewL(iOffBmp);
        User::LeaveIfError(iOffDev->CreateContext(iOffGc));
        });
    if (err != KErrNone || !iOffGc)
        {
        FreeOffscreen();
        return;
        }

    iBgrOrder = EFalse;
    if (iOffBmp->DisplayMode() == EColor16MU)
        {
        iOffGc->SetPenStyle(CGraphicsContext::ENullPen);
        iOffGc->SetBrushStyle(CGraphicsContext::ESolidBrush);
        iOffGc->SetBrushColor(TRgb(0x11, 0x22, 0x33));
        iOffGc->DrawRect(TRect(0, 0, 1, 1));
        iOffBmp->LockHeap();
        const TUint32 px0 = *(iOffBmp->DataAddress());
        iOffBmp->UnlockHeap();
        iBgrOrder = ((px0 & 0xFFu) == 0x11u);
        }
    }

void CE72OcMainView::ResetMarqueeAndDetail()
    {
    iTickCount = 0;
    iNeedMarquee = EFalse;
    iMarqueeSpan = 0;
    }

TInt CE72OcMainView::TickCb(TAny* aPtr)
    {
    static_cast<CE72OcMainView*>(aPtr)->OnTick();
    return 1;
    }

void CE72OcMainView::OnTick()
    {
    if (iPopup || (iScr != EScrClock && iScr != EScrMain && iScr != EScrGuide))
        return;

    if (iNeedMarquee && iMarqueeSpan > 0)
        {
        ++iTickCount;
        DrawNow();
        }
    }

void CE72OcMainView::ConstructL(const TRect& aRect)
    {
    CreateWindowL();
    E72OcEngine::SetLogEnabled(EFalse);

    PurgeLegacyDataFiles();
    LoadSettings();
    E72OcEngine::SetPanelWanted(gPanelFix);
    LoadCalibState();
    LoadCustomKList();
    LoadFonts();

    iCalibReadAll = (gCalibDone != 0);
    iSelFirstLang = gLang;
    iSelMain = 0;
    iSelClock = 0;
    iSelSet = 0;
    iSelGuide = 0;
    iTopic = 0;
    iDetailK = gDefK;
    iPopup = EFalse;
    iPopK = gDefK;
    iPopCount = 0;
    iPopSel = 0;
    iCustomVal = gDefK;
    iCustomTyping = EFalse;
    iScroll = 0;
    iContentH = 0;
    iViewH = 0;
    ResetMarqueeAndDetail();

    iCalStep = 0;
    iCalTotal = 16;
    iCalTestingK = 0;
    iCalTestingMhz = StockMhzUi();
    iCalBestPassMhz = StockMhzUi();
    iCalHistCount = 0;

    iApplyingReset = EFalse;
    iApplyK = gDefK;
    iResKind = EResOk;
    iResK = 0;
    iResMhz = StockMhzUi();
    iResMeasMhz = StockMhzUi();
    iResStockMhz = StockMhzUi();
    iResMaxPassK = 62;
    iResCeilK = 999;
    iResMaxRamMhz = E72OcEngine::UnitMaxRamMhz();
    E72OcEngine::GetProfileTelemetry(0, iResTel);
    iPErr = 0;
    iDErr = 0;
    iBlockSet = EFalse;
    iSk0Down = EFalse;
    iSk1Down = EFalse;
    iToast.Zero();

    RefreshLiveState();

    TCalibResult recov;
    if (E72OcEngine::CheckCalibrationBreadcrumb(recov))
        {
        gCalibDone = 1;
        gCalibMaxK = recov.iMaxPassedK;
        gCalibCeilK = recov.iCeilingK;
        gDefK = recov.iRecommendedK;
        SaveSettings();

        // Ap dung ngay Muc on dinh nen dung (toi da - 1) sau khoi phuc de thoat app la giu xung luon!
        TFastApplyResult applyRes;
        const TInt safeFloor = (gDefK > 16) ? (gDefK - 2) : 8;
        E72OcEngine::ApplyClockFast(gDefK, ETrue, safeFloor, applyRes);
        if (applyRes.iAppliedK > 0)
            {
            gKeepDvfsMax = ETrue;
            SaveSettings();
            }
        RefreshLiveState();

        RebuildClockItems(gDefK);
        iResKind = EResCalibRecovered;
        iResK = (applyRes.iAppliedK > 0) ? applyRes.iAppliedK : recov.iRecommendedK;
        iResMhz = MhzOf(iResK);
        iResMeasMhz = (applyRes.iMeasuredMhz > 0) ? applyRes.iMeasuredMhz : iResMhz;
        iResStockMhz = recov.iStockMhz;
        iResMaxPassK = recov.iMaxPassedK;
        iResCeilK = recov.iCeilingK;
        iResMaxRamMhz = recov.iMaxRamMhz;
        iResTel = (applyRes.iAppliedK > 0) ? applyRes.iTel : recov.iTel;
        iScr = EScrResult;
        }
    else
        {
        RebuildClockItems(gDefK);
        if (gCalibDone == 0 && iLive.iSupported)
            iScr = EScrFirstLang;
        else
            iScr = EScrMain;
        }

    SetRect(aRect);
    EnsureOffscreen(aRect.Size());
    ActivateL();

    iTicker = CPeriodic::NewL(CActive::EPriorityLow);
    iTicker->Start(110000, 110000, TCallBack(TickCb, this));
    }

CE72OcMainView::~CE72OcMainView()
    {
    if (iTicker)
        {
        iTicker->Cancel();
        delete iTicker;
        iTicker = NULL;
        }
    E72OcEngine::SetProgressCb(NULL, NULL);
    FreeOffscreen();
    FreeFonts();
    }

void CE72OcMainView::SizeChanged()
    {
    iScroll = 0;
    ResetMarqueeAndDetail();
    EnsureOffscreen(Rect().Size());
    }

void CE72OcMainView::RefreshLiveState()
    {
    E72OcEngine::QueryLiveState(iLive);
    if (iLive.iSupported)
        gKeepDvfsMax = iLive.iDvfsMaxOn;
    }

void CE72OcMainView::OnForeground()
    {
    RefreshLiveState();
    EnsureOffscreen(Rect().Size());
    DrawNow();
    }

void CE72OcMainView::RebuildClockItems(TInt aSelectK)
    {
    iClockCount = 0;
    iClockItems[iClockCount].iKind = EClkCustomInput;
    iClockItems[iClockCount].iK = 0;
    iClockItems[iClockCount].iIsCustom = EFalse;
    ++iClockCount;

    iClockItems[iClockCount].iKind = EClkResetStock;
    iClockItems[iClockCount].iK = 0;
    iClockItems[iClockCount].iIsCustom = EFalse;
    ++iClockCount;

    TInt ks[KMaxClockItems];
    TInt kn = 0;
    const TInt base = (gDefK < 8) ? 8 : ((gDefK > 61) ? 61 : gDefK);
    static const TInt KRelOffsets[] = { -12, -8, -4, -2, -1, 0, 1, 2, 4, 6 };
    for (TInt i = 0; i < (TInt)(sizeof(KRelOffsets) / sizeof(KRelOffsets[0])); ++i)
        {
        const TInt cand = base + KRelOffsets[i];
        if (cand >= 8 && cand <= 65 && kn < KMaxClockItems - 2)
            ks[kn++] = cand;
        }
    static const TInt KAnchors[] = { 36, 40, 44, 46, 47, 50, 52, 54, 56, 58, 60, 61, 62, 63, 64, 65 };
    for (TInt i = 0; i < (TInt)(sizeof(KAnchors) / sizeof(KAnchors[0])); ++i)
        {
        const TInt a = KAnchors[i];
        if ((a >= 46 || a >= base - 6) && a <= 65 && kn < KMaxClockItems - 2)
            ks[kn++] = a;
        }
    if (gDefK >= 1 && gDefK <= 65 && kn < KMaxClockItems - 2)
        ks[kn++] = gDefK;
    for (TInt i = 0; i < gCustomCount && kn < KMaxClockItems - 2; ++i)
        ks[kn++] = gCustomK[i];

    for (TInt i = 0; i < kn - 1; ++i)
        for (TInt j = i + 1; j < kn; ++j)
            if (ks[j] < ks[i])
                { TInt t = ks[i]; ks[i] = ks[j]; ks[j] = t; }

    TInt selIdx = 2;
    for (TInt i = 0; i < kn && iClockCount < KMaxClockItems; ++i)
        {
        if (i > 0 && ks[i] == ks[i - 1]) continue;
        const TInt k = ks[i];
        if (k == aSelectK) selIdx = iClockCount;
        iClockItems[iClockCount].iKind = EClkLevel;
        iClockItems[iClockCount].iK = k;
        iClockItems[iClockCount].iIsCustom = IsSavedCustomK(k);
        ++iClockCount;
        }
    iSelClock = selIdx;
    }

TBool CE72OcMainView::InputBlocked() const
    {
    if (!iBlockSet) return EFalse;
    TTime now;
    now.UniversalTime();
    const TInt ms = (TInt)(now.MicroSecondsFrom(iBlockFrom).Int64() / 1000);
    return ms >= 0 && ms < 320;
    }

TBool CE72OcMainView::IsPageScreen() const
    {
    return iScr == EScrGuideTopic || iScr == EScrAbout || iScr == EScrResult || iScr == EScrLevel;
    }

TBool CE72OcMainView::ResultWantsExitOnOk() const
    {
    return (iScr == EScrResult) &&
           (iResKind == EResOk || iResKind == EResDrop || iResKind == EResCalibOk || iResKind == EResCalibRecovered);
    }

// ============================================================================
// 6. DIEU KHIEN PHIM BAM & DOI TRUC TIEP TREN LOP TRONG SUOT
// ============================================================================
void CE72OcMainView::ChangeLayout(TInt aDelta)
    {
    gLayout = (gLayout + aDelta + KLayoutCount) % KLayoutCount;
    SaveSettings();
    DrawNow();
    }

void CE72OcMainView::ChangeTheme(TInt aDelta)
    {
    gTheme = (gTheme + aDelta + KThemeCount) % KThemeCount;
    SaveSettings();
    DrawNow();
    }

void CE72OcMainView::ChangeFont(TInt aDelta, TBool aWrap)
    {
    TInt l = gFontLvl + aDelta;
    if (aWrap) l = (l + KFontCount) % KFontCount;
    else if (l < 0) l = 0;
    else if (l >= KFontCount) l = KFontCount - 1;
    if (l == gFontLvl) return;
    gFontLvl = l;
    LoadFonts();
    SaveSettings();
    iScroll = 0;
    ResetMarqueeAndDetail();
    DrawNow();
    }

void CE72OcMainView::ToggleFontBold()
    {
    gFontBold = !gFontBold;
    LoadFonts();
    SaveSettings();
    ResetMarqueeAndDetail();
    DrawNow();
    }

void CE72OcMainView::TogglePanelFix()
    {
    gPanelFix = !gPanelFix;
    SaveSettings();
    // With an overclock running this patches the ROM words right away and checks the live timing.
    const TScreen backTo = iScr;
    if (iLive.iActive && gPanelFix)
        {
        iApplyingReset = EFalse;
        iApplyK = iLive.iK;
        iScr = EScrApplying;
        DrawNow();
        CEikonEnv::Static()->WsSession().Flush();
        }
    const TInt st = E72OcEngine::SetPanelNow(gPanelFix);
    iScr = backTo;
    iBlockFrom.UniversalTime();
    iBlockSet = ETrue;
    if (st < 0) iToast.Copy(Tr(S_PN_FAIL));
    else if (st == 2) iToast.Copy(Tr(S_PN_WAIT));
    ResetMarqueeAndDetail();
    DrawNow();
    }

void CE72OcMainView::CycleLanguage(TInt aDelta)
    {
    gLang = (gLang + aDelta + 3) % 3;
    SaveSettings();
    DrawNow();
    }

TKeyResponse CE72OcMainView::OfferKeyEventL(const TKeyEvent& aKeyEvent, TEventCode aType)
    {
    if (iScr == EScrApplying || iScr == EScrCalibrating)
        return EKeyWasConsumed;

    if (aType == EEventKeyUp)
        {
        if (aKeyEvent.iScanCode == EStdKeyDevice0) { iSk0Down = EFalse; return EKeyWasConsumed; }
        if (aKeyEvent.iScanCode == EStdKeyDevice1) { iSk1Down = EFalse; return EKeyWasConsumed; }
        return EKeyWasNotConsumed;
        }

    if (aType == EEventKeyDown)
        {
        if (aKeyEvent.iScanCode == EStdKeyDevice1)
            {
            iSk1Down = ETrue;
            static_cast<CE72OcAppUi*>(CEikonEnv::Static()->EikAppUi())->HandleBackL();
            return EKeyWasConsumed;
            }
        if (aKeyEvent.iScanCode == EStdKeyDevice0)
            {
            iSk0Down = ETrue;
            if (!InputBlocked())
                static_cast<CE72OcAppUi*>(CEikonEnv::Static()->EikAppUi())->HandleSelectDebouncedL();
            return EKeyWasConsumed;
            }
        return EKeyWasNotConsumed;
        }

    if (aType != EEventKey) return EKeyWasNotConsumed;

    if (aKeyEvent.iCode == EKeyDevice1 || aKeyEvent.iScanCode == EStdKeyDevice1)
        {
        if (!iSk1Down && aKeyEvent.iRepeats == 0)
            static_cast<CE72OcAppUi*>(CEikonEnv::Static()->EikAppUi())->HandleBackL();
        return EKeyWasConsumed;
        }
    if (aKeyEvent.iCode == EKeyDevice0 || aKeyEvent.iScanCode == EStdKeyDevice0)
        {
        if (!iSk0Down && aKeyEvent.iRepeats == 0 && !InputBlocked())
            static_cast<CE72OcAppUi*>(CEikonEnv::Static()->EikAppUi())->HandleSelectDebouncedL();
        return EKeyWasConsumed;
        }
    if (InputBlocked()) return EKeyWasConsumed;

    if (iScr == EScrMain && !iPopup && aKeyEvent.iRepeats == 0)
        {
        const TInt dg = MapKeyToDigit(aKeyEvent);
        if (dg >= 1 && dg <= KMainItems)
            {
            iSelMain = dg - 1;
            ResetMarqueeAndDetail();
            DrawNow();
            static_cast<CE72OcAppUi*>(CEikonEnv::Static()->EikAppUi())->HandleSelectDebouncedL();
            return EKeyWasConsumed;
            }
        }

    if (iScr == EScrCustomK && !iPopup)
        {
        if (aKeyEvent.iCode == EKeyBackspace || aKeyEvent.iScanCode == EStdKeyBackspace)
            {
            if (iCustomVal >= 10) iCustomVal /= 10;
            else iCustomVal = 1;
            iCustomTyping = EFalse;
            DrawNow();
            return EKeyWasConsumed;
            }
        const TInt dg = MapKeyToDigit(aKeyEvent);
        if (dg >= 0)
            {
            if (!iCustomTyping)
                {
                iCustomVal = (dg == 0) ? 1 : dg;
                iCustomTyping = (dg != 0);
                }
            else
                {
                TInt nv = iCustomVal * 10 + dg;
                if (nv > 65) nv = (dg == 0) ? 65 : dg;
                if (nv < 1) nv = 1;
                iCustomVal = nv;
                }
            DrawNow();
            return EKeyWasConsumed;
            }
        switch (aKeyEvent.iScanCode)
            {
            case EStdKeyLeftArrow:
                iCustomTyping = EFalse;
                if (iCustomVal > 1) --iCustomVal; else iCustomVal = 65;
                DrawNow();
                return EKeyWasConsumed;
            case EStdKeyRightArrow:
                iCustomTyping = EFalse;
                if (iCustomVal < 65) ++iCustomVal; else iCustomVal = 1;
                DrawNow();
                return EKeyWasConsumed;
            case EStdKeyUpArrow:
                iCustomTyping = EFalse;
                iCustomVal += 5;
                if (iCustomVal > 65) iCustomVal = 65;
                DrawNow();
                return EKeyWasConsumed;
            case EStdKeyDownArrow:
                iCustomTyping = EFalse;
                iCustomVal -= 5;
                if (iCustomVal < 1) iCustomVal = 1;
                DrawNow();
                return EKeyWasConsumed;
            case EStdKeyDevice3:
            case EStdKeyEnter:
                if (aKeyEvent.iRepeats == 0)
                    static_cast<CE72OcAppUi*>(CEikonEnv::Static()->EikAppUi())->HandleSelectDebouncedL();
                return EKeyWasConsumed;
            default:
                return EKeyWasConsumed;
            }
        }

    switch (aKeyEvent.iScanCode)
        {
        case EStdKeyUpArrow:
            Move(-1);
            return EKeyWasConsumed;
        case EStdKeyDownArrow:
            Move(1);
            return EKeyWasConsumed;
        case EStdKeyLeftArrow:
            if (IsPageScreen() && !iPopup) { ScrollBy(-(iViewH - 24)); return EKeyWasConsumed; }
            if (iScr == EScrSettings)
                {
                if (iSelSet == 0) ChangeLayout(-1);
                else if (iSelSet == 1) ChangeTheme(-1);
                else if (iSelSet == 2) ChangeFont(-1, ETrue);
                else if (iSelSet == 3) ToggleFontBold();
                else if (iSelSet == 5) TogglePanelFix();
                else CycleLanguage(-1);
                return EKeyWasConsumed;
                }
            break;
        case EStdKeyRightArrow:
            if (IsPageScreen() && !iPopup) { ScrollBy(iViewH - 24); return EKeyWasConsumed; }
            if (iScr == EScrSettings)
                {
                if (iSelSet == 0) ChangeLayout(1);
                else if (iSelSet == 1) ChangeTheme(1);
                else if (iSelSet == 2) ChangeFont(1, ETrue);
                else if (iSelSet == 3) ToggleFontBold();
                else if (iSelSet == 5) TogglePanelFix();
                else CycleLanguage(1);
                return EKeyWasConsumed;
                }
            break;
        case EStdKeyDevice3:
        case EStdKeyEnter:
            if (aKeyEvent.iRepeats == 0)
                static_cast<CE72OcAppUi*>(CEikonEnv::Static()->EikAppUi())->HandleSelectDebouncedL();
            return EKeyWasConsumed;
        default:
            break;
        }
    return EKeyWasNotConsumed;
    }

void CE72OcMainView::EnsureRowVisible(TInt aRowIdx, TInt aRowStride, TInt aRowH, TInt aViewH)
    {
    if (aViewH <= 0) return;
    const TInt top = aRowIdx * aRowStride;
    const TInt bot = top + aRowH;
    if (top < iScroll) iScroll = top;
    else if (bot > iScroll + aViewH) iScroll = bot - aViewH;
    if (iScroll < 0) iScroll = 0;
    }

void CE72OcMainView::Move(TInt aDir)
    {
    iToast.Zero();
    if (iPopup)
        {
        iPopSel = (iPopSel + aDir + iPopCount) % iPopCount;
        DrawNow();
        return;
        }
    switch (iScr)
        {
        case EScrFirstLang:
            iSelFirstLang = (iSelFirstLang + aDir + 3) % 3;
            gLang = iSelFirstLang;
            break;
        case EScrCalibIntro:
            ScrollBy(aDir * 36);
            return;
        case EScrMain:
            iSelMain = (iSelMain + aDir + KMainItems) % KMainItems;
            ResetMarqueeAndDetail();
            break;
        case EScrClock:
            iSelClock = (iSelClock + aDir + iClockCount) % iClockCount;
            ResetMarqueeAndDetail();
            break;
        case EScrSettings:
            // 5 muc tren lop trong suot: 0=Bo cuc, 1=Mau sac, 2=Co chu, 3=In dam, 4=Ngon ngu
            iSelSet = (iSelSet + aDir + KSetItems) % KSetItems;
            break;
        case EScrGuide:
            iSelGuide = (iSelGuide + aDir + KTopics) % KTopics;
            ResetMarqueeAndDetail();
            break;
        case EScrLevel:
        case EScrGuideTopic:
        case EScrAbout:
        case EScrResult:
            ScrollBy(aDir * 36);
            return;
        default:
            return;
        }
    DrawNow();
    }

void CE72OcMainView::ScrollBy(TInt aPixels)
    {
    const TInt maxScroll = (iContentH > iViewH) ? (iContentH - iViewH) : 0;
    TInt s = iScroll + aPixels;
    if (s < 0) s = 0;
    if (s > maxScroll) s = maxScroll;
    if (iScr == EScrCalibIntro && s >= maxScroll - 6)
        iCalibReadAll = ETrue;
    if (s != iScroll)
        {
        iScroll = s;
        DrawNow();
        }
    else if (iScr == EScrCalibIntro)
        {
        DrawNow();
        }
    }

void CE72OcMainView::GoScreen(TScreen aScr)
    {
    if (aScr == EScrMain || aScr == EScrClock || aScr == EScrSettings || aScr == EScrCalibIntro)
        RefreshLiveState();
    if (aScr == EScrCalibIntro)
        iCalibReadAll = (gCalibDone != 0);
    iScr = aScr;
    iScroll = 0;
    iPopup = EFalse;
    ResetMarqueeAndDetail();
    iToast.Zero();
    DrawNow();
    }

void CE72OcMainView::OpenPopupForK(TInt aK)
    {
    iPopK = aK;
    iPopCount = 0;
    iPopAct[iPopCount++] = 0; // Apply now
    iPopAct[iPopCount++] = 1; // Set as default
    if (iScr != EScrLevel)
        iPopAct[iPopCount++] = 2; // Details
    if (IsSavedCustomK(aK))
        iPopAct[iPopCount++] = 3; // Delete saved K
    iPopAct[iPopCount++] = 4; // Cancel

    iPopup = ETrue;
    iPopSel = 0;
    DrawNow();
    }

void CE72OcMainView::ExecutePopupChoiceL()
    {
    const TInt act = iPopAct[iPopSel];
    const TInt k = iPopK;
    iPopup = EFalse;
    switch (act)
        {
        case 0:
            RunFastApplyL(k);
            break;
        case 1:
            gDefK = k;
            SaveSettings();
            RebuildClockItems(k);
            iToast.Copy(Tr(S_A_DEFSET));
            iTmpC.Format(_L(" | %d MHz | K=%d"), MhzOf(k), k);
            if (iToast.Length() + iTmpC.Length() < iToast.MaxLength())
                iToast.Append(iTmpC);
            DrawNow();
            break;
        case 2:
            iDetailK = k;
            GoScreen(EScrLevel);
            break;
        case 3:
            RemoveCustomK(k);
            RebuildClockItems(gDefK);
            iToast.Copy(Tr(S_A_K_DELETED));
            DrawNow();
            break;
        default:
            DrawNow();
            break;
        }
    }

void CE72OcMainView::ToggleDvfsMaxL()
    {
    // Cac muc 2x (K>=47, >=802 MHz) buoc phai giu xung toi da: khong cho tat de tranh sap nguon!
    if (iLive.iActive && iLive.iK >= 47)
        {
        gKeepDvfsMax = ETrue;
        iToast.Copy(Tr(S_A_DVFS_LOCK2X));
        DrawNow();
        return;
        }
    gKeepDvfsMax = !gKeepDvfsMax;
    SaveSettings();
    if (iLive.iSupported)
        E72OcEngine::SetDvfsMaxLockOnly(gKeepDvfsMax);
    RefreshLiveState();
    iToast.Copy(Tr(gKeepDvfsMax ? S_A_DVFS_ON : S_A_DVFS_OFF));
    DrawNow();
    }

void CE72OcMainView::HandleSelectL()
    {
    if (InputBlocked() || iScr == EScrApplying || iScr == EScrCalibrating) return;

    if (iPopup)
        {
        ExecutePopupChoiceL();
        return;
        }

    switch (iScr)
        {
        case EScrFirstLang:
            gLang = iSelFirstLang;
            SaveSettings();
            GoScreen(EScrCalibIntro);
            break;

        case EScrCalibIntro:
            if (!iCalibReadAll)
                {
                iToast.Copy(Tr(S_CAL_TOAST_LK));
                ScrollBy(48);
                }
            else
                {
                RunAutoCalibL();
                }
            break;

        case EScrMain:
            switch (iSelMain)
                {
                case 0: RunFastApplyL(gDefK); break;
                case 1: RebuildClockItems(iLive.iActive ? iLive.iK : gDefK); GoScreen(EScrClock); break;
                case 2: RunFastResetL(); break;
                case 3: ToggleDvfsMaxL(); break;
                case 4: GoScreen(EScrCalibIntro); break;
                case 5: iSelSet = 0; GoScreen(EScrSettings); break;
                case 6: GoScreen(EScrGuide); break;
                case 7: GoScreen(EScrAbout); break;
                default:
                    static_cast<CE72OcAppUi*>(CEikonEnv::Static()->EikAppUi())->RequestDev();
                    break;
                }
            break;

        case EScrClock:
            {
            const TClockItem& it = iClockItems[iSelClock];
            if (it.iKind == EClkCustomInput)
                {
                iCustomVal = (iLive.iActive && iLive.iK > 0) ? iLive.iK : gDefK;
                iCustomTyping = EFalse;
                GoScreen(EScrCustomK);
                }
            else if (it.iKind == EClkResetStock)
                {
                RunFastResetL();
                }
            else
                {
                OpenPopupForK(it.iK);
                }
            }
            break;

        case EScrCustomK:
            {
            TInt k = iCustomVal;
            if (k < 1) k = 1;
            if (k > 65) k = 65;
            AddCustomK(k);
            RebuildClockItems(k);
            GoScreen(EScrClock);
            OpenPopupForK(k);
            }
            break;

        case EScrLevel:
            OpenPopupForK(iDetailK);
            break;

        case EScrSettings:
            // Bam OK / Doi se chuyen gia tri tiep theo ngay tren lop trong suot!
            if (iSelSet == 0) ChangeLayout(1);
            else if (iSelSet == 1) ChangeTheme(1);
            else if (iSelSet == 2) ChangeFont(1, ETrue);
            else if (iSelSet == 3) ToggleFontBold();
                else if (iSelSet == 5) TogglePanelFix();
            else CycleLanguage(1);
            break;

        case EScrGuide:
            iTopic = iSelGuide;
            GoScreen(EScrGuideTopic);
            break;

        case EScrResult:
            if (ResultWantsExitOnOk())
                static_cast<CAknAppUi*>(CEikonEnv::Static()->EikAppUi())->Exit();
            else
                GoScreen(EScrMain);
            break;

        default:
            break;
        }
    }

TBool CE72OcMainView::HandleBackL()
    {
    if (iScr == EScrApplying || iScr == EScrCalibrating) return ETrue;
    if (iPopup)
        {
        iPopup = EFalse;
        DrawNow();
        return ETrue;
        }
    switch (iScr)
        {
        case EScrFirstLang:
        case EScrMain:
            return EFalse;
        case EScrCalibIntro:
            if (gCalibDone == 0)
                {
                iSelFirstLang = gLang;
                GoScreen(EScrFirstLang);
                return ETrue;
                }
            GoScreen(EScrMain);
            return ETrue;
        case EScrSettings:
            GoScreen(EScrMain);
            iToast.Copy(Tr(S_A_TH_SET));
            DrawNow();
            return ETrue;
        case EScrCustomK:
        case EScrLevel:
            GoScreen(EScrClock);
            return ETrue;
        case EScrGuideTopic:
            GoScreen(EScrGuide);
            return ETrue;
        default:
            GoScreen(EScrMain);
            return ETrue;
        }
    }

// ============================================================================
// 7. GOI ENGINE NHANH & LUU LICH SU DO TU DONG THEO TUNG BUOC
// ============================================================================
void CE72OcMainView::RunFastApplyL(TInt aK)
    {
    iApplyingReset = EFalse;
    iApplyK = aK;
    iScr = EScrApplying;
    DrawNow();
    CEikonEnv::Static()->WsSession().Flush();
    User::After(40000);

    TFastApplyResult res;
    const TInt safeFloor = (aK > gDefK) ? gDefK : ((gDefK > 36) ? 36 : 8);
    // Ep xung bat ky muc K nao cung tu dong Bat Giu xung toi da (nhung khong khoa cung!)
    E72OcEngine::ApplyClockFast(aK, ETrue, safeFloor, res);
    gKeepDvfsMax = (res.iAppliedK > 0) ? ETrue : EFalse;
    SaveSettings();

    RefreshLiveState();
    iPErr = res.iPatcherErr;
    iDErr = res.iDvfsErr;
    iResK = res.iAppliedK;
    iResMhz = res.iAppliedMhz;
    iResMeasMhz = res.iMeasuredMhz;
    iResStockMhz = iLive.iStockMhz;
    iResTel = res.iTel;
    iResMaxRamMhz = res.iTel.iMaxRamMhz;
    if (res.iState == EFastOk) iResKind = EResOk;
    else if (res.iState == EFastDropped) iResKind = EResDrop;
    else if (res.iState == EFastUnstable) iResKind = EResUnstable;
    else iResKind = EResFail;

    iScr = EScrResult;
    iScroll = 0;
    iBlockFrom.UniversalTime();
    iBlockSet = ETrue;
    DrawNow();
    }

void CE72OcMainView::RunFastResetL()
    {
    iApplyingReset = ETrue;
    iApplyK = 0;
    iScr = EScrApplying;
    DrawNow();
    CEikonEnv::Static()->WsSession().Flush();
    User::After(40000);

    TFastApplyResult res;
    E72OcEngine::ResetToStock(res);
    // Khoi phuc goc -> tu dong Tat Giu xung toi da cho dung trang thai may zin!
    if (res.iState == EFastResetOk)
        {
        gKeepDvfsMax = EFalse;
        SaveSettings();
        }
    RefreshLiveState();

    iPErr = res.iPatcherErr;
    iDErr = res.iDvfsErr;
    iResK = 0;
    iResMhz = iLive.iStockMhz;
    iResMeasMhz = iLive.iStockMhz;
    iResStockMhz = iLive.iStockMhz;
    iResTel = res.iTel;
    iResMaxRamMhz = res.iTel.iMaxRamMhz;
    iResKind = (res.iState == EFastResetOk) ? EResResetOk : EResFail;

    iScr = EScrResult;
    iScroll = 0;
    iBlockFrom.UniversalTime();
    iBlockSet = ETrue;
    DrawNow();
    }

void CE72OcMainView::OnCalibProgress(TInt aStep, TInt aTotal, TInt aK, TInt aMhz)
    {
    if (iCalHistCount > 0)
        {
        const TInt prevMhz = iCalHistMhz[iCalHistCount - 1];
        if (prevMhz > iCalBestPassMhz)
            iCalBestPassMhz = prevMhz;
        }
    if (iCalHistCount == 0 ||
        iCalHistK[iCalHistCount - 1] != aK ||
        iCalHistMhz[iCalHistCount - 1] != aMhz)
        {
        if (iCalHistCount >= KMaxCalibHist)
            {
            for (TInt i = 1; i < KMaxCalibHist; ++i)
                {
                iCalHistMhz[i - 1] = iCalHistMhz[i];
                iCalHistK[i - 1]   = iCalHistK[i];
                }
            iCalHistCount = KMaxCalibHist - 1;
            }
        iCalHistMhz[iCalHistCount] = aMhz;
        iCalHistK[iCalHistCount]   = aK;
        ++iCalHistCount;
        }

    iCalStep = aStep;
    iCalTotal = aTotal;
    iCalTestingK = aK;
    iCalTestingMhz = aMhz;
    if (iScr == EScrCalibrating)
        {
        DrawNow();
        CEikonEnv::Static()->WsSession().Flush();
        }
    }

void CE72OcMainView::RunAutoCalibL()
    {
    iCalStep = 1;
    iCalTotal = 16;
    iCalTestingK = 0;
    iCalTestingMhz = StockMhzUi();
    iCalBestPassMhz = StockMhzUi();
    iCalHistCount = 1;
    iCalHistMhz[0] = StockMhzUi();
    iCalHistK[0] = 0;

    iScr = EScrCalibrating;
    DrawNow();
    CEikonEnv::Static()->WsSession().Flush();
    User::After(40000);

    TCalibResult cal;
    E72OcEngine::RunCalibration(CalibProgressBridge, this, ETrue, cal);
    LoadCalibState();
    if (cal.iSuccess && cal.iRecommendedK > 0)
        gKeepDvfsMax = ETrue;
    RefreshLiveState();

    iPErr = cal.iPatcherErr;
    iDErr = cal.iDvfsErr;
    if (cal.iSuccess)
        {
        gCalibDone = 1;
        gDefK = cal.iRecommendedK;
        SaveSettings();
        RebuildClockItems(gDefK);
        iResKind = EResCalibOk;
        iResK = cal.iRecommendedK;
        iResMhz = cal.iRecommendedMhz;
        iResMeasMhz = cal.iTel.iMeasuredCpuMhz;
        iResStockMhz = cal.iStockMhz;
        iResMaxPassK = cal.iMaxPassedK;
        iResCeilK = cal.iCeilingK;
        iResMaxRamMhz = cal.iMaxRamMhz;
        iResTel = cal.iTel;
        }
    else
        {
        iResKind = EResFail;
        }

    iScr = EScrResult;
    iScroll = 0;
    iBlockFrom.UniversalTime();
    iBlockSet = ETrue;
    DrawNow();
    }

// ============================================================================
// 8. BO 3 BO CUC L5 (DONG HO VACH CHIA), L4 (THANH NGANG TREN), L1 (COT DOI CHUAN)
// ============================================================================
void CE72OcMainView::Draw(const TRect& /*aRect*/) const
    {
    const TRect winR = Rect();
    if (iOffGc && iOffBmp && iOffBmp->SizeInPixels() == winR.Size())
        {
        const TRect localR(0, 0, winR.Width(), winR.Height());
        gSurf.iBmp = iOffBmp;
        gSurf.iBgr = iBgrOrder;
        gSurf.iClip = localR;
        iOffGc->CancelClippingRect();
        RenderRoot(*iOffGc, localR);
        gSurf.iBmp = NULL;
        CWindowGc& wgc = SystemGc();
        wgc.BitBlt(winR.iTl, iOffBmp);
        }
    else
        {
        gSurf.iBmp = NULL;
        RenderRoot(SystemGc(), winR);
        }
    }

void CE72OcMainView::RenderRoot(CBitmapContext& aGc, const TRect& aR) const
    {
    iNeedMarquee = EFalse;
    iMarqueeSpan = 0;
    gSurf.iClip = aR;
    DrawVertGrad(aGc, aR, RgbHex(Th().iCanvasTop), RgbHex(Th().iCanvasBot));

    switch (iScr)
        {
        case EScrFirstLang:   DrawFirstLang(aGc, aR); break;
        case EScrCalibIntro:  DrawCalibIntro(aGc, aR); break;
        case EScrCalibrating: DrawCalibrating(aGc, aR); break;
        case EScrMain:        DrawMain(aGc, aR, EFalse); break;
        case EScrClock:       DrawClock(aGc, aR); break;
        case EScrCustomK:     DrawCustomKScreen(aGc, aR); break;
        case EScrSettings:    DrawSettingsOverlay(aGc, aR); break;
        case EScrGuide:       DrawGuide(aGc, aR); break;
        case EScrApplying:    DrawApplying(aGc, aR); break;
        default:              DrawPageScreen(aGc, aR); break;
        }
    if (iPopup) DrawPopup(aGc, aR);
    }

TInt CE72OcMainView::HeaderHeight() const
    {
    TInt hh = gFn->HeightInPixels() + 10;
    if (hh < 24) hh = 24;
    if (hh > 30) hh = 30;
    return hh;
    }

TInt CE72OcMainView::SoftkeyHeight() const
    {
    TInt sh = gFs->HeightInPixels() + 7;
    if (sh < 20) sh = 20;
    if (sh > 26) sh = 26;
    return sh;
    }

TInt CE72OcMainView::DrawHeader(CBitmapContext& aGc, const TRect& aR, const TDesC& aTitle, const TDesC& aRight, TBool aIsToast) const
    {
    const CFont* fh = gFh;
    const CFont* fs = gFs;
    const TInt hh = HeaderHeight();
    const TRect barR(aR.iTl.iX, aR.iTl.iY, aR.iBr.iX, aR.iTl.iY + hh);

    DrawHorizGrad(aGc, barR, RgbHex(Th().iBarL), RgbHex(Th().iBarR));
    FillRect(aGc, TRect(aR.iTl.iX, barR.iBr.iY - 1, aR.iBr.iX, barR.iBr.iY), RgbHex(Th().iRightBrd));

    TInt rightReserve = 8;
    if (aRight.Length() > 0)
        {
        const TInt rw = fs->TextWidthInPixels(aRight) + 8;
        rightReserve = rw + 6;
        PutText(aGc, fs, TRect(aR.iBr.iX - rw - 5, aR.iTl.iY, aR.iBr.iX - 9, barR.iBr.iY - 1),
                aRight, RgbHex(aIsToast ? Th().iBarToast : Th().iBarSub), CGraphicsContext::ERight, 0);
        }
    PutTextEllip(aGc, fh, TRect(aR.iTl.iX + 10, aR.iTl.iY, aR.iBr.iX - rightReserve, barR.iBr.iY - 1),
                 aTitle, RgbHex(Th().iBarTxt), CGraphicsContext::ELeft);
    return barR.iBr.iY;
    }

TInt CE72OcMainView::DrawSoftkeys(CBitmapContext& aGc, const TRect& aR, const TDesC& aLeft, const TDesC& aRight, TBool /*aCanScroll*/) const
    {
    const CFont* fs = gFs;
    const TInt sh = SoftkeyHeight();
    const TInt yTop = aR.iBr.iY - sh;
    const TRect barR(aR.iTl.iX, yTop, aR.iBr.iX, aR.iBr.iY);

    DrawHorizGrad(aGc, barR, RgbHex(Th().iBarL), RgbHex(Th().iBarR));
    FillRect(aGc, TRect(aR.iTl.iX, yTop, aR.iBr.iX, yTop + 1), RgbHex(Th().iRightBrd));

    if (aLeft.Length() > 0)
        {
        const TInt leftEnd = (aRight.Length() > 0) ? (aR.iTl.iX + aR.Width() / 2 + 12) : (aR.iBr.iX - 10);
        PutTextEllip(aGc, fs, TRect(aR.iTl.iX + 10, yTop + 1, leftEnd, aR.iBr.iY),
                     aLeft, RgbHex(Th().iBarTxt), CGraphicsContext::ELeft);
        }

    if (aRight.Length() > 0)
        PutText(aGc, fs, TRect(aR.iTl.iX + aR.Width() / 2 + 6, yTop + 1, aR.iBr.iX - 10, aR.iBr.iY),
                aRight, RgbHex(Th().iBarSub), CGraphicsContext::ERight, 0);
    return yTop;
    }

// Khung dong ho ben trai cho Bo cuc L5 (co khung kinh noi + vach chia) va L1 (cot doi sach)
void CE72OcMainView::DrawGaugePanel(CBitmapContext& aGc, const TRect& aBox, const TDesC& aBigVal,
                                    const TDesC& aSubL, const TDesC& aSubR, TInt aSubTone,
                                    const TDesC& aMidLine, const TDesC& aFootText, TInt aFootTone, TInt aGaugeK) const
    {
    FillSmoothRR(aGc, aBox, RgbHex(Th().iLeftCard), 255, RgbHex(Th().iLeftBrd), 245, 8);

    TRect prevClip = gSurf.iClip;
    TRect clipBox(aBox);
    clipBox.Intersection(prevClip);
    gSurf.iClip = clipBox;
    aGc.SetClippingRect(clipBox);

    const TInt padX = 5;
    const TInt innerW = aBox.Width() - padX * 2;
    const TInt cx = (aBox.iTl.iX + aBox.iBr.iX) / 2;

    // 1. Hop ghi chu duoi day
    TRgb noteBg = RgbHex(Th().iBgGreen), noteBrd = RgbHex(Th().iBrdGreen), noteFg = COL_GREEN;
    if (aFootTone == EToneBlue)
        { noteBg = RgbHex(Th().iBgBlue); noteBrd = RgbHex(Th().iBrdBlue); noteFg = COL_BLUE; }
    else if (aFootTone == EToneAmber)
        { noteBg = RgbHex(Th().iBgAmber); noteBrd = RgbHex(Th().iBrdAmber); noteFg = COL_AMBER; }
    else if (aFootTone == EToneRed)
        { noteBg = RgbHex(Th().iBgRed); noteBrd = RgbHex(Th().iBrdRed); noteFg = COL_RED; }

    const TInt lhFoot = gFs->HeightInPixels() + 1;
    TInt footTextH = WrapTextAlign(NULL, gFs, aFootText, 0, 0, innerW - 6, lhFoot, noteFg, CGraphicsContext::ECenter, clipBox);
    if (footTextH > lhFoot * 3) footTextH = lhFoot * 3;
    const TInt footBoxH = footTextH + 7;
    const TRect footBox(aBox.iTl.iX + padX, aBox.iBr.iY - 5 - footBoxH, aBox.iBr.iX - padX, aBox.iBr.iY - 5);
    FillSmoothRR(aGc, footBox, noteBg, 250, noteBrd, 230, 5);
    TRect footClip(footBox.iTl.iX + 2, footBox.iTl.iY + 2, footBox.iBr.iX - 2, footBox.iBr.iY - 2);
    footClip.Intersection(clipBox);
    gSurf.iClip = footClip;
    aGc.SetClippingRect(footClip);
    WrapTextAlign(&aGc, gFs, aFootText, footBox.iTl.iX + 3, footBox.iTl.iY + 3, innerW - 6, lhFoot,
                  noteFg, CGraphicsContext::ECenter, footClip);
    gSurf.iClip = clipBox;
    aGc.SetClippingRect(clipBox);

    // 2. Dong thong so giua (1 hoac 2 dong tach boi '\n', khong RAM)
    const TInt nlPos = aMidLine.Locate('\n');
    const TInt midLines = (aMidLine.Length() == 0) ? 0 : ((nlPos >= 0) ? 2 : 1);
    const TInt midLineH = gFs->HeightInPixels() + 1;
    const TInt midTotalH = midLines * midLineH;
    const TInt midTop = footBox.iTl.iY - midTotalH - 4;

    // 3. Dong ho 3 mau + Kim K1 (+ Vach chia khi gLayout == 0 [L5])
    const TBool isL5 = (gLayout == 0);
    const TBool darkDial = (Th().iDialFace != 0u);
    const TBool showDialBox = (darkDial || isL5);
    const TInt gaugeAvailH = midTop - (aBox.iTl.iY + 5);

    TInt rArc = (innerW - 14) / 2;
    if (rArc > 35) rArc = 35;
    if (rArc > gaugeAvailH - 20) rArc = gaugeAvailH - 20;
    if (rArc < 21) rArc = 21;

    if (showDialBox)
        {
        const TRect dialR(aBox.iTl.iX + padX, aBox.iTl.iY + 5, aBox.iBr.iX - padX, midTop - 3);
        const TRgb dBg = darkDial ? RgbHex(Th().iDialFace) : RgbHex(Th().iLeftTint);
        const TRgb dBrd = darkDial ? RgbHex(Th().iLeftBrd) : RgbHex(Th().iLeftBrd);
        FillSmoothRR(aGc, dialR, dBg, 255, dBrd, 235, 7);
        }

    const TInt spareGaugeY = gaugeAvailH - (rArc + 20);
    const TInt topPad = (spareGaugeY > 8) ? (12 + (spareGaugeY - 8) / 3) : 11;
    const TInt arcCy = aBox.iTl.iY + topPad + rArc;
    const TInt thick8 = 25;

    DrawArcWithK1Pointer(aGc, cx, arcCy, rArc, thick8, aGaugeK, isL5, darkDial);

    const TRgb bigCol = darkDial ? COL_WHITE :
                        ((aSubTone == EToneRed) ? COL_RED : RgbHex(Th().iHeroNum));
    TRgb subCol = darkDial ? RgbHex(Th().iGreen) : COL_GREEN;
    if (aSubTone == EToneBlue) subCol = darkDial ? TRgb(147, 197, 253) : COL_BLUE;
    else if (aSubTone == EToneAmber) subCol = COL_AMBER;
    else if (aSubTone == EToneRed) subCol = COL_RED;
    const TRgb subLCol = darkDial ? TRgb(147, 197, 253) : subCol;

    const TInt subH = gFs->HeightInPixels() + 1;
    const TInt bigH = gFBig->HeightInPixels() + 2;
    const TInt subTop = (arcCy + 14 < midTop - subH - 2) ? (arcCy + 2) : (midTop - subH - 4);
    const TInt bigTop = subTop - bigH + 2;

    PutTextEllip(aGc, gFBig, TRect(aBox.iTl.iX + 4, bigTop, aBox.iBr.iX - 4, bigTop + bigH),
                 aBigVal, bigCol, CGraphicsContext::ECenter);
    DrawSep2Text(aGc, gFs, TRect(aBox.iTl.iX + 4, subTop, aBox.iBr.iX - 4, subTop + subH),
                 aSubL, subLCol, aSubR, subCol, RgbHex(Th().iSep1), CGraphicsContext::ECenter, 3);

    if (midLines > 0 && midTop > subTop + subH - 2)
        {
        if (nlPos >= 0)
            {
            PutTextEllip(aGc, gFs, TRect(aBox.iTl.iX + 3, midTop, aBox.iBr.iX - 3, midTop + midLineH),
                         aMidLine.Left(nlPos), COL_SUB, CGraphicsContext::ECenter);
            PutTextEllip(aGc, gFs, TRect(aBox.iTl.iX + 3, midTop + midLineH, aBox.iBr.iX - 3, midTop + midLineH * 2),
                         aMidLine.Mid(nlPos + 1), COL_SUB, CGraphicsContext::ECenter);
            }
        else
            {
            PutTextEllip(aGc, gFs, TRect(aBox.iTl.iX + 3, midTop, aBox.iBr.iX - 3, midTop + midLineH),
                         aMidLine, COL_SUB, CGraphicsContext::ECenter);
            }
        }

    aGc.CancelClippingRect();
    gSurf.iClip = prevClip;
    }

// Thanh Cockpit ngang dinh cho Bo cuc L4 (giai phong 100% chieu rong cho danh sach ben duoi!)
void CE72OcMainView::DrawTopStripL4(CBitmapContext& aGc, const TRect& aBox, const TDesC& aBigVal,
                                    const TDesC& aSubL, const TDesC& aSubR, TInt aSubTone,
                                    const TDesC& aMidLine, const TDesC& aFootText, TInt aFootTone, TInt aGaugeK) const
    {
    const TBool darkDial = (Th().iDialFace != 0u);
    const TRgb bg = darkDial ? RgbHex(Th().iDialFace) : RgbHex(Th().iLeftCard);
    FillSmoothRR(aGc, aBox, bg, 255, RgbHex(Th().iLeftBrd), 245, 8);

    TRect prevClip = gSurf.iClip;
    TRect clipBox(aBox);
    clipBox.Intersection(prevClip);
    gSurf.iClip = clipBox;
    aGc.SetClippingRect(clipBox);

    // 1. Dong ho mini ben trai (r=20px) + kim K1
    const TInt rArc = 20;
    const TInt cx = aBox.iTl.iX + 31;
    const TInt cy = aBox.iTl.iY + (aBox.Height() + rArc) / 2 - 2;
    DrawArcWithK1Pointer(aGc, cx, cy, rArc, 20, aGaugeK, EFalse, darkDial);

    // 2. Hop trang thai gon ben phai
    TRgb noteBg = RgbHex(Th().iBgGreen), noteBrd = RgbHex(Th().iBrdGreen), noteFg = COL_GREEN;
    if (aFootTone == EToneBlue)
        { noteBg = RgbHex(Th().iBgBlue); noteBrd = RgbHex(Th().iBrdBlue); noteFg = COL_BLUE; }
    else if (aFootTone == EToneAmber)
        { noteBg = RgbHex(Th().iBgAmber); noteBrd = RgbHex(Th().iBrdAmber); noteFg = COL_AMBER; }
    else if (aFootTone == EToneRed)
        { noteBg = RgbHex(Th().iBgRed); noteBrd = RgbHex(Th().iBrdRed); noteFg = COL_RED; }

    const TInt footW = 104;
    const TRect footBox(aBox.iBr.iX - footW - 5, aBox.iTl.iY + 5, aBox.iBr.iX - 5, aBox.iBr.iY - 5);
    FillSmoothRR(aGc, footBox, noteBg, 250, noteBrd, 230, 5);
    const TInt lhFoot = gFs->HeightInPixels() + 1;
    TInt ftH = WrapTextAlign(NULL, gFs, aFootText, 0, 0, footBox.Width() - 6, lhFoot, noteFg, CGraphicsContext::ECenter, clipBox);
    if (ftH > footBox.Height() - 4) ftH = footBox.Height() - 4;
    const TInt ftY = footBox.iTl.iY + (footBox.Height() - ftH) / 2;
    WrapTextAlign(&aGc, gFs, aFootText, footBox.iTl.iX + 3, ftY, footBox.Width() - 6, lhFoot,
                  noteFg, CGraphicsContext::ECenter, footBox);

    // 3. Thong so MHz + vach ngan + Goc o giua
    const TInt midX = cx + rArc + 10;
    const TInt midR = footBox.iTl.iX - 6;
    const TRgb bigCol = darkDial ? COL_WHITE : ((aSubTone == EToneRed) ? COL_RED : RgbHex(Th().iHeroNum));
    TRgb subCol = darkDial ? RgbHex(Th().iGreen) : COL_GREEN;
    if (aSubTone == EToneBlue) subCol = darkDial ? TRgb(147, 197, 253) : COL_BLUE;
    else if (aSubTone == EToneAmber) subCol = COL_AMBER;
    else if (aSubTone == EToneRed) subCol = COL_RED;

    const TInt topH = gFt->HeightInPixels() + 4;
    const TInt topY = aBox.iTl.iY + 5;
    const TInt bw = gFt->TextWidthInPixels(aBigVal);
    PutText(aGc, gFt, TRect(midX, topY, midX + bw + 2, topY + topH), aBigVal, bigCol, CGraphicsContext::ELeft, 0);
    if (midX + bw + 6 < midR)
        {
        DrawSep2Text(aGc, gFs, TRect(midX + bw + 5, topY + 1, midR, topY + topH),
                     aSubL, darkDial ? TRgb(147, 197, 253) : subCol, aSubR, subCol,
                     RgbHex(Th().iSep1), CGraphicsContext::ELeft, 3);
        }

    // Dong goc o ben duoi (chi lay dong cuoi neu co '\n' — khong dung ternary ep kieu TDesC!)
    const TInt nlPos = aMidLine.Locate('\n');
    TPtrC botTxt(aMidLine);
    if (nlPos >= 0) botTxt.Set(aMidLine.Mid(nlPos + 1));
    PutTextEllip(aGc, gFs, TRect(midX, topY + topH, midR, aBox.iBr.iY - 4),
                 botTxt, darkDial ? TRgb(148, 163, 184) : COL_SUB, CGraphicsContext::ELeft);

    aGc.CancelClippingRect();
    gSurf.iClip = prevClip;
    }

void CE72OcMainView::PutTextMarquee(CBitmapContext& aGc, const CFont* aFont, const TRect& aBox, const TDesC& aText,
                                    TRgb aCol, TBool aSelected, const TRect& aParentClip) const
    {
    const TInt maxW = aBox.Width() - 2;
    if (maxW <= 4 || aText.Length() == 0) return;
    const TInt tw = aFont->TextWidthInPixels(aText);
    if (tw <= maxW)
        {
        PutText(aGc, aFont, aBox, aText, aCol, CGraphicsContext::ELeft, 0);
        return;
        }
    if (!aSelected)
        {
        PutTextEllip(aGc, aFont, aBox, aText, aCol, CGraphicsContext::ELeft);
        return;
        }

    const TInt over = tw - maxW + 6;
    iNeedMarquee = ETrue;
    iMarqueeSpan = over;

    const TInt pauseStart = 12;
    const TInt moveTicks = (over + 2) / 3;
    const TInt pauseEnd = 10;
    const TInt cycle = pauseStart + moveTicks + pauseEnd;
    const TInt ph = (cycle > 0) ? (iTickCount % cycle) : 0;
    TInt shift = 0;
    if (ph > pauseStart)
        {
        shift = (ph - pauseStart) * 3;
        if (shift > over) shift = over;
        }

    TRect clip(aBox);
    clip.Intersection(aParentClip);
    if (clip.Width() <= 0 || clip.Height() <= 0) return;

    aGc.SetClippingRect(clip);
    const TRect wideBox(aBox.iTl.iX - shift, aBox.iTl.iY, aBox.iTl.iX - shift + tw + 12, aBox.iBr.iY);
    PutText(aGc, aFont, wideBox, aText, aCol, CGraphicsContext::ELeft, 0);
    aGc.SetClippingRect(aParentClip);
    }

void CE72OcMainView::DrawScrollbar(CBitmapContext& aGc, const TRect& aView, TInt aContentH, TInt aScroll) const
    {
    const TInt vh = aView.Height();
    if (aContentH <= vh || vh <= 16) return;
    const TInt tx = aView.iBr.iX - 3;
    BlendRect(aGc, TRect(tx, aView.iTl.iY + 4, tx + 2, aView.iBr.iY - 4), RgbHex(Th().iRightBrd), 140);
    TInt th = ((vh - 8) * vh) / aContentH;
    if (th < 12) th = 12;
    if (th > vh - 8) th = vh - 8;
    const TInt travel = (vh - 8) - th;
    const TInt maxS = aContentH - vh;
    TInt s = aScroll;
    if (s < 0) s = 0;
    if (s > maxS) s = maxS;
    const TInt ty = aView.iTl.iY + 4 + ((maxS > 0) ? (travel * s) / maxS : 0);
    BlendRect(aGc, TRect(tx, ty, tx + 2, ty + th), RgbHex(Th().iSelBrd), 235);
    }

// Helper tinh vung Khung Dong Ho + Khung Danh Sach theo gLayout (0=L5, 1=L4, 2=L1)
static void ComputeLayoutBoxes(const TRect& aBody, TRect& aGaugeBox, TRect& aListBox)
    {
    if (gLayout == 1)
        {
        // L4: Thanh ngang tren (54px) + danh sach rong 100% ben duoi
        const TInt stripH = 54;
        aGaugeBox = TRect(aBody.iTl.iX, aBody.iTl.iY, aBody.iBr.iX, aBody.iTl.iY + stripH);
        aListBox  = TRect(aBody.iTl.iX, aGaugeBox.iBr.iY + 5, aBody.iBr.iX, aBody.iBr.iY);
        }
    else
        {
        // L5 (37% / 63%) hoac L1 (35% / 65%)
        const TInt pct = (gLayout == 0) ? 37 : 35;
        const TInt lw = (aBody.Width() * pct) / 100;
        aGaugeBox = TRect(aBody.iTl.iX, aBody.iTl.iY, aBody.iTl.iX + lw, aBody.iBr.iY);
        aListBox  = TRect(aGaugeBox.iBr.iX + 6, aBody.iTl.iY, aBody.iBr.iX, aBody.iBr.iY);
        }
    }

// ---------- BUOC 1 LAN DAU: CHON NGON NGU TRUOC ----------
void CE72OcMainView::DrawFirstLang(CBitmapContext& aGc, const TRect& aR) const
    {
    const CFont* fn = gFn;
    const CFont* fs = gFs;
    const TInt y0 = aR.iTl.iY + HeaderHeight();
    const TInt yBot = aR.iBr.iY - SoftkeyHeight();

    const TInt x = aR.iTl.iX + 12;
    const TInt rx = aR.iBr.iX - 12;
    TInt y = y0 + 8;

    PutTextEllip(aGc, fs, TRect(x, y, rx, y + fs->HeightInPixels() + 4),
                 Tr(S_FL_SUB), COL_SUB, CGraphicsContext::ECenter);
    y += fs->HeightInPixels() + 8;

    const TRect card(x, y, rx, yBot - 8);
    FillSmoothRR(aGc, card, RgbHex(Th().iRightCard), 255, RgbHex(Th().iRightBrd), 245, 8);

    const TInt innerH = card.Height() - 8;
    const TInt rowH = innerH / 3;
    for (TInt i = 0; i < 3; ++i)
        {
        const TInt ry = card.iTl.iY + 4 + i * rowH;
        const TRect row(card.iTl.iX + 4, ry, card.iBr.iX - 4, ry + rowH);
        const TBool sel = (i == iSelFirstLang);
        if (sel)
            FillSmoothRR(aGc, row, RgbHex(Th().iSelBg), 255, RgbHex(Th().iSelBrd), 240, 6);
        else if (i < 2)
            FillRect(aGc, TRect(row.iTl.iX + 6, row.iBr.iY - 1, row.iBr.iX - 6, row.iBr.iY), RgbHex(Th().iLine));

        DrawUniformDot(aGc, row.iTl.iX + 12, ry + rowH / 2, sel ? COL_GREEN : COL_BLUE);
        PutTextEllip(aGc, fn, TRect(row.iTl.iX + 24, ry, row.iBr.iX - 10, ry + rowH),
                     Tr(S_LN0 + i), sel ? RgbHex(Th().iSelTxt) : COL_TEXT, CGraphicsContext::ELeft);
        }

    DrawHeader(aGc, aR, Tr(S_FL_TITLE), Tr(S_APPNAME), EFalse);
    DrawSoftkeys(aGc, aR, Tr(S_SK_SELECT), Tr(S_SK_EXIT), EFalse);
    }

// ---------- TAB DO LAI MUC ON DINH — BUOC CHUAN BI ----------
void CE72OcMainView::DrawCalibIntro(CBitmapContext& aGc, const TRect& aR) const
    {
    const CFont* fn = gFn;
    const CFont* fs = gFs;
    const TInt y0 = aR.iTl.iY + HeaderHeight();
    const TInt yBot = aR.iBr.iY - SoftkeyHeight();

    const TRect body(aR.iTl.iX + 7, y0 + 5, aR.iBr.iX - 7, yBot - 5);
    TRect gaugeBox, rightBox;
    ComputeLayoutBoxes(body, gaugeBox, rightBox);

    const TInt dispMhz = (gCalibDone != 0) ? MhzOf(gDefK) : iLive.iStockMhz;
    const TInt dispK   = (gCalibDone != 0) ? gDefK : 0;
    iTmpA.Format(_L("%d"), dispMhz);
    iTmpB.Copy(Tr(S_STOCK));
    iTmpC.Format(_L(" %d MHz"), iLive.iStockMhz);
    iTmpB.Append(iTmpC);

    if (gLayout == 1)
        DrawTopStripL4(aGc, gaugeBox, iTmpA, Tr(S_CUR_MHZ), TPtrC(), EToneGreen,
                       iTmpB, Tr((gCalibDone == 0) ? S_CAL_FIRST_N : S_CAL_READY), EToneBlue, dispK);
    else
        DrawGaugePanel(aGc, gaugeBox, iTmpA, Tr(S_CUR_MHZ), TPtrC(), EToneGreen,
                       iTmpB, Tr((gCalibDone == 0) ? S_CAL_FIRST_N : S_CAL_READY), EToneBlue, dispK);

    FillSmoothRR(aGc, rightBox, RgbHex(Th().iRightCard), 255, RgbHex(Th().iRightBrd), 245, 8);

    const TInt btnH = fn->HeightInPixels() + 10;
    const TRect btnR(rightBox.iTl.iX + 6, rightBox.iBr.iY - 5 - btnH, rightBox.iBr.iX - 6, rightBox.iBr.iY - 5);
    const TRect scrollArea(rightBox.iTl.iX + 4, rightBox.iTl.iY + 4, rightBox.iBr.iX - 4, btnR.iTl.iY - 4);
    iViewH = scrollArea.Height();

    const TInt bulletCount = (gCalibDone == 0) ? 4 : 3;
    const TInt bulletIds[4] = { S_CAL_P1, S_CAL_P2, S_CAL_P3, S_CAL_P4 };
    const TRgb dotCols[4]   = { COL_RED, COL_BLUE, COL_GREEN, COL_AMBER };
    const TInt lh = fs->HeightInPixels() + 2;
    const TInt textW = scrollArea.Width() - 24;

    gSurf.iClip = scrollArea;
    aGc.SetClippingRect(scrollArea);
    TInt y = scrollArea.iTl.iY - iScroll;
    for (TInt i = 0; i < bulletCount; ++i)
        {
        const TInt dotY = y + lh / 2;
        if (dotY + 4 > scrollArea.iTl.iY && dotY - 4 < scrollArea.iBr.iY)
            DrawUniformDot(aGc, scrollArea.iTl.iX + 8, dotY, dotCols[i]);
        const TRgb tc = (i == 0) ? COL_RED : COL_TEXT;
        y += WrapText(&aGc, fs, Tr(bulletIds[i]), scrollArea.iTl.iX + 19, y, textW, lh, tc, scrollArea) + 4;
        }
    aGc.CancelClippingRect();
    gSurf.iClip = aR;

    iContentH = (y - (scrollArea.iTl.iY - iScroll)) + 2;
    if (iScroll + iViewH >= iContentH - 6)
        iCalibReadAll = ETrue;

    DrawScrollbar(aGc, scrollArea, iContentH, iScroll);

    if (iCalibReadAll)
        {
        FillSmoothRR(aGc, btnR, RgbHex(Th().iSelBg), 255, RgbHex(Th().iSelBrd), 245, 6);
        DrawUniformDot(aGc, btnR.iTl.iX + 12, btnR.iTl.iY + btnH / 2, COL_GREEN);
        PutTextEllip(aGc, fn, TRect(btnR.iTl.iX + 22, btnR.iTl.iY, btnR.iBr.iX - 6, btnR.iBr.iY),
                     Tr(S_CAL_BTN_GO), RgbHex(Th().iSelTxt), CGraphicsContext::ELeft);
        }
    else
        {
        FillSmoothRR(aGc, btnR, RgbHex(Th().iCanvasTop), 255, RgbHex(Th().iRightBrd), 235, 6);
        DrawUniformDot(aGc, btnR.iTl.iX + 12, btnR.iTl.iY + btnH / 2, COL_AMBER);
        PutTextEllip(aGc, fs, TRect(btnR.iTl.iX + 22, btnR.iTl.iY, btnR.iBr.iX - 6, btnR.iBr.iY),
                     Tr(S_CAL_BTN_LOCK), COL_SUB, CGraphicsContext::ELeft);
        }

    const TBool hasToast = (iToast.Length() > 0);
    const TPtrC hdrTitle = Tr((gCalibDone == 0) ? S_CAL_TITLE : S_CAL_RE_TITLE);
    const TPtrC hdrRight = hasToast ? TPtrC(iToast) : Tr(S_CAL_AUTO_SUB);
    DrawHeader(aGc, aR, hdrTitle, hdrRight, hasToast);
    DrawSoftkeys(aGc, aR, Tr(iCalibReadAll ? S_SK_START : S_SK_SCROLL), Tr(S_SK_BACK), iContentH > iViewH);
    }

// ---------- TAB DO LAI MUC ON DINH — DANG DO XUNG TRUC TIEP ----------
void CE72OcMainView::DrawCalibrating(CBitmapContext& aGc, const TRect& aR) const
    {
    const CFont* fn = gFn;
    const CFont* fs = gFs;
    const TInt y0 = aR.iTl.iY + HeaderHeight();
    const TInt yBot = aR.iBr.iY - SoftkeyHeight();

    const TRect body(aR.iTl.iX + 7, y0 + 5, aR.iBr.iX - 7, yBot - 5);
    TRect gaugeBox, rightBox;
    ComputeLayoutBoxes(body, gaugeBox, rightBox);

    const TInt pct = (iCalTotal > 0) ? ((iCalStep * 100) / iCalTotal) : 10;

    iTmpA.Format(_L("%d"), iCalTestingMhz);
    if (iCalTestingK < 0)
        {
        iTmpB.Copy(Tr(S_CAL_TRY_FMT));
        iTmpC.Copy(_L("RAM"));
        }
    else if (iCalTestingK == 0)
        {
        iTmpB.Copy(Tr(S_CAL_MEAS_STK));
        iTmpC.Zero();
        }
    else
        {
        iTmpB.Copy(Tr(S_CAL_TRY_FMT));
        iTmpC.Format(_L("K=%d"), iCalTestingK);
        }

    iTmpD.Copy(Tr(S_CAL_PROG_FMT));
    TBuf<16> pctBuf;
    pctBuf.Format(_L(" %d%%"), pct);
    iTmpD.Append(pctBuf);

    TBuf<48> footBest;
    footBest.Copy(Tr(S_CAL_BEST_FMT));
    pctBuf.Format(_L(": %d MHz"), iCalBestPassMhz);
    footBest.Append(pctBuf);

    const TInt gK = (iCalTestingK > 0) ? iCalTestingK : gDefK;
    if (gLayout == 1)
        DrawTopStripL4(aGc, gaugeBox, iTmpA, iTmpB, iTmpC, EToneAmber, iTmpD, footBest, EToneGreen, gK);
    else
        DrawGaugePanel(aGc, gaugeBox, iTmpA, iTmpB, iTmpC, EToneAmber, iTmpD, footBest, EToneGreen, gK);

    FillSmoothRR(aGc, rightBox, RgbHex(Th().iRightCard), 255, RgbHex(Th().iRightBrd), 245, 8);
    const TRect inner(rightBox.iTl.iX + 3, rightBox.iTl.iY + 3, rightBox.iBr.iX - 3, rightBox.iBr.iY - 3);
    const TInt targetRows = (gLayout == 1) ? 4 : 5;
    TInt rowH = inner.Height() / targetRows;
    if (rowH < fn->HeightInPixels() + 7) rowH = fn->HeightInPixels() + 7;
    const TInt visRows = (inner.Height() / rowH > 0) ? (inner.Height() / rowH) : 3;
    const TInt startIdx = (iCalHistCount > visRows) ? (iCalHistCount - visRows) : 0;

    gSurf.iClip = inner;
    aGc.SetClippingRect(inner);
    for (TInt v = 0; v < visRows && (startIdx + v) < iCalHistCount; ++v)
        {
        const TInt idx = startIdx + v;
        const TBool isCur = (idx == iCalHistCount - 1);
        const TInt ry = inner.iTl.iY + v * rowH;
        const TRect row(inner.iTl.iX, ry, inner.iBr.iX, ry + rowH);

        if (isCur)
            FillSmoothRR(aGc, row, RgbHex(Th().iSelBg), 255, RgbHex(Th().iSelBrd), 245, 6);
        else if (v < visRows - 1 && idx + 1 < iCalHistCount)
            FillRect(aGc, TRect(row.iTl.iX + 6, row.iBr.iY - 1, row.iBr.iX - 6, row.iBr.iY), RgbHex(Th().iLine));

        DrawUniformDot(aGc, row.iTl.iX + 11, ry + rowH / 2, isCur ? COL_AMBER : COL_GREEN);

        TBuf<28> lbl;
        if (iCalHistK[idx] < 0) lbl.Format(_L("RAM %d MHz"), iCalHistMhz[idx]);
        else lbl.Format(_L("%d MHz"), iCalHistMhz[idx]);
        const TInt rRes = DrawRightValue(aGc, fs, row, Tr(isCur ? S_CAL_TRY_FMT : S_CAL_PASS),
                                         isCur ? EToneAmber : EToneGreen, isCur);
        PutTextEllip(aGc, fn, TRect(row.iTl.iX + 22, ry, row.iBr.iX - rRes, ry + rowH),
                     lbl, isCur ? RgbHex(Th().iSelTxt) : COL_TEXT, CGraphicsContext::ELeft);
        }
    aGc.CancelClippingRect();
    gSurf.iClip = aR;

    TBuf<40> stepRight;
    stepRight.Copy(Tr(S_CAL_STEP_FMT));
    pctBuf.Format(_L(" %d / %d"), iCalStep, iCalTotal);
    stepRight.Append(pctBuf);

    DrawHeader(aGc, aR, Tr(S_CAL_RUN_H), stepRight, EFalse);
    DrawSoftkeys(aGc, aR, Tr(S_CAL_WAIT_N), TPtrC(), EFalse);
    }

// ---------- MAN HINH CHINH (HO TRO CA 3 BO CUC L5 / L4 / L1 + LOP NEN CHO CAI DAT TRONG SUOT!) ----------
void CE72OcMainView::DrawMain(CBitmapContext& aGc, const TRect& aR, TBool aOverlayActive) const
    {
    const CFont* fn = gFn;
    const CFont* fs = gFs;
    const TInt y0 = aR.iTl.iY + HeaderHeight();
    const TInt yBot = aR.iBr.iY - SoftkeyHeight();

    const TRect body(aR.iTl.iX + 7, y0 + 5, aR.iBr.iX - 7, yBot - 5);
    TRect gaugeBox, rightBox;
    ComputeLayoutBoxes(body, gaugeBox, rightBox);

    const TInt curMhz = iLive.iActive ? iLive.iMhz : iLive.iStockMhz;
    const TInt curK   = iLive.iActive ? iLive.iK : 0;
    iTmpA.Format(_L("%d"), curMhz);

    TBuf<24> subL, subR;
    TInt subTone = EToneGreen;
    if (!iLive.iSupported)
        {
        subL.Copy(Tr(S_ST_UNSUP));
        subTone = EToneRed;
        }
    else if (iLive.iActive)
        {
        subL.Copy(_L("MHz"));
        subR.Format(_L("+%d%%"), PctOf(iLive.iK));
        subTone = IsHighRestartRisk(iLive.iK) ? EToneRed : EToneGreen;
        }
    else
        {
        subL.Copy(_L("MHz"));
        subR.Copy(Tr(S_STOCK));
        subTone = EToneBlue;
        }

    iTmpD.Copy(Tr(S_STOCK));
    iTmpC.Format(_L(" %d MHz"), iLive.iStockMhz);
    iTmpD.Append(iTmpC);

    TPtrC footNote;
    TInt footTone = EToneBlue;
    const TInt noteSel = aOverlayActive ? 0 : iSelMain;
    switch (noteSel)
        {
        case 0:
            footNote.Set(Tr((gDefK == StableK()) ? S_MN_N0 : (IsMaxStableThreshold(gDefK) ? S_MN_N0L : S_MN_N0D)));
            footTone = IsHighRestartRisk(gDefK) ? EToneRed : EToneGreen;
            break;
        case 1: footNote.Set(Tr(S_MN_N1)); footTone = EToneBlue; break;
        case 2: footNote.Set(Tr(S_MN_N2)); footTone = EToneAmber; break;
        case 3:
            if (iLive.iActive && iLive.iK >= 47)
                {
                footNote.Set(Tr(S_A_DVFS_LOCK2X));
                footTone = EToneGreen;
                }
            else
                {
                footNote.Set(Tr(gKeepDvfsMax ? S_MS_DVFS_ON : S_MS_DVFS_OFF));
                footTone = gKeepDvfsMax ? EToneGreen : EToneBlue;
                }
            break;
        case 4: footNote.Set(Tr(S_MN_N4)); footTone = EToneBlue; break;
        case 5: footNote.Set(Tr(S_MN_N5)); footTone = EToneBlue; break;
        case 6: footNote.Set(Tr(S_MN_N6)); footTone = EToneBlue; break;
        case 7: footNote.Set(Tr(S_MN_N7)); footTone = EToneBlue; break;
        default: footNote.Set(Tr(S_MN_N8)); footTone = EToneBlue; break;
        }

    if (gLayout == 1)
        DrawTopStripL4(aGc, gaugeBox, iTmpA, subL, subR, subTone, iTmpD, footNote, footTone, curK);
    else
        DrawGaugePanel(aGc, gaugeBox, iTmpA, subL, subR, subTone, iTmpD, footNote, footTone, curK);

    // Khung danh sach ben phai (hoac rong 100% duoi day khi L4)
    FillSmoothRR(aGc, rightBox, RgbHex(Th().iRightCard), 255, RgbHex(Th().iRightBrd), 245, 8);
    const TRect listInner(rightBox.iTl.iX + 3, rightBox.iTl.iY + 3, rightBox.iBr.iX - 3, rightBox.iBr.iY - 3);

    const TInt targetVis = (gLayout == 1) ? 4 : 5;
    TInt rowH = listInner.Height() / targetVis;
    if (rowH < fn->HeightInPixels() + 8) rowH = fn->HeightInPixels() + 8;
    iViewH = listInner.Height();
    iContentH = KMainItems * rowH;

    // Khi dang xem truoc trong suot tu Cai dat, giu danh sach o dau (1..5) de nhin ro day du nhat!
    const TInt dispSel = aOverlayActive ? 0 : iSelMain;
    const TInt savedScroll = iScroll;
    if (aOverlayActive) iScroll = 0;
    else const_cast<CE72OcMainView*>(this)->EnsureRowVisible(iSelMain, rowH, rowH, iViewH);

    gSurf.iClip = listInner;
    aGc.SetClippingRect(listInner);
    const TInt rowRight = (iContentH > iViewH) ? (listInner.iBr.iX - 5) : listInner.iBr.iX;

    static const TInt KMenuTitleIds[KMainItems] =
        {
        S_M_QUICK, S_M_CLOCK, S_M_RESET, S_M_DVFS, S_M_CALIB, S_M_LANG, S_M_GUIDE, S_M_ABOUT, S_M_DEV
        };

    for (TInt i = 0; i < KMainItems; ++i)
        {
        const TInt ys = listInner.iTl.iY + i * rowH - iScroll;
        if (ys + rowH <= listInner.iTl.iY || ys >= listInner.iBr.iY) continue;
        const TRect row(listInner.iTl.iX, ys, rowRight, ys + rowH);
        const TBool sel = (i == dispSel);

        if (sel)
            FillSmoothRR(aGc, row, RgbHex(Th().iSelBg), 255, RgbHex(Th().iSelBrd), 245, 6);
        else if (i < KMainItems - 1 && (i + 1) != dispSel)
            FillRect(aGc, TRect(row.iTl.iX + 6, row.iBr.iY - 1, row.iBr.iX - 6, row.iBr.iY), RgbHex(Th().iLine));

        DrawSquareSttBadge(aGc, fs, row.iTl.iX + 6, ys, rowH, i + 1, sel);

        TBuf<16> rVal;
        TInt rTone = EToneNone;
        if (i == 0) { rVal.Format(_L("%d"), MhzOf(gDefK)); rTone = EToneGreen; }
        else if (i == 1) { rVal.Format(_L("K=%d"), iLive.iActive ? iLive.iK : gDefK); rTone = EToneBlue; }
        else if (i == 2) { rVal.Format(_L("%d"), iLive.iStockMhz); rTone = EToneAmber; }
        else if (i == 3)
            {
            rVal.Copy(Tr(gKeepDvfsMax ? S_R_VAL_ON : S_R_VAL_AUTO));
            rTone = gKeepDvfsMax ? EToneGreen : EToneBlue;
            }

        const TInt rRes = DrawRightValue(aGc, fs, row, rVal, rTone, sel);
        PutTextMarquee(aGc, fn, TRect(row.iTl.iX + 29, ys, row.iBr.iX - ((rRes > 0) ? rRes : 6), ys + rowH),
                       Tr(KMenuTitleIds[i]), sel ? RgbHex(Th().iSelTxt) : COL_TEXT, sel && !aOverlayActive, listInner);
        }
    aGc.CancelClippingRect();
    gSurf.iClip = aR;
    DrawScrollbar(aGc, listInner, iContentH, iScroll);
    if (aOverlayActive) iScroll = savedScroll;

    if (!aOverlayActive)
        {
        const TBool hasToast = (iToast.Length() > 0);
        if (hasToast)
            {
            iTmpA.Copy(iToast);
            }
        else
            {
            iTmpA.Copy(Tr(S_ITEM_WORD));
            iTmpC.Format(_L(" %d / %d"), iSelMain + 1, (TInt)KMainItems);
            iTmpA.Append(iTmpC);
            }
        const TBool dvfsLocked = (iSelMain == 3 && iLive.iActive && iLive.iK >= 47);
        const TPtrC skLeft = (iSelMain == 3) ? (dvfsLocked ? TPtrC() : Tr(S_SK_TOGGLE)) : Tr(S_SK_SELECT);
        DrawHeader(aGc, aR, Tr(S_APPNAME), iTmpA, hasToast);
        DrawSoftkeys(aGc, aR, skLeft, Tr(S_SK_EXIT), ETrue);
        }
    else
        {
        iTmpA.Format(_L("%S | C%d"), &Tr(S_LY_S0 + gLayout), gTheme + 1);
        DrawHeader(aGc, aR, Tr(S_APPNAME), iTmpA, EFalse);
        }
    }

// ---------- CAI DAT GIAO DIEN HIEN NOI TRONG SUOT TREN GIAO DIEN THAT (VUA DOI VUA XEM!) ----------
void CE72OcMainView::DrawSettingsOverlay(CBitmapContext& aGc, const TRect& aR) const
    {
    // 1. Ve TOAN BO giao dien Menu chinh THAT o phia sau theo bo cuc / mau / co chu / in dam / ngon ngu dang chon!
    DrawMain(aGc, aR, ETrue);

    const CFont* fn = gFn;
    const CFont* fs = gFs;
    const TInt yBot = aR.iBr.iY - SoftkeyHeight();

    // 2. Ve bang dieu khien noi TRONG SUOT o phan duoi de vung Dong ho + Menu phia tren hien ro 100%!
    TInt dockH = fs->HeightInPixels() + fn->HeightInPixels() + 44;
    if (dockH < 72) dockH = 72;
    if (dockH > 88) dockH = 88;
    const TRect dock(aR.iTl.iX + 8, yBot - 4 - dockH, aR.iBr.iX - 8, yBot - 4);

    // Nen kinh trong suot (alpha ~220/255) de thay ro giao dien that ben duoi ma chu tren kinh van sac net!
    const TRgb glassBg = Th().iIsDark ? RgbHex(0x0B1324u) : RgbHex(0xFFFFFFu);
    FillSmoothRR(aGc, dock, glassBg, 222, RgbHex(Th().iSelBrd), 248, 9);
    // Vien sang mong o mep tren tao hieu ung kinh noi
    BlendRect(aGc, TRect(dock.iTl.iX + 8, dock.iTl.iY + 1, dock.iBr.iX - 8, dock.iTl.iY + 2),
              COL_WHITE, Th().iIsDark ? 36 : 110);

    TRect prevClip = gSurf.iClip;
    gSurf.iClip = dock;
    aGc.SetClippingRect(dock);

    // Dong 1: Ten muc dang chon (1/5 .. 5/5) + goi y phim bam gon dep khong cat chu
    const TInt h1 = fs->HeightInPixels() + 5;
    const TRect rTop(dock.iTl.iX + 8, dock.iTl.iY + 3, dock.iBr.iX - 8, dock.iTl.iY + 3 + h1);
    static const TInt KSetNameIds[KSetItems] = { S_LY_LBL, S_THEME, S_FONT, S_FONT_BOLD, S_DISP_LANG, S_PN_LBL };

    TBuf<12> idxBuf;
    idxBuf.Format(_L("%d / %d"), iSelSet + 1, (TInt)KSetItems);
    const TInt leftTopW = MeasureSep2Width(fs, idxBuf, Tr(KSetNameIds[iSelSet]), 4) + 6;
    DrawSep2Text(aGc, fs, TRect(rTop.iTl.iX, rTop.iTl.iY, rTop.iTl.iX + leftTopW, rTop.iBr.iY),
                 idxBuf, RgbHex(Th().iAccent), Tr(KSetNameIds[iSelSet]), COL_TEXT,
                 RgbHex(Th().iSep1), CGraphicsContext::ELeft, 4);
    PutTextEllip(aGc, fs, TRect(rTop.iTl.iX + leftTopW + 2, rTop.iTl.iY, rTop.iBr.iX, rTop.iBr.iY),
                 Tr(S_SET_KEYS_H), COL_SUB, CGraphicsContext::ERight);

    // Dong 2: O chon gia tri co mui ten Trai / Phai (trong suot nhe + vien sang)
    const TInt h2 = fn->HeightInPixels() + 10;
    const TInt y2 = rTop.iBr.iY + 2;
    const TRect valBox(dock.iTl.iX + 7, y2, dock.iBr.iX - 7, y2 + h2);
    FillSmoothRR(aGc, valBox, RgbHex(Th().iSelBg), 224, RgbHex(Th().iSelBrd), 240, 6);

    const TInt cy2 = y2 + h2 / 2;
    const TInt lxChev = valBox.iTl.iX + 11;
    const TInt rxChev = valBox.iBr.iX - 11;
    const TRgb chCol = RgbHex(Th().iSelTxt);
    DrawAaSegment(aGc, (lxChev + 3) * 8, (cy2 - 4) * 8, (lxChev - 2) * 8, cy2 * 8, 7, chCol, 255);
    DrawAaSegment(aGc, (lxChev - 2) * 8, cy2 * 8, (lxChev + 3) * 8, (cy2 + 4) * 8, 7, chCol, 255);
    DrawAaSegment(aGc, (rxChev - 3) * 8, (cy2 - 4) * 8, (rxChev + 2) * 8, cy2 * 8, 7, chCol, 255);
    DrawAaSegment(aGc, (rxChev + 2) * 8, cy2 * 8, (rxChev - 3) * 8, (cy2 + 4) * 8, 7, chCol, 255);

    const TRect valTextR(valBox.iTl.iX + 22, y2, valBox.iBr.iX - 22, y2 + h2);
    if (iSelSet == 0)
        {
        PutTextEllip(aGc, fn, valTextR, Tr(S_LY0 + gLayout), chCol, CGraphicsContext::ECenter);
        }
    else if (iSelSet == 1)
        {
        TBuf<10> cid;
        cid.Format(_L("C%d"), gTheme + 1);
        DrawSep2Text(aGc, fn, valTextR, cid, RgbHex(Th().iAccent), Tr(S_TH0 + gTheme), chCol,
                     RgbHex(Th().iSep1), CGraphicsContext::ECenter, 5);
        }
    else if (iSelSet == 2)
        {
        TBuf<10> fnum;
        fnum.Format(_L("%d"), FontNumber());
        DrawSep2Text(aGc, fn, valTextR, Tr(S_FONT), chCol, fnum, RgbHex(Th().iAccent),
                     RgbHex(Th().iSep1), CGraphicsContext::ECenter, 6);
        }
    else if (iSelSet == 3)
        {
        DrawSep2Text(aGc, fn, valTextR, Tr(S_FONT_BOLD), chCol,
                     Tr(gFontBold ? S_R_VAL_ON : S_R_VAL_AUTO),
                     gFontBold ? COL_GREEN : COL_AMBER,
                     RgbHex(Th().iSep2), CGraphicsContext::ECenter, 6);
        }
    else if (iSelSet == 5)
        {
        PutTextEllip(aGc, fn, valTextR, Tr(gPanelFix ? S_PN_ON : S_PN_OFF), gPanelFix ? COL_GREEN : COL_AMBER, CGraphicsContext::ECenter);
        }
    else
        {
        PutTextEllip(aGc, fn, valTextR, Tr(S_LN0 + gLang), chCol, CGraphicsContext::ECenter);
        }

    // Dong 3: Dai chi bao truc quan (3 bo cuc / 12 o mau / 9 co chu so / Bat-Tat / 3 ngon ngu)
    const TRect stripR(dock.iTl.iX + 7, valBox.iBr.iY + 4, dock.iBr.iX - 7, dock.iBr.iY - 4);
    const TInt swCy = (stripR.iTl.iY + stripR.iBr.iY) / 2;

    if (iSelSet == 0)
        {
        const TInt cw = stripR.Width() / 3;
        for (TInt i = 0; i < 3; ++i)
            {
            const TRect cr(stripR.iTl.iX + i * cw + 2, stripR.iTl.iY, stripR.iTl.iX + (i + 1) * cw - 2, stripR.iBr.iY);
            const TBool act = (i == gLayout);
            FillSmoothRR(aGc, cr, act ? RgbHex(Th().iAccent) : RgbHex(Th().iCanvasTop), act ? 245 : 195,
                         act ? RgbHex(Th().iAccent) : RgbHex(Th().iRightBrd), 220, 5);
            PutTextEllip(aGc, fs, cr, Tr(S_LY_S0 + i),
                         act ? (Th().iIsDark ? COL_NAVY : COL_WHITE) : COL_SUB, CGraphicsContext::ECenter);
            }
        }
    else if (iSelSet == 1)
        {
        FillSmoothRR(aGc, stripR, RgbHex(Th().iCanvasTop), 190, RgbHex(Th().iLine), 210, 5);
        const TInt stepX = stripR.Width() / KThemeCount;
        const TInt leftOff = stripR.iTl.iX + (stripR.Width() - stepX * KThemeCount) / 2;
        for (TInt i = 0; i < KThemeCount; ++i)
            {
            const TInt scx = leftOff + stepX / 2 + i * stepX;
            const TRgb swBg  = RgbHex(KB3Themes[i].iSwatchBg);
            const TRgb swAcc = RgbHex(KB3Themes[i].iSwatchAcc);
            if (i == gTheme)
                DrawAaDiscRing(aGc, scx, swCy, 56, 42, RgbHex(Th().iAccent), 255);
            DrawAaDiscRing(aGc, scx, swCy, 36, 0, swBg, 255);
            DrawAaDiscRing(aGc, scx, swCy, 38, 28, swAcc, 240);
            if (i == gTheme)
                DrawAaDiscRing(aGc, scx, swCy, 15, 0, swAcc, 255);
            }
        }
    else if (iSelSet == 2)
        {
        const TInt cw = stripR.Width() / KFontCount;
        const TInt leftOff = stripR.iTl.iX + (stripR.Width() - cw * KFontCount) / 2;
        for (TInt i = 0; i < KFontCount; ++i)
            {
            const TRect cr(leftOff + i * cw + 1, stripR.iTl.iY, leftOff + (i + 1) * cw - 1, stripR.iBr.iY);
            const TBool act = (i == gFontLvl);
            FillSmoothRR(aGc, cr, act ? RgbHex(Th().iAccent) : RgbHex(Th().iCanvasTop), act ? 245 : 190,
                         act ? RgbHex(Th().iAccent) : RgbHex(Th().iLine), 210, 4);
            TBuf<4> nb;
            nb.Format(_L("%d"), 10 + i);
            PutText(aGc, fs, cr, nb, act ? (Th().iIsDark ? COL_NAVY : COL_WHITE) : COL_SUB, CGraphicsContext::ECenter, 0);
            }
        }
    else if (iSelSet == 3 || iSelSet == 5)
        {
        const TInt cw = stripR.Width() / 2;
        for (TInt i = 0; i < 2; ++i)
            {
            const TBool isOnChip = (i == 1);
            const TBool act = (isOnChip == ((iSelSet == 5) ? gPanelFix : gFontBold));
            const TRect cr(stripR.iTl.iX + i * cw + 3, stripR.iTl.iY, stripR.iTl.iX + (i + 1) * cw - 3, stripR.iBr.iY);
            FillSmoothRR(aGc, cr, act ? RgbHex(Th().iAccent) : RgbHex(Th().iCanvasTop), act ? 245 : 195,
                         act ? RgbHex(Th().iAccent) : RgbHex(Th().iRightBrd), 220, 5);
            PutTextEllip(aGc, fs, cr, Tr(isOnChip ? S_R_VAL_ON : S_R_VAL_AUTO),
                         act ? (Th().iIsDark ? COL_NAVY : COL_WHITE) : COL_SUB, CGraphicsContext::ECenter);
            }
        }
    else
        {
        const TInt cw = stripR.Width() / 3;
        for (TInt i = 0; i < 3; ++i)
            {
            const TBool act = (i == gLang);
            const TRect cr(stripR.iTl.iX + i * cw + 2, stripR.iTl.iY, stripR.iTl.iX + (i + 1) * cw - 2, stripR.iBr.iY);
            FillSmoothRR(aGc, cr, act ? RgbHex(Th().iAccent) : RgbHex(Th().iCanvasTop), act ? 245 : 195,
                         act ? RgbHex(Th().iAccent) : RgbHex(Th().iRightBrd), 220, 5);
            PutTextEllip(aGc, fs, cr, Tr(S_LN0 + i),
                         act ? (Th().iIsDark ? COL_NAVY : COL_WHITE) : COL_SUB, CGraphicsContext::ECenter);
            }
        }

    aGc.CancelClippingRect();
    gSurf.iClip = prevClip;

    DrawSoftkeys(aGc, aR, Tr(S_SK_CHANGE), Tr(S_SK_BACK), EFalse);
    }

// ---------- TAB CHON MUC XUNG (GHI K=XX, CHAM TRON DONG DEU, KHONG RAM) ----------
void CE72OcMainView::DrawClock(CBitmapContext& aGc, const TRect& aR) const
    {
    const CFont* fn = gFn;
    const CFont* fs = gFs;
    const TInt y0 = aR.iTl.iY + HeaderHeight();
    const TInt yBot = aR.iBr.iY - SoftkeyHeight();

    const TRect body(aR.iTl.iX + 7, y0 + 5, aR.iBr.iX - 7, yBot - 5);
    TRect gaugeBox, rightBox;
    ComputeLayoutBoxes(body, gaugeBox, rightBox);

    const TClockItem& selIt = iClockItems[iSelClock];
    if (selIt.iKind == EClkCustomInput)
        {
        const TInt refK = (iLive.iActive && iLive.iK > 0) ? iLive.iK : gDefK;
        iTmpA.Format(_L("%d"), MhzOf(refK));
        if (gLayout == 1)
            DrawTopStripL4(aGc, gaugeBox, iTmpA, _L("K=1 \x2013 K=65"), TPtrC(), EToneBlue,
                           Tr(S_CLK_CUSTOM_SUB), Tr(S_CLK_CUSTOM), EToneBlue, refK);
        else
            DrawGaugePanel(aGc, gaugeBox, iTmpA, _L("K=1 \x2013 K=65"), TPtrC(), EToneBlue,
                           Tr(S_CLK_CUSTOM_SUB), Tr(S_CLK_CUSTOM), EToneBlue, refK);
        }
    else if (selIt.iKind == EClkResetStock)
        {
        iTmpA.Format(_L("%d"), iLive.iStockMhz);
        if (gLayout == 1)
            DrawTopStripL4(aGc, gaugeBox, iTmpA, _L("MHz"), TPtrC(), EToneAmber,
                           Tr(S_CLK_RESET_SUB), Tr(S_CLK_RESET_FMT), EToneAmber, 0);
        else
            DrawGaugePanel(aGc, gaugeBox, iTmpA, _L("MHz"), TPtrC(), EToneAmber,
                           Tr(S_CLK_RESET_SUB), Tr(S_CLK_RESET_FMT), EToneAmber, 0);
        }
    else
        {
        const TInt k = selIt.iK;
        const TBool risky = IsHighRestartRisk(k);
        iTmpA.Format(_L("%d"), MhzOf(k));
        TBuf<12> kLbl;
        kLbl.Format(_L("K=%d"), k);

        iTmpD.Copy(Tr(S_GAIN));
        iTmpC.Format(_L(" +%d%%\n"), PctOf(k));
        iTmpD.Append(iTmpC);
        iTmpD.Append(Tr(S_STOCK));
        iTmpC.Format(_L(" %d MHz"), iLive.iStockMhz);
        iTmpD.Append(iTmpC);

        const TInt noteTone = risky ? EToneRed : ((k == StableK() || IsMaxStableThreshold(k)) ? EToneGreen : EToneBlue);
        const TInt subTone  = risky ? EToneRed : EToneGreen;
        if (gLayout == 1)
            DrawTopStripL4(aGc, gaugeBox, iTmpA, _L("MHz"), kLbl, subTone, iTmpD,
                           Tr(LevelTagId(k, selIt.iIsCustom)), noteTone, k);
        else
            DrawGaugePanel(aGc, gaugeBox, iTmpA, _L("MHz"), kLbl, subTone, iTmpD,
                           Tr(LevelTagId(k, selIt.iIsCustom)), noteTone, k);
        }

    FillSmoothRR(aGc, rightBox, RgbHex(Th().iRightCard), 255, RgbHex(Th().iRightBrd), 245, 8);
    const TRect listInner(rightBox.iTl.iX + 3, rightBox.iTl.iY + 3, rightBox.iBr.iX - 3, rightBox.iBr.iY - 3);

    const TInt targetVis = (gLayout == 1) ? 4 : 5;
    TInt rowH = listInner.Height() / targetVis;
    if (rowH < fn->HeightInPixels() + 8) rowH = fn->HeightInPixels() + 8;
    iViewH = listInner.Height();
    iContentH = iClockCount * rowH;
    const_cast<CE72OcMainView*>(this)->EnsureRowVisible(iSelClock, rowH, rowH, iViewH);

    gSurf.iClip = listInner;
    aGc.SetClippingRect(listInner);
    const TInt rowRight = (iContentH > iViewH) ? (listInner.iBr.iX - 5) : listInner.iBr.iX;

    for (TInt i = 0; i < iClockCount; ++i)
        {
        const TInt ys = listInner.iTl.iY + i * rowH - iScroll;
        if (ys + rowH <= listInner.iTl.iY || ys >= listInner.iBr.iY) continue;
        const TRect row(listInner.iTl.iX, ys, rowRight, ys + rowH);
        const TBool sel = (i == iSelClock);
        const TClockItem& it = iClockItems[i];
        const TBool warnRow = (it.iKind == EClkLevel && IsHighRestartRisk(it.iK));

        if (sel)
            {
            FillSmoothRR(aGc, row, RgbHex(warnRow ? Th().iBgRed : Th().iSelBg), 255,
                         RgbHex(warnRow ? Th().iBrdRed : Th().iSelBrd), 245, 6);
            }
        else if (i < iClockCount - 1 && (i + 1) != iSelClock)
            {
            FillRect(aGc, TRect(row.iTl.iX + 6, row.iBr.iY - 1, row.iBr.iX - 6, row.iBr.iY), RgbHex(Th().iLine));
            }

        const TInt dotCx = row.iTl.iX + 11;
        const TInt dotCy = ys + rowH / 2;

        if (it.iKind == EClkCustomInput)
            {
            DrawUniformDot(aGc, dotCx, dotCy, COL_BLUE);
            const TInt rRes = DrawRightValue(aGc, fs, row, _L("1 \x2013 65"), EToneBlue, sel);
            PutTextMarquee(aGc, fn, TRect(row.iTl.iX + 22, ys, row.iBr.iX - rRes, ys + rowH),
                           Tr(S_CLK_CUSTOM), sel ? RgbHex(Th().iSelTxt) : COL_TEXT, sel, listInner);
            }
        else if (it.iKind == EClkResetStock)
            {
            DrawUniformDot(aGc, dotCx, dotCy, COL_AMBER);
            TBuf<12> rStk;
            rStk.Format(_L("%d"), iLive.iStockMhz);
            const TInt rRes = DrawRightValue(aGc, fs, row, rStk, EToneAmber, sel);
            PutTextMarquee(aGc, fn, TRect(row.iTl.iX + 22, ys, row.iBr.iX - rRes, ys + rowH),
                           Tr(S_CLK_RESET_FMT), sel ? RgbHex(Th().iSelTxt) : COL_TEXT, sel, listInner);
            }
        else
            {
            const TInt k = it.iK;
            const TBool isOpt = (k == gDefK);
            const TRgb dotCol = warnRow ? COL_RED : COL_GREEN;
            DrawUniformDot(aGc, dotCx, dotCy, dotCol);

            TBuf<20> rTag;
            TInt rTone = EToneNone;
            if (isOpt)
                {
                rTag.Copy(Tr(S_DEFAULT));
                rTone = warnRow ? EToneRed : EToneGreen;
                }
            else if (k == StableK() || IsMaxStableThreshold(k))
                {
                rTag.Copy(Tr((k == StableK()) ? S_ROW_STABLE : S_ROW_LIMIT));
                rTone = EToneGreen;
                }
            else
                {
                rTag.Format(_L("K=%d"), k);
                if (warnRow) rTone = EToneRed;
                else if (IsMaxStableThreshold(k) || (iLive.iActive && iLive.iK == k)) rTone = EToneGreen;
                }

            TBuf<24> mhzLbl;
            mhzLbl.Format((k == 62) ? _L("%d MHz+") : _L("%d MHz"), MhzOf(k));
            const TInt rRes = DrawRightValue(aGc, fs, row, rTag, rTone, sel);
            const TRgb lCol = warnRow ? COL_RED : (sel ? RgbHex(Th().iSelTxt) : COL_TEXT);
            PutTextMarquee(aGc, fn, TRect(row.iTl.iX + 22, ys, row.iBr.iX - rRes, ys + rowH),
                           mhzLbl, lCol, sel, listInner);
            }
        }
    aGc.CancelClippingRect();
    gSurf.iClip = aR;
    DrawScrollbar(aGc, listInner, iContentH, iScroll);

    const TBool hasToast = (iToast.Length() > 0);
    if (hasToast)
        {
        iTmpA.Copy(iToast);
        }
    else
        {
        iTmpA.Copy(Tr(S_ACTIVE));
        iTmpC.Format(_L(" %d"), iLive.iActive ? iLive.iMhz : iLive.iStockMhz);
        iTmpA.Append(iTmpC);
        }

    DrawHeader(aGc, aR, Tr(S_M_CLOCK), iTmpA, hasToast);
    DrawSoftkeys(aGc, aR, Tr(S_SK_APPLY), Tr(S_SK_BACK), ETrue);
    }

// ---------- MAN HINH NHAP K TUY CHON (KHONG RAM, KHONG CHAM TRON, GHI K=XX) ----------
void CE72OcMainView::DrawCustomKScreen(CBitmapContext& aGc, const TRect& aR) const
    {
    const CFont* ft = gFt;
    const CFont* fn = gFn;
    const CFont* fs = gFs;
    const TInt k = iCustomVal;
    const TBool risky = IsHighRestartRisk(k);
    const TRgb lc = LevelCol(k);

    const TInt y0 = aR.iTl.iY + HeaderHeight();
    const TInt yBot = aR.iBr.iY - SoftkeyHeight();

    const TInt x = aR.iTl.iX + 8;
    const TInt rx = aR.iBr.iX - 8;
    const TInt w = rx - x;
    TInt y = y0 + 5;

    const TInt stepH = ft->HeightInPixels() + 12;
    const TRect stepBox(x, y, rx, y + stepH);
    FillSmoothRR(aGc, stepBox, RgbHex(Th().iSelBg), 255, RgbHex(Th().iSelBrd), 245, 7);

    const TInt cy = y + stepH / 2;
    const TInt lxChev = x + 17;
    const TInt rxChev = rx - 17;
    DrawAaSegment(aGc, (lxChev + 3) * 8, (cy - 5) * 8, (lxChev - 2) * 8, cy * 8, 8, RgbHex(Th().iSelTxt), 255);
    DrawAaSegment(aGc, (lxChev - 2) * 8, cy * 8, (lxChev + 3) * 8, (cy + 5) * 8, 8, RgbHex(Th().iSelTxt), 255);
    DrawAaSegment(aGc, (rxChev - 3) * 8, (cy - 5) * 8, (rxChev + 2) * 8, cy * 8, 8, RgbHex(Th().iSelTxt), 255);
    DrawAaSegment(aGc, (rxChev + 2) * 8, cy * 8, (rxChev - 3) * 8, (cy + 5) * 8, 8, RgbHex(Th().iSelTxt), 255);

    iTmpA.Format(_L("K=%d"), k);
    PutText(aGc, ft, TRect(x + 34, y, rx - 34, y + stepH), iTmpA, RgbHex(Th().iSelTxt), CGraphicsContext::ECenter, 0);
    y += stepH + 5;

    const TInt rowH = fn->HeightInPixels() + 6;
    const TInt tblH = rowH * 4 + 8;
    const TRect tblBox(x, y, rx, y + tblH);
    FillSmoothRR(aGc, tblBox, RgbHex(risky ? Th().iBgRed : Th().iRightCard), 255,
                 RgbHex(risky ? Th().iBrdRed : Th().iRightBrd), 245, 7);

    const TInt lx = x + 11;
    const TInt vx = x + (w * 42) / 100;
    const TInt vr = rx - 11;
    TInt ry = y + 4;

    PutTextEllip(aGc, fs, TRect(lx, ry, vx, ry + rowH), Tr(S_CK_CPU), COL_SUB, CGraphicsContext::ELeft);
    TBuf<16> mhzPart, pctPart;
    mhzPart.Format((k == 62) ? _L("%d MHz+") : _L("%d MHz"), MhzOf(k));
    pctPart.Format(_L("+%d%%"), PctOf(k));
    DrawSep2Text(aGc, fn, TRect(vx, ry, vr, ry + rowH), mhzPart, lc, pctPart, lc,
                 RgbHex(Th().iSep1), CGraphicsContext::ERight, 4);
    ry += rowH;
    FillRect(aGc, TRect(lx, ry, vr, ry + 1), RgbHex(Th().iLine));

    TOcTelemetry cTel;
    E72OcEngine::GetProfileTelemetry(k, cTel);
    PutTextEllip(aGc, fs, TRect(lx, ry, vx, ry + rowH), Tr(S_T_RAM), COL_SUB, CGraphicsContext::ELeft);
    if (cTel.iRamMhz > cTel.iStockRamMhz)
        iTmpB.Format(_L("%d \x2192 %d MHz"), cTel.iStockRamMhz, cTel.iRamMhz);
    else
        iTmpB.Format(_L("%d MHz"), cTel.iRamMhz);
    PutTextEllip(aGc, fn, TRect(vx, ry, vr, ry + rowH), iTmpB,
                 (cTel.iRamMhz > cTel.iStockRamMhz) ? COL_GREEN : COL_AMBER, CGraphicsContext::ERight);
    ry += rowH;
    FillRect(aGc, TRect(lx, ry, vr, ry + 1), RgbHex(Th().iLine));

    PutTextEllip(aGc, fs, TRect(lx, ry, vx, ry + rowH), Tr(S_CK_STATUS), COL_SUB, CGraphicsContext::ELeft);
    PutTextEllip(aGc, fs, TRect(vx, ry, vr, ry + rowH),
                 Tr(risky ? S_CK_ST_WARN : S_CK_ST_OK), risky ? COL_RED : COL_GREEN, CGraphicsContext::ERight);
    ry += rowH;
    FillRect(aGc, TRect(lx, ry, vr, ry + 1), RgbHex(Th().iLine));

    PutTextEllip(aGc, fs, TRect(lx, ry, vx, ry + rowH), Tr(S_TG_SAVED), COL_SUB, CGraphicsContext::ELeft);
    if (gCustomCount == 0)
        {
        iTmpB.Copy(Tr(S_CK_NONE));
        }
    else
        {
        iTmpB.Zero();
        for (TInt i = 0; i < gCustomCount && iTmpB.Length() < 48; ++i)
            {
            iTmpC.Format((i == 0) ? _L("K=%d") : _L(", K=%d"), gCustomK[i]);
            iTmpB.Append(iTmpC);
            }
        }
    PutTextEllip(aGc, fs, TRect(vx, ry, vr, ry + rowH), iTmpB, (gCustomCount > 0) ? COL_BLUE : COL_SUB, CGraphicsContext::ERight);
    y += tblH + 4;

    const TInt remH = yBot - y - 1;
    if (remH >= fs->HeightInPixels())
        {
        const TInt h1 = fs->HeightInPixels() + 2;
        PutTextEllip(aGc, fs, TRect(x, y, rx, y + h1), Tr(S_CK_H1), COL_BLUE, CGraphicsContext::ECenter);
        if (y + h1 * 2 <= yBot + 1)
            PutTextEllip(aGc, fs, TRect(x, y + h1, rx, y + h1 * 2), Tr(S_CK_H2), COL_SUB, CGraphicsContext::ECenter);
        }

    DrawHeader(aGc, aR, Tr(S_CK_TITLE), TPtrC(), EFalse);
    DrawSoftkeys(aGc, aR, Tr(S_SK_APPLY), Tr(S_SK_BACK), EFalse);
    }

// ---------- POPUP XAC NHAN (THANH N3 3 O PHAN VACH + CHAM TRON DONG DEU) ----------
void CE72OcMainView::DrawPopup(CBitmapContext& aGc, const TRect& aR) const
    {
    const CFont* fn = gFn;
    const CFont* fs = gFs;
    const TInt k = iPopK;
    const TBool highRisk = IsHighRestartRisk(k);

    BlendRect(aGc, aR, RgbHex(Th().iBackdrop), 140);

    TInt w = aR.Width() - 22;
    if (w > 276) w = 276;
    const TInt pad = 9;
    const TInt innerW = w - 2 * pad;
    const TInt optH = fn->HeightInPixels() + 9;
    const TRect none(0, 0, 0, 0);
    TInt warnH = 0;
    if (highRisk) warnH = WrapText(NULL, fs, Tr(S_A_RISK), 0, 0, innerW - 10, fs->HeightInPixels() + 2, COL_RED, none) + 8;

    const TInt hdrBarH = gFt->HeightInPixels() + 10;
    TInt h = pad + hdrBarH + 6 + (warnH > 0 ? warnH + 6 : 0) + iPopCount * optH + pad;
    if (h > aR.Height() - 8) h = aR.Height() - 8;

    const TRect box(aR.iTl.iX + (aR.Width() - w) / 2, aR.iTl.iY + (aR.Height() - h) / 2,
                    aR.iTl.iX + (aR.Width() - w) / 2 + w, aR.iTl.iY + (aR.Height() - h) / 2 + h);
    FillSmoothRR(aGc, box, RgbHex(Th().iPopupBg), 255,
                 RgbHex(highRisk ? Th().iBrdRed : Th().iSelBrd), 245, 8);

    gSurf.iClip = box;
    aGc.SetClippingRect(box);

    TInt y = box.iTl.iY + pad;
    TBuf<16> p1, p2, p3;
    p1.Format(_L("%d MHz"), MhzOf(k));
    p2.Format(_L("K=%d"), k);
    p3.Format(_L("+%d%%"), PctOf(k));
    const TRgb lc = LevelCol(k);
    y += DrawN3HeroBar(aGc, TRect(box.iTl.iX + pad, y, box.iBr.iX - pad, y + hdrBarH),
                       0, p1, lc, p2, COL_BLUE, p3, lc, EFalse) + 6;

    if (warnH > 0)
        {
        const TRect wb(box.iTl.iX + pad, y, box.iBr.iX - pad, y + warnH);
        FillSmoothRR(aGc, wb, RgbHex(Th().iBgRed), 250, RgbHex(Th().iBrdRed), 235, 5);
        WrapText(&aGc, fs, Tr(S_A_RISK), wb.iTl.iX + 5, y + 4, innerW - 10, fs->HeightInPixels() + 2, COL_RED, box);
        y += warnH + 6;
        }

    for (TInt i = 0; i < iPopCount; ++i)
        {
        const TRect o(box.iTl.iX + pad, y + i * optH, box.iBr.iX - pad, y + i * optH + optH - 2);
        const TBool sel = (i == iPopSel);
        const TInt act = iPopAct[i];
        if (sel)
            FillSmoothRR(aGc, o, RgbHex(Th().iSelBg), 255, RgbHex(Th().iSelBrd), 245, 6);
        else if (i < iPopCount - 1 && (i + 1) != iPopSel)
            FillRect(aGc, TRect(o.iTl.iX + 6, o.iBr.iY - 1, o.iBr.iX - 6, o.iBr.iY), RgbHex(Th().iLine));

        TInt sid = S_A_CANCEL;
        TRgb dotCol = COL_SUB;
        if (act == 0) { sid = S_A_APPLY; dotCol = COL_GREEN; }
        else if (act == 1) { sid = S_A_DEFAULT; dotCol = COL_BLUE; }
        else if (act == 2) { sid = S_A_DETAIL; dotCol = COL_BLUE; }
        else if (act == 3) { sid = S_A_DEL_K; dotCol = COL_RED; }

        DrawUniformDot(aGc, o.iTl.iX + 12, o.iTl.iY + o.Height() / 2, dotCol);
        PutTextEllip(aGc, fn, TRect(o.iTl.iX + 24, o.iTl.iY, o.iBr.iX - 8, o.iBr.iY),
                     Tr(sid), (act == 3) ? COL_RED : (sel ? RgbHex(Th().iSelTxt) : COL_TEXT), CGraphicsContext::ELeft);
        }
    aGc.CancelClippingRect();
    gSurf.iClip = aR;
    }

// ---------- MAN HINH DANH SACH HUONG DAN ----------
void CE72OcMainView::DrawGuide(CBitmapContext& aGc, const TRect& aR) const
    {
    const CFont* fn = gFn;
    const TInt y0 = aR.iTl.iY + HeaderHeight();
    const TInt yBot = aR.iBr.iY - SoftkeyHeight();

    const TRect body(aR.iTl.iX + 7, y0 + 5, aR.iBr.iX - 7, yBot - 5);
    TRect gaugeBox, rightBox;
    ComputeLayoutBoxes(body, gaugeBox, rightBox);

    const TInt curMhz = iLive.iActive ? iLive.iMhz : iLive.iStockMhz;
    const TInt curK   = iLive.iActive ? iLive.iK : 0;
    iTmpA.Format(_L("%d"), curMhz);
    iTmpB.Copy(Tr(S_STOCK));
    iTmpC.Format(_L(" %d MHz"), iLive.iStockMhz);
    iTmpB.Append(iTmpC);
    if (gLayout == 1)
        DrawTopStripL4(aGc, gaugeBox, iTmpA, _L("MHz"), TPtrC(), EToneGreen, iTmpB, Tr(S_MN_N6), EToneBlue, curK);
    else
        DrawGaugePanel(aGc, gaugeBox, iTmpA, _L("MHz"), TPtrC(), EToneGreen, iTmpB, Tr(S_MN_N6), EToneBlue, curK);

    FillSmoothRR(aGc, rightBox, RgbHex(Th().iRightCard), 255, RgbHex(Th().iRightBrd), 245, 8);
    const TRect view(rightBox.iTl.iX + 3, rightBox.iTl.iY + 3, rightBox.iBr.iX - 3, rightBox.iBr.iY - 3);

    TInt rowH = view.Height() / KTopics;
    if (rowH < fn->HeightInPixels() + 8) rowH = fn->HeightInPixels() + 8;
    iViewH = view.Height();
    iContentH = KTopics * rowH;
    const_cast<CE72OcMainView*>(this)->EnsureRowVisible(iSelGuide, rowH, rowH, iViewH);

    gSurf.iClip = view;
    aGc.SetClippingRect(view);
    for (TInt i = 0; i < KTopics; ++i)
        {
        const TInt ys = view.iTl.iY + i * rowH - iScroll;
        if (ys + rowH <= view.iTl.iY || ys >= view.iBr.iY) continue;
        const TRect row(view.iTl.iX, ys, view.iBr.iX, ys + rowH);
        const TBool sel = (i == iSelGuide);
        if (sel)
            FillSmoothRR(aGc, row, RgbHex(Th().iSelBg), 255, RgbHex(Th().iSelBrd), 245, 6);
        else if (i < KTopics - 1 && (i + 1) != iSelGuide)
            FillRect(aGc, TRect(row.iTl.iX + 6, row.iBr.iY - 1, row.iBr.iX - 6, row.iBr.iY), RgbHex(Th().iLine));

        DrawUniformDot(aGc, row.iTl.iX + 11, ys + rowH / 2, (i == 1) ? COL_RED : COL_BLUE);
        PutTextMarquee(aGc, fn, TRect(row.iTl.iX + 22, ys, row.iBr.iX - 6, ys + rowH),
                       Tr(S_GT0 + i), sel ? RgbHex(Th().iSelTxt) : COL_TEXT, sel, view);
        }
    aGc.CancelClippingRect();
    gSurf.iClip = aR;

    iTmpA.Format(_L("%d / %d"), iSelGuide + 1, (TInt)KTopics);
    DrawHeader(aGc, aR, Tr(S_M_GUIDE), iTmpA, EFalse);
    DrawSoftkeys(aGc, aR, Tr(S_SK_SELECT), Tr(S_SK_BACK), EFalse);
    }

// ---------- MAN HINH DANG AP DUNG / DANG KHOI PHUC GOC (THANH N3) ----------
void CE72OcMainView::DrawApplying(CBitmapContext& aGc, const TRect& aR) const
    {
    const CFont* fs = gFs;
    const TInt y0 = aR.iTl.iY + HeaderHeight();
    const TInt yBot = aR.iBr.iY - SoftkeyHeight();

    const TRect card(aR.iTl.iX + 14, y0 + 14, aR.iBr.iX - 14, yBot - 14);
    FillSmoothRR(aGc, card, RgbHex(Th().iRightCard), 255, RgbHex(Th().iRightBrd), 245, 8);

    TInt y = card.iTl.iY + 18;
    TBuf<16> p1, p2, p3;
    if (iApplyingReset)
        {
        p1.Format(_L("%d MHz"), iLive.iStockMhz);
        y += DrawN3HeroBar(aGc, TRect(card.iTl.iX + 8, y, card.iBr.iX - 8, y + 30),
                           0, p1, COL_AMBER, TPtrC(), COL_AMBER, TPtrC(), COL_AMBER, EFalse) + 12;
        }
    else
        {
        p1.Format(_L("%d MHz"), MhzOf(iApplyK));
        p2.Format(_L("K=%d"), iApplyK);
        p3.Format(_L("+%d%%"), PctOf(iApplyK));
        const TRgb lc = LevelCol(iApplyK);
        y += DrawN3HeroBar(aGc, TRect(card.iTl.iX + 8, y, card.iBr.iX - 8, y + 30),
                           0, p1, lc, p2, COL_BLUE, p3, lc, EFalse) + 12;
        }

    const TInt bx = card.iTl.iX + 24;
    const TInt bw = card.Width() - 48;
    FillSmoothRR(aGc, TRect(bx, y, bx + bw, y + 10), RgbHex(Th().iCanvasTop), 255, RgbHex(Th().iRightBrd), 220, 5);
    FillSmoothRR(aGc, TRect(bx + 2, y + 2, bx + (bw * 2) / 3, y + 8),
                 iApplyingReset ? COL_AMBER : COL_GREEN, 255, COL_GREEN, 0, 3);
    y += 18;

    PutTextEllip(aGc, fs, TRect(card.iTl.iX + 10, y, card.iBr.iX - 10, card.iBr.iY - 6),
                 Tr((gPanelFix && !iApplyingReset) ? S_PN_BUSY : S_AP_MSG), COL_SUB, CGraphicsContext::ECenter);

    DrawHeader(aGc, aR, Tr(iApplyingReset ? S_AP_RESET_T : S_AP_TITLE), TPtrC(), EFalse);
    DrawSoftkeys(aGc, aR, TPtrC(), TPtrC(), EFalse);
    }

// ============================================================================
// 9. CAC TRANG NOI DUNG & BANG KET QUA 3 HANG (KHONG CHAM TRON, VACH NGAN DOI MAU!)
// ============================================================================
static TInt PushB(CE72OcMainView::TBlock* aArr, TInt aN, TInt aMax, TInt aKind, const TDesC& aText, TInt aCol)
    {
    if (aN >= aMax) return aN;
    aArr[aN].iKind = aKind;
    aArr[aN].iText.Set(aText);
    aArr[aN].iCol = aCol;
    return aN + 1;
    }

TInt CE72OcMainView::DrawResultSummaryCard(CBitmapContext* aGc, TInt aX, TInt aY, TInt aW, const TRect& aClip) const
    {
    const CFont* fn = gFn;
    const CFont* fs = gFs;
    const TInt rowH = fn->HeightInPixels() + 6;
    const TBool isCal = (iResKind == EResCalibOk || iResKind == EResCalibRecovered);
    const TInt numRows = isCal ? 4 : 3;
    const TInt cardH = numRows * rowH + 8;

    if (aGc && aY + cardH > aClip.iTl.iY && aY < aClip.iBr.iY)
        {
        FillSmoothRR(*aGc, TRect(aX, aY, aX + aW, aY + cardH), RgbHex(Th().iRightCard), 255, RgbHex(Th().iRightBrd), 240, 7);
        const TInt lx = aX + 9;
        const TInt vr = aX + aW - 9;
        TInt ry = aY + 4;

        if (isCal)
            {
            // Hang 1: Muc on dinh nen dung | 998 MHz | K=61
            TBuf<16> m1, k1;
            m1.Format(_L("%d MHz"), iResMhz);
            k1.Format(_L("K=%d"), iResK);
            const TInt rw1 = MeasureSep2Width(fn, m1, k1, 4) + 6;
            const TInt sp1 = vr - rw1;
            PutTextEllip(*aGc, fs, TRect(lx, ry, sp1, ry + rowH), Tr(S_R_LBL_OPT), COL_SUB, CGraphicsContext::ELeft);
            DrawSep2Text(*aGc, fn, TRect(sp1, ry, vr, ry + rowH), m1, COL_GREEN, k1, COL_GREEN,
                         RgbHex(Th().iSep1), CGraphicsContext::ERight, 4);
            ry += rowH;
            FillRect(*aGc, TRect(lx, ry, vr, ry + 1), RgbHex(Th().iLine));

            // Hang 2: Muc toi da van on dinh | 998 MHz+ | K=62
            TBuf<16> m2, k2;
            m2.Format((iResMaxPassK == 62) ? _L("%d MHz+") : _L("%d MHz"), MhzOf(iResMaxPassK));
            k2.Format(_L("K=%d"), iResMaxPassK);
            const TInt rw2 = MeasureSep2Width(fn, m2, k2, 4) + 6;
            const TInt sp2 = vr - rw2;
            PutTextEllip(*aGc, fs, TRect(lx, ry, sp2, ry + rowH), Tr(S_R_LBL_PEAK), COL_SUB, CGraphicsContext::ELeft);
            DrawSep2Text(*aGc, fn, TRect(sp2, ry, vr, ry + rowH), m2, COL_BLUE, k2, COL_BLUE,
                         RgbHex(Th().iSep2), CGraphicsContext::ERight, 4);
            ry += rowH;
            FillRect(*aGc, TRect(lx, ry, vr, ry + 1), RgbHex(Th().iLine));

            // Hang 3: Tran RAM LPDDR1 | 415 MHz | +38%
            const TInt stRam = (iResTel.iStockRamMhz > 0) ? iResTel.iStockRamMhz : 300;
            const TInt mxRam = (iResMaxRamMhz > 0) ? iResMaxRamMhz : stRam;
            const TInt rPct = (mxRam > stRam) ? (((mxRam - stRam) * 100) / stRam) : 0;
            TBuf<16> rm1, rm2;
            rm1.Format(_L("%d MHz"), mxRam);
            if (rPct > 0)
                {
                rm2.Format(_L("+%d%%"), rPct);
                const TInt rwR = MeasureSep2Width(fn, rm1, rm2, 4) + 6;
                const TInt spR = vr - rwR;
                PutTextEllip(*aGc, fs, TRect(lx, ry, spR, ry + rowH), Tr(S_T_RAM_MAX), COL_SUB, CGraphicsContext::ELeft);
                DrawSep2Text(*aGc, fn, TRect(spR, ry, vr, ry + rowH), rm1, COL_GREEN, rm2, COL_GREEN,
                             RgbHex(Th().iSep1), CGraphicsContext::ERight, 4);
                }
            else
                {
                const TInt rwR = fn->TextWidthInPixels(rm1) + 8;
                const TInt spR = vr - rwR;
                PutTextEllip(*aGc, fs, TRect(lx, ry, spR, ry + rowH), Tr(S_T_RAM_MAX), COL_SUB, CGraphicsContext::ELeft);
                PutTextEllip(*aGc, fn, TRect(spR, ry, vr, ry + rowH), rm1, COL_AMBER, CGraphicsContext::ERight);
                }
            ry += rowH;
            FillRect(*aGc, TRect(lx, ry, vr, ry + 1), RgbHex(Th().iLine));

            // Hang 4: Xung goc cua may | 597 MHz
            TBuf<16> m3;
            m3.Format(_L("%d MHz"), iResStockMhz);
            const TInt rw3 = fn->TextWidthInPixels(m3) + 8;
            const TInt sp3 = vr - rw3;
            PutTextEllip(*aGc, fs, TRect(lx, ry, sp3, ry + rowH), Tr(S_R_LBL_STOCK), COL_SUB, CGraphicsContext::ELeft);
            PutTextEllip(*aGc, fn, TRect(sp3, ry, vr, ry + rowH), m3, COL_AMBER, CGraphicsContext::ERight);
            }
        else
            {
            const TInt vx = aX + (aW * 48) / 100;
            PutTextEllip(*aGc, fs, TRect(lx, ry, vx, ry + rowH), Tr(S_R_MEASURED), COL_SUB, CGraphicsContext::ELeft);
            iTmpC.Format(_L("%d MHz"), iResMeasMhz);
            PutTextEllip(*aGc, fn, TRect(vx, ry, vr, ry + rowH), iTmpC, COL_GREEN, CGraphicsContext::ERight);
            ry += rowH;
            FillRect(*aGc, TRect(lx, ry, vr, ry + 1), RgbHex(Th().iLine));

            PutTextEllip(*aGc, fs, TRect(lx, ry, vx, ry + rowH), Tr(S_R_LBL_STOCK), COL_SUB, CGraphicsContext::ELeft);
            iTmpC.Format(_L("%d MHz"), iResStockMhz);
            PutTextEllip(*aGc, fn, TRect(vx, ry, vr, ry + rowH), iTmpC, COL_AMBER, CGraphicsContext::ERight);
            ry += rowH;
            FillRect(*aGc, TRect(lx, ry, vr, ry + 1), RgbHex(Th().iLine));

            PutTextEllip(*aGc, fs, TRect(lx, ry, vx, ry + rowH), Tr(S_R_LBL_HOLD), COL_SUB, CGraphicsContext::ELeft);
            const TInt hStr = (iResTel.iDvfsLocked2x && gKeepDvfsMax) ? S_T_LOCK_2X : (gKeepDvfsMax ? S_R_VAL_ON : S_R_VAL_AUTO);
            PutTextEllip(*aGc, fn, TRect(vx, ry, vr, ry + rowH), Tr(hStr),
                         gKeepDvfsMax ? COL_GREEN : COL_BLUE, CGraphicsContext::ERight);
            }
        }
    return cardH;
    }

// Bang doi chieu day du 7 thong so phan cung: Goc -> Sau ap dung (dong bo 100% giao dien cu!)
TInt CE72OcMainView::DrawTelemetryCard(CBitmapContext* aGc, TInt aX, TInt aY, TInt aW, const TRect& aClip,
                                       const TOcTelemetry& aTel, TBool aIsReset) const
    {
    const CFont* fn = gFn;
    const CFont* fs = gFs;
    const TInt rowH = fn->HeightInPixels() + 5;
    const TInt cardH = ((aTel.iPanel != 0) ? 8 : 7) * rowH + 8;

    if (aGc && aY + cardH > aClip.iTl.iY && aY < aClip.iBr.iY)
        {
        FillSmoothRR(*aGc, TRect(aX, aY, aX + aW, aY + cardH), RgbHex(Th().iRightCard), 255, RgbHex(Th().iRightBrd), 240, 7);
        const TInt lx = aX + 9;
        const TInt vr = aX + aW - 9;
        TInt ry = aY + 4;

        // 1. Xung CPU: 597 -> 998 MHz | 2x
        {
        TBuf<24> v1; TBuf<8> v2;
        if (!aIsReset && aTel.iCpuMhz != aTel.iStockCpuMhz)
            v1.Format(_L("%d\x2192%d MHz"), aTel.iStockCpuMhz, aTel.iCpuMhz);
        else
            v1.Format(_L("%d MHz"), aTel.iCpuMhz);
        v2.Copy(aTel.iIs2x ? _L("2x") : _L("1x"));
        const TInt rw = MeasureSep2Width(fs, v1, v2, 4) + 6;
        const TRgb col = (aTel.iCpuMhz > 999) ? COL_RED : ((aTel.iCpuMhz > aTel.iStockCpuMhz) ? COL_GREEN : COL_AMBER);
        PutTextEllip(*aGc, fs, TRect(lx, ry, vr - rw, ry + rowH), Tr(S_T_CPU), COL_SUB, CGraphicsContext::ELeft);
        DrawSep2Text(*aGc, fs, TRect(vr - rw, ry, vr, ry + rowH), v1, col, v2, aTel.iIs2x ? COL_BLUE : COL_SUB,
                     RgbHex(Th().iSep1), CGraphicsContext::ERight, 4);
        ry += rowH;
        FillRect(*aGc, TRect(lx, ry, vr, ry + 1), RgbHex(Th().iLine));
        }

        // 2. Xung RAM LPDDR1: 300 -> 415 MHz | +38%
        {
        TBuf<24> v1; TBuf<10> v2;
        const TBool boosted = (!aIsReset && aTel.iRamMhz > aTel.iStockRamMhz);
        if (boosted)
            {
            const TInt rp = ((aTel.iRamMhz - aTel.iStockRamMhz) * 100) / (aTel.iStockRamMhz > 0 ? aTel.iStockRamMhz : 300);
            v1.Format(_L("%d\x2192%d MHz"), aTel.iStockRamMhz, aTel.iRamMhz);
            v2.Format(_L("+%d%%"), rp);
            const TInt rw = MeasureSep2Width(fs, v1, v2, 4) + 6;
            PutTextEllip(*aGc, fs, TRect(lx, ry, vr - rw, ry + rowH), Tr(S_T_RAM), COL_SUB, CGraphicsContext::ELeft);
            DrawSep2Text(*aGc, fs, TRect(vr - rw, ry, vr, ry + rowH), v1, COL_GREEN, v2, COL_GREEN,
                         RgbHex(Th().iSep1), CGraphicsContext::ERight, 4);
            }
        else
            {
            v1.Format(_L("%d MHz"), aTel.iRamMhz);
            const TInt rw = fs->TextWidthInPixels(v1) + 8;
            PutTextEllip(*aGc, fs, TRect(lx, ry, vr - rw, ry + rowH), Tr(S_T_RAM), COL_SUB, CGraphicsContext::ELeft);
            PutTextEllip(*aGc, fs, TRect(vr - rw, ry, vr, ry + rowH), v1, COL_AMBER, CGraphicsContext::ERight);
            }
        ry += rowH;
        FillRect(*aGc, TRect(lx, ry, vr, ry + 1), RgbHex(Th().iLine));
        }

        // 3. Do tre RAM SDRC: Mac dinh / Toi uu JEDEC / Toi uu toi da
        {
        const TInt tId = (aTel.iRamTimingTier >= 2) ? S_T_TIM_2 : ((aTel.iRamTimingTier == 1) ? S_T_TIM_1 : S_T_TIM_0);
        const TRgb col = (aTel.iRamTimingTier >= 2) ? COL_GREEN : ((aTel.iRamTimingTier == 1) ? COL_BLUE : COL_AMBER);
        const TInt rw = fs->TextWidthInPixels(Tr(tId)) + 8;
        PutTextEllip(*aGc, fs, TRect(lx, ry, vr - rw, ry + rowH), Tr(S_T_TIMING), COL_SUB, CGraphicsContext::ELeft);
        PutTextEllip(*aGc, fs, TRect(vr - rw, ry, vr, ry + rowH), Tr(tId), col, CGraphicsContext::ERight);
        ry += rowH;
        FillRect(*aGc, TRect(lx, ry, vr, ry + 1), RgbHex(Th().iLine));
        }

        // 4. Dien ap loi VCore: 1188 -> 1350 mV
        {
        TBuf<24> v1;
        const TBool boosted = (!aIsReset && aTel.iVCoreMv != aTel.iStockVCoreMv);
        if (boosted) v1.Format(_L("%d\x2192%d mV"), aTel.iStockVCoreMv, aTel.iVCoreMv);
        else v1.Format(_L("%d mV"), aTel.iVCoreMv);
        const TInt rw = fs->TextWidthInPixels(v1) + 8;
        PutTextEllip(*aGc, fs, TRect(lx, ry, vr - rw, ry + rowH), Tr(S_T_VCORE), COL_SUB, CGraphicsContext::ELeft);
        PutTextEllip(*aGc, fs, TRect(vr - rw, ry, vr, ry + rowH), v1, boosted ? COL_BLUE : COL_AMBER, CGraphicsContext::ERight);
        ry += rowH;
        FillRect(*aGc, TRect(lx, ry, vr, ry + 1), RgbHex(Th().iLine));
        }

        // 5. Bus he thong L3 (Domain A): 149 -> 250 MHz
        {
        TBuf<24> v1;
        const TBool changed = (!aIsReset && aTel.iDomAMhz != aTel.iStockDomAMhz);
        if (changed) v1.Format(_L("%d\x2192%d MHz"), aTel.iStockDomAMhz, aTel.iDomAMhz);
        else v1.Format(_L("%d MHz"), aTel.iDomAMhz);
        const TInt rw = fs->TextWidthInPixels(v1) + 8;
        const TRgb col = (aTel.iDomAMhz > 250) ? COL_RED : (changed ? COL_GREEN : COL_AMBER);
        PutTextEllip(*aGc, fs, TRect(lx, ry, vr - rw, ry + rowH), Tr(S_T_BUS_L3), COL_SUB, CGraphicsContext::ELeft);
        PutTextEllip(*aGc, fs, TRect(vr - rw, ry, vr, ry + rowH), v1, col, CGraphicsContext::ERight);
        ry += rowH;
        FillRect(*aGc, TRect(lx, ry, vr, ry + 1), RgbHex(Th().iLine));
        }

        // 6. Bus ngoai vi DomB: 75 -> 83 MHz | /12
        {
        TBuf<24> v1; TBuf<8> v2;
        if (!aIsReset && aTel.iDomBMhz != aTel.iStockDomBMhz)
            v1.Format(_L("%d\x2192%d MHz"), aTel.iStockDomBMhz, aTel.iDomBMhz);
        else
            v1.Format(_L("%d MHz"), aTel.iDomBMhz);
        v2.Format(_L("/%d"), aTel.iDomBDiv);
        const TInt rw = MeasureSep2Width(fs, v1, v2, 4) + 6;
        PutTextEllip(*aGc, fs, TRect(lx, ry, vr - rw, ry + rowH), Tr(S_T_BUS_B), COL_SUB, CGraphicsContext::ELeft);
        DrawSep2Text(*aGc, fs, TRect(vr - rw, ry, vr, ry + rowH), v1,
                     (aTel.iDomBDiv == 12) ? COL_GREEN : COL_AMBER, v2, COL_BLUE,
                     RgbHex(Th().iSep2), CGraphicsContext::ERight, 4);
        ry += rowH;
        FillRect(*aGc, TRect(lx, ry, vr, ry + 1), RgbHex(Th().iLine));
        }

        // 7. Xung man hinh DISPC: 150 -> 138 MHz | /3 (hoac 150 -> 204 MHz | /2)
        {
        TBuf<24> v1; TBuf<8> v2;
        if (!aIsReset && (aTel.iDispcMhz != aTel.iStockDispcMhz || aTel.iDispcDiv != 2))
            v1.Format(_L("%d\x2192%d MHz"), aTel.iStockDispcMhz, aTel.iDispcMhz);
        else
            v1.Format(_L("%d MHz"), aTel.iDispcMhz);
        v2.Format(_L("/%d"), aTel.iDispcDiv);
        const TInt rw = MeasureSep2Width(fs, v1, v2, 4) + 6;
        PutTextEllip(*aGc, fs, TRect(lx, ry, vr - rw, ry + rowH), Tr(S_T_DISPC), COL_SUB, CGraphicsContext::ELeft);
        DrawSep2Text(*aGc, fs, TRect(vr - rw, ry, vr, ry + rowH), v1,
                     (aTel.iDispcDiv == 3) ? COL_GREEN : COL_BLUE, v2, COL_BLUE,
                     RgbHex(Th().iSep1), CGraphicsContext::ERight, 4);
        }

        // 8. v70: man hinh 60 Hz
        if (aTel.iPanel != 0)
            {
            ry += rowH;
            FillRect(*aGc, TRect(lx, ry, vr, ry + 1), RgbHex(Th().iLine));
            const TInt pId = (aTel.iPanel == 1) ? S_PN_ON : ((aTel.iPanel == 2) ? S_PN_WAIT : S_PN_FAIL);
            const TInt rw = fs->TextWidthInPixels(Tr(pId)) + 8;
            PutTextEllip(*aGc, fs, TRect(lx, ry, vr - rw, ry + rowH), Tr(S_PN_LBL), COL_SUB, CGraphicsContext::ELeft);
            PutTextEllip(*aGc, fs, TRect(vr - rw, ry, vr, ry + rowH), Tr(pId),
                         (aTel.iPanel == 1) ? COL_GREEN : COL_AMBER, CGraphicsContext::ERight);
            }
        }
    return cardH;
    }

TInt CE72OcMainView::BuildBlocks(TBlock* aOut, TInt aMax) const
    {
    TInt n = 0;
    switch (iScr)
        {
        case EScrLevel:
            {
            const TInt k = iDetailK;
            const TBool risky = IsHighRestartRisk(k);
            const TInt colIdx = risky ? 5 : ((k == StableK() || IsMaxStableThreshold(k)) ? 3 : 2);
            iTmpA.Format((k == 62) ? _L("%d MHz+|K=%d|+%d%%") : _L("%d MHz|K=%d|+%d%%"), MhzOf(k), k, PctOf(k));
            n = PushB(aOut, n, aMax, 4, iTmpA, colIdx);
            if (k == 62)
                n = PushB(aOut, n, aMax, 5, Tr(S_DET_MAX_BUS), 2);
            if (k > 62)
                n = PushB(aOut, n, aMax, 5, Tr(S_DET_WARN_RED), 5);
            else if (risky)
                n = PushB(aOut, n, aMax, 5, Tr(S_DET_WARN_REB), 5);
            else if (IsMaxStableThreshold(k))
                n = PushB(aOut, n, aMax, 5, Tr(S_DET_CEIL_OK), 3);
            else if (k == StableK())
                n = PushB(aOut, n, aMax, 5, Tr(S_DET_REC_D), 3);
            else
                n = PushB(aOut, n, aMax, 1, Tr(S_DET_LOW_D), 0);
            n = PushB(aOut, n, aMax, 0, Tr(S_T_HDR_DELTA), 2);
            n = PushB(aOut, n, aMax, 11, TPtrC(), 0);
            n = PushB(aOut, n, aMax, 0, Tr(S_PRE_H), 2);
            n = PushB(aOut, n, aMax, 9, Tr(S_MS_DVFS_ON), 3);
            n = PushB(aOut, n, aMax, 9, Tr(S_MS_DVFS_OFF), 2);
            }
            break;

        case EScrGuideTopic:
            n = PushB(aOut, n, aMax, 0, Tr(S_GT0 + iTopic), 2);
            switch (iTopic)
                {
                case 0:
                    n = PushB(aOut, n, aMax, 5, Tr(S_GQ_TOP), 3);
                    n = PushB(aOut, n, aMax, 1, Tr(S_GQ0), 0);
                    break;
                case 1:
                    n = PushB(aOut, n, aMax, 5, Tr(S_GL_TOP), 5);
                    n = PushB(aOut, n, aMax, 1, Tr(S_GL0), 0);
                    break;
                case 2:
                    n = PushB(aOut, n, aMax, 9, Tr(S_MS_DVFS_ON), 3);
                    n = PushB(aOut, n, aMax, 9, Tr(S_MS_DVFS_OFF), 2);
                    n = PushB(aOut, n, aMax, 1, Tr(S_GP0), 0);
                    break;
                default:
                    n = PushB(aOut, n, aMax, 5, Tr(S_GA_TOP), 3);
                    n = PushB(aOut, n, aMax, 1, Tr(S_GA0), 0);
                    break;
                }
            break;

        case EScrAbout:
            n = PushB(aOut, n, aMax, 0, Tr(S_AB_VER), 2);
            n = PushB(aOut, n, aMax, 5, Tr(S_AB_TOP), 2);
            n = PushB(aOut, n, aMax, 1, Tr(S_AB_P1), 0);
            n = PushB(aOut, n, aMax, 2, Tr(S_AB_P2), 1);
            break;

        case EScrResult:
            if (iResKind == EResOk)
                {
                const TInt heroCol = (iResK > 62) ? 5 : 3;
                iTmpA.Format((iResK == 62) ? _L("%d MHz+|K=%d|+%d%%") : _L("%d MHz|K=%d|+%d%%"), iResMhz, iResK, PctOf(iResK));
                n = PushB(aOut, n, aMax, 4, iTmpA, heroCol);
                if (iResK > 62)
                    n = PushB(aOut, n, aMax, 5, Tr(S_DET_WARN_RED), 5);
                else
                    n = PushB(aOut, n, aMax, 8, TPtrC(), 3);
                n = PushB(aOut, n, aMax, 6, TPtrC(), 0);
                n = PushB(aOut, n, aMax, 0, Tr(S_T_HDR_DELTA), 2);
                n = PushB(aOut, n, aMax, 10, TPtrC(), 0);
                }
            else if (iResKind == EResDrop)
                {
                iTmpA.Format(_L("%d MHz|K=%d|+%d%%"), iResMhz, iResK, PctOf(iResK));
                n = PushB(aOut, n, aMax, 4, iTmpA, 4);
                n = PushB(aOut, n, aMax, 5, Tr(S_R_DROP_TOP), 4);
                n = PushB(aOut, n, aMax, 6, TPtrC(), 0);
                n = PushB(aOut, n, aMax, 0, Tr(S_T_HDR_DELTA), 2);
                n = PushB(aOut, n, aMax, 10, TPtrC(), 0);
                }
            else if (iResKind == EResResetOk)
                {
                iTmpA.Format(_L("%d MHz"), iResStockMhz);
                n = PushB(aOut, n, aMax, 4, iTmpA, 2);
                n = PushB(aOut, n, aMax, 5, Tr(S_R_RESET_TOP), 3);
                n = PushB(aOut, n, aMax, 0, Tr(S_T_HDR_STOCK), 2);
                n = PushB(aOut, n, aMax, 10, TPtrC(), 1);
                n = PushB(aOut, n, aMax, 1, Tr(S_R_RESET_MSG), 0);
                }
            else if (iResKind == EResCalibOk || iResKind == EResCalibRecovered)
                {
                iTmpA.Format(_L("%d MHz|K=%d|+%d%%"), iResMhz, iResK, PctOf(iResK));
                n = PushB(aOut, n, aMax, 4, iTmpA, 3);
                n = PushB(aOut, n, aMax, 7, TPtrC(), 3);
                n = PushB(aOut, n, aMax, 6, TPtrC(), 0);
                n = PushB(aOut, n, aMax, 0, Tr(S_T_HDR_DELTA), 2);
                n = PushB(aOut, n, aMax, 10, TPtrC(), 0);
                n = PushB(aOut, n, aMax, 2, Tr(S_R_CAL_MSG), 1);
                }
            else if (iResKind == EResUnstable)
                {
                iTmpA.Format(_L("%d MHz"), iResStockMhz);
                n = PushB(aOut, n, aMax, 4, iTmpA, 5);
                n = PushB(aOut, n, aMax, 5, Tr(S_R_UNST_T), 5);
                n = PushB(aOut, n, aMax, 1, Tr(S_R_UNST), 0);
                }
            else
                {
                n = PushB(aOut, n, aMax, 4, TPtrC(), 5);
                n = PushB(aOut, n, aMax, 5, Tr(S_R_FAIL_T), 5);
                n = PushB(aOut, n, aMax, 1, Tr(S_R_FAIL), 0);
                iTmpA.Format(_L("patcher=%d  dvfs=%d"), iPErr, iDErr);
                n = PushB(aOut, n, aMax, 2, iTmpA, 1);
                }
            break;

        default:
            break;
        }
    return n;
    }

TInt CE72OcMainView::DrawBlocks(CBitmapContext& aGc, const TRect& aView, const TBlock* aB, TInt aN) const
    {
    const CFont* ft = gFt;
    const CFont* fn = gFn;
    const CFont* fs = gFs;
    const TInt mx = 6;
    const TInt w = aView.Width() - 2 * mx - 2;
    const TInt x = aView.iTl.iX + mx;
    const TInt top = aView.iTl.iY - iScroll;
    TInt y = top + 5;

    for (TInt i = 0; i < aN; ++i)
        {
        const TBlock& b = aB[i];
        switch (b.iKind)
            {
            case 0:
                if (i > 0) y += 4;
                y += WrapText(&aGc, fn, b.iText, x, y, w, fn->HeightInPixels() + 3, ColOf(b.iCol), aView) + 3;
                break;
            case 1:
                y += WrapText(&aGc, fn, b.iText, x, y, w, fn->HeightInPixels() + 3, ColOf(b.iCol), aView) + 5;
                break;
            case 2:
                y += WrapText(&aGc, fs, b.iText, x, y, w, fs->HeightInPixels() + 3, ColOf(b.iCol), aView) + 4;
                break;
            case 3:
                y += WrapText(&aGc, ft, b.iText, x, y, w, ft->HeightInPixels() + 4, ColOf(b.iCol), aView) + 4;
                break;
            case 5:
                y += DrawCalloutBox(&aGc, fs, b.iText, x, y, w, b.iCol, ETrue, aView) + 5;
                break;
            case 6:
                y += DrawResultSummaryCard(&aGc, x, y, w, aView) + 5;
                break;
            case 7:
                y += DrawCenteredTwoLineBox(&aGc, fs, Tr(S_R_CAL_OK_L1), Tr(S_R_CAL_OK_L2),
                                            aView.iTl.iX + 4, y, aView.Width() - 8, b.iCol, aView) + 5;
                break;
            case 8:
                y += DrawCenteredTwoLineBox(&aGc, fs, Tr(S_R_APP_OK_L1), Tr(S_R_CAL_OK_L2),
                                            aView.iTl.iX + 4, y, aView.Width() - 8, b.iCol, aView) + 5;
                break;
            case 9:
                {
                const TInt lh = fn->HeightInPixels() + 3;
                const TInt dotY = y + lh / 2;
                if (dotY + 4 > aView.iTl.iY && dotY - 4 < aView.iBr.iY)
                    DrawUniformDot(aGc, x + 5, dotY, ColOf(b.iCol));
                y += WrapText(&aGc, fn, b.iText, x + 15, y, w - 15, lh, COL_TEXT, aView) + 4;
                }
                break;
            case 10:
                y += DrawTelemetryCard(&aGc, x, y, w, aView, iResTel, (b.iCol != 0)) + 5;
                break;
            case 11:
                {
                TOcTelemetry dTel;
                E72OcEngine::GetProfileTelemetry(iDetailK, dTel);
                y += DrawTelemetryCard(&aGc, x, y, w, aView, dTel, EFalse) + 5;
                }
                break;
            default:
                {
                // Thanh N3 phan vach doc doi mau can giua (p1|p2|p3) + bieu tuong trang thai
                TPtrC p1, p2, p3;
                const TInt sep1 = b.iText.Locate('|');
                if (sep1 >= 0)
                    {
                    p1.Set(b.iText.Left(sep1));
                    TPtrC rest = b.iText.Mid(sep1 + 1);
                    const TInt sep2 = rest.Locate('|');
                    if (sep2 >= 0)
                        {
                        p2.Set(rest.Left(sep2));
                        p3.Set(rest.Mid(sep2 + 1));
                        }
                    else
                        {
                        p2.Set(rest);
                        }
                    }
                else
                    {
                    p1.Set(b.iText);
                    }
                const TRgb cMain = ColOf(b.iCol);
                const TInt rowH = DrawN3HeroBar(aGc, TRect(x, y, x + w, y + 32), b.iCol,
                                                p1, cMain, p2, COL_BLUE, p3, cMain, (iScr == EScrResult));
                y += rowH + 5;
                }
                break;
            }
        }
    return (y - top) + 4;
    }

void CE72OcMainView::DrawPageScreen(CBitmapContext& aGc, const TRect& aR) const
    {
    TPtrC title;
    TBuf<16> rightHdr;
    if (iScr == EScrGuideTopic) title.Set(Tr(S_M_GUIDE));
    else if (iScr == EScrAbout) title.Set(Tr(S_M_ABOUT));
    else if (iScr == EScrLevel) title.Set(Tr(S_M_CLOCK));
    else if (iScr == EScrResult && (iResKind == EResCalibOk || iResKind == EResCalibRecovered))
        {
        title.Set(Tr(S_CAL_RE_TITLE));
        if (iResK > 0) rightHdr.Format(_L("K=%d"), iResK);
        }
    else title.Set(Tr(S_APPNAME));

    TPtrC leftSk;
    if (iScr == EScrLevel) leftSk.Set(Tr(S_SK_APPLY));
    else if (ResultWantsExitOnOk()) leftSk.Set(Tr(S_SK_EXITAPP));
    else if (iScr == EScrResult) leftSk.Set(Tr(S_SK_OK));

    TBlock blocks[28];
    const TInt n = BuildBlocks(blocks, 28);
    const TInt y0 = aR.iTl.iY + HeaderHeight();
    const TInt yBot = aR.iBr.iY - SoftkeyHeight();
    const TRect view(aR.iTl.iX, y0 + 2, aR.iBr.iX, yBot - 2);
    iViewH = view.Height();

    gSurf.iClip = view;
    aGc.SetClippingRect(view);
    const TInt h = DrawBlocks(aGc, view, blocks, n);
    aGc.CancelClippingRect();
    gSurf.iClip = aR;
    iContentH = h;

    DrawScrollbar(aGc, view, h, iScroll);
    const TBool hasToast = (iScr == EScrLevel && iToast.Length() > 0);
    DrawHeader(aGc, aR, title, hasToast ? TPtrC(iToast) : TPtrC(rightHdr), hasToast);
    DrawSoftkeys(aGc, aR, leftSk, Tr(S_SK_BACK), h > iViewH);
    }
