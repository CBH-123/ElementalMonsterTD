#include "Config.h"

#include <algorithm>
#include <fstream>
#include <iostream>

#include <nlohmann/json.hpp>

using json = nlohmann::json;

Config& Config::instance() {
    static Config instance;
    return instance;
}

float Config::clampVolume(float vol) {
    return std::clamp(vol, 0.0f, 1.0f);
}

int Config::clampNonNegative(int value) {
    return std::max(0, value);
}

// 此处完成配置文件读取：设置文件不存在时会自动写入默认值。
// 这覆盖了课程要求中的文件读取和容错处理。
void Config::load(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        save(path);
        return;
    }

    try {
        json data;
        file >> data;

        if (data.contains("audio")) {
            const auto& audio = data["audio"];
            if (audio.contains("muted")) muted = audio["muted"].get<bool>();
            if (audio.contains("music_volume")) musicVolume_ = clampVolume(audio["music_volume"].get<float>());
            if (audio.contains("sound_volume")) soundVolume_ = clampVolume(audio["sound_volume"].get<float>());
        }

        if (data.contains("game")) {
            const auto& game = data["game"];
            if (game.contains("difficulty")) {
                difficulty_ = stringToDifficulty(game["difficulty"].get<std::string>());
            }
            if (game.contains("selected_map")) {
                selectedMap_ = stringToMapId(game["selected_map"].get<std::string>());
            }
            if (game.contains("fullscreen")) {
                fullscreen_ = game["fullscreen"].get<bool>();
            }
        }

        if (data.contains("shop")) {
            const auto& shop = data["shop"];
            if (shop.contains("coins")) {
                metaCoins_ = clampNonNegative(shop["coins"].get<int>());
            }
            if (shop.contains("owned_skins")) {
                const auto& owned = shop["owned_skins"];
                for (std::size_t i = 0; i < kShopSkinCount; ++i) {
                    const ShopSkinId id = static_cast<ShopSkinId>(i);
                    const char* key = shopSkinConfigKey(id);
                    if (owned.contains(key)) {
                        ownedShopSkins_[i] = owned[key].get<bool>();
                    }
                }
            }
            if (shop.contains("equipped_skins")) {
                const auto& equipped = shop["equipped_skins"];
                for (std::size_t i = 0; i < kShopSkinCount; ++i) {
                    const ShopSkinId id = static_cast<ShopSkinId>(i);
                    const char* key = shopSkinConfigKey(id);
                    if (equipped.contains(key)) {
                        equippedShopSkins_[i] = equipped[key].get<bool>();
                    }
                }
            }
        }

        for (std::size_t i = 0; i < kShopSkinCount; ++i) {
            if (!ownedShopSkins_[i]) {
                equippedShopSkins_[i] = false;
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "Failed to parse config.json: " << e.what() << std::endl;
    }
}

// 此处完成配置文件写入和更新：音量、全屏、地图、难度、商店金币和皮肤状态都会持久化。
void Config::save(const std::string& path) const {
    json data;

    data["audio"]["muted"] = muted;
    data["audio"]["music_volume"] = clampVolume(musicVolume_);
    data["audio"]["sound_volume"] = clampVolume(soundVolume_);

    data["game"]["difficulty"] = difficultyToString(difficulty_);
    data["game"]["selected_map"] = mapIdToString(selectedMap_);
    data["game"]["fullscreen"] = fullscreen_;

    data["shop"]["coins"] = clampNonNegative(metaCoins_);
    for (std::size_t i = 0; i < kShopSkinCount; ++i) {
        const ShopSkinId id = static_cast<ShopSkinId>(i);
        const char* key = shopSkinConfigKey(id);
        data["shop"]["owned_skins"][key] = ownedShopSkins_[i];
        data["shop"]["equipped_skins"][key] = ownedShopSkins_[i] && equippedShopSkins_[i];
    }

    std::ofstream file(path);
    if (file.is_open()) {
        file << data.dump(4);
    } else {
        std::cerr << "Failed to write config.json" << std::endl;
    }
}

std::string Config::difficultyToString(Difficulty diff) {
    switch (diff) {
    case Difficulty::Easy:
        return "Easy";
    case Difficulty::Normal:
        return "Normal";
    case Difficulty::Hard:
        return "Hard";
    default:
        return "Normal";
    }
}

Difficulty Config::stringToDifficulty(const std::string& str) {
    if (str == "Easy") return Difficulty::Easy;
    if (str == "Hard") return Difficulty::Hard;
    return Difficulty::Normal;
}

std::string Config::mapIdToString(MapId id) {
    switch (id) {
    case MapId::Meadow:
        return "Meadow";
    case MapId::Riverbend:
        return "Riverbend";
    case MapId::Ruins:
        return "Ruins";
    default:
        return "Meadow";
    }
}

MapId Config::stringToMapId(const std::string& str) {
    if (str == "Riverbend") return MapId::Riverbend;
    if (str == "Ruins") return MapId::Ruins;
    return MapId::Meadow;
}
