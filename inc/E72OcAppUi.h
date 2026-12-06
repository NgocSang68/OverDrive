#ifndef E72OCAPPUI_H
#define E72OCAPPUI_H

#include <aknappui.h>

class CE72OcContainer;   // Che do Danh cho nha phat trien (giu nguyen giao dien listbox + thu nghiem)
class CE72OcMainView;    // v45: Giao dien chinh toan man hinh 320x240 / 240x320 khong giat nhoe

class CE72OcAppUi : public CAknAppUi
    {
public:
    void ConstructL();
    ~CE72OcAppUi();

    // Chuyen man hinh hoan lai qua CIdle de khong huy control ngay trong stack xu ly phim
    void RequestDev();
    void RequestMain();

    // Chong bam doi 150ms cho ca phim mem Trai (Select) va Phai (Back) giua CBA va OfferKeyEventL
    void HandleSelectDebouncedL();
    void HandleBackL();

private:
    void HandleCommandL(TInt aCommand);
    void HandleResourceChangeL(TInt aType);
    void HandleForegroundEventL(TBool aForeground);
    void ShowMainL();
    void ShowDevL();
    void SetChromeVisible(TBool aVisible);
    void StartIdleL();
    void DoPendingL();
    static TInt IdleCb(TAny* aPtr);

private:
    CE72OcMainView* iMain;
    CE72OcContainer* iDev;
    CIdle* iIdle;
    TInt iPending;           // 0: khong, 1: sang Dev, 2: ve Main
    TTime iLastBack;
    TBool iLastBackSet;
    TTime iLastSel;
    TBool iLastSelSet;
    };

#endif
