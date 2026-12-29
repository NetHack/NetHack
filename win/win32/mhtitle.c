/* NetHack 5.0 mhtitle.c */
/* NetHack may be freely redistributed.  See license for details. */

/*
 * The title screen: the name, the splash art's dragon, and Play, About and
 * Exit, filling the main window before play begins.  It takes the menu
 * window's colours, so windowcolors applies to it.
 */

#include "winos.h"
#include "winMS.h"
#include "patchlevel.h"
#include "resource.h"
#include "mhtheme.h"
#include "mhtitle.h"
#include "../share/uiview.h"

extern COLORREF menu_bg_color, menu_fg_color;

#define TT_SHADE(pct) th_mix(menu_bg_color, menu_fg_color, pct)
#define TT_ACCENT \
    (iflags.wcolors[wcolor_menu].fg ? menu_fg_color : TH_ACCENT)

static const char *const tt_label[UIV_TITLE_NBTN] = { "Play", "About",
                                                      "Exit" };
static int tt_result = -1; /* the button chosen; -1 while waiting */
static int tt_focus, tt_hot;
static RECT tt_btn[UIV_TITLE_NBTN];

static HFONT
tt_font(int px, int weight)
{
    return CreateFontA(-px, 0, 0, 0, weight, FALSE, FALSE, FALSE,
                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                       CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                       VARIABLE_PITCH | FF_SWISS,
                       (iflags.wc_font_menu && *iflags.wc_font_menu)
                           ? iflags.wc_font_menu
                           : TH_FONT_UI);
}

static void
tt_text(HDC hdc, const char *s, RECT *r, UINT how, COLORREF c)
{
    SetTextColor(hdc, c);
    DrawTextA(hdc, s, -1, r, how | DT_NOPREFIX);
}

static void
tt_button(HDC hdc, int i, double s)
{
    boolean primary = (i == UIV_TITLE_PLAY),
            lit = (i == tt_hot || i == tt_focus);
    COLORREF fill = primary ? TT_ACCENT : TT_SHADE(lit ? 18 : 8),
             ink = primary ? menu_bg_color : menu_fg_color;
    HBRUSH br = CreateSolidBrush(fill);
    HPEN pen = CreatePen(PS_SOLID,
                         (i == tt_focus) ? max(2, (int) (2 * s)) : 1,
                         (i == tt_focus) ? menu_fg_color
                         : primary ? fill : TT_SHADE(25));
    HGDIOBJ ob = SelectObject(hdc, br), op = SelectObject(hdc, pen);
    RECT r = tt_btn[i];

    RoundRect(hdc, r.left, r.top, r.right, r.bottom, UIV_CORNER_GDI,
              UIV_CORNER_GDI);
    SelectObject(hdc, op);
    SelectObject(hdc, ob);
    DeleteObject(pen);
    DeleteObject(br);
    tt_text(hdc, tt_label[i], &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE,
            ink);
}

/* the dragon's part of the splash art, and the lettering above and beside
   it, which the title screen draws itself instead */
#define ART_X 63
#define ART_Y 74
#define ART_W 288
#define ART_H 166

static HBITMAP
tt_load_art(void)
{
    static const RECT lettering[3] = { { 0, 0, 440, ART_Y },
                                       { 0, ART_Y, 90, 90 },
                                       { 117, ART_Y, 440, 90 } };
    HBITMAP art = LoadBitmap(GetNHApp()->hApp, MAKEINTRESOURCE(IDB_SPLASH));
    HBRUSH key;
    HGDIOBJ old;
    HDC dc;
    int i;

    if (!art)
        return art;
    dc = CreateCompatibleDC(NULL);
    old = SelectObject(dc, art);
    key = CreateSolidBrush(TILE_BK_COLOR);
    for (i = 0; i < SIZE(lettering); i++)
        FillRect(dc, &lettering[i], key);
    DeleteObject(key);
    SelectObject(dc, old);
    DeleteDC(dc);
    return art;
}

/* "NetHack 5.0.1" over the dragon, both centred above 'bottom' */
static void
tt_art(HDC hdc, int w, int bottom, double s)
{
    static HBITMAP art;
    int titleh = (int) (150 * s), dw, dh, y, off = max(2, (int) (4 * s));
    double k;
    HFONT f;
    HGDIOBJ of;
    char buf[BUFSZ];
    RECT r;

    if (!art)
        art = tt_load_art();
    k = min(2.2 * s, min(0.9 * w / ART_W, (bottom - titleh - 40 * s) / ART_H));
    if (k < 0)
        k = 0;
    dw = (int) (ART_W * k), dh = (int) (ART_H * k);
    y = max(0, (bottom - titleh - dh) / 2);

    f = CreateFontA(-(int) (120 * s), 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                    DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                    ANTIALIASED_QUALITY, VARIABLE_PITCH | FF_ROMAN,
                    "Palatino Linotype");
    of = SelectObject(hdc, f);
    Sprintf(buf, "NetHack %d.%d.%d", VERSION_MAJOR, VERSION_MINOR,
            PATCHLEVEL);
    SetRect(&r, off, y + off, w + off, y + titleh + off);
    tt_text(hdc, buf, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE,
            RGB(0, 0, 0));
    OffsetRect(&r, -off, -off);
    tt_text(hdc, buf, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE,
            TT_ACCENT);
    SelectObject(hdc, of);
    DeleteObject(f);

    if (art && dh > 0) {
        HDC adc = CreateCompatibleDC(hdc);
        HGDIOBJ oa = SelectObject(adc, art);

        SetStretchBltMode(hdc, COLORONCOLOR);
        (*GetNHApp()->lpfnTransparentBlt)(hdc, (w - dw) / 2, y + titleh, dw,
                                          dh, adc, ART_X, ART_Y, ART_W, ART_H,
                                          TILE_BK_COLOR);
        SelectObject(adc, oa);
        DeleteDC(adc);
    }
}

static void
tt_paint(HDC hdc, int w, int h)
{
    int r[UIV_TITLE_NBTN][4], i;
    double s = uiv_scr_scale(w, h);
    HFONT btn = tt_font(max(11, (int) (19 * s)), FW_SEMIBOLD),
          small = tt_font(max(10, (int) (13 * s)), FW_NORMAL);
    HGDIOBJ of = SelectObject(hdc, btn);
    HBRUSH bg = CreateSolidBrush(menu_bg_color);
    const char *banner[4];
    RECT all, t;

    SetRect(&all, 0, 0, w, h);
    FillRect(hdc, &all, bg);
    DeleteObject(bg);
    SetBkMode(hdc, TRANSPARENT);

    uiv_title_buttons(w, h, r);
    for (i = 0; i < UIV_TITLE_NBTN; i++)
        SetRect(&tt_btn[i], r[i][0], r[i][1], r[i][2], r[i][3]);

    tt_art(hdc, w, tt_btn[UIV_TITLE_PLAY].top, s);

    SelectObject(hdc, btn);
    for (i = 0; i < UIV_TITLE_NBTN; i++)
        tt_button(hdc, i, s);

    SelectObject(hdc, small);
    banner[0] = COPYRIGHT_BANNER_A;
    banner[1] = COPYRIGHT_BANNER_B;
    banner[2] = nomakedefs.copyright_banner_c;
    banner[3] = COPYRIGHT_BANNER_D;
    for (i = 0; i < 4; i++) {
        SetRect(&t, 0, h - (int) ((4 - i) * 16 * s) - 4, w,
                h - (int) ((3 - i) * 16 * s) - 4);
        while (banner[i] && *banner[i] == ' ')
            banner[i]++;
        if (banner[i])
            tt_text(hdc, banner[i], &t,
                    DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOCLIP,
                    TT_SHADE(55));
    }
    SelectObject(hdc, of);
    DeleteObject(btn);
    DeleteObject(small);
}

static int
tt_hit(LPARAM lParam)
{
    POINT pt;
    int i;

    pt.x = GET_X_LPARAM(lParam), pt.y = GET_Y_LPARAM(lParam);
    for (i = 0; i < UIV_TITLE_NBTN; i++)
        if (PtInRect(&tt_btn[i], pt))
            return i;
    return -1;
}

static void
tt_choose(HWND hWnd, int i)
{
    if (i == UIV_TITLE_ABOUT) {
        SendMessage(GetNHApp()->hMainWnd, WM_COMMAND,
                    MAKEWPARAM(IDM_ABOUT, 0), 0);
        SetFocus(hWnd);
    } else {
        tt_result = i;
    }
}

static LRESULT CALLBACK
tt_proc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps), mdc;
        HBITMAP bmp;
        HGDIOBJ old;
        RECT rc;

        GetClientRect(hWnd, &rc);
        /* draw off screen, then copy, so nothing flickers */
        mdc = CreateCompatibleDC(hdc);
        bmp = CreateCompatibleBitmap(hdc, rc.right, rc.bottom);
        old = SelectObject(mdc, bmp);
        tt_paint(mdc, rc.right, rc.bottom);
        BitBlt(hdc, 0, 0, rc.right, rc.bottom, mdc, 0, 0, SRCCOPY);
        SelectObject(mdc, old);
        DeleteObject(bmp);
        DeleteDC(mdc);
        EndPaint(hWnd, &ps);
        return 0;
    }
    case WM_MOUSEMOVE: {
        int hot = tt_hit(lParam);

        if (hot != tt_hot) {
            tt_hot = hot;
            if (hot >= 0)
                tt_focus = hot;
            InvalidateRect(hWnd, NULL, FALSE);
        }
        return 0;
    }
    case WM_LBUTTONUP: {
        int at = tt_hit(lParam);

        if (at >= 0)
            tt_choose(hWnd, at);
        return 0;
    }
    case WM_KEYDOWN:
        if (wParam == VK_LEFT || wParam == VK_UP
            || (wParam == VK_TAB && GetKeyState(VK_SHIFT) < 0))
            tt_focus = (tt_focus + UIV_TITLE_NBTN - 1) % UIV_TITLE_NBTN;
        else if (wParam == VK_RIGHT || wParam == VK_DOWN || wParam == VK_TAB)
            tt_focus = (tt_focus + 1) % UIV_TITLE_NBTN;
        else if (wParam == VK_RETURN || wParam == VK_SPACE)
            tt_choose(hWnd, tt_focus);
        else if (wParam == VK_ESCAPE)
            tt_choose(hWnd, UIV_TITLE_EXIT);
        InvalidateRect(hWnd, NULL, FALSE);
        return 0;
    case WM_CHAR:
        switch (tolower((int) wParam)) {
        case 'p':
            tt_choose(hWnd, UIV_TITLE_PLAY);
            break;
        case 'a':
            tt_choose(hWnd, UIV_TITLE_ABOUT);
            break;
        case 'q':
            tt_choose(hWnd, UIV_TITLE_EXIT);
            break;
        }
        return 0;
    }
    return DefWindowProc(hWnd, msg, wParam, lParam);
}

void
mswin_title_screen(void)
{
    static boolean registered;
    HWND main = GetNHApp()->hMainWnd, hWnd;
    MSG msg;

    if (!registered) {
        WNDCLASS wc;

        ZeroMemory(&wc, sizeof wc);
        wc.style = CS_HREDRAW | CS_VREDRAW;
        wc.lpfnWndProc = tt_proc;
        wc.hInstance = GetNHApp()->hApp;
        wc.hCursor = LoadCursor(NULL, IDC_ARROW);
        wc.lpszClassName = TEXT("MSNHTitle");
        RegisterClass(&wc);
        registered = TRUE;
    }
    hWnd = CreateWindow(TEXT("MSNHTitle"), NULL,
                        WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS, 0, 0, 1, 1,
                        main, NULL, GetNHApp()->hApp, NULL);
    if (!hWnd)
        return; /* just play */

    mswin_play_again = FALSE; /* Exit means exit */
    tt_result = -1;
    tt_focus = UIV_TITLE_PLAY, tt_hot = -1;
    GetNHApp()->hPopupWnd = hWnd; /* the main window sends focus here */
    SetForegroundWindow(main);
    SetFocus(hWnd);

    while (tt_result < 0 && GetMessage(&msg, NULL, 0, 0) > 0) {
        RECT want, have;

        TranslateMessage(&msg);
        DispatchMessage(&msg);
        /* keep filling the main window, above the menu bar, as it's
           resized */
        GetClientRect(main, &want);
        GetClientRect(hWnd, &have);
        if (!EqualRect(&want, &have))
            SetWindowPos(hWnd, HWND_TOP, 0, 0, want.right, want.bottom, 0);
    }

    GetNHApp()->hPopupWnd = NULL;
    DestroyWindow(hWnd);
    SetFocus(main);
    if (tt_result != UIV_TITLE_PLAY)
        bail((char *) 0); /* nothing started, nothing to save */
    mswin_play_again = TRUE; /* from now on, a finished game comes back */
}
