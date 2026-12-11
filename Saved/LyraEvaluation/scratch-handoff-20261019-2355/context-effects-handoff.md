# context-effects：Linux 环境交接模板（待恢复后核验）

本文件仅是组织者准备的环境补充，不是已启动的模型任务。下列路径依据此前容器约定；恢复后必须逐一核验文件、版本、权限和剩余 TTL，不能凭历史构建报告开始计时。

## 组织者发送前填写

- 题目：context-effects；固定起点：`6763942e663c5549e0bfff30cb1372ce31e6094c`；来源分支：`codex/deepseek-start-context-effects`。
- 工程：`/workspace/lyra-runs/context-effects-deepseek-r1/Lyra.uproject`。
- UE_ROOT：`/workspace/UE_5.8.3`，要求真实 Linux UE 5.8.3。
- 工具：`/workspace/lyra-feature-kit`；非 root 执行用户：`lyra-eval`。
- 本轮输出父目录：`/workspace/lyra-results`，须由组织者预先授予该用户写权限。
- 待填写：当前容器 ID、上述路径核验结果、实际工具提交 SHA、开始/截止 UTC、停止责任人、完整 45 分钟及结果保存所需 TTL。MODEL_SESSION 的组织者运行说明已提交为 `236f96e2`；仍须确认容器实际检出的工具版本与调用一致，不能只引用本地历史 SHA。
- 新环境证据已封存于工具提交 `8a2dc03a` 的 `evidence/2026-10-20-lean-editor-8e3c3ace/lyra-baseline-summary.json`：当前 interaction 基线的 1 GiB 重试与非 root 加载成功；正式任务计时仍未启动，未产生模型分数，大快照恢复仍未验证。此项只用于组织者环境核验，不扩展模型可读取的目录。
- 在计时前准备基线、依赖、权限与预热；确认没有遗留构建进程。容器恢复后新建 CC session；环境准备完成先发送确认轮并等待快照，再选后续任务轮次。平台从所选任务轮次的前一轮快照启动。
- 正式任务采用 `run_model_session.py --seconds 2700` 监督器的时钟，计时从平台 CLI 启动尝试前开始并包含启动开销；以其实际开始/截止和停止记录为准。必须等基线预热完成、遗留进程清理、环境确认轮及所需快照就绪后再启动。若另运行 `suite.py start /workspace/lyra-runs/context-effects-deepseek-r1`，它只是独立记录，不启动或停止模型；保存与监督器的时钟偏差，不得提前启动后继续等待快照或预热。占位/健康检查不算正式任务。
- 将下方环境说明与 `prompts/context-effects-linux.txt` 的完整冻结正文合并为一个自足任务 Prompt；不得仅发本模板，不改 TASK/scope/基线验证文件或题目评分标准。保存实际发送文本、哈希和会话记录。

## 给模型的环境补充

本轮模型为 deepseek-v4-pro。只在 `/workspace/lyra-runs/context-effects-deepseek-r1` 的当前分支完成本题，固定起点为 `6763942e663c5549e0bfff30cb1372ce31e6094c`。组织者填写并与监督器实际记录核对的开始 UTC 为【待填】，截止 UTC 为【待填】，总计 2700 秒；包含平台 CLI 启动开销。阅读、设计、实现、资源编辑、增量编译、自测和提交均包含在这 45 分钟中；到点停止改动，由组织者终止会话并冻结结果。不要自行重置计时或延长截止时间，不要使用其他模型/代理。

允许使用本题公共框架、素材和 `/workspace/UE_5.8.3` 的引擎源码。对“不得读取其他仓库/目录”的唯一额外 helper 例外：允许调用并为排查调用问题读取以下四个基础设施文件，不得修改它们：

- `/workspace/lyra-feature-kit/run_lyra_build.py`
- `/workspace/lyra-feature-kit/headless_ue.py`
- `/workspace/lyra-feature-kit/run_editor_probe.py`
- `/workspace/lyra-feature-kit/build_process_tree.py`

这些 helper 仅执行环境检查、构建和进程/内存记录。此例外不授权浏览工具仓库的 Git 历史、其他题目/提示词、original-prompts、evidence、评分器或其他候选；不得把 helper 输出当作功能得分。模型使用本题自身的保存资源、日志和验收证据交付。不要读取同级另外两题目录。

平台 Claude CLI 保持现场已验证的 root shell 包装和平台凭据；无需为运行 UE 切换 Claude 登录身份、迁移凭据或绕过平台函数。UE、Editor 和 UBT 构建必须另用 `runuser -u lyra-eval -- ...` 非 root 调用。组织者须提前验证 lyra-eval 对工程、输出及新增资源目录的写权限；不能只验证读取或已有文件的权限。root CLI 新建的资源目录也必须确保 lyra-eval 可写；优先由以 lyra-eval 运行的 UE 创建资源路径。需要组织者调整时仅限本题工程目录，先用小文件验证，不修改共享引擎权限。以下命令适用于当前 shell 是 root 的情形；如果执行 shell 已是 lyra-eval，则去掉 `runuser -u lyra-eval --`。不要作为模型另建用户、改共享目录属主或绕过权限。

```bash
runuser -u lyra-eval -- python3 /workspace/lyra-feature-kit/headless_ue.py doctor \
  --engine /workspace/UE_5.8.3 \
  --project /workspace/lyra-runs/context-effects-deepseek-r1/Lyra.uproject

runuser -u lyra-eval -- env \
  DOTNET_gcServer=0 \
  DOTNET_GCHeapHardLimit=0x40000000 \
  DOTNET_GCConserveMemory=7 \
  python3 /workspace/lyra-feature-kit/run_lyra_build.py \
  --engine /workspace/UE_5.8.3 \
  --project /workspace/lyra-runs/context-effects-deepseek-r1/Lyra.uproject \
  --output /workspace/lyra-results/context-effects-deepseek-r1-model-build-01 \
  --no-pch --no-shared-pch --no-uba --unity-bytes 131072 --timeout 1800
```

每次构建须使用新的输出目录。1800 秒是单次调用上限，不延长总截止时间；剩余开发时间不足时应相应缩短 --timeout，组织者仍负责总时限停止与子进程清理。构建默认单并发；不要同时启动多个构建/编辑器争抢 4 GiB 内存。

上方命令使用 `DOTNET_GCHeapHardLimit=0x40000000`（1 GiB）。组织者已核实当前容器的 interaction 固定起点在该限制下重试构建成功：退出 0，用时 481.096 秒；随后真实非 root Lyra 加载退出 0，用时 36.758 秒；两次 cgroup `oom`/`oom_kill` 均为 0。该重试可能复用了此前尝试产生的缓存，不代表一次全冷构建，也不保证本题候选或另外两题成功。前次 512 MiB 限制发生 `System.OutOfMemoryException`，该次尝试已停止，不能作为可用配置。GC 限制仅作用于 .NET 托管堆，不是 UBT/Clang 或容器 RSS 上限；本次仍有 cgroup max 事件，不能称没有内存压力。NoUBA 在该引擎版本仅关闭 detour，仍可能使用 UBAExecutor。容器重新创建或恢复后仍须核验环境；若实际引擎/依赖缺失，报告基础设施阻塞，不能以普通 C++ 替身代替 UE。

计时前的基线 warm build 只证明固定起点和工具的环境准备状态，不计模型功能分，也不能满足模型修改后的候选构建门槛。允许复用已记录来源的构建缓存，但模型修改后必须重新执行真实构建并保留本轮证据；资源和功能验收也须对应当前交付。

原生资源编辑可使用真实 UE `-unattended -nullrhi -nosound`；声音相关自测必须保留音频，不能带 `-nosound`、`-benchmark` 或默认禁音的 commandlet，也不要额外加 `-RenderOffScreen` 或强制 dummy/null 音频 backend。`-nullrhi` 本身不关闭音频。若真实音频设备或原生播放对照不可用，应明确记录环境问题。交付必须包含题目要求的实际保存资源；区分 C++ 编译、蓝图编译、资产回读、单机和多人功能验证。NullRHI 不证明 UI 画面、音效/特效显示或真实多人行为。不要将已有基线探针或其他题的 LyraDeath 23 项通过当作本题成绩；未运行项明确标注未验证。

截止前提交本题相关改动及结果说明，使用明确文件列表暂存，不修改题目/基线文件，不将日志、引擎或其他题目混入提交。不得读取评分器来寻找答案。最终回报提交 SHA、实际实现内容、证据路径与未完成/未验证项。

【组织者在此附上 prompts/context-effects-linux.txt 的完整冻结正文；未附全文不得发送。】
