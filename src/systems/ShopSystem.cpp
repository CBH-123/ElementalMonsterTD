#include "ShopSystem.h"

#include <cstddef>

#include "Config.h"

void ShopSystem::unequipTowerFamily(Config& config, ShopSkinId id) {
    for (std::size_t i = 0; i < kShopSkinCount; ++i) {
        const ShopSkinId otherId = static_cast<ShopSkinId>(i);
        if (shopSkinTowerKind(otherId) == shopSkinTowerKind(id)) {
            config.setSkinEquipped(otherId, false);
        }
    }
}

ShopActionResult ShopSystem::purchaseOrToggleSkin(Config& config, ShopSkinId id) {
    const int price = shopSkinPrice(id);
    if (!config.skinOwned(id)) {
        if (config.metaCoins() < price) {
            return ShopActionResult{ShopActionResult::Status::NotEnoughCoins};
        }

        config.setMetaCoins(config.metaCoins() - price);
        config.setSkinOwned(id, true);
        unequipTowerFamily(config, id);
        config.setSkinEquipped(id, true);
        config.save();
        return ShopActionResult{ShopActionResult::Status::Purchased};
    }

    const bool equip = !config.skinEquipped(id);
    if (equip) {
        unequipTowerFamily(config, id);
    }
    config.setSkinEquipped(id, equip);
    config.save();
    return ShopActionResult{equip ? ShopActionResult::Status::Equipped : ShopActionResult::Status::Unequipped};
}
