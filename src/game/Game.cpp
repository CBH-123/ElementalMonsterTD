#include "Game.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cmath>

#include "BitmapFont.h"
#include "Config.h"
#include "ScoreSystem.h"
#include "imgui.h"
#include "imgui_impl_sdl3.h"
#include "imgui_impl_sdlrenderer3.h"

Game::Game()
    : audio(resources.audioManager()),
      uiAssets(resources.textureAssets()),
      screenState(scenes.currentRef()),
      helpReturnState(scenes.helpReturnRef()),
      settingsReturnState(scenes.settingsReturnRef()),
      codexReturnState(scenes.codexReturnRef()),
      map(runState.map),
      player(runState.player),
      waves(runState.waves),
      enemies(runState.enemies),
      towers(runState.towers),
      projectiles(runState.projectiles),
      effects(runState.effects),
      crystalParticles(runState.crystalParticles),
      towerDeathVisuals(runState.towerDeathVisuals),
      lightningChains(runState.lightningChains),
      agateRush(runState.agateRush) {
    const auto seed = static_cast<unsigned int>(
        std::chrono::high_resolution_clock::now().time_since_epoch().count()
    );
    rng.seed(seed);
}

Game::~Game() {
    shutdown();
}

bool Game::initialize() {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        return false;
    }

    window = SDL_CreateWindow(
        "Elemental Monster TD",
        WindowWidth,
        WindowHeight,
        0
    );
    if (!window) {
        return false;
    }

    sdlRenderer = SDL_CreateRenderer(window, nullptr);
    if (!sdlRenderer) {
        return false;
    }

    applyLogicalPresentation();

    SDL_SetRenderDrawBlendMode(sdlRenderer, SDL_BLENDMODE_BLEND);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    ImGui::StyleColorsDark();
    ImGui_ImplSDL3_InitForSDLRenderer(window, sdlRenderer);
    ImGui_ImplSDLRenderer3_Init(sdlRenderer);

    renderer = std::make_unique<Renderer>(sdlRenderer);
    resources.loadFonts();
    resources.loadTextures(*renderer);

    Config& config = Config::instance();
    config.load();

    // Initialize audio and apply saved audio settings.
    if (audio.initialize()) {
        audio.setMuted(config.isMuted());
        audio.setMusicVolume(config.musicVolume());
        audio.setSoundVolume(config.soundVolume());

        audio.playMusic(AudioManager::MusicId::Menu);
    }

    // Apply saved game settings before the main menu is shown.
    selectedDifficulty = Config::instance().difficulty();
    selectedMap = Config::instance().selectedMap();
    map.load(selectedMap);  // Preload the selected map for menu thumbnails.
    fullscreen = Config::instance().fullscreen();
    if (fullscreen) {
        SDL_SetWindowFullscreen(window, true);
        applyLogicalPresentation();
    }

    updateWindowTitle();
    return true;
}

void Game::shutdown() {
    audio.shutdown();
    if (renderer) {
        resources.releaseTextures(*renderer);
    }
    resources.releaseFonts();
    ImGui_ImplSDLRenderer3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
    renderer.reset();
    if (sdlRenderer) {
        SDL_DestroyRenderer(sdlRenderer);
        sdlRenderer = nullptr;
    }
    if (window) {
        SDL_DestroyWindow(window);
        window = nullptr;
    }
    SDL_Quit();
}

void Game::run() {
    Uint64 previous = SDL_GetPerformanceCounter();
    while (running) {
        const Uint64 current = SDL_GetPerformanceCounter();
        const float dt = static_cast<float>(current - previous) / static_cast<float>(SDL_GetPerformanceFrequency());
        previous = current;

        // Clamp large frame gaps so physics, cooldowns, and animations do not
        // jump after dragging the window or resuming from a debugger pause.
        const float frameDt = std::min(dt, 0.05f);
        handleEvents();
        update(frameDt);
        audio.update(frameDt);
        render();
    }
}

void Game::startNewGame() {
    audio.playSound(AudioManager::SoundId::GameStart);
    audio.playMusic(AudioManager::MusicId::Battle);

    // Read the latest menu choices from Config so a run starts consistently.
    selectedDifficulty = Config::instance().difficulty();
    selectedMap = Config::instance().selectedMap();

    resetRunState();
    player = Player{};
    waves = WaveManager{};
    waves.setDifficulty(selectedDifficulty);
    map.load(selectedMap);
    if (selectedDifficulty == Difficulty::Easy) {
        player.lives = 18;
    } else if (selectedDifficulty == Difficulty::Hard) {
        player.lives = 12;
    }
    isEndlessMode = false;
    isTutorialMode = false;
    beginPreparedRun("BUILD MONSTERS AND HOLD THE PATH");
}

void Game::startTutorialGame() {
    audio.playSound(AudioManager::SoundId::GameStart);
    audio.playMusic(AudioManager::MusicId::Battle);

    selectedDifficulty = Difficulty::Easy;
    selectedMap = MapId::Tutorial;

    resetRunState();
    player = Player{};
    player.money = 320;
    player.lives = 25;
    player.captureBalls = 8;
    waves = WaveManager{};
    waves.setDifficulty(selectedDifficulty);
    waves.setTutorialMode(true);
    map.load(selectedMap);

    isEndlessMode = false;
    isTutorialMode = true;
    beginPreparedRun("TUTORIAL FIELD");
}

void Game::resetRunState() {
    clearRuntimeWorld();
    resetInteractionState();
    resetScoreState();
    isEndlessMode = false;
    isTutorialMode = false;
    showWaveExitPopup = false;
    showEndlessResumePopup = false;
    pendingEndlessResume = false;
    pendingEndlessStartNew = false;
    pendingEndlessActionDelayFrames = 0;
    gameOver = false;
    victory = false;
    waveCompletionShown = false;
}

void Game::clearRuntimeWorld() {
    runState.clearRuntimeWorld();
    agateUltimateTimer = 0.0f;
    agateImpactFlashTimer = 0.0f;
    bossUltimateTimer = 0.0f;
    bossImpactFlashTimer = 0.0f;
}

void Game::resetInteractionState() {
    selectedBuild = TowerKind::Fire;
    selectedTowerIndex = -1;
    selectedEnemyIndex = -1;
    hasSelectedObstacleCell = false;
    hasHoveredCell = false;
    hoveredMapIndex = -1;
    hoveredShopSkinIndex = -1;
    shopPreviewTimer = 0.0f;
    messageTimer = 0.0f;
    missionCompleteTimer = 0.0f;
}

void Game::resetScoreState() {
    towersBuilt = 0;
    bossesDefeated = 0;
    scoreBase = 0;
    scoreMoneyBonus = 0;
    scoreLifeBonus = 0;
    scoreBossBonus = 0;
    scoreTowerPenalty = 0;
    finalScore = 0;
    finalRank = 'D';
    enemiesDefeated = 0;
    wavesCleared = 0;
    shopCoinsEarned = 0;
}

void Game::beginPreparedRun(const char* openingMessage) {
    screenState = ScreenState::Playing;
    scenes.resetOverlayReturns(ScreenState::Menu);
    setMessage(openingMessage);
}

void Game::returnToMenu() {
    clearRuntimeWorld();
    resetInteractionState();
    missionCompleteTimer = 0.0f;
    waveCompletionShown = false;
    showWaveExitPopup = false;
    showEndlessResumePopup = false;
    pendingEndlessResume = false;
    pendingEndlessStartNew = false;
    pendingEndlessActionDelayFrames = 0;
    isEndlessMode = false;
    isTutorialMode = false;
    gameOver = false;
    victory = false;
    shopCoinsEarned = 0;
    scenes.resetOverlayReturns(ScreenState::Menu);
    selectedDifficulty = Config::instance().difficulty();
    selectedMap = Config::instance().selectedMap();
    map.load(selectedMap);
    screenState = ScreenState::Menu;
    audio.playMusic(AudioManager::MusicId::Menu);
    setMessage("MAIN MENU");
}

void Game::enterEndScreen(bool didWin) {
    victory = didWin;
    gameOver = !didWin;
    screenState = ScreenState::Ended;
    showWaveExitPopup = false;
    showEndlessResumePopup = false;
    calculateFinalScore();
    audio.stopMusic();
    audio.playSound(didWin ? AudioManager::SoundId::Victory : AudioManager::SoundId::Defeat);
    setMessage(didWin ? "VICTORY" : "GAME OVER");
}

void Game::pauseGame() {
    if (screenState != ScreenState::Playing) {
        return;
    }

    screenState = ScreenState::Paused;
    setMessage("PAUSED");
}

void Game::resumeGame() {
    if (screenState != ScreenState::Paused) {
        return;
    }
    if (isEndlessMode && showWaveExitPopup) {
        return;
    }

    screenState = ScreenState::Playing;
    setMessage("RESUMED");
}

void Game::openHelp(ScreenState returnState) {
    hoveredMapIndex = -1;
    scenes.openHelp(returnState);
}

void Game::closeHelp() {
    scenes.closeHelp();
}

void Game::openSettings(ScreenState returnState) {
    hoveredMapIndex = -1;
    activeSettingsSlider = -1;
    scenes.openSettings(returnState);
}

void Game::closeSettings() {
    activeSettingsSlider = -1;
    scenes.closeSettings();
}

void Game::openCodex(ScreenState returnState) {
    hoveredMapIndex = -1;
    codexTab = std::clamp(codexTab, 0, 2);
    scenes.openCodex(returnState);
}

void Game::closeCodex() {
    scenes.closeCodex();
}

void Game::applyLogicalPresentation() {
    if (!sdlRenderer) {
        return;
    }

    // Keep every UI screen in the same 1280x800 logical canvas. Reapplying this
    // after fullscreen changes avoids driver-dependent stretch/offset artifacts.
    SDL_SetRenderLogicalPresentation(
        sdlRenderer,
        WindowWidth,
        WindowHeight,
        SDL_LOGICAL_PRESENTATION_LETTERBOX
    );
}

void Game::updateWindowTitle() {
    if (!window) {
        return;
    }

    char title[128]{};
    switch (screenState) {
    case ScreenState::Menu:
        std::snprintf(title, sizeof(title), "Elemental Monster TD | Main Menu");
        break;
    case ScreenState::Shop:
        std::snprintf(title, sizeof(title), "Elemental Monster TD | Shop");
        break;
    case ScreenState::Paused:
        std::snprintf(title, sizeof(title), "Elemental Monster TD | Paused");
        break;
    case ScreenState::Settings:
        std::snprintf(title, sizeof(title), "Elemental Monster TD | Settings");
        break;
    case ScreenState::Help:
        std::snprintf(title, sizeof(title), "Elemental Monster TD | Help");
        break;
    case ScreenState::Codex:
        std::snprintf(title, sizeof(title), "Elemental Monster TD | Codex");
        break;
    case ScreenState::Ended:
        std::snprintf(title, sizeof(title), "Elemental Monster TD | Results");
        break;
    case ScreenState::Playing:
        if (isEndlessMode) {
            std::snprintf(
                title,
                sizeof(title),
                "Elemental Monster TD | Money %d | Lives %d | Balls %d | Wave %d (ENDLESS)",
                player.money,
                player.lives,
                player.captureBalls,
                waves.currentWave()
            );
        } else {
            std::snprintf(
                title,
                sizeof(title),
                "Elemental Monster TD | Money %d | Lives %d | Balls %d | Wave %d/%d",
                player.money,
                player.lives,
                player.captureBalls,
                waves.currentWave(),
                waves.maxWaves()
            );
        }
        break;
    }

    if (windowTitle != title) {
        windowTitle = title;
        SDL_SetWindowTitle(window, windowTitle.c_str());
    }
}

void Game::toggleFullscreen() {
    fullscreen = !fullscreen;
    if (!SDL_SetWindowFullscreen(window, fullscreen)) {
        fullscreen = !fullscreen;
        setMessage("FULLSCREEN FAILED");
        return;
    }
    if (!fullscreen) {
        SDL_SetWindowSize(window, WindowWidth, WindowHeight);
        SDL_SetWindowPosition(window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
    }
    applyLogicalPresentation();
    // Keep the persistent settings in sync with the current window mode.
    Config::instance().setFullscreen(fullscreen);
    Config::instance().save();
    setMessage(fullscreen ? "FULLSCREEN ON" : "WINDOWED MODE");
}

void Game::chooseDifficulty(Difficulty difficulty) {
    selectedDifficulty = difficulty;
    // Keep the persistent settings in sync with the selected difficulty.
    Config::instance().setDifficulty(difficulty);
    Config::instance().save();
    setMessage(difficultyName(selectedDifficulty));
}

void Game::chooseMap(MapId id) {
    selectedMap = id;
    map.load(selectedMap);
    // Keep the persistent settings in sync with the selected map.
    Config::instance().setSelectedMap(id);
    Config::instance().save();
    setMessage(mapName(selectedMap));
}

void Game::calculateFinalScore() {
    const ScoreBreakdown score = ScoreSystem::calculate(ScoreInput{
        victory,
        waves.currentWave(),
        player.money,
        player.lives,
        bossesDefeated,
        towersBuilt
    });
    scoreBase = score.base;
    scoreMoneyBonus = score.moneyBonus;
    scoreLifeBonus = score.lifeBonus;
    scoreBossBonus = score.bossBonus;
    scoreTowerPenalty = score.towerPenalty;
    finalScore = score.finalScore;
    finalRank = score.rank;
}

void Game::setMessage(const char* text) {
    std::snprintf(message, sizeof(message), "%s", text);
    messageTimer = 2.5f;
}
