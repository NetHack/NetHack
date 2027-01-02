/* NetHack 5.0 mhcharsel.c */
/* NetHack may be freely redistributed.  See license for details. */

/*
 * The name, character and saved-games screens.  They take the place of the
 * "Who are you?" box and the player selection dialog, fill the main
 * window, and work with the mouse or the keyboard alone.
 *
 * The character screen keeps the game's rules about which choices go
 * together: role first, then race, gender and alignment, each limited by
 * the ones before it.  Choices that don't fit are shown dimmed, and
 * pointing at one says why.
 */

#include "win10.h"
#include "winos.h"
#include "winMS.h"
#include "mhcharsel.h"
#include "mhdlg.h"
#include "mhscreen.h"
#include "../share/uiview.h"

#define CS_NAME 0 /* asking for a name */
#define CS_CHAR 1 /* choosing role, race, gender, alignment */

/* the groups of choices, then the other things that can have focus */
#define G_ROLE UIV_CS_ROLE
#define G_RACE UIV_CS_RACE
#define G_GEND UIV_CS_GEND
#define G_ALIGN UIV_CS_ALIGN
#define G_NGRP UIV_CS_NGRP
#define G_BTN 4 /* the row of buttons */
#define G_BOX 5 /* the name box */

#define B_BACK UIV_CSB_BACK
#define B_RANDOM UIV_CSB_RANDOM
#define B_PLAY UIV_CSB_PLAY
#define B_N UIV_CSB_N

#define MAXROWS UIV_CS_MAXROWS
#define cs_n uiv_cs_n /* how many choices in each group (shared) */

static HWND cs_hwnd;
static int cs_mode;
static int cs_result = -1;      /* 1 go on, 0 back; -1 while waiting */
static int cs_fg = G_ROLE;      /* the focus: a group, G_BTN or G_BOX */
static int cs_fb = B_PLAY;      /* ... the button, when it's G_BTN */
static int cs_lastgrp = G_ROLE; /* where Up from the buttons goes */
static int cs_lastmid = G_RACE; /* where Right from the roles goes */
static int cs_hg = -1, cs_hi = -1; /* what's under the mouse */
static int cs_dg = -1, cs_di = -1; /* what the mouse is pressing */
static RECT cs_row[G_NGRP][MAXROWS], cs_panel[G_NGRP], cs_info;
static RECT cs_btn[B_N], cs_box;
static char cs_name[PL_NSIZ];
static boolean cs_caret = TRUE;
static void (*cs_rnd)(void *);
static void *cs_rnd_arg;

static const char *const cs_btn_label[2][B_N] = {
    { "Back", "", "Continue" },
    { "Back", "Random", "Play" },
};

/*
 * the rules and the words are in win/share/uiview.c
 */

#define cs_value uiv_cs_value
#define cs_ok uiv_cs_ok
#define cs_fix uiv_cs_fix
#define cs_pick uiv_cs_pick
#define cs_role_name uiv_cs_role_name
#define cs_label uiv_cs_label
#define cs_why_not uiv_cs_why_not

/*
 * moving about
 */

static void
cs_focus_group(int g)
{
    cs_fg = g;
    cs_lastgrp = g;
    if (g != G_ROLE)
        cs_lastmid = g;
}

static boolean
cs_btn_used(int b)
{
    return cs_mode == CS_CHAR || b != B_RANDOM;
}

static void
cs_focus_btn(int b)
{
    cs_fg = G_BTN;
    cs_fb = b;
}

static int
cs_next_btn(int dir)
{
    int b = cs_fb;

    do
        b = (b + B_N + dir) % B_N;
    while (!cs_btn_used(b));
    return b;
}

#define cs_step uiv_cs_step

static boolean
cs_move(int g, int dir)
{
    int i = cs_step(g, cs_value(g), dir);

    return i >= 0 && cs_pick(g, i);
}

/* Tab and Shift+Tab: through the groups, then the buttons */
static void
cs_tab(int dir)
{
    static const int stops[2][7] = {
        { G_BOX, 10 + B_PLAY, 10 + B_BACK, -1 },
        { G_ROLE, G_RACE, G_GEND, G_ALIGN, 10 + B_PLAY, 10 + B_RANDOM,
          10 + B_BACK },
    };
    const int *st = stops[cs_mode];
    int n = (cs_mode == CS_NAME) ? 3 : 7, cur = 0, k;

    for (k = 0; k < n; k++)
        if ((cs_fg == G_BTN) ? st[k] == 10 + cs_fb : st[k] == cs_fg)
            cur = k;
    k = st[(cur + n + dir) % n];
    if (k >= 10)
        cs_focus_btn(k - 10);
    else if (k == G_BOX)
        cs_fg = G_BOX;
    else
        cs_focus_group(k);
}

/* the name, with spaces trimmed off both ends */
static void
cs_trimmed(char *out)
{
    const char *p = cs_name;
    size_t n;

    while (*p == ' ')
        p++;
    Strcpy(out, p);
    n = strlen(out);
    while (n > 0 && out[n - 1] == ' ')
        out[--n] = '\0';
}

static void
cs_activate(int b)
{
    if (b == B_BACK) {
        cs_result = 0;
    } else if (b == B_RANDOM) {
        if (cs_mode == CS_CHAR && cs_rnd) {
            (*cs_rnd)(cs_rnd_arg);
            cs_fix();
        }
    } else if (cs_mode == CS_NAME) {
        char t[PL_NSIZ];

        cs_trimmed(t);
        if (*t)
            cs_result = 1;
    } else {
        cs_result = 1;
    }
    InvalidateRect(cs_hwnd, NULL, FALSE);
}

/*
 * where things go (win/share/uiview.c)
 */

static double
cs_scale(int w, int h)
{
    return uiv_cs_scale(w, h);
}

#define S(v) ((int) ((v) * s + 0.5))

static void
cs_rect(RECT *r, const int q[4])
{
    SetRect(r, q[0], q[1], q[2], q[3]);
}

static void
cs_layout(int w, int h, int *ptop)
{
    struct uiv_cs_layout L;
    int g, i;

    uiv_cs_layout(&L, w, h, cs_mode == CS_NAME);
    *ptop = L.top;
    for (g = 0; g < G_NGRP; g++) {
        cs_rect(&cs_panel[g], L.panel[g]);
        for (i = 0; i < cs_n[g] && i < MAXROWS; i++)
            cs_rect(&cs_row[g][i], L.row[g][i]);
    }
    cs_rect(&cs_info, L.info);
    cs_rect(&cs_box, L.box);
    for (i = 0; i < B_N; i++)
        cs_rect(&cs_btn[i], L.btn[i]);
}

static void
fill_back(HDC hdc, int w, int h)
{
    HBRUSH b = CreateSolidBrush(SC_BG);
    RECT r;

    SetRect(&r, 0, 0, w, h);
    FillRect(hdc, &r, b);
    DeleteObject(b);
}

/* a wrapped paragraph from r->top down; moves r->top past it */
static void
cs_para(HDC hdc, const char *t, RECT *r, COLORREF c)
{
    RECT m = *r;

    DrawTextA(hdc, t, -1, &m, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
    m.right = r->right;
    SetTextColor(hdc, c);
    DrawTextA(hdc, t, -1, &m, DT_WORDBREAK | DT_NOPREFIX);
    r->top = m.bottom;
}

static void
cs_hints(HDC hdc, int w, int h, double s, const char *t)
{
    RECT r;

    SetRect(&r, 0, h - S(34), w, h - S(10));
    mswin_sc_text(hdc, t, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE,
                  SC_DIM);
}

static void
cs_paint_buttons(HDC hdc, double s)
{
    int b;

    for (b = 0; b < B_N; b++) {
        boolean ok = TRUE;

        if (!cs_btn_used(b))
            continue;
        if (b == B_PLAY && cs_mode == CS_NAME) {
            char t[PL_NSIZ];

            cs_trimmed(t);
            ok = (*t != '\0');
        }
        mswin_sc_button(hdc, &cs_btn[b], cs_btn_label[cs_mode][b],
                        b == B_PLAY, cs_hg == G_BTN && cs_hi == b,
                        cs_fg == G_BTN && cs_fb == b, ok, s);
    }
}

static void
cs_paint_name(HDC hdc, int w, int h, double s)
{
    HFONT big = mswin_sc_font(S(60), FW_BOLD, TRUE),
          sub = mswin_sc_font(max(10, S(17)), FW_NORMAL, FALSE),
          txt = mswin_sc_font(max(11, S(26)), FW_SEMIBOLD, FALSE),
          btn = mswin_sc_font(max(11, S(19)), FW_SEMIBOLD, FALSE),
          small = mswin_sc_font(max(10, S(14)), FW_NORMAL, FALSE);
    HGDIOBJ of;
    RECT r;
    int top;
    boolean focus = (cs_fg == G_BOX);

    cs_layout(w, h, &top);

    of = SelectObject(hdc, big);
    SetRect(&r, 0, top, w, top + S(76));
    mswin_sc_text(hdc, "Who are you?", &r,
                  DT_CENTER | DT_BOTTOM | DT_SINGLELINE, SC_ACCENT);

    /* the box */
    mswin_sc_box(hdc, &cs_box, SC_PANEL, focus ? SC_ACCENT : SC_LINE,
             focus ? max(2, S(2)) : 1);
    SelectObject(hdc, txt);
    r = cs_box;
    r.left += S(18), r.right -= S(18);
    if (cs_name[0]) {
        SIZE sz;
        int n = (int) strlen(cs_name);

        SetTextColor(hdc, SC_TEXT);
        DrawTextA(hdc, cs_name, n, &r,
                  DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        GetTextExtentPoint32A(hdc, cs_name, n, &sz);
        r.left += sz.cx + S(2);
    } else {
        SetTextColor(hdc, SC_LINE);
        DrawTextA(hdc, "Enter a name", -1, &r,
                  DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    }
    if (focus && cs_caret) {
        RECT c;

        SetRect(&c, r.left, cs_box.top + S(14), r.left + max(2, S(2)),
                cs_box.bottom - S(14));
        {
            HBRUSH b = CreateSolidBrush(SC_ACCENT);

            FillRect(hdc, &c, b);
            DeleteObject(b);
        }
    }

    SelectObject(hdc, sub);
    SetRect(&r, 0, cs_box.bottom + S(10), w, cs_box.bottom + S(36));
    mswin_sc_text(hdc, "If this hero has a saved game, it will carry on "
                       "from there.",
                  &r, DT_CENTER | DT_TOP | DT_SINGLELINE, SC_DIM);

    SelectObject(hdc, btn);
    cs_paint_buttons(hdc, s);

    SelectObject(hdc, small);
    cs_hints(hdc, w, h, s,
             "Type a name        Enter: continue        Esc: back");

    SelectObject(hdc, of);
    DeleteObject(big);
    DeleteObject(sub);
    DeleteObject(txt);
    DeleteObject(btn);
    DeleteObject(small);
}

static void
cs_paint_group(HDC hdc, int g, double s, HFONT head, HFONT row, HFONT rowb)
{
    static const char *const title[G_NGRP] = {
        "Role", "Race", "Gender", "Alignment"
    };
    RECT *p = &cs_panel[g], r;
    boolean focus = (cs_fg == g);
    int i, sel = cs_value(g);
    char buf[BUFSZ];

    mswin_sc_box(hdc, p, SC_PANEL, focus ? SC_ACCENT : SC_LINE,
             focus ? max(2, S(2)) : 1);
    SelectObject(hdc, head);
    SetRect(&r, p->left + S(16), p->top + S(6), p->right - S(12),
            p->top + S(36));
    SetTextColor(hdc, SC_ACCENT);
    DrawTextA(hdc, title[g], -1, &r,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);

    for (i = 0; i < cs_n[g] && i < MAXROWS; i++) {
        boolean ok = cs_ok(g, i), hot = (cs_hg == g && cs_hi == i);
        COLORREF ink;

        r = cs_row[g][i];
        if (i == sel) {
            mswin_sc_box(hdc, &r, SC_ACCENT,
                     focus ? SC_TEXT : SC_ACCENT,
                     focus ? max(2, S(2)) : 1);
            ink = SC_BG;
        } else if (hot && ok) {
            mswin_sc_box(hdc, &r, SC_HEADER, SC_HEADER, 1);
            ink = SC_TEXT;
        } else {
            ink = ok ? SC_TEXT : SC_LINE;
        }
        SelectObject(hdc, i == sel ? rowb : row);
        r.left += S(12);
        SetTextColor(hdc, ink);
        DrawTextA(hdc, cs_label(g, i, buf), -1, &r,
                  DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        if (!ok && hot) {
            /* a small cross to say "not with these choices" */
            r.right -= S(10);
            SetTextColor(hdc, RGB(200, 96, 80));
            DrawTextA(hdc, "x", 1, &r,
                      DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        }
    }
}

/* the right-hand panel: about the role pointed at, or the one chosen */
static void
cs_paint_info(HDC hdc, double s, HFONT name, HFONT head, HFONT body,
              HFONT note)
{
    RECT r = cs_info, line;
    int rl = (cs_hg == G_ROLE && cs_hi >= 0) ? cs_hi : flags.initrole;
    char buf[BUFSZ];

    mswin_sc_box(hdc, &r, SC_PANEL, SC_LINE, 1);
    r.left += S(22), r.right -= S(22), r.top += S(16);

    SelectObject(hdc, name);
    line = r;
    line.bottom = line.top + S(42);
    SetTextColor(hdc, SC_ACCENT);
    DrawTextA(hdc, cs_role_name(rl), -1, &line,
              DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    r.top = line.bottom;

    /* the words are shared with the SDL port (fxview.c) */
    SelectObject(hdc, body);
    uiv_cs_info(rl, UIV_CSI_STARTS, buf);
    cs_para(hdc, buf, &r, SC_DIM);
    r.top += S(12);

    uiv_cs_info(rl, UIV_CSI_BLURB, buf);
    if (*buf) {
        cs_para(hdc, buf, &r, SC_TEXT);
        r.top += S(16);
    }

    /* what the role allows, from the game's own rules */
    SelectObject(hdc, head);
    cs_para(hdc, "Races", &r, SC_ACCENT);
    SelectObject(hdc, body);
    uiv_cs_info(rl, UIV_CSI_RACES, buf);
    cs_para(hdc, buf, &r, SC_TEXT);
    r.top += S(8);

    SelectObject(hdc, head);
    cs_para(hdc, "Alignments", &r, SC_ACCENT);
    SelectObject(hdc, body);
    uiv_cs_info(rl, UIV_CSI_ALIGNS, buf);
    cs_para(hdc, buf, &r, SC_TEXT);
    uiv_cs_info(rl, UIV_CSI_GENDER, buf);
    if (*buf)
        cs_para(hdc, buf, &r, SC_DIM);
    r.top += S(8);

    SelectObject(hdc, head);
    cs_para(hdc, "Gods", &r, SC_ACCENT);
    SelectObject(hdc, body);
    uiv_cs_info(rl, UIV_CSI_GODS, buf);
    cs_para(hdc, buf, &r, SC_TEXT);

    /* pointing at a choice that doesn't fit: say why */
    if (cs_hg >= G_RACE && cs_hg < G_NGRP && cs_hi >= 0
        && !cs_ok(cs_hg, cs_hi)) {
        cs_why_not(cs_hg, cs_hi, buf);
        SelectObject(hdc, note);
        line = cs_info;
        line.left += S(22), line.right -= S(22);
        line.bottom -= S(16);
        line.top = line.bottom - S(26);
        SetTextColor(hdc, RGB(232, 128, 106));
        DrawTextA(hdc, buf, -1, &line,
                  DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX
                      | DT_END_ELLIPSIS);
    }
}

static void
cs_paint_char(HDC hdc, int w, int h, double s)
{
    HFONT big = mswin_sc_font(S(48), FW_BOLD, TRUE),
          sub = mswin_sc_font(max(10, S(19)), FW_NORMAL, FALSE),
          head = mswin_sc_font(max(10, S(16)), FW_BOLD, FALSE),
          row = mswin_sc_font(max(10, S(17)), FW_NORMAL, FALSE),
          rowb = mswin_sc_font(max(10, S(17)), FW_SEMIBOLD, FALSE),
          name = mswin_sc_font(S(32), FW_BOLD, TRUE),
          body = mswin_sc_font(max(10, S(15)), FW_NORMAL, FALSE),
          btn = mswin_sc_font(max(11, S(19)), FW_SEMIBOLD, FALSE),
          small = mswin_sc_font(max(10, S(14)), FW_NORMAL, FALSE);
    HGDIOBJ of;
    RECT r;
    int top, g;
    char buf[BUFSZ];

    cs_layout(w, h, &top);

    of = SelectObject(hdc, big);
    SetRect(&r, 0, top, w, top + S(62));
    mswin_sc_text(hdc, "Create your hero", &r,
                  DT_CENTER | DT_VCENTER | DT_SINGLELINE, SC_ACCENT);
    /* the hero as chosen so far */
    SelectObject(hdc, sub);
    uiv_cs_hero_line(buf);
    SetRect(&r, 0, top + S(64), w, top + S(94));
    mswin_sc_text(hdc, buf, &r,
                  DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS,
                  SC_TEXT);

    for (g = 0; g < G_NGRP; g++)
        cs_paint_group(hdc, g, s, head, row, rowb);
    cs_paint_info(hdc, s, name, head, body, rowb);

    SelectObject(hdc, btn);
    cs_paint_buttons(hdc, s);

    SelectObject(hdc, small);
    cs_hints(hdc, w, h, s,
             "Arrows or mouse: choose      Tab: next      Enter: play      "
             "*: random      Esc: back");

    SelectObject(hdc, of);
    DeleteObject(big);
    DeleteObject(sub);
    DeleteObject(head);
    DeleteObject(row);
    DeleteObject(rowb);
    DeleteObject(name);
    DeleteObject(body);
    DeleteObject(btn);
    DeleteObject(small);
}

static void
cs_paint(HWND hWnd, HDC hdc)
{
    RECT cr;
    int w, h;
    double s;
    HDC mdc;
    HBITMAP mbm;
    HGDIOBJ omb;

    GetClientRect(hWnd, &cr);
    w = cr.right, h = cr.bottom;
    if (w <= 0 || h <= 0)
        return;
    s = cs_scale(w, h);

    /* draw off screen, then copy, so nothing flickers */
    mdc = CreateCompatibleDC(hdc);
    mbm = CreateCompatibleBitmap(hdc, w, h);
    omb = SelectObject(mdc, mbm);
    fill_back(mdc, w, h);
    SetBkMode(mdc, TRANSPARENT);
    if (cs_mode == CS_NAME)
        cs_paint_name(mdc, w, h, s);
    else
        cs_paint_char(mdc, w, h, s);
    BitBlt(hdc, 0, 0, w, h, mdc, 0, 0, SRCCOPY);
    SelectObject(mdc, omb);
    DeleteObject(mbm);
    DeleteDC(mdc);
}

#undef S

/*
 * input
 */

/* what's at (x, y): sets *g to a group, G_BTN or G_BOX; returns the
   row or button, or -1 for nothing */
static int
cs_hit(int x, int y, int *g)
{
    POINT pt;
    int i, k;

    pt.x = x, pt.y = y;
    for (i = 0; i < B_N; i++)
        if (cs_btn_used(i) && PtInRect(&cs_btn[i], pt)) {
            *g = G_BTN;
            return i;
        }
    if (cs_mode == CS_NAME) {
        if (PtInRect(&cs_box, pt)) {
            *g = G_BOX;
            return 0;
        }
    } else {
        for (k = 0; k < G_NGRP; k++)
            for (i = 0; i < cs_n[k] && i < MAXROWS; i++)
                if (PtInRect(&cs_row[k][i], pt)) {
                    *g = k;
                    return i;
                }
    }
    *g = -1;
    return -1;
}

static void
cs_type(WPARAM ch)
{
    size_t n = strlen(cs_name);

    if (ch == 8) { /* Backspace */
        if (n)
            cs_name[n - 1] = '\0';
    } else if (ch == 127) { /* Ctrl+Backspace: the lot */
        cs_name[0] = '\0';
    } else if (ch == 22) { /* Ctrl+V */
        if (OpenClipboard(cs_hwnd)) {
            HANDLE hd = GetClipboardData(CF_TEXT);
            const char *p = hd ? (const char *) GlobalLock(hd) : NULL;

            if (p) {
                for (; *p && n < sizeof cs_name - 1; p++)
                    if (*p >= ' ' && *p <= '~')
                        cs_name[n++] = *p;
                cs_name[n] = '\0';
                GlobalUnlock(hd);
            }
            CloseClipboard();
        }
    } else if (ch >= ' ' && ch <= '~') {
        if (n == 0 && ch == ' ')
            return;
        if (n < sizeof cs_name - 1)
            cs_name[n] = (char) ch, cs_name[n + 1] = '\0';
    } else {
        return;
    }
    cs_fg = G_BOX;
    cs_caret = TRUE;
    SetTimer(cs_hwnd, 1, GetCaretBlinkTime(), NULL); /* restart blink */
    InvalidateRect(cs_hwnd, NULL, FALSE);
}

/* a letter on the character screen: the next choice in the focused
   group (the roles, from the buttons) that starts with it */
static void
cs_letter(int c)
{
    int g = (cs_fg < G_NGRP) ? cs_fg : G_ROLE,
        i = uiv_cs_letter(g, c);

    if (i >= 0) {
        cs_pick(g, i);
        cs_focus_group(g);
        InvalidateRect(cs_hwnd, NULL, FALSE);
    }
}

static void
cs_key(WPARAM vk)
{
    boolean shift = (GetKeyState(VK_SHIFT) < 0);
    int g = cs_fg;

    switch (vk) {
    case VK_ESCAPE:
        cs_activate(B_BACK);
        return;
    case VK_RETURN:
        cs_activate(g == G_BTN ? cs_fb : B_PLAY);
        return;
    case VK_SPACE:
        if (g == G_BTN)
            cs_activate(cs_fb);
        return; /* in the name box, WM_CHAR types it */
    case VK_TAB:
        cs_tab(shift ? -1 : 1);
        break;
    case VK_UP:
        if (g == G_BTN)
            cs_fg = (cs_mode == CS_NAME) ? G_BOX : cs_lastgrp;
        else if (g < G_NGRP && !cs_move(g, -1)) {
            if (g == G_GEND)
                cs_focus_group(G_RACE);
            else if (g == G_ALIGN)
                cs_focus_group(G_GEND);
        }
        break;
    case VK_DOWN:
        if (g == G_BOX) {
            cs_focus_btn(B_PLAY);
        } else if (g < G_NGRP && !cs_move(g, 1)) {
            if (g == G_RACE)
                cs_focus_group(G_GEND);
            else if (g == G_GEND)
                cs_focus_group(G_ALIGN);
            else
                cs_focus_btn(B_PLAY);
        }
        break;
    case VK_LEFT:
        if (g == G_BTN)
            cs_focus_btn(cs_next_btn(-1));
        else if (g > G_ROLE && g < G_NGRP)
            cs_focus_group(G_ROLE);
        break;
    case VK_RIGHT:
        if (g == G_BTN)
            cs_focus_btn(cs_next_btn(1));
        else if (g == G_ROLE)
            cs_focus_group(cs_lastmid);
        break;
    case VK_HOME:
    case VK_END:
        if (g < G_NGRP) {
            int i = (vk == VK_HOME) ? cs_step(g, -1, 1)
                                    : cs_step(g, cs_n[g], -1);

            if (i >= 0)
                cs_pick(g, i);
        }
        break;
    default:
        return;
    }
    InvalidateRect(cs_hwnd, NULL, FALSE);
}

static LRESULT CALLBACK
cs_proc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);

        cs_paint(hWnd, hdc);
        EndPaint(hWnd, &ps);
        return 0;
    }
    case WM_TIMER:
        if (cs_mode == CS_NAME) {
            cs_caret = !cs_caret;
            InvalidateRect(hWnd, &cs_box, FALSE);
        }
        return 0;
    case WM_MOUSEMOVE: {
        int g, i = cs_hit(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam), &g);

        if (g != cs_hg || i != cs_hi) {
            TRACKMOUSEEVENT tme;

            cs_hg = g, cs_hi = i;
            if (g == G_BTN && cs_dg < 0)
                cs_focus_btn(i); /* as on the title screen */
            tme.cbSize = sizeof tme;
            tme.dwFlags = TME_LEAVE;
            tme.hwndTrack = hWnd;
            tme.dwHoverTime = 0;
            TrackMouseEvent(&tme);
            InvalidateRect(hWnd, NULL, FALSE);
        }
        return 0;
    }
    case WM_MOUSELEAVE:
        if (cs_hg >= 0) {
            cs_hg = cs_hi = -1;
            InvalidateRect(hWnd, NULL, FALSE);
        }
        return 0;
    case WM_SETCURSOR:
        if (LOWORD(lParam) == HTCLIENT) {
            LPCTSTR cur = IDC_ARROW;

            if (cs_hg == G_BOX)
                cur = IDC_IBEAM;
            else if (cs_hg == G_BTN
                     || (cs_hg >= 0 && cs_hg < G_NGRP
                         && cs_ok(cs_hg, cs_hi)))
                cur = IDC_HAND;
            SetCursor(LoadCursor(NULL, cur));
            return TRUE;
        }
        break;
    case WM_LBUTTONDOWN:
        SetFocus(hWnd);
        cs_di = cs_hit(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam), &cs_dg);
        if (cs_dg == G_BOX) {
            cs_fg = G_BOX;
            cs_dg = cs_di = -1;
        } else if (cs_dg >= 0 && cs_dg < G_NGRP) {
            /* a choice takes at once, if it fits */
            if (cs_pick(cs_dg, cs_di))
                cs_focus_group(cs_dg);
            else
                MessageBeep(0);
            cs_dg = cs_di = -1;
        } else if (cs_dg == G_BTN) {
            SetCapture(hWnd);
        }
        InvalidateRect(hWnd, NULL, FALSE);
        return 0;
    case WM_LBUTTONUP: {
        int wasg = cs_dg, was = cs_di, g,
            at = cs_hit(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam), &g);

        cs_dg = cs_di = -1;
        if (GetCapture() == hWnd)
            ReleaseCapture();
        InvalidateRect(hWnd, NULL, FALSE);
        if (wasg == G_BTN && g == G_BTN && was == at)
            cs_activate(at);
        return 0;
    }
    case WM_GETDLGCODE:
        return DLGC_WANTALLKEYS;
    case WM_KEYDOWN:
        cs_key(wParam);
        return 0;
    case WM_CHAR:
        if (wParam == '\r' || wParam == '\t' || wParam == 27)
            return 0; /* done in WM_KEYDOWN */
        if (cs_mode == CS_NAME) {
            if (wParam == ' ' && cs_fg == G_BTN)
                return 0; /* Space pressed a button */
            cs_type(wParam);
        } else if (wParam == '*') {
            cs_activate(B_RANDOM);
        } else if (wParam < 128 && isalpha((int) wParam)) {
            cs_letter(lowc((char) wParam));
        }
        return 0;
    }
    return DefWindowProc(hWnd, msg, wParam, lParam);
}

/* show the screen and wait for an answer; -1 if it couldn't be shown */
static int
cs_run(int mode)
{
    cs_mode = mode;
    cs_result = -1;
    cs_hg = cs_hi = cs_dg = cs_di = -1;
    cs_caret = TRUE;
    if (mode == CS_NAME) {
        cs_fg = G_BOX;
    } else {
        cs_fg = cs_lastgrp = G_ROLE;
        cs_lastmid = G_RACE;
    }
    cs_fb = B_PLAY;
    if (!mswin_sc_run(TEXT("MSNHCharScreen"), cs_proc, &cs_result, &cs_hwnd,
                      mode == CS_NAME ? (int) GetCaretBlinkTime() : 0))
        return -1;
    return cs_result < 0 ? 0 : cs_result;
}

boolean
mswin_name_screen(char *name, int size)
{
    int r;

    cs_name[0] = '\0';
    if (name && *name)
        (void) strncpy(cs_name, name, sizeof cs_name - 1),
            cs_name[sizeof cs_name - 1] = '\0';
    r = cs_run(CS_NAME);
    if (r < 0) /* couldn't show it; fall back on the old box */
        return mswin_getlin_window("Who are you?", name, size) != IDCANCEL;
    if (r) {
        char t[PL_NSIZ];

        cs_trimmed(t);
        (void) strncpy(name, t, size - 1);
        name[size - 1] = '\0';
    }
    return r == 1;
}

int
mswin_char_screen(void (*randomize)(void *), void *arg)
{
    uiv_cs_count();
    cs_rnd = randomize;
    cs_rnd_arg = arg;
    cs_fix(); /* should already fit; make sure */

    return cs_run(CS_CHAR);
}

/*
 * the saved heroes screen (as the SDL port's; fxview.c: uiv_saves_*)
 */

static HWND sv_hwnd;

static int sv_result = -2;  /* 1 go on, 0 new hero, -1 back; -2 waiting */
static int sv_sel;          /* the card chosen */
static int sv_fb = -1;      /* the button with the keyboard, -1: cards */
static int sv_hot = -1, sv_hotcard = -1, sv_chot = -1;
static boolean sv_confirm;
static int sv_cfocus;       /* the confirmation's button with the keys */
static struct uiv_sv_layout sv_L;

static const char *const sv_btn_label[UIV_SVB_N] = {
    "Back", "Delete", "New hero", "Continue"
};

#define S(v) ((int) ((v) * s + 0.5))

static void
sv_rect(RECT *r, const int q[4])
{
    SetRect(r, q[0], q[1], q[2], q[3]);
}

static void
sv_paint(HWND hWnd, HDC hdc)
{
    RECT cr, r;
    int w, h, i;
    double s;
    HDC mdc, tdc;
    HBITMAP mbm;
    HGDIOBJ omb, of, otb;
    HFONT big, sub, name, body, small;

    GetClientRect(hWnd, &cr);
    w = cr.right, h = cr.bottom;
    if (w <= 0 || h <= 0)
        return;
    uiv_saves_layout(&sv_L, w, h, sv_sel);
    s = sv_L.s;
    big = mswin_sc_font(S(52), FW_BOLD, TRUE);
    sub = mswin_sc_font(max(10, S(17)), FW_NORMAL, FALSE);
    name = mswin_sc_font(max(11, S(21)), FW_SEMIBOLD, FALSE);
    body = mswin_sc_font(max(9, S(14)), FW_NORMAL, FALSE);
    small = mswin_sc_font(max(9, S(14)), FW_NORMAL, FALSE);

    /* draw off screen, then copy, so nothing flickers */
    mdc = CreateCompatibleDC(hdc);
    mbm = CreateCompatibleBitmap(hdc, w, h);
    omb = SelectObject(mdc, mbm);
    fill_back(mdc, w, h);
    SetBkMode(mdc, TRANSPARENT);

    of = SelectObject(mdc, big);
    SetRect(&r, 0, sv_L.top, w, sv_L.top + S(66));
    mswin_sc_text(mdc, "Choose your hero", &r,
                  DT_CENTER | DT_TOP | DT_SINGLELINE, SC_ACCENT);
    SelectObject(mdc, sub);
    SetRect(&r, 0, sv_L.top + S(70), w, sv_L.top + S(96));
    mswin_sc_text(mdc, "Go on with a saved game, or start a new hero.", &r,
                  DT_CENTER | DT_TOP | DT_SINGLELINE, SC_TEXT);

    /* the cards */
    tdc = CreateCompatibleDC(hdc);
    otb = SelectObject(tdc, GetNHApp()->bmpMapTiles);
    for (i = 0; i < uiv_sv_n; i++) {
        const struct uiv_save *v = &uiv_sv[i];
        const char *badge = uiv_saves_mode_name(v->mode);
        boolean on = (i == sv_sel), hot = (i == sv_hotcard);
        int pad = S(12), ph;
        RECT c, p;

        if (sv_L.card[i][2] <= sv_L.card[i][0])
            continue; /* (scrolled out of view) */
        sv_rect(&c, sv_L.card[i]);
        ph = (c.bottom - c.top) - 2 * pad;
        mswin_sc_box(mdc, &c, hot ? SC_HEADER : SC_PANEL,
                 on ? SC_ACCENT : SC_LINE, on ? max(2, S(2)) : 1);
        /* the portrait: the hero as on the map */
        SetRect(&p, c.left + pad, c.top + pad, c.left + pad + ph,
                c.top + pad + ph);
        mswin_sc_box(mdc, &p, SC_BG, SC_LINE, 1);
        if (v->tile >= 0 && GetNHApp()->bmpMapTiles) {
            int t = v->tile,
                tx = (t % GetNHApp()->mapTilesPerLine) * GetNHApp()->mapTile_X,
                ty = (t / GetNHApp()->mapTilesPerLine) * GetNHApp()->mapTile_Y;

            (*GetNHApp()->lpfnTransparentBlt)(
                mdc, p.left + S(4), p.top + S(4), ph - S(8), ph - S(8), tdc,
                tx, ty, GetNHApp()->mapTile_X, GetNHApp()->mapTile_Y,
                TILE_BK_COLOR);
        }
        SelectObject(mdc, name);
        SetRect(&r, p.right + S(14), c.top + S(12), c.right - S(10),
                c.top + S(44));
        mswin_sc_text(mdc, v->name, &r,
                      DT_LEFT | DT_TOP | DT_SINGLELINE | DT_END_ELLIPSIS,
                      on ? SC_ACCENT : SC_TEXT);
        SelectObject(mdc, body);
        SetRect(&r, p.right + S(14), c.top + S(48), c.right - S(10),
                c.top + S(70));
        mswin_sc_text(mdc, *v->who ? v->who : "(an older save)", &r,
                      DT_LEFT | DT_TOP | DT_SINGLELINE | DT_END_ELLIPSIS,
                      SC_DIM);
        if (*badge) { /* how it was played */
            COLORREF bc = (v->mode == 'D') ? RGB(200, 120, 235)
                                           : RGB(242, 152, 62);
            SIZE sz;
            RECT b;

            GetTextExtentPoint32A(mdc, badge, (int) strlen(badge), &sz);
            SetRect(&b, c.right - S(10) - sz.cx - S(14), c.top + S(10),
                    c.right - S(10), c.top + S(32));
            mswin_sc_box(mdc, &b, SC_HEADER, bc, 1);
            mswin_sc_text(mdc, badge, &b,
                          DT_CENTER | DT_VCENTER | DT_SINGLELINE, bc);
        }
    }
    SelectObject(tdc, otb);
    DeleteDC(tdc);

    /* the scroll bar, when they don't all fit */
    if (sv_L.track[2] > sv_L.track[0]) {
        RECT t;

        sv_rect(&t, sv_L.track);
        mswin_sc_box(mdc, &t, SC_HEADER, SC_HEADER, 1);
        sv_rect(&t, sv_L.thumb);
        mswin_sc_box(mdc, &t, SC_DIM, SC_DIM, 1);
    }
    /* more above or below */
    SelectObject(mdc, small);
    if (sv_L.first > 0
        || sv_L.first + sv_L.cols * sv_L.rows < uiv_sv_n
        || uiv_sv_total > uiv_sv_n) {
        char more[BUFSZ];

        uiv_saves_more(more);
        SetRect(&r, 0, sv_L.btn[0][1] - S(30), w, sv_L.btn[0][1] - S(8));
        mswin_sc_text(mdc, more, &r, DT_CENTER | DT_SINGLELINE,
                      SC_DIM);
    }
    for (i = 0; i < UIV_SVB_N; i++) {
        RECT b;

        sv_rect(&b, sv_L.btn[i]);
        mswin_sc_button(mdc, &b, sv_btn_label[i], i == UIV_SVB_PLAY,
                        !sv_confirm && sv_hot == i,
                        !sv_confirm && sv_fb == i, TRUE, s);
    }
    SelectObject(mdc, small);
    cs_hints(mdc, w, h, s, sv_confirm
             ? "Y: delete   N or Esc: keep it"
             : "Arrows or mouse: choose   Enter: continue   N: new hero"
               "   Del: delete   Esc: back");

    if (sv_confirm) { /* "Delete ... for good?" */
        HBITMAP one = CreateCompatibleBitmap(hdc, 1, 1);
        HDC odc = CreateCompatibleDC(hdc);
        HGDIOBJ oo = SelectObject(odc, one);
        BLENDFUNCTION bf = { AC_SRC_OVER, 0, 140, 0 };
        char q[BUFSZ];
        RECT px, pr, b;

        SetRect(&px, 0, 0, 1, 1);
        FillRect(odc, &px, (HBRUSH) GetStockObject(BLACK_BRUSH));
        (void) GdiAlphaBlend(mdc, 0, 0, w, h, odc, 0, 0, 1, 1, bf);
        SelectObject(odc, oo);
        DeleteObject(one);
        DeleteDC(odc);
        sv_rect(&pr, sv_L.confirm);
        mswin_sc_box(mdc, &pr, SC_PANEL, SC_ACCENT, 1);
        Snprintf(q, sizeof q, "Delete %s for good?", uiv_sv[sv_sel].name);
        SelectObject(mdc, name);
        SetRect(&r, pr.left, pr.top + S(22), pr.right, pr.top + S(54));
        mswin_sc_text(mdc, q, &r, DT_CENTER | DT_SINGLELINE, SC_TEXT);
        SelectObject(mdc, body);
        SetRect(&r, pr.left, pr.top + S(60), pr.right, pr.top + S(84));
        mswin_sc_text(mdc, "The saved game is gone; it can't be brought "
                           "back.", &r, DT_CENTER | DT_SINGLELINE,
                      SC_DIM);
        sv_rect(&b, sv_L.cbtn[UIV_SVC_CANCEL]);
        mswin_sc_button(mdc, &b, "Keep it", FALSE,
                        sv_chot == UIV_SVC_CANCEL,
                        sv_cfocus == UIV_SVC_CANCEL, TRUE, s);
        sv_rect(&b, sv_L.cbtn[UIV_SVC_DELETE]);
        mswin_sc_button(mdc, &b, "Delete", TRUE, sv_chot == UIV_SVC_DELETE,
                        sv_cfocus == UIV_SVC_DELETE, TRUE, s);
    }

    SelectObject(mdc, of);
    BitBlt(hdc, 0, 0, w, h, mdc, 0, 0, SRCCOPY);
    SelectObject(mdc, omb);
    DeleteObject(mbm);
    DeleteDC(mdc);
    DeleteObject(big);
    DeleteObject(sub);
    DeleteObject(name);
    DeleteObject(body);
    DeleteObject(small);
}

#undef S

static void
sv_press(int b)
{
    switch (b) {
    case UIV_SVB_BACK:
        sv_result = -1;
        break;
    case UIV_SVB_NEW:
        sv_result = 0;
        break;
    case UIV_SVB_PLAY:
        if (uiv_sv_n) {
            uiv_saves_choose(sv_sel);
            sv_result = 1;
        }
        break;
    case UIV_SVB_DELETE:
        if (uiv_sv_n)
            sv_confirm = TRUE, sv_cfocus = UIV_SVC_CANCEL, sv_chot = -1;
        break;
    }
    if (sv_hwnd)
        InvalidateRect(sv_hwnd, NULL, FALSE);
}

static void
sv_answer(boolean yes)
{
    sv_confirm = FALSE;
    if (yes) {
        uiv_saves_delete(sv_sel);
        sv_sel = min(sv_sel, max(0, uiv_sv_n - 1));
        if (!uiv_sv_n)
            sv_result = 0; /* none left: on to a new hero */
    }
    if (sv_hwnd)
        InvalidateRect(sv_hwnd, NULL, FALSE);
}

static void
sv_key(WPARAM vk)
{
    int cols = max(1, sv_L.cols);

    if (sv_confirm) {
        if (vk == 'Y')
            sv_answer(TRUE);
        else if (vk == 'N' || vk == VK_ESCAPE)
            sv_answer(FALSE);
        else if (vk == VK_LEFT || vk == VK_RIGHT || vk == VK_TAB)
            sv_cfocus = !sv_cfocus;
        else if (vk == VK_RETURN || vk == VK_SPACE)
            sv_answer(sv_cfocus == UIV_SVC_DELETE);
        InvalidateRect(sv_hwnd, NULL, FALSE);
        return;
    }
    switch (vk) {
    case VK_ESCAPE:
    case VK_BACK:
        sv_press(UIV_SVB_BACK);
        return;
    case 'N':
        sv_press(UIV_SVB_NEW);
        return;
    case VK_DELETE:
    case 'D':
        sv_press(UIV_SVB_DELETE);
        return;
    case VK_RETURN:
    case VK_SPACE:
        sv_press(sv_fb >= 0 ? sv_fb : UIV_SVB_PLAY);
        return;
    case VK_TAB: /* the cards, then the buttons from Continue back */
        sv_fb = (sv_fb < 0) ? UIV_SVB_PLAY : sv_fb - 1;
        break;
    case VK_LEFT:
        if (sv_fb >= 0)
            sv_fb = max(0, sv_fb - 1);
        else
            sv_sel = max(0, sv_sel - 1);
        break;
    case VK_RIGHT:
        if (sv_fb >= 0)
            sv_fb = min(UIV_SVB_N - 1, sv_fb + 1);
        else
            sv_sel = min(uiv_sv_n - 1, sv_sel + 1);
        break;
    case VK_UP:
        if (sv_fb >= 0)
            sv_fb = -1;
        else if (sv_sel >= cols)
            sv_sel -= cols;
        break;
    case VK_DOWN:
        if (sv_fb < 0 && sv_sel + cols < uiv_sv_n)
            sv_sel += cols;
        else if (sv_fb < 0)
            sv_fb = UIV_SVB_PLAY;
        break;
    case VK_HOME:
        sv_sel = 0, sv_fb = -1;
        break;
    case VK_END:
        sv_sel = uiv_sv_n - 1, sv_fb = -1;
        break;
    default:
        return;
    }
    InvalidateRect(sv_hwnd, NULL, FALSE);
}

#define SV_IN(q, x, y) ((x) >= (q)[0] && (x) < (q)[2] && (y) >= (q)[1] \
                        && (y) < (q)[3])

static LRESULT CALLBACK
sv_proc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    int x, y, i;

    switch (msg) {
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);

        sv_paint(hWnd, hdc);
        EndPaint(hWnd, &ps);
        return 0;
    }
    case WM_MOUSEMOVE: {
        int hot = -1, hotcard = -1, chot = -1;

        x = GET_X_LPARAM(lParam), y = GET_Y_LPARAM(lParam);
        if (sv_confirm) {
            for (i = 0; i < 2; i++)
                if (SV_IN(sv_L.cbtn[i], x, y))
                    chot = i;
        } else {
            for (i = 0; i < UIV_SVB_N; i++)
                if (SV_IN(sv_L.btn[i], x, y))
                    hot = i;
            for (i = 0; i < uiv_sv_n; i++)
                if (SV_IN(sv_L.card[i], x, y))
                    hotcard = i;
        }
        if (hot != sv_hot || hotcard != sv_hotcard || chot != sv_chot) {
            TRACKMOUSEEVENT tme;

            sv_hot = hot, sv_hotcard = hotcard, sv_chot = chot;
            tme.cbSize = sizeof tme;
            tme.dwFlags = TME_LEAVE;
            tme.hwndTrack = hWnd;
            tme.dwHoverTime = 0;
            TrackMouseEvent(&tme);
            InvalidateRect(hWnd, NULL, FALSE);
        }
        return 0;
    }
    case WM_MOUSELEAVE:
        sv_hot = sv_hotcard = sv_chot = -1;
        InvalidateRect(hWnd, NULL, FALSE);
        return 0;
    case WM_SETCURSOR:
        if (LOWORD(lParam) == HTCLIENT) {
            SetCursor(LoadCursor(NULL, (sv_hot >= 0 || sv_hotcard >= 0
                                        || sv_chot >= 0)
                                           ? IDC_HAND : IDC_ARROW));
            return TRUE;
        }
        break;
    case WM_LBUTTONDOWN:
    case WM_LBUTTONDBLCLK:
        SetFocus(hWnd);
        x = GET_X_LPARAM(lParam), y = GET_Y_LPARAM(lParam);
        if (sv_confirm) {
            for (i = 0; i < 2; i++)
                if (SV_IN(sv_L.cbtn[i], x, y))
                    sv_answer(i == UIV_SVC_DELETE);
            return 0;
        }
        for (i = 0; i < UIV_SVB_N; i++)
            if (SV_IN(sv_L.btn[i], x, y)) {
                sv_fb = i;
                sv_press(i);
                return 0;
            }
        for (i = 0; i < uiv_sv_n; i++)
            if (SV_IN(sv_L.card[i], x, y)) {
                sv_fb = -1;
                if (msg == WM_LBUTTONDBLCLK && i == sv_sel)
                    sv_press(UIV_SVB_PLAY); /* a double click: go on */
                sv_sel = i;
                InvalidateRect(hWnd, NULL, FALSE);
                return 0;
            }
        return 0;
    case WM_MOUSEWHEEL:
        if (!sv_confirm) {
            int cols = max(1, sv_L.cols);

            sv_sel += (GET_WHEEL_DELTA_WPARAM(wParam) > 0) ? -cols : cols;
            sv_sel = max(0, min(sv_sel, uiv_sv_n - 1));
            InvalidateRect(hWnd, NULL, FALSE);
        }
        return 0;
    case WM_GETDLGCODE:
        return DLGC_WANTALLKEYS;
    case WM_KEYDOWN:
        sv_key(wParam);
        return 0;
    }
    return DefWindowProc(hWnd, msg, wParam, lParam);
}

#undef SV_IN

int
mswin_saves_screen(void)
{
    sv_result = -2;
    sv_sel = 0, sv_fb = -1;
    sv_hot = sv_hotcard = sv_chot = -1;
    sv_confirm = FALSE;
    if (!mswin_sc_run(TEXT("MSNHSavesScreen"), sv_proc, &sv_result,
                      &sv_hwnd, 0))
        return 0;
    return sv_result == -2 ? -1 : sv_result;
}
