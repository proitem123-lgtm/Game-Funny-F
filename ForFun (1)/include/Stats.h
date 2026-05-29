#pragma once
#include "Component.h"
#include <cfloat>
#include <string>
#include <map>

namespace StatRegistry {

static Stats GetChampionBaseStats(const std::string &name) {
    // Default empty stats (caller can decide)
    Stats s = {500.0f, 500.0f, 40.0f, 0.0f, 1.0f, 0, 100, 0.8f, 0.0f, 0.0f, 0.0f};
    static std::map<std::string, Stats> table = {
        // === 1-COST (12) — baseline, weak units ===
        // HP ~400-600, AD ~30-50, AP ~0-40, AS ~0.5-0.8
        {"Ashe",        {450,450,45,0,  5.5f,0,100,100.0f,0,20,20}},
        {"Garen",       {700,700,40,0,  1.0f,0,100,0.50f,0,40,40}},
        {"Annie",       {400,400,20,70, 3.0f,0,100,0.65f,0,10,20}},
        {"Nidalee",     {400,400,35,20, 3.0f,0,70,0.70f,0,5,5}},
        {"Olaf",        {650,650,45,0,  1.0f,0,90,0.55f,0,5,5}},
        {"Warwick",     {550,550,40,0,  1.0f,0,80,0.65f,0,5,5}},
        {"Maokai",      {800,800,25,0,  1.0f,0,120,0.45f,0,5,5}},
        {"Kassadin",    {480,480,20,40, 2.0f,0,100,0.60f,0,5,5}},
        {"TwistedFate", {380,380,25,30, 3.5f,0,80,0.75f,0,5,5}},
        {"Vi",          {600,600,50,0,  1.0f,0,90,0.55f,0,5,5}},
        {"Tristana",    {380,380,35,0,  4.0f,0,80,0.85f,0,5,5}},
        {"Ziggs",       {400,400,8, 50, 3.5f,0,80,0.70f,0,5,5}},

        // === 2-COST (10) — moderate stats, ~1.5x stronger ===
        // HP ~550-900, AD ~45-75, AP ~15-60, AS ~0.6-1.0
        {"Caitlyn",     {600,600,65,15, 2.0f,0,125,0.70f,0,25,20}},
        {"Irelia",      {700,700,60,25, 1.5f,0,80,0.85f,0,25,25}},
        {"Lux",         {550,550,25,75, 3.5f,0,100,0.70f,0,20,40}},
        {"Leona",       {1100,1100,40,20,1.0f,0,120,0.60f,0,55,30}},
        {"Vayne",       {500,500,75,5,  4.5f,0,90,1.00f,0,10,10}},
        {"Ezreal",      {550,550,55,30, 3.5f,0,100,0.80f,0,15,25}},
        {"Sona",        {520,520,10,65, 3.0f,0,100,0.60f,0,10,35}},
        {"KhaZix",      {580,580,55,0,  1.0f,0,80,0.80f,0,10,10}},
        {"Gangplank",   {650,650,55,20, 2.0f,0,100,0.65f,0,10,10}},
        {"Shyvana",     {850,850,55,25, 1.0f,0,100,0.70f,0,10,10}},

        // === 3-COST (8) — solid, ~2.0x stronger than 1-cost ===
        // HP ~600-1100, AD ~55-110, AP ~10-95, AS ~0.6-1.0
        {"Sett",        {1100,1100,85,10, 1.5f,0,120,0.65f,0,50,20}},
        {"Diana",       {800,800,50,80,  1.5f,0,90,0.80f,0,40,50}},
        {"Jinx",        {550,550,90,10,  4.0f,0,100,0.95f,0,15,20}},
        {"Morgana",     {650,650,20,100, 3.0f,0,100,0.65f,0,20,55}},
        {"Riven",       {1000,1000,120,10,1.0f,0,100,0.75f,0,50,20}},
        {"Katarina",    {700,700,85,40,  1.5f,0,90,0.90f,0,25,35}},
        {"Nocturne",    {650,650,70,0,   1.0f,0,80,0.90f,0,10,10}},
        {"Veigar",      {550,550,10,110, 3.5f,0,80,0.80f,0,10,10}},

        // === 4-COST (6) — strong, ~3.0x stronger than 1-cost ===
        // HP ~750-1300, AD ~75-140, AP ~10-120, AS ~0.65-1.0
        {"Zed",         {850,850,120,0,  1.0f,0,100,0.90f,0,35,15}},
        {"Yasuo",       {950,950,110,20, 1.2f,0,100,0.80f,0,45,25}},
        {"Draven",      {850,850,150,5,  3.5f,0,100,0.85f,0,30,15}},
        {"Thresh",      {1000,1000,60,35,1.0f,0,100,0.65f,0,65,40}},
        {"Ahri",        {700,700,25,130, 3.5f,0,100,0.85f,0,10,10}},
        {"Jax",         {1050,1050,120,0,1.0f,0,90,0.90f,0,15,15}},

        // === 5-COST (4) — elite, ~4.0-5.0x stronger than 1-cost ===
        // HP ~900-1500, AD ~90-180, AP ~20-160, AS ~0.7-1.2
        {"AurelionSol", {1100,1100,15,160,4.0f,0,120,0.80f,0,20,20}},
        {"Kayle",       {950,950,110,60, 2.0f,0,80,1.30f,0,20,20}},
        {"Lillia",      {1000,1000,15,150,2.5f,0,100,0.85f,0,20,20}},
        {"Samira",      {900,900,140,40, 3.0f,0,100,1.20f,0,20,20}},
    };

    auto it = table.find(name);
    if (it != table.end()) return it->second;
    return s;
}

static float EffectivePhysicalPerHit(const Stats &attacker, const Stats &target) {
    return attacker.ad * (100.0f / (100.0f + target.physicalResist));
}

static float EffectiveMagicPerHit(const Stats &attacker, const Stats &target) {
    return attacker.magicPower * (100.0f / (100.0f + target.magicResist));
}

[[maybe_unused]] static float ComputeDPS(const Stats &attacker, const Stats &target) {
    float phys = EffectivePhysicalPerHit(attacker, target);
    float mag = EffectiveMagicPerHit(attacker, target);
    return (phys + mag) * attacker.attackSpeed;
}

[[maybe_unused]] static float EstimateTTK(const Stats &attacker, const Stats &target) {
    float dps = ComputeDPS(attacker, target);
    if (dps <= 0.0001f) return FLT_MAX;
    return target.hp / dps;
}

} // namespace StatRegistry