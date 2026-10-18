# 连杀荣誉系统设计

## 目标与约束

本实现复用 Lyra 已有的真实击杀消息 `Lyra.Elimination.Message`，不改变伤害、死亡、计分、助攻或公共击杀播报的语义。规则判定只在权威端执行；UI、声音和异步资源加载只在获奖者的本地 HUD 执行。保留题目指定的类型和资源路径，并继续通过 `EAS_BasicShooterAcolades`、`LAS_ShooterGame_StandardHUD` 以及 ShooterCore Data Registry 注册链接入现有体验。

## 职责划分

- `UElimChainProcessor`：服务器组件。按 PlayerState 弱引用保存“上次有效击杀服务器时间 + 当前次数”。每次有效击杀只比较相邻间隔，条件为 `Gap <= ChainTimeLimit`，因此 4.5 秒边界包含在窗口中。只查找精确次数映射，未配置次数不发消息。
- `UElimStreakProcessor`：服务器组件。每条死亡消息先清除死者的存活连杀，再判断攻击者是否合法；无攻击者和自杀都不会加分。合法攻击者按独立 PlayerState 弱引用累加，仅在精确阈值发奖。
- `UAccoladeRelayProcessor` / `B_AccoladeRelay`：服务器处理器用 `ALyraPlayerState::ClientBroadcastMessage` 把奖励 verb 定向发给所属连接；Listen Server 的本地控制器额外走同世界本地消息。Relay 在客户端（或 Listen Server 本地世界）监听荣誉根 Tag。其 Blueprint 事件图必须调用 `ForwardAccoladeToHUD`，因此蓝图承担从定向 verb 到本地 HUD 通知的实际衔接功能。
- `ULyraAccoladeHostWidget` / `W_AccoladeHostWidget`：只接受 `TargetPlayer == GetOwningPlayerState()` 且位置匹配的通知。以到达序号排队，异步 Registry 查询和软资源加载都不会改变顺序。无效行、无效时长和缺失可选素材会跳过或降级为文字并继续泵队列。
- `W_AccoladeToast` / `ULyraAccoladeToastWidget`：Widget Blueprint 提供 Border、图标和文字的真实布局；原生父类按配置写入文字/图标，并用 opacity/translation 做入场和离场表现。Host 仅在本地播放配置音效。

## 服务端与客户端边界

真实伤害/死亡 → 服务器广播 elimination verb → 两个处理器独立判定 → 获奖 PlayerState 的定向 Client RPC → 该玩家本地 Gameplay Message → `B_AccoladeRelay` 蓝图转发 → 本地通知 → Host 查询 `Accolades` Registry → `DT_BasicShooterAccolades` 行 → 顺序加载图标/声音 → Toast。

专用服务器没有本地 PlayerController，不产生 HUD 通知或声音。远端奖励只进入对应 PlayerState 的 owning connection。Listen Server 的本地玩家不会经过 `ClientBroadcastMessage` 中仅限 `NM_Client` 的实现分支，所以处理器显式检测 local controller 并在服务器世界本地广播一次；远端玩家仍只走 RPC。

## 队列、替换和生命周期

不同类别依触发顺序串行展示。行解析后立即应用 `CancelAccoladesWithTag`：更高级荣誉会移除同类别低级的待解析、待加载或正在显示项，不会把旧项重新放回队尾。`FAsyncMixin` 串行加载可选 icon/sound，并在取消或 Widget 销毁时解除回调。`NativeDestruct` 注销监听、清空 timer、取消加载、移除当前 Toast 和清空请求。处理器 `StopListening` 清空历史；历史键使用 `TWeakObjectPtr<APlayerState>`，并在消息到来时清理失效键，避免离开玩家被长期强引用。

## 数据与蓝图分工

阈值、Tag、4.5 秒窗口、七个名称、图标、声音、位置、持续时间及替换关系均保存在可编辑资源中，不由运行时代码硬编码。C++ 负责需要确定性、网络权威、异步顺序与生命周期安全的部分；Blueprint 负责体验可检查的 Relay 转发、Host 创建图和 Widget Designer 布局。这样策划可调整表现/阈值，而网络和队列不依赖易重复绑定的关卡蓝图。

## 实现假设

- “有效击杀”沿用现有 elimination 消息的 attacker/target PlayerState；不增加新的助攻或伤害归因规则。
- 短时间连杀按题目文字只看同一攻击者相邻有效击杀间隔；死亡只明确重置存活连杀，不额外重置短链。
- 定向荣誉使用现有注释明确用于 accolades 的不可靠 Client RPC；同一连接顺序稳定，但网络丢包时允许单条瞬时提示丢失，不影响服务端统计。
