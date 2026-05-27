#include "Stats.h"
#include <iostream>
#include <vector>
#include <cmath>

int main() {
    std::vector<std::string> champs = {"Garen", "Riven", "Caitlyn", "Vayne", "Ashe", "Draven"};
    // Example target (typical creep)
    Stats target = {1000.0f, 1000.0f, 0.0f, 0.0f, 0.0f, 0, 0, 0.0f, 0.0f, 20.0f, 10.0f};

    std::cout << "Headless playtest report" << std::endl;
    std::cout << "Target HP: " << target.hp << "  physResist: " << target.physicalResist << "  magicResist: " << target.magicResist << "\n\n";

    for (auto &name : champs) {
        Stats s = StatRegistry::GetChampionBaseStats(name);
        float physPerHit = StatRegistry::EffectivePhysicalPerHit(s, target);
        float magPerHit = StatRegistry::EffectiveMagicPerHit(s, target);
        float dps = StatRegistry::ComputeDPS(s, target);
        float ttk = StatRegistry::EstimateTTK(s, target);
        float perHit = physPerHit + magPerHit;
        float hitsToKill = (perHit > 0.0001f) ? std::ceil(target.hp / perHit) : -1.0f;
        float timeByHits = (hitsToKill > 0) ? (hitsToKill / s.attackSpeed) : -1.0f;

        std::cout << "Champion: " << name << "\n";
        std::cout << "  HP: " << s.hp << "  AD: " << s.ad << "  MP: " << s.magicPower << "\n";
        std::cout << "  Range: " << s.range << " tiles  AttackSpeed: " << s.attackSpeed << " atk/s\n";
        std::cout << "  Effective phys per hit: " << physPerHit << "  magic per hit: " << magPerHit << "\n";
        std::cout << "  DPS (est): " << dps << "  TTK (est): " << ttk << "s\n";
        std::cout << "  Hits to kill (est): " << hitsToKill << "  Time by hits: " << timeByHits << "s\n";
        std::cout << "\n";
    }

    return 0;
}
