# 构建与测试记录

2026 年 12 月 24 日在 Windows x64 上验证。完整工程来自原项目 e775d91 的公共文件和六份源码，叠加组长分支的配置修正。测试使用本地整合副本，[PR #1](https://github.com/CBH-123/ElementalMonsterTD/pull/1) 仍按模块独立提交。

## 配置回归测试

使用相同的 [ConfigRegression.cpp](../tests/ConfigRegression.cpp)，分别链接原始 Config 和修正后的 Config。测试通过临时目录读写，不读取玩家存档。

| 测试条件 | 预期 | 原版 | 修正版 |
|---|---|---|---|
| 配置文件缺失 | 创建默认文件 | 通过 | 通过 |
| 合法配置 | 恢复音量、窗口状态和金币 | 通过 | 通过 |
| 金币为字符串 | 保留读取前全部设置 | 失败 | 通过 |
| 金币为 4294967296 | 拒绝超范围输入 | 失败 | 通过 |
| 金币为 0.5 | 拒绝非整数输入 | 失败 | 通过 |
| 皮肤拥有表为数组 | 拒绝结构错误，保留静音状态 | 失败 | 通过 |
| 音量越界、金币为负数 | 音量限制在 0 到 1 之间，金币不低于零 | 通过 | 通过 |
| 仅指定金币 | 保留原音量 | 通过 | 通过 |
| JSON 语法错误 | 保留当前配置 | 通过 | 通过 |
| 保存后重载 | 恢复保存的金币 | 通过 | 通过 |

修正前通过 6 项，进程返回 1。修正后通过 10 项，返回 0。异常输入出现拒绝日志符合预期。详见[组长的处理决定和复现输入](AI_INTERACTION.md)。

## 在完整源码目录复测

使用 C++20、MinGW-w64 GCC 15.2.0、CMake 与 Ninja。将编译工具加入 PATH 后，在包含全部六个模块和 external 依赖的根目录运行下列 PowerShell 命令。单独的 01 号分支缺少 Map.h、ShopSkin.h 等依赖。

```powershell
.\tests\run-config.ps1
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_DISABLE_PRECOMPILE_HEADERS=ON -DFETCHCONTENT_FULLY_DISCONNECTED=ON
cmake --build build --parallel 6
Set-Location build
.\TowerDefencer-Windows.exe
```

第一次构建时，SDL 预编译头引用中文目录下的绝对路径，编译器无法找到 SDL_internal.h。关闭预编译头后同一目录完成编译和链接，未修改第三方 SDL 源码。

## 启动与战斗验证

1. 将 Windows 运行包解压到干净目录，限制 PATH 只包含 Windows 系统目录。正式可执行文件运行 6 秒并生成 config.json，随后由测试程序结束进程。压缩包包含游戏、三个 MinGW 运行库和资源文件。
2. 另将同一组游戏目标文件链接到测试程序，在 SDL 软件渲染下模拟回车进入普通模式、选择并建造两座塔、按 N 开始波次。测试程序从渲染器读取帧画面，发送退出事件后正常返回 0。
3. 战斗画面可见 Meadow 地图、火塔和水塔、沿路移动的敌人及第 1/10 波信息。截图来自本地运行。测试未启用真实显示设备和音频，未覆盖完整通关、Boss 技能、所有皮肤及无尽续玩。

### 主菜单

![本地渲染的主菜单](evidence/menu.png)

### 普通模式第一波

![火塔与水塔防守第一波敌人](evidence/battle.png)

其他功能的测试安排参见 [TEST_PLAN.md](../TEST_PLAN.md)，未执行用例不计入通过数。
