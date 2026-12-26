-- NetHack 5.0	test_verbs.lua
-- Copyright (c) Gabriele Brosulo, 2026.
-- NetHack may be freely redistributed.  See license for details.

-- The sentences that were built from verb and adjective tables: erosion
-- ("Your sword rusts further!"), destruction of potions, scrolls, rings and
-- wands by fire, cold and lightning, the words of an attribute gain or loss
-- ("You feel very strong!"), poisoning.  Each is now picked, whole, from a
-- table of complete formats.
-- golden: GOLD below was recorded on the game before the tables existed;
-- every combination must still read the same, byte for byte.  The
-- messages come through the test hooks nh.erode_test(), nh.destroy_test(),
-- nh.attr_test(), nh.poison_test() and nh.poisontell_test(), which read
-- them back from the message history of the dump log.

local orig_lang = nh.language();
local orig_set = nh.i18n_charset();
nh.i18n_charset("utf8"); -- also where the port has another set
nh.language("");
-- no message may stop at --More--: hide them (the hooks read the history)
nh.parse_config('MSGTYPE=hide "^[A-Z][a-z]"');

local function check(what, got, want)
   if got ~= want then
      error(what .. ": got \"" .. tostring(got) .. "\", wanted \""
            .. tostring(want) .. "\"", 2);
   end
end

-- from include/obj.h and monst.h
local ERODE_BURN, ERODE_RUST, ERODE_ROT, ERODE_CORRODE, ERODE_CRACK = 0, 1, 2, 3, 4;
local EF_DESTROY, EF_VERBOSE = 2, 4;
local AD_FIRE, AD_COLD, AD_ELEC = 2, 3, 6;
local ATTR = { "strength", "intelligence", "wisdom", "dexterity",
               "constitution", "charisma" };

local lines = {};
local function add(key, msgs)
   lines[#lines + 1] = key .. " => " .. table.concat(msgs, " | ");
end

local function unique(msgs)
   local seen, out = {}, {};
   for _, m in ipairs(msgs) do
      if not seen[m] then seen[m] = true; out[#out + 1] = m; end
   end
   table.sort(out);
   return out;
end

u.clear_inventory();

-- erosion: [type] = { the object that is vulnerable, one that is not }
local ERODE = {
   [ERODE_BURN] = { "leather armor", "long sword" },
   [ERODE_RUST] = { "long sword", "leather armor" },
   [ERODE_ROT] = { "leather armor", "long sword" },
   [ERODE_CORRODE] = { "long sword", "leather armor" },
   [ERODE_CRACK] = { "crystal plate mail", "long sword" },
};
for _, owner in ipairs({ "you", "mon", "floor" }) do
   for type = 0, 4 do
      for _, plural in ipairs({ false, true }) do
         local vuln, other = ERODE[type][1], ERODE[type][2];
         local what = owner .. " type " .. type .. (plural and " plural" or " single");
         -- the subject is the object's name, or a plural one made up
         local o = { ostr = plural and (vuln .. "s") or nil };
         local function opts(extra)
            local r = { ostr = o.ostr };
            for k, v in pairs(extra) do r[k] = v; end
            return r;
         end
         for erosion = 0, 3 do
            local rc, m = nh.erode_test("uncursed " .. vuln, owner, type,
                                        EF_VERBOSE, opts({ erosion = erosion }));
            add(what .. " erosion " .. erosion .. " rc " .. rc, m);
            if erosion == 3 then
               rc, m = nh.erode_test("uncursed " .. vuln, owner, type,
                                     EF_VERBOSE + EF_DESTROY,
                                     opts({ erosion = 3 }));
               add(what .. " erosion 3 destroy rc " .. rc, m);
               if owner == "you" then
                  rc, m = nh.erode_test("uncursed " .. vuln, owner, type,
                                        EF_VERBOSE,
                                        opts({ erosion = 3, blind = true }));
                  add(what .. " erosion 3 blind rc " .. rc, m);
               end
            end
         end
         local rc, m = nh.erode_test("uncursed " .. other, owner, type,
                                     EF_VERBOSE,
                                     { ostr = plural and (other .. "s") or nil });
         add(what .. " not vulnerable rc " .. rc, m);
         rc, m = nh.erode_test("uncursed " .. vuln, owner, type, EF_VERBOSE,
                               opts({ proof = true, known = true }));
         add(what .. " proof known rc " .. rc, m);
         rc, m = nh.erode_test("uncursed " .. vuln, owner, type, EF_VERBOSE,
                               opts({ proof = true }));
         add(what .. " proof unknown rc " .. rc, m);
         rc, m = nh.erode_test("uncursed " .. vuln, owner, type, 0,
                               opts({ proof = true }));
         add(what .. " proof unknown quiet rc " .. rc, m);
      end
   end
end
-- a real stack
local rc, m = nh.erode_test("3 uncursed daggers", "you", ERODE_RUST, EF_VERBOSE,
                            { erosion = 1 });
add("you 3 daggers rc " .. rc, m);
rc, m = nh.erode_test("3 uncursed daggers", "mon", ERODE_RUST, EF_VERBOSE,
                      { erosion = 2 });
add("mon 3 daggers rc " .. rc, m);
rc, m = nh.erode_test("uncursed low boots", "you", ERODE_BURN, EF_VERBOSE,
                            { ostr = "boots", erosion = 1 });
add("you ostr boots rc " .. rc, m);
rc, m = nh.erode_test("uncursed low boots", "floor", ERODE_BURN, EF_VERBOSE,
                      { ostr = "the boots", erosion = 1 });
add("floor ostr the boots rc " .. rc, m);

-- destruction by cold, fire and lightning
local DESTROY = {
   { "potion of water", AD_COLD }, { "potion of water", AD_FIRE },
   { "potion of oil", AD_FIRE }, { "scroll of light", AD_FIRE },
   { "spellbook of force bolt", AD_FIRE }, { "ring of teleportation", AD_ELEC },
   { "wand of light", AD_ELEC },
};
for _, owner in ipairs({ "you", "mon" }) do
   for _, d in ipairs(DESTROY) do
      for qty = 1, 3 do
         local desc = "uncursed " .. (qty > 1 and (qty .. " ") or "") .. d[1];
         if qty > 1 then
            desc = desc:gsub("potion", "potions"):gsub("scroll", "scrolls");
         end
         if (qty == 1 or d[1]:find("potion") or d[1]:find("scroll")) then
            local msgs = nh.destroy_test(desc, owner, d[2],
                                         ({ 60, 200, 600 })[qty]);
            add(owner .. " " .. desc .. " dmg " .. d[2], unique(msgs));
         end
      end
   end
end
-- fire burns an object lying on the floor
for _, d in ipairs({ "scroll of light", "2 scrolls of light",
                     "spellbook of force bolt", "potion of water",
                     "2 potions of water", "potion of oil",
                     "2 potions of oil" }) do
   add("floor " .. d .. " burns",
       nh.destroy_test("uncursed " .. d, "floor", AD_FIRE, 1));
end

-- attribute gain and loss
for ndx = 0, 5 do
   for _, incr in ipairs({ 1, 2, -1, -2 }) do
      for mode = 0, 3 do
         local ok, m = nh.attr_test(ndx, incr, 0, mode);
         add("attr " .. ATTR[ndx + 1] .. " " .. incr .. " mode " .. mode
             .. " " .. tostring(ok), m);
      end
   end
   local ok, m = nh.attr_test(ndx, 1, 1, 0);
   add("attr " .. ATTR[ndx + 1] .. " silent " .. tostring(ok), m);
   ok, m = nh.attr_test(ndx, -1, -1, 0);
   add("attr " .. ATTR[ndx + 1] .. " conditional " .. tostring(ok), m);
end

-- poisoning: the subject, then what the poison does to each attribute
for _, reason in ipairs({ "dart", "spikes", "needle", "gas cloud", "arrow",
                          "arrows", "poison arrow", "poisoned blast of gas",
                          "The soldier ant's sting", "Orcus's sting",
                          "daggers", "long sword", "iron bars" }) do
   add("poisoned " .. reason, nh.poison_test(reason, 0));
end
for ndx = 0, 5 do
   for _, excl in ipairs({ true, false }) do
      for mode = 0, 1 do
         add("poisontell " .. ATTR[ndx + 1] .. " " .. tostring(excl)
             .. " mode " .. mode, nh.poisontell_test(ndx, excl, mode));
      end
   end
end

-- the messages of the game as it was before the tables, one case a line
local GOLD = [==[
you type 0 single erosion 0 rc 2 => Your leather armor smoulders!
you type 0 single erosion 1 rc 2 => Your leather armor smoulders further!
you type 0 single erosion 2 rc 2 => Your leather armor smoulders completely!
you type 0 single erosion 3 rc 0 => Your leather armor looks completely burnt.
you type 0 single erosion 3 destroy rc 3 => Your leather armor smoulders away!
you type 0 single erosion 3 blind rc 0 => Your leather armor feels completely burnt.
you type 0 single not vulnerable rc 0 => Your long sword is not affected by heat.
you type 0 single proof known rc 0 => Your leather armor is not affected by heat.
you type 0 single proof unknown rc 0 => Somehow, your leather armor is not affected by the heat.
you type 0 single proof unknown quiet rc 0 => Somehow, your leather armor is not affected by the heat.
you type 0 plural erosion 0 rc 2 => Your leather armors smoulder!
you type 0 plural erosion 1 rc 2 => Your leather armors smoulder further!
you type 0 plural erosion 2 rc 2 => Your leather armors smoulder completely!
you type 0 plural erosion 3 rc 0 => Your leather armors look completely burnt.
you type 0 plural erosion 3 destroy rc 3 => Your leather armors smoulder away!
you type 0 plural erosion 3 blind rc 0 => Your leather armors feel completely burnt.
you type 0 plural not vulnerable rc 0 => Your long swords are not affected by heat.
you type 0 plural proof known rc 0 => Your leather armors are not affected by heat.
you type 0 plural proof unknown rc 0 => Somehow, your leather armors are not affected by the heat.
you type 0 plural proof unknown quiet rc 0 => Somehow, your leather armors are not affected by the heat.
you type 1 single erosion 0 rc 2 => Your long sword rusts!
you type 1 single erosion 1 rc 2 => Your long sword rusts further!
you type 1 single erosion 2 rc 2 => Your long sword rusts completely!
you type 1 single erosion 3 rc 0 => Your long sword looks completely rusted.
you type 1 single erosion 3 destroy rc 3 => Your long sword rusts away!
you type 1 single erosion 3 blind rc 0 => Your long sword feels completely rusted.
you type 1 single not vulnerable rc 0 => Your leather armor is not affected by oxidation.
you type 1 single proof known rc 0 => Your long sword is not affected by oxidation.
you type 1 single proof unknown rc 0 => Somehow, your long sword is not affected by the oxidation.
you type 1 single proof unknown quiet rc 0 => Somehow, your long sword is not affected by the oxidation.
you type 1 plural erosion 0 rc 2 => Your long swords rust!
you type 1 plural erosion 1 rc 2 => Your long swords rust further!
you type 1 plural erosion 2 rc 2 => Your long swords rust completely!
you type 1 plural erosion 3 rc 0 => Your long swords look completely rusted.
you type 1 plural erosion 3 destroy rc 3 => Your long swords rust away!
you type 1 plural erosion 3 blind rc 0 => Your long swords feel completely rusted.
you type 1 plural not vulnerable rc 0 => Your leather armors are not affected by oxidation.
you type 1 plural proof known rc 0 => Your long swords are not affected by oxidation.
you type 1 plural proof unknown rc 0 => Somehow, your long swords are not affected by the oxidation.
you type 1 plural proof unknown quiet rc 0 => Somehow, your long swords are not affected by the oxidation.
you type 2 single erosion 0 rc 2 => Your leather armor rots!
you type 2 single erosion 1 rc 2 => Your leather armor rots further!
you type 2 single erosion 2 rc 2 => Your leather armor rots completely!
you type 2 single erosion 3 rc 0 => Your leather armor looks completely rotten.
you type 2 single erosion 3 destroy rc 3 => Your leather armor rots away!
you type 2 single erosion 3 blind rc 0 => Your leather armor feels completely rotten.
you type 2 single not vulnerable rc 0 => Your long sword is not affected by decay.
you type 2 single proof known rc 0 => Your leather armor is not affected by decay.
you type 2 single proof unknown rc 0 => Somehow, your leather armor is not affected by the decay.
you type 2 single proof unknown quiet rc 0 => Somehow, your leather armor is not affected by the decay.
you type 2 plural erosion 0 rc 2 => Your leather armors rot!
you type 2 plural erosion 1 rc 2 => Your leather armors rot further!
you type 2 plural erosion 2 rc 2 => Your leather armors rot completely!
you type 2 plural erosion 3 rc 0 => Your leather armors look completely rotten.
you type 2 plural erosion 3 destroy rc 3 => Your leather armors rot away!
you type 2 plural erosion 3 blind rc 0 => Your leather armors feel completely rotten.
you type 2 plural not vulnerable rc 0 => Your long swords are not affected by decay.
you type 2 plural proof known rc 0 => Your leather armors are not affected by decay.
you type 2 plural proof unknown rc 0 => Somehow, your leather armors are not affected by the decay.
you type 2 plural proof unknown quiet rc 0 => Somehow, your leather armors are not affected by the decay.
you type 3 single erosion 0 rc 2 => Your long sword corrodes!
you type 3 single erosion 1 rc 2 => Your long sword corrodes further!
you type 3 single erosion 2 rc 2 => Your long sword corrodes completely!
you type 3 single erosion 3 rc 0 => Your long sword looks completely corroded.
you type 3 single erosion 3 destroy rc 3 => Your long sword corrodes away!
you type 3 single erosion 3 blind rc 0 => Your long sword feels completely corroded.
you type 3 single not vulnerable rc 0 => Your leather armor is not affected by corrosion.
you type 3 single proof known rc 0 => Your long sword is not affected by corrosion.
you type 3 single proof unknown rc 0 => Somehow, your long sword is not affected by the corrosion.
you type 3 single proof unknown quiet rc 0 => Somehow, your long sword is not affected by the corrosion.
you type 3 plural erosion 0 rc 2 => Your long swords corrode!
you type 3 plural erosion 1 rc 2 => Your long swords corrode further!
you type 3 plural erosion 2 rc 2 => Your long swords corrode completely!
you type 3 plural erosion 3 rc 0 => Your long swords look completely corroded.
you type 3 plural erosion 3 destroy rc 3 => Your long swords corrode away!
you type 3 plural erosion 3 blind rc 0 => Your long swords feel completely corroded.
you type 3 plural not vulnerable rc 0 => Your leather armors are not affected by corrosion.
you type 3 plural proof known rc 0 => Your long swords are not affected by corrosion.
you type 3 plural proof unknown rc 0 => Somehow, your long swords are not affected by the corrosion.
you type 3 plural proof unknown quiet rc 0 => Somehow, your long swords are not affected by the corrosion.
you type 4 single erosion 0 rc 2 => Your crystal plate mail cracks!
you type 4 single erosion 1 rc 2 => Your crystal plate mail cracks further!
you type 4 single erosion 2 rc 2 => Your crystal plate mail cracks completely!
you type 4 single erosion 3 rc 0 => Your crystal plate mail looks completely cracked.
you type 4 single erosion 3 destroy rc 3 => Your crystal plate mail shatters!
you type 4 single erosion 3 blind rc 0 => Your crystal plate mail feels completely cracked.
you type 4 single not vulnerable rc 0 => Your long sword is not affected by impact.
you type 4 single proof known rc 0 => Your crystal plate mail is not affected by impact.
you type 4 single proof unknown rc 0 => Somehow, your crystal plate mail is not affected by the impact.
you type 4 single proof unknown quiet rc 0 => Somehow, your crystal plate mail is not affected by the impact.
you type 4 plural erosion 0 rc 2 => Your crystal plate mails crack!
you type 4 plural erosion 1 rc 2 => Your crystal plate mails crack further!
you type 4 plural erosion 2 rc 2 => Your crystal plate mails crack completely!
you type 4 plural erosion 3 rc 0 => Your crystal plate mails look completely cracked.
you type 4 plural erosion 3 destroy rc 3 => Your crystal plate mails shatters!
you type 4 plural erosion 3 blind rc 0 => Your crystal plate mails feel completely cracked.
you type 4 plural not vulnerable rc 0 => Your long swords are not affected by impact.
you type 4 plural proof known rc 0 => Your crystal plate mails are not affected by impact.
you type 4 plural proof unknown rc 0 => Somehow, your crystal plate mails are not affected by the impact.
you type 4 plural proof unknown quiet rc 0 => Somehow, your crystal plate mails are not affected by the impact.
mon type 0 single erosion 0 rc 2 => The newt's leather armor smoulders!
mon type 0 single erosion 1 rc 2 => The newt's leather armor smoulders further!
mon type 0 single erosion 2 rc 2 => The newt's leather armor smoulders completely!
mon type 0 single erosion 3 rc 0 => The newt's leather armor looks completely burnt.
mon type 0 single erosion 3 destroy rc 3 => The newt's leather armor smoulders away!
mon type 0 single not vulnerable rc 0 => The newt's long sword is not affected by heat.
mon type 0 single proof known rc 0 => The newt's leather armor is not affected by heat.
mon type 0 single proof unknown rc 0 => Somehow, the newt's leather armor is not affected by the heat.
mon type 0 single proof unknown quiet rc 0 => Somehow, the newt's leather armor is not affected by the heat.
mon type 0 plural erosion 0 rc 2 => The newt's leather armors smoulder!
mon type 0 plural erosion 1 rc 2 => The newt's leather armors smoulder further!
mon type 0 plural erosion 2 rc 2 => The newt's leather armors smoulder completely!
mon type 0 plural erosion 3 rc 0 => The newt's leather armors look completely burnt.
mon type 0 plural erosion 3 destroy rc 3 => The newt's leather armors smoulder away!
mon type 0 plural not vulnerable rc 0 => The newt's long swords are not affected by heat.
mon type 0 plural proof known rc 0 => The newt's leather armors are not affected by heat.
mon type 0 plural proof unknown rc 0 => Somehow, the newt's leather armors are not affected by the heat.
mon type 0 plural proof unknown quiet rc 0 => Somehow, the newt's leather armors are not affected by the heat.
mon type 1 single erosion 0 rc 2 => The newt's long sword rusts!
mon type 1 single erosion 1 rc 2 => The newt's long sword rusts further!
mon type 1 single erosion 2 rc 2 => The newt's long sword rusts completely!
mon type 1 single erosion 3 rc 0 => The newt's long sword looks completely rusted.
mon type 1 single erosion 3 destroy rc 3 => The newt's long sword rusts away!
mon type 1 single not vulnerable rc 0 => The newt's leather armor is not affected by oxidation.
mon type 1 single proof known rc 0 => The newt's long sword is not affected by oxidation.
mon type 1 single proof unknown rc 0 => Somehow, the newt's long sword is not affected by the oxidation.
mon type 1 single proof unknown quiet rc 0 => Somehow, the newt's long sword is not affected by the oxidation.
mon type 1 plural erosion 0 rc 2 => The newt's long swords rust!
mon type 1 plural erosion 1 rc 2 => The newt's long swords rust further!
mon type 1 plural erosion 2 rc 2 => The newt's long swords rust completely!
mon type 1 plural erosion 3 rc 0 => The newt's long swords look completely rusted.
mon type 1 plural erosion 3 destroy rc 3 => The newt's long swords rust away!
mon type 1 plural not vulnerable rc 0 => The newt's leather armors are not affected by oxidation.
mon type 1 plural proof known rc 0 => The newt's long swords are not affected by oxidation.
mon type 1 plural proof unknown rc 0 => Somehow, the newt's long swords are not affected by the oxidation.
mon type 1 plural proof unknown quiet rc 0 => Somehow, the newt's long swords are not affected by the oxidation.
mon type 2 single erosion 0 rc 2 => The newt's leather armor rots!
mon type 2 single erosion 1 rc 2 => The newt's leather armor rots further!
mon type 2 single erosion 2 rc 2 => The newt's leather armor rots completely!
mon type 2 single erosion 3 rc 0 => The newt's leather armor looks completely rotten.
mon type 2 single erosion 3 destroy rc 3 => The newt's leather armor rots away!
mon type 2 single not vulnerable rc 0 => The newt's long sword is not affected by decay.
mon type 2 single proof known rc 0 => The newt's leather armor is not affected by decay.
mon type 2 single proof unknown rc 0 => Somehow, the newt's leather armor is not affected by the decay.
mon type 2 single proof unknown quiet rc 0 => Somehow, the newt's leather armor is not affected by the decay.
mon type 2 plural erosion 0 rc 2 => The newt's leather armors rot!
mon type 2 plural erosion 1 rc 2 => The newt's leather armors rot further!
mon type 2 plural erosion 2 rc 2 => The newt's leather armors rot completely!
mon type 2 plural erosion 3 rc 0 => The newt's leather armors look completely rotten.
mon type 2 plural erosion 3 destroy rc 3 => The newt's leather armors rot away!
mon type 2 plural not vulnerable rc 0 => The newt's long swords are not affected by decay.
mon type 2 plural proof known rc 0 => The newt's leather armors are not affected by decay.
mon type 2 plural proof unknown rc 0 => Somehow, the newt's leather armors are not affected by the decay.
mon type 2 plural proof unknown quiet rc 0 => Somehow, the newt's leather armors are not affected by the decay.
mon type 3 single erosion 0 rc 2 => The newt's long sword corrodes!
mon type 3 single erosion 1 rc 2 => The newt's long sword corrodes further!
mon type 3 single erosion 2 rc 2 => The newt's long sword corrodes completely!
mon type 3 single erosion 3 rc 0 => The newt's long sword looks completely corroded.
mon type 3 single erosion 3 destroy rc 3 => The newt's long sword corrodes away!
mon type 3 single not vulnerable rc 0 => The newt's leather armor is not affected by corrosion.
mon type 3 single proof known rc 0 => The newt's long sword is not affected by corrosion.
mon type 3 single proof unknown rc 0 => Somehow, the newt's long sword is not affected by the corrosion.
mon type 3 single proof unknown quiet rc 0 => Somehow, the newt's long sword is not affected by the corrosion.
mon type 3 plural erosion 0 rc 2 => The newt's long swords corrode!
mon type 3 plural erosion 1 rc 2 => The newt's long swords corrode further!
mon type 3 plural erosion 2 rc 2 => The newt's long swords corrode completely!
mon type 3 plural erosion 3 rc 0 => The newt's long swords look completely corroded.
mon type 3 plural erosion 3 destroy rc 3 => The newt's long swords corrode away!
mon type 3 plural not vulnerable rc 0 => The newt's leather armors are not affected by corrosion.
mon type 3 plural proof known rc 0 => The newt's long swords are not affected by corrosion.
mon type 3 plural proof unknown rc 0 => Somehow, the newt's long swords are not affected by the corrosion.
mon type 3 plural proof unknown quiet rc 0 => Somehow, the newt's long swords are not affected by the corrosion.
mon type 4 single erosion 0 rc 2 => The newt's crystal plate mail cracks!
mon type 4 single erosion 1 rc 2 => The newt's crystal plate mail cracks further!
mon type 4 single erosion 2 rc 2 => The newt's crystal plate mail cracks completely!
mon type 4 single erosion 3 rc 0 => The newt's crystal plate mail looks completely cracked.
mon type 4 single erosion 3 destroy rc 3 => The newt's crystal plate mail shatters!
mon type 4 single not vulnerable rc 0 => The newt's long sword is not affected by impact.
mon type 4 single proof known rc 0 => The newt's crystal plate mail is not affected by impact.
mon type 4 single proof unknown rc 0 => Somehow, the newt's crystal plate mail is not affected by the impact.
mon type 4 single proof unknown quiet rc 0 => Somehow, the newt's crystal plate mail is not affected by the impact.
mon type 4 plural erosion 0 rc 2 => The newt's crystal plate mails crack!
mon type 4 plural erosion 1 rc 2 => The newt's crystal plate mails crack further!
mon type 4 plural erosion 2 rc 2 => The newt's crystal plate mails crack completely!
mon type 4 plural erosion 3 rc 0 => The newt's crystal plate mails look completely cracked.
mon type 4 plural erosion 3 destroy rc 3 => The newt's crystal plate mails shatters!
mon type 4 plural not vulnerable rc 0 => The newt's long swords are not affected by impact.
mon type 4 plural proof known rc 0 => The newt's crystal plate mails are not affected by impact.
mon type 4 plural proof unknown rc 0 => Somehow, the newt's crystal plate mails are not affected by the impact.
mon type 4 plural proof unknown quiet rc 0 => Somehow, the newt's crystal plate mails are not affected by the impact.
floor type 0 single erosion 0 rc 2 => The leather armor smoulders!
floor type 0 single erosion 1 rc 2 => The leather armor smoulders further!
floor type 0 single erosion 2 rc 2 => The leather armor smoulders completely!
floor type 0 single erosion 3 rc 0 => The leather armor looks completely burnt.
floor type 0 single erosion 3 destroy rc 3 => The leather armor smoulders away!
floor type 0 single not vulnerable rc 0 => 
floor type 0 single proof known rc 0 => 
floor type 0 single proof unknown rc 0 => Somehow, the leather armor is not affected by the heat.
floor type 0 single proof unknown quiet rc 0 => Somehow, the leather armor is not affected by the heat.
floor type 0 plural erosion 0 rc 2 => The leather armors smoulder!
floor type 0 plural erosion 1 rc 2 => The leather armors smoulder further!
floor type 0 plural erosion 2 rc 2 => The leather armors smoulder completely!
floor type 0 plural erosion 3 rc 0 => The leather armors look completely burnt.
floor type 0 plural erosion 3 destroy rc 3 => The leather armors smoulder away!
floor type 0 plural not vulnerable rc 0 => 
floor type 0 plural proof known rc 0 => 
floor type 0 plural proof unknown rc 0 => Somehow, the leather armors are not affected by the heat.
floor type 0 plural proof unknown quiet rc 0 => Somehow, the leather armors are not affected by the heat.
floor type 1 single erosion 0 rc 2 => The long sword rusts!
floor type 1 single erosion 1 rc 2 => The long sword rusts further!
floor type 1 single erosion 2 rc 2 => The long sword rusts completely!
floor type 1 single erosion 3 rc 0 => The long sword looks completely rusted.
floor type 1 single erosion 3 destroy rc 3 => The long sword rusts away!
floor type 1 single not vulnerable rc 0 => 
floor type 1 single proof known rc 0 => 
floor type 1 single proof unknown rc 0 => Somehow, the long sword is not affected by the oxidation.
floor type 1 single proof unknown quiet rc 0 => Somehow, the long sword is not affected by the oxidation.
floor type 1 plural erosion 0 rc 2 => The long swords rust!
floor type 1 plural erosion 1 rc 2 => The long swords rust further!
floor type 1 plural erosion 2 rc 2 => The long swords rust completely!
floor type 1 plural erosion 3 rc 0 => The long swords look completely rusted.
floor type 1 plural erosion 3 destroy rc 3 => The long swords rust away!
floor type 1 plural not vulnerable rc 0 => 
floor type 1 plural proof known rc 0 => 
floor type 1 plural proof unknown rc 0 => Somehow, the long swords are not affected by the oxidation.
floor type 1 plural proof unknown quiet rc 0 => Somehow, the long swords are not affected by the oxidation.
floor type 2 single erosion 0 rc 2 => The leather armor rots!
floor type 2 single erosion 1 rc 2 => The leather armor rots further!
floor type 2 single erosion 2 rc 2 => The leather armor rots completely!
floor type 2 single erosion 3 rc 0 => The leather armor looks completely rotten.
floor type 2 single erosion 3 destroy rc 3 => The leather armor rots away!
floor type 2 single not vulnerable rc 0 => 
floor type 2 single proof known rc 0 => 
floor type 2 single proof unknown rc 0 => Somehow, the leather armor is not affected by the decay.
floor type 2 single proof unknown quiet rc 0 => Somehow, the leather armor is not affected by the decay.
floor type 2 plural erosion 0 rc 2 => The leather armors rot!
floor type 2 plural erosion 1 rc 2 => The leather armors rot further!
floor type 2 plural erosion 2 rc 2 => The leather armors rot completely!
floor type 2 plural erosion 3 rc 0 => The leather armors look completely rotten.
floor type 2 plural erosion 3 destroy rc 3 => The leather armors rot away!
floor type 2 plural not vulnerable rc 0 => 
floor type 2 plural proof known rc 0 => 
floor type 2 plural proof unknown rc 0 => Somehow, the leather armors are not affected by the decay.
floor type 2 plural proof unknown quiet rc 0 => Somehow, the leather armors are not affected by the decay.
floor type 3 single erosion 0 rc 2 => The long sword corrodes!
floor type 3 single erosion 1 rc 2 => The long sword corrodes further!
floor type 3 single erosion 2 rc 2 => The long sword corrodes completely!
floor type 3 single erosion 3 rc 0 => The long sword looks completely corroded.
floor type 3 single erosion 3 destroy rc 3 => The long sword corrodes away!
floor type 3 single not vulnerable rc 0 => 
floor type 3 single proof known rc 0 => 
floor type 3 single proof unknown rc 0 => Somehow, the long sword is not affected by the corrosion.
floor type 3 single proof unknown quiet rc 0 => Somehow, the long sword is not affected by the corrosion.
floor type 3 plural erosion 0 rc 2 => The long swords corrode!
floor type 3 plural erosion 1 rc 2 => The long swords corrode further!
floor type 3 plural erosion 2 rc 2 => The long swords corrode completely!
floor type 3 plural erosion 3 rc 0 => The long swords look completely corroded.
floor type 3 plural erosion 3 destroy rc 3 => The long swords corrode away!
floor type 3 plural not vulnerable rc 0 => 
floor type 3 plural proof known rc 0 => 
floor type 3 plural proof unknown rc 0 => Somehow, the long swords are not affected by the corrosion.
floor type 3 plural proof unknown quiet rc 0 => Somehow, the long swords are not affected by the corrosion.
floor type 4 single erosion 0 rc 2 => The crystal plate mail cracks!
floor type 4 single erosion 1 rc 2 => The crystal plate mail cracks further!
floor type 4 single erosion 2 rc 2 => The crystal plate mail cracks completely!
floor type 4 single erosion 3 rc 0 => The crystal plate mail looks completely cracked.
floor type 4 single erosion 3 destroy rc 3 => The crystal plate mail shatters!
floor type 4 single not vulnerable rc 0 => 
floor type 4 single proof known rc 0 => 
floor type 4 single proof unknown rc 0 => Somehow, the crystal plate mail is not affected by the impact.
floor type 4 single proof unknown quiet rc 0 => Somehow, the crystal plate mail is not affected by the impact.
floor type 4 plural erosion 0 rc 2 => The crystal plate mails crack!
floor type 4 plural erosion 1 rc 2 => The crystal plate mails crack further!
floor type 4 plural erosion 2 rc 2 => The crystal plate mails crack completely!
floor type 4 plural erosion 3 rc 0 => The crystal plate mails look completely cracked.
floor type 4 plural erosion 3 destroy rc 3 => The crystal plate mails shatters!
floor type 4 plural not vulnerable rc 0 => 
floor type 4 plural proof known rc 0 => 
floor type 4 plural proof unknown rc 0 => Somehow, the crystal plate mails are not affected by the impact.
floor type 4 plural proof unknown quiet rc 0 => Somehow, the crystal plate mails are not affected by the impact.
you 3 daggers rc 2 => Your daggers rust further!
mon 3 daggers rc 2 => The newt's daggers rust completely!
you ostr boots rc 2 => Your boots smoulder further!
floor ostr the boots rc 2 => The boots smoulder further!
you uncursed potion of water dmg 3 => Your potion of water freezes and shatters!
you uncursed 2 potions of water dmg 3 => Both of your potions of water freeze and shatter! | One of your potions of water freezes and shatters!
you uncursed 3 potions of water dmg 3 => All of your potions of water freeze and shatter! | One of your potions of water freezes and shatters! | Some of your potions of water freeze and shatter!
you uncursed potion of water dmg 2 => Your potion of water boils and explodes!
you uncursed 2 potions of water dmg 2 => Both of your potions of water boil and explode! | One of your potions of water boils and explodes!
you uncursed 3 potions of water dmg 2 => All of your potions of water boil and explode! | One of your potions of water boils and explodes! | Some of your potions of water boil and explode!
you uncursed potion of oil dmg 2 => Your potion of oil ignites and explodes!
you uncursed 2 potions of oil dmg 2 => Both of your potions of oil ignite and explode! | One of your potions of oil ignites and explodes!
you uncursed 3 potions of oil dmg 2 => All of your potions of oil ignite and explode! | One of your potions of oil ignites and explodes! | Some of your potions of oil ignite and explode!
you uncursed scroll of light dmg 2 => Your scroll of light catches fire and burns!
you uncursed 2 scrolls of light dmg 2 => Both of your scrolls of light catch fire and burn! | One of your scrolls of light catches fire and burns!
you uncursed 3 scrolls of light dmg 2 => All of your scrolls of light catch fire and burn! | One of your scrolls of light catches fire and burns! | Some of your scrolls of light catch fire and burn!
you uncursed spellbook of force bolt dmg 2 => Your spellbook of force bolt catches fire and burns!
you uncursed ring of teleportation dmg 6 => Your ring of teleportation turns to dust and vanishes!
you uncursed wand of light dmg 6 => Your wand of light breaks apart and explodes!
mon uncursed potion of water dmg 3 => The newt's potion of water freezes and shatters!
mon uncursed 2 potions of water dmg 3 => Both of the newt's potions of water freeze and shatter! | One of the newt's potions of water freezes and shatters!
mon uncursed 3 potions of water dmg 3 => All of the newt's potions of water freeze and shatter! | One of the newt's potions of water freezes and shatters! | Some of the newt's potions of water freeze and shatter!
mon uncursed potion of water dmg 2 => The newt's potion of water boils and explodes!
mon uncursed 2 potions of water dmg 2 => Both of the newt's potions of water boil and explode! | One of the newt's potions of water boils and explodes!
mon uncursed 3 potions of water dmg 2 => All of the newt's potions of water boil and explode! | One of the newt's potions of water boils and explodes! | Some of the newt's potions of water boil and explode!
mon uncursed potion of oil dmg 2 => The newt's potion of oil ignites and explodes!
mon uncursed 2 potions of oil dmg 2 => Both of the newt's potions of oil ignite and explode! | One of the newt's potions of oil ignites and explodes!
mon uncursed 3 potions of oil dmg 2 => All of the newt's potions of oil ignite and explode! | One of the newt's potions of oil ignites and explodes! | Some of the newt's potions of oil ignite and explode!
mon uncursed scroll of light dmg 2 => The newt's scroll of light catches fire and burns!
mon uncursed 2 scrolls of light dmg 2 => Both of the newt's scrolls of light catch fire and burn! | One of the newt's scrolls of light catches fire and burns!
mon uncursed 3 scrolls of light dmg 2 => All of the newt's scrolls of light catch fire and burn! | One of the newt's scrolls of light catches fire and burns! | Some of the newt's scrolls of light catch fire and burn!
mon uncursed spellbook of force bolt dmg 2 => The newt's spellbook of force bolt catches fire and burns!
mon uncursed ring of teleportation dmg 6 => The newt's ring of teleportation turns to dust and vanishes!
mon uncursed wand of light dmg 6 => The newt's wand of light breaks apart and explodes!
floor scroll of light burns => The scroll of light catches fire and burns.
floor 2 scrolls of light burns => The scrolls of light catch fire and burn.
floor spellbook of force bolt burns => The spellbook of force bolt catches fire and burns.
floor potion of water burns => The potion of water boils and explodes.
floor 2 potions of water burns => The potions of water boil and explode.
floor potion of oil burns => The potion of oil catches light!
floor 2 potions of oil burns => The potions of oil catch light!
attr strength 1 mode 0 true => You feel strong!
attr strength 1 mode 1 false => You're already as strong as you can get.
attr strength 1 mode 2 false => You're currently as strong as you can get.
attr strength 1 mode 3 false => Your innate strength has improved.
attr strength 2 mode 0 true => You feel very strong!
attr strength 2 mode 1 false => You're already as strong as you can get.
attr strength 2 mode 2 false => You're currently as strong as you can get.
attr strength 2 mode 3 false => Your innate strength has improved.
attr strength -1 mode 0 true => You feel weak!
attr strength -1 mode 1 false => You're already as weak as you can get.
attr strength -1 mode 2 false => You're currently as weak as you can get.
attr strength -1 mode 3 false => Your innate strength has declined.
attr strength -2 mode 0 true => You feel very weak!
attr strength -2 mode 1 false => You're already as weak as you can get.
attr strength -2 mode 2 false => You're currently as weak as you can get.
attr strength -2 mode 3 false => Your innate strength has declined.
attr strength silent true => 
attr strength conditional true => You feel weak!
attr intelligence 1 mode 0 true => You feel smart!
attr intelligence 1 mode 1 false => You're already as smart as you can get.
attr intelligence 1 mode 2 false => You're currently as smart as you can get.
attr intelligence 1 mode 3 false => Your innate intelligence has improved.
attr intelligence 2 mode 0 true => You feel very smart!
attr intelligence 2 mode 1 false => You're already as smart as you can get.
attr intelligence 2 mode 2 false => You're currently as smart as you can get.
attr intelligence 2 mode 3 false => Your innate intelligence has improved.
attr intelligence -1 mode 0 true => You feel stupid!
attr intelligence -1 mode 1 false => You're already as stupid as you can get.
attr intelligence -1 mode 2 false => You're currently as stupid as you can get.
attr intelligence -1 mode 3 false => Your innate intelligence has declined.
attr intelligence -2 mode 0 true => You feel very stupid!
attr intelligence -2 mode 1 false => You're already as stupid as you can get.
attr intelligence -2 mode 2 false => You're currently as stupid as you can get.
attr intelligence -2 mode 3 false => Your innate intelligence has declined.
attr intelligence silent true => 
attr intelligence conditional true => You feel stupid!
attr wisdom 1 mode 0 true => You feel wise!
attr wisdom 1 mode 1 false => You're already as wise as you can get.
attr wisdom 1 mode 2 false => You're currently as wise as you can get.
attr wisdom 1 mode 3 false => Your innate wisdom has improved.
attr wisdom 2 mode 0 true => You feel very wise!
attr wisdom 2 mode 1 false => You're already as wise as you can get.
attr wisdom 2 mode 2 false => You're currently as wise as you can get.
attr wisdom 2 mode 3 false => Your innate wisdom has improved.
attr wisdom -1 mode 0 true => You feel foolish!
attr wisdom -1 mode 1 false => You're already as foolish as you can get.
attr wisdom -1 mode 2 false => You're currently as foolish as you can get.
attr wisdom -1 mode 3 false => Your innate wisdom has declined.
attr wisdom -2 mode 0 true => You feel very foolish!
attr wisdom -2 mode 1 false => You're already as foolish as you can get.
attr wisdom -2 mode 2 false => You're currently as foolish as you can get.
attr wisdom -2 mode 3 false => Your innate wisdom has declined.
attr wisdom silent true => 
attr wisdom conditional true => You feel foolish!
attr dexterity 1 mode 0 true => You feel agile!
attr dexterity 1 mode 1 false => You're already as agile as you can get.
attr dexterity 1 mode 2 false => You're currently as agile as you can get.
attr dexterity 1 mode 3 false => Your innate dexterity has improved.
attr dexterity 2 mode 0 true => You feel very agile!
attr dexterity 2 mode 1 false => You're already as agile as you can get.
attr dexterity 2 mode 2 false => You're currently as agile as you can get.
attr dexterity 2 mode 3 false => Your innate dexterity has improved.
attr dexterity -1 mode 0 true => You feel clumsy!
attr dexterity -1 mode 1 false => You're already as clumsy as you can get.
attr dexterity -1 mode 2 false => You're currently as clumsy as you can get.
attr dexterity -1 mode 3 false => Your innate dexterity has declined.
attr dexterity -2 mode 0 true => You feel very clumsy!
attr dexterity -2 mode 1 false => You're already as clumsy as you can get.
attr dexterity -2 mode 2 false => You're currently as clumsy as you can get.
attr dexterity -2 mode 3 false => Your innate dexterity has declined.
attr dexterity silent true => 
attr dexterity conditional true => You feel clumsy!
attr constitution 1 mode 0 true => You feel tough!
attr constitution 1 mode 1 false => You're already as tough as you can get.
attr constitution 1 mode 2 false => You're currently as tough as you can get.
attr constitution 1 mode 3 false => Your innate constitution has improved.
attr constitution 2 mode 0 true => You feel very tough!
attr constitution 2 mode 1 false => You're already as tough as you can get.
attr constitution 2 mode 2 false => You're currently as tough as you can get.
attr constitution 2 mode 3 false => Your innate constitution has improved.
attr constitution -1 mode 0 true => You feel fragile!
attr constitution -1 mode 1 false => You're already as fragile as you can get.
attr constitution -1 mode 2 false => You're currently as fragile as you can get.
attr constitution -1 mode 3 false => Your innate constitution has declined.
attr constitution -2 mode 0 true => You feel very fragile!
attr constitution -2 mode 1 false => You're already as fragile as you can get.
attr constitution -2 mode 2 false => You're currently as fragile as you can get.
attr constitution -2 mode 3 false => Your innate constitution has declined.
attr constitution silent true => 
attr constitution conditional true => You feel fragile!
attr charisma 1 mode 0 true => You feel charismatic!
attr charisma 1 mode 1 false => You're already as charismatic as you can get.
attr charisma 1 mode 2 false => You're currently as charismatic as you can get.
attr charisma 1 mode 3 false => Your innate charisma has improved.
attr charisma 2 mode 0 true => You feel very charismatic!
attr charisma 2 mode 1 false => You're already as charismatic as you can get.
attr charisma 2 mode 2 false => You're currently as charismatic as you can get.
attr charisma 2 mode 3 false => Your innate charisma has improved.
attr charisma -1 mode 0 true => You feel repulsive!
attr charisma -1 mode 1 false => You're already as repulsive as you can get.
attr charisma -1 mode 2 false => You're currently as repulsive as you can get.
attr charisma -1 mode 3 false => Your innate charisma has declined.
attr charisma -2 mode 0 true => You feel very repulsive!
attr charisma -2 mode 1 false => You're already as repulsive as you can get.
attr charisma -2 mode 2 false => You're currently as repulsive as you can get.
attr charisma -2 mode 3 false => Your innate charisma has declined.
attr charisma silent true => 
attr charisma conditional true => You feel repulsive!
poisoned dart => The dart was poisoned! | The poison doesn't seem to affect you.
poisoned spikes => The spikes were poisoned! | The poison doesn't seem to affect you.
poisoned needle => The needle was poisoned! | The poison doesn't seem to affect you.
poisoned gas cloud => The gas cloud was poisoned! | The poison doesn't seem to affect you.
poisoned arrow => The arrow was poisoned! | The poison doesn't seem to affect you.
poisoned arrows => The arrows were poisoned! | The poison doesn't seem to affect you.
poisoned poison arrow => The poison doesn't seem to affect you.
poisoned poisoned blast of gas => The poison doesn't seem to affect you.
poisoned The soldier ant's sting => The soldier ant's sting was poisoned! | The poison doesn't seem to affect you.
poisoned Orcus's sting => Orcus's sting was poisoned! | The poison doesn't seem to affect you.
poisoned daggers => The daggers were poisoned! | The poison doesn't seem to affect you.
poisoned long sword => The long sword was poisoned! | The poison doesn't seem to affect you.
poisoned iron bars => The iron bars were poisoned! | The poison doesn't seem to affect you.
poisontell strength true mode 0 => You feel weaker!
poisontell strength true mode 1 => You feel innately weaker!
poisontell strength false mode 0 => You feel weaker.
poisontell strength false mode 1 => You feel innately weaker.
poisontell intelligence true mode 0 => Your brain is on fire!
poisontell intelligence true mode 1 => Your brain is on fire!
poisontell intelligence false mode 0 => Your brain is on fire.
poisontell intelligence false mode 1 => Your brain is on fire.
poisontell wisdom true mode 0 => Your judgement is impaired!
poisontell wisdom true mode 1 => Your judgement is impaired!
poisontell wisdom false mode 0 => Your judgement is impaired.
poisontell wisdom false mode 1 => Your judgement is impaired.
poisontell dexterity true mode 0 => Your muscles won't obey you!
poisontell dexterity true mode 1 => Your muscles won't obey you!
poisontell dexterity false mode 0 => Your muscles won't obey you.
poisontell dexterity false mode 1 => Your muscles won't obey you.
poisontell constitution true mode 0 => You feel very sick!
poisontell constitution true mode 1 => You feel sick inside!
poisontell constitution false mode 0 => You feel very sick.
poisontell constitution false mode 1 => You feel sick inside.
poisontell charisma true mode 0 => You break out in hives!
poisontell charisma true mode 1 => You break out in hives!
poisontell charisma false mode 0 => You break out in hives.
poisontell charisma false mode 1 => You break out in hives.
]==];

local want = {};
for l in GOLD:gmatch("[^\n]+") do want[#want + 1] = l; end
check("number of cases", #lines, #want);
for i, l in ipairs(lines) do
   check("case " .. i, l, want[i]);
end

if nh.language() == nil then return; end -- built without I18N
-- with a language: test/lang_zv.po, a frozen copy of the Italian batch,
-- gives each sentence in its own words and agreement.  The expected text
-- is a female hero's: the test makes the hero female and puts it back.
local was_female = nh.i18n_female(true);
local lang, nbad = nh.language("zv");
check("language(zv)", lang, "zv");
check("entries dropped at load", nbad, 0);

local function first(m) return m[1]; end
local function it(what, got, want) check("zv " .. what, got, want); end
local function erode(desc, owner, type, flags, o)
   local _, m = nh.erode_test(desc, owner, type, flags, o);
   return first(m);
end
it("erosion, the hero's, first", erode("uncursed long sword", "you", ERODE_RUST,
   EF_VERBOSE, { erosion = 0 }), "La tua spada lunga si arrugginisce!");
it("erosion, further", erode("uncursed long sword", "you", ERODE_RUST,
   EF_VERBOSE, { erosion = 1 }), "La tua spada lunga si arrugginisce ulteriormente!");
it("erosion, completely", erode("uncursed long sword", "you", ERODE_RUST,
   EF_VERBOSE, { erosion = 2 }), "La tua spada lunga si arrugginisce completamente!");
it("erosion, as bad as it gets", erode("uncursed long sword", "you", ERODE_RUST,
   EF_VERBOSE, { erosion = 3 }), "La tua spada lunga sembra completamente arrugginita.");
it("erosion, felt", erode("uncursed long sword", "you", ERODE_RUST,
   EF_VERBOSE, { erosion = 3, blind = true }),
   "Al tatto, la tua spada lunga sembra completamente arrugginita.");
it("erosion, destroyed", erode("uncursed long sword", "you", ERODE_RUST,
   EF_VERBOSE + EF_DESTROY, { erosion = 3 }),
   "La tua spada lunga si sbriciola per la ruggine!");
it("erosion, burnt, elided article", erode("uncursed leather armor", "you",
   ERODE_BURN, EF_VERBOSE, { erosion = 1 }),
   "La tua armatura di cuoio si brucia ulteriormente!");
it("erosion, cracked", erode("uncursed crystal plate mail", "you", ERODE_CRACK,
   EF_VERBOSE + EF_DESTROY, { erosion = 3 }),
   "La tua armatura a piastre di cristallo va in frantumi!");
it("erosion, not vulnerable", erode("uncursed leather armor", "you",
   ERODE_RUST, EF_VERBOSE, {}), "La tua armatura di cuoio non risente dell'ossidazione.");
it("erosion, protected", erode("uncursed long sword", "you", ERODE_RUST,
   EF_VERBOSE, { proof = true }),
   "In qualche modo, la tua spada lunga non risente dell'ossidazione.");
it("erosion, several", erode("3 uncursed daggers", "you", ERODE_RUST,
   EF_VERBOSE, { erosion = 1 }), "I tuoi pugnali si arrugginiscono ulteriormente!");
-- one arrow: the word ends in "ia", which English takes for a plural
it("erosion, one, by the noun's number", erode("uncursed arrow", "you",
   ERODE_RUST, EF_VERBOSE, { erosion = 1 }),
   "La tua freccia si arrugginisce ulteriormente!");
it("erosion, a monster's", erode("uncursed long sword", "mon", ERODE_RUST,
   EF_VERBOSE, { erosion = 0 }), "La spada lunga del tritone si arrugginisce!");
it("erosion, a monster's, protected", erode("uncursed long sword", "mon",
   ERODE_RUST, EF_VERBOSE, { proof = true }),
   "In qualche modo, la spada lunga del tritone non risente dell'ossidazione.");
it("erosion, on the floor", erode("uncursed long sword", "floor", ERODE_RUST,
   EF_VERBOSE, { erosion = 0 }), "La spada lunga si arrugginisce!");
it("erosion, on the floor, elided", erode("uncursed leather armor", "floor",
   ERODE_ROT, EF_VERBOSE, { erosion = 3 }),
   "L'armatura di cuoio sembra completamente marcia.");

-- destruction: the messages that come out in many tries, as a sorted set
local function set(desc, owner, dmg, tries)
   local m = unique(nh.destroy_test(desc, owner, dmg, tries));
   return table.concat(m, " | ");
end
it("destroyed, one", set("uncursed potion of water", "you", AD_COLD, 60),
   "La tua pozione d'acqua si congela e va in frantumi!");
it("destroyed, some of several",
   set("uncursed 3 potions of water", "you", AD_FIRE, 600),
   "Alcune delle tue pozioni d'acqua bollono ed esplodono! | "
   .. "Tutte le tue pozioni d'acqua bollono ed esplodono! | "
   .. "Una delle tue pozioni d'acqua bolle ed esplode!");
it("destroyed, both of two",
   set("uncursed 2 scrolls of light", "you", AD_FIRE, 300),
   "Entrambe le tue pergamene di luce prendono fuoco e bruciano! | "
   .. "Una delle tue pergamene di luce prende fuoco e brucia!");
it("destroyed, masculine", set("uncursed ring of teleportation", "you", AD_ELEC, 60),
   "Il tuo anello di teletrasporto si riduce in polvere e svanisce!");
it("burnt on the floor", first(nh.destroy_test("uncursed 2 scrolls of light",
   "floor", AD_FIRE, 1)), "Le pergamene di luce prendono fuoco e bruciano.");

-- the words of an attribute
local function attr(ndx, incr, mode) local _, m = nh.attr_test(ndx, incr, 0, mode); return first(m); end
it("attribute, gain", attr(0, 1, 0), "Ti senti forte!");
it("attribute, big gain", attr(0, 2, 0), "Ti senti molto forte!");
it("attribute, gain, the hero's gender", attr(2, 1, 0), "Ti senti saggia!");
it("attribute, loss", attr(1, -1, 0), "Ti senti stupida!");
it("attribute, limit", attr(3, 1, 1), "Non puoi essere pi\u{f9} agile di cos\u{ec}.");
it("attribute, limit, bonus", attr(5, -1, 2),
   "Al momento non puoi essere pi\u{f9} ripugnante di cos\u{ec}.");
it("attribute, innate, a feminine word", attr(0, 1, 3),
   "La tua forza innata \u{e8} migliorata.");
it("attribute, innate, a masculine word", attr(5, -1, 3),
   "Il tuo carisma innato \u{e8} peggiorato.");

-- poison
local function poison(reason) return nh.poison_test(reason, 0)[1]; end
it("poison, a dart", poison("dart"), "Il dardo era avvelenato!");
it("poison, spikes", poison("spikes"), "Le punte erano avvelenate!");
-- one arrow in a hundred is made poisoned, and its name says so
local arrow;
repeat arrow = obj.new("arrow"); until arrow:totable().opoisoned == 0;
it("poison, a name from xname", poison(arrow:xname(true)),
   "La freccia era avvelenata!");
it("poison, a name that is not known", poison("The soldier ant's sting"),
   "The soldier ant's sting was poisoned!");
it("poisontell", nh.poisontell_test(4, true, 0)[1], "Ti senti molto male!");
it("poisontell, with a stop", nh.poisontell_test(1, false, 0)[1],
   "Il tuo cervello \u{e8} in fiamme.");
it("poisontell, the highest", nh.poisontell_test(0, true, 1)[1],
   "Ti senti pi\u{f9} debole nel profondo!");

nh.language("");
check("English again", erode("uncursed long sword", "you", ERODE_RUST,
   EF_VERBOSE, { erosion = 1 }), "Your long sword rusts further!");
nh.i18n_charset(orig_set);
nh.language(orig_lang);
nh.i18n_female(was_female);
