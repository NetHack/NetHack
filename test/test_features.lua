-- NetHack 5.0	test_features.lua
-- Copyright (c) Gabriele Brosulo, 2026.
-- NetHack may be freely redistributed.  See license for details.

-- Test the names of dungeon features: cmap_name() for each map symbol, the
-- feature words of dfeature_at() and the farlook of a map location.  With a
-- language that has a grammar section each is a word of context "feature",
-- registered like a noun phrase so that an(), the() and the directives of a
-- format work on it; a word with no entry stays English, whole.
--
-- golden: the explanation of each symbol, taken from include/defsym.h, and
-- what the game says with no language and with a catalog that knows no
-- features.  test/lang_zf.po has the Italian rules and words (see
-- test/README.md).

local orig_lang = nh.language();
local orig_set = nh.i18n_charset();
nh.i18n_charset("utf8"); -- also where the port has another set

local function check(what, got, want)
   if got ~= want then
      error(what .. ": got \"" .. tostring(got) .. "\", wanted \""
            .. tostring(want) .. "\"", 2);
   end
end

-- { English explanation, Italian word in lang_zf.po (the same if it has
-- none) } for the symbols S_stone (0) to S_water (48)
local features = {
 { "stone", "roccia" },  -- 0 S_stone
 { "wall", "muro" },  -- 1 S_vwall
 { "wall", "muro" },  -- 2 S_hwall
 { "wall", "muro" },  -- 3 S_tlcorn
 { "wall", "muro" },  -- 4 S_trcorn
 { "wall", "muro" },  -- 5 S_blcorn
 { "wall", "muro" },  -- 6 S_brcorn
 { "wall", "muro" },  -- 7 S_crwall
 { "wall", "muro" },  -- 8 S_tuwall
 { "wall", "muro" },  -- 9 S_tdwall
 { "wall", "muro" },  -- 10 S_tlwall
 { "wall", "muro" },  -- 11 S_trwall
 { "doorway", "varco" },  -- 12 S_ndoor
 { "open door", "porta aperta" },  -- 13 S_vodoor
 { "open door", "porta aperta" },  -- 14 S_hodoor
 { "closed door", "porta chiusa" },  -- 15 S_vcdoor
 { "closed door", "porta chiusa" },  -- 16 S_hcdoor
 { "iron bars", "sbarre di ferro" },  -- 17 S_bars
 { "tree", "albero" },  -- 18 S_tree
 { "floor of a room", "pavimento della stanza" },  -- 19 S_room
 { "dark part of a room", "parte buia di una stanza" },  -- 20 S_darkroom
 { "engraving", "incisione" },  -- 21 S_engroom
 { "corridor", "corridoio" },  -- 22 S_corr
 { "lit corridor", "corridoio illuminato" },  -- 23 S_litcorr
 { "engraving", "incisione" },  -- 24 S_engrcorr
 { "staircase up", "scala che sale" },  -- 25 S_upstair
 { "staircase down", "scala che scende" },  -- 26 S_dnstair
 { "ladder up", "scala a pioli che sale" },  -- 27 S_upladder
 { "ladder down", "scala a pioli che scende" },  -- 28 S_dnladder
 { "branch staircase up", "scala che sale verso un'altra diramazione" },  -- 29 S_brupstair
 { "branch staircase down", "scala che scende verso un'altra diramazione" },  -- 30 S_brdnstair
 { "branch ladder up", "branch ladder up" },  -- 31 S_brupladder
 { "branch ladder down", "branch ladder down" },  -- 32 S_brdnladder
 { "altar", "altare" },  -- 33 S_altar
 { "grave", "tomba" },  -- 34 S_grave
 { "opulent throne", "trono opulento" },  -- 35 S_throne
 { "sink", "lavello" },  -- 36 S_sink
 { "fountain", "fontana" },  -- 37 S_fountain
 { "water", "acqua" },  -- 38 S_pool
 { "ice", "ghiaccio" },  -- 39 S_ice
 { "molten lava", "lava fusa" },  -- 40 S_lava
 { "wall of lava", "muro di lava" },  -- 41 S_lavawall
 { "lowered drawbridge", "ponte levatoio abbassato" },  -- 42 S_vodbridge
 { "lowered drawbridge", "ponte levatoio abbassato" },  -- 43 S_hodbridge
 { "raised drawbridge", "ponte levatoio alzato" },  -- 44 S_vcdbridge
 { "raised drawbridge", "ponte levatoio alzato" },  -- 45 S_hcdbridge
 { "air", "aria" },  -- 46 S_air
 { "cloud", "nuvola" },  -- 47 S_cloud
 { "water", "acqua" },  -- 48 S_water
};

local function english(what)
   local got = nh.features();
   for i, f in ipairs(features) do
      check(what .. " cmap_name " .. (i - 1), got[i], f[1]);
   end
end

nh.language("");
english("no language");
if nh.language() == nil then return; end -- built without I18N
check("language(zz)", nh.language("zz"), "zz");
english("zz");

check("language(zf)", nh.language("zf"), "zf");
local got = nh.features();
for i, f in ipairs(features) do
   check("cmap_name " .. (i - 1), got[i], f[2]);
end
check("registered English feature", nh.i18n_english(got[34]), "altar");
check("an(), masculine", nh.an(got[34]), "un altare");
check("an(), feminine", nh.an(got[38]), "una fontana");
check("format, plural as it stands",
      nh.i18n_format("The %s corrode away.", got[18]),
      "Le sbarre di ferro si corrodono.");
check("format, the feminine",
      nh.i18n_format("The %s corrode away.", got[38]),
      "La fontana si corrode.");
check("format, the feature",
      nh.i18n_format("You sit on the %s.", got[34]), "Ti siedi sull'altare.");
check("format, an feature",
      nh.i18n_format("There is %s here.", nh.an(got[38])),
      "Qui c'\u{e8} una fontana.");

-- the feature under the hero, as dfeature_at() and dfeature_name() give it
nh.language("");
des.reset_level();
des.level_flags("noflip");
des.level_init({ style = "solidfill", fg = ".", lit = true });
des.teleport_region({ region = { 10, 5, 10, 5 }, region_islev = true,
                      dir = "both" });
des.finalize_level();

-- { what to put under the hero, English, Italian }; an altar's god is the
-- hero's, so %G stands for the name the English gives
local spots = {
   { function() des.terrain(u.ux, u.uy, "{"); end, "fountain", "fontana" },
   { function() des.terrain(u.ux, u.uy, "\\"); end, "opulent throne",
     "trono opulento" },
   { function() des.terrain(u.ux, u.uy, "K"); end, "sink", "lavello" },
   { function() des.terrain(u.ux, u.uy, "T"); end, "tree", "albero" },
   { function() des.terrain(u.ux, u.uy, "F"); end, "set of iron bars",
     "inferriata" },
   { function() des.terrain(u.ux, u.uy, "P"); end, "pool of water",
     "pozza d'acqua" },
   { function() des.terrain(u.ux, u.uy, "L"); end, "molten lava", "lava fusa" },
   { function() des.terrain(u.ux, u.uy, "I"); end, "solid ice",
     "ghiaccio solido" },
   { function() des.door("nodoor", u.ux, u.uy); end, "doorway", "varco" },
   { function() des.door("broken", u.ux, u.uy); end, "broken door",
     "porta rotta" },
   { function() des.door("closed", u.ux, u.uy); end, "closed door",
     "porta chiusa" },
   { function() des.altar({ x = u.ux, y = u.uy, align = "law",
                            type = "shrine" }); end,
     "altar to %G (lawful)", "altare di %G (legale)" },
   { function() des.altar({ x = u.ux, y = u.uy, align = "chaos",
                            type = "altar" }); end,
     "altar to %G (chaotic)", "altare di %G (caotico)" },
};
for _, s in ipairs(spots) do
   nh.language("");
   s[1]();
   local en, loc = nh.dfeature();
   local god = tostring(en):match("^altar to (.+) %(") or "";
   local want_en = s[2]:gsub("%%G", god);
   local want_it = s[3]:gsub("%%G", god);
   check("dfeature, English: " .. s[2], en, want_en);
   check("dfeature, no language: " .. s[2], loc, want_en);
   nh.language("zz");
   en, loc = nh.dfeature();
   check("dfeature, no feature words: " .. s[2], loc, want_en);
   nh.language("zf");
   en, loc = nh.dfeature();
   check("dfeature, English with a language: " .. s[2], en, want_en);
   check("dfeature, Italian: " .. s[2], loc, want_it);
end
-- the phrase carries the gender of its first word
nh.language("");
des.altar({ x = u.ux, y = u.uy, align = "law", type = "shrine" });
local lawgod = tostring(nh.dfeature()):match("^altar to (.+) %(") or "";
nh.language("zf");
local _, loc = nh.dfeature();
check("an() on a phrase, masculine", nh.an(loc),
      "un altare di " .. lawgod .. " (legale)");
check("format, a phrase",
      nh.i18n_format("There is %s here.", nh.an(loc)),
      "Qui c'\u{e8} un altare di " .. lawgod .. " (legale).");
-- stairs last: a stairway stays under the hero
des.stair("down", u.ux, u.uy);
nh.language("");
local en;
en, loc = nh.dfeature();
check("dfeature, English: stairs", en, "staircase down");
nh.language("zf");
en, loc = nh.dfeature();
check("dfeature, English with a language: stairs", en, "staircase down");
check("dfeature, Italian: stairs", loc, "scala che scende");
check("an() on a phrase, feminine", nh.an(loc), "una scala che scende");

nh.language("");
english("no language, after");
nh.i18n_charset(orig_set);
nh.language(orig_lang);
