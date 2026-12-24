# Elemental Monster TD - Developer README

## 1. Project Summary

`Elemental Monster TD` is a C++20 and SDL3 tower defense course project. The game combines a traditional tower defense loop with elemental monsters, type advantages, tower upgrades, enemy traits, capture mechanics, boss waves, multiple maps, difficulty selection, audio feedback, settings, tower selling, wave preview, and final scoring.

This document is written for developers and teammates who need to build, modify, debug, or extend the project.

中文简述：本项目是一个使用 C++20 和 SDL3 开发的元素怪兽塔防游戏。它实现了建塔、防守波次、Boss、捕捉、三级升级、多地图、难度、音频、设置界面、卖塔、下一波预览和结算评分等功能。本文档面向开发者，重点说明工程结构、运行方式、代码模块和后续维护方式。

## 2. Development Environment

Recommended environment:

- Windows
- CMake
- C++20
- SDL3
- x64 build target

SDL3, JSON, and ImGui sources are included under `external`.

The project uses SDL3 for window creation, keyboard/mouse input, rendering, and WAV audio playback. PNG image loading is implemented through Windows GDI+, so SDL_image is not required. Audio playback uses SDL3 directly, so SDL_mixer is not required.

## 3. Build and Run

From the project root:

```powershell
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build -j 4
```

The executable is generated at:

```text
build\TowerDefencer-Windows.exe
```

The post-build step copies `assets` into the output directory. When using MinGW, the matching runtime DLLs are also copied next to the executable. SDL3 is linked statically by default.

## 4. Repository Layout

```text
ElementalMonsterTD
├─ src
│  ├─ main.cpp
│  ├─ Game.h / Game.cpp
│  ├─ Renderer.h / Renderer.cpp
│  ├─ AudioManager.h / AudioManager.cpp
│  ├─ Map.h / Map.cpp
│  ├─ MonsterTower.h / MonsterTower.cpp
│  ├─ Enemy.h / Enemy.cpp
│  ├─ WaveManager.h / WaveManager.cpp
│  ├─ CaptureSystem.h / CaptureSystem.cpp
│  ├─ TypeChart.h / TypeChart.cpp
│  ├─ Element.h / Element.cpp
│  ├─ BitmapFont.h / BitmapFont.cpp
│  ├─ Player.h
│  └─ GameTypes.h
├─ assets
│  ├─ images
│  │  ├─ ui
│  │  ├─ map
│  │  ├─ towers
│  │  ├─ enemies
│  │  ├─ bosses
│  │  └─ effects
│  └─ audio
│     ├─ music
│     └─ sfx
├─ external
├─ CMakeLists.txt
├─ CMakePresets.json
├─ README.md
├─ README_DEV.md
└─ INTRODUCTION.md
```

## 5. Core Architecture

The project uses a small object-oriented architecture rather than a full ECS framework. This was chosen to keep the course project stable, understandable, and easy to explain.

Main runtime flow:

```text
main.cpp
  -> Game::initialize()
  -> Game::run()
      -> handleEvents()
      -> update(dt)
      -> audio.update(dt)
      -> render()
```

The game is organized around `Game`, which owns most runtime objects:

- `Map map`
- `Player player`
- `WaveManager waves`
- `std::vector<Enemy> enemies`
- `std::vector<MonsterTower> towers`
- `std::vector<ProjectileVisual> projectiles`
- `std::vector<EffectVisual> effects`
- `AudioManager audio`
- `Renderer renderer`

## 6. Main Code Modules

### `Game.h / Game.cpp`

Central gameplay controller.

Responsibilities:

- SDL window and renderer initialization
- Game loop
- Screen state transitions
- Main menu
- Settings screen
- Help screen
- Pause screen
- Victory and defeat screens
- Input handling
- Tower placement
- Tower upgrade
- Tower selling
- Enemy selection
- Capture command
- Projectile spawning
- Score calculation
- Render order

Important screen states:

```cpp
enum class ScreenState {
    Menu,
    Playing,
    Paused,
    Settings,
    Help,
    Ended
};
```

### `Renderer.h / Renderer.cpp`

Rendering wrapper around SDL3.

Responsibilities:

- Draw rectangles
- Draw circles
- Draw text with `BitmapFont`
- Load PNG textures using GDI+
- Draw textures
- Destroy textures safely

### `AudioManager.h / AudioManager.cpp`

Audio subsystem.

Responsibilities:

- Load WAV files
- Play menu music
- Play battle music
- Play sound effects
- Toggle mute
- Update active audio streams

Current settings support:

- Sound on/off through `AudioManager::toggleMuted()`

### `Map.h / Map.cpp`

Map and route data.

Current maps:

- `MEADOW`
- `RIVERBEND`
- `RUINS`

Responsibilities:

- Store route waypoints
- Convert screen position to grid cell
- Identify path cells
- Load selected map
- Provide map-specific tower modifiers
- Provide map-specific enemy modifiers
- Provide map name and rule text

Map modifiers are intentionally simple and readable. Example:

- Meadow improves Grass towers and strengthens Grass enemies
- Riverbend improves Water towers and strengthens Water enemies
- Ruins improves Electric towers and speeds up Electric enemies

### `MonsterTower.h / MonsterTower.cpp`

Tower logic.

Responsibilities:

- Store tower kind and element
- Track level and XP
- Find target enemy
- Attack with cooldown
- Upgrade to level 2 and level 3
- Provide attack event data to `Game`

Upgrade rules:

```text
Lv1 -> Lv2: 8 XP + 90 gold
Lv2 -> Lv3: 20 XP + 150 gold
```

### `Enemy.h / Enemy.cpp`

Enemy and boss logic.

Responsibilities:

- Follow route waypoints
- Store HP, speed, reward, element, trait
- Apply map modifiers
- Take damage
- Apply slow
- Apply poison
- Regenerate HP
- Dodge attacks
- Mark captured
- Escape at route end

Enemy traits:

```text
Fire     -> FAST
Water    -> TANK
Grass    -> REGEN
Electric -> DODGE
```

### `WaveManager.h / WaveManager.cpp`

Wave spawning logic.

Responsibilities:

- Track current wave
- Spawn enemies over time
- Manage countdown between waves
- Create boss waves
- Apply difficulty scaling
- Provide next-wave preview data

Current game length:

```text
10 waves
Boss waves: 5 and 10
```

The `WavePreview` struct is used by the UI to display upcoming enemy count, element tendency, spawn interval, and boss status.

### `CaptureSystem.h / CaptureSystem.cpp`

Capture mechanic.

Responsibilities:

- Determine capture probability
- Return success/failure

Only normal low-HP enemies can be captured. Bosses cannot be captured.

### `TypeChart.h / TypeChart.cpp`

Elemental damage multipliers.

Responsibilities:

- Encapsulate type advantage logic
- Return damage multiplier for attacker element vs defender element

### `BitmapFont.h / BitmapFont.cpp`

Internal pixel font.

Important limitation:

- It supports uppercase English letters, numbers, and limited punctuation.
- It does not support Chinese text.
- Avoid unsupported symbols such as `+` if they render as question marks.

## 7. Gameplay Systems

### Tower Placement

Players select a tower with keys `1-4` or the tower panel. A tower can be placed on a non-path grid cell if the player has enough gold.

### Tower Upgrade

Selecting a tower shows its level, XP, upgrade cost, and sell value. Press `E` to upgrade if XP and gold are sufficient.

### Tower Selling

Selecting a tower shows a Sell button. Press `X` or click the Sell button to sell the tower.

Refund rule:

```text
refund = 55% of total invested cost
```

Investment includes base tower cost and upgrade costs already paid.

### Wave Preview

The wave preview panel appears during gameplay when no wave is currently spawning and there are waves remaining. It shows:

- Next wave number
- Enemy count
- Primary and secondary element tendency
- Spawn interval
- Boss warning if applicable
- Current map rule

### Settings

Settings can be opened from the main menu or by pressing `S` during gameplay or pause.

Current simplified options:

- Sound on/off
- Fullscreen on/off
- Back

This keeps the feature practical without implementing a full slider UI or persistent settings file.

### Scoring

Final score includes:

- Base score
- Remaining money bonus
- Remaining lives bonus
- Boss defeat bonus
- Tower count penalty

Ranks:

```text
S, A, B, C, D
```

## 8. Adding or Replacing Assets

Image assets:

```text
assets/images
```

Audio assets:

```text
assets/audio
```

Recommended asset rules:

- Use PNG for images.
- Use transparent background for UI icons and panels.
- Keep UI images text-free when possible.
- Use WAV for audio.
- Keep filenames stable; code loads files by path.

Recently added UI assets:

```text
assets/images/ui/icon_volume.png
assets/images/ui/icon_fullscreen.png
assets/images/ui/icon_wave.png
```

## 9. Packaging for Players

Use:

```text
build
```

Required for distribution:

```text
TowerDefencer-Windows.exe
assets
```

Not required for players:

```text
build files other than the executable
src
```

`pdb` files are debug symbol files and are not needed for normal gameplay.

## 10. Relationship to the Original Proposal

Implemented proposal-related items:

- Tower defense gameplay loop
- Grid-based placement
- Multiple tower types
- Multiple enemy types
- Boss waves
- Wave countdown
- Wave preview
- Economy system
- Health/lives system
- Main menu
- Game HUD
- Tower selection panel
- Game over/victory screens
- Audio system
- Collision/projectile logic
- Multi-map preparation and map effects
- Tower upgrade system
- Settings screen

Simplified or intentionally omitted items:

- Full ECS architecture
- Player-controlled hero unit
- Save/load system
- Full animation state machine
- Complex spatial partitioning
- Tower repositioning
- Multi-slot save files

Reason for simplification:

The current project is a stable and explainable course assignment. Rebuilding it around ECS, adding a hero system, or implementing persistent save/load would require broad architectural changes and increase bug risk late in development. The current OOP design already demonstrates the required C++ concepts clearly.

## 11. Suggested Final Maintenance Scope

The game is now feature-complete enough for a course submission. Recommended final work:

- Small balance adjustments after playtesting
- Fix obvious UI overlap if found
- Keep README and introduction updated
- Package Release build for demonstration

Avoid large late-stage rewrites such as ECS conversion, hero gameplay, or save/load unless the course explicitly requires them.

---

# 中文开发者说明

## 1. 项目定位

`Elemental Monster TD` 是一个 C++20 + SDL3 塔防课程项目。它以塔防为主体，加入元素克制、怪兽塔、敌人特性、捕捉、三级升级、Boss 波、多地图、难度选择、音频、设置界面、卖塔、下一波预览和结算评分。

本项目现在已经接近最终版本。后续建议只做数值微调和文档完善，不建议继续大改架构。

## 2. 开发环境

- Windows
- CMake
- C++20
- SDL3
- x64

依赖源码：

```text
external
```

构建命令：

```powershell
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build -j 4
```

## 3. 主要模块

`Game` 是主控制类，负责菜单、输入、更新、绘制和游戏状态切换。

`Renderer` 负责 SDL 绘图和 PNG 图片加载。

`AudioManager` 负责 WAV 音乐和音效。

`Map` 负责地图、路径、地图加成。

`MonsterTower` 负责防御塔属性、攻击、经验、升级。

`Enemy` 负责敌人移动、生命、特性、受伤、逃脱。

`WaveManager` 负责波次生成、Boss 波和下一波预览。

`CaptureSystem` 负责捕捉概率。

`TypeChart` 负责元素克制倍率。

`BitmapFont` 负责像素英文文本绘制。

## 4. 新增最终功能

### Wave Preview

下一波预览会显示：

- 下一波编号
- 敌人数量
- 主要元素倾向
- 生成间隔
- 是否 Boss 波
- 当前地图规则

相关代码：

```text
WaveManager::WavePreview
WaveManager::previewNextWave()
Game::drawWavePreviewPanel()
```

### Settings

设置界面包含：

- Sound on/off
- Fullscreen on/off
- Back

相关代码：

```text
ScreenState::Settings
Game::openSettings()
Game::closeSettings()
Game::toggleFullscreen()
Game::drawSettingsOverlay()
```

### Tower Sell

选中塔后可以：

- 点击 Sell 按钮
- 按 `X`

返还规则：

```text
返还 = 已投入总成本的 55%
```

相关代码：

```text
Game::sellSelectedTower()
Game::sellValueForTower()
```

## 5. 注意事项

1. 不要随便改 `assets` 文件名。代码按固定路径加载图片和音频。
2. `BitmapFont` 不支持中文，游戏内 UI 尽量使用英文大写。
3. 玩家运行游戏只需要 `TowerDefencer-Windows.exe + assets`。
4. `build` 是编译输出，不是源代码。
5. 后续如果要上传 Git 仓库，建议上传 `src`、`assets`、`external`、CMake 配置和文档，不上传构建目录或 `.vs`。

## 6. 后续不建议做的大功能

不建议继续做完整 ECS、Hero 单位、复杂动画状态机、存档系统和空间划分优化。原因是这些功能会大幅增加代码量和调试风险，而当前版本已经可以完整展示 proposal 的核心目标。
