# 实际验证记录

开发时间为2026-10-18约03:42–04:25 UTC，总预算45分钟。所有工作在当前目录和分支完成，未使用其他模型或代理。Evidence/*.log.gz 是实际日志压缩归档，excerpt.txt 是对应摘录，manifest记录原日志SHA256。早期失败日志也保留。独立资产回读只加载/编译，不保存。文本摘录统一LF换行，原始压缩日志保持原字节。

## 已执行及证据分层

| 层次 | 证据 | 结果与边界 |
|---|---|---|
| 静态交付检查 | delivery-check.json | 公共保护文件、TASK、scope、基线未修改；七个uasset为真实二进制包；git diff --check成功 |
| C++增量编译 | Build7.log、Build10.log | 用户指定三模块构建成功；Build7包含最终功能，Build10包含最终测试夹具。不是完整Target/Cook/打包 |
| 资源落盘 | asset-authoring.json | 七个指定uasset保存成功；公共体验注册链保留 |
| 独立回读/蓝图编译 | ReadbackFinal.log、asset-readback.json | 五个蓝图编译成功；七行配置、Registry、Host/Toast树与图、两个体验引用检查成功 |
| C++自动化 | AutomationFinalPass.log、automation.json | 3/3成功，0 failed、0 warnings；时间窗0/4/8/12、4.5及超边界、四档存活计数、死亡/自杀/环境、独立玩家、同时两类、监听去重；乱序3/2/1、替换、其他类别保留、代际失效、缺失行与坏时长回退 |
| 实际Widget自动化 | AuthoredWidgetFallbackAndLifecycle | 真实保存的Host BP通过Create Widget图创建Toast；缺失图标/音效保留正确文字并隐藏图标；RemoveFromParent生效，后续提示继续；销毁清队列/计时器，重建无旧项。这是Editor单元世界，不是多人旅行压力测试 |
| 公共助攻回归 | RulesAndIsolation | 未修改AssistProcessor收到两人伤害及击杀后仅给非击杀者一次助攻，死者历史清理；非完整计分板回归 |
| 单机真实伤害链 | Standalone.log | CombatProbe应用现有步枪GE，经过真实ASC/HealthSet/死亡/计分/荣誉/Toast；nullrhi/nosound，非人工开枪 |
| 专服+两客户端 | FinalDedicated*.log | 两连接成功；服务器5次实际敌方死亡；2/3/4/5荣誉仅获奖客户端B呈现；A及专服零UI呈现。nullrhi/nosound |
| Listen Server+远端 | FinalListenHost/Client.log | 本地及远端各5次实际击杀；各自收到2/3/4/5，Host仅PlayerState_0，客户端仅PlayerState_9。nullrhi/nosound |
| Control Points | FinalControlPoints.log | 实际伤害到2/3/4/5 Toast链路成功；L_Expanse仅验证体验加载/荣誉接入，未验证据点布局/夺点得分 |
| 多人交叉断言 | Finalruntime-assertions.json | 14项通过，含目标身份及非获奖者零呈现；不是视觉证明 |
| 渲染+正常武器输入端到端 | AimFireVerified.log、fire-toast-1-*.png | AimFireProbe 2安排敌方位置并暂停bot交火，只按正常武器输入；实际18点弹丸伤害，Elimination分数1到2，明确weapon-input kills=2 goal=2；真实双杀Toast。截图可见名称/图标/比分/公共击杀播报，记录进入、显示、离场附近及移除。不是人工鼠标操作 |
| 音频组件 | AimFireVerified.log | 行配置MetaSound的AudioComponent playing=1；证明播放请求及组件运行，没有主观聆听音色/响度 |
| 渲染5连杀 | VisualStandalone2.log、double-elimination.png、killing-spree.png | CombatProbe真实伤害至界面；可辨识名称/图标及正常HUD |

## 重复执行

从项目根目录执行用户给定三模块Build.bat命令。资源脚本：

```powershell
./Development/Accolades/run_editor_python.ps1 -Script Development/Accolades/build_assets.py
./Development/Accolades/run_editor_python.ps1 -Script Development/Accolades/readback_assets.py
```

自动化：UnrealEditor-Cmd.exe <项目绝对路径> -unattended -nullrhi -nosound -NoSourceControl -ddc=NoZenLocalFallback -ExecCmds="Automation RunTests Lyra.Accolades" -TestExit="Automation Test Queue Empty" -ReportExportPath=<项目>/Saved/Accolades/AutomationFinalPass。另设项目内LocalDataCachePath与abslog。正常Editor自动化不要加NoShaderCompile。

多人矩阵的完整命令见run_network_matrix.ps1及Evidence/Final-processes.json，完成后执行python Development/Accolades/check_runtime_logs.py Final。脚本并发启动；慢机器应等待服务器日志IpNetDriver listening on port 7787/7788再启动客户端。本次Listen客户端过早连接退回前端，待服务器就绪以相同命令重启成功；失败日志保留为FinalListenClient-backup。脚本不会自动停止进程，结束后按保存PID停止。

渲染武器输入复现：UnrealEditor-Cmd.exe <项目> /ShooterMaps/Maps/L_Expanse?Experience=B_ShooterGame_Elimination?NumBots=8 -game -unattended -windowed -ResX=1280 -ResY=720 -ExecCmds="Lyra.Accolades.AimFireProbe 2"，另设项目DDC与abslog；不要加nullrhi/nosound。等待体验及两个敌人死亡。capture_window.ps1只捕获指定游戏进程窗口；watch_animation.ps1 -ProcessId <PID> -Log <日志> -FinalCount 1自动截图。

人工补充验收：正常体验相邻4.5秒内击杀2/3/4，存活至5/10/15/20；4杀后死亡再杀1；自杀、环境死亡、两玩家交错；专服/Listen逐玩家触发；测试副本去除可选素材/坏时长；退出再进入；完整比赛观察助攻、计分板与胜负。

## 失败、修正和未验证

- 第一轮自动化加NoShaderCompile，引擎EditorAnalyticsSessionSummary使用未初始化GShaderCompilerStats触发Null assigned to TNotNull，测试未运行。移除后成功，保留Automation.log。
- UnrealEditor.exe图形入口尝试完整Target构建，FailedDueToEngineChange退出；未改引擎。改用UnrealEditor-Cmd.exe普通game渲染成功，保留VisualStandalone.log。
- 真实伤害夹具使公共同名静态标签遇到unity合并冲突，模块bUseUnity=false后成功；公共AssistProcessor未改。
- Widget夹具先后因LocalPlayer Outer不正确、DummyWorld未登记Controller而失败；修正Engine Outer、Viewport与World.AddController后最终3/3通过。AutomationComplete/Verified失败日志保留。
- 首次AimFireProbe被bot交火干扰，目标死亡未全归玩家；隔离交火后一轮目标3只得到2次本人有效击杀，随后结束。最终AimFireVerified目标2完整完成2次本人正常武器击杀；三轮日志保留，不将早期死亡数冒充本人击杀。
- nullrhi对局含公共Niagara/音频及EditorToolset Python初始化错误；未声称完整对局无警告。

未完成运行验证：分屏；实际高延迟/丢包/慢磁盘；大量反复重生、HUD重建、退出重进及跨地图旅行；完整比赛胜负及助攻计分板回归；人工鼠标瞄准；10/15/20档多人实战（这三档仅自动化规则及资产验证）；主观音频听感；完整Target/Cook/打包。截图证明提示出现及随后消失，抓取延迟未保证捕获淡入淡出的中间帧，过渡动画尚未逐帧验证。异步乱序、缺失资源、HUD重建已做上述自动化，不能替代全部运行压力场景。无刻意留空的功能交付项。
