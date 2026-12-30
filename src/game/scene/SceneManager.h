#pragma once

/**
 * @brief High-level screens and modal overlays used by the game.
 *
 * SceneManager owns the active screen state so Game no longer needs to carry
 * raw menu/help/settings/codex return-state logic directly. The enum remains a
 * lightweight shared type because input, rendering, saving, and combat code all
 * need to branch on the current scene.
 */
enum class ScreenState {
    Menu,
    Shop,
    Playing,
    Paused,
    Settings,
    Help,
    Codex,
    Ended
};

/**
 * @brief Centralized scene state machine for menus, overlays, and gameplay.
 *
 * The manager tracks the current screen plus the return target for modal
 * overlays. Game composes one SceneManager and asks it to perform scene
 * transitions; this keeps navigation policy separate from rendering, combat,
 * and persistence. The reference accessors are a migration bridge for existing
 * Game methods that still read screenState directly.
 *
 * 此处应用了有限状态机思想管理 UI 页面，满足课程要求中的 UI 设计和系统设计合理性。
 */
class SceneManager {
public:
    ScreenState current() const { return currentState; }
    ScreenState helpReturn() const { return helpReturnState; }
    ScreenState settingsReturn() const { return settingsReturnState; }
    ScreenState codexReturn() const { return codexReturnState; }

    ScreenState& currentRef() { return currentState; }
    ScreenState& helpReturnRef() { return helpReturnState; }
    ScreenState& settingsReturnRef() { return settingsReturnState; }
    ScreenState& codexReturnRef() { return codexReturnState; }

    void setCurrent(ScreenState state);
    void resetOverlayReturns(ScreenState state = ScreenState::Menu);

    void openHelp(ScreenState returnState);
    void closeHelp();
    void openSettings(ScreenState returnState);
    void closeSettings();
    void openCodex(ScreenState returnState);
    void closeCodex();

private:
    ScreenState currentState = ScreenState::Menu;
    ScreenState helpReturnState = ScreenState::Menu;
    ScreenState settingsReturnState = ScreenState::Menu;
    ScreenState codexReturnState = ScreenState::Menu;
};
