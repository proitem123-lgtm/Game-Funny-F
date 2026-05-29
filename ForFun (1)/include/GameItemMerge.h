#pragma once

#include "Item.h"
#include <vector>
#include <map>
#include <string>
#include <algorithm>

// GameItemMerge.h
// Contains base component definitions and recipes for combining items.
// All IDs here should match Item.id values used in Item.h

// Helper: canonicalize a component list into sorted vector for recipe lookup
static inline std::vector<std::string> CanonicalizeComponents(const std::vector<std::string> &in) {
    std::vector<std::string> out = in;
    std::sort(out.begin(), out.end());
    return out;
}

// Return the base components available for drops (components only) — 8 base items
static inline std::vector<Item> GetBaseComponentPool() {
    std::vector<Item> out;
    Item b1("BF_SWORD", "B.F. Sword"); b1.bonusAd = 15.0f; out.push_back(b1);
    Item b2("RECURVE_BOW", "Recurve Bow"); b2.bonusAttackSpeed = 0.20f; out.push_back(b2);
    Item b3("NEEDLESSLY_LARGE_ROD", "Needlessly Large Rod"); b3.bonusAp = 20.0f; out.push_back(b3);
    Item b4("CHAINMAIL", "Chainmail"); b4.bonusHp = 120.0f; out.push_back(b4);
    Item b5("NEGATRON_CLOAK", "Negatron Cloak"); b5.bonusHp = 80.0f; b5.bonusAp = 5.0f; out.push_back(b5);
    Item b6("GIANTS_BELT", "Giant's Belt"); b6.bonusHp = 200.0f; out.push_back(b6);
    Item b7("TEAR_OF_GODDESS", "Tear of the Goddess"); b7.bonusAp = 10.0f; b7.bonusAd = 3.0f; out.push_back(b7);
    Item b8("SPATULA", "Spatula"); b8.bonusHp = 50.0f; b8.bonusAp = 5.0f; out.push_back(b8);
    return out;
}

// Recipe map: sorted component IDs -> combined Item
// IMPORTANT: Only use IDs from the 8 base components above!
static inline std::map<std::vector<std::string>, Item> GetCombineRecipes() {
    std::map<std::vector<std::string>, Item> m;

    // ===== OFFENSIVE (BF_SWORD combos) =====
    // Infinity Edge: BF_SWORD + BF_SWORD → +35 AD
    {
        Item inf("INFINITY_EDGE", "Infinity Edge");
        inf.bonusAd = 35.0f;
        m.emplace(CanonicalizeComponents({"BF_SWORD","BF_SWORD"}), inf);
    }
    // Bloodthirster: BF_SWORD + NEGATRON_CLOAK → +20 AD, +150 HP
    {
        Item bt("BLOODTHIRSTER", "Bloodthirster");
        bt.bonusAd = 20.0f; bt.bonusHp = 150.0f;
        m.emplace(CanonicalizeComponents({"BF_SWORD","NEGATRON_CLOAK"}), bt);
    }
    // Deathblade: BF_SWORD + GIANTS_BELT → +25 AD, +100 HP
    {
        Item db("DEATHBLADE", "Deathblade");
        db.bonusAd = 25.0f; db.bonusHp = 100.0f;
        m.emplace(CanonicalizeComponents({"BF_SWORD","GIANTS_BELT"}), db);
    }
    // Hextech Gunblade: BF_SWORD + NEEDLESSLY_LARGE_ROD → +12 AD, +12 AP, +80 HP
    {
        Item gunblade("HEXTECH_GUNBLADE", "Hextech Gunblade");
        gunblade.bonusAd = 12.0f; gunblade.bonusAp = 12.0f; gunblade.bonusHp = 80.0f;
        m.emplace(CanonicalizeComponents({"BF_SWORD","NEEDLESSLY_LARGE_ROD"}), gunblade);
    }
    // Spear of Shojin: BF_SWORD + TEAR_OF_GODDESS → +10 AD, +10 AP
    {
        Item shojin("SPEAR_OF_SHOJN", "Spear of Shojin");
        shojin.bonusAd = 10.0f; shojin.bonusAp = 10.0f;
        m.emplace(CanonicalizeComponents({"BF_SWORD","TEAR_OF_GODDESS"}), shojin);
    }
    // Guardian Angel: BF_SWORD + CHAINMAIL → +80 HP, +10 AD
    {
        Item ga("GUARDIAN_ANGEL", "Guardian Angel");
        ga.bonusHp = 80.0f; ga.bonusAd = 10.0f;
        m.emplace(CanonicalizeComponents({"BF_SWORD","CHAINMAIL"}), ga);
    }

    // ===== ATTACK SPEED (RECURVE_BOW combos) =====
    // Guinsoo's Rageblade: RECURVE_BOW + RECURVE_BOW → +45% AS
    {
        Item guinsoo("GUINSOO", "Guinsoo's Rageblade");
        guinsoo.bonusAttackSpeed = 0.45f;
        m.emplace(CanonicalizeComponents({"RECURVE_BOW","RECURVE_BOW"}), guinsoo);
    }
    // Runaan's Hurricane: RECURVE_BOW + NEGATRON_CLOAK → +25% AS, +6 AD
    {
        Item hurricane("RUNAAN", "Runaan's Hurricane");
        hurricane.bonusAttackSpeed = 0.25f; hurricane.bonusAd = 6.0f;
        m.emplace(CanonicalizeComponents({"RECURVE_BOW","NEGATRON_CLOAK"}), hurricane);
    }
    // Statikk Shiv: RECURVE_BOW + TEAR_OF_GODDESS → +20% AS, +10 AP
    {
        Item shiv("STATIKK_SHIV", "Statikk Shiv");
        shiv.bonusAttackSpeed = 0.20f; shiv.bonusAp = 10.0f;
        m.emplace(CanonicalizeComponents({"RECURVE_BOW","TEAR_OF_GODDESS"}), shiv);
    }
    // Rapid Firecannon: RECURVE_BOW + CHAINMAIL → +30% AS, +60 HP
    {
        Item rapid("RAPID_FIRE", "Rapid Firecannon");
        rapid.bonusAttackSpeed = 0.30f; rapid.bonusHp = 60.0f;
        m.emplace(CanonicalizeComponents({"RECURVE_BOW","CHAINMAIL"}), rapid);
    }
    // Titan's Resolve: RECURVE_BOW + GIANTS_BELT → +15% AS, +200 HP
    {
        Item titan("TITANS_RESOLVE", "Titan's Resolve");
        titan.bonusAttackSpeed = 0.15f; titan.bonusHp = 200.0f;
        m.emplace(CanonicalizeComponents({"RECURVE_BOW","GIANTS_BELT"}), titan);
    }
    // Giant Slayer: RECURVE_BOW + NEEDLESSLY_LARGE_ROD → +15% AS, +15 AP
    {
        Item gs("GIANT_SLAYER", "Giant Slayer");
        gs.bonusAttackSpeed = 0.15f; gs.bonusAp = 15.0f;
        m.emplace(CanonicalizeComponents({"RECURVE_BOW","NEEDLESSLY_LARGE_ROD"}), gs);
    }

    // ===== AP ITEMS (ROD combos) =====
    // Rabadon's Deathcap: NEEDLESSLY_LARGE_ROD + NEEDLESSLY_LARGE_ROD → +45 AP
    {
        Item raba("RABADON", "Rabadon's Deathcap");
        raba.bonusAp = 45.0f;
        m.emplace(CanonicalizeComponents({"NEEDLESSLY_LARGE_ROD","NEEDLESSLY_LARGE_ROD"}), raba);
    }
    // Morellonomicon: NEEDLESSLY_LARGE_ROD + GIANTS_BELT → +20 AP, +150 HP
    {
        Item morello("MORELLO", "Morellonomicon");
        morello.bonusAp = 20.0f; morello.bonusHp = 150.0f;
        m.emplace(CanonicalizeComponents({"NEEDLESSLY_LARGE_ROD","GIANTS_BELT"}), morello);
    }
    // Zhonya's Hourglass: NEEDLESSLY_LARGE_ROD + CHAINMAIL → +20 AP, +100 HP
    {
        Item zhonya("ZHONYA", "Zhonya's Hourglass");
        zhonya.bonusAp = 20.0f; zhonya.bonusHp = 100.0f;
        m.emplace(CanonicalizeComponents({"NEEDLESSLY_LARGE_ROD","CHAINMAIL"}), zhonya);
    }
    // Luden's Echo: NEEDLESSLY_LARGE_ROD + TEAR_OF_GODDESS → +25 AP, +5 AD
    {
        Item ludens("LUDENS", "Luden's Echo");
        ludens.bonusAp = 25.0f; ludens.bonusAd = 5.0f;
        m.emplace(CanonicalizeComponents({"NEEDLESSLY_LARGE_ROD","TEAR_OF_GODDESS"}), ludens);
    }
    // Jeweled Gauntlet: NEEDLESSLY_LARGE_ROD + NEGATRON_CLOAK → +20 AP, +60 HP
    {
        Item jg("JEWELED_GAUNTLET", "Jeweled Gauntlet");
        jg.bonusAp = 20.0f; jg.bonusHp = 60.0f;
        m.emplace(CanonicalizeComponents({"NEEDLESSLY_LARGE_ROD","NEGATRON_CLOAK"}), jg);
    }
    // Ionic Spark: NEEDLESSLY_LARGE_ROD + RECURVE_BOW → +20 AP, +10% AS
    {
        Item ionic("IONIC_SPARK", "Ionic Spark");
        ionic.bonusAp = 20.0f; ionic.bonusAttackSpeed = 0.10f;
        m.emplace(CanonicalizeComponents({"NEEDLESSLY_LARGE_ROD","RECURVE_BOW"}), ionic);
    }

    // ===== DEFENSIVE (CHAINMAIL combos) =====
    // Warmog's Armor: CHAINMAIL + CHAINMAIL → +300 HP
    {
        Item warmog("WARMOG", "Warmog's Armor");
        warmog.bonusHp = 300.0f;
        m.emplace(CanonicalizeComponents({"CHAINMAIL","CHAINMAIL"}), warmog);
    }
    // Bramble Vest: CHAINMAIL + NEGATRON_CLOAK → +180 HP, +5 AD
    {
        Item bramble("BRAMBLE_VEST", "Bramble Vest");
        bramble.bonusHp = 180.0f; bramble.bonusAd = 5.0f;
        m.emplace(CanonicalizeComponents({"CHAINMAIL","NEGATRON_CLOAK"}), bramble);
    }
    // Sunfire Cape: CHAINMAIL + GIANTS_BELT → +250 HP
    {
        Item sunfire("SUNFIRE", "Sunfire Cape");
        sunfire.bonusHp = 250.0f;
        m.emplace(CanonicalizeComponents({"CHAINMAIL","GIANTS_BELT"}), sunfire);
    }
    // Frozen Heart: CHAINMAIL + TEAR_OF_GODDESS → +120 HP, +10 AP
    {
        Item fh("FROZEN_HEART", "Frozen Heart");
        fh.bonusHp = 120.0f; fh.bonusAp = 10.0f;
        m.emplace(CanonicalizeComponents({"CHAINMAIL","TEAR_OF_GODDESS"}), fh);
    }

    // ===== HP / BELT (GIANTS_BELT combos) =====
    // Redemption: GIANTS_BELT + TEAR_OF_GODDESS → +200 HP, +5 AP
    {
        Item redemp("REDEMPTION", "Redemption");
        redemp.bonusHp = 200.0f; redemp.bonusAp = 5.0f;
        m.emplace(CanonicalizeComponents({"GIANTS_BELT","TEAR_OF_GODDESS"}), redemp);
    }
    // Zephyr: GIANTS_BELT + NEGATRON_CLOAK → +200 HP
    {
        Item zephyr("ZEPHYR", "Zephyr");
        zephyr.bonusHp = 200.0f;
        m.emplace(CanonicalizeComponents({"GIANTS_BELT","NEGATRON_CLOAK"}), zephyr);
    }
    // Gargoyle Stoneplate: GIANTS_BELT + GIANTS_BELT → +400 HP
    {
        Item gargoyle("GARGOYLE", "Gargoyle Stoneplate");
        gargoyle.bonusHp = 400.0f;
        m.emplace(CanonicalizeComponents({"GIANTS_BELT","GIANTS_BELT"}), gargoyle);
    }

    // ===== TEAR combos =====
    // Archangel's Staff: TEAR_OF_GODDESS + TEAR_OF_GODDESS → +20 AP, +60 HP
    {
        Item arch("ARCHANGEL", "Archangel's Staff");
        arch.bonusAp = 20.0f; arch.bonusHp = 60.0f;
        m.emplace(CanonicalizeComponents({"TEAR_OF_GODDESS","TEAR_OF_GODDESS"}), arch);
    }
    // Chalice of Power: TEAR_OF_GODDESS + NEGATRON_CLOAK → +10 AP, +80 HP
    {
        Item chalice("CHALICE", "Chalice of Power");
        chalice.bonusAp = 10.0f; chalice.bonusHp = 80.0f;
        m.emplace(CanonicalizeComponents({"TEAR_OF_GODDESS","NEGATRON_CLOAK"}), chalice);
    }
    // Hand of Justice: TEAR_OF_GODDESS + GIANTS_BELT → +8 AD, +8 AP, +100 HP
    {
        Item hoj("HAND_OF_JUSTICE", "Hand of Justice");
        hoj.bonusAd = 8.0f; hoj.bonusAp = 8.0f; hoj.bonusHp = 100.0f;
        m.emplace(CanonicalizeComponents({"TEAR_OF_GODDESS","GIANTS_BELT"}), hoj);
    }
    // Blue Buff: TEAR_OF_GODDESS + CHAINMAIL → +10 AD, +10 AP, +60 HP
    {
        Item blue("BLUE_BUFF", "Blue Buff");
        blue.bonusAd = 10.0f; blue.bonusAp = 10.0f; blue.bonusHp = 60.0f;
        m.emplace(CanonicalizeComponents({"TEAR_OF_GODDESS","CHAINMAIL"}), blue);
    }

    // ===== NEGATRON combos =====
    // Dragon's Claw: NEGATRON_CLOAK + NEGATRON_CLOAK → +160 HP, +10 AP
    {
        Item dclaw("DRAGON_CLAW", "Dragon's Claw");
        dclaw.bonusHp = 160.0f; dclaw.bonusAp = 10.0f;
        m.emplace(CanonicalizeComponents({"NEGATRON_CLOAK","NEGATRON_CLOAK"}), dclaw);
    }
    // Quicksilver: NEGATRON_CLOAK + GIANTS_BELT → +120 HP, +5 AP
    {
        Item qss("QUICKSILVER", "Quicksilver");
        qss.bonusHp = 120.0f; qss.bonusAp = 5.0f;
        m.emplace(CanonicalizeComponents({"NEGATRON_CLOAK","GIANTS_BELT"}), qss);
    }

    // ===== SPATULA combos =====
    // Force of Nature: SPATULA + SPATULA → +100 HP, +5 AD, +5 AP
    {
        Item fon("FORCE_OF_NATURE", "Force of Nature");
        fon.bonusHp = 100.0f; fon.bonusAd = 5.0f; fon.bonusAp = 5.0f;
        m.emplace(CanonicalizeComponents({"SPATULA","SPATULA"}), fon);
    }
    // Youmuu's Ghostblade: SPATULA + BF_SWORD → +12 AD, +50 HP
    {
        Item youmuu("YOUMUU", "Youmuu's Ghostblade");
        youmuu.bonusAd = 12.0f; youmuu.bonusHp = 50.0f;
        m.emplace(CanonicalizeComponents({"SPATULA","BF_SWORD"}), youmuu);
    }
    // Mage Hat: SPATULA + NEEDLESSLY_LARGE_ROD → +15 AP, +50 HP
    {
        Item magecap("MAGE_HAT", "Mage Hat");
        magecap.bonusAp = 15.0f; magecap.bonusHp = 50.0f;
        m.emplace(CanonicalizeComponents({"SPATULA","NEEDLESSLY_LARGE_ROD"}), magecap);
    }
    // Knight's Vow: SPATULA + CHAINMAIL → +80 HP, +5 AD
    {
        Item knight("KNIGHTS_VOW", "Knight's Vow");
        knight.bonusHp = 80.0f; knight.bonusAd = 5.0f;
        m.emplace(CanonicalizeComponents({"SPATULA","CHAINMAIL"}), knight);
    }
    // Frozen Mallet: SPATULA + GIANTS_BELT → +200 HP
    {
        Item mallet("FROZEN_MALLET", "Frozen Mallet");
        mallet.bonusHp = 200.0f;
        m.emplace(CanonicalizeComponents({"SPATULA","GIANTS_BELT"}), mallet);
    }
    // Runaan's Tempest: SPATULA + RECURVE_BOW → +15% AS, +50 HP
    {
        Item tempest("RUNAAN_TEMPEST", "Runaan's Tempest");
        tempest.bonusAttackSpeed = 0.15f; tempest.bonusHp = 50.0f;
        m.emplace(CanonicalizeComponents({"SPATULA","RECURVE_BOW"}), tempest);
    }

    return m;
}

// Display strings for item stats
static inline std::map<std::string, std::string> GetItemStatusDisplay() {
    std::map<std::string, std::string> m;
    // Base components
    m["BF_SWORD"] = "+15 AD";
    m["RECURVE_BOW"] = "+20% AS";
    m["NEEDLESSLY_LARGE_ROD"] = "+20 AP";
    m["CHAINMAIL"] = "+120 HP";
    m["NEGATRON_CLOAK"] = "+80 HP, +5 AP";
    m["GIANTS_BELT"] = "+200 HP";
    m["TEAR_OF_GODDESS"] = "+10 AP, +3 AD";
    m["SPATULA"] = "+50 HP, +5 AP";
    // Combined
    m["INFINITY_EDGE"] = "+35 AD";
    m["BLOODTHIRSTER"] = "+20 AD, +150 HP";
    m["DEATHBLADE"] = "+25 AD, +100 HP";
    m["HEXTECH_GUNBLADE"] = "+12 AD, +12 AP, +80 HP";
    m["SPEAR_OF_SHOJN"] = "+10 AD, +10 AP";
    m["GUARDIAN_ANGEL"] = "+80 HP, +10 AD";
    m["GUINSOO"] = "+45% AS";
    m["RUNAAN"] = "+25% AS, +6 AD";
    m["STATIKK_SHIV"] = "+20% AS, +10 AP";
    m["RAPID_FIRE"] = "+30% AS, +60 HP";
    m["TITANS_RESOLVE"] = "+15% AS, +200 HP";
    m["GIANT_SLAYER"] = "+15% AS, +15 AP";
    m["RABADON"] = "+45 AP";
    m["MORELLO"] = "+20 AP, +150 HP";
    m["ZHONYA"] = "+20 AP, +100 HP";
    m["LUDENS"] = "+25 AP, +5 AD";
    m["JEWELED_GAUNTLET"] = "+20 AP, +60 HP";
    m["IONIC_SPARK"] = "+20 AP, +10% AS";
    m["WARMOG"] = "+300 HP";
    m["BRAMBLE_VEST"] = "+180 HP, +5 AD";
    m["SUNFIRE"] = "+250 HP";
    m["FROZEN_HEART"] = "+120 HP, +10 AP";
    m["REDEMPTION"] = "+200 HP, +5 AP";
    m["ZEPHYR"] = "+200 HP";
    m["GARGOYLE"] = "+400 HP";
    m["ARCHANGEL"] = "+20 AP, +60 HP";
    m["CHALICE"] = "+10 AP, +80 HP";
    m["HAND_OF_JUSTICE"] = "+8 AD, +8 AP, +100 HP";
    m["BLUE_BUFF"] = "+10 AD, +10 AP, +60 HP";
    m["DRAGON_CLAW"] = "+160 HP, +10 AP";
    m["QUICKSILVER"] = "+120 HP, +5 AP";
    m["FORCE_OF_NATURE"] = "+100 HP, +5 AD, +5 AP";
    m["YOUMUU"] = "+12 AD, +50 HP";
    m["MAGE_HAT"] = "+15 AP, +50 HP";
    m["KNIGHTS_VOW"] = "+80 HP, +5 AD";
    m["FROZEN_MALLET"] = "+200 HP";
    m["RUNAAN_TEMPEST"] = "+15% AS, +50 HP";
    return m;
}

// Attempt to combine items into a resulting Item.
// components: vector of item ids (strings). Returns true and sets out if a recipe exists.
static inline bool TryCombineComponents(const std::vector<std::string> &components, Item &out) {
    auto recipes = GetCombineRecipes();
    auto key = CanonicalizeComponents(components);
    auto it = recipes.find(key);
    if (it != recipes.end()) { out = it->second; return true; }
    return false;
}