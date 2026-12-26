-- NetHack 5.0	test_lang_it.lua
-- Copyright (c) Gabriele Brosulo, 2026.
-- NetHack may be freely redistributed.  See license for details.

-- The shipped Italian catalog (dat/lang_it.po, installed with the game)
-- must load without dropping an entry, its grammar section must work, and
-- the names it has must come out in Italian.  The words are the
-- translators' to change: when they do, change the two names below.

if nh.language() == nil then return; end -- built without I18N
if u.role ~= "Valkyrie" then
   error("test_lang_it.lua: the names below are a Valkyrie's; this game"
         .. " has a " .. u.role, 0);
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

local lang, nbad = nh.language("it");
check("language(it)", lang, "it");
check("entries dropped at load", nbad, 0);

-- made before a turn is played: after that, one in a hundred is rustproof
local blessed = obj.new("blessed +2 long sword");
check("doname", blessed:doname(true), "una spada lunga benedetta +2");
check("xname, plural", obj.new("3 uncursed food rations"):xname(true),
      "razioni di cibo");
-- messages with one object argument: the agreement follows the object, and
-- the verb glued on by Tobjnam() is cut
local sword = obj.new("uncursed +0 long sword");
local daggers = obj.new("2 uncursed +0 daggers");
u.giveobj(sword);
u.giveobj(daggers);
local function tob(o, v) return o:namefn("Tobjnam", v, true) end
local function yob(o, v) return o:namefn("Yobjnam2", v, true) end
check("Tobjnam, singular", nh.i18n_format("%s shattered!", tob(sword, "have")),
      "La spada lunga si \u{e8} frantumata!");
check("Tobjnam, plural", nh.i18n_format("%s shattered!", tob(daggers, "have")),
      "I pugnali si sono frantumati!");
check("Yobjnam2", nh.i18n_format("%s less effective.", yob(sword, "seem")),
      "La tua spada lunga sembra meno efficace.");
check("Yobjnam2, plural and count",
      nh.i18n_format("%s less effective.", yob(daggers, "seem")),
      "I tuoi 2 pugnali sembrano meno efficaci.");
check("yname", nh.i18n_format("You snuff out %s.",
                              sword:namefn("yname", nil, true)),
      "Spegni la tua spada lunga.");
check("yname, contracted",
      nh.i18n_format("The grease on %s washes off.",
                     sword:namefn("yname", nil, true)),
      "Il grasso sulla tua spada lunga viene lavato via.");
check("the, contracted",
      nh.i18n_format("A coating wears off %s.",
                     sword:namefn("thesimpleoname", nil, true)),
      "Un rivestimento si stacca dalla spada lunga.");
-- the missiles of a volley: the ordinal agrees and keeps "the", where
-- English has "the 1st spear"; past the last ordinal there is only the name
-- (no arrows here, one in a hundred is made poisoned)
local spear = obj.new("uncursed spear");
local function shot(o, n)
   return nh.an(o:namefn("mshot_xname", nil, false, n));
end
check("volley, first", shot(spear, 1), "la prima lancia");
check("volley, elision", shot(spear, 8), "l'ottava lancia");
check("volley, masculine", shot(obj.new("uncursed elven dagger"), 2),
      "il secondo pugnale elfico");
check("volley, contracted", nh.i18n_format("You are hit by %s.",
                                           shot(spear, 3)),
      "Sei colpita dalla terza lancia.");
check("volley, too long", shot(spear, 11), "una lancia");
check("no volley", nh.an(spear:namefn("mshot_xname")), "una lancia");

-- monsters: the noun with its article, the sex of the monster, a name
-- takes none, what cannot be seen is "qualcosa", and an untranslated kind
-- is English; the verb of the message agrees with the noun
local function mon(sp, opts, key) return nh.monnames(sp, opts)[key]; end
check("monster", mon("newt", nil, "mon_nam"), "il tritone");
check("monster, a", mon("newt", nil, "a_monnam"), "un tritone");
check("monster, female", mon("jackal", { female = true }, "mon_nam"),
      "la sciacalla");
check("pet", mon("kitten", { tame = true }, "y_monnam"), "il tuo gattino");
check("pet, female", mon("little dog", { tame = true, female = true },
                         "y_monnam"), "la tua cagnolina");
check("pet, saddled", mon("pony", { tame = true, saddle = true },
                          "y_monnam"), "il tuo pony sellato");
check("pet with a name", mon("kitten", { tame = true, name = "Tom" },
                             "y_monnam"), "Tom");
check("unseen", mon("newt", { blind = true }, "Monnam"), "Qualcosa");
check("shopkeeper", mon("shopkeeper", { shk = "Izchak" }, "Monnam"),
      "Izchak");
-- every monster has an entry now; what has none stays English, which
-- test_monnames.lua checks with the test language
check("elision", mon("owlbear", nil, "mon_nam"), "l'orsogufo");
check("a, feminine", mon("soldier ant", nil, "a_monnam"),
      "una formica soldato");
local function msg(fmt, sp, opts, key)
   return nh.i18n_format(fmt, mon(sp, opts, key));
end
check("message", msg("%s dies!", "newt", nil, "Monnam"), "Il tritone muore!");
check("message, participle", msg("%s is destroyed!", "gnome lord", nil,
                                 "Monnam"), "Il signore gnomo \u{e8} distrutto!");
check("message, participle, female", msg("%s is frightened.", "jackal",
                                         { female = true }, "Monnam"),
      "La sciacalla \u{e8} spaventata.");
check("message, unseen", msg("%s blinds you!", "newt", { blind = true },
                             "Monnam"), "Qualcosa ti acceca!");
check("message, article kept", msg("You strike %s from behind!", "dwarf",
                                   nil, "mon_nam"),
      "Colpisci il nano alle spalle!");
-- Monnam() capitalizes the article; a preposition in front makes it
-- lower case again before the contraction (di + il = del)
check("message, preposition on a capitalized name",
      nh.i18n_format("%s tentacles suck your brain!",
                     mon("mind flayer", nil, "Monnam") .. "'s"),
      "I tentacoli del divoratore di menti ti succhiano il cervello!");
check("message, a name", msg("%s gets angry!", "kitten",
                             { tame = true, name = "Tom" }, "Monnam"),
      "Tom si arrabbia!");
-- dungeon names: a word of context "dungeon", the English name is the key;
-- one format takes any of them
local function dng(name) return nh.i18n_term("dungeon", name, 1); end
check("dungeon, plural noun", nh.i18n_format(" You are in %s, on level %s.",
                                             dng("The Dungeons of Doom"), "3"),
      " Ti trovi nei Dungeon della Rovina, al livello 3.");
check("dungeon, feminine plural", nh.i18n_format(" You are in %s, on level %s.",
                                                 dng("The Gnomish Mines"), "4"),
      " Ti trovi nelle Miniere degli Gnomi, al livello 4.");
check("dungeon, singular noun", nh.i18n_format(" You are in %s, on level %s.",
                                               dng("Vlad's Tower"), "40"),
      " Ti trovi nella Torre di Vlad, al livello 40.");
check("dungeon, a name", nh.i18n_format(" You are in %s, on level %s.",
                                        dng("Sokoban"), "6"),
      " Ti trovi in Sokoban, al livello 6.");
check("dungeon, branch line", nh.i18n_format("Stairs up to %s, level %d.",
                                             dng("Sokoban"), 6),
      "Scale in salita verso Sokoban, livello 6.");
check("dungeon, branch stairs", nh.i18n_format("%s to %s",
                                               "branch staircase down",
                                               dng("The Gnomish Mines")),
      "branch staircase down verso le Miniere degli Gnomi");
check("dungeon, a plane", nh.i18n_format(
        " You are in the endgame, on the Elemental %s.",
        dng("Plane of Earth")),
      " Sei nella fase finale, sul Piano della Terra.");
-- ^X: the name inside the line is looked up as the dungeon's word; a line
-- the catalog lacks stays English, name included
local mines = " You are in the Gnomish Mines, on level 4.";
local function enl(line)
   return nh.enl_test(line, "the Gnomish Mines", "The Gnomish Mines");
end
check("dungeon, ^X line", enl(mines),
      " Ti trovi nelle Miniere degli Gnomi, al livello 4.");
check("dungeon, ^X line not in the catalog",
      enl(" You dreamt of the Gnomish Mines, on level 4."),
      " You dreamt of the Gnomish Mines, on level 4.");
-- ^X and #conduct: each number of the finished line is %s in the catalog
check("wishes, three numbers",
      nh.enl_test(" You have attempted 5 wishes (2 for artifacts), 1 failed"
                  .. " wish."),
      " Hai espresso 5 desideri (2 per artefatti), 1 fallito.");
-- a name in the line may hold digits and percent signs (a called type)
check("^X line, any name",
      nh.enl_test(" You are chained to 100% lead of 1998.",
                  "100% lead of 1998", ""),
      " Sei legata a 100% lead of 1998.");
-- the names of types: discoveries, #name, a mimic's disguise
for wish, name in pairs({
   ["orcish dagger"] = "pugnale orchesco (pugnale rozzo)",
   ["bag of tricks"] = "borsa dei trucchi (borsa)",
   ruby = "rubino (gemma rossa)",
   ["elven shield"] = "scudo elfico (blu e verde)" }) do
   check("type of " .. wish,
         obj.new(wish):namefn("obj_typename", nil, true), name);
end
-- the shared word "something", which the game passes as an argument, is put
-- in the language: a hero afloat over water looks for things to pick up
nh.parse_config("OPTIONS=number_pad:0");
des.reset_level();
des.level_init({ style = "solidfill", fg = " " });
des.level_flags("mazelevel", "noflip");
des.map([[
.....
..}..
.....
]]);
-- the stairs to another branch go on any square unless they have their own:
-- keep them off the hero's
des.levregion({ region = { 4, 2, 4, 2 }, type = "branch" });
des.teleport_region({ region = { 1, 1, 1, 1 }, dir = "both" });
des.finalize_level();
nh.debug_flags({ mongen = false }); -- nobody else may have the last word
u.clear_inventory();
local ring = obj.new("uncursed ring of levitation");
u.giveobj(ring);
local mark = nh.msgmark();
for _, keys in ipairs({ "P" .. ring:totable().invlet .. "r", "l", "," }) do
   nh.pushkey(keys);
   nh.doturn();
end
nh.keyflush();
local said = nh.msgsince(mark);
check("something, an argument", said[#said],
      "Non riesci nemmeno a vedere il fondo, figuriamoci a raccogliere"
      .. " qualcosa.");
nh.debug_flags({ mongen = true });

-- the number of a name is the one the catalog declares: English takes a
-- word that ends in "ia" for a plural, and these two are singular
for name, line in pairs({
   ["grid bug"] = "Un insetto a griglia appare accanto a te.",
   monkey = "Una scimmia appare accanto a te." }) do
   mark = nh.msgmark();
   nh.pushkey("\7" .. name .. "\n"); -- ^G: create a monster
   nh.doturn();
   nh.keyflush();
   said = nh.msgsince(mark);
   check("a new " .. name, said[2], line);
end

-- what a hallucinating hero sees is all in the language too: the blasts, and
-- the gods whose priests are met
check("a blast", nh.flash_name(1), "dardo di fuoco");
for i = 1, 40 do
   local blast = nh.flash_name(1, true);
   check("hallucination, \"" .. blast .. "\"", blast:find("^blast of "), nil);
   local priest = mon("priest", { priest = true, hallu = true }, "mon_nam");
   check("hallucination, \"" .. priest .. "\"",
         priest:find(" of ") or priest:find(" the "), nil);
end

-- #chronicle is in the language; the same line for the log file, which other
-- programs read, is English (nil in a game that has no log file)
local function event(keys)
   nh.pushkey(keys);
   nh.doturn();
   nh.keyflush();
   local all = nh.chronicle();
   return all[#all];
end
if #nh.chronicle() > 0 then -- none in a game built without it
   check("chronicle, a wish", event("\23newt corpse\n"), -- ^W
         "hai espresso il tuo primo desiderio - \"newt corpse\", e hai avuto"
         .. " \"un cadavere di tritone\"");
end
local function logged(want, ...)
   local got = nh.i18n_format_log(...);
   if got ~= nil then
      check("log file", got, want);
   end
end
local newt = nh.monnames("newt");
check("chronicle, a kill", nh.i18n_format("killed %s", newt.a_monnam),
      "hai ucciso un tritone");
logged("killed a newt", "killed %s", newt.a_monnam);
logged("killed the newt", "killed %s", newt.mon_nam);
for _, name in ipairs({ "yeti", "gnome", "homunculus" }) do -- uno, lo, un, l'
   local mon = nh.monnames(name);
   logged("killed a " .. name, "killed %s", mon.a_monnam);
   logged("killed the " .. name, "killed %s", mon.mon_nam);
end
logged("entered The Gnomish Mines", "entered %s", dng("The Gnomish Mines"));
logged("lost experience level 3", "lost experience level %d", 3);
logged("killed Fido", "killed %s", "Fido"); -- a name is left as it is
-- the English told for a name is not meant for a word that reads the same: a
-- kitten called "gattino" is a kitten all the same
local kitten = nh.monnames("kitten").pmname;
logged("murdered " .. kitten .. ", her faithful kitten",
       "murdered %s, %s faithful %s", { kitten, kitten }, "her", kitten);
nh.language("");
check("dungeon, English", dng("The Gnomish Mines"), "The Gnomish Mines");
check("dungeon, ^X line in English", enl(mines), mines);
check("English again", blessed:doname(true), "a blessed +2 long sword");
nh.i18n_charset(orig_set);
nh.language(orig_lang);
nh.parse_config("OPTIONS=" .. (orig_iu == "true" and "" or "!")
                .. "implicit_uncursed," .. (orig_ww == "true" and "" or "!")
                .. "wizweight");
