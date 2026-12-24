#include "SceneManager.h"

void SceneManager::setCurrent(ScreenState state) {
    currentState = state;
}

void SceneManager::resetOverlayReturns(ScreenState state) {
    helpReturnState = state;
    settingsReturnState = state;
    codexReturnState = state;
}

void SceneManager::openHelp(ScreenState returnState) {
    helpReturnState = returnState;
    currentState = ScreenState::Help;
}

void SceneManager::closeHelp() {
    currentState = helpReturnState;
}

void SceneManager::openSettings(ScreenState returnState) {
    settingsReturnState = returnState;
    currentState = ScreenState::Settings;
}

void SceneManager::closeSettings() {
    currentState = settingsReturnState;
}

void SceneManager::openCodex(ScreenState returnState) {
    codexReturnState = returnState;
    currentState = ScreenState::Codex;
}

void SceneManager::closeCodex() {
    currentState = codexReturnState;
}
