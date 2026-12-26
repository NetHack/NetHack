/* NetHack 5.0	i18n.h	*/
/* Copyright (c) Gabriele Brosulo, 2026. */
/* NetHack may be freely redistributed.  See license for details. */

#ifndef I18N_H
#define I18N_H

/* Translation catalogs: GNU PO subset, one file per language.  See
   src/i18n.c.  Lookup keys are the English strings themselves, so with no
   language set every function here returns its argument unchanged. */

/* grammar: what is known about a noun phrase the game produced */
struct i18n_noun {
    int gender;      /* index into the catalog's "genders", -1 unknown */
    int number;      /* 0 singular, 1 plural */
    int artlen;      /* bytes of the phrase's own article, space included */
    int fixed;       /* 1: takes no article ("Fido", "qualcosa") */
};

/* flags of i18n_monnam(): what x_monnam() worked out */
#define I18N_MN_HALLU 0x01
#define I18N_MN_INVIS 0x02
#define I18N_MN_IT 0x04
#define I18N_MN_SADDLE 0x08
#define I18N_MN_MAPPEAR 0x10
#define I18N_MN_NAME 0x20
#define I18N_MN_AUGMENT 0x40
#define I18N_MN_EXACT 0x80

/* the character sets text can be shown in.  Catalogs and translated data
   files are UTF-8; a port that shows each byte as one character of another
   set says which in its configuration header, #define I18N_CHARSET, and
   what is read from them is converted at once: in memory and on the screen
   a character of the translation is then one byte */
#define I18N_UTF8 0     /* nothing to convert */
#define I18N_LATIN1 1   /* ISO 8859-1: Amiga */
#define I18N_CP437 2    /* IBM PC: MSDOS */
#define I18N_ATARIST 3  /* Atari ST */
#define I18N_MACROMAN 4 /* Mac OS before X */
#ifndef I18N_CHARSET
#define I18N_CHARSET I18N_UTF8
#endif

/* Without a catalog text is taken for UTF-8, but not where the port has
   another character set, nor on Windows: there it is in the code page of
   the console, one byte for a letter.  i18n_init() tells utf8_text() so,
   with I18N and without. */
#if defined(WIN32) || I18N_CHARSET != I18N_UTF8
#define ENGLISH_UTF8 FALSE
#else
#define ENGLISH_UTF8 TRUE
#endif

/* up to four phrases in one: "A", "A and B", "A, B, and C"... */
extern void i18n_list(char *, size_t, const char *const *, int);

#ifdef I18N

/* init and free */
extern void i18n_init(void);
extern void i18n_free(void);

/* the "language" option; code is "" or "en" for none, else letters and '_' */
extern boolean i18n_set_language(const char *);
extern boolean i18n_choose_language(const char *);   /* record only */
extern void i18n_load_chosen(void);   /* read the catalog of that language */
extern const char *i18n_chosen(void); /* "" when none */
extern const char *i18n_language(void);    /* "" when none */
#define i18n_active() (*i18n_language() != '\0')
/* entries dropped by the last load, and the msgid of the first */
extern int i18n_skipped(const char **);

extern int i18n_port_charset(void);
extern void i18n_set_charset(int);  /* for what is read from now on */
extern char *i18n_recode(char *);  /* convert text just read, in place */

/* data files: with a language set, name.<lang> if that file exists and is
   not empty, else name itself (in buf, or name, whichever is returned) */
extern const char *i18n_datafile(const char *, char *, size_t);

/* lookup; each returns its (first) msgid argument on a miss */
extern const char *i18n_gettext(const char *);
extern const char *i18n_pgettext(const char *, const char *);
/* i18n_gettext() for text that goes into a buffer of a known size: a
   translation that would not fit in 'siz' bytes (with its NUL) is ignored */
extern const char *i18n_gettext_fit(const char *, size_t);
extern const char *i18n_ngettext(const char *, const char *, long);

/* argument types of a format, for callers that build the arguments from
   something other than C values; see src/i18n.c.  -1 if unreadable */
extern int i18n_fmt_types(const char *, char *, int);

/* vsnprintf() that formats the translation of the format if it has one;
   otherwise, or if the translation does not fit, the format itself */
extern int i18n_vsnprintf(char *, size_t, const char *, va_list);
extern int i18n_snprintf(char *, size_t, const char *, ...) PRINTF_F(3, 4);
/* the same for a sentence around an object name: argument number 'at' of
   the English format (1 for the first) is the string passed separately,
   the rest come from the va_list */
extern int i18n_vsnprintf_at(char *, size_t, const char *, int, const char *,
                             va_list);
/* the same for display text built into a fixed buffer: if the translation
   does not fit it is replaced, whole, by the English format, which the call
   site sized the buffer for; if even that does not fit it is cut off as
   snprintf() would.  Never calls impossible() or panic(). */
extern int i18n_vsnprintf_fit(char *, size_t, const char *, va_list);
extern int i18n_snprintf_fit(char *, size_t, const char *,
                             ...) PRINTF_F(3, 4);

/* names in the language: true when a language with a grammar section is
   set and no English fallback is in progress */
extern boolean i18n_names(void);
extern void i18n_names_suspend(int);    /* +1 before, -1 after */
/* remember, and recall by content, the noun phrases the game produced */
extern void i18n_note(const char *, const struct i18n_noun *);
extern boolean i18n_recall(const char *, struct i18n_noun *, size_t *);
/* i18n_note() that also keeps the English name of the noun and the
   phrase in the other number (either may be Null) */
extern void i18n_note_ex(const char *, const struct i18n_noun *,
                         const char *, const char *);
/* the same for a phrase whose other number has another gender (uovo,
   uova): the last argument is that gender */
extern void i18n_note_alt(const char *, const struct i18n_noun *,
                          const char *, const char *, int);
/* the English name of a remembered phrase's noun; FALSE if not known */
extern boolean i18n_english(const char *, char *, size_t);
/* makeplural()/makesingular() of a remembered bare noun; FALSE if the
   catalog cannot say */
extern boolean i18n_number(const char *, boolean, char *, size_t);
/* a translated noun: form for count n, gender index; Null if none */
extern const char *i18n_noun(const char *, const char *, long, int *);
/* a word that is not an object or a monster (a body part, a color, a
   trap...) in the language, in context ctx, for count n (1: singular);
   the English key itself if the language has no good entry for it */
extern const char *i18n_term(const char *, const char *, long);
/* the same for a word with a form for each sex (a role, a rank title):
   the form for a female hero if asked, see src/i18n.c */
extern const char *i18n_sexterm(const char *, const char *, boolean);
/* the name of a species for one or several, for genocide, warnings and
   the like; see src/i18n.c */
extern const char *i18n_species(const char *, boolean);
/* a monster noun, in the form for a female monster or not, and a pronoun
   for English it, someone, himself...; see src/i18n.c */
extern boolean i18n_mnoun(const char *, const char *, boolean, long, char *,
                          size_t, int *);
extern boolean i18n_pronoun(const char *, char *, size_t);
/* the()/an(): put the language's article on a remembered phrase */
extern boolean i18n_the(char *, size_t, const char *, boolean);
extern boolean i18n_article(char *, size_t, const char *,
                            const struct i18n_noun *, boolean);
/* the same for the kind of article named (your, this); FALSE if the
   catalog has none */
extern boolean i18n_kind(char *, size_t, const char *,
                         const struct i18n_noun *, const char *);
/* a remembered phrase with another kind of article instead of its own */
extern boolean i18n_rekind(char *, size_t, const char *, const char *);
/* quest messages (dat/quest.lua): the translation of one English string,
   selectors for the hero's and the god's gender resolved, newly allocated,
   Null if there is none; and the word for what a quest code stands for, in
   context ctx, Null if the language has none (src/questpgr.c) */
extern char *i18n_quest(const char *);
extern const char *i18n_qword(const char *, const char *, boolean);
/* is there a catalog entry with this context and msgid? */
extern boolean i18n_known(const char *, const char *);
/* bytes of the article a phrase starts with, 0 if none */
extern int i18n_artlen(const char *, const struct i18n_noun *);
/* format catalog entry ctx/msgid; the first %s argument is the noun
   phrase described by the struct; -1 (and "") if there is no entry */
extern int i18n_xformat(char *, size_t, const char *, const char *,
                        const struct i18n_noun *, ...);
/* a noun that has a phrase inside it ("%s corpse", "statue of %s"): the
   entry's forms start with their gender tag; the first %s argument is the
   phrase, described by the struct.  Renders the form for count n and gives
   its gender; -1 (and "") if there is no such entry */
extern int i18n_nounfmt(char *, size_t, const char *, const char *, long,
                        int *, const struct i18n_noun *, ...);
/* the same for a word of that context inside a noun of it ("blast of %s"),
   made and remembered like any other name; FALSE if one has no entry */
extern boolean i18n_nounof(char *, size_t, const char *, const char *,
                           const char *);
/* format catalog entry ctx/msgid, a sentence only a translation has (the
   English code builds it another way); -1 (and "") if there is none */
extern int i18n_pformat(char *, size_t, const char *, const char *, ...);

/* i18n_obj.c: object names in the language; FALSE means use English */
extern const char *i18n_artiname(int);
extern boolean i18n_xname(struct obj *, unsigned, char *, size_t);
extern boolean i18n_doname(struct obj *, boolean, boolean, boolean, char *,
                           size_t);
extern boolean i18n_typename(int, const char *, char *, size_t);
extern boolean i18n_corpse_xname(struct obj *, const char *, unsigned, char *,
                                 size_t);
extern boolean i18n_template(const char *, const char *, char *, size_t);
extern boolean i18n_count(const char *, long, char *, size_t);
extern int i18n_owned(const char *, boolean, const char *, char *, size_t);
extern int i18n_possessive(struct obj *, const char *, char *, size_t);

/* i18n_mon.c: monster names in the language; FALSE means use English */
extern boolean i18n_monnam(struct monst *, int, const char *, boolean,
                           unsigned, char *, size_t);
extern boolean i18n_reflexive(char *, size_t);
extern void i18n_shkname(struct monst *, const char *);
extern void i18n_godname(const char *, boolean);

#else /* !I18N */

/* Without I18N the calls stay where they are and cost nothing: each gives
   what it gives when no language is set.  An argument that a caller has
   only for the call is used here, so that it is not reported as unused.
   What is never true is a plain 0 and not FALSE: clang takes it for a
   choice of the build, and doesn't report the code behind it as dead. */
#define i18n_init() ((void) utf8_text(ENGLISH_UTF8))
#define i18n_free() ((void) 0)
#define i18n_choose_language(code) (!*(code) || !strcmp(code, "en"))
#define i18n_load_chosen() ((void) 0)
#define i18n_chosen() ""
#define i18n_language() ""
#define i18n_active() 0
#define i18n_datafile(name, buf, siz) (nhUse(buf), (name))
#define i18n_port_charset() I18N_CHARSET
#define i18n_set_charset(charset) nhUse(charset)
#define i18n_recode(text) (text)

#define i18n_gettext(msgid) (msgid)
#define i18n_gettext_fit(msgid, siz) (msgid)
#define i18n_pgettext(ctx, msgid) (nhUse(ctx), (msgid))
#define i18n_ngettext(sing, plur, n) (((n) == 1L) ? (sing) : (plur))
#define i18n_fmt_types(fmt, types, maxn) (nhUse(fmt), -1)
#define i18n_vsnprintf vsnprintf
#define i18n_vsnprintf_fit vsnprintf
#define i18n_snprintf_fit i18n_snprintf
extern int i18n_snprintf(char *, size_t, const char *, ...) PRINTF_F(3, 4);
extern int i18n_vsnprintf_at(char *, size_t, const char *, int, const char *,
                             va_list);
extern int i18n_pformat(char *, size_t, const char *, const char *, ...);

#define i18n_names() 0
#define i18n_names_suspend(n) ((void) 0)
#define i18n_known(ctx, msgid) 0
#define i18n_note(phrase, noun) nhUse(noun)
#define i18n_recall(phrase, noun, len) (nhUse(noun), nhUse(len), 0)
#define i18n_english(phrase, out, siz) 0
#define i18n_number(phrase, plural, out, siz) 0
#define i18n_the(out, siz, phrase, definite) 0
#define i18n_rekind(out, siz, phrase, kind) 0
#define i18n_term(ctx, key, n) (nhUse(ctx), nhUse(n), (key))
#define i18n_sexterm(ctx, key, female) (nhUse(female), (key))
#define i18n_nounof(buf, siz, ctx, msgid, word) (nhUse(buf), 0)
#define i18n_quest(msg) ((char *) 0)
#define i18n_qword(ctx, key, female) (nhUse(female), (const char *) 0)
extern const char *i18n_species(const char *, boolean);

#define i18n_artiname(artinum) artiname(artinum)
#define i18n_xname(obj, cxn_flags, out, siz) 0
#define i18n_doname(obj, with_price, vague, cgender, out, siz) 0
#define i18n_typename(otyp, name, out, siz) 0
#define i18n_corpse_xname(obj, adjective, cxn_flags, out, siz) 0
#define i18n_template(msgid, name, out, siz) 0
#define i18n_count(name, quan, out, siz) 0
#define i18n_owned(pre, proper, name, out, siz) 0
#define i18n_possessive(obj, name, out, siz) 0
#define i18n_monnam(mtmp, article, adjective, called, flags, out, siz) \
    (nhUse(flags), 0)
#define i18n_reflexive(out, siz) 0
#define i18n_shkname(shkp, name) ((void) 0)
#define i18n_godname(name, the) ((void) 0)

#endif /* I18N */

/* The log file of livelog_printf() is English in every language.  Words and
   the names of species are put back into English by themselves; for the
   whole name of a monster or an object give it i18n_logmon(mon_nam, mtmp)
   or i18n_logobj(doname, obj), for any other text that is made of parts, or
   that the player typed, i18n_logname(text, english); what these return, not
   a copy of it */
#if defined(I18N) && defined(LIVELOG)
extern const char *i18n_logname(const char *, const char *) NONNULLARG12;
extern const char *i18n_logmon(char *(*)(struct monst *),
                               struct monst *) NONNULLARG12;
extern const char *i18n_logobj(char *(*)(struct obj *),
                               struct obj *) NONNULLARG12;
extern int i18n_vsnprintf_eng(char *, size_t, const char *, va_list);
#else
#define i18n_logname(text, english) (nhUse(english), (text))
#define i18n_logmon(func, mtmp) func(mtmp)
#define i18n_logobj(func, obj) func(obj)
#define i18n_vsnprintf_eng vsnprintf
#endif

#endif /* I18N_H */
