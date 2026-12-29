/* NetHack 5.0 mhscreen.h */
/* NetHack may be freely redistributed.  See license for details. */

/* what the full-window screens (name, character, saved games) share */

#ifndef MHSCREEN_H
#define MHSCREEN_H

#include "mhtheme.h"

extern COLORREF menu_bg_color, menu_fg_color;

/* the screens' colours are the menu window's and shades of them, so
   windowcolors applies to them too */
#define SC_BG menu_bg_color
#define SC_TEXT menu_fg_color
#define SC_SHADE(pct) th_mix(menu_bg_color, menu_fg_color, pct)
#define SC_PANEL SC_SHADE(4)
#define SC_HEADER SC_SHADE(9)
#define SC_LINE SC_SHADE(22)
#define SC_DIM SC_SHADE(62)
#define SC_ACCENT \
    (iflags.wcolors[wcolor_menu].fg ? menu_fg_color : TH_ACCENT)

/* 'serif' for headings; otherwise the player's menu font, if any */
HFONT mswin_sc_font(int px, int weight, BOOL serif);
void mswin_sc_text(HDC hdc, const char *s, RECT *r, UINT how, COLORREF c);
void mswin_sc_box(HDC hdc, const RECT *r, COLORREF fill, COLORREF edge,
                  int pw);
void mswin_sc_button(HDC hdc, const RECT *r, const char *label,
                     boolean primary, boolean hot, boolean focus,
                     boolean enabled, double s);
/* show a screen of window class 'name' over the whole main window until
   *result changes; FALSE if it couldn't be shown */
boolean mswin_sc_run(LPCTSTR name, WNDPROC proc, const int *result,
                     HWND *shown, int caret_ms);

#endif /* MHSCREEN_H */
