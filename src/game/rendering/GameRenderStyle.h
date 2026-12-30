#pragma once

#include <SDL3/SDL.h>

#include "Element.h"
#include "Enemy.h"
#include "Map.h"
#include "MonsterTower.h"
#include "ShopSkin.h"

const char* towerRoleText(TowerKind kind);
const char* towerSpecialText(TowerKind kind);
const char* elementCounterText(Element element);
const char* enemyTraitRuleText(EnemyTrait trait);
const char* terrainBonusText(MapTerrain terrain);

SDL_Color projectileColor(Element element);
SDL_Color skinAccentColor(ShopSkinId skinId, Element fallbackElement);
SDL_Color skinHighlightColor(ShopSkinId skinId, Element fallbackElement);
SDL_Color obstacleColor(MapObstacle obstacle);
