# Code Grade 适配审计与最小设计（未实现）

审计日期：2026-10-19。只检查本地文件；没有运行模型、UE 或评分，没有改冻结题目。

## 当前发现

在 feature-suite-kit、D:\ModelTest\Benchmarks 和 linux-runtime-repo/candidate-v2 的 Python 文件中，未检出 `code_result.json`、`/eval/` 或 JSON 字段 `resolved` 的平台输出实现。范围不含整个硬盘或所有分支，结论仅限这些当前本地文件。

- feature-suite-kit/suite.py:262-263 明确 `score: None`、`submitted_not_evaluated`，是 Git 传输/计时记录。
- feature-suite-kit/run_lyra_build.py:95 明确完整构建不提供功能分；run_lyra_probe.py:297 明确模块与指定资源加载不提供功能分。
- feature-suite-kit/README.md 的“无窗口 Automation”说明三题 Linux 功能验收夹具尚未完成移植；运行器模板不等于三题 grader。
- Benchmarks/LyraDeath/score_ue_report.py 属于另一道死亡状态修复题，不能复用其 23 个用例、权重或满分作为三题成绩。

平台契约依据用户提供《DSBenchV2平台使用教程》3.1 Code Grade：测试脚本写 `/eval/code_result.json`，只含 `resolved`（bool）、`score`（0.0–1.0 连续数值）和 `reason`（str）。3.2 的打分附件小于 1 MB，挂载 `/test_files/` 只读；这不是引擎或环境快照的大小限制。此处不复制教程全文。

## 最小适配设计

1. 先为每题已有冻结评分条目建立可信、独立的 Linux 验收夹具与证据映射，记录候选 commit、引擎版本、实际执行环境、每项通过/失败/未运行/环境阻塞及权重。测试输入和可信 evaluator 不从候选自行声明的成绩读取。模型无权改 grader。
2. 薄 `test_by_code.py` 只调用已验证 grader，核对执行退出状态、报告来源、候选身份、用例覆盖和数值合法性；不自行从构建通过推导功能通过，不新增评分条目/总分/阈值。
3. 对有效完整证据，按冻结题目现有 100 分权重得到已有总分后除以 100 转为平台 score；resolved 使用运行前明确登记的通过条件，不能因 score 非零自动判真。reason 简述结果及证据位置。最终 JSON 仅三键，拒绝 NaN/无穷值/越界数值；详细报告另存，不向 JSON 添加状态键。
4. 缺 grader、覆盖不足、环境阻塞或报告无效时保持“未形成可发布功能成绩”，先修复/补验收，不用 0 或 1 冒充有效分数。若平台必须输出三键，需先约定可识别的基础设施错误协议并将这轮排除于模型比较，不能暗中将基础设施失败记为模型零分。
5. 用一次冻结基线与至少一个已知行为对照验证夹具及薄适配器，确认失败原因和评分条目对应后再发布三题成绩；适配器本身只做格式转换，不能填补缺失的真实 UE 功能证据。

该设计没有实现新 grader，也没有为当前候选生成任何分数。三题可先作为技术验证运行；依据教程“任务目标”的原创要求，在原创资格未满足或得到明确确认前，不称为可正式提交的平台原创测例，不替用户改换项目。
