/* NetHack 5.0	i18n.h	*/
/* Copyright (c) Gabriele Brosulo, 2026. */
/* NetHack may be freely redistributed.  See license for details. */

#ifndef I18N_H
#define I18N_H

/* Translation catalogs: GNU PO subset, one file per language.  See
   src/i18n.c.  Lookup keys are the English strings themselves, so with no
   language set every function here returns its argument unchanged. */

/* init and free */
extern void i18n_init(void);
extern void i18n_free(void);

/* the "language" option; code is "" or "en" for none, else letters and '_' */
extern boolean i18n_set_language(const char *);
extern boolean i18n_choose_language(const char *);   /* record only */
extern void i18n_load_chosen(void);   /* read the catalog of that language */
extern const char *i18n_chosen(void); /* "" when none */
extern const char *i18n_language(void);    /* "" when none */
extern int i18n_skipped(void);    /* entries dropped by the last load */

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
/* the same for display text built into a fixed buffer: if the translation
   does not fit it is replaced, whole, by the English format, which the call
   site sized the buffer for; if even that does not fit it is cut off as
   snprintf() would.  Never calls impossible() or panic(). */
extern int i18n_vsnprintf_fit(char *, size_t, const char *, va_list);
extern int i18n_snprintf_fit(char *, size_t, const char *,
                             ...) PRINTF_F(3, 4);

/* grammar: what is known about a noun phrase the game produced */
struct i18n_noun {
    int gender;      /* index into the catalog's "genders", -1 unknown */
    int number;      /* 0 singular, 1 plural */
    int artlen;      /* bytes of the phrase's own article, space included */
};

/* names in the language: true when a language with a grammar section is
   set and no English fallback is in progress */
extern boolean i18n_names(void);
extern void i18n_names_suspend(int);    /* +1 before, -1 after */
/* remember, and recall by content, the noun phrases the game produced */
extern void i18n_note(const char *, const struct i18n_noun *);
extern boolean i18n_recall(const char *, struct i18n_noun *, size_t *);
/* a translated noun: form for count n, gender index; Null if none */
extern const char *i18n_noun(const char *, const char *, long, int *);
/* the()/an(): put the language's article on a remembered phrase */
extern boolean i18n_the(char *, size_t, const char *, boolean);
extern boolean i18n_article(char *, size_t, const char *,
                            const struct i18n_noun *, boolean);
/* format catalog entry ctx/msgid; the first %s argument is the noun
   phrase described by the struct; -1 (and "") if there is no entry */
extern int i18n_xformat(char *, size_t, const char *, const char *,
                        const struct i18n_noun *, ...);

/* i18n_obj.c: object names in the language; FALSE means use English */
extern boolean i18n_xname(struct obj *, unsigned, char *, size_t);
extern boolean i18n_doname(struct obj *, boolean, boolean, char *, size_t);

#endif /* I18N_H */
