-- NetHack 5.0	test_farlook.lua
-- Copyright (c) Gabriele Brosulo, 2026.
-- NetHack may be freely redistributed.  See license for details.

-- Test farlook: what ';' says about a map location, a monster and an
-- object.  The words of the description come from the grammar layer: a
-- feature is a word of context "feature", the pieces of the description of
-- a monster or an object ("tame ", "peaceful ", "tail of a ", ", asleep",
-- "(buried)") are whole formats around the name.  With no language, and
-- with a catalog that has no grammar section, the English is as it always
-- was (golden, recorded on the game before any language code touched
-- farlook).  test/lang_zf.po has the Italian rules and words.

local orig_lang = nh.language();

local function check(what, got, want)
   if got ~= want then
      error(what .. ": got \"" .. tostring(got) .. "\", wanted \""
            .. tostring(want) .. "\"", 2);
   end
end

nh.language("");
des.reset_level();
des.level_flags("noflip");
des.level_init({ style = "solidfill", fg = ".", lit = true });
des.teleport_region({ region = { 10, 5, 10, 5 }, region_islev = true,
                      dir = "both" });
des.finalize_level();

des.altar({ x = 12, y = 5, align = "law", type = "shrine" });
des.terrain(13, 5, "{");
des.terrain(14, 5, "|");
des.terrain(15, 5, "P");
des.door("closed", 16, 5);
des.monster({ id = "gnome", x = 17, y = 5, peaceful = 1, asleep = 0, female = false });
des.monster({ id = "gnome", x = 18, y = 5, peaceful = 0, asleep = 1 });
des.monster({ id = "kitten", x = 19, y = 5, asleep = 0, female = false });
-- a dagger, which no artifact is made from: a long sword can come out
-- named, and then farlook says so
des.object({ id = "dagger", x = 20, y = 5 });
des.trap("bear", 23, 5);
des.monster({ id = "gnome", x = 23, y = 5, peaceful = 0, asleep = 0 });

-- what ';' says, and the line autodescribe shows, at each spot
local spots = {
   { 12, 5, "an iron chain or an altar (lawful altar)", "lawful altar",
     "an iron chain o un altare (altare legale)", "altare legale" },
   { 13, 5, "a sink or a fountain (fountain)", "fountain",
     "un lavello o una fontana (fontana)", "fontana" },
   { 14, 5, "the interior of a monster or a wall or an open door or a grave "
            .. "(wall)", "wall",
     "l'interno di un mostro o un muro o una porta aperta o una tomba "
            .. "(muro)", "muro" },
   { 15, 5, "pool or moat or wall of water or lava or wall of lava "
            .. "(pool of water)", "pool of water",
     "pozza o moat o wall of water o lava o muro di lava (pozza d'acqua)",
     "pozza d'acqua" },
   { 16, 5, "a spellbook or a closed door (closed door)", "closed door",
     "a spellbook o una porta chiusa (porta chiusa)", "porta chiusa" },
};
local function farlook(what)
   for _, s in ipairs(spots) do
      local text, first = nh.farlook(s[1], s[2]);
      check("farlook " .. s[1] .. " " .. what, text, s[3]);
      check("autodescribe " .. s[1] .. " " .. what, first, s[4]);
   end
end
farlook("no language");
if nh.language() == nil then return; end -- built without I18N
check("language(zz)", nh.language("zz"), "zz");
farlook("zz");

check("language(zf)", nh.language("zf"), "zf");
for _, s in ipairs(spots) do
   local text, first = nh.farlook(s[1], s[2]);
   check("farlook, Italian " .. s[1], text, s[5]);
   check("autodescribe, Italian " .. s[1], first, s[6]);
end

nh.language("");
local text = nh.farlook(17, 5);
check("peaceful monster", text, "a gnome (peaceful gnome)");
text = nh.farlook(18, 5);
check("sleeping monster", text, "a gnome (gnome, asleep)");
nh.setmon(19, 5, { tame = true, leashed = true });
text = nh.farlook(19, 5);
check("tame leashed monster", text,
      "a cat or other feline (tame kitten, leashed to you)");
text = nh.farlook(20, 5);
check("object", text, "a weapon (a dagger)");

nh.setmon(23, 5, { trapped = true });
text = nh.farlook(23, 5);
check("trapped monster", text,
      "a gnome (gnome, trapped in a bear trap)");
nh.setmon(17, 5, { holds = true });
text = nh.farlook(17, 5);
check("monster holding you", text,
      "a gnome (peaceful gnome, holding you)");
nh.setmon(17, 5, { free = true });

nh.language("zf");
text = nh.farlook(23, 5);
check("trapped monster, no word for the trap", text,
      "a gnome (gnomo, in trappola (a bear trap))");
text = nh.farlook(17, 5);
check("peaceful monster, Italian", text, "a gnome (gnomo pacifico)");
text = nh.farlook(19, 5);
check("tame leashed monster, Italian", text,
      "a cat or other feline (gattino domestico, al tuo guinzaglio)");

-- leave the game as it was: no leash with no leash, no trapped gnome
nh.setmon(19, 5, { free = true });
nh.setmon(23, 5, { free = true });

nh.language("");
nh.language(orig_lang);
