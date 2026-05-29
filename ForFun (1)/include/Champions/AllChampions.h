#ifndef CHAMPIONS_ALL_H
#define CHAMPIONS_ALL_H

#include "../Champion.h"

// ============================================================
// ALL 40 CHAMPIONS — organized by star cost (TFT-inspired)
// NOTE: All constructors pass {} for stats.
// Stats are loaded from StatRegistry in Stats.h (the single source of truth).
// Edit Stats.h to change champion stats — NOT here!
// ============================================================

// ===================== 1-COST (12 champs) =====================

class Ashe : public Champion {
public:
    Ashe() : Champion("Ashe", {}, 1, {Trait::RANGER}, "champion_png/Ashe.png") {}
    void CastUltimate(std::vector<std::shared_ptr<Creep>> &enemies) override { stats.mana = 0; }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0}; if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 14, (int)(stats.ad*3), 120);
        p->isMagicDamage=false; p->applyFreeze=true; p->freezeDuration=2.0f; p->lifetime=2.0f;
        out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Garen : public Champion {
public:
    Garen() : Champion("Garen", {}, 1, {Trait::WARRIOR}, "champion_png/Garen.png") { isMelee = true; }
    void CastUltimate(std::vector<std::shared_ptr<Creep>> &enemies) override {
        for(auto&e:enemies){auto ePos=e->position;auto cPos=dynamic_cast<TransformComponent*>(this->components[0].get())->position;if(Vector2Distance(cPos,ePos)<150){e->stats.hp-=this->stats.ad*3;if(e->stats.hp<=0)e->isAlive=false;}}
        stats.mana=0;
    }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.ad*3), 150);
        p->isMagicDamage=false; p->lifetime=0.35f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Annie : public Champion {
public:
    Annie() : Champion("Annie", {}, 1, {Trait::MAGE}, "champion_png/Annie.png"){}
    void CastUltimate(std::vector<std::shared_ptr<Creep>> &enemies) override {
        Vector2 cPos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)cPos=tc->position;}
        for(auto&e:enemies)if(e->isAlive&&Vector2Distance(e->position,cPos)<=120){int dmg=(int)(this->stats.magicPower*4*(100/(100+e->stats.magicResist)));e->stats.hp-=dmg;e->statusEffects.push_back({StatusEffectType::Stun,1.5f,1});if(e->stats.hp<=0)e->isAlive=false;}
        stats.mana=0;
    }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.magicPower*4), 120);
        p->isMagicDamage=true; p->lifetime=0.45f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

// NEW 1-COST CHAMPIONS
class Nidalee : public Champion {
public:
    Nidalee() : Champion("Nidalee", {}, 1, {Trait::SHAPESHIFTER, Trait::BEAST}, "champion_png/Nidalee.png"){}
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.magicPower*2.5f), 160);
        p->isMagicDamage=true; p->lifetime=0.3f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Olaf : public Champion {
public:
    Olaf() : Champion("Olaf", {}, 1, {Trait::WARRIOR, Trait::BRUISER}, "champion_png/Olaf.png") { isMelee = true; }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.ad*2.5f), 130);
        p->isMagicDamage=false; p->lifetime=0.3f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
    std::vector<std::unique_ptr<Projectile>> Attack(float dt, std::vector<std::shared_ptr<Creep>> &enemies) override {
        Vector2 cPos = {0,0}; if (!components.empty()) { auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) cPos = tc->position; }
        float atkDist = this->stats.range * TILE_SIZE + 18.0f;
        bool hasTarget = false;
        for (auto &e : enemies) if (e->isAlive && Vector2Distance(e->position, cPos) <= atkDist) { hasTarget = true; break; }
        if (hasTarget) {
            stats.attackTimer += dt;
            if (stats.attackTimer >= (1.0f / stats.attackSpeed)) {
                std::vector<std::unique_ptr<Projectile>> out;
                int damage = (int)this->stats.ad;
                auto p = std::make_unique<Projectile>(cPos, Vector2{0,0}, 0, damage, 14.0f);
                p->isSlash = true; p->isMagicDamage = false; p->lifetime = 0.12f;
                float bestD = FLT_MAX; std::shared_ptr<Creep> best = nullptr;
                for (auto &e : enemies) if (e->isAlive) { float d = Vector2Distance(e->position, cPos); if (d < bestD) { bestD = d; best = e; } }
                if (best) { Vector2 dir = Vector2Normalize(Vector2Subtract(best->position, cPos)); p->rotation = atan2f(dir.y, dir.x); }
                out.push_back(std::move(p));
                stats.mana += 10;
                if (stats.mana >= stats.maxMana) {
                    auto ult = CastUltimateProjectiles(); for (auto &u : ult) out.push_back(std::move(u));
                }
                stats.attackTimer = 0;
                return out;
            }
        }
        return {};
    }
};

class Warwick : public Champion {
public:
    Warwick() : Champion("Warwick", {}, 1, {Trait::BEAST, Trait::BRUISER}, "champion_png/Warwick.png") { isMelee = true; }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.ad*2), 150);
        p->isMagicDamage=false; p->lifetime=0.3f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
    std::vector<std::unique_ptr<Projectile>> Attack(float dt, std::vector<std::shared_ptr<Creep>> &enemies) override {
        Vector2 cPos = {0,0}; if (!components.empty()) { auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) cPos = tc->position; }
        float atkDist = this->stats.range * TILE_SIZE + 18.0f;
        bool hasTarget = false;
        for (auto &e : enemies) if (e->isAlive && Vector2Distance(e->position, cPos) <= atkDist) { hasTarget = true; break; }
        if (hasTarget) {
            stats.attackTimer += dt;
            if (stats.attackTimer >= (1.0f / stats.attackSpeed)) {
                std::vector<std::unique_ptr<Projectile>> out;
                int damage = (int)this->stats.ad;
                auto p = std::make_unique<Projectile>(cPos, Vector2{0,0}, 0, damage, 14.0f);
                p->isSlash = true; p->isMagicDamage = false; p->lifetime = 0.12f;
                float bestD = FLT_MAX; std::shared_ptr<Creep> best = nullptr;
                for (auto &e : enemies) if (e->isAlive) { float d = Vector2Distance(e->position, cPos); if (d < bestD) { bestD = d; best = e; } }
                if (best) { Vector2 dir = Vector2Normalize(Vector2Subtract(best->position, cPos)); p->rotation = atan2f(dir.y, dir.x); }
                out.push_back(std::move(p));
                stats.mana += 10;
                if (stats.mana >= stats.maxMana) {
                    auto ult = CastUltimateProjectiles(); for (auto &u : ult) out.push_back(std::move(u));
                }
                stats.attackTimer = 0;
                return out;
            }
        }
        return {};
    }
};

class Maokai : public Champion {
public:
    Maokai() : Champion("Maokai", {}, 1, {Trait::TANK, Trait::MYSTIC}, "champion_png/Maokai.png") { isMelee = true; }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.ad*2), 100);
        p->isMagicDamage=false; p->lifetime=0.4f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Kassadin : public Champion {
public:
    Kassadin() : Champion("Kassadin", {}, 1, {Trait::SORCERER, Trait::DARKSTAR}, "champion_png/Kassadin.png") { isMelee = true; }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 8, (int)(stats.magicPower*3), 0);
        p->isMagicDamage=true; p->lifetime=0.5f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class TwistedFate : public Champion {
public:
    TwistedFate() : Champion("TwistedFate", {}, 1, {Trait::MAGE, Trait::FORTUNE}, "champion_png/TwistedFate.png"){}
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 6, (int)(stats.magicPower*2.5f), 100);
        p->isMagicDamage=true; p->lifetime=0.4f; p->applyFreeze=true; p->freezeDuration=1.0f;
        out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Vi : public Champion {
public:
    Vi() : Champion("Vi", {}, 1, {Trait::WARRIOR, Trait::TECH}, "champion_png/Vi.png") { isMelee = true; }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.ad*2.5f), 140);
        p->isMagicDamage=false; p->lifetime=0.35f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Tristana : public Champion {
public:
    Tristana() : Champion("Tristana", {}, 1, {Trait::RANGER, Trait::TECH}, "champion_png/Tristana.png"){}
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 8, (int)(stats.ad*2.5f), 100);
        p->isMagicDamage=false; p->lifetime=0.8f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Ziggs : public Champion {
public:
    Ziggs() : Champion("Ziggs", {}, 1, {Trait::MAGE, Trait::FORTUNE}, "champion_png/Ziggs.png"){}
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 8, (int)(stats.magicPower*3.0f), 140);
        p->isMagicDamage=true; p->lifetime=0.5f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

// ===================== 2-COST (10 champs) =====================

class Caitlyn : public Champion {
public:
    Caitlyn() : Champion("Caitlyn", {}, 2, {Trait::RANGER}, "champion_png/Caitlyn.png"){}
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 6, (int)(stats.ad*4.5f), 0);
        p->isMagicDamage=false; p->lifetime=1.5f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Irelia : public Champion {
public:
    Irelia() : Champion("Irelia", {}, 2, {Trait::IONIA}, "champion_png/Irelia.png") { isMelee = true; }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.ad*1.5f), 200);
        p->isMagicDamage=false; p->lifetime=0.35f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Lux : public Champion {
public:
    Lux() : Champion("Lux", {}, 2, {Trait::MAGE}, "champion_png/Lux.png"){}
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 10, (int)(stats.magicPower*3), 240);
        p->isMagicDamage=true; p->lifetime=0.6f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Leona : public Champion {
public:
    Leona() : Champion("Leona", {}, 2, {Trait::TANK}, "champion_png/Leona.png") { isMelee = true; }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.ad*2.5f), 80);
        p->isMagicDamage=false; p->lifetime=2.0f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Vayne : public Champion {
public:
    Vayne() : Champion("Vayne", {}, 2, {Trait::RANGER}, "champion_png/Vayne.png"){}
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.ad*2.5f), 160);
        p->isMagicDamage=false; p->lifetime=0.4f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Ezreal : public Champion {
public:
    Ezreal() : Champion("Ezreal", {}, 2, {Trait::RANGER}, "champion_png/Ezreal.png"){}
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 8, (int)(stats.magicPower*4), 0);
        p->isMagicDamage=true; p->lifetime=1.5f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Sona : public Champion {
public:
    Sona() : Champion("Sona", {}, 2, {Trait::MAGE}, "champion_png/Sona.png"){}
    std::vector<std::unique_ptr<Projectile>> Attack(float dt, std::vector<std::shared_ptr<Creep>> &enemies) override {
        stats.attackTimer += dt;
        if (stats.attackTimer >= (1.0f / stats.attackSpeed)) {
            Vector2 pos = {0,0}; if (!components.empty()) { auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) pos = tc->position; }
            int heal = (int)fmaxf(1.0f, stats.magicPower * 0.9f);
            auto p = std::make_unique<Projectile>(pos, Vector2{0,0}, 0.0f, 0, 80.0f);
            p->isHeal = true; p->healAmount = heal; p->isMagicDamage = true; p->lifetime = 0.12f; p->projectileColor = {100, 255, 140, 255};
            std::vector<std::unique_ptr<Projectile>> out; out.push_back(std::move(p));
            stats.mana += 10; stats.attackTimer = 0;
            if (stats.mana >= stats.maxMana) {
                auto ult = CastUltimateProjectiles(); for (auto &u : ult) out.push_back(std::move(u));
            }
            return out;
        }
        return {};
    }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        Vector2 pos = {0,0}; if (!components.empty()) { auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) pos = tc->position; }
        int healAmount = (int)fmaxf(1.0f, stats.magicPower * 2.8f);
        auto p = std::make_unique<Projectile>(pos, Vector2{0,0}, 0.0f, 0, 160.0f);
        p->isHeal = true; p->healAmount = healAmount; p->isMagicDamage = true; p->lifetime = 0.35f; p->projectileColor = {160, 255, 192, 255};
        std::vector<std::unique_ptr<Projectile>> out; out.push_back(std::move(p)); stats.mana = 0; return out;
    }
};

class KhaZix : public Champion {
public:
    KhaZix() : Champion("KhaZix", {}, 2, {Trait::ASSASSIN, Trait::DARKSTAR}, "champion_png/KhaZix.png") { isMelee = true; }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.ad*3.5f), 100);
        p->isMagicDamage=false; p->lifetime=0.25f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Gangplank : public Champion {
public:
    Gangplank() : Champion("Gangplank", {}, 2, {Trait::FORTUNE, Trait::TECH}, "champion_png/Gangplank.png") { isMelee = true; }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.magicPower*3), 180);
        p->isMagicDamage=true; p->lifetime=0.5f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Shyvana : public Champion {
public:
    Shyvana() : Champion("Shyvana", {}, 2, {Trait::DRAGON, Trait::SHAPESHIFTER}, "champion_png/Shyvana.png") { isMelee = true; }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.magicPower*2.5f), 180);
        p->isMagicDamage=true; p->lifetime=0.4f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

// ===================== 3-COST (8 champs) =====================

class Sett : public Champion {
public:
    Sett() : Champion("Sett", {}, 3, {Trait::WARRIOR}, "champion_png/Sett.png") { isMelee = true; }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.ad*2), 250);
        p->isMagicDamage=false; p->lifetime=0.4f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Diana : public Champion {
public:
    Diana() : Champion("Diana", {}, 3, {Trait::MAGE}, "champion_png/Diana.png"){}
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.magicPower*2.5f), 180);
        p->isMagicDamage=true; p->lifetime=0.35f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
    std::vector<std::unique_ptr<Projectile>> Attack(float dt, std::vector<std::shared_ptr<Creep>> &enemies) override {
        std::vector<std::unique_ptr<Projectile>> out;
        float atkDist=this->stats.range*TILE_SIZE; Creep*closest=nullptr; Vector2 cPos={0,0};
        if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)cPos=tc->position;}
        for(auto&e:enemies){float d=Vector2Distance(cPos,e->position);if(d<atkDist){atkDist=d;closest=e.get();}}
        if(closest){stats.attackTimer+=dt;if(stats.attackTimer>=(1.0f/stats.attackSpeed)){int dmg=(int)this->stats.ad;auto p=std::make_unique<Projectile>(cPos,Vector2{0,0},0,dmg,14);p->isSlash=true;float bestD=FLT_MAX;Creep*best=nullptr;for(auto&e:enemies)if(e->isAlive){float d=Vector2Distance(e->position,cPos);if(d<bestD){bestD=d;best=e.get();}}if(best){Vector2 dir=Vector2Normalize(Vector2Subtract(best->position,cPos));p->rotation=atan2f(dir.y,dir.x);}out.push_back(std::move(p));stats.mana+=10;if(stats.mana>=stats.maxMana){auto ult=CastUltimateProjectiles();for(auto&u:ult)out.push_back(std::move(u));}stats.attackTimer=0;}}
        return out;
    }
};

class Jinx : public Champion {
public:
    Jinx() : Champion("Jinx", {}, 3, {Trait::RANGER}, "champion_png/Jinx.png"){}
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 8, (int)(stats.ad*3), 120);
        p->isMagicDamage=false; p->lifetime=1.5f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Morgana : public Champion {
public:
    Morgana() : Champion("Morgana", {}, 3, {Trait::MAGE}, "champion_png/Morgana.png"){}
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.magicPower*2.5f), 220);
        p->isMagicDamage=true; p->lifetime=0.4f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Riven : public Champion {
public:
    Riven() : Champion("Riven", {}, 3, {Trait::WARRIOR}, "champion_png/Riven.png") { isMelee = true; }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.ad*3), 200);
        p->isMagicDamage=false; p->lifetime=0.4f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Katarina : public Champion {
public:
    Katarina() : Champion("Katarina", {}, 3, {Trait::IONIA}, "champion_png/Katarina.png") { isMelee = true; }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.magicPower*3), 180);
        p->isMagicDamage=true; p->lifetime=0.4f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Nocturne : public Champion {
public:
    Nocturne() : Champion("Nocturne", {}, 3, {Trait::ASSASSIN, Trait::SHADOW}, "champion_png/Nocturne.png") { isMelee = true; }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.ad*4), 120);
        p->isMagicDamage=false; p->lifetime=0.6f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Veigar : public Champion {
public:
    Veigar() : Champion("Veigar", {}, 3, {Trait::SORCERER, Trait::DARKSTAR}, "champion_png/Veigar.png"){}
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 8, (int)(stats.magicPower*4.5f), 0);
        p->isMagicDamage=true; p->lifetime=0.8f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

// ===================== 4-COST (6 champs) =====================

class Zed : public Champion {
public:
    Zed() : Champion("Zed", {}, 4, {Trait::WARRIOR}, "champion_png/Zed.png") { isMelee = true; }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.magicPower*2), 180);
        p->isMagicDamage=true; p->lifetime=0.35f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Yasuo : public Champion {
public:
    Yasuo() : Champion("Yasuo", {}, 4, {Trait::WARRIOR}, "champion_png/Yasuo.png") { isMelee = true; }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{600,0}, 8, (int)(stats.magicPower*2.2f), 200);
        p->isMagicDamage=true; p->rotation=atan2f(p->velocity.y,p->velocity.x); p->lifetime=1.2f;
        out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Draven : public Champion {
public:
    Draven() : Champion("Draven", {}, 4, {Trait::RANGER}, "champion_png/Draven.png"){}
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 10, (int)(stats.ad*2.5f), 120);
        p->isMagicDamage=false; p->lifetime=1.2f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Thresh : public Champion {
public:
    Thresh() : Champion("Thresh", {}, 4, {Trait::TANK}, "champion_png/Thresh.png") { isMelee = true; }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.ad*2.5f), 200);
        p->isMagicDamage=false; p->lifetime=0.5f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Ahri : public Champion {
public:
    Ahri() : Champion("Ahri", {}, 4, {Trait::SORCERER, Trait::DIVINE}, "champion_png/Ahri.png"){}
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.magicPower*4), 220);
        p->isMagicDamage=true; p->lifetime=0.5f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Jax : public Champion {
public:
    Jax() : Champion("Jax", {}, 4, {Trait::BRUISER, Trait::DIVINE}, "champion_png/Jax.png") { isMelee = true; }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.ad*3.5f), 160);
        p->isMagicDamage=false; p->lifetime=0.4f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

// ===================== 5-COST (4 champs) =====================

class AurelionSol : public Champion {
public:
    AurelionSol() : Champion("AurelionSol", {}, 5, {Trait::DRAGON, Trait::INVOKER}, "champion_png/AurelionSol.png"){}
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.magicPower*5), 360);
        p->isMagicDamage=true; p->lifetime=0.6f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Kayle : public Champion {
public:
    Kayle() : Champion("Kayle", {}, 5, {Trait::DIVINE, Trait::INVOKER}, "champion_png/Kayle.png") { isMelee = true; }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.magicPower*3.5f), 200);
        p->isMagicDamage=true; p->lifetime=0.5f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Lillia : public Champion {
public:
    Lillia() : Champion("Lillia", {}, 5, {Trait::MAGE, Trait::FAE}, "champion_png/Lillia.png"){}
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.magicPower*4.5f), 260);
        p->isMagicDamage=true; p->applyFreeze=true; p->freezeDuration=2.5f; p->lifetime=0.5f;
        out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Samira : public Champion {
public:
    Samira() : Champion("Samira", {}, 5, {Trait::RANGER, Trait::REBEL}, "champion_png/Samira.png"){}
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.ad*5), 200);
        p->isMagicDamage=false; p->lifetime=0.5f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

#endif