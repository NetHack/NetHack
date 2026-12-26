-- NetHack 5.0	test_sweep2.lua
-- Copyright (c) Gabriele Brosulo, 2026.
-- NetHack may be freely redistributed.  See license for details.

-- The Italian of the second frequency sweep, through test/lang_zw.po (a
-- frozen copy of the batches): the whole
-- catalog must load with no entry dropped, and the entries that the code
-- reaches in ways the sweep does not (the god's formats and words, the
-- spell words, the occupation words, the getpos goals, the ray names, the
-- composed lines of ^X with their numbers, the feature phrases of
-- #overview, the loot menu, the inventory prefixes, priests) must read as
-- written.  The hero must be a Valkyrie (a priest's god is Odin), or the
-- test stops and says why; it is made female for the test and put back
-- when the test passes.
--
-- English is not tested here: with no language the changed sites compose
-- the same text as before, which the other suites check.

if nh.language() == nil then return; end -- built without I18N
local orig_lang = nh.language();
local orig_set = nh.i18n_charset();
nh.i18n_charset("utf8"); -- also where the port has another set
if u.role ~= "Valkyrie" then
   error("test_sweep2 cannot run: the hero is not a Valkyrie");
end
local orig_female = nh.i18n_female(true);

local function check(what, got, want)
   if got ~= want then
      error(what .. ": got \"" .. tostring(got) .. "\", wanted \""
            .. tostring(want) .. "\"", 2);
   end
end

local lang, nbad = nh.language("zw");
check("language(zw)", lang, "zw");
check("entries dropped at load", nbad, 0);

-- the god's words: a format for each verb, the words with their quotes
check("god, booms out", nh.i18n_format("The voice of %s booms out: %s", "Odin",
      nh.gettext("\"Thou hast angered me.\"")),
      "La voce di Odin tuona: \"Mi hai fatto adirare.\"");
check("god, no words", nh.i18n_format("The voice of %s thunders: %s", "Odin", ""),
      "La voce di Odin rimbomba: ");
check("god, hero's agreement", nh.gettext("\"Thou hast strayed from the path, mortal.\""),
      "\"Ti sei allontanata dalla retta via, mortale.\"");
check("god, destroyed", nh.gettext("\"Then die, creature!\""),
      "\"Allora muori, creatura!\"");

-- spells, occupations, goals, rays: words of their own
check("spell name", nh.i18n_term("spell", "confuse monster", 1),
      "confusione dei mostri");
check("spell name, dig", nh.i18n_term("spell", "dig", 1), "scavo");
check("spell menu heading", nh.gettext("Name"), "Name");
check("occupation", nh.i18n_term("occupation", "searching", 1), "cercare");
check("occupation, a lock", nh.i18n_term("occupation", "unlocking the box", 1),
      "sbloccare la cassa");
check("occupation, not a word", nh.i18n_term("occupation", "dancing", 1), "dancing");
check("goal", nh.i18n_term("goal", "the desired destination", 1),
      "sulla destinazione desiderata");
check("ray", nh.i18n_term("zap", "sleep ray", 1), "raggio del sonno");
check("stop", nh.i18n_format("You stop %s.", nh.i18n_term("occupation", "digging", 1)),
      "Smetti di scavare.");
check("dig downward", nh.i18n_format("You continue %s downward.",
      nh.i18n_term("occupation", "digging", 1)), "Continui a scavare verso il basso.");
check("study", nh.i18n_format("Your knowledge of \"%s\" is keener.",
      nh.i18n_term("spell", "healing", 1)),
      "La tua conoscenza di \"guarigione\" si fa più salda.");
check("learn, as a letter", nh.i18n_format("You add the \"%s\" spell to your repertoire, as '%c'.",
      nh.i18n_term("spell", "sleep", 1), 98),
      "Aggiungi l'incantesimo \"sonno\" al tuo repertorio, con la lettera 'b'.");
check("ink", nh.gettext("The magical ink in this spellbook is very faded."),
      "L'inchiostro magico di questo libro di incantesimi è molto sbiadito.");

-- the lines of ^X: a number is %s in the key, put back by the formatter
check("^X, a number", nh.i18n_format(" Your strength is %s.", "18/02"),
      " La tua forza è 18/02.");
check("^X, two numbers", nh.i18n_format(" You have %s out of %s hit points.", "7", "12"),
      " Hai 7 punti ferita su 12.");
check("^X, the peak", nh.i18n_format(" Your charisma is %s (current; peak:%s).", "5", "11"),
      " Il tuo carisma è 5 (attuale; massimo: 11).");
check("^X, hero agreement", nh.gettext(" You are satiated."), " Sei sazia.");
check("^X, wallet", nh.i18n_format(" Your wallet contains %s zorkmids.", "36"),
      " Il tuo portafoglio contiene 36 monete d'oro.");
check("^X, time", nh.i18n_format(" Total elapsed playing time is %s minutes and %s seconds.", "2", "38"),
      " Il tempo di gioco trascorso è di 2 minuti e 38 secondi.");
check("^X, the god", nh.i18n_format(" %s is very angry with you.", "Crom"),
      " Crom è molto in collera con te.");
check("^X, skill", nh.i18n_format(" You have basic skill with %s and can enhance that.", "pugnale"),
      " Abilità (pugnale): base, puoi migliorarla.");
-- the same lines as enlght_out() looks them up: each number, with a
-- leading minus sign or a strength over 18, made %s and put back; a line
-- without a number is left to the window, a line the catalog lacks stays
check("^X line, two numbers", nh.enl_test(" You have 7 out of 12 hit points."),
      " Hai 7 punti ferita su 12.");
check("^X line, negative", nh.enl_test(" Your armor class is -3."),
      " La tua classe armatura è -3.");
check("^X line, the best", nh.enl_test(" Your armor class is -99, the best possible."),
      " La tua classe armatura è -99, la migliore possibile.");
check("^X line, 18/02", nh.enl_test(" Your strength is 18/02."),
      " La tua forza è 18/02.");
check("^X line, 18/**", nh.enl_test(" Your strength is 18/**."),
      " La tua forza è 18/**.");
check("^X line, no number", nh.enl_test(" You are satiated."), " You are satiated.");
check("^X line, not in the catalog", nh.enl_test(" You are 3-legged and 2 feet tall."),
      " You are 3-legged and 2 feet tall.");
check("conduct", nh.gettext(" You have been a pacifist."), " Sei stata pacifista.");
check("conduct, genitive-free", nh.gettext(" You have never genocided any monsters."),
      " Non hai mai compiuto un genocidio.");

-- #overview, the loot menu, the inventory
check("overview, items", nh.gettext("a temple and some altars"), "un tempio e alcuni altari");
check("overview, feminine", nh.gettext("many fountains"), "molte fontane");
check("overview, god", nh.i18n_format(" to %s", "Odin"), " dedicato a Odin");
check("loot menu", nh.i18n_format("stash one item into %s", "il sacco"), "riponi un oggetto dentro il sacco");
check("loot menu, both", nh.gettext("both reversed; put in, then take out"),
      "entrambi al contrario; metti dentro, poi tira fuori");
check("in total", nh.i18n_format(" (%ld in total).", 28), " (28 in totale).");
check("lifting", nh.gettext("You have extreme difficulty removing"),
      "Hai estrema difficoltà a estrarre");
check("sounds", nh.gettext("You hear water falling on coins."),
      "Senti acqua che cade su delle monete.");
check("sounds, asleep", nh.gettext("You dream that you hear a loud ZOT!"),
      "Sogni di sentire un forte ZOT!");
check("sounds, god", nh.i18n_format("You hear someone praising %s.", "Odin"),
      "Senti qualcuno che loda Odin.");

-- a priest, in the language, the god after it
local m = nh.monnames("priest", { priest = true });
check("priest", m.Monnam, "Il sacerdote di Odin");
check("a priest", m.Amonnam, "Un sacerdote di Odin");
m = nh.monnames("priestess", { priest = true, female = true,
                               invisible = true, seeinv = true });
check("priestess, invisible", m.Monnam, "La sacerdotessa invisibile di Odin");
-- a temple priest polymorphed into a newt is a newt, as in English (#1798)
m = nh.monnames("newt", { priest = true });
check("polymorphed priest", m.Monnam, "Il tritone di Odin");

nh.language("");
nh.i18n_charset(orig_set);
nh.language(orig_lang);
nh.i18n_female(orig_female);
