#pragma once

#include <string>
#include "raylib.h"

// Simple item representation. Items can carry a small stat buff (ad, ap, hp, etc.)
struct Item {
    std::string id; // internal id
    std::string name;
    std::string iconPath; // optional icon path
    Texture2D icon = {0};
    // Stat modifiers (applied additively when equipped)
    float bonusAd = 0.0f;
    float bonusAp = 0.0f;
    float bonusHp = 0.0f;
    float bonusAttackSpeed = 0.0f; // additional attacks/sec

    Item() = default;
    Item(const std::string &i, const std::string &n) : id(i), name(n) {}

    void LoadIconFallback() {
        if (icon.id != 0) return;
        if (!iconPath.empty()) {
            icon = LoadTexture(iconPath.c_str());
            if (icon.id != 0) return;
        }
        // fallback: create a simple purple square texture
        Image img = GenImageColor(ITEM_ICON_SIZE, ITEM_ICON_SIZE, PURPLE);
        icon = LoadTextureFromImage(img);
        UnloadImage(img);
    }
};

// Small factory to create a handful of items for demo/tuning.
// In the future this could be data-driven (JSON).
static inline std::vector<Item> GetDefaultItemPool() {
    std::vector<Item> out;
    Item b1("BF_SWORD", "B.F. Sword"); b1.bonusAd = 15.0f; out.push_back(b1);
    Item b2("SPEAR_OF_SHOJN", "Spear of Shojin"); b2.bonusAd = 8.0f; b2.bonusAttackSpeed = 0.25f; out.push_back(b2);
    Item b3("RABADON", "Rabadon's Deathcap"); b3.bonusAp = 20.0f; out.push_back(b3);
    Item b4("CHAINMAIL", "Chainmail"); b4.bonusHp = 120.0f; out.push_back(b4);
    Item b5("RUNAAN", "Runaan's" ); b5.bonusAttackSpeed = 0.2f; out.push_back(b5);
    Item b6("ZEAL", "Zeal"); b6.bonusAttackSpeed = 0.15f; out.push_back(b6);
    return out;
}
