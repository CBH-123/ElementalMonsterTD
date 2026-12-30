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

void Game::drawMap() {
    // Draw the world map in layers: background, terrain hints, obstacles, and
    // finally a separate frame pass so entrances/exits cannot visually leak out.
    const SDL_Color gridColor = rgb(56, 65, 75);
    const SDL_Rect mapRect{map.left(), map.top(), map.width() * map.tileSize(), map.height() * map.tileSize()};
    const SDL_Rect boardRect{mapRect.x - 20, mapRect.y - 20, mapRect.w + 40, mapRect.h + 40};
    SDL_Color terrainOverlay{32, 84, 51, 145};
    SDL_Color pathCore = rgb(151, 112, 66);
    SDL_Color pathGlow{190, 146, 82, 78};

    switch (map.id()) {
    case MapId::Riverbend:
        terrainOverlay = SDL_Color{32, 94, 104, 142};
        pathCore = rgb(128, 111, 86);
        pathGlow = SDL_Color{116, 180, 210, 86};
        break;
    case MapId::Ruins:
        terrainOverlay = SDL_Color{74, 76, 84, 134};
        pathCore = rgb(126, 118, 102);
        pathGlow = SDL_Color{206, 210, 232, 58};
        break;
    case MapId::Meadow:
    default:
        break;
    }

    renderer->fillRect(SDL_Rect{boardRect.x + 5, boardRect.y + 6, boardRect.w, boardRect.h}, SDL_Color{0, 0, 0, 95});
    renderer->fillRect(boardRect, rgb(22, 30, 35));
    renderer->drawRect(boardRect, rgb(86, 102, 92));

    if (SDL_Texture* background = mapTexture(map.id())) {
        renderer->drawTexture(background, mapRect);
        renderer->fillRect(mapRect, SDL_Color{8, 14, 18, 24});
    } else if (uiAssets.tileGrass) {
        renderer->drawTexture(uiAssets.tileGrass, mapRect);
        renderer->fillRect(mapRect, terrainOverlay);
    } else {
        renderer->fillRect(mapRect, rgb(43, 92, 58));
    }

    for (int y = 0; y < map.height(); ++y) {
        for (int x = 0; x < map.width(); ++x) {
            const GridPos cell{x, y};
            drawTerrainMark(
                *renderer,
                map,
                cell,
                resources.textureManager().terrainTotemTexture(map.terrainAt(cell))
            );
        }
    }

    for (int y = 0; y < map.height(); ++y) {
        for (int x = 0; x < map.width(); ++x) {
            const GridPos cell{x, y};
            SDL_Rect rect = map.cellRect(cell);
            rect.w -= 1;
            rect.h -= 1;
            if (!map.isPath(cell)) {
                renderer->drawRect(rect, withAlpha(gridColor, 45));
            }
        }
    }

    SDL_SetRenderClipRect(sdlRenderer, &mapRect);

    drawRoutePath(*renderer, map.route(), 76, SDL_Color{24, 20, 18, 214});
    drawRoutePath(*renderer, map.route(), 64, SDL_Color{70, 49, 34, 230});
    drawRoutePath(*renderer, map.route(), 50, pathCore);
    drawRoutePath(*renderer, map.route(), 24, pathGlow);

    for (const Vec2& point : map.route()) {
        renderer->fillCircle(static_cast<int>(point.x), static_cast<int>(point.y), 7, SDL_Color{236, 205, 126, 170});
    }

    for (int y = 0; y < map.height(); ++y) {
        for (int x = 0; x < map.width(); ++x) {
            const GridPos cell{x, y};
            drawMapObstacle(*renderer, map, cell, obstacleTexture(map.obstacleAt(cell)), uiAssets.iconCoin);
        }
    }

    if (screenState == ScreenState::Playing && hasSelectedObstacleCell && map.hasObstacle(selectedObstacleCell)) {
        SDL_Rect selected = map.cellRect(selectedObstacleCell);
        selected.w -= 1;
        selected.h -= 1;
        renderer->drawRect(selected, rgb(255, 230, 120));
        renderer->drawRect(SDL_Rect{selected.x + 2, selected.y + 2, selected.w - 4, selected.h - 4}, SDL_Color{255, 230, 120, 120});
    }

    if (screenState == ScreenState::Playing && hasHoveredCell && map.isInside(hoveredCell)) {
        SDL_Rect hover = map.cellRect(hoveredCell);
        hover.w -= 1;
        hover.h -= 1;
        if (map.hasObstacle(hoveredCell)) {
            renderer->fillRect(hover, SDL_Color{255, 210, 76, 46});
            renderer->drawRect(hover, rgb(255, 230, 120));
        } else if (canBuildAt(hoveredCell)) {
            renderer->fillRect(hover, SDL_Color{80, 210, 120, 42});
            renderer->drawRect(hover, rgb(112, 245, 154));
        } else {
            renderer->fillRect(hover, SDL_Color{235, 76, 76, 46});
            renderer->drawRect(hover, rgb(255, 122, 122));
        }
    }

    SDL_SetRenderClipRect(sdlRenderer, nullptr);
}

void Game::drawMapFrame() {
    const SDL_Rect mapRect{
        map.left(),
        map.top(),
        map.width() * map.tileSize(),
        map.height() * map.tileSize()
    };
    drawOrnateFrame(*renderer, uiAssets.fantasyPanelFrame, mapRect, 76, 16);
}
