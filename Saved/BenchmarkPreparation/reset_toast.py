import unreal, json, traceback
from pathlib import Path
root = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
path = '/ShooterCore/UserInterface/Notifications/Accolades/W_AccoladeToast'
report = {'asset': path, 'errors': []}
try:
    toast = unreal.load_asset(path)
    api = unreal.get_default_object(unreal.load_class(None, '/Script/UMGToolSet.UMGToolSet'))
    tree = api.call_method('GetWidgets', args=(toast,))
    parent = tree.get_editor_property('Info').get_editor_property('ParentClass')
    report['parent_class'] = parent.get_path_name()
    refs = list(unreal.EditorAssetLibrary.find_package_referencers_for_asset(path, True))
    report['referencers'] = refs
    allowed = '/ShooterCore/UserInterface/Notifications/Accolades/W_AccoladeHostWidget'
    if any(str(r) not in (allowed, path) for r in refs):
        raise RuntimeError('Unexpected referencers: ' + str(refs))
    factory = unreal.WidgetBlueprintFactory()
    factory.set_editor_property('parent_class', parent)
    if not unreal.EditorAssetLibrary.delete_asset(path):
        raise RuntimeError('Delete failed')
    toast = unreal.AssetToolsHelpers.get_asset_tools().create_asset('W_AccoladeToast', path.rsplit('/', 1)[0], unreal.WidgetBlueprint, factory)
    if not toast:
        raise RuntimeError('Create failed')
    tree = api.call_method('GetWidgets', args=(toast,))
    widgets = list(tree.get_editor_property('Widgets'))
    if widgets and not api.call_method('RemoveWidget', args=(toast, widgets[0].get_editor_property('Widget'))):
        raise RuntimeError('Could not remove factory default widget')
    for graph in unreal.BlueprintEditorLibrary.list_graphs(toast):
        editor = unreal.BlueprintGraphEditor.get_graph_editor(graph)
        editor.remove_nodes(list(editor.list_all_nodes()))
    report['compile_succeeded'] = unreal.BlueprintEditorLibrary.compile_blueprint(toast)
    if not report['compile_succeeded']:
        raise RuntimeError('Compile failed')
    report['save_succeeded'] = unreal.EditorAssetLibrary.save_loaded_asset(toast, False)
    if not report['save_succeeded']:
        raise RuntimeError('Save failed')
    report['widget_count'] = len(api.call_method('GetWidgets', args=(toast,)).get_editor_property('Widgets'))
    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    for prop in ('Animations', 'Bindings'):
        unreal.SystemLibrary.execute_console_command(world, 'getall WidgetBlueprint ' + prop + ' OUTER=' + toast.get_outer().get_path_name() + ' NAME=' + toast.get_name())
except Exception:
    report['errors'].append(traceback.format_exc())
(root / 'Saved' / 'BenchmarkPreparation' / 'toast-reset.json').write_text(json.dumps(report, indent=2), encoding='utf-8')
if report['errors']:
    raise RuntimeError(report['errors'][0])
