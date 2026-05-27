#include "Component.h"

class Champion;
class TraitManager {
public:
    void ApplyBuffs(std::vector<std::shared_ptr<Champion>>& board) {
        std::map<Trait, int> counts;
        for (auto& c : board) {
            for (auto t : c->traits) counts[t]++;
        }

        for (auto& c : board) {
            // Ví dụ: 3 Ionia tăng 50% AD
            if (std::find(c->traits.begin(), c->traits.end(), Trait::IONIA) != c->traits.end()) {
                if (counts[Trait::IONIA] >= 3) c->stats.ad *= 1.5f;
            }
        }
    }
};

struct ShopItem {
    Champion* champion; // Con trỏ đến mẫu Champion để tạo instance
    std::string name;
    int cost;
    // Icon is accessed via champion->icon
};

class ShopManager {
public:
    int gold = 10;
    int xp = 2;
    // Update iconPath to point to your asset files (place images under D:\ForFun\assets\)
    std::vector<ShopItem> pool = {
        // Cost 1
        {new Annie(), "Annie", 1},
        {new Ashe(), "Ashe", 1},
        {new Irelia(), "Irelia", 1},
        {new Caitlyn(), "Caitlyn", 1},
        {new Jinx(), "Jinx", 1},
        // Cost 2
        {new Lux(), "Lux", 2},
        {new Leona(), "Leona", 2},
        {new Vayne(), "Vayne", 2},
        {new Ezreal(), "Ezreal", 2},
        {new Sona(), "Sona", 2},
        // Cost 3
        {new Sett(), "Sett", 3},
        {new Diana(), "Diana", 3},
        {new Morgana(), "Morgana", 3},
        {new Thresh(), "Thresh", 3},
        {new Riven(), "Riven", 3},
        // Cost 4
        {new Zed(), "Zed", 4},
        {new Yasuo(), "Yasuo", 4},
        {new Draven(), "Draven", 4},
        // Cost 5 (high cost)
        {new Garen(), "Garen", 5},
        {new Katarina(), "Katarina", 5},
    };

    // Reroll shop with odds influenced by player level
    // NOTE: Gold is NOT deducted here. The caller (HandleInput) handles gold deduction.
    void Reroll(std::vector<ShopItem>& currentShop, int playerLevel) {
        currentShop.clear();
        for(int i=0; i<5; i++) {
            int roll = rand() % 100;
            int costBucket = 1;
            if (playerLevel <= 1) {
                costBucket = (roll < 80) ? 1 : 2;
            } else if (playerLevel == 2) {
                if (roll < 60) costBucket = 1; else if (roll < 90) costBucket = 2; else costBucket = 3;
            } else if (playerLevel == 3) {
                if (roll < 40) costBucket = 1; else if (roll < 75) costBucket = 2; else if (roll < 95) costBucket = 3; else costBucket = 4;
            } else if (playerLevel == 4) {
                if (roll < 25) costBucket = 1; else if (roll < 60) costBucket = 2; else if (roll < 90) costBucket = 3; else costBucket = 4;
            } else {
                if (roll < 15) costBucket = 1; else if (roll < 45) costBucket = 2; else if (roll < 80) costBucket = 3; else costBucket = 4;
            }

            std::vector<ShopItem> candidates;
            for (auto &it: pool) if (it.cost == costBucket) candidates.push_back(it);
            if (candidates.empty()) candidates = pool;
            currentShop.push_back(candidates[rand() % candidates.size()]);
        }
    }

    void BuyXP() {
        if (gold < 4) return;
        if (gold >= 4) {
            gold -= 4;
            xp += 4;
        }
    }
};