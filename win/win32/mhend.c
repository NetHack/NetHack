/* NetHack 5.0 mhend.c */
/* NetHack may be freely redistributed.  See license for details. */

/*
 * The death screen and the score list.  They take the place of the
 * tombstone dialog and the plain text score list, fill the main window,
 * and work with the mouse or the keyboard alone.
 *
 * The death screen shows a tombstone, the messages of the hero's last
 * turn and how far the hero got.  The score list is built from the lines
 * topten() writes, so the core is left alone: each entry's line is taken
 * apart into its rank, points, hero, fate and hit points.
 */

#include "win10.h"
#include "winos.h"
#include "winMS.h"
#include "mhmsgwnd.h"
#include "mhscreen.h"
#include "mhend.h"
#include "../share/uiview.h"

#define ES_DEATH 0
#define ES_SCORES 1

#define BONE SC_TEXT        /* the death screen's brighter text */
#define FAINT SC_SHADE(45)  /* dimmer than SC_DIM */

static HWND es_hwnd;
static int es_mode;
static int es_done;
static boolean es_hot, es_down; /* the mouse over / pressing the button */
static RECT es_btn;

/*
 * what the screens show: gathering it, and taking topten()'s lines
 * apart, are in win/share/uiview.c
 */

/* the back-th newest message on the map, and its turn */
static const char *
es_line(int back, long *turn)
{
    static char buf[BUFSZ];
    COLORREF c;
    boolean recent, scrolled;

    return mswin_msg_overlay_line(back, buf, sizeof buf, &c, turn, &recent,
                                  &scrolled) ? buf : (const char *) 0;
}

static boolean es_taken; /* the last messages have been remembered */

void
mswin_end_snapshot(void)
{
    if (!es_taken) {
        es_taken = TRUE;
        uiv_end_snapshot(es_line);
    }
}

#define es_title uiv_end.title
#define es_cause uiv_end.cause
#define es_stone uiv_end.stone
#define es_nstone uiv_end.nstone
#define es_last uiv_end.last
#define es_nlast uiv_end.nlast
#define es_stat uiv_end.stat
#define es_gather uiv_end_gather
#define sl_entry uiv_sl_entry
#define sl_ent uiv_sl_ent
#define sl_nent uiv_sl_nent
#define sl_note uiv_sl_note

static int sl_top;            /* the first row showing */
static int sl_fit = 1;        /* how many rows fit */

void
mswin_scores_add(int attr, const char *text)
{
    uiv_scores_add(attr, text);
}

void
mswin_scores_clear(void)
{
    uiv_scores_clear();
}

/*
 * drawing
 */

static double
es_scale(int w, int h)
{
    return uiv_cs_scale(w, h); /* as the character screen (fxview.c) */
}

#define S(v) ((int) ((v) * s + 0.5))

static HFONT
es_font(int px, int weight, boolean serif, boolean italic)
{
    return CreateFontA(-px, 0, 0, 0, weight, italic, FALSE, FALSE,
                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                       CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                       VARIABLE_PITCH | (serif ? FF_ROMAN : FF_SWISS),
                       serif ? "Palatino Linotype"
                       : (iflags.wc_font_menu && *iflags.wc_font_menu)
                           ? iflags.wc_font_menu
                           : TH_FONT_UI);
}

static void
es_fill(HDC hdc, const RECT *r, COLORREF c)
{
    HBRUSH b = CreateSolidBrush(c);

    FillRect(hdc, r, b);
    DeleteObject(b);
}

static void
es_draw(HDC hdc, const char *t, RECT *r, UINT how, COLORREF c)
{
    SetTextColor(hdc, c);
    DrawTextA(hdc, t, -1, r, how | DT_NOPREFIX);
}

/* a darkened layer over a rectangle: lets the art show through panels */
static void
es_shade(HDC hdc, const RECT *r, COLORREF c, int alpha)
{
    HDC one = CreateCompatibleDC(hdc);
    HBITMAP bm = CreateCompatibleBitmap(hdc, 1, 1);
    HGDIOBJ ob = SelectObject(one, bm);
    BLENDFUNCTION bf = { AC_SRC_OVER, 0, (BYTE) alpha, 0 };
    RECT px;

    SetRect(&px, 0, 0, 1, 1);
    es_fill(one, &px, c);
    (void) GdiAlphaBlend(hdc, r->left, r->top, r->right - r->left,
                         r->bottom - r->top, one, 0, 0, 1, 1, bf);
    SelectObject(one, ob);
    DeleteObject(bm);
    DeleteDC(one);
}

/* text cut into the stone: dark, with a lit lower edge */
static void
es_carve(HDC hdc, const char *t, RECT *r, UINT how, double s)
{
    int k = max(1, S(1));

    OffsetRect(r, k, k);
    es_draw(hdc, t, r, how, RGB(178, 178, 174));
    OffsetRect(r, -k, -k);
    es_draw(hdc, t, r, how, RGB(46, 47, 50));
}

/* the tombstone, with the game's four lines carved in it */
static void
es_paint_stone(HDC hdc, const RECT *box, double s)
{
    int w = box->right - box->left, i;
    HRGN cap, body, stone;
    RECT r, mound;
    TRIVERTEX v[2];
    GRADIENT_RECT gr = { 0, 1 };
    HBRUSH edge;
    unsigned long seed = 0x2545F491UL;
    HFONT rip = es_font(S(66), FW_BOLD, TRUE, FALSE),
          name = es_font(S(27), FW_BOLD, TRUE, FALSE),
          line = es_font(S(19), FW_SEMIBOLD, TRUE, FALSE);
    HGDIOBJ of;

    /* the earth it stands in */
    SetRect(&mound, box->left - S(50), box->bottom - S(26),
            box->right + S(50), box->bottom + S(26));
    {
        HBRUSH b = CreateSolidBrush(RGB(14, 16, 15));
        HPEN p = CreatePen(PS_SOLID, 1, RGB(14, 16, 15));
        HGDIOBJ ob = SelectObject(hdc, b), op = SelectObject(hdc, p);

        Ellipse(hdc, mound.left, mound.top, mound.right, mound.bottom);
        SelectObject(hdc, op);
        SelectObject(hdc, ob);
        DeleteObject(p);
        DeleteObject(b);
    }

    /* the stone: a rounded head on a block */
    cap = CreateEllipticRgn(box->left, box->top, box->right, box->top + w);
    body = CreateRectRgn(box->left, box->top + w / 2, box->right,
                         box->bottom);
    stone = CreateRectRgn(0, 0, 1, 1);
    CombineRgn(stone, cap, body, RGN_OR);
    SelectClipRgn(hdc, stone);

    /* lit from the upper left */
    v[0].x = box->left, v[0].y = box->top;
    v[0].Red = 0xA400, v[0].Green = 0xA400, v[0].Blue = 0xA000, v[0].Alpha = 0;
    v[1].x = box->right, v[1].y = box->bottom;
    v[1].Red = 0x5C00, v[1].Green = 0x5E00, v[1].Blue = 0x6200, v[1].Alpha = 0;
    GdiGradientFill(hdc, v, 2, &gr, 1, GRADIENT_FILL_RECT_H);
    /* weathering: specks, and moss creeping up from the ground */
    for (i = 0; i < 520; i++) {
        int x, y, sz, g;
        COLORREF c;

        seed = seed * 1103515245UL + 12345UL;
        x = box->left + (int) ((seed >> 8) % (unsigned long) w);
        seed = seed * 1103515245UL + 12345UL;
        y = box->top + (int) ((seed >> 8)
                              % (unsigned long) (box->bottom - box->top));
        sz = max(1, S((seed >> 4) % 3 ? 1 : 2));
        if (i < 380) {
            /* just darker or lighter than the stone around it */
            g = (int) ((seed >> 12) % 24) + 8;
            c = ((seed >> 20) & 1) ? RGB(88 - g, 90 - g, 94 - g)
                                   : RGB(124 + g, 124 + g, 121 + g);
        } else {
            /* moss: low down, thicker toward the ground */
            unsigned long k = (seed >> 9) % (unsigned long) S(70);

            y = box->bottom - 1 - (int) (k * k / (unsigned long) S(70));
            c = RGB(70 + (int) (seed % 16), 88 + (int) (seed % 18), 60);
            sz = max(2, S(3));
        }
        SetRect(&r, x, y, x + sz, y + sz);
        es_fill(hdc, &r, c);
    }
    /* a crack */
    {
        HPEN p = CreatePen(PS_SOLID, max(1, S(1)), RGB(58, 59, 62));
        HGDIOBJ op = SelectObject(hdc, p);
        int x0 = box->right - w / 5, y0 = box->top + w / 3;

        MoveToEx(hdc, x0, y0, NULL);
        LineTo(hdc, x0 - S(9), y0 + S(26));
        LineTo(hdc, x0 - S(4), y0 + S(44));
        LineTo(hdc, x0 - S(16), y0 + S(70));
        SelectObject(hdc, op);
        DeleteObject(p);
    }
    SelectClipRgn(hdc, NULL);
    edge = CreateSolidBrush(RGB(40, 42, 45));
    FrameRgn(hdc, stone, edge, max(2, S(2)), max(2, S(2)));
    DeleteObject(edge);
    DeleteObject(cap);
    DeleteObject(body);
    DeleteObject(stone);

    /* the words */
    SetBkMode(hdc, TRANSPARENT);
    of = SelectObject(hdc, rip);
    SetRect(&r, box->left, box->top + S(34), box->right, box->top + S(110));
    es_carve(hdc, "RIP", &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE, s);
    {
        HPEN p = CreatePen(PS_SOLID, max(1, S(2)), RGB(70, 71, 74));
        HGDIOBJ op = SelectObject(hdc, p);
        int y = box->top + S(122);

        MoveToEx(hdc, box->left + S(46), y, NULL);
        LineTo(hdc, box->right - S(46), y);
        SelectObject(hdc, op);
        DeleteObject(p);
    }
    r.left = box->left + S(22), r.right = box->right - S(22);
    r.top = box->top + S(138);
    for (i = 0; i < es_nstone; i++) {
        RECT m = r;
        UINT how = DT_CENTER | DT_WORDBREAK;

        SelectObject(hdc, i == 0 ? name : line);
        m.bottom = box->bottom - S(14);
        DrawTextA(hdc, es_stone[i], -1, &m,
                  DT_CALCRECT | how | DT_NOPREFIX);
        m.left = r.left, m.right = r.right;
        es_carve(hdc, es_stone[i], &m, how, s);
        r.top = m.bottom + S(i == 0 ? 10 : 6);
    }
    SelectObject(hdc, of);
    DeleteObject(rip);
    DeleteObject(name);
    DeleteObject(line);
}

static void
es_paint_death(HDC hdc, int w, int h, double s)
{
    HFONT kicker = es_font(max(10, S(15)), FW_SEMIBOLD, FALSE, FALSE),
          big = es_font(S(44), FW_BOLD, TRUE, FALSE),
          sub = es_font(max(10, S(20)), FW_NORMAL, TRUE, TRUE),
          head = es_font(max(10, S(15)), FW_BOLD, FALSE, FALSE),
          words = es_font(max(11, S(23)), FW_NORMAL, TRUE, TRUE),
          num = es_font(S(30), FW_BOLD, TRUE, FALSE),
          label = es_font(max(9, S(12)), FW_SEMIBOLD, FALSE, FALSE),
          btn = es_font(max(11, S(19)), FW_SEMIBOLD, FALSE, FALSE),
          small = es_font(max(10, S(14)), FW_NORMAL, FALSE, FALSE),
          quote = es_font(S(72), FW_BOLD, TRUE, FALSE);
    HGDIOBJ of;
    int x0 = (w - S(900)) / 2, top = max(S(14), (h - S(640)) / 2);
    RECT r, stone, panel;
    int i, y;

    of = SelectObject(hdc, kicker);
    SetRect(&r, 0, top, w, top + S(22));
    mswin_sc_text(hdc, "R E S T    I N    P E A C E", &r,
                  DT_CENTER | DT_VCENTER | DT_SINGLELINE, RGB(150, 60, 52));
    SelectObject(hdc, big);
    SetRect(&r, S(20), top + S(26), w - S(20), top + S(86));
    mswin_sc_text(hdc, es_title, &r,
                  DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS,
                  BONE);
    SelectObject(hdc, sub);
    SetRect(&r, S(20), top + S(88), w - S(20), top + S(118));
    mswin_sc_text(hdc, es_cause, &r,
                  DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS,
                  SC_DIM);

    /* the stone on the left, the last words and the tally on the right */
    SetRect(&stone, x0 + S(40), top + S(156), x0 + S(310), top + S(510));
    es_paint_stone(hdc, &stone, s);

    SetRect(&panel, x0 + S(370), top + S(156), x0 + S(900), top + S(510));
    es_shade(hdc, &panel, SC_PANEL, 255);
    {
        HPEN p = CreatePen(PS_SOLID, 1, SC_LINE);
        HGDIOBJ op = SelectObject(hdc, p),
                ob = SelectObject(hdc, GetStockObject(NULL_BRUSH));

        RoundRect(hdc, panel.left, panel.top, panel.right, panel.bottom,
                  UIV_CORNER_GDI, UIV_CORNER_GDI);
        SelectObject(hdc, ob);
        SelectObject(hdc, op);
        DeleteObject(p);
    }

    SelectObject(hdc, head);
    SetRect(&r, panel.left + S(26), panel.top + S(16), panel.right - S(20),
            panel.top + S(40));
    es_draw(hdc, "FINAL WORDS", &r, DT_LEFT | DT_VCENTER | DT_SINGLELINE,
            SC_ACCENT);

    /* the words themselves, under a large opening quote */
    SelectObject(hdc, quote);
    SetRect(&r, panel.left + S(20), panel.top + S(32), panel.left + S(80),
            panel.top + S(112));
    SetTextColor(hdc, RGB(120, 50, 44));
    {
        static const WCHAR lq[2] = { 0x201C, 0 }; /* an opening quote */

        DrawTextW(hdc, lq, 1, &r,
                  DT_LEFT | DT_TOP | DT_SINGLELINE | DT_NOPREFIX);
    }
    SelectObject(hdc, words);
    {
        RECT area;
        int n0 = 0, hsum;

        SetRect(&area, panel.left + S(70), panel.top + S(52),
                panel.right - S(28), panel.top + S(196));
        if (!es_nlast) {
            es_draw(hdc, "(nothing more was said)", &area,
                    DT_LEFT | DT_WORDBREAK, FAINT);
        } else {
            /* drop the oldest until the rest fit */
            for (;;) {
                hsum = 0;
                for (i = n0; i < es_nlast; i++) {
                    RECT m = area;

                    DrawTextA(hdc, es_last[i], -1, &m,
                              DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
                    hsum += (m.bottom - m.top) + S(6);
                }
                if (hsum <= area.bottom - area.top || n0 >= es_nlast - 1)
                    break;
                n0++;
            }
            y = area.top;
            for (i = n0; i < es_nlast; i++) {
                RECT m = area;

                m.top = y;
                DrawTextA(hdc, es_last[i], -1, &m,
                          DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
                m.right = area.right;
                if (m.bottom > area.bottom)
                    m.bottom = area.bottom;
                es_draw(hdc, es_last[i], &m, DT_LEFT | DT_WORDBREAK,
                        i == es_nlast - 1 ? BONE : SC_DIM);
                y = m.bottom + S(6);
            }
        }
    }

    /* the tally */
    {
        HPEN p = CreatePen(PS_SOLID, 1, SC_LINE);
        HGDIOBJ op = SelectObject(hdc, p);

        y = panel.top + S(212);
        MoveToEx(hdc, panel.left + S(26), y, NULL);
        LineTo(hdc, panel.right - S(26), y);
        SelectObject(hdc, op);
        DeleteObject(p);
    }
    for (i = 0; i < 6; i++) {
        int cw = (panel.right - panel.left - S(52)) / 3;
        int cx = panel.left + S(26) + (i % 3) * cw;
        int cy = panel.top + S(226) + (i / 3) * S(62);

        SelectObject(hdc, num);
        SetRect(&r, cx, cy, cx + cw, cy + S(36));
        es_draw(hdc, es_stat[i].value, &r,
                DT_LEFT | DT_VCENTER | DT_SINGLELINE, BONE);
        SelectObject(hdc, label);
        SetRect(&r, cx, cy + S(36), cx + cw, cy + S(54));
        es_draw(hdc, es_stat[i].label, &r,
                DT_LEFT | DT_VCENTER | DT_SINGLELINE, SC_DIM);
    }

    SelectObject(hdc, btn);
    SetRect(&es_btn, (w - S(240)) / 2, top + S(548), (w + S(240)) / 2,
            top + S(594));
    mswin_sc_button(hdc, &es_btn, "Continue", TRUE, es_hot, TRUE, TRUE, s);
    SelectObject(hdc, small);
    SetRect(&r, 0, h - S(34), w, h - S(10));
    mswin_sc_text(hdc, "Enter, Space or Esc: continue", &r,
                  DT_CENTER | DT_VCENTER | DT_SINGLELINE, SC_DIM);

    SelectObject(hdc, of);
    DeleteObject(kicker);
    DeleteObject(big);
    DeleteObject(sub);
    DeleteObject(head);
    DeleteObject(words);
    DeleteObject(num);
    DeleteObject(label);
    DeleteObject(btn);
    DeleteObject(small);
    DeleteObject(quote);
}

/* a rank in a circle: gold, silver and bronze for the first three */
static void
sl_badge(HDC hdc, int cx, int cy, int rank, double s)
{
    static const COLORREF medal[3] = {
        RGB(229, 186, 96), RGB(196, 202, 212), RGB(196, 132, 84)
    };
    int rad = S(17);
    RECT r;
    char buf[16];

    SetRect(&r, cx - rad, cy - rad, cx + rad, cy + rad);
    if (rank >= 1 && rank <= 3) {
        HBRUSH b = CreateSolidBrush(medal[rank - 1]);
        HPEN p = CreatePen(PS_SOLID, 1, medal[rank - 1]);
        HGDIOBJ ob = SelectObject(hdc, b), op = SelectObject(hdc, p);

        Ellipse(hdc, r.left, r.top, r.right, r.bottom);
        SelectObject(hdc, op);
        SelectObject(hdc, ob);
        DeleteObject(p);
        DeleteObject(b);
    } else {
        HPEN p = CreatePen(PS_SOLID, max(1, S(1)), SC_LINE);
        HGDIOBJ op = SelectObject(hdc, p),
                ob = SelectObject(hdc, GetStockObject(NULL_BRUSH));

        Ellipse(hdc, r.left, r.top, r.right, r.bottom);
        SelectObject(hdc, ob);
        SelectObject(hdc, op);
        DeleteObject(p);
    }
    if (rank > 0)
        Sprintf(buf, "%d", rank);
    else
        Strcpy(buf, "-");
    es_draw(hdc, buf, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE,
            (rank >= 1 && rank <= 3) ? SC_BG : SC_DIM);
}

static void
es_paint_scores(HDC hdc, int w, int h, double s)
{
    HFONT big = es_font(S(48), FW_BOLD, TRUE, FALSE),
          sub = es_font(max(10, S(19)), FW_NORMAL, FALSE, FALSE),
          head = es_font(max(9, S(13)), FW_BOLD, FALSE, FALSE),
          rankf = es_font(max(10, S(16)), FW_BOLD, FALSE, FALSE),
          pts = es_font(max(11, S(22)), FW_BOLD, TRUE, FALSE),
          name = es_font(max(10, S(18)), FW_SEMIBOLD, FALSE, FALSE),
          body = es_font(max(10, S(16)), FW_NORMAL, FALSE, FALSE),
          small = es_font(max(9, S(14)), FW_NORMAL, FALSE, FALSE),
          btn = es_font(max(11, S(19)), FW_SEMIBOLD, FALSE, FALSE);
    HGDIOBJ of;
    int pw = min(w - S(48), S(1040)), pl = (w - pw) / 2, pr = pl + pw;
    int top = max(S(14), (h - S(700)) / 2), rh = S(64), hh = S(36);
    int ptop = top + (sl_note[0] ? S(118) : S(90)),
        pbot = h - S(34) - S(46) - S(34);
    int xpts = pl + S(196), xwho = pl + S(222), xfate = pl + S(222) + S(260),
        xhp = pr - S(110);
    RECT r, panel;
    int i, y;

    of = SelectObject(hdc, big);
    SetRect(&r, 0, top, w, top + S(62));
    mswin_sc_text(hdc, "High Scores", &r,
                  DT_CENTER | DT_VCENTER | DT_SINGLELINE, SC_ACCENT);
    SelectObject(hdc, sub);
    SetRect(&r, S(20), top + S(66), w - S(20), top + S(96));
    mswin_sc_text(hdc, sl_note, &r,
                  DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS,
                  SC_TEXT);

    /* the table */
    if (sl_nent) {
        int need = hh + sl_nent * rh + S(10);

        if (ptop + need < pbot)
            pbot = ptop + need;
    } else {
        pbot = min(pbot, ptop + S(120));
    }
    SetRect(&panel, pl, ptop, pr, pbot);
    es_shade(hdc, &panel, SC_PANEL, 255);
    {
        HPEN p = CreatePen(PS_SOLID, 1, SC_LINE);
        HGDIOBJ op = SelectObject(hdc, p),
                ob = SelectObject(hdc, GetStockObject(NULL_BRUSH));

        RoundRect(hdc, panel.left, panel.top, panel.right, panel.bottom,
                  UIV_CORNER_GDI, UIV_CORNER_GDI);
        SelectObject(hdc, ob);
        SelectObject(hdc, op);
        DeleteObject(p);
    }

    if (!sl_nent) {
        SelectObject(hdc, body);
        r = panel;
        InflateRect(&r, -S(30), 0);
        es_draw(hdc, "No scores to show.", &r,
                DT_CENTER | DT_VCENTER | DT_SINGLELINE, SC_DIM);
    } else {
        SelectObject(hdc, head);
        y = ptop + S(10);
        SetRect(&r, pl + S(18), y, pl + S(70), y + S(20));
        es_draw(hdc, "RANK", &r, DT_LEFT | DT_SINGLELINE, SC_DIM);
        SetRect(&r, pl, y, xpts, y + S(20));
        es_draw(hdc, "POINTS", &r, DT_RIGHT | DT_SINGLELINE, SC_DIM);
        SetRect(&r, xwho, y, xfate, y + S(20));
        es_draw(hdc, "HERO", &r, DT_LEFT | DT_SINGLELINE, SC_DIM);
        SetRect(&r, xfate, y, xhp, y + S(20));
        es_draw(hdc, "FATE", &r, DT_LEFT | DT_SINGLELINE, SC_DIM);
        SetRect(&r, xhp, y, pr - S(20), y + S(20));
        es_draw(hdc, "HP", &r, DT_RIGHT | DT_SINGLELINE, SC_DIM);

        sl_fit = max(1, (pbot - ptop - hh - S(6)) / rh);
        if (sl_top > sl_nent - sl_fit)
            sl_top = max(0, sl_nent - sl_fit);
        for (i = sl_top; i < sl_nent && i < sl_top + sl_fit; i++) {
            struct sl_entry *e = &sl_ent[i];
            RECT row;
            char buf[64];

            y = ptop + hh + (i - sl_top) * rh;
            SetRect(&row, pl + S(6), y, pr - S(6), y + rh - S(4));
            if (e->hero) {
                mswin_sc_box(hdc, &row, th_mix(SC_BG, SC_ACCENT, 16),
                             th_mix(SC_BG, SC_ACCENT, 45), 1);
                SetRect(&r, row.left, row.top + S(8), row.left + S(4),
                        row.bottom - S(8));
                es_fill(hdc, &r, SC_ACCENT);
            } else if ((i - sl_top) % 2) {
                mswin_sc_box(hdc, &row, SC_HEADER, SC_HEADER, 1);
            }
            SelectObject(hdc, rankf);
            sl_badge(hdc, pl + S(36), (row.top + row.bottom) / 2, e->rank, s);

            SelectObject(hdc, pts);
            Sprintf(buf, "%ld", e->points);
            SetRect(&r, pl + S(60), row.top, xpts, row.bottom);
            es_draw(hdc, buf, &r, DT_RIGHT | DT_VCENTER | DT_SINGLELINE,
                    e->hero ? SC_ACCENT : SC_TEXT);

            SelectObject(hdc, name);
            SetRect(&r, xwho, row.top + S(9), xfate - S(16),
                    row.top + S(33));
            es_draw(hdc, e->name, &r,
                    DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS,
                    e->hero ? SC_ACCENT : SC_TEXT);
            SelectObject(hdc, small);
            SetRect(&r, xwho, row.top + S(33), xfate - S(16),
                    row.top + S(54));
            es_draw(hdc, e->who, &r,
                    DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS,
                    SC_DIM);

            SelectObject(hdc, body);
            SetRect(&r, xfate, row.top + (e->place[0] ? S(9) : 0),
                    xhp - S(16), e->place[0] ? row.top + S(33) : row.bottom);
            es_draw(hdc, e->fate, &r,
                    DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS,
                    SC_TEXT);
            if (e->place[0]) {
                SelectObject(hdc, small);
                SetRect(&r, xfate, row.top + S(33), xhp - S(16),
                        row.top + S(54));
                es_draw(hdc, e->place, &r,
                        DT_LEFT | DT_VCENTER | DT_SINGLELINE
                            | DT_END_ELLIPSIS,
                        SC_DIM);
            }

            SelectObject(hdc, body);
            if (e->maxhp)
                Sprintf(buf, "%s / %d", !strcmp(e->hp, "-") ? "0" : e->hp,
                        e->maxhp);
            else
                buf[0] = '\0';
            SetRect(&r, xhp, row.top, pr - S(20), row.bottom);
            es_draw(hdc, buf, &r, DT_RIGHT | DT_VCENTER | DT_SINGLELINE,
                    SC_DIM);
        }

        /* more above or below */
        SelectObject(hdc, small);
        if (sl_top > 0) {
            SetRect(&r, pl, ptop - S(22), pr, ptop - S(2));
            es_draw(hdc, "more above  (scroll or Up)", &r,
                    DT_CENTER | DT_SINGLELINE, SC_DIM);
        }
        if (sl_top + sl_fit < sl_nent) {
            SetRect(&r, pl, pbot + S(2), pr, pbot + S(22));
            es_draw(hdc, "more below  (scroll or Down)", &r,
                    DT_CENTER | DT_SINGLELINE, SC_DIM);
        }
    }

    SelectObject(hdc, btn);
    y = max(pbot + S(30), min(h - S(34) - S(56), pbot + S(40)));
    SetRect(&es_btn, (w - S(240)) / 2, y, (w + S(240)) / 2, y + S(46));
    mswin_sc_button(hdc, &es_btn, "Done", TRUE, es_hot, TRUE, TRUE, s);
    SelectObject(hdc, small);
    SetRect(&r, 0, h - S(34), w, h - S(10));
    mswin_sc_text(hdc,
                  sl_nent > sl_fit
                      ? "Up, Down or wheel: scroll      Enter or Esc: done"
                      : "Enter or Esc: done",
                  &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE, SC_DIM);

    SelectObject(hdc, of);
    DeleteObject(big);
    DeleteObject(sub);
    DeleteObject(head);
    DeleteObject(rankf);
    DeleteObject(pts);
    DeleteObject(name);
    DeleteObject(body);
    DeleteObject(small);
    DeleteObject(btn);
}

static void
es_paint(HWND hWnd, HDC hdc)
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
    s = es_scale(w, h);

    mdc = CreateCompatibleDC(hdc);
    mbm = CreateCompatibleBitmap(hdc, w, h);
    omb = SelectObject(mdc, mbm);
    {
        RECT all;

        SetRect(&all, 0, 0, w, h);
        es_fill(mdc, &all, SC_BG);
    }
    SetBkMode(mdc, TRANSPARENT);
    if (es_mode == ES_DEATH)
        es_paint_death(mdc, w, h, s);
    else
        es_paint_scores(mdc, w, h, s);
    BitBlt(hdc, 0, 0, w, h, mdc, 0, 0, SRCCOPY);
    SelectObject(mdc, omb);
    DeleteObject(mbm);
    DeleteDC(mdc);
}

#undef S

/*
 * input
 */

static void
sl_scroll(int by)
{
    int was = sl_top;

    sl_top += by;
    if (sl_top > sl_nent - sl_fit)
        sl_top = sl_nent - sl_fit;
    if (sl_top < 0)
        sl_top = 0;
    if (sl_top != was && es_hwnd)
        InvalidateRect(es_hwnd, NULL, FALSE);
}

static LRESULT CALLBACK
es_proc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);

        es_paint(hWnd, hdc);
        EndPaint(hWnd, &ps);
        return 0;
    }
    case WM_MOUSEMOVE: {
        POINT pt;
        boolean hot;

        pt.x = GET_X_LPARAM(lParam), pt.y = GET_Y_LPARAM(lParam);
        hot = PtInRect(&es_btn, pt) ? TRUE : FALSE;
        if (hot != es_hot) {
            TRACKMOUSEEVENT tme;

            es_hot = hot;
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
        if (es_hot) {
            es_hot = FALSE;
            InvalidateRect(hWnd, NULL, FALSE);
        }
        return 0;
    case WM_SETCURSOR:
        if (LOWORD(lParam) == HTCLIENT) {
            SetCursor(LoadCursor(NULL, es_hot ? IDC_HAND : IDC_ARROW));
            return TRUE;
        }
        break;
    case WM_LBUTTONDOWN:
        SetFocus(hWnd);
        if (es_hot) {
            es_down = TRUE;
            SetCapture(hWnd);
            InvalidateRect(hWnd, NULL, FALSE);
        }
        return 0;
    case WM_LBUTTONUP:
        if (GetCapture() == hWnd)
            ReleaseCapture();
        if (es_down) {
            es_down = FALSE;
            InvalidateRect(hWnd, NULL, FALSE);
            if (es_hot)
                es_done = TRUE;
        }
        return 0;
    case WM_MOUSEWHEEL:
        if (es_mode == ES_SCORES)
            sl_scroll(GET_WHEEL_DELTA_WPARAM(wParam) > 0 ? -1 : 1);
        return 0;
    case WM_GETDLGCODE:
        return DLGC_WANTALLKEYS;
    case WM_KEYDOWN:
        switch (wParam) {
        case VK_RETURN:
        case VK_ESCAPE:
        case VK_SPACE:
            es_done = TRUE;
            break;
        case VK_UP:
            sl_scroll(-1);
            break;
        case VK_DOWN:
            sl_scroll(1);
            break;
        case VK_PRIOR:
            sl_scroll(-sl_fit);
            break;
        case VK_NEXT:
            sl_scroll(sl_fit);
            break;
        case VK_HOME:
            sl_scroll(-sl_nent);
            break;
        case VK_END:
            sl_scroll(sl_nent);
            break;
        }
        return 0;
    case WM_COMMAND: /* the main window cancelling its popup */
        if (LOWORD(wParam) == IDCANCEL || LOWORD(wParam) == IDOK)
            es_done = TRUE;
        return 0;
    }
    return DefWindowProc(hWnd, msg, wParam, lParam);
}

static boolean
es_run(int mode)
{
    es_mode = mode;
    es_done = FALSE;
    es_hot = es_down = FALSE;
    SetRectEmpty(&es_btn);
    return mswin_sc_run(TEXT("MSNHEndScreen"), es_proc, &es_done, &es_hwnd,
                        0);
}

boolean
mswin_death_screen(const char *rip, const char *summary)
{
    mswin_end_snapshot(); /* if nothing was asked since */
    es_gather(rip, summary);
    return es_run(ES_DEATH);
}

boolean
mswin_scores_screen(void)
{
    boolean ok;

    sl_top = uiv_scores_parse(); /* with the hero's entry in view */
    sl_fit = 6;
    ok = es_run(ES_SCORES);
    mswin_scores_clear();
    return ok;
}
