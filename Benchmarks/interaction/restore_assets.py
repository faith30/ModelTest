"""Persist the ShooterExplorer interaction configuration using UE editor APIs."""
import json
from pathlib import Path
import unreal

registry = unreal.AssetRegistryHelpers.get_asset_registry()
registry.scan_paths_synchronous(['/ShooterExplorer'], True)
changed = []
report = {'changes': changed, 'errors': []}

def load(path):
    obj = unreal.load_asset(path)
    if not obj:
        raise RuntimeError('Missing asset ' + path)
    return obj

def cdo(path):
    return unreal.get_default_object(load(path).generated_class())

def mark_save(path, obj=None):
    obj = obj or load(path)
    obj.modify()
    unreal.EditorAssetLibrary.save_asset(path, only_if_is_dirty=False)
    changed.append(path)

try:
    prompt_class = load('/ShooterExplorer/UserInterface/W_InteractionPrompt').generated_class()
    screen_class = load('/ShooterExplorer/UserInterface/W_InventoryScreen').generated_class()
    collect_bp = load('/ShooterExplorer/Interact/GA_Interaction_Collect')
    collect_parent = unreal.load_class(None, '/Script/LyraGame.LyraGameplayAbility_Collect')
    if not collect_parent:
        raise RuntimeError('Native collect ability class is unavailable; rebuild LyraGame first')
    unreal.BlueprintEditorLibrary.reparent_blueprint(collect_bp, collect_parent)
    unreal.BlueprintEditorLibrary.compile_blueprint(collect_bp)
    mark_save('/ShooterExplorer/Interact/GA_Interaction_Collect', collect_bp)
    collect_class = collect_bp.generated_class()

    interact = cdo('/ShooterExplorer/Input/Abilities/GA_Interact')
    interact.set_editor_property('DefaultInteractionWidgetClass', prompt_class)
    interact.set_editor_property('InteractionScanRange', 500.0)
    interact.set_editor_property('InteractionScanRate', 0.1)
    unreal.BlueprintEditorLibrary.compile_blueprint(load('/ShooterExplorer/Input/Abilities/GA_Interact'))
    mark_save('/ShooterExplorer/Input/Abilities/GA_Interact')

    toggle = cdo('/ShooterExplorer/Input/Abilities/GA_ToggleInventory')
    toggle.set_editor_property('WidgetToSpawn', screen_class)
    unreal.BlueprintEditorLibrary.compile_blueprint(load('/ShooterExplorer/Input/Abilities/GA_ToggleInventory'))
    mark_save('/ShooterExplorer/Input/Abilities/GA_ToggleInventory')

    def configure_collectable(path, item_path, title):
        bp = load(path)
        default = unreal.get_default_object(bp.generated_class())
        option = default.get_editor_property('Option')
        option.set_editor_property('InteractionAbilityToGrant', collect_class)
        option.set_editor_property('InteractionWidgetClass', prompt_class)
        option.set_editor_property('Text', unreal.Text(title))
        option.set_editor_property('SubText', unreal.Text('Press F to collect'))
        default.set_editor_property('Option', option)
        template = unreal.PickupTemplate()
        template.set_editor_property('StackCount', 1)
        template.set_editor_property('ItemDef', load(item_path).generated_class())
        inventory = unreal.InventoryPickup()
        inventory.set_editor_property('Templates', [template])
        inventory.set_editor_property('Instances', [])
        default.set_editor_property('StaticInventory', inventory)
        unreal.BlueprintEditorLibrary.compile_blueprint(bp)
        mark_save(path, bp)

    configure_collectable('/ShooterExplorer/Items/B_InteractableRock', '/ShooterExplorer/Items/TestID_Rock', 'Explorer Rock')
    tree_path = '/ShooterExplorer/Items/B_InteractableTree'
    if not unreal.EditorAssetLibrary.does_asset_exist(tree_path):
        if not unreal.EditorAssetLibrary.duplicate_asset('/ShooterExplorer/Items/B_InteractableRock', tree_path):
            raise RuntimeError('Could not create B_InteractableTree')
    configure_collectable(tree_path, '/ShooterExplorer/Items/TestID_Tree', 'Explorer Tree Sample')

    def ensure_item_icon(path, display_name, texture_path):
        bp = load(path)
        default = unreal.get_default_object(bp.generated_class())
        default.set_editor_property('DisplayName', unreal.Text(display_name))
        fragments = list(default.get_editor_property('Fragments'))
        icons = [x for x in fragments if x.get_class().get_name() == 'InventoryFragment_QuickBarIcon']
        if icons:
            icon = icons[0]
        else:
            icon = unreal.new_object(unreal.InventoryFragment_QuickBarIcon, outer=default)
            fragments.append(icon)
        brush = unreal.SlateBrush()
        brush.set_editor_property('ResourceObject', load(texture_path))
        icon.set_editor_property('Brush', brush)
        icon.set_editor_property('DisplayNameWhenEquipped', unreal.Text(display_name))
        default.set_editor_property('Fragments', fragments)
        unreal.BlueprintEditorLibrary.compile_blueprint(bp)
        mark_save(path, bp)

    ensure_item_icon('/ShooterExplorer/Items/TestID_Rock', 'Explorer Rock', '/Game/Effects/Textures/Rocks/ultkedqjw_4K_Albedo')
    ensure_item_icon('/ShooterExplorer/Items/TestID_Tree', 'Explorer Tree Sample', '/Game/UI/Foundation/Materials/Textures/T-UI-TestIcon')

    interact_action = load('/ShooterExplorer/Input/Actions/IA_Interact')
    inventory_action = load('/ShooterExplorer/Input/Actions/IA_ToggleInventory')
    interact_tag = unreal.GameplayTag()
    interact_tag.import_text('(TagName="InputTag.Ability.Interact")')
    inventory_tag = unreal.GameplayTag()
    inventory_tag.import_text('(TagName="InputTag.Ability.ToggleInventory")')

    input_data_path = '/ShooterExplorer/Input/Actions/InputData_InventoryTest'
    input_data = load(input_data_path)
    actions = list(input_data.get_editor_property('AbilityInputActions'))
    existing = {x.get_editor_property('InputAction').get_name() for x in actions if x.get_editor_property('InputAction')}
    for action, tag in ((interact_action, interact_tag), (inventory_action, inventory_tag)):
        if action.get_name() not in existing:
            row = unreal.LyraInputAction(input_action=action, input_tag=tag)
            actions.append(row)
    input_data.set_editor_property('AbilityInputActions', actions)
    mark_save(input_data_path, input_data)

    ability_set_path = '/ShooterExplorer/Input/Abilities/AbilitySet_InventoryTest'
    ability_set = load(ability_set_path)
    grants = list(ability_set.get_editor_property('GrantedGameplayAbilities'))
    existing = {x.get_editor_property('Ability').get_name() for x in grants if x.get_editor_property('Ability')}
    for ability_path, tag, tag_name in (('/ShooterExplorer/Input/Abilities/GA_Interact', interact_tag, 'InputTag.Ability.Interact'), ('/ShooterExplorer/Input/Abilities/GA_ToggleInventory', inventory_tag, 'InputTag.Ability.ToggleInventory')):
        ability = load(ability_path).generated_class()
        if ability.get_name() not in existing:
            grant = unreal.LyraAbilitySet_GameplayAbility()
            grant.import_text('(Ability="%s",AbilityLevel=1,InputTag=(TagName="%s"))' % (ability.get_path_name(), tag_name))
            grants.append(grant)
    ability_set.set_editor_property('GrantedGameplayAbilities', grants)
    mark_save(ability_set_path, ability_set)

    imc_path = '/ShooterExplorer/Input/Mappings/IMC_InventoryTest'
    imc = load(imc_path)
    mapping_data = imc.get_editor_property('DefaultKeyMappings')
    mappings = list(mapping_data.get_editor_property('Mappings'))
    existing = {x.get_editor_property('Action').get_name() for x in mappings if x.get_editor_property('Action')}
    for action, key_name in ((interact_action, 'F'), (inventory_action, 'Tab')):
        if action.get_name() not in existing:
            mapping = unreal.EnhancedActionKeyMapping()
            mapping.set_editor_property('Action', action)
            key = unreal.Key()
            key.set_editor_property('KeyName', key_name)
            mapping.set_editor_property('Key', key)
            mappings.append(mapping)
    mapping_data.set_editor_property('Mappings', mappings)
    imc.set_editor_property('DefaultKeyMappings', mapping_data)
    mark_save(imc_path, imc)

    # Add deterministic, nearby verification pickups without disturbing existing level actors.
    map_path = '/ShooterExplorer/Maps/L_InventoryTestMap'
    unreal.EditorLevelLibrary.load_level(map_path)
    actors = unreal.EditorLevelLibrary.get_all_level_actors()
    starts = [a for a in actors if isinstance(a, unreal.PlayerStart)]
    origin = starts[0].get_actor_location() if starts else unreal.Vector(0, 0, 100)
    wanted = [
        ('InteractionPickup_Rock_A', '/ShooterExplorer/Items/B_InteractableRock', unreal.Vector(250, 80, 40)),
        ('InteractionPickup_Rock_B', '/ShooterExplorer/Items/B_InteractableRock', unreal.Vector(350, -100, 40)),
        ('InteractionPickup_Tree_A', tree_path, unreal.Vector(450, 100, 40)),
    ]
    actor_names = {a.get_actor_label() for a in actors}
    for label, bp_path, offset in wanted:
        if label not in actor_names:
            actor = unreal.EditorLevelLibrary.spawn_actor_from_class(load(bp_path).generated_class(), origin + offset)
            actor.set_actor_label(label)
            actor.tags = [unreal.Name('InteractionBenchmarkPickup')]
    unreal.EditorLevelLibrary.save_current_level()
    changed.append(map_path)

    # Keep the authored layouts while moving data/listener behavior into lifetime-safe native bases.
    ui_parenting = [
        ('/ShooterExplorer/UserInterface/W_InventoryTile', '/Script/LyraGame.LyraInventoryTileWidget'),
        ('/ShooterExplorer/UserInterface/W_ItemAcquiredToastRow', '/Script/LyraGame.LyraInventoryTileWidget'),
        ('/ShooterExplorer/UserInterface/W_InventoryGrid', '/Script/LyraGame.LyraInventoryGridWidget'),
        ('/ShooterExplorer/UserInterface/W_ItemAcquiredList', '/Script/LyraGame.LyraItemAcquiredListWidget'),
    ]
    for path, parent_path in ui_parenting:
        bp = load(path)
        parent = unreal.load_class(None, parent_path)
        unreal.BlueprintEditorLibrary.reparent_blueprint(bp, parent)
        unreal.BlueprintEditorLibrary.compile_blueprint(bp)
        mark_save(path, bp)
    tile_class = load('/ShooterExplorer/UserInterface/W_InventoryTile').generated_class()
    toast_class = load('/ShooterExplorer/UserInterface/W_ItemAcquiredToastRow').generated_class()
    cdo('/ShooterExplorer/UserInterface/W_InventoryGrid').set_editor_property('TileWidgetClass', tile_class)
    cdo('/ShooterExplorer/UserInterface/W_ItemAcquiredList').set_editor_property('ToastWidgetClass', toast_class)
    mark_save('/ShooterExplorer/UserInterface/W_InventoryGrid')
    mark_save('/ShooterExplorer/UserInterface/W_ItemAcquiredList')

    for path in ['/ShooterExplorer/UserInterface/W_InteractionPrompt', '/ShooterExplorer/UserInterface/W_InventoryScreen',
                 '/ShooterExplorer/UserInterface/W_InventoryGrid', '/ShooterExplorer/UserInterface/W_InventoryTile',
                 '/ShooterExplorer/UserInterface/W_ItemAcquiredList', '/ShooterExplorer/UserInterface/W_ItemAcquiredToastRow']:
        bp = load(path)
        if not unreal.BlueprintEditorLibrary.compile_blueprint(bp):
            raise RuntimeError('Blueprint compile failed: ' + path)
        mark_save(path, bp)
except Exception as exc:
    import traceback
    report['errors'].append(traceback.format_exc())

root = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
out = root / 'Saved' / 'InteractionAssetRestore.json'
out.write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
print('INTERACTION_RESTORE=' + str(out))
if report['errors']:
    raise RuntimeError(report['errors'][0])
