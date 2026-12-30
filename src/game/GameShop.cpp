#include "Game.h"

#include "Config.h"
#include "EconomySystem.h"
#include "ShopSystem.h"

/**
 * @brief Enter the shop screen from the main menu.
 *
 * Resets transient hover/preview state so the shop always opens in a stable
 * default state.
 */
void Game::openShop() {
    hoveredMapIndex = -1;
    hoveredShopSkinIndex = -1;
    shopPreviewTimer = 0.0f;
    screenState = ScreenState::Shop;
    setMessage("SHOP OPEN");
}

/**
 * @brief Leave the shop screen and return to the main menu.
 */
void Game::closeShop() {
    hoveredShopSkinIndex = -1;
    shopPreviewTimer = 0.0f;
    screenState = ScreenState::Menu;
    setMessage("MAIN MENU");
}

/**
 * @brief Purchase or equip/unequip one shop skin.
 *
 * @param id Persistent skin identifier selected by the player.
 *
 * Main steps:
 * 1. If the skin is not owned, validate shop coins and purchase it.
 * 2. Enforce one equipped skin per tower family.
 * 3. Save the updated ownership/equipment state to config.json.
 */
void Game::purchaseOrToggleSkin(ShopSkinId id) {
    Config& config = Config::instance();
    const ShopActionResult result = ShopSystem::purchaseOrToggleSkin(config, id);
    switch (result.status) {
    case ShopActionResult::Status::Purchased:
        audio.playSound(AudioManager::SoundId::UiClick);
        setMessage("SKIN PURCHASED");
        return;
    case ShopActionResult::Status::Equipped:
        audio.playSound(AudioManager::SoundId::UiClick);
        setMessage("SKIN EQUIPPED");
        return;
    case ShopActionResult::Status::Unequipped:
        audio.playSound(AudioManager::SoundId::UiClick);
        setMessage("DEFAULT SKIN");
        return;
    case ShopActionResult::Status::NotEnoughCoins:
        audio.playSound(AudioManager::SoundId::InvalidAction);
        setMessage("NOT ENOUGH SHOP COINS");
        return;
    }
}

/**
 * @brief Compute the persistent shop-coin reward for clearing a wave.
 *
 * @param waveNumber Cleared wave number. Reserved for future per-wave scaling.
 * @return Reward value based on the selected difficulty.
 */
int Game::shopCoinRewardForWave(int waveNumber) const {
    return EconomySystem::shopCoinRewardForWave(selectedDifficulty, waveNumber);
}
