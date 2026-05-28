#ifndef CHAMPIONS_WARRIORS_H
#define CHAMPIONS_WARRIORS_H

#include "../Champion.h"

// Melee physical damage dealers

class Garen : public Champion {
public:
    Garen() : Champion("Garen", {800.0f, 800.0f, 45.0f, 0.0f, 1.0f, 1, 100, 0.55f, 0, 60.0f, 60.0f}, 1, {Trait::WARRIOR}, "assets/Garen.png") { isMelee = true; }

    void CastUltimate(std::vector<std::shared_ptr<Creep>> &enemies) override {
        for (auto& enemy : enemies) {
            auto ePos = enemy->position;
            auto cPos = dynamic_cast<TransformComponent*>(this->components[0].get())->position;
            if (Vector2Distance(cPos, ePos) < 150.0f) {
                enemy->stats.hp -= this->stats.ad * 3.0f;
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
        auto p = std::make_unique<Projectile>(pos, Vector2{0,0}, 0.0f, (int)(stats.ad * 3.0f), 150.0f);
        p->isMagicDamage = false;
        p->lifetime = 0.35f;
        out.push_back(std::move(p));
        stats.mana = 0;
        return out;
    }
};

class Sett : public Champion {
public:
    Sett() : Champion("Sett", {900.0f, 900.0f, 70.0f, 10.0f, 1.5f, 0, 120, 0.6f, 0, 50.0f, 15.0f}, 3, {Trait::WARRIOR}, "assets/Sett.png") { isMelee = true; }

    void CastUltimate(std::vector<std::shared_ptr<Creep>> &enemies) override {
        for (auto& enemy : enemies) {
            auto ePos = enemy->position;
            auto cPos = dynamic_cast<TransformComponent*>(this->components[0].get())->position;
            if (Vector2Distance(cPos, ePos) < 250.0f) {
                int damage = (int)(this->stats.ad * 2.0f * (100.0f / (100.0f + enemy->stats.physicalResist))) + (int)(this->stats.magicPower * (100.0f / (100.0f + enemy->stats.magicResist)));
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
        auto p = std::make_unique<Projectile>(pos, Vector2{0,0}, 0.0f, (int)(stats.ad * 2.0f), 250.0f);
        p->isMagicDamage = false;
        p->lifetime = 0.4f;
        out.push_back(std::move(p));
        stats.mana = 0;
        return out;
    }
};

class Zed : public Champion {
public:
    Zed() : Champion("Zed", {620.0f,620.0f,95.0f,0.0f,1.0f,0,100,0.85f,0,25.0f,10.0f}, 4, {Trait::WARRIOR}, "assets/Zed.png") { isMelee = true; }
    
    void CastUltimate(std::vector<std::shared_ptr<Creep>> &enemies) override {
        std::shared_ptr<Creep> tgt = nullptr; float maxHp=-1.0f;
        for (auto &e : enemies) if (e->isAlive && e->stats.hp > maxHp) { maxHp = e->stats.hp; tgt = e; }
        if (tgt) {
            int dmg = (int)(this->stats.ad * 4.0f * (100.0f / (100.0f + tgt->stats.physicalResist)));
            tgt->stats.hp -= dmg; if (tgt->stats.hp <= 0) tgt->isAlive = false;
        }
        stats.mana = 0;
    }

    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos = {0,0}; if (!components.empty()) { auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) pos = tc->position; }
        // Zed: Death Mark — huge single-target burst + shadow AoE
        auto p = std::make_unique<Projectile>(pos, Vector2{0,0}, 0.0f, (int)(stats.magicPower * 2.0f), 180.0f);
        p->isMagicDamage = true;
        p->lifetime = 0.35f;
        out.push_back(std::move(p));
        stats.mana = 0;
        return out;
    }
};

class Yasuo : public Champion {
public:
    Yasuo() : Champion("Yasuo", {700.0f,700.0f,90.0f,20.0f,1.2f,0,100,0.75f,0,35.0f,20.0f}, 4, {Trait::WARRIOR}, "assets/Yasuo.png") { isMelee = true; }
    
    void CastUltimate(std::vector<std::shared_ptr<Creep>> &enemies) override {
        Vector2 cPos = {0,0}; if (!components.empty()) { auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) cPos = tc->position; }
        for (auto &e : enemies) if (e->isAlive && Vector2Distance(e->position, cPos) <= 160.0f) {
            int dmg = (int)(this->stats.ad * 2.0f * (100.0f / (100.0f + e->stats.physicalResist)));
            e->stats.hp -= dmg; e->statusEffects.push_back({StatusEffectType::Stun, 0.8f, 1.0f}); if (e->stats.hp <= 0) e->isAlive = false;
        }
        stats.mana = 0;
    }

    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos = {0,0}; if (!components.empty()) { auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) pos = tc->position; }
        // Yasuo: Last Breath — tornado slash that travels forward
        auto p = std::make_unique<Projectile>(pos, Vector2{600.0f,0.0f}, 8.0f, (int)(stats.magicPower * 2.2f), 200.0f);
        p->isMagicDamage = true;
        p->rotation = atan2f(p->velocity.y, p->velocity.x);
        p->lifetime = 1.2f;
        out.push_back(std::move(p));
        stats.mana = 0;
        return out;
    }
};

class Riven : public Champion {
public:
    Riven() : Champion("Riven", {820.0f,820.0f,110.0f,10.0f,1.0f,0,100,0.7f,0,45.0f,15.0f}, 3, {Trait::WARRIOR}, "assets/Riven.png") { isMelee = true; }
    
    void CastUltimate(std::vector<std::shared_ptr<Creep>> &enemies) override {
        Vector2 cPos = {0,0}; if (!components.empty()) { auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) cPos = tc->position; }
        for (auto &e : enemies) if (e->isAlive && Vector2Distance(e->position, cPos) <= 200.0f) {
            int dmg = (int)(this->stats.ad * 3.0f * (100.0f / (100.0f + e->stats.physicalResist)));
            e->stats.hp -= dmg; if (e->stats.hp <= 0) e->isAlive = false;
        }
        stats.mana = 0;
    }

    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos = {0,0}; if (!components.empty()) { auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) pos = tc->position; }
        // Riven: Blade of the Exile — huge AoE windslash
        auto p = std::make_unique<Projectile>(pos, Vector2{0,0}, 0.0f, (int)(stats.ad * 3.0f), 200.0f);
        p->isMagicDamage = false;
        p->lifetime = 0.4f;
        out.push_back(std::move(p));
        stats.mana = 0;
        return out;
    }
};

#endif // CHAMPIONS_WARRIORS_H