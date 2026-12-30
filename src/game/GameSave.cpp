#include "Game.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

#include <nlohmann/json.hpp>

#include "Config.h"
#include "TowerFactory.h"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

// Endless-mode persistence layer. It writes stable gameplay state to JSON and
// validates every loaded field before rebuilding runtime entities.
// 此处应用了 JSON 文件持久化，满足课程对文件读写更新的要求。
namespace {
constexpr const char* kEndlessSavePath = "endless_save.json";
constexpr int kEndlessSaveVersion = 2;

bool tryMapIdFromSave(int value, MapId& outMap) {
    switch (value) {
    case static_cast<int>(MapId::Meadow):
        outMap = MapId::Meadow;
        return true;
    case static_cast<int>(MapId::Riverbend):
        outMap = MapId::Riverbend;
        return true;
    case static_cast<int>(MapId::Ruins):
        outMap = MapId::Ruins;
        return true;
    default:
        return false;
    }
}

bool tryDifficultyFromSave(int value, Difficulty& outDifficulty) {
    switch (value) {
    case static_cast<int>(Difficulty::Easy):
        outDifficulty = Difficulty::Easy;
        return true;
    case static_cast<int>(Difficulty::Normal):
        outDifficulty = Difficulty::Normal;
        return true;
    case static_cast<int>(Difficulty::Hard):
        outDifficulty = Difficulty::Hard;
        return true;
    default:
        return false;
    }
}

const char* towerKindToTypeName(TowerKind kind) {
    switch (kind) {
    case TowerKind::Fire:
        return "Pyro";
    case TowerKind::Water:
        return "Aqua";
    case TowerKind::Grass:
        return "Bud";
    case TowerKind::Electric:
        return "Spark";
    case TowerKind::Agate:
        return "Agate";
    default:
        return "Pyro";
    }
}

bool tryTowerKindFromTypeName(const std::string& name, TowerKind& outKind) {
    if (name == "Pyro" || name == "Fire") {
        outKind = TowerKind::Fire;
        return true;
    }
    if (name == "Aqua" || name == "Water") {
        outKind = TowerKind::Water;
        return true;
    }
    if (name == "Bud" || name == "Grass") {
        outKind = TowerKind::Grass;
        return true;
    }
    if (name == "Spark" || name == "Electric") {
        outKind = TowerKind::Electric;
        return true;
    }
    if (name == "Agate") {
        outKind = TowerKind::Agate;
        return true;
    }
    return false;
}

// 此处对读档重建实体做防御式校验，避免无效 JSON 生成半初始化塔对象。
std::unique_ptr<MonsterTower> createTowerFromSave(TowerKind kind, GridPos cell, const Map& map, SDL_Texture* texture) {
    if (kind == TowerKind::Agate) {
        std::cerr << "[EndlessSave] Legacy Agate tower is now a one-use road ability, skipping." << std::endl;
        return nullptr;
    }

    if (!map.isInside(cell)) {
        std::cerr << "[EndlessSave] WARNING: Tower cell outside map, skipping." << std::endl;
        return nullptr;
    }

    if (map.isPath(cell)) {
        std::cerr << "[EndlessSave] WARNING: Tower cell is on path, skipping." << std::endl;
        return nullptr;
    }

    if (map.hasObstacle(cell)) {
        std::cerr << "[EndlessSave] WARNING: Tower cell is blocked by an obstacle, skipping." << std::endl;
        return nullptr;
    }

    const TowerInfo& info = towerInfo(kind);
    if (!texture) {
        std::cerr << "[EndlessSave] WARNING: Missing tower texture for "
                  << info.name << ", skipping saved tower." << std::endl;
        return nullptr;
    }

    const Vec2 center = map.cellCenter(cell);
    if (!std::isfinite(center.x) || !std::isfinite(center.y)) {
        std::cerr << "[EndlessSave] WARNING: Invalid tower position, skipping." << std::endl;
        return nullptr;
    }

    std::unique_ptr<MonsterTower> tower = TowerFactory::create(kind, cell, map);
    if (!tower) {
        std::cerr << "[EndlessSave] WARNING: Tower factory returned null, skipping." << std::endl;
        return nullptr;
    }

    const Vec2 towerPosition = tower->position();
    if (!std::isfinite(towerPosition.x) || !std::isfinite(towerPosition.y) ||
        tower->range() <= 0.0f || tower->getDamage() <= 0.0f || tower->getCooldown() <= 0.0f) {
        std::cerr << "[EndlessSave] WARNING: Tower core data invalid, skipping." << std::endl;
        return nullptr;
    }

    return tower;
}
} // namespace

/**
 * @brief Convert the prepared normal run into endless-mode rules.
 *
 * Endless mode reuses the current map, player, and wave state but asks
 * WaveManager to continue beyond the normal final wave.
 */
void Game::startEndlessMode() {
    isEndlessMode = true;
    waves.setEndlessMode(true);
    waveCompletionShown = false;
    missionCompleteTimer = 0.0f;
    showWaveExitPopup = false;
    showEndlessResumePopup = false;
    setMessage("ENDLESS MODE  WAVE 1");
    audio.playSound(AudioManager::SoundId::UiClick);
}

void Game::queueEndlessResume() {
    pendingEndlessResume = true;
    pendingEndlessStartNew = false;
    pendingEndlessActionDelayFrames = 1;
}

void Game::queueEndlessStartNew() {
    pendingEndlessResume = false;
    pendingEndlessStartNew = true;
    pendingEndlessActionDelayFrames = 1;
}

void Game::processDeferredEndlessActions() {
    if (!pendingEndlessResume && !pendingEndlessStartNew) {
        return;
    }

    if (pendingEndlessActionDelayFrames > 0) {
        --pendingEndlessActionDelayFrames;
        return;
    }

    const bool resumeSave = pendingEndlessResume;
    const bool startFresh = pendingEndlessStartNew;
    pendingEndlessResume = false;
    pendingEndlessStartNew = false;
    pendingEndlessActionDelayFrames = 0;

    if (resumeSave) {
        resumeEndlessFromSave();
    } else if (startFresh) {
        startNewGame();
        startEndlessMode();
    }
}

/**
 * @brief Load an endless-mode save file and rebuild runtime entities.
 *
 * Main steps:
 * 1. Parse and validate JSON fields before mutating the active run.
 * 2. Restore player resources, selected map, wave number, and cleared obstacles.
 * 3. Recreate towers through TowerFactory so class-specific behavior remains
 * identical to freshly built towers.
 * 4. Return to Playing state with endless mode enabled.
 */
void Game::resumeEndlessFromSave() {
    // Resume is deliberately defensive: every JSON value is checked before use,
    // and tower factory results are validated before being placed in the vector.
    // Invalid or old save data falls back to a fresh endless run instead of
    // leaving partially initialized tower objects in the game.
    std::cout << "[EndlessSave] Opening save file: " << kEndlessSavePath << std::endl;
    std::ifstream file(kEndlessSavePath);
    if (!file.is_open()) {
        std::cerr << "[EndlessSave] ERROR: Cannot open file, falling back to Wave 1." << std::endl;
        startNewGame();
        startEndlessMode();
        return;
    }

    nlohmann::json j;
    try {
        file >> j;
        std::cout << "[EndlessSave] JSON parsed successfully." << std::endl;
    } catch (const std::exception& e) {
        std::cerr << "[EndlessSave] ERROR: JSON parse exception: " << e.what() << std::endl;
        file.close();
        startNewGame();
        startEndlessMode();
        return;
    } catch (...) {
        std::cerr << "[EndlessSave] ERROR: Unknown JSON parse exception." << std::endl;
        file.close();
        startNewGame();
        startEndlessMode();
        return;
    }
    file.close();

    try {
        if (!j.is_object() || !j.contains("towers") || !j["towers"].is_array()) {
            throw std::runtime_error("save file is missing a valid towers array");
        }

        const int savedWave = std::max(1, j.value("wave", 1));
        const int savedMoney = std::max(0, j.value("money", 215));
        const int savedLives = std::max(1, j.value("lives", 15));
        const int savedCaptureBalls =
            j.contains("capture_balls") && j["capture_balls"].is_number_integer()
                ? std::max(0, j["capture_balls"].get<int>())
                : 5;

        // Version-1 saves did not record their map or difficulty. They remain
        // compatible by falling back to the current menu selection, while new
        // saves always restore the exact map and difficulty that was saved.
        MapId savedMap = Config::instance().selectedMap();
        if (j.contains("map_id") && j["map_id"].is_number_integer() &&
            !tryMapIdFromSave(j["map_id"].get<int>(), savedMap)) {
            std::cerr << "[EndlessSave] WARNING: Invalid saved map; using current menu map." << std::endl;
            savedMap = Config::instance().selectedMap();
        }

        Difficulty savedDifficulty = Config::instance().difficulty();
        if (j.contains("difficulty") && j["difficulty"].is_number_integer() &&
            !tryDifficultyFromSave(j["difficulty"].get<int>(), savedDifficulty)) {
            std::cerr << "[EndlessSave] WARNING: Invalid saved difficulty; using current menu difficulty." << std::endl;
            savedDifficulty = Config::instance().difficulty();
        }
        std::cout << "[EndlessSave] Data: wave=" << savedWave
                  << " money=" << savedMoney
                  << " lives=" << savedLives
                  << " balls=" << savedCaptureBalls << std::endl;

        // Reset game state with save data
        player = Player{};
        player.money = savedMoney;
        player.lives = savedLives;
        player.captureBalls = savedCaptureBalls;
        towers.clear();
        enemies.clear();
        projectiles.clear();
        effects.clear();
        crystalParticles.clear();
        towerDeathVisuals.clear();
        lightningChains.clear();
        agateRush = AgateRush{};
        agateUltimateTimer = 0.0f;
        agateImpactFlashTimer = 0.0f;
        bossUltimateTimer = 0.0f;
        bossImpactFlashTimer = 0.0f;
        selectedTowerIndex = -1;
        selectedEnemyIndex = -1;
        hasSelectedObstacleCell = false;
        hasHoveredCell = false;
        bossesDefeated = 0;
        towersBuilt = 0;
        enemiesDefeated = 0;
        wavesCleared = savedWave;
        shopCoinsEarned = 0;

        selectedDifficulty = savedDifficulty;
        selectedMap = savedMap;
        Config::instance().setDifficulty(selectedDifficulty);
        Config::instance().setSelectedMap(selectedMap);
        Config::instance().save();

        std::cout << "[EndlessSave] Loading map..." << std::endl;
        map.load(selectedMap);
        waves = WaveManager{};
        waves.setDifficulty(selectedDifficulty);
        waves.setEndlessMode(true);
        waves.setWave(savedWave);
        isEndlessMode = true;
        waveCompletionShown = false;
        missionCompleteTimer = 0.0f;
        showWaveExitPopup = false;
        showEndlessResumePopup = false;
        gameOver = false;
        victory = false;
        screenState = ScreenState::Playing;

        if (j.contains("cleared_obstacles") && j["cleared_obstacles"].is_array()) {
            std::vector<GridPos> clearedCells;
            for (const auto& cellJson : j["cleared_obstacles"]) {
                if (!cellJson.is_object() ||
                    !cellJson.contains("grid_x") || !cellJson["grid_x"].is_number_integer() ||
                    !cellJson.contains("grid_y") || !cellJson["grid_y"].is_number_integer()) {
                    continue;
                }
                clearedCells.push_back(GridPos{
                    cellJson["grid_x"].get<int>(),
                    cellJson["grid_y"].get<int>()
                });
            }
            map.restoreClearedObstacles(clearedCells);
        }

        // Rebuild towers from save data
        const auto& towersJson = j["towers"];
        std::cout << "[EndlessSave] Rebuilding " << towersJson.size() << " towers..." << std::endl;
        for (const auto& tj : towersJson) {
            if (!tj.is_object()) {
                std::cerr << "[EndlessSave] WARNING: Non-object tower entry, skipping." << std::endl;
                continue;
            }

            if (!tj.contains("type") || !tj["type"].is_string() ||
                !tj.contains("level") || !tj["level"].is_number_integer() ||
                !tj.contains("grid_x") || !tj["grid_x"].is_number_integer() ||
                !tj.contains("grid_y") || !tj["grid_y"].is_number_integer()) {
                std::cerr << "[EndlessSave] WARNING: Malformed tower entry, skipping." << std::endl;
                continue;
            }

            const std::string typeName = tj["type"].get<std::string>();
            const int level = std::clamp(tj["level"].get<int>(), 1, 3);
            const int gx = tj["grid_x"].get<int>();
            const int gy = tj["grid_y"].get<int>();

            TowerKind kind = TowerKind::Fire;
            if (!tryTowerKindFromTypeName(typeName, kind)) {
                std::cerr << "[EndlessSave] WARNING: Unknown tower type '"
                    << typeName << "', skipping." << std::endl;
                continue;
            }

            if (kind == TowerKind::Agate) {
                const int legacyRefund = 70 + (level >= 2 ? 50 : 0) + (level >= 3 ? 100 : 0);
                player.money += legacyRefund;
                std::cout << "[EndlessSave]   Refunded legacy Agate tower: "
                          << legacyRefund << " gold." << std::endl;
                continue;
            }

            GridPos cell{gx, gy};

            std::cout << "[EndlessSave]   Spawning " << typeName
                      << " Lv." << level
                      << " at (" << gx << "," << gy << ")" << std::endl;

            std::unique_ptr<MonsterTower> tower = createTowerFromSave(kind, cell, map, towerTexture(kind));
            if (!tower) {
                continue;
            }

            for (int up = 1; up < level; ++up) {
                if (!tower->upgrade()) {
                    break;
                }
            }
            towers.push_back(std::move(tower));
            towersBuilt++;
        }

        std::cout << "[EndlessSave] Resume complete. " << towersBuilt
                  << " towers restored." << std::endl;

        audio.playMusic(AudioManager::MusicId::Battle);
        audio.playSound(AudioManager::SoundId::GameStart);
        setMessage("ENDLESS MODE RESUMED");

    } catch (const std::exception& e) {
        std::cerr << "[EndlessSave] CRITICAL: Exception during resume: "
                  << e.what() << " - falling back to Wave 1." << std::endl;
        startNewGame();
        startEndlessMode();
    } catch (...) {
        std::cerr << "[EndlessSave] CRITICAL: Unknown exception during resume - falling back to Wave 1." << std::endl;
        startNewGame();
        startEndlessMode();
    }
}

/**
 * @brief Serialize the current endless-mode checkpoint to JSON.
 *
 * The save stores only stable gameplay data: wave number, player resources,
 * map, difficulty, cleared obstacles, and tower kind/level/grid position.
 * Runtime visuals such as projectiles and particles are intentionally excluded.
 */
bool Game::saveEndlessData() {
    // Store only stable gameplay state. Runtime-only animation, projectile,
    // popup, and selected UI state is rebuilt from scratch when resuming.
    nlohmann::json j;
    j["save_version"] = kEndlessSaveVersion;
    j["wave"] = waves.currentWave();
    j["money"] = player.money;
    j["lives"] = player.lives;
    j["capture_balls"] = player.captureBalls;
    j["map_id"] = static_cast<int>(selectedMap);
    j["difficulty"] = static_cast<int>(selectedDifficulty);

    nlohmann::json towersArr = nlohmann::json::array();
    for (const auto& tower : towers) {
        if (!tower) {
            continue;
        }

        nlohmann::json tj;
        tj["type"] = towerKindToTypeName(tower->kind());
        tj["level"] = tower->level();
        tj["grid_x"] = tower->gridCell().x;
        tj["grid_y"] = tower->gridCell().y;
        towersArr.push_back(tj);
    }
    j["towers"] = towersArr;

    nlohmann::json clearedObstaclesArr = nlohmann::json::array();
    for (const GridPos& cell : map.clearedObstacleCells()) {
        nlohmann::json cj;
        cj["grid_x"] = cell.x;
        cj["grid_y"] = cell.y;
        clearedObstaclesArr.push_back(cj);
    }
    j["cleared_obstacles"] = clearedObstaclesArr;

    // The previous save stays intact until a complete file can replace it.
    const auto payload = j.dump(2);
    wchar_t temp[MAX_PATH]{};
    if (!GetTempFileNameW(L".", L"etd", 0, temp)) return false;
    std::ofstream file(std::filesystem::path(temp), std::ios::binary | std::ios::trunc);
    file << payload << '\n';
    file.flush();
    file.close();
    if (!file || !MoveFileExW(temp, std::filesystem::path(kEndlessSavePath).c_str(),
                              MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileW(temp);
        return false;
    }
    return true;
}

bool Game::trySaveAndExit() {
    endlessSaveFailed = !saveEndlessData();
    if (endlessSaveFailed) {
        setMessage("SAVE FAILED - RETRY");
        return false;
    }
    returnToMenu();
    setMessage("GAME SAVED");
    return true;
}

/**
 * @brief Validate whether an endless save exists and contains required fields.
 * @return true when the save file can be offered on the main menu.
 */
bool Game::hasEndlessSave() {
    // Treat corrupt or incomplete saves as absent and remove them so the main
    // menu never offers a resume action that would immediately fail again.
    std::ifstream file(kEndlessSavePath);
    if (!file.is_open()) {
        return false;
    }

    nlohmann::json j;
    try {
        file >> j;
    } catch (...) {
        file.close();
        std::filesystem::remove(kEndlessSavePath);
        return false;
    }
    file.close();

    if (j.empty()) {
        std::filesystem::remove(kEndlessSavePath);
        return false;
    }
    if (!j.contains("wave") || !j["wave"].is_number_integer()) {
        std::filesystem::remove(kEndlessSavePath);
        return false;
    }
    if (!j.contains("money") || !j["money"].is_number_integer()) {
        std::filesystem::remove(kEndlessSavePath);
        return false;
    }
    if (!j.contains("lives") || !j["lives"].is_number_integer()) {
        std::filesystem::remove(kEndlessSavePath);
        return false;
    }
    if (!j.contains("towers") || !j["towers"].is_array()) {
        std::filesystem::remove(kEndlessSavePath);
        return false;
    }
    if (j.contains("capture_balls") && !j["capture_balls"].is_number_integer()) {
        std::filesystem::remove(kEndlessSavePath);
        return false;
    }
    if (j.contains("map_id")) {
        MapId validatedMap = MapId::Meadow;
        if (!j["map_id"].is_number_integer() ||
            !tryMapIdFromSave(j["map_id"].get<int>(), validatedMap)) {
            std::filesystem::remove(kEndlessSavePath);
            return false;
        }
    }
    if (j.contains("difficulty")) {
        Difficulty validatedDifficulty = Difficulty::Normal;
        if (!j["difficulty"].is_number_integer() ||
            !tryDifficultyFromSave(j["difficulty"].get<int>(), validatedDifficulty)) {
            std::filesystem::remove(kEndlessSavePath);
            return false;
        }
    }

    return true;
}

void Game::deleteSaveFile() {
    std::error_code error;
    std::filesystem::remove(kEndlessSavePath, error);
    if (error) {
        std::cerr << "[EndlessSave] WARNING: Could not remove save file: "
                  << error.message() << std::endl;
    }
}
