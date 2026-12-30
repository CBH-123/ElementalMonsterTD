#pragma once

#include <array>
#include <string>
#include "GameTypes.h"
#include "Map.h"
#include "ShopSkin.h"

/**
 * @brief Persistent user profile and settings.
 *
 * Config is a small singleton because the game reads/writes settings from many
 * screens: audio, selected difficulty, selected map, fullscreen, shop coins,
 * owned skins, and equipped skins. Data is serialized to config.json through
 * nlohmann::json, satisfying the project's file read/write/update requirement.
 *
 * 此处应用了单例模式和 JSON 文件持久化，满足课程对“读、写、更新文件”的要求。
 */
class Config {
public:
    /// Access the single process-wide configuration object.
    static Config& instance();

    /// Load configuration from JSON; missing files are created with defaults.
    void load(const std::string& path = "config.json");

    /// Save the current configuration to JSON.
    void save(const std::string& path = "config.json") const;

    // Audio settings.
    bool isMuted() const { return muted; }
    void setMuted(bool mute) { muted = mute; }

    float musicVolume() const { return musicVolume_; }
    void setMusicVolume(float vol) { musicVolume_ = clampVolume(vol); }

    float soundVolume() const { return soundVolume_; }
    void setSoundVolume(float vol) { soundVolume_ = clampVolume(vol); }

    // Game and shop settings.
    Difficulty difficulty() const { return difficulty_; }
    void setDifficulty(Difficulty diff) { difficulty_ = diff; }

    MapId selectedMap() const { return selectedMap_; }
    void setSelectedMap(MapId map) { selectedMap_ = map; }

    bool fullscreen() const { return fullscreen_; }
    void setFullscreen(bool fs) { fullscreen_ = fs; }

    int metaCoins() const { return metaCoins_; }
    void setMetaCoins(int coins) { metaCoins_ = clampNonNegative(coins); }
    void addMetaCoins(int delta) { metaCoins_ = clampNonNegative(metaCoins_ + delta); }

    bool skinOwned(ShopSkinId id) const { return ownedShopSkins_[shopSkinIndex(id)]; }
    void setSkinOwned(ShopSkinId id, bool owned) { ownedShopSkins_[shopSkinIndex(id)] = owned; }

    bool skinEquipped(ShopSkinId id) const { return equippedShopSkins_[shopSkinIndex(id)]; }
    void setSkinEquipped(ShopSkinId id, bool equipped) { equippedShopSkins_[shopSkinIndex(id)] = equipped; }

private:
    Config() = default;
    ~Config() = default;
    // Private copies let load() validate a snapshot before publishing any changes.
    Config(const Config&) = default;
    Config& operator=(const Config&) = default;

    // Serialization helpers.
    static std::string difficultyToString(Difficulty diff);
    static Difficulty stringToDifficulty(const std::string& str);
    static std::string mapIdToString(MapId id);
    static MapId stringToMapId(const std::string& str);
    static float clampVolume(float vol);
    static int clampNonNegative(int value);

    // Audio data.
    bool muted = false;
    float musicVolume_ = 0.42f;
    float soundVolume_ = 0.78f;

    // Game/profile data.
    Difficulty difficulty_ = Difficulty::Normal;
    MapId selectedMap_ = MapId::Meadow;
    bool fullscreen_ = false;
    int metaCoins_ = 0;
    std::array<bool, kShopSkinCount> ownedShopSkins_{};
    std::array<bool, kShopSkinCount> equippedShopSkins_{};
};
