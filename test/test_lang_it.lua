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
-- messages with one object argument: the agreement follows the object, and
-- the verb glued on by Tobjnam() is cut
local sword = obj.new("uncursed +0 long sword");
local daggers = obj.new("2 uncursed +0 daggers");
u.giveobj(sword);
u.giveobj(daggers);
local function tob(o, v) return o:namefn("Tobjnam", v, true) end
local function yob(o, v) return o:namefn("Yobjnam2", v, true) end
check("Tobjnam, singular", nh.i18n_format("%s shattered!", tob(sword, "have")),
      "La spada lunga si \u{e8} frantumata!");
check("Tobjnam, plural", nh.i18n_format("%s shattered!", tob(daggers, "have")),
      "I pugnali si sono frantumati!");
check("Yobjnam2", nh.i18n_format("%s less effective.", yob(sword, "seem")),
      "La tua spada lunga sembra meno efficace.");
check("Yobjnam2, plural and count",
      nh.i18n_format("%s less effective.", yob(daggers, "seem")),
      "I tuoi 2 pugnali sembrano meno efficaci.");
check("yname", nh.i18n_format("You snuff out %s.",
                              sword:namefn("yname", nil, true)),
      "Spegni la tua spada lunga.");
check("yname, contracted",
      nh.i18n_format("The grease on %s washes off.",
                     sword:namefn("yname", nil, true)),
      "Il grasso sulla tua spada lunga viene lavato via.");
check("the, contracted",
      nh.i18n_format("A coating wears off %s.",
                     sword:namefn("thesimpleoname", nil, true)),
      "Un rivestimento si stacca dalla spada lunga.");
nh.language("");
check("English again", obj.new("blessed +2 long sword"):doname(true),
      "a blessed +2 long sword");
nh.language(orig_lang);
