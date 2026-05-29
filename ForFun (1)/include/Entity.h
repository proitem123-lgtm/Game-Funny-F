#pragma once

#include "Component.h"
#include "Stats.h"
#include "raylib.h"
#include "raymath.h"
#include "GameConstants.h"

#include <vector>
#include <memory>
#include <string>
#include <algorithm>
#include <cmath>

// Centralized status-effect system
enum class StatusEffectType { Stun, Slow, Burn };
struct StatusEffect { StatusEffectType type; float remaining; float magnitude; };

// Forward declarations
class Projectile;
class Champion;

class Entity {
public:
    std::string name;
    std::vector<std::unique_ptr<Component>> components;
    bool isAlive = true;

    virtual void Update(float dt) {
        for (auto &c : components) if (c) c->Update(dt);
    }
    virtual void Draw() {
        for (auto &c : components) if (c) c->Draw();
    }
    virtual ~Entity() = default;
};

// Projectile used for champion ultimates / attacks
class Projectile : public Entity {
public:
    Vector2 position = {0,0};
    Vector2 velocity = {0,0};
    float radius = 8.0f;
    int damage = 0;
    float areaRadius = 0.0f; // AoE radius applied on impact (0 = point)
    float lifetime = 5.0f;
    bool applyFreeze = false;
    float freezeDuration = 0.0f;
    bool isSlash = false; // visual flag for melee slash
    float rotation = 0.0f; // orientation for sprite rendering (radians)
    bool isMagicDamage = false; // whether this projectile deals magic-type damage
    bool hitsChampions = false; // true for creep projectiles that damage champions
    bool isUltimate = false;
    float visualScale = 1.0f;
    float maxLifetime = 5.0f;
    Color projectileColor = {255, 100, 100, 255}; // unique color per champion (default reddish)
    // Healing support
    bool isHeal = false; // if true, this projectile heals champions instead of damaging
    int healAmount = 0;   // integer heal amount applied to champions

    Projectile() = default;
    Projectile(const Vector2 &pos, const Vector2 &vel, float r, int dmg, float aoe)
        : position(pos), velocity(vel), radius(r), damage(dmg), areaRadius(aoe), lifetime(5.0f) {
        name = "Projectile";
    }

    void Update(float dt) override {
        position = Vector2Add(position, Vector2Scale(velocity, dt));
        lifetime -= dt;
    }

    void Draw() override {
        DrawCircleV(position, radius, YELLOW);
    }
};

// Small struct used for UI damage popups (value + position + life)
struct DamagePopup {
    Vector2 position = {0,0};
    int value = 0;
    float life = 0.0f;
    float duration = 0.8f;
    bool isMagic = false;
    bool isHeal = false;
    DamagePopup() = default;
    DamagePopup(const Vector2 &p, int v, bool magic) : position(p), value(v), life(0.0f), duration(0.8f), isMagic(magic), isHeal(false) {}
    DamagePopup(const Vector2 &p, int v, bool magic, bool heal) : position(p), value(v), life(0.0f), duration(0.8f), isMagic(magic), isHeal(heal) {}
};

// Creep base class
class Creep : public Entity {
public:
    Stats stats;
    std::vector<Vector2> waypoints;
    int currentWaypoint = 0;
    float speed = 50.0f;
    CreepType type = CreepType::NORMAL;
    int goldReward = 1;
    int damageToPlayer = 1;
    Vector2 position = {0,0};
    // Status effects (stun/slow/burn etc.)
    std::vector<StatusEffect> statusEffects;
    Texture2D icon = {0};
    std::string role = "Normal";
    float shield = 0.0f;
    float maxShield = 0.0f;
    bool removalProcessed = false;

    // Aggro system
    float aggroDetectionRadius = DEFAULT_CREEP_AGGRO_DETECTION_RADIUS; // radius to detect nearby champions
    Entity* aggroTarget = nullptr; // champion that this creep is attacking
    float aggroAttackTimer = 0.0f; // cooldown for creep attacks
    float aggroAttackSpeed = DEFAULT_CREEP_AGGRO_ATTACK_SPEED; // attacks per second (base)
    float aggroAttackRange = 80.0f;
    int aggroDamage = 15; // base damage creep deals to champions

    Creep() = default;
    Creep(const Stats &s, CreepType t, const Texture2D &ic, int gr, int dtp)
        : stats(s), type(t), goldReward(gr), damageToPlayer(dtp), position({0,0}), icon(ic) {
        name = (t == CreepType::NORMAL) ? "Creep" : "Boss";
        components.push_back(std::make_unique<TransformComponent>(Vector2{0,0}));
    }


    void Update(float dt) override {
        // Update status effects: decrease timers and apply movement blocking on Stun
        bool stunned = false;
        for (auto it = statusEffects.begin(); it != statusEffects.end();) {
            it->remaining -= dt;
            if (it->remaining <= 0.0f) { it = statusEffects.erase(it); }
            else { if (it->type == StatusEffectType::Stun) stunned = true; ++it; }
        }
        if (stunned) {
            if (!components.empty()) {
                auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) tc->position = position;
            }
            Entity::Update(dt);
            return;
        }

        // Allow creeps to move and attack at the same time.
        // Creeps will follow their path waypoints (they do NOT chase champions off-path).
        // If an aggro target exists, they move slower while attacking but continue along waypoints.
        float moveSpeed = speed;
        if (aggroTarget && aggroTarget->isAlive) {
            // reduce speed while attacking
            moveSpeed *= 0.5f;
        }

        if (currentWaypoint < (int)waypoints.size()) {
            Vector2 target = waypoints[currentWaypoint];
            Vector2 dir = Vector2Normalize(Vector2Subtract(target, position));
            position = Vector2Add(position, Vector2Scale(dir, moveSpeed * dt));
            if (Vector2Distance(position, target) < 5.0f) currentWaypoint++;
            if (!components.empty()) {
                auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) tc->position = position;
            }
        }
        Entity::Update(dt);
    }

    void SetAggroTarget(Entity* target) { aggroTarget = target; }
    void ClearAggroTarget() { aggroTarget = nullptr; }

    // Creep attack method: returns projectiles fired at aggro target
    std::vector<std::unique_ptr<Projectile>> Attack(float dt) {
        std::vector<std::unique_ptr<Projectile>> out;
        if (!aggroTarget || !aggroTarget->isAlive) return out;
        aggroAttackTimer += dt;
        // Only attack when within melee range (prevent unlimited range attacks)
        float attackRange = aggroAttackRange; // pixels
        Vector2 targetPos = {0,0};
        if (!aggroTarget->components.empty()) {
            auto tc = dynamic_cast<TransformComponent*>(aggroTarget->components[0].get()); if (tc) targetPos = tc->position;
        }
        float distToTarget = Vector2Distance(targetPos, position);
        if (distToTarget > attackRange) return out;

        if (aggroAttackTimer >= (1.0f / aggroAttackSpeed)) {
            Vector2 targetPos = {0,0};
            if (!aggroTarget->components.empty()) {
                auto tc = dynamic_cast<TransformComponent*>(aggroTarget->components[0].get()); if (tc) targetPos = tc->position;
            }
            Vector2 dir = Vector2Normalize(Vector2Subtract(targetPos, position));
            auto p = std::make_unique<Projectile>(position, Vector2Scale(dir, 300.0f), 6.0f, aggroDamage, 0.0f);
            p->isMagicDamage = false;
            out.push_back(std::move(p));
            aggroAttackTimer = 0.0f;
        }
        return out;
    }
};

// Helper creep subclasses (constructors accept Texture2D)
class Wolf : public Creep { public: Wolf(const Texture2D &ic = {}) : Creep(Stats{1000.0f,800.0f,15.0f,0.0f,0.0f,0,0,0.0f,0.0f,50.0f,50.0f}, CreepType::NORMAL, ic, 2, 2) { name = "Wolf"; } };
class Spider : public Creep { public: Spider(const Texture2D &ic = {}) : Creep(Stats{1000.0f,300.0f,8.0f,0.0f,0.0f,0,0,0.0f,0.0f,20.0f,20.0f}, CreepType::NORMAL, ic, 1, 1) { name = "Spider"; speed = 90.0f; } };
class Slime : public Creep { public: Slime(const Texture2D &ic = {}) : Creep(Stats{1200.0f,1200.0f,5.0f,0.0f,0.0f,0,0,0.0f,0.0f,30.0f,10.0f}, CreepType::NORMAL, ic, 3, 1) { name = "Slime"; speed = 30.0f; } };
class Skeleton : public Creep { public: Skeleton(const Texture2D &ic = {}) : Creep(Stats{1000.0f,450.0f,12.0f,0.0f,0.0f,0,0,0.0f,0.0f,25.0f,20.0f}, CreepType::NORMAL, ic, 1, 1) { name = "Skeleton"; speed = 60.0f; } };
class Brute : public Creep { public: Brute(const Texture2D &ic = {}) : Creep(Stats{1000.0f,900.0f,30.0f,0.0f,0.0f,0,0,0.0f,0.0f,40.0f,40.0f}, CreepType::NORMAL, ic, 4, 2) { name = "Brute"; speed = 40.0f; } };
class ArcherCreep : public Creep { public: ArcherCreep(const Texture2D &ic = {}) : Creep(Stats{1000.0f,380.0f,10.0f,20.0f,0.0f,0,0,0.0f,0.0f,20.0f,15.0f}, CreepType::NORMAL, ic, 2, 1) { name = "Archer"; speed = 65.0f; } };
class Goblin : public Creep { public: Goblin(const Texture2D &ic = {}) : Creep(Stats{1000.0f,340.0f,9.0f,0.0f,0.0f,0,0,0.0f,0.0f,15.0f,10.0f}, CreepType::NORMAL, ic, 1, 1) { name = "Goblin"; speed = 80.0f; } };
class Orc : public Creep { public: Orc(const Texture2D &ic = {}) : Creep(Stats{1000.0f,760.0f,25.0f,0.0f,0.0f,0,0,0.0f,0.0f,35.0f,30.0f}, CreepType::NORMAL, ic, 3, 2) { name = "Orc"; speed = 45.0f; } };
class Troll : public Creep { public: Troll(const Texture2D &ic = {}) : Creep(Stats{1000.0f,1000.0f,28.0f,0.0f,0.0f,0,0,0.0f,0.0f,50.0f,45.0f}, CreepType::NORMAL, ic, 4, 3) { name = "Troll"; speed = 35.0f; } };
class Elemental : public Creep { public: Elemental(const Texture2D &ic = {}) : Creep(Stats{1000.0f,600.0f,18.0f,30.0f,0.0f,0,0,0.0f,0.0f,20.0f,30.0f}, CreepType::NORMAL, ic, 3, 2) { name = "Elemental"; speed = 55.0f; } };
class Phantom : public Creep { public: Phantom(const Texture2D &ic = {}) : Creep(Stats{1000.0f,420.0f,14.0f,10.0f,0.0f,0,0,0.0f,0.0f,15.0f,20.0f}, CreepType::NORMAL, ic, 2, 1) { name = "Phantom"; speed = 75.0f; } };
class Dragon : public Creep { public: Dragon(const Texture2D &ic = {}) : Creep(Stats{1500.0f,1500.0f,50.0f,50.0f,0.0f,0,0,0.0f,0.0f,80.0f,80.0f}, CreepType::NORMAL, ic, 6, 5) { name = "Dragon"; speed = 50.0f; } };
class Bandit : public Creep { public: Bandit(const Texture2D &ic = {}) : Creep(Stats{1000.0f,360.0f,11.0f,0.0f,0.0f,0,0,0.0f,0.0f,20.0f,15.0f}, CreepType::NORMAL, ic, 1, 1) { name = "Bandit"; speed = 70.0f; } };
class Warg : public Creep { public: Warg(const Texture2D &ic = {}) : Creep(Stats{820.0f,820.0f,22.0f,0.0f,0.0f,0,0,0.0f,0.0f,40.0f,25.0f}, CreepType::NORMAL, ic, 3, 2) { name = "Warg"; speed = 60.0f; } };
class Golem : public Creep { public: Golem(const Texture2D &ic = {}) : Creep(Stats{1800.0f,1800.0f,60.0f,0.0f,0.0f,0,0,0.0f,0.0f,100.0f,80.0f}, CreepType::NORMAL, ic, 8, 6) { name = "Golem"; speed = 25.0f; } };
