# Codex Handoff Notes

## User Preference
- After important work or analysis, keep this handoff file updated so the user can copy it to another computer's Codex session.
- Write concise, actionable context in Chinese unless the code or file names require English.
- Include the current goal, relevant decisions, modified files, verification commands, and known follow-ups.
- This is a C++ coursework project. Keep project code changes in C++ plus data/assets only; avoid adding other-language scripts or source files to the project.

## Current Project
- Workspace: `E:\MyGame\ElementalMonsterTD\ElementalMonsterTD`
- Project type: C++ / SDL3 / ImGui tower defense game, using EnTT as a dependency but the current gameplay code mainly stores towers as `std::unique_ptr<MonsterTower>`.
- The user is preparing this as a C++ coursework project and wants UI/visual polish suggestions inspired by `E:\MyGame\MonsterWar`.

## Recent Completed Fixes
- Endless resume crash hardening:
  - Resume/start-new actions from the ImGui modal are deferred until after popup closure.
  - Saved tower reconstruction validates JSON fields, tower type, map cell, path cell, texture availability, factory result, and core tower stats.
- UI state bleed:
  - `MISSION COMPLETED` only renders while `ScreenState::Playing`.
  - `Save & Exit` clears `missionCompleteTimer`.
- Endless wave-confirm pause:
  - When an Endless wave is cleared, the game enters paused state and waits for `Continue` or `Save & Exit`.
  - Normal pause controls are blocked while the wave-complete modal is active.
- Historical balance tweak, now superseded:
  - the former persistent `AgateTower` range was raised from `48.0f` to `72.0f`
  - Agate has since been replaced by the one-use road ultimate documented at the end of this file

## Verification Already Run
- `cmake --build build` passed after the gameplay fixes.
- `cmake --build build` passed again after the UI upgrade.
- `cmake --build build` passed after the main-menu button/banner refresh.
- `cmake --build build` passed after the map diversity/data-driven terrain update.
- `cmake --build build` passed after the removable map obstacle update.

## MonsterWar Reference Notes
- `MonsterWar` reference inspection completed:
  - Path inspected: `E:\MyGame\MonsterWar\MonsterWar-main\MonsterWar-main`
  - Notable reference points: `assets/textures/UI/title.png`, `frame.png`, `weapon_icon.png`, portrait assets, `assets/data/ui_config.json`, `src/game/ui/units_portrait_ui.cpp`, `src/engine/ui/*`.
  - MonsterWar UI strengths: sprite-based title, portrait/frame/icon composition, bottom sliding portrait panel, hover/click UI sounds, data-driven UI config, simple UI element hierarchy.

## New Design Direction
- User is interested in changing the game toward a Pokemon-like style.
- Recommended framing: original elemental monster style inspired by creature-collection games, not direct Pokemon IP/assets.
- Current tower kinds already map well to creature archetypes: Fire, Water, Grass, Electric, Agate.
- Existing mechanics that support this direction: capture balls, tower evolution levels, elemental enemies, TypeChart, monster/tower sprites, UI panels.
- User rejected the generated creature sprites and asked to continue with UI improvements instead. Rejected creature sprites under `C:\Users\Rain\.codex\generated_images\019e86bc-6862-7cf1-9576-d198df935e78` were not copied into or referenced by the game.

## UI Upgrade Implemented
- Removed the old right-side ImGui build list and replaced it with a custom bottom `MONSTER DECK` card bar drawn with SDL primitives and existing tower textures.
- Added mouse selection for bottom tower cards via `buildCardRect(slot)`; keyboard `1-5` selection remains.
- Updated HUD resource badges to look more polished with shadows, inner borders, icon circles, and stronger panel styling.
- Moved the wave preview panel slightly upward to avoid clashing with the new bottom build bar.
- Restyled the Endless `Wave Complete` modal with darker panel colors, gold border, dimmed backdrop, and colored action buttons.
- Main files touched for UI: `src/Game.cpp`, `src/Game.h`.

## Main Menu Button/Banner Refresh
- User asked for `MISSION COMPLETED` and `ENDLESS MODE` to match the Start/Quit style, with an infinity element, and for Start/Quit distortion to be fixed.
- Generated and copied project-bound UI assets:
  - `assets/images/ui/button_endless.png`: new Endless button with infinity ornament.
  - `assets/images/ui/mission_completed_banner.png`: new mission-completed banner base.
  - `assets/images/ui/button_menu_large.png`: new blank large menu-button base used for both Start and Quit, with game-rendered text.
  - Source generated images remain in `C:\Users\Rain\.codex\generated_images\019e86bc-6862-7cf1-9576-d198df935e78`.
- Code changes:
  - `src/Game.cpp`: Start/Quit now use `drawTextureFitted` plus BitmapFont text, avoiding stretched embedded text.
  - `src/Game.cpp`: Endless button now draws `button_endless.png` and overlays `ENDLESS MODE` / save-status text in code.
  - `src/Game.cpp`: `MISSION COMPLETED` now renders as an SDL texture banner only while `ScreenState::Playing`; it no longer uses an ImGui white popup.
  - `src/Game.cpp`: map buttons and bottom hint text were moved lower to fit the refreshed main-menu button stack.
  - `src/Game.h`: `btnEndless` indentation cleaned up; `missionCompletedBanner` remains in the UI asset table.
- Auxiliary crop-test files `assets/images/ui/button_start_menu.png` and `assets/images/ui/button_quit_menu.png` exist but are not referenced by the game.

## Map Diversity Design Notes
- User asked for ideas to make maps more varied and playable, referencing `MonsterWar`.
- MonsterWar reference:
  - Uses JSON level data in `assets/data/level_config.json`, including `map_path`, `prep_time`, and per-wave enemy composition.
  - Uses Tiled `.tmj` maps and data/config separation. This is a good model for making ElementalMonsterTD maps data-driven.
- Implemented map diversity pass:
  - Added `assets/data/map_config.json`, MonsterWar-style data separation for `Meadow`, `Riverbend`, and `Ruins`.
  - `src/Map.cpp` now loads map names, route cells, rules, feature lines, difficulty labels, element modifiers, and terrain cells from JSON, with built-in fallback layouts if the file is missing or malformed.
  - Added `MapTerrain` in `src/Map.h`: `Plain`, `Grove`, `Channel`, `Crystal`, `Ember`, `Cracked`.
  - Terrain affects towers at build time: Grove boosts Grass, Channel boosts Water/Agate, Crystal boosts Electric, Ember boosts Fire, Cracked gives a small all-tower bonus.
  - `src/Game.cpp` now passes tower grid cells into map multiplier functions when building and when reconstructing Endless save towers.
  - Battle map now draws special terrain cells with colored overlays and short labels.
  - Main menu map buttons were upgraded into map cards with preview thumbnail, map name, difficulty label, and feature line.
- Good next map-playability extensions:
  - Add multiple routes per map and let `WaveManager` choose/split lanes.
  - Add a pre-wave tactical action, such as activating bridge/shrine/trap before the next wave.
  - Add per-map challenge goals and score bonuses.

## Removable Map Obstacles
- User wanted Baowei Luobo-style obstacles: rocks/trees/etc. block tower placement until the player spends coins to remove them.
- Implemented:
  - `assets/data/map_config.json` now includes `obstacles` entries for each map, with `type`, `cell`, and `cost`.
  - `src/Map.h` / `src/Map.cpp` added `MapObstacle`: `None`, `Rock`, `Tree`, `Crystal`, `Rubble`.
  - `Map` now tracks active obstacle cells, removal costs, and cleared obstacle cells for saving.
  - `Game::canBuildAt` rejects obstacle cells.
  - Left-clicking an obstacle in play attempts to clear it; enough gold removes it, not enough gold shows a message.
  - `Game::buildTower` now reports `CLEAR <OBSTACLE> FIRST` if called on an obstacle.
  - Battle map draws obstacles with simple SDL primitives, type labels, and clear costs.
  - Hovering an obstacle shows `ROCK: CLEAR 45 GOLD` style text.
  - Endless saves now include `cleared_obstacles`, restored before saved towers are rebuilt so towers placed on cleared cells remain valid.

## Latest User Feedback: Battle UI Looks Ugly
- User shared a gameplay screenshot and said the battle interface looks ugly and lacks UI design.
- Current diagnosis:
  - The current in-game UI is mostly functional/debug-style: top resource bar, map status text, terrain/obstacle labels, bottom monster deck, and right tower detail panel are all visible at once.
  - Too much white pixel text is drawn directly over the map, making the art noisy.
  - The map image is colorful, but UI panels use flat dark rectangles and mixed borders, so the screen does not feel like one designed style.
  - The right-side panel is almost empty while the tower detail box floats alone, which wastes space.
  - Tower cards are cramped and use small text/overlays, causing readability and polish issues.
- Suggested next redesign direction:
  - Convert battle UI into a cleaner "creature tower command screen": top compact status ribbon, left/map-focused play area, right fixed tower info/action panel, bottom creature-card deck.
  - Move terrain/obstacle details into hover tooltip or selected-cell panel instead of permanent labels over the map.
  - Use fewer but stronger visual layers: consistent dark-blue panel base, gold elemental accents, large readable tower cards, icon-first stats.
  - Keep gameplay code intact and mainly replace drawing/layout logic in `src/Game.cpp`.

## Battle UI Redesign Implemented
- User approved starting the battle UI redesign.
- Main goal: make the play screen feel like a designed creature-tower command screen instead of a debug overlay.
- Files changed:
  - `src/Game.cpp`
  - `src/Game.h`
- Implemented changes:
  - Replaced the old ImGui floating tower/enemy detail popup with a custom SDL-drawn right-side `COMMAND` panel.
  - Right panel now shows:
    - Selected tower portrait, element, level, XP, damage/range/cooldown, cell effect, `EVOLVE` and `SELL` buttons.
    - Selected enemy portrait, element/trait, HP bar, speed/reward/life-hit stats, `CAPTURE BALL` button.
    - No selection: selected build monster plus hovered-cell scan for terrain, path, or obstacle cost.
  - Restyled the top HUD into a compact ribbon:
    - title/map line on the left.
    - gold/life/ball/wave icon chips.
    - short notice box for messages.
    - boss HP bar integrated into the top ribbon when a boss exists.
  - Moved and restyled bottom `MONSTER DECK` cards:
    - Cards now live under the map area instead of spanning awkwardly across the screen.
    - Larger portraits, clearer price/lock state, selected elemental border.
  - Moved next-wave preview into the right command panel bottom instead of a large map-covering popup.
  - Removed noisy always-visible map overlay text:
    - Removed terrain letters like `G/F`.
    - Removed obstacle short labels and permanent cost numbers on the map.
    - Removed map title/terrain text drawn directly over the map.
    - Hover highlight remains; detailed cell information is now in the right panel.
  - Rewired mouse interactions:
    - Right-side SDL buttons now call the existing tower evolve, sell, and enemy capture logic.
    - Gameplay logic was intentionally kept unchanged.
- Verification:
  - Ran `cmake --build build`; build passed with no warnings after removing the unused old HUD helper.
- Known follow-up:
  - A live visual pass in the actual game window is still recommended, because this was verified by build, not by screenshot inspection.
  - If the user still feels it is too plain, next improvement should use generated/custom panel/button image assets instead of only SDL primitive rectangles.

## Agate Tower Sprite Replacement
- User interrupted/resumed the UI work and asked to continue, also specifically asked to redraw/fix the Agate tower image because its background was not removed.
- Confirmed by pixel inspection:
  - `assets/images/towers/agate_tower_lv1.png` originally had alpha `255-255`, so the checkerboard background was baked into the PNG.
  - Other tower sprites had real transparency (`0-255` alpha).
- Used the built-in image generation path from the `imagegen` skill:
  - Generated a new cyan/blue agate crystal melee guardian on a round stone tower pedestal.
  - Source generated file: `C:\Users\Rain\.codex\generated_images\019e86bc-6862-7cf1-9576-d198df935e78\ig_0568beed15b316d7016a21707a41f08198806a3f80cb61a9e6.png`
  - Prompt used a flat `#ff00ff` chroma-key background.
- Local image processing:
  - Converted the generated image to `1024x1024`.
  - Removed the chroma-key background into alpha.
  - Cleaned edge pixels to avoid magenta fringe.
  - Replaced `assets/images/towers/agate_tower_lv1.png`.
  - Kept backup of old baked-checker image at `assets/images/towers/agate_tower_lv1_checker_backup.png`.
  - Intermediate generated copy exists at `assets/images/towers/agate_tower_lv1_generated.png` and is not referenced by the game.
- Validation:
  - New `agate_tower_lv1.png` corners are `(0,0,0,0)` and sampled alpha is `0-255`.
  - `cmake --build build` passed after replacement.

## Map Obstacle Draw Order Fix
- User resumed from an interrupted point and specifically asked to continue the task: obstacles should render above roads/terrain so nearby rocks/trees are not visually covered by the path.
- Implemented in `src/Game.cpp`:
  - Extracted obstacle drawing into helper `drawMapObstacle(Renderer&, const Map&, GridPos)`.
  - Removed the old obstacle drawing loop that ran before route/path rendering.
  - Added the obstacle drawing loop after:
    - terrain overlays
    - grid lines
    - route/path bands
    - route node highlights
  - Current draw order inside `Game::drawMap()`:
    1. board/background
    2. terrain overlays
    3. non-path grid lines
    4. route/path
    5. route nodes
    6. removable obstacles
    7. hover highlight
- Verification:
  - Ran `cmake --build build`; build passed.

## Obstacle UI / Sprite Upgrade
- User asked to optimize the UI for the newly added obstacle feature, draw actual images for rocks/trees, and configure appropriate scene obstacles for the other maps.
- Used the built-in `imagegen` skill to generate four chroma-key source images, then locally removed `#ff00ff` into alpha with Windows image processing because Pillow was unavailable.
- New project-bound obstacle sprites:
  - `assets/images/obstacles/obstacle_tree.png`
  - `assets/images/obstacles/obstacle_rock.png`
  - `assets/images/obstacles/obstacle_crystal.png`
  - `assets/images/obstacles/obstacle_rubble.png`
- Generated source images remain under:
  - `C:\Users\Rain\.codex\generated_images\019e86bc-6862-7cf1-9576-d198df935e78`
- Validation:
  - All four final sprites are `256x256` PNGs.
  - All four corner alpha samples are `0,0,0,0`, so their backgrounds are transparent.
- Code changes:
  - `src/Game.h`: added obstacle texture slots and selected-obstacle state.
  - `src/Game.cpp`: loads/unloads obstacle textures, added `Game::obstacleTexture(MapObstacle)`, and updated map rendering so obstacles use PNG sprites with a small coin-cost badge.
  - `src/Game.cpp`: added obstacle focus behavior. Hovering/clicking an obstacle shows a right-side `COMMAND` obstacle card with portrait, cost, current gold, tile type, and a `CLEAR <cost> G` action button.
  - `src/Game.cpp`: selecting a tower/enemy/build card clears obstacle focus; moving from an obstacle to the command button keeps the selected obstacle highlighted.
  - Existing direct-click clearing still works for fast play.
- Map configuration changes:
  - `assets/data/map_config.json`: Meadow, Riverbend, and Ruins now each have 6 obstacles.
  - `src/Map.cpp`: built-in fallback obstacle layouts were updated to match the JSON.
  - Scene direction: Meadow uses mostly trees/rocks, Riverbend mixes trees/rocks/crystals, Ruins emphasizes rubble/rocks/crystals.
- Verification:
  - `cmake --build build` passed.
  - JSON parse/count check passed:
    - Meadow: 6 obstacles
    - Riverbend: 6 obstacles
    - Ruins: 6 obstacles

## Obstacle Count Simplification
- User clarified this is a C++ class assignment and asked to avoid other languages where possible.
- User also asked that each map only show about 5-6 obstacles, not too many.
- Implemented:
  - Reduced `assets/data/map_config.json` to exactly 6 obstacles per map.
  - Reduced the built-in fallback obstacle lists in `src/Map.cpp` to exactly 6 obstacles per map.
  - Kept theme matching:
    - Meadow: tree/rock.
    - Riverbend: tree/rock/crystal.
    - Ruins: rubble/rock/crystal.
- Verification:
  - `cmake --build build` passed.
  - JSON count check passed: Meadow 6, Riverbend 6, Ruins 6.

## Natural Terrain Bonus UI
- User asked why the game shows `block` text and requested tower bonuses to connect to the original map art, such as water pits boosting Water towers instead of obvious artificial bonus squares.
- User also clarified the bonus UI should be drawn nicely and fit the background, not appear as a simple highlighted square.
- Implemented without adding non-C++ source files:
  - `assets/data/map_config.json`: reworked terrain bonus cells.
    - Meadow now has `Channel` cells around the lower-left pond for Water boosts and `Grove` cells near grass/tree art for Grass boosts.
    - Riverbend keeps `Channel` cells around water/lily/pond areas and a few `Crystal` cells near crystal decoration.
    - Ruins keeps `Crystal` cells near blue energy devices/cracks and `Cracked` cells for ruin floor bonuses.
  - `src/Map.cpp`: synced built-in fallback terrain data and removed map-wide tower stat modifiers so tower bonuses primarily come from the natural terrain cells.
  - `src/Game.cpp`: replaced hard rectangular terrain overlays with subtle C++-drawn map markers:
    - water ripples for `Channel`
    - leaf/glow marks for `Grove`
    - energy glints for `Crystal`
    - thin crack marks for `Cracked`
  - `src/Game.cpp`: softened player-facing no-build text:
    - path cells show `ENEMY ROUTE - NO BUILD`
    - obstacle cells show `CLEAR TO BUILD`
- Verification:
  - `cmake --build build` passed.
  - JSON count check still passed:
    - Meadow: 6 obstacles, Channel 4 cells, Grove 6 cells.
    - Riverbend: 6 obstacles, Channel 7 cells, Crystal 2 cells.
    - Ruins: 6 obstacles, Crystal 5 cells, Cracked 4 cells.

## Legacy Cleanup Audit
- User asked for a whole-project audit and removal of unused remnants.
- Removed dead C++ interfaces and state:
  - unused `AudioManager` readiness/volume getters
  - `Enemy::traitDescription`
  - `Player::capturedCount`
  - unused `WaveManager` getters
  - unused terrain/obstacle label helpers
- Removed texture members that were loaded but never rendered:
  - wave preview panel texture
  - old path tile texture
  - sell and upgrade icon textures
- Deleted 11 unreferenced PNG files, including old start/quit/endless button variants, Agate backup/generated images, and the four loaded-but-unused UI/path images.
- Simplified `CMakeLists.txt`:
  - dependencies are now SDL3 and nlohmann JSON only, plus the directly compiled ImGui sources
  - removed SDL_image, SDL_mixer, SDL_ttf, GLM, spdlog, EnTT, and `imgui_demo.cpp`
  - removed obsolete prebuilt copy logic
  - asset syncing now removes the old destination before copying changed assets
  - project now explicitly reports Windows-only support
  - removed dead macOS/Linux RPATH configuration
- Wrapped the MSVC-only GDI+ pragma so MinGW builds without the old warning.
- Removed the stale native Visual Studio project files because they hardcoded another computer's SDL path and omitted current source/ImGui files:
  - `ElementalMonsterTD.sln`
  - `ElementalMonsterTD.vcxproj`
  - `ElementalMonsterTD.vcxproj.filters`
  - `ElementalMonsterTD.vcxproj.user`
  - `NO_CMAKE_VISUAL_STUDIO.md`
- Removed generated `imgui.ini` and removed obsolete Linux/macOS presets.
- Updated `README.md`, `README_DEV.md`, and `INTRODUCTION.md` to describe the verified CMake/C++20/static-SDL build instead of the stale Visual Studio/C++17 workflow.
- Verification:
  - a completely new build directory configured and built successfully
  - `cmake --build build -j 4` passed after all code/config changes
  - all remaining assets have source/config references
  - `CMakePresets.json` and `assets/data/map_config.json` parse successfully
- Remaining cleanup blocked by filesystem approval timeouts:
  - old generated directories: `.vs`, `bin`, `build`, `build_cleanup_check`, `obj`, `out`
  - old typo prebuilt directory: `prebuit`
  - unused dependency directories: `external/entt-3.15.0`, `external/glm-1.0.1`, `external/SDL_image-release-3.4.0`, `external/SDL_mixer-release-3.2.0`, `external/spdlog-1.15.3`
  - these paths were individually resolved and verified to remain inside the workspace, but recursive deletion was not executed because the approval reviewer timed out repeatedly
  - keep `external/imgui`, `external/json-3.12.0`, `external/SDL-release-3.4.2`, and `build`

## Build Directory Consolidation
- Reconfigured the old `build` directory with `cmake --fresh` so its cache and generated files match the current source tree.
- Completed a full Release build successfully in `build`.
- `build` is now the only documented and supported build directory.
- The executable is `build/TowerDefencer-Windows.exe`.
- Alternate build directories are obsolete; `build` is the only supported output directory.

## Agate Asset Verification
- Checked `assets/images/towers/agate_tower_lv1.png`:
  - valid 32-bit ARGB PNG
  - `1024x1024`
  - all four corners have alpha 0
  - load/destroy/render bindings are correct
  - in-game tower rendering uses the same `64 + level * 8` square sizing as the other towers
- Found that the old Agate attack effects had baked-in gray checkerboard backgrounds and no transparent pixels.
- Replaced and cleaned:
  - `assets/images/effects/agate_strike.png`
  - `assets/images/effects/agate_swing.png`
- New effects match the cyan crystal/cartoon style of the Agate tower and are true 32-bit ARGB PNGs with all four corners at alpha 0.
- This sprite/effect verification predates the road-ultimate conversion. The cleaned strike and swing effects remain in use, while the persistent tower range is no longer gameplay data.

## Elemental Fantasy UI Unification
- User selected an elemental fantasy frame style for the UI upgrade.
- Added reusable C++ drawing helpers in `src/Game.cpp`:
  - dark stone/metal panels with gold structural lines
  - red, blue, green, and yellow elemental crystal ornaments
  - matching title plates, buttons, status chips, metric boxes, and progress bars
- Applied the style across:
  - battle HUD and wave notice
  - right-side `COMMAND` panel
  - bottom `MONSTER DECK`
  - wave countdown and preview
  - map selection cards and small main-menu controls
  - pause, settings, help, victory, and defeat overlays
  - Endless Mode resume and wave-complete popups
- Adjusted several panel/button positions to prevent title, subtitle, and border overlap.
- Removed the old pause/help/settings panel and button texture slots plus their load/unload code. Eight now-unreferenced legacy PNG files remain in `assets/images/ui` because recursive/destructive filesystem approval timed out:
  - `button_normal.png`
  - `button_quit2.png`
  - `button_resume.png`
  - `button_restart.png`
  - `button_help.png`
  - `pause_panel.png`
  - `help_panel.png`
  - `settings_panel.png`
- Updated `README_DEV.md` so it no longer documents `settings_panel.png` as an active asset.
- Verification:
  - `cmake --build build -j 4` passed.
  - no C++ references remain to the removed texture slots.
  - output executable: `build/TowerDefencer-Windows.exe`.
  - live GUI launch/screenshot was not completed because desktop process approval timed out; layout received a static coordinate audit.

## Elemental Fantasy UI Asset Revision
- User correctly noted that the first code-drawn version looked more like a thin sci-fi HUD than the selected elemental fantasy concept.
- Reworked the UI around two new generated raster assets:
  - `assets/images/ui/fantasy_panel_frame.png`
    - thick carved black-stone and forged-metal frame
    - gold/brass inlays
    - fire, water, grass, and electric crystal corner ornaments
    - transparent center and exterior
  - `assets/images/ui/fantasy_button_frame.png`
    - matching dark stone/metal button with a textured center
    - transparent exterior
- Added source-rectangle texture rendering and reusable nine-slice drawing in C++:
  - `Renderer::drawTexture(texture, source, dest)`
  - `drawNineSlice`
  - fantasy panel, frame, title, button, and action helpers
- Applied the actual bitmap style to:
  - map border
  - top HUD frame
  - `COMMAND` panel and title
  - `MONSTER DECK` tray and title
  - wave preview and countdown
  - main-menu difficulty, Start, Endless, Help, Settings, Quit, and map controls
  - pause, settings, help, victory, and defeat overlays
- Reworked the `COMMAND` header and content spacing so its title no longer sits on top of the old border line. The three metric boxes now use the available width instead of overflowing the narrower framed content area.
- Removed the superseded Start/Quit/Endless texture loading slots and dead UI helper code.
- Generated source files with flat chroma backgrounds still exist as:
  - `assets/images/ui/fantasy_panel_frame_key.png`
  - `assets/images/ui/fantasy_button_frame_key.png`
  - they are not loaded by the game; deletion was blocked by the same filesystem approval timeout.
- Verification:
  - final assets are valid 32-bit ARGB PNGs
  - panel center alpha is 0; button exterior alpha is 0
  - `cmake --build build -j 4` passed without compiler warnings
  - latest executable: `build/TowerDefencer-Windows.exe`
  - GUI launch approval timed out twice, so a live screenshot audit is still pending.

## Single Build Directory Follow-up
- Confirmed the latest and supported output is `build/TowerDefencer-Windows.exe`.
- Simplified `CMakePresets.json` to one `windows-release` configure/build preset, both targeting `${sourceDir}/build`, preventing presets from creating additional `out/build/...` directories.
- The two obsolete directories are still present:
  - `build_new`
  - `build_cleanup_check`
- Both absolute paths were verified to be direct children of the workspace before attempting deletion.
- Recursive deletion was attempted with native PowerShell, but the approval reviewer timed out twice. No partial deletion occurred.

## UI Frame Size Fix and Main Menu Partial Restore
- User supplied runtime screenshots showing that the full nine-slice treatment compressed the generated frame ornaments and made compact controls look distorted.
- Replaced the generic fantasy nine-slice usage with a layered approach:
  - map and `COMMAND` use fixed-size corner crops plus separately stretched edge strips
  - HUD, status boxes, deck tray, tower cards, action buttons, wave preview, and compact controls use the lighter code-drawn metal/gold frames
  - pause, settings, help, countdown, and end overlays use ornate outer frames with simple internal controls
- Fixed ornate frame dimensions:
  - map corner ornaments: 76 px; edge strips: 16 px
  - `COMMAND` corner ornaments: 84 px; edge strips: 18 px
  - source corner crop tightened from 380 px to 300 px so the elemental crystals occupy more of each rendered corner
- Aligned the map and `COMMAND` top frame lines and spaced their adjacent ornaments so they do not collapse into one distorted cluster.
- Reworked `COMMAND`:
  - visual frame bottom sits below the wave preview
  - content uses 36 px side padding so the vertical border does not cover portraits or buttons
  - title has a separate light title plate
  - tower metrics, cell effect, action buttons, and next-wave preview use the full available width
- Restored only the three requested main-menu buttons:
  - `START` and `QUIT` use `button_menu_large.png`
  - `ENDLESS MODE` uses `button_endless.png`
  - all three are fitted while preserving their source aspect ratio
  - Endless uses a 404x108 interaction/display area so it remains close to the previous visual width without horizontal distortion
- Kept difficulty, Help/Settings, and map cards on their existing layout but switched them back to compact code-drawn frames.
- Removed the obsolete `fantasyButtonFrame` runtime texture slot and all fantasy-button/nine-slice helper calls. `Renderer::drawTexture(texture, source, destination)` remains for fixed corner and edge cropping.
- Verification:
  - `cmake --build build -j 4` passed
  - source and `build/assets` hashes match for the restored menu buttons and ornate panel frame
  - a 1280x800 static composition using the exact C++ crop coordinates confirmed readable corner ornaments and non-overlapping map/COMMAND borders
  - local GUI launch approval timed out, so an automated live game screenshot is still unavailable
- Cleanup remains blocked by deletion approval timeouts:
  - `build_new`
  - `build_cleanup_check`
  - `assets/images/ui/fantasy_panel_frame_key.png`
  - `assets/images/ui/fantasy_button_frame_key.png`
  - `build/TowerDefencer-Windows.running-old.exe`

## Map Boundary Clipping and Menu Hover Revision
- Clarified that the reported oversized map issue was the route entrance and exit extending through the frame, not the elemental corner-gem size.
- Kept all four map corner ornaments at the existing 76 px size and retained the route data with off-grid start/end cells.
- Added SDL render clipping for:
  - the route and map interaction overlays
  - towers and tower range indicators
  - enemies and health bars
  - projectiles and combat effects
- Moved the ornate map frame into a separate `drawMapFrame()` pass after world rendering, so the original border ornaments cover the clipped world edge.
- Reworked the 1280x800 main-menu layout:
  - moved the tagline and difficulty controls apart
  - reduced the three main-button display bounds while preserving source aspect ratios
  - moved map cards to the bottom with a compact single-line instruction
- Simplified each map card to its thumbnail and map name.
- Added `hoveredMapIndex` and themed hover panels above map cards:
  - Meadow uses leaf-green and gold details
  - Riverbend uses cyan water-ring details
  - Ruins uses blue-purple crystal and crack details
  - each panel reads the existing map difficulty and two rule lines
- Removed the permanently displayed map feature text and duplicated selected-map rule from the menu.
- Verification:
  - `cmake --build build -j 4` passed
  - output executable: `build/TowerDefencer-Windows.exe`
  - live GUI launch approval timed out twice, so runtime screenshot verification remains pending
  - deletion of `build_new` and `build_cleanup_check` timed out twice again; `build` remains the only supported output directory, but the old directories are still physically present

## Main Menu Readability Follow-up
- Removed the `BUILD / CAPTURE / EVOLVE` slogan. It described the build, capture, and tower-evolution loop, but crowded the difficulty controls and was not necessary on the main menu.
- Widened the difficulty buttons from 130 px to 148 px and moved them into the freed space so `NORMAL` no longer collides with decorative details.
- Made the top-right Help and Settings buttons a consistent 200 px width so `SETTINGS` has clear side padding.
- Restored `button_endless.png` to the previous 404x108 display size, matching its original 3.735:1 aspect ratio.
- Repositioned the Endless title and `INFINITE WAVES` / save subtitle so both sit inside the image's safe center instead of touching the lower border.
- Adjusted Start, Quit, map-card, hover-panel, and bottom-hint positions to preserve vertical spacing at 1280x800.
- Verification:
  - the first build attempt was temporarily blocked because the executable was in use
  - the lock cleared and `cmake --build build -j 4` then passed
  - latest executable: `build/TowerDefencer-Windows.exe`

## Completed Agate Road Ultimate and Tower Attack Actions
- Agate is now a one-use road ultimate instead of a persistent melee tower:
  - slot 5 remains `AGATE`, role text is `ROAD ULTIMATE`, and the cost is 140 gold
  - clicking an enemy-route cell only activates the ability; the crystal ram always summons at the route exit
  - the ram travels along the complete route in reverse, from the exit toward the enemy spawn
  - route tangent sampling and rotated rendering keep the ram, shockwave, afterimages, shards, and impact direction aligned through corners
  - every crossed enemy, including bosses, is hit at most once for exactly 30% of maximum HP
  - surviving enemies are moved backward by 120 px, equal to two 60 px cells, with animated route-aware knockback
  - the ram bursts and disappears at the route start; only one rush can exist at a time
  - activation requires a route cell, enough gold, and at least one living enemy
- Save compatibility:
  - Agate is no longer written as a persistent tower
  - old saved Agate towers are skipped and refund their historical base and upgrade investment
  - transient rush, screen flash, particle, and attack-animation state is cleared on restart and resume
- Agate presentation includes summon, rush, per-target impact, route-aligned trails, disappearance, and full-screen ultimate effects.
- Generated transparent assets are implemented and copied by the normal build:
  - `assets/images/towers/agate_ram.png`
  - `assets/images/effects/agate_deploy_burst.png`
  - `assets/images/effects/agate_vanish_burst.png`
  - `assets/images/effects/agate_ultimate_crest.png`
  - existing `agate_swing.png` and `agate_strike.png` are reused
- Fire, Water, Grass, and Electric towers now animate only when a real `TowerAttackEvent` is emitted:
  - Fire lunges toward the target, recoils, and produces a directional muzzle flame
  - Water compresses, rises to fire, and emits water ripples
  - Grass leans toward the target and releases leaf motes
  - Electric jitters, pulses, and emits directional electric arcs
  - only the tower body texture moves, rotates, or scales; base, level badge, selection circle, and range circle remain fixed
  - animation direction and timing live inside each `MonsterTower`, are not serialized, and naturally disappear when a tower is sold or the game is reset
  - projectile rendering and hit resolution begin after a 0.06 s launch delay so the shot leaves at the visual firing moment
- Verification completed on 2026-06-08:
  - `cmake --build build -j 4` passed without new compiler warnings
  - Meadow route length 1440 px, reverse initial direction `(-1,0)`, knockback 120 px
  - Riverbend route length 1620 px, reverse initial direction `(-1,0)`, knockback 120 px
  - Ruins route length 1500 px, reverse initial direction `(-1,0)`, knockback 120 px
  - the route test also asserts exact 30% maximum-HP damage
  - source and `build/assets` hashes match for all four newly generated Agate assets
- Cleanup status:
  - `tmp/agate_logic_test.cpp` was removed after the successful test
  - deletion approval timed out for `tmp/agate_logic_test.exe`, `build_new`, and `build_cleanup_check`
  - these three stale outputs are not used by the game; `build` remains the only correct build directory
  - the final hidden 5-second GUI launch check also timed out at the permission-review stage; compile and logic tests passed, but live visual inspection is still pending
