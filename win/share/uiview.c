/* NetHack 5.0 uiview.c */
/* NetHack may be freely redistributed.  See license for details. */

/*
 * The parts of the tiles interface that don't depend on how it's drawn:
 * what the status panel, action buttons, messages on the map and the
 * full-window screens (character, saved games, death, scores) show and
 * where things go.  See uiview.h.
 */

#include "hack.h"
#include "uiview.h"

#include <math.h>

static const struct uiv_hooks *hooks;

void
uiv_init(const struct uiv_hooks *h)
{
    hooks = h;
}

/* a NetHack colour as RGB, in the front end's palette if it has one */
uiv_color
uiv_nh_color(int c)
{
    static const uiv_color dflt[16] = {
        UIV_RGB(0x55, 0x55, 0x55), UIV_RGB(0xb0, 0x00, 0x00),
        UIV_RGB(0x00, 0x9b, 0x00), UIV_RGB(0x8b, 0x5a, 0x2b),
        UIV_RGB(0x00, 0x00, 0xc8), UIV_RGB(0xb0, 0x00, 0xb0),
        UIV_RGB(0x00, 0xa0, 0xa0), UIV_RGB(0xc0, 0xc0, 0xc0),
        UIV_RGB(0x80, 0x80, 0x80), UIV_RGB(0xff, 0x80, 0x00),
        UIV_RGB(0x00, 0xff, 0x00), UIV_RGB(0xff, 0xff, 0x00),
        UIV_RGB(0x40, 0x40, 0xff), UIV_RGB(0xff, 0x40, 0xff),
        UIV_RGB(0x00, 0xff, 0xff), UIV_RGB(0xff, 0xff, 0xff),
    };

    if (hooks && hooks->nh_color)
        return (*hooks->nh_color)(c);
    return (c >= 0 && c < 16) ? dflt[c] : UIV_RGB(0, 0, 0);
}

/* ---- the status panel's game logic -------------------------------- */

extern const char *const hu_stat[];  /* eat.c */
extern const char *const enc_stat[]; /* botl.c */

/* the colours the player's own hilite_status rules (in the rc file) give
   hunger, burden and each condition, as the core last sent them through
   status_update(); NO_COLOR where no rule applies */
static int uiv_rule_hunger = NO_COLOR, uiv_rule_cap = NO_COLOR;
static unsigned long uiv_rule_cond[CLR_MAX];

/* every front end's status_update() passes what it gets here */
void
uiv_status_note(int idx, int color, unsigned long *condmasks)
{
    if (idx == BL_HUNGER)
        uiv_rule_hunger = color & 0xff;
    else if (idx == BL_CAP)
        uiv_rule_cap = color & 0xff;
    else if (idx == BL_CONDITION) {
        int i;

        for (i = 0; i < CLR_MAX; i++)
            uiv_rule_cond[i] = condmasks ? condmasks[i] : 0UL;
    }
}

/* a rule's colour if the player set one that can be read on a chip, else
   ours: black (dark text on a dark chip) and "no colour" don't count, nor
   anything while statushilites is off */
static uiv_color
uiv_rule_color(int clr, uiv_color ours)
{
    if (!iflags.hilite_delta || clr == NO_COLOR || clr <= CLR_BLACK
        || clr >= CLR_MAX)
        return ours;
    return uiv_nh_color(clr);
}

static int
uiv_rule_cond_clr(unsigned long mask)
{
    int i;

    for (i = 0; i < CLR_MAX; i++)
        if (i != NO_COLOR && (uiv_rule_cond[i] & mask))
            return i;
    return NO_COLOR;
}

/* the chips' colours by how much each matters: red can kill you soon,
   orange is bad, yellow a nuisance, green good, blue just so */
#define UIC_DEADLY UIV_RGB(235, 84, 76)
#define UIC_BAD UIV_RGB(242, 152, 62)
#define UIC_MILD UIV_RGB(214, 190, 80)
#define UIC_GOOD UIV_RGB(110, 200, 100)
#define UIC_INFO UIV_RGB(116, 172, 255)

/* the conditions shown as coloured chips: hunger, burden, then the rest
   worst first; returns how many (at most max) */
int
uiv_status_chips(struct uiv_chip *chip, int max)
{
    static char hunger[20];
    int n = 0, cap = near_capacity();

    if (u.uhs != NOT_HUNGRY && n < max) {
        /* without the trailing spaces hu_stat[] pads with */
        int i;

        Snprintf(hunger, sizeof hunger, "%s", hu_stat[u.uhs]);
        for (i = (int) strlen(hunger); i > 0 && hunger[i - 1] == ' '; i--)
            hunger[i - 1] = '\0';
        chip[n].name = hunger;
        chip[n++].c = uiv_rule_color(uiv_rule_hunger,
                                     (u.uhs == SATIATED) ? UIC_GOOD
                                     : (u.uhs == HUNGRY) ? UIC_BAD
                                                         : UIC_DEADLY);
    }
    if (cap > UNENCUMBERED && n < max) {
        chip[n].name = enc_stat[cap];
        chip[n++].c = uiv_rule_color(uiv_rule_cap,
                                     (cap == SLT_ENCUMBER) ? UIC_MILD
                                     : (cap == MOD_ENCUMBER) ? UIC_BAD
                                                             : UIC_DEADLY);
    }
#define CHIP(cond, nm, mask, col) \
    if ((cond) && n < max) {                                       \
        chip[n].name = (nm);                                       \
        chip[n++].c = uiv_rule_color(uiv_rule_cond_clr(mask), col); \
    }
    CHIP(Stoned, "Stoning", BL_MASK_STONE, UIC_DEADLY)
    CHIP(Slimed, "Slimed", BL_MASK_SLIME, UIC_DEADLY)
    CHIP(Strangled, "Strangled", BL_MASK_STRNGL, UIC_DEADLY)
    CHIP(Sick && (u.usick_type & SICK_VOMITABLE), "Food poisoned",
         BL_MASK_FOODPOIS, UIC_DEADLY)
    CHIP(Sick && (u.usick_type & SICK_NONVOMITABLE), "Ill",
         BL_MASK_TERMILL, UIC_DEADLY)
    CHIP(Stunned, "Stunned", BL_MASK_STUN, UIC_BAD)
    CHIP(Confusion, "Confused", BL_MASK_CONF, UIC_BAD)
    CHIP(u.ustuck && !u.uswallow, "Held", BL_MASK_HELD, UIC_BAD)
    CHIP(u.utrap, "Trapped", BL_MASK_TRAPPED, UIC_BAD)
    CHIP(Blind, "Blind", BL_MASK_BLIND, UIC_MILD)
    CHIP(Hallucination, "Hallucinating", BL_MASK_HALLU, UIC_MILD)
    CHIP(Wounded_legs, "Wounded legs", BL_MASK_WOUNDEDL, UIC_MILD)
    CHIP(Deaf, "Deaf", BL_MASK_DEAF, UIC_MILD)
    CHIP(Levitation, "Levitating", BL_MASK_LEV, UIC_INFO)
    CHIP(Flying && !Levitation, "Flying", BL_MASK_FLY, UIC_GOOD)
    CHIP(u.usteed, "Riding", BL_MASK_RIDE, UIC_GOOD)
#undef CHIP
    return n;
}

/* the HP bar's colour for how full it is */
uiv_color
uiv_hp_color(int pct)
{
    return (pct > 66) ? UIV_RGB(92, 190, 92)
           : (pct > 33) ? UIV_RGB(214, 170, 52) : UIV_RGB(210, 64, 60);
}

/* which way each of the six stats went (+1 up, -1 down, 0 neither) in
   the last 50 turns; the first call takes a baseline. Call it whenever
   the status is drawn. */
void
uiv_stat_arrows(int dir[6])
{
    static int seen[6], went[6];
    static long when[6];
    static boolean have_seen;
    int i;

    for (i = 0; i < 6; i++) {
        int v = ACURR(i);

        if (!have_seen) {
            seen[i] = v;
        } else if (v != seen[i]) {
            went[i] = (v > seen[i]) ? 1 : -1;
            when[i] = svm.moves;
            seen[i] = v;
        }
        dir[i] = (have_seen && went[i] && svm.moves - when[i] < 50)
                     ? went[i] : 0;
    }
    have_seen = TRUE;
}

/* ---- the equipment slots and the action buttons ------------------------ */

/* what's worn and wielded, in the twelve equipment slots (two rows of six:
   helmet, amulet, cloak, body armour, shirt, shield; weapon, off-hand,
   gloves, left ring, right ring, boots); empty slots are null */
void
uiv_equip_slots(struct obj *slot[12])
{
    slot[0] = uarmh, slot[1] = uamul, slot[2] = uarmc, slot[3] = uarm;
    slot[4] = uarmu, slot[5] = uarms, slot[6] = uwep, slot[7] = uswapwep;
    slot[8] = uarmg, slot[9] = uleft, slot[10] = uright, slot[11] = uarmf;
}

/* an equipment slot's edge: red if it's known cursed, green if known blessed,
   else the separator colour */
uiv_color
uiv_equip_edge(struct obj *o)
{
    if (o && o->bknown && (o->cursed || o->blessed))
        return o->cursed ? UIV_RGB(210, 64, 60) : UIV_RGB(92, 190, 92);
    return UIV_RGB(52, 58, 70);
}

/* what makes sense to do right where the hero stands and next to them
   (each a key to type); 'moves' includes going up or down stairs, which
   moves the hero. Search and Rest are always there. */
int
uiv_actions(struct uiv_action *act, int max, boolean moves)
{
    struct obj *o;
    stairway *st;
    int typ, dx, dy, n = 0;
    boolean food = FALSE, box = FALSE, door_closed = FALSE,
            door_open = FALSE, trap = FALSE;

#define ADD(l, h, k) \
    if (n < max) {                                                \
        act[n].label = (l), act[n].hint = (h), act[n].key = (k);  \
        n++;                                                      \
    }
    if (!isok(u.ux, u.uy) || u.uswallow)
        goto always;
    typ = levl[u.ux][u.uy].typ;
    if (moves && (st = stairway_at(u.ux, u.uy)) != 0) {
        ADD(st->up ? "Go up" : "Go down", st->up ? "<" : ">",
            st->up ? '<' : '>')
    }
    if (OBJ_AT(u.ux, u.uy) && !Levitation) {
        ADD("Pick up", ",", ',')
        for (o = svl.level.objects[u.ux][u.uy]; o; o = o->nexthere) {
            if (o->oclass == FOOD_CLASS)
                food = TRUE;
            if (Is_container(o))
                box = TRUE;
        }
        if (food)
            ADD("Eat", "e", 'e')
        if (box)
            ADD("Loot", "M-l", M('l'))
    }
    if (IS_FOUNTAIN(typ) || IS_SINK(typ))
        ADD("Quaff", "q", 'q')
    if (IS_ALTAR(typ))
        ADD("Offer", "M-o", M('o'))
    if (IS_THRONE(typ))
        ADD("Sit", "M-s", M('s'))
    for (dx = -1; dx <= 1; dx++)
        for (dy = -1; dy <= 1; dy++) {
            int x = u.ux + dx, y = u.uy + dy;
            struct trap *t;

            if ((!dx && !dy) || !isok(x, y))
                continue;
            if (IS_DOOR(levl[x][y].typ) && glyph_is_cmap(glyph_at(x, y))) {
                int dm = levl[x][y].doormask;

                if (dm & (D_CLOSED | D_LOCKED))
                    door_closed = TRUE;
                else if ((dm & D_ISOPEN) && !OBJ_AT(x, y) && !m_at(x, y))
                    door_open = TRUE;
            }
            if ((t = t_at(x, y)) != 0 && t->tseen)
                trap = TRUE;
        }
    if (door_closed)
        ADD("Open", "o", 'o')
    if (door_open)
        ADD("Close", "c", 'c')
    if (trap)
        ADD("Disarm", "M-u", M('u'))
 always:
    ADD("Search", "s", 's')
    ADD("Rest", ".", '.')
#undef ADD
    return n;
}

/* ---- messages on the map (msg_overlay) ---------------------------- */

/* a message worth picking out gets a colour: a MSGTYPE "stop" message
   gold, traps orange, anything matching a menucolor its colour, and
   "You see here" teal */
boolean
uiv_msg_highlight(const char *text, uiv_color *c)
{
    struct menucoloring *mc;
    char low[BUFSZ];
    size_t k;

    if (!text || !*text)
        return FALSE;
    if (msgtype_type(text, FALSE) == MSGTYP_STOP) {
        *c = UIV_RGB(229, 186, 96);
        return TRUE;
    }
    for (k = 0; text[k] && k < sizeof low - 1; k++)
        low[k] = (char) tolower((unsigned char) text[k]);
    low[k] = '\0';
    if (strstr(low, " trap") || !strncmp(low, "trap", 4)
        || strstr(low, "trap door") || strstr(low, "squeaks loudly")) {
        *c = UIV_RGB(242, 152, 62);
        return TRUE;
    }
    if (iflags.use_menu_color)
        for (mc = gm.menu_colorings; mc; mc = mc->next)
            if (regex_match(text, mc->match)) {
                *c = uiv_nh_color(mc->color);
                return TRUE;
            }
    if (!strncmp(text, "You see here", 12)
        || !strncmp(text, "You feel here", 13)
        || !strncmp(text, "There is ", 9) || !strncmp(text, "There are ", 10)
        || !strncmp(text, "Things that are here", 20)) {
        *c = UIV_RGB(110, 200, 218);
        return TRUE;
    }
    return FALSE;
}

/* how bright a line 'age' turns old is drawn (1 = full); 0 means it
   and everything older has dropped away. 'recent' lines (since the
   last key, or while looking back through history) stay full. */
double
uiv_msg_fade(long age, boolean recent)
{
    if (recent)
        return 1.0;
    if (age > UIV_MSG_KEEP)
        return 0.0;
    return (age <= 1) ? 0.82 : (age <= 3) ? 0.66 : 0.5;
}

/* where the block goes, from msg_position: returns TRUE for the top
   (the newest line is still the lowest), *col 0 left, 1 centre, 2
   right */
boolean
uiv_msg_place(int *col)
{
    int pos = iflags.msg_position;

    *col = (pos < 0 || pos > 5) ? 0 : pos % 3;
    return (pos >= 0 && pos <= 2);
}

/* with no backdrop, a soft shade behind the lines where they lie over
   the map: darkest under the text, fading out all round. dx, dy: how
   far a point is outside the block; the alpha (0..232) to shade it */
int
uiv_msg_shade(int dx, int dy, int fade)
{
    double d = sqrt((double) dx * dx + (double) dy * dy),
           a = 1.0 - min(1.0, d / max(1, fade));

    a = a * a * (3 - 2 * a);
    return (a <= 0.02) ? 0 : (int) (232 * a);
}

/* ---- the full-window screens (title, character, death, scores) ---- */

/* how big to draw things: 1.0 for a 720-pixel-high window */
double
uiv_scr_scale(int w, int h)
{
    double s = min(h / 720.0, w / 1100.0);

    return s < 0.55 ? 0.55 : s > 2.5 ? 2.5 : s;
}

/* the title screen's buttons, as left, top, right, bottom: Play wide
   and gold, About and Exit side by side beneath it */
void
uiv_title_buttons(int w, int h, int r[UIV_TITLE_NBTN][4])
{
    double s = uiv_scr_scale(w, h);
    int pw = (int) (330 * s), ph = (int) (54 * s), gap = (int) (12 * s);
    int sw = (pw - gap) / 2, sh = (int) (40 * s);
    int top = (int) (h * 0.70);

    if (top + ph + gap + sh > h - (int) (70 * s))
        top = h - (int) (70 * s) - ph - gap - sh;
    r[UIV_TITLE_PLAY][0] = (w - pw) / 2, r[UIV_TITLE_PLAY][1] = top;
    r[UIV_TITLE_PLAY][2] = (w - pw) / 2 + pw, r[UIV_TITLE_PLAY][3] = top + ph;
    r[UIV_TITLE_ABOUT][0] = (w - pw) / 2;
    r[UIV_TITLE_ABOUT][1] = top + ph + gap;
    r[UIV_TITLE_ABOUT][2] = (w - pw) / 2 + sw;
    r[UIV_TITLE_ABOUT][3] = top + ph + gap + sh;
    r[UIV_TITLE_EXIT][0] = (w + pw) / 2 - sw;
    r[UIV_TITLE_EXIT][1] = top + ph + gap;
    r[UIV_TITLE_EXIT][2] = (w + pw) / 2;
    r[UIV_TITLE_EXIT][3] = top + ph + gap + sh;
}

/* ---- the character screen's rules and words (both ports) ---------- */

/*
 * The character screen keeps the game's rules about which choices go
 * together: role first, then race, gender and alignment, each limited by
 * the ones before it. Choices that don't fit are shown dimmed, and
 * pointing at one says why. Changing an earlier choice moves a later one
 * that no longer fits to the first that does.
 */

int uiv_cs_n[UIV_CS_NGRP]; /* how many choices in each group */
static int uiv_cs_cfg[UIV_CS_NGRP]; /* what the options asked for */

/* a few words on each role, by its file code */
static const struct {
    const char *code, *text;
} uiv_cs_blurbs[] = {
    { "Arc", "A scholar of ruins and lost places: quick on foot, "
             "sharp-eyed for traps, and never without a pick-axe." },
    { "Bar", "A warrior from the wild lands: strong, hardy, resistant "
             "to poison, and deadly with a two-handed sword or axe." },
    { "Cav", "A primitive brawler armed with a club and a sling, "
             "tough as old leather, with a loyal dog at heel." },
    { "Hea", "A physician with healing spells, a stethoscope and a "
             "full purse, but little skill at arms. A slow start." },
    { "Kni", "A mounted warrior on a pony, with lance and long sword, "
             "bound by a strict code of honor." },
    { "Mon", "A master of the martial arts who fights barehanded, "
             "moves fast, and is best without armor." },
    { "Pri", "A servant of the gods who sees at a glance whether things "
             "are blessed or cursed, and starts with clerical spells." },
    { "Rog", "A thief and knife-thrower who prefers to strike from the "
             "shadows, and is at home among locks and traps." },
    { "Ran", "A wilderness scout and expert archer, cloaked so that "
             "foes are never quite sure where to strike." },
    { "Sam", "A disciplined warrior of the East: fast, well armored, "
             "and deadly with the katana." },
    { "Tou", "A sightseer with a camera, a loud shirt and plenty of "
             "gold. Weak and naive: the hardest way to play." },
    { "Val", "A shieldmaiden of the north, stealthy, resistant to cold, "
             "and strong. A good first hero." },
    { "Wiz", "A student of the arcane with a magic quarterstaff, a "
             "cloak, and spells, wands and rings to begin with." },
};

int
uiv_cs_value(int g)
{
    switch (g) {
    case UIV_CS_ROLE:
        return flags.initrole;
    case UIV_CS_RACE:
        return flags.initrace;
    case UIV_CS_GEND:
        return flags.initgend;
    default:
        return flags.initalign;
    }
}

static void
uiv_cs_set(int g, int v)
{
    switch (g) {
    case UIV_CS_ROLE:
        flags.initrole = v;
        break;
    case UIV_CS_RACE:
        flags.initrace = v;
        break;
    case UIV_CS_GEND:
        flags.initgend = v;
        break;
    default:
        flags.initalign = v;
        break;
    }
}

/* can choice i of group g go with the choices before it? */
boolean
uiv_cs_ok(int g, int i)
{
    if (g < 0 || g >= UIV_CS_NGRP || i < 0 || i >= uiv_cs_n[g])
        return FALSE;
    switch (g) {
    case UIV_CS_ROLE:
        return ok_role(i, ROLE_RANDOM, ROLE_RANDOM, ROLE_RANDOM);
    case UIV_CS_RACE:
        return ok_race(flags.initrole, i, ROLE_RANDOM, ROLE_RANDOM);
    case UIV_CS_GEND:
        return ok_gend(flags.initrole, flags.initrace, i, ROLE_RANDOM);
    default:
        return ok_align(flags.initrole, flags.initrace, flags.initgend, i);
    }
}

/* after a change, move any later choice that no longer fits */
void
uiv_cs_fix(void)
{
    int g, i;

    for (g = UIV_CS_RACE; g < UIV_CS_NGRP; g++) {
        if (uiv_cs_ok(g, uiv_cs_value(g)))
            continue;
        for (i = 0; i < uiv_cs_n[g]; i++)
            if (uiv_cs_ok(g, i))
                break;
        if (i < uiv_cs_n[g]) {
            uiv_cs_set(g, i);
        } else { /* shouldn't happen; let the game pick */
            switch (g) {
            case UIV_CS_RACE:
                flags.initrace = pick_race(flags.initrole, ROLE_RANDOM,
                                           ROLE_RANDOM, PICK_RANDOM);
                break;
            case UIV_CS_GEND:
                flags.initgend = pick_gend(flags.initrole, flags.initrace,
                                           ROLE_RANDOM, PICK_RANDOM);
                break;
            default:
                flags.initalign = pick_align(flags.initrole, flags.initrace,
                                             flags.initgend, PICK_RANDOM);
                break;
            }
        }
    }
}

/* choose choice i of group g, if it fits */
boolean
uiv_cs_pick(int g, int i)
{
    if (!uiv_cs_ok(g, i))
        return FALSE;
    uiv_cs_set(g, i);
    uiv_cs_fix();
    return TRUE;
}

/* the next choice that fits, from 'from' in direction dir, or -1 */
int
uiv_cs_step(int g, int from, int dir)
{
    int i;

    for (i = from + dir; i >= 0 && i < uiv_cs_n[g]; i += dir)
        if (uiv_cs_ok(g, i))
            return i;
    return -1;
}

/* the next choice that fits and starts with letter c, after the
   current one; -1 if none */
int
uiv_cs_letter(int g, int c)
{
    char buf[BUFSZ];
    int i, k;

    for (k = 1; k <= uiv_cs_n[g]; k++) {
        i = (uiv_cs_value(g) + k) % uiv_cs_n[g];
        if (uiv_cs_ok(g, i) && lowc(*uiv_cs_label(g, i, buf)) == lowc(c))
            return i;
    }
    return -1;
}

const char *
uiv_cs_role_name(int r)
{
    return (flags.initgend == 1 && roles[r].name.f) ? roles[r].name.f
                                                     : roles[r].name.m;
}

const char *
uiv_cs_label(int g, int i, char *buf)
{
    const char *s;

    switch (g) {
    case UIV_CS_ROLE:
        s = uiv_cs_role_name(i);
        break;
    case UIV_CS_RACE:
        s = races[i].noun;
        break;
    case UIV_CS_GEND:
        s = genders[i].adj;
        break;
    default:
        s = aligns[i].adj;
        break;
    }
    Strcpy(buf, s);
    buf[0] = highc(buf[0]);
    return buf;
}

/* why choice i of group g can't be had, for the info panel */
void
uiv_cs_why_not(int g, int i, char *buf)
{
    char who[BUFSZ];

    Strcpy(who, makeplural(uiv_cs_role_name(flags.initrole)));
    switch (g) {
    case UIV_CS_RACE:
        Sprintf(buf, "%s can't be %s.", who, makeplural(races[i].noun));
        break;
    case UIV_CS_GEND:
        Sprintf(buf, "%s can't be %s.", who, genders[i].adj);
        break;
    case UIV_CS_ALIGN:
        Sprintf(buf, "%s %s can't be %s.", races[flags.initrace].adj, who,
                aligns[i].adj);
        buf[0] = highc(buf[0]);
        break;
    default:
        buf[0] = '\0';
        break;
    }
}

/* the hero as chosen so far: "Name the Rank, lawful female human Knight" */
void
uiv_cs_hero_line(char *buf)
{
    const struct Role *R = &roles[flags.initrole];
    boolean fem = (flags.initgend == 1);

    Sprintf(buf, "%s the %s, %s %s %s %s", svp.plname,
            (fem && R->rank[0].f) ? R->rank[0].f : R->rank[0].m,
            aligns[flags.initalign].adj, genders[flags.initgend].adj,
            races[flags.initrace].adj, uiv_cs_role_name(flags.initrole));
}

/* what the info panel says about role rl: its kinds of line */
void
uiv_cs_info(int rl, int what, char *buf)
{
    const struct Role *R = &roles[rl];
    boolean fem = (flags.initgend == 1);
    int i, n;

    buf[0] = '\0';
    switch (what) {
    case UIV_CSI_STARTS:
        Sprintf(buf, "Starts out as %s",
                an((fem && R->rank[0].f) ? R->rank[0].f : R->rank[0].m));
        break;
    case UIV_CSI_BLURB:
        for (i = 0; i < SIZE(uiv_cs_blurbs); i++)
            if (!strcmp(uiv_cs_blurbs[i].code, R->filecode))
                Strcpy(buf, uiv_cs_blurbs[i].text);
        break;
    case UIV_CSI_RACES: /* what the role allows, by the game's own rules */
        for (i = n = 0; i < uiv_cs_n[UIV_CS_RACE]; i++)
            if (ok_race(rl, i, ROLE_RANDOM, ROLE_RANDOM)) {
                if (n++)
                    Strcat(buf, ", ");
                Strcat(buf, races[i].noun);
            }
        break;
    case UIV_CSI_ALIGNS:
        for (i = n = 0; i < uiv_cs_n[UIV_CS_ALIGN]; i++)
            if (ok_align(rl, ROLE_RANDOM, ROLE_RANDOM, i)) {
                if (n++)
                    Strcat(buf, ", ");
                Strcat(buf, aligns[i].adj);
            }
        break;
    case UIV_CSI_GENDER: /* only when the role has just the one */
        if (ok_gend(rl, ROLE_RANDOM, 0, ROLE_RANDOM)
            != ok_gend(rl, ROLE_RANDOM, 1, ROLE_RANDOM))
            Sprintf(buf, "Always %s",
                    genders[ok_gend(rl, ROLE_RANDOM, 1, ROLE_RANDOM)].adj);
        break;
    case UIV_CSI_GODS:
        if (R->lgod) {
#define GOD(g) ((g)[0] == '_' ? (g) + 1 : (g))
            Sprintf(buf, "%s (lawful), %s (neutral), %s (chaotic)",
                    GOD(R->lgod), GOD(R->ngod), GOD(R->cgod));
#undef GOD
        } else {
            Strcpy(buf, "Another role's pantheon, chosen at random");
        }
        break;
    default:
        break;
    }
}

/* count the choices */
void
uiv_cs_count(void)
{
    int i;

    for (i = 0; roles[i].name.m && i < UIV_CS_MAXROWS; i++)
        continue;
    uiv_cs_n[UIV_CS_ROLE] = i;
    for (i = 0; races[i].noun && i < UIV_CS_MAXROWS; i++)
        continue;
    uiv_cs_n[UIV_CS_RACE] = i;
    uiv_cs_n[UIV_CS_GEND] = ROLE_GENDERS;
    uiv_cs_n[UIV_CS_ALIGN] = ROLE_ALIGNS;
}

/* count the choices, and remember what the options asked for */
void
uiv_cs_begin(void)
{
    uiv_cs_count();
    uiv_cs_cfg[UIV_CS_ROLE] = flags.initrole;
    uiv_cs_cfg[UIV_CS_RACE] = flags.initrace;
    uiv_cs_cfg[UIV_CS_GEND] = flags.initgend;
    uiv_cs_cfg[UIV_CS_ALIGN] = flags.initalign;
}

/* fill in whatever the options left open (or asked to be random), at
   random, keeping what they did say; TRUE if they said it all (or said
   'randomall'), so there's nothing to choose */
boolean
uiv_cs_randomize(void)
{
    boolean full = TRUE;
    int g;

    for (g = 0; g < UIV_CS_NGRP; g++) {
        uiv_cs_set(g, uiv_cs_cfg[g]);
        if (uiv_cs_cfg[g] == ROLE_NONE) {
            if (!flags.randomall)
                full = FALSE;
            uiv_cs_set(g, ROLE_RANDOM);
        }
    }
    rigid_role_checks(); /* picks the random ones */
    if (!ok_role(flags.initrole, flags.initrace, flags.initgend,
                 flags.initalign))
        full = FALSE, flags.initrole = ROLE_RANDOM;
    if (!ok_race(flags.initrole, flags.initrace, flags.initgend,
                 flags.initalign))
        full = FALSE, flags.initrace = ROLE_RANDOM;
    if (!ok_gend(flags.initrole, flags.initrace, flags.initgend,
                 flags.initalign))
        full = FALSE, flags.initgend = ROLE_RANDOM;
    if (!ok_align(flags.initrole, flags.initrace, flags.initgend,
                  flags.initalign))
        full = FALSE, flags.initalign = ROLE_RANDOM;
    rigid_role_checks();
    uiv_cs_fix();
    return full;
}

/* how big to draw the character screens: 1.0 for 740 pixels high */
double
uiv_cs_scale(int w, int h)
{
    double s = min(h / 740.0, w / 960.0);

    return s < 0.5 ? 0.5 : s > 2.2 ? 2.2 : s;
}

#define S(v) ((int) ((v) * s + 0.5))
#define SETR(r, l, t, rr, b) ((r)[0] = (l), (r)[1] = (t), (r)[2] = (rr), \
                              (r)[3] = (b))

static void
uiv_cs_layout_buttons(struct uiv_cs_layout *L, int w, int top, double s,
                      boolean name)
{
    int bw = S(150), pw = S(name ? 254 : 220), bh = S(46), gap = S(16), x;

    if (name) {
        x = (w - (bw + gap + pw)) / 2;
        SETR(L->btn[UIV_CSB_BACK], x, top, x + bw, top + bh);
        SETR(L->btn[UIV_CSB_RANDOM], 0, 0, 0, 0);
        x += bw + gap;
        SETR(L->btn[UIV_CSB_PLAY], x, top, x + pw, top + bh);
    } else {
        x = (w - (2 * bw + 2 * gap + pw)) / 2;
        SETR(L->btn[UIV_CSB_BACK], x, top, x + bw, top + bh);
        x += bw + gap;
        SETR(L->btn[UIV_CSB_RANDOM], x, top, x + bw, top + bh);
        x += bw + gap;
        SETR(L->btn[UIV_CSB_PLAY], x, top, x + pw, top + bh);
    }
}

/* where everything goes. The character screen: roles on the left; race,
   gender and alignment stacked in the middle; about the role on the
   right; buttons below. The name screen: a heading, the box, and
   buttons, low in the window like the title screen's. */
void
uiv_cs_layout(struct uiv_cs_layout *L, int w, int h, boolean name)
{
    double s = uiv_cs_scale(w, h);

    (void) memset((genericptr_t) L, 0, sizeof *L);
    L->s = s;
    if (name) {
        int bw = S(420), bh = S(56), top = (int) (h * 0.50);

        if (top + S(300) > h)
            top = h - S(300);
        L->top = top;
        SETR(L->box, (w - bw) / 2, top + S(96), (w + bw) / 2,
             top + S(96) + bh);
        uiv_cs_layout_buttons(L, w, L->box[3] + S(54), s, TRUE);
    } else {
        int x0 = (w - S(900)) / 2, top = max(S(12), (h - S(710)) / 2);
        int ptop0 = top + S(112), hh = S(38), rh = S(30), gap = S(16);
        int g, i, y, colh;

        L->top = top;
        y = ptop0; /* the middle column, top to bottom */
        for (g = UIV_CS_RACE; g < UIV_CS_NGRP; g++) {
            int ph = hh + uiv_cs_n[g] * rh + S(10);

            SETR(L->panel[g], x0 + S(272), y, x0 + S(482), y + ph);
            y += ph + gap;
        }
        colh = y - gap - ptop0;
        SETR(L->panel[UIV_CS_ROLE], x0, ptop0, x0 + S(250),
             ptop0 + max(colh, hh + uiv_cs_n[UIV_CS_ROLE] * rh + S(10)));
        colh = L->panel[UIV_CS_ROLE][3] - ptop0;
        SETR(L->info, x0 + S(504), ptop0, x0 + S(900), ptop0 + colh);
        for (g = 0; g < UIV_CS_NGRP; g++)
            for (i = 0; i < uiv_cs_n[g] && i < UIV_CS_MAXROWS; i++) {
                int *p = L->panel[g];

                SETR(L->row[g][i], p[0] + S(8), p[1] + hh + i * rh,
                     p[2] - S(8), p[1] + hh + (i + 1) * rh - S(2));
            }
        uiv_cs_layout_buttons(L, w, ptop0 + colh + S(26), s, FALSE);
    }
}

#undef S
#undef SETR

/* ---- the saved heroes screen (both ports) -------------------------- */

/* After the title screen's Play, if this player has saved games: a card
   for each (its portrait, name, "Lawful female human Valkyrie", and
   Explore or Wizard if it was played so), to go on with, delete, or
   pass over for a new hero. What a save file tells without restoring
   it is only the tag the game keeps at its start, "name-Val-Hum-Fem-Law"
   and the play mode (get_saved_games()). */

struct uiv_save uiv_sv[UIV_SV_MAX];
int uiv_sv_n, uiv_sv_total;

/* one of get_saved_games()'s entries into a card */
static void
uiv_saves_parse(const char *entry, struct uiv_save *v)
{
    char buf[PL_NSIZ_PLUS], *p, *tok, *w;
    int role = ROLE_NONE, race = ROLE_NONE, gend = ROLE_NONE,
        algn = ROLE_NONE, i;

    (void) memcpy(buf, entry, PL_NSIZ_PLUS - 1);
    buf[PL_NSIZ_PLUS - 1] = '\0';
    v->mode = entry[PL_NSIZ_PLUS - 1]; /* beyond the tag's NUL */
    Strcpy(v->tag, buf);
    if ((p = strchr(buf, '-')) != 0)
        *p++ = '\0';
    Snprintf(v->name, sizeof v->name, "%s", buf);
    while (p) { /* as plnamesuffix() reads them */
        tok = p;
        if ((p = strchr(p, '-')) != 0)
            *p++ = '\0';
        if ((i = str2role(tok)) != ROLE_NONE)
            role = i;
        else if ((i = str2race(tok)) != ROLE_NONE)
            race = i;
        else if ((i = str2gend(tok)) != ROLE_NONE)
            gend = i;
        else if ((i = str2align(tok)) != ROLE_NONE)
            algn = i;
    }
    v->who[0] = '\0';
    if (algn >= 0)
        Sprintf(eos(v->who), "%s ", aligns[algn].adj);
    if (gend >= 0)
        Sprintf(eos(v->who), "%s ", genders[gend].adj);
    if (race >= 0)
        Sprintf(eos(v->who), "%s ", races[race].adj);
    if (role >= 0)
        Strcat(v->who, (gend == 1 && roles[role].name.f) ? roles[role].name.f
                                                          : roles[role].name.m);
    for (w = eos(v->who); w > v->who && w[-1] == ' ';)
        *--w = '\0'; /* (no role: no space after the rest) */
    v->who[0] = highc(v->who[0]);
    v->tile = -1;
#ifdef TILES_IN_GLYPHMAP
    {
        extern glyph_map glyphmap[MAX_GLYPH]; /* tile.c */
        /* the creature the hero is drawn as on the map: the role's, or
           with the showrace option the race's (as hero_glyph) */
        int mnum = (flags.showrace && race >= 0) ? races[race].mnum
                   : (role >= 0) ? roles[role].mnum : NON_PM;

        if (mnum != NON_PM)
            v->tile = glyphmap[monnum_to_glyph(mnum,
                                               gend == 1 ? FEMALE : MALE)]
                          .tileidx;
    }
#endif
}

static int QSORTCALLBACK
uiv_saves_cmp(const genericptr a, const genericptr b)
{
    return strcmpi(((const struct uiv_save *) a)->name,
                   ((const struct uiv_save *) b)->name);
}

/* find this player's saved games; how many. (Looking changes plname[]
   and the save file's name, so both are put back.) */
int
uiv_saves_load(void)
{
    char keepname[PL_NSIZ], keepsave[SAVESIZE];
    char **saved;
    int k;

    Strcpy(keepname, svp.plname);
    Strcpy(keepsave, gs.SAVEF);
    uiv_sv_n = uiv_sv_total = 0;
    saved = get_saved_games(); /* (sorted by name) */
    for (k = 0; saved && saved[k]; k++, uiv_sv_total++)
        if (uiv_sv_n < UIV_SV_MAX) /* past that, counted but not listed */
            uiv_saves_parse(saved[k], &uiv_sv[uiv_sv_n++]);
    free_saved_games(saved);
    Strcpy(svp.plname, keepname);
    Strcpy(gs.SAVEF, keepsave);
    if (uiv_sv_n > 1)
        qsort((genericptr_t) uiv_sv, uiv_sv_n, sizeof uiv_sv[0],
              uiv_saves_cmp);
    return uiv_sv_n;
}

/* go on with save i: the game restores the save of the name in plname[]
   (its role and so on come along, as restore_menu() passes them) */
void
uiv_saves_choose(int i)
{
    if (i < 0 || i >= uiv_sv_n)
        return;
    if (strlen(uiv_sv[i].tag) < sizeof svp.plname)
        Strcpy(svp.plname, uiv_sv[i].tag);
    else
        Strcpy(svp.plname, uiv_sv[i].name);
}

/* delete save i for good, and look again */
void
uiv_saves_delete(int i)
{
    char keepname[PL_NSIZ], keepsave[SAVESIZE];

    if (i < 0 || i >= uiv_sv_n)
        return;
    Strcpy(keepname, svp.plname);
    Strcpy(keepsave, gs.SAVEF);
    Strcpy(svp.plname, uiv_sv[i].name);
    set_savefile_name(TRUE);
    (void) delete_savefile();
    Strcpy(svp.plname, keepname);
    Strcpy(gs.SAVEF, keepsave);
    (void) uiv_saves_load();
}

/* the line under the cards when not all of them fit */
void
uiv_saves_more(char *buf)
{
    if (uiv_sv_total > uiv_sv_n)
        Sprintf(buf, "%d heroes saved; the first %d are listed", uiv_sv_total,
                uiv_sv_n);
    else
        Sprintf(buf, "%d heroes saved: the arrow keys or the wheel show "
                     "the rest", uiv_sv_n);
}

/* the badge a card shows for its play mode, or "" */
const char *
uiv_saves_mode_name(char mode)
{
    return (mode == 'X') ? "Explore" : (mode == 'D') ? "Wizard" : "";
}

#define S(v) ((int) ((v) * s + 0.5))
#define SETR(r, l, t, rr, b) ((r)[0] = (l), (r)[1] = (t), (r)[2] = (rr), \
                              (r)[3] = (b))

/* where everything goes: the heading; the cards in a grid (up to three
   across), as many rows as fit, scrolled to show card 'sel'; Back,
   Delete, New hero and Continue below; and, over it all when asked, the
   panel asking whether to delete */
void
uiv_saves_layout(struct uiv_sv_layout *L, int w, int h, int sel)
{
    double s = uiv_cs_scale(w, h);
    int cw = S(330), ch = S(92), gap = S(16), bh = S(46), top, y0, ybtn,
        total, x0, i, n, firstrow, x;
    static const int bw[UIV_SVB_N] = { 130, 130, 150, 230 };

    (void) memset((genericptr_t) L, 0, sizeof *L);
    L->s = s;
    top = L->top = max(S(12), (h - S(710)) / 2);
    y0 = top + S(112);
    ybtn = min(h - S(30) - bh, max(y0 + ch + S(26), top + S(640)));
    L->cols = max(1, min(3, (w - S(80) + gap) / (cw + gap)));
    if (uiv_sv_n < L->cols)
        L->cols = max(1, uiv_sv_n);
    L->rows = max(1, (ybtn - S(26) - y0 + gap) / (ch + gap));
    /* fewer heroes than fit: the buttons come up under them */
    if ((uiv_sv_n + L->cols - 1) / L->cols < L->rows) {
        L->rows = max(1, (uiv_sv_n + L->cols - 1) / L->cols);
        ybtn = y0 + L->rows * (ch + gap) - gap + S(40);
    }
    firstrow = max(0, sel / L->cols - L->rows + 1);
    L->first = firstrow * L->cols;
    total = L->cols * cw + (L->cols - 1) * gap;
    x0 = (w - total) / 2;
    n = L->cols * L->rows;
    for (i = L->first; i < uiv_sv_n && i < L->first + n; i++) {
        int k = i - L->first, cx = x0 + (k % L->cols) * (cw + gap),
            cy = y0 + (k / L->cols) * (ch + gap);

        SETR(L->card[i], cx, cy, cx + cw, cy + ch);
    }
    /* a scroll bar beside them when they don't all fit: how much is
       shown, and where */
    {
        int allrows = (uiv_sv_n + L->cols - 1) / L->cols;

        if (allrows > L->rows) {
            int tx = x0 + total + S(14), th = L->rows * (ch + gap) - gap,
                tbh = max(S(24), th * L->rows / allrows),
                by = y0 + (th - tbh) * firstrow / (allrows - L->rows);

            SETR(L->track, tx, y0, tx + S(6), y0 + th);
            SETR(L->thumb, tx, by, tx + S(6), by + tbh);
        }
    }
    /* the buttons, centred */
    for (i = 0, total = 0; i < UIV_SVB_N; i++)
        total += S(bw[i]) + (i ? gap : 0);
    x = (w - total) / 2;
    for (i = 0; i < UIV_SVB_N; i++) {
        SETR(L->btn[i], x, ybtn, x + S(bw[i]), ybtn + bh);
        x += S(bw[i]) + gap;
    }
    /* the confirmation, in the middle */
    {
        int pw = S(480), ph = S(176), px = (w - pw) / 2, py = (h - ph) / 2,
            b = S(150);

        SETR(L->confirm, px, py, px + pw, py + ph);
        SETR(L->cbtn[UIV_SVC_CANCEL], px + pw / 2 - gap / 2 - b,
             py + ph - S(24) - bh, px + pw / 2 - gap / 2, py + ph - S(24));
        SETR(L->cbtn[UIV_SVC_DELETE], px + pw / 2 + gap / 2,
             py + ph - S(24) - bh, px + pw / 2 + gap / 2 + b,
             py + ph - S(24));
    }
}

#undef S
#undef SETR

/* ---- the death screen and the score list (both ports) -------------- */

/*
 * The death screen shows a tombstone, the messages of the hero's last
 * turn (taken as the hero dies, before the end-of-game questions) and how
 * far the hero got. The score list is built from the lines topten()
 * writes, so the core is left alone: each entry's line is taken apart
 * into its rank, points, hero, fate and hit points.
 */

struct uiv_end uiv_end;

static void
uiv_strip(char *s, const char *what)
{
    char *p;
    size_t n = strlen(what);

    while ((p = strstri(s, what)) != 0)
        memmove(p, p + n, strlen(p + n) + 1);
}

/* the hero's last words: the messages of the last turn, as the hero
   dies. 'line' gives the back-th newest message (0 the newest) and its
   turn, or NULL past the oldest. */
void
uiv_end_snapshot(const char *(*line)(int back, long *turn))
{
    char buf[BUFSZ], got[UIV_END_LASTN][BUFSZ];
    const char *t;
    long turn, t0 = 0L;
    int back, n = 0, i;

    for (back = 0; back < 16 && n < UIV_END_LASTN; back++) {
        if ((t = (*line)(back, &turn)) == 0)
            break;
        if (back == 0)
            t0 = turn;
        else if (turn != t0)
            break; /* only the last turn's */
        (void) strncpy(buf, t, sizeof buf - 1);
        buf[sizeof buf - 1] = '\0';
        uiv_strip(buf, "--More--");
        (void) mungspaces(buf);
        if (!*buf || !strncmp(buf, "Die?", 4))
            continue; /* wizard mode's question */
        Strcpy(got[n++], buf);
    }
    for (i = 0; i < n; i++)
        Strcpy(uiv_end.last[i], got[n - 1 - i]); /* oldest first */
    uiv_end.nlast = n;
}

static void
uiv_lines(const char *text, char out[][BUFSZ], int max, int *n)
{
    const char *p = text, *e;

    *n = 0;
    while (p && *p && *n < max) {
        size_t len;

        e = strchr(p, '\n');
        len = e ? (size_t) (e - p) : strlen(p);
        if (len >= BUFSZ)
            len = BUFSZ - 1;
        memcpy(out[*n], p, len);
        out[*n][len] = '\0';
        while (len && (out[*n][len - 1] == '\r' || out[*n][len - 1] == ' '))
            out[*n][--len] = '\0';
        (*n)++;
        p = e ? e + 1 : 0;
    }
}

/* what the death screen shows: 'rip' is the tombstone's lines (name,
   gold, cause, year), 'summary' the end-of-game text, each line ended by
   a newline */
void
uiv_end_gather(const char *rip, const char *summary)
{
    char lines[8][BUFSZ], where[BUFSZ];
    int n, i;

    /* the tombstone */
    uiv_end.nstone = 0;
    if (rip)
        uiv_lines(rip, uiv_end.stone, 4, &uiv_end.nstone);

    /* the heading: the game's own farewell ("Goodbye ... the Wizard") */
    uiv_end.title[0] = '\0';
    if (summary) {
        uiv_lines(summary, lines, 8, &n);
        for (i = 0; i < n; i++)
            if (lines[i][0]) {
                Strcpy(uiv_end.title, lines[i]);
                break;
            }
    }
    if (!uiv_end.title[0])
        Sprintf(uiv_end.title, "Goodbye %s...", svp.plname);

    /* what killed the hero, and where */
    if (In_endgame(&u.uz))
        Strcpy(where, "on the Elemental Planes");
    else if (Is_knox(&u.uz))
        Sprintf(where, "in %s", svd.dungeons[u.uz.dnum].dname);
    else
        Sprintf(where, "on level %d of %s", depth(&u.uz),
                svd.dungeons[u.uz.dnum].dname);
    if (uiv_end.nstone >= 3 && uiv_end.stone[2][0])
        Snprintf(uiv_end.cause, sizeof uiv_end.cause, "%c%s, %s",
                 highc(uiv_end.stone[2][0]), uiv_end.stone[2] + 1, where);
    else
        Snprintf(uiv_end.cause, sizeof uiv_end.cause, "Died %s", where);

    uiv_end.stat[0].label = "POINTS";
    Sprintf(uiv_end.stat[0].value, "%ld", (long) u.urexp);
    uiv_end.stat[1].label = "GOLD";
    Sprintf(uiv_end.stat[1].value, "%ld", gd.done_money);
    uiv_end.stat[2].label = "TURNS";
    Sprintf(uiv_end.stat[2].value, "%ld", svm.moves);
    uiv_end.stat[3].label = "EXPERIENCE LEVEL";
    Sprintf(uiv_end.stat[3].value, "%d", u.ulevel);
    uiv_end.stat[4].label = "MAXIMUM HP";
    Sprintf(uiv_end.stat[4].value, "%d", u.uhpmax);
    uiv_end.stat[5].label = "DEEPEST LEVEL";
    Sprintf(uiv_end.stat[5].value, "%d", deepest_lev_reached(FALSE));
}

/* the score list: its lines as topten() writes them */
static struct {
    int attr;
    char *text;
} uiv_sl_line[UIV_SL_MAXLINES];
static int uiv_sl_nline;
struct uiv_sl_entry uiv_sl_ent[UIV_SL_MAXENTRIES];
int uiv_sl_nent;
char uiv_sl_note[BUFSZ]; /* "You made the top ten list!" and such */

void
uiv_scores_add(int attr, const char *text)
{
    if (uiv_sl_nline >= UIV_SL_MAXLINES || !text)
        return;
    uiv_sl_line[uiv_sl_nline].attr = attr;
    uiv_sl_line[uiv_sl_nline].text = dupstr(text);
    uiv_sl_nline++;
}

void
uiv_scores_clear(void)
{
    int i;

    for (i = 0; i < uiv_sl_nline; i++)
        free(uiv_sl_line[i].text);
    uiv_sl_nline = 0;
    uiv_sl_nent = 0;
    uiv_sl_note[0] = '\0';
}

/* is this the first line of an entry: rank (or blanks), then points? */
static boolean
uiv_sl_starts_entry(const char *s)
{
    int i;
    boolean seen = FALSE;

    if (strlen(s) < 17)
        return FALSE;
    for (i = 0; i < 3; i++)
        if (s[i] != ' ' && !digit(s[i]))
            return FALSE;
    for (i = 4; i < 14; i++) {
        if (digit(s[i]))
            seen = TRUE;
        else if (s[i] != ' ')
            return FALSE;
    }
    return seen && s[14] == ' ' && s[15] == ' ' && s[16] != ' ';
}

static boolean
uiv_sl_continues(const char *s)
{
    int i;

    for (i = 0; i < 16; i++)
        if (s[i] != ' ')
            return FALSE;
    return s[16] && s[16] != ' ';
}

/* "Wiz", "Hum", "Fem", "Cha" into "chaotic female human Wizard" */
static void
uiv_sl_who(struct uiv_sl_entry *e, char *code)
{
    char *part[8], *p;
    int np = 0, i, k;
    const char *role = 0, *race = 0, *gend = 0, *algn = 0;
    boolean fem = FALSE;

    /* the name can hold dashes; the codes are the last parts */
    for (p = code; np < 8;) {
        part[np++] = p;
        if ((p = strchr(p, '-')) == 0)
            break;
        *p++ = '\0';
    }
    k = np;
    while (k > 1) {
        const char *c = part[k - 1];
        boolean took = FALSE;

        if (!algn)
            for (i = 0; i < ROLE_ALIGNS; i++)
                if (!strcmpi(c, aligns[i].filecode))
                    algn = aligns[i].adj, took = TRUE;
        if (!took && !gend)
            for (i = 0; i < ROLE_GENDERS; i++)
                if (!strcmpi(c, genders[i].filecode))
                    gend = genders[i].adj, fem = (i == 1), took = TRUE;
        if (!took && !race)
            for (i = 0; races[i].noun; i++)
                if (!strcmpi(c, races[i].filecode))
                    race = races[i].adj, took = TRUE;
        if (!took && !role)
            for (i = 0; roles[i].name.m; i++)
                if (!strcmpi(c, roles[i].filecode))
                    role = c, took = TRUE;
        if (!took)
            break;
        k--;
    }
    /* what's left is the name */
    e->name[0] = '\0';
    for (i = 0; i < k; i++) {
        if (i)
            (void) strncat(e->name, "-",
                           sizeof e->name - strlen(e->name) - 1);
        (void) strncat(e->name, part[i],
                       sizeof e->name - strlen(e->name) - 1);
    }
    e->who[0] = '\0';
    if (algn)
        Sprintf(eos(e->who), "%s ", algn);
    if (gend)
        Sprintf(eos(e->who), "%s ", gend);
    if (race)
        Sprintf(eos(e->who), "%s ", race);
    if (role) {
        for (i = 0; roles[i].name.m; i++)
            if (!strcmpi(role, roles[i].filecode)) {
                Strcat(e->who, (fem && roles[i].name.f) ? roles[i].name.f
                                                        : roles[i].name.m);
                break;
            }
    }
    (void) mungspaces(e->who);
}

static void
uiv_sl_cap(char *s)
{
    size_t n = strlen(s);

    while (n && (s[n - 1] == '.' || s[n - 1] == ' '))
        s[--n] = '\0';
    if (*s)
        *s = highc(*s);
}

/* take apart one entry: 'first' is its first line, 'rest' the text of
   its other lines */
static void
uiv_sl_entry(const char *first, const char *rest, boolean hero)
{
    struct uiv_sl_entry *e;
    char buf[BUFSZ * 3], *p, *q, *code;
    size_t n;

    if (uiv_sl_nent >= UIV_SL_MAXENTRIES)
        return;
    e = &uiv_sl_ent[uiv_sl_nent];
    (void) memset((genericptr_t) e, 0, sizeof *e);
    e->hero = hero;
    e->rank = atoi(first);
    e->points = atol(first + 3);
    Snprintf(buf, sizeof buf, "%s%s%s", first + 16, *rest ? " " : "", rest);
    (void) mungspaces(buf);

    /* the hit points at the end: "12 [12]" or "- [12]" */
    n = strlen(buf);
    if (n && buf[n - 1] == ']' && (p = strrchr(buf, '[')) != 0) {
        for (q = p + 1; digit(*q); q++)
            continue;
        if (q > p + 1 && *q == ']') {
            e->maxhp = atoi(p + 1);
            q = p;
            while (q > buf && q[-1] == ' ')
                q--;
            *q = '\0';
            if ((p = strrchr(buf, ' ')) != 0
                && (!strcmp(p + 1, "-") || digit(p[1]))) {
                (void) strncpy(e->hp, p + 1, sizeof e->hp - 1);
                *p = '\0';
            } else {
                Strcpy(e->hp, "?");
            }
        }
    }
    if (!e->maxhp)
        Strcpy(e->hp, "");

    /* the hero: "test1-Wiz-Hum-Fem-Cha" */
    code = buf;
    if ((p = strchr(buf, ' ')) != 0)
        *p++ = '\0';
    else
        p = eos(buf);
    uiv_sl_who(e, code);

    /* the fate: "died in X on level 2.  Killed by a jackal." */
    q = strstr(p, ". ");
    if (q && q[2]) {
        *q = '\0';
        (void) strncpy(e->place, p, sizeof e->place - 1);
        (void) strncpy(e->fate, q + 2, sizeof e->fate - 1);
    } else {
        (void) strncpy(e->fate, p, sizeof e->fate - 1);
    }
    uiv_sl_cap(e->fate);
    uiv_sl_cap(e->place);
    uiv_sl_nent++;
}

/* make the table from the lines; returns where to start, so that the
   hero's entry is in view */
int
uiv_scores_parse(void)
{
    char rest[BUFSZ * 3];
    const char *first = 0;
    boolean hero = FALSE;
    int i;

    uiv_sl_nent = 0;
    uiv_sl_note[0] = rest[0] = '\0';
    for (i = 0; i <= uiv_sl_nline; i++) {
        const char *s = (i < uiv_sl_nline) ? uiv_sl_line[i].text : "";
        boolean bold = (i < uiv_sl_nline
                        && uiv_sl_line[i].attr == ATR_BOLD);

        if (first && uiv_sl_continues(s)) {
            if (*rest)
                (void) strncat(rest, " ", sizeof rest - strlen(rest) - 1);
            (void) strncat(rest, s + 16, sizeof rest - strlen(rest) - 1);
            hero = hero || bold;
            continue;
        }
        if (first) { /* the entry before is complete */
            uiv_sl_entry(first, rest, hero);
            first = 0;
        }
        if (i == uiv_sl_nline)
            break;
        if (uiv_sl_starts_entry(s)) {
            first = s;
            rest[0] = '\0';
            hero = bold;
        } else if (!strncmp(s, " No  Points", 11)) {
            continue; /* the header; the table has its own */
        } else {
            char t[BUFSZ];

            (void) strncpy(t, s, sizeof t - 1);
            t[sizeof t - 1] = '\0';
            (void) mungspaces(t);
            if (*t) {
                if (*uiv_sl_note)
                    (void) strncat(uiv_sl_note, "  ",
                                   sizeof uiv_sl_note - strlen(uiv_sl_note)
                                       - 1);
                (void) strncat(uiv_sl_note, t,
                               sizeof uiv_sl_note - strlen(uiv_sl_note) - 1);
            }
        }
    }
    for (i = 0; i < uiv_sl_nent; i++)
        if (uiv_sl_ent[i].hero)
            return max(0, i - 2);
    return 0;
}
