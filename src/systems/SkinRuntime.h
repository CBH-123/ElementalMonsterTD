#pragma once

#include "GameTypes.h"
#include "ShopSkin.h"

namespace game_internal {

/**
 * @brief Return the currently equipped runtime skin for a tower kind.
 *
 * Official skins take precedence over legacy skins for the same element. Agate
 * has no shop skin and returns ShopSkinId::Count as the no-skin sentinel.
 */
ShopSkinId equippedSkinForTowerKind(TowerKind kind);

} // namespace game_internal
