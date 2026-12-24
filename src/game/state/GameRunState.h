#pragma once

#include <memory>
#include <vector>

#include "Enemy.h"
#include "GameVisualState.h"
#include "Map.h"
#include "MonsterTower.h"
#include "Player.h"
#include "WaveManager.h"

/**
 * @brief Mutable state for one active tower-defense run.
 *
 * Game keeps application lifetime, screen transitions, and resource ownership.
 * GameRunState groups the gameplay objects that are reset together when a new
 * run starts or an endless save is loaded: map/player/waves, actors, and the
 * short-lived combat visuals derived from those actors.
 */
struct GameRunState {
    Map map;
    Player player;
    WaveManager waves;
    std::vector<Enemy> enemies;
    std::vector<std::unique_ptr<MonsterTower>> towers;
    std::vector<ProjectileVisual> projectiles;
    std::vector<EffectVisual> effects;
    std::vector<CrystalParticle> crystalParticles;
    std::vector<TowerDeathVisual> towerDeathVisuals;
    std::vector<LightningChainVisual> lightningChains;
    AgateRush agateRush;

    /**
     * @brief Clear entities and transient visuals that should not survive a run reset.
     *
     * Map, player, and wave settings are intentionally preserved here because
     * callers often reset those immediately after choosing a mode or loading a
     * save. This function only removes world objects and visual state that
     * reference current enemies/towers.
     */
    void clearRuntimeWorld() {
        enemies.clear();
        towers.clear();
        projectiles.clear();
        effects.clear();
        crystalParticles.clear();
        towerDeathVisuals.clear();
        lightningChains.clear();
        agateRush = AgateRush{};
    }
};
