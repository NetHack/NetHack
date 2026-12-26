-- NetHack 5.0	test_words.lua
-- Copyright (c) Gabriele Brosulo, 2026.
-- NetHack may be freely redistributed.  See license for details.

-- Test the words the game produces that are neither objects nor monsters:
-- body parts (body_part(), mbodypart()), colors (hcolor(), rndcolor()),
-- liquids (hliquid()), surfaces (surface(), ceiling(), waterbody_name()),
-- trap names (trapname()), currency (currency()) and the names of garment
-- kinds (gloves_simple_name() and its kin).  With a language that has a
-- grammar section each returns the language's word, registered like a noun
-- phrase so that directives (%{your}s, %{1:o|a|i|e}, %{=1}2$s) work on it;
-- a word with no good entry stays English, whole.
--
-- golden: what each producer says with no language, recorded on the game
-- as it was before any language code touched it, and the same with a
-- catalog that has no grammar section.  The random words of hallucination
-- are checked as members of the lists in the source.  test/lang_zn.po has
-- the Italian rules and words (see test/README.md).

local orig_lang = nh.language();
local orig_set = nh.i18n_charset();
nh.i18n_charset("utf8"); -- also where the port has another set

local function check(what, got, want)
   if got ~= want then
      error(what .. ": got \"" .. tostring(got) .. "\", wanted \""
            .. tostring(want) .. "\"", 2);
   end
end

local function member(what, got, set)
   for _, w in ipairs(set) do
      if w == got then return; end
   end
   error(what .. ": \"" .. tostring(got) .. "\" is not one of the words",
         2);
end

-- the 19 body parts of the hero and of 32 kinds of monster, in the order
-- ARM EYE FACE FINGER FINGERTIP FOOT HAND HANDED HEAD LEG LIGHT_HEADED NECK
-- SPINE TOE HAIR BLOOD LUNG NOSE STOMACH
local body = {
 ["HERO"] = {
   "arm", "eye", "face", "finger", "fingertip", "foot",
   "hand", "handed", "head", "leg", "light headed", "neck",
   "spine", "toe", "hair", "blood", "lung", "nose",
   "stomach",
 },
 ["kitten"] = {
   "foreleg", "eye", "face", "foreclaw", "claw tip", "rear paw",
   "paw", "pawed", "head", "rear leg", "light headed", "neck",
   "spine", "rear claw tip", "fur", "blood", "lung", "nose",
   "stomach",
 },
 ["jackal"] = {
   "foreleg", "eye", "face", "foreclaw", "claw tip", "rear paw",
   "paw", "pawed", "head", "rear leg", "light headed", "neck",
   "spine", "rear claw tip", "fur", "blood", "lung", "nose",
   "stomach",
 },
 ["yeti"] = {
   "arm", "eye", "face", "finger", "fingertip", "foot",
   "hand", "handed", "head", "leg", "light headed", "neck",
   "spine", "toe", "hair", "blood", "lung", "nose",
   "stomach",
 },
 ["forest centaur"] = {
   "arm", "eye", "face", "finger", "fingertip", "rear hoof",
   "hand", "handed", "head", "rear leg", "light headed", "neck",
   "backbone", "rear hoof tip", "mane", "blood", "lung", "nose",
   "stomach",
 },
 ["bat"] = {
   "forelimb", "eye", "face", "foreclaw", "claw tip", "rear claw",
   "foreclaw", "clawed", "head", "rear limb", "light headed", "neck",
   "spine", "rear claw tip", "fur", "blood", "lung", "nose",
   "stomach",
 },
 ["jellyfish"] = {
   "tentacle", "dark spot", "front", "tentacle", "pseudopod extremity", "tentacle",
   "tentacle", "grasped", "cerebral area", "lower pseudopod", "viscous", "middle",
   "surface", "tentacle", "ripples", "juices", "surface", "sensor",
   "stomach",
 },
 ["raven"] = {
   "wing", "eye", "face", "wing", "wing tip", "foot",
   "wing", "winged", "head", "leg", "light headed", "neck",
   "spine", "toe", "feathers", "blood", "lung", "bill",
   "stomach",
 },
 ["cockatrice"] = {
   "wing", "eye", "face", "wing", "wing tip", "foot",
   "wing", "winged", "head", "leg", "light headed", "neck",
   "spine", "toe", "scales", "blood", "lung", "bill",
   "stomach",
 },
 ["white unicorn"] = {
   "foreleg", "eye", "face", "forehoof", "hoof tip", "rear hoof",
   "forehoof", "hooved", "head", "rear leg", "light headed", "neck",
   "backbone", "rear hoof tip", "mane", "blood", "lung", "nose",
   "stomach",
 },
 ["vampire lord"] = {
   "arm", "eye", "face", "finger", "fingertip", "foot",
   "hand", "handed", "head", "leg", "light headed", "neck",
   "spine", "toe", "hair", "blood", "lung", "nose",
   "stomach",
 },
 ["gnome lord"] = {
   "arm", "eye", "face", "finger", "fingertip", "foot",
   "hand", "handed", "head", "leg", "light headed", "neck",
   "spine", "toe", "hair", "blood", "lung", "nose",
   "stomach",
 },
 ["yellow light"] = {
   "ray", "beam", "beam", "ray", "ray", "beam",
   "ray", "rayed", "beam", "beam", "beam", "beam",
   "beam", "beam", "beam", "beam", "beam", "beam",
   "beam",
 },
 ["stalker"] = {
   "region", "eye", "front", "minor current", "minor current", "lower current",
   "swirl", "swirled", "head", "lower current", "addled", "center",
   "currents", "edge", "currents", "life force", "center", "leading edge",
   "interior",
 },
 ["brown mold"] = {
   "mycelium", "visual area", "front", "hypha", "hypha", "root",
   "strand", "stranded", "cap area", "rhizome", "sporulated", "stalk",
   "root", "rhizome tip", "spores", "juices", "gill", "gill",
   "interior",
 },
 ["lichen"] = {
   "mycelium", "visual area", "front", "hypha", "hypha", "root",
   "strand", "stranded", "cap area", "rhizome", "sporulated", "stalk",
   "root", "rhizome tip", "spores", "juices", "gill", "gill",
   "interior",
 },
 ["giant eel"] = {
   "fin", "eye", "premaxillary", "pelvic axillary", "pelvic fin", "anal fin",
   "pectoral fin", "finned", "head", "peduncle", "played out", "gills",
   "dorsal fin", "caudal fin", "scales", "blood", "gill", "nostril",
   "stomach",
 },
 ["shark"] = {
   "fin", "eye", "premaxillary", "pelvic axillary", "pelvic fin", "anal fin",
   "pectoral fin", "finned", "head", "peduncle", "played out", "gills",
   "dorsal fin", "caudal fin", "skin", "blood", "gill", "nostril",
   "stomach",
 },
 ["long worm"] = {
   "anterior segment", "light sensitive cell", "clitellum", "setae", "setae", "posterior segment",
   "segment", "segmented", "anterior segment", "posterior", "over stretched", "clitellum",
   "length", "posterior setae", "setae", "blood", "skin", "prostomium",
   "stomach",
 },
 ["giant spider"] = {
   "pedipalp", "eye", "face", "pedipalp", "tarsus", "claw",
   "pedipalp", "palped", "cephalothorax", "leg", "spun out", "cephalothorax",
   "abdomen", "claw", "hair", "hemolymph", "book lung", "labrum",
   "digestive tract",
 },
 ["water moccasin"] = {
   "vestigial limb", "eye", "face", "large scale", "large scale tip", "rear region",
   "scale gap", "scale gapped", "head", "rear region", "light headed", "neck",
   "length", "rear scale", "scales", "blood", "lung", "forked tongue",
   "stomach",
 },
 ["red dragon"] = {
   "forelimb", "eye", "face", "foreclaw", "claw tip", "rear claw",
   "foreclaw", "clawed", "head", "rear limb", "light headed", "neck",
   "spine", "rear claw tip", "scales", "blood", "lung", "nose",
   "stomach",
 },
 ["blue jelly"] = {
   "pseudopod", "dark spot", "front", "pseudopod extension", "pseudopod extremity", "pseudopod root",
   "grasp", "grasped", "cerebral area", "lower pseudopod", "viscous", "middle",
   "surface", "pseudopod extremity", "ripples", "juices", "surface", "sensor",
   "stomach",
 },
 ["gas spore"] = {
   "appendage", "optic nerve", "body", "tentacle", "tentacle tip", "lower appendage",
   "tentacle", "tentacled", "body", "lower tentacle", "rotational", "equator",
   "body", "lower tentacle tip", "cilia", "life force", "retina", "olfactory nerve",
   "interior",
 },
 ["fire vortex"] = {
   "region", "eye", "front", "minor current", "minor current", "lower current",
   "swirl", "swirled", "central core", "lower current", "addled", "center",
   "currents", "edge", "currents", "life force", "center", "leading edge",
   "interior",
 },
 ["mumak"] = {
   "forelimb", "eye", "face", "foreclaw", "claw tip", "rear claw",
   "foreclaw", "clawed", "head", "rear limb", "light headed", "neck",
   "spine", "rear claw tip", "fur", "blood", "lung", "trunk",
   "stomach",
 },
 ["floating eye"] = {
   "appendage", "cornea", "body", "tentacle", "tentacle tip", "lower appendage",
   "tentacle", "tentacled", "body", "lower tentacle", "rotational", "equator",
   "body", "lower tentacle tip", "cilia", "life force", "retina", "olfactory nerve",
   "interior",
 },
 ["kraken"] = {
   "tentacle", "eye", "premaxillary", "tentacle", "pelvic fin", "tentacle",
   "tentacle", "finned", "head", "peduncle", "played out", "gills",
   "dorsal fin", "tentacle", "scales", "blood", "gill", "nostril",
   "stomach",
 },
 ["owlbear"] = {
   "foreleg", "eye", "face", "finger", "fingertip", "rear paw",
   "paw", "pawed", "head", "rear leg", "light headed", "neck",
   "spine", "toe", "hair", "blood", "lung", "nose",
   "stomach",
 },
 ["stone golem"] = {
   "arm", "eye", "face", "finger", "fingertip", "foot",
   "hand", "handed", "head", "leg", "light headed", "neck",
   "spine", "toe", "hair", "blood", "lung", "nose",
   "stomach",
 },
 ["human zombie"] = {
   "arm", "eye", "face", "finger", "fingertip", "foot",
   "hand", "handed", "head", "leg", "light headed", "neck",
   "spine", "toe", "hair", "blood", "lung", "nose",
   "stomach",
 },
 ["pony"] = {
   "foreleg", "eye", "face", "forehoof", "hoof tip", "rear hoof",
   "forehoof", "hooved", "head", "rear leg", "light headed", "neck",
   "backbone", "rear hoof tip", "mane", "blood", "lung", "nose",
   "stomach",
 },
 ["rothe"] = {
   "foreleg", "eye", "face", "forehoof", "hoof tip", "rear hoof",
   "forehoof", "hooved", "head", "rear leg", "light headed", "neck",
   "backbone", "rear hoof tip", "fur", "blood", "lung", "nose",
   "stomach",
 },
};

-- the English words hcolor() is given or finds in a table
local colorkeys = {
   "black", "amber", "golden", "light blue", "red", "green", "silver",
   "blue", "purple", "white", "orange", "brown", "magenta", "cyan", "gray",
   "transparent", "bright green", "yellow", "bright blue", "bright magenta",
   "bright cyan", "colorless", "no color", "dark red", "ruby", "pink",
   "emerald", "dark green", "sky blue", "brilliant blue", "purple-red",
   "puce", "milky", "swirly", "bubbly", "smoky", "cloudy", "effervescent",
   "fizzy", "dark", "murky", "clear"
};

-- hallucination
local hcolors = {
   "ultraviolet", "infrared", "bluish-orange", "reddish-green",
   "dark white", "light black", "sky blue-pink", "pinkish-cyan",
   "indigo-chartreuse", "salty", "sweet", "sour", "bitter", "umami",
   "striped", "spiral", "swirly", "plaid", "checkered", "argyle", "paisley",
   "blotchy", "guernsey-spotted", "polka-dotted", "square", "round",
   "triangular", "cabernet", "sangria", "fuchsia", "wisteria", "lemon-lime",
   "strawberry-banana", "peppermint", "romantic", "incandescent",
   "octarine", "excitingly dull", "mauve", "electric", "neon",
   "fluorescent", "phosphorescent", "translucent", "opaque", "psychedelic",
   "iridescent", "rainbow-colored", "polychromatic", "colorless",
   "colorless green", "dancing", "singing", "loving", "loudy", "noisy",
   "clattery", "silent", "apocyan", "infra-pink", "opalescent", "violant",
   "tuneless", "viridian", "aureolin", "cinnabar", "purpurin", "gamboge",
   "madder", "bistre", "ecru", "fulvous", "tekhelet", "selective yellow"
};

local hliquids = {
   "yoghurt", "oobleck", "clotted blood", "diluted water", "purified water",
   "instant coffee", "tea", "herbal infusion", "liquid rainbow",
   "creamy foam", "mulled wine", "bouillon", "nectar", "grog", "flubber",
   "ketchup", "slow light", "oil", "vinaigrette", "liquid crystal", "honey",
   "caramel sauce", "ink", "aqueous humour", "milk substitute",
   "fruit juice", "glowing lava", "gastric acid", "mineral water",
   "cough syrup", "quicksilver", "sweet vitriol", "grey goo", "pink slime",
   "cosmic latte", "bone oil", "custard", "lard", "vinegar", "creosote"
};

local halutraps = {
   "bottomless pit", "polymorphism trap", "devil teleporter",
   "falling boulder trap", "anti-anti-magic field", "weeping gas trap",
   "queasy board", "electrified web", "owlbear trap", "sand mine",
   "vacillating triangle", "death trap", "disintegration trap", "ice trap",
   "monochrome trap", "axeblade trap", "pool of boiling oil",
   "pool of quicksand", "field of caltrops", "buzzsaw trap", "spiked floor",
   "revolving wall", "uneven floor", "finger trap", "jack-in-a-box",
   "yellow snow", "booby trap", "rat trap", "poisoned nail", "snare",
   "whirlpool", "trip wire", "roach motel (tm)", "negative space",
   "tensor field", "singularity", "imperial fleet", "black hole",
   "thermal detonator", "event horizon", "entoptic phenomenon",
   "sweet-smelling gas vent", "phone booth", "exploding runes",
   "never-ending elevator", "slime pit", "warp zone", "illusory floor",
   "pile of poo", "honey trap", "tourist trap", "banana peel",
   "garden rake", "whoopie cushion", "box and stick trap", "fly trap",
   "legal trap", "pit of snakes", "pollywog trap", "slippery slope",
   "thirst trap", "suntrap"
};

local currencies = {
   "Altarian Dollar", "Ankh-Morpork Dollar", "auric", "buckazoid",
   "cirbozoid", "credit chit", "cubit", "Flainian Pobble Bead", "fretzer",
   "imperial credit", "Hong Kong Luna Dollar", "kongbuck", "nanite",
   "quatloo", "simoleon", "solari", "spacebuck", "sporebuck", "Triganic Pu",
   "woolong", "zorkmid"
};

-- surface(), ceiling() and waterbody_name() of a spot beside the hero
local terrain = {
["room"]={ "floor", "ceiling", "water" },
["corr"]={ "ground", "rock cavern", "water" },
["pool"]={ "water", "rock cavern", "pool of water" },
["moat"]={ "water", "rock cavern", "moat" },
["lava"]={ "lava", "rock cavern", "molten lava" },
["ice"]={ "ice", "ceiling", "ice" },
["altar"]={ "altar", "ceiling", "water" },
["grave"]={ "headstone", "ceiling", "water" },
["fountain"]={ "fountain", "ceiling", "water" },
["wall"]={ "wall", "ceiling", "water" },
["door"]={ "doorway", "ceiling", "water" },
["air"]={ "air", "sky", "water" },
["cloud"]={ "cloud", "sky", "water" },
["bridge"]={ "bridge", "ceiling", "water" },
["stone"]={ "ground", "rock cavern", "water" },
["waterwall"]={ "water", "rock cavern", "wall of water" },
["lavawall"]={ "lava", "rock cavern", "wall of lava" },
};

local traps = {
   "arrow trap", "dart trap", "falling rock trap", "squeaky board",
   "bear trap", "land mine", "rolling boulder trap", "sleeping gas trap",
   "rust trap", "fire trap", "pit", "spiked pit", "hole", "trap door",
   "teleportation trap", "level teleporter", "magic portal", "web",
   "statue trap", "magic trap", "anti-magic field", "polymorph trap",
   "vibrating square", "trapped door", "trapped chest"
};

-- the simple names of garment kinds: wished-for objects, which are not
-- identified, so a smock is an apron and gauntlets are gloves
local garments = {
   { "suit", "leather armor", "suit" },
   { "suit", "gray dragon scale mail", "dragon mail" },
   { "suit", "gray dragon scales", "dragon scales" },
   { "suit", "plate mail", "mail" },
   { "suit", "leather jacket", "jacket" },
   { "suit", "elven mithril-coat", "suit" },
   { "cloak", "robe", "robe" },
   { "cloak", "mummy wrapping", "wrapping" },
   { "cloak", "alchemy smock", "apron" },
   { "cloak", "elven cloak", "cloak" },
   { "helm", "dwarvish iron helm", "helm" },
   { "helm", "fedora", "hat" },
   { "helm", "elven leather helm", "hat" },
   { "helm", "dented pot", "helm" },
   { "gloves", "leather gloves", "gloves" },
   { "gloves", "gauntlets of power", "gloves" },
   { "boots", "high boots", "boots" },
   { "boots", "iron shoes", "shoes" },
   { "boots", "elven boots", "boots" },
   { "shield", "small shield", "shield" },
   { "shield", "shield of reflection", "silver shield" },
   { "shirt", "t-shirt", "shirt" },
};

local function garment(g)
   local o = obj.new(g[2]);
   o:xname(true);
   return o:namefn(g[1] .. "_simple_name", nil, true);
end

local function english(what)
   for _, g in ipairs(garments) do
      check(what .. " " .. g[1] .. "_simple_name " .. g[2], garment(g), g[3]);
   end
   for m, want in pairs(body) do
      local got = (m == "HERO") and nh.bodyparts() or nh.bodyparts(m);
      for i = 1, 19 do
         check(what .. " body " .. m .. " #" .. i, got[i], want[i]);
      end
   end
   for _, c in ipairs(colorkeys) do
      check(what .. " hcolor " .. c, nh.hcolor(c), c);
   end
   member(what .. " hcolor, hallucinating", nh.hcolor("blue", true), hcolors);
   member(what .. " hcolor(nil)", nh.hcolor(), hcolors);
   check(what .. " rndcolor is a color or colorless",
         type(nh.rndcolor()), "string");
   member(what .. " rndcolor, hallucinating", nh.rndcolor(true), hcolors);
   check(what .. " hliquid water", nh.hliquid("water"), "water");
   check(what .. " hliquid lava", nh.hliquid("lava"), "lava");
   -- the given liquid is one of the choices too
   local hl = nh.hliquid("water", true);
   if hl ~= "water" then
      member(what .. " hliquid, hallucinating", hl, hliquids);
   end
   member(what .. " hliquid, none given", nh.hliquid(), hliquids);
   for t, want in pairs(terrain) do
      local got = nh.terrain(t);
      check(what .. " surface " .. t, got.surface, want[1]);
      check(what .. " ceiling " .. t, got.ceiling, want[2]);
      check(what .. " waterbody " .. t, got.water, want[3]);
   end
   for _, o in ipairs({ false, true }) do
      local got = nh.trapnames(o);
      for i, want in ipairs(traps) do
         check(what .. " trapname " .. i, got[i], want);
      end
   end
   local got = nh.trapnames(false, true);
   for i = 1, #traps do
      check(what .. " trapname, hallucinating, type", type(got[i]), "string");
   end
   check(what .. " currency 1", nh.currency(1), "zorkmid");
   check(what .. " currency 2", nh.currency(2), "zorkmids");
   check(what .. " currency 0", nh.currency(0), "zorkmids");
   member(what .. " currency, hallucinating", nh.currency(1, true),
          currencies);
end

nh.language("");
english("no language");
if nh.language() == nil then return; end -- built without I18N
-- a catalog with no grammar section changes nothing either
check("language(zz)", nh.language("zz"), "zz");
english("zz");

local lang, nbad = nh.language("zn");
check("language(zn)", lang, "zn");
check("entries dropped at load", nbad, 3);

-- the word producer and the registry: a noun is a form of the catalog,
-- with its gender, and the other number for makeplural()
local function says(what, ctx, key, n, want)
   check(what, nh.i18n_term(ctx, key, n), want);
end
says("noun", "body", "hand", 1, "mano");
says("noun, plural", "body", "hand", 2, "mani");
check("registered English", nh.i18n_english("mano"), "hand");
nh.i18n_term("body", "hand", 1);
check("makeplural", nh.makeplural("mano"), "mani");
nh.i18n_term("body", "finger", 1);
check("makeplural, gender changes", nh.makeplural("dito"), "dita");
check("format, the plural of a masculine noun is feminine",
      nh.i18n_format("Your %s is sore!", nh.makeplural("dito")),
      "Le tue dita sono indolenzite!");
check("format, singular",
      nh.i18n_format("Your %s is sore!", nh.i18n_term("body", "hand", 1)),
      "La tua mano \u{e8} indolenzita!");
check("format, plural",
      nh.i18n_format("Your %s is sore!", nh.i18n_term("body", "eye", 2)),
      "I tuoi occhi sono indolenziti!");
-- a word that is plural in English
says("plural as it stands", "body", "feathers", 1, "piume");
check("format, plural as it stands",
      nh.i18n_format("Your %s is sore!", nh.i18n_term("body", "feathers", 1)),
      "Le tue piume sono indolenzite!");
check("makeplural of a plural", nh.makeplural("piume"), "piume");
-- a mass noun has no plural: English makeplural, which cannot be helped
says("mass noun", "body", "blood", 1, "sangue");
-- missing entry, no plural form, undeclared gender: English
says("no entry", "body", "kneecap", 1, "kneecap");
says("no entry, other context", "color", "hand", 1, "hand");
says("no plural form", "body", "leg", 1, "leg");
says("no plural form, singular", "body", "leg", 2, "leg");
says("undeclared gender", "body", "head", 1, "head");
-- adjectives: the first form, and the one that agrees on request
says("adjective", "color", "red", 1, "rosso");
says("adjective, one form", "color", "blue", 1, "blu");
says("adjective, forms of the wrong number", "color", "black", 1, "black");
local red = nh.i18n_term("color", "red", 1);
check("agreement with the first argument",
      nh.i18n_format("Your %s feels %s.", nh.i18n_term("body", "hand", 1), red),
      "La tua mano \u{e8} rossa.");
check("agreement, plural",
      nh.i18n_format("Your %s feels %s.", nh.i18n_term("body", "eye", 2), red),
      "I tuoi occhi sono rossi.");
check("agreement, default form",
      nh.i18n_format("Your %s feels %s.", "x", red), "X \u{e8} rosso.");
check("agreement, invariable",
      nh.i18n_format("Your %s feels %s.", nh.i18n_term("body", "hand", 1),
                     nh.i18n_term("color", "blue", 1)),
      "La tua mano \u{e8} blu.");
check("agreement with a class",
      nh.i18n_format("A %s glow surrounds you.", red),
      "Una luce rossa ti circonda.");
check("agreement with a class, plural",
      nh.i18n_format("The %s are %s.", nh.i18n_term("body", "eye", 2),
                     nh.i18n_term("color", "green", 1)),
      "Gli occhi sono verdi.");
check("agreement with the hero (a woman)",
      nh.i18n_format("You feel rather %s.",
                     nh.i18n_term("body", "light headed", 1)),
      "Ti senti piuttosto stordita.");
nh.i18n_female(false);
check("agreement with the hero (a man)",
      nh.i18n_format("You feel rather %s.",
                     nh.i18n_term("body", "light headed", 1)),
      "Ti senti piuttosto stordito.");
nh.i18n_female(true);
-- English text is not an adjective: left as it is
check("agreement on English text",
      nh.i18n_format("A %s glow surrounds you.", "ruby"),
      "Una luce ruby ti circonda.");

-- the three refused messages are English
check("refused: unknown argument", nh.i18n_format("Bad one %s.", "x"),
      "Bad one x.");
check("refused: not a string", nh.i18n_format("Bad two %s %d.", "x", 3),
      "Bad two x 3.");
check("refused: unknown class", nh.i18n_format("Bad three %s.", "x"),
      "Bad three x.");

-- body parts of the hero (a human) and of a kitten, from the catalog; a
-- part with no entry, or a bad one, is English, and "handed" always is
local hero = nh.bodyparts();
check("hero arm", hero[1], "braccio");
check("hero eye", hero[2], "occhio");
check("hero face", hero[3], "face");
check("hero hand", hero[7], "mano");
check("hero handed", hero[8], "handed");
check("hero head, undeclared gender", hero[9], "head");
check("hero light headed", hero[11], "stordito");
check("hero toe, no entry", hero[14], "toe");
check("hero blood", hero[16], "sangue");
check("format, body part",
      nh.i18n_format("Your %s is sore!", hero[7]),
      "La tua mano \u{e8} indolenzita!");
check("makeplural, body part", nh.makeplural(hero[4]), "dita");
check("makeplural, arm", nh.makeplural(hero[1]), "braccia");
check("format, plural arm",
      nh.i18n_format("Your %s is sore!", nh.makeplural(hero[1])),
      "Le tue braccia sono indolenzite!");
local kitten = nh.bodyparts("kitten");
check("kitten paw", kitten[7], "zampa");
check("kitten fur", kitten[15], "pelliccia");
check("kitten foot", kitten[6], "rear paw");
check("kitten leg", kitten[10], "rear leg");
check("makeplural, paw", nh.makeplural(kitten[7]), "zampe");
check("a part of a monster that has none", nh.bodyparts("jackal")[3], "face");

-- colors: hcolor() and rndcolor() give the word of the catalog, an
-- adjective that agrees on request; what the catalog lacks stays English
check("hcolor red", nh.hcolor("red"), "rosso");
check("hcolor light blue", nh.hcolor("light blue"), "azzurro");
check("hcolor, no entry", nh.hcolor("silver"), "silver");
check("hcolor, bad entry (three forms)", nh.hcolor("black"), "black");
check("registered English color", nh.i18n_english(nh.hcolor("red")), "red");
check("hcolor, agreement",
      nh.i18n_format("Your %s glows %s!", "x", nh.hcolor("light blue")),
      "X emette un bagliore azzurro!");
check("aura, agreement with a class",
      nh.i18n_format("You are surrounded by %s aura.", nh.hcolor("red")),
      "Sei circondato da un'aura rossa.");
check("aura, English color",
      nh.i18n_format("You are surrounded by %s aura.", nh.hcolor("silver")),
      "Sei circondato da un'aura silver.");
check("a color takes no article", nh.an(nh.hcolor("red")), "rosso");
check("and still agrees after an()",
      nh.i18n_format("You are surrounded by %s aura.",
                     nh.an(nh.hcolor("red"))),
      "Sei circondato da un'aura rossa.");
-- random colors: a real color, translated if the catalog has it
local seen = {};
for i = 1, 400 do
   local c = nh.rndcolor();
   check("rndcolor is a string", type(c), "string");
   seen[c] = true;
end
check("rndcolor gives translated colors", seen["incolore"] or seen["rosso"]
      or seen["azzurro"] or seen["ambra"] or false, true);
check("rndcolor gives English colors too", seen["green"] or seen["blue"]
      or seen["black"] or seen["white"] or false, true);
-- hallucination: each word of the list on its own, translated if it has
-- an entry
local halu_ok = { infrarosso = true, salato = true, incolore = true };
for _, w in ipairs(hcolors) do halu_ok[w] = true; end
local tr, en = 0, 0;
for i = 1, 600 do
   local c = nh.hcolor("blue", true);
   check("hallucinated color is a word of the list", halu_ok[c], true);
   if c == "infrarosso" or c == "salato" then tr = tr + 1; else en = en + 1; end
   c = nh.rndcolor(true);
   check("hallucinated rndcolor", halu_ok[c], true);
end
check("hallucinated colors, some translated", tr > 0, true);
check("hallucinated colors, some English", en > 0, true);

-- liquids and surfaces: whole phrases of context "terrain", liquids of
-- context "liquid", asked for in English first so that a word is never
-- translated twice
check("hliquid water", nh.hliquid("water"), "acqua");
check("hliquid lava", nh.hliquid("lava"), "lava");
check("hliquid, no entry", nh.hliquid("acid"), "acid");
check("registered English liquid", nh.i18n_english(nh.hliquid("water")),
      "water");
check("format, liquid",
      nh.i18n_format("You splash some %s around.", nh.hliquid("water")),
      "Spruzzi l'acqua intorno.");
check("format, liquid with a name", nh.i18n_format("The %s here is cold.",
                                                     nh.hliquid("water")),
      "L'acqua qui \u{e8} fredda.");
local liquid_ok = { yogurt = true, acqua = true };
for _, w in ipairs(hliquids) do liquid_ok[w] = true; end
local seen_tr, seen_en = 0, 0;
for i = 1, 600 do
   local l = nh.hliquid("water", true);
   check("hallucinated liquid is a word of the list", liquid_ok[l], true);
   if l == "yogurt" or l == "acqua" then seen_tr = seen_tr + 1;
   else seen_en = seen_en + 1; end
end
check("hallucinated liquids, some translated", seen_tr > 0, true);
check("hallucinated liquids, some English", seen_en > 0, true);
local function terr(t) return nh.terrain(t); end
check("surface room", terr("room").surface, "pavimento");
check("surface corridor", terr("corr").surface, "terreno");
check("surface pool, a liquid", terr("pool").surface, "acqua");
check("surface lava, a liquid", terr("lava").surface, "lava");
check("surface altar", terr("altar").surface, "altare");
check("surface headstone, no entry", terr("grave").surface, "headstone");
check("surface bridge, no entry", terr("bridge").surface, "bridge");
check("surface wall", terr("wall").surface, "muro");
check("surface doorway", terr("door").surface, "varco");
check("ceiling room", terr("room").ceiling, "soffitto");
check("ceiling corridor", terr("corr").ceiling, "caverna di roccia");
check("ceiling air", terr("air").ceiling, "cielo");
check("waterbody pool", terr("pool").water, "pozza d'acqua");
check("waterbody moat", terr("moat").water, "fossato");
check("waterbody ice", terr("ice").water, "ghiaccio");
check("waterbody lava", terr("lava").water, "lava fusa");
check("waterbody water wall", terr("waterwall").water, "muro d'acqua");
check("waterbody, no entry", terr("lavawall").water, "wall of lava");
check("waterbody, not a pool", terr("room").water, "water");
check("format, surface",
      nh.i18n_format("The %s here is cold.", terr("room").surface),
      "Il pavimento qui \u{e8} freddo.");
-- hallucinating, a pool phrase made of a random liquid has no entry: English
-- as a whole, or Italian if the liquid happened to be water
for i = 1, 100 do
   local w = nh.terrain("pool", true).water;
   check("hallucinated pool", w == "pozza d'acqua" or w:find("^pool of ") ~= nil,
         true);
end

-- trap names
local tn = nh.trapnames(false);
check("trapname arrow", tn[1], "trappola a freccia");
check("trapname, no entry", tn[3], "falling rock trap");
check("trapname bear trap", tn[5], "tagliola");
check("trapname pit", tn[11], "fossa");
check("trapname trap door", tn[14], "botola");
check("trapname web", tn[18], "ragnatela");
check("trapname anti-magic field", tn[21], "campo antimagia");
check("registered English trap", nh.i18n_english(tn[11]), "pit");
check("trapname, override", nh.trapnames(true)[11], "fossa");
check("an() on a trap name", nh.an(tn[11]), "una fossa");
check("an() on a trap name, masculine", nh.an(tn[21]), "un campo antimagia");
check("format, trap name", nh.i18n_format("You find %s.", nh.an(tn[5])),
      "Trovi una tagliola.");
check("format, a preposition",
      nh.i18n_format("You are released from %s.", tn[11]),
      "Sei liberata dalla fossa.");
local trap_ok = { ["trappola di gas lacrimogeno"] = true };
for _, w in ipairs(halutraps) do trap_ok[w] = true; end
for _, w in ipairs(traps) do trap_ok[w] = true; end
for _, w in ipairs({ "trappola a freccia", "tagliola", "fossa", "botola",
                     "ragnatela", "campo antimagia" }) do
   trap_ok[w] = true;
end
local seen_tr, seen_en = 0, 0;
for i = 1, 40 do
   for _, w in ipairs(nh.trapnames(false, true)) do
      check("hallucinated trap name " .. w,
            trap_ok[w] or w:find(" trap$") ~= nil, true);
      if trap_ok[w] and w:find("^[a-z ]*$") and not w:find(" trap$") then
         seen_tr = seen_tr + 1;
      else
         seen_en = seen_en + 1;
      end
   end
end
check("hallucinated trap names, some English", seen_en > 0, true);

-- currency, in the number the amount asks for
check("currency 1", nh.currency(1), "fiorino");
check("currency 2", nh.currency(2), "fiorini");
check("currency 0", nh.currency(0), "fiorini");
check("currency, registered English", nh.i18n_english(nh.currency(1)),
      "zorkmid");
check("currency, plural, registered English",
      nh.i18n_english(nh.currency(5)), "zorkmid");
check("format, currency",
      nh.i18n_format("You have %ld %s.", 12, nh.currency(12)),
      "Hai 12 fiorini.");
local cur_ok = { fiorino = true, fiorini = true, quatloo = true };
for _, w in ipairs(currencies) do cur_ok[w] = true; end
for i = 1, 300 do
   local c = nh.currency(1, true);
   check("hallucinated currency", cur_ok[c], true);
end
for i = 1, 300 do
   local c = nh.currency(3, true);
   check("hallucinated currency, plural", c:find("s$") ~= nil or cur_ok[c], true);
end

-- garment kinds
check("gloves", garment(garments[15]), "guanti");
check("suit", garment(garments[1]), "armatura");
check("dragon scales", garment(garments[3]), "scaglie di drago");
check("shield", garment(garments[20]), "scudo");
check("helm", garment(garments[11]), "elmo");
check("hat, no entry", garment(garments[12]), "hat");
check("shoes, no entry", garment(garments[18]), "shoes");
check("apron, no entry", garment(garments[9]), "apron");
check("format, plural as it stands",
      nh.i18n_format("Your %s are too slippery.", garment(garments[15])),
      "I tuoi guanti sono troppo scivolosi.");
check("format, plural as it stands, feminine",
      nh.i18n_format("Your %s are too slippery.", garment(garments[3])),
      "Le tue scaglie di drago sono troppo scivolose.");
check("format, singular",
      nh.i18n_format("Your %s are too slippery.", garment(garments[20])),
      "Il tuo scudo \u{e8} troppo scivoloso.");

nh.language("");
english("no language, after");
-- a bad argument is refused before the hook makes the hero hallucinate
for _, bad in ipairs({ { "hcolor", nh.hcolor, {} },
                       { "hliquid", nh.hliquid, {} },
                       { "currency", nh.currency, "x" },
                       { "terrain", nh.terrain, "nonsense" } }) do
   check("bad argument to " .. bad[1], pcall(bad[2], bad[3], true), false);
   check("not hallucinating after a bad " .. bad[1], nh.hcolor("blue"),
         "blue");
end
check("term, no language", nh.i18n_term("body", "hand", 1), "hand");

nh.i18n_charset(orig_set);
nh.language(orig_lang);
