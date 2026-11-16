-- The shipped Italian catalog (dat/lang_it.po, installed with the game)
-- must load without dropping an entry, its grammar section must work, and
-- the names it has must come out in Italian.  The words are the
-- translators' to change: when they do, change the two names below.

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
-- what the catalog has no noun for stays wholly English
check("untranslated", obj.new("uncursed +0 pick-axe"):doname(true),
      "a +0 pick-axe");

nh.language("");
check("English again", obj.new("blessed +2 long sword"):doname(true),
      "a blessed +2 long sword");
nh.language(orig_lang);
