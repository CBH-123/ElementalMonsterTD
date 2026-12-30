#include "TowerFactory.h"

#include <cmath>
#include <limits>

#include "ElementTowers.h"
#include "Map.h"

namespace {
struct InitialTowerFacing {
    bool back = false;
    bool right = false;
};

InitialTowerFacing initialFacingTowardNearestPath(GridPos cell, const Map& map) {
    const Vec2 towerCenter = map.cellCenter(cell);
    float bestDistance = std::numeric_limits<float>::max();
    Vec2 nearestPath = towerCenter;

    for (int y = 0; y < map.height(); ++y) {
        for (int x = 0; x < map.width(); ++x) {
            const GridPos pathCell{x, y};
            if (!map.isPath(pathCell)) {
                continue;
            }

            const Vec2 pathCenter = map.cellCenter(pathCell);
            const float dx = pathCenter.x - towerCenter.x;
            const float dy = pathCenter.y - towerCenter.y;
            const float distanceSquared = dx * dx + dy * dy;
            if (distanceSquared < bestDistance) {
                bestDistance = distanceSquared;
                nearestPath = pathCenter;
            }
        }
    }

    constexpr float kFacingDeadZone = 2.0f;
    const Vec2 offset = nearestPath - towerCenter;
    InitialTowerFacing facing{};
    if (bestDistance == std::numeric_limits<float>::max()) {
        return facing;
    }
    if (std::abs(offset.y) > kFacingDeadZone) {
        facing.back = offset.y < 0.0f;
    }
    if (std::abs(offset.x) > kFacingDeadZone) {
        facing.right = offset.x > 0.0f;
    }
    return facing;
}

void applyInitialFacing(MonsterTower& tower, GridPos cell, const Map& map) {
    const InitialTowerFacing facing = initialFacingTowardNearestPath(cell, map);
    tower.setBackFacingSprite(facing.back);
    tower.setFacingRightSide(facing.right);
}
} // namespace

// 此处应用工厂模式统一构造防御塔，满足“封装对象创建过程”的要求。
// Game、读档和建塔逻辑都通过这里获得 MonsterTower 多态对象。
std::unique_ptr<MonsterTower> TowerFactory::create(TowerKind kind, GridPos cell, const Map& map) {
    if (kind == TowerKind::Agate) {
        return nullptr;
    }

    const TowerInfo& info = towerInfo(kind);
    const Vec2 center = map.cellCenter(cell);
    const float damageMultiplier = map.towerDamageMultiplier(info.element, cell);
    const float rangeBonus = map.towerRangeBonus(info.element, cell);
    const float cooldownMultiplier = map.towerCooldownMultiplier(info.element, cell);

    switch (kind) {
    case TowerKind::Fire:
    {
        std::unique_ptr<MonsterTower> tower = std::make_unique<FireTower>(cell, center, damageMultiplier, rangeBonus, cooldownMultiplier);
        applyInitialFacing(*tower, cell, map);
        return tower;
    }
    case TowerKind::Water:
    {
        std::unique_ptr<MonsterTower> tower = std::make_unique<WaterTower>(cell, center, damageMultiplier, rangeBonus, cooldownMultiplier);
        applyInitialFacing(*tower, cell, map);
        return tower;
    }
    case TowerKind::Grass:
    {
        std::unique_ptr<MonsterTower> tower = std::make_unique<GrassTower>(cell, center, damageMultiplier, rangeBonus, cooldownMultiplier);
        applyInitialFacing(*tower, cell, map);
        return tower;
    }
    case TowerKind::Electric:
    {
        std::unique_ptr<MonsterTower> tower = std::make_unique<ElectricTower>(cell, center, damageMultiplier, rangeBonus, cooldownMultiplier);
        applyInitialFacing(*tower, cell, map);
        return tower;
    }
    case TowerKind::Agate:
        return nullptr;
    }
    return nullptr;
}
