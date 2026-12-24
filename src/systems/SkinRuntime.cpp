#include "SkinRuntime.h"

#include "Config.h"

namespace game_internal {

ShopSkinId equippedSkinForTowerKind(TowerKind kind) {
    Config& config = Config::instance();
    switch (kind) {
    case TowerKind::Fire:
        if (config.skinEquipped(ShopSkinId::FireCharmanderOfficial)) {
            return ShopSkinId::FireCharmanderOfficial;
        }
        return config.skinEquipped(ShopSkinId::FireCharmander) ? ShopSkinId::FireCharmander : ShopSkinId::Count;
    case TowerKind::Water:
        if (config.skinEquipped(ShopSkinId::WaterBlastoiseOfficial)) {
            return ShopSkinId::WaterBlastoiseOfficial;
        }
        return config.skinEquipped(ShopSkinId::WaterBlastoise) ? ShopSkinId::WaterBlastoise : ShopSkinId::Count;
    case TowerKind::Grass:
        if (config.skinEquipped(ShopSkinId::GrassBulbasaurOfficial)) {
            return ShopSkinId::GrassBulbasaurOfficial;
        }
        return config.skinEquipped(ShopSkinId::GrassBulbasaur) ? ShopSkinId::GrassBulbasaur : ShopSkinId::Count;
    case TowerKind::Electric:
        if (config.skinEquipped(ShopSkinId::ElectricPikachuOfficial)) {
            return ShopSkinId::ElectricPikachuOfficial;
        }
        return config.skinEquipped(ShopSkinId::ElectricPikachu) ? ShopSkinId::ElectricPikachu : ShopSkinId::Count;
    case TowerKind::Agate:
    default:
        return ShopSkinId::Count;
    }
}

} // namespace game_internal
