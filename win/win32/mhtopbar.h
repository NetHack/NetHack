/* NetHack 5.0 mhtopbar.h */
/* NetHack may be freely redistributed.  See license for details. */

#ifndef MHTOPBAR_H
#define MHTOPBAR_H

/* the menu bar across the top of the main window, and a dark title bar */
void mswin_topbar_init(HWND main);
int mswin_topbar_height(void);
void mswin_topbar_place(int width);
void mswin_topbar_refresh(void);

#endif /* MHTOPBAR_H */
