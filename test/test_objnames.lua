-- NetHack 5.0	test_objnames.lua
-- Copyright (c) Gabriele Brosulo, 2026.
-- NetHack may be freely redistributed.  See license for details.

-- Pin the names of the objects that carry a monster or a name the player
-- gave: corpses, eggs, tins, statues, figurines, globs, and types the
-- player called.  Part 1 checks English, with no language: recorded on the
-- game as it was before the language code reached these names (golden
-- tables below, one row for each wish: its views in the order of `views`).
-- Part 2 checks the same names in Italian with test/lang_zo.po, a frozen
-- copy of what the Italian catalog says; the words are the translators' to
-- change, and when they do the second table is what to change.
-- Part 3 checks the names of types, which have no object: both languages.
-- The views of a wish are o:doname(), o:xname(), and the same two as if
-- everything were known (o:doname(true), o:xname(true)); a corpse adds
-- cxname() and corpse_xname() with each of its four flags alone.  A "called"
-- case names the type first (the player's #name), looks only at what the
-- hero sees, since what an unidentified appearance is changes from game to
-- game.
-- A priest sees curse status and a blind hero does not see the names, so
-- with either the test stops and says why.  It turns implicit_uncursed on
-- and wizweight and wizmgender off, and back, and gives each called type
-- back the name it had.

local orig_lang = nh.language();

local function check(what, got, want)
   if got ~= want then
      error(what .. ": got \"" .. tostring(got) .. "\", wanted \""
            .. tostring(want) .. "\"", 2);
   end
end

local function view(o, v)
   if v == "doname" then return o:doname() end
   if v == "xname" then return o:xname() end
   if v == "doname!" then return o:doname(true) end
   if v == "xname!" then return o:xname(true) end
   return o:namefn(v)
end
-- the player calls the type of a "called" case; dknown so it shows
local function prepare(w, kind, idx)
   local o = obj.new(w);
   local had;
   if kind == "u" then
      had = o:class().uname;
      o:setknown({ dknown = true, uname = "foo" });
   end
   return o, had;
end
local function forget(o, kind, had)
   if kind == "u" then o:setknown({ uname = had or false }); end
end

local views = {
   o = { "doname", "xname", "doname!", "xname!" },
   c = { "doname", "xname", "doname!", "xname!", "cxname",
         "corpse_xname_singular", "corpse_xname_no_pfx",
         "corpse_xname_the", "corpse_xname_article" },
   u = { "doname", "xname" },
};

-- { wish, kind, index, { the views in that language } }
local function run(lang, rows)
   local called = 0;
   for _, c in ipairs(rows) do
      local o, had = prepare(c[1], c[2], c[3]);
      -- a random appearance can be of a kind the hero already knows
      -- (potion of oil): then there is nothing called
      if c[2] ~= "u" or string.find(o:xname(), "called", 1, true)
         or string.find(o:xname(), "dett", 1, true) then
         if c[2] == "u" then called = called + 1; end
         for k, v in ipairs(views[c[2]]) do
            check(lang .. " " .. v .. " of " .. c[1], view(o, v), c[4][k]);
         end
      end
      forget(o, c[2], had);
   end
   check(lang .. ": called types checked, more than none", called > 0, true);
end

local english = {

   { "male newt corpse", "c", 1, { "a newt corpse", "corpse", "an uncursed newt corpse", "corpse", "newt corpse", "newt corpse", "newt corpse", "the newt corpse", "a newt corpse" } },
   { "2 male newt corpses", "c", 2, { "2 newt corpses", "corpses", "2 uncursed newt corpses", "corpses", "newt corpses", "newt corpse", "newt corpses", "the newt corpses", "newt corpses" } },
   { "male kitten corpse", "c", 3, { "a kitten corpse", "corpse", "an uncursed kitten corpse", "corpse", "kitten corpse", "kitten corpse", "kitten corpse", "the kitten corpse", "a kitten corpse" } },
   { "female kitten corpse", "c", 4, { "a kitten corpse", "corpse", "an uncursed kitten corpse", "corpse", "kitten corpse", "kitten corpse", "kitten corpse", "the kitten corpse", "a kitten corpse" } },
   { "male orc corpse", "c", 5, { "an orc corpse", "corpse", "an uncursed orc corpse", "corpse", "orc corpse", "orc corpse", "orc corpse", "the orc corpse", "an orc corpse" } },
   { "uncursed male newt corpse", "c", 6, { "a newt corpse", "corpse", "an uncursed newt corpse", "corpse", "newt corpse", "newt corpse", "newt corpse", "the newt corpse", "a newt corpse" } },
   { "blessed partly eaten male newt corpse", "c", 7, { "a partly eaten newt corpse", "corpse", "a blessed partly eaten newt corpse", "corpse", "newt corpse", "newt corpse", "newt corpse", "the newt corpse", "a newt corpse" } },
   { "cursed 3 female jackal corpses", "c", 8, { "3 jackal corpses", "corpses", "3 cursed jackal corpses", "corpses", "jackal corpses", "jackal corpse", "jackal corpses", "the jackal corpses", "jackal corpses" } },
   { "Medusa corpse", "c", 9, { "Medusa's corpse", "corpse", "Medusa's uncursed corpse", "corpse", "Medusa's corpse", "Medusa's corpse", "Medusa's corpse", "Medusa's corpse", "Medusa's corpse" } },
   { "Oracle corpse", "c", 10, { "the Oracle's corpse", "corpse", "the Oracle's uncursed corpse", "corpse", "the Oracle's corpse", "the Oracle's corpse", "Oracle's corpse", "the Oracle's corpse", "the Oracle's corpse" } },
   { "partly eaten Oracle corpse", "c", 11, { "the Oracle's partly eaten corpse", "corpse", "the Oracle's uncursed partly eaten corpse", "corpse", "the Oracle's corpse", "the Oracle's corpse", "Oracle's corpse", "the Oracle's corpse", "the Oracle's corpse" } },
   { "Croesus corpse", "c", 12, { "Croesus' corpse", "corpse", "Croesus' uncursed corpse", "corpse", "Croesus' corpse", "Croesus' corpse", "Croesus' corpse", "Croesus' corpse", "Croesus' corpse" } },
   { "Wizard of Yendor corpse", "c", 13, { "the Wizard of Yendor's corpse", "corpse", "the Wizard of Yendor's uncursed corpse", "corpse", "the Wizard of Yendor's corpse", "the Wizard of Yendor's corpse", "Wizard of Yendor's corpse", "the Wizard of Yendor's corpse", "the Wizard of Yendor's corpse" } },
   { "male human corpse", "c", 14, { "a human corpse", "corpse", "an uncursed human corpse", "corpse", "human corpse", "human corpse", "human corpse", "the human corpse", "a human corpse" } },
   { "male dwarf lord corpse", "c", 15, { "a dwarf lord corpse", "corpse", "an uncursed dwarf lord corpse", "corpse", "dwarf lord corpse", "dwarf lord corpse", "dwarf lord corpse", "the dwarf lord corpse", "a dwarf lord corpse" } },
   { "lizard corpse", "c", 16, { "a lizard corpse", "corpse", "an uncursed lizard corpse", "corpse", "lizard corpse", "lizard corpse", "lizard corpse", "the lizard corpse", "a lizard corpse" } },
   { "male newt corpse named Foo", "c", 17, { "a newt corpse named Foo", "corpse named Foo", "an uncursed newt corpse named Foo", "corpse named Foo", "newt corpse", "newt corpse", "newt corpse", "the newt corpse", "a newt corpse" } },
   { "uncursed Medusa corpse", "c", 18, { "Medusa's corpse", "corpse", "Medusa's uncursed corpse", "corpse", "Medusa's corpse", "Medusa's corpse", "Medusa's corpse", "Medusa's corpse", "Medusa's corpse" } },
   { "2 Medusa corpses", "c", 19, { "Medusa's 2 corpses", "corpses", "Medusa's 2 uncursed corpses", "corpses", "Medusa's corpses", "Medusa's corpse", "Medusa's corpses", "Medusa's corpses", "Medusa's corpses" } },
   { "egg", "o", 20, { "an egg", "egg", "an uncursed egg", "egg" } },
   { "cockatrice egg", "o", 21, { "an egg", "egg", "an uncursed cockatrice egg", "egg" } },
   { "3 uncursed garter snake eggs", "o", 22, { "3 eggs", "eggs", "3 uncursed garter snake eggs", "eggs" } },
   { "uncursed soldier ant egg", "o", 23, { "an egg", "egg", "an uncursed soldier ant egg", "egg" } },
   { "uncursed egg named Humpty", "o", 24, { "an egg named Humpty", "egg named Humpty", "an uncursed egg named Humpty", "egg named Humpty" } },
   { "uncursed tin of spinach", "o", 25, { "a tin", "tin", "an uncursed tin of spinach", "tin of spinach" } },
   { "uncursed empty tin", "o", 26, { "a tin", "tin", "an uncursed empty tin", "empty tin" } },
   { "uncursed tin of newt meat", "o", 27, { "a tin", "tin", "an uncursed tin of newt meat", "tin of newt meat" } },
   { "uncursed tin of lichen", "o", 28, { "a tin", "tin", "an uncursed tin of lichen", "tin of lichen" } },
   { "uncursed tin of rotten newt meat", "o", 29, { "a tin", "tin", "an uncursed rotten tin of newt meat", "rotten tin of newt meat" } },
   { "uncursed tin of homemade lichen", "o", 30, { "a tin", "tin", "an uncursed homemade tin of lichen", "homemade tin of lichen" } },
   { "uncursed tin of pickled newt meat", "o", 31, { "a tin", "tin", "an uncursed tin of pickled newt meat", "tin of pickled newt meat" } },
   { "uncursed tin of deep fried newt meat", "o", 32, { "a tin", "tin", "an uncursed tin of deep fried newt meat", "tin of deep fried newt meat" } },
   { "uncursed tin of smoked lichen", "o", 33, { "a tin", "tin", "an uncursed tin of smoked lichen", "tin of smoked lichen" } },
   { "uncursed tin of pureed brown mold", "o", 34, { "a tin", "tin", "an uncursed tin of pureed brown mold", "tin of pureed brown mold" } },
   { "uncursed tin of newt meat named Tinny", "o", 35, { "a tin named Tinny", "tin named Tinny", "an uncursed tin of newt meat named Tinny", "tin of newt meat named Tinny" } },
   { "uncursed statue of a male newt", "o", 36, { "a statue of a newt", "statue of a newt", "an empty uncursed statue of a newt", "statue of a newt" } },
   { "statue of Medusa", "o", 37, { "a statue of Medusa", "statue of Medusa", "an empty uncursed statue of Medusa", "statue of Medusa" } },
   { "statue of the Oracle", "o", 38, { "a statue of the Oracle", "statue of the Oracle", "an empty uncursed statue of the Oracle", "statue of the Oracle" } },
   { "statue of a female kitten", "o", 39, { "a statue of a kitten", "statue of a kitten", "an empty uncursed statue of a kitten", "statue of a kitten" } },
   { "statue of a male orc", "o", 40, { "a statue of an orc", "statue of an orc", "an empty uncursed statue of an orc", "statue of an orc" } },
   { "uncursed statue of a male newt named Stat", "o", 41, { "a statue of a newt named Stat", "statue of a newt named Stat", "an empty uncursed statue of a newt named Stat", "statue of a newt named Stat" } },
   { "uncursed figurine of a male newt", "o", 42, { "a figurine of a newt", "figurine of a newt", "an uncursed figurine of a newt", "figurine of a newt" } },
   { "uncursed figurine of a male orc", "o", 43, { "a figurine of an orc", "figurine of an orc", "an uncursed figurine of an orc", "figurine of an orc" } },
   { "uncursed figurine of a female kitten", "o", 44, { "a figurine of a kitten", "figurine of a kitten", "an uncursed figurine of a kitten", "figurine of a kitten" } },
   { "cursed figurine of a male newt named Fig", "o", 45, { "a figurine of a newt named Fig", "figurine of a newt named Fig", "a cursed figurine of a newt named Fig", "figurine of a newt named Fig" } },
   { "small glob of gray ooze", "o", 46, { "a small glob of gray ooze", "small glob of gray ooze", "an uncursed small glob of gray ooze", "small glob of gray ooze" } },
   { "large glob of brown pudding", "o", 47, { "a large glob of brown pudding", "large glob of brown pudding", "an uncursed large glob of brown pudding", "large glob of brown pudding" } },
   { "medium glob of green slime", "o", 48, { "a medium glob of green slime", "medium glob of green slime", "an uncursed medium glob of green slime", "medium glob of green slime" } },
   { "very large glob of black pudding", "o", 49, { "a very large glob of black pudding", "very large glob of black pudding", "an uncursed very large glob of black pudding", "very large glob of black pudding" } },
   { "uncursed small glob of gray ooze", "o", 50, { "a small glob of gray ooze", "small glob of gray ooze", "an uncursed small glob of gray ooze", "small glob of gray ooze" } },
   { "small glob of gray ooze named Glob", "o", 51, { "a small glob of gray ooze named Glob", "small glob of gray ooze named Glob", "an uncursed small glob of gray ooze named Glob", "small glob of gray ooze named Glob" } },
   { "smoky potion", "u", 52, { "a potion called foo", "potion called foo" } },
   { "2 smoky potions", "u", 53, { "2 potions called foo", "potions called foo" } },
   { "uncursed bubbly potion", "u", 54, { "a potion called foo", "potion called foo" } },
   { "scroll labeled FOO", "u", 55, { "a scroll called foo", "scroll called foo" } },
   { "2 scrolls labeled FOO", "u", 56, { "2 scrolls called foo", "scrolls called foo" } },
   { "jade ring", "u", 57, { "a ring called foo", "ring called foo" } },
   { "circular amulet", "u", 58, { "an amulet called foo", "amulet called foo" } },
   { "plaid spellbook", "u", 59, { "a spellbook called foo", "spellbook called foo" } },
   { "white gem", "u", 60, { "a gem called foo", "gem called foo" } },
   { "iron wand", "u", 61, { "a wand called foo", "wand called foo" } },
   { "tattered cape", "u", 62, { "a cloak called foo", "cloak called foo" } },
   { "hiking boots", "u", 63, { "a pair of boots called foo", "pair of boots called foo" } },
   { "orange gem", "u", 64, { "a gem called foo", "gem called foo" } },
   { "smoky potion named Bob", "u", 65, { "a potion called foo named Bob", "potion called foo named Bob" } },
   { "uncursed +0 hiking boots named Bob", "u", 66, { "a pair of boots called foo named Bob", "pair of boots called foo named Bob" } },
};
local italian = {

   { "male newt corpse", "c", 1, { "un cadavere di tritone", "cadavere", "un cadavere di tritone non maledetto", "cadavere", "cadavere di tritone", "cadavere di tritone", "cadavere di tritone", "il cadavere di tritone", "un cadavere di tritone" } },
   { "2 male newt corpses", "c", 2, { "2 cadaveri di tritone", "cadaveri", "2 cadaveri di tritone non maledetti", "cadaveri", "cadaveri di tritone", "cadavere di tritone", "cadaveri di tritone", "i cadaveri di tritone", "cadaveri di tritone" } },
   { "male kitten corpse", "c", 3, { "un cadavere di gattino", "cadavere", "un cadavere di gattino non maledetto", "cadavere", "cadavere di gattino", "cadavere di gattino", "cadavere di gattino", "il cadavere di gattino", "un cadavere di gattino" } },
   { "female kitten corpse", "c", 4, { "un cadavere di gattina", "cadavere", "un cadavere di gattina non maledetto", "cadavere", "cadavere di gattina", "cadavere di gattina", "cadavere di gattina", "il cadavere di gattina", "un cadavere di gattina" } },
   { "male orc corpse", "c", 5, { "un cadavere di orco", "cadavere", "un cadavere di orco non maledetto", "cadavere", "cadavere di orco", "cadavere di orco", "cadavere di orco", "il cadavere di orco", "un cadavere di orco" } },
   { "uncursed male newt corpse", "c", 6, { "un cadavere di tritone", "cadavere", "un cadavere di tritone non maledetto", "cadavere", "cadavere di tritone", "cadavere di tritone", "cadavere di tritone", "il cadavere di tritone", "un cadavere di tritone" } },
   { "blessed partly eaten male newt corpse", "c", 7, { "un cadavere di tritone mangiucchiato", "cadavere", "un cadavere di tritone mangiucchiato benedetto", "cadavere", "cadavere di tritone", "cadavere di tritone", "cadavere di tritone", "il cadavere di tritone", "un cadavere di tritone" } },
   { "cursed 3 female jackal corpses", "c", 8, { "3 cadaveri di sciacalla", "cadaveri", "3 cadaveri di sciacalla maledetti", "cadaveri", "cadaveri di sciacalla", "cadavere di sciacalla", "cadaveri di sciacalla", "i cadaveri di sciacalla", "cadaveri di sciacalla" } },
   { "Medusa corpse", "c", 9, { "il cadavere di Medusa", "cadavere", "il cadavere di Medusa non maledetto", "cadavere", "cadavere di Medusa", "cadavere di Medusa", "cadavere di Medusa", "il cadavere di Medusa", "il cadavere di Medusa" } },
   { "Oracle corpse", "c", 10, { "il cadavere dell'Oracolo", "cadavere", "il cadavere dell'Oracolo non maledetto", "cadavere", "il cadavere dell'Oracolo", "il cadavere dell'Oracolo", "cadavere dell'Oracolo", "il cadavere dell'Oracolo", "il cadavere dell'Oracolo" } },
   { "partly eaten Oracle corpse", "c", 11, { "il cadavere dell'Oracolo mangiucchiato", "cadavere", "il cadavere dell'Oracolo mangiucchiato non maledetto", "cadavere", "il cadavere dell'Oracolo", "il cadavere dell'Oracolo", "cadavere dell'Oracolo", "il cadavere dell'Oracolo", "il cadavere dell'Oracolo" } },
   { "Croesus corpse", "c", 12, { "il cadavere di Creso", "cadavere", "il cadavere di Creso non maledetto", "cadavere", "cadavere di Creso", "cadavere di Creso", "cadavere di Creso", "il cadavere di Creso", "il cadavere di Creso" } },
   { "Wizard of Yendor corpse", "c", 13, { "il cadavere del Mago di Yendor", "cadavere", "il cadavere del Mago di Yendor non maledetto", "cadavere", "il cadavere del Mago di Yendor", "il cadavere del Mago di Yendor", "cadavere del Mago di Yendor", "il cadavere del Mago di Yendor", "il cadavere del Mago di Yendor" } },
   { "male human corpse", "c", 14, { "un cadavere di umano", "cadavere", "un cadavere di umano non maledetto", "cadavere", "cadavere di umano", "cadavere di umano", "cadavere di umano", "il cadavere di umano", "un cadavere di umano" } },
   { "male dwarf lord corpse", "c", 15, { "un cadavere di signore nano", "cadavere", "un cadavere di signore nano non maledetto", "cadavere", "cadavere di signore nano", "cadavere di signore nano", "cadavere di signore nano", "il cadavere di signore nano", "un cadavere di signore nano" } },
   { "lizard corpse", "c", 16, { "un cadavere di lucertola", "cadavere", "un cadavere di lucertola non maledetto", "cadavere", "cadavere di lucertola", "cadavere di lucertola", "cadavere di lucertola", "il cadavere di lucertola", "un cadavere di lucertola" } },
   { "male newt corpse named Foo", "c", 17, { "un cadavere di tritone chiamato Foo", "cadavere chiamato Foo", "un cadavere di tritone non maledetto chiamato Foo", "cadavere chiamato Foo", "cadavere di tritone", "cadavere di tritone", "cadavere di tritone", "il cadavere di tritone", "un cadavere di tritone" } },
   { "uncursed Medusa corpse", "c", 18, { "il cadavere di Medusa", "cadavere", "il cadavere di Medusa non maledetto", "cadavere", "cadavere di Medusa", "cadavere di Medusa", "cadavere di Medusa", "il cadavere di Medusa", "il cadavere di Medusa" } },
   { "2 Medusa corpses", "c", 19, { "2 cadaveri di Medusa", "cadaveri", "2 cadaveri di Medusa non maledetti", "cadaveri", "cadaveri di Medusa", "cadavere di Medusa", "cadaveri di Medusa", "i cadaveri di Medusa", "i cadaveri di Medusa" } },
   { "egg", "o", 20, { "un uovo", "uovo", "un uovo non maledetto", "uovo" } },
   { "cockatrice egg", "o", 21, { "un uovo", "uovo", "un uovo di cocatrice non maledetto", "uovo" } },
   { "3 uncursed garter snake eggs", "o", 22, { "3 uova", "uova", "3 uova di serpente giarrettiera non maledette", "uova" } },
   { "uncursed soldier ant egg", "o", 23, { "un uovo", "uovo", "un uovo di formica soldato non maledetto", "uovo" } },
   { "uncursed egg named Humpty", "o", 24, { "un uovo chiamato Humpty", "uovo chiamato Humpty", "un uovo non maledetto chiamato Humpty", "uovo chiamato Humpty" } },
   { "uncursed tin of spinach", "o", 25, { "una scatoletta", "scatoletta", "una scatoletta di spinaci non maledetta", "scatoletta di spinaci" } },
   { "uncursed empty tin", "o", 26, { "una scatoletta", "scatoletta", "una scatoletta vuota non maledetta", "scatoletta vuota" } },
   { "uncursed tin of newt meat", "o", 27, { "una scatoletta", "scatoletta", "una scatoletta di carne di tritone non maledetta", "scatoletta di carne di tritone" } },
   { "uncursed tin of lichen", "o", 28, { "una scatoletta", "scatoletta", "una scatoletta di lichene non maledetta", "scatoletta di lichene" } },
   { "uncursed tin of rotten newt meat", "o", 29, { "una scatoletta", "scatoletta", "una scatoletta avariata di carne di tritone non maledetta", "scatoletta avariata di carne di tritone" } },
   { "uncursed tin of homemade lichen", "o", 30, { "una scatoletta", "scatoletta", "una scatoletta fatta in casa di lichene non maledetta", "scatoletta fatta in casa di lichene" } },
   { "uncursed tin of pickled newt meat", "o", 31, { "una scatoletta", "scatoletta", "una scatoletta di carne di tritone sott'aceto non maledetta", "scatoletta di carne di tritone sott'aceto" } },
   { "uncursed tin of deep fried newt meat", "o", 32, { "una scatoletta", "scatoletta", "una scatoletta di carne di tritone fritta in olio bollente non maledetta", "scatoletta di carne di tritone fritta in olio bollente" } },
   { "uncursed tin of smoked lichen", "o", 33, { "una scatoletta", "scatoletta", "una scatoletta di lichene affumicato non maledetta", "scatoletta di lichene affumicato" } },
   { "uncursed tin of pureed brown mold", "o", 34, { "una scatoletta", "scatoletta", "una scatoletta di muffa marrone ridotta in purea non maledetta", "scatoletta di muffa marrone ridotta in purea" } },
   { "uncursed tin of newt meat named Tinny", "o", 35, { "una scatoletta chiamata Tinny", "scatoletta chiamata Tinny", "una scatoletta di carne di tritone non maledetta chiamata Tinny", "scatoletta di carne di tritone chiamata Tinny" } },
   { "uncursed statue of a male newt", "o", 36, { "una statua di un tritone", "statua di un tritone", "una statua vuota di un tritone non maledetta", "statua di un tritone" } },
   { "statue of Medusa", "o", 37, { "una statua di Medusa", "statua di Medusa", "una statua vuota di Medusa non maledetta", "statua di Medusa" } },
   { "statue of the Oracle", "o", 38, { "una statua dell'Oracolo", "statua dell'Oracolo", "una statua vuota dell'Oracolo non maledetta", "statua dell'Oracolo" } },
   { "statue of a female kitten", "o", 39, { "una statua di una gattina", "statua di una gattina", "una statua vuota di una gattina non maledetta", "statua di una gattina" } },
   { "statue of a male orc", "o", 40, { "una statua di un orco", "statua di un orco", "una statua vuota di un orco non maledetta", "statua di un orco" } },
   { "uncursed statue of a male newt named Stat", "o", 41, { "una statua di un tritone chiamata Stat", "statua di un tritone chiamata Stat", "una statua vuota di un tritone non maledetta chiamata Stat", "statua di un tritone chiamata Stat" } },
   { "uncursed figurine of a male newt", "o", 42, { "una statuina di un tritone", "statuina di un tritone", "una statuina di un tritone non maledetta", "statuina di un tritone" } },
   { "uncursed figurine of a male orc", "o", 43, { "una statuina di un orco", "statuina di un orco", "una statuina di un orco non maledetta", "statuina di un orco" } },
   { "uncursed figurine of a female kitten", "o", 44, { "una statuina di una gattina", "statuina di una gattina", "una statuina di una gattina non maledetta", "statuina di una gattina" } },
   { "cursed figurine of a male newt named Fig", "o", 45, { "una statuina di un tritone chiamata Fig", "statuina di un tritone chiamata Fig", "una statuina di un tritone maledetta chiamata Fig", "statuina di un tritone chiamata Fig" } },
   { "small glob of gray ooze", "o", 46, { "una piccola massa di limo grigio", "piccola massa di limo grigio", "una piccola massa di limo grigio non maledetta", "piccola massa di limo grigio" } },
   { "large glob of brown pudding", "o", 47, { "una grande massa di budino marrone", "grande massa di budino marrone", "una grande massa di budino marrone non maledetta", "grande massa di budino marrone" } },
   { "medium glob of green slime", "o", 48, { "una media massa di melma verde", "media massa di melma verde", "una media massa di melma verde non maledetta", "media massa di melma verde" } },
   { "very large glob of black pudding", "o", 49, { "una grandissima massa di budino nero", "grandissima massa di budino nero", "una grandissima massa di budino nero non maledetta", "grandissima massa di budino nero" } },
   { "uncursed small glob of gray ooze", "o", 50, { "una piccola massa di limo grigio", "piccola massa di limo grigio", "una piccola massa di limo grigio non maledetta", "piccola massa di limo grigio" } },
   { "small glob of gray ooze named Glob", "o", 51, { "una piccola massa di limo grigio chiamata Glob", "piccola massa di limo grigio chiamata Glob", "una piccola massa di limo grigio non maledetta chiamata Glob", "piccola massa di limo grigio chiamata Glob" } },
   { "smoky potion", "u", 52, { "una pozione detta foo", "pozione detta foo" } },
   { "2 smoky potions", "u", 53, { "2 pozioni dette foo", "pozioni dette foo" } },
   { "uncursed bubbly potion", "u", 54, { "una pozione detta foo", "pozione detta foo" } },
   { "scroll labeled FOO", "u", 55, { "una pergamena detta foo", "pergamena detta foo" } },
   { "2 scrolls labeled FOO", "u", 56, { "2 pergamene dette foo", "pergamene dette foo" } },
   { "jade ring", "u", 57, { "un anello detto foo", "anello detto foo" } },
   { "circular amulet", "u", 58, { "un amuleto detto foo", "amuleto detto foo" } },
   { "plaid spellbook", "u", 59, { "un libro di incantesimi detto foo", "libro di incantesimi detto foo" } },
   { "white gem", "u", 60, { "una gemma detta foo", "gemma detta foo" } },
   { "iron wand", "u", 61, { "una bacchetta detta foo", "bacchetta detta foo" } },
   { "tattered cape", "u", 62, { "un mantello detto foo", "mantello detto foo" } },
   { "hiking boots", "u", 63, { "un paio di stivali detto foo", "paio di stivali detto foo" } },
   { "orange gem", "u", 64, { "una gemma detta foo", "gemma detta foo" } },
   { "smoky potion named Bob", "u", 65, { "una pozione detta foo chiamata Bob", "pozione detta foo chiamata Bob" } },
   { "uncursed +0 hiking boots named Bob", "u", 66, { "un paio di stivali detto foo chiamato Bob", "paio di stivali detto foo chiamato Bob" } },
};

-- Part 3: the names of types, as the list of discoveries, #name and the
-- disguise of a mimic show them.  { wish, what the player calls the type,
-- obj_typename() before the type is discovered and after, simple_typename()
-- before and after }; a type that this hero knows from the start has only
-- the names after checked.
local english_types = {
   { "cornuthaum", nil, "conical hat", "cornuthaum (conical hat)", "conical hat", "cornuthaum" },
   { "luckstone", nil, "gray stone", "luckstone (gray)", "gray stone", "luckstone" },
   { "luckstone", "foo", "gray stone called foo", "luckstone called foo (gray)", "gray stone", "luckstone" },
   { "ruby", "foo", "red gem called foo", "ruby called foo (red)", "red gem", "ruby" },
   { "worthless piece of red glass", nil, "red gem", "worthless piece of red glass (red)", "red gem", "worthless piece of red glass" },
   { "uncursed potion of water", nil, "potion (clear)", "potion of water (clear)", "potion", "potion of water" },
   { "scroll of blank paper", "foo", "scroll called foo (unlabeled)", "scroll of blank paper called foo (unlabeled)", "scroll", "scroll of blank paper" },
   { "novel", nil, "book (paperback)", "novel (paperback)", "book", "novel" },
   { "bag of tricks", nil, "bag", "bag of tricks (bag)", "bag", "bag of tricks" },
   { "long sword", "foo", "long sword called foo", "long sword called foo", "long sword", "long sword" },
   { "small glob of gray ooze", nil, "glob of gray ooze", "glob of gray ooze", "glob of gray ooze", "glob of gray ooze" },
   { "newt corpse", nil, "corpse", "corpse", "corpse", "corpse" },
   { "slime mold", nil, "fruit", "fruit", "fruit", "fruit" },
};
local italian_types = {
   { "cornuthaum", nil, "cappello conico", "cornuthaum (cappello conico)", "cappello conico", "cornuthaum" },
   { "luckstone", nil, "pietra grigia", "pietra della fortuna (grigia)", "pietra grigia", "pietra della fortuna" },
   { "luckstone", "foo", "pietra grigia detta foo", "pietra della fortuna detta foo (grigia)", "pietra grigia", "pietra della fortuna" },
   { "ruby", "foo", "gemma rossa detta foo", "rubino detto foo (gemma rossa)", "gemma rossa", "rubino" },
   { "worthless piece of red glass", nil, "gemma rossa", "pezzo di vetro rosso senza valore (gemma rossa)", "gemma rossa", "pezzo di vetro rosso senza valore" },
   { "uncursed potion of water", nil, "pozione (trasparente)", "pozione d'acqua (trasparente)", "pozione", "pozione d'acqua" },
   { "scroll of blank paper", "foo", "pergamena detta foo (senza scritte)", "pergamena vuota detta foo (senza scritte)", "pergamena", "pergamena vuota" },
   { "novel", nil, "libro (tascabile)", "romanzo (libro tascabile)", "libro", "romanzo" },
   { "bag of tricks", nil, "borsa", "borsa dei trucchi (borsa)", "borsa", "borsa dei trucchi" },
   { "long sword", "foo", "spada lunga detta foo", "spada lunga detta foo", "spada lunga", "spada lunga" },
   { "small glob of gray ooze", nil, "massa di limo grigio", "massa di limo grigio", "massa di limo grigio", "massa di limo grigio" },
   { "newt corpse", nil, "cadavere", "cadavere", "cadavere", "cadavere" },
   { "slime mold", nil, "frutto", "frutto", "frutto", "frutto" },
};
local function run_types(lang, rows)
   local before = 0;
   for _, c in ipairs(rows) do
      local o = obj.new(c[1]);
      local class = o:class();
      local what = lang .. " type of " .. c[1] .. ", ";
      o:setknown({ dknown = true, uname = c[2] or false });
      if class.name_known == 0 then
         before = before + 1;
         check(what .. "unknown", o:namefn("obj_typename"), c[3]);
         check(what .. "unknown, simple", o:namefn("simple_typename"), c[5]);
      end
      check(what .. "known", o:namefn("obj_typename", nil, true), c[4]);
      check(what .. "known, simple", o:namefn("simple_typename", nil, true),
            c[6]);
      o:setknown({ uname = class.uname or false });
   end
   check(lang .. ": unknown types checked, more than none", before > 0, true);
end

nh.language("");
local cannot = (u.role == "Priest" and "the hero is a priest")
   or (not obj.new("male newt corpse named Foo"):xname():find("Foo", 1, true)
       and "the hero cannot see");
if cannot then
   nh.language(orig_lang);
   error("test_objnames cannot run: " .. cannot);
end
local OPTS = {};
for _, o in ipairs({ "implicit_uncursed", "wizweight", "wizmgender" }) do
   OPTS[o] = nh.get_config(o);
end
local function restore_options()
   for o, v in pairs(OPTS) do
      nh.parse_config("OPTIONS=" .. (v == "true" and "" or "!") .. o);
   end
end
nh.parse_config("OPTIONS=implicit_uncursed,!wizweight,!wizmgender");
run("no language", english);
run_types("no language", english_types);
if nh.language() == nil then -- built without I18N
   restore_options();
   return;
end
local lang, nbad = nh.language("zo");
check("language(zo)", lang, "zo");
check("entries dropped at load", nbad, 0);
run("zo", italian);
run_types("zo", italian_types);
nh.language(orig_lang);
restore_options();

