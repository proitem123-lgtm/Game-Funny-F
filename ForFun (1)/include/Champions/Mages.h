#ifndef CHAMPIONS_MAGES_H
#define CHAMPIONS_MAGES_H

#include "../Champion.h"

// Magic damage dealers

class Diana : public Champion {
public:
    Diana() : Champion("Diana", {700.0f, 700.0f, 40.0f, 70.0f, 1.5f, 0, 90, 0.75f, 0, 35.0f, 45.0f}, 3, {Trait::MAGE}, "assets/Diana.png") {}

    void CastUltimate(std::vector<std::shared_ptr<Creep>> &enemies) override {
        for (auto& enemy : enemies) {
            auto ePos = enemy->position;
            auto cPos = dynamic_cast<TransformComponent*>(this->components[0].get())->position;
            if (Vector2Distance(cPos, ePos) < 180.0f) {
                int damage = (int)(this->stats.magicPower * 2.5f * (100.0f / (100.0f + enemy->stats.magicResist)));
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
        Vector2 pos = {0,0};
        if (!components.empty()) {
            auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) pos = tc->position;
        }
        // Diana: moonlight burst - AoE around herself
        auto p = std::make_unique<Projectile>(pos, Vector2{0,0}, 0.0f, (int)(stats.magicPower * 2.5f), 180.0f);
        p->isMagicDamage = true;
        p->lifetime = 0.35f;
        out.push_back(std::move(p));
        stats.mana = 0;
        return out;
    }

    std::vector<std::unique_ptr<Projectile>> Attack(float dt,  std::vector<std::shared_ptr<Creep>> &enemies) override {
        std::vector<std::unique_ptr<Projectile>> out;
        float atkDist = this->stats.range * TILE_SIZE;
        Creep* closest = nullptr; Vector2 cPos = {0,0};
        if (!components.empty()) {
            auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) cPos = tc->position;
        }
        for (auto& enemy : enemies) {
            float d = Vector2Distance(cPos, enemy->position);
            if (d < atkDist) { atkDist = d; closest = enemy.get(); }
        }
        if (closest) {
            stats.attackTimer += dt;
            if (stats.attackTimer >= (1.0f / stats.attackSpeed)) {
                int damage = (int)this->stats.ad;
                auto p = std::make_unique<Projectile>(cPos, Vector2{0,0}, 0.0f, damage, 14.0f);
                p->isSlash = true; p->isMagicDamage = false;
                float bestD = FLT_MAX; Creep* best = nullptr;
                for (auto &e : enemies) if (e->isAlive) {
                    float d = Vector2Distance(e->position, cPos);
                    if (d < bestD) { bestD = d; best = e.get(); }
                }
                if (best) {
                    Vector2 dir = Vector2Normalize(Vector2Subtract(best->position, cPos));
                    p->rotation = atan2f(dir.y, dir.x);
                }
                out.push_back(std::move(p));
                stats.mana += 10;
                if (stats.mana >= stats.maxMana) {
                    auto ult = CastUltimateProjectiles();
                    for (auto &u : ult) out.push_back(std::move(u));
                }
                stats.attackTimer = 0;
            }
        }
        return out;
    }
};

class Lux : public Champion {
public:
    Lux() : Champion("Lux", {520.0f,520.0f,30.0f,80.0f,3.5f,0,100,0.7f,0,20.0f,40.0f}, 2, {Trait::MAGE}, "assets/Lux.png"){}
    
    void CastUltimate(std::vector<std::shared_ptr<Creep>> &enemies) override {
        Vector2 cPos = {0,0};
        if (!components.empty()) {
            auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) cPos = tc->position;
        }
        for (auto &e : enemies) if (e->isAlive) {
            if (Vector2Distance(e->position, cPos) <= 420.0f) {
                int dmg = (int)(this->stats.magicPower * 3.0f * (100.0f / (100.0f + e->stats.magicResist)));
                e->stats.hp -= dmg; if (e->stats.hp <= 0) e->isAlive = false;
            }
        }
        stats.mana = 0;
    }

    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos = {0,0}; if (!components.empty()) { auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) pos = tc->position; }
        // Lux: giant laser beam across the map — directed toward strongest enemy
        auto p = std::make_unique<Projectile>(pos, Vector2{0,0}, 10.0f, (int)(stats.magicPower * 3.0f), 240.0f);
        p->isMagicDamage = true;
        p->lifetime = 0.6f;
        out.push_back(std::move(p));
        stats.mana = 0;
        return out;
    }
};

class Annie : public Champion {
public:
    Annie() : Champion("Annie", {480.0f,480.0f,25.0f,90.0f,3.0f,0,100,0.8f,0,10.0f,30.0f}, 1, {Trait::MAGE}, "assets/Annie.png"){}
    
    void CastUltimate(std::vector<std::shared_ptr<Creep>> &enemies) override {
        Vector2 cPos = {0,0}; if (!components.empty()) { auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) cPos = tc->position; }
        for (auto &e : enemies) if (e->isAlive && Vector2Distance(e->position, cPos) <= 120.0f) {
            int dmg = (int)(this->stats.magicPower * 4.0f * (100.0f / (100.0f + e->stats.magicResist)));
            e->stats.hp -= dmg; e->statusEffects.push_back({StatusEffectType::Stun, 1.5f, 1.0f}); if (e->stats.hp <= 0) e->isAlive = false;
        }
        stats.mana = 0;
    }

    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos = {0,0}; if (!components.empty()) { auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) pos = tc->position; }
        // Annie: Tibbers summon — AoE stun + burn around champion
        auto p = std::make_unique<Projectile>(pos, Vector2{0,0}, 0.0f, (int)(stats.magicPower * 4.0f), 120.0f);
        p->isMagicDamage = true;
        p->lifetime = 0.45f;
        out.push_back(std::move(p));
        stats.mana = 0;
        return out;
    }
};

class Sona : public Champion {
public:
    Sona() : Champion("Sona", {500.0f,500.0f,10.0f,70.0f,3.0f,0,100,0.6f,0,10.0f,40.0f}, 2, {Trait::MAGE}, "assets/Sona.png"){}
    
    void CastUltimate(std::vector<std::shared_ptr<Creep>> &enemies) override {
        Vector2 cPos = {0,0}; if (!components.empty()) { auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) cPos = tc->position; }
        for (auto &e : enemies) if (e->isAlive && Vector2Distance(e->position, cPos) <= 180.0f) {
            int dmg = (int)(this->stats.magicPower * 2.0f * (100.0f / (100.0f + e->stats.magicResist)));
            e->stats.hp -= dmg; e->statusEffects.push_back({StatusEffectType::Stun, 1.0f, 1.0f}); if (e->stats.hp <= 0) e->isAlive = false;
        }
        stats.mana = 0;
    }

    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos = {0,0}; if (!components.empty()) { auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) pos = tc->position; }
        // Sona: Crescendo — wide AoE stunning sound wave
        auto p = std::make_unique<Projectile>(pos, Vector2{0,0}, 0.0f, (int)(stats.magicPower * 2.0f), 200.0f);
        p->isMagicDamage = true;
        p->lifetime = 0.45f;
        out.push_back(std::move(p));
        stats.mana = 0;
        return out;
    }
};

class Morgana : public Champion {
public:
    Morgana() : Champion("Morgana", {560.0f,560.0f,20.0f,95.0f,3.0f,0,100,0.65f,0,15.0f,50.0f}, 3, {Trait::MAGE}, "assets/Morgana.png"){}
    
    void CastUltimate(std::vector<std::shared_ptr<Creep>> &enemies) override {
        Vector2 cPos = {0,0}; if (!components.empty()) { auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) cPos = tc->position; }
        for (auto &e : enemies) if (e->isAlive && Vector2Distance(e->position, cPos) <= 220.0f) {
            int dmg = (int)(this->stats.magicPower * 2.5f * (100.0f / (100.0f + e->stats.magicResist)));
            e->stats.hp -= dmg; e->statusEffects.push_back({StatusEffectType::Stun, 1.5f, 1.0f}); if (e->stats.hp <= 0) e->isAlive = false;
        }
        stats.mana = 0;
    }

    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos = {0,0}; if (!components.empty()) { auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) pos = tc->position; }
        // Morgana: Soul Shackles — chains + stun on all nearby enemies
        auto p = std::make_unique<Projectile>(pos, Vector2{0,0}, 0.0f, (int)(stats.magicPower * 2.5f), 220.0f);
        p->isMagicDamage = true;
        p->lifetime = 0.4f;
        out.push_back(std::move(p));
        stats.mana = 0;
        return out;
    }
};

#endif // CHAMPIONS_MAGES_H