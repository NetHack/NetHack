/* NetHack 5.0 uiview.h */
/* NetHack may be freely redistributed.  See license for details. */

/*
 * The parts of the tiles interface that don't depend on how it's drawn.
 * A front end draws what these describe.  Colours are 0x00BBGGRR (the
 * layout of a Win32 COLORREF).
 *
 * Include after hack.h.
 */

#ifndef UIVIEW_H
#define UIVIEW_H

typedef unsigned long uiv_color;

#define UIV_RGB(r, g, b) \
    ((uiv_color) (((unsigned long) (unsigned char) (r))              \
                  | ((unsigned long) (unsigned char) (g) << 8)       \
                  | ((unsigned long) (unsigned char) (b) << 16)))
#define UIV_R(c) ((int) ((c) & 0xff))
#define UIV_G(c) ((int) (((c) >> 8) & 0xff))
#define UIV_B(c) ((int) (((c) >> 16) & 0xff))

/* what the front end provides */
struct uiv_hooks {
    uiv_color (*nh_color)(int); /* a NetHack colour (CLR_*) as RGB */
};
void uiv_init(const struct uiv_hooks *);
uiv_color uiv_nh_color(int);

/* the status panel's game logic (the drawing is each front end's) */
struct uiv_chip {
    const char *name;
    uiv_color c;
};
int uiv_status_chips(struct uiv_chip *, int max);
void uiv_status_note(int idx, int color, unsigned long *condmasks);
uiv_color uiv_hp_color(int pct);
void uiv_stat_arrows(int dir[6]);
/* the twelve equipment slots, and a slot's blessed/cursed edge */
struct obj;
void uiv_equip_slots(struct obj *slot[12]);
uiv_color uiv_equip_edge(struct obj *);
/* the context actions (uiv_actions(); 'moves' adds stairs) */
struct uiv_action {
    const char *label, *hint;
    int key;
};
int uiv_actions(struct uiv_action *, int max, boolean moves);

/* messages on the map (msg_overlay): newest at the bottom of the
   block, at most UIV_MSG_SHOW lines, older turns fading and dropping
   away after UIV_MSG_KEEP turns */
#define UIV_MSG_SHOW 6
#define UIV_MSG_KEEP 6
#define UIV_MSG_SHADE UIV_RGB(4, 5, 8)  /* outline, and shade behind */
boolean uiv_msg_highlight(const char *, uiv_color *);
double uiv_msg_fade(long age, boolean recent);
boolean uiv_msg_place(int *col);
int uiv_msg_shade(int dx, int dy, int fade);

/* the full-window screens (title, character, death, scores): their
   sizes scale with the window, 1.0 for one 720 pixels high */
#define UIV_TITLE_PLAY 0
#define UIV_TITLE_ABOUT 1
#define UIV_TITLE_EXIT 2
#define UIV_TITLE_NBTN 3
/* every rounded box (panels, bars, chips, buttons, the screens' panels)
   has the same small corners: this radius in pixels, not scaled; for
   GDI's RoundRect, which takes the corner's diameter, UIV_CORNER_GDI */
#define UIV_CORNER 4
#define UIV_CORNER_GDI (2 * UIV_CORNER - 1)
double uiv_scr_scale(int w, int h);
void uiv_title_buttons(int w, int h, int r[UIV_TITLE_NBTN][4]);

/* the name and character screens: the game's rules on which choices go
   together, the words they show, and where things go */
#define UIV_CS_ROLE 0
#define UIV_CS_RACE 1
#define UIV_CS_GEND 2
#define UIV_CS_ALIGN 3
#define UIV_CS_NGRP 4
#define UIV_CS_MAXROWS 32
#define UIV_CSB_BACK 0   /* the buttons along the bottom */
#define UIV_CSB_RANDOM 1 /* (the character screen only) */
#define UIV_CSB_PLAY 2
#define UIV_CSB_N 3
#define UIV_CSI_STARTS 0 /* the info panel's lines, for uiv_cs_info() */
#define UIV_CSI_BLURB 1
#define UIV_CSI_RACES 2
#define UIV_CSI_ALIGNS 3
#define UIV_CSI_GENDER 4
#define UIV_CSI_GODS 5
struct uiv_cs_layout {
    double s;              /* the scale (1.0 for 740 pixels high) */
    int top;               /* where the heading goes */
    int panel[UIV_CS_NGRP][4], row[UIV_CS_NGRP][UIV_CS_MAXROWS][4];
    int info[4], btn[UIV_CSB_N][4], box[4]; /* l, t, r, b */
};
extern int uiv_cs_n[UIV_CS_NGRP];
void uiv_cs_count(void);
void uiv_cs_begin(void);
boolean uiv_cs_randomize(void);
int uiv_cs_value(int g);
boolean uiv_cs_ok(int g, int i);
void uiv_cs_fix(void);
boolean uiv_cs_pick(int g, int i);
int uiv_cs_step(int g, int from, int dir);
int uiv_cs_letter(int g, int c);
const char *uiv_cs_role_name(int r);
const char *uiv_cs_label(int g, int i, char *buf);
void uiv_cs_why_not(int g, int i, char *buf);
void uiv_cs_hero_line(char *buf);
void uiv_cs_info(int role, int what, char *buf);
double uiv_cs_scale(int w, int h);
void uiv_cs_layout(struct uiv_cs_layout *, int w, int h, boolean name);

/* the saved heroes screen: this player's saved games as cards, to go
   on with one, start a new hero, or delete one (uiv_saves_*) */
#define UIV_SV_MAX 500 /* more than anyone keeps; past it, not listed */
#define UIV_SVB_BACK 0 /* the buttons along the bottom */
#define UIV_SVB_DELETE 1
#define UIV_SVB_NEW 2
#define UIV_SVB_PLAY 3
#define UIV_SVB_N 4
#define UIV_SVC_CANCEL 0 /* the delete confirmation's buttons */
#define UIV_SVC_DELETE 1
struct uiv_save {
    char tag[PL_NSIZ_PLUS]; /* "name-Val-Hum-Fem-Law", for plname[] */
    char name[PL_NSIZ];
    char who[BUFSZ];        /* "Lawful female human Valkyrie" */
    char mode;              /* '-' normal, 'X' explore, 'D' wizard */
    int tile;               /* its portrait: the tile it has on the map,
                               the role's creature or, with showrace,
                               the race's; -1 if not known */
};
struct uiv_sv_layout {
    double s;
    int top;                    /* where the heading goes */
    int cols, rows;             /* cards across, and rows shown */
    int first;                  /* the first card shown */
    int card[UIV_SV_MAX][4];    /* l, t, r, b; all zero if not shown */
    int btn[UIV_SVB_N][4];
    int confirm[4], cbtn[2][4]; /* the "Delete ...?" panel */
    int track[4], thumb[4];     /* the scroll bar, when not all fit;
                                   all zero when they do */
};
extern struct uiv_save uiv_sv[UIV_SV_MAX];
extern int uiv_sv_n, uiv_sv_total; /* listed; found (more if past MAX) */
void uiv_saves_more(char *buf);
int uiv_saves_load(void);
void uiv_saves_choose(int i);
void uiv_saves_delete(int i);
const char *uiv_saves_mode_name(char mode);
void uiv_saves_layout(struct uiv_sv_layout *, int w, int h, int sel);

/* the death screen and the score list: what they show, gathered from
   the game as it ends and from the lines topten() writes */
#define UIV_END_LASTN 4
struct uiv_end {
    char title[BUFSZ], cause[BUFSZ], stone[4][BUFSZ];
    int nstone;
    char last[UIV_END_LASTN][BUFSZ]; /* the last turn's messages */
    int nlast;
    struct {
        const char *label;
        char value[32];
    } stat[6];
};
extern struct uiv_end uiv_end;
void uiv_end_snapshot(const char *(*line)(int back, long *turn));
void uiv_end_gather(const char *rip, const char *summary);
#define UIV_SL_MAXLINES 400
#define UIV_SL_MAXENTRIES 120
struct uiv_sl_entry {
    int rank;           /* 0: the hero's, when not on the list */
    long points;
    char name[PL_NSIZ];
    char who[BUFSZ];    /* "chaotic female human Wizard" */
    char fate[BUFSZ];   /* "Killed by a jackal" */
    char place[BUFSZ];  /* "Died in The Dungeons of Doom on level 2" */
    char hp[16];
    int maxhp;
    boolean hero;
};
extern struct uiv_sl_entry uiv_sl_ent[UIV_SL_MAXENTRIES];
extern int uiv_sl_nent;
extern char uiv_sl_note[BUFSZ];
void uiv_scores_add(int attr, const char *text);
void uiv_scores_clear(void);
int uiv_scores_parse(void);

#endif /* UIVIEW_H */
