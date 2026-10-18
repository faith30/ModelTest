# ShooterExplorer interaction delivery

Implementation assumptions: template pickups contain one or more item definitions with StackCount=1; existing instance transfer/stack merge/consumption remain outside scope. UI is a game-and-menu overlay so F can still be used while the backpack is open. The native parent classes implement behavior; the existing GA and widget Blueprint paths retain persistent defaults and Designer trees.

Responsibilities:
- InteractionStatics collects Actor and registered ActorComponent interfaces and shares range (avatar-to-hit-surface distance), visibility and pawn-eye obstruction checks between preview and authoritative input.
- GA_Interact owns the scan task, input task, ability grant task and Indicators. Grants are deduplicated by ability class and scoped to the pawn ability lifetime; the client submits its selected actor through GAS TargetData; the server independently re-traces and requires that same actor.
- GA_Interaction_Collect is server-only. PickupableStatics validates all Templates, claims the world actor on the game thread, adds to the instigating controller's existing inventory, rolls back an unsuccessful batch, and destroys the replicated actor only after success. No client-side hiding.
- LyraInteractableComponent is an optional reusable component target; it can resolve a pre-existing ability on its owner's ASC and customize gameplay event magnitude/object. Lyra abilities require a Lyra ASC; incompatible combinations fail safely.
- Tile/row widgets read names and icons from item fragments. Grid snapshots/reconciles local inventory instances, including definitions arriving late through replication. The persistent acquired widget observes only its owning controller, suppresses its initial inventory snapshot, deduplicates by instance, and expires rows. Timers clear in NativeDestruct; there are no global gameplay-message listeners to duplicate. This polling approach also handles the public inventory's lack of an authority-side AddEntry broadcast, without editing that subsystem.
- Inventory screen uses the CommonUI GameMenu layer, restores its previous layer on close, and permits Tab/Escape to close. The toggle ability cleans its screen/deactivation delegate when canceled.

Persisted wiring:
- F / Tab are Enhanced Input pressed triggers in IMC_InventoryTest; existing map/marker/emote mappings and native movement/look/weapon input entries remain.
- AbilitySet_InventoryTest adds GA_Interact and GA_ToggleInventory and retains map/marker abilities. LAS grants the set; duplicate direct Experience grant is removed. HeroData binds InputData; duplicate LAS input binding is removed.
- Experience adds W_ItemAcquiredList to HUD.Slot.TopAccolades; existing HUD/actions remain.
- Rock/Pine definitions each contain PickupIcon name and QuickBarIcon texture fragments, with authored/imported PNG icons saved as textures.
- L_InventoryTestMap includes Explorer_Pickup_1/2/3 near the first spawn, using Rock/Pine/Rock templates, replicated actors and blocking visibility collision. Original map actors remain.

Run: open /ShooterExplorer/Maps/L_InventoryTestMap and Play. Approach/aim at a pickup, F to collect; Tab to inspect the backpack. The three added objects are around (-650,-2100,152).

Validation status and final evidence are recorded in VALIDATION.md. Scripts are reproducible authoring/test helpers; saved uassets and the umap are the actual delivery.
