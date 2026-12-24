# Elemental Monster TD - Player Introduction

## English

### Welcome

`Elemental Monster TD` is a fantasy tower defense game about elemental monster towers. Your goal is to defend the path, survive 10 waves, defeat powerful bosses, and earn the highest final rank possible.

You build monster towers on the map, use elemental advantages, upgrade your towers, capture weakened enemies, sell unnecessary towers, and prepare for upcoming waves with the wave preview panel.

### How to Start

Run:

```text
TowerDefencer-Windows.exe
```

On the main menu:

- Click `START` to play.
- Click `HELP` to read controls.
- Click `SETTINGS` to turn sound or fullscreen on/off.
- Click `QUIT` to exit.
- Choose a difficulty: `EASY`, `NORMAL`, or `HARD`.
- Choose a map: `MEADOW`, `RIVERBEND`, or `RUINS`.

### Goal

Win by surviving all 10 waves.

You lose if your lives reach 0.

Bosses appear on:

```text
Wave 5
Wave 10
```

Bosses are stronger than normal enemies and cannot be captured.

### Controls

Main menu:

| Input | Action |
|---|---|
| Mouse click | Select buttons, difficulty, and map |
| Enter | Start |
| H | Help |
| S | Settings |
| Esc | Quit |

Gameplay:

| Input | Action |
|---|---|
| 1 | Select Fire tower |
| 2 | Select Water tower |
| 3 | Select Grass tower |
| 4 | Select Electric tower |
| Left click empty cell | Build selected tower |
| Left click tower | Select tower |
| Left click enemy | Select enemy |
| E | Upgrade selected tower |
| X | Sell selected tower |
| C | Capture low-health normal enemy |
| N | Start next wave early |
| P or Esc | Pause |
| S | Settings |
| M | Sound on/off |
| Right click | Cancel selection |

Settings:

| Input | Action |
|---|---|
| M | Sound on/off |
| F | Fullscreen on/off |
| Esc | Back |

### Tower Types

| Tower | Element | Role |
|---|---|---|
| PYRO | Fire | High damage and splash damage after upgrades |
| AQUA | Water | Slows enemies |
| BUD | Grass | Poison and damage over time |
| SPARK | Electric | Fast attacks and chain damage |

Towers can upgrade to level 3:

```text
Lv1 -> Lv2: 8 XP + 90 gold
Lv2 -> Lv3: 20 XP + 150 gold
```

Select a tower and press `E` to upgrade it.

Select a tower and press `X` or click `SELL` to sell it. Selling returns part of the gold invested in that tower.

### Enemy Traits

| Enemy Element | Trait | Meaning |
|---|---|---|
| Fire | Fast | Moves quickly |
| Water | Tank | Has high HP and resists slow |
| Grass | Regen | Heals over time |
| Electric | Dodge | Can dodge attacks |

### Element Advantages

Basic elemental advantages:

```text
Fire > Grass
Water > Fire
Grass > Water
Electric > Water
```

Use the right tower element to deal more damage.

### Capture

Some normal enemies can be captured when their HP becomes low.

To capture:

1. Click a low-health normal enemy.
2. Press `C`.
3. A capture ball is consumed.

Bosses cannot be captured.

### Wave Preview

The wave preview panel shows information about the next wave:

- Wave number
- Enemy count
- Likely enemy elements
- Spawn speed
- Boss warning
- Current map rule

Use this information to prepare towers before the next wave begins.

### Maps

Each map changes both visuals and gameplay.

| Map | Effect |
|---|---|
| MEADOW | Grass towers are stronger, Grass enemies are tougher |
| RIVERBEND | Water towers are stronger, Water enemies are tougher |
| RUINS | Electric towers attack faster, Electric enemies move faster |

### Difficulty

| Difficulty | Description |
|---|---|
| Easy | More lives and easier enemies |
| Normal | Standard game balance |
| Hard | Fewer lives and stronger enemy pressure |

### Final Score

At the end of the game, you receive a score and rank.

Score is affected by:

- Base progress
- Remaining money
- Remaining lives
- Bosses defeated
- Number of towers built

Ranks:

```text
S, A, B, C, D
```

Efficient defense gives a better score.

### Distribution

To play the game, the folder must contain:

```text
TowerDefencer-Windows.exe
assets
```

Do not delete the `assets` folder.

---

## 中文

### 游戏简介

`Elemental Monster TD` 是一款元素怪兽塔防游戏。你的目标是在地图上建造怪兽塔，阻止敌人沿路线到达终点，撑过 10 波敌人，击败 Boss，并尽量获得更高评分。

游戏包含元素克制、塔升级、敌人特性、捕捉、卖塔、下一波预览、多地图、难度选择和音频反馈。

### 如何开始

运行：

```text
TowerDefencer-Windows.exe
```

主菜单中：

- 点击 `START` 开始游戏
- 点击 `HELP` 查看帮助
- 点击 `SETTINGS` 打开设置
- 点击 `QUIT` 退出
- 选择难度：`EASY`、`NORMAL`、`HARD`
- 选择地图：`MEADOW`、`RIVERBEND`、`RUINS`

### 游戏目标

坚持防守 10 波敌人即可胜利。

生命值归零则失败。

Boss 出现在：

```text
第 5 波
第 10 波
```

Boss 更强，且不能被捕捉。

### 操作方式

主菜单：

| 操作 | 作用 |
|---|---|
| 鼠标点击 | 选择按钮、难度和地图 |
| Enter | 开始 |
| H | 帮助 |
| S | 设置 |
| Esc | 退出 |

游戏中：

| 操作 | 作用 |
|---|---|
| 1 | 选择火系塔 |
| 2 | 选择水系塔 |
| 3 | 选择草系塔 |
| 4 | 选择电系塔 |
| 鼠标左键点击空地 | 建造当前选择的塔 |
| 鼠标左键点击塔 | 选中塔 |
| 鼠标左键点击敌人 | 选中敌人 |
| E | 升级选中的塔 |
| X | 卖掉选中的塔 |
| C | 捕捉低血量普通敌人 |
| N | 提前开始下一波 |
| P 或 Esc | 暂停 |
| S | 打开设置 |
| M | 声音开关 |
| 鼠标右键 | 取消选择 |

设置界面：

| 操作 | 作用 |
|---|---|
| M | 声音开关 |
| F | 全屏开关 |
| Esc | 返回 |

### 防御塔

| 塔 | 元素 | 作用 |
|---|---|---|
| PYRO | Fire | 高伤害，升级后有溅射 |
| AQUA | Water | 减速敌人 |
| BUD | Grass | 毒伤和持续伤害 |
| SPARK | Electric | 快速攻击和连锁攻击 |

塔可以升到 3 级：

```text
Lv1 -> Lv2: 需要 8 XP 和 90 金币
Lv2 -> Lv3: 需要 20 XP 和 150 金币
```

选中塔后按 `E` 升级。

选中塔后按 `X` 或点击 `SELL` 卖塔。卖塔会返还一部分投入的金币。

### 敌人特性

| 敌人元素 | 特性 | 说明 |
|---|---|---|
| Fire | Fast | 移动速度快 |
| Water | Tank | 血量高，抗减速 |
| Grass | Regen | 会回血 |
| Electric | Dodge | 有概率闪避攻击 |

### 元素克制

基础克制关系：

```text
Fire > Grass
Water > Fire
Grass > Water
Electric > Water
```

选择合适元素的塔可以打出更高伤害。

### 捕捉

普通敌人低血量时可以被捕捉。

捕捉方法：

1. 点击低血量普通敌人
2. 按 `C`
3. 消耗一个捕捉球

Boss 不能捕捉。

### 下一波预览

下一波预览面板会显示：

- 下一波编号
- 敌人数量
- 主要敌人元素
- 出怪速度
- 是否 Boss 波
- 当前地图规则

你可以根据这些信息提前调整建塔策略。

### 地图

不同地图会影响玩法：

| 地图 | 效果 |
|---|---|
| MEADOW | 草系塔更强，草系敌人更耐打 |
| RIVERBEND | 水系塔更强，水系敌人更耐打 |
| RUINS | 电系塔攻速更高，电系敌人速度更快 |

### 难度

| 难度 | 说明 |
|---|---|
| Easy | 生命更多，敌人更容易 |
| Normal | 标准难度 |
| Hard | 生命更少，敌人压力更大 |

### 评分

游戏结束后会显示分数和等级。

分数受这些因素影响：

- 基础进度
- 剩余金币
- 剩余生命
- 击败 Boss 数量
- 建塔数量

评级：

```text
S, A, B, C, D
```

防守越高效，分数越高。

### 文件要求

运行游戏时，文件夹中至少要有：

```text
TowerDefencer-Windows.exe
assets
```

不要删除 `assets` 文件夹，否则图片和音频无法正常加载。
