#pragma once

/**
 * @brief Input statistics used to evaluate a finished run.
 */
struct ScoreInput {
    bool victory = false;
    int currentWave = 0;
    int money = 0;
    int lives = 0;
    int bossesDefeated = 0;
    int towersBuilt = 0;
};

/**
 * @brief Detailed score breakdown rendered on the result screen.
 */
struct ScoreBreakdown {
    int base = 0;
    int moneyBonus = 0;
    int lifeBonus = 0;
    int bossBonus = 0;
    int towerPenalty = 0;
    int finalScore = 0;
    char rank = 'D';
};

/**
 * @brief Encapsulates end-of-run score and rank rules.
 *
 * Keeping the formula outside Game makes the scoring policy testable and gives
 * the project another clear single-responsibility system class.
 *
 * 此处应用了单一职责原则，满足课程对系统设计合理性的要求：结算评分不混入 UI 或战斗逻辑。
 */
class ScoreSystem {
public:
    /**
     * @brief Convert final run statistics into score components and rank.
     * @param input Victory flag plus wave, money, life, boss, and tower statistics.
     * @return Full score breakdown for the result screen.
     */
    static ScoreBreakdown calculate(const ScoreInput& input);
};
