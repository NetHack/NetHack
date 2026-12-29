/* NetHack 5.0 mhtopbar.c */
/* NetHack may be freely redistributed.  See license for details. */

/*
 * The menu bar, in place of the Win32 menu so that it can take the
 * window colours.  Each topic opens a drop-down.  A command shows the key
 * it's bound to and choosing it types that key, so the menus teach the
 * keys; the rest are the main window's own menu commands.
 */

#include "win10.h"
#include "winos.h"
#include "winMS.h"
#include "func_tab.h"
#include "resource.h"
#include "mhfont.h"
#include "mhinput.h"
#include "mhmain.h"
#include "mhmap.h"
#include "mhtheme.h"
#include "mhtopbar.h"
#include "../share/uiview.h"

extern COLORREF menu_bg_color, menu_fg_color;

#define TB_SHADE(pct) th_mix(menu_bg_color, menu_fg_color, pct)
#define TB_ACCENT \
    (iflags.wcolors[wcolor_menu].fg ? menu_fg_color : TH_ACCENT)

#define TB_KEY 1   /* type the command's key */
#define TB_WIN 2   /* a main window menu command (IDM_*) */
#define TB_INVEN 3 /* show or hide the inventory panel */
#define TB_SEP 4
#define TB_ZOOM 5   /* map zoom: id +1, -1, 0 */
#define TB_MSGPOS 6 /* where messages sit on the map: msg_position */
#define TB_FLOAT 7  /* messages on the map, or in their own window */

struct tb_item {
    const char *label;
    int kind;
    const char *cmd;    /* TB_KEY: the extended command */
    const char *prefix; /* ... and one to type before it, if any */
    int id;             /* TB_WIN */
};

#define TBK(l, c) { l, TB_KEY, c, NULL, 0 }
#define TBW(l, id) { l, TB_WIN, NULL, NULL, id }
#define TBSEP { NULL, TB_SEP, NULL, NULL, 0 }

static const struct tb_item tb_game[] = {
    TBK("Save and quit", "save"),
    TBW("Quit without saving", IDM_EXIT),
    TBSEP,
    TBK("Options", "options"),
    { "All options", TB_KEY, "options", "reqmenu", 0 },
};
static const struct tb_item tb_view[] = {
    { "Zoom in", TB_ZOOM, NULL, NULL, 1 },
    { "Zoom out", TB_ZOOM, NULL, NULL, -1 },
    { "Zoom to whole level", TB_ZOOM, NULL, NULL, 0 },
    TBSEP,
    { "Floating messages", TB_FLOAT, NULL, NULL, 0 },
    { "Messages: top left", TB_MSGPOS, NULL, NULL, 0 },
    { "Messages: top centre", TB_MSGPOS, NULL, NULL, 1 },
    { "Messages: top right", TB_MSGPOS, NULL, NULL, 2 },
    { "Messages: bottom left", TB_MSGPOS, NULL, NULL, 3 },
    { "Messages: bottom centre", TB_MSGPOS, NULL, NULL, 4 },
    { "Messages: bottom right", TB_MSGPOS, NULL, NULL, 5 },
    TBSEP,
    { "Show or hide inventory", TB_INVEN, NULL, NULL, 0 },
    TBK("Previous messages", "prevmsg"),
    TBK("Dungeon overview", "overview"),
    TBSEP,
    TBW("Tiles", IDM_MAP_TILES),
    TBW("ASCII 4x6", IDM_MAP_ASCII4X6),
    TBW("ASCII 6x8", IDM_MAP_ASCII6X8),
    TBW("ASCII 8x8", IDM_MAP_ASCII8X8),
    TBW("ASCII 16x8", IDM_MAP_ASCII16X8),
    TBW("ASCII 7x12", IDM_MAP_ASCII7X12),
    TBW("ASCII 8x12", IDM_MAP_ASCII8X12),
    TBW("ASCII 16x12", IDM_MAP_ASCII16X12),
    TBW("ASCII 12x16", IDM_MAP_ASCII12X16),
    TBW("ASCII 10x18", IDM_MAP_ASCII10X18),
    TBW("Fit to screen", IDM_MAP_FIT_TO_SCREEN),
    TBSEP,
    TBW("Copy map to clipboard", IDM_SETTING_SCREEN_TO_CLIPBOARD),
    TBW("Save map to file", IDM_SETTING_SCREEN_TO_FILE),
};
static const struct tb_item tb_move[] = {
    TBK("Search", "search"), TBK("Rest a turn", "wait"),
    TBK("Go up", "up"),      TBK("Go down", "down"),
    TBK("Travel", "travel"), TBSEP,
    TBK("Kick", "kick"),     TBK("Jump", "jump"),
    TBK("Sit", "sit"),
};
static const struct tb_item tb_items[] = {
    TBK("Inventory", "inventory"), TBK("Pick up", "pickup"),
    TBK("Drop", "drop"),           TBK("Drop several", "droptype"),
    TBSEP,
    TBK("Eat", "eat"),             TBK("Quaff", "quaff"),
    TBK("Read", "read"),           TBK("Apply", "apply"),
    TBK("Throw", "throw"),         TBK("Fire", "fire"),
    TBSEP,
    TBK("Loot", "loot"),           TBK("Dip", "dip"),
    TBK("Name or call", "name"),   TBK("Adjust letters", "adjust"),
};
static const struct tb_item tb_gear[] = {
    TBK("Wield", "wield"),       TBK("Swap weapons", "swap"),
    TBK("Quiver", "quiver"),     TBSEP,
    TBK("Wear", "wear"),         TBK("Take off", "takeoff"),
    TBK("Put on", "puton"),      TBK("Remove", "remove"),
    TBSEP,
    TBK("Show equipment", "seeall"),
};
static const struct tb_item tb_act[] = {
    TBK("Open", "open"),         TBK("Close", "close"),
    TBK("Force a lock", "force"), TBK("Untrap", "untrap"),
    TBK("Engrave", "engrave"),   TBSEP,
    TBK("Chat", "chat"),         TBK("Pay", "pay"),
    TBK("Pray", "pray"),         TBK("Offer", "offer"),
};
static const struct tb_item tb_magic[] = {
    TBK("Cast a spell", "cast"), TBK("Known spells", "showspells"),
    TBK("Zap a wand", "zap"),    TBSEP,
    TBK("Turn undead", "turn"),  TBK("Invoke", "invoke"),
    TBK("Enhance skills", "enhance"),
};
static const struct tb_item tb_info[] = {
    TBK("Attributes", "attributes"), TBK("Look here", "look"),
    TBK("Far look", "glance"),       TBK("What is a symbol", "whatis"),
    TBK("Discoveries", "known"),     TBK("Conduct", "conduct"),
};
static const struct tb_item tb_window[] = {
    TBW("NetHack mode", IDM_NHMODE),
    TBW("Auto arrange windows", IDM_SETTING_AUTOLAYOUT),
    TBW("Lock windows", IDM_SETTING_LOCKWINDOWS),
    TBSEP,
    TBW("Clear all settings", IDM_CLEARSETTINGS),
};
static const struct tb_item tb_help[] = {
    TBK("Help menu", "help"),
    TBW("Long description of the game", IDM_HELP_LONG),
    TBW("List of commands", IDM_HELP_COMMANDS),
    TBW("History of NetHack", IDM_HELP_HISTORY),
    TBW("Info on a display character", IDM_HELP_INFO_CHAR),
    TBW("Info on what a given key does", IDM_HELP_INFO_KEY),
    TBW("List of game options", IDM_HELP_OPTIONS),
    TBW("Longer list of game options", IDM_HELP_OPTIONS_LONG),
    TBW("List of extended commands", IDM_HELP_EXTCMD),
    TBW("The NetHack license", IDM_HELP_LICENSE),
    TBW("NetHack for Windows help", IDM_HELP_PORTHELP),
    TBSEP,
    TBW("About", IDM_ABOUT),
};

static const struct tb_topic {
    const char *name;
    const struct tb_item *items;
    int n;
} tb_topics[] = {
    { "Game", tb_game, SIZE(tb_game) },
    { "View", tb_view, SIZE(tb_view) },
    { "Move", tb_move, SIZE(tb_move) },
    { "Items", tb_items, SIZE(tb_items) },
    { "Gear", tb_gear, SIZE(tb_gear) },
    { "Act", tb_act, SIZE(tb_act) },
    { "Magic", tb_magic, SIZE(tb_magic) },
    { "Info", tb_info, SIZE(tb_info) },
    { "Window", tb_window, SIZE(tb_window) },
    { "Help", tb_help, SIZE(tb_help) },
};
#define TB_NTOPIC ((int) SIZE(tb_topics))

static HWND tb_hwnd;
static int tb_hot = -1, tb_open = -1;
static int tb_x[SIZE(tb_topics) + 1]; /* topic left edges, and the end */
static RECT tb_inv; /* the inventory button, at the right end */

int
mswin_topbar_height(void)
{
    HDC hdc;
    cached_font *f;
    int h;

    if (!tb_hwnd)
        return 0;
    /* not before the font sizes are settled */
    if (iflags.wc_fontsiz_menu < NHFONT_SIZE_MIN
        || iflags.wc_fontsiz_menu > NHFONT_SIZE_MAX)
        return 24;
    hdc = GetDC(tb_hwnd);
    f = mswin_get_font(NHW_MENU, ATR_NONE, hdc, FALSE);
    h = f->height + f->height / 2 + 2;
    ReleaseDC(tb_hwnd, hdc);
    return h;
}

void
mswin_topbar_place(int width)
{
    if (tb_hwnd) {
        MoveWindow(tb_hwnd, 0, 0, width, mswin_topbar_height(), TRUE);
        InvalidateRect(tb_hwnd, NULL, TRUE);
    }
}

void
mswin_topbar_refresh(void)
{
    if (tb_hwnd)
        InvalidateRect(tb_hwnd, NULL, TRUE);
}

/* what an entry shows at its right side: the key, or its state */
static void
tb_hint(const struct tb_item *it, char *buf, size_t bufsz)
{
    buf[0] = '\0';
    if (it->kind == TB_KEY) {
        char k[BUFSZ], p[BUFSZ];
        int key = uiv_cmd_key(it->cmd),
            pre = it->prefix ? uiv_cmd_key(it->prefix) : 0;

        if (!key)
            Snprintf(buf, bufsz, "#%s", it->cmd);
        else if (pre)
            Snprintf(buf, bufsz, "%s %s", key2txt((uchar) pre, p),
                     key2txt((uchar) key, k));
        else
            Snprintf(buf, bufsz, "%s", key2txt((uchar) key, k));
    } else if (it->kind == TB_INVEN) {
        Snprintf(buf, bufsz, "%s",
                 iflags.hide_inventory ? "hidden" : "shown");
    } else if (it->kind == TB_ZOOM) {
        Snprintf(buf, bufsz, "%s",
                 it->id > 0 ? "Ctrl+=" : it->id < 0 ? "Ctrl+-" : "Ctrl+0");
    } else if (it->kind == TB_FLOAT) {
        Snprintf(buf, bufsz, "%s", iflags.msg_overlay ? "on" : "off");
    } else if (it->kind == TB_MSGPOS) {
        if (iflags.msg_overlay && it->id == iflags.msg_position)
            Snprintf(buf, bufsz, "in use");
    } else if (it->kind == TB_WIN) {
        boolean on = (it->id == IDM_NHMODE)
                         ? GetNHApp()->regNetHackMode != 0
                     : (it->id == IDM_SETTING_AUTOLAYOUT)
                         ? GetNHApp()->bAutoLayout != 0
                     : (it->id == IDM_SETTING_LOCKWINDOWS)
                         ? GetNHApp()->bWindowsLocked != 0
                         : FALSE;

        if (on)
            Snprintf(buf, bufsz, "on");
    }
}

/* type a command: its key, or "#name" if no key is bound to it */
static void
tb_type(const char *cmd)
{
    int key = uiv_cmd_key(cmd);

    if (key) {
        NHEVENT_KBD(key);
    } else {
        NHEVENT_KBD('#');
        while (*cmd)
            NHEVENT_KBD(*cmd++);
        NHEVENT_KBD('\n');
    }
}

static void
tb_run(const struct tb_item *it)
{
    switch (it->kind) {
    case TB_KEY:
        if (it->prefix)
            tb_type(it->prefix);
        tb_type(it->cmd);
        break;
    case TB_WIN:
        SendMessage(GetNHApp()->hMainWnd, WM_COMMAND,
                    MAKEWPARAM(it->id, 0), 0);
        break;
    case TB_ZOOM:
        mswin_map_zoom(it->id);
        break;
    case TB_FLOAT:
    case TB_MSGPOS:
        if (it->kind == TB_FLOAT) {
            iflags.msg_overlay = !iflags.msg_overlay;
        } else { /* picking a place floats them */
            iflags.msg_position = it->id;
            iflags.msg_overlay = TRUE;
        }
        mswin_layout_main_window(NULL);
        InvalidateRect(mswin_hwnd_from_winid(WIN_MESSAGE), NULL, TRUE);
        InvalidateRect(mswin_hwnd_from_winid(WIN_MAP), NULL, FALSE);
        break;
    case TB_INVEN:
        iflags.hide_inventory = !iflags.hide_inventory;
        mswin_layout_main_window(NULL);
        break;
    }
    SetFocus(GetNHApp()->hMainWnd);
}

static void
tb_fill(HDC hdc, const RECT *r, COLORREF c)
{
    HBRUSH br = CreateSolidBrush(c);

    FillRect(hdc, r, br);
    DeleteObject(br);
}

static void
tb_paint(HWND hWnd)
{
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hWnd, &ps);
    RECT rc, r;
    cached_font *f;
    HGDIOBJ of;
    int i, x = 10, pad;

    GetClientRect(hWnd, &rc);
    tb_fill(hdc, &rc, menu_bg_color);
    if (iflags.wc_fontsiz_menu < NHFONT_SIZE_MIN
        || iflags.wc_fontsiz_menu > NHFONT_SIZE_MAX) {
        EndPaint(hWnd, &ps); /* too early to make the font */
        return;
    }
    f = mswin_get_font(NHW_MENU, ATR_NONE, hdc, FALSE);
    of = SelectObject(hdc, f->hFont);
    pad = max(10, f->width * 2);
    r = rc;
    r.top = r.bottom - 1;
    tb_fill(hdc, &r, TB_SHADE(18));
    SetBkMode(hdc, TRANSPARENT);
    for (i = 0; i < TB_NTOPIC; i++) {
        SIZE sz;

        GetTextExtentPoint32A(hdc, tb_topics[i].name,
                              (int) strlen(tb_topics[i].name), &sz);
        tb_x[i] = x;
        SetRect(&r, x, 2, x + sz.cx + 2 * pad, rc.bottom - 3);
        if (i == tb_open || i == tb_hot)
            tb_fill(hdc, &r, TB_SHADE(9));
        if (i == tb_open) { /* a line under the open topic */
            RECT u = r;

            u.top = u.bottom - 2;
            tb_fill(hdc, &u, TB_ACCENT);
        }
        SetTextColor(hdc, (i == tb_open || i == tb_hot) ? menu_fg_color
                                                        : TB_SHADE(62));
        DrawTextA(hdc, tb_topics[i].name, -1, &r,
                  DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        x = r.right + 2;
    }
    tb_x[TB_NTOPIC] = x;
    SetRectEmpty(&tb_inv);
    if (iflags.perm_invent) { /* above the inventory panel */
        const char *lab = iflags.hide_inventory ? "Show inventory"
                                                : "Hide inventory";
        SIZE sz;

        GetTextExtentPoint32A(hdc, lab, (int) strlen(lab), &sz);
        SetRect(&tb_inv, rc.right - sz.cx - 2 * pad - 8, 2, rc.right - 8,
                rc.bottom - 3);
        if (tb_hot == TB_NTOPIC)
            tb_fill(hdc, &tb_inv, TB_SHADE(9));
        SetTextColor(hdc, tb_hot == TB_NTOPIC ? TB_ACCENT : TB_SHADE(62));
        DrawTextA(hdc, lab, -1, &tb_inv,
                  DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    }
    SelectObject(hdc, of);
    EndPaint(hWnd, &ps);
}

static int
tb_hit(int x)
{
    int i;

    if (x >= tb_inv.left && x < tb_inv.right)
        return TB_NTOPIC; /* the inventory button */
    for (i = 0; i < TB_NTOPIC; i++)
        if (x >= tb_x[i] && x < tb_x[i + 1])
            return i;
    return -1;
}

static void
tb_open_topic(HWND hWnd, int t)
{
    const struct tb_topic *tp = &tb_topics[t];
    HMENU pop = CreatePopupMenu();
    HBRUSH menubg = CreateSolidBrush(menu_bg_color);
    MENUINFO mi;
    POINT pt;
    int i, cmd;

    for (i = 0; i < tp->n; i++)
        AppendMenuA(pop,
                    MF_OWNERDRAW
                        | (tp->items[i].kind == TB_SEP ? MF_DISABLED : 0),
                    1000 + i, (LPCSTR) &tp->items[i]);
    ZeroMemory(&mi, sizeof mi);
    mi.cbSize = sizeof mi;
    mi.fMask = MIM_BACKGROUND;
    mi.hbrBack = menubg;
    SetMenuInfo(pop, &mi);

    tb_open = t;
    InvalidateRect(hWnd, NULL, FALSE);
    UpdateWindow(hWnd);
    pt.x = tb_x[t];
    pt.y = mswin_topbar_height() - 1;
    ClientToScreen(hWnd, &pt);
    cmd = TrackPopupMenuEx(pop, TPM_RETURNCMD | TPM_LEFTALIGN | TPM_TOPALIGN
                                    | TPM_LEFTBUTTON,
                           pt.x, pt.y, hWnd, NULL);
    DestroyMenu(pop);
    DeleteObject(menubg);
    tb_open = -1;
    InvalidateRect(hWnd, NULL, FALSE);
    if (cmd >= 1000 && cmd < 1000 + tp->n)
        tb_run(&tp->items[cmd - 1000]);
    else
        SetFocus(GetNHApp()->hMainWnd);
}

static void
tb_measure(HWND hWnd, LPMEASUREITEMSTRUCT mis)
{
    const struct tb_item *it = (const struct tb_item *) mis->itemData;
    HDC hdc = GetDC(hWnd);
    cached_font *f = mswin_get_font(NHW_MENU, ATR_NONE, hdc, FALSE);
    HGDIOBJ of = SelectObject(hdc, f->hFont);
    SIZE a = { 0, 0 }, b = { 0, 0 };
    char hint[BUFSZ];

    if (it && it->kind == TB_SEP) {
        mis->itemHeight = max(5, f->height / 3);
        mis->itemWidth = 40;
    } else if (it) {
        tb_hint(it, hint, sizeof hint);
        GetTextExtentPoint32A(hdc, it->label, (int) strlen(it->label), &a);
        GetTextExtentPoint32A(hdc, hint, (int) strlen(hint), &b);
        mis->itemHeight = f->height + f->height / 4;
        mis->itemWidth = a.cx + b.cx + 4 * f->width + 40;
    }
    SelectObject(hdc, of);
    ReleaseDC(hWnd, hdc);
}

static void
tb_draw(LPDRAWITEMSTRUCT dis)
{
    const struct tb_item *it = (const struct tb_item *) dis->itemData;
    cached_font *f = mswin_get_font(NHW_MENU, ATR_NONE, dis->hDC, FALSE);
    HGDIOBJ of = SelectObject(dis->hDC, f->hFont);
    boolean sel = (dis->itemState & ODS_SELECTED) != 0;
    RECT r = dis->rcItem;
    char hint[BUFSZ];

    tb_fill(dis->hDC, &r, sel ? TB_SHADE(9) : menu_bg_color);
    if (it && it->kind == TB_SEP) {
        r.left += 10, r.right -= 10;
        r.top = (r.top + r.bottom) / 2;
        r.bottom = r.top + 1;
        tb_fill(dis->hDC, &r, TB_SHADE(18));
    } else if (it) {
        boolean current =
            (it->kind == TB_WIN && it->id >= IDM_MAP_TILES
             && it->id <= IDM_MAP_FIT_TO_SCREEN
             && it->id == mswin_map_mode_menuid());

        SetBkMode(dis->hDC, TRANSPARENT);
        if (sel) { /* a mark on the chosen line */
            RECT m = r;

            m.right = m.left + 3;
            tb_fill(dis->hDC, &m, TB_ACCENT);
        }
        r.left += 16, r.right -= 16;
        SetTextColor(dis->hDC, menu_fg_color);
        DrawTextA(dis->hDC, it->label, -1, &r,
                  DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
        tb_hint(it, hint, sizeof hint);
        SetTextColor(dis->hDC, (sel || current) ? TB_ACCENT : TB_SHADE(62));
        DrawTextA(dis->hDC, current ? "in use" : hint, -1, &r,
                  DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    }
    SelectObject(dis->hDC, of);
}

static LRESULT CALLBACK
tb_proc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_PAINT:
        tb_paint(hWnd);
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_MOUSEMOVE: {
        int t = tb_hit(GET_X_LPARAM(lParam));

        if (t != tb_hot) {
            TRACKMOUSEEVENT tme;

            tb_hot = t;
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
        tb_hot = -1;
        InvalidateRect(hWnd, NULL, FALSE);
        return 0;
    case WM_LBUTTONDOWN: {
        int t = tb_hit(GET_X_LPARAM(lParam));

        if (t == TB_NTOPIC) {
            static const struct tb_item inv = { NULL, TB_INVEN, NULL, NULL,
                                                0 };

            tb_run(&inv);
            InvalidateRect(hWnd, NULL, FALSE);
        } else if (t >= 0) {
            tb_open_topic(hWnd, t);
        }
        return 0;
    }
    case WM_MEASUREITEM:
        tb_measure(hWnd, (LPMEASUREITEMSTRUCT) lParam);
        return TRUE;
    case WM_DRAWITEM:
        tb_draw((LPDRAWITEMSTRUCT) lParam);
        return TRUE;
    }
    return DefWindowProc(hWnd, msg, wParam, lParam);
}

/* a dark title bar (Windows 10 1809 and later), if the system has it and
   the menus are dark */
static void
tb_dark_titlebar(HWND hWnd)
{
    typedef HRESULT(WINAPI * dwmset_fn)(HWND, DWORD, LPCVOID, DWORD);
    HMODULE dwm = LoadLibraryA("dwmapi.dll");
    dwmset_fn fn;
    BOOL on = TRUE;

    if (!dwm
        || GetRValue(menu_bg_color) + GetGValue(menu_bg_color)
               + GetBValue(menu_bg_color) > 3 * 128)
        return;
    fn = (dwmset_fn) (void *) GetProcAddress(dwm, "DwmSetWindowAttribute");
    if (fn && FAILED(fn(hWnd, 20, &on, sizeof on)))
        (void) fn(hWnd, 19, &on, sizeof on); /* older Windows 10 */
    /* Windows 10 only repaints the caption in its new colours when the
       window's activation changes */
    {
        BOOL active = (GetActiveWindow() == hWnd);

        SendMessage(hWnd, WM_NCACTIVATE, !active, 0);
        SendMessage(hWnd, WM_NCACTIVATE, active, 0);
    }
}

/* drop the Win32 menu for the menu bar; call once the colours are set */
void
mswin_topbar_init(HWND main)
{
    WNDCLASS wc;
    RECT rc;

    if (tb_hwnd)
        return;
    tb_dark_titlebar(main);
    ZeroMemory(&wc, sizeof wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = tb_proc;
    wc.hInstance = GetNHApp()->hApp;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.lpszClassName = TEXT("MSNHTopBar");
    RegisterClass(&wc);
    SetMenu(main, NULL);
    GetClientRect(main, &rc);
    tb_hwnd = CreateWindow(TEXT("MSNHTopBar"), NULL,
                           WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS, 0, 0,
                           rc.right, 24, main, NULL, GetNHApp()->hApp, NULL);
    /* (sized by the window layout, once the fonts are known) */
}
