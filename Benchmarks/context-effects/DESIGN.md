# Context Effects implementation design

All work is performed in the supplied workspace and current branch, without another model/agent or reference implementation.

## Runtime responsibilities

- `UAnimNotify_LyraContextEffects`: validates mesh/world/owner, transforms socket-relative offsets, performs the configured trace with physical-material return, and dispatches the full interface payload to the owner and implementing components. A short-lived nested dispatch scope suppresses duplicate playback when an actor forwards the event to a component also found by the notify. Dedicated servers return before presentation work.
- `ULyraContextEffectComponent`: combines caller and current character contexts, converts successful surface hits via project settings, registers defaults at BeginPlay and unregisters at EndPlay. Context and library updates replace state. Active audio/Niagara are pruned on events and stopped when switching/clearing libraries; there is no per-frame character scan.
- `ULyraContextEffectsLibrary`: synchronous soft loading is a deliberate choice for deterministic small libraries. State transitions are Unloaded → Loading → Loaded. Reload replaces all previous entries. Each valid SoundBase/NiagaraSystem survives independently of invalid/wrong-class references. Query results are reset, effect tags compare exactly, contexts use `HasAllExact`, and empty entries match only empty requests.
- `ULyraContextEffectsSubsystem`: a separate library set per actor, actor EndPlay/Destroyed cleanup, and World deinitialization cleanup. No fixed actor names or global library fallback. Attached payloads use local offsets; unattached payloads use the notify's resolved world transform.
- Animation preview queries the selected library directly and never registers a preview actor with the runtime subsystem.

## Authored resources

- The default and alternative libraries contain six Walk/Land × Default/Concrete/Glass entries, plus an optional Concrete + Character context accent. The optional accent also demonstrates that multiple matching entries contribute.
- `B_FootStep` preserves its class/interface/variables. Its graph validates hit/client/enabled state, extracts impact point/normal, compares the right-foot bone, computes orientation, converts surface enum and updates a single persistent Niagara component's user parameters and trigger.
- `FootstepEffectTagModifier` preserves existing function signatures. The graph rebuilds only its named ContextFX track, creates typed notifies, and sets event, socket, offsets and trace parameters. Default authoring times are 0.1 seconds left/landing and 0.6 seconds right walk; the function accepts explicit StartTime and SocketName for other authoring callers. Shared source animations are never edited.
- The validation actor holds editable mesh, library and animation references. Its Blueprint graph routes keyboard events separately to character A and B. It forwards its owner interface event to its component deliberately, exercising the same duplicate-protection path as real character forwarding.
- `B_Hero_Default` receives only a context component configured with the default library; its existing event graph and public gameplay logic remain intact.

## Editor tooling and verification policy

Python uses native BlueprintEditorLibrary/SubobjectDataSubsystem/AssetTools/level APIs and saves real `.uasset`/`.umap` files. A small LyraEditor helper creates ordinary K2 call/cast nodes and applies the standard AnimationModifier API; it contains no runtime footstep behavior. Authoring scripts are reproducibility aids, not substitutes for saved resources.

Validation levels are reported separately: source review, C++ build, Blueprint compile, fresh-process asset readback, runtime/PIE, rendered screenshot/audio, multiplayer and unrelated gameplay regression. Failure logs are retained; only actually executed checks can pass. Final results and limitations are in RESULTS.md.
