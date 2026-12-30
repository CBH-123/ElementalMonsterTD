#pragma once

#include <random>

#include "Enemy.h"

/**
 * @brief Result of one capture attempt.
 */
struct CaptureResult {
    bool success = false;
    float chance = 0.0f;
};

/**
 * @brief Stateless helper for the monster capture mechanic.
 *
 * Capture probability is based on enemy HP ratio and ball power. The system
 * only mutates the enemy when the random roll succeeds.
 */
class CaptureSystem {
public:
    /**
     * @brief Try to capture a low-health non-boss enemy.
     * @param enemy Target enemy. It is marked captured only on success.
     * @param ballPower Capture ball strength modifier.
     * @param rng Random generator owned by Game.
     * @return success flag and calculated chance for UI/debug explanation.
     */
    static CaptureResult tryCapture(Enemy& enemy, int ballPower, std::mt19937& rng);
};
