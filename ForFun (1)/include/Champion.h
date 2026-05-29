#ifndef CHAMPION_H
#define CHAMPION_H

#include "Entity.h"
#include "Stats.h"
#include "Item.h"
#include <cfloat>
#include <string>
#include <vector>
#include <memory>
#include <iostream>

// Base Champion class extracted from Entity.h
// All playable unit variants inherit from this
class Champion : public Entity {
public:
    Stats stats;
    std::string championName;
    bool isMelee = false;
    int cost;
    int starLevel = 1;
    std::vector<Trait> traits;
    Texture2D icon = {0};
    std::string iconPath;
    Entity* target = nullptr;
    float hitFlashTimer = 0.0f;
    bool placementBonusApplied = false;
    float placementBonusArmor = 0.0f;
    float placementBonusMagicResist = 0.0f;
    float placementBonusAttackSpeed = 0.0f;
    float placementBonusRange = 0.0f;
    std::string placementBonusLabel;
    // Item slots (max 3). Items apply additive stat bonuses when equipped.
    std::vector<Item> items;
    // Flag used by creep proximity damage system: a creep that has hit this champion 
    // sets this to true so it doesn't double-hit. Reset on combat start.
    bool hitByCreep = false;

    Champion(std::string n, Stats s, int c, std::vector<Trait> t, std::string iconPath)
        : stats(s), cost(c), traits(t), iconPath(iconPath) {
        name = n;
        championName = n;
        // If incoming stats are zeroed, prefer registry defaults for this champion name
        if (stats.hp == 0.0f) {
            stats = StatRegistry::GetChampionBaseStats(n);
        }
        // Auto-set melee flag based on range (range in tiles) — melee if range <= 1.6 tiles
        isMelee = (stats.range <= 1.6f);
        if (IsWindowReady() && !iconPath.empty()) {
            icon = LoadTexture(iconPath.c_str());
        }
    }

    void LoadIcon() {
        if (icon.id == 0 && !iconPath.empty()) {
            icon = LoadTexture(iconPath.c_str());
        }
    }

    // Equip an item (returns true if equipped). Does not duplicate more than MAX_ITEMS_PER_CHAMPION.
    bool EquipItem(const Item &it) {
        if ((int)items.size() >= MAX_ITEMS_PER_CHAMPION) return false;
        items.push_back(it);
        // apply stat bonuses
        stats.ad += it.bonusAd;
        stats.magicPower += it.bonusAp;
        stats.maxHp += it.bonusHp;
        stats.hp += it.bonusHp; // keep current hp proportional (simple)
        stats.attackSpeed += it.bonusAttackSpeed;
        return true;
    }

    // Remove item by index and revert stats (best-effort)
    bool RemoveItemAt(int idx) {
        if (idx < 0 || idx >= (int)items.size()) return false;
        const Item &it = items[idx];
        stats.ad -= it.bonusAd;
        stats.magicPower -= it.bonusAp;
        stats.maxHp -= it.bonusHp;
        if (stats.hp > stats.maxHp) stats.hp = stats.maxHp;
        stats.attackSpeed -= it.bonusAttackSpeed;
        items.erase(items.begin() + idx);
        return true;
    }

    // Legacy convenience (keeps old behavior)
    virtual void CastUltimate(std::vector<std::shared_ptr<Creep>> &enemies) {
        std::cout << name << " CAST ULTIMATE!\n";
        stats.mana = 0;
    }

    // New API: produce projectiles spawned by the champion ultimate
    // By default, call legacy CastUltimate() for backwards compatibility and return no projectiles.
    virtual std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() {
        // Call legacy immediate-effect API so old subclasses still work
        // Subclasses should override this method to emit visible projectiles instead.
        std::vector<std::unique_ptr<Projectile>> out;
        std::cout << name << " default CastUltimateProjectiles -> delegating to legacy CastUltimate\n";
        // Create a temporary enemy vector; this call is only for compatibility and may be no-op
        std::vector<std::shared_ptr<Creep>> dummy;
        CastUltimate(dummy);
        stats.mana = 0;
        return out;
    }

    // Attack may optionally spawn projectiles (returned vector)
    virtual std::vector<std::unique_ptr<Projectile>> Attack(float dt,  std::vector<std::shared_ptr<Creep>> &enemies) {
        // If melee, spawn a short-lived AoE slash centered on the champion
        if (isMelee) {
            Vector2 cPos = {0,0};
            if (!components.empty()) {
                auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) cPos = tc->position;
            }
            // check range for any enemy
            float atkDist = this->stats.range * TILE_SIZE + 12.0f; // add small buffer for placement offsets
            std::shared_ptr<Creep> target = nullptr;
            float bestTargetDist = atkDist;
            for (auto &e : enemies) {
                if (!e->isAlive) continue;
                float d = Vector2Distance(e->position, cPos);
                if (d <= bestTargetDist) {
                    bestTargetDist = d;
                    target = e;
                }
            }
            if (target) {
                stats.attackTimer += dt;
                if (stats.attackTimer >= (1.0f / stats.attackSpeed)) {
                    std::vector<std::unique_ptr<Projectile>> out;
                    int damage = (int)this->stats.ad;
                    Vector2 dir = Vector2Normalize(Vector2Subtract(target->position, cPos));
                    if (Vector2Length(dir) <= 0.001f) dir = {1.0f, 0.0f};
                    // Center slash on target position so the AoE always hits the intended target
                    Vector2 slashPos = target->position;
                    auto p = std::make_unique<Projectile>(slashPos, Vector2{0,0}, 28.0f, damage, 52.0f);
                    p->lifetime = 0.14f;
                    p->maxLifetime = p->lifetime;
                    p->isSlash = true;
                    p->isMagicDamage = false;
                    p->rotation = atan2f(dir.y, dir.x);
                    p->projectileColor = {255, 210, 95, 255};
                    
                    out.push_back(std::move(p));
                    stats.mana += 10;
                    if (stats.mana >= stats.maxMana) {
                        auto ult = CastUltimateProjectiles();
                        for (auto &u : ult) out.push_back(std::move(u));
                    }
                    stats.attackTimer = 0;
                    return out;
                }
            }
            return {};
        }

        // Ranged default behavior (creates projectile towards nearest enemy)
    float atkDist = this->stats.range * TILE_SIZE + 12.0f; // allow slight positional offsets
        Creep* closest = nullptr;
        Vector2 cPos = {0,0};
        if (!components.empty()) {
            auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) cPos = tc->position;
        }
        for (auto& enemy : enemies) {
            auto ePos = enemy->position;
            float d = Vector2Distance(cPos, ePos);
            if (d < atkDist) {
                atkDist = d;
                closest = enemy.get();
            }
        }
        if (closest) {
            stats.attackTimer += dt;
            if (stats.attackTimer >= (1.0f / stats.attackSpeed)) {
                Creep* creepEnemy = dynamic_cast<Creep*>(closest);
                int damage = 0;
                int physPart = 0;
                int magPart = 0;
                if (creepEnemy) {
                    physPart = (int)(this->stats.ad * (100.0f / (100.0f + creepEnemy->stats.physicalResist)));
                    magPart = (int)(this->stats.magicPower * (100.0f / (100.0f + creepEnemy->stats.magicResist)));
                    damage = physPart + magPart;
                }

                std::vector<std::unique_ptr<Projectile>> projOut;
                Vector2 dir = Vector2Normalize(Vector2Subtract(closest->position, cPos));
                auto p = std::make_unique<Projectile>(cPos, Vector2Scale(dir, 500.0f), 5.0f, (int)damage, 0.0f);
                // mark projectile type by dominant contributor (magic vs physical)
                p->isMagicDamage = (magPart > physPart);
                projOut.push_back(std::move(p));

                stats.mana += 10;
                if (stats.mana >= stats.maxMana) {
                    auto ult = CastUltimateProjectiles();
                    for (auto &up : ult) projOut.push_back(std::move(up));
                }
                stats.attackTimer = 0;
                return projOut;
            }
        }
        return {};
    }
};

#endif // CHAMPION_H
