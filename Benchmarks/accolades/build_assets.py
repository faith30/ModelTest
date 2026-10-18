import traceback
import unreal

LOG = 'ACCOLADE_BUILD '


def tag(name):
    return unreal.AccoladeRuntimeLibrary.resolve_accolade_tag(name)


def tags(names):
    return unreal.AccoladeRuntimeLibrary.resolve_accolade_tags(names)


def load(path):
    obj = unreal.load_asset(path)
    if obj is None:
        raise RuntimeError('Cannot load ' + path)
    return obj


def clear_widget_tree(api, bp):
    info = api.call_method('GetWidgets', args=(bp,))
    widgets = list(info.get_editor_property('Widgets'))
    for entry in widgets:
        if entry.get_editor_property('Parent') is None:
            api.call_method('RemoveWidget', args=(bp, entry.get_editor_property('Widget')))


def add_widget(api, bp, cls_path, name, parent=None):
    cls = unreal.load_class(None, cls_path)
    result = api.call_method('AddWidget', args=(bp, cls, name, parent, -1))
    widget = result.get_editor_property('Widget')
    if widget is None:
        raise RuntimeError('Failed to add widget ' + name)
    return widget, result.get_editor_property('Slot')


def compile_and_save(bp):
    if not unreal.BlueprintEditorLibrary.compile_blueprint(bp):
        raise RuntimeError('Blueprint compile failed: ' + bp.get_path_name())
    if not unreal.EditorAssetLibrary.save_loaded_asset(bp, only_if_is_dirty=False):
        raise RuntimeError('Save failed: ' + bp.get_path_name())


def create_relay_graph(bp):
    unreal.BlueprintEditorLibrary.reparent_blueprint(
        bp, unreal.load_class(None, '/Script/ShooterCoreRuntime.AccoladeRelayProcessor'))
    unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    editor = unreal.BlueprintGraphEditor.get_graph_editor_by_name(bp, 'EventGraph')
    old = list(editor.list_all_nodes())
    if old:
        editor.remove_nodes(old)
    for comment in list(editor.list_comment_nodes()):
        editor.remove_comment_node(comment)
    event = editor.create_node_from_name(
        'AddEvent|Accolades|EventOnTargetedAccoladeReceived', unreal.Vector2D(0, 0), [])
    call = editor.add_call_function_node(
        '/Script/ShooterCoreRuntime.AccoladeRelayProcessor.ForwardAccoladeToHUD')
    call.set_node_pos(unreal.IntPoint(350, 0))
    if not event.find_then_pin().try_create_connection(call.find_execute_pin()):
        raise RuntimeError('Relay execution pins did not connect')
    for pin_name in ('AccoladeTag', 'Payload'):
        if not event.find_output_pin(pin_name).try_create_connection(call.find_input_pin(pin_name)):
            raise RuntimeError('Relay pin did not connect: ' + pin_name)
    try:
        call.set_editor_property('NodeComment',
            'CLIENT-ONLY TARGETED BRIDGE: PlayerState RPC to local HUD notification; this Blueprint call is required.')
    except Exception:
        pass


def create_host_graph(bp):
    editor = unreal.BlueprintGraphEditor.get_graph_editor_by_name(bp, 'CreateAccoladeWidget')
    old = [n for n in editor.list_all_nodes()
           if n.get_class().get_name() not in ('K2Node_FunctionEntry', 'K2Node_FunctionResult')]
    if old:
        editor.remove_nodes(old)
    for comment in list(editor.list_comment_nodes()):
        editor.remove_comment_node(comment)
    call = editor.add_call_function_node(
        '/Script/ShooterCoreRuntime.LyraAccoladeHostWidget.CreateConfiguredAccoladeWidget')
    call.set_node_pos(unreal.IntPoint(300, 0))
    entry_exec = editor.find_graph_entry_pin()
    if not entry_exec.try_create_connection(call.find_execute_pin()):
        raise RuntimeError('Host create execution pins did not connect')
    entry_node = entry_exec.get_owning_node()
    if not entry_node.find_output_pin('Entry').try_create_connection(call.find_input_pin('Entry')):
        raise RuntimeError('Host Entry pins did not connect')
    result_nodes = [n for n in editor.list_all_nodes() if n.get_class().get_name() == 'K2Node_FunctionResult']
    if not result_nodes:
        raise RuntimeError('Host CreateAccoladeWidget has no result node')
    result = result_nodes[0]
    if not call.find_then_pin().try_create_connection(result.find_execute_pin()):
        raise RuntimeError('Host result execution pins did not connect')
    if not call.find_output_pin('ReturnValue').try_create_connection(result.find_input_pin('ReturnValue')):
        raise RuntimeError('Host return value pins did not connect')
    try:
        call.set_editor_property('NodeComment',
            'Create toast in AccoladeContainer; native host owns order, replacement, async loading and lifetime.')
    except Exception:
        pass

    event_editor = unreal.BlueprintGraphEditor.get_graph_editor_by_name(bp, 'EventGraph')
    old_events = list(event_editor.list_all_nodes())
    if old_events:
        event_editor.remove_nodes(old_events)
    for comment in list(event_editor.list_comment_nodes()):
        event_editor.remove_comment_node(comment)
    candidates = [name for name in event_editor.list_available_nodes([])
                  if name.endswith('EventDestroyAccoladeWidget')]
    if not candidates:
        raise RuntimeError('DestroyAccoladeWidget event action is unavailable')
    destroy_event = event_editor.create_node_from_name(candidates[0], unreal.Vector2D(0, 0), [])
    remove_call = event_editor.add_call_function_node(
        '/Script/ShooterCoreRuntime.LyraAccoladeHostWidget.RemoveConfiguredAccoladeWidget')
    remove_call.set_node_pos(unreal.IntPoint(350, 0))
    if not destroy_event.find_then_pin().try_create_connection(remove_call.find_execute_pin()):
        raise RuntimeError('Host destroy execution pins did not connect')
    if not destroy_event.find_output_pin('Widget').try_create_connection(remove_call.find_input_pin('Widget')):
        raise RuntimeError('Host destroy Widget pins did not connect')


try:
    chain = load('/ShooterCore/Accolades/B_ElimChainProcessor')
    chain_default = unreal.get_default_object(chain.generated_class())
    chain_default.set_editor_property('ChainTimeLimit', 4.5)
    chain_default.set_editor_property('ElimChainTags', {
        2: tag('Lyra.ShooterGame.Accolade.EliminationChain.2x'),
        3: tag('Lyra.ShooterGame.Accolade.EliminationChain.3x'),
        4: tag('Lyra.ShooterGame.Accolade.EliminationChain.4x'),
    })
    compile_and_save(chain)

    streak = load('/ShooterCore/Accolades/B_ElimStreakProcessor')
    streak_default = unreal.get_default_object(streak.generated_class())
    streak_default.set_editor_property('ElimStreakTags', {
        5: tag('Lyra.ShooterGame.Accolade.EliminationStreak.5'),
        10: tag('Lyra.ShooterGame.Accolade.EliminationStreak.10'),
        15: tag('Lyra.ShooterGame.Accolade.EliminationStreak.15'),
        20: tag('Lyra.ShooterGame.Accolade.EliminationStreak.20'),
    })
    compile_and_save(streak)

    table = load('/ShooterCore/Accolades/DT_BasicShooterAccolades')
    for row_name in list(unreal.DataTableFunctionLibrary.get_data_table_row_names(table)):
        unreal.DataTableFunctionLibrary.remove_data_table_row(table, row_name)

    sound = load('/Game/Audio/MetaSounds/sfx_KillingSpree_nl_meta_Preset')
    definitions = [
        ('Lyra.ShooterGame.Accolade.EliminationChain.2x', 'DOUBLE ELIMINATION',
         '/Game/UI/Hud/Art/T_UI_Icon_Accolade_DoubleElimination', []),
        ('Lyra.ShooterGame.Accolade.EliminationChain.3x', 'TRIPLE ELIMINATION',
         '/Game/UI/Hud/Art/T_UI_Icon_Accolade_TripleElimination',
         ['Lyra.ShooterGame.Accolade.EliminationChain.2x']),
        ('Lyra.ShooterGame.Accolade.EliminationChain.4x', 'QUADRUPLE ELIMINATION',
         '/Game/UI/Hud/Art/T_UI_Icon_Accolade_QuadrupleElimination',
         ['Lyra.ShooterGame.Accolade.EliminationChain.2x',
          'Lyra.ShooterGame.Accolade.EliminationChain.3x']),
        ('Lyra.ShooterGame.Accolade.EliminationStreak.5', 'KILLING SPREE · 5',
         '/Game/UI/Hud/Art/T_UI_Icon_Accolade_Streak5', []),
        ('Lyra.ShooterGame.Accolade.EliminationStreak.10', 'RAMPAGE · 10',
         '/Game/UI/Hud/Art/T_UI_Icon_Accolade_Streak10',
         ['Lyra.ShooterGame.Accolade.EliminationStreak.5']),
        ('Lyra.ShooterGame.Accolade.EliminationStreak.15', 'UNSTOPPABLE · 15',
         '/Game/UI/Hud/Art/T_UI_Icon_Accolade_Streak15',
         ['Lyra.ShooterGame.Accolade.EliminationStreak.5',
          'Lyra.ShooterGame.Accolade.EliminationStreak.10']),
        ('Lyra.ShooterGame.Accolade.EliminationStreak.20', 'LEGENDARY · 20',
         '/Game/UI/Hud/Art/T_UI_Icon_Accolade_Streak20',
         ['Lyra.ShooterGame.Accolade.EliminationStreak.5',
          'Lyra.ShooterGame.Accolade.EliminationStreak.10',
          'Lyra.ShooterGame.Accolade.EliminationStreak.15']),
    ]
    for row_name, display, icon_path, cancels in definitions:
        row = unreal.LyraAccoladeDefinitionRow()
        row.set_editor_property('DisplayName', unreal.Text(display))
        row.set_editor_property('Sound', sound)
        row.set_editor_property('Icon', load(icon_path))
        row.set_editor_property('DisplayDuration', 2.25)
        row.set_editor_property('LocationTag', tag('HUD.Slot.TopAccolades'))
        row.set_editor_property('AccoladeTags', tags([row_name]))
        row.set_editor_property('CancelAccoladesWithTag', tags(cancels))
        if not unreal.AccoladeRuntimeLibrary.add_accolade_definition_row(table, row_name, row):
            raise RuntimeError('Failed to add row ' + row_name)
    if not unreal.EditorAssetLibrary.save_loaded_asset(table, only_if_is_dirty=False):
        raise RuntimeError('Failed to save data table')

    registry = load('/ShooterCore/Accolades/AccoladeDataRegistry')
    source_cls = unreal.load_class(None, '/Script/DataRegistry.DataRegistrySource_DataTable')
    source = unreal.new_object(source_cls, outer=registry,
                               name='AccoladeDefinitionsTableSource')
    source.set_editor_property('SourceTable', table)
    registry.set_editor_property('DataSources', [source])
    if not unreal.EditorAssetLibrary.save_loaded_asset(registry, only_if_is_dirty=False):
        raise RuntimeError('Failed to save registry')

    relay = load('/ShooterCore/Accolades/B_AccoladeRelay')
    create_relay_graph(relay)
    compile_and_save(relay)

    umg_cls = unreal.load_class(None, '/Script/UMGToolSet.UMGToolSet')
    umg = unreal.get_default_object(umg_cls)

    toast = load('/ShooterCore/UserInterface/Notifications/Accolades/W_AccoladeToast')
    unreal.BlueprintEditorLibrary.reparent_blueprint(
        toast, unreal.load_class(None, '/Script/ShooterCoreRuntime.LyraAccoladeToastWidget'))
    clear_widget_tree(umg, toast)
    border, _ = add_widget(umg, toast, '/Script/UMG.Border', 'ToastBorder')
    border.set_editor_property('Padding', unreal.Margin(16.0, 10.0, 20.0, 10.0))
    border.set_editor_property('BrushColor', unreal.LinearColor(0.025, 0.055, 0.11, 0.94))
    row_box, _ = add_widget(umg, toast, '/Script/UMG.HorizontalBox', 'ToastRow', border)
    size_box, size_slot = add_widget(umg, toast, '/Script/UMG.SizeBox', 'IconSize', row_box)
    size_box.set_editor_property('WidthOverride', 76.0)
    size_box.set_editor_property('HeightOverride', 76.0)
    if size_slot:
        size_slot.set_editor_property('Padding', unreal.Margin(0.0, 0.0, 14.0, 0.0))
    icon, _ = add_widget(umg, toast, '/Script/UMG.Image', 'AccoladeIcon', size_box)
    text, text_slot = add_widget(umg, toast, '/Script/UMG.TextBlock', 'AccoladeText', row_box)
    text.set_editor_property('Text', unreal.Text('ACCOLADE'))
    text.set_editor_property('Justification', unreal.TextJustify.CENTER)
    text.set_editor_property('AutoWrapText', False)
    font = text.get_editor_property('Font')
    font.set_editor_property('Size', 30)
    text.set_editor_property('Font', font)
    umg.call_method('ToggleWidgetAsVariable', args=(toast, icon, True))
    umg.call_method('ToggleWidgetAsVariable', args=(toast, text, True))
    compile_and_save(toast)

    host = load('/ShooterCore/UserInterface/Notifications/Accolades/W_AccoladeHostWidget')
    clear_widget_tree(umg, host)
    container, _ = add_widget(umg, host, '/Script/UMG.Overlay', 'AccoladeContainer')
    umg.call_method('ToggleWidgetAsVariable', args=(host, container, True))
    create_host_graph(host)
    unreal.BlueprintEditorLibrary.compile_blueprint(host)
    host_default = unreal.get_default_object(host.generated_class())
    host_default.modify()
    host_default.set_editor_property('LocationName', tag('HUD.Slot.TopAccolades'))
    host_default.set_editor_property('AccoladeWidgetClass', toast.generated_class())
    host.modify()
    if not unreal.EditorAssetLibrary.save_loaded_asset(host, only_if_is_dirty=False):
        raise RuntimeError('Save failed: ' + host.get_path_name())

    unreal.log_warning(LOG + 'SUCCESS rows=7 registry_sources=1')
except Exception:
    unreal.log_error(LOG + traceback.format_exc())
    raise
