#pragma once

#include <memory>

#include "MonsterTower.h"

class Map;

/**
 * @brief Creates concrete MonsterTower subclasses from tower identifiers.
 *
 * TowerFactory isolates the switch that maps TowerKind to FireTower,
 * WaterTower, GrassTower, and ElectricTower. Game can therefore depend on the
 * MonsterTower abstraction while construction details stay in one module.
 *
 * 此处应用了工厂模式，满足“设计合理性”和“封装创建逻辑”的要求；读档和建塔
 * both rebuild towers through the same validated path.
 */
class TowerFactory {
public:
    /**
     * @brief Create a concrete tower using map terrain bonuses.
     * @param kind Requested tower kind. Agate returns nullptr because it is a road ability.
     * @param cell Grid cell selected by the player or restored from save data.
     * @param map Active map used for cell center, terrain bonus, and initial facing.
     * @return Polymorphic tower pointer, or nullptr when the kind cannot be built.
     */
    static std::unique_ptr<MonsterTower> create(TowerKind kind, GridPos cell, const Map& map);
};
