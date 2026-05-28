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
        // === 1-COST (12) ===
        {"Ashe",        {500,500,55,0,  5.5f,0,100,1.1f,0,35,35}},
        {"Garen",       {800,800,45,0,  1.0f,0,100,0.55f,0,60,60}},
        {"Annie",       {480,480,25,90, 3.0f,0,100,0.8f,0,10,30}},
        {"Nidalee",     {450,450,45,25, 3.0f,0,70,0.9f,0,0,0}},
        {"Olaf",        {750,750,55,0,  1.0f,0,90,0.65f,0,0,0}},
        {"Warwick",     {650,650,50,0,  1.0f,0,80,0.8f,0,0,0}},
        {"Maokai",      {900,900,30,0,  1.0f,0,120,0.5f,0,0,0}},
        {"Kassadin",    {550,550,25,50, 2.0f,0,100,0.7f,0,0,0}},
        {"TwistedFate", {420,420,35,40, 3.5f,0,80,0.9f,0,0,0}},
        {"Vi",          {700,700,65,0,  1.0f,0,90,0.6f,0,0,0}},
        {"Tristana",    {440,440,45,0,  4.0f,0,80,1.0f,0,0,0}},
        {"Ziggs",       {450,450,10,60, 3.5f,0,80,0.85f,0,0,0}},
        // === 2-COST (10) ===
        {"Caitlyn",     {550,550,70,20, 2.0f,0,125,0.6f,0,30,20}},
        {"Irelia",      {650,650,55,30, 1.5f,0,80,0.9f,0,25,25}},
        {"Lux",         {520,520,30,80, 3.5f,0,100,0.7f,0,20,40}},
        {"Leona",       {1000,1000,35,20,1.0f,0,120,0.6f,0,60,30}},
        {"Vayne",       {440,440,85,5,  4.5f,0,90,1.0f,0,5,10}},
        {"Ezreal",      {500,500,60,35, 3.5f,0,100,0.85f,0,15,25}},
        {"Sona",        {500,500,10,70, 3.0f,0,100,0.6f,0,10,40}},
        {"KhaZix",      {520,520,55,0,  1.0f,0,80,0.85f,0,0,0}},
        {"Gangplank",   {600,600,55,20, 2.0f,0,100,0.7f,0,0,0}},
        {"Shyvana",     {750,750,50,30, 1.0f,0,100,0.7f,0,0,0}},
        // === 3-COST (8) ===
        {"Sett",        {900,900,70,10, 1.5f,0,120,0.6f,0,50,15}},
        {"Diana",       {700,700,40,70, 1.5f,0,90,0.75f,0,35,45}},
        {"Jinx",        {460,460,80,10, 4.0f,0,100,0.9f,0,10,20}},
        {"Morgana",     {560,560,20,95, 3.0f,0,100,0.65f,0,15,50}},
        {"Riven",       {820,820,110,10,1.0f,0,100,0.7f,0,45,15}},
        {"Katarina",    {600,600,75,40, 1.5f,0,90,0.9f,0,20,30}},
        {"Nocturne",    {580,580,65,0,  1.0f,0,80,0.9f,0,0,0}},
        {"Veigar",      {480,480,10,100,3.5f,0,80,0.8f,0,0,0}},
        // === 4-COST (6) ===
        {"Zed",         {620,620,95,0,  1.0f,0,100,0.85f,0,25,10}},
        {"Yasuo",       {700,700,90,20, 1.2f,0,100,0.75f,0,35,20}},
        {"Draven",      {640,640,120,5, 3.5f,0,100,0.8f,0,20,10}},
        {"Thresh",      {780,780,45,30, 1.0f,0,100,0.6f,0,50,30}},
        {"Ahri",        {550,550,20,100,3.5f,0,100,0.8f,0,0,0}},
        {"Jax",         {800,800,100,0, 1.0f,0,90,0.85f,0,0,0}},
        // === 5-COST (4) ===
        {"AurelionSol", {700,700,10,120,4.0f,0,120,0.7f,0,0,0}},
        {"Kayle",       {600,600,80,50, 2.0f,0,80,1.2f,0,0,0}},
        {"Lillia",      {650,650,10,110,2.5f,0,100,0.75f,0,0,0}},
        {"Samira",      {580,580,100,30,3.0f,0,100,1.1f,0,0,0}},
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

static float ComputeDPS(const Stats &attacker, const Stats &target) {
    float phys = EffectivePhysicalPerHit(attacker, target);
    float mag = EffectiveMagicPerHit(attacker, target);
    return (phys + mag) * attacker.attackSpeed;
}

static float EstimateTTK(const Stats &attacker, const Stats &target) {
    float dps = ComputeDPS(attacker, target);
    if (dps <= 0.0001f) return FLT_MAX;
    return target.hp / dps;
}

} // namespace StatRegistry