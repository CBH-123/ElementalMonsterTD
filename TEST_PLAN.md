# Test Plan

## Scope

This document lists the core functional and system-level test cases for the
Elemental Monster tower-defense course project. It is intended to support the
project report, demonstration, and correctness grading.

## Environment

- OS: Windows
- Build system: CMake + Ninja
- Rendering/UI: SDL3 + ImGui
- Data files: JSON configuration, JSON map data, endless-mode save file

## Functional Tests

### 1. Main menu and screen navigation

- Start the program and verify that the main menu is visible.
- Switch difficulty with keyboard and mouse.
- Switch map with keyboard and mouse.
- Open and close Help, Codex, Shop, and Settings screens.
- Start a normal game from the menu.
- Start tutorial mode from the menu.
- Open endless mode from the menu.

Expected result:
- All menu buttons respond correctly.
- Screen transitions are correct and no soft lock occurs.

### 2. UI and input interaction

- Use keyboard shortcuts `1-5`, `C`, `E`, `X`, `N`, `P`, `G`, `S`, `M`.
- Use mouse selection on towers, enemies, map cells, and shop cards.
- Verify hover feedback on map selection and shop preview.

Expected result:
- Keyboard and mouse controls match the help screen and respond consistently.

### 3. Tower placement

- Try building each tower type on a valid non-path cell.
- Try building on the enemy path.
- Try building on an occupied cell.
- Try building on an obstacle cell.
- Try building without enough gold.

Expected result:
- Valid placement succeeds.
- Invalid placement is blocked with a visible message.

### 4. Tower upgrade and selling

- Select a placed tower and upgrade it from level 1 to level 2.
- Upgrade from level 2 to level 3.
- Try upgrading a max-level tower.
- Try upgrading without enough gold.
- Sell towers at different levels and verify refund values.

Expected result:
- Upgrade cost is deducted correctly.
- Level, effects, and visuals update correctly.
- Selling removes the tower and refunds the expected amount.

### 5. Combat and tower special effects

- Build Fire tower and verify splash damage at higher levels.
- Build Water tower and verify slow effect.
- Build Grass tower and verify poison effect.
- Build Electric tower and verify chain-hit effect.
- Confirm elemental multipliers through the codex matrix and in-game outcomes.

Expected result:
- Each derived tower class shows distinct behavior.
- Polymorphic special effects work correctly.

### 6. Enemy behaviors

- Observe normal enemies moving along the route.
- Verify trait differences: Fast, Tank, Regen, Dodge.
- Confirm boss enemies appear on boss waves.
- Observe boss skill activation during combat.

Expected result:
- Enemy movement, survival, escape, and boss behavior are correct.

### 7. Capture system

- Select a low-HP non-boss enemy and press capture.
- Try capturing a boss.
- Try capturing when HP is too high.
- Try capturing with no capture balls remaining.

Expected result:
- Valid captures succeed or fail through the capture system rules.
- Invalid capture attempts are blocked with a visible message.

### 8. Map rules and obstacles

- Start games on Meadow, Riverbend, and Ruins.
- Verify different route layouts and terrain cells.
- Clear at least one obstacle on each map when possible.
- Confirm terrain bonuses affect tower placement strategy.

Expected result:
- Different maps load correctly from JSON or fallback data.
- Obstacles block building until removed.
- Terrain/map effects influence gameplay.

### 9. Wave system

- Let waves start automatically.
- Start a wave early with `N`.
- Confirm boss waves occur at the expected times in normal mode.
- Verify tutorial wave count is limited.

Expected result:
- Wave spawning, preview, countdown, and boss-wave behavior are correct.

### 10. Endless mode save/load/update

- Start endless mode and clear at least one wave.
- Save endless-mode progress.
- Restart the game and resume endless mode.
- Verify wave number, money, lives, towers, and cleared obstacles are restored.
- Delete or corrupt the save file and verify the game falls back safely.

Expected result:
- Endless-mode JSON save is written, read, and validated correctly.
- Invalid save data does not crash the game.

### 11. Shop persistence

- Earn shop coins from wave completion.
- Buy an unowned skin.
- Equip and unequip owned skins.
- Restart the game and verify coins/ownership/equipment persist.

Expected result:
- Shop state is stored in config.json and restored correctly.

### 12. Audio and settings

- Toggle mute during menu and gameplay.
- Change fullscreen state.
- Restart the game and confirm settings persist.
- Verify menu music, battle music, and sound effects trigger at the right moments.

Expected result:
- Audio/settings changes apply immediately and persist through config.json.

### 13. Game end and scoring

- Lose all lives and verify defeat screen.
- Clear all normal waves and verify victory screen.
- Confirm final score and rank are displayed.

Expected result:
- End-state transitions are correct and scoring is shown.

## System Tests

### 1. Build verification

- Run `cmake --build build -j 4`.

Expected result:
- Build completes successfully without project compile errors.

### 2. Resource loading robustness

- Launch the program with all required assets present.
- Temporarily remove or rename a non-critical asset and observe fallback/error behavior.

Expected result:
- Program remains stable and reports missing resources safely where supported.

### 3. Persistence robustness

- Edit config values to boundary cases such as invalid volume or negative coins.
- Restart the game.

Expected result:
- Config values are clamped or sanitized.

## OOP Demonstration Checklist

- At least 5 classes are used.
- Inheritance hierarchy exists:
  `GameObject -> MonsterTower -> FireTower/WaterTower/GrassTower/ElectricTower`
- Encapsulation is demonstrated through class-owned state and APIs.
- Polymorphism is demonstrated through `upgrade()` and
  `applySpecialHitEffect()`.
- File read/write/update is demonstrated through `config.json`,
  `assets/data/map_config.json`, and `endless_save.json`.

## Suggested Demonstration Order

1. Show menu, map selection, difficulty selection, and UI.
2. Start a game and build multiple tower types.
3. Show upgrade, sell, capture, obstacle clearing, and codex.
4. Demonstrate boss wave behavior.
5. Demonstrate endless-mode save and resume.
6. Show shop persistence and settings persistence.
