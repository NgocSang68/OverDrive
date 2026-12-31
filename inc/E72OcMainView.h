// OverDrive v69 (Version 2.6.69):
//  - 2x CPU up to 998 MHz + VCore up to 1350 mV + 415 MHz LPDDR Turbo + J9C1/J9C2 + A0/70/A4 + DISPC/3
//  - Icon 11: Chip CPU 3D bac-xanh + dong ho toc do 3 mau (SVG Tiny 1.1)
//  - Kim dong ho K1 (mui ten huong tam vien tuong phan) + Vach ngan N3 doi mau (khong cham tron)
//  - 12 bang mau C1..C12 (Mac dinh C2: Trang su tinh khoi)
//  - 3 bo cuc L5 (Mac dinh: Dong ho vach chia), L4 (Thanh ngang tren), L1 (Cot doi chuan)
//  - Co chu dang so 10..18 (Mac dinh 12) + tuy chon In dam chu (Mac dinh Tat)
//  - Cai dat Giao dien & Ngon ngu hien noi trong suot tren giao dien that de xem truoc truc tiep
#ifndef E72OCMAINVIEW_H
#define E72OCMAINVIEW_H

#include <coecntrl.h>
#include <e32std.h>
#include <e32base.h>
#include <fbs.h>
#include <bitdev.h>
#include <bitstd.h>
#include "E72OcEngine.h"

class CE72OcMainView : public CCoeControl
    {
public:
    CE72OcMainView();
    void ConstructL(const TRect& aRect);
    ~CE72OcMainView();

    TKeyResponse OfferKeyEventL(const TKeyEvent& aKeyEvent, TEventCode aType);
    void HandleSelectL();
    TBool HandleBackL();
    void OnForeground();
    void OnCalibProgress(TInt aStep, TInt aTotal, TInt aK, TInt aMhz);

    struct TBlock
        {
        TInt iKind;      // 0: tieu de, 1: doan van, 2: chu thich, 3: chu lon, 4: N3 hero bar, 5: hop nhan, 6: bang 3 hang, 7: hop 2 dong can giua
        TPtrC iText;
        TInt iCol;
        };

    enum TClkRowKind { EClkCustomInput = 0, EClkResetStock = 1, EClkLevel = 2 };
    struct TClockItem
        {
        TInt iKind;
        TInt iK;
        TBool iIsCustom;
        };

private:
    enum TScreen
        {
        EScrFirstLang = 0,
        EScrCalibIntro,
        EScrCalibrating,
        EScrMain,
        EScrClock,
        EScrCustomK,
        EScrLevel,
        EScrSettings,
        EScrGuide,
        EScrGuideTopic,
        EScrAbout,
        EScrApplying,
        EScrResult
        };

    enum
        {
        KMainItems = 9,
        KTopics = 4,
        KThemeCount = 12,
        KLayoutCount = 3,
        KFontCount = 9,
        KSetItems = 6,
        KMaxClockItems = 40,
        KMaxCalibHist = 24
        };

    enum TResKind
        {
        EResOk = 0,
        EResDrop,
        EResUnstable,
        EResFail,
        EResResetOk,
        EResCalibOk,
        EResCalibRecovered
        };

    void SizeChanged();
    void Draw(const TRect& aRect) const;

    void EnsureOffscreen(const TSize& aSz);
    void FreeOffscreen();

    static TInt TickCb(TAny* aPtr);
    void OnTick();
    void ResetMarqueeAndDetail();

    void RenderRoot(CBitmapContext& aGc, const TRect& aR) const;
    TInt HeaderHeight() const;
    TInt SoftkeyHeight() const;
    TInt DrawHeader(CBitmapContext& aGc, const TRect& aR, const TDesC& aTitle, const TDesC& aRight, TBool aIsToast) const;
    TInt DrawSoftkeys(CBitmapContext& aGc, const TRect& aR, const TDesC& aLeft, const TDesC& aRight, TBool aCanScroll) const;
    void DrawScrollbar(CBitmapContext& aGc, const TRect& aView, TInt aContentH, TInt aScroll) const;
    void PutTextMarquee(CBitmapContext& aGc, const CFont* aFont, const TRect& aBox, const TDesC& aText, TRgb aCol,
                        TBool aSelected, const TRect& aParentClip) const;

    void DrawGaugePanel(CBitmapContext& aGc, const TRect& aBox, const TDesC& aBigVal,
                        const TDesC& aSubL, const TDesC& aSubR, TInt aSubTone,
                        const TDesC& aMidLine, const TDesC& aFootText, TInt aFootTone, TInt aGaugeK) const;
    void DrawTopStripL4(CBitmapContext& aGc, const TRect& aBox, const TDesC& aBigVal,
                        const TDesC& aSubL, const TDesC& aSubR, TInt aSubTone,
                        const TDesC& aMidLine, const TDesC& aFootText, TInt aFootTone, TInt aGaugeK) const;

    void DrawFirstLang(CBitmapContext& aGc, const TRect& aR) const;
    void DrawCalibIntro(CBitmapContext& aGc, const TRect& aR) const;
    void DrawCalibrating(CBitmapContext& aGc, const TRect& aR) const;
    void DrawMain(CBitmapContext& aGc, const TRect& aR, TBool aOverlayActive) const;
    void DrawClock(CBitmapContext& aGc, const TRect& aR) const;
    void DrawCustomKScreen(CBitmapContext& aGc, const TRect& aR) const;
    void DrawPopup(CBitmapContext& aGc, const TRect& aR) const;
    void DrawSettingsOverlay(CBitmapContext& aGc, const TRect& aR) const;
    void DrawGuide(CBitmapContext& aGc, const TRect& aR) const;
    void DrawApplying(CBitmapContext& aGc, const TRect& aR) const;
    void DrawPageScreen(CBitmapContext& aGc, const TRect& aR) const;

    TInt DrawResultSummaryCard(CBitmapContext* aGc, TInt aX, TInt aY, TInt aW, const TRect& aClip) const;
    TInt DrawTelemetryCard(CBitmapContext* aGc, TInt aX, TInt aY, TInt aW, const TRect& aClip,
                           const TOcTelemetry& aTel, TBool aIsReset) const;
    TInt DrawBlocks(CBitmapContext& aGc, const TRect& aView, const TBlock* aB, TInt aN) const;
    TInt BuildBlocks(TBlock* aOut, TInt aMax) const;

    void RefreshLiveState();
    void RebuildClockItems(TInt aSelectK);
    void OpenPopupForK(TInt aK);
    void ExecutePopupChoiceL();
    TBool ResultWantsExitOnOk() const;

    void Move(TInt aDir);
    void ScrollBy(TInt aPixels);
    void EnsureRowVisible(TInt aRowIdx, TInt aRowStride, TInt aRowH, TInt aViewH);
    void GoScreen(TScreen aScr);

    void RunFastApplyL(TInt aK);
    void RunFastResetL();
    void RunAutoCalibL();
    void ToggleDvfsMaxL();

    TBool InputBlocked() const;
    TBool IsPageScreen() const;
    void ChangeLayout(TInt aDelta);
    void ChangeTheme(TInt aDelta);
    void ChangeFont(TInt aDelta, TBool aWrap);
    void ToggleFontBold();
    void TogglePanelFix();
    void CycleLanguage(TInt aDelta);

private:
    CFbsBitmap* iOffBmp;
    CFbsBitmapDevice* iOffDev;
    CFbsBitGc* iOffGc;
    TBool iBgrOrder;
    CPeriodic* iTicker;

    TLiveClockState iLive;
    TClockItem iClockItems[KMaxClockItems];
    TInt iClockCount;

    TScreen iScr;
    mutable TBool iCalibReadAll;
    TInt iSelFirstLang;
    TInt iSelMain;
    TInt iSelClock;
    TInt iSelSet;
    TInt iSelGuide;
    TInt iTopic;
    TInt iDetailK;

    TBool iPopup;
    TInt iPopK;
    TInt iPopCount;
    TInt iPopAct[5];
    TInt iPopSel;

    TInt iCustomVal;
    TBool iCustomTyping;

    mutable TInt iScroll;
    mutable TInt iContentH;
    mutable TInt iViewH;

    TInt iTickCount;
    mutable TBool iNeedMarquee;
    mutable TInt iMarqueeSpan;

    TInt iCalStep;
    TInt iCalTotal;
    TInt iCalTestingK;
    TInt iCalTestingMhz;
    TInt iCalBestPassMhz;
    TInt iCalHistMhz[KMaxCalibHist];
    TInt iCalHistK[KMaxCalibHist];
    TInt iCalHistCount;

    TBool iApplyingReset;
    TInt iApplyK;

    TInt iResKind;
    TInt iResK;
    TInt iResMhz;
    TInt iResMeasMhz;
    TInt iResStockMhz;
    TInt iResMaxPassK;
    TInt iResCeilK;
    TInt iResMaxRamMhz;
    TOcTelemetry iResTel;
    TInt iPErr;
    TInt iDErr;

    TBuf<64> iToast;
    mutable TBuf<96> iTmpA;
    mutable TBuf<140> iTmpB;
    mutable TBuf<80> iTmpC;
    mutable TBuf<96> iTmpD;

    TTime iBlockFrom;
    TBool iBlockSet;
    TBool iSk0Down;
    TBool iSk1Down;
    };

#endif
