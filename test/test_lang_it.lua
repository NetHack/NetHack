-- NetHack 5.0	test_lang_it.lua
-- Copyright (c) Gabriele Brosulo, 2026.
-- NetHack may be freely redistributed.  See license for details.

-- The shipped Italian catalog (dat/lang_it.po, installed with the game)
-- must load without dropping an entry, its grammar section must work, and
-- the names it has must come out in Italian.  The words are the
-- translators' to change: when they do, change the two names below.

if u.role ~= "Valkyrie" then
   error("test_lang_it.lua: the names below are a Valkyrie's; this game"
         .. " has a " .. u.role, 0);
end
local orig_iu = nh.get_config("implicit_uncursed");
local orig_ww = nh.get_config("wizweight");
nh.parse_config("OPTIONS=implicit_uncursed,!wizweight");
local orig_lang = nh.language();

local function check(what, got, want)
   if got ~= want then
      error(what .. ": got \"" .. tostring(got) .. "\", wanted \""
            .. tostring(want) .. "\"", 2);
   end
end

local lang, nbad = nh.language("it");
check("language(it)", lang, "it");
check("entries dropped at load", nbad, 0);

check("doname", obj.new("blessed +2 long sword"):doname(true),
      "una spada lunga benedetta +2");
check("xname, plural", obj.new("3 uncursed food rations"):xname(true),
      "razioni di cibo");
nh.language("");
check("English again", obj.new("blessed +2 long sword"):doname(true),
      "a blessed +2 long sword");
nh.language(orig_lang);
nh.parse_config("OPTIONS=" .. (orig_iu == "true" and "" or "!")
                .. "implicit_uncursed," .. (orig_ww == "true" and "" or "!")
                .. "wizweight");
