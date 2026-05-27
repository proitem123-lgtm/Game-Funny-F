#ifndef CHAMPIONS_RANGERS_H
#define CHAMPIONS_RANGERS_H

#include "../Champion.h"

// Ranged physical damage dealers

class Ashe : public Champion {
public:
    Ashe() : Champion("Ashe", {500.0f, 500.0f, 50.0f, 0.0f, 5.0f, 1, 100, 0.8f, 0, 40.0f, 40.0f}, 1, {Trait::RANGER}, "assets/Ashe.png") {}

    void CastUltimate(std::vector<std::shared_ptr<Creep>> &enemies) override {
        std::vector<std::shared_ptr<Creep>> affectedEnemies;
        for (auto& enemy : enemies) {
            auto ePos = enemy->position;
            auto cPos = dynamic_cast<TransformComponent*>(this->components[0].get())->position;
            Vector2 dir = Vector2Normalize(Vector2Subtract(ePos, cPos));
            float angle = atan2f(dir.y, dir.x);
            if (fabsf(angle) < 0.1f && Vector2Distance(cPos, ePos) < 300.0f) {
                affectedEnemies.push_back(enemy);
            }
        }
        for (auto& enemy : affectedEnemies) {
            int damage = (int)(this->stats.ad  * 1.5f * (100.0f / (100.0f + enemy->stats.physicalResist))) + (int)(this->stats.magicPower * (100.0f / (100.0f + enemy->stats.magicResist)));
            enemy->stats.hp -= damage; 
            enemy->statusEffects.push_back({StatusEffectType::Stun, 2.0f, 1.0f});
            if (enemy->stats.hp <= 0) {
                enemy->isAlive = false;
            }
        }
        stats.mana = 0;
    }

    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos = {0, 0};
        if (!components.empty()) {
            auto tc = dynamic_cast<TransformComponent*>(components[0].get());
            if (tc) pos = tc->position;
        }
        Vector2 vel = {600.0f, 0.0f};
        auto p = std::make_unique<Projectile>(pos, vel, 8.0f, (int)stats.ad * 2, 30.0f);
        p->isMagicDamage = false;
        p->applyFreeze = true;
        p->freezeDuration = 2.0f;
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
        auto p = std::make_unique<Projectile>(pos, Vector2{0,0}, 6.0f, (int)(stats.ad * 4.5f), 0.0f);
        p->isMagicDamage = false;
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
        auto p = std::make_unique<Projectile>(pos, Vector2{0,0}, 6.0f, (int)(stats.ad * 3.0f), 0.0f);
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
        auto p = std::make_unique<Projectile>(pos, Vector2{0,0}, 0.0f, (int)(stats.ad * 2.0f), 160.0f);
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
        for (auto &e : enemies) if (e->isAlive) {
            int dmg = (int)(this->stats.magicPower * 2.2f * (100.0f / (100.0f + e->stats.magicResist)));
            e->stats.hp -= dmg; if (e->stats.hp <= 0) e->isAlive = false;
        }
        stats.mana = 0;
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
};

#endif // CHAMPIONS_RANGERS_H
