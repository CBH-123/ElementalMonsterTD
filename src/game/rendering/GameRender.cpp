#include "Game.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "BitmapFont.h"
#include "Config.h"
#include "TypeChart.h"
#include "imgui.h"
#include "GameRenderHelpers.h"
#include "GameRenderStyle.h"
#include "GameRenderWorldHelpers.h"
#include "imgui_impl_sdl3.h"
#include "imgui_impl_sdlrenderer3.h"

/**
 * @brief Render one complete frame for the current screen state.
 *
 * Main pass order:
 * 1. Start ImGui and clear the SDL back buffer.
 * 2. Render menu-only screens directly, or render the gameplay world first.
 * 3. Clip world actors to the map rectangle so sprites and effects cannot leak
 * outside the ornate map frame.
 * 4. Draw HUD, build bar, modal overlays, and ultimate full-screen effects.
 * 5. Draw ImGui popups used by endless-mode save/resume dialogs.
 * 6. Process deferred endless actions and present the frame.
 */
void Game::render() {
    updateWindowTitle();
    renderer->clear(rgb(24, 30, 38));
    ImGui_ImplSDLRenderer3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
    // SDL's logical presentation scales all draw calls into this fixed canvas.
    // Keep ImGui in the same coordinate space as converted mouse events;
    // otherwise modal controls are drawn in logical coordinates but tested in
    // physical window coordinates after a resize or fullscreen toggle.
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2(static_cast<float>(WindowWidth), static_cast<float>(WindowHeight));
    io.DisplayFramebufferScale = ImVec2(1.0f, 1.0f);
    ImGui::NewFrame();

    if (screenState == ScreenState::Menu) {
        drawMainMenu();
    } else if (screenState == ScreenState::Shop) {
        drawMainMenu();
        drawShopOverlay();
    } else if (screenState == ScreenState::Help && helpReturnState == ScreenState::Menu) {
        drawMainMenu();
        drawHelpOverlay();
    } else if (screenState == ScreenState::Settings && settingsReturnState == ScreenState::Menu) {
        drawMainMenu();
        drawSettingsOverlay();
    } else if (screenState == ScreenState::Codex && codexReturnState == ScreenState::Menu) {
        drawMainMenu();
        drawCodexOverlay();
    } else {
        drawMap();
        const SDL_Rect mapClip{
            map.left(),
            map.top(),
            map.width() * map.tileSize(),
            map.height() * map.tileSize()
        };
        SDL_SetRenderClipRect(sdlRenderer, &mapClip);
        drawTowers();
        drawTowerDeathVisuals();
        drawEnemies();
        drawAgateRush();
        drawProjectiles();
        drawEffects();
        SDL_SetRenderClipRect(sdlRenderer, nullptr);
        drawMapFrame();
        drawHud();
        if (screenState == ScreenState::Playing || screenState == ScreenState::Paused) {
            drawSelectionPanel();
        }
        if (screenState == ScreenState::Playing) {
            drawBuildBar();
        }
        drawTutorialPanel();
        drawWavePreviewPanel();
        drawWaveCountdown();
        if (screenState == ScreenState::Ended) {
            drawEndOverlay();
        } else if (screenState == ScreenState::Paused && !(isEndlessMode && showWaveExitPopup)) {
            drawPauseOverlay();
        } else if (screenState == ScreenState::Settings) {
            drawSettingsOverlay();
        } else if (screenState == ScreenState::Help) {
            drawHelpOverlay();
        } else if (screenState == ScreenState::Codex) {
            drawCodexOverlay();
        }
    }

    if (screenState == ScreenState::Playing) {
        drawAgateUltimateOverlay();
        drawBossUltimateOverlay();
    }

    if (screenState == ScreenState::Playing && missionCompleteTimer > 0.0f) {
        const float alpha = std::min(1.0f, missionCompleteTimer / 0.5f);
        const Uint8 alphaByte = static_cast<Uint8>(255.0f * alpha);
        const SDL_Rect banner{
            WindowWidth / 2 - 360,
            WindowHeight / 2 - 126,
            720,
            252
        };

        if (uiAssets.missionCompletedBanner) {
            SDL_SetTextureAlphaMod(uiAssets.missionCompletedBanner, alphaByte);
            renderer->drawTexture(uiAssets.missionCompletedBanner, banner);
            SDL_SetTextureAlphaMod(uiAssets.missionCompletedBanner, 255);
        } else {
            renderer->fillRect(SDL_Rect{banner.x + 6, banner.y + 8, banner.w, banner.h}, SDL_Color{0, 0, 0, static_cast<Uint8>(120 * alpha)});
            renderer->fillRect(banner, SDL_Color{18, 28, 42, static_cast<Uint8>(220 * alpha)});
            renderer->drawRect(banner, SDL_Color{255, 230, 120, alphaByte});
        }

        drawCenteredOutlinedText(*renderer, WindowWidth / 2, banner.y + 104, "MISSION COMPLETED", SDL_Color{255, 230, 120, alphaByte}, 4);
    }

    // ---- Endless mode popups ----
    if (isEndlessMode && showWaveExitPopup) {
        ImGui::OpenPopup("Wave Complete");
    }

    if (showEndlessResumePopup) {
        ImGui::OpenPopup("Endless Resume");
    }

    // Wave Complete popup (during endless play)
    bool returnToMenuAfterSave = false;
    ImGui::PushStyleColor(ImGuiCol_ModalWindowDimBg, ImVec4(0.02f, 0.03f, 0.04f, 0.72f));
    ImGui::PushStyleColor(ImGuiCol_PopupBg, ImVec4(0.08f, 0.11f, 0.15f, 0.98f));
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(1.0f, 0.82f, 0.28f, 0.88f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(28, 22));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 4.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 2.0f);
    if (ImGui::BeginPopupModal("Wave Complete", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        // Keyboard fallback can clear the state before this render pass. Close
        // the already-open ImGui popup as well, otherwise it would remain
        // visible over the menu even though gameplay has moved on.
        if (!showWaveExitPopup) {
            ImGui::CloseCurrentPopup();
        } else {
            ImGui::SetWindowFontScale(1.3f);
            ImGui::TextColored(ImVec4(1.0f, 0.86f, 0.25f, 1.0f), "WAVE %d CLEARED!", waves.currentWave());
            ImGui::Separator();
            ImGui::TextColored(ImVec4(0.82f, 0.88f, 0.94f, 1.0f), "The field is calm. Continue or save your run?");
            ImGui::Spacing();

            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.16f, 0.42f, 0.26f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.22f, 0.58f, 0.34f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.12f, 0.34f, 0.22f, 1.0f));
            if (ImGui::Button("Continue", ImVec2(140, 36))) {
                missionCompleteTimer = 0.0f;
                showWaveExitPopup = false;
                screenState = ScreenState::Playing;
                ImGui::CloseCurrentPopup();
                setMessage("NEXT WAVE READY");
            }
            ImGui::PopStyleColor(3);
            ImGui::SameLine();
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.42f, 0.23f, 0.14f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.58f, 0.32f, 0.18f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.34f, 0.18f, 0.10f, 1.0f));
            if (ImGui::Button("Save & Exit", ImVec2(140, 36))) {
                saveEndlessData();
                missionCompleteTimer = 0.0f;
                showWaveExitPopup = false;
                showEndlessResumePopup = false;
                pendingEndlessResume = false;
                pendingEndlessStartNew = false;
                pendingEndlessActionDelayFrames = 0;
                ImGui::CloseCurrentPopup();
                returnToMenuAfterSave = true;
            }
            ImGui::PopStyleColor(3);
        }
        ImGui::EndPopup();
    }
    ImGui::PopStyleVar(3);
    ImGui::PopStyleColor(3);

    if (returnToMenuAfterSave) {
        isEndlessMode = false;
        screenState = ScreenState::Menu;
        audio.playMusic(AudioManager::MusicId::Menu);
        setMessage("GAME SAVED");
    }

    // Resume popup (on main menu when save exists)
    ImGui::PushStyleColor(ImGuiCol_ModalWindowDimBg, ImVec4(0.02f, 0.03f, 0.04f, 0.72f));
    ImGui::PushStyleColor(ImGuiCol_PopupBg, ImVec4(0.07f, 0.10f, 0.14f, 0.99f));
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.84f, 0.68f, 0.32f, 0.95f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(28, 22));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 4.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 2.0f);
    if (ImGui::BeginPopupModal("Endless Resume", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::SetWindowFontScale(1.3f);
        ImGui::TextColored(ImVec4(1.0f, 0.85f, 0.3f, 1.0f), "ENDLESS MODE SAVE FOUND");
        ImGui::Separator();
        ImGui::TextColored(ImVec4(0.82f, 0.88f, 0.94f, 1.0f), "Resume previous game or start fresh?");
        ImGui::Spacing();

        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.12f, 0.32f, 0.44f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.18f, 0.46f, 0.62f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.10f, 0.26f, 0.36f, 1.0f));
        if (ImGui::Button("Resume", ImVec2(140, 36))) {
            showEndlessResumePopup = false;
            ImGui::CloseCurrentPopup();
            queueEndlessResume();
        }
        ImGui::PopStyleColor(3);
        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.42f, 0.23f, 0.14f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.58f, 0.32f, 0.18f, 1.0f));
        ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.34f, 0.18f, 0.10f, 1.0f));
        if (ImGui::Button("Start New", ImVec2(140, 36))) {
            showEndlessResumePopup = false;
            deleteSaveFile();
            ImGui::CloseCurrentPopup();
            queueEndlessStartNew();
        }
        ImGui::PopStyleColor(3);
        ImGui::EndPopup();
    }
    ImGui::PopStyleVar(3);
    ImGui::PopStyleColor(3);

    ImGui::Render();
    ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), sdlRenderer);

    processDeferredEndlessActions();

    renderer->present();
}

