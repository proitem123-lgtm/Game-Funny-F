#ifndef CHAMPIONS_IONIA_H
#define CHAMPIONS_IONIA_H

#include "../Champion.h"

// Ionia trait: swift melee/hybrid damage dealers

class Irelia : public Champion {
public:
    Irelia() : Champion("Irelia", {650.0f, 650.0f, 55.0f, 30.0f, 1.5f, 0, 80, 0.9f, 0, 25.0f, 25.0f}, 2, {Trait::IONIA}, "assets/Irelia.png") { isMelee = true; }

    void CastUltimate(std::vector<std::shared_ptr<Creep>> &enemies) override {
        for (auto& enemy : enemies) {
            auto ePos = enemy->position;
            auto cPos = dynamic_cast<TransformComponent*>(this->components[0].get())->position;
            if (Vector2Distance(cPos, ePos) < 200.0f) {
                int damage = (int)(this->stats.ad * 1.5f * (100.0f / (100.0f + enemy->stats.physicalResist))) + (int)(this->stats.magicPower * (100.0f / (100.0f + enemy->stats.magicResist)));
                enemy->stats.hp -= damage;
                if (enemy->stats.hp <= 0) {
                    enemy->isAlive = false;
                }
            }
        }
        stats.mana = 0;
    }

    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos = {0,0}; if (!components.empty()) { auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) pos = tc->position; }
        // Irelia: Vanguard's Edge — fires a wave of blades in a cone
        auto p = std::make_unique<Projectile>(pos, Vector2{0,0}, 0.0f, (int)(stats.ad * 1.5f), 200.0f);
        p->isMagicDamage = false;
        p->lifetime = 0.35f;
        out.push_back(std::move(p));
        stats.mana = 0;
        return out;
    }
};

class Katarina : public Champion {
public:
    Katarina() : Champion("Katarina", {600.0f,600.0f,75.0f,40.0f,1.5f,0,90,0.9f,0,20.0f,30.0f}, 3, {Trait::IONIA}, "assets/Katarina.png") { isMelee = true; }
    
    void CastUltimate(std::vector<std::shared_ptr<Creep>> &enemies) override {
        Vector2 cPos = {0,0}; if (!components.empty()) { auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) cPos = tc->position; }
        for (auto &e : enemies) if (e->isAlive && Vector2Distance(e->position, cPos) <= 180.0f) {
            int dmg = (int)(this->stats.magicPower * 3.0f * (100.0f / (100.0f + e->stats.magicResist)));
            e->stats.hp -= dmg; if (e->stats.hp <= 0) e->isAlive = false;
        }
        stats.mana = 0;
    }

    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos = {0,0}; if (!components.empty()) { auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) pos = tc->position; }
        // Katarina: Death Lotus — spins, throwing daggers to all nearby enemies (AoE)
        auto p = std::make_unique<Projectile>(pos, Vector2{0,0}, 0.0f, (int)(stats.magicPower * 3.0f), 180.0f);
        p->isMagicDamage = true;
        p->lifetime = 0.4f;
        out.push_back(std::move(p));
        stats.mana = 0;
        return out;
    }
};

#endif // CHAMPIONS_IONIA_H