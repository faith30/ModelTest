# 实际验证记录

本记录只证明明确执行的项目。`Evidence/*.log.gz` 是实际日志压缩归档，`.excerpt.txt` 是便于审阅的对应摘录，manifest 记录原始日志 SHA256。`asset-readback.json` 来自独立进程，只回读与编译，不保存。

## 已执行

| 层次 | 命令/证据 | 结果与边界 |
|---|---|---|
| C++ 增量编译 | 用户给定 Build.bat LyraEditor Win64 Development，`-Module=LyraGame+LyraEditor+ShooterCoreRuntime`；Build4.log | 成功。包含新增 Relay、Toast、规则与队列自动化和 CombatProbe。不是完整 Target、Cook 或打包 |
| 资源落盘 | `run_editor_python.ps1 -Script Development/Accolades/build_assets.py`；asset-authoring.json | 七个指定 uasset 已保存；未修改公共体验资源 |
| 独立资产回读、蓝图编译 | `run_editor_python.ps1 -Script Development/Accolades/readback_assets.py`；asset-readback.json | 五个蓝图编译成功；七行名称/时长/素材可解析；Registry 类型/数据源、Host/Toast 树、两个体验引用读取成功 |
| C++ 自动化 | UnrealEditor-Cmd 项目 `-unattended -nullrhi -nosound -ExecCmds="Automation RunTests Lyra.Accolades" -TestExit="Automation Test Queue Empty"`；automation.json、Automation2.log | 2/2 成功，0 warnings。规则、边界、重置、隔离、监听去重与异步回调乱序/替换/失效代际 |
| 单机真实伤害链 | `L_Expanse?Experience=B_ShooterGame_Elimination`，`-game -nullrhi -nosound -ExecCmds="Lyra.Accolades.CombatProbe 5"`；Standalone.log | 5 个真实敌方 bot 死亡，双杀与 5 连杀的 server award 和最终 W_AccoladeToast 创建日志。非手动射击；不证明视觉/声音 |
| 专服 + 两客户端 | 服务器 `L_Expanse?Experience=B_ShooterGame_Elimination?NumBots=8 -server -port=7787`；两个客户端 `127.0.0.1:7787 -game`；Dedicated*.log | 两连接登录成功，5 次实际步枪效果击杀，2/3/4/5 荣誉仅获奖客户端 B 呈现；客户端 A 和专服零呈现日志。均 nullrhi/nosound |
| Listen Server + 客户端 | Host `L_Expanse?listen?Experience=B_ShooterGame_Elimination?NumBots=8 -game -port=7788 -ExecCmds="Lyra.Accolades.CombatProbe 5 0,Lyra.Accolades.CombatProbe 5 1"`；客户端 `127.0.0.1:7788 -game` | 本地玩家及远端各 5 次实际击杀，Host 仅呈现自己的 PlayerState_0，远端仅呈现自己的 PlayerState_9；均获得 2/3/4/5 荣誉。nullrhi/nosound |
| Control Points | `L_Expanse?Experience=B_LyraShooterGame_ControlPoints?NumBots=8 -game -ExecCmds="Lyra.Accolades.CombatProbe 5"`；ControlPoints.log | 真实伤害到 2/3/4/5 荣誉 Toast 链路成功。该地图未验证据点布局或夺点得分；验证体验与荣誉接入 |

所有上述 Editor 命令均指定项目内 DDC、`-NoSourceControl -ddc=NoZenLocalFallback`。资源命令可使用 `-NoShaderCompile`；正常 Editor 自动化启动必须移除此开关（见下）。

## 实际遇到的环境/工具失败

- 第一轮自动化正常 Editor 启动加 `-NoShaderCompile`，在引擎 EditorAnalyticsSessionSummary 访问未初始化的 GShaderCompilerStats 时发生 `Null assigned to TNotNull`，尚未执行测试。移除开关后两个测试通过。保留 Automation.log。
- UnrealEditor.exe 图形入口自动尝试完整 Target 构建并因 `FailedDueToEngineChange` 退出；未修改引擎。改用 UnrealEditor-Cmd.exe 的普通 `-game` 渲染启动进行后续尝试。保留 VisualStandalone.log。
- 原生 Python 工具第一次调用存在 API 命名差异，逐项修正后已成功保存并独立回读。不是用生成脚本代替资源。
- nullrhi 普通对局日志含公共 Niagara/音效及 EditorToolset Python 初始化错误；真实死亡、荣誉与 Widget 创建仍有独立日志证据。没有把这些日志写成无警告完整对局通过。

## 待完成/未验证（持续更新）

正在尝试真实渲染窗口。尚未证明最终视觉、入退场动画和音频听感；未执行手动瞄准射击；未完整回归助攻计分、比分/计分板；未在运行中模拟所有慢加载/缺失资源组合、反复 HUD 重建、分屏、重生/退出再进体验；未执行打包或完整 Target 构建。已有源码处理不等同于这些场景运行通过。

## 人工复现

1. 构建三模块，编辑器打开 Elimination 或 Control Points 体验，确认 StandardHUD 正常。
2. 同一玩家在相邻不超过4.5秒内击杀敌人，观察2/3/4提示，3杀应替换2杀；连续生存击杀至5/10/15/20。
3. 4次击杀后死亡再杀1次，不应出现5连杀。自杀、环境死亡及两玩家交错击杀分别复测。
4. 建立专服两客户端和 Listen Server；分别在各获奖者窗口观察，仅该玩家 HUD 播放。
5. 将可选图标/音效暂时设为空、时长设0（测试副本或测试后还原），继续触发有效行；不应堵塞。退出体验再进入，检查无旧提示。
6. 正常打完整一局并观察助攻、击杀播报、比分/计分板与胜负流程。不要将 CombatProbe 当作瞄准/武器输入测试。
