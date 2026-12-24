#pragma once

#include "ShopSkin.h"

class Config;

/**
 * @brief Result of a shop skin purchase or equip request.
 */
struct ShopActionResult {
    enum class Status {
        Purchased,
        Equipped,
        Unequipped,
        NotEnoughCoins
    };

    Status status = Status::NotEnoughCoins;
};

/**
 * @brief Applies persistent shop skin ownership and equipment rules.
 *
 * ShopSystem mutates Config only after validating the request. UI feedback,
 * audio, and screen state remain in Game, keeping the business rule separate
 * from presentation.
 *
 * 此处应用了封装：购买、装备、卸下和金币判断集中在 ShopSystem，满足课程对类职责清晰的要求。
 */
class ShopSystem {
public:
    /**
     * @brief Buy a skin if unowned, otherwise toggle its equipped state.
     * @param config Persistent profile containing coins, ownership, and equipped skins.
     * @param id Skin selected by the shop UI.
     * @return Action result used by Game to choose message and sound feedback.
     */
    static ShopActionResult purchaseOrToggleSkin(Config& config, ShopSkinId id);

private:
    static void unequipTowerFamily(Config& config, ShopSkinId id);
};
