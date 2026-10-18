# 验证记录

入口：`/ShooterExplorer/Maps/L_InventoryTestMap`。命令封装见 `run.ps1`（在工程根执行）。所有运行均使用本次重新构建的项目模块，不以起始 DLL 作为证据。

| 层次 | 实际结果 | 证据 |
| --- | --- | --- |
| 静态检查 | `git -c core.whitespace=cr-at-eol diff --check` 通过；未修改 TASK、scope、基线验证记录及公共背包/武器实现 | Git diff |
| C++ 编译 | LyraGame + LyraEditor + ShooterCoreRuntime 模块构建通过 | Evidence/Build.log |
| 蓝图编译、独立回读 | 14 个交付蓝图在独立 Editor-Cmd 进程加载并编译；配置、引用及三个场景对象回读 | asset-readback.json，Evidence/Readback.log（最终回读） |
| 原生自动化 | `Lyra.Explorer.Interaction.AuthorityAndTargets` 通过，无测试警告。覆盖 Actor/组件、距离/遮挡/转向、模板事务、重复领取、无效目标能力句柄、目标 ASC 接收事件及自定义字段 | Automation/index.json，Evidence/Automation.log |
| 单机实际运行 | Standalone PIE 完成 F 拾取 Rock/Pine、Tab 开关、打开期间新增、关闭重开；使用地图原尺寸物品。初始 Rifle 保留，最终有 Rifle/Rock/Pine 三条 | pie-singleplayer.json，Evidence/Singleplayer.log |
| 多人实际运行 | 一个 Dedicated Server + 两个客户端，在同一 Editor 进程中通过真实 NetDriver 连接；经 PlayerController/Enhanced Input 注入 F/Tab。两客户端瞄准同一物品后仅一个服务器成功；两个客户端最终分别持有 Rock 与 Pine，本人复制内容一致；打开期间刷新，重开不重复发物品；交互及拾取能力各仅一份 | pie-multiplayer.json，pie-checks.json，Evidence/Multiplayer.log |

多人竞争测试使用临时放大的测试物品碰撞体来稳定无人值守瞄准（只改 PIE 世界，不保存地图）；单机测试使用默认尺寸。原始输入从 PlayerController 注入，经过实际 Enhanced Input 映射与 GAS，不是直接调用入包函数。多人日志中 TestID_Rock 与 TestID_Tree 各播报一次，重复开关背包没有重复播报；初始武器可能在 HUD 建立后到达，故单独出现 Rifle 新增提示。

所有上述 PIE 运行采用 NullRHI / NoSound，因此不代表最终渲染、图标视觉质量、音效、鼠标/手柄实际焦点体验已经人工验收。CommonUI 界面对象与数据刷新经运行日志/快照验证。原有移动、武器、地图/标记配置保留，实际完整操作回归未逐项执行；目标自带 ASC 的交互只执行了权威侧自动化，未做该分支的多人 UI 专项。

运行日志并非零错误：NullRHI 下共享 `GCNL_Spawning` 因没有 Niagara 实例报 Accessed None；退出 PIE 时共享 `B_WeaponInstance_Base` 报 Pawn 已失效。没有修改或禁用这些公共系统。完整日志保留这些错误，不将本次结果宣称为全工程无错误通过。

开发中发现并修正的问题：AbilitySet 与输入配置重复接入；GAS AbilityListLock 延迟授予导致重复 collect spec；客户端 CanActivate 对服务器专用能力返回 false 导致提示缺失；FKey 自定义序列化；服务器竞争请求可能切换到后方物品，现通过 GAS TargetData 携带原目标并要求重新射线结果一致。早期失败命令及日志仍在 Saved/Interaction*.log，包括 NoShaderCompile 普通编辑器启动时引擎 ShaderCompilerStats 空指针，以及修正后的测试夹具/脚本 API 错误。

生命周期扩展首次执行完成 Pawn 销毁/RestartPlayer，更换后每位玩家仅一个 active GA_Interact，提示为零，既有测试物品保留。共享默认装备会重新发放 Rifle，退出时共享 GA_SpawnEffect 出现 still-active ensure，故不宣称完整死亡/退出生命周期通过。首次范围夹具将碰撞放大到 3 倍，850 单位仍可能命中 500 单位球内的表面，未构成范围外前提；该次外部销毁断言也因此无效。原始记录保留 pie-lifecycle-first-attempt.json / Evidence/LifecycleFirstAttempt.log，修正为 2000 单位后复测通过：范围外连续 F 不新增物品；靠近后两客户端均有提示，服务器外部销毁目标后提示清零，再按 F 不发物品；Pawn 更换后唯一交互能力恢复且测试物品不重复。详见 pie-lifecycle.json、lifecycle-checks.json、Evidence/Lifecycle.log。该扩展检查的九项快照断言全部通过，但退出共享 SpawnEffect ensure 仍存在。未列为通过的测试不得由静态检查推定通过。未执行打包、跨进程网络、高延迟/丢包、多人目标自带 ASC、真实角色死亡动画流程及完整关卡反复进入回归。

复现命令（从工程根运行）：`./Development/Interaction/run.ps1 Build`、`Readback`、`Automation`、`Singleplayer`、`Multiplayer`、`Lifecycle`；最后 `python Development/Interaction/check_pie.py` 核对运行快照。只有 `Assets` 模式会重新生成并保存资源，其余验证模式不写地图资源。
