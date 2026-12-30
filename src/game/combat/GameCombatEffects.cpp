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
 * @brief Spawn one short-lived combat or utility visual effect.
 *
 * @param position World-space center of the effect.
 * @param kind Effect category that determines duration, size, and render style.
 * @param element Element used for fallback color.
 * @param skinId Optional equipped tower skin used to tint official hit effects.
 * @param stage Evolution stage used by level-up/official skin effects.
 * @param intensity Scale factor for hit size and alpha.
 */
void Game::spawnEffect(Vec2 position, EffectKind kind, Element element, ShopSkinId skinId, int stage, float intensity) {
    EffectVisual effect{};
    effect.position = position;
    effect.kind = kind;
    effect.element = element;
    effect.skinId = skinId;
    effect.stage = std::clamp(stage, 1, 3);
    effect.intensity = std::clamp(intensity, 0.2f, 1.0f);

    switch (kind) {
    case EffectKind::Hit:
        effect.duration = 0.28f;
        effect.size = 54;
        break;
    case EffectKind::Capture:
        effect.duration = 0.52f;
        effect.size = 76;
        break;
    case EffectKind::Death:
        effect.duration = 0.46f;
        effect.size = 72;
        break;
    case EffectKind::LevelUp:
        effect.duration = 0.82f;
        effect.size = 118;
        break;
    case EffectKind::AgateStrike:
        effect.duration = 0.38f;
        effect.size = 92;
        break;
    case EffectKind::AgateDeploy:
        effect.duration = 0.58f;
        effect.size = 178;
        break;
    case EffectKind::AgateVanish:
        effect.duration = 0.52f;
        effect.size = 196;
        break;
    }

    effects.push_back(effect);
}

/**
 * @brief Advance effect timers and remove expired effect sprites.
 * @param dt Elapsed seconds for this frame.
 */
void Game::updateEffects(float dt) {
    for (EffectVisual& effect : effects) {
        effect.age += dt;
    }

    effects.erase(
        std::remove_if(
            effects.begin(),
            effects.end(),
            [](const EffectVisual& effect) {
                return effect.age >= effect.duration;
            }
        ),
        effects.end()
    );
}

/**
 * @brief Spawn a delayed lightning-chain visual between two enemies.
 *
 * @param from First hit position.
 * @param to Secondary hit position.
 * @param delay Delay before the chain appears, used to create propagation.
 */
void Game::spawnLightningChain(Vec2 from, Vec2 to, float delay) {
    LightningChainVisual chain{};
    chain.from = from;
    chain.to = to;
    chain.age = -std::max(0.0f, delay);
    chain.delay = std::max(0.0f, delay);
    chain.duration = 0.22f;
    chain.textureIndex = static_cast<int>(rng() % 4);
    chain.size = 30 + static_cast<int>(rng() % 12);
    lightningChains.push_back(chain);
}

/**
 * @brief Advance lightning-chain timers and remove completed arcs.
 * @param dt Elapsed seconds for this frame.
 */
void Game::updateLightningChains(float dt) {
    for (LightningChainVisual& chain : lightningChains) {
        chain.age += dt;
    }

    lightningChains.erase(
        std::remove_if(
            lightningChains.begin(),
            lightningChains.end(),
            [](const LightningChainVisual& chain) {
                return chain.age >= chain.duration;
            }
        ),
        lightningChains.end()
    );
}

/**
 * @brief Advance tower death snapshots created by boss skills.
 * @param dt Elapsed seconds for this frame.
 */
void Game::updateTowerDeathVisuals(float dt) {
    for (TowerDeathVisual& visual : towerDeathVisuals) {
        visual.age += dt;
    }

    towerDeathVisuals.erase(
        std::remove_if(
            towerDeathVisuals.begin(),
            towerDeathVisuals.end(),
            [](const TowerDeathVisual& visual) {
                return visual.age >= visual.duration;
            }
        ),
        towerDeathVisuals.end()
    );
}

/**
 * @brief Emit crystal particles from Agate and boss impact effects.
 *
 * @param position World-space origin of the burst.
 * @param count Number of particles to create.
 * @param direction Preferred emission direction; normalized when possible.
 * @param forwardBias Extra velocity added along direction.
 */
void Game::spawnCrystalBurst(Vec2 position, int count, Vec2 direction, float forwardBias) {
    const float directionLength = std::sqrt(direction.x * direction.x + direction.y * direction.y);
    if (directionLength > 0.001f) {
        direction.x /= directionLength;
        direction.y /= directionLength;
    }

    std::uniform_real_distribution<float> angleRoll(0.0f, 6.2831853f);
    std::uniform_real_distribution<float> speedRoll(70.0f, 245.0f);
    std::uniform_real_distribution<float> durationRoll(0.28f, 0.72f);
    std::uniform_int_distribution<int> sizeRoll(2, 7);
    std::uniform_int_distribution<int> colorRoll(0, 2);

    for (int i = 0; i < count; ++i) {
        const float angle = angleRoll(rng);
        const float speed = speedRoll(rng);
        CrystalParticle particle{};
        particle.position = position;
        particle.velocity = Vec2{
            std::cos(angle) * speed + direction.x * forwardBias,
            std::sin(angle) * speed + direction.y * forwardBias
        };
        particle.duration = durationRoll(rng);
        particle.size = sizeRoll(rng);
        switch (colorRoll(rng)) {
        case 0:
            particle.color = SDL_Color{104, 224, 255, 255};
            break;
        case 1:
            particle.color = SDL_Color{220, 250, 255, 255};
            break;
        default:
            particle.color = SDL_Color{138, 130, 255, 255};
            break;
        }
        crystalParticles.push_back(particle);
    }
}

/**
 * @brief Advance crystal particles with exponential damping and remove expired ones.
 * @param dt Elapsed seconds for this frame.
 */
void Game::updateCrystalParticles(float dt) {
    for (CrystalParticle& particle : crystalParticles) {
        particle.age += dt;
        particle.position = particle.position + particle.velocity * dt;
        particle.velocity = particle.velocity * std::pow(0.08f, dt);
    }
    crystalParticles.erase(
        std::remove_if(
            crystalParticles.begin(),
            crystalParticles.end(),
            [](const CrystalParticle& particle) { return particle.age >= particle.duration; }
        ),
        crystalParticles.end()
    );
}

