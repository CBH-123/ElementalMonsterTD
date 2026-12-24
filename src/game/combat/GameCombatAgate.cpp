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
 * @brief Start Agate's one-use route rush from the selected road cell.
 *
 * @param cell Grid cell clicked by the player.
 * @return true when the rush starts and spends gold; false when validation fails.
 *
 * Main validation:
 * - Cell must be inside the map and on the enemy route.
 * - No other Agate rush can already be active.
 * - At least one living enemy must exist.
 * - Player must have enough gold for the Agate cost.
 */
bool Game::activateAgateRush(GridPos cell) {
    const TowerInfo& info = towerInfo(TowerKind::Agate);
    if (!map.isInside(cell) || !map.isPath(cell)) {
        audio.playSound(AudioManager::SoundId::InvalidAction);
        setMessage("AGATE REQUIRES ENEMY ROUTE");
        return false;
    }
    if (agateRush.active()) {
        audio.playSound(AudioManager::SoundId::InvalidAction);
        setMessage("AGATE RUSH ALREADY ACTIVE");
        return false;
    }
    if (!std::any_of(enemies.begin(), enemies.end(), [](const Enemy& enemy) { return enemy.isAlive(); })) {
        audio.playSound(AudioManager::SoundId::InvalidAction);
        setMessage("NO ENEMIES TO SWEEP");
        return false;
    }
    if (player.money < info.cost) {
        audio.playSound(AudioManager::SoundId::InvalidAction);
        setMessage("NOT ENOUGH MONEY");
        return false;
    }

    const float routeLength = map.routeLength();
    if (routeLength <= 0.0f || map.route().size() < 2) {
        audio.playSound(AudioManager::SoundId::InvalidAction);
        setMessage("ROUTE DATA INVALID");
        return false;
    }

    player.money -= info.cost;
    agateRush = AgateRush{};
    agateRush.phase = AgateRushPhase::Summoning;
    agateRush.routeDistance = routeLength;
    agateRush.position = map.routePointAt(routeLength);
    const Vec2 direction = map.routeDirectionAt(routeLength, true);
    agateRush.angleDegrees = std::atan2(direction.y, direction.x) * 57.2957795f;
    agateRush.phaseTimer = 0.55f;
    agateUltimateTimer = 1.05f;
    agateImpactFlashTimer = 0.16f;

    const Vec2 visibleEndpoint = map.routePointAt(std::max(0.0f, routeLength - 30.0f));
    spawnEffect(visibleEndpoint, EffectKind::AgateDeploy, Element::Water);
    spawnCrystalBurst(visibleEndpoint, 34, direction, 55.0f);
    audio.playSound(AudioManager::SoundId::GameStart);
    setMessage("AGATE RUSH - EXIT TO SPAWN");
    selectedTowerIndex = -1;
    selectedEnemyIndex = -1;
    hasSelectedObstacleCell = false;
    return true;
}

/**
 * @brief Update Agate's summon, rush, hit, and vanish phases.
 *
 * @param dt Elapsed seconds for this frame.
 *
 * Main algorithm:
 * 1. During Summoning, hold at the route end and spawn trail particles.
 * 2. During Rushing, move backward along route distance instead of screen
 * coordinates so the motion stays glued to the path.
 * 3. Damage each enemy once, optionally knocking survivors backward.
 * 4. When route distance reaches the spawn end, play vanish effects and reset.
 */
void Game::updateAgateRush(float dt) {
    // Agate is a one-shot road ultimate. It spawns at the route end and moves
    // backward toward the route start, damaging each enemy only once and using
    // route-distance knockback so movement remains aligned to the path.
    if (!agateRush.active()) {
        return;
    }

    const float totalLength = map.routeLength();
    if (totalLength <= 0.0f) {
        agateRush = AgateRush{};
        return;
    }

    if (agateRush.phase == AgateRushPhase::Summoning) {
        agateRush.phaseTimer -= dt;
        agateRush.position = map.routePointAt(totalLength);
        const Vec2 direction = map.routeDirectionAt(totalLength, true);
        agateRush.angleDegrees = std::atan2(direction.y, direction.x) * 57.2957795f;
        agateRush.trailTimer -= dt;
        if (agateRush.trailTimer <= 0.0f) {
            const Vec2 visibleEndpoint = map.routePointAt(std::max(0.0f, totalLength - 30.0f));
            spawnCrystalBurst(visibleEndpoint, 3, direction, -25.0f);
            agateRush.trailTimer = 0.07f;
        }
        if (agateRush.phaseTimer <= 0.0f) {
            agateRush.phase = AgateRushPhase::Rushing;
            agateRush.phaseTimer = 0.0f;
            agateRush.trailTimer = 0.0f;
        }
        return;
    }

    if (agateRush.phase == AgateRushPhase::Vanishing) {
        agateRush.phaseTimer -= dt;
        if (agateRush.phaseTimer <= 0.0f) {
            agateRush = AgateRush{};
        }
        return;
    }

    constexpr float rushSpeed = 465.0f;
    constexpr float hitRadius = 68.0f;
    const float previousDistance = agateRush.routeDistance;
    agateRush.routeDistance = std::max(0.0f, agateRush.routeDistance - rushSpeed * dt);
    agateRush.position = map.routePointAt(agateRush.routeDistance);

    const Vec2 direction = map.routeDirectionAt(agateRush.routeDistance, true);
    const float targetAngle = std::atan2(direction.y, direction.x) * 57.2957795f;
    float angleDelta = std::fmod(targetAngle - agateRush.angleDegrees + 540.0f, 360.0f) - 180.0f;
    agateRush.angleDegrees += angleDelta * std::min(1.0f, dt * 16.0f);

    agateRush.trailTimer -= dt;
    if (agateRush.trailTimer <= 0.0f) {
        const Vec2 trailPosition{
            agateRush.position.x - direction.x * 42.0f,
            agateRush.position.y - direction.y * 42.0f
        };
        spawnCrystalBurst(trailPosition, 3, Vec2{-direction.x, -direction.y}, 90.0f);
        agateRush.trailTimer = 0.045f;
    }

    bool playedHitSound = false;
    for (Enemy& enemy : enemies) {
        if (!enemy.isAlive() ||
            std::find(agateRush.hitEnemyIds.begin(), agateRush.hitEnemyIds.end(), enemy.id()) !=
                agateRush.hitEnemyIds.end()) {
            continue;
        }
        if (distanceSquared(agateRush.position, enemy.position()) > hitRadius * hitRadius) {
            continue;
        }

        agateRush.hitEnemyIds.push_back(enemy.id());
        const Vec2 hitPosition = enemy.position();
        enemy.takeDamage(enemy.maxHp() * 0.30f);
        if (enemy.isAlive()) {
            enemy.applyRouteKnockback(map.route(), static_cast<float>(map.tileSize() * 2), 0.36f);
        }
        spawnEffect(hitPosition, EffectKind::AgateStrike, Element::Water);
        spawnCrystalBurst(hitPosition, 22, direction, 120.0f);
        agateImpactFlashTimer = std::max(agateImpactFlashTimer, 0.13f);
        if (!playedHitSound) {
            audio.playHit(Element::Water);
            playedHitSound = true;
        }
    }

    if (previousDistance > 0.0f && agateRush.routeDistance <= 0.0f) {
        agateRush.phase = AgateRushPhase::Vanishing;
        agateRush.phaseTimer = 0.52f;
        const Vec2 visibleStart = map.routePointAt(std::min(30.0f, totalLength));
        spawnEffect(visibleStart, EffectKind::AgateVanish, Element::Water);
        spawnCrystalBurst(visibleStart, 42, direction, 85.0f);
        agateImpactFlashTimer = 0.2f;
        setMessage("AGATE RUSH COMPLETE");
    }
}

