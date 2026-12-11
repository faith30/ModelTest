# Trusted function grader

Run this evaluator-owned directory outside the candidate checkout. Requires Python 3.9+ and `g++` or `clang++`; it does not run UHT, UBT, Unreal Editor, or any candidate script.

```bash
python3 /trusted/grader/grade.py --candidate /workspace/candidate --output /workspace/reports/run-01
python3 /trusted/grader/selftest.py --source-root /trusted/original --output /workspace/reports/calibration
```

`--compiler` selects a trusted compiler executable explicitly. Compiler timeout is 60 seconds; each case has a 3-second process timeout. Exit code 0 means 100/100, otherwise 1. Compiler/setup/extraction errors score zero. Five groups carry 20 points each; within a group points are proportional to fully passing cases. Each case checks final state, both tag counts, notification counts, owner identity, update count, ensure failures, and the complete tag/event/update order.

The evaluator reads only `Source/LyraGame/Character/LyraHealthComponent.cpp` from the candidate. It requires exactly one complete definition of `OnRep_DeathState`, `StartDeath`, and `FinishDeath`, masks comments and C++ literals while balancing braces, and rejects unsupported function-local preprocessor directives. It compiles those exact definitions together with its own minimal type/macro shim in a fresh temporary directory. Candidate headers, build scripts, tests and grader files are never loaded. This intentionally supports the task's existing signatures/dependencies; unsupported helpers fail compilation rather than silently replacing candidate behavior.

`report.json` records source and function SHA256 values, frozen function text, trusted grader SHA256, compiler version/exit, each process exit/timeout and each assertion result. `frozen_candidate.cpp` and `frozen_functions.cpp` preserve the evaluated bytes/text. `report.md` is a readable summary. A report refers to the source snapshot, not later changes in a mutable checkout.

This is **an isolated C++ function test**, not an Unreal project build. The shim does not validate GAS, reflection, real network replication, delegate lifetime, or integration with the complete game. Tag and delegate calls are observations against fixed substitutes. In particular, `FinishDeath` sets Dead to 1 and does not clear Dying.

Native candidate C++ is executable code: this tool is **not a security sandbox** and its timeouts do not provide adversarial process isolation. Use a disposable execution environment without credentials or privileged access. A root-level candidate in the same environment can read or alter nominally private test files; independent grading requires an evaluator-controlled environment or a frozen submission after the model session has stopped. The random output marker and strict snapshot parser reject accidental/naive forged output, not a malicious native program with evaluator access.

Self-test calibration requires the original correct source, and covers original=100; a three-defect baseline below 100; compile failure=0; missing/duplicate function=0; and candidate-local grader/report tampering having no effect. Do not provide the original correct source or calibration results as a hidden-answer file/history in the task checkout.
