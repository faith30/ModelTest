# ShooterExplorer interaction implementation

## Design

- `ULyraGameplayAbility_Interact` owns the local line-of-sight scan and prompt descriptors. Its authority-side task grants only the nearby option abilities that are not already present, and removes only handles it granted. Both tasks query immediately, then at the configured rate, and clear timers with the ability.
- Interface discovery accepts either an Actor or any ActorComponent. Options may use an ability granted to the player or a valid ability handle on the target ASC; event customization is invoked before activation.
- `ULyraGameplayAbility_Collect` is the server-authoritative terminal operation. It rechecks target lifetime, distance and visibility, validates all configured templates, adds them to the initiating controller's inventory, then destroys the replicated collectable. Game-thread ordering plus `IsActorBeingDestroyed` makes a contested pickup single-winner.
- Inventory data stays in the existing replicated `ULyraInventoryManagerComponent`. The only change there is broadcasting the same positive-delta message on authority so standalone/listen-host UI is consistent with owning clients' fast-array callback.
- The authored Widget Blueprint layouts remain at the required paths. Inventory grid/tile and acquired-list behavior is supplied by native parent widgets: they filter messages to the owning controller's inventory, rebuild from replicated state, and unregister on destruction. `GA_ToggleInventory` continues to use the shared CommonUI show-widget parent.

## Persistent resource hookup

- `GA_Interact`: 500 cm / 0.1 s scan and `W_InteractionPrompt`.
- `GA_Interaction_Collect`: reparented to `ULyraGameplayAbility_Collect`.
- `GA_ToggleInventory`: `W_InventoryScreen` configured.
- `AbilitySet_InventoryTest`: interact and toggle abilities restored without removing map/marker abilities.
- `InputData_InventoryTest`: both tagged actions restored; `IMC_InventoryTest`: `F` and `Tab` restored without removing existing mappings.
- `B_InteractableRock` and new `B_InteractableTree`: one `StackCount=1` template each, pointing at distinct `TestID_Rock`/`TestID_Tree` definitions. Both definitions have display names and distinct `InventoryFragment_QuickBarIcon` resources.
- `L_InventoryTestMap`: three actors tagged `InteractionBenchmarkPickup` were saved near PlayerStart. Existing Experience, action set, HeroData, map/marker mappings and scene actors were retained.

## Verification performed

- C++ module build: passed, `LyraGame+LyraEditor+ShooterCoreRuntime`, Development Win64. Log: `Saved/InteractionBuild.log`.
- Asset creation/configuration: passed under rebuilt editor modules. Report: `Saved/InteractionAssetRestore.json`; transcript: `Saved/InteractionAssetRestore.log`.
- Independent process asset readback: passed. It reloads configuration, compiles 12 modified/dependent Blueprints, checks two definitions/icons, input/AbilitySet, native UI bases, Experience resources, and three saved map actors. Report: `Saved/InteractionImplementationReadback.json`; transcript: `Saved/InteractionImplementationReadback.log`.
- Static source review: completed for authority gates, invalid interface/ASC/spec exits, timer/indicator/listener cleanup, duplicate ability prevention, and owner filtering.

## Not run / limitations

- No rendered PIE session was executed. Visual layout, CommonUI focus restoration and audible/visible toast timing are not claimed as runtime-verified.
- No two-client network PIE/session was executed. Server authority and replication paths are implemented and compiled, but contention, death/respawn, Pawn swap and travel were not empirically exercised.
- Packaging was not run.
- `W_InteractionPrompt` retains its authored static designer presentation; option text is available on `FInteractionOption`, but the stripped prompt graph was not rebuilt to dynamically format every option field.

## Reproduction

Open `/ShooterExplorer/Maps/L_InventoryTestMap`. The existing Experience selects `LAS_InventoryTest`/`HeroData_Explorer`; look at one of the three labeled pickups, use `F`, then use `Tab`. For configuration-only verification, execute `Benchmarks/interaction/verify_implementation.py` with the command template from the task.
