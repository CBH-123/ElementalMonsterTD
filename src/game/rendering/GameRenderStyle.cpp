#include "GameRenderStyle.h"

#include "GameRenderHelpers.h"

const char* towerRoleText(TowerKind kind) {
    switch (kind) {
    case TowerKind::Fire:
        return "FAST BURST";
    case TowerKind::Water:
        return "SLOW TANK";
    case TowerKind::Grass:
        return "SUSTAIN";
    case TowerKind::Electric:
        return "LONG RANGE";
    case TowerKind::Agate:
        return "ROAD ULTIMATE";
    }
    return "MONSTER";
}

const char* towerSpecialText(TowerKind kind) {
    switch (kind) {
    case TowerKind::Fire:
        return "LV2+ SPLASH DAMAGE";
    case TowerKind::Water:
        return "SLOWS TARGETS";
    case TowerKind::Grass:
        return "POISON DAMAGE OVER TIME";
    case TowerKind::Electric:
        return "LV2+ CHAINS TO NEARBY";
    case TowerKind::Agate:
        return "ROAD ONLY / ONE-USE RUSH";
    }
    return "STANDARD ATTACK";
}

const char* elementCounterText(Element element) {
    switch (element) {
    case Element::Fire:
        return "STRONG VS GRASS";
    case Element::Water:
        return "STRONG VS FIRE";
    case Element::Grass:
        return "STRONG VS WATER";
    case Element::Electric:
        return "STRONG VS WATER";
    case Element::Normal:
    default:
        return "NEUTRAL";
    }
}

const char* enemyTraitRuleText(EnemyTrait trait) {
    switch (trait) {
    case EnemyTrait::Fast:
        return "FAST: reaches exits quickly";
    case EnemyTrait::Tank:
        return "TANK: high HP, slow body";
    case EnemyTrait::Regen:
        return "REGEN: heals over time";
    case EnemyTrait::Dodge:
        return "DODGE: may avoid attacks";
    }
    return "STANDARD";
}

const char* terrainBonusText(MapTerrain terrain) {
    switch (terrain) {
    case MapTerrain::Grove:
        return "GRASS BOOST";
    case MapTerrain::Channel:
        return "WATER BOOST";
    case MapTerrain::Crystal:
        return "ELECTRIC BOOST";
    case MapTerrain::Ember:
        return "FIRE BOOST";
    case MapTerrain::Cracked:
        return "ALL TOWER BOOST";
    case MapTerrain::Plain:
    default:
        return "STANDARD CELL";
    }
}

SDL_Color projectileColor(Element element) {
    switch (element) {
    case Element::Fire:
        return rgb(255, 104, 58);
    case Element::Water:
        return rgb(90, 185, 255);
    case Element::Grass:
        return rgb(110, 230, 112);
    case Element::Electric:
        return rgb(255, 232, 80);
    case Element::Normal:
    default:
        return rgb(240, 240, 240);
    }
}

SDL_Color skinAccentColor(ShopSkinId skinId, Element fallbackElement) {
    switch (skinId) {
    case ShopSkinId::FireCharmander:
        return rgb(255, 136, 46);
    case ShopSkinId::WaterBlastoise:
        return rgb(74, 162, 255);
    case ShopSkinId::GrassBulbasaur:
        return rgb(138, 222, 92);
    case ShopSkinId::ElectricPikachu:
        return rgb(255, 228, 74);
    case ShopSkinId::FireCharmanderOfficial:
        return rgb(255, 142, 78);
    case ShopSkinId::WaterBlastoiseOfficial:
        return rgb(108, 168, 255);
    case ShopSkinId::GrassBulbasaurOfficial:
        return rgb(142, 214, 118);
    case ShopSkinId::ElectricPikachuOfficial:
        return rgb(255, 236, 102);
    case ShopSkinId::Count:
    default:
        return projectileColor(fallbackElement);
    }
}

SDL_Color skinHighlightColor(ShopSkinId skinId, Element /*fallbackElement*/) {
    switch (skinId) {
    case ShopSkinId::FireCharmander:
        return rgb(255, 226, 140);
    case ShopSkinId::WaterBlastoise:
        return rgb(214, 238, 255);
    case ShopSkinId::GrassBulbasaur:
        return rgb(208, 248, 124);
    case ShopSkinId::ElectricPikachu:
        return rgb(255, 246, 164);
    case ShopSkinId::FireCharmanderOfficial:
        return rgb(255, 210, 160);
    case ShopSkinId::WaterBlastoiseOfficial:
        return rgb(228, 240, 255);
    case ShopSkinId::GrassBulbasaurOfficial:
        return rgb(218, 246, 188);
    case ShopSkinId::ElectricPikachuOfficial:
        return rgb(255, 250, 190);
    case ShopSkinId::Count:
    default:
        return rgb(255, 255, 255);
    }
}

SDL_Color obstacleColor(MapObstacle obstacle) {
    switch (obstacle) {
    case MapObstacle::Rock:
        return SDL_Color{124, 130, 132, 230};
    case MapObstacle::RiverRock:
        return SDL_Color{92, 132, 148, 230};
    case MapObstacle::Tree:
        return SDL_Color{67, 132, 76, 232};
    case MapObstacle::Crystal:
        return SDL_Color{98, 214, 238, 232};
    case MapObstacle::Rubble:
        return SDL_Color{132, 112, 98, 232};
    case MapObstacle::None:
    default:
        return SDL_Color{255, 255, 255, 0};
    }
}
