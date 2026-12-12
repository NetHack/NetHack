/* NetHack 5.0	i18n_obj.c	*/
/* Copyright (c) Gabriele Brosulo, 2026. */
/* NetHack may be freely redistributed.  See license for details. */

#include "hack.h"

/*
 * Object names in the language chosen with the "language" option.
 *
 * xname() and doname() call these first when i18n_names() is true.  FALSE
 * means that some part of the phrase has no translation; the caller then
 * makes the whole phrase in English, so a name is never half translated.
 *
 * The noun is a catalog entry with msgctxt "object" whose msgid is the
 * name xname() gives the object in English when it is single and without
 * the words for its state (poisoned, diluted, named...): "long sword",
 * "potion of healing", "pink potion", "scroll labeled FOO".  Its first
 * form starts with the gender tag, {f}spada lunga, and msgstr[1] is the
 * plural.  Every state word is a template with msgctxt "objnam" whose
 * msgid is the English with %s for the noun phrase: "blessed %s",
 * "%+d %s", "%s (being worn)"; the translation puts the words where the
 * language wants them and agrees them with %{1:...}.  The templates are
 * applied innermost first: noun, adjectives, enchantment, name, charges,
 * count or article, then the parenthesized states.
 *
 * The decisions about what to show copy those of doname_base() in
 * objnam.c; what that function does that is not copied here yet makes
 * i18n_doname() return FALSE, so it is shown in English.
 */

staticfn boolean objkey(struct obj *, char *, size_t);
staticfn boolean objnoun(struct obj *, long, char *, size_t,
                         struct i18n_noun *, char *, char *);
staticfn boolean wrap(char *, size_t, const char *,
                      const struct i18n_noun *);
staticfn boolean erosion(struct obj *, char *, size_t,
                         const struct i18n_noun *);
staticfn boolean dn_unsupported(struct obj *, boolean);
staticfn void dn_state(struct obj *, char *, size_t);

/* the English key for obj's noun: xname() as if single, unpoisoned,
   undiluted and unnamed; FALSE for objects whose name has parts that
   come from elsewhere (monster types, fruit names, tin contents) */
staticfn boolean
objkey(struct obj *obj, char *key, size_t siz)
{
    char *s, *save_oname = (char *) 0;
    unsigned save_dil = 0, save_poi = 0;

    if (obj->otyp == CORPSE || obj->otyp == STATUE || obj->otyp == FIGURINE
        || obj->otyp == TIN || obj->otyp == EGG || obj->otyp == SLIME_MOLD
        || obj->globby)
        return FALSE;
    if (has_oname(obj) && !obj->oartifact) {
        save_oname = ONAME(obj);
        ONAME(obj) = (char *) 0;
    }
    if (obj->oclass == POTION_CLASS) {
        save_dil = obj->odiluted;
        obj->odiluted = 0;
    }
    if (is_poisonable(obj)) {
        save_poi = obj->opoisoned;
        obj->opoisoned = 0;
    }
    /* the English name, with its side effects (dknown, found artifact) */
    i18n_names_suspend(1);
    s = cxname_singular(obj);
    i18n_names_suspend(-1);
    Snprintf(key, siz, "%s", s);
    maybereleaseobuf(s);
    if (obj->oclass == POTION_CLASS)
        obj->odiluted = save_dil;
    if (is_poisonable(obj))
        obj->opoisoned = save_poi;
    if (save_oname)
        ONAME(obj) = save_oname;
    return TRUE;
}

/* the translated noun for obj, in the form for count n; also its English
   key and the noun in the other number, for the registry (BUFSZ each) */
staticfn boolean
objnoun(
    struct obj *obj,
    long n,
    char *out,
    size_t siz,
    struct i18n_noun *m,
    char *key,
    char *alt)
{
    const char *t, *a;
    int g, g2;

    *alt = '\0';
    if (!objkey(obj, key, BUFSZ)
        || (t = i18n_noun("object", key, n, &g)) == 0)
        return FALSE;
    Snprintf(out, siz, "%s", t);
    m->gender = g;
    m->number = (n != 1L);
    m->artlen = 0;
    m->fixed = 0;
    if ((a = i18n_noun("object", key, (n == 1L) ? 2L : 1L, &g2)) != 0
        && g2 == g)
        Snprintf(alt, BUFSZ, "%s", a);
    return TRUE;
}

/* np = template msgid (one %s, the noun phrase) applied to np */
staticfn boolean
wrap(char *np, size_t siz, const char *msgid, const struct i18n_noun *m)
{
    char tmp[BUFSZ];

    if (i18n_xformat(tmp, sizeof tmp, "objnam", msgid, m, np) < 0)
        return FALSE;
    Snprintf(np, siz, "%s", tmp);
    return TRUE;
}

/* add_erosion_words() as templates: "very rusty %s", "rustproof %s" */
staticfn boolean
erosion(struct obj *obj, char *np, size_t siz, const struct i18n_noun *m)
{
    static const char *const how[] = { "", "", "very ", "thoroughly " };
    boolean iscrys = (obj->otyp == CRYSKNIFE),
            rknown = (iflags.override_ID == 0) ? obj->rknown : TRUE;
    const char *what;
    char msgid[BUFSZ];

    if (!is_damageable(obj) && !iscrys)
        return TRUE;
    if (obj->oeroded && !iscrys) {
        Sprintf(msgid, "%s%s %%s", how[obj->oeroded],
                is_rustprone(obj) ? "rusty"
                : is_crackable(obj) ? "cracked" : "burnt");
        if (!wrap(np, siz, msgid, m))
            return FALSE;
    }
    if (obj->oeroded2 && !iscrys) {
        Sprintf(msgid, "%s%s %%s", how[obj->oeroded2],
                is_corrodeable(obj) ? "corroded" : "rotted");
        if (!wrap(np, siz, msgid, m))
            return FALSE;
    }
    if (rknown && obj->oerodeproof) {
        what = iscrys ? "fixed"
               : is_rustprone(obj) ? "rustproof"
                 : is_corrodeable(obj) ? "corrodeproof"
                   : is_flammable(obj) ? "fireproof"
                     : is_crackable(obj) ? "tempered"
                       : is_rottable(obj) ? "rotproof" : "";
        if (*what) {
            Sprintf(msgid, "%s %%s", what);
            if (!wrap(np, siz, msgid, m))
                return FALSE;
        }
    }
    return TRUE;
}

/* states doname_base() shows that this copy does not render yet */
staticfn boolean
dn_unsupported(struct obj *obj, boolean with_price)
{
    int nochrg = 0;

    if ((wizard && iflags.wizweight)
        || (obj->otyp == LEASH && obj->leashmon != 0)
        || obj->otyp == CANDELABRUM_OF_INVOCATION || Is_candle(obj)
        || obj->otyp == BAG_OF_TRICKS || obj->otyp == HORN_OF_PLENTY
        || ((obj->oclass == BALL_CLASS || obj->oclass == CHAIN_CLASS)
            && (obj->owornmask & (W_BALL | W_CHAIN)) != 0)
        || (Has_contents(obj) && (obj->cknown || iflags.override_ID))
        || (obj == uarmg && Glib)
        || (obj->lamplit && artifact_light(obj))
        || ((obj->owornmask & W_WEP) && gw.warn_obj_cnt && obj == uwep
            && (EWarn_of_mon & W_WEP) != 0L))
        return TRUE;
    if (!iflags.suppress_price && !program_state.restoring) {
        if (is_unpaid(obj)
            || (iflags.pricequotes && !objects[obj->otyp].oc_name_known))
            return TRUE;
        if (with_price && (get_cost_of_shop_item(obj, &nochrg) > 0L
                           || nochrg > 0))
            return TRUE;
    }
    return FALSE;
}

/* the English text of the parenthesized states doname_base() appends,
   " (being worn)", " (weapon in right hand)"..., one after another */
staticfn void
dn_state(struct obj *obj, char *st, size_t siz)
{
    char hands[BUFSZ], *op;
    const char *hand_s;
    int Qtyp;

    *st = '\0';
    switch (is_weptool(obj) ? WEAPON_CLASS : obj->oclass) {
    case AMULET_CLASS:
        if (obj->owornmask & W_AMUL)
            Snprintf(eos(st), siz - strlen(st), "\t (being worn)");
        break;
    case ARMOR_CLASS:
        if (obj->owornmask & W_ARMOR)
            Snprintf(eos(st), siz - strlen(st), "\t%s",
                     (obj == uskin) ? " (embedded in your skin)"
                     : doffing(obj) ? " (being doffed)"
                       : donning(obj) ? " (being donned)"
                         : " (being worn)");
        break;
    case TOOL_CLASS:
        if (obj->owornmask & (W_TOOL | W_SADDLE))
            Snprintf(eos(st), siz - strlen(st), "\t (being worn)");
        else if ((obj->otyp == OIL_LAMP || obj->otyp == MAGIC_LAMP
                  || obj->otyp == BRASS_LANTERN) && obj->lamplit)
            Snprintf(eos(st), siz - strlen(st), "\t (lit)");
        break;
    case POTION_CLASS:
        if (obj->otyp == POT_OIL && obj->lamplit)
            Snprintf(eos(st), siz - strlen(st), "\t (lit)");
        break;
    case RING_CLASS:
    case FOOD_CLASS: /* meat ring */
        if (obj->owornmask & W_RING)
            Snprintf(eos(st), siz - strlen(st), "\t (on %s %s)",
                     (obj->owornmask & W_RINGR) ? "right" : "left",
                     body_part(HAND));
        break;
    }
    if ((obj->owornmask & W_WEP) && !gm.mrg_to_wielded) {
        boolean twoweap_primary = (obj == uwep && u.twoweap),
                tethered = (obj->otyp == AKLYS);

        if ((obj->quan != 1L
             || ((obj->oclass == WEAPON_CLASS)
                 ? (is_ammo(obj) || is_missile(obj))
                 : !is_weptool(obj)))
            && !twoweap_primary) {
            Snprintf(eos(st), siz - strlen(st), "\t (wielded)");
        } else {
            hand_s = body_part(HAND);
            if (bimanual(obj)) {
                op = makeplural(hand_s);
                Snprintf(hands, sizeof hands, "%s", op);
                maybereleaseobuf(op);
            } else {
                Snprintf(hands, sizeof hands, "%s %s",
                         URIGHTY ? "right" : "left", hand_s);
            }
            Snprintf(eos(st), siz - strlen(st), "\t (%s %s)",
                     tethered ? "tethered to"
                     : twoweap_primary ? "wielded in" : "weapon in",
                     hands);
        }
    }
    if (obj->owornmask & W_SWAPWEP) {
        if (u.twoweap)
            Snprintf(eos(st), siz - strlen(st), "\t (wielded in %s %s)",
                     URIGHTY ? "left" : "right", body_part(HAND));
        else
            Snprintf(eos(st), siz - strlen(st),
                     "\t (alternate weapon%s; not wielded)",
                     plur(obj->quan));
    }
    if (obj->owornmask & W_QUIVER) {
        switch (obj->oclass) {
        case WEAPON_CLASS:
            Qtyp = !is_ammo(obj) ? 3
                   : (objects[obj->otyp].oc_skill != -P_BOW) ? 2 : 1;
            break;
        case RING_CLASS:
        case AMULET_CLASS:
        case WAND_CLASS:
        case COIN_CLASS:
        case GEM_CLASS:
            Qtyp = 2;
            break;
        default:
            Qtyp = 3;
            break;
        }
        Snprintf(eos(st), siz - strlen(st), "\t (%s)",
                 (Qtyp == 1) ? "in quiver"
                 : (Qtyp == 2) ? "in quiver pouch" : "at the ready");
    }
}

/* xname() in the language */
boolean
i18n_xname(struct obj *obj, unsigned cxn_flags, char *out, size_t siz)
{
    char np[BUFSZ], tmp[BUFSZ], key[BUFSZ], alt[BUFSZ];
    struct i18n_noun m;
    long n = (cxn_flags & CXN_SINGULAR) ? 1L : obj->quan;
    boolean dknown, bare = TRUE;

    if (!objnoun(obj, n, np, sizeof np, &m, key, alt))
        return FALSE;
    dknown = (obj->dknown || iflags.override_ID);
    if (obj->oclass == WEAPON_CLASS && is_poisonable(obj) && obj->opoisoned) {
        if (!wrap(np, sizeof np, "poisoned %s", &m))
            return FALSE;
        bare = FALSE;
    }
    if (obj->oclass == POTION_CLASS && dknown && obj->odiluted) {
        if (!wrap(np, sizeof np, "diluted %s", &m))
            return FALSE;
        bare = FALSE;
    }
    if (has_oname(obj) && dknown && !obj_is_pname(obj)) {
        if (i18n_xformat(tmp, sizeof tmp, "objnam", "%s named %s", &m, np,
                         ONAME(obj)) < 0)
            return FALSE;
        Snprintf(np, sizeof np, "%s", tmp);
        bare = FALSE;
    }
    i18n_note_ex(np, &m, key, bare ? alt : (const char *) 0);
    Snprintf(out, siz, "%s", np);
    return TRUE;
}

/* doname() in the language */
boolean
i18n_doname(
    struct obj *obj,
    boolean with_price,
    boolean vague_quan,
    char *out,
    size_t siz)
{
    char np[BUFSZ], tmp[BUFSZ], st[BUFSZ], msgid[BUFSZ], *p, *q;
    char key[BUFSZ], alt[BUFSZ];
    struct i18n_noun m;
    boolean known, dknown, cknown, bknown, lknown;

    if (dn_unsupported(obj, with_price)
        || !objnoun(obj, obj->quan, np, sizeof np, &m, key, alt))
        return FALSE;
    if (iflags.override_ID) {
        known = dknown = cknown = bknown = lknown = TRUE;
    } else {
        known = obj->known;
        dknown = obj->dknown;
        cknown = obj->cknown;
        bknown = obj->bknown;
        lknown = obj->lknown;
    }

    /* adjectives, nearest to the noun first */
    if ((obj->oclass == WEAPON_CLASS || obj->oclass == ARMOR_CLASS
         || obj->oclass == BALL_CLASS || obj->oclass == CHAIN_CLASS
         || is_weptool(obj)) && !erosion(obj, np, sizeof np, &m))
        return FALSE;
    if ((obj->oclass == WEAPON_CLASS || obj->oclass == ARMOR_CLASS
         || is_weptool(obj)) && is_poisonable(obj) && obj->opoisoned
        && !wrap(np, sizeof np, "poisoned %s", &m))
        return FALSE;
    if (obj->oclass == POTION_CLASS && dknown && obj->odiluted
        && !wrap(np, sizeof np, "diluted %s", &m))
        return FALSE;
    if (obj->oclass == FOOD_CLASS && obj->oeaten
        && !wrap(np, sizeof np, "partly eaten %s", &m))
        return FALSE;
    if (obj->greased && !wrap(np, sizeof np, "greased %s", &m))
        return FALSE;
    if (lknown && Is_box(obj)
        && !wrap(np, sizeof np, obj->obroken ? "broken %s"
                                : obj->olocked ? "locked %s"
                                  : "unlocked %s", &m))
        return FALSE;
    if (Is_box(obj) && obj->otrapped && obj->tknown && obj->dknown
        && !wrap(np, sizeof np, "trapped %s", &m))
        return FALSE;
    if (cknown && (Is_container(obj) || obj->otyp == STATUE)
        && !Has_contents(obj) && !wrap(np, sizeof np, "empty %s", &m))
        return FALSE;
    if (bknown && obj->oclass != COIN_CLASS
        && (obj->otyp != POT_WATER || !objects[POT_WATER].oc_name_known
            || (!obj->cursed && !obj->blessed))) {
        /* the same rule for "uncursed" as doname_base() */
        if (obj->cursed) {
            if (!wrap(np, sizeof np, "cursed %s", &m))
                return FALSE;
        } else if (obj->blessed) {
            if (!wrap(np, sizeof np, "blessed %s", &m))
                return FALSE;
        } else if (!flags.implicit_uncursed
                   || ((!known || !objects[obj->otyp].oc_charged
                        || obj->oclass == ARMOR_CLASS
                        || obj->oclass == RING_CLASS)
#ifdef MAIL_STRUCTURES
                       && obj->otyp != SCR_MAIL
#endif
                       && obj->otyp != FAKE_AMULET_OF_YENDOR
                       && obj->otyp != AMULET_OF_YENDOR
                       && !Role_if(PM_CLERIC))) {
            if (!wrap(np, sizeof np, "uncursed %s", &m))
                return FALSE;
        }
    }

    /* enchantment, name and charges */
    if (known && ((obj->oclass == WEAPON_CLASS || obj->oclass == ARMOR_CLASS
                   || is_weptool(obj))
                  || (obj->oclass == RING_CLASS
                      && objects[obj->otyp].oc_charged))) {
        if (i18n_xformat(tmp, sizeof tmp, "objnam", "%+d %s", &m,
                         (int) obj->spe, np) < 0)
            return FALSE;
        Snprintf(np, sizeof np, "%s", tmp);
    }
    if (has_oname(obj) && dknown && !obj_is_pname(obj)) {
        if (i18n_xformat(tmp, sizeof tmp, "objnam", "%s named %s", &m, np,
                         ONAME(obj)) < 0)
            return FALSE;
        Snprintf(np, sizeof np, "%s", tmp);
    }
    if (known && !is_weptool(obj)
        && (obj->oclass == WAND_CLASS
            || (obj->oclass == TOOL_CLASS && objects[obj->otyp].oc_charged
                && !(obj->owornmask & (W_TOOL | W_SADDLE))))) {
        if (i18n_xformat(tmp, sizeof tmp, "objnam", "%s (%d:%d)", &m, np,
                         (int) obj->recharged, (int) obj->spe) < 0)
            return FALSE;
        Snprintf(np, sizeof np, "%s", tmp);
    }

    /* count or article */
    if (obj->quan != 1L) {
        if (dknown || !vague_quan) {
            if (i18n_xformat(tmp, sizeof tmp, "objnam", "%ld %s", &m,
                             obj->quan, np) < 0)
                return FALSE;
            Snprintf(np, sizeof np, "%s", tmp);
        } else if (!wrap(np, sizeof np, "some %s", &m)) {
            return FALSE;
        }
    } else {
        if (!i18n_article(tmp, sizeof tmp, np, &m,
                          (obj_is_pname(obj) || the_unique_obj(obj))))
            return FALSE;
        m.artlen = (int) (strlen(tmp) - strlen(np));
        Snprintf(np, sizeof np, "%s", tmp);
    }

    /* states in parentheses, each a template "%s (being worn)" */
    i18n_names_suspend(1); /* the keys are English: "(weapon in right hand)" */
    dn_state(obj, st, sizeof st);
    i18n_names_suspend(-1);
    for (p = st; *p; p = q) {
        ++p; /* past the tab that starts each one */
        q = p + strcspn(p, "\t");
        Snprintf(msgid, sizeof msgid, "%%s%.*s", (int) (q - p), p);
        if (!wrap(np, sizeof np, msgid, &m))
            return FALSE;
    }
    i18n_note_ex(np, &m, key, (const char *) 0);
    Snprintf(out, siz, "%s", np);
    return TRUE;
}

/* "2 pugnali": the count in front of name 'np' (a remembered phrase, with
   whatever is glued after it left out) by the template "%ld %s", as
   aobjnam() puts it; FALSE if there is no template or no phrase */
boolean
i18n_count(const char *name, long quan, char *out, size_t siz)
{
    struct i18n_noun m;
    char np[BUFSZ], eng[BUFSZ];
    size_t len;

    if (!i18n_recall(name, &m, &len))
        return FALSE;
    Snprintf(np, sizeof np, "%.*s", (int) len, name);
    if (i18n_xformat(out, siz, "objnam", "%ld %s", &m, quan, np) < 0)
        return FALSE;
    m.number = 1;
    m.artlen = 0;
    if (!i18n_english(name, eng, sizeof eng))
        eng[0] = '\0';
    i18n_note_ex(out, &m, eng, (const char *) 0);
    return TRUE;
}

/* template msgid of context "objnam" (one %s, a phrase) applied to the
   remembered phrase 'name' with whatever is glued after it kept; the
   result is remembered.  FALSE if 'name' is not a phrase or there is no
   such template.  For code like paydoname() that decorates a name. */
boolean
i18n_template(const char *msgid, const char *name, char *out, size_t siz)
{
    struct i18n_noun m;
    char np[BUFSZ], tmp[BUFSZ], eng[BUFSZ], rest[BUFSZ];
    size_t len;

    if (!i18n_recall(name, &m, &len))
        return FALSE;
    Snprintf(np, sizeof np, "%.*s", (int) len, name);
    Snprintf(rest, sizeof rest, "%s", name + len); /* out may be name */
    if (!i18n_english(name, eng, sizeof eng))
        eng[0] = '\0';
    i18n_note_ex(np, &m, eng, (const char *) 0);
    if (i18n_xformat(tmp, sizeof tmp, "objnam", msgid, &m, np) < 0)
        return FALSE;
    m.artlen = i18n_artlen(tmp, &m);
    i18n_note_ex(tmp, &m, eng, (const char *) 0);
    Snprintf(out, siz, "%s%s", tmp, rest);
    return TRUE;
}

/* yname(), yobjnam() and ysimple_name() in the language: the phrase 'name'
   (what cxname() and friends returned, possibly with a verb glued after
   it) with the owner in front, 'pre' being what shk_your() said in
   English: "your " becomes "il tuo pugnale", "the " (not carried, not
   owned) "il pugnale", "Izchak's " "il pugnale di Izchak" through the
   template "%s's %s" (the owner, then the object; a monster that owns it,
   'mon', must be a phrase of the language or all of it is English).
   Returns 1 and the result in 'out' (remembered), 0 if 'name' is not a
   phrase of the language and English is right, -1 if it is but the
   language cannot say it, or if it is not and a monster owns it (whose
   name shk_your() would give in the language): the caller then makes the
   whole thing in English. */
int
i18n_owned(
    const char *pre,
    boolean mon,
    const char *name,
    char *out,
    size_t siz)
{
    struct i18n_noun m, om;
    char np[BUFSZ], owner[BUFSZ], tmp[BUFSZ], eng[BUFSZ], rest[BUFSZ];
    size_t len, olen, n;

    if (!i18n_recall(name, &m, &len))
        return mon ? -1 : 0;
    Snprintf(np, sizeof np, "%.*s", (int) len, name);
    Snprintf(rest, sizeof rest, "%s", name + len); /* out may be name */
    if (!i18n_english(name, eng, sizeof eng))
        eng[0] = '\0';
    if (!*pre) { /* "Medusa's corpse" has no owner word */
        Snprintf(out, siz, "%s", name);
        return 1;
    }
    if (!strcmp(pre, "your ") || !strcmp(pre, "the ")) {
        if (!i18n_kind(tmp, sizeof tmp, np, &m,
                       strcmp(pre, "the ") ? "your" : "the"))
            return -1;
    } else {
        /* "Izchak's " or "the kitten's ", from s_suffix(): drop the 's */
        Snprintf(owner, sizeof owner, "%s", pre);
        n = strlen(owner);
        while (n && owner[n - 1] == ' ')
            owner[--n] = '\0';
        if (n > 2 && !strcmp(owner + n - 2, "'s"))
            owner[n - 2] = '\0';
        else if (n > 1 && owner[n - 1] == '\'')
            owner[n - 1] = '\0';
        if (mon && !i18n_recall(owner, &om, &olen))
            return -1;
        /* newest in the registry, so that the formatter finds it */
        i18n_note_ex(np, &m, eng, (const char *) 0);
        if (i18n_xformat(tmp, sizeof tmp, "objnam", "%s's %s",
                         (const struct i18n_noun *) 0, owner, np) < 0)
            return -1;
        m.artlen = i18n_artlen(tmp, &m);
        i18n_note_ex(tmp, &m, eng, (const char *) 0);
    }
    Snprintf(out, siz, "%s%s", tmp, rest);
    return 1;
}

/* i18n_owned() for the owner of object obj, as shk_your() finds it */
int
i18n_possessive(struct obj *obj, const char *name, char *out, size_t siz)
{
    char pre[BUFSZ];

    (void) shk_your(pre, obj);
    return i18n_owned(pre, (obj->where == OBJ_MINVENT), name, out, siz);
}

/*i18n_obj.c*/
