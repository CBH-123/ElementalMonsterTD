#include "Config.h"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>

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

        if (!data.is_object()) throw std::invalid_argument("expected a profile object");
        const auto requireObject = [](const json& node, const char* key) {
            if (node.contains(key) && !node.at(key).is_object()) {
                throw std::invalid_argument(std::string(key) + " must be an object");
            }
        };
        for (const char* key : {"audio", "game", "shop"}) requireObject(data, key);

        Config next(*this);
        if (data.contains("audio")) {
            const auto& audio = data["audio"];
            if (audio.contains("muted")) next.muted = audio["muted"].get<bool>();
            if (audio.contains("music_volume")) next.musicVolume_ = clampVolume(audio["music_volume"].get<float>());
            if (audio.contains("sound_volume")) next.soundVolume_ = clampVolume(audio["sound_volume"].get<float>());
        }

        if (data.contains("game")) {
            const auto& game = data["game"];
            if (game.contains("difficulty")) {
                next.difficulty_ = stringToDifficulty(game["difficulty"].get<std::string>());
            }
            if (game.contains("selected_map")) {
                next.selectedMap_ = stringToMapId(game["selected_map"].get<std::string>());
            }
            if (game.contains("fullscreen")) {
                next.fullscreen_ = game["fullscreen"].get<bool>();
            }
        }

        if (data.contains("shop")) {
            const auto& shop = data["shop"];
            requireObject(shop, "owned_skins");
            requireObject(shop, "equipped_skins");
            if (shop.contains("coins")) {
                const auto& coins = shop.at("coins");
                if (!coins.is_number_integer() || coins > std::numeric_limits<int>::max() ||
                    coins < std::numeric_limits<int>::min()) {
                    throw std::invalid_argument("shop.coins must be a 32-bit integer");
                }
                next.metaCoins_ = clampNonNegative(coins.get<int>());
            }
            if (shop.contains("owned_skins")) {
                const auto& owned = shop["owned_skins"];
                for (std::size_t i = 0; i < kShopSkinCount; ++i) {
                    const ShopSkinId id = static_cast<ShopSkinId>(i);
                    const char* key = shopSkinConfigKey(id);
                    if (owned.contains(key)) {
                        next.ownedShopSkins_[i] = owned[key].get<bool>();
                    }
                }
            }
            if (shop.contains("equipped_skins")) {
                const auto& equipped = shop["equipped_skins"];
                for (std::size_t i = 0; i < kShopSkinCount; ++i) {
                    const ShopSkinId id = static_cast<ShopSkinId>(i);
                    const char* key = shopSkinConfigKey(id);
                    if (equipped.contains(key)) {
                        next.equippedShopSkins_[i] = equipped[key].get<bool>();
                    }
                }
            }
        }

        for (std::size_t i = 0; i < kShopSkinCount; ++i) {
            if (!next.ownedShopSkins_[i]) {
                next.equippedShopSkins_[i] = false;
            }
        }
        *this = next;
    } catch (const std::exception& e) {
        std::cerr << "Rejected configuration " << path << ": " << e.what() << std::endl;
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
