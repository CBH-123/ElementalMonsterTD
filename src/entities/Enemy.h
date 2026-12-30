#pragma once

#include <random>
#include <vector>

#include "Element.h"
#include "GameTypes.h"

enum class EnemyTrait {
    Fast,
    Tank,
    Regen,
    Dodge
};

enum class EnemyFacing {
    Down,
    Left,
    Right,
    Up
};

/**
 * @brief Runtime enemy entity that follows a route and receives tower effects.
 *
 * Enemy is not derived from GameObject because it is tightly coupled to route
 * progress rather than free placement on the map. The class owns all mutable
 * combat state for one enemy: health, speed, elemental type, trait modifiers,
 * capture/escape flags, poison/slow timers, knockback interpolation, facing,
 * and boss skill thresholds. Game and WaveManager create enemies; towers and
 * CaptureSystem interact with them through this public API.
 *
 * Behavior summary:
 * - Moves along the provided polyline route by accumulating walked distance.
 * - Applies trait behavior every update: regen, slow resistance, dodge chance.
 * - Handles temporary control effects such as slow, poison, knockback, and
 *   boss skill pauses.
 * - Tracks whether it died, escaped, or was captured so Game can remove it and
 *   award rewards.
 *
 * 此处应用了封装：血量、移动距离、异常状态、Boss 技能阈值和走路动画状态
 * are kept inside Enemy, while other systems use public methods instead of
 * changing those fields directly.
 */
class Enemy {
public:
    /**
     * @brief Construct an enemy scaled by element, wave, boss flag, difficulty, and mode.
     *
     * @param element Elemental type used for visuals, type chart, and trait selection.
     * @param wave Wave number used to scale HP, speed, and reward.
     * @param route Route points used to place the enemy at the spawn position.
     * @param bossEnemy Whether this enemy is a boss with extra HP and life damage.
     * @param difficulty Global difficulty that changes base scaling.
     * @param endlessMode Enables endless-mode scaling beyond the normal 10 waves.
     */
    Enemy(Element element, int wave, const std::vector<Vec2>& route, bool bossEnemy = false, Difficulty difficulty = Difficulty::Normal, bool endlessMode = false);

    /**
     * @brief Advance movement and timed status effects.
     *
     * Main algorithm:
     * 1. Tick down poison, slow, knockback, and boss-pause timers.
     * 2. Apply poison damage and regeneration if alive.
     * 3. If knocked back, interpolate route distance toward the previous point.
     * 4. Otherwise move forward along the route using speed and slow factor.
     * 5. Mark the enemy escaped when it reaches the final waypoint.
     *
     * @param dt Elapsed seconds since the previous frame.
     * @param route Current map route polyline.
     */
    void update(float dt, const std::vector<Vec2>& route);

    /**
     * @brief Subtract HP after clamping negative damage away.
     * @param amount Damage amount after Game has applied type multipliers.
     */
    void takeDamage(float amount);

    /**
     * @brief Apply a temporary movement slow.
     * @param seconds Duration in seconds before the slow expires.
     * @param factor Multiplier applied to speed; lower means slower.
     */
    void applySlow(float seconds, float factor);

    /**
     * @brief Apply damage over time.
     * @param seconds Duration in seconds.
     * @param dps Damage per second while active.
     */
    void applyPoison(float seconds, float dps);

    /**
     * @brief Push the enemy backward along the route instead of directly in screen space.
     * @param route Route used to convert current position to route distance.
     * @param distance Backward distance in pixels.
     * @param duration Interpolation time, in seconds.
     */
    void applyRouteKnockback(const std::vector<Vec2>& route, float distance, float duration = 0.34f);

    /**
     * @brief Apply map-level enemy multipliers once after spawning.
     * @param hpMultiplier Multiplier for max/current HP.
     * @param speedMultiplier Multiplier for base movement speed.
     * @param rewardMultiplier Multiplier for gold reward.
     */
    void applyMapModifier(float hpMultiplier, float speedMultiplier, float rewardMultiplier);

    /**
     * @brief Roll the Electric/Dodge trait chance.
     * @param rng Shared random generator owned by Game.
     * @return true when the incoming attack should be ignored.
     */
    bool tryDodge(std::mt19937& rng) const;

    Element element() const { return type; }
    EnemyTrait trait() const { return enemyTrait; }
    const char* traitName() const;
    int id() const { return enemyId; }
    Vec2 position() const { return pos; }
    float hp() const { return currentHp; }
    float maxHp() const { return totalHp; }
    float hpRatio() const { return currentHp / totalHp; }
    int reward() const { return goldReward; }
    int lifeDamage() const { return boss ? 3 : 1; }
    int waveBorn() const { return waveIndex; }
    bool isBoss() const { return boss; }
    bool isAlive() const { return alive; }
    bool escaped() const { return hasEscaped; }
    bool captured() const { return wasCaptured; }
    bool isCapturable() const { return !boss && alive && hpRatio() <= 0.35f; }
    float speed() const { return baseSpeed; }
    bool isKnockedBack() const { return knockbackTimer > 0.0f; }
    bool isBossSkillPaused() const { return bossSkillPauseTimer > 0.0f; }
    EnemyFacing facing() const { return facingDirection; }
    bool isMoving() const { return moving; }
    float walkCycle() const;
    bool bossSkillReady(float threshold) const;
    void triggerBossSkill(float threshold, float pauseSeconds);

    /// Mark this enemy as captured so Game can remove it without counting it as escaped.
    void markCaptured();

private:
    int enemyId = 0;
    Element type = Element::Normal;
    Vec2 pos{};
    float currentHp = 1.0f;
    float totalHp = 1.0f;
    float baseSpeed = 70.0f;
    float regenPerSecond = 0.0f;
    float dodgeChance = 0.0f;
    float slowResistance = 0.0f;
    float slowTimer = 0.0f;
    float slowFactor = 1.0f;
    float poisonTimer = 0.0f;
    float poisonDps = 0.0f;
    float knockbackTimer = 0.0f;
    float knockbackDuration = 0.0f;
    float knockbackFromDistance = 0.0f;
    float knockbackToDistance = 0.0f;
    float bossSkillPauseTimer = 0.0f;
    float walkedDistance = 0.0f;
    int waypointIndex = 1;
    int goldReward = 8;
    int waveIndex = 1;
    EnemyTrait enemyTrait = EnemyTrait::Fast;
    bool boss = false;
    bool alive = true;
    bool hasEscaped = false;
    bool wasCaptured = false;
    bool mapModifierApplied = false;
    bool bossSkill66Used = false;
    bool bossSkill33Used = false;
    bool moving = false;
    EnemyFacing facingDirection = EnemyFacing::Down;

    /// Convert current position to distance along the active route.
    float routeDistance(const std::vector<Vec2>& route) const;

    /// Move to a sampled route distance and update waypoint tracking.
    void setRouteDistance(const std::vector<Vec2>& route, float distanceFromStart);

    /// Update facing/walk animation state from the previous position.
    void recordMovement(Vec2 previousPosition, bool preserveFacing);
};
