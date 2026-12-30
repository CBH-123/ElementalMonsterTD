#include "MonsterTower.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

#include "TypeChart.h"

namespace {
const std::array<TowerInfo, 5> kTowerInfos = {{
    {TowerKind::Fire, "PYRO", Element::Fire, 55, 26.0f, 118.0f, 0.72f},
    {TowerKind::Water, "AQUA", Element::Water, 50, 18.0f, 112.0f, 0.86f},
    {TowerKind::Grass, "BUD", Element::Grass, 45, 15.0f, 128.0f, 0.95f},
    {TowerKind::Electric, "SPARK", Element::Electric, 65, 21.0f, 132.0f, 0.92f},
    {TowerKind::Agate, "AGATE", Element::Water, 100, 30.0f, 0.0f, 0.0f}
}};
}

const TowerInfo& towerInfo(TowerKind kind) {
    for (const TowerInfo& info : kTowerInfos) {
        if (info.kind == kind) {
            return info;
        }
    }
    return kTowerInfos.front();
}

TowerKind towerKindFromSlot(int slot) {
    switch (slot) {
    case 1:
        return TowerKind::Fire;
    case 2:
        return TowerKind::Water;
    case 3:
        return TowerKind::Grass;
    case 4:
        return TowerKind::Electric;
    case 5:
        return TowerKind::Agate;
    default:
        return TowerKind::Fire;
    }
}

MonsterTower::MonsterTower(TowerKind kind, GridPos gridCell, Vec2 position, float damageMultiplier, float rangeBonus, float cooldownMultiplier)
    : towerKind(kind), cell(gridCell) {
    pos = position;
    const TowerInfo& info = towerInfo(kind);
    attackElement = info.element;
    damage = info.damage * damageMultiplier;
    attackRange = info.range + rangeBonus;
    cooldown = info.cooldown * cooldownMultiplier;
}

void MonsterTower::update(float dt) {
    if (cooldownLeft > 0.0f) {
        cooldownLeft -= dt;
    }
    if (attackAnimationTime > 0.0f) {
        attackAnimationTime = std::max(0.0f, attackAnimationTime - dt);
    }
}

bool MonsterTower::attackEnemies(std::vector<Enemy>& enemies, TowerAttackEvent& attackEvent) {
    const int target = findTarget(enemies);
    if (target >= 0) {
        updateFacingToward(enemies[target].position());
    }

    if (cooldownLeft > 0.0f) {
        return false;
    }

    if (target >= 0) {
        attackEvent = TowerAttackEvent{
            pos,
            enemies[target].position(),
            enemies[target].id(),
            attackElement,
            towerKind,
            damage,
            towerLevel,
            isEvolved()
        };
        const Vec2 targetOffset = attackEvent.to - pos;
        const float targetDistance = std::sqrt(
            targetOffset.x * targetOffset.x + targetOffset.y * targetOffset.y
        );
        if (targetDistance > 0.001f) {
            lastAttackDirection = targetOffset * (1.0f / targetDistance);
        }
        switch (towerKind) {
        case TowerKind::Fire:
            attackAnimationDuration = 0.22f;
            break;
        case TowerKind::Water:
            attackAnimationDuration = 0.26f;
            break;
        case TowerKind::Grass:
            attackAnimationDuration = 0.28f;
            break;
        case TowerKind::Electric:
            attackAnimationDuration = 0.20f;
            break;
        case TowerKind::Agate:
            attackAnimationDuration = 0.24f;
            break;
        }
        attackAnimationTime = attackAnimationDuration;
        cooldownLeft = cooldown;
        return true;
    }

    return false;
}

void MonsterTower::applySpecialHitEffect(
    Enemy& target,
    std::vector<Enemy>& enemies,
    const TowerHitContext& context,
    std::vector<TowerSecondaryHit>& secondaryHits
) const {
    (void)target;
    (void)enemies;
    (void)context;
    (void)secondaryHits;
}

float MonsterTower::attackAnimationProgress() const {
    if (attackAnimationDuration <= 0.0f) {
        return 1.0f;
    }
    return std::clamp(
        1.0f - attackAnimationTime / attackAnimationDuration,
        0.0f,
        1.0f
    );
}

int MonsterTower::upgradeCost() const {
    if (towerLevel <= 1) {
        return 50;
    }
    if (towerLevel == 2) {
        return 100;
    }
    return 0;
}

bool MonsterTower::upgradeWithSharedStats() {
    if (isMaxLevel()) {
        return false;
    }
    towerLevel += 1;
    applyLevelUpStats();
    return true;
}

void MonsterTower::applyLevelUpStats() {
    if (towerLevel == 2) {
        damage *= 1.55f;
        attackRange += 16.0f;
        cooldown *= 0.84f;
    } else if (towerLevel == 3) {
        damage *= 1.32f;
        attackRange += 14.0f;
        cooldown *= 0.88f;
    }
}

int MonsterTower::findTarget(const std::vector<Enemy>& enemies) const {
    int bestIndex = -1;
    float bestDistance = std::numeric_limits<float>::max();
    const float rangeSquared = attackRange * attackRange;

    for (int i = 0; i < static_cast<int>(enemies.size()); ++i) {
        if (!enemies[i].isAlive()) {
            continue;
        }

        const float d = distanceSquared(pos, enemies[i].position());
        if (d <= rangeSquared && d < bestDistance) {
            bestDistance = d;
            bestIndex = i;
        }
    }

    return bestIndex;
}

void MonsterTower::updateFacingToward(Vec2 targetPosition) {
    constexpr float kFacingDeadZone = 2.0f;
    const Vec2 offset = targetPosition - pos;
    if (std::abs(offset.y) > kFacingDeadZone) {
        facingBack = offset.y < 0.0f;
    }
    if (std::abs(offset.x) > kFacingDeadZone) {
        facingRight = offset.x > 0.0f;
    }
}

void MonsterTower::addExperience(int amount) {
    xp += amount;
}
