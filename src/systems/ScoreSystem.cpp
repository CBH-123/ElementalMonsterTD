#include "ScoreSystem.h"

#include <algorithm>

ScoreBreakdown ScoreSystem::calculate(const ScoreInput& input) {
    ScoreBreakdown score{};
    score.base = input.victory ? 3800 : 1000 + input.currentWave * 150;
    score.moneyBonus = std::min(input.money, 2500);
    score.lifeBonus = std::max(0, input.lives) * 200;
    score.bossBonus = input.bossesDefeated * 900;
    score.towerPenalty = input.towersBuilt * 160;
    score.finalScore = std::max(
        0,
        score.base + score.moneyBonus + score.lifeBonus + score.bossBonus - score.towerPenalty
    );

    if (score.finalScore >= 9300) {
        score.rank = 'S';
    } else if (score.finalScore >= 7600) {
        score.rank = 'A';
    } else if (score.finalScore >= 6000) {
        score.rank = 'B';
    } else if (score.finalScore >= 4400) {
        score.rank = 'C';
    } else {
        score.rank = 'D';
    }
    return score;
}
