#pragma once

#include <vector>

#include "Element.h"
#include "Enemy.h"
#include "GameObject.h"
#include "GameTypes.h"

/**
 * @brief Tower type identifiers used by build slots, saves, and texture lookup.
 */
enum class TowerKind {
    Fire,
    Water,
    Grass,
    Electric,
    Agate
};

/**
 * @brief Static balance data for one tower type.
 */
struct TowerInfo {
    TowerKind kind;
    const char* name;
    Element element;
    int cost;
    float damage;
    float range;
    float cooldown;
};

/**
 * @brief Attack data emitted by MonsterTower and consumed by Game.
 *
 * MonsterTower decides whether it can attack and which enemy is targeted.
 * Game then converts this event into a ProjectileVisual, resolves hit effects,
 * applies elemental multipliers, and awards experience.
 */
struct TowerAttackEvent {
    Vec2 from{};
    Vec2 to{};
    int targetEnemyId = -1;
    Element element = Element::Normal;
    TowerKind towerKind = TowerKind::Fire;
    float damage = 0.0f;
    int towerLevel = 1;
    bool evolved = false;
};

/**
 * @brief Immutable data passed to a tower when its projectile hits.
 *
 * Game resolves the common hit first: dodge check, base elemental damage,
 * sound, and hit effect. The concrete tower then receives this context through
 * a virtual function to apply its own secondary behavior.
 */
struct TowerHitContext {
    int targetEnemyId = -1;
    Vec2 hitPosition{};
    Element element = Element::Normal;
    float damage = 0.0f;
    int towerLevel = 1;
};

/**
 * @brief Secondary hit marker requested by tower-specific hit logic.
 *
 * The tower class owns gameplay logic, while Game still owns visual effects.
 * Returning hit markers keeps rendering dependencies out of the tower classes.
 */
struct TowerSecondaryHit {
    Vec2 position{};
    Element element = Element::Normal;
};

const TowerInfo& towerInfo(TowerKind kind);
TowerKind towerKindFromSlot(int slot);

/**
 * @brief Abstract base class for all buildable monster towers.
 *
 * Inheritance hierarchy for the course project:
 * GameObject -> MonsterTower -> FireTower / WaterTower / GrassTower / ElectricTower.
 *
 * MonsterTower implements shared behavior: position, grid cell ownership,
 * cooldown, target search, attack event creation, level, XP, and common level-up
 * stat scaling. Derived tower classes provide concrete upgrade() and
 * applySpecialHitEffect() overrides so the game can store towers polymorphically
 * through std::unique_ptr<MonsterTower>.
 *
 * 此处应用了封装、继承和多态：Game 只持有 MonsterTower 指针，不需要知道
 * concrete tower type, while each subclass controls its own upgrade and special
 * hit behavior.
 */
class MonsterTower : public GameObject {
public:
    MonsterTower(TowerKind kind, GridPos cell, Vec2 position, float damageMultiplier = 1.0f, float rangeBonus = 0.0f, float cooldownMultiplier = 1.0f);

    /**
     * @brief Advance cooldown and attack animation timers.
     * @param dt Elapsed seconds since the previous frame.
     */
    void update(float dt) override;

    /**
     * @brief Try to attack the nearest living enemy inside range.
     *
     * Algorithm:
     * 1. Find the nearest living target inside squared attack range.
     * 2. Update the tower's left/front or right/back facing from target offset.
     * 3. Abort when cooldown is still active.
     * 4. Fill TowerAttackEvent with source, target, damage, element, and level.
     * 5. Store attack direction for the matching casting animation.
     * 6. Reset cooldown and animation timer.
     *
     * @param enemies Current enemy list owned by Game.
     * @param attackEvent Output event used by Game to spawn a projectile.
     * @return true when an attack was fired.
     */
    virtual bool attackEnemies(std::vector<Enemy>& enemies, TowerAttackEvent& attackEvent);

    /// Pure virtual upgrade hook implemented by each concrete tower type.
    /// 此处应用了纯虚函数，强制派生塔类提供自己的升级逻辑。
    virtual bool upgrade() = 0;

    /**
     * @brief Apply tower-specific secondary behavior after a projectile hit.
     *
     * @param target The primary enemy already damaged by Game.
     * @param enemies Full enemy list for splash or chain effects.
     * @param context Read-only hit data such as level, damage, element, and hit position.
     * @param secondaryHits Output positions where Game should spawn extra hit visuals.
     */
    virtual void applySpecialHitEffect(
        Enemy& target,
        std::vector<Enemy>& enemies,
        const TowerHitContext& context,
        std::vector<TowerSecondaryHit>& secondaryHits
    ) const;

    // Queries
    bool containsCell(GridPos other) const { return cell.x == other.x && cell.y == other.y; }

    TowerKind kind() const { return towerKind; }
    Element element() const { return attackElement; }
    GridPos gridCell() const { return cell; }
    Vec2 position() const { return pos; }
    int level() const { return towerLevel; }
    int experience() const { return xp; }
    int upgradeCost() const;
    float range() const { return attackRange; }
    float getDamage() const { return damage; }
    float getCooldown() const { return cooldown; }
    bool isMaxLevel() const { return towerLevel >= 3; }
    bool isEvolved() const { return towerLevel >= 2; }
    bool isAttackAnimating() const { return attackAnimationTime > 0.0f; }
    float attackAnimationProgress() const;
    Vec2 attackDirection() const { return lastAttackDirection; }
    bool usesBackFacingSprite() const { return facingBack; }
    void setBackFacingSprite(bool backFacing) { facingBack = backFacing; }
    bool facesRightSide() const { return facingRight; }
    void setFacingRightSide(bool rightSide) { facingRight = rightSide; }

    void addExperience(int amount);

protected:
    /// Shared upgrade algorithm used by concrete tower overrides.
    bool upgradeWithSharedStats();

    /// Applies stat multipliers for level-up, shared by all concrete towers.
    void applyLevelUpStats();

    /// Find the nearest living enemy in range; returns -1 if no target is available.
    int findTarget(const std::vector<Enemy>& enemies) const;

    /// Update two-direction facing from target offset; vertical screen depth has priority.
    void updateFacingToward(Vec2 targetPosition);

    TowerKind towerKind = TowerKind::Fire;
    Element attackElement = Element::Fire;
    GridPos cell{};
    int towerLevel = 1;
    int xp = 0;
    float damage = 20.0f;
    float attackRange = 110.0f;
    float cooldown = 0.8f;
    float cooldownLeft = 0.0f;
    Vec2 lastAttackDirection{1.0f, 0.0f};
    bool facingBack = false;
    bool facingRight = false;
    float attackAnimationTime = 0.0f;
    float attackAnimationDuration = 0.24f;
};
