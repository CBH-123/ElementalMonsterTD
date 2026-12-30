# 第 18 组代码评审与复测记录

2026 年 12 月 30 日，我们以六个功能分支为单位复核了 80 个源文件的归属，检查了六条具体执行路径。组长陈博涵授权 Codex 执行代码阅读、故障复现、修正及重测。下列发现来自本轮检查，不是对早期口头讨论的逐字转录。

[初次静态检查及交叉评审安排](https://github.com/CBH-123/ElementalMonsterTD/blob/97d632d/docs/CODE_REVIEW.md) · [分工与提交人](TEAM.md) · [运行证据](VERIFICATION.md)

## 评审依据

三个由其他成员发起的 PR 通过检查后，由组长授权使用其 GitHub 账号 CBH-123 提交批准。以下链接指向具体的审批记录。组长发起的 PR 通过集成测试和文件树比对核验，测试与审批分开统计。

| PR | 审批对应的提交 | 复核内容 |
|---|---|---|
| [#2 界面与商店](https://github.com/CBH-123/ElementalMonsterTD/pull/2#pullrequestreview-6560110508) | [9b53264](https://github.com/CBH-123/ElementalMonsterTD/commit/9b53264) | 两个保存入口、交易金额和装备互斥 |
| [#3 防御塔与战斗](https://github.com/CBH-123/ElementalMonsterTD/pull/3#pullrequestreview-6560110880) | [d106cfe](https://github.com/CBH-123/ElementalMonsterTD/commit/d106cfe) | 工厂拒绝时不扣款，成功时只扣一次 |
| [#4 地图与波次](https://github.com/CBH-123/ElementalMonsterTD/pull/4#pullrequestreview-6560111187) | [3798fd6](https://github.com/CBH-123/ElementalMonsterTD/commit/3798fd6) | 异常路线回退，普通模式出怪与首领波次 |

## CR-01　无尽模式写入失败时保留原档

**复现**　在测试目录准备第 2 波的旧存档，锁定文件，模拟保存第 5 波的进度。原实现没有向调用方返回写入结果。按 X 和点击 Save & Exit 两种情况下，旧程序都会退出弹窗。

**修正**　[主程序和存档 #1](https://github.com/CBH-123/ElementalMonsterTD/pull/1)、[按键处理 #2](https://github.com/CBH-123/ElementalMonsterTD/pull/2) 和 [弹窗 #6](https://github.com/CBH-123/ElementalMonsterTD/pull/6) 共用 `trySaveAndExit()`。[GameSave.cpp](../src/game/GameSave.cpp) 先写同目录临时文件，检查写入和关闭结果，再替换旧档。失败时清理临时文件并显示可重试提示。

**复测**　两条入口各检查三项。首次失败保留旧文件与当前弹窗，解除文件占用后重试成功并返回菜单，重载后恢复第 5 波、160 金币及一座二级火塔。

## CR-02　异常路线必须在有限步内结束

**复现**　从 (1,1) 向 (3,2) 同时递增两个坐标会经过 (2,2) 和 (3,3)，错过终点。原版在 3.5 秒的测试期限内没有返回。

**修正和验证**　[Map.cpp](../src/world/Map.cpp) 检查坐标范围、重复点和路段方向，保留合法的地图外出入口。发现无效拐点即回退到对应内置地图，并限制路径生成的最大步数。斜线路段、缺失拐点和重复点分别在 Meadow、Riverbend 和 Ruins 上通过回退检查。普通模式逐波检查了出怪数，首领分别在第 5、10 波出现一次。

## CR-03　建塔失败不扣款

**复现和修正**　[GameCombat.cpp](../src/game/GameCombat.cpp) 原先在工厂创建前扣费。测试注入界面不会产生的塔类型 99，复现了空返回值导致扣款的问题。将扣费移到塔加入容器之后。

**复测**　工厂拒绝时塔列表和余额保持原状。通过键盘和鼠标放置两座正常塔后，余额恰好减去火塔和水塔的价格。

## CR-04　冲刺去重

[敌人与技能 #5](https://github.com/CBH-123/ElementalMonsterTD/pull/5) 的 [GameCombatAgate.cpp](../src/game/combat/GameCombatAgate.cpp) 用敌人 ID 记录本次冲刺的命中对象。分别以 1/60 秒和 0.05 秒步长执行连续两帧。两组测试都只登记一个 ID，第二帧血量不再下降。保留现有去重逻辑。测试检验单目标重复命中，不延伸到全部边缘碰撞场景。

## CR-05　购买前显示余额差额

[商店界面](../src/game/rendering/GameRenderMenus.cpp) 对未拥有且余额不足的皮肤显示还差多少金币。[交易层](../src/systems/ShopSystem.cpp) 仍负责最终余额检查。测试覆盖少一枚金币、正好够买、同类皮肤互斥及切回已购皮肤免费四项。另检查了[零余额时的实际画面](evidence/shop.png)。

## CR-06　纹理上传失败时释放资源

[Renderer.cpp](../src/render/Renderer.cpp) 在上传像素或设置混合模式失败时销毁纹理并返回空指针。测试在链接阶段拦截 `SDL_UpdateTexture`，对真实标题图模拟一次上传失败。原版仍返回对象，修正版返回空指针。正常渲染路径通过商店与战斗画面交叉核对。

## 结论

六个功能 PR 的合并结果为 [1c885a1](https://github.com/CBH-123/ElementalMonsterTD/commit/1c885a1)。其 Git 文件树与本地受测版本一致。全部 34 项检查通过，详见[测试日志](evidence/results.txt)。
