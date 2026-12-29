/* NetHack 5.0 mhcharsel.h */
/* NetHack may be freely redistributed.  See license for details. */

#ifndef MHCHARSEL_H
#define MHCHARSEL_H

/* ask for a name; FALSE if the player backed out */
boolean mswin_name_screen(char *name, int size);
/* choose role, race, gender and alignment into flags; 'randomize' serves
   the Random button.  1 to play, 0 to quit, -1 if it couldn't be shown */
int mswin_char_screen(void (*randomize)(void *), void *arg);
/* the player's saved games: 1 go on with one (its name is in plname),
   0 start a new hero, -1 back */
int mswin_saves_screen(void);

#endif /* MHCHARSEL_H */
