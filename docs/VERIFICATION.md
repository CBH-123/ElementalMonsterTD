# Windows 构建与测试记录

2026 年 12 月 30 日在 Windows x64、MinGW-w64 GCC 15.2、CMake、Ninja 下构建 Release。六个模块合入 [develop 的整合提交 1c885a1](https://github.com/CBH-123/ElementalMonsterTD/commit/1c885a1) 后再次运行检查，34 项全部通过。原配置回归数据与早期构建细节见[首轮记录](https://github.com/CBH-123/ElementalMonsterTD/blob/285a04d/docs/VERIFICATION.md)。

| 范围 | 通过数 | 核对内容 |
|---|---:|---|
| 配置回归 | 10 / 10 | 字段回退、类型和范围、缺失文件、保存后重载 |
| 游戏集成 | 21 / 21 | 商店、波次、建塔、冲刺、渲染、存档和两张 PNG 截图 |
| 路线异常 | 3 / 3 | 非法斜线、无效拐点、重复路点 |

[34 项输出日志](evidence/results.txt) · [代码评审](CODE_REVIEW.md) · [配置修正的人工判断](AI_INTERACTION.md)

## 复测方法

在含完整源文件的项目根目录用 PowerShell 运行。下列命令使用仓库内的依赖。关闭 SDL 预编译头可以避免中文目录中的绝对路径解析问题。

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_DISABLE_PRECOMPILE_HEADERS=ON -DFETCHCONTENT_FULLY_DISCONNECTED=ON
cmake --build build --parallel 6
.\tests\run-config.ps1
.\tests\run-integration.ps1 -ReuseBuild
```

修改源文件后先重新构建，或直接运行 `.\tests\run-integration.ps1`。检查程序重新链接当前构建目录里的游戏对象和静态 SDL3，以测试入口替换游戏的 main。测试目录独立，测试通过临时档案验证异常输入、锁定旧存档及重试行为，不读写玩家档案。

## 两轮反馈

1. 配置读取修正前 10 项通过 6 项。改为校验副本后，非法金币不再导致音量和全屏状态被部分覆盖，10 项全部通过。
2. 新增的游戏检查在修正前通过 13 项，失败 4 项，另有异常路线进程超时。修正后，已通过的两个保存失败场景各继续执行重试和重载两项检查，游戏检查共通过 21 项，三张地图的回退用例也都通过。两轮执行的断言数不同。

## 运行包与画面

将 Windows 包解压到独立目录，仅保留系统目录作为 PATH。程序持续运行 6 秒，生成包含 audio、game、shop 的 config.json，随后由测试程序结束进程。资源和三份 MinGW 运行库已随包提供。

战斗和商店截图来自 SDL 虚拟视频驱动和软件渲染器。测试模拟键鼠操作，检查普通模式的第一波战斗。首领波次另由波次系统测试验证。检查范围限于记录中的场景，不等同于真人完整通关或真实设备音效测试。

![第一波战斗中的火塔和水塔](evidence/battle.png)

![零余额下显示购买差额](evidence/shop.png)

整合提交对应的 Git 文件树为 `010555ab612e0df08e733b9ae2db588aecd4f11e`。Windows 压缩包对应的 SHA-256 为 `33fc8b2fb74bf3259cca5a5cc1aa1d78b8362295aa54aa41f5c14fd2fe323e90`。
