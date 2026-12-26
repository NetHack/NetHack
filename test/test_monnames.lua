-- NetHack 5.0	test_monnames.lua
-- Copyright (c) Gabriele Brosulo, 2026.
-- NetHack may be freely redistributed.  See license for details.

-- Pin the English names of monsters.  x_monnam() and everything built on it
-- (mon_nam, Monnam, a_monnam, y_monnam, noit_*, some_*, noname_monnam,
-- Adjmonnam, m_monnam, l_monnam, mon_nam_too, distant_monnam) is what every
-- message about a monster prints, and nothing upstream checks it.  The
-- grammar layer builds names of its own behind x_monnam() when a language
-- is set and must leave English exactly as it is.
--
-- golden: for each spec below (a monster type and the state nh.monnames()
-- gives it: tame, a given name, invisible and seen anyway, saddled, blind
-- hero, shopkeeper, priest...) the 22 strings of 19 name functions, in
-- the order of 'keys'.  Recorded on the game as it was before any
-- language code touched x_monnam(), the same from game to game.  The hook
-- makes every monster male unless the spec says female, Medusa too
-- ("himself").  Not covered: hallucination (the names are random), and
-- the monsters that change shape or rank at random (vampires, the aligned
-- cleric).  The same table must come out with no language, with a catalog
-- with no grammar section, and, for the names that catalog does not
-- translate, with one that has.  The priests' rows name a Valkyrie's god,
-- so the test stops at once for any other role.

if u.role ~= "Valkyrie" then
   error("test_monnames.lua: the names were recorded for a Valkyrie; this"
         .. " game has a " .. u.role, 0);
end
local orig_lang = nh.language();

local function check(what, got, want)
   if got ~= want then
      error(what .. ": got \"" .. tostring(got) .. "\", wanted \""
            .. tostring(want) .. "\"", 2);
   end
end

local keys = {"mon_nam","Monnam","noit_mon_nam","noit_Monnam","some_mon_nam","Some_Monnam","a_monnam","Amonnam","y_monnam","YMonnam","m_monnam","l_monnam","noit_or_your_mon_nam","noit_or_your_Monnam","noname_none","noname_the","noname_a","noname_your","Adjmonnam","mon_nam_too_self","distant_monnam","pmname"};
local specs = {
 {"newt"}, {"newt", {blind=true}}, {"newt", {invisible=true}}, {"newt", {invisible=true, seeinv=true}},
 {"newt", {peaceful=true}}, {"newt", {name="Nibbles"}}, {"newt", {name="Nibbles", invisible=true, seeinv=true}},
 {"kitten", {tame=true}}, {"kitten", {tame=true, female=true}}, {"kitten", {tame=true, saddle=true}},
 {"kitten", {tame=true, name="Tom"}}, {"kitten", {tame=true, name="Tom", saddle=true}},
 {"kitten", {tame=true, invisible=true, seeinv=true, saddle=true}}, {"kitten", {tame=true, blind=true}},
 {"little dog", {tame=true, name="Fido"}}, {"pony", {tame=true, saddle=true, female=true}},
 {"jackal"}, {"jackal", {female=true}}, {"gnome lord"}, {"gnome lord", {invisible=true, seeinv=true}},
 {"owlbear"}, {"orc shaman", {peaceful=true}}, {"hill orc", {name="Grishnakh"}},
 {"shopkeeper", {shk="Izchak"}}, {"shopkeeper", {shk="Izchak", invisible=true, seeinv=true}},
 {"watchman", {peaceful=true}}, {"priest", {priest=true}}, {"priestess", {priest=true, female=true}},
 {"Medusa"}, {"Medusa", {blind=true}}, {"Wizard of Yendor"}, {"Oracle"}, {"Croesus"}, {"Vlad the Impaler"},
};

local golden = {
   { "the newt", "The newt", "the newt", "The newt", "the newt", "The newt", "a newt", "A newt", "the newt", "The newt", "newt", "newt", "the newt", "The newt", "newt", "the newt", "a newt", "the newt", "The poor newt", "itself", "the newt", "newt" },
   { "it", "It", "the newt", "The newt", "something", "Something", "it", "It", "it", "It", "newt", "it", "the newt", "The newt", "it", "it", "it", "it", "It", "itself", "it", "newt" },
   { "it", "It", "the invisible newt", "The invisible newt", "something", "Something", "it", "It", "it", "It", "newt", "it", "the invisible newt", "The invisible newt", "it", "it", "it", "it", "It", "itself", "it", "newt" },
   { "the invisible newt", "The invisible newt", "the invisible newt", "The invisible newt", "the invisible newt", "The invisible newt", "an invisible newt", "An invisible newt", "the invisible newt", "The invisible newt", "newt", "invisible newt", "the invisible newt", "The invisible newt", "invisible newt", "the invisible newt", "an invisible newt", "the invisible newt", "The poor invisible newt", "itself", "the invisible newt", "newt" },
   { "the newt", "The newt", "the newt", "The newt", "the newt", "The newt", "a newt", "A newt", "the newt", "The newt", "newt", "newt", "the newt", "The newt", "newt", "the newt", "a newt", "the newt", "The poor newt", "itself", "the newt", "newt" },
   { "Nibbles", "Nibbles", "Nibbles", "Nibbles", "Nibbles", "Nibbles", "Nibbles", "Nibbles", "Nibbles", "Nibbles", "Nibbles", "newt called Nibbles", "Nibbles", "Nibbles", "newt", "the newt", "a newt", "the newt", "The poor Nibbles", "itself", "the newt called Nibbles", "newt" },
   { "the invisible Nibbles", "The invisible Nibbles", "the invisible Nibbles", "The invisible Nibbles", "the invisible Nibbles", "The invisible Nibbles", "an invisible Nibbles", "An invisible Nibbles", "the invisible Nibbles", "The invisible Nibbles", "Nibbles", "invisible newt called Nibbles", "the invisible Nibbles", "The invisible Nibbles", "invisible newt", "the invisible newt", "an invisible newt", "the invisible newt", "The poor invisible Nibbles", "itself", "the invisible newt called Nibbles", "newt" },
   { "the kitten", "The kitten", "your kitten", "Your kitten", "the kitten", "The kitten", "a kitten", "A kitten", "your kitten", "Your kitten", "kitten", "kitten", "the kitten", "The kitten", "kitten", "the kitten", "a kitten", "your kitten", "The poor kitten", "itself", "the kitten", "kitten" },
   { "the kitten", "The kitten", "your kitten", "Your kitten", "the kitten", "The kitten", "a kitten", "A kitten", "your kitten", "Your kitten", "kitten", "kitten", "the kitten", "The kitten", "kitten", "the kitten", "a kitten", "your kitten", "The poor kitten", "itself", "the kitten", "kitten" },
   { "the saddled kitten", "The saddled kitten", "your saddled kitten", "Your saddled kitten", "the saddled kitten", "The saddled kitten", "a saddled kitten", "A saddled kitten", "your saddled kitten", "Your saddled kitten", "kitten", "saddled kitten", "the saddled kitten", "The saddled kitten", "saddled kitten", "the saddled kitten", "a saddled kitten", "your saddled kitten", "The poor saddled kitten", "itself", "the saddled kitten", "kitten" },
   { "Tom", "Tom", "Tom", "Tom", "Tom", "Tom", "Tom", "Tom", "Tom", "Tom", "Tom", "kitten called Tom", "Tom", "Tom", "kitten", "the kitten", "a kitten", "your kitten", "The poor Tom", "itself", "the kitten called Tom", "kitten" },
   { "Tom", "Tom", "Tom", "Tom", "Tom", "Tom", "Tom", "Tom", "Tom", "Tom", "Tom", "kitten called Tom", "Tom", "Tom", "saddled kitten", "the saddled kitten", "a saddled kitten", "your saddled kitten", "The poor Tom", "itself", "the saddled kitten called Tom", "kitten" },
   { "the invisible saddled kitten", "The invisible saddled kitten", "your invisible saddled kitten", "Your invisible saddled kitten", "the invisible saddled kitten", "The invisible saddled kitten", "an invisible saddled kitten", "An invisible saddled kitten", "your invisible saddled kitten", "Your invisible saddled kitten", "kitten", "invisible saddled kitten", "the invisible saddled kitten", "The invisible saddled kitten", "invisible saddled kitten", "the invisible saddled kitten", "an invisible saddled kitten", "your invisible saddled kitten", "The poor invisible saddled kitten", "itself", "the invisible saddled kitten", "kitten" },
   { "it", "It", "your kitten", "Your kitten", "something", "Something", "it", "It", "your kitten", "Your kitten", "kitten", "it", "the kitten", "The kitten", "it", "it", "it", "your kitten", "It", "itself", "it", "kitten" },
   { "Fido", "Fido", "Fido", "Fido", "Fido", "Fido", "Fido", "Fido", "Fido", "Fido", "Fido", "little dog called Fido", "Fido", "Fido", "little dog", "the little dog", "a little dog", "your little dog", "The poor Fido", "itself", "the little dog called Fido", "little dog" },
   { "the saddled pony", "The saddled pony", "your saddled pony", "Your saddled pony", "the saddled pony", "The saddled pony", "a saddled pony", "A saddled pony", "your saddled pony", "Your saddled pony", "pony", "saddled pony", "the saddled pony", "The saddled pony", "saddled pony", "the saddled pony", "a saddled pony", "your saddled pony", "The poor saddled pony", "itself", "the saddled pony", "pony" },
   { "the jackal", "The jackal", "the jackal", "The jackal", "the jackal", "The jackal", "a jackal", "A jackal", "the jackal", "The jackal", "jackal", "jackal", "the jackal", "The jackal", "jackal", "the jackal", "a jackal", "the jackal", "The poor jackal", "itself", "the jackal", "jackal" },
   { "the jackal", "The jackal", "the jackal", "The jackal", "the jackal", "The jackal", "a jackal", "A jackal", "the jackal", "The jackal", "jackal", "jackal", "the jackal", "The jackal", "jackal", "the jackal", "a jackal", "the jackal", "The poor jackal", "itself", "the jackal", "jackal" },
   { "the gnome lord", "The gnome lord", "the gnome lord", "The gnome lord", "the gnome lord", "The gnome lord", "a gnome lord", "A gnome lord", "the gnome lord", "The gnome lord", "gnome lord", "gnome lord", "the gnome lord", "The gnome lord", "gnome lord", "the gnome lord", "a gnome lord", "the gnome lord", "The poor gnome lord", "himself", "the gnome lord", "gnome lord" },
   { "the invisible gnome lord", "The invisible gnome lord", "the invisible gnome lord", "The invisible gnome lord", "the invisible gnome lord", "The invisible gnome lord", "an invisible gnome lord", "An invisible gnome lord", "the invisible gnome lord", "The invisible gnome lord", "gnome lord", "invisible gnome lord", "the invisible gnome lord", "The invisible gnome lord", "invisible gnome lord", "the invisible gnome lord", "an invisible gnome lord", "the invisible gnome lord", "The poor invisible gnome lord", "himself", "the invisible gnome lord", "gnome lord" },
   { "the owlbear", "The owlbear", "the owlbear", "The owlbear", "the owlbear", "The owlbear", "an owlbear", "An owlbear", "the owlbear", "The owlbear", "owlbear", "owlbear", "the owlbear", "The owlbear", "owlbear", "the owlbear", "an owlbear", "the owlbear", "The poor owlbear", "himself", "the owlbear", "owlbear" },
   { "the orc shaman", "The orc shaman", "the orc shaman", "The orc shaman", "the orc shaman", "The orc shaman", "an orc shaman", "An orc shaman", "the orc shaman", "The orc shaman", "orc shaman", "orc shaman", "the orc shaman", "The orc shaman", "orc shaman", "the orc shaman", "an orc shaman", "the orc shaman", "The poor orc shaman", "himself", "the orc shaman", "orc shaman" },
   { "Grishnakh", "Grishnakh", "Grishnakh", "Grishnakh", "Grishnakh", "Grishnakh", "Grishnakh", "Grishnakh", "Grishnakh", "Grishnakh", "Grishnakh", "hill orc called Grishnakh", "Grishnakh", "Grishnakh", "hill orc", "the hill orc", "a hill orc", "the hill orc", "The poor Grishnakh", "himself", "the hill orc called Grishnakh", "hill orc" },
   { "Izchak", "Izchak", "Izchak", "Izchak", "Izchak", "Izchak", "Izchak", "Izchak", "Izchak", "Izchak", "Izchak", "Izchak", "Izchak", "Izchak", "Izchak", "Izchak", "Izchak", "Izchak", "The poor Izchak", "himself", "Izchak", "shopkeeper" },
   { "Izchak the invisible shopkeeper", "Izchak the invisible shopkeeper", "Izchak the invisible shopkeeper", "Izchak the invisible shopkeeper", "Izchak the invisible shopkeeper", "Izchak the invisible shopkeeper", "Izchak the invisible shopkeeper", "Izchak the invisible shopkeeper", "Izchak the invisible shopkeeper", "Izchak the invisible shopkeeper", "Izchak", "Izchak the invisible shopkeeper", "Izchak the invisible shopkeeper", "Izchak the invisible shopkeeper", "Izchak the invisible shopkeeper", "Izchak the invisible shopkeeper", "Izchak the invisible shopkeeper", "Izchak the invisible shopkeeper", "The poor Izchak", "himself", "Izchak the invisible shopkeeper", "shopkeeper" },
   { "the watchman", "The watchman", "the watchman", "The watchman", "the watchman", "The watchman", "a watchman", "A watchman", "the watchman", "The watchman", "watchman", "watchman", "the watchman", "The watchman", "watchman", "the watchman", "a watchman", "the watchman", "The poor watchman", "himself", "the watchman", "watchman" },
   { "the priest of Odin", "The priest of Odin", "the priest of Odin", "The priest of Odin", "the priest of Odin", "The priest of Odin", "a priest of Odin", "A priest of Odin", "the priest of Odin", "The priest of Odin", "priest of Odin", "priest of Odin", "the priest of Odin", "The priest of Odin", "priest of Odin", "the priest of Odin", "a priest of Odin", "the priest of Odin", "The priest of Odin", "himself", "the priest of Odin", "priest" },
   { "the priestess of Odin", "The priestess of Odin", "the priestess of Odin", "The priestess of Odin", "the priestess of Odin", "The priestess of Odin", "a priestess of Odin", "A priestess of Odin", "the priestess of Odin", "The priestess of Odin", "priestess of Odin", "priestess of Odin", "the priestess of Odin", "The priestess of Odin", "priestess of Odin", "the priestess of Odin", "a priestess of Odin", "the priestess of Odin", "The priestess of Odin", "herself", "the priestess of Odin", "priestess" },
   { "Medusa", "Medusa", "Medusa", "Medusa", "Medusa", "Medusa", "Medusa", "Medusa", "Medusa", "Medusa", "Medusa", "Medusa", "Medusa", "Medusa", "Medusa", "Medusa", "Medusa", "Medusa", "The poor Medusa", "himself", "Medusa", "Medusa" },
   { "it", "It", "Medusa", "Medusa", "someone", "Someone", "it", "It", "it", "It", "Medusa", "it", "Medusa", "Medusa", "it", "it", "it", "it", "It", "itself", "it", "Medusa" },
   { "the Wizard of Yendor", "The Wizard of Yendor", "the Wizard of Yendor", "The Wizard of Yendor", "the Wizard of Yendor", "The Wizard of Yendor", "the Wizard of Yendor", "The Wizard of Yendor", "the Wizard of Yendor", "The Wizard of Yendor", "Wizard of Yendor", "Wizard of Yendor", "the Wizard of Yendor", "The Wizard of Yendor", "Wizard of Yendor", "the Wizard of Yendor", "the Wizard of Yendor", "the Wizard of Yendor", "The poor Wizard of Yendor", "himself", "the Wizard of Yendor", "Wizard of Yendor" },
   { "the Oracle", "The Oracle", "the Oracle", "The Oracle", "the Oracle", "The Oracle", "the Oracle", "The Oracle", "the Oracle", "The Oracle", "Oracle", "Oracle", "the Oracle", "The Oracle", "Oracle", "the Oracle", "the Oracle", "the Oracle", "The poor Oracle", "himself", "the Oracle", "Oracle" },
   { "Croesus", "Croesus", "Croesus", "Croesus", "Croesus", "Croesus", "Croesus", "Croesus", "Croesus", "Croesus", "Croesus", "Croesus", "Croesus", "Croesus", "Croesus", "Croesus", "Croesus", "Croesus", "The poor Croesus", "himself", "Croesus", "Croesus" },
   { "Vlad the Impaler", "Vlad the Impaler", "Vlad the Impaler", "Vlad the Impaler", "Vlad the Impaler", "Vlad the Impaler", "Vlad the Impaler", "Vlad the Impaler", "Vlad the Impaler", "Vlad the Impaler", "Vlad the Impaler", "Vlad the Impaler", "Vlad the Impaler", "Vlad the Impaler", "Vlad the Impaler", "Vlad the Impaler", "Vlad the Impaler", "Vlad the Impaler", "The poor Vlad the Impaler", "himself", "Vlad the Impaler", "Vlad the Impaler" }
};

local function english(what)
   for i, sp in ipairs(specs) do
      local t = nh.monnames(sp[1], sp[2]);
      for j, k in ipairs(keys) do
         check(what .. " " .. sp[1] .. " #" .. i .. " " .. k, t[k],
               golden[i][j]);
      end
   end
end

nh.language("");
english("no language");
if nh.language() == nil then return; end -- built without I18N
-- a catalog with no grammar section changes nothing either
local lang = nh.language("zz");
check("language(zz)", lang, "zz");
english("zz");

-- a language with neither genders nor articles (test/lang_za.po) gives its
-- own names too, just without an article
local function says(what, sp, opts, want)
   local t = nh.monnames(sp, opts);
   for k, v in pairs(want) do
      check(what .. " " .. k, t[k], v);
   end
   return t;
end

lang = nh.language("za");
check("language(za)", lang, "za");
says("no articles", "newt", nil, {
   mon_nam = "triton", Monnam = "Triton", a_monnam = "triton",
   Amonnam = "Triton", y_monnam = "triton", m_monnam = "triton",
   noname_the = "triton", noname_a = "triton" });
says("no articles, tame", "kitten", { tame = true }, {
   y_monnam = "kotek", YMonnam = "Kotek", mon_nam = "kotek",
   noit_mon_nam = "kotek" });

-- a catalog with a grammar section and a few monsters: what it translates
-- is Italian, with the article of the request, and what it does not is
-- English as a whole (test/lang_zi.po, which has no human zombie, no
-- "angry %s" and a few broken entries)
lang = nh.language("zi");
check("language(zi)", lang, "zi");

local t = says("newt", "newt", nil, {
   mon_nam = "il tritone", Monnam = "Il tritone", a_monnam = "un tritone",
   Amonnam = "Un tritone", y_monnam = "il tritone", m_monnam = "tritone",
   l_monnam = "tritone", Adjmonnam = "Il povero tritone",
   noname_a = "un tritone", noname_none = "tritone",
   noname_your = "il tritone", mon_nam_too_self = "se stesso",
   distant_monnam = "il tritone" });
-- the other number of a bare noun, from the catalog
t = nh.monnames("newt", { only = "m_monnam" });
check("plural of a monster", nh.makeplural(t.m_monnam), "tritoni");
says("blind", "newt", { blind = true }, {
   mon_nam = "qualcosa", Monnam = "Qualcosa", a_monnam = "qualcosa",
   some_mon_nam = "qualcosa", noit_mon_nam = "il tritone",
   m_monnam = "tritone" });
says("invisible", "newt", { invisible = true, seeinv = true }, {
   mon_nam = "il tritone invisibile", a_monnam = "un tritone invisibile",
   Adjmonnam = "Il povero tritone invisibile" });
says("invisible, unseen", "newt", { invisible = true }, {
   mon_nam = "qualcosa", noit_mon_nam = "il tritone invisibile" });
says("tame female saddled", "kitten",
     { tame = true, female = true, saddle = true }, {
   y_monnam = "la tua gattina sellata", YMonnam = "La tua gattina sellata",
   mon_nam = "la gattina sellata", a_monnam = "una gattina sellata",
   noit_mon_nam = "la tua gattina sellata", m_monnam = "gattina" });
says("tame male", "kitten", { tame = true }, {
   y_monnam = "il tuo gattino", mon_nam = "il gattino" });
says("female jackal", "jackal", { peaceful = true, female = true }, {
   mon_nam = "la sciacalla", a_monnam = "una sciacalla" });
-- a name takes no article; what is not just the name is English
says("named", "kitten", { tame = true, name = "Tom" }, {
   y_monnam = "Tom", mon_nam = "Tom", a_monnam = "Tom", Monnam = "Tom",
   m_monnam = "Tom", l_monnam = "kitten called Tom",
   noname_a = "un gattino" });
says("named, saddled", "kitten", { tame = true, name = "Tom", saddle = true },
     { mon_nam = "Tom", noname_a = "un gattino sellato",
       Adjmonnam = "The poor Tom" });
says("shopkeeper", "shopkeeper", { shk = "Izchak" }, {
   mon_nam = "Izchak", a_monnam = "Izchak", Monnam = "Izchak" });
says("invisible shopkeeper", "shopkeeper",
     { shk = "Izchak", invisible = true, seeinv = true }, {
   mon_nam = "Izchak the invisible shopkeeper" });
-- the names of the monsters themselves, the Wizard and the Oracle
says("Medusa", "Medusa", nil, {
   mon_nam = "Medusa", a_monnam = "Medusa", y_monnam = "Medusa",
   Adjmonnam = "La povera Medusa" });
says("Wizard", "Wizard of Yendor", nil, {
   mon_nam = "il Mago di Yendor", a_monnam = "il Mago di Yendor",
   noname_none = "Mago di Yendor" });
says("Oracle", "Oracle", nil, {
   mon_nam = "l'Oracolo", a_monnam = "l'Oracolo", noname_none = "Oracolo" });
-- a missing noun, template or pronoun makes the whole name English
says("no noun", "human zombie", nil, {
   mon_nam = "the human zombie", a_monnam = "a human zombie",
   Adjmonnam = "The poor human zombie" });
says("no template", "newt", { invisible = true, seeinv = true, adj = "angry" },
     { Adjmonnam = "The angry invisible newt" });
says("priest", "priest", { priest = true }, {
   mon_nam = "the priest of Odin", a_monnam = "a priest of Odin" });
-- a noun with a form that has no tag, or a gender nobody declared
says("bad plural", "owlbear", nil, { mon_nam = "l'orsogufo" });
t = nh.monnames("owlbear", { only = "m_monnam" });
check("bad plural, English plural", nh.makeplural(t.m_monnam), "orsogufos");
says("bad gender", "hill orc", nil, { mon_nam = "the hill orc" });
-- hallucination: random English names, never the language's
t = nh.monnames("newt", { hallu = true });
check("hallucination", (t.mon_nam:find("tritone", 1, true)), nil);
check("hallucination, article", (t.mon_nam:find("^il ")), nil);

nh.language("");
english("no language, after");

nh.language(orig_lang);
