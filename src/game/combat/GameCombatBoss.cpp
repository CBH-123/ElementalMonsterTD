#include "Game.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>

#include "Config.h"
#include "EconomySystem.h"
#include "GameMath.h"
#include "SkinRuntime.h"
#include "TowerFactory.h"
#include "TypeChart.h"

using namespace game_internal;

/**
 * @brief Trigger boss threshold skills and choose the affected tower.
 *
 * Boss enemies fire at 66% and 33% HP. Each trigger pauses the boss briefly,
 * starts the ultimate overlay, and destroys the nearest tower if one exists.
 */
void Game::updateBossSkills() {
    constexpr float kBossSkillPauseSeconds = 5.0f;

    for (Enemy& enemy : enemies) {
        if (!enemy.isBoss() || !enemy.isAlive()) {
            continue;
        }

        float threshold = 0.0f;
        if (enemy.bossSkillReady(0.66f)) {
            threshold = 0.66f;
        } else if (enemy.bossSkillReady(0.33f)) {
            threshold = 0.33f;
        }

        if (threshold <= 0.0f) {
            continue;
        }

        int nearestTower = -1;
        float bestDistance = std::numeric_limits<float>::max();
        for (int i = 0; i < static_cast<int>(towers.size()); ++i) {
            if (!towers[i]) {
                continue;
            }

            const float d2 = distanceSquared(enemy.position(), towers[i]->position());
            if (d2 < bestDistance) {
                bestDistance = d2;
                nearestTower = i;
            }
        }

        enemy.triggerBossSkill(threshold, kBossSkillPauseSeconds);
        bossUltimateTimer = 1.15f;
        bossImpactFlashTimer = 0.22f;
        bossUltimatePosition = enemy.position();
        bossUltimateElement = enemy.element();
        if (nearestTower >= 0) {
            destroyTowerByBoss(nearestTower, enemy.position());
            setMessage(threshold > 0.5f ? "BOSS SKILL 66%" : "BOSS SKILL 33%");
        } else {
            setMessage("BOSS CHARGING");
        }
    }
}

/**
 * @brief Remove one tower as the result of a boss skill.
 *
 * @param towerIndex Index in the tower vector.
 * @param bossPosition Boss position used to bias destruction particles.
 *
 * Main steps:
 * 1. Save a TowerDeathVisual snapshot before erasing the tower.
 * 2. Spawn death/crystal effects and play audio feedback.
 * 3. Rebind projectile source indices so later projectiles do not reference the
 * removed slot.
 * 4. Clear or shift current selection and erase the tower.
 */
void Game::destroyTowerByBoss(int towerIndex, Vec2 bossPosition) {
    if (towerIndex < 0 || towerIndex >= static_cast<int>(towers.size()) || !towers[towerIndex]) {
        return;
    }

    const MonsterTower& tower = *towers[towerIndex];
    TowerDeathVisual visual{};
    visual.kind = tower.kind();
    visual.position = tower.position();
    visual.element = tower.element();
    visual.level = tower.level();
    visual.backFacing = tower.usesBackFacingSprite();
    visual.facingRight = tower.facesRightSide();
    towerDeathVisuals.push_back(visual);

    spawnEffect(tower.position(), EffectKind::Death, tower.element());
    spawnCrystalBurst(tower.position(), 18, tower.position() - bossPosition, 80.0f);
    audio.playSound(AudioManager::SoundId::Defeat);

    for (ProjectileVisual& projectile : projectiles) {
        if (projectile.sourceTowerIndex == towerIndex) {
            projectile.sourceTowerIndex = -1;
        } else if (projectile.sourceTowerIndex > towerIndex) {
            projectile.sourceTowerIndex -= 1;
        }
    }

    if (selectedTowerIndex == towerIndex) {
        selectedTowerIndex = -1;
    } else if (selectedTowerIndex > towerIndex) {
        selectedTowerIndex -= 1;
    }
    selectedEnemyIndex = -1;
    towers.erase(towers.begin() + towerIndex);
}

