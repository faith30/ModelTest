# Completed Linux evaluation — 2026-10-18 23:38 Asia/Shanghai

Final remote Linux UE execution completed. Candidate: 23/23, 100/100, valid_evidence=true, is_final=true, UE exit 0. Seed control: 7/23, 29/100, valid_evidence=true, is_final=true, UE exit 255 / wrapper exit 1. These are actual UE 5.8.3 LinuxServer results, not Windows calibration or a shim.

Current runtime artifact repo: D:/ModelTest/Saved/LyraEvaluation/linux-runtime-repo, branch codex/lyra-linux-runtime-3daa3a3. Raw final evidence commit fa4e775f76b058c7511a73af93abb8a7b9bc8149. RESULTS.md contains scores, provenance, limitations and copyable commands.

Use candidate-v2/ and seed-v2/. Both are complete new archives cooked with startup packages enabled. The first candidate run crashed before tests because CookSkipRequests omitted default materials; its invalid evidence is retained at evidence/linux/candidate-attempt-01/. Do not use the original candidate/ or seed/ packages for the demo.

Final build directories: LinuxCandidate-3daa3a3-startup-content-v2/ and LinuxSeed-240a1617-startup-content-v2/. Both BuildCookRun exit 0. Candidate source remains f1178...eb26; candidate ELF 434f...e439. Seed source d6a5...6eb03; seed ELF 9a72...9a80. Full hashes are in manifests.

Fresh authorized container: a685f7f9e4bb4a2abe281440b6e4223f, host edge-1-debea7fa, started 2026-10-18 23:08 Asia/Shanghai (about two-hour lifetime). Route suffix /snapcode-runtime/proxy/a685f7f9e4bb4a2abe281440b6e4223f/?folder=/workspace. GitHub auth succeeded; do not request it again while this container remains authorized.

Remote paths: /workspace/LyraLinuxRuntime; /workspace/lyra-runner/candidate-package-02/LinuxServer; /workspace/lyra-runner/seed-package-02/LinuxServer; final results candidate-result-02 and seed-result-02. Non-root lyra-eval uid996. Repeats need NEW result directories. Final evidence is safely committed under evidence/linux/candidate and evidence/linux/seed.

The build worktree source was restored to candidate using candidate-restored-after-seed-v2.json. Loose Binaries remain seed; use archived packages. No build is still required. Preserve the user's Lyra.uproject, a.py and Build/Scripts/obj changes.

## Historical notes below are superseded

The following earlier authorization, package and run-pending instructions are obsolete; retain only as history.

# Linux build and transfer state — 2026-10-18 (obsolete)

The shared-engine pause was released. Both real UE 5.8.3 BuildCookRun jobs succeeded (exit 0):
- candidate 3daa3a32b5ddbe106d8c997a6e2514df5fdb0e8d: LinuxCandidate-3daa3a3-resumed/build-manifest.json
- artificial broken seed 240a1617ee9ae96eb841114bf79268bdad6d92d0: LinuxSeed-240a1617/build-manifest.json

Do not rebuild or reuse their output directories. The complete archives, logs and manifests already exist.
The dedicated build worktree's source was restored to the frozen candidate, but its current Binaries folder is the most recent seed build. Use the separately archived packages, never loose Binaries files.
Restore provenance: candidate-3daa3a3-restored-after-seed.json.
No engine build/editor processes remain from this task. Keep Intermediate caches.

Runtime Git repository: D:/ModelTest/Saved/LyraEvaluation/linux-runtime-repo
Remote: https://github.com/faith30/ModelTest.git
Branch: codex/lyra-linux-runtime-3daa3a3
Candidate upload c001e39de063ef8b0a73ffcd6ef2af27d9bbc411 succeeded.
Candidate+seed commit c91280727aedc04df1966732d53f7b6edef7b376 was pushed successfully with both LFS parts (100%).
The package sidecars and build logs were read back from Git blobs and match their SHA256 manifests.
Evaluator README updated/pushed in codex/linux-combat-demo commit 2084a9e48.

New target container (started 15:18 Asia/Shanghai, approximately 2-hour lifetime):
https://bench.deepseek.com/jianghuaqi-15023330876-laO2a9Em2vu8Z5oT/snapcode-runtime/proxy/1a88511eac124814afc7e8116952ccba/?folder=/workspace
Host: edge-1-de3f914d, x86_64, Python 3.12.13, cgroup 4 GiB.
Installed Git LFS 3.6.1 and created lyra-eval uid996, home /workspace/lyra-runner.
GitHub Authentication device authorization is pending user action. Do not read credentials or grant access on the user's behalf.
The previous 64b606 container expired; do not use its route. The original 290797 route was browser-blocked; do not retry it.
VS Code terminal 1 candidate clone ended after auth timeout; terminal 2 is now cloning /workspace/LyraLinuxRuntime with a fresh device auth request created at about 15:36. Old device flow expired; do not reuse old codes. Latest prompt is in the user chat. If it times out again, wait for user readiness before creating another flow.
No real UE has been run in the new container yet. There is no formal Linux score.

After GitHub authentication succeeds:
1. Clone the runtime artifact branch into /workspace/LyraLinuxRuntime using the normal VS Code terminal Git credentials.
2. Verify fixed commit and git lfs fsck.
3. As lyra-eval, use candidate/extract_runtime.py with output under its owned home, then run candidate/run_linux.py. These are fixed evaluator scripts outside candidate source workspace.
4. Independently extract/run seed the same way in different directories. Wrapper exit1 is a valid failed-test report only if result.json says valid_evidence=true; exit2 is infrastructure/invalid evidence.
5. Capture all actual Linux logs/reports in the artifact repository and push results via Git. Compare real observed scores, not predicted values.
6. Update READMEs with actual remote verification only after complete report, exit and hash checks.

This is a guided artificial three-defect repair task, not blind fault discovery or broad model competence. Real UE tests directly drive OnRep and do not establish network transport or GPU visuals. Previous Windows 23/23 was calibration only.


