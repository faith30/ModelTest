# Context Effects implementation record

Date: 2026-10-18

## Design and implementation split

- C++: `UAnimNotify_LyraContextEffects` traces from the configured socket, requests the physical material, and forwards exactly once to the owner and each distinct interface component. It preserves offsets, attachment, VFX scale, audio volume, and pitch.
- C++: `ULyraContextEffectComponent` owns per-character contexts/libraries, registers on `BeginPlay`, replaces registrations on runtime changes, unregisters on `EndPlay`, merges request/character/surface contexts, and prunes invalid spawned-component references without ticking.
- C++: `ULyraContextEffectsSubsystem` stores actor-keyed library sets, replaces rather than appends a character registration, skips dedicated-server presentation, resolves configured physical surfaces, and spawns attached or world-space audio/Niagara. Empty replacement removes the registration.
- C++: `ULyraContextEffectsLibrary` has explicit Unloaded/Loading/Loaded state, rebuilds active results on every load, ignores invalid or wrong-type soft objects, uses exact event tags, and implements exact required-context subset matching. Empty-context entries only match empty requests.
- Blueprint: `B_FootStep` implements the interface event with a hit-success gate, breaks the hit, uses impact position and normal, distinguishes `foot_l` from the other foot, and spawns/orients `NS_Footsteps` with distinct left/right scale.
- Blueprint: `FootstepEffectTagModifier` removes/recreates a dedicated `ContextFX_Modifier` notify track and adds/configures left/right ContextFX notifies, making repeated application structurally idempotent.
- Configuration/assets: effect selection is data-driven in the two libraries; surface-to-tag mapping is in `DefaultGame.ini`, not hard-coded effect selection.

## Saved asset inventory

- `/Game/ContextEffects/CFX_DefaultSkin`: 6 entries (Walk/Land x Default/Concrete/Glass), each with a distinct or surface-appropriate sound plus `/Game/Effects/Particles/Footsteps/NS_Footsteps`.
- `/Game/Benchmarks/ContextEffects/CFX_AlternateCharacter`: 2 populated, deliberately different entries.
- `/Game/Effects/Blueprints/B_FootStep`: compiled substantive event graph.
- `/Game/Characters/Heroes/Mannequin/Animations/AnimModifiers/FootstepEffectTagModifier`: compiled idempotent modifier graph.
- `/Game/Benchmarks/ContextEffects/B_ContextEffectsValidation`: Call-In-Editor instruction/control panel Blueprint.
- `/Game/Benchmarks/ContextEffects/B_ContextEffectsValidationCharacter`: native-backed interactive harness with Walk/Land, library switch/clear, and context switch actions.
- `/Game/Benchmarks/ContextEffects/L_ContextEffectsValidation`: three named pads with Default, `PM_Concrete`, and `PM_Glass` physical surfaces, plus two harness actors configured with different libraries.
- `/Game/Benchmarks/ContextEffects/A_ContextFX_Walk` and `A_ContextFX_Land`: dedicated animation copies; shared source animations were not modified.
- `Config/DefaultGame.ini`: Default, SurfaceType2 (Concrete), and SurfaceType3 (Glass) map to their existing `SurfaceType.*` gameplay tags.

Reproduction scripts are `create_assets.py`, `edit_blueprints.py`, and `verify_delivery.py` beside this file. They use native Unreal Editor asset and Blueprint graph APIs; the resulting `.uasset`/`.umap` files above are saved and committed, not generated only at test time.

## Executed verification

### C++ compile

Executed the requested `Build.bat LyraEditor Win64 Development` command with modules `LyraGame+LyraEditor+ShooterCoreRuntime`, `-WaitMutex`, `-NoHotReloadFromIDE`, and 16 parallel actions after the final C++ source addition. Result: **Succeeded**, exit code 0. Full log: `Saved/BenchmarkBuild.log`.

### Blueprint compile and independent asset readback

Executed `UnrealEditor-Cmd.exe` with `-run=pythonscript`, `-unattended`, `-nullrhi`, and `-nosound` against `verify_delivery.py`. Result: exit code 0, **0 errors, 1 warning**. Full log: `Saved/ContextEffectsVerify.log`.

Observed assertions/log evidence:

- Default library entry count 6; alternate count 2; each library loaded twice before query (no accumulated results).
- Walk and Land against Default, Concrete, and Glass each returned exactly 1 sound and 1 Niagara system.
- unmatched Jump/Glass returned empty arrays.
- `B_FootStep`, modifier, validation controls, and validation character recompiled and read back as `BS_UP_TO_DATE`; graph node counts were 8, 7, 3, and 3.
- both copied animations and the validation map loaded independently.
- map check: 0 errors, 0 warnings.
- saved map contained `Surface_Default`, `Surface_Concrete`, `Surface_Glass`, `Character_DefaultLibrary`, and `Character_AlternateLibrary`; physical-material overrides and the two different initial library references were asserted.
- terminal marker: `VERIFY_DELIVERY_SUCCESS`.

The one commandlet warning is an editor-generated comment node without `NodeGuid` in the modifier graph. It did not cause a Blueprint compile or map error, but may affect deterministic cooking and is recorded rather than hidden.

### Static review performed

- Confirmed no component tick or all-character scan was introduced.
- Confirmed actor registrations are replaced/removed and owned by the world subsystem.
- Confirmed failed surface lookup clears its output tag and all query output arrays are reset.
- Confirmed invalid assets are skipped independently and dedicated-server spawning exits before presentation.

## Manual validation procedure

Open `/Game/Benchmarks/ContextEffects/L_ContextEffectsValidation`. Select either `Character_DefaultLibrary` or `Character_AlternateLibrary` and use the ContextFX Call-In-Editor actions to select Default/Concrete/Glass context, trigger Walk/Land, switch library, clear libraries, or restore a library. The two placed actors have independent initial library references. The three large pads carry the named physical surfaces for traced animation events.

For modifier inspection, apply `FootstepEffectTagModifier` to the two dedicated validation animation copies. The graph first removes `ContextFX_Modifier`, then recreates it with Walk notifies at 0.15 (`foot_l`) and 0.55 (`foot_r`), trace enabled on Visibility with a -75 Z endpoint and owner ignored.

## Not executed / limitations

- No rendered PIE session and no audible playback were executed. The final asset validation deliberately used NullRHI and `-nosound`; therefore visual appearance, audible differentiation, and actual in-world Walk/Land presentation are **not claimed as runtime-passed**.
- No dedicated-server, two-client, respawn/travel, or normal Lyra gameplay/weapon regression session was run. Dedicated-server suppression and lifecycle behavior were compiled and statically inspected only.
- The Modifier was not interactively applied twice in the Animation Editor. Its graph compiled and the remove-then-recreate structure was inspected, but resulting notify counts after two real applications were not measured.
- Animation-editor ContextFX library/surface preview UI was not implemented. Runtime/data asset editing and the dedicated validation harness are present.
- The validation harnesses are functional native-backed test actors rather than full playable Lyra pawns; the map proves distinct saved per-actor configuration by readback, while multiplayer character behavior remains unexecuted.
