/* NetHack 5.0	i18n.c	*/
/* Copyright (c) Gabriele Brosulo, 2026. */
/* NetHack may be freely redistributed.  See license for details. */

#include "hack.h"
#include "dlb.h"

#ifdef I18N

/*
 * Translation catalogs.
 *
 * A catalog is a file lang_<code>.po in the game's data directory (or inside
 * the dlb archive): a subset of GNU gettext's PO format.  Entries are
 * separated by blank lines and made of
 *      msgctxt "context"               (optional)
 *      msgid "English text"
 *      msgid_plural "English plural"   (optional)
 *      msgstr "translation"            or msgstr[0] "..." msgstr[1] "..."
 * Lines starting with '#' are comments, adjacent "..." strings are
 * concatenated, and the escapes \n \t \\ \" are understood.  The entry with
 * an empty msgid is the file's header and is skipped, and so is an entry
 * with the flag "#, fuzzy", a translation that nobody has looked at yet.
 * Anything malformed is dropped without disturbing its neighbours and
 * counted; i18n_skipped() reports the count, and the msgid of the first, so
 * the caller can say so once.
 *
 * Lookup is by the English string itself, so with no language set (the
 * default) each lookup function is a single test and returns its argument.
 * The table is a chained hash keyed like gettext's: msgid alone, or
 * context + '\004' + msgid.
 *
 * i18n_vsnprintf() is vsnprintf() for formats that have no translation.  A
 * translated format is never handed to the C library: the English format
 * says what type each argument is, the arguments are read from the va_list
 * in that order, and the translation is rendered one conversion at a time.
 * That lets a translation drop or reorder arguments (%2$s) on every port,
 * and a translation whose conversions do not fit the English ones is
 * refused when the catalog is read, so a catalog cannot crash the game.
 * Supported conversions: d i u x X o c s p, with the length modifiers l and
 * ll on the integer ones, flags - + space # 0, width and precision as
 * numbers or '*', and %%.  Nothing else.
 *
 * What is stored, and what each caller may use.  Menus, prompts and the like
 * are not formats: they call i18n_gettext() and display what comes back, so
 * their msgids may hold a literal '%' ("100% wool").  Every entry is kept,
 * and has a flag, 'fmt', that says whether its msgstr is a valid format
 * translation of its msgid (i18n_fmt_ok(): conversions of the same types,
 * reordered or dropped, nothing added).  The rule is:
 *   - the msgid is a format with conversions (it parses, is sequential, and
 *     has at least one conversion): its msgstr must pass i18n_fmt_ok(), else
 *     the entry is dropped and counted, so a broken format translation can
 *     not be returned by anything;
 *   - any other msgid (no '%', only "%%", or a '%' that is not one of our
 *     conversions, which we cannot tell from a literal percent sign): the
 *     entry is kept with any msgstr, and 'fmt' says whether the msgstr
 *     happens to be a valid translation of the msgid as a format.
 * An entry with msgid_plural follows the same rule for each msgstr[n], which
 * must be a valid translation of both msgid and msgid_plural, since
 * i18n_ngettext() may hand either form's text to a formatter.
 * i18n_gettext() and i18n_pgettext() return the msgstr of any entry, as plain
 * text for the caller to display.  i18n_vsnprintf() renders an entry only if
 * 'fmt' is set, so the only msgstr ever interpreted as a format is one that
 * was checked against its msgid; otherwise it formats the English string.
 *
 * Grammar.  A translation (never an English format) may also contain
 *      %{1:o|a|i|e}    a selector: the form for the gender and number of
 *                      English argument 1 (a string), in the order of the
 *                      catalog's "agreement" classes, or one per gender;
 *                      'u' instead of a number means the hero
 *      %{OP}s          an operator on a string conversion (%{OP}2$s too):
 *                      OP is [^][kind|-][:prep]; kind (the, a, or any
 *                      other the catalog defines, like your) puts that
 *                      article on the noun phrase, - takes it off, nothing
 *                      keeps the phrase's own; :prep puts a preposition in
 *                      front, contracted with the article; ^ capitalizes
 * Gender and number come from noun phrases the name producers registered
 * with i18n_note() and that are recognized here by their text, so they
 * survive being copied; the rules (genders, agreement classes, articles,
 * contractions, word classes) are entries with msgctxt "grammar" in the
 * catalog.  When the catalog is read, an entry is dropped if a selector
 * does not have one form per agreement class or per gender (any selector,
 * in a catalog with no genders), or if an operator names an article kind
 * the catalog lacks.  For a phrase nobody registered, a selector picks its
 * first form and an operator leaves the argument as it is.
 *
 * A noun phrase that is a name (a pet called Fido, "qualcosa" for a monster
 * nobody sees) is registered as 'fixed': operators then put no article on
 * it, whatever the kind they ask for.  Monster names are nouns with
 * msgctxt "monster" (i18n_mnoun(), src/i18n_mon.c).
 *
 * The hero selector alone is also allowed in the msgstr of an entry whose
 * msgid has no conversion, which never goes through the formatter (a
 * message with no arguments, a menu line).  The catalog loader expands it
 * once, into the text for a male and for a female hero ('fem'), and lookup
 * picks one by flags.female.  Every other '%' in such a msgstr stays as it
 * is, and a %{u: that is not well formed makes the entry unusable.
 *
 * Quest messages (msgctxt "quest", msgid an English string of
 * dat/quest.lua) are not formats: their msgstr is text for the quest pager,
 * i18n_quest(), which uses its own % codes (%p the hero's name, %d the
 * god...).  The loader checks that every % is a quest code followed by at
 * most the capitalizing modifier C, or a selector %{u:m|f} (hero's gender)
 * or %{d:m|f} (the god's), or %%, and that no line is over 160 bytes, else
 * the entry is dropped; i18n_quest() resolves the selectors before the
 * pager substitutes the codes, so a name typed by the player is never read
 * as one.  Words the codes stand for come from i18n_qword().
 */

#define I18N_MAXFORMS 6      /* msgstr[0] .. msgstr[5] */
#define I18N_CODELEN 9       /* up to 8 letters and a NUL */
#define I18N_LINELEN 2560    /* longest PO line read; longer ones are bad */
#define I18N_CTXSEP '\004'   /* separates context from msgid in a key */
#define I18N_MAXARGS 16      /* arguments (including '*') in one format */
#define I18N_DIRLEN 120      /* longest %{...} directive */
#define I18N_NREG 32         /* noun phrases remembered */
#define I18N_SHORT 96        /* longest English key or other form kept */
#define I18N_CTXLEN 12       /* longest context of a word (i18n_term) */
#define I18N_NTERM 24        /* words handed out before a buffer is reused */
#define I18N_QCTX "quest"    /* context of quest messages */
#define I18N_QLINE 160       /* longest line of a quest message, bytes */

/* flags of a conversion */
#define CF_MINUS 1
#define CF_PLUS 2
#define CF_SPACE 4
#define CF_ALT 8
#define CF_ZERO 16

/* what va_arg() must fetch for an argument */
enum i18n_atype {
    AT_INT, AT_UINT, AT_LONG, AT_ULONG, AT_LLONG, AT_ULLONG, AT_STR, AT_PTR
};

/* one conversion specification, as parsed */
struct i18n_conv {
    int pos;                    /* 1-based argument number, 0 if sequential */
    int flags;                  /* CF_* */
    int width, prec;            /* -1 if absent */
    boolean wstar, pstar;       /* width or precision comes from an int arg */
    char conv;                  /* d i u x X o c s p, or % for "%%" */
    int len;                    /* 0, 1 for l, 2 for ll */
    enum i18n_atype type;
    const char *op;             /* %{OP}s: the OP text, else Null */
    int oplen;
};

/* an argument fetched from the va_list */
struct i18n_arg {
    enum i18n_atype type;
    union {
        int i;
        unsigned u;
        long l;
        unsigned long ul;
        long long ll;
        unsigned long long ull;
        const char *s;
        void *p;
    } v;
};

struct i18n_entry {
    struct i18n_entry *next;
    unsigned long hash;
    char *key;                  /* msgid, or context + I18N_CTXSEP + msgid */
    char *str[I18N_MAXFORMS];   /* msgstr forms; NULL if absent or empty */
    int nforms;                 /* number of msgstr forms in the file */
    boolean plural;             /* entry had msgid_plural */
    boolean fmt;                /* str[0] is a valid format translation of
                                 * the msgid; only then may it be rendered */
    boolean conv;               /* msgid is a format with conversions, so
                                 * its msgstr may hold grammar directives */
    boolean quest;              /* a quest message: see i18n_quest() */
    char *fem;                  /* str[0] for a female hero, if str[0] had
                                 * hero selectors; Null otherwise */
};

/* growable string, used while reading */
struct i18n_sbuf {
    char *p;
    size_t len, cap;
};

/* where the reader is within one PO entry */
enum i18n_pestate { PE_NONE, PE_CTX, PE_ID, PE_PLURAL, PE_STR };

/* a PO entry being assembled */
struct i18n_pe {
    enum i18n_pestate state;
    struct i18n_sbuf ctx, id, plural, str[I18N_MAXFORMS];
    struct i18n_sbuf *cur;      /* where "..." continuation lines go */
    int nforms, seen;           /* msgstr forms read; bitmask of indexes */
    boolean has_ctx, has_plural, bad, fuzzy;
    boolean fmt;                /* the msgstr passed i18n_fmt_ok() */
    boolean conv;               /* the msgid is a format with conversions */
    boolean quest;              /* context "quest", checked by hand */
};

staticfn unsigned long i18n_hash(const char *);
staticfn struct i18n_entry *i18n_find(const char *);
staticfn void i18n_grow(void);
staticfn void i18n_store(const char *, struct i18n_pe *);
staticfn void i18n_unload(void);
staticfn void i18n_sb_add(struct i18n_sbuf *, char);
staticfn void i18n_sb_reset(struct i18n_sbuf *);
staticfn boolean i18n_unquote(struct i18n_sbuf *, const char *);
staticfn const char *i18n_kw(const char *, const char *);
staticfn void i18n_pe_reset(struct i18n_pe *);
staticfn void i18n_drop(const char *);
staticfn void i18n_pe_bad(struct i18n_pe *);
staticfn void i18n_pe_text(struct i18n_pe *, const char *);
staticfn boolean i18n_plural_ok(struct i18n_pe *);
staticfn void i18n_pe_flush(struct i18n_pe *);
staticfn void i18n_parse_line(struct i18n_pe *, char *);
staticfn uchar i18n_setbyte(int);
staticfn boolean i18n_load(const char *);
staticfn boolean i18n_valid_code(const char *);
staticfn boolean i18n_conv(const char **, struct i18n_conv *);
staticfn boolean i18n_dir(const char **, const char **, int *);
staticfn boolean i18n_op_ok(const char *, int);
staticfn boolean i18n_sel_ok(const char *, int, const enum i18n_atype *,
                             int);
staticfn boolean i18n_scan(const char *, struct i18n_conv *, int *,
                           boolean *, boolean, const enum i18n_atype *, int);
staticfn int i18n_slots(const struct i18n_conv *, int, enum i18n_atype *);
staticfn boolean i18n_fmt_ok(const char *, const char *);
staticfn boolean i18n_is_format(const char *);
staticfn const char *i18n_strarg(const char *);
staticfn void i18n_fetch(struct i18n_arg *, const enum i18n_atype *, int,
                         int, const char *, va_list);
staticfn void i18n_lit(char *, size_t, size_t *, const char *, size_t);
staticfn void i18n_emit(char *, size_t, size_t *, const struct i18n_conv *,
                        int, int, const struct i18n_arg *);
staticfn int i18n_render(char *, size_t, const char *,
                         const struct i18n_arg *, int,
                         const struct i18n_noun *const *);
staticfn const char *i18n_gram(const char *);
staticfn boolean i18n_word(const char *, int, char *, size_t);
staticfn int i18n_windex(const char *, const char *, size_t);
staticfn int i18n_nwords(const char *);
staticfn boolean i18n_value(const char *, const char *, char *, size_t);
staticfn boolean i18n_phon(const char *, char *, size_t);
staticfn void i18n_pick_article(char *, size_t, const char *,
                                const struct i18n_noun *, const char *);
staticfn void i18n_join(char *, size_t, const char *, const char *);
staticfn void i18n_contract(char *, size_t, const char *, const char *);
staticfn void i18n_cap(char *);
staticfn void i18n_op(char *, size_t, const char *, int, const char *,
                      const struct i18n_noun *);
staticfn int i18n_form(int, int, int);
staticfn int i18n_hero(void);
staticfn void i18n_sel(char *, size_t, size_t *, const char *, int,
                       const struct i18n_arg *, int,
                       const struct i18n_noun *const *);
staticfn boolean i18n_quest_ok(const char *);
staticfn char *i18n_quest_resolve(const char *);
staticfn boolean i18n_hero_ok(const char *);
staticfn boolean i18n_hero_text(const char *, char **, char **);
staticfn boolean i18n_hero_expand(struct i18n_entry *);
staticfn const char *i18n_text(const struct i18n_entry *);
staticfn void i18n_check_grammar(void);
staticfn const char *i18n_tag(const char *, int *);
staticfn boolean i18n_tag_plural(const char *);
staticfn struct i18n_reg *i18n_reg_last(void);
staticfn const char *i18n_term_form(struct i18n_entry *, int, int *, int *);
staticfn boolean i18n_agree_ok(const char *, int, const enum i18n_atype *,
                               int);
staticfn void i18n_target(const char *, int, const struct i18n_arg *, int,
                          const struct i18n_noun *const *,
                          struct i18n_noun *);
staticfn void i18n_agree(char *, size_t, const char *,
                         const struct i18n_noun *);

static char i18n_lang[I18N_CODELEN];    /* "" when no language is set */
static char i18n_want[I18N_CODELEN];    /* what the option asked for */
static struct i18n_entry **i18n_tab;    /* hash buckets, a power of two */
static unsigned i18n_ntab, i18n_nent;
static int i18n_nskipped;               /* entries dropped by last load */
static char i18n_firstbad[60];          /* start of the first one's msgid */
static boolean i18n_hasgram;            /* catalog has a grammar section */
static int i18n_suspended;              /* English fallback in progress */
static struct i18n_reg {
    char text[BUFSZ];
    struct i18n_noun m;
    char eng[I18N_SHORT];   /* English name of the noun, or "" */
    char alt[I18N_SHORT];   /* the noun in the other number, or "" */
    int altg;               /* gender of alt, -1 if the same */
    char ctx[I18N_CTXLEN];  /* catalog context of a word, or "" */
} i18n_regs[I18N_NREG];                 /* noun phrases, a ring */
static int i18n_regnext;
static int i18n_cset = I18N_CHARSET;    /* the port's character set */

staticfn struct i18n_reg *i18n_reg_find(const char *, size_t *);
staticfn const char *i18n_artkind(const char *, const struct i18n_noun *,
                                  size_t *);
#ifdef LIVELOG
staticfn boolean i18n_logback(const char *, char *, size_t);
#endif
staticfn boolean i18n_put_article(char *, size_t, const char *,
                                  const struct i18n_noun *, const char *,
                                  boolean);

void
i18n_init(void)
{
    i18n_unload();
}

void
i18n_free(void)
{
    i18n_unload();
}

/* set the language, or with ""/NULL/"en" none; if the catalog cannot be
   opened, return FALSE and leave no language set */
boolean
i18n_set_language(const char *code)
{
    i18n_unload();
    if (!code || !*code || !strcmp(code, "en"))
        return TRUE;
    if (!i18n_valid_code(code) || !i18n_load(code))
        return FALSE;
    i18n_check_grammar();
    Strcpy(i18n_lang, code);
    (void) utf8_text(i18n_cset == I18N_UTF8);
    return TRUE;
}

/* record the language the player asked for, without reading the catalog
   (the data library may not be open yet); FALSE if the code is not usable */
boolean
i18n_choose_language(const char *code)
{
    if (!code || !*code || !strcmp(code, "en")) {
        i18n_want[0] = '\0';
        return TRUE;
    }
    if (!i18n_valid_code(code))
        return FALSE;
    Strcpy(i18n_want, code);
    return TRUE;
}

/* read the catalog of the recorded language; called once the data library
   is open and before the game windows exist, so a failure is reported
   with raw_printf() and the game goes on in English */
void
i18n_load_chosen(void)
{
    const char *bad;
    int nskipped;

    if (!*i18n_want || !strcmp(i18n_want, i18n_lang))
        return;
    if (!i18n_set_language(i18n_want)) {
        raw_printf("Cannot load language '%s'.", i18n_want);
        wait_synch();
    } else if ((nskipped = i18n_skipped(&bad)) > 0) {
        raw_printf("Language '%s': %d bad catalog entr%s skipped.",
                   i18n_want, nskipped, (nskipped == 1) ? "y" : "ies");
        if (*bad)
            raw_printf("The first starts with \"%s\".", bad);
        wait_synch();
    }
}

/* the code recorded by i18n_choose_language(), "" for none; it is what
   gets saved, so it survives a catalog that would not load */
const char *
i18n_chosen(void)
{
    return i18n_want;
}

const char *
i18n_language(void)
{
    return i18n_lang;
}

/* the name of the file to open for data file 'name' (help, history...): in
   a language, a translation of it, name.<lang>, is used if there is one;
   otherwise, or with no language, 'name' itself.  A translation that is
   missing or empty falls back, so a bad install never costs the player
   the text.  Names with a directory part are not data files. */
const char *
i18n_datafile(const char *name, char *buf, size_t siz)
{
    dlb *fp;
    boolean found;

    if (!i18n_lang[0] || !name || !*name || strchr(name, '/')
        || strchr(name, '\\')
        || strlen(name) + strlen(i18n_lang) + 2 > siz)
        return name;
    Sprintf(buf, "%s.%s", name, i18n_lang);
    fp = dlb_fopen(buf, RDTMODE);
    if (!fp)
        return name;
    found = (dlb_fgetc(fp) != EOF);
    (void) dlb_fclose(fp);
    return found ? buf : name;
}

/* how many entries the last load dropped; *first is the start of the msgid
   of the first one that has a msgid, "" if none has */
int
i18n_skipped(const char **first)
{
    *first = i18n_firstbad;
    return i18n_nskipped;
}

const char *
i18n_gettext(const char *msgid)
{
    struct i18n_entry *e;

    if (!i18n_lang[0])
        return msgid;
    e = i18n_find(msgid);
    return (e && e->str[0]) ? i18n_text(e) : msgid;
}

/* for display text that window ports copy into fixed buffers: use the
   translation only if it fits in 'siz' bytes, else keep the English */
const char *
i18n_gettext_fit(const char *msgid, size_t siz)
{
    const char *tr = i18n_gettext(msgid);

    return (tr == msgid || strlen(tr) < siz) ? tr : msgid;
}

const char *
i18n_pgettext(const char *ctx, const char *msgid)
{
    struct i18n_entry *e;
    char key[BUFSZ];

    if (!i18n_lang[0])
        return msgid;
    if (!ctx)
        return i18n_gettext(msgid);
    if (strlen(ctx) + 1 + strlen(msgid) >= sizeof key)
        return msgid;
    Sprintf(key, "%s%c%s", ctx, I18N_CTXSEP, msgid);
    e = i18n_find(key);
    return (e && e->str[0]) ? i18n_text(e) : msgid;
}

const char *
i18n_ngettext(const char *sing, const char *plur, long n)
{
    struct i18n_entry *e;
    int idx;

    if (i18n_lang[0] && (e = i18n_find(sing)) != 0) {
        /* Germanic rule for every language for now: form 0 for n == 1 and
           form 1 for the rest, or the last form the catalog has;
           per-language plural rules come later */
        idx = (n != 1L) ? 1 : 0;
        if (idx >= e->nforms)
            idx = e->nforms - 1;
        if (e->str[idx])
            return e->str[idx];
    }
    return (n == 1L) ? sing : plur;
}

/* [a-z][a-z_A-Z]{1,7}: a code goes into a file name, so be strict */
staticfn boolean
i18n_valid_code(const char *code)
{
    const char *p;

    if (!(*code >= 'a' && *code <= 'z'))
        return FALSE;
    for (p = code + 1; *p; ++p)
        if (!(*p == '_' || (*p >= 'a' && *p <= 'z')
              || (*p >= 'A' && *p <= 'Z')))
            return FALSE;
    return (p - code >= 2 && p - code < I18N_CODELEN);
}

/* FNV-1a, kept to 32 bits */
staticfn unsigned long
i18n_hash(const char *s)
{
    unsigned long h = 2166136261UL;

    for (; *s; ++s)
        h = ((h ^ (unsigned long) (uchar) *s) * 16777619UL) & 0xffffffffUL;
    return h;
}

staticfn struct i18n_entry *
i18n_find(const char *key)
{
    unsigned long h;
    struct i18n_entry *e;

    if (!i18n_tab)
        return (struct i18n_entry *) 0;
    h = i18n_hash(key);
    for (e = i18n_tab[h & (i18n_ntab - 1)]; e; e = e->next)
        if (e->hash == h && !strcmp(e->key, key))
            return e;
    return (struct i18n_entry *) 0;
}

/* double the number of buckets (or create the table) */
staticfn void
i18n_grow(void)
{
    unsigned i, nn = i18n_ntab ? i18n_ntab * 2U : 256U;
    struct i18n_entry **nt, *e, *nxt;

    nt = (struct i18n_entry **) alloc(nn * (unsigned) sizeof *nt);
    (void) memset((genericptr_t) nt, 0, nn * sizeof *nt);
    for (i = 0; i < i18n_ntab; ++i)
        for (e = i18n_tab[i]; e; e = nxt) {
            nxt = e->next;
            e->next = nt[e->hash & (nn - 1)];
            nt[e->hash & (nn - 1)] = e;
        }
    if (i18n_tab)
        free((genericptr_t) i18n_tab);
    i18n_tab = nt;
    i18n_ntab = nn;
}

/* add the finished entry in 'pe' under 'key'; a repeated key replaces the
   earlier one; an entry with nothing translated is not worth keeping */
staticfn void
i18n_store(const char *key, struct i18n_pe *pe)
{
    struct i18n_entry *e;
    int i;
    boolean any = FALSE;

    for (i = 0; i < pe->nforms; ++i)
        if (pe->str[i].len)
            any = TRUE;
    if (!any)
        return;

    e = i18n_find(key);
    if (e) {
        for (i = 0; i < I18N_MAXFORMS; ++i)
            if (e->str[i])
                free((genericptr_t) e->str[i]), e->str[i] = (char *) 0;
        if (e->fem)
            free((genericptr_t) e->fem), e->fem = (char *) 0;
    } else {
        if (!i18n_tab || i18n_nent >= i18n_ntab * 2U)
            i18n_grow();
        e = (struct i18n_entry *) alloc(sizeof *e);
        (void) memset((genericptr_t) e, 0, sizeof *e);
        e->key = dupstr(key);
        e->hash = i18n_hash(key);
        e->next = i18n_tab[e->hash & (i18n_ntab - 1)];
        i18n_tab[e->hash & (i18n_ntab - 1)] = e;
        ++i18n_nent;
    }
    e->nforms = pe->nforms;
    e->plural = pe->has_plural;
    e->fmt = pe->fmt;
    e->conv = pe->conv;
    e->quest = pe->quest;
    for (i = 0; i < pe->nforms; ++i)
        if (pe->str[i].len)
            e->str[i] = dupstr(pe->str[i].p);
}

/* drop the catalog and the language */
staticfn void
i18n_unload(void)
{
    unsigned i;
    int k;
    struct i18n_entry *e, *nxt;

    for (i = 0; i < i18n_ntab; ++i)
        for (e = i18n_tab[i]; e; e = nxt) {
            nxt = e->next;
            for (k = 0; k < I18N_MAXFORMS; ++k)
                if (e->str[k])
                    free((genericptr_t) e->str[k]);
            if (e->fem)
                free((genericptr_t) e->fem);
            free((genericptr_t) e->key);
            free((genericptr_t) e);
        }
    if (i18n_tab)
        free((genericptr_t) i18n_tab);
    i18n_tab = (struct i18n_entry **) 0;
    i18n_ntab = i18n_nent = 0;
    i18n_nskipped = 0;
    i18n_firstbad[0] = '\0';
    i18n_lang[0] = '\0';
    (void) utf8_text(ENGLISH_UTF8);
    i18n_hasgram = FALSE;
    i18n_suspended = 0;
    for (k = 0; k < I18N_NREG; ++k)
        i18n_regs[k].text[0] = '\0';
}

/* ---- the safe formatter ---- */

/* parse the conversion that follows a '%' at *pp; on success advance *pp
   past it; FALSE if it is not one we support */
staticfn boolean
i18n_conv(const char **pp, struct i18n_conv *cv)
{
    const char *p = *pp, *q;
    int n, nd;

    (void) memset((genericptr_t) cv, 0, sizeof *cv);
    cv->width = cv->prec = -1;
    if (*p == '%') {
        cv->conv = '%';
        *pp = p + 1;
        return TRUE;
    }
    /* "N$" selects an argument; a leading 0 is a flag, not a number */
    for (q = p, n = 0, nd = 0; *q >= '0' && *q <= '9' && nd < 4; ++q, ++nd)
        n = n * 10 + (*q - '0');
    if (q > p && *q == '$' && n > 0) {
        if (n > I18N_MAXARGS)
            return FALSE;
        cv->pos = n;
        p = q + 1;
    }
    for (;; ++p) {
        if (*p == '-')
            cv->flags |= CF_MINUS;
        else if (*p == '+')
            cv->flags |= CF_PLUS;
        else if (*p == ' ')
            cv->flags |= CF_SPACE;
        else if (*p == '#')
            cv->flags |= CF_ALT;
        else if (*p == '0')
            cv->flags |= CF_ZERO;
        else
            break;
    }
    if (*p == '*') {
        if (cv->pos)
            return FALSE;
        cv->wstar = TRUE;
        ++p;
    } else if (*p >= '0' && *p <= '9') {
        for (n = 0, nd = 0; *p >= '0' && *p <= '9'; ++p, ++nd) {
            if (nd >= 4)
                return FALSE;
            n = n * 10 + (*p - '0');
        }
        cv->width = n;
    }
    if (*p == '.') {
        ++p;
        if (*p == '*') {
            if (cv->pos)
                return FALSE;
            cv->pstar = TRUE;
            ++p;
        } else {
            for (n = 0, nd = 0; *p >= '0' && *p <= '9'; ++p, ++nd) {
                if (nd >= 4)
                    return FALSE;
                n = n * 10 + (*p - '0');
            }
            cv->prec = n; /* "%.s" means precision 0 */
        }
    }
    if (*p == 'l') {
        cv->len = 1;
        if (*++p == 'l') {
            cv->len = 2;
            ++p;
        }
    }
    cv->conv = *p;
    switch (*p) {
    case 'd':
    case 'i':
        cv->type = (cv->len == 0) ? AT_INT
                   : (cv->len == 1) ? AT_LONG : AT_LLONG;
        break;
    case 'u':
    case 'x':
    case 'X':
    case 'o':
        cv->type = (cv->len == 0) ? AT_UINT
                   : (cv->len == 1) ? AT_ULONG : AT_ULLONG;
        break;
    case 'c':
    case 's':
    case 'p':
        if (cv->len)
            return FALSE;
        cv->type = (*p == 'c') ? AT_INT : (*p == 's') ? AT_STR : AT_PTR;
        break;
    default:
        return FALSE; /* includes %n, %f and a '%' at the end */
    }
    /* only flags that mean something for this conversion */
    if (((cv->flags & (CF_PLUS | CF_SPACE)) && *p != 'd' && *p != 'i')
        || ((cv->flags & CF_ALT) && *p != 'x' && *p != 'X' && *p != 'o')
        || ((cv->flags & CF_ZERO) && (*p == 'c' || *p == 's' || *p == 'p')))
        return FALSE;
    *pp = p + 1;
    return TRUE;
}

/* at *pp (just past a '%') is "{...}": set *dir and *len to the text
   between the braces and advance *pp past them; FALSE if malformed */
staticfn boolean
i18n_dir(const char **pp, const char **dir, int *len)
{
    const char *p = *pp + 1, *q;

    for (q = p; *q && *q != '}'; ++q)
        if (*q == '{' || *q == '%' || q - p >= I18N_DIRLEN)
            return FALSE;
    if (*q != '}')
        return FALSE;
    *dir = p;
    *len = (int) (q - p);
    *pp = q + 1;
    return TRUE;
}

/* is OP, the inside of %{OP}s, [^][kind|-][:prep] with kind and prep
   words?  Whether the grammar has an article of that kind is checked
   after loading */
staticfn boolean
i18n_op_ok(const char *op, int len)
{
    const char *end = op + len, *colon, *wend, *p;

    if (op < end && *op == '^')
        ++op;
    colon = (const char *) memchr(op, ':', (size_t) (end - op));
    wend = colon ? colon : end;
    if (!(wend - op == 1 && *op == '-'))
        for (p = op; p < wend; ++p)
            if (!(*p >= 'a' && *p <= 'z'))
                return FALSE;
    if (colon) {
        if (colon + 1 >= end)
            return FALSE; /* empty preposition */
        for (p = colon + 1; p < end; ++p)
            if (*p == ' ' || *p == ':' || *p == '|' || *p == '^')
                return FALSE;
    }
    return TRUE;
}

/* is SEL, the inside of a selector %{key:form|form...}, usable with an
   English format whose argument types are slots[0..ns-1]?  The number of
   forms is checked against the grammar after loading */
staticfn boolean
i18n_sel_ok(const char *sel, int len, const enum i18n_atype *slots, int ns)
{
    const char *end = sel + len, *p;
    int k = 0;

    if (sel < end && *sel == 'u') {
        p = sel + 1;
    } else {
        for (p = sel; p < end && *p >= '0' && *p <= '9' && k < 100; ++p)
            k = k * 10 + (*p - '0');
        if (p == sel || k < 1 || k > ns || slots[k - 1] != AT_STR)
            return FALSE;
    }
    if (p >= end || *p != ':')
        return FALSE;
    return (memchr(p, '|', (size_t) (end - p)) != 0);
}

/* is AGREE, the inside of %{=target}s, usable with an English format whose
   argument types are slots[0..ns-1]?  The target is the number of a string
   argument, u for the hero, or an agreement class like fs; whether the
   catalog has that class is checked after loading */
staticfn boolean
i18n_agree_ok(
    const char *agree,
    int len,
    const enum i18n_atype *slots,
    int ns)
{
    const char *end = agree + len, *p = agree + 1;
    int k = 0;

    if (p >= end)
        return FALSE;
    if (*p >= '0' && *p <= '9') {
        for (; p < end && *p >= '0' && *p <= '9' && k < 100; ++p)
            k = k * 10 + (*p - '0');
        return (p == end && k >= 1 && slots && k <= ns
                && slots[k - 1] == AT_STR);
    }
    if (end - p == 1 && *p == 'u')
        return TRUE;
    for (; p < end; ++p)
        if (!(*p >= 'a' && *p <= 'z'))
            return FALSE;
    return (end - agree >= 3);
}

/* parse every conversion in 'fmt' (not counting "%%"); FALSE if any is
   unsupported, there are too many, or sequential and positional ones are
   mixed; *positional says which kind they are; with 'ext' (a translation)
   grammar directives are accepted too, selectors checked against the
   English argument types slots[0..ns-1] and otherwise skipped */
staticfn boolean
i18n_scan(
    const char *fmt,
    struct i18n_conv *cvs,
    int *ncv,
    boolean *positional,
    boolean ext,
    const enum i18n_atype *slots,
    int ns)
{
    const char *p = fmt, *dir;
    struct i18n_conv cv;
    int dirlen;

    *ncv = 0;
    *positional = FALSE;
    while ((p = strchr(p, '%')) != 0) {
        ++p;
        dir = (const char *) 0, dirlen = 0;
        if (ext && *p == '{') {
            if (!i18n_dir(&p, &dir, &dirlen))
                return FALSE;
            if (memchr(dir, '|', (size_t) dirlen)) {
                if (!i18n_sel_ok(dir, dirlen, slots, ns))
                    return FALSE;
                continue; /* a selector consumes no argument */
            }
            if (*dir == '=' ? !i18n_agree_ok(dir, dirlen, slots, ns)
                            : !i18n_op_ok(dir, dirlen))
                return FALSE;
        }
        if (!i18n_conv(&p, &cv))
            return FALSE;
        if (dir && (cv.conv != 's' || cv.flags || cv.width >= 0
                    || cv.prec >= 0 || cv.wstar || cv.pstar))
            return FALSE; /* an operator applies to a plain %s */
        cv.op = dir;
        cv.oplen = dirlen;
        if (cv.conv == '%')
            continue;
        if (*ncv >= I18N_MAXARGS)
            return FALSE;
        if (*ncv == 0)
            *positional = (cv.pos != 0);
        else if ((cv.pos != 0) != *positional)
            return FALSE;
        cvs[(*ncv)++] = cv;
    }
    return TRUE;
}

/* the argument types a sequential format consumes, in order, '*' included;
   returns how many, or -1 if there would be too many */
staticfn int
i18n_slots(const struct i18n_conv *cvs, int ncv, enum i18n_atype *slots)
{
    int i, n = 0;

    for (i = 0; i < ncv; ++i) {
        if (n + 1 + (cvs[i].wstar ? 1 : 0) + (cvs[i].pstar ? 1 : 0)
            > I18N_MAXARGS)
            return -1;
        if (cvs[i].wstar)
            slots[n++] = AT_INT;
        if (cvs[i].pstar)
            slots[n++] = AT_INT;
        slots[n++] = cvs[i].type;
    }
    return n;
}

/* for a caller that builds the argument list itself: the type of each
   argument 'fmt' takes, in order, '*' included, as one character each in
   'types' (not a string): i int (also %c), u unsigned, l long, L unsigned
   long, q long long, Q unsigned long long, s char *, p void *.  Returns how
   many, or -1 if the format is not one i18n_vsnprintf() reads (including
   %n and positional ones) or takes more than 'maxn' arguments */
int
i18n_fmt_types(const char *fmt, char *types, int maxn)
{
    static const char tchar[] = "iulLqQsp"; /* in enum i18n_atype order */
    struct i18n_conv cvs[I18N_MAXARGS];
    enum i18n_atype slots[I18N_MAXARGS];
    int ncv, n, i;
    boolean positional;

    if (!i18n_scan(fmt, cvs, &ncv, &positional, FALSE,
                   (const enum i18n_atype *) 0, 0) || positional
        || (n = i18n_slots(cvs, ncv, slots)) < 0 || n > maxn)
        return -1;
    for (i = 0; i < n; ++i)
        types[i] = tchar[slots[i]];
    return n;
}

/* can the translation 'tr' be rendered from the arguments of English
   format 'eng'? */
staticfn boolean
i18n_fmt_ok(const char *eng, const char *tr)
{
    struct i18n_conv ec[I18N_MAXARGS], tc[I18N_MAXARGS];
    enum i18n_atype slots[I18N_MAXARGS];
    int ne, nt, ns, i, idx, next;
    boolean epos, tpos, star = FALSE;

    if (!strchr(eng, '%'))
        return (strchr(tr, '%') == 0);
    if (!i18n_scan(eng, ec, &ne, &epos, FALSE,
                   (const enum i18n_atype *) 0, 0) || epos
        || (ns = i18n_slots(ec, ne, slots)) < 0)
        return FALSE;
    if (!i18n_scan(tr, tc, &nt, &tpos, TRUE, slots, ns))
        return FALSE;
    for (i = 0; i < nt; ++i)
        if (tc[i].wstar || tc[i].pstar)
            star = TRUE;
    if (star) {
        /* '*' is only accepted where it is plainly the English one */
        if (tpos || nt != ne)
            return FALSE;
        for (i = 0; i < nt; ++i)
            if (tc[i].type != ec[i].type || tc[i].wstar != ec[i].wstar
                || tc[i].pstar != ec[i].pstar)
                return FALSE;
        return TRUE;
    }
    for (i = 0, next = 0; i < nt; ++i) {
        idx = tc[i].pos ? tc[i].pos - 1 : next++;
        if (idx >= ns || slots[idx] != tc[i].type)
            return FALSE;
    }
    return TRUE;
}

/* is 'msgid' a format with conversions, as far as our formatter can tell?
   if not (no '%', only "%%", or something that is not one of ours, such as
   a literal percent sign), it is plain text */
staticfn boolean
i18n_is_format(const char *msgid)
{
    struct i18n_conv cvs[I18N_MAXARGS];
    enum i18n_atype slots[I18N_MAXARGS];
    int n;
    boolean positional;

    return (strchr(msgid, '%') != 0
            && i18n_scan(msgid, cvs, &n, &positional, FALSE,
                         (const enum i18n_atype *) 0, 0) && !positional
            && n > 0 && i18n_slots(cvs, n, slots) >= 0);
}

/* the shared words "something" and "Something", which stand for what the
   hero cannot make out, are an argument of many messages: the language's
   word for them.  They are told by address, so that a text of the player's
   which reads the same stays as it is, like any other argument */
staticfn const char *
i18n_strarg(const char *s)
{
    static char words[2][I18N_SHORT];
    char *w;

    if ((s != something && s != Something) || !i18n_names())
        return s;
    w = words[(s == Something) ? 1 : 0];
    if (!i18n_pronoun(something, w, sizeof words[0]))
        return s;
    if (s == Something)
        i18n_cap(w);
    return w;
}

/* read the arguments of an English format from the va_list; the types
   come from i18n_slots(); argument 'skip' (if not -1) is the string 'first'
   and is not in the va_list */
staticfn void
i18n_fetch(
    struct i18n_arg *args,
    const enum i18n_atype *slots,
    int n,
    int skip,
    const char *first,
    va_list ap)
{
    int i;

    for (i = 0; i < n; ++i) {
        args[i].type = slots[i];
        if (i == skip) {
            args[i].v.s = i18n_strarg(first);
            continue;
        }
        switch (slots[i]) {
        case AT_INT:
            args[i].v.i = va_arg(ap, int);
            break;
        case AT_UINT:
            args[i].v.u = va_arg(ap, unsigned);
            break;
        case AT_LONG:
            args[i].v.l = va_arg(ap, long);
            break;
        case AT_ULONG:
            args[i].v.ul = va_arg(ap, unsigned long);
            break;
        case AT_LLONG:
            args[i].v.ll = va_arg(ap, long long);
            break;
        case AT_ULLONG:
            args[i].v.ull = va_arg(ap, unsigned long long);
            break;
        case AT_STR:
            args[i].v.s = i18n_strarg(va_arg(ap, const char *));
            break;
        case AT_PTR:
            args[i].v.p = va_arg(ap, void *);
            break;
        }
    }
}

/* append literal text; 'total' counts what the result would be, the buffer
   keeps room for the terminating NUL */
staticfn void
i18n_lit(char *buf, size_t siz, size_t *total, const char *s, size_t len)
{
    size_t k;

    for (k = 0; k < len; ++k)
        if (*total + k + 1 < siz)
            buf[*total + k] = s[k];
    *total += len;
}

DISABLE_WARNING_FORMAT_NONLITERAL

/* append one conversion, rendered by snprintf from a rebuilt single
   conversion spec; width and prec are the values to use (-1 for none) */
staticfn void
i18n_emit(
    char *buf,
    size_t siz,
    size_t *total,
    const struct i18n_conv *cv,
    int width,
    int prec,
    const struct i18n_arg *a)
{
    char spec[40], *sp = spec;
    char *dst = (*total < siz) ? buf + *total : (char *) 0;
    size_t room = dst ? siz - *total : 0;
    int n = 0;

    *sp++ = '%';
    if (cv->flags & CF_MINUS)
        *sp++ = '-';
    if (cv->flags & CF_PLUS)
        *sp++ = '+';
    if (cv->flags & CF_SPACE)
        *sp++ = ' ';
    if (cv->flags & CF_ALT)
        *sp++ = '#';
    if (cv->flags & CF_ZERO)
        *sp++ = '0';
    if (width >= 0)
        sp += snprintf(sp, sizeof spec - (size_t) (sp - spec), "%d", width);
    if (prec >= 0)
        sp += snprintf(sp, sizeof spec - (size_t) (sp - spec), ".%d", prec);
    if (cv->len >= 1)
        *sp++ = 'l';
    if (cv->len >= 2)
        *sp++ = 'l';
    *sp++ = cv->conv;
    *sp = '\0';

    switch (a->type) {
    case AT_INT:
        n = snprintf(dst, room, spec, a->v.i);
        break;
    case AT_UINT:
        n = snprintf(dst, room, spec, a->v.u);
        break;
    case AT_LONG:
        n = snprintf(dst, room, spec, a->v.l);
        break;
    case AT_ULONG:
        n = snprintf(dst, room, spec, a->v.ul);
        break;
    case AT_LLONG:
        n = snprintf(dst, room, spec, a->v.ll);
        break;
    case AT_ULLONG:
        n = snprintf(dst, room, spec, a->v.ull);
        break;
    case AT_STR:
        n = snprintf(dst, room, spec, a->v.s);
        break;
    case AT_PTR:
        n = snprintf(dst, room, spec, a->v.p);
        break;
    }
    if (n > 0)
        *total += (size_t) n;
}

/* render translation 'tr', which i18n_fmt_ok() accepted, from the English
   arguments; metas[i], if given and not Null, describes the noun phrase
   in string argument i; returns the length the result would have, like
   vsnprintf */
staticfn int
i18n_render(
    char *buf,
    size_t siz,
    const char *tr,
    const struct i18n_arg *args,
    int nargs,
    const struct i18n_noun *const *metas)
{
    const char *p = tr, *op;
    struct i18n_conv cv;
    size_t total = 0, run;
    int next = 0, idx, width, prec, oplen;
    char opbuf[BUFSZ * 2];

    while (*p) {
        if (*p != '%') {
            run = strcspn(p, "%");
            i18n_lit(buf, siz, &total, p, run);
            p += run;
            continue;
        }
        ++p;
        op = (const char *) 0, oplen = 0;
        if (*p == '{') {
            if (!i18n_dir(&p, &op, &oplen))
                break; /* cannot happen: the catalog was checked at load */
            if (memchr(op, '|', (size_t) oplen)) {
                i18n_sel(buf, siz, &total, op, oplen, args, nargs, metas);
                continue;
            }
        }
        if (!i18n_conv(&p, &cv))
            break; /* cannot happen: the catalog was checked at load */
        if (cv.conv == '%') {
            i18n_lit(buf, siz, &total, "%", 1);
            continue;
        }
        width = cv.width;
        prec = cv.prec;
        if (cv.wstar && next < nargs) {
            width = args[next++].v.i;
            if (width < 0) { /* negative width means left justified */
                cv.flags |= CF_MINUS;
                width = (width < -99999) ? 99999 : -width;
            } else if (width > 99999) {
                width = 99999;
            }
        }
        if (cv.pstar && next < nargs) {
            prec = args[next++].v.i;
            if (prec > 99999)
                prec = 99999;
            /* negative precision is as if there were none; prec < 0 */
        }
        idx = cv.pos ? cv.pos - 1 : next++;
        if (idx >= nargs || args[idx].type != cv.type)
            continue; /* cannot happen either */
        if (op && *op == '=') {
            struct i18n_noun am;

            i18n_target(op + 1, oplen - 1, args, nargs, metas, &am);
            i18n_agree(opbuf, sizeof opbuf,
                       args[idx].v.s ? args[idx].v.s : "(null)", &am);
            i18n_lit(buf, siz, &total, opbuf, strlen(opbuf));
        } else if (op) {
            i18n_op(opbuf, sizeof opbuf, op, oplen,
                    args[idx].v.s ? args[idx].v.s : "(null)",
                    metas ? metas[idx] : (const struct i18n_noun *) 0);
            i18n_lit(buf, siz, &total, opbuf, strlen(opbuf));
        } else {
            i18n_emit(buf, siz, &total, &cv, width, prec, &args[idx]);
        }
    }
    if (siz)
        buf[(total < siz) ? total : siz - 1] = '\0';
    return (int) total;
}

/* vsnprintf() that uses the translation of 'fmt' if there is one that fits */
int
i18n_vsnprintf(char *buf, size_t siz, const char *fmt, va_list ap)
{
    struct i18n_entry *e;
    struct i18n_conv cvs[I18N_MAXARGS];
    enum i18n_atype slots[I18N_MAXARGS];
    struct i18n_arg args[I18N_MAXARGS];
    int ncv, nslots;
    boolean positional;

    if (!i18n_lang[0] || (e = i18n_find(fmt)) == 0 || !e->fmt || e->plural
        || !e->str[0])
        return vsnprintf(buf, siz, fmt, ap);
    /* the catalog was checked when it was read, so these cannot fail */
    if (!i18n_scan(fmt, cvs, &ncv, &positional, FALSE,
                   (const enum i18n_atype *) 0, 0) || positional
        || (nslots = i18n_slots(cvs, ncv, slots)) < 0)
        return vsnprintf(buf, siz, fmt, ap);
    i18n_fetch(args, slots, nslots, -1, (const char *) 0, ap);
    return i18n_render(buf, siz, i18n_text(e), args, nslots,
                       (const struct i18n_noun *const *) 0);
}

/* i18n_vsnprintf() for a sentence built around an object name: argument
   number 'at' (1 for the first; a * width or precision is an argument of
   its own) is a %s that takes 'first', and is not in the va_list, which
   has the others; the translation may put it anywhere, with directives
   for agreement (the name is looked up by its text, as for any argument).
   With no language, or no translation, it is the English sentence with
   'first' where the conversion is.  Returns the length the result would
   have, like vsnprintf, or 0 and an empty result if 'fmt' has no %s at
   that place. */
int
i18n_vsnprintf_at(
    char *buf,
    size_t siz,
    const char *fmt,
    int at,
    const char *first,
    va_list ap)
{
    struct i18n_entry *e;
    struct i18n_conv cvs[I18N_MAXARGS];
    enum i18n_atype slots[I18N_MAXARGS];
    struct i18n_arg args[I18N_MAXARGS];
    const char *text = fmt;
    int ncv, nslots;
    boolean positional;

    if (siz)
        buf[0] = '\0';
    if (!i18n_scan(fmt, cvs, &ncv, &positional, FALSE,
                   (const enum i18n_atype *) 0, 0) || positional
        || (nslots = i18n_slots(cvs, ncv, slots)) < at || at < 1
        || slots[at - 1] != AT_STR)
        return 0;
    if (i18n_lang[0] && !i18n_suspended && (e = i18n_find(fmt)) != 0
        && e->fmt && !e->plural && e->str[0])
        text = i18n_text(e);
    i18n_fetch(args, slots, nslots, at - 1, first ? first : "(null)", ap);
    return i18n_render(buf, siz, text, args, nslots,
                       (const struct i18n_noun *const *) 0);
}

/* i18n_vsnprintf() for text that goes into a buffer sized for the English:
   a translation that does not fit is dropped for the English, so the player
   sees a complete sentence in one language, not half of one.  While names
   are suspended (an English pass over code that builds display text, to get
   the words it would compare) the format is not translated either */
int
i18n_vsnprintf_fit(char *buf, size_t siz, const char *fmt, va_list ap)
{
    va_list ap2;
    int n;

    /* in an English pass (i18n_names_suspend()) nothing is translated */
    if (i18n_suspended)
        return vsnprintf(buf, siz, fmt, ap);
    va_copy(ap2, ap);
    n = i18n_vsnprintf(buf, siz, fmt, ap);
    if (i18n_lang[0] && n >= 0 && (size_t) n >= siz)
        n = vsnprintf(buf, siz, fmt, ap2);
    va_end(ap2);
    return n;
}

int
i18n_snprintf_fit(char *buf, size_t siz, const char *fmt, ...)
{
    va_list ap;
    int ret;

    va_start(ap, fmt);
    ret = i18n_vsnprintf_fit(buf, siz, fmt, ap);
    va_end(ap);
    return ret;
}

/* snprintf() through i18n_vsnprintf(); the tests use this one */
int
i18n_snprintf(char *buf, size_t siz, const char *fmt, ...)
{
    va_list ap;
    int ret;

    va_start(ap, fmt);
    ret = i18n_vsnprintf(buf, siz, fmt, ap);
    va_end(ap);
    return ret;
}

RESTORE_WARNING_FORMAT_NONLITERAL

/* ---- grammar ---- */

/* the catalog's grammar entry 'name' (msgctxt "grammar"), or Null */
staticfn const char *
i18n_gram(const char *name)
{
    char key[64];
    struct i18n_entry *e;

    if (strlen(name) + 9 >= sizeof key)
        return (const char *) 0;
    Sprintf(key, "grammar%c%s", I18N_CTXSEP, name);
    e = i18n_find(key);
    return (e && !e->plural && e->str[0]) ? e->str[0] : (const char *) 0;
}

/* word n (0-based) of space-separated 'list' into out */
staticfn boolean
i18n_word(const char *list, int n, char *out, size_t siz)
{
    size_t len;

    *out = '\0';
    while (list && *list) {
        list += strspn(list, " ");
        len = strcspn(list, " ");
        if (!len)
            break;
        if (n-- == 0) {
            if (len >= siz)
                return FALSE;
            (void) memcpy((genericptr_t) out, (genericptr_t) list, len);
            out[len] = '\0';
            return TRUE;
        }
        list += len;
    }
    return FALSE;
}

/* index of word w (len bytes) in space-separated 'list', or -1 */
staticfn int
i18n_windex(const char *list, const char *w, size_t wlen)
{
    size_t len;
    int n = 0;

    while (list && *list) {
        list += strspn(list, " ");
        len = strcspn(list, " ");
        if (!len)
            break;
        if (len == wlen && !strncmp(list, w, len))
            return n;
        list += len, ++n;
    }
    return -1;
}

staticfn int
i18n_nwords(const char *list)
{
    size_t len;
    int n = 0;

    while (list && *list) {
        list += strspn(list, " ");
        len = strcspn(list, " ");
        if (!len)
            break;
        list += len, ++n;
    }
    return n;
}

/* value of "key=value" in space-separated 'list'; '_' in a value stands
   for a space (ms=il_tuo) */
staticfn boolean
i18n_value(const char *list, const char *key, char *out, size_t siz)
{
    size_t klen = strlen(key), len, k;

    *out = '\0';
    while (list && *list) {
        list += strspn(list, " ");
        len = strcspn(list, " ");
        if (!len)
            break;
        if (len > klen && list[klen] == '=' && !strncmp(list, key, klen)) {
            len -= klen + 1;
            if (len >= siz)
                return FALSE;
            (void) memcpy((genericptr_t) out,
                          (genericptr_t) (list + klen + 1), len);
            out[len] = '\0';
            for (k = 0; k < len; ++k)
                if (out[k] == '_')
                    out[k] = ' ';
            return TRUE;
        }
        list += len;
    }
    return FALSE;
}

/* the class of the start of 'word' from the "phonology" entry, a list of
   name=prefix,prefix,... tried in order; ASCII letters match either case */
staticfn boolean
i18n_phon(const char *word, char *out, size_t siz)
{
    const char *list = i18n_gram("phonology"), *eq, *pre, *end;
    size_t len, plen, k;

    *out = '\0';
    while (list && *list) {
        list += strspn(list, " ");
        len = strcspn(list, " ");
        if (!len)
            break;
        end = list + len;
        eq = (const char *) memchr(list, '=', len);
        for (pre = eq ? eq + 1 : end; pre < end; pre += plen + 1) {
            plen = strcspn(pre, ", ");
            if (pre + plen > end)
                plen = (size_t) (end - pre);
            for (k = 0; k < plen && word[k]
                        && lowc(word[k]) == lowc(pre[k]); ++k)
                continue;
            if (plen && k == plen && (size_t) (eq - list) < siz) {
                (void) memcpy((genericptr_t) out, (genericptr_t) list,
                              (size_t) (eq - list));
                out[eq - list] = '\0';
                return TRUE;
            }
        }
        list = end;
    }
    return FALSE;
}

/* the article of kind 'kind' ("the", "a", or another the catalog has,
   "your") the language puts on a noun phrase starting with 'word': entry
   "article <kind>", keys like fs or fs.vowel */
staticfn void
i18n_pick_article(
    char *out,
    size_t siz,
    const char *kind,
    const struct i18n_noun *m,
    const char *word)
{
    const char *tab;
    char g[16], key[64], ph[24];

    *out = '\0';
    if (strlen(kind) > 32)
        return;
    Sprintf(key, "article %s", kind);
    tab = i18n_gram(key);
    if (!tab || !i18n_word(i18n_gram("genders"),
                           (m->gender >= 0) ? m->gender : 0, g, sizeof g))
        return;
    if (i18n_phon(word, ph, sizeof ph)) {
        Snprintf(key, sizeof key, "%s%c.%s", g, m->number ? 'p' : 's', ph);
        if (i18n_value(tab, key, out, siz))
            return;
    }
    Snprintf(key, sizeof key, "%s%c", g, m->number ? 'p' : 's');
    (void) i18n_value(tab, key, out, siz);
}

/* article + phrase; no space after an elided article like l' */
staticfn void
i18n_join(char *out, size_t siz, const char *art, const char *rest)
{
    size_t al = strlen(art);

    Snprintf(out, siz, "%s%s%s", art,
             (al && art[al - 1] != '\'') ? " " : "", rest);
}

/* preposition + article, contracted if the "contractions" entry says so
   (di+la=della, di+la_tua=della_tua); 'art' may be "" */
staticfn void
i18n_contract(char *out, size_t siz, const char *prep, const char *art)
{
    char key[64], *sp;

    if (*art) {
        Snprintf(key, sizeof key, "%s+%s", prep, art);
        /* an article of two words (la tua) is written la_tua in the key */
        for (sp = key; *sp; ++sp)
            if (*sp == ' ')
                *sp = '_';
        if (!i18n_value(i18n_gram("contractions"), key, out, siz))
            Snprintf(out, siz, "%s %s", prep, art);
    } else {
        Snprintf(out, siz, "%s", prep);
    }
}

/* capitalize the first letter, if it is a plain ASCII one */
staticfn void
i18n_cap(char *s)
{
    if (*s >= 'a' && *s <= 'z')
        *s = highc(*s);
}

/* apply operator 'op' (see the top of the file) to string argument 'arg',
   described by 'xm' or else by what was registered for its text */
staticfn void
i18n_op(
    char *out,
    size_t siz,
    const char *op,
    int oplen,
    const char *arg,
    const struct i18n_noun *xm)
{
    const char *end = op + oplen, *colon;
    char bare[BUFSZ], art[64], prep[64], lead[128], kind[40];
    struct i18n_noun m;
    size_t mlen = 0;
    boolean cap = FALSE, known;
    int alen;

    if (op < end && *op == '^')
        cap = TRUE, ++op;
    colon = (const char *) memchr(op, ':', (size_t) (end - op));
    alen = (int) ((colon ? colon : end) - op);
    prep[0] = '\0';
    if (colon && (size_t) (end - colon - 1) < sizeof prep) {
        (void) memcpy((genericptr_t) prep, (genericptr_t) (colon + 1),
                      (size_t) (end - colon - 1));
        prep[end - colon - 1] = '\0';
    }
    if (xm)
        m = *xm, mlen = strlen(arg), known = TRUE;
    else
        known = i18n_recall(arg, &m, &mlen);
    if (!known) {
        /* nobody registered this text: leave it as it is */
        if (*prep)
            Snprintf(out, siz, "%s %s", prep, arg);
        else
            Snprintf(out, siz, "%s", arg);
    } else {
        if ((size_t) m.artlen > mlen)
            m.artlen = 0;
        Snprintf(bare, sizeof bare, "%.*s", (int) (mlen - m.artlen),
                 arg + m.artlen);
        if (alen == 0) { /* keep the phrase's own article */
            Snprintf(art, sizeof art, "%.*s", m.artlen, arg);
            if (*art && art[strlen(art) - 1] == ' ')
                art[strlen(art) - 1] = '\0';
            /* Monnam() capitalized it; after a preposition it is not
               the first word any more (di + Il must contract as di + il) */
            if (*prep)
                *art = lowc(*art);
        } else if (*op == '-') {
            art[0] = '\0';
        } else if (m.fixed) { /* a name: no article, whatever the kind */
            art[0] = '\0';
        } else {
            Snprintf(kind, sizeof kind, "%.*s", alen, op);
            i18n_pick_article(art, sizeof art, kind, &m, bare);
        }
        if (*prep)
            i18n_contract(lead, sizeof lead, prep, art);
        else
            Snprintf(lead, sizeof lead, "%s", art);
        i18n_join(out, siz, lead, bare);
    }
    if (cap)
        i18n_cap(out);
}

/* the index of the form that a selector with 'nforms' forms takes for a
   noun of gender 'gender' (an index into the catalog's genders, -1 if
   unknown) and number 0 or 1: one form per gender if that is what there
   are, else one per agreement class (gender and number) */
staticfn int
i18n_form(int nforms, int gender, int number)
{
    const char *glist = i18n_gram("genders");
    char cls[24];
    int want = 0, nclass = i18n_nwords(i18n_gram("agreement"));

    if (gender >= 0) {
        if (nforms == i18n_nwords(glist) && nforms != nclass) {
            want = gender;
        } else if (i18n_word(glist, gender, cls, sizeof cls - 1)) {
            Strcat(cls, number ? "p" : "s");
            want = i18n_windex(i18n_gram("agreement"), cls, strlen(cls));
        }
    }
    return (want < 0 || want >= nforms) ? 0 : want;
}

/* the hero's gender as an index into the catalog's genders, -1 if the
   catalog does not have m and f */
staticfn int
i18n_hero(void)
{
    return i18n_windex(i18n_gram("genders"), flags.female ? "f" : "m", 1);
}

/* append the form selector 'sel' chooses (see the top of the file) */
staticfn void
i18n_sel(
    char *buf,
    size_t siz,
    size_t *total,
    const char *sel,
    int len,
    const struct i18n_arg *args,
    int nargs,
    const struct i18n_noun *const *metas)
{
    const char *end = sel + len, *p, *form;
    struct i18n_noun m;
    size_t mlen;
    int k = 0, want, nforms;

    m.gender = -1, m.number = 0, m.artlen = 0, m.fixed = 0;
    if (*sel == 'u') {
        p = sel + 1;
        m.gender = i18n_hero();
    } else {
        for (p = sel; p < end && *p >= '0' && *p <= '9'; ++p)
            k = k * 10 + (*p - '0');
        if (k >= 1 && k <= nargs && args[k - 1].type == AT_STR) {
            if (metas && metas[k - 1])
                m = *metas[k - 1];
            else if (args[k - 1].v.s)
                (void) i18n_recall(args[k - 1].v.s, &m, &mlen);
        }
    }
    ++p; /* past ':' */
    for (nforms = 1, form = p; form < end; ++form)
        if (*form == '|')
            ++nforms;
    for (want = i18n_form(nforms, m.gender, m.number), form = p; want > 0;
         ++form)
        if (*form == '|')
            --want;
    i18n_lit(buf, siz, total, form, strcspn(form, "|}"));
}

/* the text of entry 'e' (it has str[0]) for the hero's gender */
staticfn const char *
i18n_text(const struct i18n_entry *e)
{
    return (e->fem && flags.female) ? e->fem : e->str[0];
}

/* are all the hero selectors in plain text 's' well formed: %{u:a|b...}
   with a closing brace, nothing but forms inside, and two or more forms?
   Anything else with a '%' is just text and not looked at */
staticfn boolean
i18n_hero_ok(const char *s)
{
    const char *p = s, *dir;
    int len;

    while ((p = strstr(p, "%{u:")) != 0) {
        ++p;
        if (!i18n_dir(&p, &dir, &len) || !memchr(dir, '|', (size_t) len))
            return FALSE;
    }
    return TRUE;
}

/* expand the hero selectors of plain text 's' into the text for a male
   hero and for a female one, newly allocated; FALSE if a selector has a
   number of forms that is neither the number of genders nor of agreement
   classes, or the catalog has no grammar to say what they mean */
staticfn boolean
i18n_hero_text(const char *s, char **male, char **female)
{
    const char *p = s, *dir, *form, *end;
    char *m = (char *) alloc((unsigned) strlen(s) + 1U),
         *f = (char *) alloc((unsigned) strlen(s) + 1U), *mp = m, *fp = f;
    int len, nforms, k, gmale, gfem, ngend, nclass;
    size_t flen;

    ngend = i18n_nwords(i18n_gram("genders"));
    nclass = i18n_nwords(i18n_gram("agreement"));
    gmale = i18n_windex(i18n_gram("genders"), "m", 1);
    gfem = i18n_windex(i18n_gram("genders"), "f", 1);
    while (*p) {
        if (strncmp(p, "%{u:", 4)) {
            *mp++ = *fp++ = *p++;
            continue;
        }
        ++p;
        if (!i18n_dir(&p, &dir, &len))
            goto fail; /* cannot happen, checked when read */
        for (nforms = 1, k = 0; k < len; ++k)
            if (dir[k] == '|')
                ++nforms;
        if (!i18n_hasgram || (nforms != nclass && nforms != ngend))
            goto fail;
        end = dir + len;
        for (k = 0; k < 2; ++k) {
            /* the form for gender gmale (k == 0) or gfem, singular */
            int want = i18n_form(nforms, k ? gfem : gmale, 0);

            for (form = dir + 2; want > 0; ++form)
                if (*form == '|')
                    --want;
            flen = strcspn(form, "|}");
            if (form + flen > end)
                flen = (size_t) (end - form);
            if (k == 0)
                (void) memcpy((genericptr_t) mp, (genericptr_t) form, flen),
                    mp += flen;
            else
                (void) memcpy((genericptr_t) fp, (genericptr_t) form, flen),
                    fp += flen;
        }
    }
    *mp = *fp = '\0';
    *male = m;
    *female = f;
    return TRUE;
 fail:
    free((genericptr_t) m);
    free((genericptr_t) f);
    return FALSE;
}

/* give plain entry 'e' the text for each hero gender in place of its
   selectors; FALSE, leaving it as it was, if that cannot be done */
staticfn boolean
i18n_hero_expand(struct i18n_entry *e)
{
    const char *msgid = strchr(e->key, I18N_CTXSEP);
    char *m, *f;

    if (!i18n_hero_text(e->str[0], &m, &f))
        return FALSE;
    msgid = msgid ? msgid + 1 : e->key;
    free((genericptr_t) e->str[0]);
    e->str[0] = m;
    e->fem = f;
    e->fmt = (i18n_fmt_ok(msgid, m) && i18n_fmt_ok(msgid, f));
    return TRUE;
}

/* after loading: drop translations whose selectors have a number of forms
   that is neither the number of agreement classes nor of genders, or
   whose operators ask for an article kind the grammar does not have; only
   formats with conversions have directives, in any plain text %{ is just
   text */
staticfn void
i18n_check_grammar(void)
{
    struct i18n_entry *e;
    const char *p, *q;
    unsigned i;
    int f, nforms, nclass, ngend, k;
    boolean bad;
    char kind[48];

    i18n_hasgram = (i18n_gram("genders") != 0);
    ngend = i18n_nwords(i18n_gram("genders"));
    nclass = i18n_nwords(i18n_gram("agreement"));
    for (i = 0; i < i18n_ntab; ++i)
        for (e = i18n_tab[i]; e; e = e->next) {
            if (e->quest)
                continue; /* checked when read, selectors are its own */
            if (!e->conv) {
                if (!e->plural && e->str[0] && strstr(e->str[0], "%{u:")
                    && !i18n_hero_expand(e)) {
                    free((genericptr_t) e->str[0]);
                    e->str[0] = (char *) 0;
                    i18n_drop(e->key);
                }
                continue;
            }
            bad = FALSE;
            for (f = 0; f < e->nforms && !bad; ++f) {
                if (!e->str[f])
                    continue;
                for (p = e->str[f]; (p = strstr(p, "%{")) != 0; p = q) {
                    q = strchr(p, '}');
                    if (!q)
                        break; /* cannot happen, checked when read */
                    if (!memchr(p, '|', (size_t) (q - p))) {
                        /* an operator: its article kind must exist */
                        p += 2 + (p[2] == '^');
                        if (*p == '=') {
                            /* agreement with a class: it must exist */
                            k = (int) strcspn(p, "}") - 1;
                            if (k > 1 && !(p[1] >= '0' && p[1] <= '9')
                                && i18n_windex(i18n_gram("agreement"),
                                               p + 1, (size_t) k) < 0)
                                bad = TRUE;
                            continue;
                        }
                        k = (int) strcspn(p, ":}");
                        if (k > 32 || (k == 1 && *p == '-'))
                            continue;
                        Sprintf(kind, "article %.*s", k, p);
                        if (k && !i18n_gram(kind))
                            bad = TRUE;
                        continue;
                    }
                    for (nforms = 1; p < q; ++p)
                        if (*p == '|')
                            ++nforms;
                    if (!i18n_hasgram
                        || (nforms != nclass && nforms != ngend))
                        bad = TRUE;
                }
            }
            if (bad) {
                for (f = 0; f < I18N_MAXFORMS; ++f)
                    if (e->str[f])
                        free((genericptr_t) e->str[f]), e->str[f] = 0;
                i18n_drop(e->key);
            }
        }
}

boolean
i18n_names(void)
{
    return (i18n_lang[0] && i18n_hasgram && !i18n_suspended);
}

void
i18n_names_suspend(int how)
{
    i18n_suspended += how;
    if (i18n_suspended < 0)
        i18n_suspended = 0;
}

/* remember noun phrase 's' and what is known about it; 'eng' is the
   English name of its noun ("long sword", what a lookup in an English
   file wants) and 'alt' the phrase in the other number, both optional */
void
i18n_note_ex(
    const char *s,
    const struct i18n_noun *m,
    const char *eng,
    const char *alt)
{
    struct i18n_reg *r;

    if (!i18n_lang[0] || !s || !*s)
        return;
    r = &i18n_regs[i18n_regnext];
    i18n_regnext = (i18n_regnext + 1) % I18N_NREG;
    Snprintf(r->text, sizeof r->text, "%s", s);
    r->m = *m;
    r->eng[0] = r->alt[0] = r->ctx[0] = '\0';
    r->altg = -1;
    if (eng && strlen(eng) < sizeof r->eng)
        Strcpy(r->eng, eng);
    if (alt && strlen(alt) < sizeof r->alt)
        Strcpy(r->alt, alt);
}

/* i18n_note_ex() for a phrase whose other number has another gender
   (uovo, uova): i18n_number() then gives makeplural() the right one */
void
i18n_note_alt(
    const char *s,
    const struct i18n_noun *m,
    const char *eng,
    const char *alt,
    int altgender)
{
    i18n_note_ex(s, m, eng, alt);
    if (i18n_lang[0] && s && *s && alt && altgender != m->gender)
        i18n_reg_last()->altg = altgender;
}

void
i18n_note(const char *s, const struct i18n_noun *m)
{
    i18n_note_ex(s, m, (const char *) 0, (const char *) 0);
}

/* is 's', or its beginning up to a word boundary, a remembered phrase?
   the longest and then most recent match wins; the first letter is
   compared without case because callers capitalize it in place */
staticfn struct i18n_reg *
i18n_reg_find(const char *s, size_t *len)
{
    int i, k, best = -1;
    size_t n, bestn = 0;
    const char *t;

    if (!i18n_lang[0] || !s || !*s)
        return (struct i18n_reg *) 0;
    for (i = 0; i < I18N_NREG; ++i) {
        k = (i18n_regnext - 1 - i + 2 * I18N_NREG) % I18N_NREG;
        t = i18n_regs[k].text;
        if (!*t || lowc(*t) != lowc(*s))
            continue;
        n = strlen(t);
        if (n <= bestn || strncmp(t + 1, s + 1, n - 1)
            || (s[n] && s[n] != ' ' && s[n] != '\'' && s[n] != ','))
            continue;
        best = k, bestn = n;
    }
    if (best < 0)
        return (struct i18n_reg *) 0;
    *len = bestn;
    return &i18n_regs[best];
}

boolean
i18n_recall(const char *s, struct i18n_noun *m, size_t *len)
{
    struct i18n_reg *r = i18n_reg_find(s, len);

    if (!r)
        return FALSE;
    *m = r->m;
    return TRUE;
}

/* the English name of the noun of remembered phrase 's' (what was glued
   after the phrase is ignored), for looking it up in an English file or
   comparing it with a name the code knows; FALSE if not known */
boolean
i18n_english(const char *s, char *out, size_t siz)
{
    struct i18n_reg *r;
    size_t len;

    if (siz)
        *out = '\0';
    if (!i18n_hasgram || (r = i18n_reg_find(s, &len)) == 0 || !r->eng[0]
        || strlen(r->eng) >= siz)
        return FALSE;
    Strcpy(out, r->eng);
    return TRUE;
}

/* makeplural() and makesingular() of a remembered noun: the other form
   from the catalog (or 's' itself if it already has that number).  Only a
   whole phrase that is a bare noun has one; anything else is English
   code's business. */
boolean
i18n_number(const char *s, boolean plural, char *out, size_t siz)
{
    struct i18n_reg *r;
    struct i18n_noun m;
    char alt[I18N_SHORT], eng[I18N_SHORT], ctx[I18N_CTXLEN];
    size_t len;
    int altg;

    if (!i18n_hasgram || (r = i18n_reg_find(s, &len)) == 0
        || len != strlen(s) || len >= sizeof alt || !r->alt[0]
        || strlen(r->alt) >= siz)
        return FALSE;
    if ((r->m.number != 0) == (plural != FALSE)) {
        Snprintf(out, siz, "%s", s);
        return TRUE;
    }
    m = r->m;
    m.number = plural ? 1 : 0;
    if (r->altg >= 0)
        m.gender = r->altg;
    Strcpy(alt, s);
    Strcpy(eng, r->eng);
    Strcpy(ctx, r->ctx);
    altg = r->m.gender;
    Strcpy(out, r->alt);
    i18n_note_ex(out, &m, eng, alt);
    r = &i18n_regs[(i18n_regnext + I18N_NREG - 1) % I18N_NREG];
    r->altg = altg;
    Strcpy(r->ctx, ctx);
    return TRUE;
}

/* if 's' starts with a gender tag like {f}, set *g and skip it; a tag may
   end in a plus, {f+}, for a word that is plural as it stands (the English
   "scales", "gloves") */
staticfn const char *
i18n_tag(const char *s, int *g)
{
    const char *close;
    size_t len;

    if (*s != '{' || (close = strchr(s, '}')) == 0)
        return s;
    len = (size_t) (close - s - 1);
    if (len > 1 && s[len] == '+')
        --len;
    *g = i18n_windex(i18n_gram("genders"), s + 1, len);
    return close + 1;
}

/* does the gender tag 's' starts with end in a plus? */
staticfn boolean
i18n_tag_plural(const char *s)
{
    const char *close;

    return (*s == '{' && (close = strchr(s, '}')) != 0 && close > s + 2
            && close[-1] == '+');
}

/* a noun translated in context 'ctx' (msgctxt "object" and so on): the
   entry's first form starts with its gender tag, {f}spada lunga, and a
   plural form may have its own (paio is masculine, paia feminine);
   returns the form for count n and sets *gender, or Null if none */
const char *
i18n_noun(const char *ctx, const char *key, long n, int *gender)
{
    char k[BUFSZ];
    struct i18n_entry *e;
    const char *s;
    int idx, g = -1;

    if (!i18n_hasgram || strlen(ctx) + 1 + strlen(key) >= sizeof k)
        return (const char *) 0;
    Sprintf(k, "%s%c%s", ctx, I18N_CTXSEP, key);
    if ((e = i18n_find(k)) == 0 || !e->str[0] || *e->str[0] != '{')
        return (const char *) 0;
    s = i18n_tag(e->str[0], &g);
    /* Germanic rule for now, like i18n_ngettext() */
    idx = (n == 1L) ? 0 : 1;
    if (idx >= e->nforms || !e->str[idx])
        return (const char *) 0;
    if (idx)
        s = i18n_tag(e->str[idx], &g);
    if (g < 0)
        return (const char *) 0; /* not a gender the catalog declares */
    *gender = g;
    return s;
}

/* the registry slot of the phrase noted last */
staticfn struct i18n_reg *
i18n_reg_last(void)
{
    return &i18n_regs[(i18n_regnext + I18N_NREG - 1) % I18N_NREG];
}

/* the text of form 'idx' of entry e without its gender tag; Null if the
   entry has no such form or it is empty; *g is the tag's gender (left
   alone without a tag) and *pl whether the tag ends in a plus */
staticfn const char *
i18n_term_form(struct i18n_entry *e, int idx, int *g, int *pl)
{
    const char *s;

    if (idx >= e->nforms || idx >= I18N_MAXFORMS || !e->str[idx])
        return (const char *) 0;
    s = i18n_tag(e->str[idx], g);
    *pl = i18n_tag_plural(e->str[idx]);
    return *s ? s : (const char *) 0;
}

/* a word of the game that is neither an object nor a monster, in the
   language: what body_part(), hcolor(), surface(), trapname(), currency()
   and the like return.  'key' is the English word they would return and
   'ctx' the family (msgctxt "body", "color", "terrain", "liquid", "trap",
   "currency", "garment").  A noun's first form starts with its gender tag,
   {f}mano, and msgstr[1] is the plural; a word that is plural in English
   has a plus on its tag, {f+}piume, and no msgid_plural.  An adjective
   (a color) has no tag: one form, or one for each agreement class,
   rosso|rossa|rossi|rosse, of which the first is returned and %{=1}2$s in
   a translation picks the one that agrees with argument 1.  The word is
   remembered like a noun phrase.  For n == 1 the singular is asked for,
   otherwise the plural (a currency).  Returns 'key' itself, so the caller
   uses English, if there is no language, no entry, or the entry is not
   well formed: never half of one. */
const char *
i18n_term(const char *ctx, const char *key, long n)
{
    static char bufs[I18N_NTERM][I18N_SHORT];
    static int next;
    char k[BUFSZ], *out;
    struct i18n_entry *e;
    struct i18n_noun m;
    struct i18n_reg *r;
    const char *s, *alt = (const char *) 0, *f;
    int idx, g = -1, g0 = -1, g2, pl, pl0, nforms;

    if (!i18n_names() || !key || !*key || !ctx
        || strlen(ctx) >= I18N_CTXLEN
        || strlen(ctx) + 1 + strlen(key) >= sizeof k)
        return key;
    Sprintf(k, "%s%c%s", ctx, I18N_CTXSEP, key);
    if ((e = i18n_find(k)) == 0 || !e->str[0])
        return key;
    out = bufs[next];
    m.gender = -1, m.number = 0, m.artlen = 0, m.fixed = 0;
    if (*e->str[0] == '{') {
        /* a noun */
        if (!i18n_term_form(e, 0, &g0, &pl0) || g0 < 0)
            return key;
        idx = (n == 1L || pl0) ? 0 : 1;
        g = g0;
        if ((s = i18n_term_form(e, idx, &g, &pl)) == 0 || g < 0)
            return key;
        m.gender = g;
        m.number = (idx || pl0) ? 1 : 0;
        g2 = g;
        if (pl0)
            alt = s; /* nothing to change for makeplural() */
        else if ((alt = i18n_term_form(e, idx ? 0 : 1, &g2, &pl)) != 0
                 && g2 < 0)
            alt = (const char *) 0; /* a gender the catalog lacks */
        if (strlen(s) >= I18N_SHORT || (alt && strlen(alt) >= I18N_SHORT)
            || (e->plural && !alt))
            return key; /* too long, or a countable noun with one number */
        Strcpy(out, s);
        i18n_note_ex(out, &m, key, alt);
        r = i18n_reg_last();
        r->altg = (alt && !pl0 && g2 != g) ? g2 : -1;
    } else {
        /* an adjective: one form, or one for each agreement class */
        nforms = 1;
        for (f = e->str[0]; *f; ++f)
            if (*f == '|')
                ++nforms;
        if (nforms != 1 && nforms != i18n_nwords(i18n_gram("agreement"))
            && nforms != i18n_nwords(i18n_gram("genders")))
            return key;
        f = e->str[0];
        idx = (int) strcspn(f, "|");
        if (!idx || idx >= I18N_SHORT)
            return key;
        (void) memcpy((genericptr_t) out, (genericptr_t) f, (size_t) idx);
        out[idx] = '\0';
        m.fixed = 1;
        i18n_note_ex(out, &m, key, (const char *) 0);
        r = i18n_reg_last();
    }
    Strcpy(r->ctx, ctx);
    next = (next + 1) % I18N_NTERM;
    return out;
}

/* a word that has a form for each sex, like a role or a rank title:
   i18n_term() for entries {m}Archeologo|{f}Archeologa, the way monster
   nouns are written; the form for a female hero if 'female' and the entry
   has one, else the first.  Context "role", "rank" and "race" use it.
   The word is remembered like a noun phrase; the English key itself comes
   back if there is no language or no entry, so a caller tells by comparing
   the pointer */
const char *
i18n_sexterm(const char *ctx, const char *key, boolean female)
{
    static char bufs[I18N_NTERM][I18N_SHORT];
    static int next;
    char tmp[I18N_SHORT];
    struct i18n_noun m;
    struct i18n_reg *r;
    int g;

    if (!i18n_names() || !key || !*key || !ctx
        || strlen(ctx) >= I18N_CTXLEN
        || !i18n_mnoun(ctx, key, female, 1L, tmp, sizeof tmp, &g)
        || !*tmp)
        return key;
    m.gender = g, m.number = 0, m.artlen = 0, m.fixed = 0;
    Strcpy(bufs[next], tmp);
    i18n_note_ex(bufs[next], &m, key, (const char *) 0);
    r = i18n_reg_last();
    r->altg = -1;
    Strcpy(r->ctx, ctx);
    g = next;
    next = (next + 1) % I18N_NTERM;
    return bufs[g];
}

/* the name of a species ("newt", "student") for one or for several, for a
   message about a kind of monster (genocide, a warning, the guardians of
   a quest): the noun of context "monster" (msgstr[1] for several), in the
   masculine form, remembered as a noun phrase.  Without a language or an
   entry it is the English name or makeplural() of it */
const char *
i18n_species(const char *english, boolean plural)
{
    static char bufs[I18N_NTERM][I18N_SHORT];
    static int next;
    char tmp[I18N_SHORT];
    const char *eng;
    struct i18n_noun m;
    struct i18n_reg *r;
    int g;

    if (!english || !*english)
        return english;
    eng = plural ? makeplural(english) : english;
    if (!i18n_names() || strlen(english) >= I18N_SHORT
        || !i18n_mnoun("monster", english, FALSE, plural ? 2L : 1L, tmp,
                       sizeof tmp, &g)
        || !*tmp)
        return eng;
    m.gender = g, m.number = plural ? 1 : 0, m.artlen = 0, m.fixed = 0;
    Strcpy(bufs[next], tmp);
    i18n_note_ex(bufs[next], &m, eng, (const char *) 0);
    r = i18n_reg_last();
    r->altg = -1;
    Strcpy(r->ctx, "monster");
    g = next;
    next = (next + 1) % I18N_NTERM;
    return bufs[g];
}

/* the gender and number that the target of an agreement, %{=target}s,
   names: the number of a string argument (what was registered for its
   text), u for the hero, or a class like fs */
staticfn void
i18n_target(
    const char *spec,
    int len,
    const struct i18n_arg *args,
    int nargs,
    const struct i18n_noun *const *metas,
    struct i18n_noun *m)
{
    const char *end = spec + len;
    size_t mlen;
    int k = 0;

    m->gender = -1, m->number = 0, m->artlen = 0, m->fixed = 0;
    if (len == 1 && *spec == 'u') {
        m->gender = i18n_hero();
    } else if (len > 0 && *spec >= '0' && *spec <= '9') {
        for (; spec < end && *spec >= '0' && *spec <= '9'; ++spec)
            k = k * 10 + (*spec - '0');
        if (k >= 1 && k <= nargs && args[k - 1].type == AT_STR) {
            if (metas && metas[k - 1])
                *m = *metas[k - 1];
            else if (args[k - 1].v.s)
                (void) i18n_recall(args[k - 1].v.s, m, &mlen);
        }
    } else if (len >= 2 && (spec[len - 1] == 's' || spec[len - 1] == 'p')) {
        m->gender = i18n_windex(i18n_gram("genders"), spec, (size_t) len - 1);
        m->number = (spec[len - 1] == 'p');
    }
}

/* adjective 'arg', as i18n_term() gave it, in the form that agrees with a
   noun like 'm'; anything else comes out as it is */
staticfn void
i18n_agree(char *out, size_t siz, const char *arg, const struct i18n_noun *m)
{
    struct i18n_reg *r;
    struct i18n_entry *e;
    char k[BUFSZ];
    const char *f;
    size_t len;
    int nforms = 1, want;

    Snprintf(out, siz, "%s", arg);
    if (!i18n_hasgram || (r = i18n_reg_find(arg, &len)) == 0
        || len != strlen(arg) || !r->ctx[0] || !r->eng[0]
        || strlen(r->ctx) + 1 + strlen(r->eng) >= sizeof k)
        return;
    Sprintf(k, "%s%c%s", r->ctx, I18N_CTXSEP, r->eng);
    if ((e = i18n_find(k)) == 0 || !e->str[0] || *e->str[0] == '{')
        return;
    for (f = e->str[0]; *f; ++f)
        if (*f == '|')
            ++nforms;
    for (want = i18n_form(nforms, m->gender, m->number), f = e->str[0];
         want > 0; ++f)
        if (*f == '|')
            --want;
    if (!(len = strcspn(f, "|")))
        return; /* an empty form: keep the one we have */
    Snprintf(out, siz, "%.*s", (int) len, f);
}

/* a monster noun translated in context "monster" (and the one "pronoun"
   uses, key it, someone, himself...): the entry is looked up by the
   English name pmname() gives ("kitten", "priestess"); its first form
   starts with the gender tag like an object's, and may give a form for
   each sex: {m}gattino|{f}gattina, of which the one for a female monster
   is taken if there is one, else the first.  msgstr[1] is the plural.
   Copies the form for count n into out and sets *gender; FALSE if there is
   no entry, a form lacks a tag or has one the catalog does not declare. */
boolean
i18n_mnoun(
    const char *ctx,
    const char *key,
    boolean female,
    long n,
    char *out,
    size_t siz,
    int *gender)
{
    char k[BUFSZ];
    struct i18n_entry *e;
    const char *s, *alt, *end, *pick = (const char *) 0;
    int idx, g, pg = -1, first = -1;
    const char *want = female ? "f" : "m";

    if (!i18n_hasgram || strlen(ctx) + 1 + strlen(key) >= sizeof k)
        return FALSE;
    Sprintf(k, "%s%c%s", ctx, I18N_CTXSEP, key);
    if ((e = i18n_find(k)) == 0 || !e->str[0])
        return FALSE;
    idx = (n == 1L) ? 0 : 1;
    if (idx >= e->nforms || !e->str[idx])
        return FALSE;
    for (alt = e->str[idx]; ; alt = end + 1) {
        end = alt + strcspn(alt, "|");
        if (*alt != '{' || !(s = strchr(alt, '}')) || s > end)
            return FALSE;
        g = i18n_windex(i18n_gram("genders"), alt + 1,
                        (size_t) (s - alt - 1));
        if (g < 0)
            return FALSE;
        if (!pick) /* the first form is the default */
            pick = s + 1, pg = g, first = (int) (end - s - 1);
        if ((size_t) (s - alt - 1) == strlen(want)
            && !strncmp(alt + 1, want, strlen(want)))
            pick = s + 1, pg = g, first = (int) (end - s - 1);
        if (!*end)
            break;
    }
    if ((size_t) first >= siz)
        return FALSE;
    (void) memcpy((genericptr_t) out, (genericptr_t) pick, (size_t) first);
    out[first] = '\0';
    *gender = pg;
    return TRUE;
}

/* a pronoun the language writes for English "it", "someone", "something",
   "himself"...: the text, remembered as a phrase that takes no article;
   FALSE if the catalog has no entry for it */
boolean
i18n_pronoun(const char *english, char *out, size_t siz)
{
    struct i18n_noun m;
    char tmp[128];
    int g;

    if (!i18n_mnoun("pronoun", english, FALSE, 1L, tmp, sizeof tmp, &g)
        || strlen(tmp) >= siz)
        return FALSE;
    m.gender = g, m.number = 0, m.artlen = 0, m.fixed = 1;
    Strcpy(out, tmp);
    i18n_note_ex(out, &m, english, (const char *) 0);
    return TRUE;
}

/* put the article of kind 'kind' (the, a, your...) on noun phrase 'np'
   (described by m; its own article, if any, is replaced) into out, and
   remember the result; with 'strict', FALSE if the catalog has articles but
   not of this kind.  A language can have none, or a definite one only */
staticfn boolean
i18n_put_article(
    char *out,
    size_t siz,
    const char *np,
    const struct i18n_noun *m,
    const char *kind,
    boolean strict)
{
    char art[64], eng[I18N_SHORT], key[64];
    struct i18n_noun r;
    struct i18n_reg *src;
    const char *bare;
    size_t len;

    if (!i18n_hasgram)
        return FALSE;
    Snprintf(key, sizeof key, "article %s", kind);
    if (strict && !i18n_gram(key) && strcmp(kind, "the") && strcmp(kind, "a")
        && (i18n_gram("article the") || i18n_gram("article a")))
        return FALSE;
    /* the English name carries over to the phrase with the article */
    eng[0] = '\0';
    if ((src = i18n_reg_find(np, &len)) != 0)
        Strcpy(eng, src->eng);
    bare = np + (((size_t) m->artlen <= strlen(np)) ? m->artlen : 0);
    if (m->fixed && src && !np[len] && bare == np) {
        /* a name or an adjective takes none.  It is known already, and an
           adjective noted again would lose the context of its other forms */
        Snprintf(out, siz, "%s", np);
        return TRUE;
    }
    if (m->fixed)
        art[0] = '\0'; /* a name takes none */
    else
        i18n_pick_article(art, sizeof art, kind, m, bare);
    i18n_join(out, siz, art, bare);
    r = *m;
    r.artlen = (int) (strlen(out) - strlen(bare));
    if (r.artlen < 0)
        r.artlen = 0;
    i18n_note_ex(out, &r, eng, (const char *) 0);
    return TRUE;
}

/* the article the language wants on noun phrase 'np': the or a */
boolean
i18n_article(
    char *out,
    size_t siz,
    const char *np,
    const struct i18n_noun *m,
    boolean definite)
{
    return i18n_put_article(out, siz, np, m, definite ? "the" : "a", FALSE);
}

/* the same for any kind the catalog has (your, this); FALSE if it has not */
boolean
i18n_kind(
    char *out,
    size_t siz,
    const char *np,
    const struct i18n_noun *m,
    const char *kind)
{
    return i18n_put_article(out, siz, np, m, kind, TRUE);
}

/* the kind of the article that phrase 'np' of gender and number 'm' starts
   with ("the", "a", "your", "this"), and in *len, if the caller wants it,
   the bytes of the article and of the space after it, if any; Null and 0 if
   the phrase has none */
staticfn const char *
i18n_artkind(const char *np, const struct i18n_noun *m, size_t *len)
{
    static const char *const kinds[] = { "the", "a", "your", "this", 0 };
    const char *kind = (const char *) 0;
    char key[64], g[16], form[64];
    const char *tab, *phon;
    size_t n, best = 0;
    int k;

    if (len)
        *len = 0;
    if (m->fixed || !i18n_hasgram
        || !i18n_word(i18n_gram("genders"), (m->gender >= 0) ? m->gender : 0,
                      g, sizeof g))
        return kind;
    for (k = 0; kinds[k]; ++k) {
        Snprintf(key, sizeof key, "article %s", kinds[k]);
        if (!(tab = i18n_gram(key)))
            continue;
        /* the article for this gender and number: the plain one, then the
           one of each class of "phonology", name=prefix,prefix,... */
        Snprintf(key, sizeof key, "%s%c", g, m->number ? 'p' : 's');
        for (phon = i18n_gram("phonology"); ; phon += strcspn(phon, " ")) {
            if (i18n_value(tab, key, form, sizeof form) && *form) {
                n = strlen(form);
                if (n > best && !strncmp(np, form, n)
                    && (np[n] == ' ' || form[n - 1] == '\''))
                    best = n, kind = kinds[k];
            }
            if (!phon || !*(phon += strspn(phon, " ")))
                break;
            Snprintf(key, sizeof key, "%s%c.%.*s", g, m->number ? 'p' : 's',
                     (int) strcspn(phon, "= "), phon);
        }
    }
    if (best && np[best] == ' ')
        ++best;
    if (len)
        *len = best;
    return kind;
}

/* the bytes of a phrase's article, whichever kind it is, 0 if it has none;
   for a phrase a template composed */
int
i18n_artlen(const char *np, const struct i18n_noun *m)
{
    size_t len;

    (void) i18n_artkind(np, m, &len);
    return (int) len;
}

#ifdef LIVELOG

/* The log file of livelog_printf() is there for other programs and stays
   English, whatever the player reads.  i18n_vsnprintf_eng() gets the same
   arguments as the line in the language, so it puts the names among them
   back into English: a word or a species from what is remembered of it, a
   whole name, "una spada lunga +1 benedetta", from the last few pairs that
   i18n_logname() was told.  A pair is known by its address and not by how
   it reads: a kitten that the hero calls "gattino" is a "gattino" too. */
static struct i18n_logpair {
    char shown[BUFSZ], english[BUFSZ];
} i18n_logpairs[4];
static int i18n_lognext;

/* 'shown' is meant for livelog_printf(), and the log file has 'english' in
   its place; returns the text to give to livelog_printf(), which lasts until
   four more have been told */
const char *
i18n_logname(const char *shown, const char *english)
{
    struct i18n_logpair *p = &i18n_logpairs[i18n_lognext];

    if (!i18n_lang[0])
        return shown;
    i18n_lognext = (i18n_lognext + 1) % SIZE(i18n_logpairs);
    Snprintf(p->shown, sizeof p->shown, "%s", shown);
    Snprintf(p->english, sizeof p->english, "%s", english);
    return p->shown;
}

/* what 'func' calls a monster, for livelog_printf() */
const char *
i18n_logmon(char *(*func)(struct monst *), struct monst *mtmp)
{
    char eng[BUFSZ];
    const char *nam;
    long save_prop = EHalluc_resistance;

    if (!i18n_names())
        return (*func)(mtmp);
    i18n_names_suspend(1);
    Snprintf(eng, sizeof eng, "%s", (*func)(mtmp));
    i18n_names_suspend(-1);
    /* shkname() draws random numbers for a hero who hallucinates, and the
       game must not draw more of them than it does in English: the second
       time ask for the true name */
    if (mtmp->isshk)
        EHalluc_resistance = 1L;
    nam = i18n_logname((*func)(mtmp), eng);
    EHalluc_resistance = save_prop;
    return nam;
}

/* what 'func' calls an object, for livelog_printf() */
const char *
i18n_logobj(char *(*func)(struct obj *), struct obj *obj)
{
    char eng[BUFSZ];
    const char *nam;
    long save_prop = EHalluc_resistance;

    if (!i18n_names())
        return (*func)(obj);
    i18n_names_suspend(1);
    Snprintf(eng, sizeof eng, "%s", (*func)(obj));
    i18n_names_suspend(-1);
    /* here it is currency(), for the price of an unpaid object */
    EHalluc_resistance = 1L;
    nam = i18n_logname((*func)(obj), eng);
    EHalluc_resistance = save_prop;
    return nam;
}

/* the English of an argument of livelog_printf(); FALSE if it is no phrase
   of the language */
staticfn boolean
i18n_logback(const char *s, char *out, size_t siz)
{
    struct i18n_reg *r;
    const char *kind, *eng;
    size_t len;
    int k;

    if (!s)
        return FALSE;
    for (k = 0; k < SIZE(i18n_logpairs); ++k)
        if (s == i18n_logpairs[k].shown) {
            Snprintf(out, siz, "%s", i18n_logpairs[k].english);
            return TRUE;
        }
    if ((r = i18n_reg_find(s, &len)) == 0 || !r->eng[0])
        return FALSE;
    kind = i18n_artkind(s, &r->m, (size_t *) 0);
    i18n_names_suspend(1); /* the words below are English */
    /* a word that i18n_term() gave in the plural is remembered in the
       singular */
    eng = (r->m.number && !strcmp(r->ctx, "currency")) ? makeplural(r->eng)
                                                       : r->eng;
    if (kind && !strcmp(kind, "the"))
        eng = the(eng);
    else if (kind && !strcmp(kind, "a") && !r->m.number)
        eng = an(eng);
    Snprintf(out, siz, "%s%s", eng, s + len); /* with what is glued to it */
    i18n_names_suspend(-1);
    return TRUE;
}

DISABLE_WARNING_FORMAT_NONLITERAL

/* vsnprintf() of a line for the log file */
int
i18n_vsnprintf_eng(char *buf, size_t siz, const char *fmt, va_list ap)
{
    struct i18n_conv cvs[I18N_MAXARGS];
    enum i18n_atype slots[I18N_MAXARGS];
    struct i18n_arg args[I18N_MAXARGS];
    char names[5][BUFSZ];
    int i, n = 0, ncv, nslots;
    boolean positional;

    if (!i18n_lang[0]
        || !i18n_scan(fmt, cvs, &ncv, &positional, FALSE,
                      (const enum i18n_atype *) 0, 0) || positional
        || (nslots = i18n_slots(cvs, ncv, slots)) < 0)
        return vsnprintf(buf, siz, fmt, ap);
    i18n_names_suspend(1); /* 'something' stays English too */
    i18n_fetch(args, slots, nslots, -1, (const char *) 0, ap);
    i18n_names_suspend(-1);
    for (i = 0; i < nslots && n < SIZE(names); ++i)
        if (args[i].type == AT_STR
            && i18n_logback(args[i].v.s, names[n], sizeof names[n]))
            args[i].v.s = names[n++];
    return i18n_render(buf, siz, fmt, args, nslots,
                       (const struct i18n_noun *const *) 0);
}

RESTORE_WARNING_FORMAT_NONLITERAL

#endif /* LIVELOG */

/* the same, starting from the text of a remembered phrase: the phrase
   with the article of kind 'kind' instead of its own, glued words kept;
   FALSE if it is not a remembered phrase or the kind is not in the
   catalog */
boolean
i18n_rekind(char *out, size_t siz, const char *phrase, const char *kind)
{
    struct i18n_noun m;
    size_t len;
    char np[BUFSZ], res[BUFSZ], rest[BUFSZ];

    if (!i18n_hasgram || !i18n_recall(phrase, &m, &len))
        return FALSE;
    Snprintf(np, sizeof np, "%.*s", (int) len, phrase);
    Snprintf(rest, sizeof rest, "%s", phrase + len); /* out may be phrase */
    if (!i18n_kind(res, sizeof res, np, &m, kind))
        return FALSE;
    Snprintf(out, siz, "%s%s", res, rest);
    return TRUE;
}

/* does the catalog have an entry with this context and msgid? */
boolean
i18n_known(const char *ctx, const char *msgid)
{
    char key[BUFSZ];
    struct i18n_entry *e;

    if (!i18n_lang[0] || strlen(ctx) + 1 + strlen(msgid) >= sizeof key)
        return FALSE;
    Sprintf(key, "%s%c%s", ctx, I18N_CTXSEP, msgid);
    e = i18n_find(key);
    return (e && !e->plural && e->str[0]) ? TRUE : FALSE;
}

/* the() and an() for a phrase registered by a name producer; FALSE for
   anything else, which then gets the English treatment.  Like the English
   an(), this one leaves a phrase that starts with "the" as it is. */
boolean
i18n_the(char *out, size_t siz, const char *str, boolean definite)
{
    struct i18n_noun m;
    size_t len;
    char np[BUFSZ], res[BUFSZ];

    if (!i18n_hasgram || !i18n_recall(str, &m, &len))
        return FALSE;
    Snprintf(np, sizeof np, "%.*s", (int) len, str);
    if (!definite && m.artlen > 0
        && i18n_article(res, sizeof res, np, &m, TRUE) && !strcmp(res, np))
        definite = TRUE;
    if (!i18n_article(res, sizeof res, np, &m, definite))
        return FALSE;
    Snprintf(out, siz, "%s%s", res, str + len);
    return TRUE;
}

/* format catalog entry ctx/msgid (a noun phrase template) with explicit
   metadata for its first string argument */
int
i18n_xformat(
    char *buf,
    size_t siz,
    const char *ctx,
    const char *msgid,
    const struct i18n_noun *noun,
    ...)
{
    struct i18n_entry *e;
    struct i18n_conv cvs[I18N_MAXARGS];
    enum i18n_atype slots[I18N_MAXARGS];
    struct i18n_arg args[I18N_MAXARGS];
    const struct i18n_noun *metas[I18N_MAXARGS];
    char key[BUFSZ];
    int ncv, nslots, i;
    boolean positional;
    va_list ap;

    if (siz)
        *buf = '\0';
    if (!i18n_lang[0] || strlen(ctx) + 1 + strlen(msgid) >= sizeof key)
        return -1;
    Sprintf(key, "%s%c%s", ctx, I18N_CTXSEP, msgid);
    if ((e = i18n_find(key)) == 0 || e->plural || !e->str[0]
        || !i18n_scan(msgid, cvs, &ncv, &positional, FALSE,
                      (const enum i18n_atype *) 0, 0) || positional
        || (nslots = i18n_slots(cvs, ncv, slots)) < 0)
        return -1;
    va_start(ap, noun);
    i18n_fetch(args, slots, nslots, -1, (const char *) 0, ap);
    va_end(ap);
    for (i = 0; i < nslots; ++i)
        metas[i] = (const struct i18n_noun *) 0;
    for (i = 0; i < nslots; ++i)
        if (slots[i] == AT_STR) {
            metas[i] = noun;
            break;
        }
    return i18n_render(buf, siz, e->str[0], args, nslots, metas);
}

/* a noun with a phrase inside it ("%s corpse": a monster, "statue of %s"):
   catalog entry ctx/msgid whose forms, like those of a plain noun, start
   with their gender tag, {m}cadavere %{:di}1$s, one form for each number;
   the first %s argument is the inner phrase, described by 'inner'.  The
   form for count n is rendered into buf and *gender is that of the form;
   -1, with buf "" and *gender not set, if there is no such entry, form
   or tag */
int
i18n_nounfmt(
    char *buf,
    size_t siz,
    const char *ctx,
    const char *msgid,
    long n,
    int *gender,
    const struct i18n_noun *inner,
    ...)
{
    struct i18n_entry *e;
    struct i18n_conv cvs[I18N_MAXARGS];
    enum i18n_atype slots[I18N_MAXARGS];
    struct i18n_arg args[I18N_MAXARGS];
    const struct i18n_noun *metas[I18N_MAXARGS];
    char key[BUFSZ];
    const char *s;
    int ncv, nslots, i, idx, g = -1;
    boolean positional;
    va_list ap;

    if (siz)
        *buf = '\0';
    if (!i18n_hasgram || strlen(ctx) + 1 + strlen(msgid) >= sizeof key)
        return -1;
    Sprintf(key, "%s%c%s", ctx, I18N_CTXSEP, msgid);
    idx = (n == 1L) ? 0 : 1;
    if ((e = i18n_find(key)) == 0 || !e->str[0] || *e->str[0] != '{'
        || idx >= e->nforms || !e->str[idx]
        || !i18n_scan(msgid, cvs, &ncv, &positional, FALSE,
                      (const enum i18n_atype *) 0, 0) || positional
        || (nslots = i18n_slots(cvs, ncv, slots)) < 0)
        return -1;
    s = i18n_tag(e->str[0], &g);
    if (idx)
        s = i18n_tag(e->str[idx], &g);
    if (g < 0)
        return -1; /* not a gender the catalog declares */
    *gender = g;
    va_start(ap, inner);
    i18n_fetch(args, slots, nslots, -1, (const char *) 0, ap);
    va_end(ap);
    for (i = 0; i < nslots; ++i)
        metas[i] = (const struct i18n_noun *) 0;
    for (i = 0; i < nslots; ++i)
        if (slots[i] == AT_STR) {
            metas[i] = inner;
            break;
        }
    return i18n_render(buf, siz, s, args, nslots, metas);
}

/* such a noun with one word inside it, 'word', of the same context: "blast
   of %s" and "bubbles".  Made for one, and remembered like any other name;
   FALSE, with buf "", if the language does not have both */
boolean
i18n_nounof(
    char *buf,
    size_t siz,
    const char *ctx,
    const char *msgid,
    const char *word)
{
    struct i18n_noun m;

    if (siz)
        *buf = '\0';
    if (!i18n_known(ctx, word)
        || i18n_nounfmt(buf, siz, ctx, msgid, 1L, &m.gender,
                        (const struct i18n_noun *) 0,
                        i18n_term(ctx, word, 1L)) < 0)
        return FALSE;
    m.number = m.artlen = m.fixed = 0;
    i18n_note(buf, &m);
    return TRUE;
}

/* format catalog entry ctx/msgid, a text that only a translation has (the
   English code builds the sentence another way): the msgid is a format
   with sequential conversions, the msgstr may order them as it likes
   (%2$s) and use the directives.  -1, with buf empty, if there is no
   language or no entry, and the caller then does it the English way */
int
i18n_pformat(
    char *buf,
    size_t siz,
    const char *ctx,
    const char *msgid,
    ...)
{
    struct i18n_entry *e;
    struct i18n_conv cvs[I18N_MAXARGS];
    enum i18n_atype slots[I18N_MAXARGS];
    struct i18n_arg args[I18N_MAXARGS];
    char key[BUFSZ];
    int ncv, nslots;
    boolean positional;
    va_list ap;

    if (siz)
        *buf = '\0';
    if (!i18n_names() || strlen(ctx) + 1 + strlen(msgid) >= sizeof key)
        return -1;
    Sprintf(key, "%s%c%s", ctx, I18N_CTXSEP, msgid);
    if ((e = i18n_find(key)) == 0 || e->plural || !e->str[0] || !e->fmt
        || !i18n_scan(msgid, cvs, &ncv, &positional, FALSE,
                      (const enum i18n_atype *) 0, 0) || positional
        || (nslots = i18n_slots(cvs, ncv, slots)) < 0)
        return -1;
    va_start(ap, msgid);
    i18n_fetch(args, slots, nslots, -1, (const char *) 0, ap);
    va_end(ap);
    return i18n_render(buf, siz, i18n_text(e), args, nslots,
                       (const struct i18n_noun *const *) 0);
}

/* ---- reading a catalog ---- */

staticfn void
i18n_sb_add(struct i18n_sbuf *sb, char c)
{
    if (sb->len + 2 > sb->cap) {
        size_t ncap = sb->cap ? sb->cap * 2 : 64;
        char *np = (char *) alloc((unsigned) ncap);

        if (sb->p) {
            (void) memcpy((genericptr_t) np, (genericptr_t) sb->p, sb->len);
            free((genericptr_t) sb->p);
        }
        sb->p = np;
        sb->cap = ncap;
    }
    sb->p[sb->len++] = c;
    sb->p[sb->len] = '\0';
}

staticfn void
i18n_sb_reset(struct i18n_sbuf *sb)
{
    sb->len = 0;
    if (sb->p)
        sb->p[0] = '\0';
}

/* append the quoted string at 'p' to 'sb'; FALSE if it is malformed */
staticfn boolean
i18n_unquote(struct i18n_sbuf *sb, const char *p)
{
    char c;

    while (*p == ' ' || *p == '\t')
        ++p;
    if (*p++ != '"')
        return FALSE;
    for (; *p != '"'; ++p) {
        if (!*p)
            return FALSE; /* no closing quote */
        c = *p;
        if (c == '\\') {
            switch (*++p) {
            case 'n':
                c = '\n';
                break;
            case 't':
                c = '\t';
                break;
            case '\\':
            case '"':
                c = *p;
                break;
            default:
                return FALSE;
            }
        }
        i18n_sb_add(sb, c);
    }
    for (++p; *p == ' ' || *p == '\t'; ++p)
        continue;
    return (*p == '\0');
}

/* if 'p' starts with keyword 'kw' as a whole word, return what follows it */
staticfn const char *
i18n_kw(const char *p, const char *kw)
{
    size_t len = strlen(kw);

    if (strncmp(p, kw, len))
        return (const char *) 0;
    p += len;
    return (*p == ' ' || *p == '\t' || *p == '"') ? p : (const char *) 0;
}

staticfn void
i18n_pe_reset(struct i18n_pe *pe)
{
    int i;

    pe->state = PE_NONE;
    i18n_sb_reset(&pe->ctx);
    i18n_sb_reset(&pe->id);
    i18n_sb_reset(&pe->plural);
    for (i = 0; i < I18N_MAXFORMS; ++i)
        i18n_sb_reset(&pe->str[i]);
    pe->cur = (struct i18n_sbuf *) 0;
    pe->nforms = pe->seen = 0;
    pe->has_ctx = pe->has_plural = pe->bad = pe->fmt = pe->conv = FALSE;
    pe->quest = pe->fuzzy = FALSE;
}

/* count an entry that can not be used, and remember the first that has a
   msgid; 'key' is that, or a key of the table, context first */
staticfn void
i18n_drop(const char *key)
{
    const char *msgid = strchr(key, I18N_CTXSEP);

    ++i18n_nskipped;
    if (!i18n_firstbad[0])
        copynchars(i18n_firstbad, msgid ? msgid + 1 : key,
                   (int) sizeof i18n_firstbad - 1);
}

/* the current line, or entry, is malformed */
staticfn void
i18n_pe_bad(struct i18n_pe *pe)
{
    if (pe->state == PE_NONE)
        i18n_drop("");   /* stray line outside any entry: count it now */
    else
        pe->bad = TRUE;  /* counted once, when the entry ends */
}

/* add the quoted text at 'q' to the field being read */
staticfn void
i18n_pe_text(struct i18n_pe *pe, const char *q)
{
    if (!pe->cur || !i18n_unquote(pe->cur, q))
        i18n_pe_bad(pe);
}

/* a plural entry whose msgid or msgid_plural is a format with conversions:
   every translated form must be a valid translation of both, as for a
   singular entry, since either may end up as the format; plain text is
   kept as it is.  Sets pe->fmt when all forms fit. */
staticfn boolean
i18n_plural_ok(struct i18n_pe *pe)
{
    const char *sing = pe->id.p ? pe->id.p : "",
               *plur = pe->plural.p ? pe->plural.p : "";
    int i;

    pe->fmt = TRUE;
    for (i = 0; i < pe->nforms; ++i)
        if (pe->str[i].len && (!i18n_fmt_ok(sing, pe->str[i].p)
                               || !i18n_fmt_ok(plur, pe->str[i].p)))
            pe->fmt = FALSE;
    pe->conv = (i18n_is_format(sing) || i18n_is_format(plur));
    return (pe->fmt || !pe->conv);
}

/* the entry is complete: store it, or count it if it is unusable */
staticfn void
i18n_pe_flush(struct i18n_pe *pe)
{
    char *key;
    int i;

    if (pe->state == PE_NONE)
        return;
    /* not done line by line: a quotation mark of the text can become the
       ASCII one, which ends a string in the file */
    for (i = 0; i < I18N_MAXFORMS; ++i)
        if (pe->str[i].p)
            pe->str[i].len = strlen(i18n_recode(pe->str[i].p));
    if (pe->state != PE_STR || pe->nforms == 0)
        pe->bad = TRUE; /* msgid without msgstr, or msgctxt alone */
    pe->quest = (pe->has_ctx && pe->ctx.p && !strcmp(pe->ctx.p, I18N_QCTX));
    if (pe->quest) {
        /* never a format: its own codes, checked by its own rule */
        if (pe->has_plural || (pe->str[0].len && !i18n_quest_ok(pe->str[0].p)))
            pe->bad = TRUE;
    } else if (!pe->bad && !pe->has_plural && pe->str[0].len
        && (pe->id.len || pe->has_ctx)) {
        pe->fmt = i18n_fmt_ok(pe->id.p ? pe->id.p : "", pe->str[0].p);
        /* a format with conversions must be translated by a format that
           fits it; plain text may be translated by anything, but is then
           for gettext only */
        pe->conv = i18n_is_format(pe->id.p ? pe->id.p : "");
        if (!pe->fmt && pe->conv)
            pe->bad = TRUE;
        else if (!pe->conv && !i18n_hero_ok(pe->str[0].p))
            pe->bad = TRUE;
    } else if (!pe->bad && pe->has_plural && (pe->id.len || pe->has_ctx)) {
        if (!i18n_plural_ok(pe))
            pe->bad = TRUE;
    }
    if (pe->fuzzy) {
        ; /* no translation yet, whatever it says */
    } else if (pe->bad) {
        i18n_drop(pe->id.p ? pe->id.p : "");
    } else if (!pe->id.len && !pe->has_ctx) {
        ; /* the header */
    } else {
        key = (char *) alloc((unsigned) (pe->ctx.len + pe->id.len + 2));
        if (pe->has_ctx)
            Sprintf(key, "%s%c%s", pe->ctx.p ? pe->ctx.p : "", I18N_CTXSEP,
                    pe->id.p ? pe->id.p : "");
        else
            Strcpy(key, pe->id.p ? pe->id.p : "");
        i18n_store(key, pe);
        free((genericptr_t) key);
    }
    i18n_pe_reset(pe);
}

/* feed one line, newline already removed, to the entry reader */
staticfn void
i18n_parse_line(struct i18n_pe *pe, char *line)
{
    const char *p = line, *q;
    int idx;

    while (*p == ' ' || *p == '\t')
        ++p;
    if (!*p) {                  /* blank line ends an entry */
        i18n_pe_flush(pe);
    } else if (*p == '#') {     /* comment; after a msgstr it starts the
                                 * next entry's preamble, as a flag does
                                 * also when there was no msgstr */
        if (pe->state == PE_STR || (p[1] == ',' && pe->state != PE_NONE))
            i18n_pe_flush(pe);
        if (p[1] == ',' && strstr(p, "fuzzy"))
            pe->fuzzy = TRUE;   /* a flag of the entry that follows */
        else if (p[1] == '~')
            pe->fuzzy = FALSE;  /* which is one that is no longer used */
    } else if ((q = i18n_kw(p, "msgctxt")) != 0) {
        i18n_pe_flush(pe);
        pe->state = PE_CTX;
        pe->has_ctx = TRUE;
        pe->cur = &pe->ctx;
        i18n_pe_text(pe, q);
    } else if ((q = i18n_kw(p, "msgid_plural")) != 0) {
        if (pe->state != PE_ID)
            i18n_pe_bad(pe);
        pe->state = PE_PLURAL;
        pe->has_plural = TRUE;
        pe->cur = &pe->plural;
        i18n_pe_text(pe, q);
    } else if ((q = i18n_kw(p, "msgid")) != 0) {
        if (pe->state > PE_CTX)
            i18n_pe_flush(pe);
        pe->state = PE_ID;
        pe->cur = &pe->id;
        i18n_pe_text(pe, q);
    } else if ((q = i18n_kw(p, "msgstr")) != 0) {
        if (pe->state != PE_ID)
            i18n_pe_bad(pe);
        pe->state = PE_STR;
        pe->cur = &pe->str[0];
        pe->nforms = 1;
        i18n_pe_text(pe, q);
    } else if (!strncmp(p, "msgstr[", 7)) {
        q = p + 7;
        idx = (*q >= '0' && *q <= '9') ? *q - '0' : -1;
        if (idx < 0 || idx >= I18N_MAXFORMS || q[1] != ']'
            || (q[2] != ' ' && q[2] != '\t' && q[2] != '"')
            || !pe->has_plural || (pe->state != PE_PLURAL
                                   && pe->state != PE_STR)
            || (pe->seen & (1 << idx)) != 0) {
            i18n_pe_bad(pe);
            if (pe->state != PE_NONE)
                pe->state = PE_STR;
            pe->cur = (struct i18n_sbuf *) 0;
        } else {
            pe->state = PE_STR;
            pe->seen |= 1 << idx;
            if (idx >= pe->nforms)
                pe->nforms = idx + 1;
            pe->cur = &pe->str[idx];
            i18n_pe_text(pe, q + 2);
        }
    } else if (*p == '"') {     /* continuation of the current field */
        i18n_pe_text(pe, p);
    } else {
        i18n_pe_bad(pe);
    }
}

/* ---- the character set of the port ---- */

int
i18n_port_charset(void)
{
    return i18n_cset;
}

void
i18n_set_charset(int set)
{
    i18n_cset = set;
}

/* the byte for character 'cp' in the port's character set, or 0 if it is
   not there or is not one of U+00A1 to U+00FF, the letters and signs of
   the languages of western Europe */
staticfn uchar
i18n_setbyte(int cp)
{
    /* U+00A0 to U+00FF; Atari compilers define 'atarist' */
    static const uchar cp437_tab[] = {
           0, 0xAD, 0x9B, 0x9C,    0, 0x9D,    0,    0,
           0,    0, 0xA6, 0xAE, 0xAA,    0,    0,    0,
        0xF8, 0xF1, 0xFD,    0,    0, 0xE6,    0, 0xFA,
           0,    0, 0xA7, 0xAF, 0xAC, 0xAB,    0, 0xA8,
           0,    0,    0,    0, 0x8E, 0x8F, 0x92, 0x80,
           0, 0x90,    0,    0,    0,    0,    0,    0,
           0, 0xA5,    0,    0,    0,    0, 0x99,    0,
           0,    0,    0,    0, 0x9A,    0,    0, 0xE1,
        0x85, 0xA0, 0x83,    0, 0x84, 0x86, 0x91, 0x87,
        0x8A, 0x82, 0x88, 0x89, 0x8D, 0xA1, 0x8C, 0x8B,
           0, 0xA4, 0x95, 0xA2, 0x93,    0, 0x94, 0xF6,
           0, 0x97, 0xA3, 0x96, 0x81,    0,    0, 0x98
    }, atarist_tab[] = {
           0, 0xAD, 0x9B, 0x9C,    0, 0x9D,    0, 0xDD,
        0xB9, 0xBD, 0xA6, 0xAE, 0xAA,    0, 0xBE, 0xFF,
        0xF8, 0xF1, 0xFD, 0xFE, 0xBA, 0xE6, 0xBC, 0xFA,
           0,    0, 0xA7, 0xAF, 0xAC, 0xAB,    0, 0xA8,
        0xB6,    0,    0, 0xB7, 0x8E, 0x8F, 0x92, 0x80,
           0, 0x90,    0,    0,    0,    0,    0,    0,
           0, 0xA5,    0,    0,    0, 0xB8, 0x99,    0,
        0xB2,    0,    0,    0, 0x9A,    0,    0, 0x9E,
        0x85, 0xA0, 0x83, 0xB0, 0x84, 0x86, 0x91, 0x87,
        0x8A, 0x82, 0x88, 0x89, 0x8D, 0xA1, 0x8C, 0x8B,
           0, 0xA4, 0x95, 0xA2, 0x93, 0xB1, 0x94, 0xF6,
        0xB3, 0x97, 0xA3, 0x96, 0x81,    0,    0, 0x98
    }, macroman_tab[] = {
           0, 0xC1, 0xA2, 0xA3,    0, 0xB4,    0, 0xA4,
        0xAC, 0xA9, 0xBB, 0xC7, 0xC2,    0, 0xA8, 0xF8,
        0xA1, 0xB1,    0,    0, 0xAB, 0xB5, 0xA6, 0xE1,
        0xFC,    0, 0xBC, 0xC8,    0,    0,    0, 0xC0,
        0xCB, 0xE7, 0xE5, 0xCC, 0x80, 0x81, 0xAE, 0x82,
        0xE9, 0x83, 0xE6, 0xE8, 0xED, 0xEA, 0xEB, 0xEC,
           0, 0x84, 0xF1, 0xEE, 0xEF, 0xCD, 0x85,    0,
        0xAF, 0xF4, 0xF2, 0xF3, 0x86,    0,    0, 0xA7,
        0x88, 0x87, 0x89, 0x8B, 0x8A, 0x8C, 0xBE, 0x8D,
        0x8F, 0x8E, 0x90, 0x91, 0x93, 0x92, 0x94, 0x95,
           0, 0x96, 0x98, 0x97, 0x99, 0x9B, 0x9A, 0xD6,
        0xBF, 0x9D, 0x9C, 0x9E, 0x9F,    0,    0, 0xD8
    };

    if (cp <= 0xA0 || cp > 0xFF)
        return 0;
    switch (i18n_cset) {
    case I18N_CP437:
        return cp437_tab[cp - 0xA0];
    case I18N_ATARIST:
        return atarist_tab[cp - 0xA0];
    case I18N_MACROMAN:
        return macroman_tab[cp - 0xA0];
    }
    return (uchar) cp; /* I18N_LATIN1 */
}

/* turn 's', UTF-8 text of a translation, into the port's character set, in
   place: no character gets longer.  What the set lacks is written the way
   people write without it: the letter without its accent, plain quotes and
   dashes; "E'" for an E with a grave accent at the end of a word, since it
   is "It is" in Italian, where a plain "E" is "And".  The rest becomes '?',
   and bytes that are not UTF-8 stay as they are.  Returns 's'. */
char *
i18n_recode(char *s)
{
    /* U+00C0 to U+017F without their accents */
    static const char plain[] =
        "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTsaaaaaaaceeeeiiiidnooooo/ouuuuyty"
        "AaAaAaCcCcCcCcDdDdEeEeEeEeEeGgGgGgGgHhHhIiIiIiIiIiIiJjKkkLlLlLlL"
        "lLlNnNnNnnNnOoOoOoOoRrRrRrSsSsSsSsTtTtTtUuUuUuUuUuUuWwYyYZzZzZzs";
    static const struct {
        int cp;
        const char *sub;
    } subs[] = {
        { 0x00A0, " " }, /* no-break space */
        { 0x202F, " " }, /* the narrow one, as in French */
        { 0x0152, "OE" },
        { 0x0153, "oe" },
        { 0x0218, "S" }, /* Romanian, with a comma below */
        { 0x0219, "s" },
        { 0x021A, "T" },
        { 0x021B, "t" },
        { 0x2010, "-" }, /* hyphens, dashes, minus */
        { 0x2011, "-" },
        { 0x2012, "-" },
        { 0x2013, "-" },
        { 0x2014, "-" },
        { 0x2212, "-" },
        { 0x2018, "'" }, /* quotes */
        { 0x2019, "'" },
        { 0x201A, "'" },
        { 0x201C, "\"" },
        { 0x201D, "\"" },
        { 0x201E, "\"" },
        { 0x2039, "<" },
        { 0x203A, ">" },
        { 0x2026, "..." }
    };
    const char *p = s, *sub;
    char *q = s;
    uchar b;
    int i, n, cp;
    boolean was;

    if (i18n_cset == I18N_UTF8)
        return s;
    was = utf8_text(TRUE); /* this text is, whatever the rest is */
    while (*p) {
        n = utf8_decode(p, &cp);
        if (n == 1) { /* ASCII, or not UTF-8 */
            *q++ = *p++;
            continue;
        }
        p += n;
        if (utf8_cpwidth(cp) == 0) /* a mark on the letter before it */
            continue;
        if ((b = i18n_setbyte(cp)) != 0) {
            *q++ = (char) b;
            continue;
        }
        sub = (cp == 0xC8 && !letter(*p) && (uchar) *p < 0x80) ? "E'" : 0;
        for (i = 0; !sub && i < SIZE(subs); ++i)
            if (subs[i].cp == cp)
                sub = subs[i].sub;
        if (sub)
            while (*sub)
                *q++ = *sub++;
        else
            *q++ = (cp >= 0xC0 && cp <= 0x17F) ? plain[cp - 0xC0] : '?';
    }
    *q = '\0';
    (void) utf8_text(was);
    return s;
}

/* read lang_<code>.po into the (empty) table; FALSE if it can't be opened */
staticfn boolean
i18n_load(const char *code)
{
    char fname[I18N_CODELEN + 12], line[I18N_LINELEN], *cp;
    boolean first = TRUE, toolong;
    struct i18n_pe pe;
    dlb *fp;
    int c;

    Sprintf(fname, "lang_%s.po", code);
    fp = dlb_fopen(fname, RDTMODE);
    if (!fp)
        return FALSE;

    (void) memset((genericptr_t) &pe, 0, sizeof pe);
    while (dlb_fgets(line, (int) sizeof line, fp)) {
        cp = line;
        if (first && !strncmp(cp, "\xEF\xBB\xBF", 3))
            cp += 3; /* UTF-8 byte order mark */
        first = FALSE;
        toolong = FALSE;
        if (!strchr(cp, '\n')) {
            /* either the last line of the file, or too long for 'line' */
            c = dlb_fgetc(fp);
            if (c != EOF && c != '\n') {
                toolong = TRUE;
                while (c != EOF && c != '\n')
                    c = dlb_fgetc(fp);
            }
        }
        cp[strcspn(cp, "\r\n")] = '\0';
        i18n_parse_line(&pe, cp);
        if (toolong)
            i18n_pe_bad(&pe);
    }
    i18n_pe_flush(&pe);
    (void) dlb_fclose(fp);

    free((genericptr_t) pe.ctx.p);
    free((genericptr_t) pe.id.p);
    free((genericptr_t) pe.plural.p);
    for (c = 0; c < I18N_MAXFORMS; ++c)
        free((genericptr_t) pe.str[c].p);
    return TRUE;
}

/* ---- quest messages ---- */

/* is the translation of a quest message acceptable?  Every '%' must start
   a quest code (the letters pcrRsSlioOngGHaAdDCNLxZ or %), followed by
   nothing that questpgr.c's convert_line() would take for one of the
   English modifiers (a A h H i I j J p P s S t: they build English), or by
   the one it keeps, C; or a selector %{u:m|f} or %{d:m|f} (exactly two
   forms, plain text).  No line over I18N_QLINE bytes. */
staticfn boolean
i18n_quest_ok(const char *s)
{
    const char *p = s, *dir, *bar, *line = s;
    int len;

    for (; *p; ++p) {
        if (*p == '\n') {
            if (p - line > I18N_QLINE)
                return FALSE;
            line = p + 1;
            continue;
        }
        if (*p != '%')
            continue;
        ++p;
        if (*p == '{') {
            if (!i18n_dir(&p, &dir, &len) || len < 3
                || (dir[0] != 'u' && dir[0] != 'd') || dir[1] != ':'
                || !(bar = memchr(dir, '|', (size_t) len))
                || memchr(bar + 1, '|', (size_t) (len - (bar + 1 - dir))))
                return FALSE;
            --p; /* the for loop steps past the closing brace */
            continue;
        }
        if (!*p || !strchr("pcrRsSlioOngGHaAdDCNLxZ%", *p))
            return FALSE;
        if (p[1] && strchr("aAhHiIjJpPsSt", p[1]))
            return FALSE;
    }
    return (p - line <= I18N_QLINE);
}

/* the text of a quest message with its selectors resolved, %{u:m|f} by the
   hero's gender and %{d:m|f} by the god's; newly allocated */
staticfn char *
i18n_quest_resolve(const char *tr)
{
    char *out = (char *) alloc((unsigned) strlen(tr) + 1U), *op = out;
    const char *p = tr, *dir, *form;
    int len;
    boolean fem;

    while (*p) {
        if (p[0] != '%' || p[1] != '{') {
            *op++ = *p++;
            continue;
        }
        ++p;
        if (!i18n_dir(&p, &dir, &len)) /* cannot happen, checked at load */
            break;
        fem = (dir[0] == 'u') ? (boolean) flags.female
                              : (boolean) svq.quest_status.godgend;
        form = dir + 2;
        if (fem)
            form = (const char *) memchr(form, '|', (size_t) len) + 1;
        len = (int) strcspn(form, "|}");
        (void) memcpy((genericptr_t) op, (genericptr_t) form, (size_t) len);
        op += len;
    }
    *op = '\0';
    return out;
}

/* the translation of quest message 'english' (a text, a synopsis or one
   string of a list of messages of dat/quest.lua) with its selectors
   resolved, newly allocated, or Null: no language, or none for it */
char *
i18n_quest(const char *english)
{
    struct i18n_entry *e;
    size_t n;
    char *key;

    if (!i18n_lang[0] || i18n_suspended || !english || !*english)
        return (char *) 0;
    n = strlen(english);
    key = (char *) alloc((unsigned) (sizeof I18N_QCTX + n + 1U));
    Sprintf(key, "%s%c", I18N_QCTX, I18N_CTXSEP);
    (void) memcpy((genericptr_t) (key + sizeof I18N_QCTX), english, n + 1U);
    e = i18n_find(key);
    free((genericptr_t) key);
    if (!e || !e->quest || !e->str[0])
        return (char *) 0;
    return i18n_quest_resolve(e->str[0]);
}

/* the word the language has for what a quest code stands for: 'key' is the
   English word (a role name, a rank, a monster, an artifact, "see"...) in
   context 'ctx' ("role", "rank", "monster", "align", "questword").  An entry
   with a form for each sex, {m}Archeologo|{f}Archeologa or an adjective's
   four forms or two, gives the one for a female hero if 'female', else the
   first; a tag is cut off.  Null if there is no language or no entry, or
   the entry is not a plain word: the caller keeps the English. */
const char *
i18n_qword(const char *ctx, const char *key, boolean female)
{
    static char bufs[I18N_NTERM][I18N_SHORT];
    static int next;
    char k[BUFSZ], *out;
    struct i18n_entry *e;
    const char *s, *end;
    int nforms, f, want;
    size_t len;

    if (!i18n_lang[0] || i18n_suspended || !key || !*key || !ctx
        || strlen(ctx) + 1 + strlen(key) >= sizeof k)
        return (const char *) 0;
    Sprintf(k, "%s%c%s", ctx, I18N_CTXSEP, key);
    if ((e = i18n_find(k)) == 0 || !e->str[0])
        return (const char *) 0;
    for (nforms = 1, s = e->str[0]; *s; ++s)
        if (*s == '|')
            ++nforms;
    /* tagged forms {m}..|{f}.., else ms|fs|mp|fp or m|f: by sex */
    want = (female && nforms > 1) ? 1 : 0;
    s = e->str[0];
    for (f = 0; f < want && (s = strchr(s, '|')) != 0; ++f)
        ++s;
    if (!s)
        s = e->str[0];
    end = s + strcspn(s, "|");
    if (*s == '{' && memchr(s, '}', (size_t) (end - s)))
        s = (const char *) memchr(s, '}', (size_t) (end - s)) + 1;
    len = (size_t) (end - s);
    if (!len || len >= I18N_SHORT)
        return (const char *) 0;
    out = bufs[next];
    next = (next + 1) % I18N_NTERM;
    (void) memcpy((genericptr_t) out, (genericptr_t) s, len);
    out[len] = '\0';
    return out;
}

#else /* !I18N */

/* what a build without I18N needs and is more than a macro, see i18n.h */

/* a function, as with I18N, and not snprintf() itself: the callers count on
   text that does not fit being cut off, which compilers warn about */
int
i18n_snprintf(char *buf, size_t siz, const char *fmt, ...)
{
    va_list ap;
    int len;

    va_start(ap, fmt);
    len = vsnprintf(buf, siz, fmt, ap);
    va_end(ap);
    return len;
}

/* nothing is ever found */
int
i18n_pformat(
    char *buf UNUSED,
    size_t siz UNUSED,
    const char *ctx UNUSED,
    const char *msgid UNUSED,
    ...)
{
    return -1;
}

DISABLE_WARNING_FORMAT_NONLITERAL

/* format 'fmt' with 'first' for its argument number 'at' (1 for the first;
   a '*' counts as one), which is a %s and is not in the va_list: put it
   into the format, so that the others are in order */
int
i18n_vsnprintf_at(
    char *buf,
    size_t siz,
    const char *fmt,
    int at,
    const char *first,
    va_list ap)
{
    char tmp[BUFSZ * 2];
    const char *p = fmt, *q;
    size_t n = 0;
    int arg = 0;

    if (siz)
        buf[0] = '\0';
    if (!first)
        first = "(null)";
    while (*p) {
        if (n >= sizeof tmp - 2)
            return 0; /* no format is that long */
        if (*p == '%' && p[1] != '%') {
            /* one conversion, from its '%' to its letter */
            for (q = p + 1; *q && !strchr("diuxXocsp", *q); ++q)
                if (*q == '*')
                    ++arg;
            ++arg;
            if (arg == at && *q == 's') {
                for (; *first && n < sizeof tmp - 2; ++first) {
                    if (*first == '%')
                        tmp[n++] = '%';
                    tmp[n++] = *first;
                }
                p = *q ? q + 1 : q;
                break;
            }
        } else {
            q = p + (*p == '%'); /* "%%" */
        }
        for (; p <= q && *p && n < sizeof tmp - 2; ++p)
            tmp[n++] = *p;
    }
    Snprintf(tmp + n, sizeof tmp - n, "%s", p);
    return vsnprintf(buf, siz, tmp, ap);
}

RESTORE_WARNING_FORMAT_NONLITERAL

/* the name of a species for one or for several */
const char *
i18n_species(const char *english, boolean plural)
{
    return (plural && english && *english) ? makeplural(english) : english;
}

#endif /* I18N */

/* ---- with and without I18N ---- */

/* put the num phrases of part[], at most four, in one, with the commas and
   the "and" of the language; buf must have room for the English */
void
i18n_list(char *buf, size_t siz, const char *const *part, int num)
{
    switch (num) {
    case 4:
        i18n_snprintf_fit(buf, siz, "%s, %s, %s, and %s",
                          part[0], part[1], part[2], part[3]);
        break;
    case 3:
        i18n_snprintf_fit(buf, siz, "%s, %s, and %s",
                          part[0], part[1], part[2]);
        break;
    case 2:
        i18n_snprintf_fit(buf, siz, "%s and %s", part[0], part[1]);
        break;
    default:
        copynchars(buf, (num == 1) ? part[0] : "", (int) siz - 1);
        break;
    }
}

/*i18n.c*/
