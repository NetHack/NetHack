-- NetHack 5.0	test_i18n.lua
-- Copyright (c) Gabriele Brosulo, 2026.
-- NetHack may be freely redistributed.  See license for details.

-- Test the translation catalog (nh.gettext, nh.ngettext, nh.language) and
-- the safe formatter, through nh.i18n_format(fmt, ...), which formats like
-- vpline() does: strings and integers are passed as char * and int.
-- Needs test/lang_zz.po copied into the game directory first.

if nh.language() == nil then return; end -- built without I18N
local orig_lang = nh.language();
local orig_set = nh.i18n_charset();
nh.i18n_charset("utf8"); -- also where the port has another set

local function check(what, got, want)
   if got ~= want then
      error(what .. ": got \"" .. tostring(got) .. "\", wanted \""
            .. tostring(want) .. "\"", 2);
   end
end

-- no language: every function is the identity
nh.language("");
local eng_utf8 = nh.utf8_text(true); -- what English text is on this system
nh.utf8_text(eng_utf8);
do
   local s, need = nh.i18n_format_fit(4, "fit1 %s", "xy");
   check("fit, no language", s, "fit");
   check("fit, no language, length", need, 7);
end
check("language() with none set", nh.language(), "");
check("gettext without language", nh.gettext("plain"), "plain");
check("gettext with ctx, no language", nh.gettext("Open", "menu"), "Open");
check("ngettext 1 without language",
      nh.ngettext("one thing", "many things", 1), "one thing");
check("ngettext 2 without language",
      nh.ngettext("one thing", "many things", 2), "many things");
check("ngettext 0 without language",
      nh.ngettext("one thing", "many things", 0), "many things");

-- the formatter is plain vsnprintf without a language
check("format, no language", nh.i18n_format("f1 %s and %s.", "a", "b"),
      "f1 a and b.");
check("format, no language, int", nh.i18n_format("f5 %d", 42), "f5 42");
check("format, no language, %%", nh.i18n_format("f6 100%%"), "f6 100%");
check("format, no language, plain", nh.i18n_format("f0 plain text"),
      "f0 plain text");
do
   local s, need = nh.i18n_format_n(8, "f1 %s and %s.", "aaaa", "bbbb");
   check("truncated, no language", s, "f1 aaaa");
   check("would-be length, no language", need, 17);
end

-- a language that does not exist leaves nothing set
check("unknown language", nh.language("nosuchlang"), "");
check("gettext after unknown language", nh.gettext("plain"), "plain");
-- so does a code that is not a plausible language code at all
check("bad code", nh.language("../etc/passwd"), "");
check("bad code, too short", nh.language("z"), "");
check("bad code, too long", nh.language("abcdefghi"), "");
check("bad code, capital first", nh.language("Zz"), "");

-- load the test catalog; the second result is the number of entries
-- dropped as malformed or unusable, the third the text of the first
local lang, nbad, first = nh.language("zz");
check("language(zz)", lang, "zz");
check("language() after load", nh.language(), "zz");
check("entries dropped at load", nbad, 26);
check("the first of them", first, "%d gnu");

-- hits and misses
check("hit", nh.gettext("plain"), "PLAIN");
check("miss", nh.gettext("not in the catalog"), "not in the catalog");
check("case matters", nh.gettext("Plain"), "Plain");
check("empty msgstr is untranslated", nh.gettext("untranslated"),
      "untranslated");
check("utf-8", nh.gettext("coffee"), "caff\u{e8}");
check("later duplicate wins", nh.gettext("dup"), "SECOND");

-- context
check("ctx hit", nh.gettext("Open", "menu"), "OPEN-MENU");
check("same msgid, no ctx", nh.gettext("Open"), "OPEN-NOCTX");
check("ctx miss", nh.gettext("Open", "other"), "Open");
check("ctx only entry, with ctx", nh.gettext("Close", "menu"), "CLOSE-MENU");
check("ctx only entry, without ctx", nh.gettext("Close"), "Close");

-- plurals: Germanic rule, capped to the forms present
check("plural 1", nh.ngettext("one thing", "many things", 1), "ZZ-ONE");
check("plural 2", nh.ngettext("one thing", "many things", 2), "ZZ-MANY");
check("plural 0", nh.ngettext("one thing", "many things", 0), "ZZ-MANY");
check("plural 100", nh.ngettext("one thing", "many things", 100), "ZZ-MANY");
check("plural -1", nh.ngettext("one thing", "many things", -1), "ZZ-MANY");
check("three forms, 1", nh.ngettext("one cat", "many cats", 1), "ZZ-CAT1");
check("three forms, 5", nh.ngettext("one cat", "many cats", 5), "ZZ-CAT2");
check("one form, 1", nh.ngettext("one dog", "many dogs", 1), "ZZ-DOG");
check("one form, 5", nh.ngettext("one dog", "many dogs", 5), "ZZ-DOG");
check("empty form falls back, 1", nh.ngettext("one cow", "many cows", 1),
      "ZZ-COW");
check("empty form falls back, 3", nh.ngettext("one cow", "many cows", 3),
      "many cows");
check("plural miss, 1", nh.ngettext("one ant", "many ants", 1), "one ant");
check("plural miss, 2", nh.ngettext("one ant", "many ants", 2), "many ants");
check("gettext on a plural entry", nh.gettext("one thing"), "ZZ-ONE");

-- a plural entry that is a format: each form must fit msgid and msgid_plural
check("format plural, 1", nh.ngettext("%d zebra", "%d zebras", 1),
      "%d ZEBRA");
check("format plural, 2", nh.ngettext("%d zebra", "%d zebras", 2),
      "%d ZEBRAS");
check("format plural, argument dropped, 1",
      nh.ngettext("%d yak", "%d yaks", 1), "A YAK");
check("format plural, argument dropped, 2",
      nh.ngettext("%d yak", "%d yaks", 2), "%d YAKS");
check("format plural, string for int", nh.ngettext("%d gnu", "%d gnus", 2),
      "%d gnus");
check("format plural, fits msgid_plural only",
      nh.ngettext("%d ibex", "%d ibexes of %s", 2), "%d ibexes of %s");
check("format plural, fits msgid only", nh.ngettext("%s emu", "%d emus", 1),
      "%s emu");
check("format plural, unknown conversion",
      nh.ngettext("%d kiwi", "%d kiwis", 1), "%d kiwi");
check("plain plural keeps every form, 1",
      nh.ngettext("100% wool ball", "100% wool balls", 1), "100% PALLA");
check("plain plural keeps every form, 2",
      nh.ngettext("100% wool ball", "100% wool balls", 2), "100% PALLE %s");
check("a dropped plural entry is not there for gettext",
      nh.gettext("%d gnu"), "%d gnu");

-- escapes and adjacent strings
check("escapes", nh.gettext("tab\there\n"), "TAB\tTHERE\n\"q\" \\ done");
check("multi-line", nh.gettext("multi line"), "MULTI LINE");
check("header is not an entry", nh.gettext(""), "");
check("fuzzy", nh.gettext("fuzzy %s"), "fuzzy %s");
check("entry after a fuzzy one", nh.gettext("after fuzzy"), "AFTER FUZZY");

-- malformed entries are skipped and do not hurt their neighbours
check("bad escape", nh.gettext("bad escape"), "bad escape");
check("bad quote", nh.gettext("bad quote"), "bad quote");
check("bad keyword", nh.gettext("bad keyword"), "bad keyword");
check("bad index", nh.gettext("bad index"), "bad index");
check("entry right after a bad one", nh.gettext("directly after"), "DIRECT");
check("overlong line", nh.gettext("toolong"), "toolong");
check("entry after the overlong one", nh.gettext("after bad"), "AFTER");
check("dangling msgid", nh.gettext("dangling"), "dangling");
check("a flag after an entry without msgstr",
      nh.gettext("after unfinished"), "after unfinished");

-- formatter: no translation for the format means plain vsnprintf
check("format miss", nh.i18n_format("unknown %s %d", "x", 7), "unknown x 7");
check("format miss, %%", nh.i18n_format("50%% of %s", "x"), "50% of x");

-- the hook must refuse what would make a real printf misbehave: a
-- conversion that does not match the Lua argument, the wrong number of
-- arguments, %n and anything unsupported.  Each is a Lua error raised
-- before anything is formatted.
local function refused(what, ...)
   local ok = pcall(...);
   if ok then
      error(what .. ": not refused", 2);
   end
end

refused("%s given a number", nh.i18n_format, "bad1 %s", 1);
refused("%d given a string", nh.i18n_format, "bad2 %d", "x");
refused("%d given a numeric string", nh.i18n_format, "bad2b %d", "5");
refused("%s given nothing", nh.i18n_format, "bad3 %s");
refused("%d given nothing", nh.i18n_format, "bad3b %d");
refused("too few arguments", nh.i18n_format, "bad4 %s %s", "a");
refused("too many arguments", nh.i18n_format, "bad5 %s", "a", "b");
refused("arguments but no conversion", nh.i18n_format, "bad5b", "a");
refused("%n", nh.i18n_format, "bad6 %n", 1);
refused("%n with a string", nh.i18n_format, "bad6b %n", "x");
refused("%f", nh.i18n_format, "bad7 %f", 1);
refused("%zu", nh.i18n_format, "bad8 %zu", 1);
refused("dangling percent", nh.i18n_format, "bad9 %");
refused("positional", nh.i18n_format, "bad10 %1$s", "x");
refused("star width given a string", nh.i18n_format, "bad11 %*d", "x", 1);
refused("int and long", nh.i18n_format, "bad12 %d %ld", 1, 2);
refused("_n: %s given a number", nh.i18n_format_n, 8, "bad1 %s", 1);
refused("_n: %n", nh.i18n_format_n, 8, "bad6 %n", 1);
refused("_n: too many arguments", nh.i18n_format_n, 8, "bad5 %s", "a", "b");
-- and it is still usable afterwards
check("valid after refusals", nh.i18n_format("ok %s %d %%", "a", 3),
      "ok a 3 %");
check("valid star, after refusals", nh.i18n_format("ok %*d|", 4, 7),
      "ok    7|");
check("valid none, after refusals", nh.i18n_format("ok"), "ok");
check("valid long, after refusals",
      nh.i18n_format("ok %ld %s %lu", -5, "a", 6), "ok -5 a 6");

-- formatter: translations
check("no conversions", nh.i18n_format("f0 plain text"), "F0 testo");
check("sequential", nh.i18n_format("f1 %s and %s.", "a", "b"), "F1 a e b.");
check("reordered", nh.i18n_format("f2 %s and %s.", "a", "b"),
      "F2 b, then a.");
check("first argument dropped", nh.i18n_format("f3 %s and %s.", "a", "b"),
      "F3 only b.");
check("second argument dropped", nh.i18n_format("f3b %s and %s.", "a", "b"),
      "F3B only a.");
check("sequential, fewer than English", nh.i18n_format("f10 %s %s", "a", "b"),
      "F10 a");
check("argument used twice", nh.i18n_format("f9 %s", "x"), "F9 x/x");
check("left justified", nh.i18n_format("f4 %s", "ab"), "F4 [ab    ]");
check("precision", nh.i18n_format("f4b %s", "abcdef"), "F4B [abc]");
check("positional width and precision", nh.i18n_format("f4c %s", "abcdef"),
      "F4C [      ab]");
check("zero padded int", nh.i18n_format("f5 %d", 42), "F5 00042");
check("int and string reordered", nh.i18n_format("f5b %d %s", 5, "bob"),
      "F5B bob has +5");
check("negative int", nh.i18n_format("f5 %d", -42), "F5 -0042");
check("char", nh.i18n_format("f7 %c", 65), "F7 <A>");
check("hex with flag", nh.i18n_format("f7b %x", 255), "F7B 0xff");
check("percent, no arguments", nh.i18n_format("f6 100%%"), "F6 100% done");
check("percent with argument", nh.i18n_format("f6b %d%%", 7), "F6B 7% done");
check("star width", nh.i18n_format("f8 %*s", 6, "ab"), "F8 [    ab]");
check("star precision", nh.i18n_format("f8b %.*s", 2, "abcdef"), "F8B ab.");
check("empty string argument", nh.i18n_format("f1 %s and %s.", "", ""),
      "F1  e .");

-- formatter: output limit; the result is cut, NUL-terminated, and the
-- length it would have had is returned, like snprintf
do
   local s, need = nh.i18n_format_n(8, "f1 %s and %s.", "aaaa", "bbbb");
   check("truncated", s, "F1 aaaa");
   check("would-be length", need, 15);
   s, need = nh.i18n_format_n(1, "f1 %s and %s.", "aaaa", "bbbb");
   check("size 1", s, "");
   check("size 1 length", need, 15);
   s, need = nh.i18n_format_n(0, "f1 %s and %s.", "aaaa", "bbbb");
   check("size 0 length", need, 15);
   s, need = nh.i18n_format_n(15, "f1 %s and %s.", "aaaa", "bbbb");
   check("one short", s, "F1 aaaa e bbbb");
   s, need = nh.i18n_format_n(16, "f1 %s and %s.", "aaaa", "bbbb");
   check("exact fit", s, "F1 aaaa e bbbb.");
   check("exact fit length", need, 15);
   s, need = nh.i18n_format_n(10, "f6 100%%");
   check("truncated literal", s, "F6 100% d");
   check("truncated literal length", need, 12);
   local long = string.rep("x", 400);
   s, need = nh.i18n_format("f4 %s", long);
   check("long argument", s, "F4 [" .. long .. "]");
end

-- bounded formatter for fixed buffers: a translation that does not fit is
-- replaced by the English format, never cut off in the middle
do
   local s, need = nh.i18n_format_fit(64, "fit1 %s", "xy");
   check("fit, translation fits", s, "FIT1 translation much longer xy");
   check("fit, translation fits, length", need, 31);
   s, need = nh.i18n_format_fit(12, "fit1 %s", "xy");
   check("fit, English instead", s, "fit1 xy");
   check("fit, English instead, length", need, 7);
   s, need = nh.i18n_format_fit(31, "fit1 %s", "xy");
   check("fit, one short", s, "fit1 xy");
   s, need = nh.i18n_format_fit(32, "fit1 %s", "xy");
   check("fit, exact", s, "FIT1 translation much longer xy");
   -- the English does not fit either: plain truncation, like snprintf
   s, need = nh.i18n_format_fit(4, "fit1 %s", "xy");
   check("fit, neither fits", s, "fit");
   check("fit, neither fits, length", need, 7);
   s, need = nh.i18n_format_fit(0, "fit1 %s", "xy");
   check("fit, size 0", need, 7);
   -- no translation, or one that fits, is what i18n_format gives
   s, need = nh.i18n_format_fit(64, "unknown %s %d", "x", 7);
   check("fit, miss", s, "unknown x 7");
   s, need = nh.i18n_format_fit(64, "f1 %s and %s.", "a", "b");
   check("fit, ordinary hit", s, "F1 a e b.");
end

-- formatter: translations that cannot be used leave English in place
check("rejected: type mismatch", nh.i18n_format("r1 %s", "x"), "r1 x");
check("rejected: index out of range", nh.i18n_format("r2 %s", "x"), "r2 x");
check("rejected: extra conversion", nh.i18n_format("r3 %s", "x"), "r3 x");
check("rejected: %n", nh.i18n_format("r4 %s", "x"), "r4 x");
check("rejected: mixed, positional last",
      nh.i18n_format("r5 %s %s", "x", "y"), "r5 x y");
check("rejected: mixed, positional first",
      nh.i18n_format("r5b %s %s", "x", "y"), "r5b x y");
check("rejected: int for string", nh.i18n_format("r6 %d", 3), "r6 3");
check("rejected: star without English star", nh.i18n_format("r7 %s", "x"),
      "r7 x");
check("rejected: positional star", nh.i18n_format("r8 %s", "x"), "r8 x");
check("rejected: conversion where English has none",
      nh.i18n_format("r9 literal"), "r9 literal");
check("rejected: unknown conversion", nh.i18n_format("r10 %s", "x"),
      "r10 x");
check("rejected: dangling percent", nh.i18n_format("r11 %s", "x"), "r11 x");
check("rejected: length modifier differs", nh.i18n_format("r12 %d", 3),
      "r12 3");
check("rejected: index 0", nh.i18n_format("r13 %s", "x"), "r13 x");
check("rejected: skips an index", nh.i18n_format("r14 %d %d", 1, 2),
      "r14 1 2");
-- an English format we cannot read is not a format to the game, so its
-- entry is plain text: gettext returns it, the formatter would not
check("unreadable English", nh.gettext("u1 %f"), "U1 %f");
check("unreadable English, %zu", nh.gettext("u2 %zu"), "U2 %zu");
check("unreadable English, positional", nh.gettext("u3 %1$s"), "U3 %1$s");
-- but a format with conversions and a msgstr that does not fit is dropped,
-- for gettext as for the formatter
check("rejected entry, gettext", nh.gettext("r1 %s"), "r1 %s");
check("rejected entry, gettext, extra", nh.gettext("r3 %s"), "r3 %s");
check("rejected entry, gettext, mixed", nh.gettext("r5 %s %s"), "r5 %s %s");
check("rejected entry, gettext, %n", nh.gettext("r4 %s"), "r4 %s");
check("rejected entry, gettext, int", nh.gettext("pc5 %d"), "pc5 %d");
-- a msgid with no conversion takes any msgstr as plain text
check("rejected for the formatter only", nh.gettext("r9 literal"),
      "R9 %d");

-- plain text with a percent sign
check("literal percent", nh.gettext("100% wool"), "100% lana");
check("literal percent, ctx", nh.gettext("100% wool", "menu"),
      "100% lana (menu)");
check("literal percent, ctx miss", nh.gettext("100% wool", "other"),
      "100% wool");
check("%% in a plain string", nh.gettext("50%% off"), "50%% di sconto");
check("%% through the formatter", nh.i18n_format("50%% off"),
      "50% di sconto");
check("percent in msgstr only, gettext", nh.gettext("pc1"), "PC1 100% sure");
check("conversion in msgstr only, gettext", nh.gettext("pc2"), "PC2 %s");
check("%% msgid, conversion msgstr, gettext", nh.gettext("pc3 100%%"),
      "PC3 %s");
check("format entry, gettext", nh.gettext("pc4 %s"), "PC4 %s!");
check("format entry, formatter", nh.i18n_format("pc4 %s", "x"), "PC4 x!");
-- the formatter must not use a msgstr that is not a valid translation
-- of its msgid, whatever gettext may return for it (no arguments are
-- passed here, so reading one would be a crash or garbage)
check("formatter, no '%' in msgid, '%' in msgstr", nh.i18n_format("pc1"),
      "pc1");
check("formatter, conversion in msgstr only", nh.i18n_format("pc2"), "pc2");
check("formatter, %% msgid, conversion msgstr", nh.i18n_format("pc3 100%%"),
      "pc3 100%");
do
   local s, need = nh.i18n_format_n(3, "pc2");
   check("formatter, truncated, English", s, "pc");
   check("formatter, truncated, English length", need, 3);
end

-- reloading the same language gives the same result; "" unloads
check("reload", nh.language("zz"), "zz");
check("hit after reload", nh.gettext("plain"), "PLAIN");
check("unload", nh.language(""), "");
check("format after unload", nh.i18n_format("f1 %s and %s.", "a", "b"),
      "f1 a and b.");
check("gettext after unload", nh.gettext("plain"), "plain");
check("ngettext after unload", nh.ngettext("one thing", "many things", 2),
      "many things");
-- "en" is the same as none
nh.language("zz");
check("en unloads", nh.language("en"), "");
check("gettext after en", nh.gettext("plain"), "plain");
-- a catalog is UTF-8, and so is the text of the game once it is read;
-- without a catalog it is what it was
nh.utf8_text(false);
nh.language("zz");
check("utf8_text after reading a catalog", nh.utf8_text(not eng_utf8), true);
nh.language("");
check("utf8_text after dropping it", nh.utf8_text(eng_utf8), eng_utf8);

-- a prompt through getlin() with a language set: the answer is untouched
-- (nh.pushkey takes the queued-input path, which echoes the prompt with
-- pline)
nh.language("zz");
nh.pushkey("AbC");
check("getlin with a language", nh.getlin("zz prompt?"), "AbC");
nh.pushkey("AbC");
check("getlin, prompt not in the catalog", nh.getlin("not there?"), "AbC");
nh.language("");

-- a port that cannot display UTF-8 gets the translations in the character
-- set it has, a byte for each character: { UTF-8, then one for each set }
local sets = { "latin1", "cp437", "atarist", "macroman" };
for _, t in ipairs({
   { "plain ASCII", "plain ASCII", "plain ASCII", "plain ASCII",
     "plain ASCII" },
   { "\u{e0}\u{e8}\u{e9}\u{ec}\u{f2}\u{f9}", "\xe0\xe8\xe9\xec\xf2\xf9",
     "\x85\x8a\x82\x8d\x95\x97", "\x85\x8a\x82\x8d\x95\x97",
     "\x88\x8f\x8e\x93\x98\x9d" },
   -- in all the sets, at different places
   { "stra\u{df}e", "stra\xdfe", "stra\xe1e", "stra\x9ee", "stra\xa7e" },
   -- a letter the set lacks loses its accent...
   { "\u{c0} \u{f5} \u{161}", "\xc0 \xf5 s", "A o s", "\xb6 \xb1 s",
     "\xcb \x9b s" },
   -- ...but Italian needs the one of "E`", it is, to tell it from "and"
   { "\u{c8} qui", "\xc8 qui", "E' qui", "E' qui", "\xe9 qui" },
   { "\u{c8}", "\xc8", "E'", "E'", "\xe9" },
   { "CR\u{c8}ME", "CR\xc8ME", "CREME", "CREME", "CR\xe9ME" },
   -- typographic signs; a mark written after its letter; no such letter
   { "\u{201c}\u{153}\u{2019}\u{201d}\u{2014}\u{2026}", "\"oe'\"-...",
     "\"oe'\"-...", "\"oe'\"-...", "\"oe'\"-..." },
   { "perche\u{301}", "perche", "perche", "perche", "perche" },
   { "\u{65e5}\u{672c}!", "??!", "??!", "??!", "??!" },
   -- not UTF-8: left alone
   { "\xe8 \xff\x80", "\xe8 \xff\x80", "\xe8 \xff\x80",
     "\xe8 \xff\x80", "\xe8 \xff\x80" },
}) do
   for i, set in ipairs(sets) do
      local got, s = nh.i18n_charset(set, t[1]);
      check("i18n_charset(" .. set .. ")", got, set);
      check(t[1] .. " in " .. set, s, t[i + 1]);
   end
   local _, s = nh.i18n_charset("utf8", t[1]);
   check(t[1] .. " in utf8", s, t[1]);
end
-- the catalog is converted when it is read, the English is not touched
for i, want in ipairs({ "caff\xe8", "caff\x8a", "caff\x8a",
                        "caff\x8f" }) do
   nh.i18n_charset(sets[i]);
   local _, bad = nh.language("zz");
   check("entries dropped, " .. sets[i], bad, 26);
   check("catalog in " .. sets[i], nh.gettext("coffee"), want);
   -- and from then on a byte is a letter
   check("utf8_text in " .. sets[i], nh.utf8_text(false), false);
   nh.i18n_charset(sets[i], "x"); -- converting leaves it as it was
   check("utf8_text after converting", nh.utf8_text(false), false);
   check("signs in " .. sets[i], nh.gettext("signs"),
         '"A" "B" <c> -- St');
end
nh.i18n_charset(orig_set);

-- leave the game the way we found it
nh.language(orig_lang);
