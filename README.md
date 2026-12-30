# Elemental Monster TD

`Elemental Monster TD` 是一个使用 **C++20 + SDL3** 实现的元素怪物塔防游戏。玩家在网格地图上建造不同元素的怪物塔，阻止敌人沿固定路线前进，并通过元素克制、塔进化、捕获、Boss 技能、地形加成、障碍物清理、商店皮肤、无尽存档和结算评分来完成防守。

项目定位是课程作品和可运行游戏原型。当前版本强调完整玩法闭环、清晰模块划分、资源管理、存档读写、图形/音频反馈和可维护的 C++ 架构。

## 课程协作记录

[小组分工和评审流程](docs/TEAM.md) · [AI 沟通、人工判断和代码迭代](docs/AI_INTERACTION.md) · [代码评审](docs/CODE_REVIEW.md) · [构建记录和实际运行截图](docs/VERIFICATION.md)

本轮从 [原项目 e775d91](https://github.com/acidmelon/CppClassProject/tree/e775d910172669b25053655c04dee9709758a5d7) 导入六个模块。第 18 组维护 80 个源文件，六个功能 PR 合入 develop。完整工程通过 10 项配置、21 项游戏集成和 3 项异常路线检查。

[六个 PR 的分工与入口](docs/TEAM.md) · [34 项实测输出](docs/evidence/results.txt) · [GitHub 合并记录](https://github.com/CBH-123/ElementalMonsterTD/pulls?q=is%3Apr+is%3Amerged)

## 运行环境

- 操作系统：Windows
- 语言标准：C++20
- 构建工具：CMake
- 图形/输入：SDL3
- UI 辅助：ImGui
- JSON：nlohmann-json
- 图片读取：Windows GDI+
- 音频：SDL3 WAV 音频接口

`external/` 中已经包含项目依赖源码。构建时优先使用系统包，其次使用本地 `external/`，最后才尝试在线获取。

## 构建与运行

在项目根目录执行：

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_DISABLE_PRECOMPILE_HEADERS=ON -DFETCHCONTENT_FULLY_DISCONNECTED=ON
cmake --build build --parallel 6
```

运行：

```text
build\TowerDefencer-Windows.exe
```

构建完成后，CMake 会把 `assets/` 复制到输出目录，并在 Windows 下复制需要的运行时 DLL。

## 目录结构

```text
src/
  app/                 程序入口
  core/                元素、配置、类型克制等核心基础代码
  entities/            敌人、塔、元素塔实现
  game/                游戏主流程和高层协调
    combat/            投射物、特效、Boss、Agate 等战斗子流程
    rendering/         地图、单位、HUD、菜单、覆盖层等渲染 pass
    scene/             屏幕状态和覆盖层返回状态
    state/             一局游戏的运行状态和视觉状态
    ui/                UI 坐标布局、点击测试和小型数学 helper
  render/              SDL 绘制封装和位图字体
  resources/           纹理、音频、字体和资源管理器
  shop/                商店皮肤定义
  systems/             波次、捕获、分数、经济、商店、塔工厂等系统
  world/               地图、路线、地形、障碍物和地图配置
assets/
  data/                JSON 配置
  images/              地图、塔、敌人、Boss、UI、特效和皮肤贴图
  audio/               音乐和音效
external/              第三方依赖源码
```

## 核心模块

### Game

`Game` 是顶层协调类，负责 SDL 生命周期、主循环、输入分发、屏幕切换、资源对象持有和各系统调用。实现按职责拆分：

- `Game.cpp`：初始化、主循环、场景切换、计分和标题状态
- `GameInput.cpp`：键盘、鼠标、菜单、设置、商店、图鉴和游戏内点击
- `GameCombat.cpp`：主战斗更新、建塔、选择、捕获、进化和出售
- `game/combat/`：投射物命中、特效生命周期、Boss 技能、Agate 冲刺
- `GameSave.cpp`：无尽模式存档读写
- `GameShop.cpp`：商店购买、装备和皮肤货币

### 渲染层

`game/rendering/` 按渲染对象拆分：

- `GameRender.cpp`：一帧总渲染入口和 pass 顺序
- `GameRenderWorld.cpp`：地图和地图边框
- `GameRenderTowers.cpp`：塔、塔死亡残影
- `GameRenderEnemies.cpp`：敌人、Boss、血条和特质标识
- `GameRenderProjectiles.cpp`：投射物和 Agate 冲刺角色
- `GameRenderEffects.cpp`：受击、捕获、升级、闪电链、终极技能覆盖层
- `GameRenderHud.cpp`：HUD、建造栏、右侧命令面板、波次提示
- `GameRenderMenus.cpp`：主菜单和商店
- `GameRenderOverlays.cpp`：暂停、设置、帮助、教程、图鉴、结算界面
- `GameRenderHelpers.*` / `GameRenderStyle.*`：通用绘制和风格文本

渲染拆分只改变代码组织，不应改变 UI 坐标、颜色、文案或绘制顺序。

### 资源系统

`ResourceManager` 组合多个资源管理器：

- `TextureManager`：加载和释放所有 SDL_Texture，提供地图、塔、敌人、Boss、投射物、特效和 official 动画帧查询
- `AudioManager`：加载音乐/音效、播放反馈、维护音量和静音状态
- `FontManager`：管理字体资源

### 玩法系统

- `WaveManager`：波次生成、Boss 波、教程波和无尽波
- `CaptureSystem`：低血量普通敌人的捕获判定
- `ScoreSystem`：结算分数、评级和商店货币奖励
- `EconomySystem`：出售价值等经济计算
- `ShopSystem`：皮肤购买和装备逻辑
- `TowerFactory`：根据塔类型和地图格子创建具体塔对象
- `SkinRuntime`：查询每种塔当前装备的皮肤，official 皮肤优先

## 当前玩法

- 普通模式：防守 10 波敌人，第 5 波和第 10 波为 Boss 波
- 无尽模式：普通波次之后继续推进，并支持保存/读取
- 教程模式：使用独立教学地图和较低难度资源配置
- 多地图：Meadow、Riverbend、Ruins，以及 Tutorial
- 元素塔：Fire、Water、Grass、Electric
- 特殊技能：Agate 一次性沿道路反向冲刺
- 塔进化：普通元素塔可升级到 3 级
- official pixel 皮肤：使用序列帧攻击动画，并按进化阶段切换贴图
- 闪电链：Electric 塔连锁命中时绘制链条贴图
- 地形与障碍物：地图格子提供不同加成，障碍物可消耗金币清理
- 商店：使用结算奖励购买和装备皮肤
- 设置：支持音乐、音效和总音量滑条，图标可点击开关

## 操作说明

主菜单：

| 操作 | 作用 |
|---|---|
| Enter | 开始游戏 |
| T | 教程模式 |
| G | 图鉴 |
| O | 商店 |
| H | 帮助 |
| S | 设置 |
| 1 / 2 / 3 | 选择 Easy / Normal / Hard |
| 4 / 5 / 6 | 选择地图 |
| Esc | 退出 |

游戏中：

| 操作 | 作用 |
|---|---|
| 1 | 选择 Fire 塔 |
| 2 | 选择 Water 塔 |
| 3 | 选择 Grass 塔 |
| 4 | 选择 Electric 塔 |
| 5 | 选择 Agate 技能 |
| 鼠标左键点击空地 | 建造当前选择 |
| 鼠标左键点击塔 | 选中塔 |
| 鼠标左键点击敌人 | 选中敌人 |
| 鼠标左键点击障碍物 | 查看/清理障碍物 |
| E | 进化选中的塔 |
| X | 出售选中的塔 |
| C | 捕获低血量普通敌人 |
| N | 提前开始下一波 |
| G | 打开图鉴 |
| S | 打开设置 |
| P 或 Esc | 暂停 |
| M | 总静音开关 |
| 鼠标右键 | 取消选择 |

暂停和结算：

| 操作 | 作用 |
|---|---|
| P 或 Esc | 暂停/继续 |
| R | 重新开始 |
| H | 帮助 |
| G | 图鉴 |
| S | 设置 |
| 结算后 Enter / R | 重试 |
| 结算后 Esc | 返回主菜单 |

## 元素系统

主要元素：

- Fire
- Water
- Grass
- Electric

基本克制方向：

- Fire 克制 Grass
- Water 克制 Fire
- Grass 克制 Water
- Electric 克制 Water

具体倍率由 `TypeChart` 管理，并在图鉴中展示。

## 存档与配置

- `config.json`：保存难度、地图、音量、全屏、商店货币、皮肤拥有和装备状态
- `endless_save.json`：保存无尽模式波次、玩家资源、地图、障碍物清理状态和塔数据
- `assets/data/map_config.json`：地图路线、地形、障碍物和地图规则配置

运行时视觉对象、投射物、粒子和临时特效不会写入存档。

## 验证方式

常用构建验证：

```powershell
cmake --build build
```

建议手动回归流程：

1. 启动程序并进入主菜单。
2. 切换难度、地图、商店、图鉴、帮助和设置。
3. 开始普通模式，建造四种元素塔并升级。
4. 测试 official 皮肤的建造卡片、塔贴图和攻击动画。
5. 测试 Electric 闪电链效果。
6. 触发 Boss 技能和塔死亡残影。
7. 测试无尽模式保存和读取。
8. 完成或失败后查看结算评分和商店货币。

## 架构原则

- 资源加载和释放集中在 `resources/`
- 游戏状态集中在 `game/state/`
- 输入、战斗、渲染、存档和商店按文件拆分
- 渲染拆分不得改变 UI 视觉表现
- 玩法规则优先放在 systems/entities/world，而不是堆入渲染代码
- JSON 配置用于可调数据，避免把地图和资源参数硬编码到主流程中
