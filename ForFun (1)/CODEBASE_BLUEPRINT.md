# TFT-Like Game - C++ Codebase Blueprint

## Overview
A Teamfight Tactics (TFT) inspired tower defense game built with C++17 and raylib. Players recruit champions, place them on a grid, and fight against waves of creeps. The game features:
- Dynamic shop with cost-based champion pools
- Champion leveling, merging (3→1 star-up), and trait bonuses
- Turn-based combat with projectile attacks and area-of-effect ultimates
- Wave scaling (difficulty increases per round)
- Economic system (gold, interest, XP progression)
- Damage popups with color-coding (physical=ORANGE, magic=SKYBLUE)
- Melee slash visuals with rotation towards targets
- Star upgrade visuals for 2-star/3-star champions (silver/gold tint + aura)
- Shop trait-completion preview highlights
- Creep icon rendering, next-wave creep preview, HP heart bar, hit flash, death bursts, and screen shake
- Creep aggro system (creeps attack nearby champions)
- Multiple map layouts (3 paths with different obstacle patterns)

---

## File Structure & Responsibilities

```
Root/
├── source/
│   ├── Main.cpp           — Entry point
│   ├── playtest.cpp       — Headless balance testing (DPS/TTK calculations)
│   └── Main_test.cpp      — Test harness / development runner
├── include/
│   ├── Champion.h         — Champion base class (Attack, CastUltimate, etc.)
│   ├── Component.h        — Enums, constants, Stats struct, base Component
│   ├── Entity.h           — Entity, Creep (+ 15 subclasses), Projectile, DamagePopup
│   ├── Stats.h            — StatRegistry (40 champions), DPS/TTK helpers
│   ├── GameEngine.h       — Game loop, input, wave spawning, rendering, visual effects
│   ├── TftGame.h          — ShopManager, TraitManager, ShopItem
│   └── Champions/
│       ├── AllChampions.h — All 40 champion subclasses used by the current game
│       ├── Rangers.h      — Older grouped champion header
│       ├── Warriors.h     — Older grouped champion header
│       ├── Mages.h        — Older grouped champion header
│       ├── Tanks.h        — Older grouped champion header
│       └── Ionia.h        — Older grouped champion header
```

> **Note:** `Champion.h` was extracted from `Entity.h` as a dedicated base class file. All champion subclasses now live in `include/Champions/` subdirectory and include `Champion.h` from the shared include path.

---

## File Details

### 1. **Component.h** — Foundation / Config
**Purpose**: Base classes, enums, constants, and utility types.

**Key Contents**:
- **Enums**:
  - `GamePhase`: PREPARATION_PHASE (shop/bench), COMBAT_PHASE (waves)
  - `Trait`: IONIA, TANK, MAGE, RANGER, WARRIOR
  - `CreepType`: NORMAL, BOSS
- **Constants**:
  - `TILE_SIZE = 80` (grid cell size in pixels)
  - `GRID_WIDTH = 12`, `GRID_HEIGHT = 6` (board dimensions)
- **Struct `Stats`**: Champion/creep statistics
  - `hp`, `maxHp`: Health and max health
  - `ad`: physical attack power
  - `magicPower`: magic/spell damage
  - `range`: attack range in tiles
  - `mana`, `maxMana`: ability resource
  - `attackSpeed`: attacks per second
  - `attackTimer`: internal cooldown tracker
  - `physicalResist`, `magicResist`: damage reduction
- **Class `Component`**: Abstract base for entity systems (pure virtual Update/Draw)
- **Class `TransformComponent`**: Stores `position` (world pixels) and `gridPos`

**Modification Points**:
- Add new traits → extend `Trait` enum
- Adjust board size → modify `GRID_WIDTH` / `GRID_HEIGHT`
- Add new stats (e.g., lifesteal, critChance) → extend `Stats` struct

---

### 2. **Entity.h** — Core Entities (~187 lines after bugfix cleanup)
**Purpose**: Entity base, Creep hierarchy, Projectile, DamagePopup.

#### `Entity` (base)
- `components`: vector of owned `Component` unique_ptrs
- `name`, `isAlive`
- Virtual `Update(dt)` and `Draw()`

#### `Creep` (extends Entity)
- **Fields**:
  - `stats`: hp, damage, resistances
  - `waypoints`, `currentWaypoint`, `speed`: pathfinding state
  - `type`: NORMAL or BOSS
  - `goldReward`, `damageToPlayer`
  - `statusEffects`: vector of `StatusEffect` (Stun/Slow/Burn)
  - `icon`: Texture2D for rendering
  - `aggroDetectionRadius` (150px), `aggroTarget`, `aggroAttackTimer`, `aggroAttackSpeed` (1.0/s), `aggroDamage` (15): aggro system fields
- **`Update(dt)`**:
  1. Process status effects (stun blocks movement)
  2. If `aggroTarget` alive → stay in place, continue attacking
  3. Else → pathfind along `waypoints`, advance `currentWaypoint` when within 5px
- **Aggro helpers**: `SetAggroTarget(Entity*)`, `ClearAggroTarget()`
- **`Attack(dt)`**: fires projectile at aggro target (300 px/s, 6 radius)

**15 normal Creep subclasses** (all define base stats and speed in constructor):
`Wolf`, `Spider`, `Slime`, `Skeleton`, `Brute`, `ArcherCreep`, `Goblin`, `Orc`, `Troll`, `Elemental`, `Phantom`, `Dragon`, `Bandit`, `Warg`, `Golem`

#### `Projectile` (extends Entity)
- `position`, `velocity`: movement
- `radius`: collision sphere size
- `damage`: per-hit damage
- `areaRadius`: AoE size (0 = single-target)
- `lifetime`: auto-expire timer
- `applyFreeze`, `freezeDuration`: crowd control on hit
- `isSlash`: melee visual flag
- `rotation`: sprite orientation (radians)
- `isMagicDamage`: affects popup color
- `Update(dt)`: applies velocity, decrements lifetime

#### `DamagePopup`
- Floating UI number above the hit point
- `position`, `value`, `life`, `duration`, `isMagic`, `isHeal`
- Color: SKYBLUE for magic, ORANGE for physical, LIME for healing

**Modification Points**:
- Add creep variants → subclass `Creep`, set stats/speed in constructor
- Add status effects (burn, slow) → add timer fields to Creep, handle in `Update`
- New projectile behavior → add flags/fields to `Projectile`, handle in `GameEngine::UpdateCombat`

---

### 3. **Stats.h** — Stat Registry & Calculations
**Purpose**: Centralized champion base stats and damage calculation utilities.

**Namespace `StatRegistry`**:
- **`GetChampionBaseStats(name)`** → `Stats`:
  - Single source of truth for all 40 champion stats
  - Falls back to generic defaults if name not found
  - **Always update here when tuning stats** — do not hardcode in constructors
- **Helpers**:
  - `EffectivePhysicalPerHit(attacker, target)`: AD × (100 / (100 + physResist))
  - `EffectiveMagicPerHit(attacker, target)`: magicPower × (100 / (100 + magicResist))
  - `ComputeDPS(attacker, target)`: (phys + magic) × attackSpeed
  - `EstimateTTK(attacker, target)`: target.hp / DPS

**All 40 registered champions**:
Ashe, Garen, Annie, Nidalee, Olaf, Warwick, Maokai, Kassadin, TwistedFate, Vi, Tristana, Ziggs, Caitlyn, Irelia, Lux, Leona, Vayne, Ezreal, Sona, KhaZix, Gangplank, Shyvana, Sett, Diana, Jinx, Morgana, Riven, Katarina, Nocturne, Veigar, Zed, Yasuo, Draven, Thresh, Ahri, Jax, AurelionSol, Kayle, Lillia, Samira

**Modification Points**:
- Tune any champion → edit the static table in `GetChampionBaseStats()`
- Add new champion → add row to table, create subclass in `Champions/`
- Add stat types → extend `Stats` struct here and add helper formulas

---

### 4. **Champion.h** — Champion Base Class
**Purpose**: Playable unit base; handles auto-attack logic and ultimate dispatch.

**Key Fields**:
- `stats`: `Stats` instance (loaded from registry if zeros passed)
- `championName`: string identifier
- `isMelee`: auto-set if `stats.range <= 1.6f` tiles
- `cost`: shop purchase cost (1–5 gold)
- `starLevel`: upgrade tier (1, 2, 3)
- `traits`: `std::vector<Trait>`
- `icon`: `Texture2D` artwork
- `iconPath`: asset file path string
- `target`: `Entity*` (AI target pointer, reserved for future targeting logic)
- `hitFlashTimer`: short white flash timer after a creep projectile/proximity hit

**Constructor**:
- Loads stats from `StatRegistry::GetChampionBaseStats(name)` if incoming stats are zeroed
- Auto-sets `isMelee` based on range
- Defers texture loading until window is ready (`LoadIcon()`)

**Key Methods**:
- `Attack(dt, enemies)` → `std::vector<std::unique_ptr<Projectile>>`:
  - **Melee branch**: finds nearest enemy within range, spawns AoE slash (areaRadius=14, lifetime=0.12s, oriented toward target), gains 10 mana, triggers ultimate if mana full
  - **Ranged branch**: finds closest enemy within range, calculates AD+magic damage with resistance mitigation, spawns single-target projectile with velocity toward target, sets `isMagicDamage` based on dominant contribution
  - Both branches: `stats.attackTimer` resets, mana auto-triggers `CastUltimateProjectiles()` at `maxMana`
- `CastUltimate(enemies)`: legacy immediate-effect override (kept for compatibility)
- `CastUltimateProjectiles()` → `std::vector<std::unique_ptr<Projectile>>`: virtual, overridden per champion; default delegates to legacy CastUltimate
- `LoadIcon()`: deferred texture load (call after window ready)

---

### 5. **Champions/** — Champion Subclasses (40 total)

Each subclass:
- Calls `Champion(name, stats, cost, {traits}, iconPath)` in constructor
- Overrides `CastUltimateProjectiles()` (and sometimes `CastUltimate()` for legacy immediate effects)
- Sets `isMelee = true` explicitly for melee units (as a safety override)

`include/Champions/AllChampions.h` is the active aggregate header and contains all 40 champion subclasses. The older grouped headers (`Rangers.h`, `Warriors.h`, `Mages.h`, `Tanks.h`, `Ionia.h`) still exist, but `GameEngine.h` includes `AllChampions.h` for the current shop/factory list.

**Notable champion behaviors**:
- **Ashe**: pierce projectile with freeze (applyFreeze=true, freezeDuration=2s)
- **Caitlyn**: single-target burst on highest-HP enemy
- **Jinx**: rocket AoE centered on highest-HP enemy
- **Lux**: long-range piercing beam (vel.x=900, lifetime=0.6s)
- **Annie**: short-range AoE + freezeTimer on enemies
- **Diana**: overrides `Attack()` to do melee slash despite being in Mage category
- **Zed**: ult deals 4× AD to highest-HP enemy (physical)
- **Yasuo**: ult is a wind projectile (magic, travels across board)
- **Ezreal**: ult hits all enemies with magic damage (no projectile spawned, legacy only)
- **Draven**: ult hits 3 nearest enemies sorted by HP (physical, range 300)

**Adding a new champion**:
1. Add stats row to `StatRegistry` in `Stats.h`
2. Create subclass in the appropriate `Champions/X.h` file:
   ```cpp
   class MyHero : public Champion {
   public:
       MyHero() : Champion("MyHero", {}, cost, {Trait::WARRIOR}, "assets/MyHero.png") { isMelee = true; }
       std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override { ... }
   };
   ```
3. Register it in `Game()` with `RegisterChampion<MyHero>("MyHero", cost)`. This creates the factory lambda and adds the shop prototype from one catalog-style call.

---

### 6. **TftGame.h** — Shop & Traits

**`struct ShopItem`**: links `champion` (prototype pointer), `name`, `cost`

**`class TraitManager`**:
- `ApplyBuffs(board)`: counts trait occurrences on board, applies threshold bonuses
  - Example: 3+ Ionia → all Ionia champions +50% AD
- Extend here for new synergy thresholds

**`class ShopManager`**:
- `gold`: player currency (starts at 10)
- `xp`: currently tracked but unused for level-gating
- `pool`: champion prototype pool, partitioned by cost tier (1–5). The current game clears and rebuilds it from `Game::RegisterChampion<T>()` so factory registration and shop prototypes stay aligned.
- `Reroll(currentShop, playerLevel)`: fills 5 slots using level-based cost-tier odds:
  - Level 1: 80% cost-1, 20% cost-2
  - Level 2: 60% cost-1, 30% cost-2, 10% cost-3
  - Level 3: 40% cost-1, 35% cost-2, 20% cost-3, 5% cost-4
  - Level 4: 25% cost-1, 35% cost-2, 30% cost-3, 10% cost-4
  - Level 5+: 15% cost-1, 30% cost-2, 35% cost-3, 20% cost-4
  - **NOTE**: Gold deduction is handled by caller (`HandleInput`), NOT inside `Reroll()`.
- `BuyXP()`: -4 gold, +4 XP (called from GameEngine button handler)

**Interest formula** (applied at wave end in `GameEngine::UpdateCombat`):
```cpp
lastInterestAwarded = std::min(5, shop.gold / 10);
shop.gold += lastInterestAwarded;
```

**Modification Points**:
- Add champion → add one `RegisterChampion<T>()` call in `Game()`; avoid separately editing a factory and shop pool entry when possible.
- Add trait effect → extend `TraitManager::ApplyBuffs()`
- Adjust shop odds → edit level-tier percentages in `Reroll()`
- Change reroll cost → find `gold -= 2` in `GameEngine.h`

---

### 7. **GameEngine.h** — Main Game Loop, UI, and Visual Effects
**Purpose**: The `Game` class that owns all state and drives every subsystem.

**Key private fields**:
- `phase`: PREPARATION_PHASE / COMBAT_PHASE
- `bench`, `board`: `vector<shared_ptr<Champion>>`
- `enemies`: `vector<shared_ptr<Creep>>`
- `shop` (ShopManager), `traits` (TraitManager), `currentShop`
- `champFactory`: `unordered_map<string, function<Champion*()>>` (replaces old if-chain)
- `draggingChamp`, `draggingBenchIndex`: drag-drop state
- `mapIndex`: active map (0–2)
- `boardOccupied[GRID_HEIGHT][GRID_WIDTH]`: occupancy grid
- `pathCells`, `pathLayouts` (3 layouts), `obstacleLayouts`, `obstacleCells`
- `playerHP`, `waveNumber`, `creepsToSpawn`, `creepsSpawned`, `spawnTimer`, `spawnInterval`
- `hpPerWaveMultiplier` (1.08), `resistPerWaveAdd` (3.0), `initialWaveHpMultiplier` (0.77)
- `playerLevel`, `playerXP`, `xpToNextLevel`
- `projectiles`: `vector<unique_ptr<Projectile>>`
- `mergeEffects`, `damagePopups`: visual feedback lists
- Textures: `wolfTexture`, `bossTexture`, `obstacleIcon`, `slashTexture`

**Key methods**:

`InstantiateChampionByName(name)` → `Champion*`:
- Factory function using `unordered_map` lookup over 40 champion names
- Returns heap-allocated champion (caller wraps in shared_ptr)
- `RegisterChampion<T>(name, cost)`: adds the factory lambda and the shop prototype together.
- `creepIcons`: generated/loaded texture registry used by creep spawning, drawing, and next-wave preview.

`TryMergeByName(name, star)`:
- While ≥ 3 copies of (name, star) exist → remove 2 extras, upgrade base: `starLevel++`, `ad *= 2`, `hp *= 2`, `maxHp *= 2`
- Spawns `MergeEffect` at base position, supports chain merges

`HandleInput()`:
- Reroll button (costs 2 gold), Buy XP button (costs 4 gold)
- Map navigation buttons (← / →)
- Start Combat button (PREPARATION → COMBAT)
- Shop click → buy champion, place on bench, trigger `TryMergeByName`
- Drag from bench: click on champion circle to begin drag
- Drop to board: on release, validates cell (not path, not obstacle, not occupied) → places champion, triggers merge check

`UpdateCombat(dt)`:
- Spawns creeps from deterministic `CreepNameForWaveSlot()` preview data; applies wave HP/resist scaling
- Validates aggro targets (clears dangling pointers to dead champions)
- Processes champion attacks → collects projectiles
- Updates projectile positions, handles collision/lifetime expiry, applies AoE damage, spawns color-coded popups
- Applies champion hit flashes and screen shake when champions/player take damage
- Adds creep death burst/dissolve effects and boss-death screen shake before removing dead creeps
- Updates creep movement and aggro detection (`FindNearestChampionToCreep`)
- Handles creep reaching path end → player takes damage, remove creep
- Wave complete (all creeps dead/escaped) → award gold interest, increment wave, reset state, return to PREPARATION

`Draw()`:
- Draws grid, path cells (highlighted), obstacles
- Draws champions on board (icon, health bar, mana bar, star indicators, 2-star/3-star tint/aura, hit flash)
- Draws bench champions with matching star tint/aura
- Draws shop items with cost/border color and trait-threshold completion highlights
- Draws projectiles (slash visuals with rotation + glow, ranged orbs)
- Draws creeps using their `icon` texture instead of red-circle placeholders
- Draws damage popups (fade out over lifetime, outlined, color-coded by physical/magic/heal)
- Draws merge effects and creep death effects
- Draws HUD: gold, heart HP bar, level, interest preview, traits, item panel
- Draws next-wave creep icons beside the Ready button during preparation

`SetMapLayout(index)`: loads path/obstacle cell lists, resets board occupancy and enemy state

`IsChampionInFrontlineZone(champ)`: returns true if champion is within 120px of any path cell (used for frontline designation logic)

`FindNearestChampionToCreep(creep, maxDist)`: returns closest `Champion*` on board within maxDist

---

### 8. **Main.cpp** — Entry Point
```cpp
#include "GameEngine.h"
int main() { Game game; game.Run(); return 0; }
```

### 9. **playtest.cpp** — Headless Balance Testing
- Uses only `Stats.h` (no raylib dependency for UI)
- Reports per-champion: effective damage (phys+magic), DPS, TTK, hits-to-kill
- Run with `.\playtest.exe` from the project directory

---

## Data Flow & Architecture

### Inheritance Hierarchy
```
Entity
├── Creep  (+ 15 normal subclasses: Wolf, Spider, Slime, ...)
├── Champion  (Champion.h)
│   ├── Rangers: Ashe, Caitlyn, Jinx, Vayne, Ezreal, Draven
│   ├── Warriors: Garen, Sett, Zed, Yasuo, Riven
│   ├── Mages: Diana, Lux, Annie, Sona, Morgana
│   ├── Tanks: Leona, Thresh
│   └── Ionia: Irelia, Katarina
└── Projectile
```

### Game Loop
```
Game::Run()
└── while (!WindowShouldClose())
    ├── dt = GetFrameTime()
    ├── HandleInput()
    ├── if COMBAT_PHASE → UpdateCombat(dt)
    └── Draw()
```

### Champion Attack Flow
```
Champion::Attack(dt, enemies)
├── isMelee?
│   ├── Any enemy in range? → attackTimer += dt
│   │   ├── Timer expired?
│   │   │   ├── Spawn AoE slash Projectile (areaRadius=14, lifetime=0.12s)
│   │   │   ├── Orient rotation toward nearest enemy
│   │   │   ├── stats.mana += 10
│   │   │   ├── mana >= maxMana? → CastUltimateProjectiles() → append to out
│   │   │   └── return out
│   │   └── return {}
│   └── return {}
└── ranged:
    ├── Find closest enemy in range
    ├── attackTimer += dt → expired?
    │   ├── Calculate physPart + magPart (with resist mitigation)
    │   ├── Spawn directional Projectile (velocity 500px/s)
    │   ├── p->isMagicDamage = (magPart > physPart)
    │   ├── stats.mana += 10
    │   ├── mana >= maxMana? → CastUltimateProjectiles() → append
    │   └── return projectiles
    └── return {}
```

### Projectile Resolution (UpdateCombat)
```
for each projectile:
    if lifetime <= 0 OR hits target:
        for each enemy within areaRadius (or direct hit):
            enemy.hp -= projectile.damage
            spawn DamagePopup(damage, position, isMagicDamage)
            if applyFreeze: add Stun status effect to enemy
        remove projectile
```

### Wave Transition
```
all enemies dead or escaped:
    interest = min(5, gold / 10)
    gold += interest
    waveNumber++
    creepsToSpawn = 10 + (waveNumber - 1) * 2
    hp/resist scaling applied to next wave spawns
    phase = PREPARATION_PHASE
    shop.Reroll(currentShop, playerLevel)  // NOTE: no gold deducted here
```

---

## Key Configuration Points

### Difficulty Knobs (GameEngine.h)
```cpp
int creepsToSpawn = 8;               // base count (grows +2/wave, starts at 10 after wave 1)
float hpPerWaveMultiplier = 1.10f;   // +10% HP per wave (round multiplier)
float resistPerWaveAdd = 3.0f;       // +3 phys & magic resist per wave
float initialWaveHpMultiplier = 0.77f; // wave 1 HP scalar
float spawnInterval = 2.0f;          // seconds between creep spawns
```

Additional recent adjustments applied in code:
- Base buff: spawned creeps receive an immediate 20% increase to HP, AD, and resists (applied before per-round scaling).
- Aggro attack speed scaling: creeps' attack rate is scaled by round using multiplier formula `1.5 + 0.25 * waveNumber` (applied as attacks-per-second multiplier).

### Merge Scaling (TryMergeByName)
```cpp
base->starLevel = star + 1;
base->stats.ad *= 2.0f;
base->stats.hp *= 2.0f;
base->stats.maxHp *= 2.0f;  // fixed: now updated so health bars stay correct
```

### Shop Cost Tier Odds
| Level | Cost-1 | Cost-2 | Cost-3 | Cost-4 |
|-------|--------|--------|--------|--------|
| 1     | 80%    | 20%    | 0%     | 0%     |
| 2     | 60%    | 30%    | 10%    | 0%     |
| 3     | 40%    | 35%    | 20%    | 5%     |
| 4     | 25%    | 35%    | 30%    | 10%    |
| 5+    | 15%    | 30%    | 35%    | 20%    |

### Melee Detection
```cpp
isMelee = (stats.range <= 1.6f);  // set in Champion constructor
```

---

## 🚀 Performance Optimizations (Session #1)

The following optimizations were implemented to reduce lag during gameplay:

### 1. Removed Debug `std::cout` from Hot Combat Path
- **File**: `include/Champion.h` - Ranged attack method
- **Before**: Every champion attack printed `[DEBUG] <name> fired projectile (damage=...)` to console
- **Impact**: Console I/O is extremely slow; was blocking the render thread on every single attack
- **Fix**: Removed the debug print statement entirely

### 2. O(1) Path Cell Lookup via `PathGrid`
- **File**: `include/GameEngine.h`
- **Before**: `IsPathCell(gx, gy)` iterated the entire `pathCells` vector (up to 22 entries) every call. Called **60+ times per frame** (once per grid cell in render loop + drag operations)
- **After**: Added `PathGrid` struct with a 2D boolean grid `cells[GRID_HEIGHT][GRID_WIDTH]`. Built once in `SetMapLayout()`. `IsPathCell` is now a simple array lookup
- **Helper function**: `DistSq(a, b)` added for distance-squared comparisons to avoid expensive `sqrt()` when full distance isn't needed

### 3. Fixed Duplicate `#pragma once` in Entity.h
- Was causing a compiler warning/error

---

## 🐛 Garen (Melee Champions) Not Dealing Damage - FIXED

- **File**: `include/Champion.h` - `Attack()` melee branch
- **Root cause**: The melee slash was spawned at `championPos + dir * 28px` (28 pixels ahead of champion). Garen has range = 1 tile (80px). With the slash at 28px and AoE radius 44px, the effective reach was only 72px — **missing the enemy** at 80px
- **Fix**: Changed slash position from offset-ahead to **centered on the target** (`target->position`). Increased areaRadius from 44px to 52px for safety. Now all melee attacks hit their intended target

---

## 💰 End-of-Round Gold Reward - IMPROVED

- **File**: `include/GameEngine.h` - `EndCombatRound()`
- **Before**: Only gave interest (1g per 10g saved, max 5)
- **After**: Gives **5 base gold** + **0-5 bonus gold** (random) + **interest** (1g per 10g saved, max 5)
- Total per round: **5 to 15 gold** depending on savings
- Matches TFT economy mechanics

---

## 📦 Expanded Item System (36+ Items)

### 8 Base Components (drop from creeps):
| Item | Effect |
|------|--------|
| B.F. Sword | +15 AD |
| Recurve Bow | +20% AS |
| Needlessly Large Rod | +20 AP |
| Chainmail | +120 HP |
| Negatron Cloak | +80 HP, +5 AP |
| Giant's Belt | +200 HP |
| Tear of the Goddess | +10 AP, +3 AD |
| Spatula | +50 HP, +5 AP |

### 28 Combined Items (press C to combine 2 items):
| Category | Items |
|----------|-------|
| **Offensive** | Infinity Edge, Bloodthirster, Deathblade, Hextech Gunblade, Spear of Shojin |
| **Attack Speed** | Guinsoo's Rageblade, Runaan's Hurricane, Statikk Shiv, Rapid Firecannon, Titan's Resolve, Giant Slayer |
| **Ability Power** | Rabadon's Deathcap, Morellonomicon, Zhonya's Hourglass, Luden's Echo, Jeweled Gauntlet, Ionic Spark |
| **Defensive** | Warmog's Armor, Bramble Vest, Sunfire Cape, Frozen Heart, Guardian Angel |
| **HP/Belt** | Redemption, Zephyr, Gargoyle Stoneplate |
| **Tear** | Archangel's Staff, Chalice of Power, Hand of Justice, Blue Buff |
| **Cloak** | Dragon's Claw, Quicksilver |
| **Spatula** | Force of Nature, Youmuu's Ghostblade, Mage Hat, Knight's Vow, Frozen Mallet |

- **File**: `include/GameItemMerge.h` - Updated `GetBaseComponentPool()` and `GetCombineRecipes()`

---

## Known Issues & Debt

1. **Stat duplication** — Stats are defined both in champion subclass constructors AND in `StatRegistry`. The constructor stats shadow registry stats unless hp==0. Prefer passing `{}` or `{0}` in constructors and relying fully on the registry.
2. **`TransformComponent` position vs board grid** — Champions on board use local tile coordinates (e.g., `gx*80`), while creeps use world pixel coordinates. Coordinate spaces are inconsistent; rendering compensates with `startX/startY` offsets but bugs can arise.
3. **`aggroTarget` not cleared on champion death** — creeps may lock onto a dead champion and stop moving. Partially mitigated by aggro validation loop at start of `UpdateCombat`.
4. **`CastUltimate` (legacy) vs `CastUltimateProjectiles`** — two parallel APIs exist; several champions only implement one. Gradually consolidate to the projectile API.
5. **`rand()` without modular bias correction** — `rand() % 15` has slight bias for non-power-of-two moduli; acceptable for gameplay but worth noting.
6. **All champion `.h` files in `Champions/` include `../Champion.h`** — if the directory structure changes, all paths break.
7. **Shop prototype lifetime** — `ShopItem::champion` pointers are still heap-allocated prototypes and are not deleted on shutdown. The pool is now rebuilt through `RegisterChampion<T>()`, but ownership cleanup is still missing.

### ✅ Fixed Issues (from original debt list)
- **`maxHp` not updated on merge** — FIXED: `TryMergeByName` now doubles `stats.maxHp` alongside `stats.hp`
- **`InstantiateChampionByName` if-chain** — FIXED: replaced 20-way if/else with `std::unordered_map` factory

---

## Extension Points

### Adding a New Champion
1. Add stats row to `StatRegistry::GetChampionBaseStats()` in `Stats.h`
2. Create subclass in `Champions/<trait>.h`:
   ```cpp
   class MyHero : public Champion {
   public:
       MyHero() : Champion("MyHero", {}, cost, {Trait::WARRIOR}, "assets/MyHero.png") { isMelee = true; }
       std::vector<std::unique_ptr<Projectile>> CastUltimateProjectiles() override {
           std::vector<std::unique_ptr<Projectile>> out;
           Vector2 pos = {}; if (!components.empty()) { auto tc = dynamic_cast<TransformComponent*>(components[0].get()); if (tc) pos = tc->position; }
           auto p = std::make_unique<Projectile>(pos, Vector2{0,0}, 0.0f, (int)(stats.ad * 2.5f), 150.0f);
           p->isMagicDamage = false; p->lifetime = 0.35f;
           out.push_back(std::move(p)); stats.mana = 0; return out;
       }
   };
   ```
3. Register factory lambda in `Game()` constructor: `champFactory.emplace("MyHero", []() -> Champion* { return new MyHero(); });`
4. Add `RegisterChampion<MyHero>("MyHero", cost)` to the catalog block in `Game()` so factory creation and the shop prototype are registered together.

### Adding a New Trait
1. Add to `Trait` enum in `Component.h`
2. Implement threshold bonus in `TraitManager::ApplyBuffs()` in `TftGame.h`
3. Assign trait in champion constructor(s)

### Adding a New Creep
1. Subclass `Creep` in `Entity.h`, set stats/speed in constructor
2. Add an icon entry in `LoadCreepIcons()`
3. Add the name to the order in `CreepNameForWaveSlot()`
4. Add a branch in `CreateCreepByName()`

### Adding a New Map Layout
1. Add path cell list to `pathLayouts` in `Game` constructor
2. Add obstacle cell list to `obstacleLayouts`
3. Add name to `mapNames`
(no other changes needed — `SetMapLayout` handles the rest)

### Adjusting Difficulty
- Lower wave HP multiplier: 1.08 → 1.05
- Reduce `creepsToSpawn` growth rate
- Increase `spawnInterval` for more breathing room
- Add more cost-5 champions to reduce early spike power

---

## Compilation & Running

```bash
# Windows (MinGW with raylib DLL)
g++ -std=c++17 -O2 -Iinclude -Llib Main.cpp -lraylib -lopengl32 -lgdi32 -lwinmm -static-libgcc -static-libstdc++ -o TftGame.exe

# Windows (MinGW with static lib)
g++ -std=c++17 -O2 -Iinclude lib/libraylib.a Main.cpp -lopengl32 -lgdi32 -lwinmm -o TftGame.exe

# Headless playtest
g++ -std=c++17 -O2 -Iinclude -Llib playtest.cpp -lraylib -lopengl32 -lgdi32 -lwinmm -o playtest.exe

# Run
.\TftGame.exe

# Test balance
.\playtest.exe
```

**Note:** If `g++` is not in PATH, add MinGW bin directory, e.g.:
```powershell
$env:PATH = 'C:\mingw64\bin;' + $env:PATH
```

---

## Summary Table

| Aspect | File | Key Class / Function |
|--------|------|---------------------|
| Base types & config | Component.h | Enums, Stats, Component, TransformComponent |
| Entities | Entity.h | Entity, Creep (×16), Projectile, DamagePopup |
| Stats & balance | Stats.h | StatRegistry (40 champs), DPS/TTK helpers |
| Champion base | Champion.h | Champion, Attack(), CastUltimateProjectiles() |
| Rangers | Champions/Rangers.h | Ashe, Caitlyn, Jinx, Vayne, Ezreal, Draven |
| Warriors | Champions/Warriors.h | Garen, Sett, Zed, Yasuo, Riven |
| Mages | Champions/Mages.h | Diana, Lux, Annie, Sona, Morgana |
| Tanks | Champions/Tanks.h | Leona, Thresh |
| Ionia | Champions/Ionia.h | Irelia, Katarina |
| Shop & economy | TftGame.h | ShopManager, TraitManager, ShopItem |
| Game loop & visuals | GameEngine.h | Game class, Run/HandleInput/UpdateCombat/Draw, effects, previews |
| Entry point | Main.cpp | main() |
| Balance testing | playtest.cpp | StatRegistry-based DPS/TTK reports |

---

## Best Practices for Modification

1. **Stat tuning** — Always use `Stats.h` registry table. Pass `{}` in constructors so registry is the single source.
2. **New champions** — Copy nearest archetype subclass, override `CastUltimateProjectiles()`, pass `{}` stats, add to registry, then add one `RegisterChampion<T>()` call.
3. **Difficulty** — Adjust multipliers in `GameEngine.h` private fields; do not edit individual creep HP.
4. **`maxHp` on merge** — Already fixed: `TryMergeByName` doubles `stats.maxHp` alongside `stats.hp`.
5. **Coordinate system** — Champions use local tile coords; creeps use world pixel coords. Add `startX/startY` offset when comparing positions across the two systems.
6. **RNG** — Already seeded in `Game()` constructor via `srand(time(nullptr))` (requires `<cstdlib>` which is included).
7. **Testing** — Use a headless balance script (`playtest.cpp`) to verify DPS/TTK after stat changes before GUI testing.
8. **Compilation** — Build with `g++ -std=c++17 -Wall` to catch all warnings. The project compiles with zero warnings.
9. **Gold economy** — `Reroll()` does NOT deduct gold internally. The caller (`HandleInput`) handles gold deduction. This avoids double-deduction bugs.
10. **Visual effects** — Keep transient visuals in small effect structs (`MergeEffect`, `BloodEffect`, `DeathEffect`, `DamagePopup`) and update/remove them in `UpdateCombat()` before drawing.

---

---

## Pointers & Memory Management (how this codebase uses C++ pointers)

This project mixes modern smart pointers for ownership with occasional raw pointers for non-owning references. Below is a concise explanation of patterns used, how to reason about lifetimes, and recommended best-practices for working in this codebase.

- Ownership vs non-ownership
  - `std::unique_ptr<T>` — used for single ownership of heap objects. Example: `components` vector in `Entity` holds `std::unique_ptr<Component>` so each `Entity` exclusively owns its `Component`s and they are automatically deleted when the `Entity` is destroyed.
  - `std::shared_ptr<T>` — used for shared ownership across systems. Example: champions on the `bench` and `board` are stored as `std::shared_ptr<Champion>` so multiple systems (shop, render loop, trait manager) can hold references safely.
  - raw pointer `T*` — used as a non-owning observer/reference. Examples: `Entity* aggroTarget` in `Creep` points to a champion but does not own it. Raw pointers are also used in some Component APIs for convenience.

- How lifetimes are tracked here
  - If an object is stored in a `shared_ptr` container (like `board`), it will stay alive as long as at least one `shared_ptr` points to it.
  - Non-owning raw pointers (`T*`) or references should only point to objects managed elsewhere (usually by `shared_ptr`). Before using a raw pointer you must verify the referred object is still alive (this code does a light check — e.g., clearing `aggroTarget` if the target isn't found on the board).
  - `unique_ptr` frees memory automatically when the owning object is destroyed or when the `unique_ptr` is reset/moved.

- Typical patterns in this codebase
  - Entities own Components: `components` are stored as `std::vector<std::unique_ptr<Component>>`. Component lifetimes are tied to their owner `Entity`.
  - Champions on bench/board: `std::vector<std::shared_ptr<Champion>> bench/board;` — champions survive as long as they're present on bench or board (or referenced elsewhere by `shared_ptr`).
  - Non-owning links: `Creep` stores `Entity* aggroTarget` to avoid creating cyclic `shared_ptr` references. The code validates `aggroTarget` each frame and clears it when the referenced champion is no longer on the board.

- Why use raw pointer for `aggroTarget` instead of `shared_ptr`?
  - Using a `shared_ptr` for both creeps and champions could create ownership cycles or unnecessary reference count churn. `aggroTarget` is transient and should not extend the lifetime of a champion — a raw pointer is appropriate provided we validate it before use.

- How to manage without dangling pointers
  - Prefer `std::weak_ptr<T>` for non-owning references when both sides use `shared_ptr`. `weak_ptr` can be locked to produce a `shared_ptr` that is null if the object already expired.
  - If you must use raw pointers (`T*`), ensure the owner (`shared_ptr`) clears or invalidates them immediately when removing the object. This code already validates `aggroTarget` at the start of each combat update loop.

- How to know when an object is removed from memory
  - For `unique_ptr`: when the owning `unique_ptr` is destroyed/reset/moved, destructor runs — there's no external notification; you must design code so other subsystems don't hold raw pointers to the object.
  - For `shared_ptr`: the object is removed when the last `shared_ptr` reference count reaches zero. If you have `weak_ptr`s, `weak_ptr::expired()` returns true when the object is gone, and `weak_ptr::lock()` returns an empty `shared_ptr`.

- Suggested refactor for safety
  - Replace non-owning raw pointers which reference shared objects with `std::weak_ptr<T>`:
    - Change `Entity* aggroTarget` to `std::weak_ptr<Entity> aggroTargetRef` and store a `shared_ptr` to the champion in the creep when you set aggro.
    - When using the target, call `auto targetLocked = aggroTargetRef.lock(); if (targetLocked) { /* safe to use */ } else { ClearAggroTarget(); }`
  - Use `weak_ptr` for observer relationships (status displays, UI overlays) that do not own the target.

- Small checklist when adding code that references other objects:
  1. Decide ownership. Should this pointer extend lifetime? If yes, use `shared_ptr`.
  2. If you don't want to extend lifetime, use `weak_ptr` or raw pointer plus validation.
  3. Avoid raw pointer storing across frames unless you also update/clear them on remove.
  4. Prefer passing `shared_ptr<T>` by const reference to functions that need temporary ownership.

---

See `docs/PointersGuide.md` for an expanded tutorial and `examples/PointerExamples.cpp` for runnable examples that demonstrate lifetimes, `weak_ptr`, and basic observer patterns.

---

## Additional Developer Notes (recommended refactors & file-splitting)

The codebase currently favors compact headers for quick iteration. For long-term maintenance and to address common bugs (ownership, include cycles, slow compile times), here are pragmatic steps and examples to split and harden the code.

1) Move implementations into .cpp files
  - Create `include/Entity.h` with only class/struct declarations and short inline accessors.
  - Create `src/Entity.cpp` implementing long methods: `Creep::Update`, `Projectile::Update`, `DamagePopup::Update`, etc.
  - Include `Champion.h` only in `src/Entity.cpp` when necessary to avoid circular includes.

2) Champions per-file
  - Each champion gets `include/Champions/<Name>.h` (declaration) and `src/Champions/<Name>.cpp` (implementation).
  - Keep `include/Champions/AllChampions.h` as a convenience header that includes all champion headers, but prefer including only the specific champion header where required.

3) GameEngine responsibilities
  - Keep `GameEngine.h` for the `Game` class declaration but move the bulk of `UpdateCombat`, `Draw`, and helper functions into `src/GameEngine.cpp`.
  - Extract map layout data into `data/maps.h` or JSON files parsed at runtime (helps to tune path/obstacle layouts without recompiling).

4) Pointer ownership & aggro
  - Currently `Creep::aggroTarget` is a raw `Entity*`. Replace with `std::weak_ptr<Champion>`:
    - Store champions on the board as `std::shared_ptr<Champion>` (already done).
    - When a creep selects a target, set `aggroTargetWeak = shared_ptr_to_champ`.
    - When using, lock the weak_ptr and ensure the champion is still alive.
  - Advantage: prevents dangling pointers when champions are removed and clarifies ownership.

5) Coordinate invariants
  - Centralize coordinate conversions in a `BoardUtils` helper with functions:
    - `Vector2 GetBoardCellCenter(int gx, int gy)`
    - `Vector2 WorldToBoardLocal(Vector2 world)`
  - Use these helpers everywhere for consistency (placing champions, spawning projectiles, waypoint calculations).

6) Tests and small harnesses
  - Add `tests/aggro_test.cpp` to validate `FindNearestChampionToCreep` with multiple champion positions (unit tests without raylib dependency).
  - Add `tests/stat_registry_test.cpp` to ensure `StatRegistry::GetChampionBaseStats()` returns expected values and that damage formulas are stable.

7) Quick runtime debugging helpers
  - Add `#define DEBUG_COMBAT` guarded logging for: target acquisition, projectile spawn (who → target), projectile impact (who hit), and creep aggro clear events.
  - Keep these logs off by default for performance.

## Summary

These changes make the codebase easier to navigate and reduce classes of bugs related to ownership, coordinate mismatch, and compile-time coupling. Start by extracting the heaviest translation units (`GameEngine`, `Entity`, `Champions`) to .cpp files and standardizing pointers for aggro targets.

End of Blueprint.

$env:PATH = 'C:\mingw64\bin;' + $env:PATH; g++ -std=c++17 -O2 -Wall Main.cpp -I./include -L./lib -lraylib -lopengl32 -lgdi32 -lwinmm -static-libgcc -static-libstdc++ -o TftGame.exe 2>&1; $LASTEXITCODE

## Recent Gameplay Behaviour Changes

The following gameplay tweaks were implemented to make creep behavior more tactical and to rebalance rewards:

- Visual polish added in `GameEngine.h` / `Champion.h`:
  - 2-star champions draw with a silver tint/aura; 3-star champions draw with a gold tint/aura and extra sparkle particles.
  - Shop items call `ShopTraitCompletion()` and highlight champions that would complete the next trait threshold if bought/fielded.
  - Creeps now draw their `icon` texture. Missing type-specific art is covered by generated fallback icons from `LoadCreepIcons()`.
  - The Ready button area previews the next five creep types using the same `CreepNameForWaveSlot()` data used by spawning.
  - Player HP is shown as a heart icon plus a bar, instead of only text.
  - Screen shake triggers when the player takes damage, a champion is hit, or a boss dies.
  - Champion hit flash uses `Champion::hitFlashTimer` and briefly overlays white on damaged champions.
  - Creep death creates a `DeathEffect` burst/dissolve before the creep is removed.
  - Damage numbers are outlined and color-coded: ORANGE physical, SKYBLUE magic, LIME healing.

- Champion/shop data registration changed:
  - `Game::RegisterChampion<T>(name, cost)` now registers both the `champFactory` lambda and the shop prototype entry.
  - The game clears the old `ShopManager::pool` initializer and rebuilds the active shop pool from the registration catalog in `Game()`.
  - This reduces factory/shop drift, but the prototype pointers are still raw owning allocations and should eventually be wrapped or cleaned up.

- Creep attack damage now scales by the champion trait of their target:
  - If the creep attacks a `TANK` trait champion → damage × 1.8
  - If the target is `BRUISER` or `WARRIOR` → damage × 1.5
  - Otherwise → damage × 1.0
  - Implementation: applied in `Creep::Attack()` (see `include/Entity.h`) when creating the attack projectile.

- Creeps no longer chase champions off their path. Behavior now:
  - Creeps always follow their configured `waypoints` (path) to the end.
  - If a creep acquires an aggro target (a nearby champion), it will slow down while attacking but will continue moving along the waypoint path (no off-path chasing).
  - This avoids path divergence and ensures predictable path traversal while enabling simultaneous move+attack.
  - Implementation: `Creep::Update()` reduces move speed while `aggroTarget` is set but continues waypoint advancement (see `include/Entity.h`).

- Gold rewards for killing creeps reduced by 20%:
  - Killing a creep now awards 80% of its `goldReward` (rounded down). This was applied in `Game::UpdateCombat()` where rewards are added to `shop.gold` (see `include/GameEngine.h`).

These notes are intended to guide further tuning. If you'd like different multipliers (e.g., 2.0× for tanks or smaller reductions to gold), I can adjust the constants in `Entity.h` / `GameEngine.h` and re-run quick playtests.
