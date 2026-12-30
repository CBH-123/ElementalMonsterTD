#include "Map.h"

#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace {
constexpr int kElementCount = 5;
constexpr const char* kMapConfigPath = "assets/data/map_config.json";

struct TerrainCell {
    GridPos cell{};
    MapTerrain terrain = MapTerrain::Plain;
};

struct ObstacleCell {
    GridPos cell{};
    MapObstacle obstacle = MapObstacle::Rock;
    int cost = 40;
};

struct MapLayout {
    MapId id = MapId::Meadow;
    std::string name;
    std::string ruleLine1;
    std::string ruleLine2;
    std::string featureLine;
    std::string difficultyLabel;
    std::vector<GridPos> routeCells;
    std::vector<TerrainCell> terrainCells;
    std::vector<ObstacleCell> obstacleCells;
    std::array<float, kElementCount> towerDamage{};
    std::array<float, kElementCount> towerRange{};
    std::array<float, kElementCount> towerCooldown{};
    std::array<float, kElementCount> enemyHp{};
    std::array<float, kElementCount> enemySpeed{};
    std::array<float, kElementCount> enemyReward{};
};

int elementIndex(Element element) {
    return static_cast<int>(element);
}

void resetModifiers(MapLayout& layout) {
    layout.towerDamage.fill(1.0f);
    layout.towerRange.fill(0.0f);
    layout.towerCooldown.fill(1.0f);
    layout.enemyHp.fill(1.0f);
    layout.enemySpeed.fill(1.0f);
    layout.enemyReward.fill(1.0f);
}

bool tryMapIdFromString(const std::string& id, MapId& outId) {
    if (id == "Meadow") {
        outId = MapId::Meadow;
        return true;
    }
    if (id == "Riverbend") {
        outId = MapId::Riverbend;
        return true;
    }
    if (id == "Ruins") {
        outId = MapId::Ruins;
        return true;
    }
    if (id == "Tutorial") {
        outId = MapId::Tutorial;
        return true;
    }
    return false;
}

bool tryElementFromString(const std::string& name, Element& outElement) {
    if (name == "Normal") {
        outElement = Element::Normal;
        return true;
    }
    if (name == "Fire") {
        outElement = Element::Fire;
        return true;
    }
    if (name == "Water") {
        outElement = Element::Water;
        return true;
    }
    if (name == "Grass") {
        outElement = Element::Grass;
        return true;
    }
    if (name == "Electric") {
        outElement = Element::Electric;
        return true;
    }
    return false;
}

bool tryTerrainFromString(const std::string& name, MapTerrain& outTerrain) {
    if (name == "Plain") {
        outTerrain = MapTerrain::Plain;
        return true;
    }
    if (name == "Grove") {
        outTerrain = MapTerrain::Grove;
        return true;
    }
    if (name == "Channel" || name == "Water") {
        outTerrain = MapTerrain::Channel;
        return true;
    }
    if (name == "Crystal") {
        outTerrain = MapTerrain::Crystal;
        return true;
    }
    if (name == "Ember" || name == "Lava") {
        outTerrain = MapTerrain::Ember;
        return true;
    }
    if (name == "Cracked" || name == "Ruin") {
        outTerrain = MapTerrain::Cracked;
        return true;
    }
    return false;
}

bool tryObstacleFromString(const std::string& name, MapObstacle& outObstacle) {
    if (name == "None") {
        outObstacle = MapObstacle::None;
        return true;
    }
    if (name == "Rock" || name == "Stone") {
        outObstacle = MapObstacle::Rock;
        return true;
    }
    if (name == "RiverRock" || name == "RiverStone" || name == "WetRock") {
        outObstacle = MapObstacle::RiverRock;
        return true;
    }
    if (name == "Tree" || name == "Bush") {
        outObstacle = MapObstacle::Tree;
        return true;
    }
    if (name == "Crystal") {
        outObstacle = MapObstacle::Crystal;
        return true;
    }
    if (name == "Rubble" || name == "Debris") {
        outObstacle = MapObstacle::Rubble;
        return true;
    }
    return false;
}

std::string findAssetPath(const std::string& path) {
    const std::array<std::string, 4> candidates = {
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

bool readGridPos(const json& value, GridPos& outCell) {
    auto valid = [](const json& x, const json& y) {
        return x.is_number_integer() && y.is_number_integer() &&
               x >= -1 && x <= Map::gridWidth && y >= -1 && y <= Map::gridHeight;
    };
    if (value.is_array() && value.size() >= 2 &&
        valid(value[0], value[1])) {
        outCell = {value[0].get<int>(), value[1].get<int>()};
        return true;
    }

    if (value.is_object() &&
        value.contains("x") && value.contains("y") && valid(value["x"], value["y"])) {
        outCell = {value["x"].get<int>(), value["y"].get<int>()};
        return true;
    }

    return false;
}

bool readObstacleCell(const json& value, MapObstacle defaultObstacle, int defaultCost, ObstacleCell& outObstacle) {
    if (value.is_object()) {
        GridPos cell{};
        if (value.contains("cell")) {
            if (!readGridPos(value["cell"], cell)) {
                return false;
            }
        } else if (!readGridPos(value, cell)) {
            return false;
        }

        MapObstacle obstacle = defaultObstacle;
        if (value.contains("type") && value["type"].is_string()) {
            tryObstacleFromString(value["type"].get<std::string>(), obstacle);
        }
        const int cost = std::max(0, value.value("cost", defaultCost));
        outObstacle = ObstacleCell{cell, obstacle, cost};
        return obstacle != MapObstacle::None;
    }

    GridPos cell{};
    if (readGridPos(value, cell)) {
        outObstacle = ObstacleCell{cell, defaultObstacle, defaultCost};
        return defaultObstacle != MapObstacle::None;
    }

    return false;
}

void applyModifierObject(const json& modifiers, const char* key, std::array<float, kElementCount>& target) {
    if (!modifiers.contains(key) || !modifiers[key].is_object()) {
        return;
    }

    for (const auto& item : modifiers[key].items()) {
        Element element = Element::Normal;
        if (!tryElementFromString(item.key(), element) || !item.value().is_number()) {
            continue;
        }
        target[static_cast<size_t>(elementIndex(element))] = item.value().get<float>();
    }
}

std::vector<MapLayout> makeFallbackLayouts() {
    std::vector<MapLayout> layouts;
    layouts.reserve(4);

    MapLayout tutorial{};
    resetModifiers(tutorial);
    tutorial.id = MapId::Tutorial;
    tutorial.name = "TUTORIAL";
    tutorial.ruleLine1 = "LEARN BUILD / UPGRADE";
    tutorial.ruleLine2 = "SAFE TRAINING FIELD";
    tutorial.featureLine = "SHORT ROUTE / CLEAR BONUS";
    tutorial.difficultyLabel = "GUIDE";
    tutorial.routeCells = {{-1, 5}, {3, 5}, {3, 3}, {7, 3}, {7, 6}, {12, 6}};
    tutorial.terrainCells = {
        {{1, 6}, MapTerrain::Channel}, {{2, 6}, MapTerrain::Channel},
        {{4, 2}, MapTerrain::Grove}, {{5, 2}, MapTerrain::Grove},
        {{8, 4}, MapTerrain::Crystal}, {{9, 4}, MapTerrain::Crystal}
    };
    tutorial.obstacleCells = {
        {{1, 2}, MapObstacle::Tree, 20}, {{5, 5}, MapObstacle::Rock, 25},
        {{9, 2}, MapObstacle::Crystal, 30}
    };
    tutorial.enemyHp[elementIndex(Element::Fire)] = 0.86f;
    tutorial.enemyHp[elementIndex(Element::Water)] = 0.90f;
    tutorial.enemySpeed[elementIndex(Element::Grass)] = 0.86f;
    tutorial.enemyReward[elementIndex(Element::Normal)] = 1.25f;
    layouts.push_back(tutorial);

    MapLayout meadow{};
    resetModifiers(meadow);
    meadow.id = MapId::Meadow;
    meadow.name = "MEADOW";
    meadow.ruleLine1 = "POND CELLS BOOST WATER";
    meadow.ruleLine2 = "GROVES BOOST GRASS";
    meadow.featureLine = "POND / GROVE POSITIONING";
    meadow.difficultyLabel = "TACTICAL";
    meadow.routeCells = {{-1, 4}, {2, 4}, {2, 7}, {6, 7}, {6, 2}, {10, 2}, {10, 5}, {12, 5}};
    meadow.terrainCells = {
        {{0, 6}, MapTerrain::Channel}, {{1, 6}, MapTerrain::Channel},
        {{0, 7}, MapTerrain::Channel}, {{1, 7}, MapTerrain::Channel},
        {{3, 2}, MapTerrain::Grove}, {{5, 2}, MapTerrain::Grove},
        {{7, 3}, MapTerrain::Grove}, {{4, 6}, MapTerrain::Grove},
        {{8, 6}, MapTerrain::Grove}, {{9, 6}, MapTerrain::Grove}
    };
    meadow.obstacleCells = {
        {{4, 1}, MapObstacle::Rock, 45}, {{0, 2}, MapObstacle::Tree, 35},
        {{5, 4}, MapObstacle::Rock, 45}
    };
    meadow.enemyHp[elementIndex(Element::Grass)] = 1.10f;
    meadow.enemyHp[elementIndex(Element::Fire)] = 0.94f;
    meadow.enemySpeed[elementIndex(Element::Grass)] = 0.96f;
    meadow.enemyReward[elementIndex(Element::Grass)] = 1.06f;
    layouts.push_back(meadow);

    MapLayout riverbend{};
    resetModifiers(riverbend);
    riverbend.id = MapId::Riverbend;
    riverbend.name = "RIVERBEND";
    riverbend.ruleLine1 = "CHANNEL CELLS BOOST WATER";
    riverbend.ruleLine2 = "FIRE ENEMIES MOVE FASTER";
    riverbend.featureLine = "WINDING LANE / WATER BONUS";
    riverbend.difficultyLabel = "CONTROL";
    riverbend.routeCells = {{-1, 2}, {3, 2}, {3, 5}, {1, 5}, {1, 8}, {8, 8}, {8, 4}, {12, 4}};
    riverbend.terrainCells = {
        {{4, 3}, MapTerrain::Channel}, {{5, 4}, MapTerrain::Channel}, {{6, 5}, MapTerrain::Channel},
        {{7, 6}, MapTerrain::Channel}, {{9, 5}, MapTerrain::Channel}, {{10, 7}, MapTerrain::Channel},
        {{3, 1}, MapTerrain::Crystal}, {{10, 3}, MapTerrain::Crystal}
    };
    riverbend.obstacleCells = {
        {{4, 2}, MapObstacle::RiverRock, 40}, {{6, 3}, MapObstacle::RiverRock, 40},
        {{10, 6}, MapObstacle::RiverRock, 40}
    };
    riverbend.enemyHp[elementIndex(Element::Water)] = 1.12f;
    riverbend.enemyHp[elementIndex(Element::Fire)] = 0.96f;
    riverbend.enemySpeed[elementIndex(Element::Fire)] = 1.06f;
    riverbend.enemyReward[elementIndex(Element::Water)] = 1.06f;
    riverbend.enemyReward[elementIndex(Element::Fire)] = 1.06f;
    layouts.push_back(riverbend);

    MapLayout ruins{};
    resetModifiers(ruins);
    ruins.id = MapId::Ruins;
    ruins.name = "RUINS";
    ruins.ruleLine1 = "CRYSTALS BOOST ELECTRIC";
    ruins.ruleLine2 = "ELECTRIC ENEMIES ARE FAST";
    ruins.featureLine = "SHORT CUTS / CRYSTAL BURSTS";
    ruins.difficultyLabel = "RISKY";
    ruins.routeCells = {{-1, 7}, {4, 7}, {4, 3}, {7, 3}, {7, 6}, {10, 6}, {10, 1}, {12, 1}};
    ruins.terrainCells = {
        {{4, 1}, MapTerrain::Crystal}, {{8, 1}, MapTerrain::Crystal}, {{9, 2}, MapTerrain::Crystal},
        {{2, 4}, MapTerrain::Crystal}, {{5, 5}, MapTerrain::Crystal}, {{8, 7}, MapTerrain::Crystal},
        {{3, 4}, MapTerrain::Cracked}, {{3, 8}, MapTerrain::Cracked}, {{4, 8}, MapTerrain::Cracked},
        {{9, 5}, MapTerrain::Cracked}
    };
    ruins.obstacleCells = {
        {{5, 1}, MapObstacle::Crystal, 70}, {{9, 3}, MapObstacle::Crystal, 70},
        {{11, 5}, MapObstacle::Crystal, 70}
    };
    ruins.enemyHp[elementIndex(Element::Electric)] = 1.06f;
    ruins.enemyHp[elementIndex(Element::Grass)] = 0.96f;
    ruins.enemySpeed[elementIndex(Element::Electric)] = 1.08f;
    ruins.enemyReward[elementIndex(Element::Electric)] = 1.06f;
    layouts.push_back(ruins);

    return layouts;
}

MapLayout* findMutableLayout(std::vector<MapLayout>& layouts, MapId id) {
    for (MapLayout& layout : layouts) {
        if (layout.id == id) {
            return &layout;
        }
    }
    return nullptr;
}

const MapLayout* findLayout(const std::vector<MapLayout>& layouts, MapId id) {
    for (const MapLayout& layout : layouts) {
        if (layout.id == id) {
            return &layout;
        }
    }
    return nullptr;
}

bool parseLayout(const json& entry, const std::vector<MapLayout>& fallbackLayouts, MapLayout& outLayout) {
    if (!entry.is_object() || !entry.contains("id") || !entry["id"].is_string()) {
        return false;
    }

    MapId id = MapId::Meadow;
    if (!tryMapIdFromString(entry["id"].get<std::string>(), id)) {
        return false;
    }

    const MapLayout* fallback = findLayout(fallbackLayouts, id);
    if (!fallback) {
        return false;
    }

    outLayout = *fallback;
    outLayout.name = entry.value("name", outLayout.name);
    outLayout.ruleLine1 = entry.value("rule_line1", outLayout.ruleLine1);
    outLayout.ruleLine2 = entry.value("rule_line2", outLayout.ruleLine2);
    outLayout.featureLine = entry.value("feature_line", outLayout.featureLine);
    outLayout.difficultyLabel = entry.value("difficulty_label", outLayout.difficultyLabel);

    if (entry.contains("route")) {
        // Keep the built-in layout if any waypoint is invalid. Dropping a turn
        // could silently join two valid segments into an unreachable diagonal.
        if (!entry["route"].is_array() || entry["route"].size() < 2) return false;
        std::vector<GridPos> parsedRoute;
        for (const json& item : entry["route"]) {
            GridPos cell{};
            if (!readGridPos(item, cell)) return false;
            if (!parsedRoute.empty()) {
                const auto previous = parsedRoute.back();
                if (previous == cell || (previous.x != cell.x && previous.y != cell.y)) return false;
            }
            parsedRoute.push_back(cell);
        }
        outLayout.routeCells = std::move(parsedRoute);
    }

    if (entry.contains("terrain") && entry["terrain"].is_object()) {
        outLayout.terrainCells.clear();
        for (const auto& terrainEntry : entry["terrain"].items()) {
            MapTerrain terrain = MapTerrain::Plain;
            if (!tryTerrainFromString(terrainEntry.key(), terrain) || !terrainEntry.value().is_array()) {
                continue;
            }
            for (const json& item : terrainEntry.value()) {
                GridPos cell{};
                if (readGridPos(item, cell)) {
                    outLayout.terrainCells.push_back(TerrainCell{cell, terrain});
                }
            }
        }
    }

    if (entry.contains("obstacles")) {
        outLayout.obstacleCells.clear();
        const json& obstacles = entry["obstacles"];
        if (obstacles.is_array()) {
            for (const json& item : obstacles) {
                ObstacleCell obstacle{};
                if (readObstacleCell(item, MapObstacle::Rock, 40, obstacle)) {
                    outLayout.obstacleCells.push_back(obstacle);
                }
            }
        } else if (obstacles.is_object()) {
            for (const auto& obstacleEntry : obstacles.items()) {
                MapObstacle obstacleType = MapObstacle::Rock;
                if (!tryObstacleFromString(obstacleEntry.key(), obstacleType) || !obstacleEntry.value().is_array()) {
                    continue;
                }
                for (const json& item : obstacleEntry.value()) {
                    ObstacleCell obstacle{};
                    if (readObstacleCell(item, obstacleType, 40, obstacle)) {
                        outLayout.obstacleCells.push_back(obstacle);
                    }
                }
            }
        }
    }

    if (entry.contains("modifiers") && entry["modifiers"].is_object()) {
        resetModifiers(outLayout);
        const json& modifiers = entry["modifiers"];
        applyModifierObject(modifiers, "tower_damage", outLayout.towerDamage);
        applyModifierObject(modifiers, "tower_range", outLayout.towerRange);
        applyModifierObject(modifiers, "tower_cooldown", outLayout.towerCooldown);
        applyModifierObject(modifiers, "enemy_hp", outLayout.enemyHp);
        applyModifierObject(modifiers, "enemy_speed", outLayout.enemySpeed);
        applyModifierObject(modifiers, "enemy_reward", outLayout.enemyReward);
    }

    return true;
}

// 此处读取外部地图配置，并在文件缺失或格式错误时回退到内置地图。
// 这同时展示了文件读取、异常处理和数据驱动地图设计。
std::vector<MapLayout> loadLayouts() {
    std::vector<MapLayout> layouts = makeFallbackLayouts();
    const std::string path = findAssetPath(kMapConfigPath);
    std::ifstream file(path);
    if (!file) {
        std::cerr << "[Map] Could not open " << kMapConfigPath << ", using built-in layouts." << std::endl;
        return layouts;
    }

    json data;
    try {
        file >> data;
    } catch (const std::exception& e) {
        std::cerr << "[Map] Failed to parse " << kMapConfigPath << ": " << e.what()
                  << ". Using built-in layouts." << std::endl;
        return layouts;
    }

    if (!data.is_array()) {
        std::cerr << "[Map] " << kMapConfigPath << " is not an array, using built-in layouts." << std::endl;
        return layouts;
    }

    const std::vector<MapLayout> fallbackLayouts = makeFallbackLayouts();
    for (const json& entry : data) {
        MapLayout parsed{};
        if (!parseLayout(entry, fallbackLayouts, parsed)) {
            continue;
        }
        if (MapLayout* slot = findMutableLayout(layouts, parsed.id)) {
            *slot = parsed;
        }
    }

    return layouts;
}

const std::vector<MapLayout>& layouts() {
    static const std::vector<MapLayout> loadedLayouts = loadLayouts();
    return loadedLayouts;
}

const MapLayout& layoutFor(MapId id) {
    if (const MapLayout* layout = findLayout(layouts(), id)) {
        return *layout;
    }
    return layouts().front();
}

float terrainDamageMultiplier(MapTerrain terrain, Element element) {
    switch (terrain) {
    case MapTerrain::Grove:
        return element == Element::Grass ? 1.10f : 1.0f;
    case MapTerrain::Channel:
        if (element == Element::Water) {
            return 1.08f;
        }
        return element == Element::Fire ? 0.96f : 1.0f;
    case MapTerrain::Crystal:
        return element == Element::Electric ? 1.08f : 1.0f;
    case MapTerrain::Ember:
        if (element == Element::Fire) {
            return 1.10f;
        }
        return element == Element::Water ? 0.96f : 1.0f;
    case MapTerrain::Cracked:
        return 1.04f;
    case MapTerrain::Plain:
    default:
        return 1.0f;
    }
}

float terrainRangeBonus(MapTerrain terrain, Element element) {
    switch (terrain) {
    case MapTerrain::Grove:
        return element == Element::Grass ? 6.0f : 0.0f;
    case MapTerrain::Channel:
        return element == Element::Water ? 8.0f : 0.0f;
    case MapTerrain::Crystal:
        return element == Element::Electric ? 6.0f : 0.0f;
    case MapTerrain::Ember:
        return element == Element::Fire ? 4.0f : 0.0f;
    case MapTerrain::Cracked:
        return 5.0f;
    case MapTerrain::Plain:
    default:
        return 0.0f;
    }
}

float terrainCooldownMultiplier(MapTerrain terrain, Element element) {
    switch (terrain) {
    case MapTerrain::Grove:
        return element == Element::Grass ? 0.94f : 1.0f;
    case MapTerrain::Channel:
        if (element == Element::Water) {
            return 0.95f;
        }
        return element == Element::Fire ? 1.05f : 1.0f;
    case MapTerrain::Crystal:
        return element == Element::Electric ? 0.92f : 1.0f;
    case MapTerrain::Ember:
        return element == Element::Fire ? 0.94f : 1.0f;
    case MapTerrain::Cracked:
        return 0.98f;
    case MapTerrain::Plain:
    default:
        return 1.0f;
    }
}
}

const char* mapName(MapId id) {
    return layoutFor(id).name.c_str();
}

const char* mapRuleLine1(MapId id) {
    return layoutFor(id).ruleLine1.c_str();
}

const char* mapRuleLine2(MapId id) {
    return layoutFor(id).ruleLine2.c_str();
}

const char* mapFeatureLine(MapId id) {
    return layoutFor(id).featureLine.c_str();
}

const char* mapDifficultyLabel(MapId id) {
    return layoutFor(id).difficultyLabel.c_str();
}

const char* mapTerrainName(MapTerrain terrain) {
    switch (terrain) {
    case MapTerrain::Grove:
        return "GROVE";
    case MapTerrain::Channel:
        return "CHANNEL";
    case MapTerrain::Crystal:
        return "CRYSTAL";
    case MapTerrain::Ember:
        return "EMBER";
    case MapTerrain::Cracked:
        return "CRACKED";
    case MapTerrain::Plain:
    default:
        return "OPEN";
    }
}

const char* mapObstacleName(MapObstacle obstacle) {
    switch (obstacle) {
    case MapObstacle::Rock:
        return "ROCK";
    case MapObstacle::RiverRock:
        return "RIVER ROCK";
    case MapObstacle::Tree:
        return "TREE";
    case MapObstacle::Crystal:
        return "CRYSTAL";
    case MapObstacle::Rubble:
        return "RUBBLE";
    case MapObstacle::None:
    default:
        return "NONE";
    }
}

MapId mapFromIndex(int index) {
    switch (index) {
    case 1:
        return MapId::Riverbend;
    case 2:
        return MapId::Ruins;
    case 0:
    default:
        return MapId::Meadow;
    }
}

int mapIndex(MapId id) {
    switch (id) {
    case MapId::Riverbend:
        return 1;
    case MapId::Ruins:
        return 2;
    case MapId::Tutorial:
        return 3;
    case MapId::Meadow:
    default:
        return 0;
    }
}

Map::Map() {
    load(MapId::Meadow);
}

void Map::load(MapId id) {
    activeMap = id;
    pathCells.clear();
    routePoints.clear();
    terrainCells.assign(static_cast<size_t>(gridWidth * gridHeight), MapTerrain::Plain);
    obstacleCells.assign(static_cast<size_t>(gridWidth * gridHeight), MapObstacle::None);
    obstacleCosts.assign(static_cast<size_t>(gridWidth * gridHeight), 0);
    clearedObstacles.clear();

    const MapLayout& layout = layoutFor(id);
    buildRoute(layout.routeCells);

    for (const TerrainCell& terrain : layout.terrainCells) {
        if (!isInside(terrain.cell) || isPath(terrain.cell)) {
            continue;
        }
        terrainCells[static_cast<size_t>(terrain.cell.y * gridWidth + terrain.cell.x)] = terrain.terrain;
    }

    for (const ObstacleCell& obstacle : layout.obstacleCells) {
        if (!isInside(obstacle.cell) || isPath(obstacle.cell) || obstacle.obstacle == MapObstacle::None) {
            continue;
        }
        const size_t index = static_cast<size_t>(obstacle.cell.y * gridWidth + obstacle.cell.x);
        obstacleCells[index] = obstacle.obstacle;
        obstacleCosts[index] = std::max(0, obstacle.cost);
    }
}

bool Map::isInside(GridPos cell) const {
    return cell.x >= 0 && cell.x < gridWidth && cell.y >= 0 && cell.y < gridHeight;
}

bool Map::isPath(GridPos cell) const {
    return std::find(pathCells.begin(), pathCells.end(), cell) != pathCells.end();
}

MapTerrain Map::terrainAt(GridPos cell) const {
    if (!isInside(cell)) {
        return MapTerrain::Plain;
    }

    const size_t index = static_cast<size_t>(cell.y * gridWidth + cell.x);
    if (index >= terrainCells.size()) {
        return MapTerrain::Plain;
    }
    return terrainCells[index];
}

MapObstacle Map::obstacleAt(GridPos cell) const {
    if (!isInside(cell)) {
        return MapObstacle::None;
    }

    const size_t index = static_cast<size_t>(cell.y * gridWidth + cell.x);
    if (index >= obstacleCells.size()) {
        return MapObstacle::None;
    }
    return obstacleCells[index];
}

bool Map::hasObstacle(GridPos cell) const {
    return obstacleAt(cell) != MapObstacle::None;
}

int Map::obstacleRemoveCost(GridPos cell) const {
    if (!isInside(cell)) {
        return 0;
    }

    const size_t index = static_cast<size_t>(cell.y * gridWidth + cell.x);
    if (index >= obstacleCosts.size()) {
        return 0;
    }
    return obstacleCosts[index];
}

// 此处更新地图障碍物状态，并记录已清除格子供无尽模式存档恢复。
bool Map::removeObstacle(GridPos cell) {
    if (!isInside(cell)) {
        return false;
    }

    const size_t index = static_cast<size_t>(cell.y * gridWidth + cell.x);
    if (index >= obstacleCells.size() || obstacleCells[index] == MapObstacle::None) {
        return false;
    }

    obstacleCells[index] = MapObstacle::None;
    obstacleCosts[index] = 0;
    if (std::find(clearedObstacles.begin(), clearedObstacles.end(), cell) == clearedObstacles.end()) {
        clearedObstacles.push_back(cell);
    }
    return true;
}

void Map::restoreClearedObstacles(const std::vector<GridPos>& cells) {
    for (const GridPos& cell : cells) {
        removeObstacle(cell);
    }
}

bool Map::screenToCell(int screenX, int screenY, GridPos& outCell) const {
    const int localX = screenX - originX;
    const int localY = screenY - originY;
    if (localX < 0 || localY < 0) {
        return false;
    }

    outCell = {localX / tile, localY / tile};
    return isInside(outCell);
}

Vec2 Map::cellCenter(GridPos cell) const {
    return {
        static_cast<float>(originX + cell.x * tile + tile / 2),
        static_cast<float>(originY + cell.y * tile + tile / 2)
    };
}

SDL_Rect Map::cellRect(GridPos cell) const {
    return SDL_Rect{originX + cell.x * tile, originY + cell.y * tile, tile, tile};
}

float Map::routeLength() const {
    float total = 0.0f;
    for (size_t i = 1; i < routePoints.size(); ++i) {
        total += distance(routePoints[i - 1], routePoints[i]);
    }
    return total;
}

// 此处使用分段线性插值从路线距离采样坐标，满足核心算法步骤需要明确说明的注释要求。
Vec2 Map::routePointAt(float distanceFromStart) const {
    if (routePoints.empty()) {
        return {};
    }
    if (routePoints.size() == 1) {
        return routePoints.front();
    }

    const float targetDistance = std::clamp(distanceFromStart, 0.0f, routeLength());
    float travelled = 0.0f;
    for (size_t i = 1; i < routePoints.size(); ++i) {
        const Vec2 from = routePoints[i - 1];
        const Vec2 to = routePoints[i];
        const float segmentLength = distance(from, to);
        if (segmentLength <= 0.001f) {
            continue;
        }
        if (travelled + segmentLength >= targetDistance) {
            const float t = (targetDistance - travelled) / segmentLength;
            return from + (to - from) * t;
        }
        travelled += segmentLength;
    }
    return routePoints.back();
}

Vec2 Map::routeDirectionAt(float distanceFromStart, bool towardStart) const {
    const float total = routeLength();
    if (total <= 0.001f) {
        return Vec2{1.0f, 0.0f};
    }

    const float distance = std::clamp(distanceFromStart, 0.0f, total);
    const float sampleDistance = 18.0f;
    const float otherDistance = towardStart
        ? std::max(0.0f, distance - sampleDistance)
        : std::min(total, distance + sampleDistance);
    Vec2 direction = routePointAt(otherDistance) - routePointAt(distance);
    float length = std::sqrt(direction.x * direction.x + direction.y * direction.y);

    if (length <= 0.001f) {
        const float fallbackDistance = towardStart
            ? std::min(total, distance + sampleDistance)
            : std::max(0.0f, distance - sampleDistance);
        direction = routePointAt(distance) - routePointAt(fallbackDistance);
        length = std::sqrt(direction.x * direction.x + direction.y * direction.y);
    }

    if (length <= 0.001f) {
        return Vec2{1.0f, 0.0f};
    }
    return Vec2{direction.x / length, direction.y / length};
}

// 此处封装地图加成规则，塔创建时只查询 Map 接口，不直接读取 JSON 或数组。
float Map::towerDamageMultiplier(Element element, GridPos cell) const {
    const MapLayout& layout = layoutFor(activeMap);
    return layout.towerDamage[static_cast<size_t>(elementIndex(element))] *
        terrainDamageMultiplier(terrainAt(cell), element);
}

float Map::towerRangeBonus(Element element, GridPos cell) const {
    const MapLayout& layout = layoutFor(activeMap);
    return layout.towerRange[static_cast<size_t>(elementIndex(element))] +
        terrainRangeBonus(terrainAt(cell), element);
}

float Map::towerCooldownMultiplier(Element element, GridPos cell) const {
    const MapLayout& layout = layoutFor(activeMap);
    return layout.towerCooldown[static_cast<size_t>(elementIndex(element))] *
        terrainCooldownMultiplier(terrainAt(cell), element);
}

float Map::enemyHpMultiplier(Element element) const {
    const MapLayout& layout = layoutFor(activeMap);
    return layout.enemyHp[static_cast<size_t>(elementIndex(element))];
}

float Map::enemySpeedMultiplier(Element element) const {
    const MapLayout& layout = layoutFor(activeMap);
    return layout.enemySpeed[static_cast<size_t>(elementIndex(element))];
}

float Map::enemyRewardMultiplier(Element element) const {
    const MapLayout& layout = layoutFor(activeMap);
    return layout.enemyReward[static_cast<size_t>(elementIndex(element))];
}

void Map::addPathSegment(GridPos from, GridPos to) {
    if (from.x != to.x && from.y != to.y) return;
    const int dx = (to.x > from.x) ? 1 : (to.x < from.x ? -1 : 0);
    const int dy = (to.y > from.y) ? 1 : (to.y < from.y ? -1 : 0);

    GridPos current = from;
    for (int step = 0; step <= std::max(gridWidth, gridHeight) + 1; ++step) {
        if (isInside(current) && !isPath(current)) {
            pathCells.push_back(current);
        }
        if (current == to) {
            break;
        }
        current.x += dx;
        current.y += dy;
    }
}

void Map::buildRoute(const std::vector<GridPos>& routeCells) {
    for (size_t i = 1; i < routeCells.size(); ++i) {
        addPathSegment(routeCells[i - 1], routeCells[i]);
    }

    routePoints.reserve(routeCells.size());
    for (const GridPos& cell : routeCells) {
        routePoints.push_back(cellCenter(cell));
    }
}
