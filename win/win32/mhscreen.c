/* NetHack 5.0 mhscreen.c */
/* NetHack may be freely redistributed.  See license for details. */

#include "winos.h"
#include "winMS.h"
#include "mhscreen.h"
#include "../share/uiview.h"

HFONT
mswin_sc_font(int px, int weight, BOOL serif)
{
    const char *name = serif ? "Palatino Linotype"
                       : (iflags.wc_font_menu && *iflags.wc_font_menu)
                           ? iflags.wc_font_menu
                           : TH_FONT_UI;

    return CreateFontA(-px, 0, 0, 0, weight, FALSE, FALSE, FALSE,
                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                       CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                       VARIABLE_PITCH | (serif ? FF_ROMAN : FF_SWISS), name);
}

void
mswin_sc_text(HDC hdc, const char *s, RECT *r, UINT how, COLORREF c)
{
    SetTextColor(hdc, c);
    DrawTextA(hdc, s, -1, r, how | DT_NOPREFIX);
}

void
mswin_sc_box(HDC hdc, const RECT *r, COLORREF fill, COLORREF edge, int pw)
{
    HBRUSH b = CreateSolidBrush(fill);
    HPEN p = CreatePen(PS_SOLID, pw, edge);
    HGDIOBJ ob = SelectObject(hdc, b), op = SelectObject(hdc, p);

    RoundRect(hdc, r->left, r->top, r->right, r->bottom, UIV_CORNER_GDI,
              UIV_CORNER_GDI);
    SelectObject(hdc, op);
    SelectObject(hdc, ob);
    DeleteObject(p);
    DeleteObject(b);
}

/* 'primary' is the accented one */
void
mswin_sc_button(HDC hdc, const RECT *rp, const char *label, boolean primary,
                boolean hot, boolean focus, boolean enabled, double s)
{
    RECT r = *rp;
    boolean lit = enabled && (hot || focus);
    COLORREF fill = (primary && enabled) ? SC_ACCENT
                                         : SC_SHADE(lit ? 18 : 8),
             ink = !enabled ? SC_LINE : primary ? SC_BG : SC_TEXT;

    mswin_sc_box(hdc, &r, fill,
                 focus ? SC_TEXT : (primary && enabled) ? fill : SC_LINE,
                 focus ? max(2, (int) (2 * s)) : 1);
    SetBkMode(hdc, TRANSPARENT);
    mswin_sc_text(hdc, label, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE,
                  ink);
}

boolean
mswin_sc_run(LPCTSTR name, WNDPROC proc, const int *result, HWND *shown,
             int caret_ms)
{
    HWND main = GetNHApp()->hMainWnd, bar, hWnd;
    int waiting = *result;
    WNDCLASS wc;
    MSG msg;

    if (!main)
        return FALSE;
    if (!GetClassInfo(GetNHApp()->hApp, name, &wc)) {
        ZeroMemory(&wc, sizeof wc);
        wc.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
        wc.lpfnWndProc = proc;
        wc.hInstance = GetNHApp()->hApp;
        wc.hCursor = LoadCursor(NULL, IDC_ARROW);
        wc.lpszClassName = name;
        if (!RegisterClass(&wc))
            return FALSE;
    }
    /* the menu bar stays hidden until the game starts */
    bar = FindWindowEx(main, NULL, TEXT("MSNHTopBar"), NULL);
    hWnd = CreateWindow(name, NULL,
                        WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS, 0, 0, 1, 1,
                        main, NULL, GetNHApp()->hApp, NULL);
    if (!hWnd)
        return FALSE;
    if (bar)
        ShowWindow(bar, SW_HIDE);
    *shown = hWnd;
    GetNHApp()->hPopupWnd = hWnd; /* the main window sends focus here */
    SetForegroundWindow(main);
    SetFocus(hWnd);
    if (caret_ms)
        SetTimer(hWnd, 1, caret_ms, NULL);
    {
        RECT rc;

        GetClientRect(main, &rc);
        SetWindowPos(hWnd, HWND_TOP, 0, 0, rc.right, rc.bottom, 0);
    }

    while (*result == waiting && GetMessage(&msg, NULL, 0, 0) > 0) {
        RECT want, have;

        TranslateMessage(&msg);
        DispatchMessage(&msg);
        /* keep filling the main window as it's resized */
        GetClientRect(main, &want);
        GetClientRect(hWnd, &have);
        if (!EqualRect(&want, &have))
            SetWindowPos(hWnd, HWND_TOP, 0, 0, want.right, want.bottom, 0);
    }

    GetNHApp()->hPopupWnd = NULL;
    DestroyWindow(hWnd);
    *shown = NULL;
    if (bar)
        ShowWindow(bar, SW_SHOW);
    SetFocus(main);
    return TRUE;
}
