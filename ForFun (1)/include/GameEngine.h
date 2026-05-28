#include "Entity.h"
#include "Champion.h"
#include "Champions/AllChampions.h"
#include "TftGame.h"
#include <unordered_map>
#include <functional>
#include <cfloat>
#include <ctime>
#include <cstdlib>
#include "Component.h"

#define MAX_BENCH_SIZE 9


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
    float hpPerWaveMultiplier = 1.08f; // +8% HP per wave (so early waves are easier)
    float resistPerWaveAdd = 3.0f; // +3 armor & magic resist per wave
    float initialWaveHpMultiplier = 0.77f; // increased 10% to make wave 1 slightly harder
    // Player level / XP for shop odds
    int playerLevel = 1;
    int playerXP = 0;
    int xpToNextLevel = 4; // simple curve
    int lastInterestAwarded = 0;
    // Projectiles spawned by champions
    std::vector<std::unique_ptr<Projectile>> projectiles;
    // Visual effects for merges
    struct MergeEffect { Vector2 pos; float life; float duration; };
    std::vector<MergeEffect> mergeEffects;
    // Floating damage popups
    std::vector<DamagePopup> damagePopups;

    // Helper factory to instantiate a Champion by its name (used by shop buy logic)
    // Factory map for champion instantiation. Register lambdas in the Game() constructor.
    std::unordered_map<std::string, std::function<Champion*()>> champFactory;

    Champion* InstantiateChampionByName(const std::string &champName) {
        auto it = champFactory.find(champName);
        if (it != champFactory.end()) return it->second();
        return nullptr;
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
            // Remove the other victims
            for (size_t i = 1; i < victims.size(); ++i) {
                RemoveChampionInstance(victims[i]);
            }

            // Upgrade the base in-place
            base->starLevel = star + 1;
            base->stats.ad *= 2.0f;
            base->stats.hp *= 2.0f;
            base->stats.maxHp *= 2.0f; // also scale maxHp so health bars remain consistent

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
        InitWindow(1280, 720, "TFT-TD Raylib Edition");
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
        // load slash texture (for melee visual); placeholder if missing
        slashTexture = LoadTexture("assets/slash.png");
        if (slashTexture.id == 0) {
            Image img = GenImageColor(48, 16, GOLD);
            slashTexture = LoadTextureFromImage(img);
            UnloadImage(img);
        }

        pathLayouts = {
            {{0, 2}, {1, 2}, {2, 2}, {3, 2}, {4, 2}, {4, 3}, {5, 3}, {6, 3}, {7, 3}, {8, 3}, {9, 3}, {10, 3}, {11, 3}},
            {{0, 1}, {1, 1}, {2, 1}, {3, 1}, {3, 2}, {3, 3}, {4, 3}, {5, 3}, {6, 3}, {7, 3}, {8, 3}, {9, 3}, {10, 4}, {11, 4}},
            {{0, 4}, {1, 4}, {2, 4}, {3, 4}, {4, 4}, {5, 4}, {5, 3}, {5, 2}, {6, 2}, {7, 2}, {8, 2}, {9, 2}, {10, 2}, {11, 2}}
        };
        obstacleLayouts = {
            {{1, 1}, {2, 1}, {5, 1}, {8, 1}, {10, 1}, {1, 4}, {3, 4}, {6, 4}, {9, 4}},
            {{1, 0}, {4, 0}, {7, 0}, {10, 0}, {2, 4}, {5, 4}, {8, 4}, {11, 4}},
            {{1, 0}, {3, 0}, {6, 0}, {9, 0}, {11, 0}, {1, 3}, {4, 3}, {7, 3}, {10, 3}}
        };
        mapNames = {"Map A", "Map B", "Map C"};
        SetMapLayout(0);
    }

    Rectangle GetBoardCellRect(int gx, int gy) const {
        int startX = (1280 - (GRID_WIDTH * TILE_SIZE)) / 2;
        int startY = 190;
        return {(float)(startX + gx * TILE_SIZE), (float)(startY + gy * TILE_SIZE), (float)TILE_SIZE, (float)TILE_SIZE};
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
        int startX = (1280 - (GRID_WIDTH * TILE_SIZE)) / 2;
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
        if (!pathCells.empty()) {
            pathStart = pathCells.front();
            pathEnd = pathCells.back();
        }
        board.clear();
        creepsSpawned = 0;
        spawnTimer = 0.0f;
    }

    bool IsPathCell(int gx, int gy) const {
        for (auto &p : pathCells) {
            if ((int)p.x == gx && (int)p.y == gy) return true;
        }
        return false;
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
        Vector2 mousePos = GetMousePosition();
        //TraceLog(LOG_INFO, "Mouse Clicked at: %f, %f", mousePos.x, mousePos.y);

        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
            if (CheckCollisionPointRec(mousePos, {1000, 620, 100, 40})) {
                // Reroll costs 2 gold
                if (shop.gold >= 2) {
                    shop.gold -= 2;
                    shop.Reroll(currentShop, playerLevel);
                }
                return;
            }
            else if (CheckCollisionPointRec(mousePos, {1120, 620, 100, 40})) {
                // Buy XP: spend 4 gold for +4 XP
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
            else if (CheckCollisionPointRec(mousePos, {20, 10, 80, 30})) {
                SetMapLayout((mapIndex + pathLayouts.size() - 1) % pathLayouts.size());
                return;
            }
            else if (CheckCollisionPointRec(mousePos, {110, 10, 80, 30})) {
                SetMapLayout((mapIndex + 1) % pathLayouts.size());
                return;
            }
            else if (CheckCollisionPointRec(mousePos, {1000.0f, (float)(shopStartY + 70), 200.0f, 40.0f}) && phase == GamePhase::PREPARATION_PHASE) {
                phase = GamePhase::COMBAT_PHASE;
                enemies.clear();
                creepsSpawned = 0;
                spawnTimer = 0.0f;
                // Reset hitByCreep flag on all board champions for the new combat round
                for (auto& champ : board) {
                    champ->hitByCreep = false;
                }
                return;
            }

            for (size_t i = 0; i < currentShop.size(); i++) {
                Rectangle itemRect = {(float)(shopStartX + i * shopItemSpacing), (float)shopStartY, (float)shopItemSize, (float)shopItemSize};
                if (CheckCollisionPointRec(mousePos, itemRect)) {
                    if (bench.size() >= MAX_BENCH_SIZE) {
                            return;
                        } else {
                            ShopItem tmp = currentShop[i];
                            // Check gold first
                            if (shop.gold < tmp.cost) return;
                            Champion* newChamp = nullptr;
                            // Clone the shop champion's stats
                            if (tmp.champion) {
                                newChamp = InstantiateChampionByName(tmp.name);
                            }
                            if (newChamp) {
                                // Deduct cost
                                shop.gold -= tmp.cost;
                                newChamp->components.push_back(std::make_unique<TransformComponent>(Vector2{(float)(benchStartX + bench.size() * benchSlotSpacing + benchSlotSize / 2), (float)(benchStartY + benchSlotSize / 2)}));
                                bench.push_back(std::shared_ptr<Champion>(newChamp));
                                std::cout << "Bought " << tmp.name << " and placed on bench (index: " << bench.size()-1 << ")\n";
                                // remove bought item from current shop
                                currentShop.erase(currentShop.begin() + i);
                                // Try automatic merge after buy
                                TryMergeByName(tmp.name, 1);
                                // Gain small XP on buy (example)
                                playerXP += 1;
                                if (playerXP >= xpToNextLevel) {
                                    playerXP -= xpToNextLevel; playerLevel++; xpToNextLevel += 4; // simple increment
                                    std::cout << "Leveled up to " << playerLevel << "!\n";
                                }
                            }
                        return;
                    }
                }
            }

                for (size_t i = 0; i < bench.size(); i++) {
                if (bench[i]->components.empty()) continue;
                auto tc = dynamic_cast<TransformComponent*>(bench[i]->components[0].get());
                if (!tc) continue;
                if (CheckCollisionPointCircle(mousePos, tc->position, benchSlotSize * 0.5f)) {
                    draggingChamp = bench[i];
                    draggingBenchIndex = i;
                    break;
                }
            }
        }

        if (draggingChamp && IsMouseButtonDown(MOUSE_LEFT_BUTTON)) {
            if (!draggingChamp->components.empty()) {
                auto tc = dynamic_cast<TransformComponent*>(draggingChamp->components[0].get());
                if (tc) {
                    // Snap to nearest grid cell center
                    int startX = (1280 - (GRID_WIDTH * TILE_SIZE)) / 2;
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
            int startX = (1280 - (GRID_WIDTH * TILE_SIZE)) / 2;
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
                        // After placing on board, try merge at the new star level
                        TryMergeByName(draggingChamp->name, draggingChamp->starLevel);
                }
            }

            draggingChamp = nullptr;
            draggingBenchIndex = -1;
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
    // Priority order: 1) TANK 2) WARRIOR/BRUISER with highest HP% 3) nearest
    Champion* FindNearestChampionToCreep(Creep* creep, float maxDist) {
        if (!creep) return nullptr;
        
        // First pass: look for TANK champions within range
        Champion* tankTarget = nullptr;
        float tankDist = maxDist;
        for (auto& champ : board) {
            if (!champ || !champ->isAlive || champ->components.empty()) continue;
            auto tc = dynamic_cast<TransformComponent*>(champ->components[0].get());
            if (!tc) continue;
            float d = Vector2Distance(creep->position, tc->position);
            if (d < maxDist) {
                bool isTank = false;
                for (auto t : champ->traits) {
                    if (t == Trait::TANK) { isTank = true; break; }
                }
                if (isTank && d < tankDist) {
                    tankDist = d;
                    tankTarget = champ.get();
                }
            }
        }
        if (tankTarget) return tankTarget;
        
        // Second pass: look for WARRIOR or BRUISER - attack highest HP% among them
        Champion* toughTarget = nullptr;
        float highestHpPct = -1.0f;
        float toughDist = maxDist;
        for (auto& champ : board) {
            if (!champ || !champ->isAlive || champ->components.empty()) continue;
            auto tc = dynamic_cast<TransformComponent*>(champ->components[0].get());
            if (!tc) continue;
            float d = Vector2Distance(creep->position, tc->position);
            if (d < maxDist) {
                bool isTough = false;
                for (auto t : champ->traits) {
                    if (t == Trait::WARRIOR || t == Trait::BRUISER) { isTough = true; break; }
                }
                if (isTough) {
                    float hpPct = (champ->stats.maxHp > 0) ? champ->stats.hp / champ->stats.maxHp : 0.0f;
                    if (hpPct > highestHpPct || (hpPct == highestHpPct && d < toughDist)) {
                        highestHpPct = hpPct;
                        toughDist = d;
                        toughTarget = champ.get();
                    }
                }
            }
        }
        if (toughTarget) return toughTarget;
        
        // Third pass: nearest champion (standard behavior)
        Champion* nearest = nullptr;
        float bestDist = maxDist;
        for (auto& champ : board) {
            if (!champ || !champ->isAlive || champ->components.empty()) continue;
            auto tc = dynamic_cast<TransformComponent*>(champ->components[0].get());
            if (!tc) continue;
            float d = Vector2Distance(creep->position, tc->position);
            if (d < bestDist) {
                bestDist = d;
                nearest = champ.get();
            }
        }
        return nearest;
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
            //Load creep data from layout
            CreepType type = (creepsSpawned % 10 == 9) ? CreepType::BOSS : CreepType::NORMAL;
            Texture2D icon = (type == CreepType::NORMAL) ? wolfTexture : bossTexture;
            std::shared_ptr<Creep> creep = nullptr;
            if (type == CreepType::NORMAL) {
                int pick = rand() % 15; // pick among 15 normal creep types
                switch (pick) {
                    case 0: creep = std::make_shared<Wolf>(icon); break;
                    case 1: creep = std::make_shared<Spider>(icon); break;
                    case 2: creep = std::make_shared<Slime>(icon); break;
                    case 3: creep = std::make_shared<Skeleton>(icon); break;
                    case 4: creep = std::make_shared<Brute>(icon); break;
                    case 5: creep = std::make_shared<ArcherCreep>(icon); break;
                    case 6: creep = std::make_shared<Goblin>(icon); break;
                    case 7: creep = std::make_shared<Orc>(icon); break;
                    case 8: creep = std::make_shared<Troll>(icon); break;
                    case 9: creep = std::make_shared<Elemental>(icon); break;
                    case 10: creep = std::make_shared<Phantom>(icon); break;
                    case 11: creep = std::make_shared<Bandit>(icon); break;
                    case 12: creep = std::make_shared<Warg>(icon); break;
                    case 13: creep = std::make_shared<Dragon>(icon); break;
                    default: creep = std::make_shared<Golem>(icon); break;
                }
            } else {
                // Boss alternatives
                if ((rand() % 2) == 0) {
                    Stats bossStats = {1000.0f, 1000.0f, 50.0f, 0.0f, 1.0f, 0, 150, 0.7f, 0.0f, 100.0f, 100.0f};
                    creep = std::make_shared<Creep>(bossStats, CreepType::BOSS, icon, 5, 5);
                } else if ((rand() % 2) == 0) {
                    creep = std::make_shared<Golem>(icon);
                } else {
                    creep = std::make_shared<Dragon>(icon);
                }
            }

            if (creep && creep->icon.id == 0) {
                // set the preloaded icon (clone texture data if necessary)
                creep->icon = (type == CreepType::NORMAL) ? wolfTexture : bossTexture;
            }

                // Apply per-wave scaling: increase hp and resist
            if (creep) {
                float hpScale = powf(hpPerWaveMultiplier, (float)(waveNumber - 1));
                // apply an additional easy multiplier for wave 1
                if (waveNumber == 1) hpScale *= initialWaveHpMultiplier;
                creep->stats.hp *= hpScale;
                creep->stats.maxHp *= hpScale;
                creep->stats.physicalResist += resistPerWaveAdd * (waveNumber - 1);
                creep->stats.magicResist += resistPerWaveAdd * (waveNumber - 1);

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
            // Dynamic scaling: attack speed = 0.5 + 0.1 * waveNumber, damage = 5 + 2 * waveNumber
            creep->aggroAttackSpeed = 0.5f + 0.1f * (float)waveNumber;
            creep->aggroDamage = 5 + 2 * waveNumber;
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
        for (auto& champ : board) {
            auto newFromAttack = champ->Attack(dt, enemies); // may return projectiles
            // initialize projectile spawn positions & velocities based on champion and targets
            for (auto &p : newFromAttack) {
                // set spawn position to champion transform position
                if (!champ->components.empty()) {
                    auto tc = dynamic_cast<TransformComponent*>(champ->components[0].get());
                    if (tc) p->position = tc->position;
                }
                // aim towards nearest creep if any; also set projectile rotation so slash sprites face target
                if (!enemies.empty()) {
                    // find nearest creep
                    float bestD = FLT_MAX; std::shared_ptr<Creep> best = nullptr;
                    for (auto &e : enemies) if (e->isAlive) {
                        float d = Vector2Distance(e->position, p->position);
                        if (d < bestD) { bestD = d; best = e; }
                    }
                    if (best) {
                        Vector2 dir = Vector2Normalize(Vector2Subtract(best->position, p->position));
                        // if projectile is a moving shot, give it velocity
                        p->velocity = Vector2Scale(dir, 600.0f);
                        // set visual rotation toward target
                        p->rotation = atan2f(dir.y, dir.x);
                    }
                }
                std::cout << "Spawned attack projectile from " << champ->name << "\n";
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
                        }
                        std::cout << "Spawned ultimate projectile from " << champ->name << "\n";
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
                        champ->stats.hp -= p->damage;
                        int delta = (int)fmaxf(0.0f, before - champ->stats.hp);
                        if (delta > 0) damagePopups.emplace_back(champRenderPos, delta, false);
                        if (champ->stats.hp <= 0) champ->isAlive = false;
                        projToRemove.push_back((int)pi);
                        break;
                    }
                }
                continue; // skip enemy collision for creep projectiles
            }

            // check lifetime expiry (champion projectiles hitting creeps)
            if (p->lifetime <= 0.0f) {
                // apply AoE damage if any
                if (p->areaRadius > 0.0f) {
                    for (auto &e : enemies) {
                        Vector2 epos = e->position;
                        if (Vector2Distance(epos, p->position) <= p->areaRadius) {
                            float before = e->stats.hp;
                            e->stats.hp -= p->damage;
                            int delta = (int)fmaxf(0.0f, before - e->stats.hp);
                            // spawn a damage popup at the world position using effective delta
                            if (delta > 0) damagePopups.emplace_back(epos, delta, p->isMagicDamage);
                            if (p->applyFreeze) {
                                e->statusEffects.push_back({StatusEffectType::Stun, p->freezeDuration, 1.0f});
                            }
                            if (e->stats.hp <= 0) e->isAlive = false;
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
                                float before = e2->stats.hp;
                                e2->stats.hp -= p->damage;
                                int delta = (int)fmaxf(0.0f, before - e2->stats.hp);
                                if (delta > 0) damagePopups.emplace_back(e2->position, delta, p->isMagicDamage);
                                if (p->applyFreeze) e2->statusEffects.push_back({StatusEffectType::Stun, p->freezeDuration, 1.0f});
                                if (e2->stats.hp <= 0) e2->isAlive = false;
                            }
                        }
                    } else {
                        float before = e->stats.hp;
                        e->stats.hp -= p->damage;
                        int delta = (int)fmaxf(0.0f, before - e->stats.hp);
                        if (delta > 0) damagePopups.emplace_back(e->position, delta, p->isMagicDamage);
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
        for (auto& e : enemies) {
            if (e->currentWaypoint >= (int)e->waypoints.size() || e->stats.hp <= 0 || e->isAlive == false) {
                if (e->stats.hp <= 0 || e->isAlive == false) {
                    shop.gold += e->goldReward;
                } else {
                    playerHP -= e->damageToPlayer;
                }
                toRemove.push_back(e);
            }
        }
        for (auto& r : toRemove) {
            auto it = std::find(enemies.begin(), enemies.end(), r);
            if (it != enemies.end()) enemies.erase(it);
        }

        // Check end combat
        if (enemies.empty() && creepsSpawned >= creepsToSpawn) {
            phase = GamePhase::PREPARATION_PHASE;
            // bump wave and slowly increase creep count
            waveNumber++;
            creepsToSpawn = 10 + (waveNumber - 1) * 2;
            // Award interest: +1 gold per 10 gold on hand, capped at +5
            lastInterestAwarded = std::min(5, shop.gold / 10);
            if (lastInterestAwarded > 0) shop.gold += lastInterestAwarded;
            // Free auto-reroll the shop after wave ends
            shop.Reroll(currentShop, playerLevel);
            // reset spawn counters for next combat
            creepsSpawned = 0;
            spawnTimer = 0.0f;
        }
    }

    //Vẽ shop UI
    void DrawShopUI() {
        // Vẽ nền Shop
        DrawRectangle(0, shopStartY, 1280, 120, GRAY);
        DrawRectangleLinesEx({0, (float)shopStartY, 1280, 120}, 2, DARKGRAY);
        DrawText("SHOP", 20, shopStartY + 10, 24, WHITE);

        // Vẽ các ô tướng trong shop
        for (size_t i = 0; i < currentShop.size(); i++) {
            Rectangle itemRect = {(float)(shopStartX + i * shopItemSpacing), (float)(shopStartY + 10), (float)shopItemSize, 120.0f};
            DrawRectangleRec(itemRect, DARKGRAY); // Nền ô tướng
            DrawRectangleLinesEx(itemRect, 3, LIGHTGRAY);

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
                DrawTexturePro(bench[i]->icon, src, dst, {0, 0}, 0.0f, WHITE);
            } else {
                DrawCircleV(tc->position, 28, GREEN);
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

        // Position on the right side, between bench and shop (y between bench end and shop start)
        int panelX = 1150;
        int panelY = 150;  // below bench area (benchStartY + benchSlotSize = 50+100 = 150)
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
        BeginDrawing();
        ClearBackground(DARKGRAY);
        int startX = (1280 - (GRID_WIDTH * TILE_SIZE)) / 2;
        int startY = 190;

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
                DrawTexturePro(c->icon, src, dst, {0, 0}, 0.0f, WHITE);
            } else {
                DrawCircleV(renderPos, 24, BLUE);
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
                DrawText("*", (int)sx, (int)sy, 18, GOLD);
            }
        }

        // Hover preview: if dragging, compute grid cell from mouse position and highlight it
        if (draggingChamp) {
            Vector2 m = GetMousePosition();
            int startX = (1280 - (GRID_WIDTH * TILE_SIZE)) / 2;
            int startY = 190;
            int lx = (int)m.x - startX;
            int ly = (int)m.y - startY;
            int gx = lx / TILE_SIZE;
            int gy = ly / TILE_SIZE;
            if (IsValidBoardCell(gx, gy) && !boardOccupied[gy][gx] && !IsPathCell(gx, gy) && !IsObstacle(gx, gy)) {
                Rectangle cell = GetBoardCellRect(gx, gy);
                DrawRectangleRec({cell.x + 4, cell.y + 4, cell.width - 8, cell.height - 8}, Fade(GREEN, 0.25f));
                DrawRectangleLinesEx(cell, 3, GREEN);
            }
        }

        // Draw creeps
        for (auto& e : enemies) {
            Vector2 renderPos = {startX + e->position.x, startY + e->position.y};
            DrawCircleV(renderPos, 20, RED);
            DrawText(TextFormat("HP: %i", (int)e->stats.hp), renderPos.x - 15, renderPos.y - 35, 10, WHITE);
        }

        // Debug overlay: if mouse hovering over a board champion, show DPS and estimated TTK
        Vector2 mpos = GetMousePosition();
        bool drewDebug = false;
        (void)drewDebug; // suppress unused warning
        for (auto &c : board) {
            if (c->components.empty()) continue;
            auto tc = dynamic_cast<TransformComponent*>(c->components[0].get());
            if (!tc) continue;
            Vector2 renderPos = {startX + tc->position.x, startY + tc->position.y};
            if (CheckCollisionPointCircle(mpos, renderPos, 32)) {
                // find nearest enemy
                std::shared_ptr<Creep> nearest = nullptr; float nd = 1e9f;
                for (auto &e : enemies) {
                    Vector2 er = {startX + e->position.x, startY + e->position.y};
                    float d = Vector2Distance(er, renderPos);
                    if (d < nd) { nd = d; nearest = e; }
                }
                if (nearest) {
                    float dps = StatRegistry::ComputeDPS(c->stats, nearest->stats);
                    float ttk = StatRegistry::EstimateTTK(c->stats, nearest->stats);
                    DrawRectangle(20, 600, 320, 80, Fade(BLACK, 0.6f));
                    DrawText(TextFormat("Champion: %s", c->name.c_str()), 30, 610, 14, WHITE);
                    DrawText(TextFormat("DPS: %.1f  TTK: %.2fs", dps, ttk), 30, 630, 14, WHITE);
                    drewDebug = true;
                }
                break;
            }
        }

        // Draw projectiles (transform their local position to board render coords)
        for (auto &p : projectiles) {
            Vector2 renderPos = {startX + p->position.x, startY + p->position.y};
            // Draw a short trail in the projectile's movement direction
            Vector2 trailEnd = {renderPos.x - p->velocity.x * 0.03f, renderPos.y - p->velocity.y * 0.03f};
            Color trailColor = p->isMagicDamage ? SKYBLUE : ORANGE;
            DrawLineEx(trailEnd, renderPos, fmaxf(1.0f, p->radius * 0.6f), trailColor);
            if (p->isSlash && slashTexture.id != 0) {
                float iw = (float)slashTexture.width;
                float ih = (float)slashTexture.height;
                float lifeFrac = fmaxf(0.0f, p->lifetime / 0.2f);
                float baseScale = (p->areaRadius > 0.0f) ? (p->areaRadius * 1.0f / ih) : (p->radius * 0.9f / ih);
                float scale = baseScale * (1.0f + 0.16f * (1.0f - lifeFrac));
                Rectangle src = {0, 0, iw, ih};
                Rectangle dst = {renderPos.x - (iw*scale)/2.0f, renderPos.y - (ih*scale)/2.0f, iw*scale, ih*scale};
                float deg = p->rotation * 180.0f / PI;
                // Stronger glow for ultimates
                Color glow = p->areaRadius > 0.0f ? Fade(SKYBLUE, 0.28f * (1.0f - lifeFrac)) : Fade(GOLD, 0.16f * (1.0f - lifeFrac));
                DrawCircleV(renderPos, (iw*scale)/2.0f * 0.7f, glow);
                DrawTexturePro(slashTexture, src, dst, {iw*scale/2.0f, ih*scale/2.0f}, deg, WHITE);
            } else {
                // Draw main projectile using its champion-unique color with a small bright core
                DrawCircleV(renderPos, p->radius + 2.0f, p->projectileColor);
                DrawCircleV(renderPos, p->radius * 0.5f, WHITE);
                if (p->areaRadius > 0.0f) {
                    // Stronger glow for ultimates
                    DrawCircleV(renderPos, p->areaRadius * 0.7f, Fade(SKYBLUE, 0.18f));
                    DrawCircleLines((int)renderPos.x, (int)renderPos.y, p->areaRadius, Fade(p->projectileColor, 0.5f));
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

        // Draw damage popups
        for (auto &dp : damagePopups) {
            float t = dp.life / dp.duration;
            Vector2 pos = {startX + dp.position.x, startY + dp.position.y - t * 30.0f};
            Color col = dp.isMagic ? Fade(SKYBLUE, 1.0f - t) : Fade(ORANGE, 1.0f - t);
            DrawText(TextFormat("%i", dp.value), (int)pos.x, (int)pos.y, 16, col);
        }

        DrawShopUI();
         // Vẽ Bench UI
        DrawBench();
        DrawText(phase == GamePhase::PREPARATION_PHASE ? "PHASE: PREP" : "PHASE: COMBAT", 1100, 10, 20, WHITE);
        // Display gold, HP, and level in the upper-right corner
        DrawText(TextFormat("Gold: %i", shop.gold), 1100, 40, 18, YELLOW);
        if (lastInterestAwarded > 0) DrawText(TextFormat("(+%i)", lastInterestAwarded), 1180, 40, 14, SKYBLUE);
        DrawText(TextFormat("HP: %i", playerHP), 1100, 65, 18, RED);
        DrawText(TextFormat("Lv %i  XP: %i/%i", playerLevel, playerXP, xpToNextLevel), 1100, 90, 15, WHITE);
        // Draw trait synergy UI
        DrawSynergyUI();

        EndDrawing();
    }

    void Run() {
        while (!WindowShouldClose()) {
            float dt = GetFrameTime();
            HandleInput();

            if (phase == GamePhase::COMBAT_PHASE) {
                UpdateCombat(dt);
            }

            Draw();
        }
        CloseWindow();
    }
};
