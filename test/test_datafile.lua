-- NetHack 5.0	test_datafile.lua
-- Copyright (c) Gabriele Brosulo, 2026.
-- NetHack may be freely redistributed.  See license for details.

-- A translated data file is named <file>.<lang>; the game opens it when a
-- language is set and it exists, and the plain <file> otherwise.
-- nh.datafile(name) returns the name that would be opened.  Needs the
-- Italian data files installed (make install puts them in the playground)
-- and test/lang_zz.po copied in, as test/README.md says.

if nh.language() == nil then return; end -- built without I18N
local orig_lang = nh.language();

local function check(what, got, want)
   if got ~= want then
      error(what .. ": got \"" .. tostring(got) .. "\", wanted \""
            .. tostring(want) .. "\"", 2);
   end
end

-- no language: the plain names, whatever files exist
nh.language("en");
check("no language", nh.language(), "");
check("help, no language", nh.datafile("help"), "help");
check("hh, no language", nh.datafile("hh"), "hh");
check("missing, no language", nh.datafile("nosuchfile"), "nosuchfile");

-- the shipped Italian files
local lang = nh.language("it");
check("language(it)", lang, "it");
for _, f in ipairs({ "help", "hh", "history", "opthelp", "optmenu",
                     "wizhelp", "usagehlp", "keyhelp" }) do
   check(f .. ", it", nh.datafile(f), f .. ".it");
end
-- no translation shipped: English
check("license, it", nh.datafile("license"), "license");
check("missing, it", nh.datafile("nosuchfile"), "nosuchfile");
-- a path is not a data file name
check("path, it", nh.datafile("/tmp/help"), "/tmp/help");
check("empty, it", nh.datafile(""), "");

-- a language with a catalog but no translated files falls back
lang = nh.language("zz");
check("language(zz)", lang, "zz");
check("help, zz", nh.datafile("help"), "help");
check("hh, zz", nh.datafile("hh"), "hh");

-- back to English again
nh.language("en");
check("help, en again", nh.datafile("help"), "help");

nh.language(orig_lang);
