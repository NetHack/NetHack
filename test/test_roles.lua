-- NetHack 5.0	test_roles.lua
-- Copyright (c) Gabriele Brosulo, 2026.
-- NetHack may be freely redistributed.  See license for details.

-- Test the words of the role tables as they are shown (roles, races,
-- genders, alignments, rank titles, greetings) and the sentences built
-- from them: the role selection header and prompt, the welcome message,
-- the status line title and the farewell at the end of the game.
-- golden: with no language each says what the game said before any
-- language code touched it, byte for byte; with test/lang_zr.po (a frozen
-- copy of the Italian batch, see test/README.md) each gives the language's
-- words and sentences, and an entry that is not well formed leaves the
-- English word.  The expected text is that of a neutral human Valkyrie
-- (role:Valkyrie, race:human, align:neutral), called "wizard" as wizard
-- mode names the hero; with another the test stops at once and says so.
-- Indexes are those of the C tables: roles Arc 0, Bar 1, Cav 2, Hea 3,
-- Kni 4, Mon 5, Pri 6, Rog 7, Ran 8, Sam 9, Tou 10, Val 11, Wiz 12; races
-- human 0, elf 1, dwarf 2, gnome 3, orc 4; genders male 0, female 1;
-- aligns lawful 0, neutral 1, chaotic 2.

local orig_lang = nh.language();
local DIED, ASCENDED = 0, 15;

local function check(what, got, want)
   if got ~= want then
      error(what .. ": got \"" .. tostring(got) .. "\", wanted \""
            .. tostring(want) .. "\"", 2);
   end
end

local W = nh.rolewords;
local function title(val) local _, s = nh.status_field("title", val); return s; end

local function english(tag)
   check(tag .. ": role", W("role", 0, false), "Archeologist");
   check(tag .. ": role, female name", W("role", 2, true), "Cavewoman");
   check(tag .. ": role, no female name", W("role", 0, true), "Archeologist");
   check(tag .. ": priestess", W("role", 6, true), "Priestess");
   check(tag .. ": race noun", W("race", 1, 0, false), "elf");
   check(tag .. ": race adjective", W("race", 1, 1, false), "elven");
   check(tag .. ": race collective", W("race", 4, 2, false), "orcdom");
   check(tag .. ": gender", W("gender", 1), "female");
   check(tag .. ": alignment", W("align", 2), "chaotic");
   check(tag .. ": rank", W("rank", 11, 1, true), "Stripling");
   check(tag .. ": rank, female name", W("rank", 1, 1, true), "Plunderess");
   check(tag .. ": rank, male", W("rank", 1, 1, false), "Plunderer");
   check(tag .. ": rank, level 30", W("rank", 6, 30, true),
         "High Priestess");
   check(tag .. ": hero's role", W("urole", true), "Valkyrie");
   check(tag .. ": hero's race", W("urace", 1, true), "human");
   check(tag .. ": header, nothing", nh.plsel("header", "wizard", -1, -1, -1, -1),
         "<role> <race> <gender> <alignment>");
   check(tag .. ": header, all", nh.plsel("header", "wizard", 11, 0, 1, 1),
         "wizard the neutral female human Valkyrie");
   check(tag .. ": header, some", nh.plsel("header", "wizard", 2, -1, 1, -1),
         "Cavewoman <race> female <alignment>");
   check(tag .. ": header, no name", nh.plsel("header", "", 11, 0, 1, 1),
         "Valkyrie human female neutral");
   check(tag .. ": prompt, nothing", nh.plsel("prompt", -1, -1, -1, -1),
         "Shall I pick character's race, role, gender and alignment "
         .. "for you? [ynaq] ");
   check(tag .. ": prompt, role and race", nh.plsel("prompt", 2, 1, -1, 0),
         "Shall I pick your Caveman/Cavewoman's race and gender for you? "
         .. "[ynaq] ");
   check(tag .. ": prompt, race", nh.plsel("prompt", -1, 0, -1, -1),
         "Shall I pick your human's role, gender and alignment for you? "
         .. "[ynaq] ");
   check(tag .. ": prompt, female role", nh.plsel("prompt", 11, -1, 1, 1),
         "Shall I pick your neutral Valkyrie's race for you? [ynaq] ");
   check(tag .. ": welcome", nh.welcome_text(true),
         "Velkommen wizard, welcome to NetHack!  You are a neutral human "
         .. "Valkyrie.");
   check(tag .. ": welcome back", nh.welcome_text(false),
         "Velkommen wizard, the human Valkyrie, welcome back to NetHack!");
   check(tag .. ": goodbye", nh.goodbye_text(DIED),
         "Farvel wizard the Valkyrie...");
   check(tag .. ": goodbye, ascended", nh.goodbye_text(ASCENDED),
         "Farvel wizard the Demigoddess...");
   check(tag .. ": title", title("wizard the Stripling" .. string.rep(" ", 10)),
         "wizard the Stripling" .. string.rep(" ", 10));
end

-- the expected text names the hero: stop at once with another
nh.language("");
local HERO = "Velkommen wizard, welcome to NetHack!  You are a neutral human "
   .. "Valkyrie.";
if nh.welcome_text(true) ~= HERO then
   nh.language(orig_lang);
   error("needs a neutral human Valkyrie in wizard mode: " .. HERO);
end
english("no language");

if nh.language() == nil then return; end -- built without I18N
local lang, nbad = nh.language("zr");
check("language", lang, "zr");
-- every BAD entry is a valid catalog entry that the game refuses when used
check("entries dropped at load", nbad, 0);
local orig_female = nh.i18n_female(true);

-- the words
check("role", W("role", 0, false), "Archeologo");
check("role, female", W("role", 0, true), "Archeologa");
check("role, Caveman", W("role", 2, false), "Cavernicolo");
check("role, Cavewoman", W("role", 2, true), "Cavernicola");
check("role, one form for both sexes", W("role", 8, true), "Ranger");
check("role, Priestess", W("role", 6, true), "Sacerdotessa");
check("role, no gender tag stays English", W("role", 5, false), "Monk");
check("race noun", W("race", 1, 0, false), "elfo");
check("race noun, female", W("race", 1, 0, true), "elfa");
check("race adjective", W("race", 1, 1, false), "elfo");
check("race collective", W("race", 4, 2, false), "stirpe orchesca");
check("race adjective, three forms stays English", W("race", 2, 1, false),
      "dwarven");
check("gender", W("gender", 1), "femminile");
check("alignment", W("align", 2), "caotico");
check("alignment, lawful", W("align", 0), "legale");
check("rank", W("rank", 11, 1, true), "Recluta");
check("rank, level 30", W("rank", 6, 30, true), "Somma Sacerdotessa");
check("rank, female key", W("rank", 1, 1, true), "Predatrice");
check("rank, male key", W("rank", 1, 1, false), "Predatore");
check("rank, female form of a male key", W("rank", 0, 1, true), "Scavatrice");
check("rank, Japanese", W("rank", 9, 1, false), "Hatamoto");
check("rank, bad second form stays English", W("rank", 5, 1, false),
      "Candidate");
check("hero's role", W("urole", true), "Valchiria");
check("hero's race", W("urace", 1, true), "umano");
-- a role is a noun phrase: the article and agreement work on it
local attrs = "%s the %s's attributes:";
check("article", nh.i18n_format(attrs, "x", W("role", 11, true)),
      "Attributi di x, la Valchiria:");
check("article, male", nh.i18n_format(attrs, "x", W("role", 12, false)),
      "Attributi di x, il Mago:");
check("article, elision", nh.i18n_format(attrs, "x", W("role", 0, false)),
      "Attributi di x, l'Archeologo:");

-- the role selection screens
check("header, nothing", nh.plsel("header", "wizard", -1, -1, -1, -1),
      "<ruolo> <razza> <genere> <allineamento>");
check("header, all", nh.plsel("header", "wizard", 11, 0, 1, 1),
      "wizard, Valchiria umana neutrale");
check("header, all, male", nh.plsel("header", "wizard", 12, 1, 0, 2),
      "wizard, Mago elfo caotico");
check("header, all, female", nh.plsel("header", "wizard", 12, 1, 1, 2),
      "wizard, Maga elfa caotica");
check("header, some", nh.plsel("header", "wizard", 2, -1, 1, -1),
      "Cavernicola <razza> femminile <allineamento>");
check("header, no name", nh.plsel("header", "", 11, 0, 1, 1),
      "Valchiria umana femminile neutrale");
check("prompt, nothing", nh.plsel("prompt", -1, -1, -1, -1),
      "Scelgo io razza, ruolo, genere e allineamento per te? [ynaq] ");
check("prompt, role and race", nh.plsel("prompt", 2, 1, -1, 0),
      "Scelgo io razza e genere per il tuo Cavernicolo? [ynaq] ");
check("prompt, race", nh.plsel("prompt", -1, 0, -1, -1),
      "Scelgo io ruolo, genere e allineamento per il tuo umano? [ynaq] ");
check("prompt, female role", nh.plsel("prompt", 11, -1, 1, 1),
      "Scelgo io razza per la tua Valchiria neutrale? [ynaq] ");

-- the welcome message, the farewell and the status title
check("welcome", nh.welcome_text(true),
      "Velkommen wizard, benvenuta in NetHack!  Sei una Valchiria umana "
      .. "neutrale.");
check("welcome back", nh.welcome_text(false),
      "Velkommen wizard, la Valchiria umana, bentornata in NetHack!");
check("goodbye", nh.goodbye_text(DIED), "Farvel wizard, la Valchiria...");
check("goodbye, ascended", nh.goodbye_text(ASCENDED),
      "Farvel wizard, la Semidea...");
local pad = string.rep(" ", 30 - 17);
check("title", title("wizard the Stripling" .. string.rep(" ", 10)),
      "wizard la Recluta" .. pad);
check("title, a long name is cut to fit 30 columns",
      title("abcdefghijklmnopqrstuvwxyzabcd the Stripling"),
      "abcdefghijklmnopqrs la Recluta");
check("title, not what it should be", title("somebody else"),
      "somebody else");
check("title, empty", title(""), "");
nh.i18n_female(orig_female);

nh.language("");
english("no language, after");

nh.language(orig_lang);
