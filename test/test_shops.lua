-- Test the shop sentences: the shop type words (context "shop"), the
-- shopkeeper's name as a name that takes no article, and the sentences of
-- u_entered_shop() and shk_chat().  With a language that has a grammar
-- section a shop type is a noun the way a feature is, so a translation can
-- put a preposition and an article before it and drop the 's that
-- s_suffix() glues on a shopkeeper's name; the sentences are whole formats
-- with no English fragment in the middle.
--
-- golden: the shop type names of src/shknam.c and what the game says with
-- no language and with a catalog that knows nothing about shops.
-- test/lang_zk.po has the Italian words and sentences; tools/nhtest.py
-- copies it in.

local orig_lang = nh.language();

local function check(what, got, want)
   if got ~= want then
      error(what .. ": got \"" .. tostring(got) .. "\", wanted \""
            .. tostring(want) .. "\"", 2);
   end
end

-- { English name from shtypes[] in src/shknam.c, Italian word in
-- lang_zk.po }
local types = {
 { "general store", "emporio" },
 { "used armor dealership", "rivendita di armature usate" },
 { "second-hand bookstore", "libreria dell'usato" },
 { "liquor emporium", "emporio di liquori" },
 { "antique weapons outlet", "bottega di armi antiche" },
 { "delicatessen", "gastronomia" },
 { "jewelers", "gioielleria" },
 { "quality apparel and accessories",
   "negozio di abbigliamento e accessori di qualit\u{e0}" },
 { "hardware store", "ferramenta" },
 { "rare books", "libreria antiquaria" },
 { "health food store", "negozio di alimenti naturali" },
 { "lighting store", "negozio di illuminazione" },
};

local function english_types(what)
   local got = nh.shoptypes();
   check(what .. " number of shop types", #got, #types);
   for i, t in ipairs(types) do
      check(what .. " shop type " .. i, got[i], t[1]);
   end
end

nh.language("");
english_types("no language");
check("language(zz)", nh.language("zz"), "zz");
english_types("zz");

check("language(zk)", nh.language("zk"), "zk");
local got = nh.shoptypes();
for i, t in ipairs(types) do
   check("shop type " .. i, got[i], t[2]);
end
check("registered English type", nh.i18n_english(got[1]), "general store");
check("an(), masculine", nh.an(got[1]), "un emporio");
check("an(), feminine", nh.an(got[7]), "una gioielleria");
check("format, the type",
      nh.i18n_format("Welcome to %s!", got[7]), "Welcome to gioielleria!");

-- a shop with a shopkeeper in it, the hero inside
local function shop_level(rtype)
   des.reset_level();
   des.level_flags("noflip");
   des.level_init({ style = "solidfill", fg = " ", lit = true });
   des.map([[
---------
|.......|
|.......|
|.......+
---------
]]);
   des.region({ region = { 1, 1, 7, 3 }, type = rtype, filled = 1, lit = 1 });
   des.door("open", 8, 3);
   des.teleport_region({ region = { 1, 1, 3, 2 }, dir = "both" });
   des.finalize_level();
end

nh.language("");
shop_level("shop");
local _, name, female, plname = nh.shop("enter", { visitct = 1 });
local he, his, him = "he", "his", "him";
if female then he, his, him = "she", "her", "her"; end
local shk = nh.s_suffix(name);
local P = plname;

-- the sentences: { function that makes the shop say them, English,
-- Italian }; a table of English alternatives is one of the three moods of
-- a shopkeeper whose temper the game rolls
local function say(what, opts)
   local msgs = nh.shop(what, opts);
   return msgs;
end

local function lines(...)
   return table.concat({ ... }, "\n");
end

local enter = {
 { "welcome", { visitct = 0, customer = P },
   "\"Velkommen, " .. P .. "!  Welcome to " .. shk .. " general store!\"",
   "\"Velkommen, " .. P .. "!  Benvenut" .. "a nell'emporio di " .. name
   .. "!\"" },
 { "welcome again", { visitct = 1, customer = P },
   "\"Velkommen, " .. P .. "!  Welcome again to " .. shk
   .. " general store!\"",
   "\"Velkommen, " .. P .. "!  Bentornata nell'emporio di " .. name
   .. "!\"" },
 { "deaf", { deaf = true, visitct = 1, customer = P },
   "You enter " .. shk .. " general store again!",
   "Entri di nuovo nell'emporio di " .. name .. "!" },
 { "deaf, first time", { deaf = true, visitct = 0, customer = P },
   "You enter " .. shk .. " general store!",
   "Entri nell'emporio di " .. name .. "!" },
 { "angry", { angry = true, visitct = 1, customer = P },
   "\"So, " .. P .. ", you dare return to " .. shk .. " general store?!\"",
   "\"Allora, " .. P .. ", osi tornare nell'emporio di " .. name .. "?!\"" },
 { "surcharge", { surcharge = 1, visitct = 1, customer = P },
   "\"Back again, " .. P .. "?  I've got my eye on you.\"",
   "\"Di nuovo qui, " .. P .. "?  Ti tengo d'occhio.\"" },
 { "surcharge, deaf", { surcharge = 1, deaf = true, visitct = 1,
                        customer = P },
   "The atmosphere at " .. shk .. " general store seems unwelcoming.",
   "L'atmosfera nell'emporio di " .. name .. " sembra ostile." },
};
for _, c in ipairs(enter) do
   nh.language("");
   check("English: " .. c[1], say("enter", c[2]), c[3]);
   nh.language("zz");
   check("no shop words: " .. c[1], say("enter", c[2]), c[3]);
   nh.language("zk");
   check("Italian: " .. c[1], say("enter", c[2]), c[4]);
end

-- the angry shopkeeper's three moods when the hero cannot hear
local moods = {
   { "quite upset", "piuttosto contrariat" },
   { "ticked off", "seccat" },
   { "furious", "furios" },
};
local ao = female and "a" or "o";
local seen_en, seen_it = {}, {};
for n = 1, 24 do
   nh.language("");
   local en = say("enter", { angry = true, deaf = true, visitct = 1,
                             customer = P });
   nh.language("zk");
   local it = say("enter", { angry = true, deaf = true, visitct = 1,
                             customer = P });
   local found;
   for i, m in ipairs(moods) do
      if en == name .. " seems " .. m[1] .. " over your return to " .. his
         .. " general store!" then
         found = i;
      end
   end
   if not found then
      error("angry, deaf, English: got \"" .. en .. "\"");
   end
   check("angry, deaf, Italian " .. moods[found][1], it,
         name .. " sembra " .. moods[found][2] .. ao
         .. " per il tuo ritorno nel suo emporio!");
   seen_en[found] = true;
end
check("all three moods seen", seen_en[1] and seen_en[2] and seen_en[3], true);

-- invisible: the sentences already in the catalog
nh.language("");
check("English: invisible", say("enter", { invis = true, visitct = 1,
                                           customer = P }),
      lines(name .. " senses your presence.",
            "\"Invisible customers are not welcome!\""));

-- another shop type: a feminine word, and a name that ends in s
nh.language("zk");
shop_level("potion shop");
local _, name2 = nh.shop("enter", { visitct = 1 });
local shk2 = nh.s_suffix(name2);
nh.language("");
check("English: potion shop",
      say("enter", { visitct = 0, customer = P }),
      "\"Velkommen, " .. P .. "!  Welcome to " .. shk2
      .. " liquor emporium!\"");
nh.language("zk");
check("Italian: potion shop, masculine",
      say("enter", { visitct = 0, customer = P }),
      "\"Velkommen, " .. P .. "!  Benvenuta nell'emporio di liquori di "
      .. name2 .. "!\"");
shop_level("ring shop");
local _, name3 = nh.shop("enter", { visitct = 1 });
check("Italian: ring shop, feminine",
      say("enter", { visitct = 0, customer = P }),
      "\"Velkommen, " .. P .. "!  Benvenuta nella gioielleria di " .. name3
      .. "!\"");

-- the name is a name: no article from an(), whatever its gender
check("an() on a shopkeeper's name", nh.an(name3), name3);
check("format with the name, no article",
      nh.i18n_format("%s says hello.", name3), name3 .. " says hello.");

-- formats with a shop type, as the game passes them
nh.language("zk");
check("thank you, glad",
      nh.i18n_format("\"Thank you for shopping in %s %s!\"",
                     nh.s_suffix(name3), nh.shoptypes()[7]),
      "\"Grazie per aver fatto acquisti nella gioielleria di " .. name3
      .. "!\"");
check("thank you, wary",
      nh.i18n_format("\"Thank you for shopping in %s %s.\"",
                     nh.s_suffix(name3), nh.shoptypes()[1]),
      "\"Grazie per aver fatto acquisti nell'emporio di " .. name3 .. ".\"");

-- shk_chat()
nh.language("");
shop_level("shop");
local _, name4, female4 = nh.shop("chat", { customer = P });
local he4 = female4 and "she" or "he";
local him4 = female4 and "her" or "him";
local chat = {
 { "angry, robbed", { angry = true, robbed = 5 },
   name4 .. " mentions how much " .. he4 .. " dislikes non-paying customers.",
   name4 .. " dice di non sopportare i clienti che non pagano." },
 { "angry, deaf", { angry = true, deaf = true },
   name4 .. " indicates how much " .. he4 .. " dislikes rude customers.",
   name4 .. " fa capire di non sopportare i clienti maleducati." },
 { "following", { following = true, customer = "Zed" },
   "\"Velkommen " .. P .. "!  I was looking for Zed.\"",
   "\"Velkommen " .. P .. "!  Cercavo Zed.\"" },
 { "following, forgot to pay", { following = true, customer = P },
   "\"Velkommen " .. P .. "!  Didn't you forget to pay?\"",
   "\"Velkommen " .. P .. "!  Non hai dimenticato di pagare?\"" },
 { "following, forgot to pay, deaf",
   { following = true, customer = P, deaf = true },
   name4 .. " taps you on the arm.",
   name4 .. " ti d\u{e0} un colpetto sul braccio." },
 { "debit", { debit = 5 },
   name4 .. " reminds you that you owe " .. him4 .. " 5 zorkmids.",
   name4 .. " ti ricorda che gli devi 5 zecchini." },
 { "debit, deaf", { debit = 1, deaf = true },
   name4 .. " indicates that you owe " .. him4 .. " 1 zorkmid.",
   name4 .. " indica che gli devi 1 zecchino." },
 { "credit", { credit = 7 },
   name4 .. " encourages you to use your 7 zorkmids of credit.",
   name4 .. " ti incoraggia a usare i tuoi 7 zecchini di credito." },
 { "robbed", { robbed = 9 },
   name4 .. " complains about a recent robbery.",
   name4 .. " si lamenta di un recente furto." },
 { "robbed, deaf", { robbed = 9, deaf = true },
   name4 .. " indicates concern about a recent robbery.",
   name4 .. " mostra preoccupazione per un recente furto." },
 { "surcharge", { surcharge = 1 },
   name4 .. " warns you that " .. he4 .. " is watching you carefully.",
   name4 .. " ti avverte che ti tiene d'occhio." },
 { "surcharge, deaf", { surcharge = 1, deaf = true },
   name4 .. " indicates that " .. he4 .. " is watching you carefully.",
   name4 .. " fa capire che ti tiene d'occhio." },
 { "shoplifters", {},
   name4 .. " talks about the problem of shoplifters.",
   name4 .. " parla del problema dei taccheggiatori." },
};
for _, c in ipairs(chat) do
   nh.language("");
   check("English chat: " .. c[1], say("chat", c[2]), c[3]);
   nh.language("zz");
   check("no shop words, chat: " .. c[1], say("chat", c[2]), c[3]);
   nh.language("zk");
   check("Italian chat: " .. c[1], say("chat", c[2]), c[4]);
end

nh.language("");
english_types("no language, after");
nh.language(orig_lang);
