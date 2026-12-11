import unreal, json, traceback
from pathlib import Path

root = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
feature = next(p.name for p in (root / 'Benchmarks').iterdir() if (p / 'scope.json').exists())
report = {'feature': feature, 'assets': [], 'errors': []}
preserved_nodes = {'K2Node_FunctionEntry', 'K2Node_FunctionResult', 'K2Node_CustomEvent', 'K2Node_Tunnel'}
assets = {}

def load(path):
    obj = unreal.load_asset(path)
    if not obj:
        raise RuntimeError('Asset load failed: ' + path)
    assets[path] = obj
    return obj

def cdo(obj):
    return unreal.get_default_object(obj.generated_class())

def clear_graphs(path):
    obj = load(path)
    entry = {'path': path, 'graphs': []}
    for graph in unreal.BlueprintEditorLibrary.list_graphs(obj):
        editor = unreal.BlueprintGraphEditor.get_graph_editor(graph)
        nodes = list(editor.list_all_nodes())
        for node in nodes:
            for pin in node.list_all_pins():
                pin.break_pin_links()
        editor.remove_nodes([n for n in nodes if n.get_class().get_name() not in preserved_nodes])
        for comment in list(editor.list_comment_nodes()):
            editor.remove_comment_node(comment)
        remaining = list(editor.list_all_nodes())
        unexpected = [n.get_class().get_name() for n in remaining if n.get_class().get_name() not in preserved_nodes]
        if unexpected:
            raise RuntimeError(path + ': remaining implementation nodes: ' + str(unexpected))
        entry['graphs'].append({'name': graph.get_name(), 'before_nodes': len(nodes), 'after_nodes': len(remaining)})
    report['assets'].append(entry)
    return obj

def cleared_property(path, prop, value, default=False):
    obj = assets.get(path) or load(path)
    target = cdo(obj) if default else obj
    before = target.get_editor_property(prop)
    before_count = len(before) if hasattr(before, '__len__') else None
    target.set_editor_property(prop, value)
    report['assets'].append({'path': path, 'cleared_property': prop, 'before_count': before_count, 'default_object': default})

try:
    if feature == 'interaction':
        scope = json.loads((root / 'Benchmarks' / feature / 'scope.json').read_text(encoding='utf-8-sig'))
        for path in scope['blueprint_shell_assets']:
            clear_graphs(path)
        cleared_property('/ShooterExplorer/Input/Abilities/GA_Interact', 'default_interaction_widget_class', None, True)
        cleared_property('/ShooterExplorer/Input/Abilities/GA_ToggleInventory', 'WidgetToSpawn', None, True)
        cleared_property('/ShooterExplorer/Items/B_InteractableRock', 'option', unreal.InteractionOption(), True)
        cleared_property('/ShooterExplorer/Items/B_InteractableRock', 'static_inventory', unreal.InventoryPickup(), True)
        obj = load('/ShooterExplorer/Input/Abilities/AbilitySet_InventoryTest')
        rows = list(obj.get_editor_property('granted_gameplay_abilities'))
        kept = [r for r in rows if r.get_editor_property('ability').get_name() not in ('GA_Interact_C', 'GA_ToggleInventory_C')]
        if len(rows) - len(kept) != 2:
            raise RuntimeError('Expected exactly two feature abilities')
        obj.set_editor_property('granted_gameplay_abilities', kept)
        report['assets'].append({'path': obj.get_path_name(), 'removed_ability_count': 2})
        obj = load('/ShooterExplorer/Input/Actions/InputData_InventoryTest')
        rows = list(obj.get_editor_property('ability_input_actions'))
        kept = [r for r in rows if r.get_editor_property('input_action').get_name() not in ('IA_Interact', 'IA_ToggleInventory')]
        if len(rows) - len(kept) != 2:
            raise RuntimeError('Expected exactly two feature input actions')
        obj.set_editor_property('ability_input_actions', kept)
        report['assets'].append({'path': obj.get_path_name(), 'removed_input_action_count': 2})
        obj = load('/ShooterExplorer/Input/Mappings/IMC_InventoryTest')
        rows = list(obj.get_editor_property('default_key_mappings').get_editor_property('mappings'))
        actions = {r.get_editor_property('action') for r in rows if r.get_editor_property('action').get_name() in ('IA_Interact', 'IA_ToggleInventory')}
        if not actions:
            raise RuntimeError('Expected at least one feature mapping, got: ' + str([(r.get_editor_property('action').get_name()) for r in rows]))
        for action in actions:
            obj.unmap_all_keys_from_action(action)
        report['assets'].append({'path': obj.get_path_name(), 'removed_mapping_actions': len(actions)})
    elif feature == 'accolades':
        for path in ['/ShooterCore/Accolades/B_ElimChainProcessor', '/ShooterCore/Accolades/B_ElimStreakProcessor', '/ShooterCore/Accolades/B_AccoladeRelay', '/ShooterCore/UserInterface/Notifications/Accolades/W_AccoladeHostWidget', '/ShooterCore/UserInterface/Notifications/Accolades/W_AccoladeToast']:
            clear_graphs(path)
        cleared_property('/ShooterCore/Accolades/B_ElimChainProcessor', 'elim_chain_tags', {}, True)
        cleared_property('/ShooterCore/Accolades/B_ElimStreakProcessor', 'elim_streak_tags', {}, True)
        cleared_property('/ShooterCore/Accolades/AccoladeDataRegistry', 'DataSources', [])
        table = load('/ShooterCore/Accolades/DT_BasicShooterAccolades')
        rows = list(unreal.DataTableFunctionLibrary.get_data_table_row_names(table))
        for row in rows:
            unreal.DataTableFunctionLibrary.remove_data_table_row(table, row)
        report['assets'].append({'path': table.get_path_name(), 'removed_table_rows': len(rows)})
        toast = assets['/ShooterCore/UserInterface/Notifications/Accolades/W_AccoladeToast']
        umg = unreal.get_default_object(unreal.load_class(None, '/Script/UMGToolSet.UMGToolSet'))
        tree = umg.call_method('GetWidgets', args=(toast,))
        widgets = list(tree.get_editor_property('Widgets'))
        if widgets:
            if not umg.call_method('RemoveWidget', args=(toast, widgets[0].get_editor_property('Widget'))):
                raise RuntimeError('Could not remove toast layout')
        # UWidgetBlueprint's arrays are not exposed to Python property setters.
        # UE's native SET command uses PreEditChange/ImportText/PostEditChange.
        world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
        toast.modify()
        for prop in ('Animations', 'Bindings', 'WidgetVariableNameToGuidMap'):
            unreal.SystemLibrary.execute_console_command(world, 'set ' + toast.get_path_name() + ' ' + prop + ' ()')
            unreal.SystemLibrary.execute_console_command(world, 'getall WidgetBlueprint ' + prop + ' OUTER=' + toast.get_outer().get_path_name() + ' NAME=' + toast.get_name())
        report['assets'].append({'path': toast.get_path_name(), 'cleared_widget_layout_and_animations': True})
    elif feature == 'context-effects':
        clear_graphs('/Game/Effects/Blueprints/B_FootStep')
        clear_graphs('/Game/Characters/Heroes/Mannequin/Animations/AnimModifiers/FootstepEffectTagModifier')
        cleared_property('/Game/ContextEffects/CFX_DefaultSkin', 'context_effects', [])
    else:
        raise RuntimeError('Unknown feature: ' + feature)

    report['compile'] = {}
    for path, obj in assets.items():
        if isinstance(obj, unreal.Blueprint):
            success = unreal.BlueprintEditorLibrary.compile_blueprint(obj)
            report['compile'][path] = success
            if not success:
                raise RuntimeError('Blueprint compilation failed: ' + path)
    report['save'] = {}
    for path, obj in assets.items():
        success = unreal.EditorAssetLibrary.save_loaded_asset(obj, False)
        report['save'][path] = success
        if not success:
            raise RuntimeError('Save failed: ' + path)
except Exception:
    report['errors'].append(traceback.format_exc())
finally:
    out = root / 'Saved' / 'BenchmarkPreparation' / 'prepared.json'
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps(report, indent=2), encoding='utf-8')
    print('BENCHMARK_PREPARATION ' + str(out))
if report['errors']:
    raise RuntimeError(report['errors'][0])
