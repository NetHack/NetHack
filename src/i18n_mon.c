/* NetHack 5.0	i18n_mon.c	*/
/* Copyright (c) Gabriele Brosulo, 2026. */
/* NetHack may be freely redistributed.  See license for details. */

#include "hack.h"

#ifdef I18N

/*
 * Monster names in the language chosen with the "language" option.
 *
 * x_monnam() calls i18n_monnam() first when i18n_names() is true; FALSE
 * means that some part of the name has no translation and the caller makes
 * the whole name in English, so a name is never half translated.  Every
 * monster name function (mon_nam, Monnam, a_monnam, y_monnam, noit_*,
 * some_mon_nam, Adjmonnam, noname_monnam...) goes through x_monnam().
 *
 * The noun is a catalog entry with msgctxt "monster" whose msgid is what
 * pmname() gives in English ("newt", "priestess"); see i18n_mnoun() in
 * i18n.c for its gender tags and the form for a female monster.  The
 * words that stand in for a monster nobody can see, "it", "someone" and
 * "something", are entries with msgctxt "pronoun", and so are "himself",
 * "herself", "itself" and "themselves" (i18n_reflexive() below).  What the
 * name says besides the noun is a template with msgctxt "monnam" whose
 * msgid is the English with %s for the noun phrase: "invisible %s",
 * "saddled %s", and "poor %s" for each adjective the code passes in; the
 * translation puts the words where the language wants them and agrees
 * them with %{1:...}.  The decisions copy those of x_monnam().
 *
 * Not translated, so English, as a whole: the hero, hallucination, priests
 * and minions, a shopkeeper that is not a plain invisible-less
 * shopkeeper, a monster with a given name that also has an adjective, is
 * called, or is a ghost or a player monster, and the rank of a player
 * monster.  A monster with a given name is just the name, which takes no
 * article, with the gender of its kind for the words that agree with it.
 */

staticfn boolean monnoun(struct monst *, const char *, char *, size_t,
                         struct i18n_noun *);
staticfn boolean monwrap(char *, size_t, const char *,
                         const struct i18n_noun *);
staticfn boolean pminion(struct monst *, int, unsigned, char *, size_t);

/* the translated noun for a monster of kind name 'pm_name' and sex
   (female or not) */
staticfn boolean
monnoun(
    struct monst *mtmp,
    const char *pm_name,
    char *out,
    size_t siz,
    struct i18n_noun *m)
{
    int g;

    if (!i18n_mnoun("monster", pm_name, (Mgender(mtmp) == FEMALE), 1L, out,
                    siz, &g))
        return FALSE;
    m->gender = g;
    m->number = 0;
    m->artlen = 0;
    m->fixed = 0;
    return TRUE;
}

/* np = template msgid (one %s, the noun phrase) applied to np */
staticfn boolean
monwrap(char *np, size_t siz, const char *msgid, const struct i18n_noun *m)
{
    char tmp[BUFSZ];

    if (i18n_xformat(tmp, sizeof tmp, "monnam", msgid, m, np) < 0)
        return FALSE;
    Snprintf(np, siz, "%s", tmp);
    return TRUE;
}

/* a priest or a minion, as priestname() makes the name: [article]
   [invisible] [renegade] [high or guardian] noun [of god].  The words
   around the noun are templates of context "monnam", the god follows
   as "%s of %s" */
staticfn boolean
pminion(
    struct monst *mtmp,
    int article,
    unsigned fl,
    char *out,
    size_t siz)
{
    struct permonst *mdat = mtmp->data;
    boolean aligned_priest = (mdat == &mons[PM_ALIGNED_CLERIC]),
            high_priest = (mdat == &mons[PM_HIGH_CLERIC]),
            priest = (mtmp->ispriest || aligned_priest || high_priest);
    struct i18n_noun m;
    char np[BUFSZ], tmp[BUFSZ];
    /* a temple priest polymorphed into something else is named by what
       it is now, as priestname() does */
    const char *what = (aligned_priest || high_priest)
                           ? (mtmp->female ? "priestess" : "priest")
                           : mon_pmname(mtmp);
    const char *kind;

    if (!monnoun(mtmp, what, np, sizeof np, &m))
        return FALSE;
    if (priest ? high_priest
               : (mtmp->mtame && !strcmpi(what, "Angel"))) {
        if (!monwrap(np, sizeof np, high_priest ? "high %s" : "guardian %s",
                     &m))
            return FALSE;
    }
    if (mtmp->isminion && EMIN(mtmp)->renegade
        && !monwrap(np, sizeof np, "renegade %s", &m))
        return FALSE;
    if (mtmp->minvis && (fl & I18N_MN_INVIS)
        && !monwrap(np, sizeof np, "invisible %s", &m))
        return FALSE;
    /* the god, except for the High Priest of the Astral Plane at a
       distance */
    if (!high_priest || (fl & I18N_MN_EXACT) || !Is_astralevel(&u.uz)
        || m_next2u(mtmp) || program_state.gameover) {
        if (i18n_xformat(tmp, sizeof tmp, "monnam", "%s of %s", &m, np,
                         align_gname(mon_aligntyp(mtmp))) < 0)
            return FALSE;
        Snprintf(np, sizeof np, "%s", tmp);
    }
    if (article == ARTICLE_NONE) {
        kind = (const char *) 0;
    } else if (article == ARTICLE_YOUR || article == ARTICLE_THE
               || (article == ARTICLE_A && high_priest)) {
        kind = "the";
    } else {
        kind = "a";
    }
    if (kind) {
        i18n_note_ex(np, &m, what, (const char *) 0);
        if (!i18n_kind(tmp, sizeof tmp, np, &m, kind))
            return FALSE;
        Snprintf(out, siz, "%s", tmp);
    } else {
        Snprintf(out, siz, "%s", np);
        i18n_note_ex(out, &m, what, (const char *) 0);
    }
    return TRUE;
}

/* x_monnam() in the language; 'fl' are the I18N_MN_ flags for what
   x_monnam() worked out about the monster and the request */
boolean
i18n_monnam(
    struct monst *mtmp,
    int article,
    const char *adjective,
    boolean called,
    unsigned fl,
    char *out,
    size_t siz)
{
    struct permonst *mdat = mtmp->data;
    struct i18n_noun m;
    char np[BUFSZ], tmp[BUFSZ], msgid[BUFSZ], key[BUFSZ];
    const char *pm_name, *kind;
    boolean name_at_start, has_adjectives, named;
    char *name;

    if (fl & I18N_MN_HALLU)
        return FALSE; /* random names, from the English lists */

    /* unseen monsters: it, someone, something */
    if (fl & I18N_MN_IT) {
        boolean s_one = humanoid(mdat) && !is_animal(mdat) && !mindless(mdat);

        return i18n_pronoun(!(fl & I18N_MN_AUGMENT) ? "it"
                            : s_one ? "someone" : "something", out, siz);
    }
    if ((mtmp->ispriest || mtmp->isminion) && !(fl & I18N_MN_MAPPEAR))
        return pminion(mtmp, article, fl, out, siz);

    pm_name = (fl & I18N_MN_MAPPEAR)
              ? pmname(&mons[mtmp->mappearance], Mgender(mtmp))
              : mon_pmname(mtmp);
    if (!monnoun(mtmp, pm_name, np, sizeof np, &m))
        return FALSE;

    /* a shopkeeper is just the name */
    if (mtmp->isshk && !(fl & I18N_MN_MAPPEAR)) {
        if ((adjective && article == ARTICLE_THE)
            || mdat != &mons[PM_SHOPKEEPER] || (fl & I18N_MN_INVIS))
            return FALSE;
        m.fixed = 1;
        Snprintf(np, sizeof np, "%s", shkname(mtmp));
        Snprintf(out, siz, "%s", np);
        i18n_note_ex(out, &m, pm_name, (const char *) 0);
        return TRUE;
    }

    /* adjectives, nearest to the noun first */
    named = ((fl & I18N_MN_NAME) && has_mgivenname(mtmp));
    has_adjectives = (adjective != 0 || (fl & I18N_MN_INVIS)
                      || ((fl & I18N_MN_SADDLE)
                          && (mtmp->misc_worn_check & W_SADDLE) && !Blind
                          && !Hallucination));
    if (named) {
        /* the name replaces the noun; anything else around it is English */
        name = MGIVENNAME(mtmp);
        if (has_adjectives || called || mdat == &mons[PM_GHOST]
            || is_mplayer(mdat) || mdat == &mons[PM_WIZARD_OF_YENDOR])
            return FALSE;
        m.fixed = 1;
        Snprintf(out, siz, "%s", name);
        i18n_note_ex(out, &m, pm_name, (const char *) 0);
        return TRUE;
    }
    if (is_mplayer(mdat) && !In_endgame(&u.uz))
        return FALSE; /* the rank, not the type */

    if (adjective && (strchr(adjective, '%') || strlen(adjective) > 40))
        return FALSE;
    if ((fl & I18N_MN_SADDLE) && (mtmp->misc_worn_check & W_SADDLE)
        && !Blind && !Hallucination
        && !monwrap(np, sizeof np, "saddled %s", &m))
        return FALSE;
    if ((fl & I18N_MN_INVIS) && !monwrap(np, sizeof np, "invisible %s", &m))
        return FALSE;
    if (adjective) {
        Snprintf(msgid, sizeof msgid, "%s %%s", adjective);
        if (!monwrap(np, sizeof np, msgid, &m))
            return FALSE;
    }

    /* the article, as x_monnam() chooses it */
    name_at_start = (boolean) type_is_pname(mdat);
    if (name_at_start && (article == ARTICLE_YOUR || !has_adjectives)) {
        if (mdat == &mons[PM_WIZARD_OF_YENDOR])
            article = ARTICLE_THE;
        else
            article = ARTICLE_NONE;
    } else if ((mdat->geno & G_UNIQ) != 0 && article == ARTICLE_A) {
        article = ARTICLE_THE;
    }
    switch (article) {
    case ARTICLE_YOUR:
        kind = "your";
        break;
    case ARTICLE_THE:
        kind = "the";
        break;
    case ARTICLE_A:
        kind = "a";
        break;
    case ARTICLE_NONE:
    default:
        kind = (const char *) 0;
        break;
    }
    if (kind) {
        i18n_note_ex(np, &m, pm_name, (const char *) 0);
        if (!i18n_kind(tmp, sizeof tmp, np, &m, kind))
            return FALSE;
        Snprintf(out, siz, "%s", tmp);
    } else {
        /* a bare noun has its other number to give makeplural() */
        key[0] = '\0';
        if (!has_adjectives) {
            int g2;

            if (!i18n_mnoun("monster", pm_name, (Mgender(mtmp) == FEMALE), 2L,
                            key, sizeof key, &g2) || g2 != m.gender)
                key[0] = '\0';
        }
        m.fixed = name_at_start ? 1 : 0;
        Snprintf(out, siz, "%s", np);
        i18n_note_ex(out, &m, pm_name, key[0] ? key : (const char *) 0);
    }
    return TRUE;
}

/* remember a shopkeeper's name, as shkname() gives it, as a name: it takes
   no article, so a translation can put a preposition before it and drop
   the 's that s_suffix() glues on.  The gender is the shopkeeper's sex's
   form of the monster noun, for the words that agree with it */
void
i18n_shkname(struct monst *mtmp, const char *name)
{
    struct i18n_noun m;
    char tmp[BUFSZ];
    int g = -1;

    if (!i18n_names())
        return;
    (void) i18n_mnoun("monster", "shopkeeper", (Mgender(mtmp) == FEMALE), 1L,
                      tmp, sizeof tmp, &g);
    m.gender = g, m.number = 0, m.artlen = 0, m.fixed = 1;
    i18n_note(name, &m);
}

/* remember a god's name, as align_gname() gives it, as a name: it takes no
   article, so a translation can put a preposition before it and drop the 's
   that s_suffix() glues on ("la voce di Anhur").  A name that the role
   tables mark with a leading underscore is a goddess */
void
i18n_godname(const char *name, boolean female)
{
    struct i18n_noun m;

    if (!i18n_names())
        return;
    m.gender = female ? 1 : 0, m.number = 0, m.artlen = 0, m.fixed = 1;
    i18n_note(name, &m);
}

/* "himself", "herself", "itself" or "themselves" in the language, in
   place; FALSE (and unchanged) if the catalog has no word for it */
boolean
i18n_reflexive(char *buf, size_t siz)
{
    char tmp[BUFSZ];

    if (!i18n_pronoun(buf, tmp, sizeof tmp) || strlen(tmp) >= siz)
        return FALSE;
    Strcpy(buf, tmp);
    return TRUE;
}

#endif /* I18N */

/*i18n_mon.c*/
