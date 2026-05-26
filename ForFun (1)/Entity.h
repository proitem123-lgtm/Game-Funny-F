#include "Component.h"
#include <cfloat>
#include "Stats.h"
class Entity {
public:
    std::string name;
    std::vector<std::unique_ptr<Component>> components;
    bool isAlive = true;

    virtual void Update(float dt) {
        for (auto& comp : components) comp->Update(dt);
    }
    virtual void Draw() {
        for (auto& comp : components) comp->Draw();
    }
};

class Creep : public Entity {
public:
    Stats stats;
    std::vector<Vector2> waypoints;
    int currentWaypoint = 0;
    float speed = 50.0f;
    CreepType type;
    int goldReward;
    int damageToPlayer;
    Vector2 position = {0, 0};
    float freezeTimer = 0.0f; // Thời gian bị đóng băng
    Texture2D icon;

    Creep(Stats s, CreepType t, Texture2D icon, int gr, int dtp) : stats(s), type(t), goldReward(gr), damageToPlayer(dtp), position({0, 0}), icon(icon) {
        name = (t == CreepType::NORMAL) ? "Creep" : "Boss";
        components.push_back(std::make_unique<TransformComponent>(Vector2{0, 0}));
    }

    void Update(float dt) override {
        if (freezeTimer > 0.0f) {
            freezeTimer -= dt;
            if (freezeTimer < 0.0f) freezeTimer = 0.0f;
            return; // Bị đóng băng, không di chuyển
        }

        if (currentWaypoint < (int)waypoints.size()) {
            Vector2 target = waypoints[currentWaypoint];
            Vector2 dir = Vector2Normalize(Vector2Subtract(target, position));
            position = Vector2Add(position, Vector2Scale(dir, speed * dt));
            if (Vector2Distance(position, target) < 5.0f) {
                currentWaypoint++;
            }
            if (!components.empty()) {
                auto tc = dynamic_cast<TransformComponent*>(components[0].get());
                if (tc) tc->position = position;
            }
        }
        Entity::Update(dt);
    }
};



// Projectile used for champion ultimates / attacks (declare before Champion)
class Projectile : public Entity {
public:
    Vector2 position;
    Vector2 velocity;
    float radius;
    int damage;
    float areaRadius; // AoE radius applied on impact (0 = point)
    float lifetime;
    bool applyFreeze = false;
    float freezeDuration = 0.0f;

    Projectile(Vector2 pos = {0,0}, Vector2 vel = {0,0}, float r = 8.0f, int dmg = 10, float aoe = 0.0f)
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

class Champion : public Entity {
public:
    Stats stats;
        std::string championName;
    int cost;
    int starLevel = 1;
    std::vector<Trait> traits;
    Texture2D icon = {0};
    std::string iconPath;
    Entity* target = nullptr;

    Champion(std::string n, Stats s, int c, std::vector<Trait> t, std::string iconPath)
        : stats(s), cost(c), traits(t), iconPath(iconPath) {
        name = n;
        championName = n;
        // If incoming stats are zeroed, prefer registry defaults for this champion name
        if (stats.hp == 0.0f) {
            stats = StatRegistry::GetChampionBaseStats(n);
        }
        if (IsWindowReady() && !iconPath.empty()) {
            icon = LoadTexture(iconPath.c_str());
        }
    }

    void LoadIcon() {
        if (icon.id == 0 && !iconPath.empty()) {
            icon = LoadTexture(iconPath.c_str());
        }
    }

    // Legacy convenience (keeps old behavior)
    virtual void CastUltimate(std::vector<std::shared_ptr<Creep>> &enemies) {
        std::cout << name << " CAST ULTIMATE!\n";
        stats.mana = 0;
    }

    // New API: produce projectiles spawned by the champion ultimate
    virtual std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() {
        // Default: no projectiles
        stats.mana = 0;
        return {};
    }

    // Attack may optionally spawn projectiles (returned vector)
    virtual std::vector<std::unique_ptr<Projectile>> Attack(float dt,  std::vector<std::shared_ptr<Creep>> &enemies) {
        float atkDist = this->stats.range * TILE_SIZE;
        Creep* closest = nullptr;
        for (auto& enemy : enemies) {
            auto cPos = dynamic_cast<TransformComponent*>(this->components[0].get())->position;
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
                // Logic gây dmg
                int damage = 0;
                if (creepEnemy) {
                    damage = (int)(this->stats.ad * (100.0f / (100.0f + creepEnemy->stats.physicalResist))) + (int)(this->stats.magicPower * (100.0f / (100.0f + creepEnemy->stats.magicResist)));
                    creepEnemy->stats.hp -= damage;
                    if (creepEnemy->stats.hp <= 0) {
                        creepEnemy->isAlive = false;
                    }
                }

                // Create a visible projectile for the attack (so normal attacks show a projectile)
                std::vector<std::unique_ptr<Projectile>> projectiles;
                Vector2 atkPos = {0,0};
                if (!components.empty()) {
                    auto tc = dynamic_cast<TransformComponent*>(components[0].get());
                    if (tc) atkPos = tc->position;
                }
                Vector2 tgtPos = creepEnemy->position;
                Vector2 dir = Vector2Normalize(Vector2Subtract(tgtPos, atkPos));
                auto p = std::make_unique<Projectile>(atkPos, Vector2Scale(dir, 500.0f), 5.0f, (int)damage, 0.0f);
                projectiles.push_back(std::move(p));

                stats.mana += 10;
                if (stats.mana >= stats.maxMana) {
                    // produce projectiles from ultimate API
                    auto ult = CastUltimateProjectiles();
                    for (auto &up : ult) projectiles.push_back(std::move(up));
                }
                stats.attackTimer = 0;
                return projectiles;
            }
        }
        return {};
    }   
};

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
            // Giả sử ultimate của Ashe là một đường thẳng dài 300 units
            if (fabsf(angle) < 0.1f && Vector2Distance(cPos, ePos) < 300.0f) {
                affectedEnemies.push_back(enemy);
            }
        }
        for (auto& enemy : affectedEnemies) {
            int damage = (int)(this->stats.ad  * 1.5f * (100.0f / (100.0f + enemy->stats.physicalResist))) + (int)(this->stats.magicPower * (100.0f / (100.0f + enemy->stats.magicResist)));
            enemy->stats.hp -= damage; 
            enemy->freezeTimer = 2.0f; // Đóng băng trong 2 giây
            if (enemy->stats.hp <= 0) {
                enemy->isAlive = false;
            }
        }
        stats.mana = 0;
        // Logic: Shoot arrow that stuns and damages all enemies in a line
    }

    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        // Spawn a long piercing projectile moving to the right in local coordinates
        Vector2 pos = {0, 0};
        if (!components.empty()) {
            auto tc = dynamic_cast<TransformComponent*>(components[0].get());
            if (tc) pos = tc->position;
        }
        Vector2 vel = {600.0f, 0.0f}; // fast arrow to the right
    auto p = std::make_unique<Projectile>(pos, vel, 8.0f, (int)stats.ad * 2, 30.0f);
    p->applyFreeze = true;
    p->freezeDuration = 2.0f;
        out.push_back(std::move(p));
        stats.mana = 0;
        return out;
    }
};

class Garen : public Champion {
public:
    Garen() : Champion("Garen", {800.0f, 800.0f, 45.0f, 0.0f, 1.0f, 1, 100, 0.55f, 0, 60.0f, 60.0f}, 1, {Trait::WARRIOR}, "assets/Garen.png") {}

    void CastUltimate(std::vector<std::shared_ptr<Creep>> &enemies) override {
        for (auto& enemy : enemies) {
            auto ePos = enemy->position;
            auto cPos = dynamic_cast<TransformComponent*>(this->components[0].get())->position;
            if (Vector2Distance(cPos, ePos) < 150.0f) {
                enemy->stats.hp -= this->stats.ad * 3.0f; // Ultimate gây sát thương gấp năm lần
                if (enemy->stats.hp <= 0) {
                    enemy->isAlive = false;
                }
            }
        }
        std::cout << name << " casts Demacian Justice!\n";
        stats.mana = 0;
        // Logic: Execute enemy if below 25% HP, otherwise deal true damage
    }

    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        // Garen's ultimate: instant point AoE centered on himself
        Vector2 pos = {0,0};
        if (!components.empty()) {
            auto tc = dynamic_cast<TransformComponent*>(components[0].get());
            if (tc) pos = tc->position;
        }
        // zero velocity, short lifetime — game will apply AoE on update when lifetime is still valid
        auto p = std::make_unique<Projectile>(pos, Vector2{0,0}, 0.0f, (int)(stats.ad * 3.0f), 120.0f);
        p->lifetime = 0.2f; // tiny window
        out.push_back(std::move(p));
        stats.mana = 0;
        return out;
    }
};




class Wolf : public Creep {
public:
    Wolf(Texture2D ic = {}) : Creep({1000.0f, 800.0f, 15.0f, 0.0f, 0, 0, 0, 0, 50.0f, 50.0f}, CreepType::NORMAL, ic, 2, 2) {
        name = "Wolf";
    }
};

class Spider : public Creep {
public:
    Spider(Texture2D ic = {}) : Creep({1000.0f, 300.0f, 8.0f, 0.0f, 0, 0, 0, 0, 20.0f, 20.0f}, CreepType::NORMAL, ic, 1, 1) {
        name = "Spider"; speed = 90.0f;
    }
};

class Slime : public Creep {
public:
    Slime(Texture2D ic = {}) : Creep({1200.0f, 1200.0f, 5.0f, 0.0f, 0, 0, 0, 0, 30.0f, 10.0f}, CreepType::NORMAL, ic, 3, 1) {
        name = "Slime"; speed = 30.0f;
    }
};

class Skeleton : public Creep {
public:
    Skeleton(Texture2D ic = {}) : Creep({1000.0f, 450.0f, 12.0f, 0.0f, 0, 0, 0, 0, 25.0f, 20.0f}, CreepType::NORMAL, ic, 1, 1) {
        name = "Skeleton"; speed = 60.0f;
    }
};

class Brute : public Creep {
public:
    Brute(Texture2D ic = {}) : Creep({1000.0f, 900.0f, 30.0f, 0.0f, 0, 0, 0, 0, 40.0f, 40.0f}, CreepType::NORMAL, ic, 4, 2) {
        name = "Brute"; speed = 40.0f;
    }
};

class ArcherCreep : public Creep {
public:
    ArcherCreep(Texture2D ic = {}) : Creep({1000.0f, 380.0f, 10.0f, 20.0f, 0, 0, 0, 0, 20.0f, 15.0f}, CreepType::NORMAL, ic, 2, 1) {
        name = "Archer"; speed = 65.0f;
    }
};

class Goblin : public Creep {
public:
    Goblin(Texture2D ic = {}) : Creep({1000.0f, 340.0f, 9.0f, 0.0f, 0, 0, 0, 0, 15.0f, 10.0f}, CreepType::NORMAL, ic, 1, 1) {
        name = "Goblin"; speed = 80.0f;
    }
};

class Orc : public Creep {
public:
    Orc(Texture2D ic = {}) : Creep({1000.0f, 760.0f, 25.0f, 0.0f, 0, 0, 0, 0, 35.0f, 30.0f}, CreepType::NORMAL, ic, 3, 2) {
        name = "Orc"; speed = 45.0f;
    }
};

class Troll : public Creep {
public:
    Troll(Texture2D ic = {}) : Creep({1000.0f, 1000.0f, 28.0f, 0.0f, 0, 0, 0, 0, 50.0f, 45.0f}, CreepType::NORMAL, ic, 4, 3) {
        name = "Troll"; speed = 35.0f;
    }
};

class Elemental : public Creep {
public:
    Elemental(Texture2D ic = {}) : Creep({1000.0f, 600.0f, 18.0f, 30.0f, 0, 0, 0, 0, 20.0f, 30.0f}, CreepType::NORMAL, ic, 3, 2) {
        name = "Elemental"; speed = 55.0f;
    }
};

class Phantom : public Creep {
public:
    Phantom(Texture2D ic = {}) : Creep({1000.0f, 420.0f, 14.0f, 10.0f, 0, 0, 0, 0, 15.0f, 20.0f}, CreepType::NORMAL, ic, 2, 1) {
        name = "Phantom"; speed = 75.0f;
    }
};

class Dragon : public Creep {
public:
    Dragon(Texture2D ic = {}) : Creep({1500.0f, 1500.0f, 50.0f, 50.0f, 0, 0, 0, 0, 80.0f, 80.0f}, CreepType::NORMAL, ic, 6, 5) {
        name = "Dragon"; speed = 50.0f;
    }
};

class Bandit : public Creep {
public:
    Bandit(Texture2D ic = {}) : Creep({1000.0f, 360.0f, 11.0f, 0.0f, 0, 0, 0, 0, 20.0f, 15.0f}, CreepType::NORMAL, ic, 1, 1) {
        name = "Bandit"; speed = 70.0f;
    }
};

class Warg : public Creep {
public:
    Warg(Texture2D ic = {}) : Creep({820.0f, 820.0f, 22.0f, 0.0f, 0, 0, 0, 0, 40.0f, 25.0f}, CreepType::NORMAL, ic, 3, 2) {
        name = "Warg"; speed = 60.0f;
    }
};

class Golem : public Creep {
public:
    Golem(Texture2D ic = {}) : Creep({1800.0f, 1800.0f, 60.0f, 0.0f, 0, 0, 0, 0, 100.0f, 80.0f}, CreepType::NORMAL, ic, 8, 6) {
        name = "Golem"; speed = 25.0f;
    }
};

class Irelia : public Champion {
public:
    Irelia() : Champion("Irelia", {650.0f, 650.0f, 55.0f, 30.0f, 1.5f, 0, 80, 0.9f, 0, 25.0f, 25.0f}, 2, {Trait::IONIA}, "assets/Irelia.png") {}

    void CastUltimate(std::vector<std::shared_ptr<Creep>> &enemies) override {
        std::cout << name << " casts Bladesurge!\n";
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
        auto p = std::make_unique<Projectile>(pos, Vector2{0,0}, 0.0f, (int)(stats.ad * 1.5f), 200.0f);
        p->lifetime = 0.35f;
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
            //std::cout << name << " casts Ace in the Hole!\n" << "Target: " << strongest->name << " (" << strongest->stats.hp << ")\n";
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
        // Single-target, spawn projectile that will travel toward strongest enemy
        Vector2 pos = {0,0};
        if (!components.empty()) {
            auto tc = dynamic_cast<TransformComponent*>(components[0].get());
            if (tc) pos = tc->position;
        }
        // We'll spawn a fast projectile; Game will set its velocity toward the selected creep
        auto p = std::make_unique<Projectile>(pos, Vector2{0,0}, 6.0f, (int)(stats.ad * 4.5f), 0.0f);
        out.push_back(std::move(p));
        stats.mana = 0;
        return out;
    }
};

class Sett : public Champion {
public:
    Sett() : Champion("Sett", {900.0f, 900.0f, 70.0f, 10.0f, 1.5f, 0, 120, 0.6f, 0, 50.0f, 15.0f}, 3, {Trait::WARRIOR}, "assets/Sett.png") {}

    void CastUltimate(std::vector<std::shared_ptr<Creep>> &enemies) override {
        std::cout << name << " casts Facebreaker!\n";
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
        p->lifetime = 0.4f;
        out.push_back(std::move(p));
        stats.mana = 0;
        return out;
    }
};

class Diana : public Champion {
public:
    Diana() : Champion("Diana", {700.0f, 700.0f, 40.0f, 70.0f, 1.5f, 0, 90, 0.75f, 0, 35.0f, 45.0f}, 3, {Trait::MAGE}, "assets/Diana.png") {}

    void CastUltimate(std::vector<std::shared_ptr<Creep>> &enemies) override {
        std::cout << name << " casts Moonfall!\n";
        for (auto& enemy : enemies) {
            auto ePos = enemy->position;
            auto cPos = dynamic_cast<TransformComponent*>(this->components[0].get())->position;
            if (Vector2Distance(cPos, ePos) < 180.0f) {
                int damage = (int)(this->stats.magicPower * 2.5f * (100.0f / (100.0f + enemy->stats.magicResist)));
                enemy->stats.hp -= damage;
                if (enemy->stats.hp <= 0) {
                    enemy->isAlive = false;                }
            }
        }
        stats.mana = 0;
    }

    // Visual projectile-version of Diana's ultimate: short-lived AoE centered on Diana
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos = {0,0};
        if (!components.empty()) {
            auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) pos = tc->position;
        }
        // Create an AoE projectile that will be applied immediately (short lifetime) and drawn as a circle
        auto p = std::make_unique<Projectile>(pos, Vector2{0,0}, 0.0f, (int)(stats.magicPower * 2.5f), 180.0f);
        p->lifetime = 0.35f; // visible briefly
        out.push_back(std::move(p));
        stats.mana = 0;
        return out;
    }
};

// --- Additional Champions with Ultimates ---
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
        // Lux beam
        Vector2 vel = {900.0f, 0.0f};
        auto p = std::make_unique<Projectile>(pos, vel, 6.0f, (int)(stats.magicPower * 3.0f), 240.0f);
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
            e->stats.hp -= dmg; e->freezeTimer = 1.5f; if (e->stats.hp <= 0) e->isAlive = false;
        }
        stats.mana = 0;
    }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos = {0,0}; if (!components.empty()) { auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) pos = tc->position; }
        // Annie Tibbers AoE
        auto p = std::make_unique<Projectile>(pos, Vector2{0,0}, 0.0f, (int)(stats.magicPower * 4.0f), 120.0f);
        p->lifetime = 0.45f;
        out.push_back(std::move(p));
        stats.mana = 0;
        return out;
    }
};

class Leona : public Champion {
public:
    Leona() : Champion("Leona", {1000.0f,1000.0f,35.0f,20.0f,1.0f,0,120,0.6f,0,60.0f,30.0f}, 2, {Trait::TANK}, "assets/Leona.png"){}
    void CastUltimate(std::vector<std::shared_ptr<Creep>> &enemies) override {
        Vector2 cPos = {0,0}; if (!components.empty()) { auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) cPos = tc->position; }
        for (auto &e : enemies) if (e->isAlive && Vector2Distance(e->position, cPos) <= 140.0f) {
            int dmg = (int)(this->stats.ad * 1.2f * (100.0f / (100.0f + e->stats.physicalResist)));
            e->stats.hp -= dmg; e->freezeTimer = 2.0f; if (e->stats.hp <= 0) e->isAlive = false;
        }
        stats.mana = 0;
    }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos = {0,0}; if (!components.empty()) { auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) pos = tc->position; }
        auto p = std::make_unique<Projectile>(pos, Vector2{0,0}, 0.0f, (int)(stats.ad * 2.5f), 80.0f); // Jinx rocket AoE
        p->lifetime = 2.0f;
        out.push_back(std::move(p));
        stats.mana = 0;
        return out;
    }
};

class Jinx : public Champion {
public:
    Jinx() : Champion("Jinx", {460.0f,460.0f,80.0f,10.0f,4.0f,0,100,0.9f,0,10.0f,20.0f}, 3, {Trait::RANGER}, "assets/Jinx.png"){}
    void CastUltimate(std::vector<std::shared_ptr<Creep>> &enemies) override {
        // Rocket: deal heavy AoE at the strongest target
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
        // Vayne single-target true damage projectile
        auto p = std::make_unique<Projectile>(pos, Vector2{0,0}, 6.0f, (int)(stats.ad * 3.0f), 0.0f);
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
        // Condemn: execute nearest low-HP target with true damage
        Creep* nearest = nullptr; float bestD = FLT_MAX;
        if (!components.empty()) { auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) {
            for (auto &e : enemies) if (e->isAlive) {
                float d = Vector2Distance(e->position, tc->position);
                if (d < bestD) { bestD = d; nearest = e.get(); }
            }
        }}
        if (nearest && bestD <= 300.0f) {
            int dmg = (int)(this->stats.ad * 3.0f); // true-ish damage
            nearest->stats.hp -= dmg; if (nearest->stats.hp <= 0) nearest->isAlive = false;
        }
        stats.mana = 0;
    }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos = {0,0}; if (!components.empty()) { auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) pos = tc->position; }
        // Yasuo frontal AoE
        auto p = std::make_unique<Projectile>(pos, Vector2{0,0}, 0.0f, (int)(stats.ad * 2.0f), 160.0f);
        p->lifetime = 0.4f;
        out.push_back(std::move(p));
        stats.mana = 0;
        return out;
    }
};

class Zed : public Champion {
public:
    Zed() : Champion("Zed", {620.0f,620.0f,95.0f,0.0f,1.0f,0,100,0.85f,0,25.0f,10.0f}, 4, {Trait::WARRIOR}, "assets/Zed.png"){}
    void CastUltimate(std::vector<std::shared_ptr<Creep>> &enemies) override {
        // Mark and burst a single high-HP target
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
        auto p = std::make_unique<Projectile>(pos, Vector2{0,0}, 0.0f, (int)(stats.magicPower * 2.0f), 180.0f);
        p->lifetime = 0.35f;
        out.push_back(std::move(p));
        stats.mana = 0;
        return out;
    }
};

class Yasuo : public Champion {
public:
    Yasuo() : Champion("Yasuo", {700.0f,700.0f,90.0f,20.0f,1.2f,0,100,0.75f,0,35.0f,20.0f}, 4, {Trait::WARRIOR}, "assets/Yasuo.png"){}
    void CastUltimate(std::vector<std::shared_ptr<Creep>> &enemies) override {
        // Steel Tempest: area knock-up and damage
        Vector2 cPos = {0,0}; if (!components.empty()) { auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) cPos = tc->position; }
        for (auto &e : enemies) if (e->isAlive && Vector2Distance(e->position, cPos) <= 160.0f) {
            int dmg = (int)(this->stats.ad * 2.0f * (100.0f / (100.0f + e->stats.physicalResist)));
            e->stats.hp -= dmg; e->freezeTimer = 0.8f; if (e->stats.hp <= 0) e->isAlive = false;
        }
        stats.mana = 0;
    }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos = {0,0}; if (!components.empty()) { auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) pos = tc->position; }
        auto p = std::make_unique<Projectile>(pos, Vector2{600.0f,0.0f}, 8.0f, (int)(stats.magicPower * 2.2f), 200.0f);
        p->lifetime = 1.2f;
        out.push_back(std::move(p));
        stats.mana = 0;
        return out;
    }
};

class Sona : public Champion {
public:
    Sona() : Champion("Sona", {500.0f,500.0f,10.0f,70.0f,3.0f,0,100,0.6f,0,10.0f,40.0f}, 2, {Trait::MAGE}, "assets/Sona.png"){}
    void CastUltimate(std::vector<std::shared_ptr<Creep>> &enemies) override {
        // Crescendo: small AoE damage and short slow
        Vector2 cPos = {0,0}; if (!components.empty()) { auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) cPos = tc->position; }
        for (auto &e : enemies) if (e->isAlive && Vector2Distance(e->position, cPos) <= 180.0f) {
            int dmg = (int)(this->stats.magicPower * 2.0f * (100.0f / (100.0f + e->stats.magicResist)));
            e->stats.hp -= dmg; e->freezeTimer = 1.0f; if (e->stats.hp <= 0) e->isAlive = false;
        }
        stats.mana = 0;
    }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos = {0,0}; if (!components.empty()) { auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) pos = tc->position; }
        auto p = std::make_unique<Projectile>(pos, Vector2{0,0}, 0.0f, (int)(stats.ad * 1.5f), 200.0f);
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
        // Dark Binding: root multiple enemies in a line/area
        Vector2 cPos = {0,0}; if (!components.empty()) { auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) cPos = tc->position; }
        for (auto &e : enemies) if (e->isAlive && Vector2Distance(e->position, cPos) <= 220.0f) {
            int dmg = (int)(this->stats.magicPower * 2.5f * (100.0f / (100.0f + e->stats.magicResist)));
            e->stats.hp -= dmg; e->freezeTimer = 1.5f; if (e->stats.hp <= 0) e->isAlive = false;
        }
        stats.mana = 0;
    }
};

class Riven : public Champion {
public:
    Riven() : Champion("Riven", {820.0f,820.0f,110.0f,10.0f,1.0f,0,100,0.7f,0,45.0f,15.0f}, 3, {Trait::WARRIOR}, "assets/Riven.png"){}
    void CastUltimate(std::vector<std::shared_ptr<Creep>> &enemies) override {
        // Blade of the Exile: heavy frontal damage
        Vector2 cPos = {0,0}; if (!components.empty()) { auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) cPos = tc->position; }
        for (auto &e : enemies) if (e->isAlive && Vector2Distance(e->position, cPos) <= 200.0f) {
            int dmg = (int)(this->stats.ad * 3.0f * (100.0f / (100.0f + e->stats.physicalResist)));
            e->stats.hp -= dmg; if (e->stats.hp <= 0) e->isAlive = false;
        }
        stats.mana = 0;
    }
};

class Katarina : public Champion {
public:
    Katarina() : Champion("Katarina", {600.0f,600.0f,75.0f,40.0f,1.5f,0,90,0.9f,0,20.0f,30.0f}, 3, {Trait::IONIA}, "assets/Katarina.png"){}
    void CastUltimate(std::vector<std::shared_ptr<Creep>> &enemies) override {
        // Death Lotus: spin and damage nearby enemies
        Vector2 cPos = {0,0}; if (!components.empty()) { auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) cPos = tc->position; }
        for (auto &e : enemies) if (e->isAlive && Vector2Distance(e->position, cPos) <= 180.0f) {
            int dmg = (int)(this->stats.magicPower * 3.0f * (100.0f / (100.0f + e->stats.magicResist)));
            e->stats.hp -= dmg; if (e->stats.hp <= 0) e->isAlive = false;
        }
        stats.mana = 0;
    }
};

class Ezreal : public Champion {
public:
    Ezreal() : Champion("Ezreal", {500.0f,500.0f,60.0f,35.0f,3.5f,0,100,0.85f,0,15.0f,25.0f}, 2, {Trait::RANGER}, "assets/Ezreal.png"){}
    void CastUltimate(std::vector<std::shared_ptr<Creep>> &enemies) override {
        // Trueshot Barrage: long-range damage to all enemies
        for (auto &e : enemies) if (e->isAlive) {
            int dmg = (int)(this->stats.magicPower * 2.2f * (100.0f / (100.0f + e->stats.magicResist)));
            e->stats.hp -= dmg; if (e->stats.hp <= 0) e->isAlive = false;
        }
        stats.mana = 0;
    }
};

class Thresh : public Champion {
public:
    Thresh() : Champion("Thresh", {780.0f,780.0f,45.0f,30.0f,1.0f,0,100,0.6f,0,50.0f,30.0f}, 3, {Trait::TANK}, "assets/Thresh.png"){}
    void CastUltimate(std::vector<std::shared_ptr<Creep>> &enemies) override {
        // The Box: damage and slow enemies in a ring
        Vector2 cPos = {0,0}; if (!components.empty()) { auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) cPos = tc->position; }
        for (auto &e : enemies) if (e->isAlive && Vector2Distance(e->position, cPos) <= 200.0f) {
            int dmg = (int)(this->stats.ad * 1.5f * (100.0f / (100.0f + e->stats.physicalResist)));
            e->stats.hp -= dmg; e->freezeTimer = 1.2f; if (e->stats.hp <= 0) e->isAlive = false;
        }
        stats.mana = 0;
    }
};

class Draven : public Champion {
public:
    Draven() : Champion("Draven", {640.0f,640.0f,120.0f,5.0f,3.5f,0,100,0.8f,0,20.0f,10.0f}, 4, {Trait::RANGER}, "assets/Draven.png"){}
    void CastUltimate(std::vector<std::shared_ptr<Creep>> &enemies) override {
        // Whirling Axes: powerful hits to top 3 nearby enemies
        std::vector<std::shared_ptr<Creep>> candidates;
        Vector2 cPos = {0,0}; if (!components.empty()) { auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) cPos = tc->position; }
        for (auto &e : enemies) if (e->isAlive && Vector2Distance(e->position, cPos) <= 300.0f) candidates.push_back(e);
        // sort by hp desc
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


