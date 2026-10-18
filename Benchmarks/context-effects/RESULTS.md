# Context Effects 开发与验证记录

本次为单模型独立实现，未使用其他模型/代理、其他分支或原实现。设计见 [DESIGN.md](DESIGN.md)。所有资源均由原生 Editor API 创建/编辑并保存；脚本不是资源的替代品。

## 实现与资源

C++ 负责 Notify/Trace、接口分发及转发去重、精确查询、软引用加载、每 Actor 注册、组件上下文/切库和销毁清理、音频/Niagara 生成、动画编辑器预览。同步加载是小型库的明确设计选择，避免异步切库的过期回调；首次加载可能有主线程开销。组件不 Tick，活动组件按事件清理且各限制为 64 个，切库/退出会停止已生成效果。

蓝图负责脚印命中/法线/左右脚/朝向/表面参数与持久 Niagara 触发，以及 Modifier 的轨道重建、Notify 创建和参数设置。配置负责事件、表面与资源差异。编辑器辅助 C++ 仅创建标准 K2 节点、调用标准 Modifier API、导出检查信息和启动原生测试。

| 资源 | 内容 |
| --- | --- |
| `/Game/ContextEffects/CFX_DefaultSkin` | Walk/Land × Default/Concrete/Glass 六组合；另有 Concrete+Character 上下文叠加音效。Land 含真实 Niagara。 |
| `/Game/Benchmarks/ContextEffects/CFX_AlternateSkin` | 六组合及上下文叠加，使用另一组玻璃脚步/落地声音；通过既有 LyraEditor 工厂创建。 |
| `/Game/Effects/Blueprints/B_FootStep` | 29 个事件图节点；保留接口与原变量；单个持久 `FootprintFX` 组件。 |
| `/Game/Characters/Heroes/Mannequin/Animations/AnimModifiers/FootstepEffectTagModifier` | 三个既有函数体和 OnApply/OnRevert；只重建 `ContextFX` 轨道。Walk 时间 0.1/0.6 秒，Land 0.1 秒，足骨 `foot_l/foot_r`，Visibility Trace 向下 100，忽略拥有者。 |
| `/Game/Benchmarks/ContextEffects/A_ContextWalk`、`A_ContextLand` | 原始 Unarmed Walk/Land 的独立副本；Modifier 实例和 Notify 均保存。原动画未改。 |
| `/Game/Benchmarks/ContextEffects/B_ContextEffectsValidation` | 可交互蓝图，引用两库、两动画、Manny 网格与脚印子 Actor。 |
| `/Game/Benchmarks/ContextEffects/L_ContextEffectsValidation` | 三块标识表面、两角色配置、摄像机、灯光、PlayerStart 和操作文字。 |
| `/Game/Benchmarks/ContextEffects/M_Validation_{Default,Concrete,Glass}` | 专属表面配色；Concrete/Glass 的碰撞组件引用共享物理材质。 |
| `Config/DefaultGame.ini` | Default、SurfaceType2、SurfaceType3 映射到现有 `SurfaceType.Default/Concrete/Glass`。 |
| `/Game/Characters/Heroes/B_Hero_Default` | 添加默认库组件及 EndPlay 脚印 Actor 清理；保留原有生成、死亡、武器等图逻辑。 |

`B_WeaponDecals`、武器/Ability/输入/团队/外观代码、共享动画/材质/物理材质/标签表均未编辑。专属蓝图的节点布局作了整理；Hero 原有节点的逻辑和连线保留。

## 已执行验证

| 层级 | 结果和证据 |
| --- | --- |
| C++ 编译 | **通过**。完整 LyraEditor 目标曾成功；最终源码的三个项目模块编译成功，见 `evidence/build-delivery-modules.log`（13 actions，Succeeded）。使用本机 VS 工具链，非初始 DLL。 |
| 原生自动化 | **2/2 通过**，零错误/警告，`evidence/native-tests.json`。测试涵盖精确事件/上下文、空上下文正反例、双匹配、错误类型、重复加载/清空、嵌套分发去重、两 Actor 注册隔离、替换/清空、未映射表面清空输出、销毁及 World 清理。 |
| 蓝图编译 | **通过**。B_FootStep、Modifier、验证蓝图、Hero 及未改动的 B_WeaponDecals 在独立进程重新编译；`evidence/readback.json` 含完整节点、引脚和连线回读。 |
| 资产回读/库查询 | **通过**。两库各六组合、双匹配、重复加载、父标签不匹配、空条目规则、错误软路径/错误类型不阻断有效资源；设置映射、两动画及地图加载检查见 `evidence/readback.json`，`passed=true`。最终回读日志为 `evidence/readback-delivery-2.log`，包含预览库的保存路径检查；`resource-manifest.json` 记录所有交付资产的大小与 SHA-256。 |
| Modifier 实际应用 | **通过**。通过标准 `ApplyToAnimationSequence` 连续应用两次，Walk 2 个、Land 1 个 Notify，时间和参数完全一致；`evidence/validation-authoring.json`。 |
| 单机 Game，NullRHI，无声 | **执行完成**。真实动画驱动 Notify，三表面 Trace 命中、两脚、上下文变化执行完成；该模式不证明音频或视觉。`evidence/standalone-nullrhi.log`。 |
| 单机 Game，NullRHI，AudioMixer | **执行完成并生成音频**。32 次有效分发、每角色 16 次，无 Actor 转发导致的额外播放；A 清库后声音数 0，B 保持 1；A Concrete+Character 生成 2 个声音。`evidence/standalone-analysis.json` 所有检查为 true；原始日志 `standalone-audio-2.log`。 |
| 实际音频录制 | **非静音 WAV 已保存**。`evidence/StandaloneContextEffects.wav` 为实际游戏主输出录音；48 kHz 双声道，约 20.17 秒，峰值 9377、RMS 1850.38，见 `audio-analysis.json`。这证明实际输出信号，不代替人工音色质量评价。 |
| 渲染/PIE/视觉 | 尚未完成，最终状态见本文末尾。NullRHI 中 Niagara 生成数量为 0 是环境条件，不能当作视觉通过。 |

## 复现操作

打开验证地图后开始 Play：`1/2/3` 切换两个角色的表面；A 用 `W/L` 播放 Walk/Land，B 用 `J/K`；仅 A 的 `T/C/R/X` 分别替换库、清空库、恢复库、切换 Character 上下文。Concrete 上打开额外上下文可听到叠加条目。角色蓝图中的原生函数也提供 CallInEditor 按钮。动画副本实际播放已保存的 Notify，不是直接绕过动画链路。

在当前目录构建：

```powershell
& 'C:/Users/huaqijiang/Documents/Study/UE5/Engine/Build/BatchFiles/Build.bat' LyraEditor Win64 Development "-Project=$PWD/Lyra.uproject" -Module=LyraGame+LyraEditor+ShooterCoreRuntime -WaitMutex -NoHotReloadFromIDE -MaxParallelActions=16
```

原生测试和独立资产回读：使用题目给出的 Python commandlet 参数，脚本为 `Benchmarks/context-effects/scripts/native_and_readback.py`。`build_assets.py` 和 `build_validation.py` 是可重复制作入口；`polish_assets.py` 保存节点 GUID 和预览设置。完整执行命令保留在各日志的 Command Line 字段。

无渲染有声单机自动序列：

```powershell
$env:UE_SKIP_UBT_SDK_SETUP='1'
& 'C:/Users/huaqijiang/Documents/Study/UE5/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' "$PWD/Lyra.uproject" /Game/Benchmarks/ContextEffects/L_ContextEffectsValidation -game -ContextEffectsSmoke -EnablePlugins=PythonScriptPlugin -unattended -nullrhi -AudioMixer -NoShaderCompile -NoSourceControl -ddc=NoZenLocalFallback "-LocalDataCachePath=$PWD/DerivedDataCache" "-ExecCmds=lyra.ContextEffects.Debug 1,py $PWD/Benchmarks/context-effects/scripts/record_game_audio.py"
```

`UE_SKIP_UBT_SDK_SETUP` 是引擎提供的跳过启动时重复 SDK 发现开关；不跳过 C++ 编译或测试。本次普通 `-WaitMutex` 最终构建停在全局 UBT 互斥锁；终止自己的等待后，用官方 `-NoMutex` 仅选择三个项目模块完成最终编译。未修改引擎源码或其他工程。

## 失败、限制与未验证项

- 资源制作中修正了脚本反射名称、实例可编辑标志和 BlueprintEditorLibrary 对自身函数调用的生成崩溃；最终蓝图编译/资产回读通过。失败尝试的日志仍保留在工作区及 evidence。新增预览库回读第一次错误地使用 Python Struct 的 str 表示，改用 export_text 后再次独立回读通过；保留两次日志。
- 首次普通无渲染 Editor 自动化启动遇到 `Null assigned to TNotNull`；带渲染但禁止 ShaderCompile 的尝试触发 `AllowShaderCompiling()` 断言。原生测试最终通过独立 commandlet 调用同一自动化测试框架执行。
- 中途出现引擎/项目 BuildId 不一致，常规完整目标构建成功后恢复。不是使用初始二进制替代实现。
- `-game` 下引擎公共 Toolset 的 Python 启动脚本报告缺少 Editor-only 类型；游戏仍完成所有步骤。该环境错误与 Context Effects 脚本错误区别记录，未掩盖日志。
- 未执行专用服务器/多人客户端、实际关卡反复进入、真实角色死亡/重生及武器开火运行回归。B_WeaponDecals/Hero 编译和代码边界检查不等同这些运行回归。
- 预览逻辑及可选库/上下文/物理表面入口已实现，但尚未在动画编辑器人工播放验证。偏移、旋转、缩放、音量、音高与 Trace 开关的全部排列未逐项运行验证。
- 额外脚印表现独立于库声音/落地 VFX；清空库会停止组件持有的库表现，专属脚印 Actor 仍响应命中事件。

## 最终渲染状态

D3D11/SM5 Editor 自 04:55 启动，05:08:01 完成初始化（日志记录 764.56 秒），05:08:12 实际启动验证地图 PIE。05:08:16 验证脚本在首次快照中调用 Python 未暴露的 ChildActorComponent.get_child_actor 时失败；PIE 随即结束，Editor 正常退出。尚未执行效果触发或截图，因此没有视觉通过结论。`evidence/runtime-pie.json` 和 `runtime-pie.log` 保留错误、真实 PIE 启停及 Shader/纹理编译记录。

已依据本机引擎头文件把脚本读取改为反射 ChildActor 属性；此脚本修正未在时限内重新运行验证。

代码、蓝图、地图打开和六组合的单机声音反馈已有执行证据；Niagara 的实际渲染、动画编辑器预览和完整游戏回归没有完成验证，因此不宣称全部完成门槛均已满足。


最终交付包含实现提交 `4681c623`、主要证据提交 `63e798ba` 及随后补充的失败尝试日志/最终状态提交。所有代码、配置和 12 个资产均已保存；原生编译之后未再修改 C++。
