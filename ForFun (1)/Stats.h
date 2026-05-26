#pragma once
#include "Component.h"
#include <string>
#include <map>

namespace StatRegistry {

static Stats GetChampionBaseStats(const std::string &name) {
    // Default empty stats (caller can decide)
    Stats s = {500.0f, 500.0f, 40.0f, 0.0f, 1.0f, 0, 100, 0.8f, 0.0f, 0.0f, 0.0f};
    static std::map<std::string, Stats> table = {
        // Example re-entries - you can tune these values in this single place
        {"Ashe",   {500.0f,500.0f,50.0f,0.0f,5.0f,0,100,0.8f,0.0f,0.0f,0.0f}},
        {"Garen",  {800.0f,800.0f,45.0f,0.0f,1.0f,0,100,0.55f,0.0f,0.0f,0.0f}},
        {"Irelia", {650.0f,650.0f,55.0f,30.0f,1.5f,0,80,0.9f,0.0f,0.0f,0.0f}},
        {"Caitlyn",{550.0f,550.0f,70.0f,20.0f,2.0f,0,125,0.6f,0.0f,0.0f,0.0f}},
        {"Sett",   {900.0f,900.0f,70.0f,10.0f,1.5f,0,120,0.6f,0.0f,0.0f,0.0f}},
        {"Diana",  {700.0f,700.0f,40.0f,70.0f,1.5f,0,90,0.75f,0.0f,0.0f,0.0f}},
        {"Annie",  {480.0f,480.0f,25.0f,90.0f,3.0f,0,100,0.8f,0.0f,0.0f,0.0f}},
        {"Lux",    {520.0f,520.0f,30.0f,80.0f,3.5f,0,100,0.7f,0.0f,0.0f,0.0f}},
        {"Leona",  {1000.0f,1000.0f,35.0f,20.0f,1.0f,0,120,0.6f,0.0f,0.0f,0.0f}},
        {"Jinx",   {460.0f,460.0f,80.0f,10.0f,4.0f,0,100,0.9f,0.0f,0.0f,0.0f}},
        {"Vayne",  {440.0f,440.0f,85.0f,5.0f,4.5f,0,90,1.0f,0.0f,0.0f,0.0f}},
        {"Zed",    {620.0f,620.0f,95.0f,0.0f,1.0f,0,100,0.85f,0.0f,0.0f,0.0f}},
        {"Yasuo",  {700.0f,700.0f,90.0f,20.0f,1.2f,0,100,0.75f,0.0f,0.0f,0.0f}},
        {"Sona",   {500.0f,500.0f,10.0f,70.0f,3.0f,0,100,0.6f,0.0f,0.0f,0.0f}},
        {"Morgana",{560.0f,560.0f,20.0f,95.0f,3.0f,0,100,0.65f,0.0f,0.0f,0.0f}},
        {"Riven",  {820.0f,820.0f,110.0f,10.0f,1.0f,0,100,0.7f,0.0f,0.0f,0.0f}},
        {"Katarina",{600.0f,600.0f,75.0f,40.0f,1.5f,0,90,0.9f,0.0f,0.0f,0.0f}},
        {"Ezreal", {500.0f,500.0f,60.0f,35.0f,3.5f,0,100,0.85f,0.0f,0.0f,0.0f}},
        {"Thresh", {780.0f,780.0f,45.0f,30.0f,1.0f,0,100,0.6f,0.0f,0.0f,0.0f}},
        {"Draven", {640.0f,640.0f,120.0f,5.0f,3.5f,0,100,0.8f,0.0f,0.0f,0.0f}}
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
