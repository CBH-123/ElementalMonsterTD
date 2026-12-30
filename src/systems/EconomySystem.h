#pragma once

#include "GameTypes.h"
#include "MonsterTower.h"

/**
 * @brief Centralizes small economy formulas used by combat and meta rewards.
 *
 * Game still owns player/config mutation. EconomySystem only computes values,
 * which keeps money rules consistent across UI labels and gameplay actions.
 */
class EconomySystem {
public:
    static int sellValueForTower(const MonsterTower& tower);
    static int shopCoinRewardForWave(Difficulty difficulty, int waveNumber);
};
