// Centralized game tuning constants for easy adjustments
#pragma once

// Creep tuning
static constexpr float DEFAULT_CREEP_AGGRO_DETECTION_RADIUS = 150.0f;
static constexpr float DEFAULT_CREEP_AGGRO_ATTACK_SPEED = 5.0f; // attacks per second (base)
static constexpr float DEFAULT_CREEP_ATTACK_RANGE = 80.0f; // pixels
static constexpr float CREEP_ATTACK_MULTIPLIER_BASE = 1.5f; // base multiplier in formula
static constexpr float CREEP_ATTACK_MULTIPLIER_INC = 0.25f; // per-round increment
static constexpr float DEFAULT_CREEP_BASE_BUFF = 1.20f; // base +20% buff

// Wave / scaling
static constexpr float DEFAULT_HP_PER_WAVE_MULTIPLIER = 1.10f; // +10% HP per wave
static constexpr float DEFAULT_RESIST_PER_WAVE_ADD = 3.0f;
static constexpr float DEFAULT_INITIAL_WAVE_HP_MULTIPLIER = 0.77f;

// Champion tuning
static constexpr float DEFAULT_CHAMP_REGEN_PER_SEC = 1.0f;

// Scoring weights for creep target selection
static constexpr float SCORING_DISTANCE_WEIGHT = 2.4f; // how strongly distance matters (higher = prefer closer)
static constexpr float SCORING_HP_PCT_WEIGHT = 1.2f;   // hp% weight in scoring
static constexpr float SCORING_TANK_PENALTY = -0.6f;   // penalty applied for tank trait
static constexpr float SCORING_TANK_BONUS = 1.2f;      // bonus for tanks for certain strong creeps
static constexpr float SCORING_BRUISER_BONUS = 0.2f;    // small bonus for bruiser/warrior
static constexpr float SCORING_MAGE_PENALTY = -0.1f;    // small penalty for mages

// Item system tuning
static constexpr int MAX_ITEMS_PER_CHAMPION = 3;
// Drop chances expressed as a fraction (0.0 - 1.0)
static constexpr float ITEM_DROP_CHANCE_NORMAL_MIN = 0.05f; // 5%
static constexpr float ITEM_DROP_CHANCE_NORMAL_MAX = 0.10f; // 10%
static constexpr float ITEM_DROP_CHANCE_BOSS = 0.50f; // 50%
// UI layout for item panel
static constexpr int ITEM_PANEL_WIDTH = 300; // px width of the left panel for items
static constexpr int ITEM_ICON_SIZE = 56; // size of item's icon square
static constexpr int ITEM_PANEL_COLS = 2; // columns in the item panel
static constexpr int ITEM_PANEL_PADDING = 8; // padding between items
