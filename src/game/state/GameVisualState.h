#pragma once

#include <vector>

#include <SDL3/SDL.h>

#include "GameTypes.h"
#include "ShopSkin.h"

/**
 * @brief Kinds of short-lived visual effects rendered by the combat renderer.
 */
enum class EffectKind {
    Hit,
    Capture,
    Death,
    LevelUp,
    AgateStrike,
    AgateDeploy,
    AgateVanish
};

/**
 * @brief Runtime-only projectile animation and pending-hit data.
 *
 * Projectiles are spawned from TowerAttackEvent, travel visually toward the
 * current target position, and resolve damage when they arrive or time out.
 * They are not saved; endless-mode resume reconstructs only towers/enemies.
 */
struct ProjectileVisual {
    Vec2 from{};
    Vec2 to{};
    Vec2 position{};
    Vec2 previousPosition{};
    int targetEnemyId = -1;
    int sourceTowerIndex = -1;
    Element element = Element::Normal;
    TowerKind towerKind = TowerKind::Fire;
    ShopSkinId skinId = ShopSkinId::Count;
    float damage = 0.0f;
    float age = 0.0f;
    float launchDelay = 0.06f;
    float duration = 0.24f;
    float speed = 420.0f;
    float maxLifetime = 1.60f;
    int towerLevel = 1;
    bool evolved = false;
    bool spawnedHit = false;
};

/**
 * @brief Runtime-only effect particle/sprite state.
 *
 * The same container stores hit, capture, death, Agate, and level-up visuals.
 * stage is used by evolution/official skin effects; intensity lets callers
 * scale a hit without adding new effect classes.
 */
struct EffectVisual {
    Vec2 position{};
    EffectKind kind = EffectKind::Hit;
    Element element = Element::Normal;
    ShopSkinId skinId = ShopSkinId::Count;
    float intensity = 1.0f;
    float age = 0.0f;
    float duration = 0.32f;
    int size = 64;
    int stage = 1;
};

/// Small moving shards spawned by crystal/Agate effects.
struct CrystalParticle {
    Vec2 position{};
    Vec2 velocity{};
    SDL_Color color{120, 220, 255, 255};
    float age = 0.0f;
    float duration = 0.5f;
    int size = 4;
};

/// Fade-out snapshot used when a tower is destroyed by a boss skill.
struct TowerDeathVisual {
    TowerKind kind = TowerKind::Fire;
    Vec2 position{};
    Element element = Element::Fire;
    int level = 1;
    bool backFacing = false;
    bool facingRight = false;
    float age = 0.0f;
    float duration = 1.35f;
};

/**
 * @brief Short visual arc spawned by Electric tower chain damage.
 *
 * The arc appears after a small delay so secondary hits feel like they
 * propagate outward from the primary target instead of flashing all at once.
 */
struct LightningChainVisual {
    Vec2 from{};
    Vec2 to{};
    float age = 0.0f;
    float delay = 0.0f;
    float duration = 0.24f;
    int textureIndex = 0;
    int size = 82;
};

enum class AgateRushPhase {
    Inactive,
    Summoning,
    Rushing,
    Vanishing
};

/**
 * @brief State machine for Agate's one-use road rush.
 *
 * The rush starts with a summon effect, travels backward along the route,
 * records hit enemy ids to avoid repeated damage, and then fades out.
 */
struct AgateRush {
    AgateRushPhase phase = AgateRushPhase::Inactive;
    Vec2 position{};
    float routeDistance = 0.0f;
    float angleDegrees = 0.0f;
    float phaseTimer = 0.0f;
    float trailTimer = 0.0f;
    std::vector<int> hitEnemyIds;

    bool active() const { return phase != AgateRushPhase::Inactive; }
};
