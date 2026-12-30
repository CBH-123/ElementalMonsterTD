#pragma once

#include <vector>

#include <SDL3/SDL.h>

#include "Element.h"
#include "GameTypes.h"

/**
 * @brief Playable map identifiers used by menu selection, config, and saves.
 */
enum class MapId {
    Meadow,
    Riverbend,
    Ruins,
    Tutorial
};

/**
 * @brief Build-cell terrain tags that apply small tower bonuses.
 *
 * Terrain is still grid based, but the configured cells are chosen to match
 * visible scene features such as ponds, groves, crystals, and cracked ruins.
 */
enum class MapTerrain {
    Plain,
    Grove,
    Channel,
    Crystal,
    Ember,
    Cracked
};

/**
 * @brief Removable map blockers.
 *
 * Obstacles prevent tower placement until the player pays the removal cost.
 * Cleared obstacle cells are saved in endless mode and restored during resume.
 */
enum class MapObstacle {
    None,
    Rock,
    RiverRock,
    Tree,
    Crystal,
    Rubble
};

const char* mapName(MapId id);
const char* mapRuleLine1(MapId id);
const char* mapRuleLine2(MapId id);
const char* mapFeatureLine(MapId id);
const char* mapDifficultyLabel(MapId id);
const char* mapTerrainName(MapTerrain terrain);
const char* mapObstacleName(MapObstacle obstacle);
MapId mapFromIndex(int index);
int mapIndex(MapId id);

/**
 * @brief Stores map layout, route geometry, build rules, terrain bonuses, and obstacles.
 *
 * Map loads its primary data from assets/data/map_config.json. If that file is
 * missing or malformed, built-in fallback layouts are used so the game remains
 * playable. Route points can start/end outside the grid for visual entry/exit,
 * while build checks remain limited to valid grid cells.
 *
 * 此处应用了文件读取和数据驱动设计，满足课程对文件处理的要求：地图路线、
 * terrain bonuses, obstacles, and enemy/tower modifiers are loaded from JSON.
 */
class Map {
public:
    static constexpr int gridWidth = 12;
    static constexpr int gridHeight = 10;
    Map();

    /**
     * @brief Load one of the configured maps and rebuild route, terrain, and obstacles.
     * @param id Map identifier selected from the main menu or restored from config/save.
     */
    void load(MapId id);
    MapId id() const { return activeMap; }
    const char* name() const { return mapName(activeMap); }
    const char* ruleLine1() const { return mapRuleLine1(activeMap); }
    const char* ruleLine2() const { return mapRuleLine2(activeMap); }
    const char* featureLine() const { return mapFeatureLine(activeMap); }
    const char* difficultyLabel() const { return mapDifficultyLabel(activeMap); }

    int width() const { return gridWidth; }
    int height() const { return gridHeight; }
    int tileSize() const { return tile; }
    int left() const { return originX; }
    int top() const { return originY; }

    /// Returns true when a grid coordinate is within the buildable map rectangle.
    bool isInside(GridPos cell) const;

    /// Returns true when a cell belongs to the enemy route and therefore cannot hold a tower.
    bool isPath(GridPos cell) const;

    /// Returns the terrain bonus tag for a cell; outside cells are treated as Plain.
    MapTerrain terrainAt(GridPos cell) const;

    /// Returns the obstacle type for a cell; outside cells have no obstacle.
    MapObstacle obstacleAt(GridPos cell) const;
    bool hasObstacle(GridPos cell) const;
    int obstacleRemoveCost(GridPos cell) const;

    /**
     * @brief Remove a build-blocking obstacle and remember that removal for saving.
     * @return true when an obstacle existed and was removed.
     */
    bool removeObstacle(GridPos cell);

    /**
     * @brief Reapply previously cleared obstacle cells after loading endless-mode save data.
     */
    void restoreClearedObstacles(const std::vector<GridPos>& cells);
    const std::vector<GridPos>& clearedObstacleCells() const { return clearedObstacles; }
    /// Convert mouse/screen coordinates to a grid cell.
    bool screenToCell(int screenX, int screenY, GridPos& outCell) const;
    Vec2 cellCenter(GridPos cell) const;
    SDL_Rect cellRect(GridPos cell) const;

    const std::vector<Vec2>& route() const { return routePoints; }

    /// Total route length in pixels, following all waypoint segments.
    float routeLength() const;

    /// Sample a world position along the route by pixel distance from enemy spawn.
    Vec2 routePointAt(float distanceFromStart) const;

    /// Sample a normalized route direction. towardStart is used by the Agate rush.
    Vec2 routeDirectionAt(float distanceFromStart, bool towardStart) const;

    // Map and terrain modifiers used when towers are created and enemies spawn.
    // 此处把地图规则封装在 Map 内，Game 不需要知道具体加成表的存储方式。
    float towerDamageMultiplier(Element element, GridPos cell) const;
    float towerRangeBonus(Element element, GridPos cell) const;
    float towerCooldownMultiplier(Element element, GridPos cell) const;
    float enemyHpMultiplier(Element element) const;
    float enemySpeedMultiplier(Element element) const;
    float enemyRewardMultiplier(Element element) const;

private:
    int tile = 60;
    int originX = 40;
    int originY = 120;
    MapId activeMap = MapId::Meadow;

    std::vector<GridPos> pathCells;
    std::vector<Vec2> routePoints;
    std::vector<MapTerrain> terrainCells;
    std::vector<MapObstacle> obstacleCells;
    std::vector<int> obstacleCosts;
    std::vector<GridPos> clearedObstacles;

    void addPathSegment(GridPos from, GridPos to);
    void buildRoute(const std::vector<GridPos>& routeCells);
};
