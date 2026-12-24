#include "Game.h"

#include "AudioSettingsSystem.h"
#include "Config.h"
#include "GameMath.h"
#include "GameUILayout.h"
#include "imgui.h"
#include "imgui_impl_sdl3.h"

using namespace game_internal;

namespace {
float sliderValueFromMouse(int x, const SDL_Rect& rect) {
    if (rect.w <= 1) {
        return 0.0f;
    }
    const float normalized = static_cast<float>(x - rect.x) / static_cast<float>(rect.w);
    return std::clamp(normalized, 0.0f, 1.0f);
}

void applySettingsSliderValue(AudioManager& audio, Config& config, int sliderIndex, float value) {
    if (sliderIndex == 0) {
        AudioSettingsSystem::setMasterVolume(audio, config, value);
    } else if (sliderIndex == 1) {
        AudioSettingsSystem::setMusicVolume(audio, config, value);
    } else if (sliderIndex == 2) {
        AudioSettingsSystem::setSoundVolume(audio, config, value);
    }
}
}

/**
 * @brief Poll SDL events and route them into high-level game actions.
 *
 * Main steps:
 * 1. Forward raw events to ImGui so overlay widgets can react first.
 * 2. Convert mouse coordinates into renderer space for consistent hit tests.
 * 3. Handle quit, keyboard, hover, and mouse-click events according to the
 *    active screen state.
 * 4. Update hover/selection helpers used by the map picker, shop preview, and
 *    in-game obstacle preview panel.
 */
void Game::handleEvents() {
    SDL_Event event{};
    while (SDL_PollEvent(&event)) {
        // The game renders through a fixed 1280x800 logical canvas. Convert
        // pointer events before both ImGui and game hit testing see them, so
        // modal buttons keep the same clickable position in windowed mode,
        // fullscreen, and letterboxed aspect ratios.
        if (event.type == SDL_EVENT_MOUSE_MOTION ||
            event.type == SDL_EVENT_MOUSE_BUTTON_DOWN ||
            event.type == SDL_EVENT_MOUSE_BUTTON_UP) {
            SDL_ConvertEventToRenderCoordinates(sdlRenderer, &event);
        }
        ImGui_ImplSDL3_ProcessEvent(&event);

        if (event.type == SDL_EVENT_QUIT) {
            running = false;
        } else if (event.type == SDL_EVENT_KEY_DOWN) {
            handleKeyDown(event.key.key);
        } else if (event.type == SDL_EVENT_MOUSE_MOTION) {
            hoveredMapIndex = -1;
            hasHoveredCell = false;

            if (screenState == ScreenState::Menu && !showEndlessResumePopup) {
                const int mouseX = static_cast<int>(event.motion.x);
                const int mouseY = static_cast<int>(event.motion.y);
                for (int i = 0; i < 3; ++i) {
                    if (pointInRect(mouseX, mouseY, mapButtonRect(i))) {
                        hoveredMapIndex = i;
                        break;
                    }
                }
            } else if (screenState == ScreenState::Shop) {
                int nextHoveredSkin = -1;
                const int mouseX = static_cast<int>(event.motion.x);
                const int mouseY = static_cast<int>(event.motion.y);
                for (int i = 4; i < static_cast<int>(kShopSkinCount); ++i) {
                    if (pointInRect(mouseX, mouseY, shopCardRect(i))) {
                        nextHoveredSkin = i;
                        break;
                    }
                }
                if (nextHoveredSkin != hoveredShopSkinIndex) {
                    hoveredShopSkinIndex = nextHoveredSkin;
                    shopPreviewTimer = 0.0f;
                }
            } else if (screenState == ScreenState::Playing) {
                hasHoveredCell = map.screenToCell(
                    static_cast<int>(event.motion.x),
                    static_cast<int>(event.motion.y),
                    hoveredCell
                );
                if (hasHoveredCell && selectedTowerIndex < 0 && selectedEnemyIndex < 0) {
                    if (map.hasObstacle(hoveredCell)) {
                        selectedObstacleCell = hoveredCell;
                        hasSelectedObstacleCell = true;
                    } else {
                        hasSelectedObstacleCell = false;
                    }
                }
            } else if (screenState == ScreenState::Settings && (event.motion.state & SDL_BUTTON_LMASK) != 0) {
                const int mouseX = static_cast<int>(event.motion.x);
                Config& config = Config::instance();
                if (activeSettingsSlider >= 0) {
                    const SDL_Rect trackRect = settingsSliderTrackRect(activeSettingsSlider);
                    applySettingsSliderValue(
                        audio,
                        config,
                        activeSettingsSlider,
                        sliderValueFromMouse(mouseX, trackRect)
                    );
                }
            }
        } else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
            handleMouseDown(
                static_cast<int>(event.button.x),
                static_cast<int>(event.button.y),
                event.button.button
            );
        } else if (event.type == SDL_EVENT_MOUSE_BUTTON_UP) {
            if (event.button.button == SDL_BUTTON_LEFT) {
                activeSettingsSlider = -1;
            }
        }
    }
}

/**
 * @brief Handle one keyboard press for menus, overlays, and active gameplay.
 *
 * @param key SDL key code from the current key-down event.
 *
 * Main steps:
 * 1. Ignore most keys when ImGui currently owns keyboard focus.
 * 2. Process global shortcuts such as mute.
 * 3. Dispatch the key according to the active screen state.
 * 4. In gameplay, translate build/combat shortcuts into tower, wave, capture,
 *    and pause actions.
 */
void Game::handleKeyDown(SDL_Keycode key) {
    if (ImGui::GetIO().WantCaptureKeyboard && key != SDLK_ESCAPE) {
        return;
    }
    if (key == SDLK_M) {
        AudioSettingsSystem::toggleMasterMute(audio, Config::instance());
        setMessage(audio.isMuted() ? "AUDIO MUTED" : "AUDIO ON");
        return;
    }

    if (screenState == ScreenState::Menu) {
        if (key == SDLK_RETURN || key == SDLK_KP_ENTER) {
            startNewGame();
        } else if (key == SDLK_T) {
            startTutorialGame();
        } else if (key == SDLK_G) {
            openCodex(ScreenState::Menu);
        } else if (key == SDLK_O) {
            openShop();
        } else if (key == SDLK_H) {
            openHelp(ScreenState::Menu);
        } else if (key == SDLK_S) {
            openSettings(ScreenState::Menu);
        } else if (key >= SDLK_1 && key <= SDLK_3) {
            chooseDifficulty(difficultyFromIndex(static_cast<int>(key - SDLK_1)));
        } else if (key >= SDLK_4 && key <= SDLK_6) {
            chooseMap(mapFromIndex(static_cast<int>(key - SDLK_4)));
        } else if (key == SDLK_ESCAPE) {
            running = false;
        }
        return;
    }

    if (screenState == ScreenState::Codex) {
        if (key == SDLK_ESCAPE || key == SDLK_G) {
            closeCodex();
        } else if (key >= SDLK_1 && key <= SDLK_3) {
            codexTab = static_cast<int>(key - SDLK_1);
        }
        return;
    }

    if (screenState == ScreenState::Shop) {
        if (key == SDLK_ESCAPE || key == SDLK_O) {
            closeShop();
        }
        return;
    }

    if (screenState == ScreenState::Settings) {
        if (key == SDLK_ESCAPE || key == SDLK_S) {
            closeSettings();
        } else if (key == SDLK_M) {
            AudioSettingsSystem::toggleMasterMute(audio, Config::instance());
            setMessage(audio.isMuted() ? "AUDIO MUTED" : "AUDIO ON");
        } else if (key == SDLK_F) {
            toggleFullscreen();
        }
        return;
    }

    if (screenState == ScreenState::Help) {
        if (key == SDLK_ESCAPE || key == SDLK_H) {
            closeHelp();
        }
        return;
    }

    if (screenState == ScreenState::Ended) {
        if (key == SDLK_R) {
            startNewGame();
        } else if (key == SDLK_ESCAPE) {
            returnToMenu();
        }
        return;
    }

    if (screenState == ScreenState::Paused) {
        if (isEndlessMode && showWaveExitPopup) {
            // The wave-complete dialog intentionally pauses simulation. Keep a
            // keyboard escape hatch as well, so an unexpected platform-level
            // mouse issue cannot leave the game locked on the confirmation.
            if (key == SDLK_RETURN || key == SDLK_KP_ENTER || key == SDLK_C) {
                missionCompleteTimer = 0.0f;
                showWaveExitPopup = false;
                screenState = ScreenState::Playing;
                setMessage("NEXT WAVE READY");
            } else if (key == SDLK_X) {
                saveEndlessData();
                missionCompleteTimer = 0.0f;
                showWaveExitPopup = false;
                returnToMenu();
                setMessage("GAME SAVED");
            }
            return;
        }

        if (key == SDLK_ESCAPE || key == SDLK_P) {
            resumeGame();
        } else if (key == SDLK_R) {
            startNewGame();
        } else if (key == SDLK_M) {
            returnToMenu();
        } else if (key == SDLK_H) {
            openHelp(ScreenState::Paused);
        } else if (key == SDLK_G) {
            openCodex(ScreenState::Paused);
        } else if (key == SDLK_S) {
            openSettings(ScreenState::Paused);
        }
        return;
    }

    if (key == SDLK_G) {
        openCodex(ScreenState::Playing);
        return;
    }

    if (key == SDLK_S) {
        openSettings(ScreenState::Playing);
        return;
    }

    if (key == SDLK_ESCAPE || key == SDLK_P) {
        pauseGame();
        return;
    }

    if (key >= SDLK_1 && key <= SDLK_5) {
        selectedBuild = towerKindFromSlot(static_cast<int>(key - SDLK_0));
        selectedTowerIndex = -1;
        selectedEnemyIndex = -1;
        hasSelectedObstacleCell = false;
        setMessage(towerInfo(selectedBuild).name);
    } else if (key == SDLK_C) {
        tryCaptureSelectedEnemy();
    } else if (key == SDLK_E) {
        tryEvolveSelectedTower();
    } else if (key == SDLK_X) {
        sellSelectedTower();
    } else if (key == SDLK_N) {
        if (waves.startNextWave()) {
            audio.playSound(AudioManager::SoundId::GameStart);
            setMessage(waves.currentWaveIsBoss() ? "BOSS WAVE" : "WAVE STARTED");
        } else {
            audio.playSound(AudioManager::SoundId::InvalidAction);
            setMessage("WAVE ALREADY ACTIVE");
        }
    }
}

/**
 * @brief Handle one mouse click for menu buttons, overlays, and map actions.
 *
 * @param x Mouse x coordinate in renderer space.
 * @param y Mouse y coordinate in renderer space.
 * @param button SDL mouse button identifier.
 *
 * Main steps:
 * 1. Ignore clicks when ImGui is capturing the mouse.
 * 2. Resolve button presses on the current menu or overlay.
 * 3. In gameplay, convert the click to map cell selection, tower placement,
 *    obstacle clearing, or enemy/tower selection.
 */
void Game::handleMouseDown(int x, int y, Uint8 button) {
    if (ImGui::GetIO().WantCaptureMouse) {
        return;
    }
    if (screenState == ScreenState::Menu) {
        if (button != SDL_BUTTON_LEFT) {
            return;
        }

        for (int i = 0; i < 3; ++i) {
            if (pointInRect(x, y, difficultyButtonRect(i))) {
                audio.playSound(AudioManager::SoundId::UiClick);
                chooseDifficulty(difficultyFromIndex(i));
                return;
            }
        }

        for (int i = 0; i < 3; ++i) {
            if (pointInRect(x, y, mapButtonRect(i))) {
                audio.playSound(AudioManager::SoundId::UiClick);
                chooseMap(mapFromIndex(i));
                return;
            }
        }

        if (pointInRect(x, y, startButtonRect())) {
            audio.playSound(AudioManager::SoundId::UiClick);
            startNewGame();
        } else if (pointInRect(x, y, endlessButtonRect())) {
            audio.playSound(AudioManager::SoundId::UiClick);
            if (hasEndlessSave()) {
                hoveredMapIndex = -1;
                showEndlessResumePopup = true;
            } else {
                startNewGame();
                startEndlessMode();
            }
        } else if (pointInRect(x, y, menuHelpButtonRect())) {
            audio.playSound(AudioManager::SoundId::UiClick);
            openHelp(ScreenState::Menu);
        } else if (pointInRect(x, y, menuCodexButtonRect())) {
            audio.playSound(AudioManager::SoundId::UiClick);
            openCodex(ScreenState::Menu);
        } else if (pointInRect(x, y, menuTutorialButtonRect())) {
            audio.playSound(AudioManager::SoundId::UiClick);
            startTutorialGame();
        } else if (pointInRect(x, y, menuShopButtonRect())) {
            audio.playSound(AudioManager::SoundId::UiClick);
            openShop();
        } else if (pointInRect(x, y, menuSettingsButtonRect())) {
            audio.playSound(AudioManager::SoundId::UiClick);
            openSettings(ScreenState::Menu);
        } else if (pointInRect(x, y, quitButtonRect())) {
            audio.playSound(AudioManager::SoundId::UiClick);
            running = false;
        }
        return;
    }

    if (screenState == ScreenState::Codex) {
        if (button != SDL_BUTTON_LEFT) {
            return;
        }
        for (int i = 0; i < 3; ++i) {
            if (pointInRect(x, y, codexTabButtonRect(i))) {
                audio.playSound(AudioManager::SoundId::UiClick);
                codexTab = i;
                return;
            }
        }
        if (pointInRect(x, y, codexBackButtonRect())) {
            audio.playSound(AudioManager::SoundId::UiClick);
            closeCodex();
        }
        return;
    }

    if (screenState == ScreenState::Shop) {
        if (button != SDL_BUTTON_LEFT) {
            return;
        }

        if (pointInRect(x, y, shopBackButtonRect())) {
            audio.playSound(AudioManager::SoundId::UiClick);
            closeShop();
            return;
        }

        for (int i = 0; i < static_cast<int>(kShopSkinCount); ++i) {
            if (pointInRect(x, y, shopActionButtonRect(i))) {
                purchaseOrToggleSkin(static_cast<ShopSkinId>(i));
                return;
            }
        }
        return;
    }

    if (screenState == ScreenState::Help) {
        if (button == SDL_BUTTON_LEFT && pointInRect(x, y, helpBackButtonRect())) {
            audio.playSound(AudioManager::SoundId::UiClick);
            closeHelp();
        }
        return;
    }

    if (screenState == ScreenState::Settings) {
        if (button != SDL_BUTTON_LEFT) {
            return;
        }

        Config& config = Config::instance();
        if (pointInRect(x, y, settingsSliderIconRect(0))) {
            AudioSettingsSystem::toggleMasterMute(audio, config);
            setMessage(audio.isMuted() ? "AUDIO MUTED" : "AUDIO ON");
        } else if (pointInRect(x, y, settingsSliderIconRect(1))) {
            AudioSettingsSystem::toggleMusicVolume(audio, config);
            setMessage(audio.musicVolume() <= 0.001f ? "MUSIC OFF" : "MUSIC ON");
        } else if (pointInRect(x, y, settingsSliderIconRect(2))) {
            AudioSettingsSystem::toggleSoundVolume(audio, config);
            setMessage(audio.soundVolume() <= 0.001f ? "SFX OFF" : "SFX ON");
        } else if (pointInRect(x, y, settingsSliderTrackRect(0))) {
            activeSettingsSlider = 0;
            applySettingsSliderValue(audio, config, activeSettingsSlider, sliderValueFromMouse(x, settingsSliderTrackRect(0)));
        } else if (pointInRect(x, y, settingsSliderTrackRect(1))) {
            activeSettingsSlider = 1;
            applySettingsSliderValue(audio, config, activeSettingsSlider, sliderValueFromMouse(x, settingsSliderTrackRect(1)));
        } else if (pointInRect(x, y, settingsSliderTrackRect(2))) {
            activeSettingsSlider = 2;
            applySettingsSliderValue(audio, config, activeSettingsSlider, sliderValueFromMouse(x, settingsSliderTrackRect(2)));
        } else if (pointInRect(x, y, settingsButtonRect(0))) {
            audio.playSound(AudioManager::SoundId::UiClick);
            toggleFullscreen();  // toggleFullscreen also persists the setting.
        } else if (pointInRect(x, y, settingsButtonRect(1))) {
            audio.playSound(AudioManager::SoundId::UiClick);
            closeSettings();
        }
        return;
    }
    if (screenState == ScreenState::Ended) {
        return;
    }

    if (screenState == ScreenState::Paused) {
        if (isEndlessMode && showWaveExitPopup) {
            return;
        }

        if (button != SDL_BUTTON_LEFT) {
            return;
        }

        if (pointInRect(x, y, pauseButtonRect(0))) {
            audio.playSound(AudioManager::SoundId::UiClick);
            resumeGame();
        } else if (pointInRect(x, y, pauseButtonRect(1))) {
            audio.playSound(AudioManager::SoundId::UiClick);
            startNewGame();
        } else if (pointInRect(x, y, pauseButtonRect(2))) {
            audio.playSound(AudioManager::SoundId::UiClick);
            openHelp(ScreenState::Paused);
        } else if (pointInRect(x, y, pauseButtonRect(3))) {
            audio.playSound(AudioManager::SoundId::UiClick);
            openSettings(ScreenState::Paused);
        } else if (pointInRect(x, y, pauseButtonRect(4))) {
            audio.playSound(AudioManager::SoundId::UiClick);
            returnToMenu();
        }
        return;
    }

    if (button == SDL_BUTTON_RIGHT) {
        selectedTowerIndex = -1;
        selectedEnemyIndex = -1;
        hasSelectedObstacleCell = false;
        return;
    }

    if (button != SDL_BUTTON_LEFT) {
        return;
    }

    for (int slot = 1; slot <= 5; ++slot) {
        if (pointInRect(x, y, buildCardRect(slot))) {
            selectedBuild = towerKindFromSlot(slot);
            selectedTowerIndex = -1;
            selectedEnemyIndex = -1;
            hasSelectedObstacleCell = false;
            audio.playSound(AudioManager::SoundId::UiClick);
            setMessage(towerInfo(selectedBuild).name);
            return;
        }
    }

    if (selectedTowerIndex >= 0 && selectedTowerIndex < static_cast<int>(towers.size()) && towers[selectedTowerIndex]) {
        if (pointInRect(x, y, commandActionButtonRect(0))) {
            tryEvolveSelectedTower();
            return;
        }
        if (pointInRect(x, y, commandActionButtonRect(1))) {
            sellSelectedTower();
            return;
        }
    } else if (selectedEnemyIndex >= 0 && selectedEnemyIndex < static_cast<int>(enemies.size())) {
        if (pointInRect(x, y, commandActionButtonRect(0))) {
            tryCaptureSelectedEnemy();
            return;
        }
    } else if (hasSelectedObstacleCell && map.hasObstacle(selectedObstacleCell)) {
        if (pointInRect(x, y, commandActionButtonRect(0))) {
            tryClearObstacle(selectedObstacleCell);
            return;
        }
    }

    const int enemyIndex = enemyAt(x, y);
    if (enemyIndex >= 0) {
        selectedEnemyIndex = enemyIndex;
        selectedTowerIndex = -1;
        hasSelectedObstacleCell = false;
        setMessage(enemies[enemyIndex].isCapturable() ? "PRESS C TO CAPTURE" : "WEAKEN IT FIRST");
        return;
    }

    GridPos cell{};
    if (!map.screenToCell(x, y, cell)) {
        return;
    }

    if (selectedBuild == TowerKind::Agate) {
        buildTower(cell);
        return;
    }

    const int existingTower = towerAt(cell);
    if (existingTower >= 0) {
        selectedTowerIndex = existingTower;
        selectedEnemyIndex = -1;
        hasSelectedObstacleCell = false;
        if (towers[existingTower] && towers[existingTower]->isMaxLevel()) {
            setMessage("MAX LEVEL");
        } else {
            setMessage("PRESS E TO UPGRADE");
        }
        return;
    }

    if (map.hasObstacle(cell)) {
        selectedTowerIndex = -1;
        selectedEnemyIndex = -1;
        selectedObstacleCell = cell;
        hasSelectedObstacleCell = true;
        tryClearObstacle(cell);
        return;
    }

    buildTower(cell);
}
