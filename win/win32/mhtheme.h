/* NetHack 5.0 mhtheme.h */
/* NetHack may be freely redistributed.  See license for details. */

/*
 * NetHackW's colours and fonts.  They are the defaults: the player's
 * windowcolors, font_* and saved map colours take priority.
 */
#ifndef MHTHEME_H
#define MHTHEME_H

#define TH_BG_PANEL RGB(24, 27, 33)    /* message, menu, status, text */
#define TH_TEXT     RGB(222, 226, 233) /* ordinary text */
#define TH_ACCENT   RGB(229, 186, 96)  /* headings, highlights */

#define TH_FONT_UI   "Segoe UI" /* messages, menus, status */
#define TH_FONT_MONO "Consolas" /* text windows (aligned columns) */

/* the game's 16 colours, tuned to read well on the dark panels, and
   NetHackW's plain ones, which the registry may still hold */
extern const COLORREF th_palette[CLR_MAX];
extern const COLORREF mswin_default_mapcolors[CLR_MAX];

/* a colour part way from 'a' to 'b' (0..100), for shades that suit
   whatever colours a window has */
static __inline COLORREF
th_mix(COLORREF a, COLORREF b, int pct)
{
    return RGB(GetRValue(a) + (GetRValue(b) - GetRValue(a)) * pct / 100,
               GetGValue(a) + (GetGValue(b) - GetGValue(a)) * pct / 100,
               GetBValue(a) + (GetBValue(b) - GetBValue(a)) * pct / 100);
}

#endif /* MHTHEME_H */
