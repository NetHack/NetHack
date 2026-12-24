/* $NHDT-Header: NetHack 5.0 mac68kconf.h 2026/10/01_11:01:04 NetHack-5.0:1.28 $ */
/* Copyright (c) Stichting Mathematisch Centrum, Amsterdam, 1985. */
/*-Copyright (c) Kevin Hugo, 2004. */
/* NetHack may be freely redistributed.  See license for details. */

#ifdef MAC68K
#ifndef MACCONF_H
#define MACCONF_H

/* Built with the Retro68 GCC cross-toolchain (see sys/mac68k/BUILD.md).
 * The MPW/Think C/CodeWarrior compilers of the original port are no
 * longer supported. */

/* No system-wide config file on classic Mac OS */
/* STATUS_HILITES supported via the native renderer in sys/mac68k/macstat.c */

#ifndef TARGET_API_MAC_OS8
#define TARGET_API_MAC_OS8 1
#endif
/* Use classic (non-opaque) toolbox structs and direct field access */
#ifndef OPAQUE_TOOLBOX_STRUCTS
#define OPAQUE_TOOLBOX_STRUCTS 0
#endif
#ifndef ACCESSOR_CALLS_ARE_FUNCTIONS
#define ACCESSOR_CALLS_ARE_FUNCTIONS 0
#endif

/* newlib provides random(); RANDOM (sys/share/random.c) not needed */
#define NO_SIGNAL /* You wouldn't believe our signals ... */
#define FILENAME 256
#define NO_TERMS /* For tty port (see wintty.h) */
/* NetHack 5 sound interface: sound/mac68ksound/mac68ksound.c plays named
   'snd ' resources via the classic Sound Manager (doc/sound.txt) */
#define SND_LIB_MAC68KSOUND
#ifndef NO_CHANGE_COLOR
#define CHANGE_COLOR
#endif

/* Use these two includes instead of system.h. */
#include <string.h>
#include <stdlib.h>

/* Uncomment this line if your headers don't already define off_t */
/*typedef long off_t;*/
#include <time.h> /* for time_t */

/*
 * Try and keep the number of files here to an ABSOLUTE minimum !
 * include the relevant files in the relevant .c files instead !
 */
#include <MacTypes.h>

/*
 * We could use the PSN under sys 7 here ...
 * ...but it wouldn't matter...
 */
#define getpid() 1
#define getuid() 1
#define index strchr
#define rindex strrchr

#define Rand random
extern void error(const char *, ...);
/* macwin.c; called from options.c under #ifdef MAC68K */
extern short set_font_name(int, char *);
/* macmain.c; called from options.c (other ports declare these in their
   *conf.h as well) */
extern boolean authorize_wizard_mode(void);
extern boolean authorize_explore_mode(void);

#include <fcntl.h>

/* Route the Unix I/O calls through their HFS implementations. */
#ifndef O_BINARY
#define O_BINARY 0
#endif
/* implemented in sys/mac68k/macunix.c */
extern void regularize(char *);
extern void getlock(void);

/* implemented in sys/mac68k/mttymain.c; called from the shared tty code
   (win/tty/wintty.c) and core (allmain.c) under MAC68K/NO_TERMS */
extern int tgetch(void);
extern void getreturn(char *);
extern void msmsg(const char *, ...);
extern void gettty(void);
extern void settty(const char *);
extern void setftty(void);

/* implemented in sys/mac68k/macwin.c; called from allmain.c / getpos.c */
extern int SanePositions(void);
extern void lock_mouse_cursor(Boolean);

/* implemented in sys/mac68k/macfile.c */
extern int maccreat(const char *, long);
extern int macopen(const char *, int, long);
extern int macclose(int);
extern int macread(int, void *, unsigned);
extern int macwrite(int, void *, unsigned);
extern long macseek(int, long, short);
extern int macunlink(const char *);
#define creat maccreat
#define open macopen
#define close macclose
#define read macread
#define write macwrite
#define lseek macseek

#define TEXT_TYPE 'TEXT'
#define LEVL_TYPE 'LEVL'
#define BONE_TYPE 'BONE'
#define SAVE_TYPE 'SAVE'
#define PREF_TYPE 'PREF'
#define DATA_TYPE 'DATA'
#define MAC_CREATOR 'nh50'  /* this port's creator code (files from older
                               builds keep working; only their Finder icon
                               binding goes stale) */
#define TEXT_CREATOR 'ttxt' /* Something the user can actually edit */

/* Save files live in their own folder next to the application so a
   player name can never select an installed file (license, record, the
   application itself, ...).  macfile.c routes names ending in
   SAVE_EXTENSION or MAC_ERRSAVE_EXT there; Recover finds the folder the
   same way. */
#define MAC_SAVEDIR "Saves"
#define SAVE_EXTENSION ".sav"
#define MAC_ERRSAVE_EXT ".err"
/* Longest player name used in file names: "<name>.sav" and the level
   files "1<name>.NN" must fit the 31-character HFS limit. */
#define MAC_FNAME_PLMAX 27

/*
 * Define PORT_HELP to be the name of the port-specfic help file.
 * The packaging rules ship it next to nhdat, where dlb_fopen() finds it.
 */
#define PORT_HELP "MacHelp"

#define I18N_CHARSET I18N_MACROMAN /* for translated text, see i18n.h */

#define MAC_GRAPHICS_ENV

#endif /* ! MACCONF_H */
#endif /* MAC */
