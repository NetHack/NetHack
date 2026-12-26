-- NetHack 5.0	test_status.lua
-- Copyright (c) Gabriele Brosulo, 2026.
-- NetHack may be freely redistributed.  See license for details.

-- Status line text in a language: the labels, hunger, encumbrance,
-- alignment, dungeon level and condition words that the core hands to the
-- window ports are translated (contexts "status", "status1", "status2"),
-- while what the core compares (hilite_status rules) stays English.  With
-- no language nothing changes.  test/lang_zs.po has the entries and the
-- hero selector's grammar (see test/README.md).  Any hero, on dungeon
-- level 1, with no hilite_status rules of the player's own for hunger,
-- alignment or the dungeon level; the test adds three and leaves them.

local orig_lang = nh.language();
local fields = { "title", "strength", "dexterity", "constitution",
  "intelligence", "wisdom", "charisma", "alignment", "score",
  "carrying-capacity", "gold", "power", "power-max", "experience-level",
  "armor-class", "HD", "time", "hunger", "hitpoints", "hitpoints-max",
  "dungeon-level", "experience", "condition" };

local function check(what, got, want)
   if got ~= want then
      error(what .. ": got \"" .. tostring(got) .. "\", wanted \""
            .. tostring(want) .. "\"", 2);
   end
end

local function fmt(name) local f = nh.status_field(name); return f; end
local function shown(name, val)
   local _, s = nh.status_field(name, val);
   return s;
end

-- no language (whatever the game was started with): formats and texts are
-- the core's own
nh.language("");
local english = {};
for _, f in ipairs(fields) do english[f] = fmt(f); end
check("English strength", english.strength, " St:%s");
check("English dungeon-level", english["dungeon-level"], "%s");
check("English hunger", english.hunger, " %s");
check("English shown, hunger", shown("hunger", "Hungry  "), "Hungry  ");
check("English shown, level", shown("dungeon-level", "Dlvl:3  "), "Dlvl:3  ");
check("English condition 0", nh.status_cond("Blind", 0), "Blind");
check("English condition 1", nh.status_cond("Blind", 1), "Blnd");
check("English condition 2", nh.status_cond("Blind", 2), "Bl");

if nh.language() == nil then return; end -- built without I18N
local lang, nbad = nh.language("zs");
check("language", lang, "zs");
-- BAD entries (a conversion in a label, a long word) are valid catalog
-- entries; the status code refuses them when it uses them
check("entries dropped at load", nbad, 0);

-- labels
check("label St", fmt("strength"), " Fo:%s");
check("label HP", fmt("hitpoints"), " PF:%s");
check("label Pw", fmt("power"), " En:%s");
check("label AC", fmt("armor-class"), " CA:%s");
check("label T", fmt("time"), " T:%s");
check("label with a conversion stays English", fmt("experience-level"),
      " Xp:%s");
check("label too long stays English", fmt("wisdom"), " Wi:%s");
check("no entry stays English", fmt("dexterity"), " Dx:%s");
check("not a label (power-max)", fmt("power-max"), "(%s)");
check("not a label (hunger)", fmt("hunger"), " %s");
check("not a label (alignment)", fmt("alignment"), " %s");
check("not a label (dungeon-level)", fmt("dungeon-level"), "%s");

-- the value the core compares is not touched: the translation is only in
-- what status_field() calls "shown"
local orig_female = nh.i18n_female(false);
check("hunger, male", shown("hunger", "Hungry  "), "Affamato");
check("hunger keeps its width", #shown("hunger", "Weak    "), 8);
check("weak", shown("hunger", "Weak    "), "Debole  ");
check("satiated", shown("hunger", "Satiated"), "Sazio");
check("no entry stays English", shown("hunger", "Fainting"), "Fainting");
check("empty stays empty", shown("hunger", ""), "");
check("encumbrance", shown("carrying-capacity", "Burdened"), "Appesantito");
check("long word refused", shown("carrying-capacity", "Stressed"),
      "Stressed");
check("word wider than the field refused",
      shown("carrying-capacity", "Strained"), "Strained");
check("alignment", shown("alignment", "Lawful"), "Legale");
check("level", shown("dungeon-level", "Dlvl:3  "), "Liv:3  ");
check("level, two digits", shown("dungeon-level", "Dlvl:12 "), "Liv:12 ");
check("level, tutorial", shown("dungeon-level", "Tutorial:1 "), "Guida:1 ");
check("level, home", shown("dungeon-level", "Home 2"), "Casa 2");
check("level, plane", shown("dungeon-level", "Air"), "Aria");
check("level, other dungeon stays English",
      shown("dungeon-level", "Fort Ludios"), "Fort Ludios");
check("other fields are never translated", shown("weapon", "Hungry"),
      "Hungry");
check("conditions, full, male", nh.status_cond("Blind", 0), "Cieco");
check("conditions, medium", nh.status_cond("Blind", 1), "Cie");
check("conditions, short", nh.status_cond("Blind", 2), "Ci");
-- the same English word at two widths: each has its own entry
check("Stun, medium", nh.status_cond("Stun", 1), "Stor");
check("Stun, full", nh.status_cond("Stun", 0), "Stordito");
check("condition with no entry", nh.status_cond("Conf", 0), "Conf");

-- the hero's gender
nh.i18n_female(true);
check("hunger, female", shown("hunger", "Hungry  "), "Affamata");
check("satiated, female", shown("hunger", "Satiated"), "Sazia");
check("encumbrance, female", shown("carrying-capacity", "Burdened"),
      "Appesantita");
check("condition, female", nh.status_cond("Blind", 0), "Cieca");
check("condition, female, medium", nh.status_cond("Blind", 1), "Cie");
nh.i18n_female(orig_female);

-- hilite_status keeps matching the English values while the display is
-- translated: a rule on the hunger state, on the alignment text, and on
-- the dungeon level text
local orig_uhs = nh.status_refresh();
check("no hunger rule of the player's own", select(3,
      nh.status_field("hunger")), -1);
nh.parse_config("OPTIONS=hilite_status:hunger/hungry/yellow");
for _, a in ipairs({ "lawful", "neutral", "chaotic" }) do
   nh.parse_config("OPTIONS=hilite_status:alignment/" .. a .. "/red");
end
nh.parse_config("OPTIONS=hilite_status:dungeon-level/dlvl:1/green");
nh.status_refresh(2);   -- HUNGRY
check("hunger rule matches", select(3, nh.status_field("hunger")), 11);
check("alignment text rule matches",
      select(3, nh.status_field("alignment")), 1);
check("dungeon-level text rule matches", select(3,
      nh.status_field("dungeon-level")), 2);
-- put things back: the hero's hunger, the game's own language
nh.status_refresh(orig_uhs);
nh.language(orig_lang);
