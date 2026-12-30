#pragma once

#include <array>

#include <SDL3/SDL.h>

#include "Element.h"
#include "Enemy.h"
#include "Map.h"
#include "MonsterTower.h"
#include "ShopSkin.h"

class Renderer;

inline constexpr int kOfficialAnimationFrameCount = 8;

/**
 * @brief Fixed-size animation frame table for an official pixel tower stage.
 *
 * TextureManager samples eight frames from each stage directory and stores a
 * stable staticFrame fallback for menus, tower death visuals, and level-up
 * effects. The textures are owned by TextureManager and destroyed in release().
 */
struct OfficialAnimationSet {
    std::array<SDL_Texture*, kOfficialAnimationFrameCount> frames{};
    SDL_Texture* staticFrame = nullptr;

    /// Returns true when at least the static fallback frame loaded successfully.
    bool valid() const { return staticFrame != nullptr; }
};

/**
 * @brief Raw SDL texture table used by gameplay rendering.
 *
 * The table intentionally mirrors the old Game-owned texture fields so render
 * code can keep simple direct access while TextureManager owns load/release.
 */
struct TextureAssets {
    SDL_Texture* menuBackground = nullptr;
    SDL_Texture* titleLogo = nullptr;
    SDL_Texture* menuLargeButton = nullptr;
    SDL_Texture* endlessButton = nullptr;
    SDL_Texture* buttonBack = nullptr;
    SDL_Texture* missionCompletedBanner = nullptr;
    SDL_Texture* bossWarningBanner = nullptr;
    SDL_Texture* victoryBanner = nullptr;
    SDL_Texture* defeatBanner = nullptr;
    SDL_Texture* mapMeadow = nullptr;
    SDL_Texture* mapRiverbend = nullptr;
    SDL_Texture* mapRuins = nullptr;
    SDL_Texture* tileGrass = nullptr;
    SDL_Texture* terrainTotemChannel = nullptr;
    SDL_Texture* terrainTotemGrove = nullptr;
    SDL_Texture* terrainTotemCrystal = nullptr;
    SDL_Texture* terrainTotemCracked = nullptr;
    SDL_Texture* terrainTotemEmber = nullptr;
    SDL_Texture* fireTower = nullptr;
    SDL_Texture* waterTower = nullptr;
    SDL_Texture* grassTower = nullptr;
    SDL_Texture* electricTower = nullptr;
    SDL_Texture* fireCharmanderSkin = nullptr;
    SDL_Texture* waterBlastoiseSkin = nullptr;
    SDL_Texture* grassBulbasaurSkin = nullptr;
    SDL_Texture* electricPikachuSkin = nullptr;
    SDL_Texture* fireCharmanderOfficialSkin = nullptr;
    SDL_Texture* waterBlastoiseOfficialSkin = nullptr;
    SDL_Texture* grassBulbasaurOfficialSkin = nullptr;
    SDL_Texture* electricPikachuOfficialSkin = nullptr;
    SDL_Texture* fireCharmanderOfficialCast = nullptr;
    SDL_Texture* waterBlastoiseOfficialCast = nullptr;
    SDL_Texture* grassBulbasaurOfficialCast = nullptr;
    SDL_Texture* electricPikachuOfficialCast = nullptr;
    SDL_Texture* agateTower = nullptr;
    SDL_Texture* obstacleRock = nullptr;
    SDL_Texture* obstacleRiverRock = nullptr;
    SDL_Texture* obstacleTree = nullptr;
    SDL_Texture* obstacleCrystal = nullptr;
    SDL_Texture* obstacleRubble = nullptr;
    SDL_Texture* fireEnemy = nullptr;
    SDL_Texture* waterEnemy = nullptr;
    SDL_Texture* grassEnemy = nullptr;
    SDL_Texture* electricEnemy = nullptr;
    SDL_Texture* fireEnemyWalk = nullptr;
    SDL_Texture* waterEnemyWalk = nullptr;
    SDL_Texture* grassEnemyWalk = nullptr;
    SDL_Texture* electricEnemyWalk = nullptr;
    SDL_Texture* fireBoss = nullptr;
    SDL_Texture* waterBoss = nullptr;
    SDL_Texture* grassBoss = nullptr;
    SDL_Texture* electricBoss = nullptr;
    SDL_Texture* iconCoin = nullptr;
    SDL_Texture* iconHeart = nullptr;
    SDL_Texture* iconCaptureBall = nullptr;
    SDL_Texture* iconFast = nullptr;
    SDL_Texture* iconTank = nullptr;
    SDL_Texture* iconRegen = nullptr;
    SDL_Texture* iconDodge = nullptr;
    SDL_Texture* iconScore = nullptr;
    SDL_Texture* iconVolume = nullptr;
    SDL_Texture* iconFullscreen = nullptr;
    SDL_Texture* iconWave = nullptr;
    SDL_Texture* rankS = nullptr;
    SDL_Texture* rankA = nullptr;
    SDL_Texture* rankB = nullptr;
    SDL_Texture* rankC = nullptr;
    SDL_Texture* rankD = nullptr;
    SDL_Texture* fireProjectile = nullptr;
    SDL_Texture* waterProjectile = nullptr;
    SDL_Texture* grassProjectile = nullptr;
    SDL_Texture* electricProjectile = nullptr;
    SDL_Texture* lightning1 = nullptr;
    SDL_Texture* lightning2 = nullptr;
    SDL_Texture* lightning3 = nullptr;
    SDL_Texture* lightning4 = nullptr;
    SDL_Texture* hitEffect = nullptr;
    SDL_Texture* captureEffect = nullptr;
    SDL_Texture* deathEffect = nullptr;
    SDL_Texture* agateStrike = nullptr;
    SDL_Texture* agateSwing = nullptr;
    SDL_Texture* agateDeployBurst = nullptr;
    SDL_Texture* agateVanishBurst = nullptr;
    SDL_Texture* agateUltimateCrest = nullptr;
    SDL_Texture* bossUltimateCrest = nullptr;
    SDL_Texture* fantasyPanelFrame = nullptr;
};

/**
 * @brief Owns all SDL_Texture resources used by gameplay and UI rendering.
 *
 * TextureManager has no inheritance relationship; it is a concrete resource
 * owner composed by ResourceManager. It centralizes three jobs:
 * 1. Load every image asset once during startup.
 * 2. Release textures in the reverse lifecycle during shutdown.
 * 3. Provide semantic lookup helpers so render code asks for "fire projectile"
 *    or "official water level 2 animation" instead of touching file paths.
 */
class TextureManager {
public:
    /**
     * @brief Load UI, tower, enemy, projectile, effect, map, skin, and animation textures.
     * @param renderer Renderer wrapper used to create SDL_Texture objects.
     */
    void load(Renderer& renderer);

    /**
     * @brief Destroy all loaded SDL textures and clear animation frame tables.
     * @param renderer Renderer wrapper that owns the matching destroy helper.
     */
    void release(Renderer& renderer);

    TextureAssets& assets() { return textures; }
    const TextureAssets& assets() const { return textures; }

    /// Lookup background texture for the selected map.
    SDL_Texture* mapTexture(MapId id) const;

    /// Lookup the currently equipped texture for a tower kind, including active skins.
    SDL_Texture* towerTexture(TowerKind kind) const;

    /// Lookup static shop skin preview texture.
    SDL_Texture* shopSkinTexture(ShopSkinId id) const;

    /// Lookup legacy official cast sheet texture used as fallback when frames are unavailable.
    SDL_Texture* officialCastTexture(ShopSkinId id) const;

    /// Lookup obstacle sprite by map obstacle type.
    SDL_Texture* obstacleTexture(MapObstacle obstacle) const;

    /// Lookup flat terrain-bonus decal by map terrain type.
    SDL_Texture* terrainTotemTexture(MapTerrain terrain) const;

    /// Lookup normal enemy idle texture by element.
    SDL_Texture* enemyTexture(Element element) const;

    /// Lookup enemy walking texture by element.
    SDL_Texture* enemyWalkTexture(Element element) const;

    /// Lookup boss texture by element.
    SDL_Texture* bossTexture(Element element) const;

    /// Lookup UI trait icon for enemy codex and HUD panels.
    SDL_Texture* traitIconTexture(EnemyTrait trait) const;

    /// Lookup final-rank badge texture.
    SDL_Texture* rankTexture(char rank) const;

    /// Lookup projectile texture by elemental damage type.
    SDL_Texture* projectileTexture(Element element) const;
    SDL_Texture* hitEffectTexture() const { return textures.hitEffect; }
    SDL_Texture* captureEffectTexture() const { return textures.captureEffect; }
    SDL_Texture* deathEffectTexture() const { return textures.deathEffect; }
    SDL_Texture* agateStrikeTexture() const { return textures.agateStrike; }
    SDL_Texture* agateDeployTexture() const { return textures.agateDeployBurst; }
    SDL_Texture* agateVanishTexture() const { return textures.agateVanishBurst; }

    /// Lookup one of the four lightning-chain textures; index is wrapped by implementation.
    SDL_Texture* lightningTexture(int index) const;

    /**
     * @brief Return the official pixel animation set for tower kind and level.
     * @param kind Tower kind whose evolution chain determines the folder set.
     * @param level Tower level; clamped to stages 1-3.
     */
    const OfficialAnimationSet& officialAnimation(TowerKind kind, int level) const;

    /**
     * @brief Return front or back official pixel animation set for battlefield towers.
     * @param kind Tower kind whose evolution chain determines the folder set.
     * @param level Tower level; clamped to stages 1-3.
     * @param backFacing true selects *_official_back_cast frames; missing back
     * frames fall back to the front set.
     */
    const OfficialAnimationSet& officialAnimation(TowerKind kind, int level, bool backFacing) const;

    /**
     * @brief Return official animation set by skin id and level.
     * @param id Official skin id; non-official ids resolve through their tower kind.
     * @param level Tower level; clamped to stages 1-3.
     */
    const OfficialAnimationSet& officialAnimation(ShopSkinId id, int level) const;

    /**
     * @brief Return front or back official animation set by skin id and level.
     * @param id Official skin id; non-official ids resolve through their tower kind.
     * @param level Tower level; clamped to stages 1-3.
     * @param backFacing true selects the matching back-facing animation when present.
     */
    const OfficialAnimationSet& officialAnimation(ShopSkinId id, int level, bool backFacing) const;

private:
    TextureAssets textures;
    OfficialAnimationSet emptyOfficialAnimation;
    std::array<OfficialAnimationSet, 3> fireOfficialAnimations;
    std::array<OfficialAnimationSet, 3> waterOfficialAnimations;
    std::array<OfficialAnimationSet, 3> grassOfficialAnimations;
    std::array<OfficialAnimationSet, 3> electricOfficialAnimations;
    std::array<OfficialAnimationSet, 3> fireOfficialBackAnimations;
    std::array<OfficialAnimationSet, 3> waterOfficialBackAnimations;
    std::array<OfficialAnimationSet, 3> grassOfficialBackAnimations;
    std::array<OfficialAnimationSet, 3> electricOfficialBackAnimations;
};
