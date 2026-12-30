#include "TextureManager.h"

#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>

#include "Config.h"
#include "GameTypes.h"
#include "Renderer.h"
#include "SkinRuntime.h"

namespace {
std::string findAssetPath(const char* relativePath) {
    const std::string path(relativePath);
    const std::string candidates[] = {
        path,
        "../" + path,
        "../../" + path,
        "../../../" + path
    };

    for (const std::string& candidate : candidates) {
        if (std::filesystem::exists(candidate)) {
            return candidate;
        }
    }
    return path;
}

int numericPngStem(const std::filesystem::path& path) {
    try {
        return std::stoi(path.stem().string());
    } catch (...) {
        return 0;
    }
}

OfficialAnimationSet loadOfficialAnimationSet(Renderer& renderer, const char* relativeDirectory) {
    OfficialAnimationSet set{};
    const std::string directoryPath = findAssetPath(relativeDirectory);
    std::vector<std::filesystem::path> framePaths;

    if (std::filesystem::exists(directoryPath) && std::filesystem::is_directory(directoryPath)) {
        for (const auto& entry : std::filesystem::directory_iterator(directoryPath)) {
            if (!entry.is_regular_file()) {
                continue;
            }
            if (entry.path().extension() == ".png") {
                framePaths.push_back(entry.path());
            }
        }
    }

    std::sort(
        framePaths.begin(),
        framePaths.end(),
        [](const std::filesystem::path& a, const std::filesystem::path& b) {
            return numericPngStem(a) < numericPngStem(b);
        }
    );

    if (framePaths.empty()) {
        return set;
    }

    set.staticFrame = renderer.loadTexture(framePaths.front().string().c_str());
    if (set.staticFrame) {
        SDL_SetTextureScaleMode(set.staticFrame, SDL_SCALEMODE_NEAREST);
    }

    if (framePaths.size() == 1) {
        set.frames.fill(set.staticFrame);
        return set;
    }

    for (int i = 0; i < kOfficialAnimationFrameCount; ++i) {
        const std::size_t sourceIndex =
            static_cast<std::size_t>(i) * (framePaths.size() - 1) /
            static_cast<std::size_t>(kOfficialAnimationFrameCount - 1);
        set.frames[static_cast<std::size_t>(i)] = renderer.loadTexture(framePaths[sourceIndex].string().c_str());
        if (set.frames[static_cast<std::size_t>(i)]) {
            SDL_SetTextureScaleMode(set.frames[static_cast<std::size_t>(i)], SDL_SCALEMODE_NEAREST);
        }
    }
    return set;
}

void releaseOfficialAnimationSet(Renderer& renderer, OfficialAnimationSet& set) {
    for (SDL_Texture*& frame : set.frames) {
        if (frame && frame != set.staticFrame) {
            renderer.destroyTexture(frame);
        }
        frame = nullptr;
    }
    renderer.destroyTexture(set.staticFrame);
    set.staticFrame = nullptr;
}

void releaseOfficialAnimationSets(Renderer& renderer, std::array<OfficialAnimationSet, 3>& sets) {
    for (OfficialAnimationSet& set : sets) {
        releaseOfficialAnimationSet(renderer, set);
    }
}
} // namespace

void TextureManager::load(Renderer& renderer) {
    textures.menuBackground = renderer.loadTexture(findAssetPath("assets/images/ui/menu_background.png").c_str());
    textures.titleLogo = renderer.loadTexture(findAssetPath("assets/images/ui/title_logo.png").c_str());
    textures.menuLargeButton = renderer.loadTexture(findAssetPath("assets/images/ui/button_menu_large.png").c_str());
    textures.endlessButton = renderer.loadTexture(findAssetPath("assets/images/ui/button_endless.png").c_str());
    textures.buttonBack = renderer.loadTexture(findAssetPath("assets/images/ui/button_back.png").c_str());
    textures.missionCompletedBanner = renderer.loadTexture(findAssetPath("assets/images/ui/mission_completed_banner.png").c_str());
    textures.bossWarningBanner = renderer.loadTexture(findAssetPath("assets/images/ui/boss_warning_banner.png").c_str());
    textures.victoryBanner = renderer.loadTexture(findAssetPath("assets/images/ui/victory_banner.png").c_str());
    textures.defeatBanner = renderer.loadTexture(findAssetPath("assets/images/ui/defeat_banner.png").c_str());
    textures.mapMeadow = renderer.loadTexture(findAssetPath("assets/images/map/map_meadow.png").c_str());
    textures.mapRiverbend = renderer.loadTexture(findAssetPath("assets/images/map/map_riverbend.png").c_str());
    textures.mapRuins = renderer.loadTexture(findAssetPath("assets/images/map/map_ruins.png").c_str());
    textures.tileGrass = renderer.loadTexture(findAssetPath("assets/images/map/tile_grass.png").c_str());
    textures.terrainTotemChannel = renderer.loadTexture(findAssetPath("assets/images/terrain/terrain_totem_channel.png").c_str());
    textures.terrainTotemGrove = renderer.loadTexture(findAssetPath("assets/images/terrain/terrain_totem_grove.png").c_str());
    textures.terrainTotemCrystal = renderer.loadTexture(findAssetPath("assets/images/terrain/terrain_totem_crystal.png").c_str());
    textures.terrainTotemCracked = renderer.loadTexture(findAssetPath("assets/images/terrain/terrain_totem_cracked.png").c_str());
    textures.terrainTotemEmber = renderer.loadTexture(findAssetPath("assets/images/terrain/terrain_totem_ember.png").c_str());
    textures.fireTower = renderer.loadTexture(findAssetPath("assets/images/towers/fire_tower_lv1.png").c_str());
    textures.waterTower = renderer.loadTexture(findAssetPath("assets/images/towers/water_tower_lv1.png").c_str());
    textures.grassTower = renderer.loadTexture(findAssetPath("assets/images/towers/grass_tower_lv1.png").c_str());
    textures.electricTower = renderer.loadTexture(findAssetPath("assets/images/towers/electric_tower_lv1.png").c_str());
    textures.fireCharmanderSkin = renderer.loadTexture(findAssetPath("assets/images/towers/skin_fire_charmander.png").c_str());
    textures.waterBlastoiseSkin = renderer.loadTexture(findAssetPath("assets/images/towers/skin_water_blastoise.png").c_str());
    textures.grassBulbasaurSkin = renderer.loadTexture(findAssetPath("assets/images/towers/skin_grass_bulbasaur.png").c_str());
    textures.electricPikachuSkin = renderer.loadTexture(findAssetPath("assets/images/towers/skin_electric_pikachu.png").c_str());
    textures.fireCharmanderOfficialSkin = renderer.loadTexture(findAssetPath("assets/images/towers/skin_fire_charmander_official.png").c_str());
    textures.waterBlastoiseOfficialSkin = renderer.loadTexture(findAssetPath("assets/images/towers/skin_water_blastoise_official.png").c_str());
    textures.grassBulbasaurOfficialSkin = renderer.loadTexture(findAssetPath("assets/images/towers/skin_grass_bulbasaur_official.png").c_str());
    textures.electricPikachuOfficialSkin = renderer.loadTexture(findAssetPath("assets/images/towers/skin_electric_pikachu_official.png").c_str());
    textures.fireCharmanderOfficialCast = renderer.loadTexture(findAssetPath("assets/images/towers/skin_fire_charmander_official_cast.png").c_str());
    textures.waterBlastoiseOfficialCast = renderer.loadTexture(findAssetPath("assets/images/towers/skin_water_blastoise_official_cast.png").c_str());
    textures.grassBulbasaurOfficialCast = renderer.loadTexture(findAssetPath("assets/images/towers/skin_grass_bulbasaur_official_cast.png").c_str());
    textures.electricPikachuOfficialCast = renderer.loadTexture(findAssetPath("assets/images/towers/skin_electric_pikachu_official_cast.png").c_str());
    SDL_Texture* pixelTextures[] = {
        textures.fireCharmanderOfficialSkin,
        textures.waterBlastoiseOfficialSkin,
        textures.grassBulbasaurOfficialSkin,
        textures.electricPikachuOfficialSkin,
        textures.fireCharmanderOfficialCast,
        textures.waterBlastoiseOfficialCast,
        textures.grassBulbasaurOfficialCast,
        textures.electricPikachuOfficialCast
    };
    for (SDL_Texture* texture : pixelTextures) {
        if (texture) {
            SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
        }
    }
    textures.agateTower = renderer.loadTexture(findAssetPath("assets/images/towers/agate_ram.png").c_str());
    textures.obstacleRock = renderer.loadTexture(findAssetPath("assets/images/obstacles/obstacle_rock.png").c_str());
    textures.obstacleRiverRock = renderer.loadTexture(findAssetPath("assets/images/obstacles/obstacle_river_rock.png").c_str());
    textures.obstacleTree = renderer.loadTexture(findAssetPath("assets/images/obstacles/obstacle_tree.png").c_str());
    textures.obstacleCrystal = renderer.loadTexture(findAssetPath("assets/images/obstacles/obstacle_crystal.png").c_str());
    textures.obstacleRubble = renderer.loadTexture(findAssetPath("assets/images/obstacles/obstacle_rubble.png").c_str());
    textures.fireEnemy = renderer.loadTexture(findAssetPath("assets/images/enemies/fire_enemy.png").c_str());
    textures.waterEnemy = renderer.loadTexture(findAssetPath("assets/images/enemies/water_enemy.png").c_str());
    textures.grassEnemy = renderer.loadTexture(findAssetPath("assets/images/enemies/grass_enemy.png").c_str());
    textures.electricEnemy = renderer.loadTexture(findAssetPath("assets/images/enemies/electric_enemy.png").c_str());
    textures.fireEnemyWalk = renderer.loadTexture(findAssetPath("assets/images/enemies/fire_enemy_walk.png").c_str());
    textures.waterEnemyWalk = renderer.loadTexture(findAssetPath("assets/images/enemies/water_enemy_walk.png").c_str());
    textures.grassEnemyWalk = renderer.loadTexture(findAssetPath("assets/images/enemies/grass_enemy_walk.png").c_str());
    textures.electricEnemyWalk = renderer.loadTexture(findAssetPath("assets/images/enemies/electric_enemy_walk.png").c_str());
    textures.fireBoss = renderer.loadTexture(findAssetPath("assets/images/bosses/fire_boss.png").c_str());
    textures.waterBoss = renderer.loadTexture(findAssetPath("assets/images/bosses/water_boss.png").c_str());
    textures.grassBoss = renderer.loadTexture(findAssetPath("assets/images/bosses/grass_boss.png").c_str());
    textures.electricBoss = renderer.loadTexture(findAssetPath("assets/images/bosses/electric_boss.png").c_str());
    textures.iconCoin = renderer.loadTexture(findAssetPath("assets/images/ui/icon_coin.png").c_str());
    textures.iconHeart = renderer.loadTexture(findAssetPath("assets/images/ui/icon_heart.png").c_str());
    textures.iconCaptureBall = renderer.loadTexture(findAssetPath("assets/images/ui/icon_capture_ball.png").c_str());
    textures.iconFast = renderer.loadTexture(findAssetPath("assets/images/ui/icon_fast.png").c_str());
    textures.iconTank = renderer.loadTexture(findAssetPath("assets/images/ui/icon_tank.png").c_str());
    textures.iconRegen = renderer.loadTexture(findAssetPath("assets/images/ui/icon_regen.png").c_str());
    textures.iconDodge = renderer.loadTexture(findAssetPath("assets/images/ui/icon_dodge.png").c_str());
    textures.iconScore = renderer.loadTexture(findAssetPath("assets/images/ui/icon_score.png").c_str());
    textures.iconVolume = renderer.loadTexture(findAssetPath("assets/images/ui/icon_volume.png").c_str());
    textures.iconFullscreen = renderer.loadTexture(findAssetPath("assets/images/ui/icon_fullscreen.png").c_str());
    textures.iconWave = renderer.loadTexture(findAssetPath("assets/images/ui/icon_wave.png").c_str());
    textures.rankS = renderer.loadTexture(findAssetPath("assets/images/ui/rank_s.png").c_str());
    textures.rankA = renderer.loadTexture(findAssetPath("assets/images/ui/rank_a.png").c_str());
    textures.rankB = renderer.loadTexture(findAssetPath("assets/images/ui/rank_b.png").c_str());
    textures.rankC = renderer.loadTexture(findAssetPath("assets/images/ui/rank_c.png").c_str());
    textures.rankD = renderer.loadTexture(findAssetPath("assets/images/ui/rank_d.png").c_str());
    textures.fireProjectile = renderer.loadTexture(findAssetPath("assets/images/effects/fire_projectile.png").c_str());
    textures.waterProjectile = renderer.loadTexture(findAssetPath("assets/images/effects/water_projectile.png").c_str());
    textures.grassProjectile = renderer.loadTexture(findAssetPath("assets/images/effects/grass_projectile.png").c_str());
    textures.electricProjectile = renderer.loadTexture(findAssetPath("assets/images/effects/electric_projectile.png").c_str());
    textures.lightning1 = renderer.loadTexture(findAssetPath("assets/images/effects/LightNing1.png").c_str());
    textures.lightning2 = renderer.loadTexture(findAssetPath("assets/images/effects/LightNing2.png").c_str());
    textures.lightning3 = renderer.loadTexture(findAssetPath("assets/images/effects/LightNing3.png").c_str());
    textures.lightning4 = renderer.loadTexture(findAssetPath("assets/images/effects/LightNing4.png").c_str());
    textures.hitEffect = renderer.loadTexture(findAssetPath("assets/images/effects/hit_effect.png").c_str());
    textures.captureEffect = renderer.loadTexture(findAssetPath("assets/images/effects/capture_effect.png").c_str());
    textures.deathEffect = renderer.loadTexture(findAssetPath("assets/images/effects/death_effect.png").c_str());
    textures.agateStrike = renderer.loadTexture(findAssetPath("assets/images/effects/agate_strike.png").c_str());
    textures.agateSwing = renderer.loadTexture(findAssetPath("assets/images/effects/agate_swing.png").c_str());
    textures.agateDeployBurst = renderer.loadTexture(findAssetPath("assets/images/effects/agate_deploy_burst.png").c_str());
    textures.agateVanishBurst = renderer.loadTexture(findAssetPath("assets/images/effects/agate_vanish_burst.png").c_str());
    textures.agateUltimateCrest = renderer.loadTexture(findAssetPath("assets/images/effects/agate_ultimate_crest.png").c_str());
    textures.bossUltimateCrest = renderer.loadTexture(findAssetPath("assets/images/effects/boss_ultimate_crest.png").c_str());
    textures.fantasyPanelFrame = renderer.loadTexture(findAssetPath("assets/images/ui/fantasy_panel_frame.png").c_str());

    fireOfficialAnimations = {
        loadOfficialAnimationSet(renderer, "assets/images/towers/skin_fire_charmander_official_cast"),
        loadOfficialAnimationSet(renderer, "assets/images/towers/skin_fire_charmeleon_official_cast"),
        loadOfficialAnimationSet(renderer, "assets/images/towers/skin_fire_charizard_official_cast")
    };
    waterOfficialAnimations = {
        loadOfficialAnimationSet(renderer, "assets/images/towers/skin_water_squirtle_official_cast"),
        loadOfficialAnimationSet(renderer, "assets/images/towers/skin_water_wartortle_official_cast"),
        loadOfficialAnimationSet(renderer, "assets/images/towers/skin_water_blastoise_official_cast")
    };
    grassOfficialAnimations = {
        loadOfficialAnimationSet(renderer, "assets/images/towers/skin_grass_bulbasaur_official_cast"),
        loadOfficialAnimationSet(renderer, "assets/images/towers/skin_grass_ivysaur_official_cast"),
        loadOfficialAnimationSet(renderer, "assets/images/towers/skin_grass_venusaur_official_cast")
    };
    electricOfficialAnimations = {
        loadOfficialAnimationSet(renderer, "assets/images/towers/skin_electric_pichu_official_cast"),
        loadOfficialAnimationSet(renderer, "assets/images/towers/skin_electric_pikachu_official_cast"),
        loadOfficialAnimationSet(renderer, "assets/images/towers/skin_electric_raichu_official_cast")
    };

    fireOfficialBackAnimations = {
        loadOfficialAnimationSet(renderer, "assets/images/towers/skin_fire_charmander_official_back_cast"),
        loadOfficialAnimationSet(renderer, "assets/images/towers/skin_fire_charmeleon_official_back_cast"),
        loadOfficialAnimationSet(renderer, "assets/images/towers/skin_fire_charizard_official_back_cast")
    };
    waterOfficialBackAnimations = {
        loadOfficialAnimationSet(renderer, "assets/images/towers/skin_water_squirtle_official_back_cast"),
        loadOfficialAnimationSet(renderer, "assets/images/towers/skin_water_wartortle_official_back_cast"),
        loadOfficialAnimationSet(renderer, "assets/images/towers/skin_water_blastoise_official_back_cast")
    };
    grassOfficialBackAnimations = {
        loadOfficialAnimationSet(renderer, "assets/images/towers/skin_grass_bulbasaur_official_back_cast"),
        loadOfficialAnimationSet(renderer, "assets/images/towers/skin_grass_ivysaur_official_back_cast"),
        loadOfficialAnimationSet(renderer, "assets/images/towers/skin_grass_venusaur_official_back_cast")
    };
    electricOfficialBackAnimations = {
        loadOfficialAnimationSet(renderer, "assets/images/towers/skin_electric_pichu_official_back_cast"),
        loadOfficialAnimationSet(renderer, "assets/images/towers/skin_electric_pikachu_official_back_cast"),
        loadOfficialAnimationSet(renderer, "assets/images/towers/skin_electric_raichu_official_back_cast")
    };
}

void TextureManager::release(Renderer& renderer) {
    renderer.destroyTexture(textures.menuBackground);
    renderer.destroyTexture(textures.titleLogo);
    renderer.destroyTexture(textures.menuLargeButton);
    renderer.destroyTexture(textures.endlessButton);
    renderer.destroyTexture(textures.buttonBack);
    renderer.destroyTexture(textures.missionCompletedBanner);
    renderer.destroyTexture(textures.bossWarningBanner);
    renderer.destroyTexture(textures.victoryBanner);
    renderer.destroyTexture(textures.defeatBanner);
    renderer.destroyTexture(textures.mapMeadow);
    renderer.destroyTexture(textures.mapRiverbend);
    renderer.destroyTexture(textures.mapRuins);
    renderer.destroyTexture(textures.tileGrass);
    renderer.destroyTexture(textures.terrainTotemChannel);
    renderer.destroyTexture(textures.terrainTotemGrove);
    renderer.destroyTexture(textures.terrainTotemCrystal);
    renderer.destroyTexture(textures.terrainTotemCracked);
    renderer.destroyTexture(textures.terrainTotemEmber);
    renderer.destroyTexture(textures.fireTower);
    renderer.destroyTexture(textures.waterTower);
    renderer.destroyTexture(textures.grassTower);
    renderer.destroyTexture(textures.electricTower);
    renderer.destroyTexture(textures.fireCharmanderSkin);
    renderer.destroyTexture(textures.waterBlastoiseSkin);
    renderer.destroyTexture(textures.grassBulbasaurSkin);
    renderer.destroyTexture(textures.electricPikachuSkin);
    renderer.destroyTexture(textures.fireCharmanderOfficialSkin);
    renderer.destroyTexture(textures.waterBlastoiseOfficialSkin);
    renderer.destroyTexture(textures.grassBulbasaurOfficialSkin);
    renderer.destroyTexture(textures.electricPikachuOfficialSkin);
    renderer.destroyTexture(textures.fireCharmanderOfficialCast);
    renderer.destroyTexture(textures.waterBlastoiseOfficialCast);
    renderer.destroyTexture(textures.grassBulbasaurOfficialCast);
    renderer.destroyTexture(textures.electricPikachuOfficialCast);
    renderer.destroyTexture(textures.agateTower);
    renderer.destroyTexture(textures.obstacleRock);
    renderer.destroyTexture(textures.obstacleRiverRock);
    renderer.destroyTexture(textures.obstacleTree);
    renderer.destroyTexture(textures.obstacleCrystal);
    renderer.destroyTexture(textures.obstacleRubble);
    renderer.destroyTexture(textures.fireEnemy);
    renderer.destroyTexture(textures.waterEnemy);
    renderer.destroyTexture(textures.grassEnemy);
    renderer.destroyTexture(textures.electricEnemy);
    renderer.destroyTexture(textures.fireEnemyWalk);
    renderer.destroyTexture(textures.waterEnemyWalk);
    renderer.destroyTexture(textures.grassEnemyWalk);
    renderer.destroyTexture(textures.electricEnemyWalk);
    renderer.destroyTexture(textures.fireBoss);
    renderer.destroyTexture(textures.waterBoss);
    renderer.destroyTexture(textures.grassBoss);
    renderer.destroyTexture(textures.electricBoss);
    renderer.destroyTexture(textures.iconCoin);
    renderer.destroyTexture(textures.iconHeart);
    renderer.destroyTexture(textures.iconCaptureBall);
    renderer.destroyTexture(textures.iconFast);
    renderer.destroyTexture(textures.iconTank);
    renderer.destroyTexture(textures.iconRegen);
    renderer.destroyTexture(textures.iconDodge);
    renderer.destroyTexture(textures.iconScore);
    renderer.destroyTexture(textures.iconVolume);
    renderer.destroyTexture(textures.iconFullscreen);
    renderer.destroyTexture(textures.iconWave);
    renderer.destroyTexture(textures.rankS);
    renderer.destroyTexture(textures.rankA);
    renderer.destroyTexture(textures.rankB);
    renderer.destroyTexture(textures.rankC);
    renderer.destroyTexture(textures.rankD);
    renderer.destroyTexture(textures.fireProjectile);
    renderer.destroyTexture(textures.waterProjectile);
    renderer.destroyTexture(textures.grassProjectile);
    renderer.destroyTexture(textures.electricProjectile);
    renderer.destroyTexture(textures.lightning1);
    renderer.destroyTexture(textures.lightning2);
    renderer.destroyTexture(textures.lightning3);
    renderer.destroyTexture(textures.lightning4);
    renderer.destroyTexture(textures.hitEffect);
    renderer.destroyTexture(textures.captureEffect);
    renderer.destroyTexture(textures.deathEffect);
    renderer.destroyTexture(textures.agateStrike);
    renderer.destroyTexture(textures.agateSwing);
    renderer.destroyTexture(textures.agateDeployBurst);
    renderer.destroyTexture(textures.agateVanishBurst);
    renderer.destroyTexture(textures.agateUltimateCrest);
    renderer.destroyTexture(textures.bossUltimateCrest);
    renderer.destroyTexture(textures.fantasyPanelFrame);
    textures = TextureAssets{};

    releaseOfficialAnimationSets(renderer, fireOfficialAnimations);
    releaseOfficialAnimationSets(renderer, waterOfficialAnimations);
    releaseOfficialAnimationSets(renderer, grassOfficialAnimations);
    releaseOfficialAnimationSets(renderer, electricOfficialAnimations);
    releaseOfficialAnimationSets(renderer, fireOfficialBackAnimations);
    releaseOfficialAnimationSets(renderer, waterOfficialBackAnimations);
    releaseOfficialAnimationSets(renderer, grassOfficialBackAnimations);
    releaseOfficialAnimationSets(renderer, electricOfficialBackAnimations);
}

SDL_Texture* TextureManager::mapTexture(MapId id) const {
    switch (id) {
    case MapId::Meadow:
        return textures.mapMeadow;
    case MapId::Riverbend:
        return textures.mapRiverbend;
    case MapId::Ruins:
        return textures.mapRuins;
    case MapId::Tutorial:
        return textures.mapMeadow;
    default:
        return nullptr;
    }
}

SDL_Texture* TextureManager::towerTexture(TowerKind kind) const {
    const ShopSkinId activeSkin = game_internal::equippedSkinForTowerKind(kind);
    if (activeSkin != ShopSkinId::Count) {
        if (activeSkin == ShopSkinId::FireCharmanderOfficial ||
            activeSkin == ShopSkinId::WaterBlastoiseOfficial ||
            activeSkin == ShopSkinId::GrassBulbasaurOfficial ||
            activeSkin == ShopSkinId::ElectricPikachuOfficial) {
            const OfficialAnimationSet& animation = officialAnimation(kind, 1);
            if (animation.valid()) {
                return animation.staticFrame;
            }
        }
        if (SDL_Texture* skinTexture = shopSkinTexture(activeSkin)) {
            return skinTexture;
        }
    }

    switch (kind) {
    case TowerKind::Fire:
        return textures.fireTower;
    case TowerKind::Water:
        return textures.waterTower;
    case TowerKind::Grass:
        return textures.grassTower;
    case TowerKind::Electric:
        return textures.electricTower;
    case TowerKind::Agate:
        return textures.agateTower;
    default:
        return nullptr;
    }
}

SDL_Texture* TextureManager::shopSkinTexture(ShopSkinId id) const {
    switch (id) {
    case ShopSkinId::FireCharmander:
        return textures.fireCharmanderSkin;
    case ShopSkinId::WaterBlastoise:
        return textures.waterBlastoiseSkin;
    case ShopSkinId::GrassBulbasaur:
        return textures.grassBulbasaurSkin;
    case ShopSkinId::ElectricPikachu:
        return textures.electricPikachuSkin;
    case ShopSkinId::FireCharmanderOfficial:
        return textures.fireCharmanderOfficialSkin;
    case ShopSkinId::WaterBlastoiseOfficial:
        return textures.waterBlastoiseOfficialSkin;
    case ShopSkinId::GrassBulbasaurOfficial:
        return textures.grassBulbasaurOfficialSkin;
    case ShopSkinId::ElectricPikachuOfficial:
        return textures.electricPikachuOfficialSkin;
    default:
        return nullptr;
    }
}

SDL_Texture* TextureManager::officialCastTexture(ShopSkinId id) const {
    switch (id) {
    case ShopSkinId::FireCharmanderOfficial:
        return textures.fireCharmanderOfficialCast;
    case ShopSkinId::WaterBlastoiseOfficial:
        return textures.waterBlastoiseOfficialCast;
    case ShopSkinId::GrassBulbasaurOfficial:
        return textures.grassBulbasaurOfficialCast;
    case ShopSkinId::ElectricPikachuOfficial:
        return textures.electricPikachuOfficialCast;
    default:
        return nullptr;
    }
}

SDL_Texture* TextureManager::obstacleTexture(MapObstacle obstacle) const {
    switch (obstacle) {
    case MapObstacle::Rock:
        return textures.obstacleRock;
    case MapObstacle::RiverRock:
        return textures.obstacleRiverRock;
    case MapObstacle::Tree:
        return textures.obstacleTree;
    case MapObstacle::Crystal:
        return textures.obstacleCrystal;
    case MapObstacle::Rubble:
        return textures.obstacleRubble;
    case MapObstacle::None:
    default:
        return nullptr;
    }
}

SDL_Texture* TextureManager::terrainTotemTexture(MapTerrain terrain) const {
    switch (terrain) {
    case MapTerrain::Channel:
        return textures.terrainTotemChannel;
    case MapTerrain::Grove:
        return textures.terrainTotemGrove;
    case MapTerrain::Crystal:
        return textures.terrainTotemCrystal;
    case MapTerrain::Cracked:
        return textures.terrainTotemCracked;
    case MapTerrain::Ember:
        return textures.terrainTotemEmber;
    case MapTerrain::Plain:
    default:
        return nullptr;
    }
}

SDL_Texture* TextureManager::enemyTexture(Element element) const {
    switch (element) {
    case Element::Fire:
        return textures.fireEnemy;
    case Element::Water:
        return textures.waterEnemy;
    case Element::Grass:
        return textures.grassEnemy;
    case Element::Electric:
        return textures.electricEnemy;
    case Element::Normal:
    default:
        return nullptr;
    }
}

SDL_Texture* TextureManager::enemyWalkTexture(Element element) const {
    switch (element) {
    case Element::Fire:
        return textures.fireEnemyWalk;
    case Element::Water:
        return textures.waterEnemyWalk;
    case Element::Grass:
        return textures.grassEnemyWalk;
    case Element::Electric:
        return textures.electricEnemyWalk;
    case Element::Normal:
    default:
        return nullptr;
    }
}

SDL_Texture* TextureManager::bossTexture(Element element) const {
    switch (element) {
    case Element::Fire:
        return textures.fireBoss;
    case Element::Water:
        return textures.waterBoss;
    case Element::Grass:
        return textures.grassBoss;
    case Element::Electric:
        return textures.electricBoss;
    case Element::Normal:
    default:
        return nullptr;
    }
}

SDL_Texture* TextureManager::traitIconTexture(EnemyTrait trait) const {
    switch (trait) {
    case EnemyTrait::Fast:
        return textures.iconFast;
    case EnemyTrait::Tank:
        return textures.iconTank;
    case EnemyTrait::Regen:
        return textures.iconRegen;
    case EnemyTrait::Dodge:
        return textures.iconDodge;
    default:
        return nullptr;
    }
}

SDL_Texture* TextureManager::rankTexture(char rank) const {
    switch (rank) {
    case 'S':
        return textures.rankS;
    case 'A':
        return textures.rankA;
    case 'B':
        return textures.rankB;
    case 'C':
        return textures.rankC;
    case 'D':
        return textures.rankD;
    default:
        return nullptr;
    }
}

SDL_Texture* TextureManager::projectileTexture(Element element) const {
    switch (element) {
    case Element::Fire:
        return textures.fireProjectile;
    case Element::Water:
        return textures.waterProjectile;
    case Element::Grass:
        return textures.grassProjectile;
    case Element::Electric:
        return textures.electricProjectile;
    case Element::Normal:
    default:
        return nullptr;
    }
}

SDL_Texture* TextureManager::lightningTexture(int index) const {
    switch (index % 4) {
    case 0:
        return textures.lightning1;
    case 1:
        return textures.lightning2;
    case 2:
        return textures.lightning3;
    case 3:
        return textures.lightning4;
    default:
        return nullptr;
    }
}

const OfficialAnimationSet& TextureManager::officialAnimation(TowerKind kind, int level) const {
    return officialAnimation(kind, level, false);
}

const OfficialAnimationSet& TextureManager::officialAnimation(TowerKind kind, int level, bool backFacing) const {
    const int index = std::clamp(level, 1, 3) - 1;
    const std::size_t stage = static_cast<std::size_t>(index);

    if (backFacing) {
        const OfficialAnimationSet* backSet = nullptr;
        switch (kind) {
        case TowerKind::Fire:
            backSet = &fireOfficialBackAnimations[stage];
            break;
        case TowerKind::Water:
            backSet = &waterOfficialBackAnimations[stage];
            break;
        case TowerKind::Grass:
            backSet = &grassOfficialBackAnimations[stage];
            break;
        case TowerKind::Electric:
            backSet = &electricOfficialBackAnimations[stage];
            break;
        case TowerKind::Agate:
        default:
            return emptyOfficialAnimation;
        }
        if (backSet && backSet->valid()) {
            return *backSet;
        }
    }

    switch (kind) {
    case TowerKind::Fire:
        return fireOfficialAnimations[stage];
    case TowerKind::Water:
        return waterOfficialAnimations[stage];
    case TowerKind::Grass:
        return grassOfficialAnimations[stage];
    case TowerKind::Electric:
        return electricOfficialAnimations[stage];
    case TowerKind::Agate:
    default:
        return emptyOfficialAnimation;
    }
}

const OfficialAnimationSet& TextureManager::officialAnimation(ShopSkinId id, int level) const {
    return officialAnimation(id, level, false);
}

const OfficialAnimationSet& TextureManager::officialAnimation(ShopSkinId id, int level, bool backFacing) const {
    return officialAnimation(shopSkinTowerKind(id), level, backFacing);
}
