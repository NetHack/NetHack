-- NetHack 5.0	test_grammar.lua
-- Copyright (c) Gabriele Brosulo, 2026.
-- NetHack may be freely redistributed.  See license for details.

-- Test the grammar layer: object names in a language, and the grammar
-- directives of translations: selectors %{1:o|a|i|e} and operators
-- %{the}s, the grammar entries they read, and the registry of noun phrases
-- they recognize arguments by.  test/lang_zi.po has Italian rules, a few
-- names and the messages; test/README.md says to copy it.  Part of the
-- noun phrases below are registered by hand with nh.i18n_note(), the rest
-- are the real output of xname() and doname().

if nh.language() == nil then return; end -- built without I18N
if u.role ~= "Valkyrie" then
   error("test_grammar.lua: the names and the hero's forms below are a"
         .. " Valkyrie's; this game has a " .. u.role, 0);
end
local orig_iu = nh.get_config("implicit_uncursed");
local orig_ww = nh.get_config("wizweight");
nh.parse_config("OPTIONS=implicit_uncursed,!wizweight");
local orig_lang = nh.language();
local orig_set = nh.i18n_charset();
nh.i18n_charset("utf8"); -- also where the port has another set

local function check(what, got, want)
   if got ~= want then
      error(what .. ": got \"" .. tostring(got) .. "\", wanted \""
            .. tostring(want) .. "\"", 2);
   end
end

nh.language("");
-- no language: the registry remembers nothing and directives do nothing
nh.i18n_note("spada lunga", 1, 0, 0);
check("format, no language", nh.i18n_format("The %s %s feebly.", "x", "y"),
      "The x y feebly.");

local lang, nbad = nh.language("zi");
check("language(zi)", lang, "zi");
check("entries dropped at load", nbad, 14);

-- object names; identified, so nothing depends on random appearances
local function names(wish, want_doname, want_xname)
   local o = obj.new(wish);
   check("zi doname " .. wish, o:doname(true), want_doname);
   if want_xname then
      check("zi xname " .. wish, o:xname(true), want_xname);
   end
   return o;
end

names("blessed +2 long sword", "una spada lunga benedetta +2", "spada lunga");
names("uncursed +0 small shield", "uno scudo piccolo non maledetto +0");
names("uncursed +1 leather armor", "un'armatura di cuoio non maledetta +1");
names("3 uncursed food rations", "3 razioni di cibo non maledette",
      "razioni di cibo");
names("uncursed +0 leather gloves",
      "un paio di guanti di cuoio non maledetto +0");
names("cursed -1 dagger", "un pugnale maledetto -1");
names("12 uncursed +0 daggers", "12 pugnali +0", "pugnali");
names("uncursed very rusty +0 long sword",
      "una spada lunga molto arrugginita +0");
names("uncursed clove of garlic", "uno spicchio d'aglio non maledetto");
names("2 uncursed sprigs of wolfsbane", "2 rametti di aconito non maledetti");
names("uncursed +0 dagger named Pungolo", "un pugnale +0 chiamato Pungolo",
      "pugnale chiamato Pungolo");
-- a phrase is wholly translated or wholly English: no noun, no template,
-- or a noun with a gender the catalog does not declare
names("uncursed stethoscope", "an uncursed stethoscope", "stethoscope");
names("uncursed greased +0 long sword", "a greased +0 long sword");
names("uncursed +0 elven dagger", "a +0 elven dagger", "elven dagger");

-- an() on a remembered phrase uses the language's article
check("an, m", nh.an(obj.new("small shield"):xname(true)),
      "uno scudo piccolo");
check("an, f elided", nh.an(obj.new("leather armor"):xname(true)),
      "un'armatura di cuoio");
check("an, plural", nh.an(obj.new("3 food rations"):xname(true)),
      "razioni di cibo");
-- and the English article on anything else
check("an, unknown", nh.an("gizmo"), "a gizmo");

local M, F = 0, 1;  -- indexes into the genders, "m f"
-- a phrase of the language: text, gender, number, bytes of its own article
local function noun(text, gender, number, artlen)
   nh.i18n_note(text, gender, number, artlen or 0);
   return text;
end
local sword = noun("spada lunga", F, 0);
local shield = noun("scudo piccolo", M, 0);
local armor = noun("armatura di cuoio", F, 0);
local cloves = noun("spicchi d'aglio", M, 1);
local rations = noun("razioni di cibo", F, 1);
local gloves = noun("paio di guanti di cuoio", M, 0);

-- operators and selectors on phrases the game produced; the strings reach
-- the formatter as Lua copies, so they are recognized by their text
check("^the, f", nh.i18n_format("The %s %s feebly.", sword, "quivers"),
      "La spada lunga vibra debolmente.");
check("^the, impure", nh.i18n_format("The %s %s feebly.", shield, "quivers"),
      "Lo scudo piccolo vibra debolmente.");
check("^the, elided", nh.i18n_format("The %s %s feebly.", armor, "quivers"),
      "L'armatura di cuoio vibra debolmente.");
check("^the, plural impure",
      nh.i18n_format("The %s %s feebly.", cloves, "quiver"),
      "Gli spicchi d'aglio vibrano debolmente.");
check("^the, plural f",
      nh.i18n_format("The %s %s feebly.", rations, "quiver"),
      "Le razioni di cibo vibrano debolmente.");
check("^your", nh.i18n_format("Your %s is trapped!", gloves),
      "Il tuo paio di guanti di cuoio \u{e8} intrappolato!");
check("^your, f", nh.i18n_format("Your %s is trapped!", sword),
      "La tua spada lunga \u{e8} intrappolata!");
check("the:di", nh.i18n_format("zg1 %s", shield), "dello scudo piccolo");
check("the:di, elided", nh.i18n_format("zg1 %s", armor),
      "dell'armatura di cuoio");
check("the:di, plural", nh.i18n_format("zg1 %s", cloves),
      "degli spicchi d'aglio");
-- the phrase's own article, 4 bytes ("uno "), contracted or removed
local adoc = noun("uno scudo piccolo non maledetto +0", M, 0, 4);
check(":di, own article", nh.i18n_format("zg2 %s", adoc),
      "di uno scudo piccolo non maledetto +0");
check("-, article removed", nh.i18n_format("zg3 %s", adoc),
      "scudo piccolo non maledetto +0");
check("a:con", nh.i18n_format("zg4 %s", armor), "con un'armatura di cuoio");
check("this", nh.i18n_format("zg5 %s", rations), "queste razioni di cibo");
check("two nouns, reordered", nh.i18n_format("zg6 %s and %s", sword, armor),
      "all'armatura di cuoio, sulla spada lunga");
-- a phrase is found by its beginning too, up to a word boundary, so what
-- is glued after it (a verb, 's) does not hide it, and is dropped; the
-- first letter may have been capitalized in place
check("recognized by prefix, glued word",
      nh.i18n_format("The %s %s feebly.", sword .. " quivers", "x"),
      "La spada lunga vibra debolmente.");
check("recognized with a capital first letter",
      nh.i18n_format("zg1 %s", "Scudo piccolo"), "dello Scudo piccolo");
-- a selector by gender only
check("gender selector", nh.i18n_format("zg8 %s", gloves), "m o");
check("gender selector, plural", nh.i18n_format("zg8 %s", rations), "f e");
-- the hero, a Valkyrie, is female
check("hero selector", nh.i18n_format("zg7 %s", "x"), "x stanca");
-- what nobody registered is left alone, and agrees as masculine singular
check("unknown noun", nh.i18n_format("The %s %s feebly.", "gizmo", "x"),
      "Gizmo vibra debolmente.");
check("unknown noun, contraction", nh.i18n_format("zg1 %s", "gizmo"),
      "di gizmo");
-- the registry is a ring: after 32 newer phrases the oldest is forgotten
for i = 1, 32 do
   noun("cosa" .. i, M, 0);
end
check("forgotten noun", nh.i18n_format("zg1 %s", sword), "di spada lunga");
check("remembered noun", nh.i18n_format("zg1 %s", "cosa32"), "del cosa32");

-- refused entries fall back to English
check("bad forms", nh.i18n_format("zb1 %s", sword), "zb1 spada lunga");
check("bad kind", nh.i18n_format("zb2 %s", sword), "zb2 spada lunga");
check("bad selector arg", nh.i18n_format("zb3 %d", 7), "zb3 7");
check("bad operator arg", nh.i18n_format("zb4 %d", 7), "zb4 7");
check("bad argument number", nh.i18n_format("zb5 %s", sword),
      "zb5 spada lunga");
check("unterminated", nh.i18n_format("zb6 %s", sword), "zb6 spada lunga");
check("upper case kind", nh.i18n_format("zb7 %s", sword), "zb7 spada lunga");
check("width on an operator", nh.i18n_format("zb8 %s", sword),
      "zb8 spada lunga");

-- in plain text, directives are text; in plural entries every form counts
check("plain text with directives", nh.gettext("zp1 plain"),
      "zp1 %{the}s and %{1:o|a|i|e}");
check("plural with directives, 1", nh.ngettext("zq1 %s", "zq1s %s", 1),
      "ZQ1 %{1:o|a|i|e}");
check("plural with directives, 2", nh.ngettext("zq1 %s", "zq1s %s", 2),
      "ZQ1S %{the}1$s");
check("bad selector in a later form", nh.ngettext("zq2 %s", "zq2s %s", 1),
      "zq2 %s");
check("bad kind in a later form", nh.ngettext("zq3 %s", "zq3s %s", 1),
      "zq3 %s");

-- the hero selector in plain messages; the test game is a female hero
check("hero, plain, female", nh.gettext("ze1 You are tired."),
      "ze1 Sei stanca.");
check("hero, four forms, female", nh.gettext("ze2 Welcome, hero"),
      "ze2 Benvenuta, eroe.");
check("hero, two selectors, % stays", nh.gettext("ze3 100% wool"),
      "ze3 100% sicura, lei");
check("hero, other directives stay", nh.gettext("ze4 plain"),
      "ze4 %{1:o|a|i|e} %{the}s a");
check("hero, ctx", nh.gettext("ze11 Done", "menu"), "ze11 Fatta");
check("hero, plain text", nh.gettext("ze6 plain"), "ze6 testo");
check("hero, bad entries are dropped, open", nh.gettext("ze7 open"),
      "ze7 open");
check("hero, bad entries are dropped, one form", nh.gettext("ze8 one form"),
      "ze8 one form");
check("hero, bad entries are dropped, three forms",
      nh.gettext("ze9 three forms"), "ze9 three forms");
check("hero, bad entries are dropped, nested", nh.gettext("ze10 nested"),
      "ze10 nested");
-- a plain message goes through the formatter too, and must agree
check("hero, plain, through the formatter", nh.i18n_format("ze1 You are tired."),
      "ze1 Sei stanca.");
check("hero, format entry", nh.i18n_format("ze5 %s", "x"), "ze5 x stanca");
do
   local s, need = nh.i18n_format_fit(8, "ze1 You are tired.");
   check("hero, fit, English when too long", s, "ze1 You");
   check("hero, fit, length", need, 18);
end
-- the same for a male hero (test hook; the game is restored after)
nh.i18n_female(false);
check("hero, plain, male", nh.gettext("ze1 You are tired."),
      "ze1 Sei stanco.");
check("hero, four forms, male", nh.gettext("ze2 Welcome, hero"),
      "ze2 Benvenuto, eroe.");
check("hero, two selectors, male", nh.gettext("ze3 100% wool"),
      "ze3 100% sicuro, lui");
check("hero, ctx, male", nh.gettext("ze11 Done", "menu"), "ze11 Fatto");
check("hero, through the formatter, male",
      nh.i18n_format("ze1 You are tired."), "ze1 Sei stanco.");
check("hero, format entry, male", nh.i18n_format("ze5 %s", "x"),
      "ze5 x stanco");
check("hero, selector in a format, male", nh.i18n_format("zg7 %s", "x"),
      "x stanco");
nh.i18n_female(true);
check("hero, female again", nh.gettext("ze1 You are tired."),
      "ze1 Sei stanca.");

-- no language: back to English, byte for byte
nh.language("");
check("format, no language, after", nh.i18n_format("zg1 %s", "x"), "zg1 x");

nh.i18n_charset(orig_set);
nh.language(orig_lang);
nh.parse_config("OPTIONS=" .. (orig_iu == "true" and "" or "!")
                .. "implicit_uncursed," .. (orig_ww == "true" and "" or "!")
                .. "wizweight");
