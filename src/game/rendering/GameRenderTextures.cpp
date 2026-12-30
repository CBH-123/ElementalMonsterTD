#include "Game.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "BitmapFont.h"
#include "Config.h"
#include "GameRenderHelpers.h"
#include "GameRenderStyle.h"
#include "GameRenderWorldHelpers.h"
#include "TypeChart.h"

SDL_Texture* Game::mapTexture(MapId id) const {
    return resources.textureManager().mapTexture(id);
}

SDL_Texture* Game::towerTexture(TowerKind kind) const {
    return resources.textureManager().towerTexture(kind);
}

SDL_Texture* Game::shopSkinTexture(ShopSkinId id) const {
    return resources.textureManager().shopSkinTexture(id);
}

SDL_Texture* Game::officialCastTexture(ShopSkinId id) const {
    return resources.textureManager().officialCastTexture(id);
}

SDL_Texture* Game::obstacleTexture(MapObstacle obstacle) const {
    return resources.textureManager().obstacleTexture(obstacle);
}

SDL_Texture* Game::enemyTexture(Element element) const {
    return resources.textureManager().enemyTexture(element);
}

SDL_Texture* Game::enemyWalkTexture(Element element) const {
    return resources.textureManager().enemyWalkTexture(element);
}

SDL_Texture* Game::bossTexture(Element element) const {
    return resources.textureManager().bossTexture(element);
}

SDL_Texture* Game::traitIconTexture(EnemyTrait trait) const {
    return resources.textureManager().traitIconTexture(trait);
}

SDL_Texture* Game::rankTexture(char rank) const {
    return resources.textureManager().rankTexture(rank);
}

SDL_Texture* Game::projectileTexture(Element element) const {
    return resources.textureManager().projectileTexture(element);
}

SDL_Texture* Game::effectTexture(EffectKind kind) const {
    switch (kind) {
    case EffectKind::Hit:
        return resources.textureManager().hitEffectTexture();
    case EffectKind::Capture:
        return resources.textureManager().captureEffectTexture();
    case EffectKind::Death:
        return resources.textureManager().deathEffectTexture();
    case EffectKind::AgateStrike:
        return resources.textureManager().agateStrikeTexture();
    case EffectKind::AgateDeploy:
        return resources.textureManager().agateDeployTexture();
    case EffectKind::AgateVanish:
        return resources.textureManager().agateVanishTexture();
    default:
        return nullptr;
    }
}

SDL_Texture* Game::lightningTexture(int index) const {
    return resources.textureManager().lightningTexture(index);
}
