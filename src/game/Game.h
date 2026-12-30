#pragma once

#include <memory>
#include <random>
#include <string>
#include <vector>

#include <SDL3/SDL.h>

#include "CaptureSystem.h"
#include "ElementTowers.h"
#include "GameTypes.h"
#include "GameRunState.h"
#include "GameVisualState.h"
#include "Map.h"
#include "MonsterTower.h"
#include "Player.h"
#include "ResourceManager.h"
#include "Renderer.h"
#include "SceneManager.h"
#include "ShopSkin.h"
#include "WaveManager.h"

/**
 * @brief Top-level application and gameplay coordinator.
 *
 * Game owns the SDL window/renderer, resource managers, screen-state machine,
 * map, player data, enemies, towers, projectiles, transient visual effects,
 * shop state, endless-mode save flow, and high-level input/update/render
 * orchestration. It does not derive from another class and is not intended to
 * be subclassed; instead, it composes smaller systems such as Map,
 * WaveManager, CaptureSystem, AudioManager, TextureManager, Renderer, and the
 * polymorphic MonsterTower hierarchy.
 *
 * Implementation is split by responsibility:
 * - Game.cpp: initialization, main loop, screen transitions, score/title state.
 * - GameInput.cpp: keyboard/mouse routing for menu, shop, codex, and gameplay.
 * - GameCombat.cpp: tower placement, projectiles, enemy damage, effects, bosses.
 * - GameRender.cpp: map/world/UI drawing and texture lookup helpers.
 * - GameSave.cpp: endless-mode save/load.
 * - GameShop.cpp: persistent skin ownership/equipment.
 */
class Game {
public:
    Game();
    ~Game();

    /**
     * @brief Initialize SDL, renderer, ImGui, resources, config, map, and audio.
     * @return true if all required subsystems are ready and the main loop can start.
     */
    bool initialize();

    /**
     * @brief Run the frame loop until the user quits.
     *
     * Main loop steps are event polling, delta-time calculation, gameplay update,
     * audio maintenance, rendering, and frame presentation.
     */
    void run();

private:
    static constexpr int WindowWidth = 1280;
    static constexpr int WindowHeight = 800;

    SDL_Window* window = nullptr;
    SDL_Renderer* sdlRenderer = nullptr;
    std::unique_ptr<Renderer> renderer;
    ResourceManager resources;
    AudioManager& audio;
    TextureAssets& uiAssets;

    SceneManager scenes;
    ScreenState& screenState;
    ScreenState& helpReturnState;
    ScreenState& settingsReturnState;
    ScreenState& codexReturnState;
    Difficulty selectedDifficulty = Difficulty::Normal;
    bool running = true;
    bool gameOver = false;
    bool victory = false;
    bool fullscreen = false;
    bool isTutorialMode = false;
    std::string windowTitle;
    GameRunState runState;
    Map& map;
    Player& player;
    WaveManager& waves;
    std::vector<Enemy>& enemies;
    std::vector<std::unique_ptr<MonsterTower>>& towers;
    std::vector<ProjectileVisual>& projectiles;
    std::vector<EffectVisual>& effects;
    std::vector<CrystalParticle>& crystalParticles;
    std::vector<TowerDeathVisual>& towerDeathVisuals;
    std::vector<LightningChainVisual>& lightningChains;
    AgateRush& agateRush;
    MapId selectedMap = MapId::Meadow;
    float agateUltimateTimer = 0.0f;
    float agateImpactFlashTimer = 0.0f;
    float bossUltimateTimer = 0.0f;
    float bossImpactFlashTimer = 0.0f;
    Vec2 bossUltimatePosition{};
    Element bossUltimateElement = Element::Normal;
    TowerKind selectedBuild = TowerKind::Fire;
    int selectedTowerIndex = -1;
    int selectedEnemyIndex = -1;
    GridPos selectedObstacleCell{};
    bool hasSelectedObstacleCell = false;
    GridPos hoveredCell{};
    bool hasHoveredCell = false;
    int hoveredMapIndex = -1;
    int hoveredShopSkinIndex = -1;
    int activeSettingsSlider = -1;
    int codexTab = 0;
    float shopPreviewTimer = 0.0f;
    float messageTimer = 0.0f;
    char message[96] = "BUILD MONSTERS AND HOLD THE PATH";
    float missionCompleteTimer = 0.0f;
    bool waveCompletionShown = false;
    bool isEndlessMode = false;
    bool showEndlessResumePopup = false;
    bool showWaveExitPopup = false;
    bool endlessSaveFailed = false;
    bool pendingEndlessResume = false;
    bool pendingEndlessStartNew = false;
    int pendingEndlessActionDelayFrames = 0;
    std::mt19937 rng;
    int towersBuilt = 0;
    int bossesDefeated = 0;
    int enemiesDefeated = 0;
    int wavesCleared = 0;
    int scoreBase = 0;
    int scoreMoneyBonus = 0;
    int scoreLifeBonus = 0;
    int scoreBossBonus = 0;
    int scoreTowerPenalty = 0;
    int finalScore = 0;
    char finalRank = 'D';
    int shopCoinsEarned = 0;

    // Application lifecycle and per-frame pipeline.
    void shutdown();

    /// Poll SDL/ImGui events and dispatch keyboard/mouse input to current screen.
    void handleEvents();

    /// Route one key press through menu, overlay, gameplay, and debug shortcuts.
    void handleKeyDown(SDL_Keycode key);

    /// Route one mouse click through UI buttons, selection, obstacle, and build logic.
    void handleMouseDown(int x, int y, Uint8 button);

    /// Advance gameplay timers, waves, enemies, towers, projectiles, effects, and saves.
    void update(float dt);

    /// Draw the current screen in stable pass order and submit ImGui overlays.
    void render();

    /// Reapply SDL logical presentation after window/fullscreen changes.
    void applyLogicalPresentation();

    /// Keep the OS window title synchronized with menu/game/endless/codex state.
    void updateWindowTitle();

    // Screen-state transitions and menu actions.
    void startNewGame();
    void startTutorialGame();
    void returnToMenu();
    void openShop();
    void closeShop();
    void enterEndScreen(bool didWin);
    void calculateFinalScore();
    void resetRunState();
    void clearRuntimeWorld();
    void resetInteractionState();
    void resetScoreState();
    void beginPreparedRun(const char* openingMessage);
    void pauseGame();
    void resumeGame();
    void openHelp(ScreenState returnState);
    void closeHelp();
    void openCodex(ScreenState returnState);
    void closeCodex();
    void openSettings(ScreenState returnState);
    void closeSettings();
    void toggleFullscreen();
    void chooseDifficulty(Difficulty difficulty);
    void chooseMap(MapId id);

    // World selection and build interaction helpers.
    bool canBuildAt(GridPos cell) const;
    int towerAt(GridPos cell) const;
    int enemyAt(int x, int y) const;
    void buildTower(GridPos cell);
    bool activateAgateRush(GridPos cell);
    bool tryClearObstacle(GridPos cell);
    void tryCaptureSelectedEnemy();
    void tryEvolveSelectedTower();
    void startEndlessMode();
    void resumeEndlessFromSave();
    [[nodiscard]] bool saveEndlessData();
    bool trySaveAndExit();
    bool hasEndlessSave();
    void deleteSaveFile();
    void queueEndlessResume();
    void queueEndlessStartNew();
    void processDeferredEndlessActions();
    void sellSelectedTower();
    int sellValueForTower(const MonsterTower& tower) const;
    void setMessage(const char* text);

    // Shop economy and skin state.
    void purchaseOrToggleSkin(ShopSkinId id);
    int shopCoinRewardForWave(int waveNumber) const;

    // Combat update helpers and damage/effect resolution.
    void removeInactiveEnemies();
    void applyMapEffectsToEnemies();
    Enemy* findEnemyById(int enemyId);
    const Enemy* findBossEnemy() const;
    void spawnProjectile(const TowerAttackEvent& attack, int sourceTowerIndex);
    void spawnEffect(Vec2 position, EffectKind kind, Element element = Element::Normal, ShopSkinId skinId = ShopSkinId::Count, int stage = 1, float intensity = 1.0f);
    bool resolveProjectileHit(const ProjectileVisual& projectile);
    void updateProjectiles(float dt);
    void updateEffects(float dt);
    void spawnLightningChain(Vec2 from, Vec2 to, float delay);
    void updateLightningChains(float dt);
    void updateTowerDeathVisuals(float dt);
    void updateBossSkills();
    void destroyTowerByBoss(int towerIndex, Vec2 bossPosition);
    void updateAgateRush(float dt);
    void updateCrystalParticles(float dt);
    void spawnCrystalBurst(Vec2 position, int count, Vec2 direction, float forwardBias);

    // Render passes. Ordering matters: map, world actors, effects, then UI.
    void drawMap();
    void drawMapFrame();
    void drawTowers();
    void drawTowerDeathVisuals();
    void drawEnemies();
    void drawProjectiles();
    void drawEffects();
    void drawAgateRush();
    void drawAgateUltimateOverlay();
    void drawBossUltimateOverlay();
    void drawMainMenu();
    void drawShopOverlay();
    void drawHud();
    void drawSelectionPanel();
    void drawBuildBar();
    void drawWavePreviewPanel();
    void drawWaveCountdown();
    void drawPauseOverlay();
    void drawSettingsOverlay();
    void drawHelpOverlay();
    void drawCodexOverlay();
    void drawTutorialPanel();
    void drawEndOverlay();

    // Texture lookup helpers. Each function may return nullptr; callers draw fallbacks.
    SDL_Texture* mapTexture(MapId id) const;
    SDL_Texture* towerTexture(TowerKind kind) const;
    SDL_Texture* shopSkinTexture(ShopSkinId id) const;
    SDL_Texture* officialCastTexture(ShopSkinId id) const;
    SDL_Texture* obstacleTexture(MapObstacle obstacle) const;
    SDL_Texture* enemyTexture(Element element) const;
    SDL_Texture* enemyWalkTexture(Element element) const;
    SDL_Texture* bossTexture(Element element) const;
    SDL_Texture* traitIconTexture(EnemyTrait trait) const;
    SDL_Texture* rankTexture(char rank) const;
    SDL_Texture* projectileTexture(Element element) const;
    SDL_Texture* effectTexture(EffectKind kind) const;
    SDL_Texture* lightningTexture(int index) const;
};
