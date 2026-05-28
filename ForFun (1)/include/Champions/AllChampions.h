#ifndef CHAMPIONS_ALL_H
#define CHAMPIONS_ALL_H

#include "../Champion.h"

// ============================================================
// ALL 40 CHAMPIONS — organized by star cost (TFT-inspired)
// ============================================================

// ===================== 1-COST (12 champs) =====================
// Existing: Ashe, Garen, Annie
// New: Nidalee, Olaf, Warwick, Maokai, Kassadin, TwistedFate, Vi, Tristana, Ziggs

class Ashe : public Champion {
public:
    Ashe() : Champion("Ashe", {500,500,55,0,5.5f,0,100,1.1f,0,35,35}, 1, {Trait::RANGER}, "champion_png/Ashe.png") {}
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
    Garen() : Champion("Garen", {800,800,45,0,1.0f,0,100,0.55f,0,60,60}, 1, {Trait::WARRIOR}, "champion_png/Garen.png") { isMelee = true; }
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
    Annie() : Champion("Annie", {480,480,25,90,3.0f,0,100,0.8f,0,10,30}, 1, {Trait::MAGE}, "champion_png/Annie.png"){}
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
    Nidalee() : Champion("Nidalee", {450,450,45,25,3.0f,0,70,0.9f,0,0,0}, 1, {Trait::SHAPESHIFTER, Trait::BEAST}, "champion_png/Nidalee.png"){}
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.magicPower*2.5f), 160);
        p->isMagicDamage=true; p->lifetime=0.3f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Olaf : public Champion {
public:
    Olaf() : Champion("Olaf", {750,750,55,0,1.0f,0,90,0.65f,0,0,0}, 1, {Trait::WARRIOR, Trait::BRUISER}, "champion_png/Olaf.png") { isMelee = true; }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.ad*2.5f), 130);
        p->isMagicDamage=false; p->lifetime=0.3f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Warwick : public Champion {
public:
    Warwick() : Champion("Warwick", {650,650,50,0,1.0f,0,80,0.8f,0,0,0}, 1, {Trait::BEAST, Trait::BRUISER}, "champion_png/Warwick.png") { isMelee = true; }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.ad*2), 150);
        p->isMagicDamage=false; p->lifetime=0.3f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Maokai : public Champion {
public:
    Maokai() : Champion("Maokai", {900,900,30,0,1.0f,0,120,0.5f,0,0,0}, 1, {Trait::TANK, Trait::MYSTIC}, "champion_png/Maokai.png") { isMelee = true; }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.ad*2), 100);
        p->isMagicDamage=false; p->lifetime=0.4f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Kassadin : public Champion {
public:
    Kassadin() : Champion("Kassadin", {550,550,25,50,2.0f,0,100,0.7f,0,0,0}, 1, {Trait::SORCERER, Trait::DARKSTAR}, "champion_png/Kassadin.png") { isMelee = true; }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 8, (int)(stats.magicPower*3), 0);
        p->isMagicDamage=true; p->lifetime=0.5f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class TwistedFate : public Champion {
public:
    TwistedFate() : Champion("TwistedFate", {420,420,35,40,3.5f,0,80,0.9f,0,0,0}, 1, {Trait::MAGE, Trait::FORTUNE}, "champion_png/TwistedFate.png"){}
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
    Vi() : Champion("Vi", {700,700,65,0,1.0f,0,90,0.6f,0,0,0}, 1, {Trait::WARRIOR, Trait::TECH}, "champion_png/Vi.png") { isMelee = true; }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.ad*2.5f), 140);
        p->isMagicDamage=false; p->lifetime=0.35f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Tristana : public Champion {
public:
    Tristana() : Champion("Tristana", {440,440,45,0,4.0f,0,80,1.0f,0,0,0}, 1, {Trait::RANGER, Trait::TECH}, "champion_png/Tristana.png"){}
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 8, (int)(stats.ad*2.5f), 100);
        p->isMagicDamage=false; p->lifetime=0.8f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Ziggs : public Champion {
public:
    Ziggs() : Champion("Ziggs", {450,450,10,60,3.5f,0,80,0.85f,0,0,0}, 1, {Trait::MAGE, Trait::FORTUNE}, "champion_png/Ziggs.png"){}
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 8, (int)(stats.magicPower*3.0f), 140);
        p->isMagicDamage=true; p->lifetime=0.5f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

// ===================== 2-COST (10 champs) =====================
// Existing: Caitlyn, Irelia, Lux, Leona, Vayne, Ezreal, Sona
// New: KhaZix, Gangplank, Shyvana

class Caitlyn : public Champion {
public:
    Caitlyn() : Champion("Caitlyn", {550,550,70,20,2.0f,0,125,0.6f,0,30,20}, 2, {Trait::RANGER}, "champion_png/Caitlyn.png"){}
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 6, (int)(stats.ad*4.5f), 0);
        p->isMagicDamage=false; p->lifetime=1.5f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Irelia : public Champion {
public:
    Irelia() : Champion("Irelia", {650,650,55,30,1.5f,0,80,0.9f,0,25,25}, 2, {Trait::IONIA}, "champion_png/Irelia.png") { isMelee = true; }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.ad*1.5f), 200);
        p->isMagicDamage=false; p->lifetime=0.35f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Lux : public Champion {
public:
    Lux() : Champion("Lux", {520,520,30,80,3.5f,0,100,0.7f,0,20,40}, 2, {Trait::MAGE}, "champion_png/Lux.png"){}
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 10, (int)(stats.magicPower*3), 240);
        p->isMagicDamage=true; p->lifetime=0.6f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Leona : public Champion {
public:
    Leona() : Champion("Leona", {1000,1000,35,20,1.0f,0,120,0.6f,0,60,30}, 2, {Trait::TANK}, "champion_png/Leona.png") { isMelee = true; }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.ad*2.5f), 80);
        p->isMagicDamage=false; p->lifetime=2.0f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Vayne : public Champion {
public:
    Vayne() : Champion("Vayne", {440,440,85,5,4.5f,0,90,1.0f,0,5,10}, 2, {Trait::RANGER}, "champion_png/Vayne.png"){}
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.ad*2.5f), 160);
        p->isMagicDamage=false; p->lifetime=0.4f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Ezreal : public Champion {
public:
    Ezreal() : Champion("Ezreal", {500,500,60,35,3.5f,0,100,0.85f,0,15,25}, 2, {Trait::RANGER}, "champion_png/Ezreal.png"){}
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 8, (int)(stats.magicPower*4), 0);
        p->isMagicDamage=true; p->lifetime=1.5f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Sona : public Champion {
public:
    Sona() : Champion("Sona", {500,500,10,70,3.0f,0,100,0.6f,0,10,40}, 2, {Trait::MAGE}, "champion_png/Sona.png"){}
    // Sona's attack: heal lowest HP ally instead of damaging
    std::vector<std::unique_ptr<Projectile>> Attack(float dt, std::vector<std::shared_ptr<Creep>> &enemies) override {
        stats.attackTimer += dt;
        if (stats.attackTimer >= (1.0f / stats.attackSpeed)) {
            // Find lowest HP ally (including self)
            Champion* lowest = this;
            float minFrac = (stats.maxHp > 0) ? (stats.hp / stats.maxHp) : 1.0f;
            for (auto &c : GetAlliesOnBoard()) {
                if (c && c->isAlive && c->stats.maxHp > 0) {
                    float frac = c->stats.hp / c->stats.maxHp;
                    if (frac < minFrac) { minFrac = frac; lowest = c; }
                }
            }
            // Heal amount is based on Sona's magicPower
            float heal = stats.magicPower * 1.2f;
            lowest->stats.hp = std::min(lowest->stats.hp + heal, lowest->stats.maxHp);
            stats.mana += 10;
            stats.attackTimer = 0;
            // If mana full, cast ultimate
            if (stats.mana >= stats.maxMana) {
                auto ult = CastUltimateProjectiles();
                std::vector<std::unique_ptr<Projectile>> out;
                for (auto &u : ult) out.push_back(std::move(u));
                return out;
            }
        }
        return {};
    }

    // Sona's ultimate: big heal to all allies
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        // Heal all allies on board
        for (auto &c : GetAlliesOnBoard()) {
            if (c && c->isAlive) {
                float heal = stats.magicPower * 2.5f;
                c->stats.hp = std::min(c->stats.hp + heal, c->stats.maxHp);
            }
        }
        stats.mana = 0;
        return {};
    }

private:
    // Helper to get all allies (board champions) - simplified to just self-heal
    std::vector<Champion*> GetAlliesOnBoard() {
        std::vector<Champion*> allies;
        allies.push_back(this);
        return allies;
    }
};

// NEW 2-COST
class KhaZix : public Champion {
public:
    KhaZix() : Champion("KhaZix", {520,520,55,0,1.0f,0,80,0.85f,0,0,0}, 2, {Trait::ASSASSIN, Trait::DARKSTAR}, "champion_png/KhaZix.png") { isMelee = true; }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.ad*3.5f), 100);
        p->isMagicDamage=false; p->lifetime=0.25f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Gangplank : public Champion {
public:
    Gangplank() : Champion("Gangplank", {600,600,55,20,2.0f,0,100,0.7f,0,0,0}, 2, {Trait::FORTUNE, Trait::TECH}, "champion_png/Gangplank.png") { isMelee = true; }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.magicPower*3), 180);
        p->isMagicDamage=true; p->lifetime=0.5f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Shyvana : public Champion {
public:
    Shyvana() : Champion("Shyvana", {750,750,50,30,1.0f,0,100,0.7f,0,0,0}, 2, {Trait::DRAGON, Trait::SHAPESHIFTER}, "champion_png/Shyvana.png") { isMelee = true; }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.magicPower*2.5f), 180);
        p->isMagicDamage=true; p->lifetime=0.4f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

// ===================== 3-COST (8 champs) =====================
// Existing: Sett, Diana, Jinx, Morgana, Riven, Katarina
// New: Nocturne, Veigar

class Sett : public Champion {
public:
    Sett() : Champion("Sett", {900,900,70,10,1.5f,0,120,0.6f,0,50,15}, 3, {Trait::WARRIOR}, "champion_png/Sett.png") { isMelee = true; }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.ad*2), 250);
        p->isMagicDamage=false; p->lifetime=0.4f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Diana : public Champion {
public:
    Diana() : Champion("Diana", {700,700,40,70,1.5f,0,90,0.75f,0,35,45}, 3, {Trait::MAGE}, "champion_png/Diana.png"){}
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
    Jinx() : Champion("Jinx", {460,460,80,10,4.0f,0,100,0.9f,0,10,20}, 3, {Trait::RANGER}, "champion_png/Jinx.png"){}
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 8, (int)(stats.ad*3), 120);
        p->isMagicDamage=false; p->lifetime=1.5f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Morgana : public Champion {
public:
    Morgana() : Champion("Morgana", {560,560,20,95,3.0f,0,100,0.65f,0,15,50}, 3, {Trait::MAGE}, "champion_png/Morgana.png"){}
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.magicPower*2.5f), 220);
        p->isMagicDamage=true; p->lifetime=0.4f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Riven : public Champion {
public:
    Riven() : Champion("Riven", {820,820,110,10,1.0f,0,100,0.7f,0,45,15}, 3, {Trait::WARRIOR}, "champion_png/Riven.png") { isMelee = true; }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.ad*3), 200);
        p->isMagicDamage=false; p->lifetime=0.4f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Katarina : public Champion {
public:
    Katarina() : Champion("Katarina", {600,600,75,40,1.5f,0,90,0.9f,0,20,30}, 3, {Trait::IONIA}, "champion_png/Katarina.png") { isMelee = true; }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.magicPower*3), 180);
        p->isMagicDamage=true; p->lifetime=0.4f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

// NEW 3-COST
class Nocturne : public Champion {
public:
    Nocturne() : Champion("Nocturne", {580,580,65,0,1.0f,0,80,0.9f,0,0,0}, 3, {Trait::ASSASSIN, Trait::SHADOW}, "champion_png/Nocturne.png") { isMelee = true; }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.ad*4), 120);
        p->isMagicDamage=false; p->lifetime=0.3f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Veigar : public Champion {
public:
    Veigar() : Champion("Veigar", {480,480,10,100,3.5f,0,80,0.8f,0,0,0}, 3, {Trait::SORCERER, Trait::DARKSTAR}, "champion_png/Veigar.png"){}
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 8, (int)(stats.magicPower*4.5f), 0);
        p->isMagicDamage=true; p->lifetime=0.8f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

// ===================== 4-COST (6 champs) =====================
// Existing: Zed, Yasuo, Draven, Thresh
// New: Ahri, Jax

class Zed : public Champion {
public:
    Zed() : Champion("Zed", {620,620,95,0,1.0f,0,100,0.85f,0,25,10}, 4, {Trait::WARRIOR}, "champion_png/Zed.png") { isMelee = true; }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.magicPower*2), 180);
        p->isMagicDamage=true; p->lifetime=0.35f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Yasuo : public Champion {
public:
    Yasuo() : Champion("Yasuo", {700,700,90,20,1.2f,0,100,0.75f,0,35,20}, 4, {Trait::WARRIOR}, "champion_png/Yasuo.png") { isMelee = true; }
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
    Draven() : Champion("Draven", {640,640,120,5,3.5f,0,100,0.8f,0,20,10}, 4, {Trait::RANGER}, "champion_png/Draven.png"){}
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 10, (int)(stats.ad*2.5f), 120);
        p->isMagicDamage=false; p->lifetime=1.2f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Thresh : public Champion {
public:
    Thresh() : Champion("Thresh", {780,780,45,30,1.0f,0,100,0.6f,0,50,30}, 4, {Trait::TANK}, "champion_png/Thresh.png") { isMelee = true; }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.ad*2.5f), 200);
        p->isMagicDamage=false; p->lifetime=0.5f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

// NEW 4-COST
class Ahri : public Champion {
public:
    Ahri() : Champion("Ahri", {550,550,20,100,3.5f,0,100,0.8f,0,0,0}, 4, {Trait::SORCERER, Trait::DIVINE}, "champion_png/Ahri.png"){}
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.magicPower*4), 220);
        p->isMagicDamage=true; p->lifetime=0.5f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Jax : public Champion {
public:
    Jax() : Champion("Jax", {800,800,100,0,1.0f,0,90,0.85f,0,0,0}, 4, {Trait::BRUISER, Trait::DIVINE}, "champion_png/Jax.png") { isMelee = true; }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.ad*3.5f), 160);
        p->isMagicDamage=false; p->lifetime=0.4f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

// ===================== 5-COST (4 champs) =====================
// Existing: none currently at 5-cost
// New: AurelionSol, Kayle, Lillia, Samira

class AurelionSol : public Champion {
public:
    AurelionSol() : Champion("AurelionSol", {700,700,10,120,4.0f,0,120,0.7f,0,0,0}, 5, {Trait::DRAGON, Trait::INVOKER}, "champion_png/AurelionSol.png"){}
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.magicPower*5), 360);
        p->isMagicDamage=true; p->lifetime=0.6f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Kayle : public Champion {
public:
    Kayle() : Champion("Kayle", {600,600,80,50,2.0f,0,80,1.2f,0,0,0}, 5, {Trait::DIVINE, Trait::INVOKER}, "champion_png/Kayle.png") { isMelee = true; }
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.magicPower*3.5f), 200);
        p->isMagicDamage=true; p->lifetime=0.5f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

class Lillia : public Champion {
public:
    Lillia() : Champion("Lillia", {650,650,10,110,2.5f,0,100,0.75f,0,0,0}, 5, {Trait::MAGE, Trait::FAE}, "champion_png/Lillia.png"){}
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
    Samira() : Champion("Samira", {580,580,100,30,3.0f,0,100,1.1f,0,0,0}, 5, {Trait::RANGER, Trait::REBEL}, "champion_png/Samira.png"){}
    std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
        std::vector<std::unique_ptr<Projectile>> out;
        Vector2 pos={0,0};if(!components.empty()){auto tc=dynamic_cast<TransformComponent*>(components[0].get());if(tc)pos=tc->position;}
        auto p=std::make_unique<Projectile>(pos, Vector2{0,0}, 0, (int)(stats.ad*5), 200);
        p->isMagicDamage=false; p->lifetime=0.5f; out.push_back(std::move(p)); stats.mana=0; return out;
    }
};

#endif