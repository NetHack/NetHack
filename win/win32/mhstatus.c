/* $NHDT-Header: NetHack 5.0 mhstatus.c 2026/06/20_22:26:43 NetHack-5.0:1.47 $ */
/* Copyright (C) 2001 by Alex Kompel */
/* NetHack may be freely redistributed.  See license for details. */

#include <assert.h>
#include "winos.h"
#include "winMS.h"
#include "mhstatus.h"
#include "mhmsg.h"
#include "mhfont.h"
#include "mhtheme.h"
#include "mhinput.h"
#include "../share/uiview.h"

#ifndef STATUS_HILITES
#error STATUS_HILITES not defined
#endif

#define MAXWINDOWTEXT BUFSZ

#define STATUS_BLINK_INTERVAL 500 // milliseconds


extern COLORREF nhcolor_to_RGB(int c); /* from mhmap */
typedef struct back_buffer {
    HWND hWnd;
    HDC hdc;
    HBITMAP bm;
    HBITMAP orig_bm;
    int width;
    int height;
} back_buffer_t;

void back_buffer_free(back_buffer_t * back_buffer);
void back_buffer_allocate(back_buffer_t * back_buffer, int width, int height);
void back_buffer_size(back_buffer_t * back_buffer, int width, int height);
void back_buffer_init(back_buffer_t * back_buffer, HWND hWnd, int width, int height);

void back_buffer_free(back_buffer_t * back_buffer)
{
    if (back_buffer->bm != NULL) {
        SelectObject(back_buffer->hdc, back_buffer->orig_bm);
        DeleteObject(back_buffer->bm);
        back_buffer->bm = NULL;
    }
}

void back_buffer_allocate(back_buffer_t * back_buffer, int width, int height)
{
    HDC hdc = GetDC(back_buffer->hWnd);
    back_buffer->bm = CreateCompatibleBitmap(hdc, width, height);
    back_buffer->orig_bm =  SelectObject(back_buffer->hdc, back_buffer->bm);
    back_buffer->width = width;
    back_buffer->height = height;
    ReleaseDC(back_buffer->hWnd, hdc);
}

void back_buffer_size(back_buffer_t * back_buffer, int width, int height)
{
    if (back_buffer->bm == NULL || back_buffer->width != width
                                || back_buffer->height != height) {
        back_buffer_free(back_buffer);
        back_buffer_allocate(back_buffer, width, height);
    }
}

void back_buffer_init(back_buffer_t * back_buffer, HWND hWnd, int width, int height)
{
    back_buffer->hWnd = hWnd;
    back_buffer->hdc = CreateCompatibleDC(NULL);
    back_buffer->bm = NULL;

    back_buffer_size(back_buffer, width, height);
}


typedef struct mswin_nethack_status_window {
    int index;
    char window_text[NHSW_LINES][MAXWINDOWTEXT + 1];
    mswin_status_lines * status_lines;
    back_buffer_t back_buffer;
    boolean blink_state; /* true = invert blink text */
    boolean has_blink_fields; /* true if one or more has blink attribute */
} NHStatusWindow, *PNHStatusWindow;


/* the character panel's action buttons */
#define TH_MAXBTN 7
static struct th_btn {
    RECT r;
    int key;
} th_btns[TH_MAXBTN];
static int th_nbtn, th_hotbtn = -1;
static int th_btn_at(int, int);
static boolean th_panel_shown(void);
static void th_paint_status(PNHStatusWindow, HDC, int, int);

static TCHAR szStatusWindowClass[] = TEXT("MSNHStatusWndClass");
LRESULT CALLBACK StatusWndProc(HWND, UINT, WPARAM, LPARAM);
static void register_status_window_class(void);
static LRESULT onWMPaint(HWND hWnd, WPARAM wParam, LPARAM lParam);

#define DEFAULT_COLOR_BG_STATUS COLOR_WINDOW
#define DEFAULT_COLOR_FG_STATUS COLOR_WINDOWTEXT

HWND
mswin_init_status_window(void)
{
    static int run_once = 0;
    HWND ret;
    NHStatusWindow *data;
    RECT rt;
    int width, height;

    if (!run_once) {
        register_status_window_class();
        run_once = 1;
    }

    /* get window position */
    if (GetNHApp()->bAutoLayout) {
        SetRect(&rt, 0, 0, 0, 0);
    } else {
        mswin_get_window_placement(NHW_STATUS, &rt);
    }

    /* create status window object */
    width = rt.right - rt.left;
    height = rt.bottom - rt.top;
    ret = CreateWindow(szStatusWindowClass, NULL,
                       WS_CHILD | WS_CLIPSIBLINGS | WS_SIZEBOX,
                       rt.left, /* horizontal position of window */
                       rt.top,  /* vertical position of window */
                       width,   /* window width */
                       height,  /* window height */
                       GetNHApp()->hMainWnd, NULL, GetNHApp()->hApp, NULL);
    if (!ret)
        panic("Cannot create status window");

    /* Set window caption */
    SetWindowText(ret, "Status");

    /* create window data */
    data = (PNHStatusWindow) malloc(sizeof(NHStatusWindow));
    if (!data)
        panic("out of memory");

    windowdata[NHW_STATUS].address = (genericptr_t) data;
    ZeroMemory(data, sizeof(NHStatusWindow));
    SetWindowLongPtr(ret, GWLP_USERDATA, (LONG_PTR) data);

    back_buffer_init(&data->back_buffer, ret, width, height);

    mswin_apply_window_style(ret);

    if (status_bg_brush == NULL) {
        status_bg_color = (COLORREF)GetSysColor(DEFAULT_COLOR_BG_STATUS);
        status_bg_brush = CreateSolidBrush(status_bg_color);
    }

    if (status_fg_brush == NULL) {
        status_fg_color = (COLORREF)GetSysColor(DEFAULT_COLOR_FG_STATUS);
        status_fg_brush = CreateSolidBrush(status_fg_color);
    }

    /* set cursor blink timer */
    SetTimer(ret, 0, STATUS_BLINK_INTERVAL, NULL);

    return ret;
}

void
register_status_window_class(void)
{
    WNDCLASS wcex;
    ZeroMemory(&wcex, sizeof(wcex));

    wcex.style = CS_NOCLOSE;
    wcex.lpfnWndProc = (WNDPROC) StatusWndProc;
    wcex.cbClsExtra = 0;
    wcex.cbWndExtra = 0;
    wcex.hInstance = GetNHApp()->hApp;
    wcex.hIcon = NULL;
    wcex.hCursor = LoadCursor(NULL, IDC_ARROW);
    wcex.hbrBackground = NULL;
    wcex.lpszMenuName = NULL;
    wcex.lpszClassName = szStatusWindowClass;

    RegisterClass(&wcex);
}

LRESULT CALLBACK
StatusWndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    PNHStatusWindow data;

    data = (PNHStatusWindow) GetWindowLongPtr(hWnd, GWLP_USERDATA);
    switch (message) {
    case WM_MSNH_COMMAND: {
        switch (wParam) {
        case MSNH_MSG_PUTSTR: {
            PMSNHMsgPutstr msg_data = (PMSNHMsgPutstr) lParam;
            strncpy(data->window_text[data->index], msg_data->text,
                    MAXWINDOWTEXT);
            data->index = (data->index + 1) % NHSW_LINES;
            InvalidateRect(hWnd, NULL, TRUE);
        } break;

        case MSNH_MSG_CLEAR_WINDOW: {
            data->index = 0;
            ZeroMemory(data->window_text, sizeof(data->window_text));
            InvalidateRect(hWnd, NULL, TRUE);
        } break;

        case MSNH_MSG_GETTEXT: {
            PMSNHMsgGetText msg_data = (PMSNHMsgGetText) lParam;
            msg_data->buffer[0] = '\0';
            size_t space_remaining = msg_data->max_size;

            for (int line = 0; line < NHSW_LINES; line++) {
                mswin_status_line *status_line = &data->status_lines->lines[line];
                for (int i = 0; i < status_line->status_strings.count; i++) {
                    mswin_status_string * status_string = status_line->status_strings.status_strings[i];
                    if (status_string->str != NULL) {
                        if (status_string->space_in_front) {
                            strncat(msg_data->buffer, " ", space_remaining);
                            space_remaining = msg_data->max_size - strlen(msg_data->buffer);
                        }
                        strncat(msg_data->buffer, status_string->str, space_remaining);
                        space_remaining = msg_data->max_size - strlen(msg_data->buffer);
                    }
                }
                strncat(msg_data->buffer, "\r\n", space_remaining);
                space_remaining = msg_data->max_size - strlen(msg_data->buffer);
            }
        } break;

        case MSNH_MSG_UPDATE_STATUS: {
            PMSNHMsgUpdateStatus msg_data = (PMSNHMsgUpdateStatus) lParam;
            data->status_lines = msg_data->status_lines;
            InvalidateRect(hWnd, NULL, TRUE);
        } break;

                case MSNH_MSG_RANDOM_INPUT:
                    nhassert(0); // unexpected
                    break;

        } /* end switch( wParam ) { */
    } break;

    case WM_PAINT:
        return onWMPaint(hWnd, wParam, lParam);

    case WM_LBUTTONDOWN: { /* an action button */
        int b = th_btn_at(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));

        if (b >= 0)
            NHEVENT_KBD(th_btns[b].key);
        SetFocus(GetNHApp()->hMainWnd);
        return 0;
    }
    case WM_MOUSEMOVE: {
        int b = th_btn_at(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));

        if (b != th_hotbtn) {
            TRACKMOUSEEVENT tme;

            th_hotbtn = b;
            InvalidateRect(hWnd, NULL, FALSE);
            tme.cbSize = sizeof tme;
            tme.dwFlags = TME_LEAVE;
            tme.hwndTrack = hWnd;
            tme.dwHoverTime = 0;
            TrackMouseEvent(&tme);
        }
        return 0;
    }
    case WM_MOUSELEAVE:
        if (th_hotbtn >= 0) {
            th_hotbtn = -1;
            InvalidateRect(hWnd, NULL, FALSE);
        }
        return 0;

    case WM_SIZE: {
        RECT rt;
        GetWindowRect(hWnd, &rt);
        ScreenToClient(GetNHApp()->hMainWnd, (LPPOINT) &rt);
        ScreenToClient(GetNHApp()->hMainWnd, ((LPPOINT) &rt) + 1);
        mswin_update_window_placement(NHW_STATUS, &rt);
    }
        return FALSE;

    case WM_MOVE: {
        RECT rt;
        GetWindowRect(hWnd, &rt);
        ScreenToClient(GetNHApp()->hMainWnd, (LPPOINT) &rt);
        ScreenToClient(GetNHApp()->hMainWnd, ((LPPOINT) &rt) + 1);
        mswin_update_window_placement(NHW_STATUS, &rt);
    }
        return FALSE;

    case WM_DESTROY:
        free(data);
        SetWindowLongPtr(hWnd, GWLP_USERDATA, (LONG_PTR) 0);
        windowdata[NHW_STATUS].address = 0;
        break;

    case WM_SETFOCUS:
        SetFocus(GetNHApp()->hMainWnd);
        break;

    case WM_TIMER:
        data->blink_state = !data->blink_state;
        if (data->has_blink_fields)
            InvalidateRect(hWnd, NULL, TRUE);
        break;

    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/* the character panel, for a status window above or below the map: the
   core's status fields with the player's highlights, HP and Pw bars,
   worn equipment and buttons for what can be done here.  Its colours are
   shades of the status window's own, so windowcolors applies to it too */

#define TH_SHADE(pct) th_mix(status_bg_color, status_fg_color, pct)
#define TH_DIM TH_SHADE(62)
#define TH_HEADING \
    (iflags.wcolors[wcolor_status].fg ? status_fg_color : TH_ACCENT)

/* is the status window one of the wide ones? */
static boolean
th_panel_shown(void)
{
    return (iflags.wc_align_status != ALIGN_LEFT
            && iflags.wc_align_status != ALIGN_RIGHT);
}

/* the status field 'idx' if the core has enabled it */
static mswin_status_field *
th_field(PNHStatusWindow data, int idx)
{
    int line, i;

    for (line = 0; line < NHSW_LINES; line++) {
        mswin_status_fields *f = &data->status_lines->lines[line].status_fields;

        for (i = 0; i < f->count; i++)
            if (f->status_fields[i]->field_index == idx
                && f->status_fields[i]->enabled)
                return f->status_fields[i];
    }
    return (mswin_status_field *) 0;
}

/* a field's text without the blanks the core pads it with */
static const char *
th_trim(const char *src, char *dst, size_t n)
{
    size_t k;

    while (*src == ' ')
        src++;
    (void) strncpy(dst, src, n - 1);
    dst[n - 1] = '\0';
    for (k = strlen(dst); k > 0 && dst[k - 1] == ' '; k--)
        dst[k - 1] = '\0';
    return dst;
}

static COLORREF
th_ink(int color, COLORREF dflt)
{
    return (color >= 0 && color < CLR_MAX && color != NO_COLOR)
               ? nhcolor_to_RGB(color)
               : dflt;
}

static int
th_width(HDC hdc, const char *s)
{
    WCHAR w[BUFSZ];
    SIZE sz;

    winos_ascii_to_wide_str((const unsigned char *) s, w, SIZE(w));
    GetTextExtentPoint32W(hdc, w, (int) wcslen(w), &sz);
    return sz.cx;
}

static void
th_text(HDC hdc, int x, int y, const char *s, COLORREF c)
{
    WCHAR w[BUFSZ];

    SetTextColor(hdc, c);
    winos_ascii_to_wide_str((const unsigned char *) s, w, SIZE(w));
    TextOutW(hdc, x, y, w, (int) wcslen(w));
}

static void
th_round(HDC hdc, int l, int t, int r, int b, COLORREF fill)
{
    HBRUSH br = CreateSolidBrush(fill);
    HGDIOBJ ob = SelectObject(hdc, br),
            op = SelectObject(hdc, GetStockObject(NULL_PEN));

    RoundRect(hdc, l, t, r + 1, b + 1, UIV_CORNER_GDI, UIV_CORNER_GDI);
    SelectObject(hdc, op);
    SelectObject(hdc, ob);
    DeleteObject(br);
}

/* a highlighted piece of text: the rule's colour and attributes, with a
   filled background for inverse (blinking is drawn the same way);
   returns its width */
static int
th_styled(HDC hdc, int x, int y, const char *s, int color, int attr,
          COLORREF dflt)
{
    int fntatr = (attr & HL_BOLD) ? ATR_BOLD
                 : (attr & HL_ULINE) ? ATR_ULINE : ATR_NONE;
    cached_font *fnt = mswin_get_font(NHW_STATUS, fntatr, hdc, FALSE);
    HGDIOBJ old = SelectObject(hdc, fnt->hFont);
    COLORREF ink = th_ink(color, dflt);
    int w = th_width(hdc, s);

    if (attr & HL_DIM)
        ink = th_mix(status_bg_color, ink, 60);
    if (attr & (HL_INVERSE | HL_BLINK)) {
        TEXTMETRIC tm;

        GetTextMetrics(hdc, &tm);
        th_round(hdc, x - 3, y, x + w + 3, y + tm.tmHeight, ink);
        ink = status_bg_color;
    }
    th_text(hdc, x, y, s, ink);
    SelectObject(hdc, old);
    return w;
}

/* field 'idx' as the core formats it; returns the x past it */
static int
th_value(PNHStatusWindow data, HDC hdc, int x, int y, int idx,
         COLORREF dflt)
{
    mswin_status_field *f = th_field(data, idx);
    char buf[BUFSZ];

    if (!f || !*th_trim(f->string, buf, sizeof buf))
        return x;
    if (f->space_in_front)
        x += th_width(hdc, " ");
    return x + th_styled(hdc, x, y, buf, f->color, f->attribute, dflt);
}

/* "HP 29 / 32" over a bar filled that far */
static void
th_bar(HDC hdc, int x, int y, int w, int h, const char *label, int cur,
       int mx, COLORREF fill)
{
    char buf[64];
    int fw = (mx > 0) ? (int) ((long) w * max(0, min(cur, mx)) / mx) : 0;
    TEXTMETRIC tm;
    int tx, ty;

    th_round(hdc, x, y, x + w, y + h, TH_SHADE(10));
    if (fw > 0)
        th_round(hdc, x, y, x + max(fw, 3), y + h, fill);
    Sprintf(buf, "%s  %d / %d", label, cur, mx);
    GetTextMetrics(hdc, &tm);
    tx = x + (w - th_width(hdc, buf)) / 2;
    ty = y + (h - tm.tmHeight) / 2;
    /* with a drop shadow, so it reads over any fill colour */
    th_text(hdc, tx + 1, ty + 1, buf, RGB(8, 9, 12));
    th_text(hdc, tx, ty, buf, RGB(250, 250, 252));
}

/* a vertical rule between sections */
static void
th_rule(HDC hdc, int x, int t, int b)
{
    RECT r;
    HBRUSH br = CreateSolidBrush(TH_SHADE(18));

    SetRect(&r, x, t, x + 1, b);
    FillRect(hdc, &r, br);
    DeleteObject(br);
}

/* the equipment slots: what's worn and wielded, as tiles in two rows of
   six starting at x0; returns their width */
static int
th_paint_equip(HDC hdc, int x0, int y1, int rowh)
{
    struct obj *slot[12];
    int cell = rowh - 3, gap = 4, i;
    HDC tdc;
    HGDIOBJ oldBmp;

    uiv_equip_slots(slot);
    tdc = CreateCompatibleDC(hdc);
    oldBmp = SelectObject(tdc, GetNHApp()->bmpMapTiles);
    for (i = 0; i < 12; i++) {
        int cx = x0 + (i % 6) * (cell + gap);
        int cy = y1 + (i / 6) * rowh;
        struct obj *o = slot[i];
        /* the edge tells blessed or cursed, if that's known */
        COLORREF edge = (o && o->bknown && (o->cursed || o->blessed))
                            ? (COLORREF) uiv_equip_edge(o)
                            : TH_SHADE(18);

        th_round(hdc, cx, cy, cx + cell, cy + cell, edge);
        th_round(hdc, cx + 1, cy + 1, cx + cell - 1, cy + cell - 1,
                 o ? TH_SHADE(8) : status_bg_color);
        if (o) {
            glyph_info gi;
            int t, tx, ty, pad = max(1, cell / 10);

            map_glyphinfo(0, 0, obj_to_glyph(o, rn2_on_display_rng), 0,
                          &gi);
            t = gi.gm.tileidx;
            tx = (t % GetNHApp()->mapTilesPerLine) * GetNHApp()->mapTile_X;
            ty = (t / GetNHApp()->mapTilesPerLine) * GetNHApp()->mapTile_Y;
            (*GetNHApp()->lpfnTransparentBlt)(
                hdc, cx + pad, cy + pad, cell - 2 * pad, cell - 2 * pad, tdc,
                tx, ty, GetNHApp()->mapTile_X, GetNHApp()->mapTile_Y,
                TILE_BK_COLOR);
        }
    }
    SelectObject(tdc, oldBmp);
    DeleteDC(tdc);
    return 6 * cell + 5 * gap;
}

/* lay the action buttons out from the right edge, in up to two rows;
   returns the left edge of what was drawn */
static int
th_paint_actions(HDC hdc, int width, int y1, int y2, int rowh)
{
    struct uiv_action act[TH_MAXBTN];
    int i, x = width - 20, left = width, row = 0;
    TEXTMETRIC tm;

    th_nbtn = uiv_actions(act, TH_MAXBTN, TRUE);
    GetTextMetrics(hdc, &tm);
    for (i = th_nbtn - 1; i >= 0; i--) {
        struct th_btn *b = &th_btns[i];
        int lw = th_width(hdc, act[i].label),
            hw = th_width(hdc, act[i].hint);
        int bw = lw + hw + 30, ty;

        b->key = act[i].key;
        SetRectEmpty(&b->r);
        if (x - bw < width / 2 && row == 0) /* wrap to the second row */
            row = 1, x = width - 20;
        if (x - bw < width / 2)
            continue;
        SetRect(&b->r, x - bw, (row ? y2 : y1) + 1, x,
                (row ? y2 : y1) + rowh - 3);
        th_round(hdc, b->r.left, b->r.top, b->r.right, b->r.bottom,
                 TH_SHADE(i == th_hotbtn ? 20 : 9));
        ty = b->r.top + (b->r.bottom - b->r.top - tm.tmHeight) / 2;
        th_text(hdc, b->r.left + 10, ty, act[i].label, status_fg_color);
        th_text(hdc, b->r.right - 10 - hw, ty, act[i].hint,
                (i == th_hotbtn) ? TH_HEADING : TH_DIM);
        x -= bw + 6;
        left = min(left, (int) b->r.left);
    }
    return left;
}

static int
th_btn_at(int x, int y)
{
    int i;
    POINT pt;

    pt.x = x, pt.y = y;
    for (i = 0; i < th_nbtn; i++)
        if (PtInRect(&th_btns[i].r, pt))
            return i;
    return -1;
}

/* is this one of the condition strings, rather than a field's? */
static boolean
th_is_condition(const mswin_status_line *line, const char *str)
{
    int i;

    for (i = 0; i < line->status_fields.count; i++)
        if (line->status_fields.status_fields[i]->string == str)
            return FALSE;
    return TRUE;
}

/* hunger, encumbrance and the conditions, as chips from x to 'right',
   wrapping onto the second row */
static void
th_paint_conditions(PNHStatusWindow data, HDC hdc, int x, int right,
                    int y1, int y2, int rowh)
{
    static const int lead[2] = { BL_HUNGER, BL_CAP };
    mswin_status_line *line = &data->status_lines->lines[1];
    int i, cx = x, cy = y1;
    char buf[BUFSZ];

    for (i = 0; i < SIZE(lead) + line->status_strings.count; i++) {
        const char *s;
        int color, attr, cw;

        if (i < SIZE(lead)) {
            mswin_status_field *f = th_field(data, lead[i]);

            if (!f)
                continue;
            s = f->string, color = f->color, attr = f->attribute;
        } else {
            mswin_status_string *ss =
                line->status_strings.status_strings[i - SIZE(lead)];

            if (!ss->str || !th_is_condition(line, ss->str))
                continue;
            s = ss->str, color = ss->color, attr = ss->attribute;
        }
        if (!*th_trim(s, buf, sizeof buf))
            continue;
        cw = th_width(hdc, buf) + 16;
        if (cx + cw > right && cy == y1)
            cx = x, cy = y2;
        if (cx + cw > right)
            break;
        th_round(hdc, cx, cy + 1, cx + cw, cy + rowh - 3, TH_SHADE(9));
        (void) th_styled(hdc, cx + 8, cy + 2, buf, color, attr, TH_HEADING);
        cx += cw + 6;
    }
}

static void
th_paint_status(PNHStatusWindow data, HDC hdc, int width, int height)
{
    /* the order the six are shown in, with the game's own index */
    static const int statfld[6] = { BL_STR, BL_DX, BL_CO,
                                    BL_IN, BL_WI, BL_CH };
    static const int statattr[6] = { A_STR, A_DEX, A_CON,
                                     A_INT, A_WIS, A_CHA };
    cached_font *fn = mswin_get_font(NHW_STATUS, ATR_NONE, hdc, FALSE);
    TEXTMETRIC tm;
    int rowh, y1, y2, x, x1, x2, i, colw, actx;
    int arrow[6];
    mswin_status_field *hpf;

    SelectObject(hdc, fn->hFont);
    GetTextMetrics(hdc, &tm);
    rowh = tm.tmHeight + tm.tmHeight / 4;
    y1 = max(6, (height - 2 * rowh) / 2), y2 = y1 + rowh;
    SetBkMode(hdc, TRANSPARENT);
    x = 12;

    /* title; alignment and where */
    x1 = th_value(data, hdc, x, y1, BL_TITLE, TH_HEADING);
    x2 = th_value(data, hdc, x, y2, BL_ALIGN, TH_DIM);
    x2 = th_value(data, hdc, x2 + th_width(hdc, "  "), y2, BL_LEVELDESC,
                  TH_DIM);
    x = max(x1, x2) + 18;
    th_rule(hdc, x - 9, y1, y2 + rowh - 2);

    /* HP and Pw bars */
    {
        int bw = max(170, tm.tmAveCharWidth * 22), bh = rowh - 6;
        int hp = Upolyd ? u.mh : u.uhp, hpmax = Upolyd ? u.mhmax : u.uhpmax;

        hpf = th_field(data, BL_HP);
        th_bar(hdc, x, y1 + 2, bw, bh, "HP", hp, hpmax,
               th_ink(hpf ? hpf->color : NO_COLOR,
                      (COLORREF) uiv_hp_color(hpmax > 0 ? hp * 100 / hpmax
                                                        : 0)));
        hpf = th_field(data, BL_ENE);
        th_bar(hdc, x, y2 + 2, bw, bh, "Pw", u.uen, u.uenmax,
               th_ink(hpf ? hpf->color : NO_COLOR, RGB(70, 120, 220)));
        x += bw + 18;
        th_rule(hdc, x - 9, y1, y2 + rowh - 2);
    }

    /* the six characteristics; for 50 turns after one changes, an arrow
       shows which way it went */
    colw = tm.tmAveCharWidth * 10;
    uiv_stat_arrows(arrow);
    for (i = 0; i < 6; i++) {
        int sx = x + (i % 3) * colw, sy = (i < 3) ? y1 : y2;
        int dir = arrow[statattr[i]];
        int ax = th_value(data, hdc, sx, sy, statfld[i], status_fg_color);

        if (dir)
            th_text(hdc, ax + 2, sy, dir > 0 ? "+" : "-",
                    dir > 0 ? RGB(104, 210, 98) : RGB(235, 84, 76));
    }
    x += 3 * colw + 10;
    th_rule(hdc, x - 9, y1, y2 + rowh - 2);

    /* armour class and experience; gold, the turn and the score */
    x1 = th_value(data, hdc, x, y1, BL_AC, status_fg_color);
    x1 = th_value(data, hdc, x1 + th_width(hdc, " "), y1,
                  Upolyd ? BL_HD : BL_XP, status_fg_color);
    if (!Upolyd)
        x1 = th_value(data, hdc, x1, y1, BL_EXP, status_fg_color);
    x2 = th_value(data, hdc, x, y2, BL_GOLD, RGB(242, 210, 96));
    x2 = th_value(data, hdc, x2 + th_width(hdc, " "), y2, BL_TIME, TH_DIM);
    x2 = th_value(data, hdc, x2 + th_width(hdc, " "), y2, BL_SCORE, TH_DIM);
    x = max(x1, x2) + 18;
    th_rule(hdc, x - 9, y1, y2 + rowh - 2);

    x += th_paint_equip(hdc, x, y1, rowh) + 18;
    th_rule(hdc, x - 9, y1, y2 + rowh - 2);

    if (iflags.action_buttons) {
        actx = th_paint_actions(hdc, width, y1, y2, rowh);
    } else {
        th_nbtn = 0;
        actx = width;
    }
    SelectObject(hdc, fn->hFont);
    th_paint_conditions(data, hdc, x, actx - 12, y1, y2, rowh);
}

static LRESULT
onWMPaint(HWND hWnd, WPARAM wParam UNUSED, LPARAM lParam UNUSED)
{
    SIZE sz;
    WCHAR wbuf[BUFSZ];
    RECT rt;
    PAINTSTRUCT ps;
    PNHStatusWindow data;
    int width, height;
    RECT clear_rect;
    HDC front_buffer_hdc;

    data = (PNHStatusWindow) GetWindowLongPtr(hWnd, GWLP_USERDATA);

    front_buffer_hdc = BeginPaint(hWnd, &ps);
    GetClientRect(hWnd, &rt);

    width = rt.right - rt.left;
    height = rt.bottom - rt.top;

    back_buffer_size(&data->back_buffer, width, height);

    HDC hdc = data->back_buffer.hdc;

    SetBkColor(hdc, status_bg_color);
    SetTextColor(hdc, status_fg_color);

    clear_rect.left = 0;
    clear_rect.top = 0;
    clear_rect.right = width;
    clear_rect.bottom = height;

    FillRect(hdc, &clear_rect, status_bg_brush);

    th_nbtn = 0; /* no buttons unless the panel draws them */
    if (data->status_lines != NULL && th_panel_shown()) {
        data->has_blink_fields = FALSE;
        th_paint_status(data, hdc, width, height);
    } else if (data->status_lines != NULL) {
        
        data->has_blink_fields = FALSE;

        for (int line = 0; line < NHSW_LINES; line++) {
            LONG left = rt.left;
            LONG cy = 0;
            int vlen;

            mswin_status_line * status_line = &data->status_lines->lines[line];

            for (int i = 0; i < status_line->status_strings.count; i++) {
                mswin_status_string * status_string = status_line->status_strings.status_strings[i];
                int clr, atr;
                int fntatr = ATR_NONE;
                COLORREF nFg, nBg;

                if (status_string->str == NULL || status_string->str[0] == '\0')
                    continue;

                clr = status_string->color;
                atr = status_string->attribute;

                const char *str = status_string->str;

                vlen = strlen(str);

                if (atr & HL_BOLD)
                    fntatr = ATR_BOLD;
                else if (atr & HL_INVERSE)
                    fntatr = ATR_INVERSE;
                else if (atr & HL_ULINE)
                    fntatr = ATR_ULINE;
                else if (atr & HL_BLINK) {
                    data->has_blink_fields = TRUE;
                    if (data->blink_state) {
                        fntatr = ATR_INVERSE;
                        atr |= HL_INVERSE;
                    }
                }
                else if (atr & HL_DIM)
                    fntatr = ATR_DIM;

                cached_font * fnt = mswin_get_font(NHW_STATUS, fntatr, hdc, FALSE);

                BOOL useUnicode = fnt->supportsUnicode;

                winos_ascii_to_wide_str((const unsigned char *) str, wbuf, SIZE(wbuf));

                nFg = (clr == NO_COLOR ? status_fg_color
                    : ((clr >= 0 && clr < CLR_MAX) ? nhcolor_to_RGB(clr)
                        : status_fg_color));

                if (atr & HL_DIM) {
                    /* make a dim representation - this can produce color shift */
                    float redReduction = 0.5f;
                    float greenReduction = 0.5f;
                    float blueReduction = 0.25f;
                    uchar red = (uchar)(GetRValue(nFg) * (1.0f - redReduction));
                    uchar green = (uchar)(GetGValue(nFg) * (1.0f - greenReduction));
                    uchar blue = (uchar)(GetBValue(nFg) * (1.0f - blueReduction));
                    nFg = RGB(red, green, blue);
                }

                nBg = status_bg_color;

                if (status_string->space_in_front)
                    rt.left += fnt->width;

                sz.cy = -1;

                if (status_string->draw_bar && iflags.wc2_hitpointbar) {
                    /* NOTE: we current don't support bar attributes */

                    /* when we are drawing bar we need to look at the hp status
                     * field to get the correct percentage and color */
                    COLORREF bar_color = nhcolor_to_RGB(status_string->bar_color);
                    HBRUSH back_brush = CreateSolidBrush(bar_color);
                    RECT barrect;

                    /* prepare for drawing */
                    SelectObject(hdc, fnt->hFont);
                    SetBkMode(hdc, OPAQUE);
                    SetBkColor(hdc, status_bg_color);
                    SetTextColor(hdc, status_fg_color);

                    if (useUnicode) {
                        /* get bounding rectangle */
                        GetTextExtentPoint32W(hdc, wbuf, vlen, &sz);

                        /* first draw title normally */
                        DrawTextW(hdc, wbuf, vlen, &rt, DT_LEFT);
                    }
                    else {
                        /* get bounding rectangle */
                        GetTextExtentPoint32A(hdc, str, vlen, &sz);

                        /* first draw title normally */
                        DrawTextA(hdc, str, vlen, &rt, DT_LEFT);
                    }
                    int bar_percent = status_string->bar_percent;
                    if (bar_percent > 0) {
                        /* calc bar length */
                        barrect.left = rt.left;
                        barrect.top = rt.top;
                        barrect.bottom = sz.cy;
                        if (bar_percent > 0)
                            barrect.right = (int)((bar_percent * sz.cx) / 100);
                        /* else
                            barrect.right = sz.cx; */

                            /* then draw hpbar on top of title */
                        FillRect(hdc, &barrect, back_brush);
                        SetBkMode(hdc, TRANSPARENT);
                        SetTextColor(hdc, nBg);

                        if (useUnicode)
                            DrawTextW(hdc, wbuf, vlen, &barrect, DT_LEFT);
                        else
                            DrawTextA(hdc, str, vlen, &barrect, DT_LEFT);
                    }
                    DeleteObject(back_brush);
                }
                else {
                    if (atr & HL_INVERSE) {
                        COLORREF tmp = nFg;
                        nFg = nBg;
                        nBg = tmp;
                    }

                    /* prepare for drawing */
                    SelectObject(hdc, fnt->hFont);
                    SetBkMode(hdc, OPAQUE);
                    SetBkColor(hdc, nBg);
                    SetTextColor(hdc, nFg);

                    if (useUnicode) {
                        /* get bounding rectangle */
                        GetTextExtentPoint32W(hdc, wbuf, vlen, &sz);

                        /* draw */
                        DrawTextW(hdc, wbuf, vlen, &rt, DT_LEFT);
                    }
                    else {
                        /* get bounding rectangle */
                        GetTextExtentPoint32A(hdc, str, vlen, &sz);

                        /* draw */
                        DrawTextA(hdc, str, vlen, &rt, DT_LEFT);
                    }
                }
                assert(sz.cy >= 0);

                rt.left += sz.cx;
                cy = max(cy, sz.cy);
            }

            rt.left = left;
            rt.top += cy;
        }
    }

    BitBlt(front_buffer_hdc, 0, 0, width, height, hdc, 0, 0, SRCCOPY);

    EndPaint(hWnd, &ps);

    return 0;
}

void
mswin_status_window_size(HWND hWnd, LPSIZE sz)
{
    RECT rt;

    GetClientRect(hWnd, &rt);

    PNHStatusWindow data = (PNHStatusWindow) GetWindowLongPtr(hWnd, GWLP_USERDATA);
    if (data) {
        HDC hdc = GetDC(hWnd);
        cached_font * font = mswin_get_font(NHW_STATUS, ATR_NONE, hdc, FALSE);
        HGDIOBJ saveFont = SelectObject(hdc, font->hFont);

        SIZE text_sz;
        GetTextExtentPoint32(hdc, _T("W"), 1, &text_sz);

        TEXTMETRIC tm;
        GetTextMetrics(hdc, &tm);

        rt.bottom = rt.top + text_sz.cy * NHSW_LINES;
        if (th_panel_shown()) /* the character panel: two roomy rows */
            rt.bottom = rt.top + 2 * (text_sz.cy + text_sz.cy / 4) + 16;

        SelectObject(hdc, saveFont);
        ReleaseDC(hWnd, hdc);
    }
    AdjustWindowRect(&rt, GetWindowLong(hWnd, GWL_STYLE), FALSE);
    sz->cx = rt.right - rt.left;
    sz->cy = rt.bottom - rt.top;
}
