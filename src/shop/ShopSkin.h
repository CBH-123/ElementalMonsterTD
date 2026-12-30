#pragma once

#include <cstddef>

#include "MonsterTower.h"

/// Cosmetic tower skins that can be purchased and equipped from the shop.
enum class ShopSkinId {
    FireCharmander,
    WaterBlastoise,
    GrassBulbasaur,
    ElectricPikachu,
    FireCharmanderOfficial,
    WaterBlastoiseOfficial,
    GrassBulbasaurOfficial,
    ElectricPikachuOfficial,
    Count
};

/// Number of shop skins; used to size Config ownership/equipment arrays.
inline constexpr std::size_t kShopSkinCount = static_cast<std::size_t>(ShopSkinId::Count);

/// Convert a skin id to a compact array index.
inline constexpr std::size_t shopSkinIndex(ShopSkinId id) {
    return static_cast<std::size_t>(id);
}

/// Main title shown on the shop card.
inline constexpr const char* shopSkinDisplayName(ShopSkinId id) {
    switch (id) {
    case ShopSkinId::FireCharmander:
        return "CHARMANDER";
    case ShopSkinId::WaterBlastoise:
        return "BLASTOISE";
    case ShopSkinId::GrassBulbasaur:
        return "BULBASAUR";
    case ShopSkinId::ElectricPikachu:
        return "PIKACHU";
    case ShopSkinId::FireCharmanderOfficial:
        return "CHARMANDER";
    case ShopSkinId::WaterBlastoiseOfficial:
        return "SQUIRTLE";
    case ShopSkinId::GrassBulbasaurOfficial:
        return "BULBASAUR";
    case ShopSkinId::ElectricPikachuOfficial:
        return "PIKACHU";
    case ShopSkinId::Count:
    default:
        return "UNKNOWN";
    }
}

/// Secondary label shown below the shop card title.
inline constexpr const char* shopSkinSubtitle(ShopSkinId id) {
    switch (id) {
    case ShopSkinId::FireCharmander:
        return "PYRO ALT SKIN";
    case ShopSkinId::WaterBlastoise:
        return "AQUA ALT SKIN";
    case ShopSkinId::GrassBulbasaur:
        return "BUD ALT SKIN";
    case ShopSkinId::ElectricPikachu:
        return "SPARK ALT SKIN";
    case ShopSkinId::FireCharmanderOfficial:
        return "PYRO BW EVOLUTION";
    case ShopSkinId::WaterBlastoiseOfficial:
        return "AQUA BW EVOLUTION";
    case ShopSkinId::GrassBulbasaurOfficial:
        return "BUD BW EVOLUTION";
    case ShopSkinId::ElectricPikachuOfficial:
        return "SPARK BW GROWTH";
    case ShopSkinId::Count:
    default:
        return "ALT SKIN";
    }
}

/// Stable JSON key used by Config for ownership and equipped state.
inline constexpr const char* shopSkinConfigKey(ShopSkinId id) {
    switch (id) {
    case ShopSkinId::FireCharmander:
        return "fire_charmander";
    case ShopSkinId::WaterBlastoise:
        return "water_blastoise";
    case ShopSkinId::GrassBulbasaur:
        return "grass_bulbasaur";
    case ShopSkinId::ElectricPikachu:
        return "electric_pikachu";
    case ShopSkinId::FireCharmanderOfficial:
        return "fire_charmander_official";
    case ShopSkinId::WaterBlastoiseOfficial:
        return "water_blastoise_official";
    case ShopSkinId::GrassBulbasaurOfficial:
        return "grass_bulbasaur_official";
    case ShopSkinId::ElectricPikachuOfficial:
        return "electric_pikachu_official";
    case ShopSkinId::Count:
    default:
        return "unknown";
    }
}

/// Coin price paid from the persistent shop currency.
inline constexpr int shopSkinPrice(ShopSkinId id) {
    switch (id) {
    case ShopSkinId::FireCharmander:
        return 220;
    case ShopSkinId::WaterBlastoise:
        return 360;
    case ShopSkinId::GrassBulbasaur:
        return 240;
    case ShopSkinId::ElectricPikachu:
        return 300;
    case ShopSkinId::FireCharmanderOfficial:
        return 1800;
    case ShopSkinId::WaterBlastoiseOfficial:
        return 2600;
    case ShopSkinId::GrassBulbasaurOfficial:
        return 1700;
    case ShopSkinId::ElectricPikachuOfficial:
        return 2200;
    case ShopSkinId::Count:
    default:
        return 9999;
    }
}

/// Tower kind that the skin can be equipped on.
inline constexpr TowerKind shopSkinTowerKind(ShopSkinId id) {
    switch (id) {
    case ShopSkinId::FireCharmander:
        return TowerKind::Fire;
    case ShopSkinId::WaterBlastoise:
        return TowerKind::Water;
    case ShopSkinId::GrassBulbasaur:
        return TowerKind::Grass;
    case ShopSkinId::ElectricPikachu:
        return TowerKind::Electric;
    case ShopSkinId::FireCharmanderOfficial:
        return TowerKind::Fire;
    case ShopSkinId::WaterBlastoiseOfficial:
        return TowerKind::Water;
    case ShopSkinId::GrassBulbasaurOfficial:
        return TowerKind::Grass;
    case ShopSkinId::ElectricPikachuOfficial:
        return TowerKind::Electric;
    case ShopSkinId::Count:
    default:
        return TowerKind::Fire;
    }
}
