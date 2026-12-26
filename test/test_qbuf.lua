-- NetHack 5.0	test_qbuf.lua
-- Copyright (c) Gabriele Brosulo, 2026.
-- NetHack may be freely redistributed.  See license for details.

-- The questions that safe_qbuf() fits around an object name: "There is a
-- jackal corpse here; eat it?", the shopkeeper's offer, "Really wield
-- ...?", the lock, trap and container prompts, the shop's "Pay?".  They
-- are asked through the game's own commands with canned keys and read back
-- from the message history of the dump log (the prompt is in it, with the
-- key that answered it).
-- golden: GOLD below was recorded on the game before the questions became
-- whole formats (safe_qbuf_fmt()); every one must still read the same, byte
-- for byte.  Where the text has a name the game rolls (a shopkeeper's, a
-- scroll's or potion's label) it is replaced by a marker, and the amounts
-- of the shop's prices by N, and two spaces (between sentences) by ~.
-- Further down: safe_qbuf() and safe_qbuf_fmt() compared on made-up
-- prefixes, suffixes and very long names, and the same questions with the
-- Italian catalog test/lang_zq.po.
-- The hero must be a Valkyrie, as GOLD was recorded with one: a priest
-- sees the curse status in the menus, a tourist is offered other prices, a
-- weak hero cannot break a wand, a wizard may know the potion or scroll.
-- The options it sets are put back when it passes (a failed check stops it
-- where it is); the MSGTYPE line it adds stays, and so do some of the keys
-- it binds, so load it in a game kept for tests.  It needs the message
-- history the game keeps for the dump log (DUMPLOG, or CRASHREPORT).
-- Without either it stops at once and says why.

local orig_lang = nh.language();
local orig_set = nh.i18n_charset();
nh.i18n_charset("utf8"); -- also where the port has another set
nh.language("");
-- the options set below, as they were
local SAVED = {};
for _, o in ipairs({ "timed_delay", "menustyle", "pickup_burden",
                     "number_pad", "autounlock", "paranoid_confirmation" }) do
   SAVED[o] = nh.get_config(o);
end
-- pickup_burden reads back as a word whose first letter is not always the
-- one that sets it ("Strained" is n, "Overloaded" l)
local BURDEN = { unencumbered = "u", burdened = "b", stressed = "s",
                 strained = "n", overtaxed = "o", overloaded = "l" };
local function restore_options()
   for o, v in pairs(SAVED) do
      if o == "pickup_burden" then
         nh.parse_config("OPTIONS=" .. o .. ":" .. (BURDEN[v:lower()] or v));
      elseif v == "true" then
         nh.parse_config("OPTIONS=" .. o);
      elseif v == "false" then
         nh.parse_config("OPTIONS=!" .. o);
      else
         nh.parse_config("OPTIONS=" .. o .. ":" .. v);
      end
   end
end
-- no message may stop at --More--: hide them (the prompts are not hidden,
-- and the hooks read the history, which has the hidden ones too)
nh.parse_config('MSGTYPE=hide "^[A-Z][a-z]"');
-- the questions are read back from the message history
local probe = nh.msgmark();
nh.pline("Test_qbuf looks for the message history.");
local cannot = (u.role ~= "Valkyrie" and "the hero is not a Valkyrie")
   or (#nh.msgsince(probe) == 0
       and "no message history (built without DUMPLOG or CRASHREPORT)");
if cannot then
   nh.i18n_charset(orig_set);
   nh.language(orig_lang);
   error("test_qbuf cannot run: " .. cannot);
end
nh.parse_config("OPTIONS=!timed_delay");
nh.parse_config("OPTIONS=menustyle:traditional,pickup_burden:u");
-- the defaults, with which GOLD was recorded
nh.parse_config("OPTIONS=autounlock:apply-key");
nh.parse_config("OPTIONS=paranoid_confirmation:pray swim trap");
-- h and l are moves
nh.parse_config("OPTIONS=number_pad:0");
-- commands that have no key of their own
for _, b in ipairs({ "F:force", "B:untrap", "J:tip", "L:loot", "N:name",
                     "K:pray", "U:offer", "Y:wizidentify" }) do
   nh.parse_config("BIND=" .. b);
end

local ONLY = nil --[[ONLY]]

local function check(what, got, want)
   if got ~= want then
      error(what .. ": got \"" .. tostring(got) .. "\", wanted \""
            .. tostring(want) .. "\"", 2);
   end
end

-- an object that is not greased (a weapon may come that way)
local function newobj(name)
   local o = obj.new(name);
   o:setknown({ greased = false });
   return o;
end

-- a level of one room, with a shop, a locked door, an altar, as asked
local function level(o)
   des.reset_level();
   des.level_flags("noflip");
   des.level_init({ style = "solidfill", fg = " ", lit = true });
   des.map([[
---------
|.......|
|.......|
|.......+
---------
]]);
   if o.shop then
      des.region({ region = { 1, 1, 7, 3 }, type = o.shop, filled = 1,
                   lit = 1 });
      des.door("open", 8, 3);
      des.teleport_region({ region = { 1, 1, 3, 2 }, dir = "both" });
   else
      -- a door and an altar next to every square the hero may start on, to
      -- the east and to the west
      -- (a region of one square makes the game's own branch stairs fail)
      for y = 1, 3 do
         des.door(o.door or "locked", 8, y);
         if o.altar then
            des.altar({ x = 6, y = y, align = "neutral", type = "shrine" });
         end
      end
      des.teleport_region({ region = { 7, 1, 7, 3 }, dir = "both" });
   end
   des.finalize_level();
   u.clear_inventory();
end

-- run keys, return the prompts they asked (and the key that answered each);
-- 'ender' answers what is still asked when they run out (a prompt can be
-- asked again): q (the default) for ynq and ynaq, n for yn, ESC for a name
local function ask(keys, ender)
   local m = nh.msgmark();
   -- the keys that answer what is still asked when theirs run out
   nh.pushkey(keys .. (ender or "qqq"));
   nh.doturn();
   nh.keyflush();
   local got = {};
   for _, s in ipairs(nh.msgsince(m)) do
      -- two spaces between sentences are shown as ~, so that they are
      -- seen in a failure message, which comes back through a terminal
      s = s:gsub("%c", ""):gsub("  ", "~"):gsub("%s+$", "");
      if s:find("%?") or s:find("%[yn") or s:find(":%s*$")
         or s:find(":%s*<esc>$") or s:find("^Disarm")
         or s:find("^Disinnescare") then
         -- not the key that answered it: what comes at the end of the
         -- canned keys depends on how the game was left
         got[#got + 1] = s:gsub("(%] %(.%)) %S$", "%1");
      end
   end
   -- the letters the game gives to inventory items depend on what came
   -- before
   return (table.concat(got, " | "):gsub("%f[%w]%a %- ", "X - "));
end

local function give(name, known)
   local o = newobj(name);
   if known then o:setknown(known); end
   u.giveobj(o);
   return o:totable().invlet;
end

local function floor(name, known)
   local o = newobj(name);
   known = known or {};
   -- a box has a trap now and then: the test does not want to set it off;
   -- and one trap in a hundred is known from the start, after which the
   -- game no longer offers to check the box for one
   if name:find("large box") and known.trapped == nil then
      known.trapped = false;
      known.tknown = false;
   end
   o:setknown(known);
   o:placeobj(u.ux, u.uy);
   return o;
end

local function opts(s) nh.parse_config("OPTIONS=" .. s); end

-- 62 characters, the longest name the game keeps
local LONG = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
LONG = LONG:sub(1, 62);
local SLONG = "ZYXWVUTSRQPONMLKJIHGFEDCBAzyxwvutsrqponmlkjihgfedcba9876543210";
SLONG = SLONG:sub(1, 60);

-- an unidentified potion given a type name and an individual name, so
-- that its name is much too long for a question; returns its letter
local function long_potion()
   local o = newobj("uncursed potion of gain level");
   u.giveobj(o);
   local l = o:totable().invlet;
   ask("No" .. l .. SLONG .. "\n");
   ask("Ni" .. l .. LONG .. "\n");
   return l;
end

-- put into the text what the game rolls
local function norm(s, extra)
   s = s:gsub("labeled [%u%d ]+", "labeled <L>");
   if extra then
      for from, to in pairs(extra) do
         s = s:gsub(from, to);
      end
   end
   return s;
end

local scen, order = {}, {};
local function S(label, fn)
   scen[label] = fn;
   order[#order + 1] = label;
end

-- eating, tinning, offering: the food on the floor
S("eat_it", function()
   level({}); floor("uncursed jackal corpse");
   return ask("e");
end);
S("eat_one", function()
   level({}); floor("uncursed 2 cream pies");
   return ask("e");
end);
S("eat_named", function()
   level({}); floor("uncursed jackal corpse named " .. LONG);
   return ask("e");
end);
S("tin_it", function()
   level({}); floor("uncursed jackal corpse");
   give("uncursed tin");
   return ask("a" .. give("uncursed tinning kit"));
end);
S("offer_it", function()
   level({ altar = true }); ask("h");
   floor("uncursed jackal corpse");
   return ask("U");
end);
S("opener", function()
   level({}); give("uncursed tin");
   return ask("a" .. give("cursed tin opener", { bknown = true }));
end);

-- locks
S("key_unlock", function()
   level({}); floor("empty uncursed locked large box");
   return ask("a" .. give("uncursed skeleton key") .. ".");
end);
S("key_lock", function()
   level({}); floor("empty uncursed unlocked large box");
   return ask("a" .. give("uncursed skeleton key") .. ".");
end);
S("pick_lock", function()
   level({}); floor("empty uncursed locked large box");
   return ask("a" .. give("uncursed lock pick") .. ".");
end);
S("card_unlock", function()
   level({}); floor("empty uncursed locked large box");
   return ask("a" .. give("uncursed credit card") .. ".");
end);
S("fix_lock", function()
   level({}); floor("empty uncursed broken large box");
   return ask("a" .. give("uncursed skeleton key") .. ".");
end);
S("autokey_box", function()
   level({}); floor("empty uncursed locked large box");
   give("uncursed skeleton key");
   return ask("L");
end);
S("autokey_long", function()
   level({}); floor("empty uncursed locked large box");
   local k = give("uncursed skeleton key");
   ask("Ni" .. k .. LONG .. "\n");
   return ask("L");
end);
S("autotrap_box", function()
   opts("autounlock:untrap");
   level({}); floor("empty uncursed locked large box");
   local r = ask("L");
   opts("autounlock:apply-key");
   return r;
end);
S("door_key", function()
   level({ door = "locked" }); give("uncursed skeleton key");
   return ask("ol");
end);
S("door_key_long", function()
   level({ door = "locked" });
   local k = give("uncursed skeleton key");
   ask("Ni" .. k .. LONG .. "\n");
   return ask("ol");
end);
S("force_box", function()
   level({}); floor("empty uncursed locked large box");
   local s = give("uncursed +0 long sword");
   ask("w" .. s);
   return ask("F");
end);

-- untrapping
S("untrap_check", function()
   level({}); floor("empty uncursed large box");
   return ask("B.");
end);
S("untrap_disarm", function()
   level({}); floor("empty uncursed large box",
                    { tknown = true, dknown = true, trapped = true });
   return ask("B.");
end);

-- picking up and the weight of it
S("pickup_each", function()
   level({}); floor("uncursed +0 dagger"); floor("uncursed apple");
   return ask(",)\n");
end);
-- the hero's strength and constitution are rolled with the game: add
-- heavy iron balls until the prompt of the encumbrance level asked for
-- comes up (taking an object out of a box asks the same through a prompt
-- that does not read canned keys: that case is not reached here)
local ITALIFT = {
   ["You have a little trouble lifting"] = "Fai un po' di fatica a sollevare",
   ["You have trouble lifting"] = "Fai fatica a sollevare",
   ["You have much trouble lifting"] = "Fai molta fatica a sollevare",
   ["You have extreme difficulty lifting"] = "Fai una fatica estrema a sollevare",
};
local function lift(prefix, how, name)
   -- (with the Italian test catalog, the beginning of the question in it)
   local itprefix = ITALIFT[prefix] or prefix;
   for k = 0, 14 do
      level({});
      for i = 1, k do give("uncursed heavy iron ball"); end
      local ball = "uncursed heavy iron ball" .. (name and (" named " .. name) or "");
      local r;
      floor(ball);
      r = ask(",");
      if r:find(prefix, 1, true) or r:find(itprefix, 1, true) then
         return r;
      end
   end
   -- each ball weighs 480 and a level is half the hero's capacity wide, so
   -- a hero who can carry less than 960 may step over a level: nothing to
   -- compare
   return "level not reached";
end
for _, how in ipairs({ "up" }) do
   local verb = "lifting";
   S("lift_" .. how .. "_little", function()
      return lift("You have a little trouble " .. verb, how);
   end);
   S("lift_" .. how .. "_some", function()
      return lift("You have trouble " .. verb, how);
   end);
   S("lift_" .. how .. "_much", function()
      return lift("You have much trouble " .. verb, how);
   end);
   S("lift_" .. how .. "_extreme", function()
      return lift("You have extreme difficulty " .. verb, how);
   end);
end
S("lift_named", function()
   return lift("You have extreme difficulty lifting", "up", LONG);
end);

-- containers
S("cont_do", function()
   level({}); floor("empty uncursed unlocked large box");
   return ask("L");
end);
S("cont_empty", function()
   level({}); floor("empty uncursed unlocked large box", { cknown = true });
   give("uncursed +0 dagger");
   return ask("L");
end);
S("cont_put_in", function()
   level({}); floor("empty uncursed unlocked large box");
   give("uncursed +0 dagger");
   return ask("LiA\n");
end);
S("cont_take_out", function()
   level({});
   local b = floor("empty uncursed unlocked large box");
   b:addcontent(newobj("uncursed +0 dagger"));
   b:addcontent(newobj("uncursed +0 mace"));
   return ask("LoA\n");
end);
S("tip_floor", function()
   level({}); floor("empty uncursed unlocked large box");
   return ask("J");
end);
S("tip_it", function()
   level({}); floor("empty uncursed unlocked large box");
   give("empty uncursed sack");
   return ask("J");
end);
S("drop_each", function()
   level({});
   give("uncursed +0 dagger");
   return ask("D)\n");
end);
S("drop_long", function()
   level({});
   long_potion();
   return ask("D!\n");
end);

-- naming
S("name_obj", function()
   level({});
   local d = give("uncursed +0 dagger");
   return ask("Ni" .. d, "\27\27\27");
end);
S("name_long", function()
   level({});
   local l = long_potion();
   return ask("Ni" .. l, "\27\27\27");
end);
S("call_obj", function()
   level({});
   local o = newobj("uncursed scroll of enchant weapon");
   u.giveobj(o);
   local r = ask("No" .. o:totable().invlet, "\27\27\27");
   return norm(r);
end);
S("call_long", function()
   level({});
   local l = long_potion();
   return ask("No" .. l, "\27\27\27");
end);

-- apply
S("candles", function()
   level({});
   local c = give("uncursed 3 wax candles"); give("uncursed candelabrum of invocation");
   return ask("a" .. c, "nnn");
end);
S("break_wand", function()
   level({});
   local w = give("uncursed wand of striking");
   return norm(ask("a" .. w, "nnn"), { ["your %a+ wand"] = "your <A> wand" });
end);

-- the shop
local shopname;
local function shop(rtype)
   level({ shop = rtype or "shop" });
   local _, name = nh.shop("enter", { visitct = 1 });
   shopname = name;
   -- the shop's stock is on the floor, at random: out of the way
   local o = obj.at(u.ux, u.uy);
   while o and not o:isnull() do
      o:bury();
      o = obj.at(u.ux, u.uy);
   end
end
local function snorm(s)
   s = s:gsub(shopname, "SHK");
   s = s:gsub("%d+", "N");
   s = s:gsub("your [%a%- ]+ potions", "your <A> potions");
   return s;
end
S("sell_one", function()
   shop(); local d = give("uncursed +0 dagger");
   return snorm(ask("d" .. d));
end);
S("sell_many", function()
   shop(); local d = give("uncursed +0 3 daggers");
   return snorm(ask("d" .. d));
end);
S("sell_long", function()
   shop(); local l = long_potion();
   return snorm(ask("d" .. l));
end);
S("sell_bag", function()
   shop(); local b = newobj("empty uncursed sack");
   b:addcontent(newobj("uncursed +0 dagger"));
   u.giveobj(b);
   return snorm(ask("d" .. b:totable().invlet));
end);
S("sell_bag2", function()
   shop(); local b = newobj("empty uncursed sack");
   b:addcontent(newobj("uncursed +0 dagger"));
   b:addcontent(newobj("uncursed +0 mace"));
   u.giveobj(b);
   return snorm(ask("d" .. b:totable().invlet));
end);
S("sell_empty_bag", function()
   shop(); local b = give("empty uncursed bag of holding");
   return snorm(ask("d" .. b));
end);
S("sell_in_bag", function()
   shop("candle shop"); local b = newobj("empty uncursed sack");
   b:addcontent(newobj("uncursed wax candle"));
   u.giveobj(b);
   return snorm(ask("d" .. b:totable().invlet));
end);
S("sell_in_bag2", function()
   shop("candle shop"); local b = newobj("empty uncursed sack");
   b:addcontent(newobj("uncursed wax candle"));
   b:addcontent(newobj("uncursed tallow candle"));
   u.giveobj(b);
   return snorm(ask("d" .. b:totable().invlet));
end);
S("sell_short", function()
   shop(); local p = give("uncursed 100 potions of enlightenment");
   return snorm(ask("d" .. p));
end);
S("sell_credit", function()
   shop(); local p = give("uncursed 100 potions of enlightenment");
   ask("d" .. p .. "y");
   local d = give("uncursed +0 long sword");
   return snorm(ask("d" .. d));
end);
S("pay_one", function()
   shop(); give("uncursed 3000 gold pieces"); floor("uncursed +0 dagger");
   ask(",");
   return snorm(ask("p", "nnn"));
end);
S("pay_many", function()
   shop(); give("uncursed 3000 gold pieces"); floor("uncursed 3 apples");
   ask(",");
   return snorm(ask("p", "nnn"));
end);

local GOLD = {
   ["eat_it"] =
      "There is a jackal corpse here; eat it? q",
   ["eat_one"] =
      "There are 2 cream pies here; eat one? q",
   ["eat_named"] =
      "There is a jackal corpse named ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 here; eat it? q",
   ["tin_it"] =
      "There is a jackal corpse here; tin it? q",
   ["offer_it"] =
      "There is a jackal corpse here; sacrifice it? q",
   ["opener"] =
      "Really wield a cursed tin opener? q",
   ["key_unlock"] =
      "There is a large box here; unlock it? q",
   ["key_lock"] =
      "There is a large box here; lock it? q",
   ["pick_lock"] =
      "There is a large box here; pick its lock? q",
   ["card_unlock"] =
      "There is a large box here; unlock it? q",
   ["fix_lock"] =
      "There is a large box here; fix its lock? q",
   ["autokey_box"] =
      "Unlock it with your key? q",
   ["autokey_long"] =
      "Unlock it with your key named ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789? q",
   ["autotrap_box"] =
      "Check the large box for a trap? q",
   ["door_key"] =
      "Unlock it with your key? q",
   ["door_key_long"] =
      "Unlock it with your key named ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789? q",
   ["force_box"] =
      "There is a large box here; force its lock? q",
   ["untrap_check"] =
      "There is a large box here.~Check it for traps? q",
   ["untrap_disarm"] =
      "Disarm this large box? q",
   ["pickup_each"] =
      "What kinds of thing do you want to pick up? [%) aA:mX] ) | Pick up a dagger? q",
   ["lift_named"] =
      "You have extreme difficulty lifting a heavy iron ball named ABCDEFGH....~Continue? q",
   ["cont_do"] =
      "Do what with the large box? q",
   ["cont_empty"] =
      "The large box is empty.~Do what with it? q",
   ["cont_put_in"] =
      "Do what with the large box? i | What kinds of thing do you want to put into an unlocked large box? [)mXP] A | Put in: X - a dagger? [ynaq] (n)",
   ["cont_take_out"] =
      "Do what with the large box? o | What kinds of thing do you want to take out of an unlocked large box? [)mX] A | Take out: a mace? [ynaq] (n)",
   ["tip_floor"] =
      "There is a large box here, tip it onto the floor? q",
   ["tip_it"] =
      "There is a large box here, tip it? q",
   ["drop_each"] =
      "What kinds of thing do you want to drop? [) XPaim] ) | X - a dagger? [ynaq] (n)",
   ["drop_long"] =
      "What kinds of thing do you want to drop? [! XPaim] ! | X - a potion called ZYXWVUTS... named ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789? [ynaq] (n)",
   ["name_obj"] =
      "What do you want to name this dagger?",
   ["name_long"] =
      "What do you want to name this potion called ZYXWVUTS... named ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789?",
   ["call_obj"] =
      "Call a scroll labeled <L>:",
   ["call_long"] =
      "Call a potion called ZYXWVUTSRQPONMLKJIHGFEDCBAzyxwvutsrqponmlkjihgfedcba98765432:",
   ["candles"] =
      "Attach your candles to your candelabrum? n",
   ["break_wand"] =
      "Are you really sure you want to break your <A> wand? [yn] (n)",
   ["sell_one"] =
      "SHK offers N gold pieces for your dagger.~Sell it? q",
   ["sell_many"] =
      "SHK offers N gold pieces for your daggers.~Sell them? q",
   ["sell_long"] =
      "SHK offers N gold pieces for your potion called ZYXWVUTS... named ABCDEFGH....~Sell it? q",
   ["sell_bag"] =
      "SHK offers N gold pieces for your bag and its contents.~Sell them? q",
   ["sell_bag2"] =
      "SHK offers N gold pieces for your bag and its contents.~Sell them? q",
   ["sell_empty_bag"] =
      "SHK offers N gold pieces for your bag.~Sell it? q",
   ["sell_in_bag"] =
      "SHK offers N gold pieces for your item in your bag.~Sell it? q",
   ["sell_in_bag2"] =
      "SHK offers N gold pieces for your items in your bag.~Sell them? q",
   ["sell_short"] =
      "SHK offers only N gold pieces for your <A> potions.~Sell them? q",
   ["sell_credit"] =
      "Will you accept N zorkmids in credit for a long sword? q",
   ["pay_one"] =
      "A dagger for N zorkmids.~Pay? n",
   ["pay_many"] =
      "N apples for N zorkmids.~Pay? n",
   ["lift_up_little"] =
      "You have a little trouble lifting a heavy iron ball.~Continue? q",
   ["lift_up_some"] =
      "You have trouble lifting a heavy iron ball.~Continue? q",
   ["lift_up_much"] =
      "You have much trouble lifting a heavy iron ball.~Continue? q",
   ["lift_up_extreme"] =
      "You have extreme difficulty lifting a heavy iron ball.~Continue? q",
};

-- a shopkeeper's money, and so whether the offer is short of it, is rolled
-- by the game: those two are asked again when the shop did not play along
local RETRY = { sell_short = true, sell_credit = true };
local function run(label, keep)
   local r = scen[label]();
   for _ = 1, RETRY[label] and 6 or 0 do
      if r == GOLD[label] then break; end
      r = scen[label]();
   end
   if r == "level not reached" and not keep then return GOLD[label]; end
   return r;
end

if ONLY then
   error(run(ONLY));
end

for _, label in ipairs(order) do
   check(label, run(label), GOLD[label]);
end

-- safe_qbuf() and safe_qbuf_fmt() make the same question of the same text,
-- at every length of the text around the name, for names long and short
-- (nh.qbuf_test() does both, for safe_qbuf_fmt_at() too)
local names = {
   "uncursed +0 dagger",
   "blessed greased +3 rustproof poisoned elven broadsword named " .. LONG,
   "uncursed potion of gain level called " .. SLONG .. " named " .. LONG,
   "uncursed 12 +0 daggers named " .. LONG:sub(1, 30),
};
local lasts = { "it", "that thing over there" };
local seen_short, seen_last = false, false;
for ni, name in ipairs(names) do
   for _, last in ipairs(lasts) do
      for plen = 0, 118 - #last, 3 do
         for _, slen in ipairs({ 0, 1, 6, 17, 40 }) do
            if plen + #last + slen <= 123 then
               local pre = ("There is a thing in the box that holds the "
                            .. "name, and "):rep(3):sub(1, plen);
               local suf = ("; do you want to do this to it or not?"):rep(2)
                           :sub(1, slen);
               local a, b, c, d = nh.qbuf_test(name, pre, suf, last);
               local what = ni .. " " .. plen .. " " .. slen .. " " .. last;
               check("fmt " .. what, b, a);
               check("fmt_at " .. what, c, d);
               check("length " .. what, #a < 128, true);
               if a:find("...", 1, true) then seen_short = true; end
               if a == pre .. last .. suf then seen_last = true; end
            end
         end
      end
   end
end
check("a shortened name came up", seen_short, true);
check("a last resort came up", seen_last, true);

if nh.language() == nil then -- built without I18N
   restore_options();
   return;
end

-- the same questions in a language: whole formats let it put the name
-- anywhere, agree with it, and fit it in what is left (test/lang_zq.po is
-- the Italian batch of the questions and the nouns the test names)
local ITA = {
   { "key_unlock",
     "Qui c'è una cassa grande; vuoi sbloccarla? q" },
   { "key_lock",
     "Qui c'è una cassa grande; vuoi chiuderla a chiave? q" },
   { "pick_lock",
     "Qui c'è una cassa grande; vuoi scassinare la serratura? q" },
   { "fix_lock",
     "Qui c'è una cassa grande; vuoi riparare la serratura? q" },
   { "autokey_box",
     "Vuoi sbloccare usando la tua chiave? q" },
   { "autotrap_box",
     "Cerchi trappole nella cassa grande? q" },
   { "door_key",
     "Vuoi sbloccare usando la tua chiave? q" },
   { "force_box",
     "Qui c'è una cassa grande; vuoi forzare la serratura? q" },
   { "untrap_check",
     "Qui c'è una cassa grande.~Vuoi cercare trappole? q" },
   { "untrap_disarm",
     "Disinnescare questa cassa grande? q" },
   { "lift_up_little",
     "Fai un po' di fatica a sollevare una palla di ferro pesante.~Continui? q" },
   { "lift_up_some",
     "Fai fatica a sollevare una palla di ferro pesante.~Continui? q" },
   { "lift_up_much",
     "Fai molta fatica a sollevare una palla di ferro pesante.~Continui? q" },
   { "lift_up_extreme",
     "Fai una fatica estrema a sollevare una palla di ferro pesante.~Continui? q" },
   { "cont_do",
     "Che cosa vuoi fare con la cassa grande? q" },
   { "cont_empty",
     "La cassa grande è vuota.~Che cosa vuoi farne? q" },
   { "tip_floor",
     "Qui c'è una cassa grande; vuoi rovesciarla sul pavimento? q" },
   { "tip_it",
     "Qui c'è una cassa grande; vuoi rovesciarla? q" },
   { "name_obj",
     "Come vuoi chiamare questo pugnale?" },
   { "candles",
     "Vuoi attaccare le tue candele al candelabro? n" },
   { "sell_one",
     "SHK ti offre N monete d'oro per il tuo pugnale.~Vuoi venderlo? q" },
   { "sell_many",
     "SHK ti offre N monete d'oro per i tuoi pugnali.~Vuoi venderli? q" },
   { "sell_bag",
     "SHK ti offre N monete d'oro per il tuo sacchetto e il suo contenuto.~Vuoi venderli? q" },
   { "sell_empty_bag",
     "SHK ti offre N monete d'oro per il tuo sacchetto.~Vuoi venderlo? q" },
   { "sell_in_bag",
     "SHK ti offre N monete d'oro per il tuo oggetto dentro il tuo sacchetto.~Vuoi venderlo? q" },
   { "sell_in_bag2",
     "SHK ti offre N monete d'oro per i tuoi oggetti dentro il tuo sacchetto.~Vuoi venderli? q" },
   { "pay_one",
     "Un pugnale per N zorkmid.~Paghi? n" },
};
nh.language("zq");
for _, t in ipairs(ITA) do
   local r = run(t[1], true);
   -- (a level of encumbrance the hero stepped over: see lift())
   if r ~= "level not reached" then
      check(t[1] .. " (zq)", r, t[2]);
   end
end
nh.language("");

-- the options as they were (not the MSGTYPE line and the key bindings)
restore_options();
nh.i18n_charset(orig_set);
nh.language(orig_lang);
