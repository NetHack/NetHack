/* $NHDT-Header: NetHack 5.0 nhlua.c 2026/09/30_14:47:34 NetHack-5.0:1.175 $ */
/*      Copyright (c) 2018 by Pasi Kallinen */
/* NetHack may be freely redistributed.  See license for details. */

#include "hack.h"
#include "dlb.h"

/* Sanity check: sandbox may be version specific.  Minimum and maximum LUA_VERSION_NUM
 * expected by this version of NetHack. */
#define NHL_MIN_VERSION_NUM_EXPECTED 505
#define NHL_MAX_VERSION_NUM_EXPECTED 505

#ifdef NHL_SANDBOX
#include <setjmp.h>
#endif

/*  */

struct e;

#ifndef SFCTOOL
/* lua_CFunction prototypes */
#ifdef DUMPLOG
staticfn int nhl_dump_fmtstr(lua_State *);
#endif /* DUMPLOG */
staticfn int nhl_dnum_name(lua_State *);
staticfn int nhl_int_to_pm_name(lua_State *);
staticfn int nhl_int_to_obj_name(lua_State *);
staticfn int nhl_stairways(lua_State *);
staticfn int nhl_pushkey(lua_State *);
staticfn int nhl_doturn(lua_State *);
staticfn int nhl_debug_flags(lua_State *);
staticfn int nhl_flip_level(lua_State *);
staticfn int nhl_timer_has_at(lua_State *);
staticfn int nhl_timer_peek_at(lua_State *);
staticfn int nhl_timer_stop_at(lua_State *);
staticfn int nhl_timer_start_at(lua_State *);
staticfn int nhl_get_cmd_key(lua_State *);
staticfn int nhl_callback(lua_State *);
staticfn int nhl_gamestate(lua_State *);
staticfn int nhl_test(lua_State *);
staticfn int nhl_getmap(lua_State *);
staticfn char splev_typ2chr(schar);
staticfn int nhl_gettrap(lua_State *);
staticfn int nhl_deltrap(lua_State *);
#if 0
staticfn int nhl_setmap(lua_State *);
#endif
staticfn int nhl_impossible(lua_State *);
staticfn int nhl_pline(lua_State *);
staticfn int nhl_verbalize(lua_State *);
staticfn int nhl_parse_config(lua_State *);
staticfn int nhl_menu(lua_State *);
staticfn int nhl_text(lua_State *);
staticfn int nhl_getlin(lua_State *);
staticfn int nhl_makeplural(lua_State *);
staticfn int nhl_makesingular(lua_State *);
staticfn int nhl_s_suffix(lua_State *);
staticfn int nhl_ing_suffix(lua_State *);
staticfn int nhl_an(lua_State *);
staticfn int nhl_utf8_text(lua_State *);
staticfn int nhl_utf8_decode(lua_State *);
staticfn int nhl_utf8_width(lua_State *);
staticfn int nhl_utf8_len(lua_State *);
staticfn int nhl_utf8_cut(lua_State *);
staticfn int nhl_utf8_cutbytes(lua_State *);
staticfn int nhl_utf8_prev(lua_State *);
staticfn int nhl_utf8_pad(lua_State *);
staticfn int nhl_rip(lua_State *);
staticfn int nhl_copynchars(lua_State *);
staticfn int nhl_gettext(lua_State *);
staticfn int nhl_ngettext(lua_State *);
staticfn boolean nhl_i18n_check_args(lua_State *, int, const char *);
staticfn int nhl_language(lua_State *);
staticfn int nhl_i18n_charset(lua_State *);
staticfn int nhl_datafile(lua_State *);
staticfn int nhl_randtext(lua_State *);
staticfn int nhl_wipeout_text(lua_State *);
staticfn int nhl_oraclelist(lua_State *);
staticfn int nhl_i18n_format_common(lua_State *, int, size_t,
                                    int (*)(char *, size_t, const char *,
                                            ...));
staticfn int nhl_i18n_format(lua_State *);
staticfn int nhl_i18n_format_n(lua_State *);
staticfn int nhl_i18n_format_fit(lua_State *);
#ifdef LIVELOG
staticfn int nhl_snprintf_log(char *, size_t, const char *, ...)
                                                             PRINTF_F(3, 4);
#endif
staticfn int nhl_i18n_format_log(lua_State *);
staticfn int nhl_chronicle(lua_State *);
staticfn int nhl_i18n_note(lua_State *);
staticfn int nhl_i18n_female(lua_State *);
staticfn int nhl_status_field(lua_State *);
staticfn int nhl_status_cond(lua_State *);
staticfn int nhl_status_refresh(lua_State *);
staticfn int nhl_i18n_english(lua_State *);
staticfn int nhl_i18n_owned(lua_State *);
staticfn boolean nhl_monopt(lua_State *, boolean, const char *);
staticfn int nhl_monnames(lua_State *);
staticfn long nhl_hallu_on(boolean);
staticfn int nhl_i18n_term(lua_State *);
staticfn int nhl_rolewords(lua_State *);
staticfn int nhl_plsel(lua_State *);
staticfn int nhl_welcome_text(lua_State *);
staticfn int nhl_goodbye_text(lua_State *);
staticfn int nhl_bodyparts(lua_State *);
staticfn int nhl_hcolor(lua_State *);
staticfn int nhl_flash_name(lua_State *);
staticfn int nhl_rndcolor(lua_State *);
staticfn int nhl_hliquid(lua_State *);
staticfn int nhl_terrain(lua_State *);
staticfn int nhl_trapnames(lua_State *);
staticfn int nhl_features(lua_State *);
staticfn int nhl_farlook(lua_State *);
staticfn int nhl_dfeature(lua_State *);
staticfn int nhl_setmon(lua_State *);
staticfn int nhl_shoptypes(lua_State *);
staticfn int nhl_shop(lua_State *);
#ifdef DUMPLOG_CORE
staticfn void nhl_add_msgs(lua_State *, int, unsigned *);
/* where the message history (kept for DUMPLOG) is now: the test hooks read
   back the messages given since; without it they get none */
#define nhl_msgindex() gs.saved_pline_index
#else
#define nhl_msgindex() 0U
#endif
staticfn void nhl_push_msgs(lua_State *, unsigned);
staticfn int nhl_msgmark(lua_State *);
staticfn int nhl_msgsince(lua_State *);
staticfn int nhl_keyflush(lua_State *);
staticfn int nhl_qbuf_test(lua_State *);
staticfn int nhl_questtext(lua_State *);
staticfn int nhl_enl_test(lua_State *);
staticfn int nhl_erode_test(lua_State *);
staticfn int nhl_destroy_test(lua_State *);
staticfn int nhl_attr_test(lua_State *);
staticfn int nhl_poison_test(lua_State *);
staticfn int nhl_poisontell_test(lua_State *);
staticfn boolean nhl_popbool(lua_State *);
staticfn int nhl_currency(lua_State *);
staticfn int nhl_rn2(lua_State *);
staticfn int nhl_random(lua_State *);
staticfn int nhl_level_difficulty(lua_State *);
staticfn int nhl_is_genocided(lua_State *);
staticfn int nhl_get_debug_themerm_name(lua_State *);
staticfn void init_nhc_data(lua_State *);
staticfn int nhl_push_anything(lua_State *, int, void *);
staticfn int nhl_meta_u_index(lua_State *);
staticfn int nhl_meta_u_newindex(lua_State *);
staticfn int nhl_u_clear_inventory(lua_State *);
staticfn int nhl_u_giveobj(lua_State *);
staticfn void init_u_data(lua_State *);
#ifdef notyet
staticfn int nhl_set_package_path(lua_State *, const char *);
#endif
staticfn int traceback_handler(lua_State *);
staticfn uint32_t nhl_getmeminuse(lua_State *);
#ifdef NHL_SANDBOX
staticfn void nhlL_openlibs(lua_State *, uint32_t);
#endif
staticfn void *nhl_alloc(void *, void *, size_t, size_t);
staticfn lua_State *nhlL_newstate (nhl_sandbox_info *, const char *);
staticfn void end_luapat(void);
staticfn int nhl_get_config(lua_State *);
staticfn int nhl_variable(lua_State *);
staticfn void nhl_clearfromtable(lua_State *, int, int, struct e *);
staticfn void nhl_warn(void *, const char *, int);
staticfn void nhl_clearfromtable(lua_State *, int, int, struct e *);
staticfn int nhl_panic(lua_State *);
staticfn void nhl_hookfn(lua_State *, lua_Debug *);
#endif /* !SFCTOOL */

#ifndef SFCTOOL
static const char *const nhcore_call_names[NUM_NHCORE_CALLS] = {
    "start_new_game",
    "restore_old_game",
    "moveloop_turn",
    "game_exit",
    "getpos_tip",
    "enter_tutorial",
    "leave_tutorial",
};
static boolean nhcore_call_available[NUM_NHCORE_CALLS];
#endif

/* internal structure that hangs off L->ud (but use lua_getallocf() )
 * Note that we use it for both memory use tracking and instruction counting.
 */
typedef struct nhl_user_data {
    lua_State *L;       /* because the allocator needs it */
    uint32_t flags;     /* from nhl_sandbox_info */

    uint32_t memlimit;

    uint32_t steps;     /* current counter */
    uint32_t osteps;    /* original steps value */
    uint32_t perpcall;  /* per pcall steps value */

    /* stats */
    uint32_t statctr;   /* stats step reload count */
    int sid;            /* id number (per state) */
    const char *name;   /* for stats logging (per pcall) */

#ifdef NHL_SANDBOX
    jmp_buf jb;
    int pcall_depth;    /* nhl_pcall() calls in progress */
#endif
} nhl_user_data;

#ifndef SFCTOOL
static lua_State *luapat;   /* instance for file pattern matching */

void
l_nhcore_init(void)
{
    nhl_sandbox_info sbi = { NHL_SB_SAFE, 1 * 1024 * 1024, 0,
                             1 * 1024 * 1024 };

    if ((gl.luacore = nhl_init(&sbi)) != 0) {
        if (!nhl_loadlua(gl.luacore, "nhcore.lua")) {
            gl.luacore = (lua_State *) 0;
        } else {
            int i;

            for (i = 0; i < NUM_NHCORE_CALLS; i++)
                nhcore_call_available[i] = TRUE;
        }
    } else
        impossible("l_nhcore_init failed");
}

void
l_nhcore_done(void)
{
    if (gl.luacore) {
        nhl_done(gl.luacore);
        gl.luacore = 0;
    }
    end_luapat();
    free_questpager();
}

void
l_nhcore_call(int callidx)
{
    int ltyp;

    if (callidx < 0 || callidx >= NUM_NHCORE_CALLS || !gl.luacore
        || !nhcore_call_available[callidx])
        return;

    lua_getglobal(gl.luacore, "nhcore");
    if (!lua_istable(gl.luacore, -1)) {
        /*impossible("nhcore is not a lua table");*/
        nhl_done(gl.luacore);
        gl.luacore = 0;
        return;
    }

    lua_getfield(gl.luacore, -1, nhcore_call_names[callidx]);
    ltyp = lua_type(gl.luacore, -1);
    if (ltyp == LUA_TFUNCTION) {
        nhl_pcall_handle(gl.luacore, 0, 1, "l_nhcore_call", NHLpa_panic);
    } else {
        /*impossible("nhcore.%s is not a lua function",
          nhcore_call_names[callidx]);*/
        nhcore_call_available[callidx] = FALSE;
    }
}

DISABLE_WARNING_UNREACHABLE_CODE

ATTRNORETURN void
nhl_error(lua_State *L, const char *msg)
{
    lua_Debug ar;
    char buf[BUFSZ * 2];

    lua_getstack(L, 1, &ar);
    lua_getinfo(L, "lS", &ar);
    Sprintf(buf, "%s (line %d ", msg, ar.currentline);
    Sprintf(eos(buf), "%.*s)",
            /* (max length of ar.short_src is actually LUA_IDSIZE
               so this is overkill for it, but crucial for ar.source) */
            (int) (sizeof buf - (strlen(buf) + sizeof ")")),
            ar.short_src); /* (used to be 'ar.source' here) */
    lua_pushstring(L, buf);
#if 0 /* defined(PANICTRACE) && !defined(NO_SIGNALS) */
    panictrace_setsignals(FALSE);
#endif
    (void) lua_error(L);
    /*NOTREACHED*/
}

RESTORE_WARNING_UNREACHABLE_CODE

/* Check that parameters are nothing but single table,
   or if no parameters given, put empty table there */
void
lcheck_param_table(lua_State *L)
{
    int argc = lua_gettop(L);

    if (argc < 1)
        lua_createtable(L, 0, 0);

    /* discard any extra arguments passed in */
    lua_settop(L, 1);

    luaL_checktype(L, 1, LUA_TTABLE);
}

DISABLE_WARNING_UNREACHABLE_CODE

schar
get_table_mapchr(lua_State *L, const char *name)
{
    char *ter;
    xint8 typ;

    ter = get_table_str(L, name);
    typ = check_mapchr(ter);
    if (typ == INVALID_TYPE)
        nhl_error(L, "Erroneous map char");
    if (ter)
        free(ter);
    return typ;
}

schar
get_table_mapchr_opt(lua_State *L, const char *name, schar defval)
{
    char *ter;
    xint8 typ;

    ter = get_table_str_opt(L, name, emptystr);
    if (ter && *ter) {
        typ = (xint8) check_mapchr(ter);
        if (typ == INVALID_TYPE)
            nhl_error(L, "Erroneous map char");
    } else
        typ = (xint8) defval;
    if (ter)
        free(ter);
    return typ;
}

short
nhl_get_timertype(lua_State *L, int idx)
{
    /* these are in the same order as enum timeout_types in timeout.h and
       ttable timeout_funcs[] in timeout.c, although not spelled the same */
    static const char *const timerstr[NUM_TIME_FUNCS + 1] = {
        "rot-organic", "rot-corpse", "revive-mon",    "zombify-mon",
        "burn-obj",    "hatch-egg",  "fig-transform", "shrink-glob",
        "melt-ice",    NULL
    };
    short ret = luaL_checkoption(L, idx, NULL, timerstr);

    if (ret < 0 || ret >= NUM_TIME_FUNCS)
        nhl_error(L, "Unknown timer type");
    return ret;
}

RESTORE_WARNING_UNREACHABLE_CODE

void
nhl_add_table_entry_int(lua_State *L, const char *name, lua_Integer value)
{
    lua_pushstring(L, name);
    lua_pushinteger(L, value);
    lua_rawset(L, -3);
}

void
nhl_add_table_entry_char(lua_State *L, const char *name, char value)
{
    char buf[2];
    Sprintf(buf, "%c", value);
    lua_pushstring(L, name);
    lua_pushstring(L, buf);
    lua_rawset(L, -3);
}

void
nhl_add_table_entry_str(lua_State *L, const char *name, const char *value)
{
    lua_pushstring(L, name);
    lua_pushstring(L, value);
    lua_rawset(L, -3);
}
void
nhl_add_table_entry_bool(lua_State *L, const char *name, boolean value)
{
    lua_pushstring(L, name);
    lua_pushboolean(L, value);
    lua_rawset(L, -3);
}

void
nhl_add_table_entry_region(lua_State *L, const char *name, coordxy x1,
                           coordxy y1, coordxy x2, coordxy y2)
{
    lua_pushstring(L, name);
    lua_newtable(L);
    nhl_add_table_entry_int(L, "x1", x1);
    nhl_add_table_entry_int(L, "y1", y1);
    nhl_add_table_entry_int(L, "x2", x2);
    nhl_add_table_entry_int(L, "y2", y2);
    lua_rawset(L, -3);
}

/* converting from special level "map character" to levl location type
   and back. order here is important. */
static const struct {
    char ch;
    schar typ;
} char2typ[] = {
                { ' ', STONE },
                { '#', CORR },
                { '.', ROOM },
                { '-', HWALL },
                { '-', TLCORNER },
                { '-', TRCORNER },
                { '-', BLCORNER },
                { '-', BRCORNER },
                { '-', CROSSWALL },
                { '-', TUWALL },
                { '-', TDWALL },
                { '-', TLWALL },
                { '-', TRWALL },
                { '-', DBWALL },
                { '|', VWALL },
                { '+', DOOR },
                { 'A', AIR },
                { 'C', CLOUD },
                { 'S', SDOOR },
                { 'H', SCORR },
                { '{', FOUNTAIN },
                { '\\', THRONE },
                { 'K', SINK },
                { '}', MOAT },
                { 'P', POOL },
                { 'L', LAVAPOOL },
                { 'Z', LAVAWALL },
                { 'I', ICE },
                { 'W', WATER },
                { 'T', TREE },
                { 'F', IRONBARS }, /* Fe = iron */
                { 'x', MAX_TYPE }, /* "see-through" */
                { 'B', CROSSWALL }, /* hack: boundary location */
                { 'w', MATCH_WALL }, /* IS_STWALL() */
                { '\0', STONE },
};

schar
splev_chr2typ(char c)
{
    int i;

    for (i = 0; char2typ[i].ch; i++)
        if (c == char2typ[i].ch)
            return char2typ[i].typ;
    return (INVALID_TYPE);
}

schar
check_mapchr(const char *s)
{
    if (s && strlen(s) == 1)
        return splev_chr2typ(s[0]);
    return INVALID_TYPE;
}

staticfn char
splev_typ2chr(schar typ)
{
    int i;

    for (i = 0; char2typ[i].typ < MAX_TYPE; i++)
        if (typ == char2typ[i].typ)
            return char2typ[i].ch;
    return 'x';
}

DISABLE_WARNING_UNREACHABLE_CODE

/* local t = nh.gettrap(x,y); */
/* local t = nh.gettrap({ x = 10, y = 10 }); */
staticfn int
nhl_gettrap(lua_State *L)
{
    lua_Integer lx, ly;
    coordxy x, y;

    if (!nhl_get_xy_params(L, &lx, &ly)) {
        nhl_error(L, "Incorrect arguments");
        /*NOTREACHED*/
        return 0;
    }
    x = (coordxy) lx;
    y = (coordxy) ly;
    cvt_to_abscoord(&x, &y);

    if (isok(x, y)) {
        struct trap *ttmp = t_at(x, y);

        if (ttmp) {
            lua_newtable(L);

            nhl_add_table_entry_int(L, "tx", ttmp->tx);
            nhl_add_table_entry_int(L, "ty", ttmp->ty);
            nhl_add_table_entry_int(L, "ttyp", ttmp->ttyp);
            nhl_add_table_entry_str(L, "ttyp_name",
                                    get_trapname_bytype(ttmp->ttyp));
            nhl_add_table_entry_bool(L, "tseen", ttmp->tseen);
            nhl_add_table_entry_bool(L, "madeby_u", ttmp->madeby_u);
            nhl_add_table_entry_bool(L, "once", ttmp->once);
            switch (ttmp->ttyp) {
            case SQKY_BOARD:
                nhl_add_table_entry_int(L, "tnote", ttmp->tnote);
                break;
            case ROLLING_BOULDER_TRAP:
                nhl_add_table_entry_int(L, "launchx", ttmp->launch.x);
                nhl_add_table_entry_int(L, "launchy", ttmp->launch.y);
                nhl_add_table_entry_int(L, "launch2x", ttmp->launch2.x);
                nhl_add_table_entry_int(L, "launch2y", ttmp->launch2.y);
                break;
            case PIT:
            case SPIKED_PIT:
                nhl_add_table_entry_int(L, "conjoined", ttmp->conjoined);
                break;
            }
            return 1;
        } else {
            nhl_error(L, "No trap at location");
        }
    } else {
        nhl_error(L, "Coordinates out of range");
    }
    return 0;
}

/* nh.deltrap(x,y); nh.deltrap({ x = 10, y = 15 }); */
staticfn int
nhl_deltrap(lua_State *L)
{
    lua_Integer lx, ly;
    coordxy x, y;

    if (!nhl_get_xy_params(L, &lx, &ly)) {
        nhl_error(L, "Incorrect arguments");
        /*NOTREACHED*/
        return 0;
    }
    x = (coordxy) lx;
    y = (coordxy) ly;
    cvt_to_abscoord(&x, &y);

    if (isok(x, y)) {
        struct trap *ttmp = t_at(x, y);

        if (ttmp)
            deltrap(ttmp);
    }
    return 0;
}

RESTORE_WARNING_UNREACHABLE_CODE

/* get parameters (XX,YY) or ({ x = XX, y = YY }) or ({ XX, YY }),
   and set the x and y values.
   return TRUE if there are such params in the stack.
   Note that this does not adjust the values of x and y at all from what is
   specified in the level file; so, it returns absolute coordinates rather
   than map-relative coordinates. Callers of this function must decide if
   they want to interpret the values as absolute or as map-relative, and
   adjust accordingly.
 */
boolean
nhl_get_xy_params(lua_State *L, lua_Integer *x, lua_Integer *y)
{
    int argc = lua_gettop(L);
    boolean ret = FALSE;

    if (argc == 2) {
        *x = lua_tointeger(L, 1);
        *y = lua_tointeger(L, 2);
        ret = TRUE;
    } else if (argc == 1 && lua_type(L, 1) == LUA_TTABLE) {
        lua_Integer ax, ay;

        ret = get_coord(L, 1, &ax, &ay);
        *x = ax;
        *y = ay;
    }
    return ret;
}

DISABLE_WARNING_UNREACHABLE_CODE

/* local loc = nh.getmap(x,y); */
/* local loc = nh.getmap({ x = 10, y = 35 }); */
staticfn int
nhl_getmap(lua_State *L)
{
    lua_Integer lx, ly;
    coordxy x, y;

    if (!nhl_get_xy_params(L, &lx, &ly)) {
        nhl_error(L, "Incorrect arguments");
        return 0;
    }
    x = (coordxy) lx;
    y = (coordxy) ly;
    cvt_to_abscoord(&x, &y);

    if (isok(x, y)) {
        char buf[BUFSZ];
        lua_newtable(L);

        /* FIXME: some should be boolean values */
        nhl_add_table_entry_int(L, "glyph", levl[x][y].glyph);
        nhl_add_table_entry_int(L, "typ", levl[x][y].typ);
        nhl_add_table_entry_str(L, "typ_name",
                                levltyp_to_name(levl[x][y].typ));
        Sprintf(buf, "%c", splev_typ2chr(levl[x][y].typ));
        nhl_add_table_entry_str(L, "mapchr", buf);
        nhl_add_table_entry_int(L, "seenv", levl[x][y].seenv);
        nhl_add_table_entry_bool(L, "horizontal", levl[x][y].horizontal);
        nhl_add_table_entry_bool(L, "lit", levl[x][y].lit);
        nhl_add_table_entry_bool(L, "waslit", levl[x][y].waslit);
        nhl_add_table_entry_int(L, "roomno", levl[x][y].roomno);
        nhl_add_table_entry_bool(L, "edge", levl[x][y].edge);
        nhl_add_table_entry_bool(L, "candig", levl[x][y].candig);

        nhl_add_table_entry_bool(L, "has_trap", t_at(x, y) ? 1 : 0);

        /* TODO: FIXME: levl[x][y].flags */

        lua_pushliteral(L, "flags");
        lua_newtable(L);

        if (IS_DOOR(levl[x][y].typ)) {
            nhl_add_table_entry_bool(L, "nodoor",
                                     (levl[x][y].flags == D_NODOOR));
            nhl_add_table_entry_bool(L, "broken",
                                     (levl[x][y].flags & D_BROKEN));
            nhl_add_table_entry_bool(L, "isopen",
                                     (levl[x][y].flags & D_ISOPEN));
            nhl_add_table_entry_bool(L, "closed",
                                     (levl[x][y].flags & D_CLOSED));
            nhl_add_table_entry_bool(L, "locked",
                                     (levl[x][y].flags & D_LOCKED));
            nhl_add_table_entry_bool(L, "trapped",
                                     (levl[x][y].flags & D_TRAPPED));
        } else if (IS_ALTAR(levl[x][y].typ)) {
            /* TODO: bits 0, 1, 2 */
            nhl_add_table_entry_bool(L, "shrine",
                                     (levl[x][y].flags & AM_SHRINE));
        } else if (IS_THRONE(levl[x][y].typ)) {
            nhl_add_table_entry_bool(L, "looted",
                                     (levl[x][y].flags & T_LOOTED));
        } else if (levl[x][y].typ == TREE) {
            nhl_add_table_entry_bool(L, "looted",
                                     (levl[x][y].flags & TREE_LOOTED));
            nhl_add_table_entry_bool(L, "swarm",
                                     (levl[x][y].flags & TREE_SWARM));
        } else if (IS_FOUNTAIN(levl[x][y].typ)) {
            nhl_add_table_entry_bool(L, "looted",
                                     (levl[x][y].flags & F_LOOTED));
            nhl_add_table_entry_bool(L, "warned",
                                     (levl[x][y].flags & F_WARNED));
        } else if (IS_SINK(levl[x][y].typ)) {
            nhl_add_table_entry_bool(L, "pudding",
                                     (levl[x][y].flags & S_LPUDDING));
            nhl_add_table_entry_bool(L, "dishwasher",
                                     (levl[x][y].flags & S_LDWASHER));
            nhl_add_table_entry_bool(L, "ring", (levl[x][y].flags & S_LRING));
        }
        /* TODO: drawbridges, walls, ladders, room=>ICED_xxx */

        lua_settable(L, -3);

        return 1;
    } else {
        /* TODO: return zerorm instead? */
        nhl_error(L, "Coordinates out of range");
        return 0;
    }
}

/* impossible("Error!") */
staticfn int
nhl_impossible(lua_State *L)
{
    int argc = lua_gettop(L);

    if (argc == 1)
        impossible("%s", luaL_checkstring(L, 1));
    else
        nhl_error(L, "Wrong args");
    return 0;
}

/* pline("It hits!") */
/* pline("It hits!", true) */
staticfn int
nhl_pline(lua_State *L)
{
    int argc = lua_gettop(L);

    if (argc == 1 || argc == 2) {
        pline("%s", luaL_checkstring(L, 1));
        if (lua_toboolean(L, 2))
            display_nhwindow(WIN_MESSAGE, TRUE); /* --more-- */
    } else
        nhl_error(L, "Wrong args");

    return 0;
}

/* verbalize("Fool!") */
staticfn int
nhl_verbalize(lua_State *L)
{
    int argc = lua_gettop(L);

    if (argc == 1)
        verbalize("%s", luaL_checkstring(L, 1));
    else
        nhl_error(L, "Wrong args");

    return 0;
}

/* parse_config("OPTIONS=!color") */
staticfn int
nhl_parse_config(lua_State *L)
{
    int argc = lua_gettop(L);

    if (argc == 1)
        parse_conf_str(luaL_checkstring(L, 1), parse_config_line);
    else
        nhl_error(L, "Wrong args");

    return 0;
}

/* local windowtype = get_config("windowtype"); */
staticfn int
nhl_get_config(lua_State *L)
{
    int argc = lua_gettop(L);

    if (argc == 1) {
        lua_pushstring(L, get_option_value(luaL_checkstring(L, 1), TRUE));
        return 1;
    } else
        nhl_error(L, "Wrong args");

    return 0;
}

/*
  str = getlin("What do you want to call this dungeon level?");
 */
staticfn int
nhl_getlin(lua_State *L)
{
    int argc = lua_gettop(L);

    if (argc == 1) {
        const char *prompt = luaL_checkstring(L, 1);
        char buf[BUFSZ];

        getlin(prompt, buf);
        lua_pushstring(L, buf);
        return 1;
    }

    nhl_error(L, "Wrong args");
    /*NOTREACHED*/
    return 0;
}

/*
 selected = menu("prompt",default,pickX,{"a"="option a", "b"="option b",...})
 pickX = 0,1,2, or "none", "one", "any" (PICK_X in code)

 selected = menu("prompt", default, pickX,
                 {{key:"a", text:"option a"},{key:"b", text:"option b"},... })
 */
staticfn int
nhl_menu(lua_State *L)
{
    static const char *const pickX[] = { "none", "one", "any" }; /* PICK_x */
    int argc = lua_gettop(L);
    const char *prompt;
    const char *defval = "";
    int pick = PICK_ONE, pick_cnt;
    winid tmpwin;
    anything any;
    menu_item *picks = (menu_item *) 0;
    int clr = NO_COLOR;

    if (argc < 2 || argc > 4) {
        nhl_error(L, "Wrong args");
        /*NOTREACHED*/
        return 0;
    }

    prompt = luaL_checkstring(L, 1);
    if (lua_isstring(L, 2))
        defval = luaL_checkstring(L, 2);
    if (lua_isstring(L, 3))
        pick = luaL_checkoption(L, 3, "one", pickX);
    luaL_checktype(L, argc, LUA_TTABLE);

    tmpwin = create_nhwindow(NHW_MENU);
    start_menu(tmpwin, MENU_BEHAVE_STANDARD);

    lua_pushnil(L); /* first key */
    while (lua_next(L, argc) != 0) {
        const char *str = "";
        const char *key = "";

        /* key @ index -2, value @ index -1 */
        if (lua_istable(L, -1)) {
            lua_pushliteral(L, "key");
            lua_gettable(L, -2);
            key = lua_tostring(L, -1);
            lua_pop(L, 1);

            lua_pushliteral(L, "text");
            lua_gettable(L, -2);
            str = lua_tostring(L, -1);
            lua_pop(L, 1);

            /* TODO: glyph, attr, accel, group accel (all optional) */
        } else if (lua_isstring(L, -1)) {
            str = luaL_checkstring(L, -1);
            key = luaL_checkstring(L, -2);
        }

        any = cg.zeroany;
        if (*key)
            any.a_char = key[0];
        add_menu(tmpwin, &nul_glyphinfo, &any, 0, 0, ATR_NONE, clr, str,
                 (*defval && *key && defval[0] == key[0])
                     ? MENU_ITEMFLAGS_SELECTED
                     : MENU_ITEMFLAGS_NONE);

        lua_pop(L, 1); /* removes 'value'; keeps 'key' for next iteration */
    }

    end_menu(tmpwin, prompt);
    pick_cnt = select_menu(tmpwin, pick, &picks);
    destroy_nhwindow(tmpwin);

    if (pick_cnt > 0) {
        char buf[2];
        buf[0] = picks[0].item.a_char;

        if (pick == PICK_ONE && pick_cnt > 1 && *defval
            && defval[0] == picks[0].item.a_char)
            buf[0] = picks[1].item.a_char;

        buf[1] = '\0';
        lua_pushstring(L, buf);
        /* TODO: pick any */
    } else {
        char buf[2];
        buf[0] = defval[0];
        buf[1] = '\0';
        lua_pushstring(L, buf);
    }

    return 1;
}

/* text("foo\nbar\nbaz") */
staticfn int
nhl_text(lua_State *L)
{
    int argc = lua_gettop(L);

    if (argc > 0) {
        menu_item *picks = (menu_item *) 0;
        winid tmpwin;

        tmpwin = create_nhwindow(NHW_MENU);
        start_menu(tmpwin, MENU_BEHAVE_STANDARD);

        while (lua_gettop(L) > 0) {
            char *ostr = dupstr(luaL_checkstring(L, 1));
            char *ptr, *str = ostr;
            char *lstr = str + strlen(str) - 1;

            do {
                char *nlp = strchr(str, '\n');

                if (nlp && (nlp - str) <= 76) {
                    ptr = nlp;
                } else {
                    ptr = str + 76;
                    if (ptr > lstr)
                        ptr = lstr;
                }
                while ((ptr > str) && !(*ptr == ' ' || *ptr == '\n'))
                    ptr--;
                *ptr = '\0';
                add_menu_str(tmpwin, str);
                str = ptr + 1;
            } while (*str && str <= lstr);
            lua_pop(L, 1);
            free(ostr);
        }

        end_menu(tmpwin, (char *) 0);
        (void) select_menu(tmpwin, PICK_NONE, &picks);
        destroy_nhwindow(tmpwin);
    }
    return 0;
}

/* makeplural("zorkmid") */
staticfn int
nhl_makeplural(lua_State *L)
{
    int argc = lua_gettop(L);

    if (argc == 1)
        lua_pushstring(L, makeplural(luaL_checkstring(L, 1)));
    else
        nhl_error(L, "Wrong args");

    return 1;
}

/* makesingular("zorkmids") */
staticfn int
nhl_makesingular(lua_State *L)
{
    int argc = lua_gettop(L);

    if (argc == 1)
        lua_pushstring(L, makesingular(luaL_checkstring(L, 1)));
    else
        nhl_error(L, "Wrong args");

    return 1;
}

/* s_suffix("foo") */
staticfn int
nhl_s_suffix(lua_State *L)
{
    int argc = lua_gettop(L);

    if (argc == 1)
        lua_pushstring(L, s_suffix(luaL_checkstring(L, 1)));
    else
        nhl_error(L, "Wrong args");

    return 1;
}

/* ing_suffix("foo") */
staticfn int
nhl_ing_suffix(lua_State *L)
{
    int argc = lua_gettop(L);

    if (argc == 1)
        lua_pushstring(L, ing_suffix(luaL_checkstring(L, 1)));
    else
        nhl_error(L, "Wrong args");

    return 1;
}

/* an("foo") */
staticfn int
nhl_an(lua_State *L)
{
    int argc = lua_gettop(L);

    if (argc == 1)
        lua_pushstring(L, an(luaL_checkstring(L, 1)));
    else
        nhl_error(L, "Wrong args");

    return 1;
}

/* The utf8_*() bindings exist for test/test_utf8.lua.  Offsets are 0-based
   byte offsets, as in C. */

/* was = utf8_text(is_utf8) */
staticfn int
nhl_utf8_text(lua_State *L)
{
    luaL_checktype(L, 1, LUA_TBOOLEAN);
    lua_pushboolean(L, utf8_text((boolean) lua_toboolean(L, 1)));
    return 1;
}

/* cp, nbytes = utf8_decode("str", offset) */
staticfn int
nhl_utf8_decode(lua_State *L)
{
    size_t len;
    const char *str = luaL_checklstring(L, 1, &len);
    lua_Integer off = luaL_checkinteger(L, 2);
    int cp, n;

    luaL_argcheck(L, off >= 0 && (size_t) off <= len, 2, "bad offset");
    n = utf8_decode(str + off, &cp);
    lua_pushinteger(L, cp);
    lua_pushinteger(L, n);
    return 2;
}

/* utf8_width("str"); utf8_width("str", nbytes) */
staticfn int
nhl_utf8_width(lua_State *L)
{
    const char *str = luaL_checkstring(L, 1);
    int argc = lua_gettop(L);

    if (argc == 1) {
        lua_pushinteger(L, utf8_width(str));
    } else if (argc == 2) {
        lua_Integer n = luaL_checkinteger(L, 2);

        lua_pushinteger(L, utf8_nwidth(str, n < 0 ? 0 : (size_t) n));
    } else
        nhl_error(L, "Wrong args");

    return 1;
}

/* utf8_len("str") */
staticfn int
nhl_utf8_len(lua_State *L)
{
    int argc = lua_gettop(L);

    if (argc == 1)
        lua_pushinteger(L, utf8_len(luaL_checkstring(L, 1)));
    else
        nhl_error(L, "Wrong args");

    return 1;
}

/* offset = utf8_cut("str", columns) */
staticfn int
nhl_utf8_cut(lua_State *L)
{
    int argc = lua_gettop(L);

    if (argc == 2) {
        const char *str = luaL_checkstring(L, 1);

        lua_pushinteger(L, (lua_Integer) utf8_cut_cols(str,
                                    (int) luaL_checkinteger(L, 2)));
    } else {
        nhl_error(L, "Wrong args");
    }

    return 1;
}

/* offset = utf8_cutbytes("str", nbytes) */
staticfn int
nhl_utf8_cutbytes(lua_State *L)
{
    int argc = lua_gettop(L);
    lua_Integer n;

    if (argc == 2) {
        const char *str = luaL_checkstring(L, 1);

        n = luaL_checkinteger(L, 2);
        lua_pushinteger(L, (lua_Integer) utf8_cut_bytes(str,
                                            n < 0 ? 0 : (size_t) n));
    } else {
        nhl_error(L, "Wrong args");
    }

    return 1;
}

/* offset = utf8_prev("str", offset) */
staticfn int
nhl_utf8_prev(lua_State *L)
{
    size_t len;
    const char *str = luaL_checklstring(L, 1, &len);
    lua_Integer off = luaL_checkinteger(L, 2);

    luaL_argcheck(L, off >= 0 && (size_t) off <= len, 2, "bad offset");
    lua_pushinteger(L, utf8_prev(str, str + off) - str);
    return 1;
}

/* padded = utf8_pad("str", columns [, bufsize]) */
staticfn int
nhl_utf8_pad(lua_State *L)
{
    char buf[BUFSZ];
    const char *str = luaL_checkstring(L, 1);
    lua_Integer cols = luaL_checkinteger(L, 2);
    lua_Integer siz = luaL_optinteger(L, 3, (lua_Integer) sizeof buf);

    luaL_argcheck(L, siz >= 1 && siz <= (lua_Integer) sizeof buf, 3,
                  "bad buffer size");
    lua_pushstring(L, utf8_padcols(buf, (size_t) siz, str, (int) cols));
    return 1;
}

/* copied = copynchars("str", n) */
staticfn int
nhl_copynchars(lua_State *L)
{
    char buf[BUFSZ];
    const char *str = luaL_checkstring(L, 1);
    lua_Integer n = luaL_checkinteger(L, 2);

    luaL_argcheck(L, n >= 0 && n < (lua_Integer) sizeof buf, 2, "bad count");
    copynchars(buf, str, (int) n);
    lua_pushstring(L, buf);
    return 1;
}

/* rip("name", "killer"): show the tombstone of a hero called "name" who
   was killed by "killer", in a text window, which waits for a key; for
   tests that look at the screen, since dying in a test game is not easy
   (run with #wizloadlua, say) */
staticfn int
nhl_rip(lua_State *L)
{
    const char *name = luaL_checkstring(L, 1),
               *killer = luaL_checkstring(L, 2);
    char savedname[PL_NSIZ];
    struct kinfo savedk = svk.killer;
    winid win;

    /* both arguments read first: a missing one ends the call at once */
    Strcpy(savedname, svp.plname);
    copynchars(svp.plname, name, PL_NSIZ - 1);
    copynchars(svk.killer.name, killer, (int) sizeof svk.killer.name - 1);
    svk.killer.format = KILLED_BY;
    win = create_nhwindow(NHW_TEXT);
    outrip(win, DIED, getnow());
    display_nhwindow(win, TRUE);
    destroy_nhwindow(win);
    svk.killer = savedk;
    Strcpy(svp.plname, savedname);
    return 0;
}

/* gettext("msgid") or gettext("msgid", "context") */
staticfn int
nhl_gettext(lua_State *L)
{
    int argc = lua_gettop(L);

    if (argc == 1)
        lua_pushstring(L, i18n_gettext(luaL_checkstring(L, 1)));
    else if (argc == 2)
        lua_pushstring(L, i18n_pgettext(luaL_checkstring(L, 2),
                                        luaL_checkstring(L, 1)));
    else
        nhl_error(L, "Wrong args");

    return 1;
}

/* ngettext("one thing", "many things", 3) */
staticfn int
nhl_ngettext(lua_State *L)
{
    int argc = lua_gettop(L);

    if (argc == 3)
        lua_pushstring(L, i18n_ngettext(luaL_checkstring(L, 1),
                                        luaL_checkstring(L, 2),
                                        (long) luaL_checkinteger(L, 3)));
    else
        nhl_error(L, "Wrong args");

    return 1;
}

/* the format of nh.i18n_format goes to a printf, so what it expects must be
   exactly what it gets: a Lua string where it reads a char *, a Lua integer
   where it reads an int or a long, and nothing it cannot read (%n, %f, ...);
   raise a Lua error otherwise, before anything is formatted.  The integers
   all go as one type, so a format that reads both an int and a long is
   refused too.  Returns TRUE if they go as long */
staticfn boolean
nhl_i18n_check_args(lua_State *L, int fmtidx, const char *fmt)
{
    char types[3];
    int i, kinds = 0, n = lua_gettop(L) - fmtidx;

    if (i18n_fmt_types(fmt, types, 3) != n)
        nhl_error(L, "Bad format or wrong number of args");
    for (i = 0; i < n; ++i) {
        boolean lng = (types[i] == 'l' || types[i] == 'L'),
                integer = (lng || types[i] == 'i' || types[i] == 'u');

        if (types[i] == 's' ? (lua_type(L, fmtidx + 1 + i) != LUA_TSTRING
                               && lua_type(L, fmtidx + 1 + i) != LUA_TTABLE)
            : (!integer || !lua_isinteger(L, fmtidx + 1 + i)))
            nhl_error(L, "Arg does not match the format");
        if (integer)
            kinds |= lng ? 2 : 1;
    }
    if (kinds == 3)
        nhl_error(L, "Format reads both an int and a long");
    return (kinds == 2);
}

/* language() returns the current language code, "" for none, nil if the
   game was built without languages; language("it") loads that language
   first; the second result is the number of catalog entries that could not
   be used, the third the start of the msgid of the first of them */
staticfn int
nhl_language(lua_State *L)
{
#ifdef I18N
    int argc = lua_gettop(L);
    const char *bad;

    if (argc > 1)
        nhl_error(L, "Wrong args");
    if (argc == 1) {
        (void) i18n_choose_language(luaL_checkstring(L, 1));
        (void) i18n_set_language(luaL_checkstring(L, 1));
    }
    lua_pushstring(L, i18n_language());
    lua_pushinteger(L, i18n_skipped(&bad));
    lua_pushstring(L, bad);

    return 3;
#else
    lua_pushnil(L);
    return 1;
#endif
}

/* i18n_charset() returns the name of the character set translations are
   converted to when they are read, the port's own if nobody changed it;
   i18n_charset("cp437") sets it first; i18n_charset("cp437", "text") also
   returns the text, UTF-8, converted.  A language that is in use already
   has to be loaded again.  For test/test_i18n.lua */
staticfn int
nhl_i18n_charset(lua_State *L)
{
    static const char *const sets[] = { "utf8", "latin1", "cp437",
                                        "atarist", "macroman", NULL };
    static const int setval[] = { I18N_UTF8, I18N_LATIN1, I18N_CP437,
                                  I18N_ATARIST, I18N_MACROMAN };
    int i, argc = lua_gettop(L);
    char *buf;

    if (argc > 2)
        nhl_error(L, "Wrong args");
    if (argc > 0)
        i18n_set_charset(setval[luaL_checkoption(L, 1, NULL, sets)]);
    for (i = 0; setval[i] != i18n_port_charset(); ++i)
        ;
    lua_pushstring(L, sets[i]);
    if (argc < 2)
        return 1;
    buf = dupstr(luaL_checkstring(L, 2));
    lua_pushstring(L, i18n_recode(buf));
    free((genericptr_t) buf);
    return 2;
}

/* datafile("help") returns the file name display_file() would open for
   that data file in the current language: "help.it", or "help" */
staticfn int
nhl_datafile(lua_State *L)
{
    char buf[BUFSZ];

    lua_pushstring(L, i18n_datafile(luaL_checkstring(L, 1), buf, sizeof buf));
    return 1;
}

/* Test hook for test/test_rumors.lua: randtext("rumor", truth) is a rumor
   (1 true, -1 false, 0 either), randtext("oracle", special) a consultation
   text with newlines between its lines, and "engrave", "epitaph" and
   "bogusmon" an entry of that file; each from the file of the language */
staticfn int
nhl_randtext(lua_State *L)
{
    static const char *const kinds[] = { "rumor", "oracle", "engrave",
                                         "epitaph", "bogusmon", NULL };
    char buf[BUFSZ * 4];
    int which = luaL_checkoption(L, 1, NULL, kinds);

    buf[0] = '\0';
    switch (which) {
    case 0:
        gt.true_rumor_size = 0L; /* offsets belong to the file read */
        (void) getrumor((int) luaL_optinteger(L, 2, 0), buf, TRUE);
        break;
    case 1:
        (void) oracle_text(lua_toboolean(L, 2), buf, sizeof buf);
        break;
    case 2:
        (void) get_rnd_text(ENGRAVEFILE, buf, rn2, MD_PAD_RUMORS);
        break;
    case 3:
        (void) get_rnd_text(EPITAPHFILE, buf, rn2, MD_PAD_RUMORS);
        break;
    default:
        (void) get_rnd_text(BOGUSMONFILE, buf, rn2, MD_PAD_BOGONS);
        break;
    }
    lua_pushstring(L, buf);
    return 1;
}

/* Test hook for test/test_rumors.lua: wipeout_text("text", cnt, seed) is
   the text as wipeout_text() rubs out cnt characters of it, the seed as
   it takes (0 for random) */
staticfn int
nhl_wipeout_text(lua_State *L)
{
    char buf[BUFSZ];

    Snprintf(buf, sizeof buf, "%s", luaL_checkstring(L, 1));
    wipeout_text(buf, (int) luaL_checkinteger(L, 2),
                 (unsigned) luaL_checkinteger(L, 3));
    lua_pushstring(L, buf);
    return 1;
}

/* Test hook for test/test_rumors.lua: oraclelist(op) acts on the Oracle's
   list of used records: "reset", "load" (read it from the oracles file in
   use), "use" (use up one record), "stale" (are the offsets of another
   file? 1 or 0), "check" (start afresh if so); returns the records left */
staticfn int
nhl_oraclelist(lua_State *L)
{
    static const char *const ops[] = { "reset", "load", "use", "stale",
                                       "check", NULL };

    lua_pushinteger(L, oracle_list_op(ops[luaL_checkoption(L, 1, NULL, ops)]));
    return 1;
}

/* Test hook for test/test_i18n.lua: format through i18n_vsnprintf(); Lua
   strings are passed as char *, integers as int, at most three of them.
   The first of these returns the text; the second takes a buffer size
   first and also returns the length the text would have had. */
staticfn int
nhl_i18n_format_common(lua_State *L, int fmtidx, size_t siz,
                       int (*snp)(char *, size_t, const char *, ...))
{
    char buf[BUFSZ * 10];
    const char *fmt = luaL_checkstring(L, fmtidx), *sv[3] = { 0, 0, 0 };
    int iv[3] = { 0, 0, 0 };
    long lv[3] = { 0L, 0L, 0L };
    int i, mask = 0, ret = 0, n = lua_gettop(L) - fmtidx;
    boolean lng;

    lng = nhl_i18n_check_args(L, fmtidx, fmt);
    if (n > 3)
        nhl_error(L, "Wrong args");
    for (i = 0; i < n; ++i) {
        if (lua_type(L, fmtidx + 1 + i) == LUA_TSTRING) {
            mask |= 1 << i;
            sv[i] = lua_tostring(L, fmtidx + 1 + i);
        } else if (lua_type(L, fmtidx + 1 + i) == LUA_TTABLE) {
            /* { "text", "english" }, for the log file */
            mask |= 1 << i;
            lua_rawgeti(L, fmtidx + 1 + i, 1);
            lua_rawgeti(L, fmtidx + 1 + i, 2);
            luaL_checktype(L, -2, LUA_TSTRING);
            luaL_checktype(L, -1, LUA_TSTRING);
            sv[i] = i18n_logname(lua_tostring(L, -2), lua_tostring(L, -1));
            lua_pop(L, 2); /* the table still has them */
        } else {
            lv[i] = (long) luaL_checkinteger(L, fmtidx + 1 + i);
            iv[i] = (int) lv[i];
        }
    }
    if (siz > sizeof buf)
        siz = sizeof buf;
    buf[0] = '\0';
    switch (n) {
    case 0:
        ret = snp(buf, siz, fmt);
        break;
    case 1:
        ret = (mask & 1) ? snp(buf, siz, fmt, sv[0])
              : lng ? snp(buf, siz, fmt, lv[0])
              : snp(buf, siz, fmt, iv[0]);
        break;
    case 2:
        switch (mask) {
        case 0:
            ret = lng ? snp(buf, siz, fmt, lv[0], lv[1])
                      : snp(buf, siz, fmt, iv[0], iv[1]);
            break;
        case 1:
            ret = lng ? snp(buf, siz, fmt, sv[0], lv[1])
                      : snp(buf, siz, fmt, sv[0], iv[1]);
            break;
        case 2:
            ret = lng ? snp(buf, siz, fmt, lv[0], sv[1])
                      : snp(buf, siz, fmt, iv[0], sv[1]);
            break;
        default:
            ret = snp(buf, siz, fmt, sv[0], sv[1]);
            break;
        }
        break;
    default:
        switch (mask) {
        case 0:
            ret = lng ? snp(buf, siz, fmt, lv[0], lv[1], lv[2])
                      : snp(buf, siz, fmt, iv[0], iv[1], iv[2]);
            break;
        case 1:
            ret = lng ? snp(buf, siz, fmt, sv[0], lv[1], lv[2])
                      : snp(buf, siz, fmt, sv[0], iv[1], iv[2]);
            break;
        case 2:
            ret = lng ? snp(buf, siz, fmt, lv[0], sv[1], lv[2])
                      : snp(buf, siz, fmt, iv[0], sv[1], iv[2]);
            break;
        case 3:
            ret = lng ? snp(buf, siz, fmt, sv[0], sv[1], lv[2])
                      : snp(buf, siz, fmt, sv[0], sv[1], iv[2]);
            break;
        case 4:
            ret = lng ? snp(buf, siz, fmt, lv[0], lv[1], sv[2])
                      : snp(buf, siz, fmt, iv[0], iv[1], sv[2]);
            break;
        case 5:
            ret = lng ? snp(buf, siz, fmt, sv[0], lv[1], sv[2])
                      : snp(buf, siz, fmt, sv[0], iv[1], sv[2]);
            break;
        case 6:
            ret = lng ? snp(buf, siz, fmt, lv[0], sv[1], sv[2])
                      : snp(buf, siz, fmt, iv[0], sv[1], sv[2]);
            break;
        default:
            ret = snp(buf, siz, fmt, sv[0], sv[1], sv[2]);
            break;
        }
        break;
    }
    lua_pushstring(L, buf);
    lua_pushinteger(L, ret);
    return 2;
}

/* i18n_format("fmt %s %d", "str", 5) */
staticfn int
nhl_i18n_format(lua_State *L)
{
    (void) nhl_i18n_format_common(L, 1, (size_t) BUFSZ * 10,
                                  i18n_snprintf);
    lua_pop(L, 1); /* leave just the text */
    return 1;
}

/* i18n_format_n(8, "fmt %s %d", "str", 5) */
staticfn int
nhl_i18n_format_n(lua_State *L)
{
    return nhl_i18n_format_common(L, 2, (size_t) luaL_checkinteger(L, 1),
                                  i18n_snprintf);
}

/* i18n_format_fit(8, "fmt %s %d", "str", 5): i18n_snprintf_fit() */
staticfn int
nhl_i18n_format_fit(lua_State *L)
{
    return nhl_i18n_format_common(L, 2, (size_t) luaL_checkinteger(L, 1),
                                  i18n_snprintf_fit);
}

#ifdef LIVELOG
staticfn int
nhl_snprintf_log(char *buf, size_t siz, const char *fmt, ...)
{
    va_list the_args;
    int ret;

    va_start(the_args, fmt);
    ret = i18n_vsnprintf_eng(buf, siz, fmt, the_args);
    va_end(the_args);
    return ret;
}
#endif

/* i18n_format_log("fmt %s %d", "str", 5): the English line livelog_printf()
   writes to the log file; nil in a game that has none */
staticfn int
nhl_i18n_format_log(lua_State *L)
{
#ifdef LIVELOG
    (void) nhl_i18n_format_common(L, 1, (size_t) BUFSZ * 10,
                                  nhl_snprintf_log);
    lua_pop(L, 1); /* leave just the text */
#else
    lua_pushnil(L);
#endif
    return 1;
}

/* Test hook for test/test_lang_it.lua: the events so far as #chronicle
   shows them, oldest first; an empty table in a game without them */
staticfn int
nhl_chronicle(lua_State *L)
{
#ifdef CHRONICLE
    struct gamelog_line *event;
    int i = 0;
#endif

    lua_newtable(L);
#ifdef CHRONICLE
    for (event = gg.gamelog; event; event = event->next) {
        lua_pushstring(L, event->text);
        lua_rawseti(L, -2, ++i);
    }
#endif
    return 1;
}

/* Test hook for test/test_grammar.lua: register a noun phrase as the code
   that produces names does, i18n_note(text, gender, number, artlen), where
   gender is an index into the catalog's genders, number 0 or 1, and
   artlen the bytes of the phrase's own article, space included, and
   an optional true fifth argument says it takes no article */
staticfn int
nhl_i18n_note(lua_State *L)
{
    struct i18n_noun m;

    m.gender = (int) luaL_checkinteger(L, 2);
    m.number = (int) luaL_checkinteger(L, 3);
    m.artlen = (int) luaL_checkinteger(L, 4);
    m.fixed = lua_toboolean(L, 5) ? 1 : 0;
    i18n_note(luaL_checkstring(L, 1), &m);
    return 0;
}

/* Test hook for test/test_grammar.lua: i18n_female(bool) sets the gender of
   the hero, which selects among the forms of a hero selector, and returns
   the one it replaced; the test must put it back */
staticfn int
nhl_i18n_female(lua_State *L)
{
    boolean was = flags.female ? TRUE : FALSE;

    flags.female = lua_toboolean(L, 1) ? TRUE : FALSE;
    lua_pushboolean(L, was);
    return 1;
}

/* Test hooks for test/test_status.lua.
   status_field("hunger", "Hungry  ") returns the format and the text a
   window port gets for that field when its English value is the second
   argument (the hero's own gender and the language apply), and the color
   of the field's hilite rule as of the last status_refresh(), -1 for none;
   status_cond("Blind", 1) is the name of that condition at shrink level
   0..2; status_refresh([hs]) makes the core evaluate every status field
   now, after putting hunger state hs (SATIATED..STARVED of hack.h) in
   u.uhs, and returns the state it replaced (the test must put it back) */
staticfn int
nhl_status_field(lua_State *L)
{
    const char *name = luaL_checkstring(L, 1), *fmt;
    char buf[BUFSZ];
    int fld, color;

    if (!status_test_field(name, &fld, &fmt, &color))
        nhl_error(L, "Unknown status field");
    lua_pushstring(L, fmt);
    lua_pushstring(L, status_shown(fld, luaL_optstring(L, 2, ""), buf,
                                   sizeof buf));
    lua_pushinteger(L, color);
    return 3;
}

staticfn int
nhl_status_cond(lua_State *L)
{
    const char *name = luaL_checkstring(L, 1);
    int lvl = (int) luaL_checkinteger(L, 2), i;

    if (lvl < 0 || lvl > 2)
        nhl_error(L, "Wrong args");
    for (i = 0; i < CONDITION_COUNT; ++i)
        if (!strcmp(name, conditions[i].text[0])) {
            lua_pushstring(L, cond_text(i, lvl));
            return 1;
        }
    nhl_error(L, "Unknown condition");
    return 0;
}

staticfn int
nhl_status_refresh(lua_State *L)
{
    int was = (int) u.uhs;

    if (lua_gettop(L) > 0) {
        lua_Integer hs = luaL_checkinteger(L, 1);

        if (hs < SATIATED || hs > STARVED)
            nhl_error(L, "Wrong args");
        u.uhs = (unsigned) hs;
    }
    gu.update_all = TRUE;
    bot();
    lua_pushinteger(L, was);
    return 1;
}

/* Test hook for test/test_grammar.lua: i18n_english("phrase") is the English
   name of the noun of a remembered phrase, or nil */
staticfn int
nhl_i18n_english(lua_State *L)
{
    char buf[BUFSZ];

    if (i18n_english(luaL_checkstring(L, 1), buf, sizeof buf))
        lua_pushstring(L, buf);
    else
        lua_pushnil(L);
    return 1;
}

/* Test hook for test/test_articles.lua: i18n_owned("Izchak's ", false,
   "pugnale glows") puts the owner shk_your() would name in front of a
   phrase; returns the result and 1, 0 or -1 as i18n_owned() does */
staticfn int
nhl_i18n_owned(lua_State *L)
{
    char buf[BUFSZ];
    int r;

    buf[0] = '\0';
    r = i18n_owned(luaL_checkstring(L, 1), lua_toboolean(L, 2) ? TRUE : FALSE,
                   luaL_checkstring(L, 3), buf, sizeof buf);
    lua_pushstring(L, buf);
    lua_pushinteger(L, r);
    return 2;
}

/* boolean field 'key' of the options table at stack index 2, if any */
staticfn boolean
nhl_monopt(lua_State *L, boolean has_opts, const char *key)
{
    boolean res;

    if (!has_opts)
        return FALSE;
    lua_getfield(L, 2, key);
    res = lua_toboolean(L, -1) ? TRUE : FALSE;
    lua_pop(L, 1);
    return res;
}

/* Test hook for test/test_monnames.lua: make a monster next to the hero,
   as the options table describes it, and return a table of what the name
   functions say about it.  monnames("kitten", { tame = true, name = "Tom",
   invisible = true, seeinv = true, saddle = true, female = true, blind =
   true, peaceful = true, shk = "Izchak", priest = true, hallu = true,
   adj = "poor", only = "m_monnam" }); with only, the table has just that
   one function's result, so it is the newest in the registry */
staticfn int
nhl_monnames(lua_State *L)
{
    static const struct {
        const char *key;
        char *(*f)(struct monst *);
    } fns[] = {
        { "mon_nam", mon_nam }, { "Monnam", Monnam },
        { "noit_mon_nam", noit_mon_nam }, { "noit_Monnam", noit_Monnam },
        { "some_mon_nam", some_mon_nam }, { "Some_Monnam", Some_Monnam },
        { "a_monnam", a_monnam }, { "Amonnam", Amonnam },
        { "y_monnam", y_monnam }, { "YMonnam", YMonnam },
        { "m_monnam", m_monnam }, { "l_monnam", l_monnam },
        { "noit_or_your_mon_nam", noit_or_your_mon_nam },
        { "noit_or_your_Monnam", noit_or_your_Monnam },
        { 0, 0 }
    };
    static const int arts[] = { ARTICLE_NONE, ARTICLE_THE, ARTICLE_A,
                                ARTICLE_YOUR };
    static const char *const artkeys[] = { "noname_none", "noname_the",
                                           "noname_a", "noname_your" };
    const char *name = luaL_checkstring(L, 1), *adj = "poor",
               *only = (const char *) 0;
    boolean has_opts = lua_istable(L, 2);
    struct monst *mtmp;
    char buf[BUFSZ];
    long save_blind = HBlinded, save_hallu = HHallucination,
         save_seeinv = HSee_invisible;
    int mndx, i, gender = NEUTRAL;

    mndx = name_to_mon(name, &gender);
    if (!ismnum(mndx))
        nhl_error(L, "monnames: unknown monster");
    mtmp = makemon(&mons[mndx], u.ux, u.uy,
                   MM_NOMSG | MM_NOCOUNTBIRTH | NO_MINVENT | MM_NOWAIT);
    if (!mtmp)
        nhl_error(L, "monnames: cannot make the monster");
    mtmp->mtame = nhl_monopt(L, has_opts, "tame") ? 10 : 0;
    mtmp->mpeaceful = nhl_monopt(L, has_opts, "peaceful") ? 1 : 0;
    mtmp->minvis = nhl_monopt(L, has_opts, "invisible") ? 1 : 0;
    /* set for every type, so that the names are the same in every game */
    mtmp->female = nhl_monopt(L, has_opts, "female") ? 1 : 0;
    if (nhl_monopt(L, has_opts, "saddle"))
        mtmp->misc_worn_check |= W_SADDLE;
    if (nhl_monopt(L, has_opts, "priest")) {
        if (mtmp->isminion) { /* random renegade or not */
            mtmp->isminion = 0;
            free_emin(mtmp);
        }
        newepri(mtmp);
        mtmp->ispriest = 1;
        EPRI(mtmp)->shralign = A_NEUTRAL;
    }
    if (has_opts) {
        lua_getfield(L, 2, "shk");
        if (lua_isstring(L, -1)) {
            neweshk(mtmp);
            mtmp->isshk = 1;
            Snprintf(ESHK(mtmp)->shknam, sizeof ESHK(mtmp)->shknam, "%s",
                     lua_tostring(L, -1));
        }
        lua_pop(L, 1);
        lua_getfield(L, 2, "name");
        if (lua_isstring(L, -1))
            christen_monst(mtmp, lua_tostring(L, -1));
        lua_pop(L, 1);
        /* kept after the pop: only a string the table holds will do */
        lua_getfield(L, 2, "adj");
        if (lua_type(L, -1) == LUA_TSTRING)
            adj = lua_tostring(L, -1);
        lua_pop(L, 1);
        lua_getfield(L, 2, "only");
        if (lua_type(L, -1) == LUA_TSTRING)
            only = lua_tostring(L, -1);
        lua_pop(L, 1);
    }
    /* the hero is changed only while the names are made */
    if (nhl_monopt(L, has_opts, "blind"))
        HBlinded = 1L;
    if (nhl_monopt(L, has_opts, "hallu"))
        HHallucination = 1L;
    if (nhl_monopt(L, has_opts, "seeinv"))
        HSee_invisible |= FROMOUTSIDE;
    if (HBlinded != save_blind) {
        gv.vision_full_recalc = 1;
        vision_recalc(0);
    }
    lua_newtable(L);
    for (i = 0; fns[i].key; ++i) {
        if (only && strcmp(only, fns[i].key))
            continue;
        lua_pushstring(L, (*fns[i].f)(mtmp));
        lua_setfield(L, -2, fns[i].key);
    }
    if (!only) {
        for (i = 0; i < 4; ++i) {
            lua_pushstring(L, noname_monnam(mtmp, arts[i]));
            lua_setfield(L, -2, artkeys[i]);
        }
        lua_pushstring(L, Adjmonnam(mtmp, adj));
        lua_setfield(L, -2, "Adjmonnam");
        lua_pushstring(L, mon_nam_too(mtmp, mtmp));
        lua_setfield(L, -2, "mon_nam_too_self");
        lua_pushstring(L, distant_monnam(mtmp, ARTICLE_THE, buf));
        lua_setfield(L, -2, "distant_monnam");
        lua_pushstring(L, mon_pmname(mtmp));
        lua_setfield(L, -2, "pmname");
    }
    HBlinded = save_blind;
    HHallucination = save_hallu;
    HSee_invisible = save_seeinv;
    gv.vision_full_recalc = 1;
    vision_recalc(0);
    if (mtmp->isshk) {
        mtmp->isshk = 0;
        free_eshk(mtmp);
    }
    if (mtmp->ispriest) {
        mtmp->ispriest = 0;
        free_epri(mtmp);
    }
    mongone(mtmp);
    return 1;
}

/* Test hook for test/test_words.lua: i18n_term("body", "hand", 1), the
   language's word for an English one, or the English word itself */
staticfn int
nhl_i18n_term(lua_State *L)
{
    lua_pushstring(L, i18n_term(luaL_checkstring(L, 1), luaL_checkstring(L, 2),
                                (long) luaL_optinteger(L, 3, 1L)));
    return 1;
}

/* Test hook for test/test_roles.lua: the words of the role tables as they
   are shown, with the indexes the C tables use (roles[], races[],
   genders[], aligns[]):
     rolewords("role", i, female), ("race", i, what, female) with what 0 the
     noun, 1 the adjective, 2 the collective, ("gender", i), ("align", i),
     ("rank", role, level, female) and ("urole", female), ("urace", what) for
     the hero's own */
staticfn int
nhl_rolewords(lua_State *L)
{
    const char *what = luaL_checkstring(L, 1), *res = "";
    boolean female;
    int i = lua_isboolean(L, 2) ? 0 : (int) luaL_optinteger(L, 2, 0);

    if (!strcmp(what, "role")) {
        female = lua_toboolean(L, 3);
        res = role_shown(i, female);
    } else if (!strcmp(what, "race")) {
        res = race_shown(i, (int) luaL_optinteger(L, 3, 0),
                         lua_toboolean(L, 4));
    } else if (!strcmp(what, "gender")) {
        res = gender_shown(i);
    } else if (!strcmp(what, "align")) {
        res = alignidx_shown(i);
    } else if (!strcmp(what, "rank")) {
        if (!validrole(i))
            nhl_error(L, "rolewords: bad role");
        female = lua_toboolean(L, 4);
        res = rank_shown(rank_of((int) luaL_checkinteger(L, 3),
                                 roles[i].mnum, female), female);
    } else if (!strcmp(what, "urole")) {
        res = urole_shown(lua_toboolean(L, 2));
    } else if (!strcmp(what, "urace")) {
        res = urace_shown(i, lua_toboolean(L, 3));
    } else {
        nhl_error(L, "rolewords: unknown kind");
    }
    lua_pushstring(L, res);
    return 1;
}

/* Test hook: plsel("header", name, role, race, gend, algn) is the line
   that heads the role selection menus, plsel("prompt", role, race, gend,
   algn) the question "Shall I pick ... for you?" (indexes as in C, -1
   for none) */
staticfn int
nhl_plsel(lua_State *L)
{
    char buf[BUFSZ];
    const char *what = luaL_checkstring(L, 1);

    if (!strcmp(what, "header")) {
        (void) plsel_header(buf, sizeof buf, luaL_checkstring(L, 2),
                            (int) luaL_checkinteger(L, 3),
                            (int) luaL_checkinteger(L, 4),
                            (int) luaL_checkinteger(L, 5),
                            (int) luaL_checkinteger(L, 6));
    } else if (!strcmp(what, "prompt")) {
        (void) build_plselection_prompt(buf, QBUFSZ,
                                        (int) luaL_checkinteger(L, 2),
                                        (int) luaL_checkinteger(L, 3),
                                        (int) luaL_checkinteger(L, 4),
                                        (int) luaL_checkinteger(L, 5));
    } else {
        nhl_error(L, "plsel: unknown kind");
        return 0;
    }
    lua_pushstring(L, buf);
    return 1;
}

/* Test hook: the message welcome() shows, for a new game or a restored one */
staticfn int
nhl_welcome_text(lua_State *L)
{
    char buf[BUFSZ];

    lua_pushstring(L, welcome_text(buf, sizeof buf,
                                   (boolean) lua_toboolean(L, 1)));
    return 1;
}

/* Test hook: the farewell at the end of the game, "Goodbye Wiz the
   Valkyrie...", for a death or, with the number of ASCENDED, a win */
staticfn int
nhl_goodbye_text(lua_State *L)
{
    char buf[BUFSZ];

    lua_pushstring(L, goodbye_text(buf, sizeof buf,
                                   (int) luaL_optinteger(L, 1, DIED)));
    return 1;
}

/* Test hook for test/test_words.lua: bodyparts("kitten") is a table of
   what mbodypart() says for each of the 19 parts of that kind of monster;
   with no argument, what body_part() says for the hero */
staticfn int
nhl_bodyparts(lua_State *L)
{
    struct monst fake;
    int i, mndx, gender = NEUTRAL;
    const char *name = lua_isnoneornil(L, 1) ? (const char *) 0
                                             : luaL_checkstring(L, 1);

    if (name) {
        mndx = name_to_mon(name, &gender);
        if (!ismnum(mndx))
            nhl_error(L, "bodyparts: unknown monster");
        fake = cg.zeromonst;
        fake.data = &mons[mndx];
    }
    lua_newtable(L);
    for (i = ARM; i <= STOMACH; ++i) {
        lua_pushstring(L, name ? mbodypart(&fake, i) : body_part(i));
        lua_rawseti(L, -2, i + 1);
    }
    return 1;
}

/* the hero is hallucinating, as the flag says, until put back; callers
   check their arguments first, as a Lua error would leave the flag set */
staticfn long
nhl_hallu_on(boolean on)
{
    long save = HHallucination;

    if (on)
        HHallucination = 1L;
    return save;
}

/* Test hook for test/test_words.lua: hcolor("blue" or nil, hallucinating) */
staticfn int
nhl_hcolor(lua_State *L)
{
    const char *color = lua_isnoneornil(L, 1) ? (const char *) 0
                                              : luaL_checkstring(L, 1);
    long save = nhl_hallu_on(lua_toboolean(L, 2));

    lua_pushstring(L, hcolor(color));
    HHallucination = save;
    return 1;
}

/* Test hook for test/test_lang_it.lua: flash_name(type, hallucinating) */
staticfn int
nhl_flash_name(lua_State *L)
{
    int typ = (int) luaL_checkinteger(L, 1);
    long save;

    if (typ < 0 || typ > 29) /* wand, spell or breath of the hero */
        return luaL_error(L, "flash_name: no such type");
    save = nhl_hallu_on(lua_toboolean(L, 2));
    lua_pushstring(L, flash_name(typ));
    HHallucination = save;
    return 1;
}

/* Test hook for test/test_words.lua: rndcolor(hallucinating) */
staticfn int
nhl_rndcolor(lua_State *L)
{
    long save = nhl_hallu_on(lua_toboolean(L, 1));

    lua_pushstring(L, rndcolor());
    HHallucination = save;
    return 1;
}

/* Test hook for test/test_words.lua: hliquid("water" or nil, hallucinating) */
staticfn int
nhl_hliquid(lua_State *L)
{
    const char *liquid = lua_isnoneornil(L, 1) ? (const char *) 0
                                               : luaL_checkstring(L, 1);
    long save = nhl_hallu_on(lua_toboolean(L, 2));

    lua_pushstring(L, hliquid(liquid));
    HHallucination = save;
    return 1;
}

/* Test hook for test/test_words.lua: currency(amount, hallucinating) */
staticfn int
nhl_currency(lua_State *L)
{
    long amount = (long) luaL_checkinteger(L, 1),
         save = nhl_hallu_on(lua_toboolean(L, 2));

    lua_pushstring(L, currency(amount));
    HHallucination = save;
    return 1;
}

/* Test hook for test/test_words.lua: terrain("pool", hallucinating) is a
   table {surface, ceiling, water} of what surface(), ceiling() and
   waterbody_name() say for a spot next to the hero (not stairs) when it is
   that terrain (restored afterwards) */
staticfn int
nhl_terrain(lua_State *L)
{
    static const struct {
        const char *name;
        int typ;
    } types[] = {
        { "room", ROOM }, { "corr", CORR }, { "pool", POOL },
        { "moat", MOAT }, { "lava", LAVAPOOL }, { "ice", ICE },
        { "altar", ALTAR }, { "grave", GRAVE }, { "fountain", FOUNTAIN },
        { "wall", VWALL }, { "door", DOOR }, { "air", AIR },
        { "cloud", CLOUD }, { "bridge", DRAWBRIDGE_DOWN }, { "stone", STONE },
        { "waterwall", WATER }, { "lavawall", LAVAWALL }, { 0, 0 }
    };
    const char *name = luaL_checkstring(L, 1);
    long save;
    schar save_typ;
    coordxy x = u.ux, y = u.uy;
    int i, dx;

    for (i = 0; types[i].name; ++i)
        if (!strcmp(types[i].name, name))
            break;
    if (!types[i].name)
        nhl_error(L, "terrain: unknown type");
    save = nhl_hallu_on(lua_toboolean(L, 2));
    for (dx = -1; dx <= 1; dx += 2)
        if (isok(u.ux + dx, u.uy) && !On_stairs(u.ux + dx, u.uy)) {
            x = u.ux + dx;
            break;
        }
    save_typ = levl[x][y].typ;
    levl[x][y].typ = (schar) types[i].typ;
    lua_newtable(L);
    lua_pushstring(L, surface(x, y));
    lua_setfield(L, -2, "surface");
    lua_pushstring(L, ceiling(x, y));
    lua_setfield(L, -2, "ceiling");
    lua_pushstring(L, waterbody_name(x, y));
    lua_setfield(L, -2, "water");
    levl[x][y].typ = save_typ;
    HHallucination = save;
    return 1;
}

/* Test hook for test/test_words.lua: trapnames(override, hallucinating) is
   a table of trapname() for every trap type */
staticfn int
nhl_trapnames(lua_State *L)
{
    long save = nhl_hallu_on(lua_toboolean(L, 2));
    int t;

    lua_newtable(L);
    for (t = NO_TRAP + 1; t < TRAPNUM; ++t) {
        lua_pushstring(L, trapname(t, lua_toboolean(L, 1) ? TRUE : FALSE));
        lua_rawseti(L, -2, t);
    }
    HHallucination = save;
    return 1;
}

/* Test hook for test/test_features.lua: features() is a table of what
   cmap_name() says for each map symbol from S_stone to S_water, indexed
   from 1 */
staticfn int
nhl_features(lua_State *L)
{
    int i;

    lua_newtable(L);
    for (i = S_stone; i <= S_water; ++i) {
        lua_pushstring(L, cmap_name(i));
        lua_rawseti(L, -2, i + 1);
    }
    return 1;
}

/* Test hook for test/test_features.lua: dfeature() is what look_here()
   would say the feature under the hero is, as dfeature_at() gives it in
   English and as dfeature_name() gives it in the language, or nothing */
staticfn int
nhl_dfeature(lua_State *L)
{
    char buf[BUFSZ];
    const char *eng = dfeature_at(u.ux, u.uy, buf);

    if (!eng) {
        lua_pushnil(L);
        return 1;
    }
    lua_pushstring(L, eng);
    lua_pushstring(L, dfeature_name(u.ux, u.uy, buf));
    return 2;
}

/* Test hook for test/test_features.lua and test_farlook.lua:
   farlook(x, y) shows the spot as the hero sees it and is what ';' says
   about it, without the symbol in front, and then what the autodescribe
   line says */
staticfn int
nhl_farlook(lua_State *L)
{
    coord cc;
    char buf[BUFSZ], dec[BUFSZ];
    const char *first = "";
    int found;

    cc.x = (coordxy) luaL_checkinteger(L, 1);
    cc.y = (coordxy) luaL_checkinteger(L, 2);
    if (!isok(cc.x, cc.y))
        nhl_error(L, "farlook: not a map location");
    /* show the spot as the hero sees it now, whatever Lua did to it */
    gv.vision_full_recalc = 1;
    vision_recalc(0);
    newsym(cc.x, cc.y);
    buf[0] = '\0';
    found = do_screen_description(cc, TRUE, 0, buf, &first,
                                  (struct permonst **) 0);
    (void) decode_mixed(dec, buf);
    /* decode_mixed() leaves the symbol and the eight spaces after it */
    lua_pushstring(L, (found && strlen(dec) > 9) ? dec + 9 : "");
    lua_pushstring(L, found ? first : "");
    return 2;
}

/* pop the value on top of the stack as a boolean */
staticfn boolean
nhl_popbool(lua_State *L)
{
    boolean res = lua_toboolean(L, -1) ? TRUE : FALSE;

    lua_pop(L, 1);
    return res;
}

/* Test hook for test/test_farlook.lua: setmon(x, y, { tame = true,
   leashed = true, trapped = true, holds = true, free = true }) changes the
   monster at that spot as the options say; true if there is one.  'tame'
   tames it as taming magic does; 'leashed' and 'holds' make states the
   game makes otherwise (no leash object, a holder that need not be next
   to the hero), so a test undoes them with 'free' before a turn passes;
   'free' also takes it out of a trap */
staticfn int
nhl_setmon(lua_State *L)
{
    coordxy x = (coordxy) luaL_checkinteger(L, 1),
            y = (coordxy) luaL_checkinteger(L, 2);
    struct monst *mtmp = isok(x, y) ? m_at(x, y) : (struct monst *) 0;
    boolean has_opts = lua_istable(L, 3);

#define NHL_SETOPT(key) \
    (has_opts && (lua_getfield(L, 3, key), nhl_popbool(L)))

    if (!mtmp) {
        lua_pushboolean(L, 0);
        return 1;
    }
    if (NHL_SETOPT("tame"))
        (void) tamedog(mtmp, (struct obj *) 0, FALSE);
    if (NHL_SETOPT("leashed"))
        mtmp->mleashed = 1;
    if (NHL_SETOPT("trapped"))
        mtmp->mtrapped = 1;
    if (NHL_SETOPT("holds"))
        u.ustuck = mtmp; /* not set_ustuck(): it may be far away */
    if (NHL_SETOPT("free")) {
        mtmp->mleashed = 0;
        mtmp->mtrapped = 0;
        if (u.ustuck == mtmp)
            set_ustuck((struct monst *) 0);
    }
#undef NHL_SETOPT
    lua_pushboolean(L, 1);
    return 1;
}

extern const struct shclass shtypes[]; /* defined in shknam.c */

/* Test hook for test/test_shops.lua: shoptypes() is a table of the shop
   type names the game shows, indexed from 1 in the order of shtypes[] */
staticfn int
nhl_shoptypes(lua_State *L)
{
    int i;

    lua_newtable(L);
    for (i = 0; shtypes[i].name; ++i) {
        lua_pushstring(L, shtypename(i));
        lua_rawseti(L, -2, i + 1);
    }
    return 1;
}

/* Test hook for test/test_shops.lua: shop("enter" or "chat" [, opts]) makes
   the shopkeeper of the shop the hero stands in do what u_entered_shop()
   or shk_chat() do, in the state opts gives (booleans deaf, invis, angry,
   following; numbers visitct, surcharge, robbed, credit, debit; string
   customer), and
   returns the messages that came out joined by newlines, the
   shopkeeper's name as shkname() gives it, whether the shopkeeper is
   female and the hero's name.  The hero's and shopkeeper's state is put
   back. */
staticfn int
nhl_shop(lua_State *L)
{
    static const char *const whats[] = { "enter", "chat", "price", 0 };
    int what = luaL_checkoption(L, 1, (const char *) 0, whats);
    boolean has_opts = lua_istable(L, 2);
    char room[2], msgs[BUFSZ * 4];
    struct monst *shkp;
    struct eshk save;
    long hdeaf = HDeaf, hinvis = HInvis;
    unsigned first = nhl_msgindex();
    boolean mpeaceful, female;
    char name[BUFSZ], oname[BUFSZ], oushops[sizeof u.ushops];
    struct obj *otmp;

#define NHL_SETOPT(key) \
    (has_opts && (lua_getfield(L, 2, key), nhl_popbool(L)))
#define NHL_NUMOPT(key, var) \
    do {                                                      \
        if (has_opts) {                                       \
            lua_getfield(L, 2, key);                          \
            if (lua_isnumber(L, -1))                          \
                var = (long) lua_tointeger(L, -1);            \
            lua_pop(L, 1);                                    \
        }                                                     \
    } while (0)

    room[0] = *in_rooms(u.ux, u.uy, SHOPBASE);
    room[1] = '\0';
    shkp = room[0] ? shop_keeper(room[0]) : (struct monst *) 0;
    if (!shkp)
        nhl_error(L, "No shop here");
    save = *ESHK(shkp);
    mpeaceful = shkp->mpeaceful;
    if (NHL_SETOPT("deaf"))
        HDeaf |= FROMOUTSIDE;
    if (NHL_SETOPT("invis"))
        HInvis |= FROMOUTSIDE;
    if (NHL_SETOPT("angry"))
        shkp->mpeaceful = 0;
    ESHK(shkp)->following = NHL_SETOPT("following");
    if (has_opts) {
        lua_getfield(L, 2, "customer");
        if (lua_isstring(L, -1))
            (void) strncpy(ESHK(shkp)->customer, lua_tostring(L, -1),
                           PL_NSIZ - 1);
        lua_pop(L, 1);
    }
    NHL_NUMOPT("visitct", ESHK(shkp)->visitct);
    NHL_NUMOPT("surcharge", ESHK(shkp)->surcharge);
    NHL_NUMOPT("robbed", ESHK(shkp)->robbed);
    NHL_NUMOPT("credit", ESHK(shkp)->credit);
    NHL_NUMOPT("debit", ESHK(shkp)->debit);
    Strcpy(name, shkname(shkp));
    female = (Mgender(shkp) == FEMALE);
    if (what == 0) {
        u_entered_shop(room);
    } else if (what == 1) {
        shk_chat(shkp);
    } else {
        /* what the shopkeeper says of an object the hero picks up; the
           bill is put back with the rest below */
        oname[0] = '\0';
        if (has_opts) {
            lua_getfield(L, 2, "object");
            if (lua_isstring(L, -1))
                Snprintf(oname, sizeof oname, "%s", lua_tostring(L, -1));
            lua_pop(L, 1);
        }
        if (!*oname || !(otmp = readobjnam(oname, (struct obj *) 0))
            || Is_pseudoobj(otmp))
            nhl_error(L, "shop: price needs an object");
        /* the hero may not have walked in, as the tests put the hero */
        (void) memcpy(oushops, u.ushops, sizeof oushops);
        (void) memset(u.ushops, 0, sizeof u.ushops);
        u.ushops[0] = room[0];
        addtobill(otmp, TRUE, FALSE, FALSE);
        (void) memcpy(u.ushops, oushops, sizeof oushops);
        otmp->unpaid = 0;
        dealloc_obj(otmp);
    }
    *ESHK(shkp) = save;
    shkp->mpeaceful = mpeaceful;
    HDeaf = hdeaf;
    HInvis = hinvis;
#undef NHL_NUMOPT
#undef NHL_SETOPT

    msgs[0] = '\0';
#ifdef DUMPLOG_CORE
    {
        unsigned i, last = gs.saved_pline_index;

        for (i = first; i != last; i = (i + 1) % DUMPLOG_MSG_COUNT) {
            const char *s = gs.saved_plines[i];

            if (!s || strlen(msgs) + strlen(s) + 2 > sizeof msgs)
                continue;
            if (*msgs)
                Strcat(msgs, "\n");
            Strcat(msgs, s);
        }
    }
#else
    nhUse(first);
#endif
    lua_pushstring(L, msgs);
    lua_pushstring(L, name);
    lua_pushboolean(L, female);
    lua_pushstring(L, svp.plname);
    return 4;
}

#ifdef DUMPLOG_CORE
/* append the messages given since gs.saved_pline_index was *since to the
   table at stack index 'tbl', and note where we are now; the test hooks
   below read them back from there, so that a test can keep them off the
   screen and a loop of messages does not stop at --More-- */
staticfn void
nhl_add_msgs(lua_State *L, int tbl, unsigned *since)
{
    unsigned i, n = (gs.saved_pline_index + DUMPLOG_MSG_COUNT - *since)
                    % DUMPLOG_MSG_COUNT;

    for (i = 0; i < n; i++) {
        const char *s = gs.saved_plines[(*since + i) % DUMPLOG_MSG_COUNT];

        lua_pushstring(L, s ? s : "");
        lua_rawseti(L, tbl, (int) lua_rawlen(L, tbl) + 1);
    }
    *since = gs.saved_pline_index;
}
#else
#define nhl_add_msgs(L, tbl, since) nhUse(*(since))
#endif

/* push the table of messages given since 'since' */
staticfn void
nhl_push_msgs(lua_State *L, unsigned since)
{
    lua_newtable(L);
    nhl_add_msgs(L, lua_gettop(L), &since);
}

/* Test hooks for test/test_qbuf.lua: msgmark() says where the message
   history stands, msgsince(mark) returns the messages given since (the
   prompts a canned answer went to are in the history with the key),
   keyflush() throws away the canned keys nothing has read */
staticfn int
nhl_msgmark(lua_State *L)
{
    lua_pushinteger(L, (lua_Integer) nhl_msgindex());
    return 1;
}

staticfn int
nhl_msgsince(lua_State *L)
{
    unsigned since = (unsigned) luaL_checkinteger(L, 1);

    nhl_push_msgs(L, since);
    return 1;
}

staticfn int
nhl_keyflush(lua_State *L UNUSED)
{
    cmdq_clear(CQ_CANNED);
    return 0;
}

/* Test hook for test/test_qbuf.lua: qbuf_test("object", "prefix", "suffix",
   "last resort") returns what safe_qbuf() makes of them, what
   safe_qbuf_fmt() makes of the same sentence, and the same two for
   safe_qbuf_fmt_at() with the name second, behind the text "XY"; the
   texts have no %, and are short enough not to call impossible() */
staticfn int
nhl_qbuf_test(lua_State *L)
{
    char buf[BUFSZ], fmt[BUFSZ * 2], pfx[BUFSZ], q[4][QBUFSZ];
    const char *pre = luaL_checkstring(L, 2), *suf = luaL_checkstring(L, 3),
               *last = luaL_checkstring(L, 4);
    struct obj *otmp;
    int i;

    /* pre and suf go into a format */
    if (strchr(pre, '%') || strchr(suf, '%'))
        nhl_error(L, "qbuf_test: a percent sign around the name");
    Snprintf(buf, sizeof buf, "%s", luaL_checkstring(L, 1));
    if (!(otmp = readobjnam(buf, (struct obj *) 0)) || Is_pseudoobj(otmp))
        nhl_error(L, "qbuf_test: no such object");
    (void) safe_qbuf(q[0], pre, suf, otmp, doname, ansimpleoname, last);
    Snprintf(fmt, sizeof fmt, "%s%%s%s", pre, suf);
    (void) safe_qbuf_fmt(q[1], otmp, doname, ansimpleoname, last, fmt);
    Snprintf(pfx, sizeof pfx, "XY%s", pre);
    (void) safe_qbuf(q[2], pfx, suf, otmp, doname, ansimpleoname, last);
    Snprintf(fmt, sizeof fmt, "%%s%s%%s%s", pre, suf);
    (void) safe_qbuf_fmt_at(q[3], otmp, doname, ansimpleoname, last, 2, fmt,
                            "XY");
    obfree(otmp, (struct obj *) 0); /* readobjnam() made it for this test */
    for (i = 0; i < 4; i++)
        lua_pushstring(L, q[i]);
    return 4;
}

/* Test hook for test/test_quest.lua: questtext(section, msgid [, which
   [, godfemale]]) is the text of a quest message as the game would show it
   in the current language, its lines joined by newlines, or nil if there is
   no such message.  which: 0 (default) the text, -1 the synopsis, n > 0 the
   nth string of a message that is a list to choose from at random (0 gives
   its first; the random choice is never made).
   godfemale (boolean) sets the gender of the hero's god for the call. */
staticfn int
nhl_questtext(lua_State *L)
{
    const char *section = luaL_checkstring(L, 1),
               *msgid = luaL_checkstring(L, 2);
    int which = (int) luaL_optinteger(L, 3, 0L);
    int savedgod = (int) svq.quest_status.godgend;
    char *res;

    if (lua_isboolean(L, 4))
        svq.quest_status.godgend = lua_toboolean(L, 4) ? 1 : 0;
    res = quest_probe(section, msgid, which);
    svq.quest_status.godgend = savedgod;
    if (!res)
        return 0;
    lua_pushstring(L, res);
    free((genericptr_t) res);
    return 1;
}

/* Test hook for test/test_sweep2.lua: enl_test(" Your armor class is -3.")
   is a line of enlightenment or conduct as enlght_out() would give it to
   the window in the current language: a line with numbers looked up with
   each number as %s.  A line with no number comes back as it is (the
   window looks it up).  enl_test(" You are in the Gnomish Mines, on level
   4.", "the Gnomish Mines", "The Gnomish Mines") also looks the dungeon's
   name up, as the word of context "dungeon" with that key, the way ^X
   does for the line that names the hero's dungeon. */
staticfn int
nhl_enl_test(lua_State *L)
{
    const char *line = luaL_checkstring(L, 1),
               *name = luaL_optstring(L, 2, (const char *) 0),
               *key = luaL_optstring(L, 3, name);
    char buf[BUFSZ];

    lua_pushstring(L, enl_line_i18n(line, name, key, buf, sizeof buf));
    return 1;
}

/* Test hook for test/test_verbs.lua: erode_test("long sword", "you", 1,
   EF_VERBOSE, { erosion = 1, proof = true, known = true, blind = true,
   ostr = "boots" }) makes the object, gives it to "you", to a monster
   ("mon") or leaves it on the floor, calls erode_obj() with that type and
   flags and returns the result and a table of the messages */
staticfn int
nhl_erode_test(lua_State *L)
{
    char buf[BUFSZ];
    const char *owner = luaL_checkstring(L, 2), *ostr = (const char *) 0;
    int type = (int) luaL_checkinteger(L, 3),
        ef_flags = (int) luaL_checkinteger(L, 4), res, erosion = 0;
    boolean proof = FALSE, known = FALSE, blind = FALSE;
    struct obj *otmp;
    struct monst *mtmp = (struct monst *) 0;
    unsigned since = nhl_msgindex();
    long oblinded = HBlinded;
    coord obhitpos = gb.bhitpos;

    Sprintf(buf, "%s", luaL_checkstring(L, 1));
    if (!(otmp = readobjnam(buf, (struct obj *) 0)) || Is_pseudoobj(otmp))
        nhl_error(L, "erode_test: no such object");
    if (lua_istable(L, 5)) {
        lua_getfield(L, 5, "erosion");
        erosion = (int) lua_tointeger(L, -1);
        lua_getfield(L, 5, "ostr");
        ostr = lua_tostring(L, -1);
        lua_getfield(L, 5, "proof");
        proof = lua_toboolean(L, -1);
        lua_getfield(L, 5, "known");
        known = lua_toboolean(L, -1);
        lua_getfield(L, 5, "blind");
        blind = lua_toboolean(L, -1);
    }
    otmp->oeroded = otmp->oeroded2 = 0;
    if (type == ERODE_ROT || type == ERODE_CORRODE)
        otmp->oeroded2 = erosion;
    else
        otmp->oeroded = erosion;
    otmp->oerodeproof = proof;
    otmp->rknown = known;
    otmp->greased = 0;
    otmp->blessed = otmp->cursed = 0;
    otmp->opoisoned = 0; /* mksobj() poisons one in a hundred */
    if (!strcmp(owner, "you")) {
        otmp = addinv(otmp);
    } else if (!strcmp(owner, "mon")) {
        mtmp = makemon(&mons[PM_NEWT], u.ux, u.uy, MM_NOMSG);
        if (!mtmp || !canseemon(mtmp))
            nhl_error(L, "erode_test: no visible monster");
        (void) mpickobj(mtmp, otmp);
    } else {
        place_object(otmp, u.ux, u.uy);
        gb.bhitpos.x = u.ux, gb.bhitpos.y = u.uy;
    }
    if (blind)
        HBlinded = 1L;
    res = erode_obj(otmp, ostr, type, ef_flags);
    HBlinded = oblinded;
    gb.bhitpos = obhitpos;
    if (mtmp)
        mongone(mtmp);
    else if (res != ER_DESTROYED && !strcmp(owner, "you"))
        useupall(otmp);
    else if (res != ER_DESTROYED)
        delobj(otmp);
    lua_pushinteger(L, res);
    nhl_push_msgs(L, since);
    return 2;
}

/* Test hook for test/test_verbs.lua: destroy_test("potion of water",
   "you", AD_FIRE, 50) gives the hero (or a monster, "mon") that many of
   the object one after another, subjects each to destroy_items(), and
   returns a table of all the messages; "floor" sets fire to the object
   lying on the floor instead, with fire_damage() */
staticfn int
nhl_destroy_test(lua_State *L)
{
    char buf[BUFSZ];
    const char *owner = luaL_checkstring(L, 2);
    int dmgtyp = (int) luaL_checkinteger(L, 3),
        tries = (int) luaL_checkinteger(L, 4), i;
    unsigned since = nhl_msgindex();
    boolean floor = !strcmp(owner, "floor");
    struct monst *mtmp = (struct monst *) 0;
    struct obj *otmp, *oinvent = gi.invent;
    int ohp = u.uhp, ohpmax = u.uhpmax, otyp = STRANGE_OBJECT;
    uchar oknown = 0;

    /* destroy_items() acts on all the hero's inventory: the hero's own
       is set aside meanwhile */
    gi.invent = (struct obj *) 0;
    lua_newtable(L);
    for (i = 0; i < tries; i++) {
        Sprintf(buf, "%s", luaL_checkstring(L, 1));
        if (!(otmp = readobjnam(buf, (struct obj *) 0)) || Is_pseudoobj(otmp))
            nhl_error(L, "destroy_test: no such object");
        otmp->blessed = otmp->cursed = 0;
        otmp->dknown = 1;
        if (otyp == STRANGE_OBJECT) {
            otyp = otmp->otyp;
            oknown = objects[otyp].oc_name_known;
        }
        objects[otmp->otyp].oc_name_known = 1; /* no "Call it" prompt */
        u.uhp = u.uhpmax = 10000;
        if (floor) {
            place_object(otmp, u.ux, u.uy);
            if (!fire_damage(otmp, TRUE, u.ux, u.uy))
                delobj(otmp);
        } else if (!strcmp(owner, "mon")) {
            /* a new one each time: it must be in sight for the messages */
            mtmp = makemon(&mons[PM_NEWT], u.ux, u.uy, MM_NOMSG);
            if (!mtmp || !canseemon(mtmp))
                nhl_error(L, "destroy_test: no visible monster");
            (void) mpickobj(mtmp, otmp);
            (void) destroy_items(mtmp, dmgtyp, 100);
            mongone(mtmp);
        } else {
            (void) addinv(otmp);
            (void) destroy_items(&gy.youmonst, dmgtyp, 100);
            while (gi.invent)
                useupall(gi.invent);
        }
        nhl_add_msgs(L, lua_gettop(L), &since);
    }
    gi.invent = oinvent;
    u.uhp = ohp, u.uhpmax = ohpmax;
    if (otyp != STRANGE_OBJECT)
        objects[otyp].oc_name_known = oknown;
    return 1;
}

/* Test hook for test/test_verbs.lua: attr_test(ndx, incr, msgflg, mode)
   gives adjattrib() an attribute that is in the middle of its range (mode
   0), at its limit (1), at its limit with the bonus opposing the change
   (2) or with a bonus that hides the change (3); returns the result and a
   table of the messages; the attributes are put back */
staticfn int
nhl_attr_test(lua_State *L)
{
    int ndx = (int) luaL_checkinteger(L, 1),
        incr = (int) luaL_checkinteger(L, 2),
        msgflg = (int) luaL_checkinteger(L, 3),
        mode = (int) luaL_checkinteger(L, 4);
    struct attribs oacurr = u.acurr, oamax = u.amax, oabon = u.abon,
                   oaexe = u.aexe;
    unsigned since = nhl_msgindex();
    int lim = (incr > 0) ? ATTRMAX(ndx) : ATTRMIN(ndx);
    boolean res;

    ABON(ndx) = 0;
    switch (mode) {
    case 0:
        ABASE(ndx) = AMAX(ndx) = lim - ((incr > 0) ? 6 : -6);
        break;
    case 1:
    case 2:
        ABASE(ndx) = AMAX(ndx) = lim;
        if (mode == 2)
            ABON(ndx) = (incr > 0) ? -1 : 1;
        break;
    default:
        ABASE(ndx) = AMAX(ndx) = lim - ((incr > 0) ? 1 : -1);
        ABON(ndx) = (incr > 0) ? 20 : -20;
        break;
    }
    res = adjattrib(ndx, incr, msgflg);
    u.acurr = oacurr, u.amax = oamax, u.abon = oabon, u.aexe = oaexe;
    lua_pushboolean(L, res);
    nhl_push_msgs(L, since);
    return 2;
}

/* Test hook for test/test_verbs.lua: poison_test("dart", A_CON) calls
   poisoned() for a hero who resists poison, so that only the message
   about the subject and the one about the resistance come out; returns
   a table of them */
staticfn int
nhl_poison_test(lua_State *L)
{
    long ohp = HPoison_resistance;
    unsigned since = nhl_msgindex();

    HPoison_resistance |= FROMOUTSIDE;
    poisoned(luaL_checkstring(L, 1), (int) luaL_checkinteger(L, 2),
             "test killer", 0, FALSE);
    HPoison_resistance = ohp;
    nhl_push_msgs(L, since);
    return 1;
}

/* Test hook for test/test_verbs.lua: poisontell_test(ndx, exclaim, mode)
   calls poisontell() with the attribute at an ordinary value (mode 0) or
   forced to its highest (1); returns a table of the messages */
staticfn int
nhl_poisontell_test(lua_State *L)
{
    int ndx = (int) luaL_checkinteger(L, 1);
    struct attribs oacurr = u.acurr, oabon = u.abon;
    unsigned since = nhl_msgindex();

    ABASE(ndx) = ATTRMAX(ndx) - 6;
    ABON(ndx) = 0;
    if (luaL_checkinteger(L, 3)) {
        ABASE(ndx) = ATTRMAX(ndx);
        ABON(ndx) = 10;
    }
    poisontell(ndx, lua_toboolean(L, 2));
    u.acurr = oacurr, u.abon = oabon;
    nhl_push_msgs(L, since);
    return 1;
}

/* rn2(10) */
staticfn int
nhl_rn2(lua_State *L)
{
    int argc = lua_gettop(L);

    if (argc == 1)
        lua_pushinteger(L, rn2((int) luaL_checkinteger(L, 1)));
    else
        nhl_error(L, "Wrong args");

    return 1;
}

/* random(10);  -- is the same as rn2(10); */
/* random(5,8); -- same as 5 + rn2(8); */
staticfn int
nhl_random(lua_State *L)
{
    int argc = lua_gettop(L);

    if (argc == 1)
        lua_pushinteger(L, rn2((int) luaL_checkinteger(L, 1)));
    else if (argc == 2)
        lua_pushinteger(L, luaL_checkinteger(L, 1)
                               + rn2((int) luaL_checkinteger(L, 2)));
    else
        nhl_error(L, "Wrong args");

    return 1;
}

/* level_difficulty() */
staticfn int
nhl_level_difficulty(lua_State *L)
{
    int argc = lua_gettop(L);
    if (argc == 0) {
        lua_pushinteger(L, level_difficulty());
    } else {
        nhl_error(L, "level_difficulty should not have any args");
    }
    return 1;
}

/* local x = nh.is_genocided("vampire") */
staticfn int
nhl_is_genocided(lua_State *L)
{
    int argc = lua_gettop(L);

    if (argc == 1) {
        const char *paramstr = luaL_checkstring(L, 1);
        int mgend;
        int i = name_to_mon(paramstr, &mgend);

        lua_pushboolean(L, (i != NON_PM)
                        && (svm.mvitals[i].mvflags & G_GENOD)
                        ? TRUE : FALSE);
    } else {
        nhl_error(L, "Wrong args");
    }
    return 1;
}

/* local debug_themerm = nh.debug_themerm(isfill)
 * if isfill is false, returns value of env variable THEMERM
 * if isfill is true,  returns value of env variable THEMERMFILL
 * return nil if not in wizard mode or the variable isn't set */
staticfn int
nhl_get_debug_themerm_name(lua_State *L)
{
    int argc = lua_gettop(L);
    if (argc == 1) {
        char *dbg_themerm = (char *) 0;
        boolean is_fill = lua_toboolean(L, 1);
        lua_pop(L, 1);
        if (wizard)
            dbg_themerm = getenv(is_fill ? "THEMERMFILL" : "THEMERM");
        if (!dbg_themerm || !*dbg_themerm) {
            lua_pushnil(L);
        } else {
            lua_pushstring(L, dbg_themerm);
        }
    } else {
        nhl_error(L, "debug_themerm should have 1 boolean arg");
    }
    return 1;
}

RESTORE_WARNING_UNREACHABLE_CODE

/* get mandatory integer value from table */
int
get_table_int(lua_State *L, const char *name)
{
    int ret;

    lua_getfield(L, -1, name);
    ret = (int) luaL_checkinteger(L, -1);
    lua_pop(L, 1);
    return ret;
}

/* get optional integer value from table */
int
get_table_int_opt(lua_State *L, const char *name, int defval)
{
    int ret = defval;

    lua_getfield(L, -1, name);
    if (!lua_isnil(L, -1)) {
        ret = (int) luaL_checkinteger(L, -1);
    }
    lua_pop(L, 1);
    return ret;
}

char *
get_table_str(lua_State *L, const char *name)
{
    char *ret;

    lua_getfield(L, -1, name);
    ret = dupstr(luaL_checkstring(L, -1));
    lua_pop(L, 1);
    return ret;
}

/* get optional string value from table.
   return value must be freed by caller. */
char *
get_table_str_opt(lua_State *L, const char *name, char *defval)
{
    const char *ret;
    int ltyp;

    lua_getfield(L, -1, name);
    ltyp = lua_type(L, -1);
    if (ltyp == LUA_TSTRING || ltyp == LUA_TNIL) {
        ret = luaL_optstring(L, -1, defval);
    } else if (ltyp == LUA_TFUNCTION) {
        nhl_pcall_handle(L, 0, 1, "get_table_str_opt", NHLpa_panic);
        ret = luaL_optstring(L, -1, defval);
    } else {
        nhl_error(L, "get_table_str_opt: no string");
    }
    if (ret) {
        lua_pop(L, 1);
        return dupstr(ret);
    }
    lua_pop(L, 1);
    return NULL;
}

int
get_table_boolean(lua_State *L, const char *name)
{
    static const char *const boolstr[] = {
        "true", "false", "yes", "no", NULL
    };
    /* static const int boolstr2i[] = { TRUE, FALSE, TRUE, FALSE, -1 }; */
    int ltyp;
    int ret = -1;

    lua_getfield(L, -1, name);
    ltyp = lua_type(L, -1);
    if (ltyp == LUA_TSTRING) {
        ret = luaL_checkoption(L, -1, NULL, boolstr);
        /* nhUse(boolstr2i[0]); */
    } else if (ltyp == LUA_TBOOLEAN) {
        ret = lua_toboolean(L, -1);
    } else if (ltyp == LUA_TNUMBER) {
        ret = (int) luaL_checkinteger(L, -1);
        if (ret < 0 || ret > 1)
            ret = -1;
    }
    lua_pop(L, 1);
    if (ret == -1)
        nhl_error(L, "Expected a boolean");
    return ret;
}

int
get_table_boolean_opt(lua_State *L, const char *name, int defval)
{
    int ret = defval;

    lua_getfield(L, -1, name);
    if (lua_type(L, -1) != LUA_TNIL) {
        lua_pop(L, 1);
        return get_table_boolean(L, name);
    }
    lua_pop(L, 1);
    return ret;
}

/* opts[] is a null-terminated list */
int
get_table_option(lua_State *L,
                 const char *name,
                 const char *defval,
                 const char *const opts[])
{
    int ret;

    lua_getfield(L, -1, name);
    ret = luaL_checkoption(L, -1, defval, opts);
    lua_pop(L, 1);
    return ret;
}

#ifdef DUMPLOG
/* local fname = dump_fmtstr("/tmp/nethack.%n.%d.log"); */
staticfn int
nhl_dump_fmtstr(lua_State *L)
{
    int argc = lua_gettop(L);
    char buf[512];

    if (argc == 1)
        lua_pushstring(L, dump_fmtstr(luaL_checkstring(L, 1), buf, TRUE));
    else
        nhl_error(L, "Expected a string parameter");
    return 1;
}
#endif /* DUMPLOG */

/* local dungeon_name = dnum_name(u.dnum); */
staticfn int
nhl_dnum_name(lua_State *L)
{
    int argc = lua_gettop(L);

    if (argc == 1) {
        lua_Integer dnum = luaL_checkinteger(L, 1);

        if (dnum >= 0 && dnum < svn.n_dgns)
            lua_pushstring(L, svd.dungeons[dnum].dname);
        else
            lua_pushstring(L, "");
    } else
        nhl_error(L, "Expected an integer parameter");
    return 1;
}

/* return gender-neutral monster type name by integer value,
   or empty string if outside LOW_PM - HIGH_PM range */
/* local montypename = int_to_pmname(12); */
staticfn int
nhl_int_to_pm_name(lua_State *L)
{
    int argc = lua_gettop(L);

    if (argc == 1) {
        lua_Integer i = luaL_checkinteger(L, 1);

        if (i >= LOW_PM && i <= HIGH_PM)
            lua_pushstring(L, mons[i].pmnames[NEUTRAL]);
        else
            lua_pushstring(L, "");
    } else
        nhl_error(L, "Expected an integer parameter");
    return 1;
}

/* convert integer to object type name and class */
/* local oname,oclass = int_to_objname(25); */
staticfn int
nhl_int_to_obj_name(lua_State *L)
{
    int argc = lua_gettop(L);

    if (argc == 1) {
        char buf[8];
        lua_Integer i = luaL_checkinteger(L, 1);

        if (i >= 0 && i < NUM_OBJECTS && OBJ_NAME(objects[i])) {
            lua_pushstring(L, OBJ_NAME(objects[i]));
            buf[0] = def_oc_syms[(int)objects[i].oc_class].sym;
            buf[1] = '\0';
            lua_pushstring(L, buf);
        } else {
            lua_pushstring(L, "");
            lua_pushstring(L, "");
        }
    } else
        nhl_error(L, "Expected an integer parameter");
    return 2;
}

DISABLE_WARNING_UNREACHABLE_CODE
/* because nhl_error() does not return */

/* set or get variables which are saved and restored along with the game.
   nh.variable("test", 10);
   local ten = nh.variable("test"); */
staticfn int
nhl_variable(lua_State *L)
{
    int argc = lua_gettop(L);
    int typ;
    const char *key;

    if (!gl.luacore) {
        panic("nh luacore not inited");
        /*NOTREACHED*/
        return 0;
    }

    lua_getglobal(gl.luacore, "nh_lua_variables");
    if (!lua_istable(gl.luacore, -1)) {
        impossible("nh_lua_variables is not a lua table");
        return 0;
    }

    if (argc == 1) {
        key = luaL_checkstring(L, 1);

        lua_getfield(gl.luacore, -1, key);
        typ = lua_type(gl.luacore, -1);
        if (typ == LUA_TSTRING)
            lua_pushstring(L, lua_tostring(gl.luacore, -1));
        else if (typ == LUA_TNIL)
            lua_pushnil(L);
        else if (typ == LUA_TBOOLEAN)
            lua_pushboolean(L, lua_toboolean(gl.luacore, -1));
        else if (typ == LUA_TNUMBER)
            lua_pushinteger(L, lua_tointeger(gl.luacore, -1));
        else if (typ == LUA_TTABLE) {
            lua_getglobal(gl.luacore, "nh_get_variables_string");
            lua_pushvalue(gl.luacore, -2);
            nhl_pcall_handle(gl.luacore, 1, 1, "nhl_variable", NHLpa_panic);
            luaL_loadstring(L, lua_tostring(gl.luacore, -1));
            nhl_pcall_handle(L, 0, 1, "nhl_variable-1", NHLpa_panic);
        } else
            nhl_error(L, "Cannot get variable of that type");
        return 1;
    } else if (argc == 2) {
        /* set nh_lua_variables[key] = value;
           nh.variable("key", value); */
        key = luaL_checkstring(L, 1);
        //pline("SETVAR:%s", key);
        typ = lua_type(L, -1);

        if (typ == LUA_TSTRING) {
            lua_pushstring(gl.luacore, lua_tostring(L, -1));
            lua_setfield(gl.luacore, -2, key);
        } else if (typ == LUA_TNIL) {
            lua_pushnil(gl.luacore);
            lua_setfield(gl.luacore, -2, key);
        } else if (typ == LUA_TBOOLEAN) {
            lua_pushboolean(gl.luacore, lua_toboolean(L, -1));
            lua_setfield(gl.luacore, -2, key);
        } else if (typ == LUA_TNUMBER) {
            lua_pushinteger(gl.luacore, lua_tointeger(L, -1));
            lua_setfield(gl.luacore, -2, key);
        } else if (typ == LUA_TTABLE) {
            lua_getglobal(L, "nh_set_variables_string");
            lua_pushstring(L, key);
            lua_pushvalue(L, -3); /* copy value to top */
            nhl_pcall_handle(L, 2, 1, "nhl_variable-2", NHLpa_panic);
            luaL_loadstring(gl.luacore, lua_tostring(L, -1));
            nhl_pcall_handle(gl.luacore, 0, 0, "nhl_variable-3", NHLpa_panic);
        } else
            nhl_error(L, "Cannot set variable of that type");
        return 0;
    } else
        nhl_error(L, "Wrong number of arguments");
    return 1;
}

/* return nh_lua_variable lua table as a string */
char *
get_nh_lua_variables(void)
{
    char *key = NULL;

    if (!gl.luacore) {
        panic("nh luacore not inited");
        /*NOTREACHED*/
        return key;
    }
    lua_getglobal(gl.luacore, "get_variables_string");
    if (lua_type(gl.luacore, -1) == LUA_TFUNCTION) {
        if (nhl_pcall_handle(gl.luacore, 0, 1, "get_nh_lua_variables",
                             NHLpa_impossible)) {
            return key;
        }
        key = dupstr(lua_tostring(gl.luacore, -1));
    }
    lua_pop(gl.luacore, 1);
    return key;
}

RESTORE_WARNING_UNREACHABLE_CODE

#endif /* !SFCTOOL */

#ifdef SFCTOOL
char *lua_data;
#endif

/* save nh_lua_variables table to file */
void
save_luadata(NHFILE *nhfp)
{
    unsigned lua_data_len;
#ifndef SFCTOOL
    char *lua_data = get_nh_lua_variables(); /* note: '\0' terminated */
#endif

    if (!lua_data)
        lua_data = dupstr(emptystr);
    lua_data_len = Strlen(lua_data) + 1; /* +1: include the terminator */
    Sfo_unsigned(nhfp, &lua_data_len, "luadata-lua_data_len");
    Sfo_char(nhfp, lua_data, "luadata", lua_data_len);
    free(lua_data);
}

/* restore nh_lua_variables table from file */
void
restore_luadata(NHFILE *nhfp)
{
    unsigned lua_data_len = 0;
#ifndef SFCTOOL
    char *lua_data;
#endif /* !SFCTOOL */

    Sfi_unsigned(nhfp, &lua_data_len, "luadata-lua_data_len");
    lua_data = (char *) alloc(lua_data_len);
    Sfi_char(nhfp, lua_data, "luadata", lua_data_len);

#ifndef SFCTOOL
    if (!gl.luacore)
        l_nhcore_init();
    luaL_loadstring(gl.luacore, lua_data);
    free(lua_data);
    nhl_pcall_handle(gl.luacore, 0, 0, "restore_luadata", NHLpa_panic);
#endif /* !SFCTOOL */
}

#ifndef SFCTOOL

/* local stairs = stairways(); */
staticfn int
nhl_stairways(lua_State *L)
{
    stairway *tmp = gs.stairs;
    int i = 1; /* lua arrays should start at 1 */

    lua_newtable(L);

    while (tmp) {
        lua_pushinteger(L, i);
        lua_newtable(L);

        nhl_add_table_entry_bool(L, "up", tmp->up);
        nhl_add_table_entry_bool(L, "ladder", tmp->isladder);
        nhl_add_table_entry_int(L, "x", tmp->sx);
        nhl_add_table_entry_int(L, "y", tmp->sy);
        nhl_add_table_entry_int(L, "dnum", tmp->tolev.dnum);
        nhl_add_table_entry_int(L, "dlevel", tmp->tolev.dlevel);

        lua_settable(L, -3);

        tmp = tmp->next;
        i++;
    }

    return 1;
}

/*
  test( { x = 123, y = 456 } );
*/
staticfn int
nhl_test(lua_State *L)
{
    coordxy x, y;
    char *name, Player[] = "Player";

    /* discard any extra arguments passed in */
    lua_settop(L, 1);

    luaL_checktype(L, 1, LUA_TTABLE);

    x = (coordxy) get_table_int(L, "x");
    y = (coordxy) get_table_int(L, "y");
    name = get_table_str_opt(L, "name", Player);

    pline("TEST:{ x=%i, y=%i, name=\"%s\" }", (int) x, (int) y, name);

    free(name);

    return 1;
}

/* push a key into command queue */
/* nh.pushkey("i"); */
staticfn int
nhl_pushkey(lua_State *L)
{
    int argc = lua_gettop(L);

    if (argc == 1) {
        const char *key = luaL_checkstring(L, 1);

        while (*key) {
            cmdq_add_key(CQ_CANNED, *key);
            key++;
        }
    }

    return 0;
}

/* do a turn of moveloop, or until gm.multi is done if param is true. */
/* nh.doturn(); nh.doturn(true); */
staticfn int
nhl_doturn(lua_State *L)
{
    int argc = lua_gettop(L);
    boolean domulti = FALSE;

    if (argc == 1)
        domulti = lua_toboolean(L, 1);

    do {
        moveloop_core();
    } while (domulti && gm.multi);

    return 0;
}

/* set debugging flags. debugging use only, of course. */
/* nh.debug_flags({ mongen = false,
                    hunger = false,
                    overwrite_stairs = true }); */
staticfn int
nhl_debug_flags(lua_State *L)
{
    int val;

    lcheck_param_table(L);

    /* disable monster generation */
    val = get_table_boolean_opt(L, "mongen", -1);
    if (val != -1) {
        iflags.debug_mongen = !(boolean) val; /* value in lua is negated */
        if (iflags.debug_mongen) {
            struct monst *mtmp, *mtmp2;

            for (mtmp = fmon; mtmp; mtmp = mtmp2) {
                mtmp2 = mtmp->nmon;
                if (DEADMONSTER(mtmp))
                    continue;
                mongone(mtmp);
            }
        }
    }

    /* prevent hunger */
    val = get_table_boolean_opt(L, "hunger", -1);
    if (val != -1) {
        iflags.debug_hunger = !(boolean) val; /* value in lua is negated */
    }

    /* allow overwriting stairs */
    val = get_table_boolean_opt(L, "overwrite_stairs", -1);
    if (val != -1) {
        iflags.debug_overwrite_stairs = (boolean) val;
    }

    /* prevent pline going out to the UI */
    val = get_table_boolean_opt(L, "prevent_pline", -1);
    if (val != -1) {
        iflags.debug_prevent_pline = (boolean) val;
    }

    return 0;
}

/* flip level */
/* nh.flip_level(n); */
staticfn int
nhl_flip_level(lua_State *L)
{
    int argc = lua_gettop(L);
    int flp = 0;

    if (argc == 1)
        flp = lua_tointeger(L, 1);

    flip_level(flp, !gi.in_mklev);

    return 0;
}

DISABLE_WARNING_UNREACHABLE_CODE

/* does location at x,y have timer? */
/* local has_melttimer = nh.has_timer_at(x,y, "melt-ice"); */
/* local has_melttimer = nh.has_timer_at({x=4,y=7}, "melt-ice"); */
staticfn int
nhl_timer_has_at(lua_State *L)
{
    boolean ret = FALSE;
    short timertype = nhl_get_timertype(L, -1);
    lua_Integer lx, ly;
    coordxy x, y;
    long when;

    lua_pop(L, 1); /* remove timertype */
    if (!nhl_get_xy_params(L, &lx, &ly)) {
        nhl_error(L, "nhl_timer_has_at: Wrong args");
        /*NOTREACHED*/
        return 0;
    }

    x = (coordxy) lx;
    y = (coordxy) ly;
    cvt_to_abscoord(&x, &y);

    if (isok(x, y)) {
        when = spot_time_expires(x, y, timertype);
        ret = (when > 0L);
    }
    lua_pushboolean(L, ret);
    return 1;
}

/* when does location at x,y timer trigger? */
/* local melttime = nh.peek_timer_at(x,y, "melt-ice"); */
/* local melttime = nh.peek_timer_at({x=5,y=6}, "melt-ice"); */
staticfn int
nhl_timer_peek_at(lua_State *L)
{
    long when = 0L;
    short timertype = nhl_get_timertype(L, -1);
    lua_Integer lx, ly;
    coordxy x, y;

    lua_pop(L, 1); /* remove timertype */
    if (!nhl_get_xy_params(L, &lx, &ly)) {
        nhl_error(L, "nhl_timer_peek_at: Wrong args");
        /*NOTREACHED*/
        return 0;
    }

    x = (coordxy) lx;
    y = (coordxy) ly;
    cvt_to_abscoord(&x, &y);

    if (timer_is_pos(timertype) && isok(x, y))
        when = spot_time_expires(x, y, timertype);
    lua_pushinteger(L, when);
    return 1;
}

/* stop timer at location x,y */
/* nh.stop_timer_at(x,y, "melt-ice"); */
/* nh.stop_timer_at({x=6,y=8}, "melt-ice"); */
staticfn int
nhl_timer_stop_at(lua_State *L)
{
    short timertype = nhl_get_timertype(L, -1);
    lua_Integer lx, ly;
    coordxy x, y;

    lua_pop(L, 1); /* remove timertype */
    if (!nhl_get_xy_params(L, &lx, &ly)) {
        nhl_error(L, "nhl_timer_stop_at: Wrong args");
        /*NOTREACHED*/
        return 0;
    }

    x = (coordxy) lx;
    y = (coordxy) ly;
    cvt_to_abscoord(&x, &y);

    if (timer_is_pos(timertype) && isok(x, y))
        spot_stop_timers(x, y, timertype);
    return 0;
}

/* start timer at location x,y */
/* nh.start_timer_at(x,y, "melt-ice", 10); */
staticfn int
nhl_timer_start_at(lua_State *L)
{
    short timertype = nhl_get_timertype(L, -2);
    long when = lua_tointeger(L, -1);
    lua_Integer lx, ly;
    coordxy x, y;

    lua_pop(L, 2); /* remove when and timertype */
    if (!nhl_get_xy_params(L, &lx, &ly)) {
        nhl_error(L, "nhl_timer_start_at: Wrong args");
        /*NOTREACHED*/
        return 0;
    }

    x = (coordxy) lx;
    y = (coordxy) ly;
    cvt_to_abscoord(&x, &y);

    if (timer_is_pos(timertype) && isok(x, y)) {
        long where = ((long) x << 16) | (long) y;

        spot_stop_timers(x, y, timertype);
        (void) start_timer((long) when, TIMER_LEVEL, MELT_ICE_AWAY,
                           long_to_any(where));
    }
    return 0;
}

/* returns the visual interpretation of the key bound to an extended command,
   or the ext cmd name if not bound to any key */
/* local helpkey = eckey("help"); */
staticfn int
nhl_get_cmd_key(lua_State *L)
{
    int argc = lua_gettop(L);

    if (argc == 1) {
        const char *cmd = luaL_checkstring(L, 1);
        char *key = cmd_from_ecname(cmd);

        lua_pushstring(L, key);
        return 1;
    }

    return 0;
}

/* add or remove a lua function callback */
/* callback("level_enter", "function_name"); */
/* callback("level_enter", "function_name", true); */
/* level_enter, level_leave, cmd_before */
staticfn int
nhl_callback(lua_State *L)
{
    int argc = lua_gettop(L);
    int i;
    boolean rm;
    const char *fn, *cb;

    if (!gl.luacore) {
        panic("nh luacore not inited");
        /*NOTREACHED*/
        return 0;
    }
    if (argc == 2 || argc == 3) {
        if (argc == 2) {
            rm = FALSE;
            fn = luaL_checkstring(L, -1);
            cb = luaL_checkstring(L, -2);
        } else {
            rm = lua_toboolean(L, -1);
            fn = luaL_checkstring(L, -2);
            cb = luaL_checkstring(L, -3);
        }
        for (i = 0; i < NUM_NHCB; i++)
            if (!strcmp(cb, nhcb_name[i]))
                break;
        if (i >= NUM_NHCB)
            return 0;

        if (rm) {
            nhcb_counts[i]--;
            if (nhcb_counts[i] < 0)
                impossible("nh.callback counts are wrong");
        } else {
            nhcb_counts[i]++;
        }

        lua_getglobal(gl.luacore, rm ? "nh_callback_rm" : "nh_callback_set");
        lua_pushstring(gl.luacore, cb);
        lua_pushstring(gl.luacore, fn);
        nhl_pcall_handle(gl.luacore, 2, 0, "nhl_callback", NHLpa_panic);
    }
    return 0;
}

/* store or restore game state */
/*
 * Currently handles
 *   turn counter,
 *   hero inventory and hunger,
 *   hero attributes and skills and conducts (all via 'struct u'),
 *   object discoveries,
 *   monster generation and vanquished statistics.
 * NOTE: wouldn't work after restore if game has been saved, so the
 * #save command ('S') is disabled during the tutorial.
 */
/* gamestate(); -- save state */
/* gamestate(true); -- restore state */
staticfn int
nhl_gamestate(lua_State *L)
{
    long wornmask;
    struct obj *otmp;
    int argc = lua_gettop(L);
    boolean reststate = (argc > 0) ? lua_toboolean(L, -1) : FALSE;
    int otyp;

    debugpline4("gamestate: %d:%d (%c vs %c)", u.uz.dnum, u.uz.dlevel,
                reststate ? 'T' : 'F', gg.gmst_stored ? 't' : 'f');

    if (reststate && gg.gmst_stored) {
        d_level cur_uz = u.uz, cur_uz0 = u.uz0;

        /* restore game state */
        svm.moves = gg.gmst_moves;
        pline("Resetting time to move #%ld.", svm.moves);
        gg.gmst_moves = 0L;

        gl.lastinvnr = 51;
        while (gi.invent)
            useupall(gi.invent);
        while ((otmp = gg.gmst_invent) != NULL) {
            wornmask = otmp->owornmask;
            otmp->owornmask = 0L;
            extract_nobj(otmp, &gg.gmst_invent);
            addinv_nomerge(otmp);
            if (wornmask)
                setworn(otmp, wornmask);
        }
        assert(gg.gmst_ubak != NULL);
        (void) memcpy((genericptr_t) &u, gg.gmst_ubak, sizeof u);
        assert(gg.gmst_disco != NULL);
        (void) memcpy((genericptr_t) &svd.disco, gg.gmst_disco,
                      sizeof svd.disco);
        assert(gg.gmst_mvitals != NULL);
        (void) memcpy((genericptr_t) &svm.mvitals, gg.gmst_mvitals,
                      sizeof svm.mvitals);
        /* clear user-given object type names */
        for (otyp = 0; otyp < NUM_OBJECTS; otyp++)
            if (objects[otyp].oc_uname) {
                free(objects[otyp].oc_uname);
                objects[otyp].oc_uname = (char *) 0;
            }
        /* some restored state would confuse the level change in progress */
        u.uz = cur_uz, u.uz0 = cur_uz0;
        init_uhunger();
        free_tutorial(); /* release gg.gmst_XYZ */
        gg.gmst_stored = FALSE;
        (void) memcpy(svs.spl_book, gg.gmst_spl_book, sizeof svs.spl_book);
    } else if (!reststate && !gg.gmst_stored) {
        /* store game state */
        gg.gmst_moves = svm.moves;
        while ((otmp = gi.invent) != NULL) {
            wornmask = otmp->owornmask;
            setnotworn(otmp);
            freeinv(otmp);
            otmp->owornmask = wornmask; /* flag for later restore */
            otmp->nobj = gg.gmst_invent;
            gg.gmst_invent = otmp;
        }
        gl.lastinvnr = 51; /* next inv letter to try to use will be 'a' */
        gg.gmst_ubak = (genericptr_t) alloc(sizeof u);
        (void) memcpy(gg.gmst_ubak, (genericptr_t) &u, sizeof u);
        gg.gmst_disco = (genericptr_t) alloc(sizeof svd.disco);
        (void) memcpy(gg.gmst_disco, (genericptr_t) &svd.disco,
                      sizeof svd.disco);
        gg.gmst_mvitals = (genericptr_t) alloc(sizeof svm.mvitals);
        (void) memcpy(gg.gmst_mvitals, (genericptr_t) &svm.mvitals,
                      sizeof svm.mvitals);
        (void) memcpy(gg.gmst_spl_book, svs.spl_book, sizeof svs.spl_book);
        (void) memset(svs.spl_book, 0, sizeof(svs.spl_book));
        gg.gmst_stored = TRUE;
    } else {
        impossible("nhl_gamestate: inconsistent state (%s vs %s)",
                   reststate ? "restore" : "save",
                   gg.gmst_stored ? "already stored" : "not stored");
    }
    update_inventory();
    return 0;
}

RESTORE_WARNING_UNREACHABLE_CODE

/* free dynamic date allocated when entering tutorial;
   called when exiting tutorial normally or if player quits while in it */
void
free_tutorial(void)
{
    struct obj *otmp;

    /* for normal tutorial exit, gmst_invent will already be Null */
    while ((otmp = gg.gmst_invent) != 0) {
        /* set otmp->where = OBJ_FREE, otmp->nobj = NULL */
        extract_nobj(otmp, &gg.gmst_invent);
        /* gmst_invent is a list of invent items sequestered when entering
           the tutorial; for them, owornmask is used as a flag to re-wear
           them when exiting tutorial, not that they are currently worn;
           clear it to avoid a "deleting worn obj" complaint from obfree() */
        otmp->owornmask = 0L;
        /* dealloc_obj() isn't enough (for containers, it assumes that
           caller has already freed their contents) */
        obfree(otmp, (struct obj *) 0);
    }

    if (gg.gmst_ubak)
        free(gg.gmst_ubak), gg.gmst_ubak = NULL;
    if (gg.gmst_disco)
        free(gg.gmst_disco), gg.gmst_disco = NULL;
    if (gg.gmst_mvitals)
        free(gg.gmst_mvitals), gg.gmst_mvitals = NULL;
}

/* called from gotolevel(do.c) */
void
tutorial(boolean entering)
{
    l_nhcore_call(entering ? NHCORE_ENTER_TUTORIAL : NHCORE_LEAVE_TUTORIAL);

    if (!entering) { /* after leaving, can't go back */
        nhcore_call_available[NHCORE_ENTER_TUTORIAL]
            = nhcore_call_available[NHCORE_LEAVE_TUTORIAL]
                = FALSE;
    } else {
        pline("Note that your AC changed because your armor has been "
              "removed for the tutorial.");
    }
}

static const struct luaL_Reg nhl_functions[] = {
    { "test", nhl_test },

    { "getmap", nhl_getmap },
#if 0
    { "setmap", nhl_setmap },
#endif
    { "gettrap", nhl_gettrap },
    { "deltrap", nhl_deltrap },

    { "has_timer_at", nhl_timer_has_at },
    { "peek_timer_at", nhl_timer_peek_at },
    { "stop_timer_at", nhl_timer_stop_at },
    { "start_timer_at", nhl_timer_start_at },

    { "abscoord", nhl_abs_coord },

    { "impossible", nhl_impossible },
    { "pline", nhl_pline },
    { "verbalize", nhl_verbalize },
    { "menu", nhl_menu },
    { "text", nhl_text },
    { "getlin", nhl_getlin },
    { "eckey", nhl_get_cmd_key },
    { "callback", nhl_callback },
    { "gamestate", nhl_gamestate },

    { "makeplural", nhl_makeplural },
    { "makesingular", nhl_makesingular },
    { "s_suffix", nhl_s_suffix },
    { "ing_suffix", nhl_ing_suffix },
    { "an", nhl_an },
    { "utf8_text", nhl_utf8_text },
    { "utf8_decode", nhl_utf8_decode },
    { "utf8_width", nhl_utf8_width },
    { "utf8_len", nhl_utf8_len },
    { "utf8_cut", nhl_utf8_cut },
    { "utf8_cutbytes", nhl_utf8_cutbytes },
    { "utf8_prev", nhl_utf8_prev },
    { "utf8_pad", nhl_utf8_pad },
    { "rip", nhl_rip },
    { "copynchars", nhl_copynchars },
    { "gettext", nhl_gettext },
    { "ngettext", nhl_ngettext },
    { "language", nhl_language },
    { "i18n_charset", nhl_i18n_charset },
    { "datafile", nhl_datafile },
    { "randtext", nhl_randtext },
    { "wipeout_text", nhl_wipeout_text },
    { "oraclelist", nhl_oraclelist },
    { "i18n_format", nhl_i18n_format },
    { "i18n_format_n", nhl_i18n_format_n },
    { "i18n_format_fit", nhl_i18n_format_fit },
    { "i18n_format_log", nhl_i18n_format_log },
    { "chronicle", nhl_chronicle },
    { "i18n_note", nhl_i18n_note },
    { "i18n_female", nhl_i18n_female },
    { "status_field", nhl_status_field },
    { "status_cond", nhl_status_cond },
    { "status_refresh", nhl_status_refresh },
    { "i18n_english", nhl_i18n_english },
    { "i18n_owned", nhl_i18n_owned },
    { "monnames", nhl_monnames },
    { "i18n_term", nhl_i18n_term },
    { "rolewords", nhl_rolewords },
    { "plsel", nhl_plsel },
    { "welcome_text", nhl_welcome_text },
    { "goodbye_text", nhl_goodbye_text },
    { "bodyparts", nhl_bodyparts },
    { "hcolor", nhl_hcolor },
    { "flash_name", nhl_flash_name },
    { "rndcolor", nhl_rndcolor },
    { "hliquid", nhl_hliquid },
    { "terrain", nhl_terrain },
    { "trapnames", nhl_trapnames },
    { "features", nhl_features },
    { "farlook", nhl_farlook },
    { "dfeature", nhl_dfeature },
    { "setmon", nhl_setmon },
    { "shoptypes", nhl_shoptypes },
    { "shop", nhl_shop },
    { "msgmark", nhl_msgmark },
    { "msgsince", nhl_msgsince },
    { "keyflush", nhl_keyflush },
    { "qbuf_test", nhl_qbuf_test },
    { "questtext", nhl_questtext },
    { "enl_test", nhl_enl_test },
    { "erode_test", nhl_erode_test },
    { "destroy_test", nhl_destroy_test },
    { "attr_test", nhl_attr_test },
    { "poison_test", nhl_poison_test },
    { "poisontell_test", nhl_poisontell_test },
    { "currency", nhl_currency },
    { "rn2", nhl_rn2 },
    { "random", nhl_random },
    { "level_difficulty", nhl_level_difficulty },
    { "is_genocided", nhl_is_genocided },
    { "debug_themerm", nhl_get_debug_themerm_name },
    { "parse_config", nhl_parse_config },
    { "get_config", nhl_get_config },
    { "get_config_errors", l_get_config_errors },
#ifdef DUMPLOG
    { "dump_fmtstr", nhl_dump_fmtstr },
#endif /* DUMPLOG */
    { "dnum_name", nhl_dnum_name },
    { "int_to_pmname", nhl_int_to_pm_name },
    { "int_to_objname", nhl_int_to_obj_name },
    { "variable", nhl_variable },
    { "stairways", nhl_stairways },
    { "pushkey", nhl_pushkey },
    { "doturn", nhl_doturn },
    { "debug_flags", nhl_debug_flags },
    { "flip_level", nhl_flip_level },
    { NULL, NULL }
};

static const struct {
    const char *name;
    long value;
} nhl_consts[] = {
    { "COLNO",  COLNO },
    { "ROWNO",  ROWNO },
    { "NUMMONS", NUMMONS },
    { "LOW_PM", LOW_PM },
    { "HIGH_PM", HIGH_PM },
    { "FIRST_OBJECT", FIRST_OBJECT },
    { "LAST_OBJECT", NUM_OBJECTS-1 },
#ifdef DLB
    { "DLB", 1 },
#else
    { "DLB", 0 },
#endif /* DLB */
    { NULL, 0 },
};

/* register and init the constants table */
staticfn void
init_nhc_data(lua_State *L)
{
    int i;

    lua_newtable(L);

    for (i = 0; nhl_consts[i].name; i++) {
        lua_pushstring(L, nhl_consts[i].name);
        lua_pushinteger(L, nhl_consts[i].value);
        lua_rawset(L, -3);
    }

    lua_setglobal(L, "nhc");
}

staticfn int
nhl_push_anything(lua_State *L, int anytype, void *src)
{
    anything any = cg.zeroany;

    switch (anytype) {
    case ANY_INT:
        any.a_int = *(int *) src;
        lua_pushinteger(L, any.a_int);
        break;
    case ANY_UCHAR:
        any.a_uchar = *(uchar *) src;
        lua_pushinteger(L, any.a_uchar);
        break;
    case ANY_SCHAR:
        any.a_schar = *(schar *) src;
        lua_pushinteger(L, any.a_schar);
        break;
    case ANY_INT16:
        any.a_int = *(xint16 *) src;
        lua_pushinteger(L, any.a_int);
        break;
    }
    return 1;
}

DISABLE_WARNING_UNREACHABLE_CODE

staticfn int
nhl_meta_u_index(lua_State *L)
{
    static const struct {
        const char *name;
        void *ptr;
        int type;
    } ustruct[] = {
        { "ux", &(u.ux), ANY_INT16 },
        { "uy", &(u.uy), ANY_INT16 },
        { "dx", &(u.dx), ANY_SCHAR },
        { "dy", &(u.dy), ANY_SCHAR },
        { "dz", &(u.dz), ANY_SCHAR },
        { "tx", &(u.tx), ANY_INT16 },
        { "ty", &(u.ty), ANY_INT16 },
        { "ulevel", &(u.ulevel), ANY_INT },
        { "ulevelmax", &(u.ulevelmax), ANY_INT },
        { "uhunger", &(u.uhunger), ANY_INT },
        { "nv_range", &(u.nv_range), ANY_INT },
        { "xray_range", &(u.xray_range), ANY_INT },
        { "umonster", &(u.umonster), ANY_INT },
        { "umonnum", &(u.umonnum), ANY_INT },
        { "mh", &(u.mh), ANY_INT },
        { "mhmax", &(u.mhmax), ANY_INT },
        { "mtimedone", &(u.mtimedone), ANY_INT },
        { "dlevel", &(u.uz.dlevel), ANY_INT16 },
        { "dnum", &(u.uz.dnum), ANY_INT16 },
        { "uluck", &(u.uluck), ANY_SCHAR },
        { "uhp", &(u.uhp), ANY_INT },
        { "uhpmax", &(u.uhpmax), ANY_INT },
        { "uen", &(u.uen), ANY_INT },
        { "uenmax", &(u.uenmax), ANY_INT },
    };
    const char *tkey = luaL_checkstring(L, 2);
    int i;

    /* FIXME: doesn't really work, eg. negative values for u.dx */
    for (i = 0; i < SIZE(ustruct); i++)
        if (!strcmp(tkey, ustruct[i].name)) {
            return nhl_push_anything(L, ustruct[i].type, ustruct[i].ptr);
        }

    if (!strcmp(tkey, "inventory")) {
        nhl_push_obj(L, gi.invent);
        return 1;
    } else if (!strcmp(tkey, "role")) {
        lua_pushstring(L, gu.urole.name.m);
        return 1;
    } else if (!strcmp(tkey, "moves")) {
        lua_pushinteger(L, svm.moves);
        return 1;
    } else if (!strcmp(tkey, "uhave_amulet")) {
        lua_pushinteger(L, u.uhave.amulet);
        return 1;
    } else if (!strcmp(tkey, "depth")) {
        lua_pushinteger(L, depth(&u.uz));
        return 1;
    } else if (!strcmp(tkey, "invocation_level")) {
        lua_pushboolean(L, Invocation_lev(&u.uz));
        return 1;
    }

    nhl_error(L, "Unknown u table index");
    /*NOTREACHED*/
    return 0;
}

staticfn int
nhl_meta_u_newindex(lua_State *L)
{
    nhl_error(L, "Cannot set u table values");
    /*NOTREACHED*/
    return 0;
}

RESTORE_WARNING_UNREACHABLE_CODE

staticfn int
nhl_u_clear_inventory(lua_State *L UNUSED)
{
    while (gi.invent)
        useupall(gi.invent);
    return 0;
}

/* Put object into player's inventory */
/* u.giveobj(obj.new("rock")); */
staticfn int
nhl_u_giveobj(lua_State *L)
{
    return nhl_obj_u_giveobj(L);
}

static const struct luaL_Reg nhl_u_functions[] = {
    { "clear_inventory", nhl_u_clear_inventory },
    { "giveobj", nhl_u_giveobj },
    { NULL, NULL }
};

staticfn void
init_u_data(lua_State *L)
{
    lua_newtable(L);
    luaL_setfuncs(L, nhl_u_functions, 0);
    lua_newtable(L);
    lua_pushcfunction(L, nhl_meta_u_index);
    lua_setfield(L, -2, "__index");
    lua_pushcfunction(L, nhl_meta_u_newindex);
    lua_setfield(L, -2, "__newindex");
    lua_setmetatable(L, -2);
    lua_setglobal(L, "u");
}

#ifdef notyet
staticfn int
nhl_set_package_path(lua_State *L, const char *path)
{
    if (LUA_TTABLE != lua_getglobal(L, "package")) {
        impossible("package not a table in nhl_set_package_path");
        return 1;
    };
    lua_pushstring(L, path);
    lua_setfield(L, -2, "path");
    lua_pop(L, 1);
    return 0;
}
#endif

staticfn int
traceback_handler(lua_State *L)
{
    luaL_traceback(L, L, lua_tostring(L, 1), 0);
    /* TODO: call impossible() if fuzzing? */
    return 1;
}

staticfn uint32_t
nhl_getmeminuse(lua_State *L)
{
    return lua_gc(L, LUA_GCCOUNT) * 1024 + lua_gc(L, LUA_GCCOUNTB);
}

/* lua_pcall with our traceback handler and memory and instruction step
 * limiting.
 *  On error, traceback will be on top of stack */
int
nhl_pcall(lua_State *L, int nargs, int nresults, const char *name)
{
    struct nhl_user_data *nud;
    int rv;

    lua_pushcfunction(L, traceback_handler);
    lua_insert(L, 1);
    (void) lua_getallocf(L, (void **) &nud);
#ifdef NHL_SANDBOX
    if (nud && name) {
        nud->name = name;
    }
    /* NB: We don't need to deal with nud->memlimit - Lua handles that. */
    if (nud && (nud->steps || nud->perpcall)) {
        if (nud->perpcall) {
            nud->steps = nud->perpcall;
            nud->statctr = 0;
        }
        /* only the outermost call sets the jump: a nested call (a
           selection iterator's callback, a des.room contents function)
           has returned, and its frame is gone, by the time the outer
           chunk can run out of steps */
        if (!nud->pcall_depth) {
            if (setjmp(nud->jb)) {
                /* panic, because we don't know if the game state is
                   corrupt */
                /* XXX can we get a lua stack trace as well? */
                panic("Lua time exceeded %d:%s", nud->sid,
                      nud->name ? nud->name : "(unknown)");
            }
        }
    }
    if (nud)
        nud->pcall_depth++;
#endif

    rv = lua_pcall(L, nargs, nresults, 1);

#ifdef NHL_SANDBOX
    if (nud)
        nud->pcall_depth--;
#endif
    lua_remove(L, 1); /* remove handler */

#ifdef NHL_SANDBOX
    if (nud && nud->perpcall && gl.loglua) {
        long ic = nud->statctr * NHL_SB_STEPSIZE; // an approximation
        livelog_printf(LL_DEBUG, "LUASTATS PCAL %d:%s %ld", nud->sid,
                       nud->name, ic);
    }
    if (nud && nud->memlimit && gl.loglua) {
        livelog_printf(LL_DEBUG, "LUASTATS PMEM %d:%s %lu", nud->sid,
                       nud->name, (long unsigned) nhl_getmeminuse(L));
    }
#endif
    return rv;
}

int
nhl_pcall_handle(lua_State *L, int nargs, int nresults, const char *name,
                 NHL_pcall_action npa)
{
    int rv = nhl_pcall(L, nargs, nresults, name);
    if (rv) {
        nhl_user_data *nud;
        (void) lua_getallocf(L, (void **) &nud);
        /* XXX can we get a lua stack trace as well? */
        switch (npa) {
        case NHLpa_panic:
            panic("Lua error %d:%s %s", nud->sid,
                  nud->name ? nud->name : "(unknown)", lua_tostring(L, -1));
            /*NOTREACHED*/
            break;
        case NHLpa_impossible:
            impossible("Lua error: %d:%s %s", nud->sid,
                       nud->name ? nud->name : "(unknown)",
                       lua_tostring(L, -1));
                /* Drop the error.  If the caller cares, use nhl_pcall(). */
            lua_pop(L, 1);
        }
    }
    return rv;
}

/* XXX impossible() should be swappable with pline/nothing/panic via flag */
/* read lua code/data from a dlb module or an external file
   into a string buffer and feed that to lua */
boolean
nhl_loadlua(lua_State *L, const char *fname)
{
#define LOADCHUNKSIZE (1L << 13) /* 8K */
    boolean ret = TRUE;
    dlb *fh;
    char *buf = (char *) 0, *bufin, *bufout, *p, *nl, *altfname;
    long buflen, ct, cnt;
    int llret;

    altfname = (char *) alloc(Strlen(fname) + 3); /* 3: '('...')\0' */
    /* don't know whether 'fname' is inside a dlb container;
       if we did, we could choose between "nhdat(<fname>)" and "<fname>"
       but since we don't, compromise */
    Sprintf(altfname, "(%s)", fname);
    fh = dlb_fopen(fname, RDBMODE);
    if (!fh) {
        impossible("nhl_loadlua: Error opening %s", altfname);
        ret = FALSE;
        goto give_up;
    }

    dlb_fseek(fh, 0L, SEEK_END);
    buflen = dlb_ftell(fh);
    dlb_fseek(fh, 0L, SEEK_SET);

    /* extra +1: room to add final '\n' if missing */
    buf = bufout = (char *) alloc(FITSint(buflen + 1 + 1));
    buf[0] = '\0';
    bufin = bufout = buf;

    ct = 0L;
    while (buflen > 0 || ct) {
        /*
         * Semi-arbitrarily limit reads to 8K at a time.  That's big
         * enough to cover the majority of our Lua files in one bite
         * but small enough to fully exercise the partial record
         * handling (when processing the castle's level description).
         *
         * [For an external file (non-DLB), VMS may only be able to
         * read at most 32K-1 at a time depending on the file format
         * in use, and fseek(SEEK_END) only yields an upper bound on
         * the actual amount of data in that situation.]
         */
        if ((cnt = dlb_fread(bufin, 1, min((int) buflen, LOADCHUNKSIZE), fh))
            < 0L)
            break;
        buflen -= cnt; /* set up for next iteration, if any */
        if (cnt == 0L) {
            *bufin = '\n'; /* very last line is unterminated? */
            cnt = 1;
        }
        bufin[cnt] = '\0'; /* fread() doesn't do this */

        /* in case partial line was leftover from previous fread */
        bufin -= ct, cnt += ct, ct = 0;

        while (cnt > 0) {
            if ((nl = strchr(bufin, '\n')) != 0) {
                /* normal case, newline is present */
                ct = (long) (nl - bufin + 1L); /* +1: keep the newline */
                for (p = bufin; p <= nl; ++p)
                    *bufout++ = *bufin++;
                if (*bufin == '\r')
                    ++bufin, ++ct;
                /* update for next loop iteration */
                cnt -= ct;
                ct = 0;
            } else if (strlen(bufin) < LOADCHUNKSIZE) {
                /* no newline => partial record; move unprocessed chars
                   to front of input buffer (bufin portion of buf[]) */
                ct = cnt = (long) (eos(bufin) - bufin);
                for (p = bufout; cnt > 0; --cnt)
                    *p++ = *bufin++;
                *p = '\0';
                bufin = p; /* next fread() populates buf[] starting here */
                /* cnt==0 so inner loop will terminate */
            } else {
                /* LOADCHUNKSIZE portion of buffer already completely full */
                impossible("(%s) line too long", altfname);
                goto give_up;
            }
        }
    }
    *bufout = '\0';
    (void) dlb_fclose(fh);

    llret = luaL_loadbuffer(L, buf, strlen(buf), altfname);
    if (llret != LUA_OK) {
        impossible("luaL_loadbuffer: Error loading %s: %s", altfname,
                   lua_tostring(L, -1));
        ret = FALSE;
        goto give_up;
    } else {
        if (nhl_pcall_handle(L, 0, LUA_MULTRET, fname, NHLpa_impossible)) {
            ret = FALSE;
            goto give_up;
        }
    }

 give_up:
    if (altfname)
        free((genericptr_t) altfname);
    if (buf)
        free((genericptr_t) buf);
    return ret;
#undef LOADCHUNKSIZE
}

DISABLE_WARNING_CONDEXPR_IS_CONSTANT

lua_State *
nhl_init(nhl_sandbox_info *sbi)
{
#ifdef NHL_SANDBOX
    /* Sanity check */
#define SANDBOX_DOESNT_KNOW "sandbox doesn't know this Lua version: "
if (LUA_VERSION_NUM < NHL_MIN_VERSION_NUM_EXPECTED
    || LUA_VERSION_NUM > NHL_MAX_VERSION_NUM_EXPECTED) {
        if (NHL_MIN_VERSION_NUM_EXPECTED == NHL_MAX_VERSION_NUM_EXPECTED)
            panic("%sthis=%d != expected=%d", SANDBOX_DOESNT_KNOW,
                  LUA_VERSION_NUM, NHL_MIN_VERSION_NUM_EXPECTED);
        else
            panic("%sthis=%d, but expected %d to %d", SANDBOX_DOESNT_KNOW,
                  LUA_VERSION_NUM,
                  NHL_MIN_VERSION_NUM_EXPECTED,
                  NHL_MAX_VERSION_NUM_EXPECTED);
}
#undef SANDBOX_DOESNT_KNOW
#endif

    lua_State *L = nhlL_newstate(sbi, "nhl_init");
    if(!L) return 0;

    iflags.in_lua = TRUE;
    /* Temporary for development XXX */
    /* Turn this off in config.h to disable the sandbox. */
#ifdef NHL_SANDBOX
    nhlL_openlibs(L, sbi->flags);
#else
    luaL_openlibs(L);
#endif

#ifdef notyet
    if (sbi->flags & NHL_SB_PACKAGE) {
        /* XXX Is this still needed? */
        if (nhl_set_package_path(L, "./?.lua"))
            return 0;
    }
#endif

    /* register nh -table, and functions for it */
    lua_newtable(L);
    luaL_setfuncs(L, nhl_functions, 0);
    lua_setglobal(L, "nh");

    /* init nhc -table */
    init_nhc_data(L);

    /* init u -table */
    init_u_data(L);

    l_selection_register(L);
    l_register_des(L);

    l_obj_register(L);

    /* nhlib.lua assumes the math table exists. */
    if (LUA_TTABLE != lua_getglobal(L, "math")) {
        lua_newtable(L);
        lua_setglobal(L, "math");
    }

    if (!nhl_loadlua(L, "nhlib.lua")) {
        nhl_done(L);
        return (lua_State *) 0;
    }

    return L;
}

RESTORE_WARNING_CONDEXPR_IS_CONSTANT

void
nhl_done(lua_State *L)
{
    if (L) {
        nhl_user_data *nud = 0;
        (void) lua_getallocf(L, (void **) &nud);
        if (gl.loglua) {
            if (nud && nud->osteps) {
                long ic = nud->statctr * NHL_SB_STEPSIZE; // an approximation
                livelog_printf(LL_DEBUG, "LUASTATS DONE %d:%s %ld", nud->sid,
                               nud->name, ic);
            }
            if (nud && nud->memlimit && !nud->perpcall) {
                livelog_printf(LL_DEBUG, "LUASTATS DMEM %d:%s %lu", nud->sid,
                               nud->name, (long unsigned) nhl_getmeminuse(L));
            }
        }
        lua_close(L);
        if (nud)
            nhl_alloc(NULL, nud, 0, 0); // free nud
    }
    iflags.in_lua = FALSE;
}

boolean
load_lua(const char *name, nhl_sandbox_info *sbi)
{
    boolean ret = TRUE;
    lua_State *L = nhl_init(sbi);

    if (!L) {
        ret = FALSE;
        goto give_up;
    }

    if (!nhl_loadlua(L, name)) {
        ret = FALSE;
        goto give_up;
    }

 give_up:
    nhl_done(L);

    return ret;
}

DISABLE_WARNING_CONDEXPR_IS_CONSTANT

const char *
get_lua_version(void)
{
    if (gl.lua_ver[0] == 0) {
        nh_snprintf(__func__, __LINE__, gl.lua_ver, sizeof gl.lua_ver,
                    "%d.%d.%d",
                    LUA_VERSION_MAJOR_N,
                    LUA_VERSION_MINOR_N,
                    LUA_VERSION_RELEASE_N
                   );
        if (sizeof LUA_COPYRIGHT <= sizeof gl.lua_copyright)
            Strcpy(gl.lua_copyright, LUA_COPYRIGHT);
    }
    return (const char *) gl.lua_ver;
}

RESTORE_WARNING_CONDEXPR_IS_CONSTANT

/***
 *** SANDBOX / HARDENING CODE
 ***/
/*
 * Tracing the sandbox:
 * 1. Make sure CHRONICLE and LIVELOG are defined in config.h.
 * 2. Rebuild the game.
 * 3. Run the game and do whatever you want to check with lua.
 * 4. Find the logged information in livelog.
 *
 * Logging format in livelog:
 * <livelog leader>message=LUASTATS <TYPE> <SID>:<TAG> <DATA>
 * where:
 *  TYPE
 *     DONE rough number of step taken during the life of the VM
 *     DMEM memory in use at destruction of VM
 *     PCAL rough number of steps during lua_pcall
 *     PMEM memory in use after lua_pcall returns
 *  SID     a small integer identifying the Lua VM instance
 *  TAG     a string from the nhl_luapcall call
 *  DATA    memory: rough number of bytes in use by the VM
 *          steps: rough number of steps by the VM(see NHL_SB_STEPSIZE)
 */
#ifdef NHL_SANDBOX

enum ewhen {NEVER, IFFLAG, EOT};
struct e {
    enum ewhen when;
    const char *fnname;
};

/* NHL_BASE_BASE - safe things */
static struct e ct_base_base[] = {
    { IFFLAG, "ipairs" },
    { IFFLAG, "next" },
    { IFFLAG, "pairs" },
    { IFFLAG, "pcall" },
    { IFFLAG, "select" },
    { IFFLAG, "tonumber" },
    { IFFLAG, "tostring" },
    { IFFLAG, "type" },
    { IFFLAG, "xpcall" },
    { EOT, NULL }
};

/* NHL_BASE_ERROR - not really safe--might not want Lua to kill the process */
static struct e ct_base_error[] = {
    { IFFLAG, "assert" }, /* ok, calls error */
    { IFFLAG, "error" },  /* ok, calls G->panic */
    { NEVER, "print" },   /* not ok - calls lua_writestring/lua_writeline
                           * which write to stdout */
    { NEVER, "warn" },    /* not ok - calls lua_writestringerror which writes
                           * to stderr */
    { EOT, NULL }
};

/* NHL_BASE_META - metatable access */
static struct e ct_base_meta[] = {
    { IFFLAG, "getmetatable" },
    { IFFLAG, "rawequal" },
    { IFFLAG, "rawget" },
    { IFFLAG, "rawlen" },
    { IFFLAG, "rawset" },
    { IFFLAG, "setmetatable" },
    { EOT, NULL }
};

/* NHL_BASE_GC - questionable safety */
static struct e ct_base_iffy[] = {
    { IFFLAG, "collectgarbage" },
    { EOT, NULL }
};

/* NHL_BASE_UNSAFE - include only if required */
/* TODO: if NHL_BASE_UNSAFE is ever used, we need to wrap lua_load with
 * something to forbid mode=="b" */
static struct e ct_base_unsafe[] = {
    { IFFLAG, "dofile" },
    { IFFLAG, "loadfile" },
    { IFFLAG, "load" },
    { EOT, NULL }
};

/* no ct_co_ tables; all fns at same level of concern */
/* no ct_string_ tables; all fns at same level of concern */
/* no ct_table_ tables; all fns at same level of concern (but
   sort can take a lot of time and can't be caught by the step limit */
/* no ct_utf8_ tables; all fns at same level of concern */


/* possible ct_debug tables - likely to need changes */
static struct e ct_debug_debug[] = {
    { NEVER,  "debug" },          /* uses normal I/O so needs re-write */
    { IFFLAG, "getuservalue" },
    { NEVER,  "gethook" },        /* see sethook */
    { IFFLAG, "getinfo" },
    { IFFLAG, "getlocal" },
    { IFFLAG, "getregistry" },
    { IFFLAG, "getmetatable" },
    { IFFLAG, "getupvalue" },
    { IFFLAG, "upvaluejoin" },
    { IFFLAG, "upvalueid" },
    { IFFLAG, "setuservalue" },
    { NEVER,  "sethook" },        /* used for memory and step limits */
    { IFFLAG, "setlocal" },
    { IFFLAG, "setmetatable" },
    { IFFLAG, "setupvalue" },
    { IFFLAG, "setcstacklimit" },
    { EOT, NULL }
};
static struct e ct_debug_safe[] = {
    { IFFLAG, "traceback" },
    { EOT, NULL }
};

/* possible ct_os_ tables */
static struct e ct_os_time[] = {
    { IFFLAG, "clock" },          /* is this portable? XXX */
    { IFFLAG, "date" },
    { IFFLAG, "difftime" },
    { IFFLAG, "time" },
    { EOT, NULL }
};

static struct e ct_os_files[] = {
    { NEVER, "execute" },         /* not portable */
    { NEVER, "exit" },
    { NEVER, "getenv" },
    { IFFLAG, "remove" },
    { IFFLAG, "rename" },
    { NEVER, "setlocale" },
    { NEVER, "tmpname" },
    { EOT, NULL }
};


#define DROPIF(flag, lib, ct) \
    nhl_clearfromtable(L, !!(lflags & flag), lib, ct)

staticfn void
nhl_clearfromtable(lua_State *L, int flag, int tndx, struct e *todo)
{
    while (todo->when != EOT) {
        lua_pushnil(L);
        /* if we load the library at all, NEVER items must be erased
         * and IFFLAG items should be erased if !flag */
        if (todo->when == NEVER || !flag) {
            lua_setfield(L, tndx, todo->fnname);
        }
        todo++;
    }
}
#endif

/*
XXX
registry["org.nethack.nethack.sb.fs"][N]=
    CODEOBJECT
    {
        modepat: PATTERN,
        filepat: PATTERN
    }
CODEOBJECT
    if string then if pcall(string,mode, dir, file)
    if table then if mode matches pattern and filepat ma....
or do we use a real regex engine? (which we don't have and I just
 argued against adding)

return values from "call it":
    accept - file access granted
    reject - file access denied
    continue - try next element
    fail - error.  deny and call impossible/panic
*/

/* stack indexes:
 * -1       table to index with ename
 * params   file
 * params+1 [mode]
 */
/*
 * Problem: NetHack doesn't have a regex engine and Lua doesn't give
 *  C access to pattern matching.  There are 3 poor solutions:
 * 1. Import ~5K lines of code in a dozen files from FreeBSD. (Upside - we
 *    could use it in other places in NetHack.)
 * 2. Hack up lstrlib.c to give C direct access to the pattern matching code.
 * 3. Create a Lua state just to do pattern matching.
 * We're going to do #3.
 */
#ifdef notyet
staticfn boolean
start_luapat(void)
{
    int rv;
    /* XXX set memory and step limits */
    nhl_sandbox_info sbi = { NHL_SB_STRING, 0, 0, 0 };

    if ((luapat = nhl_init(&sbi)) == NULL)
        return FALSE;

    /* load a pattern matching function */
    rv = luaL_loadstring(
                         luapat,
              "function matches(s,p) return not not stringm.match(s,p) end");
    if (rv != LUA_OK) {
        panic("start_luapat: %d", rv);
    }
    return TRUE;
}
#endif

staticfn void
end_luapat(void)
{
    if (luapat) {
        lua_close(luapat);
        luapat = NULL;
    }
}

#ifdef notyet
staticfn int
opencheckpat(lua_State *L, const char *ename, int param)
{
    /* careful - we're using 2 different and unrelated Lua states */
    const char *string;
    int rv;

    lua_pushliteral(luapat, "matches");     /* function             -0,+1 */

    string = lua_tolstring(L, param, NULL); /* mode or filename     -0,+0 */
    lua_pushstring(luapat, string);                              /* -0,+1 */


    (void) lua_getfield(L, -1, ename);       /* pattern              -0,+1 */
    lua_pop(L, 1);                                               /* -1,+0 */
    string = lua_tolstring(L, -1, NULL);                         /* -0,+0 */
    lua_pushstring(luapat, string);                              /* -0,+1 */

    if (nhl_pcall(luapat, 2, 1)) {                               /* -3,+1 */
        /* impossible("access check internal error"); */
        return NHL_SBRV_FAIL;
    }
    rv = lua_toboolean(luapat, -1);                              /* -0,+0 */
#if 0
    if (lua_resetthread(luapat) != LUA_OK)
        return NHL_SBRV_FAIL;
is pop sufficient? XXX or wrong - look at the balance
#else
    lua_pop(luapat, 1);                                          /* -1,+0 */
#endif
    return rv ? NHL_SBRV_ACCEPT : NHL_SBRV_DENY;
}
#endif

/* put the table open uses to check its arguments on the top of the stack,
 * creating it if needed
 */
#define HOOKTBLNAME "org.nethack.nethack.sb.fs"
#ifdef notyet
static int (*io_open)(lua_State *) = NULL; /* XXX this may have to be in
                                            * struct g (gi now) TBD */
#endif

void
nhl_pushhooked_open_table(lua_State *L)
{
    int hot = lua_getfield(L, LUA_REGISTRYINDEX, HOOKTBLNAME);

    if (hot == LUA_TNONE) {
        lua_newtable(L);
        lua_pushvalue(L, -1);
        lua_setfield(L, LUA_REGISTRYINDEX, HOOKTBLNAME);
    }
}

#ifdef notyet
staticfn int
hooked_open(lua_State *L)
{
    const char *mode;
    static boolean never = TRUE;
    const char *filename;
    int params;
    int hot;

    if (never) {
        if (!start_luapat())
            return NHL_SBRV_FAIL;
        never = FALSE;
    }
    filename = luaL_checkstring(L, 1);

    /* Unlike io.open, we want to treat mode as non-optional. */
    if (lua_gettop(L) < 2) {
        lua_pushstring(L, "r");
    }
    mode = luaL_optstring(L, 2, "r");

    /* sandbox checks */
    /* Do we need some ud from the calling state to let this be different for
       each call without redoing the HO table??  Maybe for version 2. XXX */

    params = lua_gettop(L)-1;  /* point at first param */
    nhl_pushhooked_open_table(L);
    hot = lua_gettop(L);

    if (lua_type(L, hot) == LUA_TTABLE) {
        int idx;
        for (idx = 1;
             lua_pushinteger(L, idx),
                 lua_geti(L, hot, idx),
                 !lua_isnoneornil(L, -1);
             ++idx) {
            /* top of stack is our configtbl[idx] */
            switch (lua_type(L, -1)) {
                /* lots of options to expand this with other types XXX */
            case LUA_TTABLE: {
                int moderv, filerv;
                moderv = opencheckpat(L, "modepat", params+1);
                if (moderv == NHL_SBRV_FAIL)
                    return moderv;
                filerv = opencheckpat(L, "filepat", params);
                if (filerv == NHL_SBRV_FAIL)
                    return moderv;
                if (filerv == moderv) {
                    if (filerv == NHL_SBRV_DENY)
                        return NHL_SBRV_DENY;
                    if (filerv == NHL_SBRV_ACCEPT)
                        goto doopen;
                }
                break; /* try next entry */
            }
            default:
                return NHL_SBRV_FAIL;
            }
        }
    } else
        return NHL_SBRV_DENY; /* default to "no" */

 doopen:
    lua_settop(L, params + 1);
    return (*io_open)(L);
}

staticfn boolean
hook_open(lua_State *L)
{
    boolean rv = FALSE;
    if (!io_open) {
        int tos = lua_gettop(L);
        lua_pushglobaltable(L);
        if (lua_getfield(L, -1, "io") != LUA_TTABLE)
            goto out;
        lua_getfield(L, -1, "open");
        /* The only way this can happen is if someone is messing with us,
         * and I'm not sure even that is possible. */
        if (!lua_iscfunction(L, -1))
            goto out;
        /* XXX This is fragile: C11 says casting func* to void*
         * doesn't have to work, but POSIX says it does.  So it
         * _should_ work everywhere but all we can do without messing
         * around inside Lua is to try to keep the compiler quiet. */
        io_open = (int (*)(lua_State *)) lua_topointer(L, -1);
        lua_pushcfunction(L, hooked_open);
        lua_setfield(L, -1, "open");
        rv = TRUE;
 out:
        lua_settop(L, tos);
    }
    return rv;
}
#endif

DISABLE_WARNING_CONDEXPR_IS_CONSTANT

#ifdef NHL_SANDBOX
staticfn void
nhlL_openlibs(lua_State *L, uint32_t lflags)
{
    /* translate lflags from user-friendly to internal */
    if (NHL_SB_DEBUGGING & lflags) {
        lflags |= NHL_SB_DB_SAFE;
    }
    /* only for debugging the sandbox integration */
    if (NHL_SB_ALL & lflags) {
        lflags = -1;
    } else if (NHL_SB_SAFE & lflags) {
        lflags |= NHL_SB_BASE_BASE;
        lflags |= NHL_SB_COROUTINE;
        lflags |= NHL_SB_TABLE;
        lflags |= NHL_SB_STRING;
        lflags |= NHL_SB_MATH;
        lflags |= NHL_SB_UTF8;
    } else if (NHL_SB_VERSION) {
        lflags |= NHL_SB_BASE_BASE;
    }
#ifdef notyet
/*  Handling I/O is complex, so it's not available yet.  I'll
finish it if and when we need it. (keni)
    - hooked open; array of tuples of (r/w/rw/a/etc, directory pat, file pat)

{"close", io_close},    but with no args closes default output, so needs hook
{"flush", io_flush},
{"lines", io_lines},    hook due to filename
{"open", io_open},  hooked version:
    only safe if mode not present or == "r"
        or WRITEIO
    only safe if path has no slashes
        XXX probably need to be: matches port-specific list of paths
        WRITEIO needs a different list
    dlb integration?
    may need to #define l_getc (but that wouldn't hook core)
        may need to #define fopen/fread/fwrite/feof/ftell (etc?)
        ugh: lauxlib.c uses getc() below luaL_loadfilex
            override in lua.h?
        ugh: liolib.c uses getc() below g_read->test_eof
            override in lua.h?
{"read", io_read},
{"type", io_type},
{"input", io_input},    safe with a complex hook, but may be needed for read?
WRITEIO:    needs changes to hooked open?
{"output", io_output},  do we want to allow access to default output?
  {"write", io_write},
UNSAFEIO:
  {"popen", io_popen},
  {"tmpfile", io_tmpfile},
*/
#endif

    if (lflags & NHL_SB_BASEMASK) {
        int baselib;
        /* load the entire library ... */
        luaL_requiref(L, LUA_GNAME, luaopen_base, 1);

        baselib = lua_gettop(L);

        /* ... and remove anything unsupported or not requested */
        DROPIF(NHL_SB_BASE_BASE, baselib, ct_base_base);
        DROPIF(NHL_SB_BASE_ERROR, baselib, ct_base_error);
        DROPIF(NHL_SB_BASE_META, baselib, ct_base_meta);
        DROPIF(NHL_SB_BASE_GC, baselib, ct_base_iffy);
        DROPIF(NHL_SB_BASE_UNSAFE, baselib, ct_base_unsafe);

        lua_pop(L, 1);
    }

    if (lflags & NHL_SB_COROUTINE) {
        luaL_requiref(L, LUA_COLIBNAME, luaopen_coroutine, 1);
        lua_pop(L, 1);
    }
    if (lflags & NHL_SB_TABLE) {
        luaL_requiref(L, LUA_TABLIBNAME, luaopen_table, 1);
        lua_pop(L, 1);
    }
#ifdef notyet
    if (lflags & NHL_SB_IO) {
        luaL_requiref(L, LUA_IOLIBNAME, luaopen_io, 1);
        lua_pop(L, 1);
        if (!hook_open(L))
            panic("can't hook io.open");
    }
#endif
    if (lflags & NHL_SB_OSMASK) {
        int oslib;
        luaL_requiref(L, LUA_OSLIBNAME, luaopen_os, 1);
        oslib = lua_gettop(L);
        DROPIF(NHL_SB_OS_TIME, oslib, ct_os_time);
        DROPIF(NHL_SB_OS_FILES, oslib, ct_os_files);
        lua_pop(L, 1);
    }

    if (lflags & NHL_SB_STRING) {
        luaL_requiref(L, LUA_STRLIBNAME, luaopen_string, 1);
        lua_pop(L, 1);
    }
    if (lflags & NHL_SB_MATH) {
        luaL_requiref(L, LUA_MATHLIBNAME, luaopen_math, 1);
        /* XXX Note that math.random uses Lua's built-in xoshiro256**
         * algorithm regardless of what the rest of the game uses.
         * Fixing this would require changing lmathlib.c. */
        lua_pop(L, 1);
    }
    if (lflags & NHL_SB_UTF8) {
        luaL_requiref(L, LUA_UTF8LIBNAME, luaopen_utf8, 1);
        lua_pop(L, 1);
    }
    if (lflags & NHL_SB_DBMASK) {
        int dblib;
        luaL_requiref(L, LUA_DBLIBNAME, luaopen_debug, 1);
        dblib = lua_gettop(L);
        DROPIF(NHL_SB_DB_DB, dblib, ct_debug_debug);
        DROPIF(NHL_SB_DB_SAFE, dblib, ct_debug_safe);
        lua_pop(L, 1);
    }
}
#endif

RESTORE_WARNING_CONDEXPR_IS_CONSTANT

staticfn void *
nhl_alloc(void *ud, void *ptr, size_t osize UNUSED, size_t nsize)
{
    nhl_user_data *nud = ud;

    if (nsize == 0) {
        if (ptr != NULL) {
            free(ptr);
        }
        return NULL;
    }

    /* Check nud->L because it will be NULL during state init. */
    if (nud && nud->L && nud->memlimit) { /* this state is size limited */
        if (nhl_getmeminuse(nud->L) > nud->memlimit)
            return NULL;
    }

    return re_alloc(ptr, (unsigned) nsize);
}

DISABLE_WARNING_UNREACHABLE_CODE

staticfn int
nhl_panic(lua_State *L)
{
    const char *msg = lua_tostring(L, -1);

    if (msg == NULL)
        msg = "error object is not a string";
    panic("unprotected error in call to Lua API (%s)\n", msg);
    /*NOTREACHED*/
    return 0; /* return to Lua to abort */
}

RESTORE_WARNING_UNREACHABLE_CODE

/* called when lua issues a warning message; the text of the message
   is passed to us in pieces across multiple function calls */
staticfn void
nhl_warn(
    void *userdata UNUSED,
    const char *msg_fragment,
    int to_be_continued) /* 0: last fragment; 1: more to come */
{
    size_t fraglen, buflen = strlen(gl.lua_warnbuf);

    if (msg_fragment && buflen < sizeof gl.lua_warnbuf - 1) {
        fraglen = strlen(msg_fragment);
        if (buflen + fraglen > sizeof gl.lua_warnbuf - 1)
            fraglen = sizeof gl.lua_warnbuf - 1 - buflen;
        (void) strncat(gl.lua_warnbuf, msg_fragment, fraglen);
    }
    if (!to_be_continued) {
        paniclog("[lua]", gl.lua_warnbuf);
        gl.lua_warnbuf[0] = '\0';
    }
}

#ifdef NHL_SANDBOX
staticfn void
nhl_hookfn(lua_State *L, lua_Debug *ar UNUSED)
{
    nhl_user_data *nud;

    (void) lua_getallocf(L, (void **) &nud);

    if (nud->steps <= NHL_SB_STEPSIZE)
        longjmp(nud->jb, 1);

    nud->steps -= NHL_SB_STEPSIZE;
    nud->statctr++;
}
#endif

staticfn lua_State *
nhlL_newstate(nhl_sandbox_info *sbi, const char *name)
{
    nhl_user_data *nud = 0;

    if (sbi->memlimit || sbi->steps || sbi->perpcall) {
        nud = nhl_alloc(NULL, NULL, 0, sizeof (struct nhl_user_data));
        if (!nud)
            return 0;
        nud->L = NULL;
        nud->memlimit = sbi->memlimit;
#ifdef NHL_SANDBOX
        nud->pcall_depth = 0;
#endif
        nud->perpcall = 0; /* set up below, if needed */
        nud->steps = 0;
        nud->osteps = 0;
        nud->flags = sbi->flags; /* save reporting flags */
        nud->statctr = 0;

        if (name) {
            nud->name = name;
        }
        nud->sid = ++gl.lua_sid;
    }

    lua_State *L = lua_newstate(nhl_alloc, nud , 0);
    if (!L)
        panic("NULL lua_newstate");

    if(nud) nud->L = L;
    lua_atpanic(L, nhl_panic);
    lua_setwarnf(L, nhl_warn, L);

#ifdef NHL_SANDBOX
    if (nud && (sbi->steps || sbi->perpcall)) {
        if (sbi->steps && sbi->perpcall)
            impossible("steps and perpcall both non-zero");
        if (sbi->perpcall) {
            nud->perpcall = sbi->perpcall;
        } else {
            nud->steps = sbi->steps;
            nud->osteps = sbi->steps;
        }
        lua_sethook(L, nhl_hookfn, LUA_MASKCOUNT, NHL_SB_STEPSIZE);
    }
#endif

    return L;
}

#endif /* !SFCTOOL */

/*
(See end of comment for conclusion.)
to make packages safe, we need something like:
    if setuid/setgid (but does NH drop privs before we can check? TBD)
        unsetenv LUA_CPATH, LUA_CPATH_5_4 (and this needs to change with
          version) maybe more
    luaopen_package calls getenv
        unsetenv(LUA_PATH_VAR)
        unsetenv(LUA_CPATH_VAR)
        unsetenv(LUA_PATH_VAR LUA_VERSUFFIX)
        unsetenv(LUA_CPATH_VAR LUA_VERSUFFIX)
                    package.config
                    oackage[fieldname] = path
            NB: LUA_PATH_DEFAULT and LUA_CPATH_DEFAULT must be safe
                or we must setenv LUA_PATH_VAR and LUA_CPATH_VAR to something
                safe
            or we could just clean out the searchers table?
                package.searchers[preload,Lua,C,Croot]
also, can setting package.path to something odd get Lua to load files
 it shouldn't? (see docs package.searchers)
set (and disallow changing) package.cpath (etc?)
loadlib.c:
    lsys_load -> dlopen     Kill with undef LUA_USE_DLOPEN LUA_DL_DLL
    searchpath -> readable -> fopen
        <- ll_searchpath
        <- findfile <- {searchers C, Croot, Lua}
Probably the best thing to do is replace G.require with our own function
that does whatever it is we need and completely ignore the package library.
*/
/*
TODO:
docs
unfinished functionality & design
commit, cleanup, commit with SHA1 of full code version
BUT how do we compact the current history?
    new branch, then compress there
XXX
*/

/*nhlua.c*/
