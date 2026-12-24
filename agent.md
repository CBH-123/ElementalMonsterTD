# Agent 开发接手说明

本文档面向后续接手本项目的 AI agent 或开发者。目标是快速理解当前代码组织、风格边界和安全修改方式，避免在已有架构之外随意重写。

## 项目定位

`Elemental Monster TD` 是一个 Windows 平台的 C++20 + SDL3 塔防课程项目。玩法核心是元素怪物塔防：建塔、波次、防守路线、元素克制、捕捉、升级、Boss、地图地形、可清除障碍、商店皮肤、无尽模式存档和结算评分。

项目不是 ECS 架构，而是小型面向对象架构。`Game` 是总控类，持有大部分运行时状态；地图、敌人、塔、波次、音频、配置、渲染等由独立小类承担清晰职责。

## 技术栈和构建

- 语言标准：C++20
- 平台：Windows only
- 图形/输入/音频：SDL3
- PNG 加载：Windows GDI+
- JSON：nlohmann/json
- 调试/部分弹窗 UI：ImGui
- 第三方源码：`external/` 已 vendored，优先使用本地依赖

常用构建命令：

```powershell
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build -j 4
```

或使用 preset：

```powershell
cmake --preset windows-release
cmake --build --preset windows-release
```

可执行文件通常在 `build\TowerDefencer-Windows.exe`。构建后会复制 `assets` 到输出目录。

## 目录结构

- `src/`：游戏源码，按职责拆成子目录：
  - `app/`：程序入口
  - `game/`：`Game` 主流程、输入、战斗、渲染、存档、商店逻辑
  - `entities/`：敌人、塔和具体元素塔
  - `systems/`：波次、捕获等玩法系统
  - `world/`：地图、路线、地形和障碍
  - `core/`：配置、元素、克制表等基础规则
  - `render/`：SDL 渲染封装和 BitmapFont
  - `resources/`：纹理、音频、字体、资源管理器
  - `shop/`：皮肤商店类型定义
- `assets/images/`：UI、地图、塔、敌人、Boss、特效、障碍图片
- `assets/audio/`：音乐和音效 WAV
- `assets/data/map_config.json`：地图路线、地形、障碍和地图修正
- `external/`：SDL3、ImGui、nlohmann/json 等外部依赖
- `build/`：构建输出、运行时 `config.json` 等生成文件

不要把新业务逻辑放进 `external/`。不要把临时脚本或生成源文件加入项目，除非用户明确要求。

## 核心架构

主流程：

```text
src/app/main.cpp
  -> Game::initialize()
  -> Game::run()
      -> handleEvents()
      -> update(dt)
      -> audio.update(dt)
      -> render()
```

`Game` 持有并协调：

- `Map map`
- `Player player`
- `WaveManager waves`
- `std::vector<Enemy> enemies`
- `std::vector<std::unique_ptr<MonsterTower>> towers`
- `std::vector<ProjectileVisual> projectiles`
- `std::vector<EffectVisual> effects`
- `AudioManager audio`
- `std::unique_ptr<Renderer> renderer`

`Game` 的实现按职责拆到多个 cpp：

- `Game.cpp`：初始化、主循环、资源加载/释放、基础状态切换
- `GameInput.cpp`：SDL 输入、键鼠事件到高层动作
- `GameCombat.cpp`：游戏更新、战斗、塔/敌人交互、波次处理
- `GameRender.cpp`：所有 SDL 绘制、菜单、战斗 HUD、地图、商店、弹窗
- `GameSave.cpp`：无尽模式 JSON 存档与恢复
- `GameShop.cpp`：皮肤商店和配置交互

新增功能时优先放入对应分文件，避免继续膨胀 `Game.cpp`。

## 主要模块职责

- `Renderer`：薄 SDL 绘制封装。负责矩形、圆、BitmapFont 文本、GDI+ PNG 纹理加载、纹理销毁。业务代码尽量通过它绘制。
- `BitmapFont`：内置像素字体，仅适合英文/ASCII UI 文本。不要直接假设中文能正常显示。
- `Map`：地图网格、路线、地形、障碍、地图修正。主要从 `assets/data/map_config.json` 加载，失败时使用内置 fallback。
- `MonsterTower`：塔基类，负责共有属性、冷却、索敌、攻击事件、升级经验。具体塔在 `ElementTowers.cpp` 中继承实现特殊效果。
- `Enemy`：敌人/Boss 运行时模型，包含路线移动、元素特性、状态效果、捕捉、逃脱、击退、朝向和行走动画状态。
- `WaveManager`：波次计时、生成队列、难度/无尽缩放、下一波预览。它只生成敌人，不负责渲染。
- `AudioManager`：SDL WAV 音乐和音效管理，支持静音和音量配置。
- `Config`：单例持久配置，读写 `config.json`，保存音频、难度、地图、全屏、商店货币、皮肤拥有/装备状态。
- `CaptureSystem`：低血量普通敌人的捕捉概率逻辑。
- `TypeChart` / `Element`：元素枚举、名称、颜色、克制倍率。

## 数据和资源约定

资源路径通常通过 `findAssetPath("assets/...")` 查找，兼容从项目根或 build 目录运行。新增资源应放在 `assets/` 下，并在 `Game::loadUiAssets()` / `unloadUiAssets()` 中集中加载和释放。

新增纹理字段应加入 `Game::UiAssets`，并保持：

1. 字段默认初始化为 `nullptr`
2. 加载失败可以安全降级
3. 释放时调用 `renderer->destroyTexture(...)`
4. 绘制函数要能接受空纹理 fallback

地图数据优先改 `assets/data/map_config.json`，再同步必要的 `Map.cpp` fallback。地图 JSON 当前包含：

- `id`
- `name`
- `rule_line1`
- `rule_line2`
- `feature_line`
- `difficulty_label`
- `route`
- `terrain`
- `obstacles`
- `modifiers`

无尽模式存档路径是 `endless_save.json`。读取存档必须保持防御式校验，不能直接信任 JSON 字段。

## UI 和渲染风格

战斗 UI 现在主要是 SDL 原语 + 图片资源绘制，不是完整 ImGui UI。ImGui 仍用于后端初始化和部分弹窗/调试式界面。

坐标和按钮矩形尽量集中在 `GameInternal.h`，例如：

- 主菜单按钮
- 地图卡片
- 商店卡片
- 底部建塔卡
- 右侧 command panel

不要在多个函数里复制同一套点击区域。新增可点击 UI 时，优先增加一个 `inline SDL_Rect xxxRect(...)`，输入和渲染共同使用。

文字绘制依赖 8x8 bitmap 字体。新增 UI 文本要控制长度，必要时用已有的 fitted text helper，避免在按钮或卡片里溢出。

地图绘制顺序很重要，当前倾向：

1. 背景/棋盘
2. 地形覆盖
3. 非路径网格线
4. 路线/路径
5. 路线节点
6. 可清除障碍
7. hover/选择高亮
8. 塔、敌人、弹体、特效、HUD

改渲染时注意不要让路径盖住障碍、塔或关键交互提示。

## 玩法扩展方式

新增塔类型：

1. 扩展 `TowerKind`
2. 增加 `towerInfo(...)` / `towerKindFromSlot(...)`
3. 新建派生塔类或扩展 `ElementTowers`
4. 在建塔、存档恢复、纹理选择、UI 卡片、商店皮肤相关逻辑中补齐分支
5. 确认 `GameSave.cpp` 对旧存档兼容

新增敌人元素或特性：

1. 扩展 `Element` 或 `EnemyTrait`
2. 更新 `Element.cpp`、`TypeChart.cpp`
3. 更新敌人资源选择和 UI 名称/颜色
4. 更新 `WaveManager` 生成逻辑和地图 modifier 支持

新增地图玩法：

1. 优先通过 `map_config.json` 数据驱动
2. `Map` 提供查询函数，不让 `Game` 直接解析 JSON
3. 如果影响建塔合法性，必须同步 `Game::canBuildAt`、提示文案、存档恢复校验

## 代码风格

- 使用 C++20，但保持课程项目可读性，不引入复杂模板或大框架。
- 当前风格是 `camelCase` 函数/变量、`PascalCase` 类型、枚举类 `enum class`。
- 优先使用 `std::vector`、`std::unique_ptr`、小 struct、明确 ownership。
- 头文件已有较多 Doxygen 风格注释；新增公共类/关键函数也应写简短说明。
- 复杂逻辑前可以加短注释，避免无意义逐行注释。
- 文件使用 UTF-8、CRLF、末尾换行，参考 `.editorconfig`。
- 项目 UI 文案基本是英文大写短句，继续保持一致。

## 修改边界

- 不要重写 `Game` 架构为 ECS 或引入新引擎。
- 不要随意移除 ImGui 初始化，部分代码仍依赖 ImGui IO 和后端。
- 不要直接编辑 `external/` 里的第三方源码，除非修依赖构建问题且用户确认。
- 不要把 Windows-only PNG 加载改成 SDL_image，除非同时更新 CMake 和说明。
- 不要破坏 `Config::load()` 缺文件自动生成默认配置的行为。
- 不要让坏存档导致崩溃；存档恢复必须能 fallback 到新游戏。
- 不要硬编码绝对路径。

## 验证清单

普通代码改动后至少运行：

```powershell
cmake --build build
```

涉及 JSON 时，检查：

- JSON 格式合法
- 缺字段时仍有合理默认值
- `Map.cpp` fallback 与 JSON 主配置不冲突

涉及 UI/输入时，检查：

- 鼠标点击区域和绘制区域一致
- `SDL_ConvertEventToRenderCoordinates` 后使用的是逻辑坐标
- 全屏/窗口逻辑展示不会改变点击命中
- 文本不溢出卡片、按钮和右侧面板

涉及资源时，检查：

- 文件已放入 `assets/`
- 加载路径已加入 `loadUiAssets`
- 释放路径已加入 `unloadUiAssets`
- 纹理为空时不崩溃

涉及存档时，检查：

- 新字段向后兼容
- 旧字段缺失时能默认处理
- 无效塔类型、非法格子、路径格、障碍格都不会恢复出坏对象

## 当前项目风险点

- `GameRender.cpp` 体量很大，渲染改动容易影响多个屏幕。修改前先定位具体 draw 函数。
- UI 是固定 1280x800 逻辑坐标设计，新增布局需考虑 `applyLogicalPresentation()` 后的逻辑坐标，而不是窗口真实像素。
- `BitmapFont` 不适合长文本和中文文本。
- 文档中部分中文可能存在历史编码乱码，源码和 JSON 以实际内容为准。
- `build/config.json`、`build/endless_save.json` 属于运行时状态，不要当作源配置长期依赖。

## 推荐工作方式

1. 先用 `rg` 找相关函数和资源名。
2. 先读 `Game.h` 中成员和声明，再读对应 `Game*.cpp`。
3. 小步修改，保持现有数据流：输入触发 Game 动作，玩法类更新状态，渲染只读状态。
4. 对用户已有改动保持尊重，不做 unrelated refactor。
5. 完成后说明改了哪些文件、如何验证、还有什么风险。
