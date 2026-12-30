# 第 18 组的源码分工和协作记录

本轮基于 [原项目 e775d91](https://github.com/acidmelon/CppClassProject/tree/e775d91) 的根目录 `src` 开展。六个模块覆盖 45 个 C++ 实现文件和 35 个头文件。下表中的负责人对应模块维护分工，实际提交与平台审批按 GitHub 记录列示。

| 模块 | 负责人 | 源码文件数 | 功能分支 | PR | 原始导入 |
|---|---|---:|---|---|---|
| 01 主程序、存档和设置 | 陈博涵（组长） | 18 | feature/core-save | [#1](https://github.com/CBH-123/ElementalMonsterTD/pull/1) | CBH-123 |
| 02 地图、地形和波次 | 黄宸晖 | 7 | feature/world-waves | [#4](https://github.com/CBH-123/ElementalMonsterTD/pull/4) | goat10fcb |
| 03 防御塔、战斗和经济系统 | 李韩临 | 15 | feature/towers-combat | [#3](https://github.com/CBH-123/ElementalMonsterTD/pull/3) | Hanglingling |
| 04 敌人、首领和技能特效 | 刘思睿 | 12 | feature/enemies-skills | [#5](https://github.com/CBH-123/ElementalMonsterTD/pull/5) | acidmelon 提交，组长发起 PR |
| 05 界面、输入和商店 | 张传栋 | 14 | feature/ui-shop | [#2](https://github.com/CBH-123/ElementalMonsterTD/pull/2) | lawrencezcd |
| 06 渲染、字体和纹理 | 王子康 | 14 | feature/render-assets | [#6](https://github.com/CBH-123/ElementalMonsterTD/pull/6) | 组长 CBH-123 代为导入 |

## 协作顺序

1. 以 [97d632d](https://github.com/CBH-123/ElementalMonsterTD/commit/97d632d) 保存公共资源、依赖和构建配置。每个功能分支独立导入自己负责的代码，整合前按 Git 文件对象核对来源、遗漏和重复。
2. 六个模块的 PR 均以 `develop` 为目标。组长授权 Codex 执行集成检查，把修正作为新提交追加到对应模块，原始提交与后续改动分别保留。
3. 按组长授权，Codex 在验证通过后使用组长账号 CBH-123 对其他成员发起的 [#2](https://github.com/CBH-123/ElementalMonsterTD/pull/2#pullrequestreview-6560110508)、[#3](https://github.com/CBH-123/ElementalMonsterTD/pull/3#pullrequestreview-6560110880)、[#4](https://github.com/CBH-123/ElementalMonsterTD/pull/4#pullrequestreview-6560111187) 提交批准。评审依据、故障复现和复测结果见[代码评审记录](CODE_REVIEW.md)。
4. 六个模块依次合入 `develop`。核对 Git 文件树与本地通过测试的版本一致后，通过 `develop` 到 `main` 的发布 PR 交付。

## 各模块的技术要点

| 负责人 | 可从代码和测试复核的理解 |
|---|---|
| 陈博涵 | 异常处理不能撤销之前已经完成的赋值。配置先写副本，存档先写临时文件，只有完整操作成功后才替换旧状态。 |
| 黄宸晖 | 两个坐标同时按固定步长变化时，斜线路段可能永远到不了终点。必须验证路线并限制遍历步数。 |
| 李韩临 | 余额充足只满足了建塔的前置条件。塔成功进入列表后才应该扣款。 |
| 刘思睿 | 一次冲刺可能跨越多帧。用敌人 ID 记录命中对象，可防止重复扣血。 |
| 张传栋 | 界面应告诉玩家还差多少金币，交易层必须独立验证支付条件。 |
| 王子康 | 成功创建纹理不等于像素已正确上传。上传或设置混合模式失败时要释放纹理。 |

技术要点根据源码和复测整理。平台活动以各自的提交、PR 和审批记录为准。
