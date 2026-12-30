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
 * @brief Advance one gameplay frame while the game is running.
 *
 * @param dt Elapsed seconds since the previous frame.
 *
 * Main steps:
 * 1. Early-out for non-playing screens, while still updating shop preview time.
 * 2. Advance wave spawning, enemy movement, tower cooldowns, and projectiles.
 * 3. Apply combat resolution, boss skills, temporary visual effects, and
 *    Agate rush state.
 * 4. Check wave-clear rewards, endless-mode checkpoint flow, victory, and
 *    defeat transitions.
 */
void Game::update(float dt) {
    if (screenState == ScreenState::Shop) {
        if (hoveredShopSkinIndex >= 4 &&
            hoveredShopSkinIndex < static_cast<int>(kShopSkinCount)) {
            shopPreviewTimer = std::fmod(shopPreviewTimer + dt, 0.64f);
        } else {
            shopPreviewTimer = 0.0f;
        }
        return;
    }

    if (screenState != ScreenState::Playing) {
        return;
    }

    if (messageTimer > 0.0f) {
        messageTimer -= dt;
    }

    if (missionCompleteTimer > 0.0f) {
        missionCompleteTimer -= dt;
    }

    const int waveBefore = waves.currentWave();
    waves.update(dt, enemies, map.route());
    applyMapEffectsToEnemies();
    if (waves.currentWave() != waveBefore) {
        audio.playSound(AudioManager::SoundId::GameStart);
        setMessage(waves.currentWaveIsBoss() ? "BOSS WAVE" : "WAVE STARTED");
        waveCompletionShown = false;
    }

    for (Enemy& enemy : enemies) {
        enemy.update(dt, map.route());
    }

    updateAgateRush(dt);

    for (int i = 0; i < static_cast<int>(towers.size()); ++i) {
        if (!towers[i]) {
            continue;
        }

        towers[i]->update(dt);

        TowerAttackEvent attack{};
        if (towers[i]->attackEnemies(enemies, attack)) {
            spawnProjectile(attack, i);
        }
    }

    updateProjectiles(dt);
    updateBossSkills();
    removeInactiveEnemies();
    updateEffects(dt);
    updateLightningChains(dt);
    updateCrystalParticles(dt);
    updateTowerDeathVisuals(dt);

    agateUltimateTimer = std::max(0.0f, agateUltimateTimer - dt);
    agateImpactFlashTimer = std::max(0.0f, agateImpactFlashTimer - dt);
    bossUltimateTimer = std::max(0.0f, bossUltimateTimer - dt);
    bossImpactFlashTimer = std::max(0.0f, bossImpactFlashTimer - dt);

    if (!waves.isSpawning() && enemies.empty() && waves.currentWave() > 0 && !waveCompletionShown && player.lives > 0) {
        waveCompletionShown = true;
        wavesCleared = std::max(wavesCleared, waves.currentWave());
        const int reward = shopCoinRewardForWave(waves.currentWave());
        shopCoinsEarned += reward;
        Config::instance().addMetaCoins(reward);
        Config::instance().save();
        if (isEndlessMode) {
            missionCompleteTimer = 0.0f;
            showWaveExitPopup = true;
            endlessSaveFailed = false;
            screenState = ScreenState::Paused;
            char waveRewardMessage[96]{};
            std::snprintf(waveRewardMessage, sizeof(waveRewardMessage), "WAVE CLEARED  SHOP +%d", reward);
            setMessage(waveRewardMessage);
        } else {
            missionCompleteTimer = 2.0f;
            char waveRewardMessage[96]{};
            std::snprintf(waveRewardMessage, sizeof(waveRewardMessage), "WAVE CLEARED  SHOP +%d", reward);
            setMessage(waveRewardMessage);
        }
    }

    if (player.lives <= 0) {
        enterEndScreen(false);
    }

    if (!isEndlessMode && waves.finishedAllWaves() && enemies.empty() && player.lives > 0) {
        enterEndScreen(true);
    }

}

/**
 * @brief Check whether the currently selected build action is valid on a cell.
 *
 * @param cell Map grid coordinate under the cursor.
 * @return true when the selected tower or Agate ability can be used there.
 */
bool Game::canBuildAt(GridPos cell) const {
    if (selectedBuild == TowerKind::Agate) {
        const bool hasLiveEnemy = std::any_of(
            enemies.begin(),
            enemies.end(),
            [](const Enemy& enemy) { return enemy.isAlive(); }
        );
        return map.isInside(cell) && map.isPath(cell) && !agateRush.active() && hasLiveEnemy;
    }
    return map.isInside(cell) && !map.isPath(cell) && !map.hasObstacle(cell) && towerAt(cell) < 0;
}

/**
 * @brief Find a placed tower occupying one grid cell.
 *
 * @param cell Grid position to test.
 * @return Tower index, or -1 when the cell is empty.
 */
int Game::towerAt(GridPos cell) const {
    for (int i = 0; i < static_cast<int>(towers.size()); ++i) {
        if (towers[i] && towers[i]->containsCell(cell)) {
            return i;
        }
    }
    return -1;
}

/**
 * @brief Hit-test living enemies under one mouse coordinate.
 *
 * @param x Mouse x coordinate in renderer space.
 * @param y Mouse y coordinate in renderer space.
 * @return Index of the top-most matching enemy, or -1 if none was found.
 */
int Game::enemyAt(int x, int y) const {
    const Vec2 mouse{static_cast<float>(x), static_cast<float>(y)};
    for (int i = static_cast<int>(enemies.size()) - 1; i >= 0; --i) {
        const float radius = enemies[i].isBoss() ? 48.0f : 28.0f;
        if (enemies[i].isAlive() && distanceSquared(mouse, enemies[i].position()) <= radius * radius) {
            return i;
        }
    }
    return -1;
}

/**
 * @brief Build the currently selected tower on a grid cell, or activate Agate.
 *
 * @param cell Target map cell from mouse input.
 *
 * Main steps:
 * 1. Route Agate selection to activateAgateRush().
 * 2. Validate map bounds, path/obstacle state, and occupied tower cells.
 * 3. Check player money against tower cost.
 * 4. Create the concrete MonsterTower subclass with map terrain modifiers.
 * 5. Select the new tower and show terrain/build feedback.
 */
void Game::buildTower(GridPos cell) {
    if (selectedBuild == TowerKind::Agate) {
        activateAgateRush(cell);
        return;
    }

    if (!canBuildAt(cell)) {
        audio.playSound(AudioManager::SoundId::InvalidAction);
        if (map.isPath(cell)) {
            setMessage("ENEMY ROUTE - NO BUILD");
        } else if (map.hasObstacle(cell)) {
            char line[64]{};
            std::snprintf(line, sizeof(line), "CLEAR %s TO BUILD", mapObstacleName(map.obstacleAt(cell)));
            setMessage(line);
        } else {
            setMessage("CANNOT BUILD");
        }
        return;
    }

    const TowerInfo& info = towerInfo(selectedBuild);
    if (player.money < info.cost) {
        audio.playSound(AudioManager::SoundId::InvalidAction);
        setMessage("NOT ENOUGH MONEY");
        return;
    }

    std::unique_ptr<MonsterTower> tower = TowerFactory::create(selectedBuild, cell, map);
    if (!tower) {
        audio.playSound(AudioManager::SoundId::InvalidAction);
        setMessage("CANNOT BUILD");
        return;
    }
    towers.push_back(std::move(tower));
    player.money -= info.cost;
    towersBuilt += 1;
    selectedTowerIndex = static_cast<int>(towers.size()) - 1;
    selectedEnemyIndex = -1;
    hasSelectedObstacleCell = false;
    audio.playSound(AudioManager::SoundId::BuildTower);
    if (map.terrainAt(cell) != MapTerrain::Plain) {
        char line[64]{};
        std::snprintf(line, sizeof(line), "%s CELL BONUS", mapTerrainName(map.terrainAt(cell)));
        setMessage(line);
    } else {
        setMessage("MONSTER DEPLOYED");
    }
}

/**
 * @brief Spend gold to start Agate's one-use route sweep ability.
 *
 * @param cell Must be a valid route cell selected by the player.
 * @return true when the ability starts.
 *
 * Algorithm:
 * - Reject invalid cells, duplicate active rushes, empty enemy waves, and
 *   insufficient gold.
 * - Start the rush at the route exit so it travels toward the spawn.
 * - Spawn deploy particles, screen flash, sound, and clear current selections.
 */

bool Game::tryClearObstacle(GridPos cell) {
    if (!map.hasObstacle(cell)) {
        return false;
    }

    const MapObstacle obstacle = map.obstacleAt(cell);
    const int cost = map.obstacleRemoveCost(cell);
    if (player.money < cost) {
        audio.playSound(AudioManager::SoundId::InvalidAction);
        char line[64]{};
        std::snprintf(line, sizeof(line), "NEED %d GOLD TO CLEAR", cost);
        setMessage(line);
        return false;
    }

    player.money -= cost;
    if (!map.removeObstacle(cell)) {
        audio.playSound(AudioManager::SoundId::InvalidAction);
        setMessage("CANNOT CLEAR");
        return false;
    }

    selectedTowerIndex = -1;
    selectedEnemyIndex = -1;
    hasSelectedObstacleCell = false;
    audio.playSound(AudioManager::SoundId::BuildTower);
    char line[64]{};
    std::snprintf(line, sizeof(line), "%s CLEARED -%d", mapObstacleName(obstacle), cost);
    setMessage(line);
    return true;
}

/**
 * @brief Attempt to capture the currently selected low-HP enemy.
 *
 * Main steps:
 * 1. Validate current selection and remaining capture balls.
 * 2. Reject bosses and enemies above the capture HP threshold.
 * 3. Consume one ball, call CaptureSystem, and apply reward/effect feedback.
 */
void Game::tryCaptureSelectedEnemy() {
    if (selectedEnemyIndex < 0 || selectedEnemyIndex >= static_cast<int>(enemies.size())) {
        audio.playSound(AudioManager::SoundId::InvalidAction);
        setMessage("SELECT WEAK ENEMY");
        return;
    }

    if (player.captureBalls <= 0) {
        audio.playSound(AudioManager::SoundId::InvalidAction);
        setMessage("NO CAPTURE BALLS");
        return;
    }

    Enemy& enemy = enemies[selectedEnemyIndex];
    if (enemy.isBoss()) {
        audio.playSound(AudioManager::SoundId::InvalidAction);
        setMessage("BOSS RESISTS BALLS");
        return;
    }

    if (!enemy.isCapturable()) {
        audio.playSound(AudioManager::SoundId::InvalidAction);
        setMessage("HP MUST BE LOW");
        return;
    }

    player.captureBalls -= 1;
    CaptureResult result = CaptureSystem::tryCapture(enemy, 1, rng);
    audio.playSound(AudioManager::SoundId::Capture);
    spawnEffect(enemy.position(), EffectKind::Capture, enemy.element());
    if (result.success) {
        player.addCaptured(enemy.element());
        player.money += enemy.reward();
        setMessage("CAPTURE SUCCESS");
    } else {
        setMessage("CAPTURE FAILED");
    }
}

/**
 * @brief Upgrade the selected tower if it has room to evolve and the player can pay.
 *
 * Main steps:
 * 1. Validate that a tower is selected and not at max level.
 * 2. Check upgrade cost against current gold.
 * 3. Deduct gold, call the tower's polymorphic upgrade() implementation, and
 *    spawn the level-up/evolution visual using the currently equipped skin.
 */
void Game::tryEvolveSelectedTower() {
    if (selectedTowerIndex < 0 || selectedTowerIndex >= static_cast<int>(towers.size()) || !towers[selectedTowerIndex]) {
        audio.playSound(AudioManager::SoundId::InvalidAction);
        setMessage("SELECT A MONSTER");
        return;
    }

    MonsterTower& tower = *towers[selectedTowerIndex];
    if (tower.isMaxLevel()) {
        audio.playSound(AudioManager::SoundId::InvalidAction);
        setMessage("MAX LEVEL");
        return;
    }

    const int cost = tower.upgradeCost();
    if (player.money < cost) {
        audio.playSound(AudioManager::SoundId::InvalidAction);
        setMessage("NOT ENOUGH GOLD");
        return;
    }

    player.money -= cost;
    tower.upgrade();
    spawnEffect(
        tower.position(),
        EffectKind::LevelUp,
        tower.element(),
        equippedSkinForTowerKind(tower.kind()),
        tower.level()
    );
    char line[48]{};
    std::snprintf(line, sizeof(line), "UPGRADED TO LV %d", tower.level());
    audio.playSound(AudioManager::SoundId::BuildTower);
    setMessage(line);
}

int Game::sellValueForTower(const MonsterTower& tower) const {
    return EconomySystem::sellValueForTower(tower);
}

/**
 * @brief Sell the selected tower, refund gold, and remove dependent projectiles.
 *
 * The function also rewrites projectile source indices so remaining projectiles
 * still point to the correct towers after the vector erase.
 */
void Game::sellSelectedTower() {
    if (selectedTowerIndex < 0 || selectedTowerIndex >= static_cast<int>(towers.size()) || !towers[selectedTowerIndex]) {
        audio.playSound(AudioManager::SoundId::InvalidAction);
        setMessage("SELECT A MONSTER");
        return;
    }

    const int refund = sellValueForTower(*towers[selectedTowerIndex]);
    player.money += refund;
    for (ProjectileVisual& projectile : projectiles) {
        if (projectile.sourceTowerIndex == selectedTowerIndex) {
            projectile.sourceTowerIndex = -1;
        } else if (projectile.sourceTowerIndex > selectedTowerIndex) {
            projectile.sourceTowerIndex -= 1;
        }
    }
    towers.erase(towers.begin() + selectedTowerIndex);
    selectedTowerIndex = -1;
    selectedEnemyIndex = -1;
    audio.playSound(AudioManager::SoundId::BuildTower);

    char line[48]{};
    std::snprintf(line, sizeof(line), "SOLD FOR %d", refund);
    setMessage(line);
}

/**
 * @brief Apply map-wide enemy modifiers such as HP, speed, and reward scaling.
 *
 * Map modifiers are defined per map/element combination and are forwarded to
 * each runtime enemy through Enemy::applyMapModifier().
 */
void Game::applyMapEffectsToEnemies() {
    for (Enemy& enemy : enemies) {
        enemy.applyMapModifier(
            map.enemyHpMultiplier(enemy.element()),
            map.enemySpeedMultiplier(enemy.element()),
            map.enemyRewardMultiplier(enemy.element())
        );
    }
}

/**
 * @brief Convert a tower attack event into a moving projectile visual.
 *
 * @param attack Immutable attack data emitted by MonsterTower::attackEnemies().
 * @param sourceTowerIndex Index of the firing tower, used for sale cleanup.
 *
 * The projectile tracks the target by id, records previousPosition for angled
 * rendering, and computes a speed/maxLifetime pair so moving targets are still
 * hit or timed out deterministically.
 */

/**
 * @brief Create a short-lived visual effect at a world position.
 *
 * @param position Center point in screen/world coordinates.
 * @param kind Effect behavior and texture family.
 * @param element Element color tint.
 * @param skinId Optional tower skin used for accent colors and evolution art.
 * @param stage Tower evolution stage, clamped to 1-3.
 * @param intensity Hit-effect scale, clamped to keep visuals readable.
 */

/**
 * @brief Advance projectile tracking, retargeting, hit resolution, and cleanup.
 *
 * @param dt Elapsed seconds since the previous frame.
 *
 * Main algorithm:
 * 1. Wait through each projectile's launch delay.
 * 2. Track the original enemy by id; if it died, retarget to the closest live enemy.
 * 3. Move toward the target using speed instead of fixed interpolation.
 * 4. Resolve damage once the projectile reaches the target or exceeds maxLifetime.
 * 5. Remove projectiles that hit or timed out.
 */

/**
 * @brief Apply gameplay consequences for a projectile impact.
 *
 * @param projectile Projectile carrying element, tower kind, damage, and target id.
 * @return true when a live target was found and the hit was not dodged.
 *
 * The function performs dodge checks, elemental multiplier calculation, direct
 * damage, tower-specific secondary effects, lightning-chain visuals, XP/reward
 * accounting, boss counters, and message feedback. Rendering-only hit sprites
 * are spawned by updateProjectiles() after this function succeeds.
 */

/**
 * @brief Tick generic effects, lightning chains, tower death visuals, and crystal particles.
 *
 * @param dt Elapsed seconds since the previous frame.
 *
 * Effects use age/duration lifetime removal. Specialized systems are delegated
 * to their own update helpers so drawEffects(), drawTowerDeathVisuals(), and
 * drawAgateRush() can assume only live visuals remain.
 */

void Game::removeInactiveEnemies() {
    for (const Enemy& enemy : enemies) {
        if (!enemy.isAlive()) {
            if (enemy.escaped()) {
                player.lives -= enemy.lifeDamage();
            } else if (!enemy.captured()) {
                spawnEffect(enemy.position(), EffectKind::Death, enemy.element());
                audio.playSound(AudioManager::SoundId::EnemyDefeat);
                enemiesDefeated += 1;
                if (enemy.isBoss()) {
                    bossesDefeated += 1;
                    setMessage("BOSS DEFEATED");
                }
                player.money += enemy.reward();
            }
        }
    }

    enemies.erase(
        std::remove_if(
            enemies.begin(),
            enemies.end(),
            [](const Enemy& enemy) { return !enemy.isAlive(); }
        ),
        enemies.end()
    );

    if (selectedEnemyIndex >= static_cast<int>(enemies.size())) {
        selectedEnemyIndex = -1;
    }
}

