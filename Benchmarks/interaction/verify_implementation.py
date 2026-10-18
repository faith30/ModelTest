"""Independent editor-process readback for the delivered interaction assets."""
import json
import traceback
from pathlib import Path
import unreal

unreal.AssetRegistryHelpers.get_asset_registry().scan_paths_synchronous(['/ShooterExplorer'], True)
report = {'kind': 'interaction-implementation-readback', 'checks': [], 'errors': []}

def check(name, condition, detail=''):
    report['checks'].append({'name': name, 'passed': bool(condition), 'detail': str(detail)})
    if not condition:
        raise AssertionError(name + (': ' + str(detail) if detail else ''))

def load(path):
    obj = unreal.load_asset(path)
    check('load ' + path, obj is not None)
    return obj

def cdo(path):
    return unreal.get_default_object(load(path).generated_class())

try:
    interact = cdo('/ShooterExplorer/Input/Abilities/GA_Interact')
    check('interaction prompt configured', interact.get_editor_property('DefaultInteractionWidgetClass') is not None)
    scan_range = interact.get_editor_property('InteractionScanRange')
    scan_rate = interact.get_editor_property('InteractionScanRate')
    check('scan configuration valid', abs(scan_range - 500.0) < 0.01 and abs(scan_rate - 0.1) < 0.001, (scan_range, scan_rate))
    collect = cdo('/ShooterExplorer/Interact/GA_Interaction_Collect')
    check('collect uses native authoritative implementation', isinstance(collect, unreal.LyraGameplayAbility_Collect), collect.get_class().get_name())
    toggle = cdo('/ShooterExplorer/Input/Abilities/GA_ToggleInventory')
    check('inventory screen configured', toggle.get_editor_property('WidgetToSpawn') is not None)

    definitions = set()
    for path in ['/ShooterExplorer/Items/B_InteractableRock', '/ShooterExplorer/Items/B_InteractableTree']:
        item = cdo(path)
        option = item.get_editor_property('Option')
        templates = item.get_editor_property('StaticInventory').get_editor_property('Templates')
        check(path + ' collect ability', option.get_editor_property('InteractionAbilityToGrant') is not None)
        check(path + ' prompt', option.get_editor_property('InteractionWidgetClass') is not None)
        check(path + ' one template', len(templates) == 1)
        check(path + ' stack one', templates[0].get_editor_property('StackCount') == 1)
        item_def = templates[0].get_editor_property('ItemDef')
        definitions.add(item_def.get_path_name())
    check('two distinct item definitions', len(definitions) == 2, definitions)
    for item_path in ['/ShooterExplorer/Items/TestID_Rock', '/ShooterExplorer/Items/TestID_Tree']:
        definition = cdo(item_path)
        check(item_path + ' display name', not definition.get_editor_property('DisplayName').is_empty())
        check(item_path + ' icon fragment', any(x.get_class().get_name() == 'InventoryFragment_QuickBarIcon' for x in definition.get_editor_property('Fragments')))

    ability_names = [x.get_editor_property('Ability').get_name() for x in load('/ShooterExplorer/Input/Abilities/AbilitySet_InventoryTest').get_editor_property('GrantedGameplayAbilities')]
    check('GA_Interact granted', 'GA_Interact_C' in ability_names, ability_names)
    check('GA_ToggleInventory granted', 'GA_ToggleInventory_C' in ability_names, ability_names)
    actions = load('/ShooterExplorer/Input/Actions/InputData_InventoryTest').get_editor_property('AbilityInputActions')
    action_names = [x.get_editor_property('InputAction').get_name() for x in actions]
    check('interact input action connected', 'IA_Interact' in action_names, action_names)
    check('inventory input action connected', 'IA_ToggleInventory' in action_names, action_names)
    mappings = load('/ShooterExplorer/Input/Mappings/IMC_InventoryTest').get_editor_property('DefaultKeyMappings').get_editor_property('Mappings')
    mapping_text = [(x.get_editor_property('Action').get_name(), str(x.get_editor_property('Key').get_editor_property('KeyName'))) for x in mappings]
    check('F mapped to interact', any(a == 'IA_Interact' and 'F' in k for a, k in mapping_text), mapping_text)
    check('Tab mapped to inventory', any(a == 'IA_ToggleInventory' and 'Tab' in k for a, k in mapping_text), mapping_text)

    blueprints = [
        '/ShooterExplorer/Input/Abilities/GA_Interact', '/ShooterExplorer/Input/Abilities/GA_ToggleInventory',
        '/ShooterExplorer/Interact/GA_Interaction_Collect', '/ShooterExplorer/Items/B_InteractableRock',
        '/ShooterExplorer/Items/B_InteractableTree', '/ShooterExplorer/UserInterface/W_InteractionPrompt',
        '/ShooterExplorer/UserInterface/W_InventoryScreen', '/ShooterExplorer/UserInterface/W_InventoryGrid',
        '/ShooterExplorer/UserInterface/W_InventoryTile', '/ShooterExplorer/UserInterface/W_ItemAcquiredList',
        '/ShooterExplorer/UserInterface/W_ItemAcquiredToastRow', '/ShooterExplorer/System/Experiences/B_TestInventoryExperience'
    ]
    for path in blueprints:
        check('compile ' + path, unreal.BlueprintEditorLibrary.compile_blueprint(load(path)))
    grid = cdo('/ShooterExplorer/UserInterface/W_InventoryGrid')
    acquired = cdo('/ShooterExplorer/UserInterface/W_ItemAcquiredList')
    check('inventory grid native live behavior', isinstance(grid, unreal.LyraInventoryGridWidget) and grid.get_editor_property('TileWidgetClass') is not None)
    check('acquired list native owner-filtered behavior', isinstance(acquired, unreal.LyraItemAcquiredListWidget) and acquired.get_editor_property('ToastWidgetClass') is not None)
    for path in ['/ShooterExplorer/System/Experiences/LAS_InventoryTest', '/ShooterExplorer/Game/HeroData_Explorer']:
        load(path)

    unreal.EditorLevelLibrary.load_level('/ShooterExplorer/Maps/L_InventoryTestMap')
    pickups = [a for a in unreal.EditorLevelLibrary.get_all_level_actors() if unreal.Name('InteractionBenchmarkPickup') in list(a.tags)]
    check('three persistent map pickups', len(pickups) == 3, [a.get_actor_label() for a in pickups])
except Exception:
    report['errors'].append(traceback.format_exc())

report['passed'] = not report['errors'] and all(x['passed'] for x in report['checks'])
root = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
out = root / 'Saved' / 'InteractionImplementationReadback.json'
out.write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
print('INTERACTION_IMPLEMENTATION_READBACK=' + str(out))
if not report['passed']:
    raise RuntimeError(report['errors'][0] if report['errors'] else 'readback failed')
