#ifndef CHAMPIONS_RANGERS_H
#define CHAMPIONS_RANGERS_H

#include "../Champion.h"

// Ranged physical damage dealers

class Ashe : public Champion {
public:
    Ashe() : Champion("Ashe", {500.0f, 500.0f, 50.0f, 0.0f, 5.0f, 1, 100, 0.8f, 0, 40.0f, 40.0f}, 1, {Trait::RANGER}, "assets/Ashe.png") {}

    // Legacy cast (immediate effect)
    void CastUltimate(std::vector<std::shared_ptr<Creep>> &enemies) override {
        stats.mana = 0;
    }

    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos = {0, 0};
        if (!components.empty()) {
            auto tc = dynamic_cast<TransformComponent*>(components[0].get());
            if (tc) pos = tc->position;
        }
        // Ashe fires a giant arrow that travels across the board — direction will be set by GameEngine toward nearest enemy
        auto p = std::make_unique<Projectile>(pos, Vector2{0,0}, 14.0f, (int)(stats.ad * 3), 120.0f);
        p->isMagicDamage = false;
        p->applyFreeze = true;
        p->freezeDuration = 2.0f;
        p->lifetime = 2.0f; // lives long enough to cross the board
        out.push_back(std::move(p));
        stats.mana = 0;
        return out;
    }
};

class Caitlyn : public Champion {
public:
    Caitlyn() : Champion("Caitlyn", {550.0f, 550.0f, 70.0f, 20.0f, 2.0f, 0, 125, 0.6f, 0, 30.0f, 20.0f}, 2, {Trait::RANGER}, "assets/Caitlyn.png") {}

    void CastUltimate(std::vector<std::shared_ptr<Creep>> &enemies) override {
        Creep* strongest = nullptr;
        float maxHp = 0;
        for (auto& enemy : enemies) {
            if (enemy->stats.hp > maxHp) {
                maxHp = enemy->stats.hp;
                strongest = enemy.get();
            }
        }
        if (strongest) {
            int damage = (int)(this->stats.ad * 4.5f * (100.0f / (100.0f + strongest->stats.physicalResist))) + (int)(this->stats.magicPower * (100.0f / (100.0f + strongest->stats.magicResist)));
            strongest->stats.hp -= damage;
            if (strongest->stats.hp <= 0) {
                strongest->isAlive = false;
            }
        }
        stats.mana = 0;
    }

    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos = {0,0};
        if (!components.empty()) {
            auto tc = dynamic_cast<TransformComponent*>(components[0].get());
            if (tc) pos = tc->position;
        }
        // Caitlyn: long-range precision shot — velocity will be aimed at strongest enemy by GameEngine
        auto p = std::make_unique<Projectile>(pos, Vector2{0,0}, 6.0f, (int)(stats.ad * 4.5f), 0.0f);
        p->isMagicDamage = false;
        p->lifetime = 1.5f;
        out.push_back(std::move(p));
        stats.mana = 0;
        return out;
    }
};

class Jinx : public Champion {
public:
    Jinx() : Champion("Jinx", {460.0f,460.0f,80.0f,10.0f,4.0f,0,100,0.9f,0,10.0f,20.0f}, 3, {Trait::RANGER}, "assets/Jinx.png"){}
    
    void CastUltimate(std::vector<std::shared_ptr<Creep>> &enemies) override {
        std::shared_ptr<Creep> target = nullptr; float maxHp = -1.0f;
        for (auto &e : enemies) if (e->isAlive && e->stats.hp > maxHp) { maxHp = e->stats.hp; target = e; }
        if (target) {
            Vector2 tpos = target->position;
            for (auto &e : enemies) if (e->isAlive && Vector2Distance(e->position, tpos) <= 80.0f) {
                int dmg = (int)(this->stats.ad * 2.5f * (100.0f / (100.0f + e->stats.physicalResist)));
                e->stats.hp -= dmg; if (e->stats.hp <= 0) e->isAlive = false;
            }
        }
        stats.mana = 0;
    }

    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos = {0,0}; if (!components.empty()) { auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) pos = tc->position; }
        // Jinx: fires a rocket at the strongest enemy — will be aimed by GameEngine
        auto p = std::make_unique<Projectile>(pos, Vector2{0,0}, 8.0f, (int)(stats.ad * 3.0f), 120.0f);
        p->isMagicDamage = false;
        p->lifetime = 1.5f;
        out.push_back(std::move(p));
        stats.mana = 0;
        return out;
    }
};

class Vayne : public Champion {
public:
    Vayne() : Champion("Vayne", {440.0f,440.0f,85.0f,5.0f,4.5f,0,90,1.0f,0,5.0f,10.0f}, 2, {Trait::RANGER}, "assets/Vayne.png"){}
    
    void CastUltimate(std::vector<std::shared_ptr<Creep>> &enemies) override {
        Creep* nearest = nullptr; float bestD = FLT_MAX;
        if (!components.empty()) { auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) {
            for (auto &e : enemies) if (e->isAlive) {
                float d = Vector2Distance(e->position, tc->position);
                if (d < bestD) { bestD = d; nearest = e.get(); }
            }
        }}
        if (nearest && bestD <= 300.0f) {
            int dmg = (int)(this->stats.ad * 3.0f);
            nearest->stats.hp -= dmg; if (nearest->stats.hp <= 0) nearest->isAlive = false;
        }
        stats.mana = 0;
    }

    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos = {0,0}; if (!components.empty()) { auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) pos = tc->position; }
        // Vayne: Condemn — deals true damage to nearest enemy as AoE silver bolts
        auto p = std::make_unique<Projectile>(pos, Vector2{0,0}, 0.0f, (int)(stats.ad * 2.5f), 160.0f);
        p->isMagicDamage = false;
        p->lifetime = 0.4f;
        out.push_back(std::move(p));
        stats.mana = 0;
        return out;
    }
};

class Ezreal : public Champion {
public:
    Ezreal() : Champion("Ezreal", {500.0f,500.0f,60.0f,35.0f,3.5f,0,100,0.85f,0,15.0f,25.0f}, 2, {Trait::RANGER}, "assets/Ezreal.png"){}
    
    void CastUltimate(std::vector<std::shared_ptr<Creep>> &enemies) override {
        // Legacy: still works for compatibility — hit all enemies
        for (auto &e : enemies) if (e->isAlive) {
            int dmg = (int)(this->stats.magicPower * 2.2f * (100.0f / (100.0f + e->stats.magicResist)));
            e->stats.hp -= dmg; if (e->stats.hp <= 0) e->isAlive = false;
        }
        stats.mana = 0;
    }

    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos = {0,0}; if (!components.empty()) { auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) pos = tc->position; }
        // Ezreal: fires a seeking energy bolt toward the strongest enemy — will be aimed by GameEngine
        auto p = std::make_unique<Projectile>(pos, Vector2{0,0}, 8.0f, (int)(stats.magicPower * 4.0f), 0.0f);
        p->isMagicDamage = true;
        p->lifetime = 1.5f;
        out.push_back(std::move(p));
        stats.mana = 0;
        return out;
    }
};

class Draven : public Champion {
public:
    Draven() : Champion("Draven", {640.0f,640.0f,120.0f,5.0f,3.5f,0,100,0.8f,0,20.0f,10.0f}, 4, {Trait::RANGER}, "assets/Draven.png"){}
    
    void CastUltimate(std::vector<std::shared_ptr<Creep>> &enemies) override {
        std::vector<std::shared_ptr<Creep>> candidates;
        Vector2 cPos = {0,0}; if (!components.empty()) { auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) cPos = tc->position; }
        for (auto &e : enemies) if (e->isAlive && Vector2Distance(e->position, cPos) <= 300.0f) candidates.push_back(e);
        std::sort(candidates.begin(), candidates.end(), [](auto &a, auto &b){ return a->stats.hp > b->stats.hp; });
        int applied = 0;
        for (auto &e : candidates) {
            int dmg = (int)(this->stats.ad * 2.0f * (100.0f / (100.0f + e->stats.physicalResist)));
            e->stats.hp -= dmg; if (e->stats.hp <= 0) e->isAlive = false;
            if (++applied >= 3) break;
        }
        stats.mana = 0;
    }

    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos = {0,0}; if (!components.empty()) { auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) pos = tc->position; }
        // Draven: throws spinning axes toward the nearest enemy — will be aimed by GameEngine
        auto p = std::make_unique<Projectile>(pos, Vector2{0,0}, 10.0f, (int)(stats.ad * 2.5f), 120.0f);
        p->isMagicDamage = false;
        p->lifetime = 1.2f;
        out.push_back(std::move(p));
        stats.mana = 0;
        return out;
    }
};

#endif // CHAMPIONS_RANGERS_H