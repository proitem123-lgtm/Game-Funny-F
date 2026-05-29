#include "Entity.h"
#include "Champion.h"
#include "Champions/AllChampions.h"
#include "GameConstants.h"
#include "GameItemMerge.h"
#include "TftGame.h"
#include <unordered_map>
#include <unordered_set>
#include <functional>
#include <cfloat>
#include <ctime>
#include <cstdlib>
#include <algorithm>
#include "Component.h"

#define MAX_BENCH_SIZE 9

// Fast path cell lookup using a 2D boolean grid
struct PathGrid {
    bool cells[GRID_HEIGHT][GRID_WIDTH] = {};
    void Build(const std::vector<Vector2> &pathCells) {
        for (int y = 0; y < GRID_HEIGHT; y++)
            for (int x = 0; x < GRID_WIDTH; x++)
                cells[y][x] = false;
        for (auto &p : pathCells) {
            int gx = (int)p.x;
            int gy = (int)p.y;
            if (gx >= 0 && gx < GRID_WIDTH && gy >= 0 && gy < GRID_HEIGHT)
                cells[gy][gx] = true;
        }
    }
    bool IsPath(int gx, int gy) const {
        if (gx < 0 || gx >= GRID_WIDTH || gy < 0 || gy >= GRID_HEIGHT) return false;
        return cells[gy][gx];
    }
};

static inline float DistSq(const Vector2 &a, const Vector2 &b) {
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    return dx*dx + dy*dy;
}


class Game {
private:
    GamePhase phase = GamePhase::PREPARATION_PHASE;
    std::vector<std::shared_ptr<Champion>> bench;
    std::vector<std::shared_ptr<Champion>> board;
    std::vector<std::shared_ptr<Creep>> enemies;

    ShopManager shop;
    TraitManager traits;
    std::vector<ShopItem> currentShop;
    std::shared_ptr<Champion> draggingChamp = nullptr;
    int draggingBenchIndex = -1;
    int mapIndex = 0;

    const int benchSlotSize = 100;
    const int benchSlotSpacing = 120;
    const int benchStartX = 80;
    const int benchStartY = 50;
    const int shopItemSize = 140;
    const int shopItemSpacing = 180;
    const int shopStartX = 80;
    const int shopStartY = 590;
    std::vector<std::vector<bool>> boardOccupied;
    PathGrid pathGrid; // O(1) path cell lookup
    std::vector<Vector2> pathCells;
    std::vector<std::vector<Vector2>> pathLayouts;
    std::vector<std::vector<Vector2>> obstacleLayouts;
    std::vector<std::string> mapNames;
    std::vector<Vector2> obstacleCells;
    Texture2D obstacleIcon;
    Texture2D wolfTexture;
    Texture2D bossTexture;
    Texture2D slashTexture;
    Vector2 pathStart = {0, 0};
    Vector2 pathEnd = {0, 0};

    int playerHP = 100;
    int creepsToSpawn = 8; // fewer creeps on round 1 to ease difficulty
    int creepsSpawned = 0;
    int waveNumber = 1; // current wave/round
    float spawnTimer = 0.0f;
    float spawnInterval = 2.0f;
    // scaling factors applied per wave
    float hpPerWaveMultiplier = DEFAULT_HP_PER_WAVE_MULTIPLIER; // +10% HP per wave (stronger per round)
    float resistPerWaveAdd = DEFAULT_RESIST_PER_WAVE_ADD; // +3 armor & magic resist per wave
    float initialWaveHpMultiplier = DEFAULT_INITIAL_WAVE_HP_MULTIPLIER; // increased 10% to make wave 1 slightly harder
    // Player level / XP for shop odds
    int playerLevel = 1;
    int playerXP = 0;
    int xpToNextLevel = 4; // simple curve
    int lastInterestAwarded = 0;
    // Projectiles spawned by champions
    std::vector<std::unique_ptr<Projectile>> projectiles;
    // Dropped items that can be picked up
    std::vector<Item> droppedItems;
    std::vector<Item> globalItemPool;
    float itemPanelScroll = 0.0f;
    // Dragging state for items
    bool isDraggingItem = false;
    Item draggingItem;
    int draggingItemOriginalIndex = -1;
    // Visual effects for merges
    struct MergeEffect { Vector2 pos; float life; float duration; };
    std::vector<MergeEffect> mergeEffects;
    // Blood / hit effects (visual only)
    struct BloodEffect { Vector2 pos; float life; float duration; float radius; };
    std::vector<BloodEffect> bloodEffects;
    struct DeathEffect { Vector2 pos; float life; float duration; float radius; Color color; Texture2D icon; };
    std::vector<DeathEffect> deathEffects;
    struct ImpactEffect { Vector2 pos; float life; float duration; float radius; Color color; bool slash; };
    std::vector<ImpactEffect> impactEffects;
    float screenShakeTimer = 0.0f;
    float screenShakeDuration = 0.0f;
    float screenShakeMagnitude = 0.0f;
    Vector2 renderOffset = {0.0f, 0.0f};
    int combatSpeedIndex = 2;
    std::vector<float> combatSpeeds = {0.0f, 0.5f, 1.0f, 2.0f};
    std::vector<std::string> combatSpeedLabels = {"PAUSE", "SLOW", "1X", "FAST"};
    // Floating damage popups
    std::vector<DamagePopup> damagePopups;
    // Currently selected/hovered champion for info panel
    Champion* selectedChamp = nullptr;

    // Helper factory to instantiate a Champion by its name (used by shop buy logic)
    // Factory map for champion instantiation. Register lambdas in the Game() constructor.
    std::unordered_map<std::string, std::function<Champion*()>> champFactory;
    std::unordered_map<std::string, Texture2D> creepIcons;

    Champion* InstantiateChampionByName(const std::string &champName) {
        auto it = champFactory.find(champName);
        if (it != champFactory.end()) return it->second();
        return nullptr;
    }

    template <typename T>
    void RegisterChampion(const std::string &name, int cost) {
        champFactory.emplace(name, []() -> Champion* { return new T(); });
        Champion* prototype = new T();
        shop.pool.push_back({prototype, name, cost});
    }

    Texture2D MakeCreepIcon(Color bg, const char *label) {
        Image img = GenImageColor(56, 56, Fade(BLACK, 0.0f));
        ImageDrawCircle(&img, 28, 28, 25, bg);
        ImageDrawCircleLines(&img, 28, 28, 25, Fade(WHITE, 0.75f));
        ImageDrawText(&img, label, 18, 16, 24, WHITE);
        Texture2D tex = LoadTextureFromImage(img);
        UnloadImage(img);
        return tex;
    }

    void LoadCreepIcons() {
        creepIcons["Wolf"] = wolfTexture;
        creepIcons["Spider"] = MakeCreepIcon({130, 60, 180, 255}, "S");
        creepIcons["Slime"] = MakeCreepIcon({60, 190, 90, 255}, "L");
        creepIcons["Skeleton"] = MakeCreepIcon({210, 210, 195, 255}, "K");
        creepIcons["Brute"] = MakeCreepIcon({160, 70, 55, 255}, "B");
        creepIcons["Archer"] = MakeCreepIcon({90, 170, 90, 255}, "A");
        creepIcons["Goblin"] = MakeCreepIcon({80, 180, 80, 255}, "G");
        creepIcons["Orc"] = MakeCreepIcon({50, 140, 60, 255}, "O");
        creepIcons["Troll"] = MakeCreepIcon({90, 120, 145, 255}, "T");
        creepIcons["Elemental"] = MakeCreepIcon({235, 140, 55, 255}, "E");
        creepIcons["Phantom"] = MakeCreepIcon({115, 105, 210, 255}, "P");
        creepIcons["Bandit"] = MakeCreepIcon({170, 115, 65, 255}, "B");
        creepIcons["Warg"] = MakeCreepIcon({120, 90, 70, 255}, "W");
        creepIcons["Dragon"] = MakeCreepIcon({205, 55, 45, 255}, "D");
        creepIcons["Golem"] = MakeCreepIcon({125, 125, 125, 255}, "G");
        creepIcons["Boss"] = bossTexture;
    }

    std::string CreepNameForWaveSlot(int slot) const {
        if (slot % 10 == 9) return "Boss";
        static const std::vector<std::string> order = {
            "Wolf", "Spider", "Slime", "Skeleton", "Brute",
            "Archer", "Goblin", "Orc", "Troll", "Elemental",
            "Phantom", "Bandit", "Warg", "Dragon", "Golem"
        };
        int idx = (waveNumber * 3 + slot * 5) % (int)order.size();
        return order[idx];
    }

    Texture2D GetCreepIcon(const std::string &name) const {
        auto it = creepIcons.find(name);
        if (it != creepIcons.end()) return it->second;
        auto fallback = creepIcons.find("Wolf");
        return (fallback != creepIcons.end()) ? fallback->second : Texture2D{0};
    }

    std::shared_ptr<Creep> CreateCreepByName(const std::string &creepName) {
        Texture2D icon = GetCreepIcon(creepName);
        if (creepName == "Wolf") return std::make_shared<Wolf>(icon);
        if (creepName == "Spider") return std::make_shared<Spider>(icon);
        if (creepName == "Slime") return std::make_shared<Slime>(icon);
        if (creepName == "Skeleton") return std::make_shared<Skeleton>(icon);
        if (creepName == "Brute") return std::make_shared<Brute>(icon);
        if (creepName == "Archer") return std::make_shared<ArcherCreep>(icon);
        if (creepName == "Goblin") return std::make_shared<Goblin>(icon);
        if (creepName == "Orc") return std::make_shared<Orc>(icon);
        if (creepName == "Troll") return std::make_shared<Troll>(icon);
        if (creepName == "Elemental") return std::make_shared<Elemental>(icon);
        if (creepName == "Phantom") return std::make_shared<Phantom>(icon);
        if (creepName == "Bandit") return std::make_shared<Bandit>(icon);
        if (creepName == "Warg") return std::make_shared<Warg>(icon);
        if (creepName == "Dragon") return std::make_shared<Dragon>(icon);
        if (creepName == "Boss") {
            Stats bossStats = {1000.0f, 1000.0f, 50.0f, 0.0f, 1.0f, 0, 150, 0.7f, 0.0f, 100.0f, 100.0f};
            return std::make_shared<Creep>(bossStats, CreepType::BOSS, icon, 5, 5);
        }
        return std::make_shared<Golem>(icon);
    }

    void StartScreenShake(float magnitude, float duration) {
        screenShakeMagnitude = std::max(screenShakeMagnitude, magnitude);
        screenShakeDuration = duration;
        screenShakeTimer = duration;
    }

    void AddDeathEffect(const std::shared_ptr<Creep> &e) {
        DeathEffect fx;
        fx.pos = e->position;
        fx.life = 0.0f;
        fx.duration = (e->type == CreepType::BOSS) ? 0.8f : 0.45f;
        fx.radius = (e->type == CreepType::BOSS) ? 36.0f : 24.0f;
        fx.color = (e->type == CreepType::BOSS) ? GOLD : ORANGE;
        fx.icon = e->icon;
        deathEffects.push_back(fx);
    }

    void AddImpactEffect(Vector2 pos, Color color, float radius, bool slash = false) {
        ImpactEffect fx;
        fx.pos = pos;
        fx.life = 0.0f;
        fx.duration = slash ? 0.22f : 0.28f;
        fx.radius = radius;
        fx.color = color;
        fx.slash = slash;
        impactEffects.push_back(fx);
    }

    bool IsFrontlineCell(int gx, int gy) const {
        for (auto &p : pathCells) {
            int dx = abs((int)p.x - gx);
            int dy = abs((int)p.y - gy);
            if (dx + dy <= 1) return true;
        }
        return false;
    }

    bool IsBacklineCell(int gx, int gy) const {
        return gy >= GRID_HEIGHT - 2;
    }

    bool IsCornerCell(int gx, int gy) const {
        return (gx == 0 || gx == GRID_WIDTH - 1) && (gy == 0 || gy == GRID_HEIGHT - 1);
    }

    void ClearPlacementBonus(const std::shared_ptr<Champion> &champ) {
        if (!champ || !champ->placementBonusApplied) return;
        champ->stats.physicalResist -= champ->placementBonusArmor;
        champ->stats.magicResist -= champ->placementBonusMagicResist;
        champ->stats.attackSpeed -= champ->placementBonusAttackSpeed;
        champ->stats.range -= champ->placementBonusRange;
        champ->placementBonusApplied = false;
        champ->placementBonusArmor = 0.0f;
        champ->placementBonusMagicResist = 0.0f;
        champ->placementBonusAttackSpeed = 0.0f;
        champ->placementBonusRange = 0.0f;
        champ->placementBonusLabel.clear();
    }

    void ApplyPlacementBonus(const std::shared_ptr<Champion> &champ, int gx, int gy) {
        if (!champ) return;
        ClearPlacementBonus(champ);
        std::vector<std::string> labels;
        if (IsFrontlineCell(gx, gy)) {
            champ->placementBonusArmor += 20.0f;
            champ->placementBonusMagicResist += 20.0f;
            labels.push_back("Frontline +20 Armor/MR");
        }
        if (IsBacklineCell(gx, gy)) {
            champ->placementBonusAttackSpeed += 0.15f;
            labels.push_back("Backline +0.15 AS");
        }
        if (IsCornerCell(gx, gy)) {
            champ->placementBonusRange += 0.5f;
            labels.push_back("Corner +0.5 Range");
        }
        champ->stats.physicalResist += champ->placementBonusArmor;
        champ->stats.magicResist += champ->placementBonusMagicResist;
        champ->stats.attackSpeed += champ->placementBonusAttackSpeed;
        champ->stats.range += champ->placementBonusRange;
        champ->placementBonusApplied = !labels.empty();
        for (size_t i = 0; i < labels.size(); ++i) {
            if (i > 0) champ->placementBonusLabel += " | ";
            champ->placementBonusLabel += labels[i];
        }
    }

    void ApplyCreepRole(const std::shared_ptr<Creep> &creep, const std::string &creepName, int slot) {
        if (!creep) return;
        if (creepName == "Boss") {
            creep->role = "Shielded Boss";
            creep->shield = creep->stats.maxHp * 0.45f;
            creep->maxShield = creep->shield;
            creep->stats.physicalResist += 35.0f;
            creep->stats.magicResist += 35.0f;
            return;
        }
        if (creepName == "Spider" || creepName == "Goblin" || creepName == "Warg") {
            creep->role = "Fast Runner";
            creep->speed *= 1.45f;
            creep->stats.hp *= 0.75f;
            creep->stats.maxHp *= 0.75f;
        } else if (creepName == "Slime" || creepName == "Brute" || creepName == "Troll" || creepName == "Golem") {
            creep->role = "Tank";
            creep->speed *= 0.78f;
            creep->stats.hp *= 1.45f;
            creep->stats.maxHp *= 1.45f;
            creep->stats.physicalResist += 25.0f;
            creep->stats.magicResist += 15.0f;
        } else if (creepName == "Archer" || creepName == "Elemental" || creepName == "Phantom") {
            creep->role = "Ranged";
            creep->aggroDetectionRadius += 45.0f;
            creep->aggroAttackRange += 70.0f;
            creep->aggroDamage += 8;
            creep->stats.magicPower += 20.0f;
        } else if (slot % 7 == 4) {
            creep->role = "Splitter";
            creep->speed *= 1.1f;
            creep->stats.hp *= 0.9f;
            creep->stats.maxHp *= 0.9f;
            creep->goldReward += 1;
        } else {
            creep->role = "Normal";
        }
    }

    int DealDamageToCreep(const std::shared_ptr<Creep> &creep, int damage) {
        if (!creep || damage <= 0) return 0;
        int remaining = damage;
        if (creep->shield > 0.0f) {
            float blocked = fminf(creep->shield, (float)remaining);
            creep->shield -= blocked;
            remaining -= (int)blocked;
        }
        float before = creep->stats.hp;
        if (remaining > 0) creep->stats.hp -= (float)remaining;
        return (int)fmaxf(0.0f, before - creep->stats.hp);
    }

    void SpawnSplitterChildren(const std::shared_ptr<Creep> &parent) {
        if (!parent || parent->role != "Splitter") return;
        for (int i = 0; i < 2; ++i) {
            auto child = std::make_shared<Goblin>(GetCreepIcon("Goblin"));
            child->role = "Splitling";
            child->stats.hp = fmaxf(80.0f, parent->stats.maxHp * 0.22f);
            child->stats.maxHp = child->stats.hp;
            child->speed = parent->speed * 1.25f;
            child->goldReward = 0;
            child->damageToPlayer = 1;
            child->waypoints = parent->waypoints;
            child->currentWaypoint = parent->currentWaypoint;
            child->position = {parent->position.x + (i == 0 ? -14.0f : 14.0f), parent->position.y};
            enemies.push_back(child);
        }
    }

    Creep* FindChampionAttackTarget(Champion *champ, float *outDistance = nullptr) {
        if (!champ || champ->components.empty()) return nullptr;
        auto tc = dynamic_cast<TransformComponent*>(champ->components[0].get());
        if (!tc) return nullptr;
        float bestDist = champ->stats.range * TILE_SIZE + 12.0f;
        Creep *best = nullptr;
        for (auto &enemy : enemies) {
            if (!enemy || !enemy->isAlive) continue;
            float d = Vector2Distance(tc->position, enemy->position);
            if (d <= bestDist) {
                bestDist = d;
                best = enemy.get();
            }
        }
        if (outDistance) *outDistance = bestDist;
        return best;
    }

    void DrawTargetingDebug(int startX, int startY) {
        Champion *champ = selectedChamp;
        bool onBoard = false;
        for (auto &c : board) if (c.get() == champ) { onBoard = true; break; }
        if (!champ || !onBoard || champ->components.empty()) return;
        auto tc = dynamic_cast<TransformComponent*>(champ->components[0].get());
        if (!tc) return;
        Vector2 champPos = {startX + tc->position.x, startY + tc->position.y};
        float rangePx = champ->stats.range * TILE_SIZE + 12.0f;
        Creep *target = FindChampionAttackTarget(champ);
        Color ring = target ? Fade(GREEN, 0.45f) : Fade(RED, 0.35f);
        DrawCircleLines((int)champPos.x, (int)champPos.y, rangePx, ring);
        if (target) {
            Vector2 targetPos = {startX + target->position.x, startY + target->position.y};
            DrawLineEx(champPos, targetPos, 3.0f, Fade(LIME, 0.85f));
            DrawCircleV(targetPos, 24.0f, Fade(LIME, 0.18f));
            DrawText("target", (int)targetPos.x - 18, (int)targetPos.y - 48, 12, LIME);
        } else {
            DrawText("no target in range", (int)champPos.x - 48, (int)champPos.y - 62, 12, RED);
        }
        for (auto &creep : enemies) {
            if (!creep || creep->aggroTarget != champ) continue;
            Vector2 creepPos = {startX + creep->position.x, startY + creep->position.y};
            DrawLineEx(creepPos, champPos, 2.0f, Fade(RED, 0.75f));
            DrawText("aggro", (int)creepPos.x - 16, (int)creepPos.y + 26, 11, RED);
        }
    }

    void RemoveDeadBoardChampions() {
        for (int i = (int)board.size() - 1; i >= 0; --i) {
            auto &champ = board[i];
            if (!champ || champ->isAlive) continue;
            if (!champ->components.empty()) {
                auto tc = dynamic_cast<TransformComponent*>(champ->components[0].get());
                if (tc) {
                    int gx = (int)(tc->position.x) / TILE_SIZE;
                    int gy = (int)(tc->position.y) / TILE_SIZE;
                    if (IsValidBoardCell(gx, gy)) boardOccupied[gy][gx] = false;
                }
            }
            ClearPlacementBonus(champ);
            for (auto &it : champ->items) {
                Item copy = it;
                copy.LoadIconFallback();
                droppedItems.push_back(copy);
            }
            if (selectedChamp == champ.get()) selectedChamp = nullptr;
            board.erase(board.begin() + i);
        }
    }

    void ClearCombatArtifacts() {
        projectiles.clear();
        enemies.clear();
        bloodEffects.clear();
        deathEffects.clear();
        impactEffects.clear();
        damagePopups.clear();
        screenShakeTimer = 0.0f;
        screenShakeDuration = 0.0f;
        screenShakeMagnitude = 0.0f;
        for (auto &champ : board) {
            if (!champ) continue;
            champ->hitByCreep = false;
            champ->hitFlashTimer = 0.0f;
        }
    }

    void EndCombatRound() {
        RemoveDeadBoardChampions();
        ClearCombatArtifacts();
        phase = GamePhase::PREPARATION_PHASE;
        waveNumber++;
        creepsToSpawn = 10 + (waveNumber - 1) * 2;
        // Award round completion gold: 5 base + 0-5 bonus, plus interest (max 5g per 10g saved)
        int baseGold = 5;
        int bonusGold = rand() % 6; // 0-5 extra gold
        lastInterestAwarded = std::min(5, shop.gold / 10);
        int totalReward = baseGold + bonusGold + lastInterestAwarded;
        shop.gold += totalReward;
        shop.Reroll(currentShop, playerLevel);
        creepsSpawned = 0;
        spawnTimer = 0.0f;
    }

    int FirstTraitThreshold(Trait t) const {
        switch (t) {
            case Trait::IONIA:
            case Trait::WARRIOR:
            case Trait::MAGE:
            case Trait::FORTUNE:
                return 3;
            default:
                return 2;
        }
    }

    std::string TraitName(Trait t) const {
        switch (t) {
            case Trait::IONIA: return "IONIA";
            case Trait::TANK: return "TANK";
            case Trait::MAGE: return "MAGE";
            case Trait::RANGER: return "RANGER";
            case Trait::WARRIOR: return "WARRIOR";
            case Trait::ASSASSIN: return "ASSASSIN";
            case Trait::BRUISER: return "BRUISER";
            case Trait::SORCERER: return "SORCERER";
            case Trait::MYSTIC: return "MYSTIC";
            case Trait::DIVINE: return "DIVINE";
            case Trait::SHADOW: return "SHADOW";
            case Trait::FORTUNE: return "FORTUNE";
            case Trait::REBEL: return "REBEL";
            case Trait::INVOKER: return "INVOKER";
            case Trait::SHAPESHIFTER: return "SHIFTER";
            case Trait::BEAST: return "BEAST";
            case Trait::DRAGON: return "DRAGON";
            case Trait::FAE: return "FAE";
            case Trait::DARKSTAR: return "DARKSTAR";
            case Trait::TECH: return "TECH";
        }
        return "TRAIT";
    }

    std::string ShopTraitCompletion(const Champion *candidate) const {
        if (!candidate) return "";
        std::map<Trait, int> counts;
        for (auto &c : board) for (auto t : c->traits) counts[t]++;
        for (auto t : candidate->traits) {
            int threshold = FirstTraitThreshold(t);
            int current = counts[t];
            if (current == threshold - 1) {
                return TraitName(t) + " " + std::to_string(threshold) + "/" + std::to_string(threshold);
            }
        }
        return "";
    }

    void DrawHeartIcon(Vector2 pos, float size, Color color) const {
        DrawCircleV({pos.x - size * 0.22f, pos.y - size * 0.12f}, size * 0.26f, color);
        DrawCircleV({pos.x + size * 0.22f, pos.y - size * 0.12f}, size * 0.26f, color);
        DrawTriangle({pos.x - size * 0.48f, pos.y}, {pos.x + size * 0.48f, pos.y}, {pos.x, pos.y + size * 0.55f}, color);
    }

    // Count champions across bench and board by name and star level
    int CountChampionsByNameAndStar(const std::string &name, int star) {
        int cnt = 0;
        for (auto &b : bench) if (b->name == name && b->starLevel == star) cnt++;
        for (auto &c : board) if (c->name == name && c->starLevel == star) cnt++;
        return cnt;
    }

    // Collect up to N champions matching name and star (prefers bench, then board)
    std::vector<std::shared_ptr<Champion>> CollectChampionsByNameAndStar(const std::string &name, int star, int N) {
        std::vector<std::shared_ptr<Champion>> out;
        // Prefer board champions first (so field champions are used as the merge base)
        for (auto &c : board) if ((int)out.size() < N && c->name == name && c->starLevel == star) out.push_back(c);
        for (auto &b : bench) if ((int)out.size() < N && b->name == name && b->starLevel == star) out.push_back(b);
        return out;
    }

    // Remove a champion from bench or board
    void RemoveChampionInstance(const std::shared_ptr<Champion> &ch) {
        ClearPlacementBonus(ch);
        // try bench
        auto itb = std::find(bench.begin(), bench.end(), ch);
        if (itb != bench.end()) { bench.erase(itb); return; }
        auto itc = std::find(board.begin(), board.end(), ch);
        if (itc != board.end()) {
            // find its occupied grid cell and mark unoccupied
            if (!((*itc)->components.empty())) {
                auto tc = dynamic_cast<TransformComponent*>(((*itc)->components[0].get()));
                if (tc) {
                    int gx = (int)(tc->position.x) / TILE_SIZE;
                    int gy = (int)(tc->position.y) / TILE_SIZE;
                    if (IsValidBoardCell(gx, gy)) boardOccupied[gy][gx] = false;
                }
            }
            // Return equipped items to droppedItems
            for (auto &it : (*itc)->items) {
                Item copy = it; copy.LoadIconFallback(); droppedItems.push_back(copy);
            }
            board.erase(itc);
            return;
        }
    }

    // Merge logic: if there are 3 or more champions of same name and star, remove 3 and spawn upgraded unit
    void TryMergeByName(const std::string &name, int star) {
        while (CountChampionsByNameAndStar(name, star) >= 3) {
            auto victims = CollectChampionsByNameAndStar(name, star, 3);
            if (victims.size() < 3) break;

            // We'll keep the first collected champion as the upgrade base (preferably a board champ)
            auto base = victims[0];
            bool baseWasPlaced = base->placementBonusApplied;
            int baseGx = -1;
            int baseGy = -1;
            if (baseWasPlaced && !base->components.empty()) {
                auto tc = dynamic_cast<TransformComponent*>(base->components[0].get());
                if (tc) {
                    baseGx = (int)(tc->position.x) / TILE_SIZE;
                    baseGy = (int)(tc->position.y) / TILE_SIZE;
                }
                ClearPlacementBonus(base);
            }
            // Remove the other victims
            for (size_t i = 1; i < victims.size(); ++i) {
                RemoveChampionInstance(victims[i]);
            }

            // Upgrade the base in-place
            base->starLevel = star + 1;
            base->stats.ad *= 2.0f;
            base->stats.hp *= 2.0f;
            base->stats.maxHp *= 2.0f; // also scale maxHp so health bars remain consistent
            if (baseWasPlaced && IsValidBoardCell(baseGx, baseGy)) ApplyPlacementBonus(base, baseGx, baseGy);

            std::cout << "Merged 3 x " << name << " -> " << base->name << " (star " << base->starLevel << ")\n";

            // Spawn a small merge visual effect at base's local position
            if (!base->components.empty()) {
                auto tc = dynamic_cast<TransformComponent*>(base->components[0].get());
                if (tc) {
                    MergeEffect me; me.pos = tc->position; me.life = 0.0f; me.duration = 0.6f;
                    mergeEffects.push_back(me);
                }
            }

            // allow chain merges
            star = base->starLevel;
        }
    }

public:
    Game() {
        InitWindow(1580, 720, "TFT-TD Raylib Edition");
        SetTargetFPS(60);
        // Seed RNG so initial shop isn't identical each run
        srand((unsigned)time(nullptr));
    // Register ALL 40 champion factory lambdas
    // 1-COST
    champFactory.emplace("Ashe", []() -> Champion* { return new Ashe(); });
    champFactory.emplace("Garen", []() -> Champion* { return new Garen(); });
    champFactory.emplace("Annie", []() -> Champion* { return new Annie(); });
    champFactory.emplace("Nidalee", []() -> Champion* { return new Nidalee(); });
    champFactory.emplace("Olaf", []() -> Champion* { return new Olaf(); });
    champFactory.emplace("Warwick", []() -> Champion* { return new Warwick(); });
    champFactory.emplace("Maokai", []() -> Champion* { return new Maokai(); });
    champFactory.emplace("Kassadin", []() -> Champion* { return new Kassadin(); });
    champFactory.emplace("TwistedFate", []() -> Champion* { return new TwistedFate(); });
    champFactory.emplace("Vi", []() -> Champion* { return new Vi(); });
    champFactory.emplace("Tristana", []() -> Champion* { return new Tristana(); });
    champFactory.emplace("Ziggs", []() -> Champion* { return new Ziggs(); });
    // 2-COST
    champFactory.emplace("Caitlyn", []() -> Champion* { return new Caitlyn(); });
    champFactory.emplace("Irelia", []() -> Champion* { return new Irelia(); });
    champFactory.emplace("Lux", []() -> Champion* { return new Lux(); });
    champFactory.emplace("Leona", []() -> Champion* { return new Leona(); });
    champFactory.emplace("Vayne", []() -> Champion* { return new Vayne(); });
    champFactory.emplace("Ezreal", []() -> Champion* { return new Ezreal(); });
    champFactory.emplace("Sona", []() -> Champion* { return new Sona(); });
    champFactory.emplace("KhaZix", []() -> Champion* { return new KhaZix(); });
    champFactory.emplace("Gangplank", []() -> Champion* { return new Gangplank(); });
    champFactory.emplace("Shyvana", []() -> Champion* { return new Shyvana(); });
    // 3-COST
    champFactory.emplace("Sett", []() -> Champion* { return new Sett(); });
    champFactory.emplace("Diana", []() -> Champion* { return new Diana(); });
    champFactory.emplace("Jinx", []() -> Champion* { return new Jinx(); });
    champFactory.emplace("Morgana", []() -> Champion* { return new Morgana(); });
    champFactory.emplace("Riven", []() -> Champion* { return new Riven(); });
    champFactory.emplace("Katarina", []() -> Champion* { return new Katarina(); });
    champFactory.emplace("Nocturne", []() -> Champion* { return new Nocturne(); });
    champFactory.emplace("Veigar", []() -> Champion* { return new Veigar(); });
    // 4-COST
    champFactory.emplace("Zed", []() -> Champion* { return new Zed(); });
    champFactory.emplace("Yasuo", []() -> Champion* { return new Yasuo(); });
    champFactory.emplace("Draven", []() -> Champion* { return new Draven(); });
    champFactory.emplace("Thresh", []() -> Champion* { return new Thresh(); });
    champFactory.emplace("Ahri", []() -> Champion* { return new Ahri(); });
    champFactory.emplace("Jax", []() -> Champion* { return new Jax(); });
    // 5-COST
    champFactory.emplace("AurelionSol", []() -> Champion* { return new AurelionSol(); });
    champFactory.emplace("Kayle", []() -> Champion* { return new Kayle(); });
    champFactory.emplace("Lillia", []() -> Champion* { return new Lillia(); });
    champFactory.emplace("Samira", []() -> Champion* { return new Samira(); });
        // Build the shop pool from one catalog-style list so costs/prototypes stay in sync.
        shop.pool.clear();
        RegisterChampion<Ashe>("Ashe", 1); RegisterChampion<Garen>("Garen", 1); RegisterChampion<Annie>("Annie", 1);
        RegisterChampion<Nidalee>("Nidalee", 1); RegisterChampion<Olaf>("Olaf", 1); RegisterChampion<Warwick>("Warwick", 1);
        RegisterChampion<Maokai>("Maokai", 1); RegisterChampion<Kassadin>("Kassadin", 1); RegisterChampion<TwistedFate>("TwistedFate", 1);
        RegisterChampion<Vi>("Vi", 1); RegisterChampion<Tristana>("Tristana", 1); RegisterChampion<Ziggs>("Ziggs", 1);
        RegisterChampion<Caitlyn>("Caitlyn", 2); RegisterChampion<Irelia>("Irelia", 2); RegisterChampion<Lux>("Lux", 2);
        RegisterChampion<Leona>("Leona", 2); RegisterChampion<Vayne>("Vayne", 2); RegisterChampion<Ezreal>("Ezreal", 2);
        RegisterChampion<Sona>("Sona", 2); RegisterChampion<KhaZix>("KhaZix", 2); RegisterChampion<Gangplank>("Gangplank", 2);
        RegisterChampion<Shyvana>("Shyvana", 2);
        RegisterChampion<Sett>("Sett", 3); RegisterChampion<Diana>("Diana", 3); RegisterChampion<Jinx>("Jinx", 3);
        RegisterChampion<Morgana>("Morgana", 3); RegisterChampion<Riven>("Riven", 3); RegisterChampion<Katarina>("Katarina", 3);
        RegisterChampion<Nocturne>("Nocturne", 3); RegisterChampion<Veigar>("Veigar", 3);
        RegisterChampion<Zed>("Zed", 4); RegisterChampion<Yasuo>("Yasuo", 4); RegisterChampion<Draven>("Draven", 4);
        RegisterChampion<Thresh>("Thresh", 4); RegisterChampion<Ahri>("Ahri", 4); RegisterChampion<Jax>("Jax", 4);
        RegisterChampion<AurelionSol>("AurelionSol", 5); RegisterChampion<Kayle>("Kayle", 5);
        RegisterChampion<Lillia>("Lillia", 5); RegisterChampion<Samira>("Samira", 5);
        // Load prototype champion icons after window is ready
        for (auto &item : shop.pool) {
            if (item.champion) item.champion->LoadIcon();
        }
        shop.Reroll(currentShop, playerLevel);

        // preload common textures for creeps and obstacles
        wolfTexture = LoadTexture("assets/wolf.png");
        bossTexture = LoadTexture("assets/boss.png");

        obstacleIcon = LoadTexture("assets/tree.png");
        if (obstacleIcon.id == 0) {
            TraceLog(LOG_WARNING, "Failed to load obstacle texture: assets/tree.png");
            // Try alternatives
            std::vector<std::string> altExts = {".jpg", ".bmp", ".tga"};
            for (auto &e : altExts) {
                std::string tryPath = "assets/tree" + e;
                obstacleIcon = LoadTexture(tryPath.c_str());
                if (obstacleIcon.id != 0) {
                    TraceLog(LOG_INFO, "Loaded alternative obstacle texture: %s", tryPath.c_str());
                    break;
                }
            }
            if (obstacleIcon.id == 0) {
                Image img = GenImageColor(80, 80, BROWN);
                obstacleIcon = LoadTextureFromImage(img);
                UnloadImage(img);
            }
        }
        // Ensure wolf/boss textures exist; if not, generate simple placeholder now so later spawns don't draw red circles
        if (wolfTexture.id == 0) {
            TraceLog(LOG_WARNING, "Failed to load wolf texture: assets/wolf.png — using placeholder");
            Image img = GenImageColor(40, 40, RED);
            wolfTexture = LoadTextureFromImage(img);
            UnloadImage(img);
        }
        if (bossTexture.id == 0) {
            TraceLog(LOG_WARNING, "Failed to load boss texture: assets/boss.png — using placeholder");
            Image img = GenImageColor(48, 48, MAROON);
            bossTexture = LoadTextureFromImage(img);
            UnloadImage(img);
        }
        LoadCreepIcons();
        // load slash texture (for melee visual); placeholder if missing
        slashTexture = LoadTexture("assets/slash.png");
        if (slashTexture.id == 0) {
            Image img = GenImageColor(48, 16, GOLD);
            slashTexture = LoadTextureFromImage(img);
            UnloadImage(img);
        }

        // Map A: zig-zag serpentine path across the board
        pathLayouts = {
            // Map A (zig-zag): (0,2)->(1,2)->(1,1)->(2,1)->(2,2)->(3,2)->(3,1)->... to right edge
            {{0,2},{1,2},{1,1},{2,1},{2,2},{3,2},{3,1},{4,1},{4,2},{5,2},{5,1},{6,1},{6,2},{7,2},{7,1},{8,1},{8,2},{9,2},{9,1},{10,1},{10,2},{11,2}},
            // Map B and C: keep original patterns (slightly winding)
            {{0, 1}, {1, 1}, {2, 1}, {3, 1}, {3, 2}, {3, 3}, {4, 3}, {5, 3}, {6, 3}, {7, 3}, {8, 3}, {9, 3}, {10, 4}, {11, 4}},
            {{0, 4}, {1, 4}, {2, 4}, {3, 4}, {4, 4}, {5, 4}, {5, 3}, {5, 2}, {6, 2}, {7, 2}, {8, 2}, {9, 2}, {10, 2}, {11, 2}}
        };
        // Obstacles: trees and rocks where champions cannot be placed
        obstacleLayouts = {
            {{0,0},{1,0},{2,0},{3,0},{5,0},{7,0},{9,0},{11,0},{2,3},{5,4},{8,4}},
            {{1,0}, {4, 0}, {7, 0}, {10, 0}, {2, 4}, {5, 4}, {8, 4}, {11, 4}},
            {{1, 0}, {3, 0}, {6, 0}, {9, 0}, {11, 0}, {1, 3}, {4, 3}, {7, 3}, {10, 3}}
        };
        mapNames = {"Map A", "Map B", "Map C"};
        SetMapLayout(0);

        // initialize item pool from base components/recipes
        globalItemPool = GetBaseComponentPool();
    }

    Rectangle GetBoardCellRect(int gx, int gy) const {
        int startX = (1580 - (GRID_WIDTH * TILE_SIZE)) / 2;
        int startY = 190;
        return {(float)(startX + gx * TILE_SIZE) + renderOffset.x, (float)(startY + gy * TILE_SIZE) + renderOffset.y, (float)TILE_SIZE, (float)TILE_SIZE};
    }

    Vector2 GetBoardCellCenter(int gx, int gy) const {
        Rectangle cell = GetBoardCellRect(gx, gy);
        return {cell.x + cell.width / 2.0f, cell.y + cell.height / 2.0f};
    }

    // Convert board grid coordinates (gx,gy) to world pixel coordinates (center of tile)
    Vector2 BoardToWorld(const Vector2 &boardPos) const {
        return GetBoardCellCenter((int)boardPos.x, (int)boardPos.y);
    }

    // Convert world pixel coordinates to the nearest board cell indices
    Vector2 WorldToBoard(const Vector2 &worldPos) const {
        int startX = (1580 - (GRID_WIDTH * TILE_SIZE)) / 2;
        int startY = 190;
        int gx = (int)((worldPos.x - startX) / TILE_SIZE);
        int gy = (int)((worldPos.y - startY) / TILE_SIZE);
        return {(float)gx, (float)gy};
    }

    void SetMapLayout(int index) {
        if (index < 0 || index >= (int)pathLayouts.size()) return;
        mapIndex = index;
        pathCells = pathLayouts[mapIndex];
        obstacleCells = obstacleLayouts[mapIndex];
        boardOccupied.assign(GRID_HEIGHT, std::vector<bool>(GRID_WIDTH, false));
        pathGrid.Build(pathCells);
        if (!pathCells.empty()) {
            pathStart = pathCells.front();
            pathEnd = pathCells.back();
        }
        board.clear();
        creepsSpawned = 0;
        spawnTimer = 0.0f;
    }

    bool IsPathCell(int gx, int gy) const {
        return pathGrid.IsPath(gx, gy);
    }

    bool IsObstacle(int gx, int gy) const {
        for (auto &p : obstacleCells) {
            if ((int)p.x == gx && (int)p.y == gy) return true;
        }
        return false;
    }

    bool IsValidBoardCell(int gx, int gy) const {
        return gx >= 0 && gx < GRID_WIDTH && gy >= 0 && gy < GRID_HEIGHT;
    }

    void HandleInput() {
        // Quick recipe combine test: press 'C' to attempt combining first two dropped items
        if (IsKeyPressed(KEY_C)) {
            if (droppedItems.size() >= 2) {
                std::vector<std::string> comps = { droppedItems[0].id, droppedItems[1].id };
                Item result;
                if (TryCombineComponents(comps, result)) {
                    result.LoadIconFallback();
                    // remove first two and push result
                    droppedItems.erase(droppedItems.begin());
                    droppedItems.erase(droppedItems.begin());
                    droppedItems.insert(droppedItems.begin(), result);
                    std::cout << "Combined items into: " << result.name << "\n";
                } else {
                    std::cout << "No recipe for the selected combination\n";
                }
            }
        }
        if (IsKeyPressed(KEY_P)) combatSpeedIndex = 0;
        if (IsKeyPressed(KEY_ONE)) combatSpeedIndex = 1;
        if (IsKeyPressed(KEY_TWO)) combatSpeedIndex = 2;
        if (IsKeyPressed(KEY_THREE)) combatSpeedIndex = 3;
        Vector2 mousePos = GetMousePosition();
        // Mouse wheel scroll for item panel
        float wheel = GetMouseWheelMove();
        if (wheel != 0.0f) {
            itemPanelScroll -= wheel * 30.0f; // scroll step
            if (itemPanelScroll < 0.0f) itemPanelScroll = 0.0f;
        }
        //TraceLog(LOG_INFO, "Mouse Clicked at: %f, %f", mousePos.x, mousePos.y);

        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            // Check item panel clicks (right panel area)
            int panelX = 1290;
            int panelY = 150;
            int panelW = ITEM_PANEL_WIDTH;
            int panelH = 420; // fixed height area for items
            if (mousePos.x >= panelX && mousePos.x <= panelX + panelW && mousePos.y >= panelY && mousePos.y <= panelY + panelH) {
                // compute which item cell clicked
                int relX = (int)mousePos.x - panelX;
                int relY = (int)mousePos.y - panelY + (int)itemPanelScroll;
                int cellW = ITEM_ICON_SIZE + ITEM_PANEL_PADDING;
                int col = relX / cellW;
                int row = relY / cellW;
                int idx = row * ITEM_PANEL_COLS + col;
                if (idx >= 0 && idx < (int)droppedItems.size()) {
                    // Start dragging this item instead of instantly equipping
                    draggingItem = droppedItems[idx];
                    draggingItemOriginalIndex = idx;
                    isDraggingItem = true;
                    // remove from list while dragging (will be reinserted if drop cancels)
                    droppedItems.erase(droppedItems.begin() + idx);
                    return; // start drag
                }
            }
        }
        
        // If mouse released and we were dragging an item, try to drop/equip it
        if (isDraggingItem && IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
            bool placed = false;
            // try equip to board champion under mouse (generous 44px radius)
            for (auto &c : board) {
                if (c->components.empty()) continue;
                auto tc = dynamic_cast<TransformComponent*>(c->components[0].get()); if (!tc) continue;
                Vector2 renderPos = { (float)((1580 - (GRID_WIDTH * TILE_SIZE)) / 2) + tc->position.x, 190 + tc->position.y };
                if (CheckCollisionPointCircle(mousePos, renderPos, 44)) {
                    if (c->EquipItem(draggingItem)) { placed = true; selectedChamp = c.get(); break; }
                }
            }
            // try equip to bench champion under mouse
            if (!placed) {
                for (auto &b : bench) {
                    if (b->components.empty()) continue;
                    auto tc = dynamic_cast<TransformComponent*>(b->components[0].get()); if (!tc) continue;
                    if (CheckCollisionPointCircle(mousePos, tc->position, benchSlotSize * 0.5f)) {
                        if (b->EquipItem(draggingItem)) { placed = true; selectedChamp = b.get(); break; }
                    }
                }
            }
            // if still not placed, return to item list
            if (!placed) {
                if (draggingItemOriginalIndex >= 0 && draggingItemOriginalIndex <= (int)droppedItems.size())
                    droppedItems.insert(droppedItems.begin() + draggingItemOriginalIndex, draggingItem);
                else droppedItems.push_back(draggingItem);
            }
            isDraggingItem = false; draggingItemOriginalIndex = -1;
            return;
        }

        // Left-click: buttons, shop purchases, bench dragging
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            // Champion info panel (left side) — click equipped item slot to unequip
            {
                const int infoPanelX = 10;
                const int infoPanelY = 160;
                const int infoPanelW = 260;
                if (selectedChamp && mousePos.x >= infoPanelX && mousePos.x <= infoPanelX + infoPanelW
                    && mousePos.y >= infoPanelY && mousePos.y <= infoPanelY + 420) {
                    // Item slots start at y = infoPanelY + 220 (after stats section)
                    int slotStartY = infoPanelY + 230;
                    int slotSize = 52;
                    int slotPad = 6;
                    for (int si = 0; si < (int)selectedChamp->items.size(); ++si) {
                        int sx = infoPanelX + 10 + si * (slotSize + slotPad);
                        int sy = slotStartY;
                        if (mousePos.x >= sx && mousePos.x <= sx + slotSize && mousePos.y >= sy && mousePos.y <= sy + slotSize) {
                            // Unequip item and return to pool
                            Item removed = selectedChamp->items[si];
                            removed.LoadIconFallback();
                            selectedChamp->RemoveItemAt(si);
                            droppedItems.push_back(removed);
                            return;
                        }
                    }
                }
            }
            if (CheckCollisionPointRec(mousePos, {1000, (float)(shopStartY + 20), 120.0f, 40.0f})) {
                if (shop.gold >= 2) {
                    shop.gold -= 2;
                    shop.Reroll(currentShop, playerLevel);
                }
                return;
            }
            // Buy XP button
            else if (CheckCollisionPointRec(mousePos, {1130, (float)(shopStartY + 20), 120.0f, 40.0f})) {
                if (shop.gold >= 4) {
                    shop.gold -= 4;
                    playerXP += 4;
                    while (playerXP >= xpToNextLevel) {
                        playerXP -= xpToNextLevel; playerLevel++; xpToNextLevel += 4;
                        std::cout << "Leveled up to " << playerLevel << "!\n";
                    }
                }
                return;
            }
            // Map prev button
            else if (CheckCollisionPointRec(mousePos, {20, 10, 80, 30})) {
                SetMapLayout((mapIndex + pathLayouts.size() - 1) % pathLayouts.size());
                return;
            }
            // Map next button
            else if (CheckCollisionPointRec(mousePos, {110, 10, 80, 30})) {
                SetMapLayout((mapIndex + 1) % pathLayouts.size());
                return;
            }
            for (int si = 0; si < (int)combatSpeedLabels.size(); ++si) {
                Rectangle speedBtn = {360.0f + si * 64.0f, 14.0f, 58.0f, 24.0f};
                if (CheckCollisionPointRec(mousePos, speedBtn)) {
                    combatSpeedIndex = si;
                    return;
                }
            }
            // Ready button
            if (CheckCollisionPointRec(mousePos, {1000.0f, (float)(shopStartY + 70), 200.0f, 40.0f}) && phase == GamePhase::PREPARATION_PHASE) {
                phase = GamePhase::COMBAT_PHASE;
                enemies.clear();
                creepsSpawned = 0;
                spawnTimer = 0.0f;
                for (auto& champ : board) {
                    champ->hitByCreep = false;
                }
                return;
            }

            // Shop champion purchase
            for (size_t i = 0; i < currentShop.size(); i++) {
                Rectangle itemRect = {(float)(shopStartX + i * shopItemSpacing), (float)(shopStartY + 10), (float)shopItemSize, 120.0f};
                if (CheckCollisionPointRec(mousePos, itemRect)) {
                    if (bench.size() >= MAX_BENCH_SIZE) {
                        return;
                    } else {
                        ShopItem tmp = currentShop[i];
                        if (shop.gold < tmp.cost) return;
                        Champion* newChamp = nullptr;
                        if (tmp.champion) {
                            newChamp = InstantiateChampionByName(tmp.name);
                        }
                        if (newChamp) {
                            shop.gold -= tmp.cost;
                            newChamp->components.push_back(std::make_unique<TransformComponent>(Vector2{(float)(benchStartX + bench.size() * benchSlotSpacing + benchSlotSize / 2), (float)(benchStartY + benchSlotSize / 2)}));
                            bench.push_back(std::shared_ptr<Champion>(newChamp));
                            std::cout << "Bought " << tmp.name << " and placed on bench (index: " << bench.size()-1 << ")\n";
                            currentShop.erase(currentShop.begin() + i);
                            TryMergeByName(tmp.name, 1);
                            playerXP += 1;
                            if (playerXP >= xpToNextLevel) {
                                playerXP -= xpToNextLevel; playerLevel++; xpToNextLevel += 4;
                                std::cout << "Leveled up to " << playerLevel << "!\n";
                            }
                        }
                        return;
                    }
                }
            }

            // Bench champion drag start + select
            for (size_t i = 0; i < bench.size(); i++) {
                if (bench[i]->components.empty()) continue;
                auto tc = dynamic_cast<TransformComponent*>(bench[i]->components[0].get());
                if (!tc) continue;
                if (CheckCollisionPointCircle(mousePos, tc->position, benchSlotSize * 0.5f)) {
                    selectedChamp = bench[i].get();
                    draggingChamp = bench[i];
                    draggingBenchIndex = i;
                    break;
                }
            }
            // Click board champion to select
            {
                int bsX = (1580 - (GRID_WIDTH * TILE_SIZE)) / 2;
                int bsY = 190;
                for (auto &c : board) {
                    if (c->components.empty()) continue;
                    auto tc = dynamic_cast<TransformComponent*>(c->components[0].get()); if (!tc) continue;
                    Vector2 rp = {(float)(bsX) + tc->position.x, (float)(bsY) + tc->position.y};
                    if (CheckCollisionPointCircle(mousePos, rp, 36)) { selectedChamp = c.get(); break; }
                }
            }
        }

        // Right-click: sell champion under mouse (bench or board) for 50% of cost
        if (IsMouseButtonPressed(MOUSE_RIGHT_BUTTON)) {
            // Check bench champions first
            for (size_t i = 0; i < bench.size(); ++i) {
                if (bench[i]->components.empty()) continue;
                auto tc = dynamic_cast<TransformComponent*>(bench[i]->components[0].get());
                if (!tc) continue;
                if (CheckCollisionPointCircle(mousePos, tc->position, benchSlotSize * 0.5f)) {
                    int refund = (int)ceilf(bench[i]->cost * 0.5f);
                    shop.gold += refund;
                    // Return equipped items to pool
                    for (auto &it : bench[i]->items) { Item copy = it; copy.LoadIconFallback(); droppedItems.push_back(copy); }
                    if (selectedChamp == bench[i].get()) selectedChamp = nullptr;
                    std::cout << "Sold " << bench[i]->name << " from bench for " << refund << " gold\n";
                    bench.erase(bench.begin() + i);
                    return;
                }
            }

            // Check board champions
            for (size_t i = 0; i < board.size(); ++i) {
                if (board[i]->components.empty()) continue;
                auto tc = dynamic_cast<TransformComponent*>(board[i]->components[0].get());
                if (!tc) continue;
                if (CheckCollisionPointCircle(mousePos, tc->position, TILE_SIZE * 0.5f)) {
                    int refund = (int)ceilf(board[i]->cost * 0.5f);
                    shop.gold += refund;
                    ClearPlacementBonus(board[i]);
                    // Return equipped items to pool
                    for (auto &it : board[i]->items) { Item copy = it; copy.LoadIconFallback(); droppedItems.push_back(copy); }
                    if (selectedChamp == board[i].get()) selectedChamp = nullptr;
                    // mark board cell free
                    int gx = (int)(tc->position.x) / TILE_SIZE;
                    int gy = (int)(tc->position.y) / TILE_SIZE;
                    if (IsValidBoardCell(gx, gy)) boardOccupied[gy][gx] = false;
                    std::cout << "Sold " << board[i]->name << " from board for " << refund << " gold\n";
                    board.erase(board.begin() + i);
                    return;
                }
            }
            
            // If no direct champion circle matched, try selling by board cell under mouse
            int startX = (1580 - (GRID_WIDTH * TILE_SIZE)) / 2;
            int startY = 190;
            int localX = (int)mousePos.x - startX;
            int localY = (int)mousePos.y - startY;
            int cellGX = localX / TILE_SIZE;
            int cellGY = localY / TILE_SIZE;
            if (IsValidBoardCell(cellGX, cellGY) && boardOccupied[cellGY][cellGX]) {
                // find the champion occupying that cell
                for (size_t i = 0; i < board.size(); ++i) {
                    if (board[i]->components.empty()) continue;
                    auto tc = dynamic_cast<TransformComponent*>(board[i]->components[0].get());
                    if (!tc) continue;
                    int gx = (int)(tc->position.x) / TILE_SIZE;
                    int gy = (int)(tc->position.y) / TILE_SIZE;
                    if (gx == cellGX && gy == cellGY) {
                        int refund = (int)ceilf(board[i]->cost * 0.5f);
                        shop.gold += refund;
                        ClearPlacementBonus(board[i]);
                        for (auto &it : board[i]->items) { Item copy = it; copy.LoadIconFallback(); droppedItems.push_back(copy); }
                        if (selectedChamp == board[i].get()) selectedChamp = nullptr;
                        boardOccupied[gy][gx] = false;
                        std::cout << "Sold " << board[i]->name << " from board (cell) for " << refund << " gold\n";
                        board.erase(board.begin() + i);
                        return;
                    }
                }
            }

        }
        if (draggingChamp && IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
            if (!draggingChamp->components.empty()) {
                auto tc = dynamic_cast<TransformComponent*>(draggingChamp->components[0].get());
                if (tc) {
                    // Snap to nearest grid cell center
                    int startX = (1580 - (GRID_WIDTH * TILE_SIZE)) / 2;
                    int startY = 190;
                    int localX = (int)mousePos.x - startX;
                    int localY = (int)mousePos.y - startY;
                    int gx = localX / TILE_SIZE;
                    int gy = localY / TILE_SIZE;
                    if (IsValidBoardCell(gx, gy)) {
                        Vector2 center = GetBoardCellCenter(gx, gy);
                        tc->position = center;
                    } else {
                        tc->position = mousePos;
                    }
                }
            }
        }

        if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON) && draggingChamp) {
            int startX = (1580 - (GRID_WIDTH * TILE_SIZE)) / 2;
            int startY = 190;

            int localX = mousePos.x - startX;
            int localY = mousePos.y - startY;

            int gx = localX / TILE_SIZE;
            int gy = localY / TILE_SIZE;

            if (IsValidBoardCell(gx, gy) && !boardOccupied[gy][gx] && !IsPathCell(gx, gy) && !IsObstacle(gx, gy)) {
                    if (draggingBenchIndex >= 0) {
                    boardOccupied[gy][gx] = true;
                    if (!draggingChamp->components.empty()) {
                        auto tc = dynamic_cast<TransformComponent*>(draggingChamp->components[0].get());
                        if (tc) {
                                // set local board coordinates
                                tc->position = { (float)(gx * TILE_SIZE + TILE_SIZE / 2), (float)(gy * TILE_SIZE + TILE_SIZE / 2) };
                        }
                    }
                    board.push_back(draggingChamp);
                    bench.erase(bench.begin() + draggingBenchIndex);
                    ApplyPlacementBonus(draggingChamp, gx, gy);
                        // After placing on board, try merge at the new star level
                        TryMergeByName(draggingChamp->name, draggingChamp->starLevel);
                }
            }

            draggingChamp = nullptr;
            draggingBenchIndex = -1;
        }

        // Hover: update selectedChamp when mouse is over a champion (board or bench)
        // Only update when not dragging anything so the panel stays stable
        if (!draggingChamp && !isDraggingItem) {
            Champion* hovered = nullptr;
            int bsX = (1580 - (GRID_WIDTH * TILE_SIZE)) / 2;
            int bsY = 190;
            for (auto &c : board) {
                if (c->components.empty()) continue;
                auto tc = dynamic_cast<TransformComponent*>(c->components[0].get()); if (!tc) continue;
                Vector2 rp = {(float)(bsX) + tc->position.x, (float)(bsY) + tc->position.y};
                if (CheckCollisionPointCircle(mousePos, rp, 40)) { hovered = c.get(); break; }
            }
            if (!hovered) {
                for (auto &b : bench) {
                    if (b->components.empty()) continue;
                    auto tc = dynamic_cast<TransformComponent*>(b->components[0].get()); if (!tc) continue;
                    if (CheckCollisionPointCircle(mousePos, tc->position, benchSlotSize * 0.5f)) { hovered = b.get(); break; }
                }
            }
            if (hovered) selectedChamp = hovered;
        }
    }

    // Helper: Check if champion is in "frontline zone" (adjacent to path)
    bool IsChampionInFrontlineZone(Champion* champ) {
        if (!champ || champ->components.empty()) return false;
        auto tc = dynamic_cast<TransformComponent*>(champ->components[0].get());
        if (!tc) return false;
        
        Vector2 champPos = tc->position;
        const float FRONTLINE_THRESHOLD = 120.0f; // pixels near the path are "frontline"
        
        // Check distance from champion to any path cell
        for (auto& pathCell : pathCells) {
            Vector2 pathCellCenter = GetBoardCellCenter((int)pathCell.x, (int)pathCell.y);
            if (Vector2Distance(champPos, pathCellCenter) < FRONTLINE_THRESHOLD) {
                return true;
            }
        }
        return false;
    }

    // Helper: Check for champions near creep (for aggro detection)
    // Use a scoring function that blends distance, HP%, and trait-based modifiers.
    Champion* FindNearestChampionToCreep(Creep* creep, float maxDist) {
        if (!creep) return nullptr;

        Champion* best = nullptr;
        float bestScore = -FLT_MAX;

        // Basic parameters for scoring
    const float distanceWeight = SCORING_DISTANCE_WEIGHT;
    const float hpPctWeight = SCORING_HP_PCT_WEIGHT;
    const float tankPenalty = SCORING_TANK_PENALTY;
    const float tankBonus = SCORING_TANK_BONUS;

        // Determine if this creep has a lowHP preference (assassin-like) by inspecting its name
        bool prefersLowHp = false;
        std::string lname = creep->name;
        if (lname.find("Bandit") != std::string::npos || lname.find("Phantom") != std::string::npos || lname.find("Goblin") != std::string::npos) prefersLowHp = true;

        for (auto& champPtr : board) {
            if (!champPtr || !champPtr->isAlive || champPtr->components.empty()) continue;
            auto tc = dynamic_cast<TransformComponent*>(champPtr->components[0].get());
            if (!tc) continue;
            float d = Vector2Distance(creep->position, tc->position);
            if (d > maxDist) continue;

            // distance score: smaller distance -> higher score
            float distScore = (maxDist - d) / maxDist; // normalized 0..1

            // hp% score: lower hp% yields higher score if creep prefers low hp, otherwise higher hp% may be prioritized
            float hpPct = (champPtr->stats.maxHp > 0) ? champPtr->stats.hp / champPtr->stats.maxHp : 1.0f;
            float hpScore = prefersLowHp ? (1.0f - hpPct) : hpPct; // 0..1

            // Trait modifiers
            float traitMod = 0.0f;
            for (auto t : champPtr->traits) {
                if (t == Trait::TANK) traitMod += tankPenalty; // generally avoid tanks
                if (t == Trait::WARRIOR || t == Trait::BRUISER) traitMod += SCORING_BRUISER_BONUS; // slight preference for bruisers
                if (t == Trait::MAGE) traitMod += SCORING_MAGE_PENALTY; // ranged casters slightly less priority for some melee creeps
            }

            // Compose final score
                float score = distanceWeight * distScore + hpPctWeight * hpScore + traitMod;

            // If creep is explicitly a heavy hitter (e.g., Brute, Troll, Dragon), favor tanks (override penalty)
            if (creep->name.find("Brute") != std::string::npos || creep->name.find("Dragon") != std::string::npos || creep->name.find("Golem") != std::string::npos) {
                // give tanks a positive bias for these large creeps
                if (std::find(champPtr->traits.begin(), champPtr->traits.end(), Trait::TANK) != champPtr->traits.end()) score += tankBonus;
            }

            if (score > bestScore) { bestScore = score; best = champPtr.get(); }
        }

        return best;
    }

    // Helper: Get a unique color for a champion's ultimate projectile
    Color GetChampionProjectileColor(const std::string &champName) {
        static std::unordered_map<std::string, Color> colorMap = {
            {"Ashe",      {100, 180, 255, 255}},  // Ice blue
            {"Caitlyn",   {150, 210, 130, 255}},  // Rifle green
            {"Jinx",      {255, 50,  50,  255}},   // Rocket red
            {"Vayne",     {200, 180, 255, 255}},   // Silver
            {"Ezreal",    {50,  200, 255, 255}},   // Arcane blue
            {"Draven",    {255, 200, 50,  255}},   // Spinning gold
            {"Garen",     {100, 200, 100, 255}},   // Demacian green
            {"Sett",      {255, 150, 50,  255}},   // Boss orange
            {"Zed",       {200, 50,  200, 255}},   // Shadow purple
            {"Yasuo",     {100, 200, 200, 255}},   // Wind teal
            {"Riven",     {50,  150, 50,  255}},   // Sword green
            {"Diana",     {150, 100, 255, 255}},   // Moonlight purple
            {"Lux",       {255, 255, 100, 255}},   // Laser gold
            {"Annie",     {255, 100, 0,   255}},   // Fire orange
            {"Sona",      {255, 100, 200, 255}},   // Ethereal pink
            {"Morgana",   {150, 50,  200, 255}},   // Dark purple
            {"Leona",     {255, 200, 50,  255}},   // Solar gold
            {"Thresh",    {50,  200, 50,  255}},   // Chain green
            {"Irelia",    {50,  150, 255, 255}},   // Blade blue
            {"Katarina",  {255, 50,  100, 255}},   // Dagger red
        };
        auto it = colorMap.find(champName);
        if (it != colorMap.end()) return it->second;
        return {255, 100, 100, 255}; // default reddish
    }

    void UpdateCombat(float dt) {
        // Spawn creeps
        spawnTimer += dt;

        if (creepsSpawned < creepsToSpawn && spawnTimer >= spawnInterval) {
            std::string creepName = CreepNameForWaveSlot(creepsSpawned);
            std::shared_ptr<Creep> creep = CreateCreepByName(creepName);

                // Apply per-wave scaling: increase hp and resist
            if (creep) {
                // Apply a base +20% buff to key stats (hp/ad/resists) so monsters are tougher overall
                const float baseBuff = DEFAULT_CREEP_BASE_BUFF;
                creep->stats.hp *= baseBuff;
                creep->stats.maxHp *= baseBuff;
                creep->stats.ad *= baseBuff;
                creep->stats.physicalResist *= baseBuff;
                creep->stats.magicResist *= baseBuff;

                // Per-round multiplicative scaling (hpPerWaveMultiplier controls per-round growth)
                float hpScale = powf(hpPerWaveMultiplier, (float)(waveNumber - 1));
                // apply an additional easy multiplier for wave 1
                if (waveNumber == 1) hpScale *= initialWaveHpMultiplier;
                creep->stats.hp *= hpScale;
                creep->stats.maxHp *= hpScale;
                // Also scale attack and resist along with HP growth
                creep->stats.ad *= hpScale;
                creep->stats.physicalResist *= hpScale;
                creep->stats.magicResist *= hpScale;
                // Keep legacy additive resist growth as well
                creep->stats.physicalResist += resistPerWaveAdd * (waveNumber - 1);
                creep->stats.magicResist += resistPerWaveAdd * (waveNumber - 1);
                ApplyCreepRole(creep, creepName, creepsSpawned);

                // Set waypoints based on path layout
                Rectangle boardOriginCell = GetBoardCellRect(0, 0);
                Vector2 boardOffset = {boardOriginCell.x, boardOriginCell.y};
                std::vector<Vector2> waypointCenters;
                for (auto &cell : pathCells) {
                    Vector2 p = GetBoardCellCenter((int)cell.x, (int)cell.y);
                    waypointCenters.push_back(Vector2Subtract(p, boardOffset));
                }
                creep->waypoints = waypointCenters;
                creep->position = waypointCenters.empty() ? Vector2{0, 0} : waypointCenters[0];
                creep->currentWaypoint = 1; // start moving toward the second point
                enemies.push_back(std::shared_ptr<Creep>(creep));
                creepsSpawned++;
                spawnTimer = 0.0f;   
            }
        }

        // Before updating creeps: validate aggro targets are still valid (avoid dangling pointers)
        for (auto &creep : enemies) {
            if (!creep) continue;
            if (creep->aggroTarget) {
                bool found = false;
                for (auto &ch : board) {
                    if (ch.get() == creep->aggroTarget) { found = true; break; }
                }
                // If aggro target isn't on the board or is dead, clear it to prevent locks
                if (!found) {
                    creep->ClearAggroTarget();
                } else {
                    // also clear if target marked dead
                    bool alive = false;
                    for (auto &ch : board) if (ch.get() == creep->aggroTarget && ch->isAlive) { alive = true; break; }
                    if (!alive) creep->ClearAggroTarget();
                }
            }
        }

            // Creep Aggro: detect nearby champions and attack them
        for (auto& creep : enemies) {
            if (!creep->isAlive) continue;
            // Dynamic scaling: make attack speed scale with round: base multiplier + per-round increment
            float roundAttackMultiplier = CREEP_ATTACK_MULTIPLIER_BASE + CREEP_ATTACK_MULTIPLIER_INC * (float)waveNumber;
            creep->aggroAttackSpeed = DEFAULT_CREEP_AGGRO_ATTACK_SPEED * roundAttackMultiplier; // base attacks/sec scaled
            // Damage also scales modestly per round to keep pace
            creep->aggroDamage = (int)((5 + 2 * waveNumber) * (1.0f + 0.1f * (waveNumber - 1)));
            // If no aggro target, find nearest champion
            if (!creep->aggroTarget) {
                Champion* nearest = FindNearestChampionToCreep(creep.get(), creep->aggroDetectionRadius);
                if (nearest) {
                    creep->SetAggroTarget(nearest);
                }
            }
            // If has aggro target, fire projectiles at it
            if (creep->aggroTarget) {
                auto creepProj = creep->Attack(dt);
                for (auto &p : creepProj) {
                    p->hitsChampions = true;
                    p->projectileColor = {200, 50, 50, 255}; // dark red for enemy projectiles
                    projectiles.push_back(std::move(p));
                }
            }
        }

        // Update creeps
        for (auto& e : enemies) {
            e->Update(dt);
        }

        // Creep Proximity Damage: when a creep walks close to a champion,
        // it deals 25% of the champion's max HP as one-time damage, then keeps moving
        for (auto& creep : enemies) {
            if (!creep->isAlive) continue;
            
            for (auto& champ : board) {
                if (!champ || !champ->isAlive) continue;
                if (champ->components.empty()) continue;
                auto tc = dynamic_cast<TransformComponent*>(champ->components[0].get());
                if (!tc) continue;
                
                float dist = Vector2Distance(creep->position, tc->position);
                // Use aggroDetectionRadius as the proximity threshold (150 pixels)
                if (dist <= creep->aggroDetectionRadius) {
                    // Only hit each champion once per combat encounter
                    if (!champ->hitByCreep) {
                        champ->hitByCreep = true;
                        
                        // Base damage on champion's AD, capped at 25% max HP or 10x AD (whichever is smaller)
                        float damage = champ->stats.ad;
                        float maxHpCap = champ->stats.maxHp * 0.25f;
                        float adCap = champ->stats.ad * 10.0f;
                        damage = fminf(damage, fminf(maxHpCap, adCap));
                        float before = champ->stats.hp;
                        champ->stats.hp -= damage;
                        int delta = (int)fmaxf(0.0f, before - champ->stats.hp);
                        if (delta > 0) {
                                            damagePopups.emplace_back(tc->position, delta, false);
                                            champ->hitFlashTimer = 0.16f;
                                            StartScreenShake(4.0f, 0.18f);
                                            // spawn a blood effect at champion position
                                            BloodEffect be; be.pos = tc->position; be.life = 0.0f; be.duration = 0.6f; be.radius = fminf(18.0f, 4.0f + (float)delta * 0.5f);
                                            bloodEffects.push_back(be);
                        }
                        if (champ->stats.hp <= 0) {
                            champ->isAlive = false;
                        }
                    }
                    break; // one hit per creep per frame
                }
            }
        }

        // Attack logic (collect projectiles from attacks/ultimates)
        // Passive HP regeneration for champions on board
        for (auto &champ : board) {
            if (!champ || !champ->isAlive) continue;
            if (champ->components.empty()) continue;
            auto tc = dynamic_cast<TransformComponent*>(champ->components[0].get());
            if (!tc) continue;
            float regenPerSec = 1.0f; // base regen
            if (std::find(champ->traits.begin(), champ->traits.end(), Trait::TANK) != champ->traits.end()) regenPerSec += 2.0f;
            if (std::find(champ->traits.begin(), champ->traits.end(), Trait::BRUISER) != champ->traits.end()) regenPerSec += 1.0f;
            float beforeHp = champ->stats.hp;
            champ->stats.hp = std::min(champ->stats.hp + regenPerSec * dt, champ->stats.maxHp);
            int healed = (int)fmaxf(0.0f, champ->stats.hp - beforeHp);
            if (healed > 0) {
                damagePopups.emplace_back(tc->position, healed, true); // show green popup for heal
            }
        }
        for (auto& champ : board) {
            auto newFromAttack = champ->Attack(dt, enemies); // may return projectiles
            // initialize projectile spawn positions & velocities based on champion and targets
            for (auto &p : newFromAttack) {
                // set spawn position to champion transform position
                if (!p->isSlash && !champ->components.empty()) {
                    auto tc = dynamic_cast<TransformComponent*>(champ->components[0].get());
                    if (tc) p->position = tc->position;
                }
                // aim towards nearest creep if any; also set projectile rotation so slash sprites face target
                if (!p->isSlash && p->areaRadius <= 0.0f && !enemies.empty()) {
                    // find nearest creep
                    float bestD = FLT_MAX; std::shared_ptr<Creep> best = nullptr;
                    for (auto &e : enemies) if (e->isAlive) {
                        float d = Vector2Distance(e->position, p->position);
                        if (d < bestD) { bestD = d; best = e; }
                    }
                    if (best) {
                        Vector2 dir = Vector2Normalize(Vector2Subtract(best->position, p->position));
                        p->velocity = Vector2Scale(dir, 600.0f);
                        // set visual rotation toward target
                        p->rotation = atan2f(dir.y, dir.x);
                    }
                }
                p->projectileColor = GetChampionProjectileColor(champ->name);
                projectiles.push_back(std::move(p));
            }

            // If champion reached max mana, allow both legacy CastUltimate (immediate effects)
            // and the newer CastUltimateProjectiles() which spawn visible projectiles.
            if (champ->stats.mana >= champ->stats.maxMana) {
                // Use the projectile-based ultimate API only
                auto ultProj = champ->CastUltimateProjectiles();
                for (auto &p : ultProj) {
                    // only set spawn position to champion if projectile didn't specify its own center
                    if (!champ->components.empty()) {
                        auto tc = dynamic_cast<TransformComponent*>(champ->components[0].get());
                        if (tc && (p->position.x == 0.0f && p->position.y == 0.0f)) p->position = tc->position;
                    }
                    // Set champion-unique color on the ultimate projectile
                    p->projectileColor = GetChampionProjectileColor(champ->name);
                    p->isUltimate = true;
                    p->visualScale = 1.35f;
                    // behavior by AoE or single-target: if velocity is zero and areaRadius == 0 then aim at strongest creep
                    if (p->velocity.x == 0 && p->velocity.y == 0) {
                        if (!enemies.empty()) {
                            std::shared_ptr<Creep> strongest = nullptr; float maxHp = -1.0f;
                            for (auto &e : enemies) if (e->isAlive) {
                                if (e->stats.hp > maxHp) { maxHp = e->stats.hp; strongest = e; }
                            }
                            if (strongest && p->areaRadius == 0.0f) {
                                Vector2 dir = Vector2Normalize(Vector2Subtract(strongest->position, p->position));
                                p->velocity = Vector2Scale(dir, 700.0f);
                                p->rotation = atan2f(dir.y, dir.x);
                            }
                        }
                        // AoE projectiles keep zero velocity so the game applies AoE while lifetime expires
                    }
                        if (p->areaRadius > 0.0f) {
                            p->lifetime = 0.45f; // give brief lifetime for AoE blast visual
                            p->maxLifetime = p->lifetime;
                        }
                        projectiles.push_back(std::move(p));
                }
            }
        }

        // Update projectiles
        for (auto &p : projectiles) p->Update(dt);

    // Update merge effects
    for (auto &me : mergeEffects) me.life += dt;
    // remove finished effects
    mergeEffects.erase(std::remove_if(mergeEffects.begin(), mergeEffects.end(), [](const MergeEffect &m){ return m.life >= m.duration; }), mergeEffects.end());

    // Update damage popups
    for (auto &dp : damagePopups) dp.life += dt;
    damagePopups.erase(std::remove_if(damagePopups.begin(), damagePopups.end(), [](const DamagePopup &d){ return d.life >= d.duration; }), damagePopups.end());

    // Update blood effects
    for (auto &b : bloodEffects) b.life += dt;
    bloodEffects.erase(std::remove_if(bloodEffects.begin(), bloodEffects.end(), [](const BloodEffect &b){ return b.life >= b.duration; }), bloodEffects.end());

    for (auto &d : deathEffects) d.life += dt;
    deathEffects.erase(std::remove_if(deathEffects.begin(), deathEffects.end(), [](const DeathEffect &d){ return d.life >= d.duration; }), deathEffects.end());

    for (auto &fx : impactEffects) fx.life += dt;
    impactEffects.erase(std::remove_if(impactEffects.begin(), impactEffects.end(), [](const ImpactEffect &fx){ return fx.life >= fx.duration; }), impactEffects.end());

    for (auto &champ : board) {
        if (champ) champ->hitFlashTimer = fmaxf(0.0f, champ->hitFlashTimer - dt);
    }
    if (screenShakeTimer > 0.0f) {
        screenShakeTimer = fmaxf(0.0f, screenShakeTimer - dt);
        if (screenShakeTimer <= 0.0f) screenShakeMagnitude = 0.0f;
    }

        // Resolve projectile collisions and AoE
        std::vector<int> projToRemove;
        for (size_t pi = 0; pi < projectiles.size(); ++pi) {
            auto &p = projectiles[pi];
            
            // === HANDLE CREEP PROJECTILES THAT HIT CHAMPIONS ===
            if (p->hitsChampions) {
                if (p->lifetime <= 0.0f) {
                    projToRemove.push_back((int)pi);
                    continue;
                }
                for (auto &champ : board) {
                    if (!champ || !champ->isAlive || champ->components.empty()) continue;
                    auto tc = dynamic_cast<TransformComponent*>(champ->components[0].get());
                    if (!tc) continue;
                    Vector2 champRenderPos = tc->position; // local coords
                    float d = Vector2Distance(champRenderPos, p->position);
                    if (d <= p->radius + 12.0f) {
                        float before = champ->stats.hp;
                        // scale damage based on champion traits
                        float multiplier = 1.0f;
                        if (std::find(champ->traits.begin(), champ->traits.end(), Trait::TANK) != champ->traits.end()) multiplier = 1.8f;
                        else if (std::find(champ->traits.begin(), champ->traits.end(), Trait::BRUISER) != champ->traits.end() || std::find(champ->traits.begin(), champ->traits.end(), Trait::WARRIOR) != champ->traits.end()) multiplier = 1.5f;
                        int applied = (int)ceilf((float)p->damage * multiplier);
                        champ->stats.hp -= applied;
                        int delta = (int)fmaxf(0.0f, before - champ->stats.hp);
                        if (delta > 0) {
                            damagePopups.emplace_back(champRenderPos, delta, false);
                            champ->hitFlashTimer = 0.16f;
                            StartScreenShake(3.0f, 0.16f);
                            BloodEffect be; be.pos = champRenderPos; be.life = 0.0f; be.duration = 0.5f; be.radius = fminf(16.0f, 4.0f + (float)delta * 0.4f);
                            bloodEffects.push_back(be);
                        }
                        if (champ->stats.hp <= 0) champ->isAlive = false;
                        projToRemove.push_back((int)pi);
                        break;
                    }
                }
                continue; // skip enemy collision for creep projectiles
            }

            // check lifetime expiry (champion projectiles hitting creeps)
            if (p->lifetime <= 0.0f) {
                // if this was a heal AoE, apply heals to champions on board
                if (p->isHeal) {
                    for (auto &chptr : board) {
                        if (!chptr || !chptr->isAlive || chptr->components.empty()) continue;
                        auto tc = dynamic_cast<TransformComponent*>(chptr->components[0].get()); if (!tc) continue;
                        float d = Vector2Distance(tc->position, p->position);
                        if (d <= p->areaRadius) {
                            int before = (int)chptr->stats.hp;
                            chptr->stats.hp = std::min(chptr->stats.hp + p->healAmount, chptr->stats.maxHp);
                            int delta = (int)fmaxf(0.0f, chptr->stats.hp - before);
                            if (delta > 0) damagePopups.emplace_back(tc->position, delta, true, true);
                        }
                    }
                } else {
                    // apply AoE damage if any
                    if (p->areaRadius > 0.0f) {
                        for (auto &e : enemies) {
                            Vector2 epos = e->position;
                            if (Vector2Distance(epos, p->position) <= p->areaRadius) {
                                int delta = DealDamageToCreep(e, p->damage);
                                // spawn a damage popup at the world position using effective delta
                                if (delta > 0) {
                                    damagePopups.emplace_back(epos, delta, p->isMagicDamage);
                                    AddImpactEffect(epos, p->projectileColor, p->isUltimate ? p->areaRadius : 18.0f, p->isSlash);
                                    BloodEffect be; be.pos = epos; be.life = 0.0f; be.duration = 0.4f; be.radius = fminf(12.0f, 3.0f + (float)delta * 0.3f);
                                    bloodEffects.push_back(be);
                                }
                                if (p->applyFreeze) {
                                    e->statusEffects.push_back({StatusEffectType::Stun, p->freezeDuration, 1.0f});
                                }
                                if (e->stats.hp <= 0) e->isAlive = false;
                            }
                        }
                    }
                }
                projToRemove.push_back((int)pi);
                continue;
            }

            // check collision with creeps (point vs circle)
            for (auto &e : enemies) {
                if (!e->isAlive) continue;
                float d = Vector2Distance(e->position, p->position);
                if (d <= p->radius + 12.0f) { // collision threshold (creep radius ~12)
                    // apply damage to target
                    if (p->areaRadius > 0.0f) {
                        for (auto &e2 : enemies) {
                            if (Vector2Distance(e2->position, p->position) <= p->areaRadius) {
                                int delta = DealDamageToCreep(e2, p->damage);
                                if (delta > 0) {
                                    damagePopups.emplace_back(e2->position, delta, p->isMagicDamage);
                                    AddImpactEffect(e2->position, p->projectileColor, p->isUltimate ? p->areaRadius : 18.0f, p->isSlash);
                                }
                                if (p->applyFreeze) e2->statusEffects.push_back({StatusEffectType::Stun, p->freezeDuration, 1.0f});
                                if (e2->stats.hp <= 0) e2->isAlive = false;
                            }
                        }
                    } else {
                        int delta = DealDamageToCreep(e, p->damage);
                            if (delta > 0) {
                                damagePopups.emplace_back(e->position, delta, p->isMagicDamage);
                                AddImpactEffect(e->position, p->projectileColor, 18.0f, p->isSlash);
                                BloodEffect be; be.pos = e->position; be.life = 0.0f; be.duration = 0.4f; be.radius = fminf(12.0f, 3.0f + (float)delta * 0.3f);
                                bloodEffects.push_back(be);
                            }
                        if (p->applyFreeze) e->statusEffects.push_back({StatusEffectType::Stun, p->freezeDuration, 1.0f});
                        if (e->stats.hp <= 0) e->isAlive = false;
                    }
                    projToRemove.push_back((int)pi);
                    break;
                }
            }
        }
        // remove projectiles (from highest index to lowest)
        if (!projToRemove.empty()) {
            std::sort(projToRemove.rbegin(), projToRemove.rend());
            for (int idx : projToRemove) projectiles.erase(projectiles.begin() + idx);
        }

        // Remove dead or finished creeps
        std::vector<std::shared_ptr<Creep>> toRemove;
        std::vector<std::shared_ptr<Creep>> splitParents;
        for (auto& e : enemies) {
            if (e->currentWaypoint >= (int)e->waypoints.size() || e->stats.hp <= 0 || e->isAlive == false) {
                if (e->stats.hp <= 0 || e->isAlive == false) {
                    if (!e->removalProcessed) {
                        e->removalProcessed = true;
                        AddDeathEffect(e);
                        if (e->role == "Splitter") splitParents.push_back(e);
                        if (e->type == CreepType::BOSS || e->name == "Boss") StartScreenShake(8.0f, 0.35f);
                        // Award only 80% of the base gold reward when killing creeps (reduced by 20%)
                        int award = (int)floorf((float)e->goldReward * 0.8f);
                        if (award <= 0) award = 0;
                        shop.gold += award;
                        // Item drop roll: pick an item from global pool randomly and roll chance
                        if (!globalItemPool.empty()) {
                            // Choose a random item candidate
                            int idx = rand() % globalItemPool.size();
                            Item candidate = globalItemPool[idx];
                            float roll = (float)rand() / (float)RAND_MAX;
                            float chance = (e->type == CreepType::BOSS) ? ITEM_DROP_CHANCE_BOSS : (ITEM_DROP_CHANCE_NORMAL_MIN + ((float)rand()/(float)RAND_MAX) * (ITEM_DROP_CHANCE_NORMAL_MAX - ITEM_DROP_CHANCE_NORMAL_MIN));
                            if (roll <= chance) {
                                // spawn item into droppedItems
                                candidate.LoadIconFallback();
                                droppedItems.push_back(candidate);
                            }
                        }
                    }
                } else {
                    playerHP -= e->damageToPlayer;
                    StartScreenShake(6.0f, 0.25f);
                }
                toRemove.push_back(e);
            }
        }
        for (auto &sp : splitParents) SpawnSplitterChildren(sp);
        for (auto& r : toRemove) {
            auto it = std::find(enemies.begin(), enemies.end(), r);
            if (it != enemies.end()) enemies.erase(it);
        }

        // Check end combat
        if (enemies.empty() && creepsSpawned >= creepsToSpawn) {
            EndCombatRound();
        }
    }

    // Draw champion info panel on the left side (between bench and shop)
    void DrawChampionInfoPanel() {
        const int px = 10;
        const int py = 160;
        const int pw = 260;
        const int ph = 420;

        // Background
        DrawRectangle(px, py, pw, ph, Fade(BLACK, 0.82f));
        DrawRectangleLinesEx({(float)px, (float)py, (float)pw, (float)ph}, 2, Fade(GOLD, 0.7f));

        if (!selectedChamp) {
            DrawText("Select a champion", px + 10, py + 20, 14, Fade(LIGHTGRAY, 0.6f));
            DrawText("to view details", px + 10, py + 38, 14, Fade(LIGHTGRAY, 0.6f));
            return;
        }

        Champion* c = selectedChamp;
        int y = py + 8;

        // Header: name + star
        std::string header = c->championName;
        for (int s = 0; s < c->starLevel; ++s) header += "*";
        DrawText(header.c_str(), px + 8, y, 18, GOLD);
        y += 24;

        // Cost badge
        Color costCol = (c->cost == 1) ? GRAY : (c->cost == 2) ? GREEN : (c->cost == 3) ? BLUE : (c->cost == 4) ? PURPLE : GOLD;
        DrawText(TextFormat("%ig  %s", c->cost, c->isMelee ? "Melee" : "Ranged"), px + 8, y, 13, costCol);
        y += 18;

        // Traits
        std::string traitStr;
        for (auto t : c->traits) {
            switch(t) {
                case Trait::IONIA: traitStr += "Ionia "; break;
                case Trait::WARRIOR: traitStr += "Warrior "; break;
                case Trait::MAGE: traitStr += "Mage "; break;
                case Trait::RANGER: traitStr += "Ranger "; break;
                case Trait::TANK: traitStr += "Tank "; break;
                case Trait::ASSASSIN: traitStr += "Assassin "; break;
                case Trait::BRUISER: traitStr += "Bruiser "; break;
                case Trait::SORCERER: traitStr += "Sorcerer "; break;
                case Trait::DIVINE: traitStr += "Divine "; break;
                case Trait::DARKSTAR: traitStr += "Darkstar "; break;
                default: traitStr += "? "; break;
            }
        }
        if (!traitStr.empty()) { DrawText(traitStr.c_str(), px + 8, y, 12, SKYBLUE); y += 16; }

        // Divider
        DrawLine(px + 4, y + 2, px + pw - 4, y + 2, Fade(LIGHTGRAY, 0.3f));
        y += 8;

        // Stats
        auto statLine = [&](const char* label, const char* val, Color col) {
            DrawText(label, px + 8, y, 13, Fade(LIGHTGRAY, 0.8f));
            DrawText(val, px + 120, y, 13, col);
            y += 17;
        };

        statLine("HP",           TextFormat("%.0f / %.0f", c->stats.hp, c->stats.maxHp),  GREEN);
        statLine("AD",           TextFormat("%.1f", c->stats.ad),                          ORANGE);
        statLine("AP",           TextFormat("%.1f", c->stats.magicPower),                  SKYBLUE);
        statLine("Atk Speed",    TextFormat("%.2f /s", c->stats.attackSpeed),              YELLOW);
        statLine("Range",        TextFormat("%.1f tiles", c->stats.range),                 WHITE);
        statLine("Phys Armor",   TextFormat("%.0f", c->stats.physicalResist),              Fade(ORANGE, 0.8f));
        statLine("Magic Resist", TextFormat("%.0f", c->stats.magicResist),                 Fade(SKYBLUE, 0.8f));
        statLine("Mana",         TextFormat("%d / %d", c->stats.mana, c->stats.maxMana),   BLUE);
        if (c->placementBonusApplied) {
            DrawText("Placement", px + 8, y, 13, GOLD);
            DrawText(c->placementBonusLabel.c_str(), px + 82, y, 10, GOLD);
            y += 17;
        }

        // HP bar
        float hpFrac = (c->stats.maxHp > 0) ? (c->stats.hp / c->stats.maxHp) : 0.0f;
        Color hpCol = (hpFrac > 0.5f) ? GREEN : (hpFrac > 0.2f ? YELLOW : RED);
        DrawRectangle(px + 8, y, pw - 16, 8, Fade(DARKGRAY, 0.8f));
        DrawRectangle(px + 8, y, (int)((pw - 16) * hpFrac), 8, hpCol);
        y += 14;

        // Divider
        DrawLine(px + 4, y + 2, px + pw - 4, y + 2, Fade(LIGHTGRAY, 0.3f));
        y += 8;

        // Equipped items section
        DrawText("Items (click to unequip):", px + 8, y, 12, GOLD);
        y += 16;

        int slotSize = 52;
        int slotPad = 6;
        int maxItems = MAX_ITEMS_PER_CHAMPION;
        for (int si = 0; si < maxItems; ++si) {
            int sx = px + 10 + si * (slotSize + slotPad);
            int sy = y;
            bool hasItem = si < (int)c->items.size();
            // Slot background
            DrawRectangle(sx, sy, slotSize, slotSize, Fade(DARKGRAY, 0.9f));
            if (hasItem) {
                // Highlight slot on hover
                Vector2 mp = GetMousePosition();
                bool hovered = (mp.x >= sx && mp.x <= sx + slotSize && mp.y >= sy && mp.y <= sy + slotSize);
                DrawRectangleLinesEx({(float)sx, (float)sy, (float)slotSize, (float)slotSize}, hovered ? 3 : 2, hovered ? RED : PURPLE);
                // Draw item icon
                Item &it = c->items[si];
                if (it.icon.id == 0) it.LoadIconFallback();
                Rectangle src = {0, 0, (float)it.icon.width, (float)it.icon.height};
                Rectangle dst = {(float)sx + 2, (float)sy + 2, (float)(slotSize - 4), (float)(slotSize - 4)};
                DrawTexturePro(it.icon, src, dst, {0, 0}, 0.0f, WHITE);
                // Name below
                DrawText(it.name.c_str(), sx, sy + slotSize + 2, 9, WHITE);
            } else {
                DrawRectangleLinesEx({(float)sx, (float)sy, (float)slotSize, (float)slotSize}, 1, Fade(GRAY, 0.4f));
                DrawText("+", sx + slotSize/2 - 5, sy + slotSize/2 - 8, 18, Fade(GRAY, 0.3f));
            }
        }
    }

    //Vẽ shop UI
    void DrawShopUI() {
        // Vẽ nền Shop
        DrawRectangle(0, shopStartY, 1580, 120, GRAY);
        DrawRectangleLinesEx({0, (float)shopStartY, 1580, 120}, 2, DARKGRAY);
        DrawText("SHOP", 20, shopStartY + 10, 24, WHITE);

        // Vẽ các ô tướng trong shop
        for (size_t i = 0; i < currentShop.size(); i++) {
            Rectangle itemRect = {(float)(shopStartX + i * shopItemSpacing), (float)(shopStartY + 10), (float)shopItemSize, 120.0f};
            std::string completion = ShopTraitCompletion(currentShop[i].champion);
            DrawRectangleRec(itemRect, DARKGRAY); // Nền ô tướng
            if (!completion.empty()) {
                float pulse = 0.55f + 0.45f * sinf((float)GetTime() * 6.0f);
                DrawRectangleRec(itemRect, Fade(GOLD, 0.10f + pulse * 0.12f));
                DrawRectangleLinesEx({itemRect.x - 3, itemRect.y - 3, itemRect.width + 6, itemRect.height + 6}, 4, GOLD);
            }
            DrawRectangleLinesEx(itemRect, 3, completion.empty() ? LIGHTGRAY : GOLD);

            // Vẽ icon tướng từ Champion object (nếu đã load texture)
            if (currentShop[i].champion) {
                if (currentShop[i].champion->icon.id == 0 && !currentShop[i].champion->iconPath.empty()) {
                    currentShop[i].champion->LoadIcon();
                }

                if (currentShop[i].champion->icon.id != 0) {
                    float maxW = 120.0f;
                    float maxH = 120.0f;
                    float iw = (float)currentShop[i].champion->icon.width;
                    float ih = (float)currentShop[i].champion->icon.height;
                    float scale = fminf(maxW / iw, maxH / ih);
                    if (scale > 1.0f) scale = 1.0f;

                    float dw = iw * scale;
                    float dh = ih * scale;
                    float dx = itemRect.x + (itemRect.width - dw) / 2.0f;
                    float dy = itemRect.y + (itemRect.height - dh) / 2.0f;

                    Rectangle src = {0, 0, iw, ih};
                    Rectangle dst = {dx, dy, dw, dh};
                    DrawTexturePro(currentShop[i].champion->icon, src, dst, {0, 0}, 0.0f, WHITE);
                } else {
                    DrawRectangleRec({itemRect.x + 10, itemRect.y + 10, itemRect.width - 20, itemRect.height - 20}, DARKGRAY);
                    DrawText("No Icon", itemRect.x + 10, itemRect.y + itemRect.height / 2 - 10, 14, WHITE);
                }
            }
            // Draw gold cost badge on shop item
            std::string costText = TextFormat("%ig", currentShop[i].cost);
            Color costColor = (currentShop[i].cost == 1) ? GRAY : 
                              (currentShop[i].cost == 2) ? GREEN : 
                              (currentShop[i].cost == 3) ? BLUE : 
                              (currentShop[i].cost == 4) ? PURPLE : GOLD;
            DrawRectangle(itemRect.x + 5, itemRect.y + 5, 35, 25, Fade(BLACK, 0.7f));
            DrawText(costText.c_str(), itemRect.x + 8, itemRect.y + 8, 16, costColor);
            DrawText(currentShop[i].name.c_str(), itemRect.x, itemRect.y + itemRect.height - 18, 14, WHITE);
            if (!completion.empty()) {
                DrawRectangle(itemRect.x + 4, itemRect.y + itemRect.height - 38, itemRect.width - 8, 17, Fade(BLACK, 0.75f));
                DrawText(completion.c_str(), itemRect.x + 8, itemRect.y + itemRect.height - 35, 11, GOLD);
            }
        }

        // Vẽ nút Reroll
        Rectangle rerollBtn = {1000.0f, (float)shopStartY + 20.0f, 120.0f, 40.0f};
        if (shop.gold >= 2) {
            DrawRectangleRec(rerollBtn, GOLD);
            DrawText("Reroll (2g)", 1010, shopStartY + 30, 15, BLACK);
        } else {
            DrawRectangleRec(rerollBtn, Fade(DARKGRAY, 0.8f));
            DrawText("Reroll (2g)", 1010, shopStartY + 30, 15, GRAY);
        }

        // Vẽ nút Mua XP
        Rectangle xpBtn = {1130.0f, (float)shopStartY + 20.0f, 120.0f, 40.0f};
        DrawRectangleRec(xpBtn, LIME);
        DrawText("Buy XP (4g)", 1140, shopStartY + 30, 15, BLACK);

        // Vẽ nút Ready
        if (phase == GamePhase::PREPARATION_PHASE) {
            Rectangle readyBtn = {1000.0f, (float)shopStartY + 70.0f, 200.0f, 40.0f};
            DrawRectangleRec(readyBtn, GREEN);
            DrawText("Ready", 1070, shopStartY + 80, 20, BLACK);

            DrawText("NEXT", 1220, shopStartY + 70, 12, WHITE);
            int previewCount = std::min(5, creepsToSpawn);
            for (int i = 0; i < previewCount; ++i) {
                std::string creepName = CreepNameForWaveSlot(i);
                Texture2D icon = GetCreepIcon(creepName);
                int x = 1220 + i * 42;
                int y = shopStartY + 88;
                DrawCircle(x + 15, y + 15, 17, Fade(BLACK, 0.35f));
                if (icon.id != 0) {
                    Rectangle src = {0, 0, (float)icon.width, (float)icon.height};
                    Rectangle dst = {(float)x, (float)y, 30.0f, 30.0f};
                    DrawTexturePro(icon, src, dst, {0, 0}, 0.0f, WHITE);
                } else {
                    DrawCircle(x + 15, y + 15, 14, RED);
                }
                if (creepName == "Boss") DrawText("!", x + 23, y - 2, 14, GOLD);
            }
        }
        
        // Giá vàng/HP/Level được vẽ ở góc phải màn hình trong Draw() để tránh overlap
    }
    void DrawBench() {
        // Vẽ nền cho khu vực Bench (ngay trên Shop)
        DrawRectangle(60, benchStartY - 10, 1160, benchSlotSize + 40, Fade(BLACK, 0.4f));
        DrawText("BENCH", 30, benchStartY + 10, 24, WHITE);

        // Vẽ 9 ô Bench
        for (int i = 0; i < MAX_BENCH_SIZE; i++) {
            Rectangle slotRect = {(float)(benchStartX + i * benchSlotSpacing), (float)benchStartY, (float)benchSlotSize, (float)benchSlotSize};
            DrawRectangleRec(slotRect, BLACK);
            DrawRectangleLinesEx(slotRect, 3, DARKGRAY);
        }

        // Vẽ tướng đang nằm trong Bench
        for (size_t i = 0; i < bench.size(); i++) {
            if (bench[i]->components.empty()) continue;
            auto tc = dynamic_cast<TransformComponent*>(bench[i]->components[0].get());
            if (!tc) continue;

            if (bench[i] != draggingChamp) {
                tc->position = {(float)(benchStartX + i * benchSlotSpacing + benchSlotSize / 2), (float)(benchStartY + benchSlotSize / 2)};
            }

            if (bench[i]->starLevel >= 2) {
                Color aura = (bench[i]->starLevel >= 3) ? GOLD : LIGHTGRAY;
                DrawCircleV(tc->position, 50.0f, Fade(aura, bench[i]->starLevel >= 3 ? 0.20f : 0.13f));
                DrawCircleLines((int)tc->position.x, (int)tc->position.y, 50.0f, Fade(aura, 0.7f));
            }
            if (bench[i]->icon.id != 0) {
                float maxW = 100.0f;
                float maxH = 100.0f;
                float iw = (float)bench[i]->icon.width;
                float ih = (float)bench[i]->icon.height;
                float scale = fminf(maxW / iw, maxH / ih);
                if (scale > 1.0f) scale = 1.0f;

                float dw = iw * scale;
                float dh = ih * scale;
                float dx = tc->position.x - dw / 2.0f;
                float dy = tc->position.y - dh / 2.0f;

                Rectangle src = {0, 0, iw, ih};
                Rectangle dst = {dx, dy, dw, dh};
                Color tint = (bench[i]->starLevel >= 3) ? Color{255, 230, 130, 255} : (bench[i]->starLevel == 2 ? Color{210, 225, 235, 255} : WHITE);
                DrawTexturePro(bench[i]->icon, src, dst, {0, 0}, 0.0f, tint);
            } else {
                DrawCircleV(tc->position, 28, GREEN);
            }
            for (int s = 0; s < bench[i]->starLevel; ++s) {
                float sx = tc->position.x - (bench[i]->starLevel * 8) + s * 16;
                DrawText("*", (int)sx, (int)(tc->position.y - 48), 18, bench[i]->starLevel == 2 ? LIGHTGRAY : GOLD);
            }
            DrawText(bench[i]->name.c_str(), tc->position.x - 25, tc->position.y + 55, 14, WHITE);
        }
    }

    // Draw active trait synergies panel between board and bench
    void DrawSynergyUI() {
        // Count traits only on board (fighting champions), not bench
        std::map<Trait, int> counts;
        for (auto &c : board) {
            for (auto t : c->traits) counts[t]++;
        }
        if (counts.empty()) return;

        // Define trait display info
        struct TraitInfo {
            std::string displayName;
            std::string thresholds;
            std::string bonus;
            Color color;
        };
        std::map<Trait, TraitInfo> traitInfo = {
            {Trait::IONIA,      {"IONIA",     "3/5",  "+50% AD/AP",       {200, 100, 255, 255}}},
            {Trait::WARRIOR,    {"WARRIOR",   "3/5",  "+40% AD",          {255, 100, 50,  255}}},
            {Trait::MAGE,       {"MAGE",      "3/5",  "+50% AP",          {50,  150, 255, 255}}},
            {Trait::RANGER,     {"RANGER",    "2/4",  "+30% AS",          {50,  255, 100, 255}}},
            {Trait::TANK,       {"TANK",      "2/4",  "+30% HP",          {100, 200, 100, 255}}},
            {Trait::ASSASSIN,   {"ASSASSIN",  "2/4",  "+40% AD",          {200, 50,  200, 255}}},
            {Trait::BRUISER,    {"BRUISER",   "2/4",  "+600 HP",          {150, 100, 50,  255}}},
            {Trait::SORCERER,   {"SORCERER",  "2/4",  "+50% AP",          {100, 50,  200, 255}}},
            {Trait::DIVINE,     {"DIVINE",    "2/4",  "+20% all stats",   {255, 215, 0,   255}}},
            {Trait::DARKSTAR,   {"DARKSTAR",  "2/4",  "+30% AD/AP",       {50,  50,  150, 255}}},
            {Trait::SHADOW,     {"SHADOW",    "2/4",  "+DMG",             {100, 0,   100, 255}}},
            {Trait::FORTUNE,    {"FORTUNE",   "3",    "+gold",            {255, 200, 50,  255}}},
            {Trait::INVOKER,    {"INVOKER",   "2/4",  "+mana",            {180, 180, 255, 255}}},
            {Trait::SHAPESHIFTER,{"SHIFTER",  "2/4",  "+HP",              {50,  200, 100, 255}}},
            {Trait::MYSTIC,     {"MYSTIC",    "2/4",  "+MR",              {50,  100, 200, 255}}},
            {Trait::BEAST,      {"BEAST",     "2/4",  "+DMG",             {150, 100, 50,  255}}},
            {Trait::DRAGON,     {"DRAGON",    "2/4",  "+HP",              {200, 50,  50,  255}}},
            {Trait::FAE,        {"FAE",       "2/4",  "+AP",              {255, 150, 200, 255}}},
            {Trait::REBEL,      {"REBEL",     "2/4",  "+AD",              {200, 50,  50,  255}}},
            {Trait::TECH,       {"TECH",      "2/4",  "+DMG",             {100, 200, 200, 255}}},
        };

        // Position on the right side column, below stats
        int panelX = 1290;
        int panelY = 110;  // below the stats text
        int panelW = 120;
        int yOffset = 0;
        int lineCount = 0;
        for (auto &pair : counts) {
            auto it = traitInfo.find(pair.first);
            if (it != traitInfo.end()) lineCount++;
        }

        DrawRectangle(panelX - 5, panelY - 5, panelW, lineCount * 20 + 25, Fade(BLACK, 0.6f));
        DrawText("TRAITS", panelX, panelY, 13, GOLD);
        yOffset += 18;

        for (auto &pair : counts) {
            Trait t = pair.first;
            int cnt = pair.second;
            auto it = traitInfo.find(t);
            if (it == traitInfo.end()) continue;
            
            // Check if threshold met for first tier
            std::string thresholdStr = it->second.thresholds;
            int firstThreshold = thresholdStr[0] - '0';
            bool active = (cnt >= firstThreshold);
            
            Color textColor = active ? it->second.color : Fade(GRAY, 0.4f);
            std::string label = it->second.displayName + " " + std::to_string(cnt) + "/" + thresholdStr;
            DrawText(label.c_str(), panelX, panelY + yOffset, 11, textColor);
            yOffset += 16;
        }
    }

    void Draw() {
        // Validate selectedChamp — clear if the champion no longer exists on board or bench
        if (selectedChamp) {
            bool found = false;
            for (auto &c : board)  if (c.get() == selectedChamp) { found = true; break; }
            if (!found) for (auto &b : bench) if (b.get() == selectedChamp) { found = true; break; }
            if (!found) selectedChamp = nullptr;
        }
        BeginDrawing();
        ClearBackground(DARKGRAY);
        int startX = (1580 - (GRID_WIDTH * TILE_SIZE)) / 2;
        int startY = 190;
        renderOffset = {0.0f, 0.0f};
        if (screenShakeTimer > 0.0f && screenShakeDuration > 0.0f) {
            float shakeT = screenShakeTimer / screenShakeDuration;
            int mag = (int)(screenShakeMagnitude * shakeT);
            if (mag > 0) {
                renderOffset.x = (float)((rand() % (mag * 2 + 1)) - mag);
                renderOffset.y = (float)((rand() % (mag * 2 + 1)) - mag);
                startX += (int)renderOffset.x;
                startY += (int)renderOffset.y;
            }
        }

        DrawText("BOARD", startX, startY - 30, 24, WHITE);
        DrawRectangle(startX - 8, startY - 8, GRID_WIDTH * TILE_SIZE + 16, GRID_HEIGHT * TILE_SIZE + 16, Fade(BLACK, 0.45f));
        DrawRectangleRec({20, 10, 80, 30}, DARKGRAY);
        DrawRectangleRec({110, 10, 80, 30}, DARKGRAY);
        DrawText("<- Map", 26, 16, 14, WHITE);
        DrawText("Map ->", 116, 16, 14, WHITE);
        DrawText(mapNames[mapIndex].c_str(), 220, 16, 18, WHITE);

        for (int i = 0; i < GRID_WIDTH; i++) {
            for (int j = 0; j < GRID_HEIGHT; j++) {
                Rectangle cell = GetBoardCellRect(i, j);
                Color fill;
                if (IsPathCell(i, j)) {
                    fill = Fade(GOLD, 0.35f);
                } else if (IsObstacle(i, j)) {
                    fill = Fade(BROWN, 0.5f);
                } else {
                    fill = Fade(GRAY, 0.5f);
                }
                DrawRectangleRec(cell, fill);
                if (boardOccupied[j][i]) {
                    DrawRectangleRec({cell.x + 6, cell.y + 6, cell.width - 12, cell.height - 12}, Fade(BLUE, 0.25f));
                }
                DrawRectangleLinesEx(cell, 2, LIGHTGRAY);

                // Draw obstacle icon if present
                if (IsObstacle(i, j) && obstacleIcon.id != 0) {
                    Vector2 center = GetBoardCellCenter(i, j);
                    float maxW = TILE_SIZE * 0.8f;
                    float maxH = TILE_SIZE * 0.8f;
                    float iw = (float)obstacleIcon.width;
                    float ih = (float)obstacleIcon.height;
                    float scale = fminf(maxW / iw, maxH / ih);
                    if (scale > 1.0f) scale = 1.0f;

                    float dw = iw * scale;
                    float dh = ih * scale;
                    float dx = center.x - dw / 2.0f;
                    float dy = center.y - dh / 2.0f;

                    Rectangle src = {0, 0, iw, ih};
                    Rectangle dst = {dx, dy, dw, dh};
                    DrawTexturePro(obstacleIcon, src, dst, {0, 0}, 0.0f, WHITE);
                }
            }
        }

        for (size_t i = 1; i < pathCells.size(); i++) {
            Vector2 prev = GetBoardCellCenter((int)pathCells[i-1].x, (int)pathCells[i-1].y);
            Vector2 next = GetBoardCellCenter((int)pathCells[i].x, (int)pathCells[i].y);
            DrawLineEx(prev, next, 8.0f, Fade(DARKGREEN, 0.5f));
        }

        Vector2 startPos = GetBoardCellCenter((int)pathStart.x, (int)pathStart.y);
        Vector2 endPos = GetBoardCellCenter((int)pathEnd.x, (int)pathEnd.y);
        DrawCircleV(startPos, 14, GREEN);
        DrawText("START", startPos.x - 22, startPos.y - 30, 12, WHITE);
        DrawCircleV(endPos, 14, RED);
        DrawText("END", endPos.x - 15, endPos.y - 30, 12, WHITE);

        for (auto& c : board) {
            if (c->components.empty()) continue;
            auto tc = dynamic_cast<TransformComponent*>(c->components[0].get());
            if (!tc) continue;

            Vector2 renderPos = {startX + tc->position.x, startY + tc->position.y};
            if (c->starLevel >= 2) {
                Color aura = (c->starLevel >= 3) ? GOLD : LIGHTGRAY;
                float pulse = 0.5f + 0.5f * sinf((float)GetTime() * 5.0f + renderPos.x * 0.01f);
                DrawCircleV(renderPos, 42.0f + pulse * 5.0f, Fade(aura, c->starLevel >= 3 ? 0.24f : 0.16f));
                DrawCircleLines((int)renderPos.x, (int)renderPos.y, 42.0f + pulse * 4.0f, Fade(aura, 0.75f));
                for (int spark = 0; spark < c->starLevel * 5; ++spark) {
                    float ang = (float)GetTime() * (1.4f + spark * 0.1f) + spark * (2.0f * PI / (c->starLevel * 5));
                    Vector2 sp = {renderPos.x + cosf(ang) * (35.0f + pulse * 6.0f), renderPos.y + sinf(ang) * (35.0f + pulse * 6.0f)};
                    DrawCircleV(sp, c->starLevel >= 3 ? 2.0f : 1.5f, Fade(aura, 0.8f));
                }
            }
            Color championTint = WHITE;
            if (c->hitFlashTimer > 0.0f) {
                championTint = WHITE;
                DrawCircleV(renderPos, 38.0f, Fade(WHITE, c->hitFlashTimer / 0.16f * 0.55f));
            } else if (c->starLevel >= 3) {
                championTint = {255, 230, 130, 255};
            } else if (c->starLevel == 2) {
                championTint = {210, 225, 235, 255};
            }
            if (c->icon.id != 0) {
                float maxW = 80.0f;
                float maxH = 80.0f;
                float iw = (float)c->icon.width;
                float ih = (float)c->icon.height;
                float scale = fminf(maxW / iw, maxH / ih);
                if (scale > 1.0f) scale = 1.0f;

                float dw = iw * scale;
                float dh = ih * scale;
                float dx = renderPos.x - dw / 2.0f;
                float dy = renderPos.y - dh / 2.0f;

                Rectangle src = {0, 0, iw, ih};
                Rectangle dst = {dx, dy, dw, dh};
                DrawTexturePro(c->icon, src, dst, {0, 0}, 0.0f, championTint);
            } else {
                DrawCircleV(renderPos, 24, BLUE);
            }
            // Draw ultimate-ready glow if mana full
            if (c->stats.mana >= c->stats.maxMana) {
                DrawCircleV(renderPos, 44, Fade({180,240,255,200}, 0.55f));
            }
            // Draw HP bar and value above champion
            int hpBarWidth = 40;
            int hpBarHeight = 6;
            float hpFrac = (c->stats.maxHp > 0) ? (c->stats.hp / c->stats.maxHp) : 0.0f;
            Color hpColor = (hpFrac > 0.5f) ? GREEN : (hpFrac > 0.2f ? YELLOW : RED);
            DrawRectangle(renderPos.x - hpBarWidth/2, renderPos.y - 32, hpBarWidth, hpBarHeight, Fade(DARKGRAY, 0.7f));
            DrawRectangle(renderPos.x - hpBarWidth/2, renderPos.y - 32, (int)(hpBarWidth * hpFrac), hpBarHeight, hpColor);
            DrawText(TextFormat("%i/%i", (int)c->stats.hp, (int)c->stats.maxHp), renderPos.x - 18, renderPos.y - 44, 10, WHITE);
            DrawText(c->name.c_str(), renderPos.x - 18, renderPos.y + 30, 12, WHITE);
            DrawRectangle(renderPos.x - 20, renderPos.y + 35, (c->stats.mana / 100.0f) * 40, 5, BLUE);
            // Draw star indicators above the champion
            for (int s = 0; s < c->starLevel; ++s) {
                float sx = renderPos.x - (c->starLevel * 8) + s * 16;
                float sy = renderPos.y - 36;
                Color starColor = (c->starLevel >= 3) ? GOLD : (c->starLevel == 2 ? LIGHTGRAY : GOLD);
                DrawText("*", (int)sx, (int)sy, 18, starColor);
            }
        }

        // Hover preview: if dragging, compute grid cell from mouse position and highlight it
        if (draggingChamp) {
            Vector2 m = GetMousePosition();
            int startX = (1580 - (GRID_WIDTH * TILE_SIZE)) / 2;
            int startY = 190;
            int lx = (int)m.x - startX;
            int ly = (int)m.y - startY;
            int gx = lx / TILE_SIZE;
            int gy = ly / TILE_SIZE;
            if (IsValidBoardCell(gx, gy) && !boardOccupied[gy][gx] && !IsPathCell(gx, gy) && !IsObstacle(gx, gy)) {
                Rectangle cell = GetBoardCellRect(gx, gy);
                DrawRectangleRec({cell.x + 4, cell.y + 4, cell.width - 8, cell.height - 8}, Fade(GREEN, 0.25f));
                DrawRectangleLinesEx(cell, 3, GREEN);
                int labelY = (int)cell.y - 18;
                if (IsFrontlineCell(gx, gy)) { DrawText("Frontline", (int)cell.x + 4, labelY, 10, ORANGE); labelY -= 12; }
                if (IsBacklineCell(gx, gy)) { DrawText("Backline", (int)cell.x + 4, labelY, 10, LIME); labelY -= 12; }
                if (IsCornerCell(gx, gy)) DrawText("Corner", (int)cell.x + 4, labelY, 10, SKYBLUE);
            }
        }

        // Draw creeps
        for (auto& e : enemies) {
            Vector2 renderPos = {startX + e->position.x, startY + e->position.y};
            if (e->icon.id != 0) {
                float size = (e->type == CreepType::BOSS || e->name == "Boss") ? 54.0f : 42.0f;
                Rectangle src = {0, 0, (float)e->icon.width, (float)e->icon.height};
                Rectangle dst = {renderPos.x - size / 2.0f, renderPos.y - size / 2.0f, size, size};
                DrawCircleV(renderPos, size * 0.55f, Fade(BLACK, 0.25f));
                DrawTexturePro(e->icon, src, dst, {0, 0}, 0.0f, WHITE);
            } else {
                DrawCircleV(renderPos, 20, RED);
            }
            if (e->shield > 0.0f && e->maxShield > 0.0f) {
                DrawRectangle(renderPos.x - 24, renderPos.y - 47, 48, 5, Fade(DARKGRAY, 0.8f));
                DrawRectangle(renderPos.x - 24, renderPos.y - 47, (int)(48.0f * (e->shield / e->maxShield)), 5, SKYBLUE);
            }
            DrawText(TextFormat("HP: %i", (int)e->stats.hp), renderPos.x - 15, renderPos.y - 35, 10, WHITE);
            Color roleColor = (e->role == "Fast Runner") ? LIME : (e->role == "Tank" ? ORANGE : (e->role == "Ranged" ? SKYBLUE : (e->role == "Shielded Boss" ? GOLD : LIGHTGRAY)));
            if (e->role != "Normal") DrawText(e->role.c_str(), renderPos.x - 24, renderPos.y + 28, 10, roleColor);
        }

        DrawTargetingDebug(startX, startY);

            // Draw item panel on the left between bench and shop
            {
                int panelX = 1290;
                int panelY = 150;
                int panelW = ITEM_PANEL_WIDTH;
                int panelH = 420;
                DrawRectangle(panelX, panelY, panelW, panelH, Fade(DARKGRAY, 0.9f));
                DrawRectangleLinesEx({(float)panelX, (float)panelY, (float)panelW, (float)panelH}, 2, LIGHTGRAY);
                DrawText("Items", panelX + 8, panelY + 6, 16, GOLD);
                // draw items in two columns
                int cellSize = ITEM_ICON_SIZE + ITEM_PANEL_PADDING;
                for (int i = 0; i < (int)droppedItems.size(); ++i) {
                    int row = i / ITEM_PANEL_COLS;
                    int col = i % ITEM_PANEL_COLS;
                    int x = panelX + 8 + col * cellSize;
                    int y = panelY + 32 + row * cellSize - (int)itemPanelScroll;
                    if (y + ITEM_ICON_SIZE < panelY || y > panelY + panelH) continue; // clipping
                    // draw icon (fallback loaded earlier)
                    if (droppedItems[i].icon.id == 0) droppedItems[i].LoadIconFallback();
                    Rectangle src = {0,0,(float)droppedItems[i].icon.width,(float)droppedItems[i].icon.height};
                    Rectangle dst = {(float)x, (float)y, (float)ITEM_ICON_SIZE, (float)ITEM_ICON_SIZE};
                    DrawTexturePro(droppedItems[i].icon, src, dst, {0,0}, 0.0f, WHITE);
                    DrawRectangleLinesEx({(float)x, (float)y, (float)ITEM_ICON_SIZE, (float)ITEM_ICON_SIZE}, 2, PURPLE);
                    DrawText(droppedItems[i].name.c_str(), x, y + ITEM_ICON_SIZE + 2, 10, WHITE);
                }
            }

        // Draw blood effects
        for (auto &b : bloodEffects) {
            Vector2 rp = {startX + b.pos.x, startY + b.pos.y};
            float t = (b.life / b.duration);
            float alpha = 1.0f - t;
            Color col = Fade(RED, alpha);
            DrawCircleV(rp, b.radius * (1.0f - t), col);
        }

        for (auto &fx : deathEffects) {
            Vector2 rp = {startX + fx.pos.x, startY + fx.pos.y};
            float t = fx.life / fx.duration;
            float alpha = 1.0f - t;
            DrawCircleLines((int)rp.x, (int)rp.y, fx.radius + t * 36.0f, Fade(fx.color, alpha));
            for (int i = 0; i < 8; ++i) {
                float ang = i * (2.0f * PI / 8.0f) + t * 2.0f;
                Vector2 shard = {rp.x + cosf(ang) * t * fx.radius, rp.y + sinf(ang) * t * fx.radius};
                DrawCircleV(shard, 3.0f * alpha, Fade(fx.color, alpha));
            }
            if (fx.icon.id != 0) {
                float size = fx.radius * (1.0f - t);
                Rectangle src = {0, 0, (float)fx.icon.width, (float)fx.icon.height};
                Rectangle dst = {rp.x - size / 2.0f, rp.y - size / 2.0f, size, size};
                DrawTexturePro(fx.icon, src, dst, {0, 0}, 0.0f, Fade(WHITE, alpha * 0.7f));
            }
        }

        for (auto &fx : impactEffects) {
            Vector2 rp = {startX + fx.pos.x, startY + fx.pos.y};
            float t = fx.life / fx.duration;
            float alpha = 1.0f - t;
            if (fx.slash) {
                DrawCircleV(rp, fx.radius * (0.35f + t), Fade(fx.color, 0.16f * alpha));
                DrawCircleLines((int)rp.x, (int)rp.y, fx.radius * (0.6f + t), Fade(fx.color, 0.75f * alpha));
            } else {
                DrawCircleV(rp, fx.radius * (0.25f + t * 0.65f), Fade(fx.color, 0.20f * alpha));
                DrawCircleLines((int)rp.x, (int)rp.y, fx.radius * (0.5f + t), Fade(fx.color, 0.9f * alpha));
                DrawCircleV(rp, 3.0f * alpha, Fade(WHITE, alpha));
            }
        }

        // Draw champion info panel on left side
        DrawChampionInfoPanel();

        // Draw dragged item following the cursor
        if (isDraggingItem) {
            Vector2 m = GetMousePosition();
            if (draggingItem.icon.id == 0) draggingItem.LoadIconFallback();
            // Draw a soft glow ring
            DrawCircleV(m, ITEM_ICON_SIZE * 0.7f, Fade(PURPLE, 0.18f));
            Rectangle src = {0, 0, (float)draggingItem.icon.width, (float)draggingItem.icon.height};
            Rectangle dst = {m.x - ITEM_ICON_SIZE / 2.0f, m.y - ITEM_ICON_SIZE / 2.0f, (float)ITEM_ICON_SIZE, (float)ITEM_ICON_SIZE};
            DrawTexturePro(draggingItem.icon, src, dst, {0, 0}, 0.0f, WHITE);
            DrawRectangleLinesEx({dst.x, dst.y, dst.width, dst.height}, 2, PURPLE);
            DrawText(draggingItem.name.c_str(), (int)(m.x - ITEM_ICON_SIZE / 2.0f), (int)(m.y + ITEM_ICON_SIZE / 2.0f + 2), 11, WHITE);
            // Highlight any champion under mouse as a valid drop target
            int bsX2 = (1580 - (GRID_WIDTH * TILE_SIZE)) / 2;
            int bsY2 = 190;
            for (auto &c : board) {
                if (c->components.empty()) continue;
                auto tc2 = dynamic_cast<TransformComponent*>(c->components[0].get()); if (!tc2) continue;
                Vector2 rp = {(float)(bsX2) + tc2->position.x, (float)(bsY2) + tc2->position.y};
                if (CheckCollisionPointCircle(m, rp, 44)) {
                    DrawCircleLines((int)rp.x, (int)rp.y, 44, Fade(GOLD, 0.85f));
                    DrawCircleV(rp, 44, Fade(GOLD, 0.12f));
                }
            }
            for (auto &b : bench) {
                if (b->components.empty()) continue;
                auto tc2 = dynamic_cast<TransformComponent*>(b->components[0].get()); if (!tc2) continue;
                if (CheckCollisionPointCircle(m, tc2->position, benchSlotSize * 0.5f)) {
                    DrawRectangleLinesEx({tc2->position.x - benchSlotSize/2.0f, tc2->position.y - benchSlotSize/2.0f,
                        (float)benchSlotSize, (float)benchSlotSize}, 3, Fade(GOLD, 0.85f));
                    DrawRectangle(tc2->position.x - benchSlotSize/2, tc2->position.y - benchSlotSize/2, benchSlotSize, benchSlotSize, Fade(GOLD, 0.12f));
                }
            }
        }

        // Draw projectiles (transform their local position to board render coords)
        for (auto &p : projectiles) {
            Vector2 renderPos = {startX + p->position.x, startY + p->position.y};
            // Draw a short trail in the projectile's movement direction
            Vector2 trailEnd = {renderPos.x - p->velocity.x * 0.03f, renderPos.y - p->velocity.y * 0.03f};
            Color trailColor = p->isMagicDamage ? SKYBLUE : ORANGE;
            if (!p->isSlash && Vector2Length(p->velocity) > 0.01f) {
                DrawLineEx(trailEnd, renderPos, fmaxf(1.0f, p->radius * 0.6f), Fade(trailColor, p->isUltimate ? 0.95f : 0.75f));
            }
            if (p->isSlash && slashTexture.id != 0) {
                float iw = (float)slashTexture.width;
                float ih = (float)slashTexture.height;
                float lifeFrac = (p->maxLifetime > 0.0f) ? fmaxf(0.0f, p->lifetime / p->maxLifetime) : 0.0f;
                float baseScale = (p->areaRadius > 0.0f) ? (p->areaRadius * 1.0f / ih) : (p->radius * 0.9f / ih);
                float scale = baseScale * p->visualScale * (1.0f + 0.28f * (1.0f - lifeFrac));
                Rectangle src = {0, 0, iw, ih};
                Rectangle dst = {renderPos.x - (iw*scale)/2.0f, renderPos.y - (ih*scale)/2.0f, iw*scale, ih*scale};
                float deg = p->rotation * 180.0f / PI;
                Color glow = p->isUltimate ? Fade(p->projectileColor, 0.34f * (1.0f - lifeFrac)) : Fade(GOLD, 0.24f * (1.0f - lifeFrac));
                DrawCircleV(renderPos, (iw*scale)/2.0f * 0.7f, glow);
                DrawTexturePro(slashTexture, src, dst, {iw*scale/2.0f, ih*scale/2.0f}, deg, p->isUltimate ? p->projectileColor : WHITE);
                Vector2 a = {renderPos.x + cosf(p->rotation - 0.75f) * p->areaRadius, renderPos.y + sinf(p->rotation - 0.75f) * p->areaRadius};
                Vector2 b = {renderPos.x + cosf(p->rotation + 0.75f) * p->areaRadius, renderPos.y + sinf(p->rotation + 0.75f) * p->areaRadius};
                DrawLineEx(a, renderPos, 3.0f, Fade(WHITE, 0.55f * (1.0f - lifeFrac)));
                DrawLineEx(renderPos, b, 3.0f, Fade(p->projectileColor, 0.65f * (1.0f - lifeFrac)));
            } else {
                // Draw main projectile using its champion-unique color with a small bright core
                float pulse = p->isUltimate ? (1.0f + 0.18f * sinf((float)GetTime() * 18.0f)) : 1.0f;
                DrawCircleV(renderPos, (p->radius + 2.0f) * p->visualScale * pulse, Fade(p->projectileColor, p->isUltimate ? 0.9f : 1.0f));
                DrawCircleV(renderPos, p->radius * 0.5f, WHITE);
                if (p->areaRadius > 0.0f) {
                    DrawCircleV(renderPos, p->areaRadius * (p->isUltimate ? 0.85f : 0.65f), Fade(p->projectileColor, p->isUltimate ? 0.20f : 0.12f));
                    DrawCircleLines((int)renderPos.x, (int)renderPos.y, p->areaRadius, Fade(p->projectileColor, p->isUltimate ? 0.8f : 0.5f));
                }
            }
        }

        // Draw merge effects (expanding/fading rings)
        for (auto &me : mergeEffects) {
            float t = me.life / me.duration;
            float radius = 10.0f + t * 60.0f;
            Color col = Fade(GOLD, 1.0f - t);
            Vector2 renderPos = {startX + me.pos.x, startY + me.pos.y};
            DrawCircleLines((int)renderPos.x, (int)renderPos.y, radius, col);
            DrawCircle((int)renderPos.x, (int)renderPos.y, 4.0f * (1.0f - t), col);
        }

        // Draw damage / heal popups
        for (auto &dp : damagePopups) {
            float t = dp.life / dp.duration;
            Vector2 pos = {startX + dp.position.x, startY + dp.position.y - t * 30.0f};
            Color col;
            if (dp.isHeal || dp.isHeal == true) col = Fade(LIME, 1.0f - t); // green for heals
            else col = dp.isMagic ? Fade(SKYBLUE, 1.0f - t) : Fade(ORANGE, 1.0f - t);
            const char *txt = TextFormat("%i", dp.value);
            DrawText(txt, (int)pos.x + 1, (int)pos.y + 1, 16, Fade(BLACK, 1.0f - t));
            DrawText(txt, (int)pos.x, (int)pos.y, 16, col);
        }

        DrawShopUI();
         // Vẽ Bench UI
        DrawBench();
        DrawText(phase == GamePhase::PREPARATION_PHASE ? "PHASE: PREP" : "PHASE: COMBAT", 1290, 10, 18, WHITE);
        // Display gold, HP, and level
        DrawText(TextFormat("Gold: %i", shop.gold), 1290, 35, 18, YELLOW);
        if (lastInterestAwarded > 0) DrawText(TextFormat("(+%i)", lastInterestAwarded), 1380, 35, 14, SKYBLUE);
        DrawHeartIcon({1298, 66}, 18.0f, RED);
        DrawRectangle(1320, 58, 115, 13, Fade(BLACK, 0.55f));
        DrawRectangle(1320, 58, (int)(115.0f * fmaxf(0.0f, fminf(1.0f, playerHP / 100.0f))), 13, RED);
        DrawRectangleLinesEx({1320, 58, 115, 13}, 1, LIGHTGRAY);
        DrawText(TextFormat("%i", playerHP), 1442, 55, 18, WHITE);
        DrawText(TextFormat("Lv %i  XP: %i/%i", playerLevel, playerXP, xpToNextLevel), 1290, 82, 15, WHITE);
        for (int si = 0; si < (int)combatSpeedLabels.size(); ++si) {
            Rectangle btn = {360.0f + si * 64.0f, 14.0f, 58.0f, 24.0f};
            bool active = si == combatSpeedIndex;
            DrawRectangleRec(btn, active ? GOLD : Fade(DARKGRAY, 0.85f));
            DrawRectangleLinesEx(btn, 1, active ? WHITE : GRAY);
            DrawText(combatSpeedLabels[si].c_str(), (int)btn.x + 6, (int)btn.y + 6, 10, active ? BLACK : LIGHTGRAY);
        }
        // Draw trait synergy UI
        DrawSynergyUI();

        renderOffset = {0.0f, 0.0f};
        EndDrawing();
    }

    void Run() {
        while (!WindowShouldClose()) {
            float dt = GetFrameTime();
            HandleInput();

            if (phase == GamePhase::COMBAT_PHASE) {
                float speed = combatSpeeds[combatSpeedIndex];
                if (speed > 0.0f) UpdateCombat(dt * speed);
            }

            Draw();
        }
        CloseWindow();
    }
};
