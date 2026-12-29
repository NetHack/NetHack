/* NetHack 5.0 mhend.h */
/* NetHack may be freely redistributed.  See license for details. */

#ifndef MHEND_H
#define MHEND_H

/* remember the messages of the hero's last turn, before the end of game
   questions add their own; only the first call of a game does */
void mswin_end_snapshot(void);

/* the death screen, in place of the tombstone dialog: 'rip' is the
   tombstone's lines and 'summary' the text below it, each line ending in
   CR LF.  FALSE if it couldn't be shown */
boolean mswin_death_screen(const char *rip, const char *summary);

/* the score list: the lines topten() writes are collected here, then
   shown as a table.  FALSE if it couldn't be shown */
void mswin_scores_add(int attr, const char *text);
void mswin_scores_clear(void);
boolean mswin_scores_screen(void);

#endif /* MHEND_H */
