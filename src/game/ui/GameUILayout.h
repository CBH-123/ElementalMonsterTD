#pragma once

#include <SDL3/SDL.h>

namespace game_internal {

/**
 * UI layout helpers are deliberately centralized because input hit testing and
 * rendering must use identical rectangles. When moving buttons or panels, edit
 * these helpers instead of duplicating coordinates in GameInput and render code.
 */
inline constexpr int kWindowWidth = 1280;
inline constexpr int kWindowHeight = 800;
inline constexpr int kCommandPanelX = 796;
inline constexpr int kCommandPanelY = 118;
inline constexpr int kCommandPanelW = 456;
inline constexpr int kCommandPanelH = 594;

/// Main menu start button bounds.
inline SDL_Rect startButtonRect() {
    return SDL_Rect{438, 446, 384, 72};
}

inline SDL_Rect menuHelpButtonRect() {
    return SDL_Rect{1108, 94, 140, 58};
}

inline SDL_Rect menuSettingsButtonRect() {
    return SDL_Rect{1018, 160, 230, 58};
}

inline SDL_Rect menuShopButtonRect() {
    return SDL_Rect{1070, 358, 178, 58};
}

inline SDL_Rect menuCodexButtonRect() {
    return SDL_Rect{1090, 226, 158, 56};
}

inline SDL_Rect menuTutorialButtonRect() {
    return SDL_Rect{1018, 292, 230, 56};
}

inline SDL_Rect codexTabButtonRect(int index) {
    return SDL_Rect{214 + index * 218, 150, 198, 40};
}

inline SDL_Rect codexBackButtonRect() {
    return SDL_Rect{998, 690, 184, 46};
}

inline SDL_Rect difficultyButtonRect(int index) {
    constexpr int w = 128;
    constexpr int h = 38;
    constexpr int gap = 14;
    return SDL_Rect{431 + index * (w + gap), 390, w, h};
}

inline SDL_Rect mapButtonRect(int index) {
    constexpr int w = 230;
    constexpr int h = 60;
    constexpr int gap = 18;
    constexpr int startX = 278;
    return SDL_Rect{startX + index * (w + gap), 724, w, h};
}

inline SDL_Rect quitButtonRect() {
    return SDL_Rect{438, 618, 384, 72};
}

inline SDL_Rect endlessButtonRect() {
    return SDL_Rect{438, 532, 384, 72};
}

inline SDL_Rect pauseButtonRect(int index) {
    return SDL_Rect{510, 304 + index * 48, 260, 36};
}

inline SDL_Rect helpBackButtonRect() {
    return SDL_Rect{510, 676, 260, 42};
}

inline SDL_Rect settingsButtonRect(int index) {
    return index == 0
        ? SDL_Rect{510, 472, 260, 44}
        : SDL_Rect{510, 526, 260, 44};
}

/// Full clickable row for one settings volume slider.
inline SDL_Rect settingsSliderRect(int index) {
    return SDL_Rect{360, 248 + index * 70, 560, 40};
}

inline SDL_Rect settingsSliderIconRect(int index) {
    const SDL_Rect slider = settingsSliderRect(index);
    return SDL_Rect{slider.x + 10, slider.y + 4, 32, 32};
}

inline SDL_Rect settingsSliderTrackRect(int index) {
    const SDL_Rect slider = settingsSliderRect(index);
    return SDL_Rect{slider.x + 170, slider.y + 11, 300, 18};
}

inline SDL_Rect settingsSliderValueRect(int index) {
    const SDL_Rect slider = settingsSliderRect(index);
    return SDL_Rect{slider.x + 480, slider.y + 6, 70, 28};
}

inline SDL_Rect shopCardRect(int index) {
    const int col = index % 4;
    const int row = index / 4;
    constexpr int cardW = 260;
    constexpr int cardH = 184;
    constexpr int gapX = 14;
    constexpr int gapY = 18;
    constexpr int startX = 99;
    constexpr int startY = 246;
    return SDL_Rect{startX + col * (cardW + gapX), startY + row * (cardH + gapY), cardW, cardH};
}

inline SDL_Rect shopActionButtonRect(int index) {
    const SDL_Rect card = shopCardRect(index);
    return SDL_Rect{card.x + 52, card.y + 140, card.w - 104, 34};
}

inline SDL_Rect shopBackButtonRect() {
    return SDL_Rect{1004, 666, 160, 48};
}

/// Bottom build-card bounds; slots are numbered 1 through 5.
inline SDL_Rect buildCardRect(int slot) {
    const int w = 140;
    const int h = 66;
    const int gap = 6;
    return SDL_Rect{44 + (slot - 1) * (w + gap), 724, w, h};
}

/// Right-side command panel used for tower/enemy/obstacle details.
inline SDL_Rect commandPanelRect() {
    return SDL_Rect{kCommandPanelX, kCommandPanelY, kCommandPanelW, kCommandPanelH};
}

inline SDL_Rect commandActionButtonRect(int index) {
    if (index == 0) {
        return SDL_Rect{kCommandPanelX + 28, kCommandPanelY + 404, kCommandPanelW - 56, 40};
    }
    return SDL_Rect{kCommandPanelX + 28, kCommandPanelY + 454, kCommandPanelW - 56, 40};
}

} // namespace game_internal
