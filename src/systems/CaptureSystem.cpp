#include "CaptureSystem.h"

#include <algorithm>

CaptureResult CaptureSystem::tryCapture(Enemy& enemy, int ballPower, std::mt19937& rng) {
    CaptureResult result{};
    if (!enemy.isCapturable()) {
        return result;
    }

    const float hpBonus = (1.0f - enemy.hpRatio()) * 0.58f;
    result.chance = 0.22f + hpBonus + static_cast<float>(ballPower) * 0.04f;
    result.chance = std::clamp(result.chance, 0.08f, 0.88f);

    std::uniform_real_distribution<float> roll(0.0f, 1.0f);
    result.success = roll(rng) <= result.chance;
    if (result.success) {
        enemy.markCaptured();
    }
    return result;
}
