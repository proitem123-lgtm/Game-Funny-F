#ifndef COMPONENT_H
#define COMPONENT_H

#include "raylib.h"
#include "raymath.h"
#include <vector>
#include <memory>
#include <string>
#include <map>
#include <iostream>
#include <algorithm>

// --- Cấu hình ---
const int TILE_SIZE = 80;
const int GRID_WIDTH = 12;
const int GRID_HEIGHT = 6;

enum class GamePhase { PREPARATION_PHASE, COMBAT_PHASE };
enum class Trait { 
    IONIA, TANK, MAGE, RANGER, WARRIOR,  // existing
    ASSASSIN, BRUISER, SORCERER, MYSTIC, DIVINE, // new classes
    SHADOW, FORTUNE, REBEL, INVOKER, SHAPESHIFTER, // new origins
    BEAST, DRAGON, FAE, DARKSTAR, TECH  // more variety
};
enum class CreepType { NORMAL, BOSS };

// Chỉ số tách riêng
struct Stats {
    float hp;
    float maxHp;
    float ad;
    float magicPower;
    float range;
    int mana;
    int maxMana;
    float attackSpeed; // s/đòn
    float attackTimer;
    float physicalResist = 0.0f;
    float magicResist = 0.0f;
};

// --- Hệ thống Component ---
class Component {
public:
    virtual ~Component() = default;
    virtual void Update(float dt) = 0;
    virtual void Draw() = 0;
};

// Component vị trí
class TransformComponent : public Component {
public:
    Vector2 position;
    Vector2 gridPos;
    TransformComponent(Vector2 pos) : position(pos) {}
    void Update(float dt) override {}
    void Draw() override {}
};

#endif // COMPONENT_H