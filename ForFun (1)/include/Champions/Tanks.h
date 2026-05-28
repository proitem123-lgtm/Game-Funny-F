#ifndef CHAMPIONS_TANKS_H
#define CHAMPIONS_TANKS_H

#include "../Champion.h"

// High-durability melee defenders

class Leona : public Champion {
public:
    Leona() : Champion("Leona", {1000.0f,1000.0f,35.0f,20.0f,1.0f,0,120,0.6f,0,60.0f,30.0f}, 2, {Trait::TANK}, "assets/Leona.png") { isMelee = true; }
    
    void CastUltimate(std::vector<std::shared_ptr<Creep>> &enemies) override {
        Vector2 cPos = {0,0}; if (!components.empty()) { auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) cPos = tc->position; }
        for (auto &e : enemies) if (e->isAlive && Vector2Distance(e->position, cPos) <= 140.0f) {
            int dmg = (int)(this->stats.ad * 1.2f * (100.0f / (100.0f + e->stats.physicalResist)));
            e->stats.hp -= dmg; e->statusEffects.push_back({StatusEffectType::Stun, 2.0f, 1.0f}); if (e->stats.hp <= 0) e->isAlive = false;
        }
        stats.mana = 0;
    }

    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos = {0,0}; if (!components.empty()) { auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) pos = tc->position; }
        // Leona: Solar Flare — AoE stun + damage around herself
        auto p = std::make_unique<Projectile>(pos, Vector2{0,0}, 0.0f, (int)(stats.ad * 2.5f), 80.0f);
        p->isMagicDamage = false;
        p->lifetime = 2.0f;
        out.push_back(std::move(p));
        stats.mana = 0;
        return out;
    }
};

class Thresh : public Champion {
public:
    Thresh() : Champion("Thresh", {780.0f,780.0f,45.0f,30.0f,1.0f,0,100,0.6f,0,50.0f,30.0f}, 3, {Trait::TANK}, "assets/Thresh.png") { isMelee = true; }
    
    void CastUltimate(std::vector<std::shared_ptr<Creep>> &enemies) override {
        Vector2 cPos = {0,0}; if (!components.empty()) { auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) cPos = tc->position; }
        for (auto &e : enemies) if (e->isAlive && Vector2Distance(e->position, cPos) <= 200.0f) {
            int dmg = (int)(this->stats.ad * 1.5f * (100.0f / (100.0f + e->stats.physicalResist)));
            e->stats.hp -= dmg; e->statusEffects.push_back({StatusEffectType::Stun, 1.2f, 1.0f}); if (e->stats.hp <= 0) e->isAlive = false;
        }
        stats.mana = 0;
    }

    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos = {0,0}; if (!components.empty()) { auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) pos = tc->position; }
        // Thresh: The Box — AoE slow/damage zone around himself (will be aimed at strongest enemy area by GameEngine)
        auto p = std::make_unique<Projectile>(pos, Vector2{0,0}, 0.0f, (int)(stats.ad * 2.5f), 200.0f);
        p->isMagicDamage = false;
        p->lifetime = 0.5f;
        out.push_back(std::move(p));
        stats.mana = 0;
        return out;
    }
};

#endif // CHAMPIONS_TANKS_H