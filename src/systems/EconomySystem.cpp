#include "EconomySystem.h"

#include <algorithm>

int EconomySystem::sellValueForTower(const MonsterTower& tower) {
    int invested = towerInfo(tower.kind()).cost;
    if (tower.level() >= 2) {
        invested += 50;
    }
    if (tower.level() >= 3) {
        invested += 100;
    }
    return std::max(1, static_cast<int>(static_cast<float>(invested) * 0.55f));
}

int EconomySystem::shopCoinRewardForWave(Difficulty difficulty, int waveNumber) {
    (void)waveNumber;
    switch (difficulty) {
    case Difficulty::Easy:
        return 30;
    case Difficulty::Normal:
        return 45;
    case Difficulty::Hard:
        return 60;
    }
    return 45;
}
