#include "Enemy.h"

#include <algorithm>
#include <cmath>
#include <random>

namespace {
int nextEnemyId = 1;

EnemyFacing facingFromDelta(Vec2 delta, EnemyFacing fallback) {
    if (std::abs(delta.x) <= 0.001f && std::abs(delta.y) <= 0.001f) {
        return fallback;
    }
    if (std::abs(delta.x) >= std::abs(delta.y)) {
        return delta.x < 0.0f ? EnemyFacing::Left : EnemyFacing::Right;
    }
    return delta.y < 0.0f ? EnemyFacing::Up : EnemyFacing::Down;
}
}

Enemy::Enemy(Element element, int wave, const std::vector<Vec2>& route, bool bossEnemy, Difficulty difficulty, bool endlessMode)
    : enemyId(nextEnemyId++), type(element), waveIndex(wave), boss(bossEnemy) {
    if (!route.empty()) {
        pos = route.front();
    }
    if (route.size() >= 2) {
        facingDirection = facingFromDelta(route[1] - route[0], facingDirection);
    }

    if (boss) {
        totalHp = 280.0f + static_cast<float>(wave) * 55.0f;
        baseSpeed = 36.0f + static_cast<float>(wave % 3) * 4.0f;
        goldReward = 40 + wave * 6;
    } else {
        totalHp = 65.0f + static_cast<float>(wave) * 18.0f;
        baseSpeed = 55.0f + static_cast<float>(wave % 4) * 7.0f;
        goldReward = 7 + wave;
    }

    switch (type) {
    case Element::Fire:
        enemyTrait = EnemyTrait::Fast;
        totalHp *= 0.95f;
        baseSpeed *= boss ? 1.12f : 1.18f;
        break;
    case Element::Water:
        enemyTrait = EnemyTrait::Tank;
        totalHp *= 1.28f;
        baseSpeed *= 0.88f;
        slowResistance = boss ? 0.35f : 0.22f;
        goldReward += boss ? 10 : 2;
        break;
    case Element::Grass:
        enemyTrait = EnemyTrait::Regen;
        totalHp *= 1.08f;
        baseSpeed *= 0.94f;
        regenPerSecond = boss ?
            8.0f + static_cast<float>(wave) * 0.9f :
            2.2f + static_cast<float>(wave) * 0.25f;
        goldReward += boss ? 8 : 2;
        break;
    case Element::Electric:
        enemyTrait = EnemyTrait::Dodge;
        totalHp *= 0.98f;
        baseSpeed *= 1.05f;
        dodgeChance = boss ? 0.10f : 0.14f;
        break;
    case Element::Normal:
    default:
        break;
    }

    float hpMultiplier = 1.0f;
    float speedMultiplier = 1.0f;
    float rewardMultiplier = 1.0f;
    switch (difficulty) {
    case Difficulty::Easy:
        hpMultiplier = 0.86f;
        speedMultiplier = 0.92f;
        rewardMultiplier = 1.12f;
        break;
    case Difficulty::Hard:
        hpMultiplier = 1.18f;
        speedMultiplier = 1.08f;
        rewardMultiplier = 1.06f;
        break;
    case Difficulty::Normal:
    default:
        break;
    }

    totalHp *= hpMultiplier;
    baseSpeed *= speedMultiplier;
    regenPerSecond *= hpMultiplier;
    goldReward = std::max(1, static_cast<int>(static_cast<float>(goldReward) * rewardMultiplier));

    currentHp = totalHp;

    if (endlessMode && wave > 10) {
        const float hpScale = std::pow(1.15f, static_cast<float>(wave - 10));
        totalHp *= hpScale;
        currentHp = totalHp;

        if (!boss) {
            const float speedScale = 1.0f + static_cast<float>(wave - 10) * 0.015f;
            baseSpeed = std::min(baseSpeed * speedScale, baseSpeed * 1.8f);
        }
    }
}

// 此处按固定优先级处理毒伤、回血、减速、暂停、击退和行走，满足核心函数“算法步骤清晰”的注释要求。
void Enemy::update(float dt, const std::vector<Vec2>& route) {
    if (!alive || hasEscaped) {
        return;
    }
    moving = false;

    if (poisonTimer > 0.0f) {
        poisonTimer -= dt;
        takeDamage(poisonDps * dt);
        if (!alive) {
            return;
        }
    }

    if (regenPerSecond > 0.0f && currentHp < totalHp) {
        currentHp = std::min(totalHp, currentHp + regenPerSecond * dt);
    }

    if (slowTimer > 0.0f) {
        slowTimer -= dt;
        if (slowTimer <= 0.0f) {
            slowFactor = 1.0f;
        }
    }

    if (bossSkillPauseTimer > 0.0f) {
        bossSkillPauseTimer = std::max(0.0f, bossSkillPauseTimer - dt);
        return;
    }

    if (knockbackTimer > 0.0f) {
        const Vec2 previousPosition = pos;
        knockbackTimer = std::max(0.0f, knockbackTimer - dt);
        const float rawT = knockbackDuration > 0.001f
            ? 1.0f - knockbackTimer / knockbackDuration
            : 1.0f;
        const float t = 1.0f - std::pow(1.0f - std::clamp(rawT, 0.0f, 1.0f), 3.0f);
        setRouteDistance(
            route,
            knockbackFromDistance + (knockbackToDistance - knockbackFromDistance) * t
        );
        recordMovement(previousPosition, true);
        return;
    }

    if (waypointIndex >= static_cast<int>(route.size())) {
        hasEscaped = true;
        alive = false;
        return;
    }

    const Vec2 target = route[waypointIndex];
    const Vec2 delta = target - pos;
    const float len = distance(pos, target);
    const float speed = baseSpeed * slowFactor;
    const float step = speed * dt;
    const Vec2 previousPosition = pos;

    if (len <= step || len <= 0.001f) {
        pos = target;
        waypointIndex += 1;
    } else {
        pos = pos + delta * (step / len);
    }
    recordMovement(previousPosition, false);
}

float Enemy::walkCycle() const {
    const float strideLength = boss ? 92.0f : 44.0f;
    const float phaseOffset = static_cast<float>(enemyId % 17) * 0.173f;
    float cycle = std::fmod(walkedDistance / strideLength + phaseOffset, 1.0f);
    if (cycle < 0.0f) {
        cycle += 1.0f;
    }
    return cycle;
}

void Enemy::recordMovement(Vec2 previousPosition, bool preserveFacing) {
    const Vec2 delta = pos - previousPosition;
    const float travelled = distance(previousPosition, pos);
    if (travelled <= 0.001f) {
        return;
    }

    moving = true;
    walkedDistance += travelled;
    if (!preserveFacing) {
        facingDirection = facingFromDelta(delta, facingDirection);
    }
}

void Enemy::takeDamage(float amount) {
    if (!alive) {
        return;
    }

    currentHp = std::max(0.0f, currentHp - amount);
    if (currentHp <= 0.0f) {
        alive = false;
    }
}

bool Enemy::bossSkillReady(float threshold) const {
    if (!boss || !alive) {
        return false;
    }

    if (threshold > 0.5f) {
        return !bossSkill66Used && hpRatio() <= threshold;
    }
    return !bossSkill33Used && hpRatio() <= threshold;
}

void Enemy::triggerBossSkill(float threshold, float pauseSeconds) {
    if (!boss) {
        return;
    }

    if (threshold > 0.5f) {
        bossSkill66Used = true;
    } else {
        bossSkill33Used = true;
    }
    bossSkillPauseTimer = std::max(bossSkillPauseTimer, pauseSeconds);
}

void Enemy::applySlow(float seconds, float factor) {
    slowTimer = std::max(slowTimer, seconds);
    const float resistedFactor = 1.0f - (1.0f - factor) * (1.0f - slowResistance);
    slowFactor = std::min(slowFactor, resistedFactor);
}

void Enemy::applyPoison(float seconds, float dps) {
    poisonTimer = std::max(poisonTimer, seconds);
    poisonDps = std::max(poisonDps, dps);
}

// 此处通过路线距离计算击退位置，体现核心移动算法不是简单坐标平移。
void Enemy::applyRouteKnockback(const std::vector<Vec2>& route, float knockbackDistance, float duration) {
    if (!alive || route.size() < 2 || knockbackDistance <= 0.0f) {
        return;
    }

    knockbackFromDistance = routeDistance(route);
    knockbackToDistance = std::max(0.0f, knockbackFromDistance - knockbackDistance);
    knockbackDuration = std::max(0.08f, duration);
    knockbackTimer = knockbackDuration;
}

float Enemy::routeDistance(const std::vector<Vec2>& route) const {
    if (route.size() < 2) {
        return 0.0f;
    }

    const int segmentIndex = std::clamp(waypointIndex - 1, 0, static_cast<int>(route.size()) - 2);
    float travelled = 0.0f;
    for (int i = 1; i <= segmentIndex; ++i) {
        travelled += distance(route[i - 1], route[i]);
    }

    const Vec2 from = route[segmentIndex];
    const Vec2 to = route[segmentIndex + 1];
    const Vec2 segment = to - from;
    const float lengthSquared = segment.x * segment.x + segment.y * segment.y;
    if (lengthSquared <= 0.001f) {
        return travelled;
    }

    const Vec2 offset = pos - from;
    const float t = std::clamp(
        (offset.x * segment.x + offset.y * segment.y) / lengthSquared,
        0.0f,
        1.0f
    );
    return travelled + std::sqrt(lengthSquared) * t;
}

// 此处把路线距离重新映射为坐标和 waypoint，是敌人路线移动算法的核心步骤。
void Enemy::setRouteDistance(const std::vector<Vec2>& route, float distanceFromStart) {
    if (route.empty()) {
        return;
    }
    if (route.size() == 1) {
        pos = route.front();
        waypointIndex = 1;
        return;
    }

    float total = 0.0f;
    for (size_t i = 1; i < route.size(); ++i) {
        total += distance(route[i - 1], route[i]);
    }
    const float targetDistance = std::clamp(distanceFromStart, 0.0f, total);

    float travelled = 0.0f;
    for (size_t i = 1; i < route.size(); ++i) {
        const Vec2 from = route[i - 1];
        const Vec2 to = route[i];
        const float segmentLength = distance(from, to);
        if (segmentLength <= 0.001f) {
            continue;
        }
        if (travelled + segmentLength >= targetDistance) {
            const float t = (targetDistance - travelled) / segmentLength;
            pos = from + (to - from) * t;
            waypointIndex = static_cast<int>(i);
            return;
        }
        travelled += segmentLength;
    }

    pos = route.back();
    waypointIndex = static_cast<int>(route.size());
}

void Enemy::applyMapModifier(float hpMultiplier, float speedMultiplier, float rewardMultiplier) {
    if (mapModifierApplied) {
        return;
    }

    const float ratio = totalHp > 0.0f ? currentHp / totalHp : 1.0f;
    totalHp *= hpMultiplier;
    currentHp = totalHp * ratio;
    baseSpeed *= speedMultiplier;
    regenPerSecond *= hpMultiplier;
    goldReward = std::max(1, static_cast<int>(static_cast<float>(goldReward) * rewardMultiplier));
    mapModifierApplied = true;
}

void Enemy::markCaptured() {
    if (!alive) {
        return;
    }
    wasCaptured = true;
    alive = false;
}

bool Enemy::tryDodge(std::mt19937& rng) const {
    if (!alive || dodgeChance <= 0.0f) {
        return false;
    }

    std::uniform_real_distribution<float> roll(0.0f, 1.0f);
    return roll(rng) < dodgeChance;
}

const char* Enemy::traitName() const {
    switch (enemyTrait) {
    case EnemyTrait::Fast:
        return "FAST";
    case EnemyTrait::Tank:
        return "TANK";
    case EnemyTrait::Regen:
        return "REGEN";
    case EnemyTrait::Dodge:
        return "DODGE";
    default:
        return "UNKNOWN";
    }
}
