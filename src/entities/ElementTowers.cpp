#include "ElementTowers.h"

#include <algorithm>

#include "TypeChart.h"

// ---------------------------------------------------------------------------
// FireTower
// ---------------------------------------------------------------------------
FireTower::FireTower(GridPos cell, Vec2 position, float damageMultiplier, float rangeBonus, float cooldownMultiplier)
    : MonsterTower(TowerKind::Fire, cell, position, damageMultiplier, rangeBonus, cooldownMultiplier) {}

bool FireTower::upgrade() {
    return upgradeWithSharedStats();
}

void FireTower::applySpecialHitEffect(
    Enemy& target,
    std::vector<Enemy>& enemies,
    const TowerHitContext& context,
    std::vector<TowerSecondaryHit>& secondaryHits
) const {
    (void)target;
    const int level = std::clamp(context.towerLevel, 1, 3);
    if (level < 2) {
        return;
    }

    const float splashRange = level == 3 ? 60.0f : 46.0f;
    const float splashDamage = level == 3 ? 0.62f : 0.45f;
    const float splashRangeSquared = splashRange * splashRange;
    for (Enemy& enemy : enemies) {
        if (enemy.id() == context.targetEnemyId || !enemy.isAlive()) {
            continue;
        }
        if (distanceSquared(context.hitPosition, enemy.position()) <= splashRangeSquared) {
            enemy.takeDamage(
                context.damage *
                splashDamage *
                TypeChart::multiplier(context.element, enemy.element())
            );
            secondaryHits.push_back(TowerSecondaryHit{enemy.position(), context.element});
        }
    }
}

void FireTower::update(float dt) {
    MonsterTower::update(dt);
}

// ---------------------------------------------------------------------------
// WaterTower
// ---------------------------------------------------------------------------
WaterTower::WaterTower(GridPos cell, Vec2 position, float damageMultiplier, float rangeBonus, float cooldownMultiplier)
    : MonsterTower(TowerKind::Water, cell, position, damageMultiplier, rangeBonus, cooldownMultiplier) {}

bool WaterTower::upgrade() {
    return upgradeWithSharedStats();
}

void WaterTower::applySpecialHitEffect(
    Enemy& target,
    std::vector<Enemy>& enemies,
    const TowerHitContext& context,
    std::vector<TowerSecondaryHit>& secondaryHits
) const {
    (void)enemies;
    (void)secondaryHits;
    const int level = std::clamp(context.towerLevel, 1, 3);
    const float slowDuration = level == 3 ? 2.35f : (level == 2 ? 1.8f : 1.1f);
    const float slowFactor = level == 3 ? 0.38f : (level == 2 ? 0.45f : 0.62f);
    target.applySlow(slowDuration, slowFactor);
}

void WaterTower::update(float dt) {
    MonsterTower::update(dt);
}

// ---------------------------------------------------------------------------
// GrassTower
// ---------------------------------------------------------------------------
GrassTower::GrassTower(GridPos cell, Vec2 position, float damageMultiplier, float rangeBonus, float cooldownMultiplier)
    : MonsterTower(TowerKind::Grass, cell, position, damageMultiplier, rangeBonus, cooldownMultiplier) {}

bool GrassTower::upgrade() {
    return upgradeWithSharedStats();
}

void GrassTower::applySpecialHitEffect(
    Enemy& target,
    std::vector<Enemy>& enemies,
    const TowerHitContext& context,
    std::vector<TowerSecondaryHit>& secondaryHits
) const {
    (void)enemies;
    (void)secondaryHits;
    const int level = std::clamp(context.towerLevel, 1, 3);
    const float poisonDuration = level == 3 ? 3.4f : (level == 2 ? 2.8f : 1.8f);
    const float poisonDamage = context.damage * (level == 3 ? 0.38f : (level == 2 ? 0.28f : 0.18f));
    target.applyPoison(poisonDuration, poisonDamage);
}

void GrassTower::update(float dt) {
    MonsterTower::update(dt);
}

// ---------------------------------------------------------------------------
// ElectricTower
// ---------------------------------------------------------------------------
ElectricTower::ElectricTower(GridPos cell, Vec2 position, float damageMultiplier, float rangeBonus, float cooldownMultiplier)
    : MonsterTower(TowerKind::Electric, cell, position, damageMultiplier, rangeBonus, cooldownMultiplier) {}

bool ElectricTower::upgrade() {
    return upgradeWithSharedStats();
}

void ElectricTower::applySpecialHitEffect(
    Enemy& target,
    std::vector<Enemy>& enemies,
    const TowerHitContext& context,
    std::vector<TowerSecondaryHit>& secondaryHits
) const {
    (void)target;
    const int level = std::clamp(context.towerLevel, 1, 3);
    if (level < 2) {
        return;
    }

    int chained = 0;
    const int maxChains = level == 3 ? 3 : 2;
    const float chainDamage = level == 3 ? 0.72f : 0.55f;
    constexpr float chainRange = 84.0f;
    constexpr float chainRangeSquared = chainRange * chainRange;
    for (Enemy& enemy : enemies) {
        if (chained >= maxChains) {
            break;
        }
        if (enemy.id() == context.targetEnemyId || !enemy.isAlive()) {
            continue;
        }
        if (distanceSquared(context.hitPosition, enemy.position()) <= chainRangeSquared) {
            enemy.takeDamage(
                context.damage *
                chainDamage *
                TypeChart::multiplier(context.element, enemy.element())
            );
            secondaryHits.push_back(TowerSecondaryHit{enemy.position(), context.element});
            chained += 1;
        }
    }
}

void ElectricTower::update(float dt) {
    MonsterTower::update(dt);
}
