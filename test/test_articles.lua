-- NetHack 5.0	test_articles.lua
-- Copyright (c) Gabriele Brosulo, 2026.
-- NetHack may be freely redistributed.  See license for details.

-- Test the possessive and article family with a language: yname() and
-- friends put the language's "your" (or the owner) in front of a noun
-- phrase, aobjnam() counts with the catalog's template, makeplural() and
-- makesingular() take the other form from the catalog, and name functions
-- are checked with the English text of a phrase when code compares it.
-- test/lang_zi.po has the rules and the nouns (see test/README.md).
-- The English rows are a Valkyrie's (a Priest would see the B/U/C that
-- paydoname() shows), so the test stops at once for any other role.

if u.role ~= "Valkyrie" then
   error("test_articles.lua: the names below are a Valkyrie's; this game"
         .. " has a " .. u.role, 0);
end
local orig_lang = nh.language();
local orig_set = nh.i18n_charset();
nh.i18n_charset("utf8"); -- also where the port has another set

local function check(what, got, want)
   if got ~= want then
      error(what .. ": got \"" .. tostring(got) .. "\", wanted \""
            .. tostring(want) .. "\"", 2);
   end
end

-- English first: the family does what it always did
nh.language("");
local dag = obj.new("uncursed +0 dagger");
local function eng(o, what, want, verb)
   check("English " .. what, o:namefn(what, verb, true), want);
end
eng(dag, "yname", "the dagger");
eng(dag, "Yname2", "The dagger");
eng(dag, "ysimple_name", "the dagger");
eng(dag, "aobjnam", "dagger", nil);
eng(dag, "yobjnam", "the dagger glows", "glow");
eng(dag, "Tobjnam", "The dagger glows", "glow");
local second = dag:namefn("mshot_xname", nil, true, 2);
check("English volley", second, "the 2nd dagger");
check("English volley, an()", nh.an(second), "the 2nd dagger");
check("English makeplural", nh.makeplural("dagger"), "daggers");
check("English makesingular", nh.makesingular("daggers"), "dagger");

if nh.language() == nil then return; end -- built without I18N
local lang, nbad = nh.language("zi");
check("language(zi)", lang, "zi");

-- not carried, not owned: the definite article
local sword = obj.new("uncursed +0 long sword");
check("yname, floor", sword:namefn("yname", nil, true), "la spada lunga");
check("Yname2, floor", sword:namefn("Yname2", nil, true), "La spada lunga");
check("an() of a definite phrase", nh.an(sword:namefn("yname", nil, true)),
      "la spada lunga");
check("ysimple_name, floor", sword:namefn("ysimple_name", nil, true),
      "la spada lunga");
check("Tobjnam", sword:namefn("Tobjnam", "glow", true),
      "La spada lunga glows");
check("aobjnam, one", sword:namefn("aobjnam", nil, true), "spada lunga");
-- the verb stays English, glued after the phrase, as the formatter expects
check("yobjnam, floor", sword:namefn("yobjnam", "glow", true),
      "la spada lunga glows");
check("format drops the glued verb",
      nh.i18n_format("Your %s is trapped!",
                     sword:namefn("yobjnam", "glow", true)),
      "La tua spada lunga \u{e8} intrappolata!");

-- carried: the possessive
u.giveobj(sword);
check("yname, carried", sword:namefn("yname", nil, true), "la tua spada lunga");
check("Yname2, carried", sword:namefn("Yname2", nil, true),
      "La tua spada lunga");
check("ysimple_name, carried", sword:namefn("ysimple_name", nil, true),
      "la tua spada lunga");
check("Ysimple_name2, carried", sword:namefn("Ysimple_name2", nil, true),
      "La tua spada lunga");
check("yobjnam, carried", sword:namefn("yobjnam", "glow", true),
      "la tua spada lunga glows");
check("Yobjnam2, carried", sword:namefn("Yobjnam2", "glow", true),
      "La tua spada lunga glows");

local daggers = obj.new("12 uncursed +0 daggers");
u.giveobj(daggers);
check("yname, plural", daggers:namefn("yname", nil, true), "i tuoi pugnali");
check("aobjnam, count", daggers:namefn("aobjnam", "glow", true),
      "12 pugnali glow");
check("yobjnam, count and possessive", daggers:namefn("yobjnam", "glow", true),
      "i tuoi 12 pugnali glow");
check("the() of a counted phrase",
      nh.i18n_format("zg1 %s", daggers:namefn("aobjnam", "glow", true)),
      "dei 12 pugnali");

-- the owner: Izchak's dagger, the kitten's dagger
nh.i18n_note("pugnale", 0, 0, 0);
check("owner, shopkeeper", nh.i18n_owned("Izchak's ", false, "pugnale"),
      "il pugnale di Izchak");
nh.i18n_note("il gattino", 0, 0, 3);
check("owner, monster in the language",
      nh.i18n_owned("il gattino's ", true, "pugnale glows"),
      "il pugnale del gattino glows");
-- the article that depends on the next letters is found again too
nh.i18n_note("scudo", 0, 0, 0);
local shield = nh.i18n_owned("Izchak's ", false, "scudo");
check("owner, an article by the next letters", shield, "lo scudo di Izchak");
check("that phrase behind a preposition", nh.i18n_format("zg2 %s", shield),
      "dello scudo di Izchak");
local _, r = nh.i18n_owned("your kitten's ", true, "pugnale");
check("owner, monster in English: all English", r, -1);
local _, r2 = nh.i18n_owned("your ", false, "gizmo");
check("not a phrase of the language: English", r2, 0);
local _, r2m = nh.i18n_owned("il gattino's ", true, "gizmo");
check("not a phrase, a monster's: all English", r2m, -1);
nh.i18n_note("spada lunga", 1, 0, 0);
local s3, r3 = nh.i18n_owned("", false, "spada lunga");
check("no owner word", s3 .. r3, "spada lunga1");

-- plural and singular from the catalog; anything else as English
nh.i18n_note("zzz", 0, 0, 0);
check("plural from the catalog", nh.makeplural(sword:namefn("cxname", nil, true)),
      "spade lunghe");
check("singular from the catalog",
      nh.makesingular(daggers:namefn("cxname", nil, true)), "pugnale");
check("plural of a plural is itself",
      nh.makeplural(daggers:namefn("cxname", nil, true)), "pugnali");
check("plural of what is not a phrase", nh.makeplural("gizmo"), "gizmos");
check("simpleonames", daggers:namefn("simpleonames", nil, true), "pugnali");
check("ansimpleoname", sword:namefn("ansimpleoname", nil, true),
      "una spada lunga");
check("thesimpleoname", sword:namefn("thesimpleoname", nil, true),
      "la spada lunga");

-- the English name of a phrase, for lookups and comparisons
check("english of a noun", nh.i18n_english(sword:namefn("cxname", nil, true)),
      "long sword");
check("english of a phrase with an article",
      nh.i18n_english(sword:namefn("yname", nil, true)), "long sword");
check("english of doname", nh.i18n_english(sword:doname(true)), "long sword");
check("english of the plural", nh.i18n_english(daggers:doname(true)),
      "dagger");
check("english of nothing", nh.i18n_english("gizmo"), nil);

-- callers that compared English text: killer names stay English, the
-- decorations paydoname() adds are templates, a unique item gets "the"
check("killer_xname is English", sword:namefn("killer_xname"),
      "a long sword");
local chest = obj.new("chest");
chest:addcontent(obj.new("dagger"));
check("paydoname, your", chest:namefn("paydoname"),
      "il contenuto della tua cassa");
local bell = obj.new("Bell of Opening");
check("ansimpleoname, unique", bell:namefn("ansimpleoname", nil, true),
      "la Campana dell'Apertura");
check("ansimpleoname, not unique", obj.new("chest"):namefn("ansimpleoname",
      nil, true), "una cassa");

-- no language: back to English, byte for byte
nh.language("");
check("English paydoname", chest:namefn("paydoname"),
      "the contents of your chest");
check("English ansimpleoname, unique",
      bell:namefn("ansimpleoname", nil, true), "the Bell of Opening");
check("English again, yname", sword:namefn("yname", nil, true),
      "your long sword");
check("English again, yobjnam", daggers:namefn("yobjnam", "glow", true),
      "your 12 daggers glow");

nh.i18n_charset(orig_set);
nh.language(orig_lang);
