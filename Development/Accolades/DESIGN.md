# 连杀荣誉系统设计

本实现保留原有反射类型、七个指定资源路径、EAS、StandardHUD 和 ShooterCore 注册链。公共 AssistProcessor、击杀播报、计分和伤害/死亡代码不作修改。实现时间预算为 45 分钟；执行结果与限制见 VALIDATION.md。

## 模块与边界

1. `UElimChainProcessor` 监听服务器的 `Lyra.Elimination.Message`。先把 Instigator/Target 规范化为 PlayerState，只有有效且不同的两名玩家才计击杀。记录最后一次有效击杀时刻；每次比较相邻间隔，`<= ChainTimeLimit` 延续，否则从一开始。配置来自 B_ElimChainProcessor：4.5 秒与 2/3/4 的标签映射。无映射的计数不广播。
2. `UElimStreakProcessor` 使用同一公共事件，首先删除死者记录，然后才判断攻击者是否有效及是否自杀。5/10/15/20 的映射来自 B_ElimStreakProcessor。两个处理器彼此独立，击杀事件的监听顺序即荣誉触发顺序。记录以弱 PlayerState 指针为键，事件处理时清理失效键，StopListening 清空状态并注销；反复 StartListening 不重复订阅。
3. `B_AccoladeRelay` 继承专属原生 Relay。原生订阅服务器荣誉标签子树，调用蓝图 `RouteAward` 事件；蓝图连线实际调用 `SendAwardToOwner`。去掉此蓝图连线便不会发出客户端通知，因此蓝图承担真实桥接职责。Relay 只接受 Target 和 Instigator 为同一获奖 PlayerState 的消息，并从其 Owner 找到 PlayerController。
4. 本机 Listen/Standalone 玩家经本地消息总线接收。远端玩家经服务器创建的 `ALyraAccoladeCourier` 接收可靠 Client RPC。Courier 以该玩家 PC 为 Owner、OnlyRelevantToOwner，不广播到其他连接。接收端再次验证本地 PC 和获奖 PlayerState。专服不发布本地 HUD 消息。使用独立 Courier 的原因是现有公共 PlayerState 通知 RPC 是 Unreliable；保留公共协议同时让本功能使用可靠、有序通道。体验卸载时 Relay 销毁 Couriers；地图切换由 World 生命周期销毁。
5. `ULyraAccoladeHostWidget` 接收专用本地频道并精确匹配 OwningPlayer.PlayerState，明确拒绝空目标。再依据资源中的 LocationTag 过滤。本地分屏中共享总线不会造成视图串号。通过 `Accolades` Data Registry 取得与 GameplayTag 同名的数据行，没有硬编码七种名称或素材路径。
6. `W_AccoladeHostWidget` 的 CreateAccoladeWidget 函数图使用标准 Create Widget 节点，连接 GetOwningPlayer 与资源配置的 ToastClass，再将结果及 Entry 传入 AttachToast 并返回实际控件；DestroyAccoladeWidget 事件直接调用 Widget.RemoveFromParent。布局中的 AccoladePanel 是唯一呈现容器。ToastClass、LocationName、RegistryType 是可编辑资源属性。
7. `W_AccoladeToast` 保存实际 Border、HorizontalBox、Image 和 TextBlock 布局，继承专属原生 Toast。数据驱动文字/图标/声音；原生 Tick 提供 0.18 秒淡入滑动和 0.3 秒淡出，时长来自行配置。原生代码负责可复用的动画和播放/停止音频，资源负责布局、配色、字号与素材。

## 队列与异步

接到通知时立即分配单调序号并占据队列槽位，然后异步获取 Registry 行。完成顺序不会改变队列次序。行按触发序号应用 CancelAccoladesWithTag：较晚的高等级荣誉可以取消较早同类的显示项/排队项；不同类别保留相对顺序。每个类别行只列出低等级标签，未配置阈值没有替代行为。

只有队头加载可选素材，一个位置同时最多一个 Widget。Registry 超过 3 秒未响应则跳过；图标/音效加载超过 2 秒则继续以文字显示。缺失行、无效名称、位置不匹配不会卡住队列。非正数或非有限显示时长回退为 2.5 秒，并限制在 0.25–30 秒。诊断按标签在 Host 生命周期内去重。显示结束、替换和拆除均通过蓝图移除控件，Toast 停止其音效。

所有 Registry 回调是弱对象回调，并验证 Generation。销毁或 Pawn 更换时递增 Generation、取消素材请求、清空队列/当前项。Host 销毁注销监听并清除轮询计时器，旧回调不会污染新 HUD。重新构建不回放历史荣誉。

网络通知携带获奖时 Pawn 身份，客户端及 Host 均比较当前 Pawn，避免跨重生的延迟通知。双方 Pawn 均为空时允许正常的死后击杀奖励。Courier 绑定 PC 的 OnDestroyed，在玩家离开时主动销毁；服务器历史表使用弱引用，不能长期保活离开玩家。

## 数据与接入

DT_BasicShooterAccolades 保存七行名称、现有图标、现有 MetaSound、HUD.Slot.TopAccolades、2.8 秒时长、所属标签及低档替换标签。AccoladeDataRegistry 使用 FLyraAccoladeDefinitionRow 与此表的数据源。EAS 现有组件注入与公共 AssistProcessor 保持，StandardHUD 现有 Host 注入与 ShooterCore 的 Registry 注册保持。Elimination / Control Points 均沿原有 Experience ActionSet 链接入。

## 实现假设与可复现入口

有效击杀定义为公共死亡事件中不同且有效的两个 PlayerState；队伍/伤害规则继续由 Lyra 公共伤害流程决定。死亡只重置存活连杀，短时间连杀按题目定义只比较有效击杀间隔，不额外引入死亡重置规则。暂停时游戏时间不推进，提示时长也暂停。

`Lyra.Accolades.*` 自动化测试验证规则与回调排序。开发命令 `Lyra.Accolades.CombatProbe <击杀数1–20> <人类玩家索引>` 在真实体验里寻找敌方 bot，应用项目原有 Rifle GameplayEffect，经真实 ASC、HealthSet、死亡、计分、消息、Relay 到 HUD；该命令不直接发击杀或荣誉消息，仅用于可重复验证。它不是手动瞄准开枪的证据，后者须单独记录。Shipping 编译排除该命令，正式触发链不依赖它。

另一个开发命令 `Lyra.Accolades.AimFireProbe 2` 把敌方 bot 放到视线前方、暂停 bot 交火，通过现有 Weapon.Fire / FireAuto 输入及 Reload 标签触发正常武器能力、命中检测与伤害。该入口不应用伤害效果、不发送击杀或荣誉事件；完成后释放输入并恢复 bot AI。它用于实际武器输入端到端验证，不能等同于人工鼠标操作或无干预完整对局。两个入口均只用于开发验证。
