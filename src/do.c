/* $NHDT-Header: NetHack 5.0 do.c 2026/10/17_14:49:13 NetHack-5.0:1.416 $ */
/* Copyright (c) Stichting Mathematisch Centrum, Amsterdam, 1985. */
/*-Copyright (c) Derek S. Ray, 2015. */
/* NetHack may be freely redistributed.  See license for details. */

/* Contains code for 'd', 'D' (drop), '>', '<' (up, down) */

#include "hack.h"

staticfn boolean teleport_sink(void);
staticfn void dosinkring(struct obj *);
staticfn int drop(struct obj *);
staticfn int menudrop_split(struct obj *, long);
staticfn boolean engulfer_digests_food(struct obj *);
staticfn boolean danger_uprops(void);
staticfn int wipeoff(void);
staticfn int menu_drop(int);
staticfn boolean u_stuck_cannot_go(const char *);
staticfn void climbed_up_msg(boolean);
staticfn NHFILE *currentlevel_rewrite(void);
staticfn void familiar_level_msg(void);
staticfn const char *level_shown(char *, size_t, const char *);
staticfn void final_level(void);
staticfn void temperature_change_msg(schar);
staticfn boolean better_not_try_to_drop_that(struct obj *);

    /* static boolean badspot(coordxy,coordxy); */

/* the #drop command: drop one inventory item */
int
dodrop(void)
{
    int result;

    if (*u.ushops)
        sellobj_state(SELL_DELIBERATE);
    result = drop(getobj("drop", any_obj_ok,
                         GETOBJ_PROMPT | GETOBJ_ALLOWCNT));
    if (*u.ushops)
        sellobj_state(SELL_NORMAL);
    if (result)
        reset_occupations();

    return result;
}

/* Called when a boulder is dropped, thrown, or pushed.  If it ends up
 * in a pool, it either fills the pool up or sinks away.  In either case,
 * it's gone for good...  If the destination is not a pool, returns FALSE.
 */
boolean
boulder_hits_pool(
    struct obj *otmp, /* the object falling into a pool or water or lava */
    coordxy rx, coordxy ry, /* coordinates of the pool */
    boolean pushing)  /* for a boulder, whether or not it is being pushed */
{
    if (!otmp || otmp->otyp != BOULDER) {
        impossible("Not a boulder?");
    } else if (is_pool_or_lava(rx, ry)) {
        boolean lava = is_lava(rx, ry), fills_up;
        const char *what = waterbody_name(rx, ry);
        schar ltyp = levl[rx][ry].typ;
        int chance = rn2(10); /* water: 90%; lava: 10% */
        struct monst *mtmp;

        /* chance for boulder to fill pool:  Plane of Water==0%,
           lava 10%, wall of water==50%, other water==90% */
        fills_up = Is_waterlevel(&u.uz) ? FALSE
                   : IS_WATERWALL(ltyp) ? (chance < 5)
                     : lava ? (chance == 0) : (chance != 0);

        if (fills_up) {
            struct trap *ttmp = t_at(rx, ry);

            if (ltyp == DRAWBRIDGE_UP) {
                levl[rx][ry].drawbridgemask &= ~DB_UNDER; /* clear lava */
                levl[rx][ry].drawbridgemask |= DB_FLOOR;
            } else {
                levl[rx][ry].typ = ROOM, levl[rx][ry].flags = 0;
                recalc_block_point(rx, ry);
            }
            /* 5.0: normally DEADMONSTER() is used when traversing the fmon
               list--dead monsters usually aren't still at specific map
               locations; however, if ice melts causing a giant to drown,
               that giant would still be on the map when it drops inventory;
               if it was carrying a boulder which now fills the pool, 'mtmp'
               will be dead here; killing it again would yield impossible
               "dmonsfree: N removed doesn't match N+1 pending" when other
               monsters have finished their current turn */
            if ((mtmp = m_at(rx, ry)) != 0 && !DEADMONSTER(mtmp)
                && !m_in_air(mtmp))
                mondied(mtmp);

            if (ttmp)
                (void) delfloortrap(ttmp);
            bury_objs(rx, ry);

            newsym(rx, ry);
            if (pushing) {
                char whobuf[BUFSZ];

                Strcpy(whobuf, "you");
                if (u.usteed)
                    Strcpy(whobuf, y_monnam(u.usteed));
                if (!u.usteed)
                    pline("You push %s into the %s.", the(xname(otmp)),
                          what);
                else if (!strcmp(vtense(whobuf, "push"), "push"))
                    pline("%s push %s into the %s.", upstart(whobuf),
                          the(xname(otmp)), what);
                else
                    pline("%s pushes %s into the %s.", upstart(whobuf),
                          the(xname(otmp)), what);
                if (flags.verbose && !Blind)
                    pline("Now you can cross it!");
                /* no splashing in this case */
            }
        }
        if (!fills_up || !pushing) { /* splashing occurs */
            if (!u.uinwater) {
                if (pushing ? !Blind : cansee(rx, ry)) {
                    if (fills_up)
                        There("is a large splash as %s fills the %s.",
                              the(xname(otmp)), what);
                    else
                        There("is a large splash as %s falls into the %s.",
                              the(xname(otmp)), what);
                } else if (!Deaf) {
                    if (lava) {
                        Soundeffect(se_sizzling, 100);
                    } else {
                        Soundeffect(se_splash, 100);
                    }
                    You_hear(lava ? "a sizzling splash." : "a splash.");
                }
                wake_nearto(rx, ry, 40);
            }

            if (fills_up && u.uinwater && distu(rx, ry) == 0) {
                set_uinwater(0); /* u.uinwater = 0 */
                docrt();
                gv.vision_full_recalc = 1;
                You("find yourself on dry land again!");
            } else if (lava && next2u(rx, ry)) {
                int dmg;

                You(Fire_resistance ? "are hit by molten %s."
                                    : "are hit by molten %s!",
                    hliquid("lava"));
                burn_away_slime();
                dmg = d((Fire_resistance ? 1 : 3), 6);
                losehp(
                    Maybe_Adjust_Phys(dmg, STRANGE_OBJECT), /* lava damage */
                       "molten lava", KILLED_BY);
            } else if (!fills_up && flags.verbose
                       && (pushing ? !Blind : cansee(rx, ry))) {
                pline("It sinks without a trace!");
            }
        }

        /* boulder is now gone */
        if (pushing)
            useupf(otmp, otmp->quan);
        else
            obfree(otmp, (struct obj *) 0);
        return TRUE;
    }
    return FALSE;
}

/* Used for objects which sometimes do special things when dropped; must be
 * called with the object not in any chain.  Returns TRUE if the object goes
 * away.
 */
boolean
flooreffects(
    struct obj *obj,      /* the object landing on the floor */
    coordxy x, coordxy y, /* map coordinates for spot where it is landing */
    const char *verb)     /* "fall", "drop", "land", &c */
{
    struct trap *t;
    struct monst *mtmp;
    struct obj *otmp;
    coord save_bhitpos;
    boolean tseen;
    int ttyp = NO_TRAP, res = FALSE;

    if (obj->where != OBJ_FREE)
        panic("flooreffects: obj not free");

    /* make sure things like water_damage() have no pointers to follow */
    obj->nobj = obj->nexthere = (struct obj *) 0;
    /* erode_obj() (called from water_damage() or lava_damage()) needs
       bhitpos, but that was screwing up wand zapping that called us from
       rloco(), so we now restore bhitpos before we return */
    save_bhitpos = gb.bhitpos;
    gb.bhitpos.x = x, gb.bhitpos.y = y;

    if (obj->otyp == BOULDER && boulder_hits_pool(obj, x, y, FALSE)) {
        res = TRUE;
    } else if (obj->otyp == BOULDER && (t = t_at(x, y)) != 0
               && (is_pit(t->ttyp) || is_hole(t->ttyp))) {
        ttyp = t->ttyp;
        tseen = t->tseen ? TRUE : FALSE;
        if (((mtmp = m_at(x, y)) && mtmp->mtrapped)
            || (u.utrap && u_at(x,y))) {
            if (*verb && (cansee(x, y) || distu(x, y) == 0)) {
                boolean fell = !strcmp(verb, "fall"),
                        dropped = !strcmp(verb, "drop");

                /* other verbs, a boulder dropped on a monster and one that
                   a blind hero notices falling on a monster keep the
                   composed sentence */
                if (mtmp && fell && !Blind)
                    pline("The boulder falls into the pit.");
                else if (!mtmp && fell)
                    pline(Blind ? "A boulder falls into the pit with you."
                                : "The boulder falls into the pit with you.");
                else if (!mtmp && dropped)
                    pline(Blind ? "A boulder drops into the pit with you."
                                : "The boulder drops into the pit with you.");
                else
                    pline("%s boulder %s into the pit%s.",
                          Blind ? "A" : "The",
                          vtense((const char *) 0, verb),
                          mtmp ? "" : " with you");
            }
            if (mtmp) {
                if (!passes_walls(mtmp->data) && !throws_rocks(mtmp->data)) {
                    /* dieroll was rnd(20); 1: maximum chance to hit
                       since trapped target is a sitting duck */
                    int damage, dieroll = 1;

                    /* As of 3.6.2: this was calling hmon() unconditionally
                       so always credited/blamed the hero but the boulder
                       might have been thrown by a giant or launched by
                       a rolling boulder trap triggered by a monster or
                       dropped by a scroll of earth read by a monster */
                    if (svc.context.mon_moving) {
                        /* normally we'd use ohitmon() but it can call
                           drop_throw() which calls flooreffects() */
                        damage = dmgval(obj, mtmp);
                        mtmp->mhp -= damage;
                        if (DEADMONSTER(mtmp)) {
                            if (canspotmon(mtmp))
                                pline((nonliving(mtmp->data)
                                       || is_vampshifter(mtmp))
                                      ? "%s is destroyed!"
                                      : "%s is killed!", Monnam(mtmp));
                            mondied(mtmp);
                        }
                    } else {
                        (void) hmon(mtmp, obj, HMON_THROWN, dieroll);
                    }
                    if (!DEADMONSTER(mtmp) && !is_whirly(mtmp->data))
                        res = FALSE; /* still alive, boulder still intact */
                    nhUse(res);
                }
                mtmp->mtrapped = 0;
            } else {
                if (!Passes_walls && !throws_rocks(gy.youmonst.data)) {
                    losehp(Maybe_Adjust_Phys(rnd(15), BOULDER),
                           "squished under a boulder", NO_KILLER_PREFIX);
                    goto deletedwithboulder;
                } else
                    reset_utrap(TRUE);
            }
        }
        if (*verb) {
            if (Blind && u_at(x, y)) {
                Soundeffect(se_crashing_boulder, 100);
                You_hear("a CRASH! beneath you.");
            } else if (!Blind && cansee(x, y)) {
                if (ttyp == TRAPDOOR)
                    pline_The(!tseen ? "boulder triggers and plugs a trap door."
                                     : "boulder plugs a trap door.");
                else
                    pline_The((ttyp == HOLE) ? "boulder plugs a hole."
                                             : "boulder fills a pit.");
            } else {
                Soundeffect(se_boulder_drop, 100);
                if (!strcmp(verb, "fall"))
                    You_hear("a boulder fall.");
                else if (!strcmp(verb, "drop"))
                    You_hear("a boulder drop.");
                else if (!strcmp(verb, "land"))
                    You_hear("a boulder land.");
                else if (!strcmp(verb, "settle"))
                    You_hear("a boulder settle.");
                else
                    You_hear("a boulder %s.", verb);
            }
        }
        /*
         * Note:  trap might have gone away via ((hmon -> killed -> xkilled)
         *  || mondied) -> mondead -> m_detach -> fill_pit.
         */
 deletedwithboulder:
        /* creating a pit in ice results in that ice being turned into
           floor so we shouldn't need any special ice handing here */
        if ((t = t_at(x, y)) != 0) {
            (void) delfloortrap(t);
            if (u.utrap && u_at(x, y))
                reset_utrap(FALSE);
        }
        useupf(obj, 1L);
        bury_objs(x, y);
        newsym(x, y);
        res = TRUE;
    } else if (is_lava(x, y)) {
        res = lava_damage(obj, x, y);
    } else if (is_pool(x, y)) {
        /* Reasonably bulky objects (arbitrary) splash when dropped.
         * If you're floating above the water even small things make
         * noise.  Stuff dropped near fountains always misses */
        if ((Blind || (Levitation || Flying)) && !Deaf && u_at(x, y)) {
            if (!Underwater) {
                if (weight(obj) > WT_SPLASH_THRESHOLD) {
                    pline("Splash!");
                } else if (Levitation || Flying) {
                    pline("Plop!");
                }
            }
            map_background(x, y, 0);
            newsym(x, y);
        }
        res = water_damage(obj, NULL, FALSE) == ER_DESTROYED;
    } else if (u_at(x, y) && (t = t_at(x, y)) != 0
               && (uteetering_at_seen_pit(t) || uescaped_shaft(t))) {
        if (is_pit(t->ttyp)) {
            if (Blind && !Deaf) {
                Soundeffect(se_item_tumble_downwards, 50);
                You_hear("%s tumble downwards.", the(xname(obj)));
            } else {
                /* Tobjnam() with no verb gives "The <obj>" */
                if (is_plural(obj))
                    pline(t->madeby_u ? "%s tumble into your pit."
                                      : "%s tumble into the pit.",
                          Tobjnam(obj, (char *) 0));
                else
                    pline(t->madeby_u ? "%s tumbles into your pit."
                                      : "%s tumbles into the pit.",
                          Tobjnam(obj, (char *) 0));
            }
        } else if (ship_object(obj, x, y, FALSE)) {
            /* ship_object will print an appropriate "the item falls
             * through the hole" message, so no need to do it here. */
            res = TRUE;
        }
    } else if (obj->globby) {
        struct obj *globbyobj = obj;  /* allow obj to be nonnull arg */

        /* Globby things like puddings might stick together */
        while (globbyobj
               && (otmp = obj_nexto_xy(globbyobj, x, y, TRUE)) != 0) {
            pudding_merge_message(globbyobj, otmp);
            /* intentionally not getting the melded object; obj_meld may set
             * obj to null. */
            (void) obj_meld(&globbyobj, &otmp);
        }
        res = (boolean) !globbyobj;
    } else if (svc.context.mon_moving && IS_ALTAR(levl[x][y].typ)
               && cansee(x,y)) {
        doaltarobj(obj);
    } else if (obj->oclass == POTION_CLASS && svl.level.flags.temperature > 0
               && (levl[x][y].typ == ROOM || levl[x][y].typ == CORR)) {
        /* Potions are sometimes destroyed when landing on very hot
           ground. The basic odds are 50% for nonblessed potions and
           30% for blessed potions; if you have handled the object
           (i.e. it is or was yours), these odds are adjusted by Luck
           (each Luck point affects them by 2%). Artifact potions
           would not be affected, if any existed.

           Oil is not affected because its boiling point (and flash
           point) are higher than that of water. For example, whale
           oil, one of the substances traditionally used in oil lamps,
           can survive over 100 degrees Centigrade more heat than
           water can.*/
        if (cansee(x,y)) {
            /* unconditional "ground" is safe as this only runs for
               room and corridor tiles */
            pline(is_plural(obj) ? "%s heat up as they hit the hot ground."
                                 : "%s heats up as it hits the hot ground.",
                  Tobjnam(obj, (char *) 0));
        }

        int survival_chance = obj->blessed ? 70 : 50;
        if (obj->invlet)
            survival_chance += Luck * 2;
        if (obj->otyp == POT_OIL)
            survival_chance = 100;

        if (!obj_resists(obj, survival_chance, 100)) {
            if (cansee(x,y)) {
                pline(is_plural(obj) ? "They shatter from the heat!"
                                     : "It shatters from the heat!");
            } else {
                You_hear("a shattering noise.");
            }
            breakobj(obj, x, y, FALSE, FALSE);
            res = TRUE;
        }
    }

    gb.bhitpos = save_bhitpos;
    return res;
}

/* obj is an object dropped on an altar */
void
doaltarobj(struct obj *obj)
{
    if (Blind)
        return;

    if (obj->oclass != COIN_CLASS) {
        /* KMH, conduct */
        if (!svc.context.mon_moving && !u.uconduct.gnostic++)
            livelog_printf(LL_CONDUCT,
                           "eschewed atheism, by dropping %s on an altar",
                           i18n_logobj(doname, obj));
    } else {
        /* coins don't have bless/curse status */
        obj->blessed = obj->cursed = 0;
    }

    if (obj->blessed || obj->cursed) {
        There("is %s flash as %s %s the altar.",
              an(hcolor(obj->blessed ? NH_AMBER : NH_BLACK)), doname(obj),
              otense(obj, "hit"));
        if (!Hallucination)
            obj->bknown = 1; /* ok to bypass set_bknown() */
    } else {
        pline("%s %s on the altar.", Doname2(obj), otense(obj, "land"));
        if (obj->oclass != COIN_CLASS)
            obj->bknown = 1; /* ok to bypass set_bknown() */
    }
}

/* If obj is neither formally identified nor informally called something
 * already, prompt the player to call its object type. */
void
trycall(struct obj *obj)
{
    if (!objects[obj->otyp].oc_name_known && !objects[obj->otyp].oc_uname)
        docall(obj);
}

/* Transforms the sink at the player's position into
   a fountain, throne, altar or grave. */
void
polymorph_sink(void)
{
    uchar sym = S_sink;
    boolean sinklooted;
    int algn;

    if (levl[u.ux][u.uy].typ != SINK)
        return;

    sinklooted = levl[u.ux][u.uy].looted != 0;
    /* svl.level.flags.nsinks--; // set_levltyp() will update this */
    levl[u.ux][u.uy].flags = 0;
    switch (rn2(4)) {
    default:
    case 0:
        sym = S_fountain;
        set_levltyp(u.ux, u.uy, FOUNTAIN); /* updates level.flags.nfountains */
        levl[u.ux][u.uy].blessedftn = 0;
        if (sinklooted)
            SET_FOUNTAIN_LOOTED(u.ux, u.uy);
        break;
    case 1:
        sym = S_throne;
        set_levltyp(u.ux, u.uy, THRONE);
        if (sinklooted)
            levl[u.ux][u.uy].looted = T_LOOTED;
        break;
    case 2:
        sym = S_altar;
        set_levltyp(u.ux, u.uy, ALTAR);
        /* 3.6.3: this used to pass 'rn2(A_LAWFUL + 2) - 1' to
           Align2amask() but that evaluates its argument more than once */
        algn = rn2(3) - 1; /* -1 (A_Cha) or 0 (A_Neu) or +1 (A_Law) */
        levl[u.ux][u.uy].altarmask = ((Inhell && rn2(3)) ? AM_NONE
                                      : Align2amask(algn));
        break;
    case 3:
        sym = S_room;
        set_levltyp(u.ux, u.uy, ROOM);
        make_grave(u.ux, u.uy, (char *) 0);
        if (levl[u.ux][u.uy].typ == GRAVE)
            sym = S_grave;
        break;
    }
    /* give message even if blind; we know we're not levitating,
       so can feel the outcome even if we can't directly see it */
    if (levl[u.ux][u.uy].typ != ROOM)
        pline_The("sink transforms into %s!", an(cmap_name(sym)));
    else
        pline_The("sink vanishes.");
    newsym(u.ux, u.uy);
}

/* Teleports the sink at the player's position;
   return True if sink teleported. */
staticfn boolean
teleport_sink(void)
{
    coordxy cx, cy;
    unsigned alreadylooted;
    int trycnt = 0;

    do {
#if 0   /* this isn't incorrect but it is extremely unlikely that spots
         * on the level's edge will be ROOM so picking such wastes tries */
        cx = rnd(COLNO - 1);           /* 1..COLNO-1 */
        cy = rn2(ROWNO);               /* 0..ROWNO-1 */
#else   /* use this instead */
        cx = 1 + rnd((COLNO - 1) - 2); /* 2..COLNO-2 */
        cy = 1 + rn2(ROWNO - 2);       /* 1..ROWNO-2 */
#endif
        if (levl[cx][cy].typ == ROOM
            && !t_at(cx, cy) && !engr_at(cx, cy)
            && (!cansee(cx, cy) || distu(cx, cy) > 3 * 3)) {
            /* this ends up having set_levltyp() count all sinks and
               fountains on the level twice but that is not a problem */
            alreadylooted = levl[u.ux][u.uy].looted;
            /* remove old sink */
            set_levltyp(u.ux, u.uy, ROOM); /* was SINK so updates nsinks */
            levl[u.ux][u.uy].looted = 0;
            newsym(u.ux, u.uy);
            /* create sink at new position */
            set_levltyp(cx, cy, SINK); /* now SINK so also updates nsinks */
            levl[cx][cy].looted = alreadylooted ? 1 : 0;
            newsym(cx, cy);
            return TRUE;
        }
    } while (++trycnt < 200);

    return FALSE;
}

/* obj is a ring being dropped over a kitchen sink */
staticfn void
dosinkring(struct obj *obj)
{
    struct obj *otmp, *otmp2;
    boolean ideed = TRUE;
    boolean nosink = FALSE;

    You("drop %s down the drain.", doname(obj));
    obj->in_use = TRUE;  /* block free identification via interrupt */
    switch (obj->otyp) { /* effects that can be noticed without eyes */
    case RIN_SEARCHING:
        You("thought %s got lost in the sink, but there it is!", yname(obj));
        goto giveback;
    case RIN_SLOW_DIGESTION:
        pline_The("ring is regurgitated!");
 giveback:
        obj->in_use = FALSE;
        dropx(obj);
        trycall(obj);
        return;
    case RIN_LEVITATION:
        pline_The("sink quivers upward for a moment.");
        break;
    case RIN_POISON_RESISTANCE:
        You("smell rotten %s.", fruitnames_i18n());
        break;
    case RIN_AGGRAVATE_MONSTER:
        if (Hallucination)
            pline("Several %s buzz angrily around the sink.",
                  i18n_species(rndmonnam(NULL), TRUE));
        else
            pline("Several flies buzz angrily around the sink.");
        break;
    case RIN_SHOCK_RESISTANCE:
        pline("Static electricity surrounds the sink.");
        break;
    case RIN_CONFLICT:
        Soundeffect(se_drain_noises, 50);
        You_hear("loud noises coming from the drain.");
        break;
    case RIN_SUSTAIN_ABILITY: /* KMH */
        pline_The("%s flow seems fixed.", hliquid("water"));
        break;
    case RIN_GAIN_STRENGTH:
        pline_The((obj->spe < 0) ? "%s flow seems weaker now."
                                 : "%s flow seems stronger now.",
                  hliquid("water"));
        break;
    case RIN_GAIN_CONSTITUTION:
        pline_The((obj->spe < 0) ? "%s flow seems lesser now."
                                 : "%s flow seems greater now.",
                  hliquid("water"));
        break;
    case RIN_INCREASE_ACCURACY: /* KMH */
        pline_The((obj->spe < 0) ? "%s flow misses the drain."
                                 : "%s flow hits the drain.",
                  hliquid("water"));
        break;
    case RIN_INCREASE_DAMAGE:
        pline_The((obj->spe < 0) ? "water's force seems smaller now."
                                 : "water's force seems greater now.");
        break;
    case RIN_HUNGER:
        ideed = FALSE;
        for (otmp = svl.level.objects[u.ux][u.uy]; otmp; otmp = otmp2) {
            otmp2 = otmp->nexthere;
            if (otmp != uball && otmp != uchain
                && !obj_resists(otmp, 1, 99)) {
                if (!Blind) {
                    pline("Suddenly, %s %s from the sink!", doname(otmp),
                          otense(otmp, "vanish"));
                    ideed = TRUE;
                }
                delobj(otmp);
            }
        }
        break;
    case MEAT_RING:
        /* Not the same as aggravate monster; besides, it's obvious. */
        pline("Several flies buzz around the sink.");
        break;
    case RIN_TELEPORTATION:
        nosink = teleport_sink();
        /* give message even if blind; we know we're not levitating,
           so can feel the outcome even if we can't directly see it */
        pline_The(nosink ? "sink vanishes." : "sink momentarily vanishes.");
        ideed = FALSE;
        break;
    case RIN_POLYMORPH:
        polymorph_sink();
        nosink = TRUE;
        /* for S_room case, same message as for teleportation is given */
        ideed = (levl[u.ux][u.uy].typ != ROOM);
        break;
    default:
        ideed = FALSE;
        break;
    }
    if (!Blind && !ideed) {
        ideed = TRUE;
        switch (obj->otyp) { /* effects that need eyes */
        case RIN_ADORNMENT:
            pline_The("faucets flash brightly for a moment.");
            break;
        case RIN_REGENERATION:
            pline_The("sink looks as good as new.");
            break;
        case RIN_INVISIBILITY:
            You("don't see anything happen to the sink.");
            break;
        case RIN_FREE_ACTION:
            You_see("the ring slide right down the drain!");
            break;
        case RIN_SEE_INVISIBLE:
            You_see(Hallucination ? "some oxygen molecules in the sink."
                                  : "some air in the sink.");
            break;
        case RIN_STEALTH:
            pline_The("sink seems to blend into the floor for a moment.");
            break;
        case RIN_FIRE_RESISTANCE:
            pline_The("hot %s faucet flashes brightly for a moment.",
                      hliquid("water"));
            break;
        case RIN_COLD_RESISTANCE:
            pline_The("cold %s faucet flashes brightly for a moment.",
                      hliquid("water"));
            break;
        case RIN_PROTECTION_FROM_SHAPE_CHAN:
            pline_The("sink looks nothing like a fountain.");
            break;
        case RIN_PROTECTION:
            pline_The("sink glows %s for a moment.",
                      hcolor((obj->spe < 0) ? NH_BLACK : NH_SILVER));
            break;
        case RIN_WARNING:
            pline_The("sink glows %s for a moment.", hcolor(NH_WHITE));
            break;
        case RIN_TELEPORT_CONTROL:
            pline_The("sink looks like it is being beamed aboard somewhere.");
            break;
        case RIN_POLYMORPH_CONTROL:
            pline_The(
                  "sink momentarily looks like a regularly erupting geyser.");
            break;
        default:
            break;
        }
    }
    if (ideed) {
        trycall(obj);
    } else if (!nosink) {
        Soundeffect(se_ring_in_drain, 50);
        You_hear("the ring bouncing down the drainpipe.");
    }
    if (!rn2(20) && !nosink) {
        pline_The("sink backs up, leaving %s.", doname(obj));
        obj->in_use = FALSE;
        dropx(obj);
    } else if (!rn2(5)) {
        freeinv(obj);
        obj->in_use = FALSE;
        obj->ox = u.ux;
        obj->oy = u.uy;
        add_to_buried(obj);
    } else
        useup(obj);
}

/* some common tests when trying to drop or throw items */
boolean
canletgo(struct obj *obj, const char *word)
{
    if (obj->owornmask & (W_ARMOR | W_ACCESSORY)) {
        if (*word)
            Norep(!strcmp(word, "throw")
                  ? "You cannot throw something you are wearing."
                  : "You cannot drop something you are wearing.");
        return FALSE;
    }
    if (obj == uwep && welded(uwep)) {
        /* no weldmsg(), so uwep->bknown might become set silently
           if word is "" */
        if (*word) {
            const char *hand = body_part(HAND);

            if (bimanual(uwep))
                hand = makeplural(hand);
            Norep(!strcmp(word, "throw")
                  ? "You cannot throw something welded to your %s."
                  : "You cannot drop something welded to your %s.", hand);
        }
        return FALSE;
    }
    if (obj->otyp == LOADSTONE && obj->cursed) {
        /* getobj() kludge sets corpsenm to user's specified count
           when refusing to split a stack of cursed loadstones */
        if (*word) {
            boolean thr = !strcmp(word, "throw"), drp = !strcmp(word, "drop");

            /* getobj() ignores a count for throwing since that is
               implicitly forced to be 1; replicate its kludge... */
            if (thr && obj->quan > 1L)
                obj->corpsenm = 1;
            /* a count with a single stone, or another word, keeps the
               composed sentence */
            if ((thr || drp) && obj->quan == 1L && !obj->corpsenm)
                pline(thr ? "For some reason, you cannot throw the stone!"
                          : "For some reason, you cannot drop the stone!");
            else if (drp && !obj->corpsenm)
                pline("For some reason, you cannot drop the stones!");
            else if (drp && obj->quan > 1L)
                pline("For some reason, you cannot drop any of the stones!");
            else if (thr && obj->quan > 1L)
                pline("For some reason, you cannot throw any of the stones!");
            else
                pline("For some reason, you cannot %s%s the stone%s!", word,
                      obj->corpsenm ? " any of" : "", plur(obj->quan));
        }
        obj->corpsenm = 0; /* reset */
        set_bknown(obj, 1);
        return FALSE;
    }
    if (obj->otyp == LEASH && obj->leashmon != 0) {
        if (*word)
            pline_The("leash is tied around your %s.", body_part(HAND));
        return FALSE;
    }
    if (obj->owornmask & W_SADDLE) {
        if (*word)
            You(!strcmp(word, "throw")
                ? "cannot throw something you are sitting on."
                : "cannot drop something you are sitting on.");
        return FALSE;
    }
    return TRUE;
}

staticfn int
drop(struct obj *obj)
{
    if (!obj)
        return ECMD_FAIL;
    if (!canletgo(obj, "drop"))
        return ECMD_FAIL;
    if (obj->otyp == CORPSE && better_not_try_to_drop_that(obj))
        return ECMD_FAIL;
    if (obj == uwep) {
        if (welded(uwep)) {
            weldmsg(obj);
            return ECMD_FAIL;
        }
        setuwep((struct obj *) 0);
    }
    if (obj == uquiver) {
        setuqwep((struct obj *) 0);
    }
    if (obj == uswapwep) {
        setuswapwep((struct obj *) 0);
    }

    if (u.uswallow) {
        /* barrier between you and the floor */
        if (flags.verbose) {
            char *onam_p, *mnam_p, monbuf[BUFSZ];

            mnam_p = mon_nam(u.ustuck);
            /* doname can call s_suffix, reusing its buffer */
            if (digests(u.ustuck->data)) {
                Strcpy(monbuf, s_suffix(mnam_p));
                mnam_p = monbuf;
            }
            onam_p = is_unpaid(obj) ? yobjnam(obj, (char *) 0) : doname(obj);

            if (digests(u.ustuck->data))
                You("drop %s into %s %s.", onam_p, mnam_p,
                    mbodypart(u.ustuck, STOMACH));
            else
                You("drop %s into %s.", onam_p, mnam_p);
        }
    } else {
        if ((obj->oclass == RING_CLASS || obj->otyp == MEAT_RING)
            && IS_SINK(levl[u.ux][u.uy].typ)) {
            dosinkring(obj);
            return ECMD_TIME;
        }
        if (!can_reach_floor(TRUE)) {
            /* we might be levitating due to #invoke Heart of Ahriman;
               if so, levitation would end during call to freeinv()
               and we want hitfloor() to happen before float_down() */
            boolean levhack = finesse_ahriman(obj);

            if (levhack)
                ELevitation = W_ART; /* other than W_ARTI */
            if (flags.verbose)
                You("drop %s.", doname(obj));
            freeinv(obj);
            hitfloor(obj, TRUE);
            if (levhack)
                float_down(I_SPECIAL | TIMEOUT, W_ARTI | W_ART);
            return ECMD_TIME;
        }
        if (!IS_ALTAR(levl[u.ux][u.uy].typ) && flags.verbose)
            You("drop %s.", doname(obj));
    }
    obj->how_lost = LOST_DROPPED;
    dropx(obj);
    return ECMD_TIME;
}

/* dropx - take dropped item out of inventory;
   called in several places - may produce output
   (eg ship_object() and dropy() -> sellobj() both produce output) */
void
dropx(struct obj *obj)
{
    freeinv(obj);
    if (!u.uswallow) {
        if (ship_object(obj, u.ux, u.uy, FALSE))
            return;
        if (IS_ALTAR(levl[u.ux][u.uy].typ))
            doaltarobj(obj); /* set bknown */
    }
    dropy(obj);
}

/* dropy - put dropped object at destination; called from lots of places */
void
dropy(struct obj *obj)
{
    dropz(obj, FALSE);
}

/* dropz - really put dropped object at its destination... */
void
dropz(struct obj *obj, boolean with_impact)
{
    if (obj == uwep)
        setuwep((struct obj *) 0);
    if (obj == uquiver)
        setuqwep((struct obj *) 0);
    if (obj == uswapwep)
        setuswapwep((struct obj *) 0);

    if (u.uswallow) {
        /* hero has dropped an item while inside an engulfer */
        if (obj != uball) { /* mon doesn't pick up ball */
            /* moving shop item into engulfer's inventory treated as theft */
            if (is_unpaid(obj))
                (void) stolen_value(obj, u.ux, u.uy, TRUE, FALSE);
            /* add to engulfer's inventory if not immediately eaten */
            if (!engulfer_digests_food(obj))
                (void) mpickobj(u.ustuck, obj);
        }
    } else {
        if (flooreffects(obj, u.ux, u.uy, "drop"))
            return;
        place_object(obj, u.ux, u.uy);
        if (with_impact)
            container_impact_dmg(obj, u.ux, u.uy);
        impact_disturbs_zombies(obj, with_impact);
        if (obj == uball)
            drop_ball(u.ux, u.uy);
        else if (svl.level.flags.has_shop)
            sellobj(obj, u.ux, u.uy);
        stackobj(obj);
        if (Blind && Levitation)
            map_object(obj, 0);
        newsym(u.ux, u.uy); /* remap location under self */
    }
    encumber_msg();
}

/* when swallowed, move dropped object from OBJ_FREE to u.ustuck's inventory;
   for purple worm, immediately eat any corpse, glob, or special meat item
   from object polymorph; return True if object is used up, False otherwise */
staticfn boolean
engulfer_digests_food(struct obj *obj)
{
    /* animal swallower (purple worn) eats any
       corpse, glob, or meat <item> but not other types of food */
    if (digests(u.ustuck->data)
        && (obj->otyp == CORPSE || obj->globby
            || obj->otyp == MEATBALL || obj->otyp == ENORMOUS_MEATBALL
            || obj->otyp == MEAT_RING || obj->otyp == MEAT_STICK)) {
        boolean could_petrify = FALSE,
                could_poly = FALSE, could_slime = FALSE,
                could_grow = FALSE, could_heal = FALSE;

        if (obj->otyp == CORPSE) {
            could_petrify = touch_petrifies(&mons[obj->corpsenm]);
            could_poly = polyfood(obj);
            could_grow = (obj->corpsenm == PM_WRAITH);
            could_heal = (obj->corpsenm == PM_NURSE);
        } else if (obj->otyp == GLOB_OF_GREEN_SLIME) {
            could_slime = TRUE;
        }
        /* see or feel the effect */
        pline("%s instantly digested!", Tobjnam(obj, "are"));

        if (could_poly || could_slime) {
            (void) newcham(u.ustuck, could_slime ? &mons[PM_GREEN_SLIME] : 0,
                           could_slime ? NC_SHOW_MSG : NO_NC_FLAGS);
        } else if (could_petrify) {
            minstapetrify(u.ustuck, TRUE);
        } else if (could_grow) {
            (void) grow_up(u.ustuck, (struct monst *) 0);
        } else if (could_heal) {
            healmon(u.ustuck, u.ustuck->mhpmax, 0);
            /* False: don't realize that sight is cured from inside */
            mcureblindness(u.ustuck, FALSE);
        }
        delobj(obj); /* always used up */
        return TRUE;
    }
    return FALSE;
}

/* things that must change when not held; recurse into containers.
   Called for both player and monsters */
void
obj_no_longer_held(struct obj *obj)
{
    if (!obj) {
        return;
    } else if (Has_contents(obj)) {
        struct obj *contents;

        for (contents = obj->cobj; contents; contents = contents->nobj)
            obj_no_longer_held(contents);
    }
    switch (obj->otyp) {
    case CRYSKNIFE:
        /* Normal crysknife reverts to worm tooth when not held by hero
         * or monster; fixed crysknife has only 10% chance of reverting.
         * When a stack of the latter is involved, it could be worthwhile
         * to give each individual crysknife its own separate 10% chance,
         * but we aren't in any position to handle stack splitting here.
         */
        if (!obj->oerodeproof || !rn2(10)) {
            /* if monsters aren't moving, assume player is responsible */
            if (!svc.context.mon_moving && !program_state.gameover)
                costly_alteration(obj, COST_DEGRD);
            obj->otyp = WORM_TOOTH;
            obj->oerodeproof = 0;
        }
        break;
    }
}

/* the #droptype command: drop several things */
int
doddrop(void)
{
    int result = ECMD_OK;

    if (!gi.invent) {
        You("have nothing to drop.");
        return ECMD_OK;
    }
    add_valid_menu_class(0); /* clear any classes already there */
    if (*u.ushops)
        sellobj_state(SELL_DELIBERATE);
    if (flags.menu_style != MENU_TRADITIONAL
        || (result = ggetobj("drop", drop, 0, FALSE, (unsigned *) 0)) < -1)
        result = menu_drop(result);
    if (*u.ushops)
        sellobj_state(SELL_NORMAL);
    if (result)
        reset_occupations();

    return result;
}

staticfn boolean
better_not_try_to_drop_that(struct obj *otmp)
{
    char buf[BUFSZ];

    /* u_safe_from_fatal_corpse() with st_all checks for gloves and stoning
     *  resistance before bothering to prompt you.
     */
    if (otmp->otyp == CORPSE && !u_safe_from_fatal_corpse(otmp, st_all)) {
        i18n_snprintf_fit(buf, sizeof buf,
                          "Drop the %s corpse without %s protection on?",
                          i18n_species(obj_pmname(otmp), FALSE),
                          body_part(HAND));
        return (paranoid_ynq(TRUE, buf, FALSE) != 'y');
    }
    return FALSE;
}
staticfn int /* check callers */
menudrop_split(struct obj *otmp, long cnt)
{
    if (cnt && cnt < otmp->quan) {
        if (welded(otmp)) {
            ; /* don't split */
        } else if (otmp->otyp == LOADSTONE && otmp->cursed) {
            /* same kludge as getobj(), for canletgo()'s use */
            otmp->corpsenm = (int) cnt; /* don't split */
        } else {
            otmp = splitobj(otmp, cnt);
        }
    }
    return drop(otmp);
}

/* Drop things from the hero's inventory, using a menu. */
staticfn int
menu_drop(int retry)
{
    int n, i, n_dropped = 0;
    struct obj *otmp, *otmp2;
    menu_item *pick_list;
    boolean all_categories = TRUE, drop_everything = FALSE, autopick = FALSE;
    boolean drop_justpicked = FALSE;
    long justpicked_quan = 0;

    if (retry) {
        all_categories = (retry == -2);
    } else if (flags.menu_style == MENU_FULL) {
        all_categories = FALSE;
        n = query_category("Drop what type of items?", gi.invent,
                           (UNPAID_TYPES | ALL_TYPES | CHOOSE_ALL
                            | BUC_BLESSED | BUC_CURSED | BUC_UNCURSED
                            | BUC_UNKNOWN | JUSTPICKED | INCLUDE_VENOM),
                           &pick_list, PICK_ANY);
            /* when paranoid_confirm:A is set, 'A' by itself implies
               'A'+'a' which will be followed by a confirmation prompt;
               when that option isn't set, 'A' by itself is rejected
               by query_categorry() and result here will be n==0 */
        if (!n)
            goto drop_done; /* no non-autopick category filters specified */

        for (i = 0; i < n; i++) {
            if (pick_list[i].item.a_int == ALL_TYPES_SELECTED) {
                all_categories = TRUE;
            } else if (pick_list[i].item.a_int == 'A') {
                drop_everything = autopick = TRUE;
            } else if (pick_list[i].item.a_int == 'P') {
                justpicked_quan = max(0, pick_list[i].count);
                drop_justpicked = TRUE;
                drop_everything = FALSE;
                add_valid_menu_class(pick_list[i].item.a_int);
            } else {
                add_valid_menu_class(pick_list[i].item.a_int);
                drop_everything = FALSE;
            }
        }
        free((genericptr_t) pick_list);
    } else if (flags.menu_style == MENU_COMBINATION) {
        unsigned ggoresults = 0;

        all_categories = FALSE;
        /* Gather valid classes via traditional NetHack method */
        i = ggetobj("drop", drop, 0, TRUE, &ggoresults);
        if (i == -2)
            all_categories = TRUE;
        if ((ggoresults & ALL_FINISHED) != 0) {
            n_dropped = i;
            goto drop_done;
        }
    }

    if (autopick) {
        /*
         * Dropping a burning potion of oil while levitating can cause
         * an explosion which might destroy some of hero's inventory,
         * so the old code
         *      for (otmp = gi.invent; otmp; otmp = otmp2) {
         *          otmp2 = otmp->nobj;
         *          n_dropped += drop(otmp);
         *      }
         * was unreliable and could lead to an "object lost" panic.
         *
         * Use the bypass bit to mark items already processed (hence
         * not droppable) and rescan inventory until no unbypassed
         * items remain.
         *
         * FIXME?  if something explodes, or even breaks, we probably
         * ought to halt the traversal or perhaps ask player whether
         * to halt it.
         */
        bypass_objlist(gi.invent, FALSE); /* clear bypass bit for invent */
        while ((otmp = nxt_unbypassed_obj(gi.invent)) != 0) {
            if (drop_everything || all_categories || allow_category(otmp))
                n_dropped += ((drop(otmp) & ECMD_TIME) != 0) ? 1 : 0;
        }
        /* we might not have dropped everything (worn armor, welded weapon,
           cursed loadstones), so reset any remaining inventory to normal */
        bypass_objlist(gi.invent, FALSE);
    } else if (drop_justpicked && count_justpicked(gi.invent) == 1) {
        /* drop the just picked item automatically, if only one stack */
        otmp = find_justpicked(gi.invent);
        if (otmp)
            n_dropped += ((menudrop_split(otmp, justpicked_quan)
                           & ECMD_TIME) != 0) ? 1 : 0;
    } else {
        /* should coordinate with perm invent, maybe not show worn items */
        n = query_objlist("What would you like to drop?", &gi.invent,
                          (USE_INVLET | INVORDER_SORT | INCLUDE_VENOM),
                          &pick_list, PICK_ANY,
                          all_categories ? allow_all : allow_category);
        if (n > 0) {
            /*
             * picklist[] contains a set of pointers into inventory, but
             * as soon as something gets dropped, they might become stale
             * (see the autopick code above for an explanation).
             * Just checking to see whether one is still in the gi.invent
             * chain is not sufficient validation since destroyed items
             * will be freed and items we've split here might have already
             * reused that memory and put the same pointer value back into
             * gi.invent.  Ditto for using invlet to validate.  So we start
             * by setting bypass on all of gi.invent, then check each pointer
             * to verify that it is in gi.invent and has that bit set.
             */
            bypass_objlist(gi.invent, TRUE);
            for (i = 0; i < n; i++) {
                otmp = pick_list[i].item.a_obj;
                for (otmp2 = gi.invent; otmp2; otmp2 = otmp2->nobj)
                    if (otmp2 == otmp)
                        break;
                if (!otmp2 || !otmp2->bypass)
                    continue;
                /* found next selected invent item */
                n_dropped += ((menudrop_split(otmp, pick_list[i].count)
                               & ECMD_TIME) != 0) ? 1 : 0;
            }
            bypass_objlist(gi.invent, FALSE); /* reset gi.invent to normal */
            free((genericptr_t) pick_list);
        }
    }

 drop_done:
    return (n_dropped ? ECMD_TIME : ECMD_OK);
}

/* "You climb up the stairs." and its variants: each locomotion the hero
   usually has, the stairs or the ladder, with or without great effort, is a
   whole format; any other locomotion word is put in a shared one */
staticfn void
climbed_up_msg(boolean great_effort)
{
    const char *how = u_locomotion("climb");
    boolean onladder = ga.at_ladder, along = (Flying && onladder);

    if (!strcmp(how, "climb")) {
        if (great_effort)
            pline(onladder ? "With great effort, you climb up the ladder."
                         : "With great effort, you climb up the stairs.");
        else
            pline(onladder ? "You climb up the ladder."
                         : "You climb up the stairs.");
    } else if (!strcmp(how, "fly")) {
        if (great_effort)
            pline(onladder ? "With great effort, you fly up along the ladder."
                         : "With great effort, you fly up the stairs.");
        else
            pline(onladder ? "You fly up along the ladder."
                         : "You fly up the stairs.");
    } else if (!strcmp(how, "float")) {
        if (great_effort)
            pline(!onladder ? "With great effort, you float up the stairs."
                  : along ? "With great effort, you float up along the ladder."
                    : "With great effort, you float up the ladder.");
        else
            pline(!onladder ? "You float up the stairs."
                  : along ? "You float up along the ladder."
                    : "You float up the ladder.");
    } else {
        pline("%s %s up%s the %s.",
              great_effort ? "With great effort, you" : "You", how,
              along ? " along" : "", onladder ? "ladder" : "stairs");
    }
}

staticfn boolean
u_stuck_cannot_go(const char *updn)
{
    if (u.ustuck) {
        if (u.uswallow || !sticks(gy.youmonst.data)) {
            boolean up = !strcmp(updn, "up");

            if (!u.uswallow)
                You(up ? "are being held, and cannot go up."
                       : "are being held, and cannot go down.");
            else if (digests(u.ustuck->data))
                You(up ? "are swallowed, and cannot go up."
                       : "are swallowed, and cannot go down.");
            else
                You(up ? "are engulfed, and cannot go up."
                       : "are engulfed, and cannot go down.");
            return TRUE;
        } else {
            struct monst *mtmp = u.ustuck;

            set_ustuck((struct monst *) 0);
            You("release %s.", mon_nam(mtmp));
        }
    }
    return FALSE;
}

/* the #down command */
int
dodown(void)
{
    struct trap *trap = 0;
    stairway *stway;
    boolean stairs_down, ladder_down;

    set_move_cmd(DIR_DOWN, 0);

    if (u_rooted())
        return ECMD_TIME;

    if (stucksteed(TRUE)) {
        return ECMD_OK;
    }

    stairs_down = ladder_down = FALSE;
    if ((stway = stairway_at(u.ux, u.uy)) != 0 && !stway->up) {
        stairs_down = !stway->isladder;
        ladder_down = !stairs_down;
    }

    /* Levitation might be blocked, but player can still use '>' to
       turn off controlled levitation */
    if (HLevitation || ELevitation) {
        if ((HLevitation & I_SPECIAL) || (ELevitation & W_ARTI)) {
            /* end controlled levitation */
            if (ELevitation & W_ARTI) {
                struct obj *obj;

                for (obj = gi.invent; obj; obj = obj->nobj) {
                    if (obj->oartifact
                        && artifact_has_invprop(obj, LEVITATION)) {
                        if (obj->age < svm.moves)
                            obj->age = svm.moves;
                        obj->age += rnz(100);
                    }
                }
            }
            if (float_down(I_SPECIAL | TIMEOUT, W_ARTI)) {
                return ECMD_TIME; /* came down, so moved */
            } else if (!HLevitation && !ELevitation) {
                Your("latent levitation ceases.");
                return ECMD_TIME; /* did something, effectively moved */
            }
        }
        if (BLevitation) {
            ; /* weren't actually floating after all */
        } else if (Blind) {
            /* glyph_to_cmap() is a macro which expands its argument many
               times; use this to do part of its work just once */
            int glyph_at_uxuy = levl[u.ux][u.uy].glyph;

            /* Avoid alerting player to an unknown stair or ladder.
             * Changes the message for a covered, known staircase
             * too; staircase knowledge is not stored anywhere.
             */
            if (stairs_down)
                stairs_down = (glyph_to_cmap(glyph_at_uxuy) == S_dnstair);
            else if (ladder_down)
                ladder_down = (glyph_to_cmap(glyph_at_uxuy) == S_dnladder);
        }
        if (Is_airlevel(&u.uz))
            You("are floating in the %s.", surface(u.ux, u.uy));
        else if (Is_waterlevel(&u.uz))
            You(is_pool(u.ux, u.uy) ? "are floating in the water."
                                    : "are floating in a bubble of air.");
        else
            floating_above(stairs_down ? featname("stairs")
                           : ladder_down ? featname("ladder")
                             : surface(u.ux, u.uy));
        return ECMD_OK; /* didn't move */
    }

    if (Upolyd && ceiling_hider(&mons[u.umonnum]) && u.uundetected) {
        u.uundetected = 0;
        if (Flying) { /* lurker above */
            You("fly out of hiding.");
        } else { /* piercer */
            You("drop to the %s.", surface(u.ux, u.uy));
            if (is_pool_or_lava(u.ux, u.uy)) {
                pooleffects(FALSE);
            } else {
                (void) pickup(1);
                if ((trap = t_at(u.ux, u.uy)) != 0)
                    dotrap(trap, TOOKPLUNGE);
            }
        }
        return ECMD_TIME; /* came out of hiding; need '>' again to go down */
    }

    if (u_stuck_cannot_go("down"))
        return ECMD_TIME;

    if (!stairs_down && !ladder_down) {
        trap = t_at(u.ux, u.uy);
        if (trap && (uteetering_at_seen_pit(trap) || uescaped_shaft(trap))) {
            dotrap(trap, TOOKPLUNGE);
            return ECMD_TIME;
        } else if (!trap || !is_hole(trap->ttyp)
                   || !Can_fall_thru(&u.uz) || !trap->tseen) {
            if (flags.autodig && !svc.context.nopick
                && uwep && is_pick(uwep)) {
                return use_pick_axe2(uwep);
            } else {
                You_cant((trap && trap->ttyp == VIBRATING_SQUARE)
                         ? "go down here yet." : "go down here.");
                return ECMD_OK;
            }
        }
    }
    if (on_level(&valley_level, &u.uz) && !u.uevent.gehennom_entered) {
        You("are standing at the gate to Gehennom.");
        pline("Unspeakable cruelty and harm lurk down there.");
        if (y_n("Are you sure you want to enter?") != 'y')
            return ECMD_OK;
        pline("So be it.");
        u.uevent.gehennom_entered = 1; /* don't ask again */
    }

    if (!next_to_u()) {
        You("are held back by your pet!");
        return ECMD_OK;
    }

    if (trap) {
        const char *down_or_thru = trap->ttyp == HOLE ? "down" : "through";
        const char *actn = u_locomotion("jump");

        if (gy.youmonst.data->msize >= MZ_HUGE) {
            if (trap->ttyp == HOLE)
                You("don't fit down easily.");
            else
                You("don't fit through easily.");
            if (y_n(trap->ttyp == HOLE ? "Try to squeeze down?"
                                       : "Try to squeeze through?") == 'y') {
                if (!rn2(3)) {
                    actn = "manage to squeeze";
                    losehp(Maybe_Adjust_Phys(rnd(4), STRANGE_OBJECT),
                           "contusion from a small passage", KILLED_BY);
                } else {
                    if (trap->ttyp == HOLE)
                        You("were unable to fit down.");
                    else
                        You("were unable to fit through.");
                    return ECMD_OK;
                }
            } else {
                return ECMD_OK;
            }
        }
        if (!strcmp(actn, "jump"))
            You(trap->ttyp == HOLE ? "jump down the hole."
                                   : "jump through the trap door.");
        else if (!strcmp(actn, "manage to squeeze"))
            You(trap->ttyp == HOLE
                ? "manage to squeeze down the hole."
                : "manage to squeeze through the trap door.");
        else
            You("%s %s the %s.", actn, down_or_thru,
                trap->ttyp == HOLE ? "hole" : "trap door");
    }
    if (trap && Is_stronghold(&u.uz)) {
        goto_hell(FALSE, TRUE);
    } else if (trap && trap->dst.dlevel != -1) {
        d_level tdst;
        assign_level(&tdst, &(trap->dst));
        (void) clamp_hole_destination(&tdst);
        goto_level(&tdst, FALSE, FALSE, FALSE);
    } else {
        ga.at_ladder = (boolean) (levl[u.ux][u.uy].typ == LADDER);
        next_level(!trap);
        ga.at_ladder = FALSE;
    }
    return ECMD_TIME;
}

/* the #up command - move up a staircase */
int
doup(void)
{
    stairway *stway = stairway_at(u.ux,u.uy);

    set_move_cmd(DIR_UP, 0);

    if (u_rooted())
        return ECMD_TIME;

    /* "up" to get out of a pit... */
    if (u.utrap && u.utraptype == TT_PIT) {
        climb_pit();
        return ECMD_TIME;
    }

    if (!stway || (stway && !stway->up)) {
        You_cant("go up here.");
        return ECMD_OK;
    }
    if (stucksteed(TRUE)) {
        return ECMD_OK;
    }

    if (u_stuck_cannot_go("up"))
        return ECMD_TIME;

    if (near_capacity() > SLT_ENCUMBER) {
        /* No levitation check; inv_weight() already allows for it */
        Your(levl[u.ux][u.uy].typ == STAIRS
             ? "load is too heavy to climb the stairs."
             : "load is too heavy to climb the ladder.");
        return ECMD_TIME;
    }
    if (ledger_no(&u.uz) == 1) {
        if (iflags.debug_fuzzer)
            return ECMD_OK;
        if (y_n("Beware, there will be no return!  Still climb?") != 'y')
            return ECMD_OK;
    }
    if (!next_to_u()) {
        You("are held back by your pet!");
        return ECMD_OK;
    }
    ga.at_ladder = (boolean) (levl[u.ux][u.uy].typ == LADDER);
    prev_level(TRUE);
    ga.at_ladder = FALSE;
    return ECMD_TIME;
}

/* check that we can write out the current level */
staticfn NHFILE *
currentlevel_rewrite(void)
{
    NHFILE *nhfp;
    char whynot[BUFSZ];

    /* since level change might be a bit slow, flush any buffered screen
     *  output (like "you fall through a trap door") */
    mark_synch();

    nhfp = create_levelfile(ledger_no(&u.uz), whynot);
    if (!nhfp) {
        /*
         * This is not quite impossible: e.g., we may have
         * exceeded our quota. If that is the case then we
         * cannot leave this level, and cannot save either.
         * Another possibility is that the directory was not
         * writable.
         */
        pline1(whynot);
        return (NHFILE *) 0;
    }

    return nhfp;
}

void
do_idlecheckpoint(void)
{
    program_state.in_idlecheckpoint = 1;
#ifdef INSURANCE
    save_currentstate();
#endif /* INSURANCE */
    program_state.in_idlecheckpoint = 0;
}

#ifdef INSURANCE

void
save_currentstate(void)
{
    NHFILE *nhfp;

    if (!program_state.something_worth_saving
        || program_state.in_self_recover
        || program_state.in_checkpoint)
        return;

    program_state.in_checkpoint++;
    if (flags.ins_chkpt) {
        /* write out just-attained level, with pets and everything */
        nhfp = currentlevel_rewrite();
        if (!nhfp) {
            program_state.in_checkpoint--;
            return;
        }
        if (nhfp->structlevel)
            bufon(nhfp->fd);
        nhfp->mode = WRITING;
        savelev(nhfp,ledger_no(&u.uz));
        close_nhfile(nhfp);
    }

    /* write out non-level state */
    savestateinlock();
    program_state.in_checkpoint--;
}
#endif

/*
static boolean
badspot(coordxy x, coordxy y)
{
    return (boolean) ((levl[x][y].typ != ROOM
                       && levl[x][y].typ != AIR
                       && levl[x][y].typ != CORR)
                      || MON_AT(x, y));
}
*/

/* when arriving on a level, if hero and a monster are trying to share same
   spot, move one; extracted from goto_level(); also used by wiz_makemap() */
void
u_collide_m(struct monst *mtmp)
{
    coord cc;

    if (!mtmp || mtmp == u.usteed || mtmp != m_at(u.ux, u.uy)) {
        impossible("level arrival collision: %s?",
                   !mtmp ? "no monster"
                     : (mtmp == u.usteed) ? "steed is on map"
                       : "monster not co-located");
        return;
    }

    /* There's a monster at your target destination; it might be one
       which accompanied you--see mon_arrive(dogmove.c)--or perhaps
       it was already here.  Randomly move you to an adjacent spot
       or else the monster to any nearby location.  Prior to 3.3.0
       the latter was done unconditionally. */
    if (!rn2(2) && enexto(&cc, u.ux, u.uy, gy.youmonst.data)
        && next2u(cc.x, cc.y))
        u_on_newpos(cc.x, cc.y); /*[maybe give message here?]*/
    else
        mnexto(mtmp, RLOC_NOMSG);

    if ((mtmp = m_at(u.ux, u.uy)) != 0) {
        /* there was an unconditional impossible("mnexto failed")
           here, but it's not impossible and we're prepared to cope
           with the situation, so only say something when debugging */
        if (wizard)
            pline("(monster in hero's way)");
        if (!rloc(mtmp, RLOC_NOMSG) || (mtmp = m_at(u.ux, u.uy)) != 0)
            /* no room to move it; send it away, to return later */
            m_into_limbo(mtmp);
    }
}

staticfn void
familiar_level_msg(void)
{
    static const char *const fam_msgs[4] = {
        "You have a sense of deja vu.",
        "You feel like you've been here before.",
        "This place %s familiar...", 0 /* no message */
    };
    static const char *const halu_fam_msgs[4] = {
        "Whoa!  Everything %s different.",
        "You are surrounded by twisty little passages, all alike.",
        "Gee, this %s like uncle Conan's place...", 0 /* no message */
    };
    const char *mesg;
    char buf[BUFSZ];
    int which = rn2(4);

    if (Hallucination)
        mesg = halu_fam_msgs[which];
    else
        mesg = fam_msgs[which];
    if (mesg && strchr(mesg, '%')) {
        DISABLE_WARNING_FORMAT_NONLITERAL
        i18n_snprintf_fit(buf, sizeof buf, mesg, !Blind ? "looks" : "seems");
        RESTORE_WARNING_FORMAT_NONLITERAL
        mesg = buf;
    }
    if (mesg)
        pline1(mesg);
}

/* describe_level(english, 2) in the language, for livelog_printf(): Fort
   Ludios or a plane by its name, any other level by its number and its
   dungeon; 'english' itself if the catalog doesn't have it */
staticfn const char *
level_shown(char *buf, size_t siz, const char *english)
{
    const char *res = english;
    boolean quest = In_quest(&u.uz);

    if (Is_knox(&u.uz) || In_endgame(&u.uz)) {
        if (Is_knox(&u.uz)) /* describe_level() has it in the language */
            english = svd.dungeons[u.uz.dnum].dname;
        res = i18n_term("dungeon", english, 1L);
        if (i18n_the(buf, siz, res, TRUE))
            res = buf;
    } else if (i18n_pformat(buf, siz, "rolefmt",
                            quest ? "Home %d, %s" : "level %d, %s",
                            quest ? dunlev(&u.uz) : depth(&u.uz),
                            dungeon_name(u.uz.dnum)) >= 0) {
        res = buf;
    }
    return i18n_logname(res, english);
}

void
goto_level(
    d_level *newlevel, /* destination */
    boolean at_stairs, /* True if arriving via stairs/ladder */
    boolean falling,   /* when falling to level, objects might tag along */
    boolean portal)    /* True if arriving via magic portal */
{
    int l_idx, save_mode;
    NHFILE *nhfp;
    xint16 new_ledger;
    boolean cant_go_back, great_effort,
            up = (depth(newlevel) < depth(&u.uz)),
            newdungeon = (u.uz.dnum != newlevel->dnum),
            leaving_tutorial = FALSE,
            was_in_W_tower = In_W_tower(u.ux, u.uy, &u.uz),
            familiar = FALSE,
            new = FALSE; /* made a new level? */
    struct monst *mtmp;
    char whynot[BUFSZ];
    int dist = depth(newlevel) - depth(&u.uz);
    boolean do_fall_dmg = FALSE;
    schar prev_temperature = svl.level.flags.temperature;

    if (dunlev(newlevel) > dunlevs_in_dungeon(newlevel))
        newlevel->dlevel = dunlevs_in_dungeon(newlevel);
    if (newdungeon) {
        if (In_endgame(newlevel)) { /* 1st Endgame Level !!! */
            if (!u.uhave.amulet)
                return;  /* must have the Amulet */
            if (!wizard) /* wizard ^V can bypass Earth level */
                assign_level(newlevel, &earth_level); /* (redundant) */
        } else if (In_tutorial(newlevel)) {
            tutorial(TRUE); /* entering tutorial */
        } else if (In_tutorial(&u.uz)) {
            tutorial(FALSE); /* leaving tutorial */
            up = FALSE; /* re-enter level 1 as if starting new game */
            leaving_tutorial = TRUE;
        }
    }
    new_ledger = ledger_no(newlevel);
    if (new_ledger <= 0)
        done(ESCAPED); /* in fact < 0 is impossible */

    /* If you have the amulet and are trying to get out of Gehennom,
     * going up a set of stairs sometimes does some very strange things!
     * Biased against law and towards chaos.  (The chance to be sent
     * down multiple levels when attempting to go up are significantly
     * less than the corresponding comment in older versions indicated
     * due to overlooking the effect of the call to assign_rnd_lvl().)
     *
     * Odds for making it to the next level up, or of being sent down:
     *  "up"    L      N      C
     *   +1   75.0   75.0   75.0
     *    0    6.25   8.33  12.5
     *   -1   11.46  12.50  12.5
     *   -2    5.21   4.17   0.0
     *   -3    2.08   0.0    0.0
     *
     * 5.0.0: the chance for the "mysterious force" to kick in goes down
     * as it kicks in, starting at 25% per climb attempt and dropping off
     * gradually but substantially.  The drop off is greater when hero is
     * sent down farther so benefits lawfuls more than chaotics this time.
     */
    if (Inhell && up && u.uhave.amulet && !newdungeon && !portal
        && (dunlev(&u.uz) < dunlevs_in_dungeon(&u.uz) - 3)) {
        if (!rn2(4 + svc.context.mysteryforce)) {
            int odds = 3 + (int) u.ualign.type,   /* 2..4 */
                diff = (odds <= 1) ? 0 : rn2(odds); /* paranoia */

            if (diff != 0) {
                assign_rnd_level(newlevel, &u.uz, diff);
                /* assign_rnd_level() may have used a value less than diff */
                diff = newlevel->dlevel - u.uz.dlevel; /* actual descent */
                /* if inside the tower, stay inside */
                if (was_in_W_tower && !On_W_tower_level(newlevel))
                    diff = 0;
            }
            if (diff == 0)
                assign_level(newlevel, &u.uz);

            pline("A mysterious force momentarily surrounds you...");
            /* each time it kicks in, the chance of doing so again may drop;
               that drops faster, on average, when being sent down farther so
               while the impact is reduced for everybody compared to earlier
               versions, it is reduced least for chaotics, most for lawfuls */
            svc.context.mysteryforce += rn2(diff + 2); /* L:0-4,N:0-3,C:0-2 */

            if (on_level(newlevel, &u.uz)) {
                (void) safe_teleds(TELEDS_NO_FLAGS);
                (void) next_to_u();
                return;
            }
            new_ledger = ledger_no(newlevel);
            at_stairs = ga.at_ladder = FALSE;
        }
    }

    /* Prevent the player from going past the first quest level unless
     * (s)he has been given the go-ahead by the leader.
     */
    if (on_level(&u.uz, &qstart_level) && !newdungeon && !ok_to_quest()) {
        pline("A mysterious force prevents you from descending.");
        return;
    }

    if (on_level(newlevel, &u.uz))
        return; /* this can happen */

    if (gl.luacore && nhcb_counts[NHCB_LVL_LEAVE]) {
        lua_getglobal(gl.luacore, "nh_callback_run");
        lua_pushstring(gl.luacore, nhcb_name[NHCB_LVL_LEAVE]);
        nhl_pcall_handle(gl.luacore, 1, 0, "goto_level", NHLpa_panic);
        lua_settop(gl.luacore, 0);
    }

    /* tethered movement makes level change while trapped feasible */
    if (u.utrap && u.utraptype == TT_BURIEDBALL)
        buried_ball_to_punishment(); /* (before we save/leave old level) */

    nhfp = currentlevel_rewrite();
    if (!nhfp)
        return;

    /* discard context which applies to the level we're leaving;
       for lock-picking, container may be carried, in which case we
       keep context; if on the floor, it's about to be saved+freed and
       maybe_reset_pick() needs to do its carried() check before that */
    maybe_reset_pick((struct obj *) 0);
    reset_trapset(); /* even if to-be-armed trap obj is accompanying hero */
    iflags.travelcc.x = iflags.travelcc.y = 0; /* travel destination cache */
    svc.context.polearm.hitmon = (struct monst *) 0; /* polearm target */
    /* digging context is level-aware and can actually be resumed if
       hero returns to the previous level without any intervening dig */

    if (falling) /* assuming this is only trap door or hole */
        impact_drop((struct obj *) 0, u.ux, u.uy, newlevel->dlevel);

    check_special_room(TRUE); /* probably was a trap door */
    if (Punished)
        unplacebc();
    reset_utrap(FALSE); /* needed in level_tele */
    fill_pit(u.ux, u.uy);
    set_ustuck((struct monst *) 0); /* clear u.ustuck and u.uswallow */
    set_uinwater(0); /* u.uinwater = 0 */
    u.uundetected = 0; /* not hidden, even if means are available */
    if (!iflags.nofollowers)
        keepdogs(FALSE);
    recalc_mapseen(); /* recalculate map overview before we leave the level */
    /*
     *  We no longer see anything on the level.  Make sure that this
     *  follows u.uswallow set to null since uswallow overrides all
     *  normal vision.
     */
    vision_recalc(2);

    /*
     * Save the level we're leaving.  If we're entering the endgame,
     * we can get rid of all existing levels because they cannot be
     * reached any more.  We still need to use savelev()'s cleanup
     * for the level being left, to recover dynamic memory in use and
     * to avoid dangling timers and light sources.
     */
    cant_go_back = ((newdungeon && In_endgame(newlevel)) || leaving_tutorial);
    if (!cant_go_back) {
        update_mlstmv(); /* current monsters are becoming inactive */
        if (nhfp->structlevel)
            bufon(nhfp->fd);       /* use buffered output */
    } else {
        free_luathemes(leaving_tutorial ? tut_themes : most_themes);
    }
    save_mode = nhfp->mode;
    nhfp->mode = cant_go_back ? FREEING : (WRITING | FREEING);
    savelev(nhfp, ledger_no(&u.uz));
    nhfp->mode = save_mode;
    close_nhfile(nhfp);
    if (cant_go_back) {
        /* discard unreachable levels; keep #0 */
        for (l_idx = maxledgerno(); l_idx > 0; --l_idx)
            if (!leaving_tutorial || ledger_to_dnum(l_idx) == tutorial_dnum)
                delete_levelfile(l_idx);
        /* mark #overview data for all dungeon branches as uninteresting */
        for (l_idx = 0; l_idx < svn.n_dgns; ++l_idx)
            if (!leaving_tutorial || l_idx == tutorial_dnum)
                remdun_mapseen(l_idx);
        /* get rid of mons & objs scheduled to migrate to discarded levels */
        discard_migrations();
    }

    if (Is_rogue_level(newlevel) || Is_rogue_level(&u.uz))
        assign_graphics(Is_rogue_level(newlevel) ? ROGUESET : PRIMARYSET);
    check_gold_symbol();
    /* record this level transition as a potential seen branch unless using
     * some non-standard means of transportation (level teleport).
     */
    if ((at_stairs || falling || portal) && (u.uz.dnum != newlevel->dnum))
        recbranch_mapseen(&u.uz, newlevel);
    assign_level(&u.uz0, &u.uz);
    assign_level(&u.uz, newlevel);
    assign_level(&u.utolev, newlevel);
    u.utotype = UTOTYPE_NONE;
    if (!builds_up(&u.uz)) { /* usual case */
        if (dunlev(&u.uz) > dunlev_reached(&u.uz))
            dunlev_reached(&u.uz) = dunlev(&u.uz);
    } else {
        if (dunlev_reached(&u.uz) == 0
            || dunlev(&u.uz) < dunlev_reached(&u.uz))
            dunlev_reached(&u.uz) = dunlev(&u.uz);
    }

    stairway_free_all();
    /* set default level change destination areas */
    /* the special level code may override these */
    (void) memset((genericptr_t) &svu.updest, 0, sizeof svu.updest);
    (void) memset((genericptr_t) &svd.dndest, 0, sizeof svd.dndest);

    if (!(svl.level_info[new_ledger].flags & LFILE_EXISTS)) {
        /* entering this level for first time; make it now */
        if (svl.level_info[new_ledger].flags & (VISITED)) {
            impossible("goto_level: returning to discarded level?");
            svl.level_info[new_ledger].flags &= ~(VISITED);
        }
        mklev();
        new = TRUE; /* made the level */
        familiar = bones_include_name(svp.plname);
    } else {
        /* returning to previously visited level; reload it */
        nhfp = open_levelfile(new_ledger, whynot);
        if (tricked_fileremoved(nhfp, whynot)) {
            /* we'll reach here if running in wizard mode */
            error("Cannot continue this game.");
        }
        reseed_random(rn2);
        reseed_random(rn2_on_display_rng);
        getlev(nhfp, svh.hackpid, new_ledger);
        close_nhfile(nhfp);
        oinit(); /* reassign level dependent obj probabilities */
    }
    reglyph_darkroom();
    set_uinwater(0); /* u.uinwater = 0 */
    /* do this prior to level-change pline messages */
    vision_reset();         /* clear old level's line-of-sight */
    gv.vision_full_recalc = 0; /* don't let that reenable vision yet */
    flush_screen(-1);       /* ensure all map flushes are postponed */

    if (portal && !In_endgame(&u.uz)) {
        /* find the portal on the new level */
        struct trap *ttrap;

        for (ttrap = gf.ftrap; ttrap; ttrap = ttrap->ntrap)
            if (ttrap->ttyp == MAGIC_PORTAL)
                break;

        if (!ttrap) {
            if (u.uevent.qexpelled
                && (Is_qstart(&u.uz0) || Is_qstart(&u.uz))) {
                /* we're coming back from or going into the quest home level,
                   after already getting expelled once. The portal back
                   doesn't exist anymore - see expulsion(). */
                u_on_rndspot(0);
            } else {
                if (!iflags.debug_fuzzer)
                    impossible("goto_level: no corresponding portal!");
                u_on_rndspot(0);
            }
        } else {
            seetrap(ttrap);
            u_on_newpos(ttrap->tx, ttrap->ty);
        }
    } else if (at_stairs && !In_endgame(&u.uz)) {
        if (up) {
            stairway *stway = stairway_find_from(&u.uz0, ga.at_ladder);
            if (stway) {
                u_on_newpos(stway->sx, stway->sy);
                stway->u_traversed = TRUE;
            } else if (newdungeon)
                u_on_sstairs(1);
            else
                u_on_dnstairs();
            /* you climb up the {stairs|ladder};
               fly up the stairs; fly up along the ladder */
            great_effort = (Punished && !Levitation);
            if (flags.verbose || great_effort)
                climbed_up_msg(great_effort);
        } else { /* down */
            stairway *stway = stairway_find_from(&u.uz0, ga.at_ladder);
            if (stway) {
                u_on_newpos(stway->sx, stway->sy);
                stway->u_traversed = TRUE;
            } else if (newdungeon)
                u_on_sstairs(0);
            else
                u_on_upstairs();
            if (!u.dz) {
                ; /* stayed on same level? (no transit effects) */
            } else if (Flying) {
                if (flags.verbose)
                    You(ga.at_ladder ? "fly down along the ladder."
                                     : "fly down the stairs.");
            } else if (near_capacity() > UNENCUMBERED
                       || Punished || Fumbling) {
                You(ga.at_ladder ? "fall down the ladder."
                                 : "fall down the stairs.");
                if (Punished) {
                    drag_down();
                    if (!welded(uball))
                        ballrelease(FALSE);
                }
                /* falling off steed has its own losehp() call */
                if (u.usteed)
                    dismount_steed(DISMOUNT_FELL);
                else
                    losehp(Maybe_Adjust_Phys(rnd(3), STRANGE_OBJECT),
                           ga.at_ladder ? "falling off a ladder"
                                     : "tumbling down a flight of stairs",
                           KILLED_BY);
                selftouch("Falling, you");
            } else { /* ordinary descent */
                if (flags.verbose)
                    You(ga.at_ladder ? "climb down the ladder."
                                     : "descend the stairs.");
            }
        }
    } else { /* trap door or level_tele or In_endgame */
        u_on_rndspot((up ? 1 : 0) | (was_in_W_tower ? 2 : 0));
        if (falling) {
            if (Punished && !welded(uball))
                ballfall();
            selftouch("Falling, you");
            do_fall_dmg = TRUE;
        }
    }

    if (Punished)
        placebc();
    obj_delivery(FALSE);
    losedogs();
    kill_genocided_monsters(); /* for those wiped out while in limbo */
    /*
     * Expire all timers that have gone off while away.  Must be
     * after migrating monsters and objects are delivered
     * (losedogs and obj_delivery).
     */
    run_timers();

    /* hero might be arriving at a spot containing a monster;
       if so, move one or the other to another location */
    if ((mtmp = m_at(u.ux, u.uy)) != 0)
        u_collide_m(mtmp);

    /* initial movement of bubbles just before vision_recalc */
    if (Is_waterlevel(&u.uz) || Is_airlevel(&u.uz))
        movebubbles();
    else if (svl.level.flags.fumaroles)
        fumaroles();

    /* Reset the screen. */
    vision_reset(); /* reset the blockages */
    reset_glyphmap(gm_levelchange);
    notice_mon_off(); /* not noticing monsters yet! */
    docrt(); /* does a full vision recalc */
    flush_screen(-1);

    /*
     *  Move all plines beyond the screen reset.
     */

    /* deferred arrival message for level teleport looks odd if given
       after the various messages below, so give it before them;
       [it might have already been delivered via docrt() -> see_monsters()
       -> Sting_effects() -> maybe_lvltport_feedback(), in which case
       'dfr_post_msg' has already been reset to Null];
       if 'dfr_post_msg' is "you materialize on a different level" then
       maybe_lvltport_feedback() will deliver it now and then free it */
    if (gd.dfr_post_msg)
        maybe_lvltport_feedback(); /* potentially called by Sting_effects() */

    /* special levels can have a custom arrival message */
    deliver_splev_message();

    /* Check whether we just entered Gehennom. */
    if (!In_hell(&u.uz0) && Inhell) {
        if (Is_valley(&u.uz)) {
            You("arrive at the Valley of the Dead...");
            pline_The("odor of burnt flesh and decay pervades the air.");
#ifdef MICRO
            display_nhwindow(WIN_MESSAGE, FALSE);
#endif
            Soundeffect(se_groans_and_moans, 25);
            You_hear("groans and moans everywhere.");
        }

        record_achievement(ACH_HELL); /* reached Gehennom */
    }
    /* in case we've managed to bypass the Valley's stairway down */
    if (Inhell && !Is_valley(&u.uz))
        u.uevent.gehennom_entered = 1;

    if (familiar)
        familiar_level_msg();

    /* special location arrival messages/events */
    if (In_endgame(&u.uz)) {
        if (newdungeon)
            record_achievement(ACH_ENDG); /* reached endgame */
        if (new && on_level(&u.uz, &astral_level)) {
            final_level(); /* guardian angel,&c */
            record_achievement(ACH_ASTR); /* reached Astral level */
        } else if (newdungeon && u.uhave.amulet) {
            resurrect(); /* force confrontation with Wizard */
        }
    } else if (In_quest(&u.uz)) {
        onquest(); /* might be reaching locate|goal level */
    } else if (Is_knox(&u.uz)) {
        /* alarm stops working once Croesus has died */
        if (new || !svm.mvitals[PM_CROESUS].died) {
            You("have penetrated a high security area!");
            Soundeffect(se_alarm, 100);
            pline("An alarm sounds!");
            for (mtmp = fmon; mtmp; mtmp = mtmp->nmon) {
                if (DEADMONSTER(mtmp))
                    continue;
                mtmp->msleeping = 0;
            }
        }
    } else if (In_mines(&u.uz)) {
        if (newdungeon)
            record_achievement(ACH_MINE);
    } else if (In_sokoban(&u.uz)) {
        if (newdungeon)
            record_achievement(ACH_SOKO);
    } else {
        if (new && Is_rogue_level(&u.uz)) {
            You("enter what seems to be an older, more primitive world.");
        } else if (new && Is_bigroom(&u.uz)) {
            record_achievement(ACH_BGRM);
        }
        /* main dungeon message from your quest leader */
        if (!In_quest(&u.uz0) && at_dgn_entrance("The Quest")
            && !(u.uevent.qcompleted || u.uevent.qexpelled
                 || svq.quest_status.leader_is_dead)) {
            /* [TODO: copy of same TODO below; if an achievement for
               receiving quest call from leader gets added, that should
               come after logging new level entry] */
            if (!u.uevent.qcalled) {
                u.uevent.qcalled = 1;
                /* main "leader needs help" message */
                com_pager("quest_portal");
            } else { /* reminder message */
                com_pager(Role_if(PM_ROGUE) ? "quest_portal_demand"
                                            : "quest_portal_again");
            }
        }
    }

    temperature_change_msg(prev_temperature);

    /* this was originally done earlier; moved here to be logged after
       any achievement related to entering a dungeon branch
       [TODO: if an achievement for receiving quest call from leader
       gets added, that should come after this rather than take place
       where the message is delivered above] */
    if (new) {
        char dloc[QBUFSZ], buf[BUFSZ];
        /* Astral is excluded as a major event here because entry to it
           is already one such due to that being an achievement;
           for the quest, listing the start, locate, and goal levels would
           seem reasonable but all quest levels are included for simplicity--
           level 2 (or 3 if hero level teleports after obtaining permission
           to enter) is useful to show since it indicates that hero has
           actually entered the quest rather than just received permission
           to do so, and listing the goal level could be used to figure out
           whether level 5 is the end or there's another level (ESP reveals
           the same thing, but is part of normal game play as opposed to
           #chronicle leaking information that hero hasn't discovered yet) */
        boolean major = ((In_endgame(&u.uz) && !Is_astralevel(&u.uz))
                         || In_quest(&u.uz));

        (void) describe_level(dloc, 2);
        livelog_printf(major ? LL_ACHIEVE : LL_DEBUG, "entered %s",
                       level_shown(buf, sizeof buf, dloc));

        if (Role_if(PM_TOURIST)) {
            more_experienced(level_difficulty(), 0);
            newexplevel();
        }
    }

    assign_level(&u.uz0, &u.uz); /* reset u.uz0 */
#ifdef INSURANCE
    save_currentstate();
#endif
    notice_mon_on();
    notice_all_mons(TRUE);

    print_level_annotation();
    /* give room entrance message, if any */
    check_special_room(FALSE);
    /* deliver objects traveling with player */
    obj_delivery(TRUE);

    /* assume this will always return TRUE when changing level */
    (void) in_out_region(u.ux, u.uy);
    /* shop repair is normally done when shopkeepers move, but we may
       need to catch up for lost time here; do this before maybe dying
       so bones map will include it */
    if (!new)
        fix_shop_damage();

    /* fall damage? */
    if (do_fall_dmg) {
        int dmg = d(max(dist, 1), 6);

        dmg = Maybe_Adjust_Phys(dmg, 0);
        losehp(dmg, "falling down a mine shaft", KILLED_BY);
    }

    (void) pickup(1);
    return;
}

/* give a message when entering a Gehennom level other than the Valley;
   also given if restoring a game in that situation */
void
hellish_smoke_mesg(void)
{
    if (svl.level.flags.temperature)
        pline(svl.level.flags.temperature > 0 ? "It is hot here."
                                              : "It is cold here.");

    if (In_hell(&u.uz) && svl.level.flags.temperature > 0)
        You(olfaction(gy.youmonst.data) ? "smell smoke..."
                                        : "sense smoke...");
}

/* give a message when the level temperature is different from previous */
staticfn void
temperature_change_msg(schar prev_temperature)
{
    if (prev_temperature != svl.level.flags.temperature) {
        if (svl.level.flags.temperature)
            hellish_smoke_mesg();
        else if (prev_temperature > 0)
            pline_The(In_hell(&u.uz0) ? "heat and smoke are gone."
                                      : "heat is gone.");
        else if (prev_temperature < 0)
            You("are out of the cold.");
    }
}

/* usually called from goto_level(); might be called from Sting_effects() */
void
maybe_lvltport_feedback(void)
{
    if (gd.dfr_post_msg
        && !strncmpi(gd.dfr_post_msg, "You materialize", 15)) {
        /* "You materialize on a different level." */
        pline("%s", gd.dfr_post_msg);
        free((genericptr_t) gd.dfr_post_msg), gd.dfr_post_msg = 0;
    }
}

staticfn void
final_level(void)
{
    /* reset monster hostility relative to player */
    iter_mons(reset_hostility);

    /* create some player-monsters */
    create_mplayers(rn1(4, 3), TRUE);

    /* create a guardian angel next to player, if worthy */
    gain_guardian_angel();
}

/* change levels at the end of this turn, after monsters finish moving */
void
schedule_goto(
    d_level *tolev,
    int utotype_flags,
    const char *pre_msg, const char *post_msg)
{
    /* UTOTYPE_DEFERRED is used, so UTOTYPE_NONE can trigger deferred_goto() */
    u.utotype = utotype_flags | UTOTYPE_DEFERRED;
    /* destination level */
    assign_level(&u.utolev, tolev);

    if (pre_msg)
        gd.dfr_pre_msg = dupstr(pre_msg);
    if (post_msg)
        gd.dfr_post_msg = dupstr(post_msg);
}

/* handle something like portal ejection */
void
deferred_goto(void)
{
    if (!on_level(&u.uz, &u.utolev)) {
        d_level dest, oldlev;
        int typmask = u.utotype; /* save it; goto_level zeroes u.utotype */

        assign_level(&dest, &u.utolev);
        assign_level(&oldlev, &u.uz);

/*
 *       if (dest.dnum == -1 || dest.dlevel == -1)
 *           impossible("deferred_goto() improper destination %d %d",
 *                      dest.dnum, dest.dlevel);
 */
        if (gd.dfr_pre_msg)
            pline1(gd.dfr_pre_msg);
        goto_level(&dest, !!(typmask & UTOTYPE_ATSTAIRS),
                   !!(typmask & UTOTYPE_FALLING),
                   !!(typmask & UTOTYPE_PORTAL));
        if (typmask & UTOTYPE_RMPORTAL) { /* remove portal */
            struct trap *t = t_at(u.ux, u.uy);

            if (t) {
                deltrap(t);
                newsym(u.ux, u.uy);
            }
        }
        if (gd.dfr_post_msg && !on_level(&u.uz, &oldlev))
            pline1(gd.dfr_post_msg);
    }
    u.utotype = UTOTYPE_NONE; /* our caller keys off of this */
    if (gd.dfr_pre_msg)
        free((genericptr_t) gd.dfr_pre_msg), gd.dfr_pre_msg = 0;
    if (gd.dfr_post_msg)
        free((genericptr_t) gd.dfr_post_msg), gd.dfr_post_msg = 0;
}

/*
 * Return TRUE if we created a monster for the corpse.  If successful, the
 * corpse is gone.
 */
boolean
revive_corpse(struct obj *corpse)
{
    struct monst *mtmp, *mcarry;
    boolean is_uwep, chewed;
    xint16 where;
    char cname[BUFSZ];
    struct obj *container = (struct obj *) 0;
    int container_where = 0;
    int montype;
    boolean is_zomb;
    coordxy corpsex, corpsey;

    where = corpse->where;
    montype = corpse->corpsenm;
    /* treat buried auto-reviver (troll, Rider?) like a zombie
       so that it can dig itself out of the ground if it revives */
    is_zomb = (mons[montype].mlet == S_ZOMBIE
               || (where == OBJ_BURIED && is_reviver(&mons[montype])));
    is_uwep = (corpse == uwep);
    chewed = (corpse->oeaten != 0);
    Strcpy(cname, corpse_xname(corpse,
                               chewed ? "bite-covered" : (const char *) 0,
                               CXN_SINGULAR));
    mcarry = (where == OBJ_MINVENT) ? corpse->ocarry : 0;
    /* mcarry is NULL for (where == OBJ_BURIED and OBJ_CONTAINED) now */

    (void) get_obj_location(corpse, &corpsex, &corpsey,
                            CONTAINED_TOO | BURIED_TOO);

    if (where == OBJ_CONTAINED) {
        struct monst *mtmp2;

        container = corpse->ocontainer;
        mtmp2 = get_container_location(container, &container_where,
                                       (int *) 0);
        /* container_where is outermost container's location even if nested */
        if (container_where == OBJ_MINVENT && mtmp2)
            mcarry = mtmp2;
    }
    mtmp = revive(corpse, FALSE); /* corpse is gone if successful */

    if (mtmp) {
        switch (where) {
        case OBJ_INVENT:
            if (is_uwep)
                pline_The("%s writhes out of your grasp!", cname);
            else
                You_feel("squirming in your backpack!");
            break;

        case OBJ_FLOOR:
            if (cansee(corpsex, corpsey) || canseemon(mtmp)) {
                if (canseemon(mtmp)) {
                    const char *who = chewed ? Adjmonnam(mtmp, "bite-covered")
                                             : Monnam(mtmp);

                    if (mtmp->data == &mons[PM_DEATH])
                        pline("%s rises from the dead in a whirl of spectral"
                              " skulls!", who);
                    else if (mtmp->data == &mons[PM_PESTILENCE])
                        pline("%s rises from the dead in a churning pillar of"
                              " flies!", who);
                    else if (mtmp->data == &mons[PM_FAMINE])
                        pline("%s rises from the dead in a ring of withered"
                              " crops!", who);
                    else
                        pline("%s rises from the dead!", who);
                } else if (mtmp->data == &mons[PM_DEATH]) {
                    pline("%s disappears in a whirl of spectral skulls!",
                          The(cname));
                } else if (mtmp->data == &mons[PM_PESTILENCE]) {
                    pline("%s disappears in a churning pillar of flies!",
                          The(cname));
                } else if (mtmp->data == &mons[PM_FAMINE]) {
                    pline("%s disappears in a ring of withered crops!",
                          The(cname));
                } else {
                    pline("%s disappears!", The(cname));
                }
            }
            (void) maybe_set_terrain_effects(mtmp, 0);
            break;

        case OBJ_MINVENT: /* probably a nymph's */
            if (cansee(mtmp->mx, mtmp->my)) {
                if (mcarry && canseemon(mcarry))
                    pline(canspotmon(mtmp)
                          ? "Startled, %s drops %s as it revives!"
                          : "Startled, %s drops %s as it disappears!",
                          mon_nam(mcarry), an(cname));
                else if (canspotmon(mtmp))
                    pline("%s suddenly appears!",
                          chewed ? Adjmonnam(mtmp, "bite-covered")
                                 : Monnam(mtmp));
            }
            break;
        case OBJ_CONTAINED: {
            char sackname[BUFSZ];
            /* Could use x_monnam(..., AUGMENT_IT) but that'd say "someone"
               for humanoid monsters, which seems like a distinction the hero
               doesn't have knowledge to make here. */
            const char *mnam = canspotmon(mtmp) ? Amonnam(mtmp) : Something;

            if (!container) {
                impossible("reviving corpse from non-existent container");
            } else if (mcarry && canseemon(mcarry)) {
                pline("%s writhes out of %s!", mnam, yname(container));
            } else if (container_where == OBJ_INVENT) {
                Strcpy(sackname, an(xname(container)));
                if (!strcmp(locomotion(mtmp->data, "writhes"), "writhes"))
                    pline("%s writhes out of %s in your pack!", mnam,
                          sackname);
                else
                    pline("%s %s out of %s in your pack!", mnam,
                          locomotion(mtmp->data, "writhes"), sackname);
            } else if (container_where == OBJ_FLOOR
                       && cansee(corpsex, corpsey)) {
                Strcpy(sackname, an(xname(container)));
                pline("%s escapes from %s!", mnam, sackname);
            }
            break;
        }
        case OBJ_BURIED:
            if (is_zomb) {
                maketrap(mtmp->mx, mtmp->my, PIT);
                if (cansee(mtmp->mx, mtmp->my)) {
                    struct trap *ttmp;

                    ttmp = t_at(mtmp->mx, mtmp->my);
                    if (ttmp)
                        ttmp->tseen = TRUE;
                    if (canspotmon(mtmp))
                        pline("%s claws itself out of the ground!",
                              Amonnam(mtmp));
                    else
                        pline("%s claws itself out of the ground!",
                              Something);
                    newsym(mtmp->mx, mtmp->my);
                } else if (mdistu(mtmp) < 5*5) {
                    Soundeffect(se_scratching, 50);
                    You_hear("scratching noises.");
                }
                fill_pit(mtmp->mx, mtmp->my);
                break;
            }
            FALLTHROUGH;
            /*FALLTHRU*/
        default:
            /* we should be able to handle the other cases... */
            impossible("revive_corpse: lost corpse @ %d", where);
            break;
        }
        return TRUE;
    }
    return FALSE;
}

/* Revive the corpse via a timeout. */
/*ARGSUSED*/
void
revive_mon(anything *arg, long timeout UNUSED)
{
    struct obj *body = arg->a_obj;
    struct permonst *mptr = &mons[body->corpsenm];
    struct monst *mtmp;
    coordxy x, y;

    /* corpse will revive somewhere else if there is a monster in the way;
       Riders get a chance to try to bump the obstacle out of their way */
    if (is_displacer(mptr) && body->where == OBJ_FLOOR
        && get_obj_location(body, &x, &y, 0) && (mtmp = m_at(x, y)) != 0 &&
        svl.level.flags.stasis_until < svm.moves) {
        boolean notice_it = canseemon(mtmp); /* before rloc() */
        char *monname = Monnam(mtmp);

        if (rloc(mtmp, RLOC_NOMSG)) {
            if (notice_it && !canseemon(mtmp))
                pline("%s vanishes.", monname);
            else if (!notice_it && canseemon(mtmp))
                pline("%s appears.", Monnam(mtmp)); /* not pre-rloc monname */
            else if (notice_it && dist2(mtmp->mx, mtmp->my, x, y) > 2)
                pline("%s teleports.", monname); /* saw it and still see it */
        }
    }

    /* if we succeed, the corpse is gone */
    if (!revive_corpse(body)) {
        long when;
        int action;

        if (is_rider(mptr) && rn2(99)) { /* Rider usually tries again */
            action = REVIVE_MON;
            when = rider_revival_time(body, TRUE);
        } else { /* rot this corpse away */
            if (!obj_has_timer(body, ROT_CORPSE))
                You_feel(is_rider(mptr) ? "much less hassled."
                                        : "less hassled.");
            action = ROT_CORPSE;
            when = (long) d(5, 50) - (svm.moves - body->age);
            if (when < 1L)
                when = 1L;
        }
        if (!obj_has_timer(body, action))
            (void) start_timer(when, TIMER_OBJECT, action, arg);
    }
}

/* Timeout callback. Revive the corpse as a zombie. */
void
zombify_mon(anything *arg, long timeout)
{
    struct obj *body = arg->a_obj;
    int zmon = zombie_form(&mons[body->corpsenm]);

    if (zmon != NON_PM && !(svm.mvitals[zmon].mvflags & G_GENOD)) {
        if (has_omid(body))
            free_omid(body);
        if (has_omonst(body))
            free_omonst(body);

        set_corpsenm(body, zmon);
        revive_mon(arg, timeout);
    } else {
        rot_corpse(arg, timeout);
    }
}

/* return TRUE if hero properties are dangerous to hero */
staticfn boolean
danger_uprops(void)
{
    return (Stoned || Slimed || Strangled || Sick);
}

boolean
cmd_safety_prevention(const char *ucverb, const char *cmddesc,
                      const char *act, int *flagcounter)
{
    if (flags.safe_wait && !iflags.menu_requested && !gm.multi) {
        char buf[QBUFSZ];

        buf[0] = '\0';
        if (iflags.cmdassist || !(*flagcounter)++)
            i18n_snprintf_fit(buf, sizeof buf,
                              "  Use '%s' prefix to force %s.",
                              visctrl(cmd_from_func(do_reqmenu)),
                              i18n_gettext(cmddesc));

        if (monster_nearby()) {
            Norep("%s%s", i18n_gettext(act), buf);
            return TRUE;
        } else if (danger_uprops()) {
            if (!strcmp(ucverb, "Waiting"))
                Norep("Waiting doesn't feel like a good idea right now.");
            else if (!strcmp(ucverb, "Searching"))
                Norep("Searching doesn't feel like a good idea right now.");
            else
                Norep("%s doesn't feel like a good idea right now.", ucverb);
            return TRUE;
        }
    }
    *flagcounter = 0;
    return FALSE;
}

/* '.' command: do nothing == rest; also the
   ' ' command iff 'rest_on_space' option is On */
int
donull(void)
{
    if (cmd_safety_prevention("Waiting", "a no-op (to rest)",
                          "Are you waiting to get hit?",
                          &gd.did_nothing_flag))
        return ECMD_OK;
    return ECMD_TIME; /* Do nothing, but let other things happen */
}

staticfn int
wipeoff(void)
{
    unsigned udelta = u.ucreamed;
    long ldelta = BlindedTimeout;

    if (udelta > 4)
        udelta = 4;
    u.ucreamed -= udelta; /*u.ucreamed -= min(u.ucreamed,4);*/
    if (ldelta > 4L)
        ldelta = 4L;
    incr_itimeout(&HBlinded, -ldelta); /*HBlinded -= min(BlindedTimeout,4L);*/

    if (!HBlinded) {
        pline("You've got the glop off.");
        u.ucreamed = 0;
        if (!gulp_blnd_check()) {
            set_itimeout(&HBlinded, 1L);
            make_blinded(0L, TRUE);
        }
        return 0;
    } else if (!u.ucreamed) {
        Your("%s feels clean now.", body_part(FACE));
        return 0;
    }
    return 1; /* still busy */
}

/* the #wipe command - wipe off your face */
int
dowipe(void)
{
    if (u.ucreamed) {
        static NEARDATA char buf[39];

        Sprintf(buf, "wiping off your %s", body_part(FACE));
        set_occupation(wipeoff, buf, 0);
        /* Not totally correct; what if they change back after now
         * but before they're finished wiping?
         */
        return ECMD_TIME;
    }
    Your("%s is already clean.", body_part(FACE));
    return ECMD_TIME;
}

DISABLE_WARNING_FORMAT_NONLITERAL

/* common wounded legs feedback; whole formats so that a language can
   write the sentence, 'for_what' is one of jumping, kicking, riding */
void
legs_in_no_shape(const char *for_what, /* jumping, kicking, riding */
                 boolean by_steed)
{
    static const char *const what[] = { "jumping", "kicking", "riding" };
    static const char *const steedfmt[] = {
        "%s is in no shape for jumping.", "%s is in no shape for kicking.",
        "%s is in no shape for riding."
    };
    static const char *const legfmt[][4] = {
        { "Your %s is in no shape for jumping.",
          "Your left %s is in no shape for jumping.",
          "Your right %s is in no shape for jumping.",
          "Your %s are in no shape for jumping." },
        { "Your %s is in no shape for kicking.",
          "Your left %s is in no shape for kicking.",
          "Your right %s is in no shape for kicking.",
          "Your %s are in no shape for kicking." },
        { "Your %s is in no shape for riding.",
          "Your left %s is in no shape for riding.",
          "Your right %s is in no shape for riding.",
          "Your %s are in no shape for riding." }
    };
    int w;

    for (w = 0; w < SIZE(what); ++w)
        if (!strcmp(for_what, what[w]))
            break;

    if (by_steed && u.usteed) {
        if (w < SIZE(what))
            pline(steedfmt[w], Monnam(u.usteed));
        else
            pline("%s is in no shape for %s.", Monnam(u.usteed), for_what);
    } else {
        long wl = (EWounded_legs & BOTH_SIDES);
        const char *bp = body_part(LEG);

        if (wl == BOTH_SIDES)
            bp = makeplural(bp);
        if (w < SIZE(what))
            pline(legfmt[w][(wl == BOTH_SIDES) ? 3
                            : (wl == LEFT_SIDE) ? 1
                            : (wl == RIGHT_SIDE) ? 2 : 0],
                  bp);
        else
            Your("%s%s %s in no shape for %s.",
                 (wl == LEFT_SIDE) ? "left "
                 : (wl == RIGHT_SIDE) ? "right " : "",
                 bp, (wl == BOTH_SIDES) ? "are" : "is", for_what);
    }
}

RESTORE_WARNING_FORMAT_NONLITERAL

void
set_wounded_legs(long side, int timex)
{
    /* KMH -- STEED
     * If you are riding, your steed gets the wounded legs instead.
     * You still call this function, but don't lose hp.
     * Caller is also responsible for adjusting messages.
     */
    disp.botl = TRUE;
    if (!Wounded_legs)
        ATEMP(A_DEX)--;

    if (!Wounded_legs || (HWounded_legs & TIMEOUT) < (long) timex)
        set_itimeout(&HWounded_legs, (long) timex);
    /* the leg being wounded and its timeout might differ from one
       attack to the next, but we don't track the legs separately;
       5.0: both legs will ultimately heal together; this used to use
       direct assignment instead of bitwise-OR so getting wounded in
       one leg mysteriously healed the other */
    EWounded_legs |= side;
    encumber_msg();
}

void
heal_legs(
    int how) /* 0: ordinary, 1: dismounting steed, 2: limbs turn to stone */
{
    if (Wounded_legs) {
        disp.botl = TRUE;
        if (ATEMP(A_DEX) < 0)
            ATEMP(A_DEX)++;

        /* when mounted, wounded legs applies to the steed;
           during petrification countdown, "your limbs turn to stone"
           before the final stages and that calls us (how==2) to cure
           wounded legs, but we want to suppress the feel better message */
        if (!u.usteed && how != 2) {
            const char *legs = body_part(LEG);

            if ((EWounded_legs & BOTH_SIDES) == BOTH_SIDES)
                legs = makeplural(legs);
            /* this used to say "somewhat better" but that was
               misleading since legs are being fully healed */
            Your("%s %s better.", legs, vtense(legs, "feel"));
        }

        HWounded_legs = EWounded_legs = 0L;

        /* Wounded_legs reduces carrying capacity, so we want
           an encumbrance check when they're healed.  However,
           while dismounting, first steed's legs get healed,
           then hero is dropped to floor and a new encumbrance
           check is made [in dismount_steed()].  So don't give
           encumbrance feedback during the dismount stage
           because it could seem to be shown out of order and
           it might be immediately contradicted [able to carry
           more when steed becomes healthy, then possible floor
           feedback, then able to carry less when back on foot]. */
        if (how == 0)
            encumber_msg();
    }
}

/*do.c*/
