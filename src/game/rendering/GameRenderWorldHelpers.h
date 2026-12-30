#pragma once

#include <vector>

#include <SDL3/SDL.h>

#include "Enemy.h"
#include "GameTypes.h"
#include "Map.h"
#include "MonsterTower.h"
#include "ShopSkin.h"

class Renderer;

void drawWideSegment(Renderer& renderer, Vec2 from, Vec2 to, int width, SDL_Color color);
float animationPulse(float progress, float start, float end);
void drawParticleSegment(Renderer& renderer, Vec2 from, Vec2 to, int radius, SDL_Color color, int steps = 7);
int enemyFacingRow(EnemyFacing facing);
Vec2 enemyFacingVector(EnemyFacing facing);
bool isValidEnemyWalkTexture(SDL_Texture* texture);
void drawEnemyFootstep(Renderer& renderer, Element element, Vec2 position, EnemyFacing facing, float cycle, bool boss);
void drawRoutePath(Renderer& renderer, const std::vector<Vec2>& route, int width, SDL_Color color);
void drawMapHoverPanel(Renderer& renderer, MapId id, const SDL_Rect& rect);

bool isOfficialPixelSkin(ShopSkinId skinId);
int officialShopPreviewSize();
int officialShopPreviewLevel(ShopSkinId skinId);
int officialBuildBarPreviewSize(TowerKind kind);
Vec2 officialBuildBarPreviewOffset(TowerKind kind);
Vec2 officialTowerDrawOffset(TowerKind kind, int level);
int officialCastFrame(float progress);
int officialTowerDisplaySize(SDL_Texture* texture, int level);
int officialTowerDisplaySizeForKind(SDL_Texture* texture, TowerKind kind, int level);
void drawOfficialAnimationTexture(Renderer& renderer, SDL_Texture* texture, Vec2 center, int boundsSize);
void drawOfficialAnimationTexture(Renderer& renderer, SDL_Texture* texture, Vec2 center, int boundsSize, bool flipHorizontal);
void drawOfficialCastEffect(Renderer& renderer, ShopSkinId skinId, Vec2 origin, Vec2 direction, float intensity, bool compact);

int cellVariant(GridPos cell, int salt);
void drawTerrainMark(Renderer& renderer, const Map& map, GridPos cell, SDL_Texture* texture);
void drawObstacleCostBadge(Renderer& renderer, const Map& map, GridPos cell, SDL_Texture* coinIcon);
void drawMapObstacle(Renderer& renderer, const Map& map, GridPos cell, SDL_Texture* texture, SDL_Texture* coinIcon);
