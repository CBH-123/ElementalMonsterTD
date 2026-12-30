#pragma once

#include "MonsterTower.h"

/**
 * @brief Fire-element concrete tower.
 *
 * The class currently reuses MonsterTower's shared targeting/cooldown logic and
 * provides the polymorphic upgrade() implementation required by the tower base
 * class. Fire-specific splash behavior is resolved by applySpecialHitEffect().
 * 此处通过 override 实现火塔的特殊攻击，满足“多态行为差异”的课程要求。
 */
class FireTower : public MonsterTower {
public:
    FireTower(GridPos cell, Vec2 position, float damageMultiplier = 1.0f, float rangeBonus = 0.0f, float cooldownMultiplier = 1.0f);

    bool upgrade() override;
    void applySpecialHitEffect(Enemy& target, std::vector<Enemy>& enemies, const TowerHitContext& context, std::vector<TowerSecondaryHit>& secondaryHits) const override;
    void update(float dt) override;
};

/**
 * @brief Water-element concrete tower. Its polymorphic hit effect applies slow.
 *
 * 此处通过继承复用 MonsterTower 的通用攻击流程，只重写水塔的减速效果。
 */
class WaterTower : public MonsterTower {
public:
    WaterTower(GridPos cell, Vec2 position, float damageMultiplier = 1.0f, float rangeBonus = 0.0f, float cooldownMultiplier = 1.0f);

    bool upgrade() override;
    void applySpecialHitEffect(Enemy& target, std::vector<Enemy>& enemies, const TowerHitContext& context, std::vector<TowerSecondaryHit>& secondaryHits) const override;
    void update(float dt) override;
};

/**
 * @brief Grass-element concrete tower. Its polymorphic hit effect applies poison.
 *
 * 此处通过派生类封装草塔毒伤规则，避免在 Game 中写大量类型判断。
 */
class GrassTower : public MonsterTower {
public:
    GrassTower(GridPos cell, Vec2 position, float damageMultiplier = 1.0f, float rangeBonus = 0.0f, float cooldownMultiplier = 1.0f);

    bool upgrade() override;
    void applySpecialHitEffect(Enemy& target, std::vector<Enemy>& enemies, const TowerHitContext& context, std::vector<TowerSecondaryHit>& secondaryHits) const override;
    void update(float dt) override;
};

/**
 * @brief Electric-element concrete tower. Its polymorphic hit effect chains damage.
 *
 * 此处通过多态扩展电塔连锁攻击，展示同一接口下的不同行为。
 */
class ElectricTower : public MonsterTower {
public:
    ElectricTower(GridPos cell, Vec2 position, float damageMultiplier = 1.0f, float rangeBonus = 0.0f, float cooldownMultiplier = 1.0f);

    bool upgrade() override;
    void applySpecialHitEffect(Enemy& target, std::vector<Enemy>& enemies, const TowerHitContext& context, std::vector<TowerSecondaryHit>& secondaryHits) const override;
    void update(float dt) override;
};
