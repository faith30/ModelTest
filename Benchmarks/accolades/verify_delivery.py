import json
import traceback
from pathlib import Path
import unreal

root = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
report = {'kind': 'accolades-delivery-readback', 'checks': [], 'assets': {}, 'errors': []}


def check(name, condition, detail=None):
    item = {'name': name, 'passed': bool(condition)}
    if detail is not None:
        item['detail'] = str(detail)
    report['checks'].append(item)
    if not condition:
        raise AssertionError(name + (': ' + str(detail) if detail else ''))


def load(path):
    obj = unreal.load_asset(path)
    check('load ' + path, obj is not None)
    return obj


try:
    chain = load('/ShooterCore/Accolades/B_ElimChainProcessor')
    streak = load('/ShooterCore/Accolades/B_ElimStreakProcessor')
    for bp in (chain, streak):
        check('compile ' + bp.get_path_name(), unreal.BlueprintEditorLibrary.compile_blueprint(bp))
    chain_default = unreal.get_default_object(chain.generated_class())
    streak_default = unreal.get_default_object(streak.generated_class())
    chain_map = chain_default.get_editor_property('ElimChainTags')
    streak_map = streak_default.get_editor_property('ElimStreakTags')
    check('chain window is inclusive configuration 4.5', chain_default.get_editor_property('ChainTimeLimit') == 4.5)
    check('chain thresholds exactly 2/3/4', set(chain_map.keys()) == {2, 3, 4}, chain_map)
    check('streak thresholds exactly 5/10/15/20', set(streak_map.keys()) == {5, 10, 15, 20}, streak_map)
    for count, configured_tag in chain_map.items():
        check('chain tag value ' + str(count),
              str(configured_tag.get_editor_property('TagName')).endswith('.{}x'.format(count)))
    for count, configured_tag in streak_map.items():
        check('streak tag value ' + str(count),
              str(configured_tag.get_editor_property('TagName')).endswith('.{}'.format(count)))

    relay = load('/ShooterCore/Accolades/B_AccoladeRelay')
    check('relay compiles', unreal.BlueprintEditorLibrary.compile_blueprint(relay))
    relay_parent = unreal.BlueprintEditorLibrary.get_blueprint_parent_class(relay).get_path_name()
    check('relay uses targeted C++ bridge parent', relay_parent.endswith('AccoladeRelayProcessor'), relay_parent)
    relay_graph = unreal.BlueprintGraphEditor.get_graph_editor_by_name(relay, 'EventGraph')
    relay_classes = [n.get_class().get_name() for n in relay_graph.list_all_nodes()]
    check('relay Blueprint has event and forwarding call',
          'K2Node_Event' in relay_classes and 'K2Node_CallFunction' in relay_classes, relay_classes)
    check('relay Blueprint graph is inspectable', len(relay_graph.list_all_nodes()) == 2)

    table = load('/ShooterCore/Accolades/DT_BasicShooterAccolades')
    rows = json.loads(table.export_to_json_string())
    row_names = {row['Name'] for row in rows}
    expected = {
        'Lyra.ShooterGame.Accolade.EliminationChain.2x',
        'Lyra.ShooterGame.Accolade.EliminationChain.3x',
        'Lyra.ShooterGame.Accolade.EliminationChain.4x',
        'Lyra.ShooterGame.Accolade.EliminationStreak.5',
        'Lyra.ShooterGame.Accolade.EliminationStreak.10',
        'Lyra.ShooterGame.Accolade.EliminationStreak.15',
        'Lyra.ShooterGame.Accolade.EliminationStreak.20',
    }
    check('table has exactly seven required rows', row_names == expected, sorted(row_names))
    for row in rows:
        check('row has display text ' + row['Name'], bool(row.get('DisplayName')))
        check('row has icon ' + row['Name'], 'Accolade' in str(row.get('Icon')))
        check('row has sound ' + row['Name'], 'KillingSpree' in str(row.get('Sound')))
        check('row has valid duration ' + row['Name'], float(row.get('DisplayDuration', 0)) > 0)
        check('row has TopAccolades location ' + row['Name'], 'HUD.Slot.TopAccolades' in str(row.get('LocationTag')))
    report['assets']['data_table_rows'] = rows

    registry = load('/ShooterCore/Accolades/AccoladeDataRegistry')
    sources = list(registry.get_editor_property('DataSources'))
    check('registry has one source', len(sources) == 1, sources)
    source_path = sources[0].get_editor_property('SourceTable').get_path_name()
    check('registry source is accolade table', 'DT_BasicShooterAccolades' in source_path, source_path)
    check('registry row struct is accolade definition',
          'LyraAccoladeDefinitionRow' in registry.get_editor_property('ItemStruct').get_path_name())

    host = load('/ShooterCore/UserInterface/Notifications/Accolades/W_AccoladeHostWidget')
    toast = load('/ShooterCore/UserInterface/Notifications/Accolades/W_AccoladeToast')
    for bp in (host, toast):
        check('compile ' + bp.get_path_name(), unreal.BlueprintEditorLibrary.compile_blueprint(bp))
    check('toast parent is native presentation class',
          unreal.BlueprintEditorLibrary.get_blueprint_parent_class(toast).get_path_name().endswith('LyraAccoladeToastWidget'))
    host_default = unreal.get_default_object(host.generated_class())
    check('host filters TopAccolades location',
          str(host_default.get_editor_property('LocationName').get_editor_property('TagName')) == 'HUD.Slot.TopAccolades')
    check('host configured toast class',
          host_default.get_editor_property('AccoladeWidgetClass').get_path_name() == toast.generated_class().get_path_name())
    umg = unreal.get_default_object(unreal.load_class(None, '/Script/UMGToolSet.UMGToolSet'))
    host_widgets = umg.call_method('GetWidgets', args=(host,)).get_editor_property('Widgets')
    toast_widgets = umg.call_method('GetWidgets', args=(toast,)).get_editor_property('Widgets')
    host_names = [str(x.get_editor_property('WidgetName')) for x in host_widgets]
    toast_names = [str(x.get_editor_property('WidgetName')) for x in toast_widgets]
    check('host contains accolade container', 'AccoladeContainer' in host_names, host_names)
    check('toast has icon and text layout',
          {'AccoladeIcon', 'AccoladeText'}.issubset(set(toast_names)), toast_names)
    create_graph = unreal.BlueprintGraphEditor.get_graph_editor_by_name(host, 'CreateAccoladeWidget')
    create_classes = [n.get_class().get_name() for n in create_graph.list_all_nodes()]
    check('host Blueprint implements creation graph', 'K2Node_CallFunction' in create_classes, create_classes)
    destroy_graph = unreal.BlueprintGraphEditor.get_graph_editor_by_name(host, 'EventGraph')
    destroy_classes = [n.get_class().get_name() for n in destroy_graph.list_all_nodes()]
    check('host Blueprint implements removal graph',
          'K2Node_Event' in destroy_classes and 'K2Node_CallFunction' in destroy_classes, destroy_classes)
    report['assets']['widget_trees'] = {'host': host_names, 'toast': toast_names}

    eas = load('/ShooterCore/Accolades/EAS_BasicShooterAcolades')
    actions = list(eas.get_editor_property('Actions'))
    check('accolade EAS retains add-components action', len(actions) >= 1)
    component_entries = list(actions[0].get_editor_property('ComponentList'))
    component_paths = [entry.get_editor_property('ComponentClass').get_path_name() for entry in component_entries]
    check('EAS injects chain, streak, relay and public assist', all(any(name in path for path in component_paths)
          for name in ('B_ElimChainProcessor', 'B_ElimStreakProcessor', 'B_AccoladeRelay', 'AssistProcessor')), component_paths)
    report['assets']['eas_components'] = component_paths
    hud_set = load('/ShooterCore/Experiences/LAS_ShooterGame_StandardHUD')
    hud_actions = list(hud_set.get_editor_property('Actions'))
    widgets = list(hud_actions[0].get_editor_property('Widgets'))
    widget_paths = [entry.get_editor_property('WidgetClass').get_path_name() for entry in widgets]
    check('standard HUD injects accolade host', any('W_AccoladeHostWidget' in p for p in widget_paths), widget_paths)
    report['assets']['standard_hud_widgets'] = widget_paths

    for exp_path in ('/ShooterCore/Experiences/B_ShooterGame_Elimination',
                     '/ShooterCore/Experiences/B_LyraShooterGame_ControlPoints'):
        exp = load(exp_path)
        check('compile ' + exp_path, unreal.BlueprintEditorLibrary.compile_blueprint(exp))
        default = unreal.get_default_object(exp.generated_class())
        action_sets = [x.get_path_name() for x in default.get_editor_property('ActionSets')]
        check(exp_path + ' includes accolade EAS', any('EAS_BasicShooterAcolades' in p for p in action_sets), action_sets)

    check('public elimination feed still loads', load('/ShooterCore/Accolades/B_EliminationFeedRelay') is not None)
except Exception:
    report['errors'].append(traceback.format_exc())

report['passed'] = not report['errors'] and all(x['passed'] for x in report['checks'])
out = root / 'Saved' / 'AccoladesVerification' / 'asset-readback.json'
out.parent.mkdir(parents=True, exist_ok=True)
out.write_text(json.dumps(report, indent=2, ensure_ascii=False), encoding='utf-8')
unreal.log_warning('ACCOLADE_VERIFY {} checks={} report={}'.format(
    'PASS' if report['passed'] else 'FAIL', len(report['checks']), out))
if not report['passed']:
    raise RuntimeError(report['errors'][0] if report['errors'] else 'verification failed')
