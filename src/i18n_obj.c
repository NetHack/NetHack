/* NetHack 5.0	i18n_obj.c	*/
/* Copyright (c) Gabriele Brosulo, 2026. */
/* NetHack may be freely redistributed.  See license for details. */

#include "hack.h"

#ifdef I18N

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
 *
 * A name with a monster inside it (a corpse, an egg, a tin, a statue, a
 * figurine) is a noun of msgctxt "object" whose msgid has %s for the
 * monster: "%s corpse", "statue of %s", "tin of %s meat", with a plural
 * form and a gender tag like any noun, {m}cadavere %{:di}1$s.  The monster
 * is the entry of msgctxt "monster" and is given to the template as a
 * phrase with the article the English name has (a, the, none), so that
 * "di" contracts with it.  A glob is the noun of its kind with a size
 * template, "small %s".  The name the player gave a type (potion called
 * foo) is the noun of the class or appearance with the template
 * "%s called %s", applied where "%s named %s" is.  The name of an artifact
 * is an entry of msgctxt "artifact": the noun itself once the artifact is
 * identified ("Orb of Fate"), what it is "named" until then.
 */

/* what objnoun() says about a noun besides its text */
struct onoun {
    char key[BUFSZ];     /* English name of the noun, for the registry */
    char alt[BUFSZ];     /* the noun in the other number, or "" */
    int altg;            /* gender of alt */
    const char *called;  /* what the player called the type, or Null */
    boolean emptied;     /* the noun already says "empty" (a statue) */
    boolean pname;       /* the noun is an artifact's own name */
};

staticfn void corpse_seen(struct obj *);
staticfn boolean objkey(struct obj *, char *, size_t);
staticfn boolean monphrase(const char *, boolean, int, char *, size_t,
                           struct i18n_noun *, struct obj *);
staticfn boolean tinfmt(struct obj *, const char *, char *, size_t);
staticfn boolean dynnoun(struct obj *, long, boolean, const char *, char *,
                         size_t, int *);
staticfn boolean calledname(struct obj *, struct onoun *, long, char *,
                            size_t, int *);
staticfn boolean artinoun(struct obj *, char *, size_t, struct i18n_noun *,
                          struct onoun *);
staticfn boolean objnoun(struct obj *, long, boolean, char *, size_t,
                         struct i18n_noun *, struct onoun *);
staticfn boolean wrap(char *, size_t, const char *,
                      const struct i18n_noun *);
staticfn boolean usertext(char *, size_t, const struct i18n_noun *,
                          const char *, const char *);
staticfn boolean named(struct obj *, char *, size_t,
                       const struct i18n_noun *, struct onoun *);
staticfn boolean endtext(struct obj *, char *, size_t,
                         const struct i18n_noun *);
staticfn boolean erosion(struct obj *, char *, size_t,
                         const struct i18n_noun *);
staticfn boolean candle_used(struct obj *);
staticfn void add_price_quote(int, boolean, char *, size_t);
staticfn boolean dn_unsupported(struct obj *);
staticfn boolean dn_glows(struct obj *);
staticfn void dn_state(struct obj *, char *, size_t);
staticfn boolean typenoun(int, boolean, boolean, char *, size_t,
                          struct i18n_noun *, struct onoun *);
staticfn char *barelook(char *, const char *, const char *);

/* the English key for obj's noun: xname() as if single, unpoisoned,
   undiluted and unnamed (a corpse as cxname() says it); FALSE for a fruit
   whose name is the player's, or another game's in a bones file: only the
   game's own, "slime mold", is a noun of the catalog */
staticfn boolean
objkey(struct obj *obj, char *key, size_t siz)
{
    char *s, *save_oname = (char *) 0;
    unsigned save_dil = 0, save_poi = 0, save_oid;

    if (obj->otyp == SLIME_MOLD) {
        struct fruit *f = fruit_from_indx(obj->spe);

        /* not OBJ_NAME(): initoptions_finish() renames the type "fruit" */
        if (!f || strcmp(f->fname, "slime mold"))
            return FALSE;
    }
    if (has_oname(obj)) {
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
    /* the English name, with its side effects (dknown, found artifact);
       the text xname() adds at the end of the game is no part of the key,
       and an o_id of 0 keeps it out, as distant_name() does */
    save_oid = obj->o_id;
    obj->o_id = 0;
    i18n_names_suspend(1);
    s = cxname_singular(obj);
    i18n_names_suspend(-1);
    obj->o_id = save_oid;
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

/* xname()'s side effects (observe_object(), a priest's bknown) for a
   corpse: objkey() takes its key from corpse_xname(), which has none */
staticfn void
corpse_seen(struct obj *obj)
{
    char *s;

    if (obj->otyp != CORPSE)
        return;
    i18n_names_suspend(1);
    s = xname(obj);
    i18n_names_suspend(-1);
    maybereleaseobuf(s);
}

/* the monster 'pmname' (an entry of msgctxt "monster", the form for a
   female one if asked) as a phrase for a template: with the article of
   kind 0 none, 1 a, 2 the unless it is a name, which takes none; the
   struct describes the phrase and obj, if not Null, is the corpse,
   statue or figurine whose monster it is (a name is told by its type) */
staticfn boolean
monphrase(
    const char *pmname,
    boolean female,
    int kind,
    char *out,
    size_t siz,
    struct i18n_noun *mm,
    struct obj *obj)
{
    char tmp[BUFSZ];
    size_t len;
    int g;

    if (!i18n_mnoun("monster", pmname, female, 1L, tmp, sizeof tmp, &g))
        return FALSE;
    mm->gender = g, mm->number = 0, mm->artlen = 0;
    mm->fixed = (obj && ismnum(obj->corpsenm)
                 && type_is_pname(&mons[obj->corpsenm])) ? 1 : 0;
    if (kind && !mm->fixed) {
        i18n_note_ex(tmp, mm, pmname, (const char *) 0);
        if (!i18n_article(out, siz, tmp, mm, (kind == 2)))
            return FALSE;
        if (!i18n_recall(out, mm, &len))
            return FALSE;
    } else {
        Snprintf(out, siz, "%s", tmp);
    }
    return TRUE;
}

/* the msgid of the template for the tin whose English name is 'key' and
   that has a monster in it: the key with the monster's name as %s, "tin
   of %s meat", "rotten tin of %s meat", "tin of smoked %s"; FALSE if it
   has none (an empty tin, spinach, a tin not opened yet) */
staticfn boolean
tinfmt(struct obj *obj, const char *key, char *msgid, size_t siz)
{
    int mnum = obj->corpsenm;
    const char *pm;
    char tail[BUFSZ];
    size_t kl, tl;

    if (!ismnum(mnum))
        return FALSE;
    pm = mons[mnum].pmnames[NEUTRAL];
    Snprintf(tail, sizeof tail, "%s%s", pm, vegetarian(&mons[mnum]) ? ""
                                                                    : " meat");
    kl = strlen(key), tl = strlen(tail);
    if (!strstr(key, " of ") || kl <= tl || strcmp(key + kl - tl, tail))
        return FALSE;
    Snprintf(msgid, siz, "%.*s%%s%s", (int) (kl - tl), key,
             vegetarian(&mons[mnum]) ? "" : " meat");
    return TRUE;
}

/* the noun of a thing that has a monster in it (a corpse, an egg, a
   statue, a figurine) or a tin that tells what is in it: the form for count n into out, its gender in *g;
   'key' is the English name of the object.  'full' says doname() is asking
   (a corpse and an egg then name their monster).  FALSE if the object is
   not one of these, or the language lacks a word of it. */
staticfn boolean
dynnoun(
    struct obj *obj,
    long n,
    boolean full,
    const char *key,
    char *out,
    size_t siz,
    int *g)
{
    struct i18n_noun mm;
    char inner[BUFSZ], msgid[BUFSZ];
    const char *pm;
    int mndx = obj->corpsenm, kind;
    boolean female = FALSE;

    switch (obj->otyp) {
    case CORPSE:
        if (!full || !ismnum(mndx))
            return FALSE;
        female = ((obj->spe & CORPSTAT_GENDER) == CORPSTAT_FEMALE);
        if (!monphrase(obj_pmname(obj), female,
                       (the_unique_pm(&mons[mndx])
                        && !type_is_pname(&mons[mndx])) ? 2 : 0,
                       inner, sizeof inner, &mm, obj))
            return FALSE;
        Strcpy(msgid, (the_unique_pm(&mons[mndx])
                       || type_is_pname(&mons[mndx])) ? "%s's corpse"
                                                      : "%s corpse");
        break;
    case EGG:
        if (!full || !ismnum(mndx))
            return FALSE;
        if (!monphrase(mons[mndx].pmnames[NEUTRAL], FALSE, 0, inner,
                       sizeof inner, &mm, (struct obj *) 0))
            return FALSE;
        Strcpy(msgid, "%s egg");
        break;
    case TIN:
        if (!tinfmt(obj, key, msgid, sizeof msgid)
            || !monphrase(mons[mndx].pmnames[NEUTRAL], FALSE, 0, inner,
                          sizeof inner, &mm, (struct obj *) 0))
            return FALSE;
        break;
    case STATUE:
    case FIGURINE:
        if (!ismnum(mndx))
            return FALSE;
        pm = obj_pmname(obj);
        female = ((obj->spe & CORPSTAT_GENDER) == CORPSTAT_FEMALE);
        /* the article is the one xname() puts after "of" */
        kind = (obj->otyp == FIGURINE) ? 1
               : type_is_pname(&mons[mndx]) ? 0
                 : the_unique_pm(&mons[mndx]) ? 2 : 1;
        if (!monphrase(pm, female, kind, inner, sizeof inner, &mm, obj))
            return FALSE;
        /* "empty statue of a newt": a statue the hero knows has nothing
           in it says so in the noun, where the language wants it */
        Sprintf(msgid, "%s%s%s of %%s",
                (full && obj->otyp == STATUE
                 && (obj->cknown || iflags.override_ID)
                 && !Has_contents(obj)) ? "empty " : "",
                (obj->otyp == STATUE && Role_if(PM_ARCHEOLOGIST)
                 && (obj->spe & CORPSTAT_HISTORIC) != 0) ? "historic " : "",
                (obj->otyp == STATUE) ? "statue" : "figurine");
        break;
    default:
        return FALSE;
    }
    return i18n_nounfmt(out, siz, "object", msgid, n, g, &mm, inner) >= 0;
}
/* a type the player called (potion called foo): the noun of what comes
   before " called " in the English name 'x->key', in the language, for
   count n; the player's text is left in x->called.  The class words of
   armor ("cloak", "boots") are words of msgctxt "garment". */
staticfn boolean
calledname(
    struct obj *obj,
    struct onoun *x,
    long n,
    char *out,
    size_t siz,
    int *g)
{
    const char *un = objects[obj->otyp].oc_uname, *p, *t;
    char pfx[BUFSZ];
    struct i18n_noun mm;
    size_t len;

    if (!un || !*un || (p = strstr(x->key, " called ")) == 0
        || !p[8] || strncmp(p + 8, un, strlen(p + 8)) != 0)
        return FALSE;
    Snprintf(pfx, sizeof pfx, "%.*s", (int) (p - x->key), x->key);
    if ((t = i18n_noun("object", pfx, n, g)) == 0) {
        t = i18n_term("garment", pfx, n);
        if (t == pfx || !i18n_recall(t, &mm, &len) || mm.gender < 0)
            return FALSE;
        *g = mm.gender;
    }
    Snprintf(out, siz, "%s", t);
    x->called = p + 8;
    return TRUE;
}

/* the name of artifact 'artinum' in the language, a noun remembered with its
   gender and without an article; one that has no "The" in English is a name
   that takes none.  artiname() itself if there is no language or no entry */
const char *
i18n_artiname(int artinum)
{
    const char *aname = artiname(artinum),
               *name = i18n_term("artifact", aname, 1L);
    struct i18n_noun m;
    size_t len;

    if (name != aname && strncmp(aname, "The ", 4)
        && i18n_recall(name, &m, &len)) {
        m.fixed = 1;
        i18n_note_ex(name, &m, aname, (const char *) 0);
    }
    return name;
}

/* the noun of an artifact that xname() calls by its name alone: that name
   instead of the noun of its type, whose gender 'm' has.  One that is not in
   the catalog stays as it is, but for a "The ..." the language would have to
   put an article on: FALSE, for English */
staticfn boolean
artinoun(
    struct obj *obj,
    char *out,
    size_t siz,
    struct i18n_noun *m,
    struct onoun *x)
{
    const char *aname = artiname(obj->oartifact),
               *name = i18n_artiname(obj->oartifact);
    struct i18n_noun mm;
    size_t len;

    if (name == aname) {
        if (!strncmp(aname, "The ", 4))
            return FALSE;
        m->fixed = 1;
    } else if (i18n_recall(name, &mm, &len)) {
        *m = mm;
    }
    Snprintf(out, siz, "%s", name);
    Snprintf(x->key, sizeof x->key, "%s", aname);
    x->alt[0] = '\0';
    x->called = (const char *) 0;
    x->pname = TRUE;
    return TRUE;
}

/* the translated noun for obj, in the form for count n, for xname() or,
   if 'full', doname(); also what the registry should know of it (see
   struct onoun) */
staticfn boolean
objnoun(
    struct obj *obj,
    long n,
    boolean full,
    char *out,
    size_t siz,
    struct i18n_noun *m,
    struct onoun *x)
{
    const char *t, *a, *size = (const char *) 0;
    char look[BUFSZ], msgid[BUFSZ];
    long other = (n == 1L) ? 2L : 1L;
    int g, g2;
    boolean dyn = FALSE;

    x->alt[0] = '\0';
    x->altg = -1;
    x->called = (const char *) 0;
    x->emptied = x->pname = FALSE;
    if (!objkey(obj, x->key, BUFSZ))
        return FALSE;
    Strcpy(look, x->key);
    switch (obj->otyp) {
    case CORPSE:
        Strcpy(look, "corpse");
        dyn = (full && ismnum(obj->corpsenm));
        break;
    case EGG:
        dyn = (full && ismnum(obj->corpsenm)
               && (obj->known || iflags.override_ID
                   || (svm.mvitals[obj->corpsenm].mvflags & MV_KNOWS_EGG)));
        break;
    case TIN:
        dyn = tinfmt(obj, x->key, msgid, sizeof msgid);
        break;
    case STATUE:
    case FIGURINE:
        dyn = ismnum(obj->corpsenm);
        break;
    default:
        if (obj->globby) {
            /* "small glob of brown pudding": the size is a template */
            Snprintf(look, sizeof look, "%s", OBJ_NAME(objects[obj->otyp]));
            size = (obj->owt <= 100) ? "small"
                   : (obj->owt <= 300) ? "medium"
                     : (obj->owt <= 500) ? "large" : "very large";
        }
        break;
    }
    if (dyn) {
        x->emptied = (full && obj->otyp == STATUE
                      && (obj->cknown || iflags.override_ID)
                      && !Has_contents(obj));
        if (!dynnoun(obj, n, full, x->key, out, siz, &g))
            return FALSE;
        if (dynnoun(obj, other, full, x->key, x->alt, BUFSZ, &g2))
            x->altg = g2;
        else
            x->alt[0] = '\0';
    } else {
        if ((t = i18n_noun("object", look, n, &g)) != 0) {
            Snprintf(out, siz, "%s", t);
            if ((a = i18n_noun("object", look, other, &g2)) != 0 && !size) {
                Snprintf(x->alt, BUFSZ, "%s", a);
                x->altg = g2;
            }
        } else if (!calledname(obj, x, n, out, siz, &g)) {
            return FALSE;
        }
    }
    m->gender = g;
    m->number = (n != 1L);
    m->artlen = 0;
    m->fixed = 0;
    if (size) {
        Snprintf(msgid, sizeof msgid, "%s %%s", size);
        if (!wrap(out, siz, msgid, m))
            return FALSE;
    }
    /* not sooner: objkey() is what makes a seen object known */
    return !obj_is_pname(obj) || artinoun(obj, out, siz, m, x);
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

/* does the candle have less than all its burning time left?  The same
   test as doname_base(): a lit one counts the time its timer has run */
staticfn boolean
candle_used(struct obj *obj)
{
    long full = candle_max_burn_time(obj), left = obj->age;

    if (obj->lamplit) {
        anything timer;

        timer = cg.zeroany;
        timer.a_obj = obj;
        left += peek_timer(BURN_OBJECT, &timer) - svm.moves;
    }
    return (left < full);
}

/* append_price_quote(), with doname()'s conditions, for a name in the
   language: the prices that the hero has been quoted for an object of type
   otyp, left out as a whole if they don't fit in siz */
staticfn void
add_price_quote(int otyp, boolean seen, char *np, size_t siz)
{
    char words[QBUFSZ];
    size_t len = strlen(np);

    if (iflags.pricequotes && seen && !objects[otyp].oc_name_known
        && *price_quote_words(otyp, words, sizeof words)
        && len + strlen(words) + sizeof " {}" <= siz)
        Sprintf(np + len, " {%s}", words);
}

/* states doname_base() shows that this copy does not render yet */
staticfn boolean
dn_unsupported(struct obj *obj)
{
    if ((wizard && iflags.wizweight)
        || ((obj->otyp == STATUE || obj->otyp == CORPSE
             || obj->otyp == FIGURINE) && wizard && iflags.wizmgender))
        return TRUE;
    return FALSE;
}

/* does doname_base() say that the wielded obj glows, because monsters that
   it warns of are near? */
staticfn boolean
dn_glows(struct obj *obj)
{
    return (!Blind && (obj->owornmask & W_WEP) && !gm.mrg_to_wielded
            && gw.warn_obj_cnt && obj == uwep
            && (EWarn_of_mon & W_WEP) != 0L);
}

/* the English text of the parenthesized states doname_base() appends,
   " (being worn)", " (weapon in right hand)"..., one after another; the
   hand is always "hand", the keys have no word for the foreclaw of a
   polymorphed hero */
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
        if (obj->owornmask & W_ARMOR) {
            const char *w = (obj == uskin) ? " (embedded in your skin)"
                            : doffing(obj) ? " (being doffed)"
                              : donning(obj) ? " (being donned)"
                                : " (being worn)";

            /* slippery fingers add "; slippery" inside the parenthesis */
            if (obj == uarmg && Glib)
                Snprintf(eos(st), siz - strlen(st), "\t%.*s; slippery)",
                         (int) strlen(w) - 1, w);
            else
                Snprintf(eos(st), siz - strlen(st), "\t%s", w);
            if (!Blind && obj->lamplit && artifact_light(obj))
                Snprintf(eos(st), siz - strlen(st), "\t (%s lit)",
                         arti_light_description(obj));
        }
        break;
    case TOOL_CLASS:
        if (obj->owornmask & (W_TOOL | W_SADDLE))
            Snprintf(eos(st), siz - strlen(st), "\t (being worn)");
        else if (obj->otyp == CANDELABRUM_OF_INVOCATION
                 || (obj->otyp == LEASH && obj->leashmon != 0))
            ; /* said by the caller, with arguments */
        else if ((obj->otyp == OIL_LAMP || obj->otyp == MAGIC_LAMP
                  || obj->otyp == BRASS_LANTERN || Is_candle(obj))
                 && obj->lamplit)
            Snprintf(eos(st), siz - strlen(st), "\t (lit)");
        break;
    case BALL_CLASS:
    case CHAIN_CLASS:
        if (obj->owornmask & (W_BALL | W_CHAIN))
            Snprintf(eos(st), siz - strlen(st), "\t (%s to you)",
                     (obj->owornmask & W_BALL) ? "chained" : "attached");
        break;
    case POTION_CLASS:
        if (obj->otyp == POT_OIL && obj->lamplit)
            Snprintf(eos(st), siz - strlen(st), "\t (lit)");
        break;
    case RING_CLASS:
    case FOOD_CLASS: /* meat ring */
        if (obj->owornmask & W_RING)
            Snprintf(eos(st), siz - strlen(st), "\t (on %s %s)",
                     (obj->owornmask & W_RINGR) ? "right" : "left", "hand");
        else if (obj->otyp == EGG && obj->spe == 1 && ismnum(obj->corpsenm)
                 && (obj->known || iflags.override_ID
                     || (svm.mvitals[obj->corpsenm].mvflags & MV_KNOWS_EGG)))
            Snprintf(eos(st), siz - strlen(st), "\t (laid by you)");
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
            hand_s = "hand";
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
            if (!Blind && !dn_glows(obj)
                && obj->lamplit && artifact_light(obj))
                Snprintf(eos(st), siz - strlen(st), "\t (%s lit)",
                         arti_light_description(obj));
        }
    }
    if (obj->owornmask & W_SWAPWEP) {
        if (u.twoweap)
            Snprintf(eos(st), siz - strlen(st), "\t (wielded in %s %s)",
                     URIGHTY ? "left" : "right", "hand");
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

/* the template "%s called %s" and "%s named %s" for the phrase np */
staticfn boolean
usertext(
    char *np,
    size_t siz,
    const struct i18n_noun *m,
    const char *msgid,
    const char *text)
{
    char tmp[BUFSZ];

    if (i18n_xformat(tmp, sizeof tmp, "objnam", msgid, m, np, text) < 0)
        return FALSE;
    Snprintf(np, siz, "%s", tmp);
    return TRUE;
}

/* the template "%s named %s", for an object that has a name of its own and
   is not called by it alone.  An artifact's is in the language, bare: the
   template may put an article on it.  The registry's key gets it too, as
   xname() writes it: a file is searched for what follows "named" */
staticfn boolean
named(
    struct obj *obj,
    char *np,
    size_t siz,
    const struct i18n_noun *m,
    struct onoun *x)
{
    const char *aname, *name;
    char eng[BUFSZ];

    if (!has_oname(obj) || x->pname)
        return TRUE;
    name = ONAME(obj);
    if (obj->oartifact) {
        Snprintf(eng, sizeof eng, "%s", name);
        if (!strncmp(eng, "The ", 4))
            eng[0] = lowc(eng[0]);
        Snprintf(eos(x->key), sizeof x->key - strlen(x->key), " named %s",
                 eng);
        aname = artiname(obj->oartifact);
        if ((name = i18n_artiname(obj->oartifact)) == aname)
            name = eng;
    }
    return usertext(np, siz, m, "%s named %s", name);
}

/* the text that xname() adds when the game is over: " with text ..." on a
   T-shirt or an alchemy smock, " labeled ..." on a candy bar, " with a ...
   motif" on a Hawaiian shirt.  The templates are the language's, so are
   the words on the cloth; the wrapper stays as it is, the motif is a word */
staticfn boolean
endtext(struct obj *obj, char *np, size_t siz, const struct i18n_noun *m)
{
    char tmp[BUFSZ];
    const char *lbl;

    if (!program_state.gameover || !obj->o_id)
        return TRUE;
    switch (obj->otyp) {
    case T_SHIRT:
    case ALCHEMY_SMOCK:
        return usertext(np, siz, m, "%s with text \"%s\"",
                        (obj->otyp == T_SHIRT) ? tshirt_text(obj, tmp)
                                               : apron_text(obj, tmp));
    case CANDY_BAR:
        lbl = candy_wrapper_text(obj);
        return !*lbl || usertext(np, siz, m, "%s labeled \"%s\"", lbl);
    case HAWAIIAN_SHIRT:
        return usertext(np, siz, m, "%s with %s motif",
                        i18n_gettext(hawaiian_motif(obj, tmp)));
    default:
        break;
    }
    return TRUE;
}

/* xname() in the language */
boolean
i18n_xname(struct obj *obj, unsigned cxn_flags, char *out, size_t siz)
{
    char np[BUFSZ];
    struct onoun x;
    struct i18n_noun m;
    long n = (cxn_flags & CXN_SINGULAR) ? 1L : obj->quan;
    boolean dknown, bare = TRUE;
    size_t n0;

    corpse_seen(obj);
    if (!objnoun(obj, n, FALSE, np, sizeof np, &m, &x))
        return FALSE;
    if (x.pname) {
        /* "Excalibur": xname() says nothing else about it */
        i18n_note_ex(np, &m, x.key, (const char *) 0);
        Snprintf(out, siz, "%s", np);
        return TRUE;
    }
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
    if (obj->oclass == FOOD_CLASS && iflags.partly_eaten_hack
        && obj->oeaten) {
        /* shrink_glob() wants this from xname() */
        if (!wrap(np, sizeof np, "partly eaten %s", &m))
            return FALSE;
        bare = FALSE;
    }
    if (x.called) {
        if (!usertext(np, sizeof np, &m, "%s called %s", x.called))
            return FALSE;
        bare = FALSE;
    }
    n0 = strlen(np);
    if (!endtext(obj, np, sizeof np, &m))
        return FALSE;
    if (strlen(np) != n0)
        bare = FALSE;
    if (has_oname(obj) && dknown) {
        if (!named(obj, np, sizeof np, &m, &x))
            return FALSE;
        bare = FALSE;
    }
    i18n_note_alt(np, &m, x.key, bare && x.alt[0] ? x.alt : (const char *) 0,
                  x.altg);
    Snprintf(out, siz, "%s", np);
    return TRUE;
}

/* doname() in the language */
boolean
i18n_doname(
    struct obj *obj,
    boolean with_price,
    boolean vague_quan,
    boolean with_cgender,
    char *out,
    size_t siz)
{
    char np[BUFSZ], tmp[BUFSZ], st[BUFSZ], msgid[BUFSZ], *p, *q;
    struct onoun x;
    struct i18n_noun m;
    boolean known, dknown, cknown, bknown, lknown;

    corpse_seen(obj);
    if (dn_unsupported(obj)
        || !objnoun(obj, obj->quan, TRUE, np, sizeof np, &m, &x))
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
        && !x.pname && !wrap(np, sizeof np, "poisoned %s", &m))
        return FALSE;
    if (obj->oclass == POTION_CLASS && dknown && obj->odiluted
        && !wrap(np, sizeof np, "diluted %s", &m))
        return FALSE;
    if (with_cgender && puzzling_corpse(obj)
        && (obj->spe & (CORPSTAT_MALE | CORPSTAT_FEMALE)) != 0
        && !wrap(np, sizeof np, (obj->spe & CORPSTAT_MALE) ? "male %s"
                                                           : "female %s", &m))
        return FALSE;
    if (obj->oclass == FOOD_CLASS && obj->oeaten
        && !wrap(np, sizeof np, "partly eaten %s", &m))
        return FALSE;
    if (Is_candle(obj) && candle_used(obj)
        && !wrap(np, sizeof np, "partly used %s", &m))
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
    /* a bag of tricks or a horn of plenty has no contents; when the number
       of its charges is known, " (0:0)" says that it is empty */
    if (cknown
        && ((obj->otyp == BAG_OF_TRICKS || obj->otyp == HORN_OF_PLENTY)
            ? (obj->spe == 0 && !known)
            : ((Is_container(obj) || obj->otyp == STATUE)
               && !Has_contents(obj) && !x.emptied))
        && !wrap(np, sizeof np, "empty %s", &m))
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
    if (x.called && !usertext(np, sizeof np, &m, "%s called %s", x.called))
        return FALSE;
    if (!x.pname && !endtext(obj, np, sizeof np, &m))
        return FALSE;
    if (dknown && !named(obj, np, sizeof np, &m, &x))
        return FALSE;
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
        /* the corpse of a unique monster or a person is "il cadavere di
           Medusa", though English has no article before her name */
        if (!i18n_article(tmp, sizeof tmp, np, &m,
                          (x.pname || the_unique_obj(obj)
                           || (obj->otyp == CORPSE && ismnum(obj->corpsenm)
                               && (the_unique_pm(&mons[obj->corpsenm])
                                   || type_is_pname(&mons[obj->corpsenm]))))))
            return FALSE;
        m.artlen = (int) (strlen(tmp) - strlen(np));
        Snprintf(np, sizeof np, "%s", tmp);
    }

    /* what is inside a container the hero has looked into */
    if ((cknown && Has_contents(obj))) {
        long itemcount = count_contents(obj, FALSE, FALSE, TRUE, FALSE);

        if (i18n_xformat(tmp, sizeof tmp, "objnam",
                         (itemcount == 1L) ? "%s containing %ld item"
                                           : "%s containing %ld items",
                         &m, np, itemcount) < 0)
            return FALSE;
        Snprintf(np, sizeof np, "%s", tmp);
    }
    /* states that have an argument: the monster a leash is attached to,
       the candles of the candelabrum */
    if (obj->otyp == LEASH && obj->leashmon != 0) {
        struct monst *mlsh = find_mid(obj->leashmon, FM_FMON);

        /* a dead or missing one is an impossible() the English way makes */
        if (!mlsh || DEADMONSTER(mlsh))
            return FALSE;
        if (i18n_xformat(tmp, sizeof tmp, "objnam", "%s (attached to %s)",
                         &m, np, noit_mon_nam(mlsh)) < 0)
            return FALSE;
        Snprintf(np, sizeof np, "%s", tmp);
    } else if (obj->otyp == CANDELABRUM_OF_INVOCATION
               && !(obj->owornmask & (W_TOOL | W_SADDLE))) {
        Sprintf(msgid, "%%s (%%d of 7 candle%s%s)", plur(obj->spe),
                !obj->lamplit ? " attached" : ", lit");
        if (i18n_xformat(tmp, sizeof tmp, "objnam", msgid, &m, np,
                         (int) obj->spe) < 0)
            return FALSE;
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
    /* only the wielded weapon glows, so nothing comes after this one */
    if (dn_glows(obj)) {
        Snprintf(msgid, sizeof msgid, "%%s (%s %%s)",
                 glow_verb(gw.warn_obj_cnt, TRUE));
        if (i18n_xformat(tmp, sizeof tmp, "objnam", msgid, &m, np,
                         glow_color(obj->oartifact)) < 0)
            return FALSE;
        Snprintf(np, sizeof np, "%s", tmp);
    }
    /* the shopkeeper's price, as doname_base() adds it */
    if (!iflags.suppress_price && !program_state.restoring) {
        /* np[] will be copied to out[], whose size is siz */
        size_t npsiz = min(siz, sizeof np);

        if (is_unpaid(obj)) {
            long quoted = unpaid_cost(obj, COST_CONTENTS);

            if (i18n_xformat(tmp, sizeof tmp, "objnam",
                             obj->unpaid ? "%s (unpaid, %ld %s)"
                                         : "%s (contents, %ld %s)",
                             &m, np, quoted, currency(quoted)) < 0)
                return FALSE;
            Snprintf(np, sizeof np, "%s", tmp);
            record_price_quote(obj->otyp, quoted / obj->quan, TRUE);
        } else if (with_price) {
            int nochrg = 0;
            long price = get_cost_of_shop_item(obj, &nochrg);

            if (price > 0L) {
                if (i18n_xformat(tmp, sizeof tmp, "objnam",
                                 nochrg ? "%s (contents, %ld %s)"
                                        : "%s (for sale, %ld %s)",
                                 &m, np, price, currency(price)) < 0)
                    return FALSE;
                record_price_quote(obj->otyp, price / obj->quan, TRUE);
            } else if (nochrg > 0) {
                if (i18n_xformat(tmp, sizeof tmp, "objnam", "%s (no charge)",
                                 &m, np) < 0)
                    return FALSE;
            } else {
                add_price_quote(obj->otyp, obj->dknown, np, npsiz);
                tmp[0] = '\0';
            }
            if (tmp[0])
                Snprintf(np, sizeof np, "%s", tmp);
        } else {
            add_price_quote(obj->otyp, dknown, np, npsiz);
        }
    }
    i18n_note_ex(np, &m, x.key, (const char *) 0);
    Snprintf(out, siz, "%s", np);
    return TRUE;
}

/* the noun for an object of type otyp, as xname() would have it if the type
   were discovered (known) or not and the object seen from close (seen) or
   not, whatever the player calls the type; this discovers nothing */
staticfn boolean
typenoun(
    int otyp,
    boolean known,
    boolean seen,
    char *out,
    size_t siz,
    struct i18n_noun *m,
    struct onoun *x)
{
    struct obj o;
    struct objclass *ocl = &objects[otyp];
    char *save_uname = ocl->oc_uname;
    unsigned save_known = ocl->oc_name_known;
    int save_override = iflags.override_ID;
    boolean res;

    (void) init_dummyobj(&o, (short) otyp, 1L);
    o.dknown = seen ? 1 : 0;
    if (known && o.oclass == AMULET_CLASS)
        o.known = 1; /* tells the real Amulet from its imitation */
    ocl->oc_uname = (char *) 0;
    ocl->oc_name_known = known ? 1 : 0;
    iflags.override_ID = 0; /* xname() would take the type for known */
    ++gd.distantname; /* keep xname() from noting that o has been seen */
    res = objnoun(&o, 1L, FALSE, out, siz, m, x);
    --gd.distantname;
    iflags.override_ID = save_override;
    ocl->oc_name_known = save_known;
    ocl->oc_uname = save_uname;
    return res;
}

/* how a type looks without the noun of its class, cls, when its name says
   that already: "pink" of "pink potion" beside "potion of healing", but the
   whole "red gem" beside "ruby"; the noun can come first or last */
staticfn char *
barelook(char *look, const char *name, const char *cls)
{
    size_t looklen = strlen(look), namelen = strlen(name),
           clslen = strlen(cls);

    if (looklen > clslen + 1 && namelen >= clslen) {
        char *lookend = look + looklen - clslen;
        const char *nameend = name + namelen - clslen;

        if (!strncmp(look, cls, clslen) && look[clslen] == ' '
            && !strncmp(name, cls, clslen)
            && (!name[clslen] || name[clslen] == ' '))
            return look + clslen + 1;
        if (!strcmp(lookend, cls) && lookend[-1] == ' '
            && !strcmp(nameend, cls)
            && (nameend == name || nameend[-1] == ' '))
            lookend[-1] = '\0';
    }
    return look;
}

/* the name of an object type as obj_typename() has it: what it is, what the
   player calls it and, in parentheses, how it looks.  'alt', if not Null, is
   the type's usual English name, which the discoveries list shows in brackets
   beside a Japanese one.  FALSE, and 'out' as it was, means use English */
boolean
i18n_typename(int otyp, const char *alt, char *out, size_t siz)
{
    char np[BUFSZ], tmp[BUFSZ], cls[BUFSZ], look[BUFSZ];
    struct onoun x, x2;
    struct i18n_noun m, m2;
    const struct objclass *ocl = &objects[otyp];
    const char *t, *un = ocl->oc_uname;
    boolean nn = ocl->oc_name_known, byclass;
    size_t len;

    if (!OBJ_NAME(*ocl))
        return FALSE;
    if (otyp == STRANGE_OBJECT || otyp == SLIME_MOLD) {
        /* xname() has no name for the first and says which fruit the second
           is, but the type is called that whatever the fruit */
        t = (otyp == SLIME_MOLD) ? i18n_term("object", "fruit", 1L)
                                 : i18n_term("symbol", "strange object", 1L);
        if (!i18n_recall(t, &m, &len))
            return FALSE;
        Snprintf(out, siz, "%s", t);
        return TRUE;
    }

    /* what obj_typename() calls just "potion" until it is discovered; any
       other type it calls by its looks */
    byclass = (ocl->oc_class == POTION_CLASS || ocl->oc_class == SCROLL_CLASS
               || ocl->oc_class == WAND_CLASS || ocl->oc_class == RING_CLASS
               || ocl->oc_class == AMULET_CLASS
               || ocl->oc_class == SPBOOK_CLASS);
    if (!typenoun(otyp, nn, nn || !byclass, np, sizeof np, &m, &x))
        return FALSE;
    if (otyp == CORPSE)
        Strcpy(x.key, "corpse"); /* xname() says of what */
    /* for an(), makeplural() and the like: simple_typename() leaves this */
    i18n_note_alt(np, &m, x.key, x.alt[0] ? x.alt : (const char *) 0, x.altg);

    look[0] = '\0';
    if (OBJ_DESCR(*ocl) && (nn || byclass)) {
        if (ocl->oc_class == SCROLL_CLASS && ocl->oc_magic) {
            Snprintf(look, sizeof look, " (%s)", OBJ_DESCR(*ocl)); /* label */
        } else {
            if (!typenoun(otyp, FALSE, TRUE, tmp, sizeof tmp, &m2, &x2)
                || !typenoun(otyp, FALSE, FALSE, cls, sizeof cls, &m2, &x2))
                return FALSE;
            Snprintf(look, sizeof look, " (%s)", barelook(tmp, np, cls));
        }
    }

    if (alt) {
        t = i18n_term("object", alt, 1L);
        if (t == alt) {
            /* OBJ_NAME() leaves the noun of the class out */
            Snprintf(tmp, sizeof tmp,
                     (ocl->oc_class == POTION_CLASS) ? "potion of %s"
                                                     : "pair of %s", alt);
            if ((t = i18n_term("object", tmp, 1L)) == tmp)
                return FALSE;
        }
        Snprintf(eos(np), sizeof np - strlen(np), " [%s]", t);
    }
    if (un) {
        if (!usertext(np, sizeof np, &m, "%s called %s", un))
            return FALSE;
        /* a very long name gives way to the looks, as in xcalled() */
        len = siz - 1 - min(strlen(look), siz - 1);
        np[utf8_cut_bytes(np, len)] = '\0';
    }
    Snprintf(out, siz, "%s%s", np, look);
    return TRUE;
}

/* corpse_xname() in the language: the name of a corpse with its monster,
   with the article that the flags ask for.  FALSE, and English, for what
   is not a name to show: an adjective of the killer's text ("rotted",
   "stolen"), a gender in front, no "corpse" at all, or a glob. */
boolean
i18n_corpse_xname(
    struct obj *obj,
    const char *adjective,
    unsigned cxf,
    char *out,
    size_t siz)
{
    char np[BUFSZ], tmp[BUFSZ];
    struct onoun x;
    struct i18n_noun m;
    int mndx = obj->corpsenm;
    long n = (cxf & CXN_SINGULAR) ? 1L : obj->quan;
    boolean uniq, pname, art = FALSE, definite = FALSE;

    if (obj->otyp != CORPSE || !ismnum(mndx) || (adjective && *adjective)
        || (cxf & (CXN_NOCORPSE | CXN_ADDGNDR)) != 0)
        return FALSE;
    if (!objnoun(obj, n, TRUE, np, sizeof np, &m, &x))
        return FALSE;
    uniq = the_unique_pm(&mons[mndx]);
    pname = type_is_pname(&mons[mndx]);
    if (cxf & CXN_NO_PFX) {
        art = FALSE;
    } else if (cxf & CXN_PFX_THE) {
        art = definite = TRUE;
    } else if (cxf & CXN_ARTICLE) {
        art = TRUE;
        definite = (uniq || pname);
    } else if (uniq && !pname) {
        art = definite = TRUE;
    }
    if (art) {
        if (!i18n_article(tmp, sizeof tmp, np, &m, definite))
            return FALSE;
        Snprintf(out, siz, "%s", tmp);
    } else {
        Snprintf(out, siz, "%s", np);
        i18n_note_alt(np, &m, x.key, x.alt[0] ? x.alt : (const char *) 0,
                      x.altg);
    }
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

#endif /* I18N */

/*i18n_obj.c*/
