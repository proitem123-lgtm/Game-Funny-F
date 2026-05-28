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
            // IONIA: +50% AD/AP per 3/5
            if (std::find(c->traits.begin(), c->traits.end(), Trait::IONIA) != c->traits.end()) {
                if (counts[Trait::IONIA] >= 5) { c->stats.ad *= 2.0f; c->stats.magicPower *= 2.0f; }
                else if (counts[Trait::IONIA] >= 3) { c->stats.ad *= 1.5f; c->stats.magicPower *= 1.5f; }
            }
            // WARRIOR: +50% AD per 3/5
            if (std::find(c->traits.begin(), c->traits.end(), Trait::WARRIOR) != c->traits.end()) {
                if (counts[Trait::WARRIOR] >= 5) c->stats.ad *= 1.8f;
                else if (counts[Trait::WARRIOR] >= 3) c->stats.ad *= 1.4f;
            }
            // MAGE: +75% AP per 3/5
            if (std::find(c->traits.begin(), c->traits.end(), Trait::MAGE) != c->traits.end()) {
                if (counts[Trait::MAGE] >= 5) c->stats.magicPower *= 2.0f;
                else if (counts[Trait::MAGE] >= 3) c->stats.magicPower *= 1.5f;
            }
            // RANGER: +50% AS per 2/4
            if (std::find(c->traits.begin(), c->traits.end(), Trait::RANGER) != c->traits.end()) {
                if (counts[Trait::RANGER] >= 4) c->stats.attackSpeed *= 1.6f;
                else if (counts[Trait::RANGER] >= 2) c->stats.attackSpeed *= 1.3f;
            }
            // TANK: +40% HP per 2/4
            if (std::find(c->traits.begin(), c->traits.end(), Trait::TANK) != c->traits.end()) {
                if (counts[Trait::TANK] >= 4) { c->stats.hp *= 1.5f; c->stats.maxHp *= 1.5f; }
                else if (counts[Trait::TANK] >= 2) { c->stats.hp *= 1.3f; c->stats.maxHp *= 1.3f; }
            }
            // ASSASSIN: +100% crit damage per 2/4
            if (std::find(c->traits.begin(), c->traits.end(), Trait::ASSASSIN) != c->traits.end()) {
                if (counts[Trait::ASSASSIN] >= 4) c->stats.ad *= 1.8f;
                else if (counts[Trait::ASSASSIN] >= 2) c->stats.ad *= 1.4f;
            }
            // BRUISER: +600 HP per 2/4
            if (std::find(c->traits.begin(), c->traits.end(), Trait::BRUISER) != c->traits.end()) {
                float hpBonus = (counts[Trait::BRUISER] >= 4) ? 1200.0f : 600.0f;
                c->stats.hp += hpBonus; c->stats.maxHp += hpBonus;
            }
            // SORCERER: +75% AP per 2/4
            if (std::find(c->traits.begin(), c->traits.end(), Trait::SORCERER) != c->traits.end()) {
                if (counts[Trait::SORCERER] >= 4) c->stats.magicPower *= 2.0f;
                else if (counts[Trait::SORCERER] >= 2) c->stats.magicPower *= 1.5f;
            }
            // DIVINE: +20% all stats per 2/4
            if (std::find(c->traits.begin(), c->traits.end(), Trait::DIVINE) != c->traits.end()) {
                float mult = (counts[Trait::DIVINE] >= 4) ? 1.4f : 1.2f;
                c->stats.ad *= mult; c->stats.magicPower *= mult; c->stats.attackSpeed *= mult;
            }
            // DARKSTAR: +30% AD/AP per 2/4
            if (std::find(c->traits.begin(), c->traits.end(), Trait::DARKSTAR) != c->traits.end()) {
                float mult = (counts[Trait::DARKSTAR] >= 4) ? 1.5f : 1.3f;
                c->stats.ad *= mult; c->stats.magicPower *= mult;
            }
            // FORTUNE: bonus gold on kills per 3
            if (std::find(c->traits.begin(), c->traits.end(), Trait::FORTUNE) != c->traits.end()) {
                if (counts[Trait::FORTUNE] >= 3) c->stats.ad *= 1.2f; // placeholder bonus
            }
        }
    }
};

struct ShopItem {
    Champion* champion; // Con trỏ đến mẫu Champion để tạo instance
    std::string name;
    int cost;
};

class ShopManager {
public:
    int gold = 10;
    int xp = 2;
    // 40 champions by cost tier — higher cost = fewer copies in pool
    std::vector<ShopItem> pool = {
        // === 1-COST (12) — most common ===
        {new Ashe(), "Ashe", 1}, {new Garen(), "Garen", 1}, {new Annie(), "Annie", 1},
        {new Nidalee(), "Nidalee", 1}, {new Olaf(), "Olaf", 1}, {new Warwick(), "Warwick", 1},
        {new Maokai(), "Maokai", 1}, {new Kassadin(), "Kassadin", 1}, {new TwistedFate(), "TwistedFate", 1},
        {new Vi(), "Vi", 1}, {new Tristana(), "Tristana", 1}, {new Ziggs(), "Ziggs", 1},
        // === 2-COST (10) ===
        {new Caitlyn(), "Caitlyn", 2}, {new Irelia(), "Irelia", 2}, {new Lux(), "Lux", 2},
        {new Leona(), "Leona", 2}, {new Vayne(), "Vayne", 2}, {new Ezreal(), "Ezreal", 2},
        {new Sona(), "Sona", 2}, {new KhaZix(), "KhaZix", 2}, {new Gangplank(), "Gangplank", 2},
        {new Shyvana(), "Shyvana", 2},
        // === 3-COST (8) ===
        {new Sett(), "Sett", 3}, {new Diana(), "Diana", 3}, {new Jinx(), "Jinx", 3},
        {new Morgana(), "Morgana", 3}, {new Riven(), "Riven", 3}, {new Katarina(), "Katarina", 3},
        {new Nocturne(), "Nocturne", 3}, {new Veigar(), "Veigar", 3},
        // === 4-COST (6) ===
        {new Zed(), "Zed", 4}, {new Yasuo(), "Yasuo", 4}, {new Draven(), "Draven", 4},
        {new Thresh(), "Thresh", 4}, {new Ahri(), "Ahri", 4}, {new Jax(), "Jax", 4},
        // === 5-COST (4) — rare ===
        {new AurelionSol(), "AurelionSol", 5}, {new Kayle(), "Kayle", 5},
        {new Lillia(), "Lillia", 5}, {new Samira(), "Samira", 5},
    };

    // Reroll shop with odds influenced by player level
    void Reroll(std::vector<ShopItem>& currentShop, int playerLevel) {
        currentShop.clear();
        for(int i=0; i<5; i++) {
            int roll = rand() % 100;
            int costBucket = 1;
            if (playerLevel <= 1) {
                // Level 1: 80% 1-cost, 20% 2-cost (no 3-cost+)
                costBucket = (roll < 80) ? 1 : 2;
            } else if (playerLevel == 2) {
                // Level 2: 60% 1-cost, 30% 2-cost, 10% 3-cost (no 4-cost+)
                if (roll < 60) costBucket = 1; else if (roll < 90) costBucket = 2; else costBucket = 3;
            } else if (playerLevel == 3) {
                // Level 3: 40% 1-cost, 35% 2-cost, 20% 3-cost, 5% 4-cost (no 5-cost)
                if (roll < 40) costBucket = 1; else if (roll < 75) costBucket = 2; else if (roll < 95) costBucket = 3; else costBucket = 4;
            } else if (playerLevel == 4) {
                // Level 4: 25% 1-cost, 35% 2-cost, 30% 3-cost, 10% 4-cost (no 5-cost)
                if (roll < 25) costBucket = 1; else if (roll < 60) costBucket = 2; else if (roll < 90) costBucket = 3; else costBucket = 4;
            } else if (playerLevel == 5) {
                // Level 5: 15% 1-cost, 30% 2-cost, 35% 3-cost, 20% 4-cost (no 5-cost)
                if (roll < 15) costBucket = 1; else if (roll < 45) costBucket = 2; else if (roll < 80) costBucket = 3; else costBucket = 4;
            } else if (playerLevel == 6) {
                // Level 6: 5% 1-cost, 20% 2-cost, 30% 3-cost, 30% 4-cost, 15% 5-cost
                if (roll < 5) costBucket = 1; else if (roll < 25) costBucket = 2; else if (roll < 55) costBucket = 3; else if (roll < 85) costBucket = 4; else costBucket = 5;
            } else {
                // Level 7+: 0% 1-cost, 10% 2-cost, 25% 3-cost, 35% 4-cost, 30% 5-cost
                if (roll < 10) costBucket = 2; else if (roll < 35) costBucket = 3; else if (roll < 70) costBucket = 4; else costBucket = 5;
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