-- NetHack 5.0	test_rumors.lua
-- Copyright (c) Gabriele Brosulo, 2026.
-- NetHack may be freely redistributed.  See license for details.

-- The compiled data files (rumors, oracles, engrave, epitaph, data) come from
-- name.<lang> when a language is set and that file exists: the offsets the
-- reader uses must be those of the file it opened.  bogusmon stays English.
-- nh.randtext(kind[, arg]) returns one random entry:
--   "rumor", truth (1 true, -1 false, 0 either)
--   "oracle", special (true: the cheapskate text, made by makedefs)
--   "engrave", "epitaph", "bogusmon"

if nh.language() == nil then return; end -- built without I18N
local orig_lang = nh.language();

local function check(what, got, want)
   if got ~= want then
      error(what .. ": got \"" .. tostring(got) .. "\", wanted \""
            .. tostring(want) .. "\"", 2);
   end
end

-- crude but enough: an Italian entry has an accented letter or one of
-- these words; an English one has neither.  Measured on the source files
-- (2026-11-18): 5 of 787 Italian rumors and 3 of 787 English ones are
-- misjudged.  The first 24 words alone missed 1 Italian rumor in 18, and
-- 80 draws then fell under the 90% bar in about one run in five.
-- No "i", "ad" or "all": English "I", Latin "ad aerarium", English "all".
local words = { "che", "non", "di", "un", "una", "il", "gli", "nel", "sei",
                "ti", "tuo", "tua", "della", "dei", "nella", "sono", "hai",
                "puoi", "lo", "alla", "dal", "dalla", "nei", "sul",
                "le", "la", "per", "con", "si", "da", "dagli", "degli",
                "delle", "alle", "sulle", "sulla", "nell", "dell", "sull",
                "quel", "quella", "questo", "questa", "potrebbe",
                "potrebbero", "solo", "ha", "fa", "fanno", "hanno", "essere",
                "sempre", "mai", "tutto", "vuoi", "stai", "se", "e",
                "qualcosa", "quando", "tanto" };
local function italian(s)
   if s:find("\195[\160\168\169\172\178\185]") then
      return true;
   end
   for w in s:gmatch("%a+") do
      for _, it in ipairs(words) do
         if w:lower() == it then return true; end
      end
   end
   return false;
end

-- how many of n entries of one kind are non-empty and look Italian
local function sample(kind, arg, n)
   local full, ital = 0, 0;
   for i = 1, n do
      local s = nh.randtext(kind, arg);
      -- makedefs turns what it takes for non-ASCII into '#'
      if s:find("##", 1, true) then
         error(kind .. " has a mangled entry: " .. s);
      end
      if #s > 0 then full = full + 1; end
      if italian(s) then ital = ital + 1; end
   end
   return full, ital;
end

local N = 80;

-- English: untouched, whatever files exist
nh.language("en");
for _, k in ipairs({ { "rumor", 1 }, { "rumor", -1 }, { "oracle", false },
                     { "epitaph" }, { "engrave" }, { "bogusmon" } }) do
   local full, ital = sample(k[1], k[2], N);
   check(k[1] .. " non-empty, en", full, N);
   if ital > N / 10 then
      error(k[1] .. " in English looks Italian: " .. ital .. "/" .. N);
   end
end

-- the file names chosen in Italian
nh.language("it");
check("rumors, it", nh.datafile("rumors"), "rumors.it");
check("oracles, it", nh.datafile("oracles"), "oracles.it");
check("engrave, it", nh.datafile("engrave"), "engrave.it");
check("epitaph, it", nh.datafile("epitaph"), "epitaph.it");
check("bogusmon, it", nh.datafile("bogusmon"), "bogusmon");
check("data, it", nh.datafile("data"), "data.it");

-- entries come out of the Italian files
for _, k in ipairs({ { "rumor", 1 }, { "rumor", -1 }, { "oracle", false } }) do
   local full, ital = sample(k[1], k[2], N);
   check(k[1] .. " non-empty, it", full, N);
   if ital < N * 0.9 then
      error(k[1] .. " in Italian looks English: only " .. ital .. "/" .. N
            .. " look Italian");
   end
end

-- engravings and epitaphs keep a few entries (Elbereth, R.I.P.), so look
-- for particular ones: some Italian entries turn up, no English twin does
local function seen(kind, n)
   local got = {};
   for i = 1, n do got[nh.randtext(kind)] = true; end
   return got;
end
local function count(got, list)
   local c = 0;
   for _, e in ipairs(list) do
      if got[e] then c = c + 1; end
   end
   return c;
end
local engr = {
   { "Due pollici in su!", "Two thumbs up!" },
   { "Hai posta!", "You've got mail!" },
   { "La torta \195\168 una bugia", "The cake is a lie" },
   { "Ma figurati!", "As if!" },
   { "Frodo vive", "Frodo lives" },
   { "Non date da mangiare agli animali.", "Please don't feed the animals." },
};
local epit = {
   { "Riposa in pace", "Rest in peace" },
   { "Riposa In Pezzi", "Rest In Pieces" },
   { "Ops!", "Oops!" },
   { "Fuori a pranzo", "Out to Lunch" },
   { "VENDUTO", "SOLD" },
   { "Tornerò!", "I'll be back!" },
   { "Ci vediamo in Paradiso", "Meet me in Heaven" },
   { "Dov'\195\168 il mio rimborso?", "Where's my refund?" },
};
for _, t in ipairs({ { "engrave", engr, 600 }, { "epitaph", epit, 1500 } }) do
   local kind, pairs_, n = t[1], t[2], t[3];
   local it, en = {}, {};
   for _, p in ipairs(pairs_) do
      it[#it + 1] = p[1]; en[#en + 1] = p[2];
   end
   local got = seen(kind, n);
   if count(got, it) == 0 then
      error(kind .. " in Italian: none of the Italian entries came out");
   end
   if count(got, en) > 0 then
      error(kind .. " in Italian: an English entry came out");
   end
   nh.language("en");
   got = seen(kind, n);
   if count(got, en) == 0 then
      error(kind .. " in English: none of the English entries came out");
   end
   if count(got, it) > 0 then
      error(kind .. " in English: an Italian entry came out");
   end
   nh.language("it");
end
-- hallucinatory monsters are English in every language
do
   local _, ital = sample("bogusmon", nil, N);
   if ital > N / 10 then
      error("bogusmon in Italian looks Italian: " .. ital .. "/" .. N);
   end
end

-- a language without the files, and back to English
nh.language("zz");
check("rumors, zz", nh.datafile("rumors"), "rumors");
check("data, zz", nh.datafile("data"), "data");
do
   local full, ital = sample("rumor", 0, N);
   check("rumor non-empty, zz", full, N);
   if ital > N / 10 then error("rumor in zz looks Italian"); end
end
nh.language("en");
do
   local full, ital = sample("oracle", false, N);
   check("oracle non-empty, en again", full, N);
   if ital > N / 10 then error("oracle in English again looks Italian"); end
   full, ital = sample("rumor", 1, N);
   check("rumor non-empty, en again", full, N);
   if ital > N / 10 then error("rumor in English again looks Italian"); end
end

-- The Oracle's used-record list is saved as offsets into the oracles file,
-- and the language is not saved: after a restore in another language the
-- offsets are those of the other file.  nh.oraclelist(op) acts on that list
-- (reset, load, use, stale, check).  A consultation starts afresh when an
-- offset is not a record of the file now in use, and keeps the list when
-- all of them are.
do
   local full;
   nh.language("en");
   nh.oraclelist("reset");
   full = nh.oraclelist("load");
   if full < 3 then error("oracle list, en: too few records: " .. full); end
   check("oracle list fresh is not stale", nh.oraclelist("stale"), 0);
   nh.oraclelist("use"); nh.oraclelist("use");
   check("two records used", nh.oraclelist("check"), full - 2);
   -- same language: the list stays as it was
   check("same language, not stale", nh.oraclelist("stale"), 0);
   check("same language, kept", nh.oraclelist("check"), full - 2);
   -- saved in English, restored in Italian: the offsets are the English ones
   nh.language("it");
   check("other language, stale", nh.oraclelist("stale"), 1);
   check("other language, restarted", nh.oraclelist("check"), 0);
   check("restarted list is fresh", nh.oraclelist("load"), full);
   check("restarted list is not stale", nh.oraclelist("stale"), 0);
   nh.oraclelist("use");
   check("Italian list, kept", nh.oraclelist("check"), full - 1);
   -- and back
   nh.language("en");
   check("Italian list in English, stale", nh.oraclelist("stale"), 1);
   check("Italian list in English, restarted", nh.oraclelist("check"), 0);
   nh.oraclelist("reset");
end

-- a port that cannot display UTF-8 gets the entries in its own character
-- set: no letter of two bytes is left, and accented ones do turn up
local orig_set = nh.i18n_charset();
nh.language("it");
nh.i18n_charset("cp437");
for _, k in ipairs({ { "rumor", 1 }, { "rumor", -1 }, { "oracle", false },
                     { "epitaph" }, { "engrave" } }) do
   local accents = 0;
   for i = 1, 200 do
      local s = nh.randtext(k[1], k[2]);
      if s:find("\195") then
         error(k[1] .. " in cp437 has a UTF-8 letter: " .. s);
      end
      -- a, e, o and u with a grave accent
      if s:find("[\x85\x8a\x95\x97]") then accents = accents + 1; end
   end
   if accents == 0 then
      error(k[1] .. " in cp437: no accented letter in 200 entries");
   end
end
nh.i18n_charset(orig_set);

-- wipeout_text() rubs out single bytes of ASCII text, as always, and a
-- character of several bytes whole, to one '?', so an Italian engraving
-- stays valid UTF-8
local function valid(s)
   local off = 0;
   while off < #s do
      local cp, n = nh.utf8_decode(s, off);
      if cp == 0xFFFD then return false; end
      off = off + n;
   end
   return true;
end
local was = nh.utf8_text(true); -- not so on every system
check("wipeout, ASCII, as it was", nh.wipeout_text("Elbereth", 3, 7),
      "E|bere?n");
for seed = 1, 200 do
   local s = nh.wipeout_text(
      "Qui gi\u{e0} pass\u{f2} l'eroe, perch\u{e9} c'\u{e8}", 6, seed);
   if not valid(s) then
      error("wipeout, seed " .. seed .. ": not valid UTF-8: " .. s);
   end
end
check("wipeout, an accented letter whole", nh.wipeout_text("\u{e8}", 1, 1),
      "?");
-- a byte which is part of no character is a letter typed in a code page:
-- that letter only
check("wipeout, one byte", nh.wipeout_text("perch\x82", 1, 5), "perch?");
check("wipeout, one byte of two", nh.wipeout_text("\x8a\x85", 1, 3), "\x8a?");
nh.utf8_text(was);

nh.language(orig_lang);
