"""Author only the accolade assets through native editor APIs; safe to rerun."""
import unreal as u, json, traceback
from pathlib import Path
ROOT=Path(u.Paths.project_dir())
OUT=ROOT/'Saved/Accolades'
OUT.mkdir(parents=True,exist_ok=True)
B=u.BlueprintEditorLibrary
G=u.BlueprintGraphEditor
UMG=u.get_default_object(u.load_class(None,'/Script/UMGToolSet.UMGToolSet'))
def umg(name,*args): return UMG.call_method(name,args=args)
def load(path):
    obj=u.load_asset(path)
    assert obj, path
    return obj
def prop(obj,name,value): obj.set_editor_property(name,value)
def tag(name):
    t=u.GameplayTag()
    t.import_text('(TagName="'+name+'")')
    return t
def save(bp):
    if isinstance(bp,u.Blueprint): assert B.compile_blueprint(bp), bp.get_path_name()
    assert u.EditorAssetLibrary.save_loaded_asset(bp,False), bp.get_path_name()
def connect(a,b): assert a.try_create_connection(b), (a.get_pin_name(),b.get_pin_name())
def clear_graph(bp,name):
    graph=B.find_graph(bp,name)
    if graph:
        ed=G.get_graph_editor(graph)
        for n in ed.list_all_nodes():
            if n.get_class().get_name() not in ['K2Node_FunctionEntry','K2Node_FunctionResult']: ed.remove_nodes([n])
        return ed
    return None
def override_call(bp,event,func,arg,returns=False):
    if returns:
        graph=B.find_graph(bp,event) or B.add_function_override(bp,event)
        ed=G.get_graph_editor(graph)
        nodes=ed.list_all_nodes()
        entry=next(n for n in nodes if n.get_class().get_name()=='K2Node_FunctionEntry')
        result=next(n for n in nodes if n.get_class().get_name()=='K2Node_FunctionResult')
        for n in nodes:
            if n not in [entry,result]: ed.remove_nodes([n])
    else:
        ed=G.get_graph_editor(B.find_event_graph(bp))
        entry=ed.find_event_node(event) or B.add_event_override(bp,event,u.IntPoint(0,0))
    call=ed.add_call_function_node(func)
    call.set_node_pos(u.IntPoint(350,0))
    connect(entry.find_then_pin(),call.find_execute_pin())
    connect(entry.find_output_pin(arg),call.find_input_pin(arg))
    if returns:
        result.set_node_pos(u.IntPoint(700,0))
        connect(call.find_then_pin(),result.find_execute_pin())
        connect(call.find_output_pin('ReturnValue'),result.find_input_pin('ReturnValue'))

report={}
try:
    prefix='Lyra.ShooterGame.Accolade.'
    chain={n:tag(prefix+'EliminationChain.'+str(n)+'x') for n in [2,3,4]}
    streak={n:tag(prefix+'EliminationStreak.'+str(n)) for n in [5,10,15,20]}
    for name,values,field in [('B_ElimChainProcessor',chain,'ElimChainTags'),('B_ElimStreakProcessor',streak,'ElimStreakTags')]:
        bp=load('/ShooterCore/Accolades/'+name)
        cdo=u.get_default_object(bp.generated_class())
        prop(cdo,field,values)
        if name=='B_ElimChainProcessor': prop(cdo,'ChainTimeLimit',4.5)
        save(bp)
        report[name]=str(cdo.get_editor_property(field))
    rows=[]
    names=['Double Elimination','Triple Elimination','Quadruple Elimination','Killing Spree','Rampage','Unstoppable','Legendary']
    icons=['DoubleElimination','TripleElimination','QuadrupleElimination','Streak5','Streak10','Streak15','Streak20']
    alltags=[prefix+'EliminationChain.'+str(n)+'x' for n in [2,3,4]]+[prefix+'EliminationStreak.'+str(n) for n in [5,10,15,20]]
    for i,(name,icon,t) in enumerate(zip(names,icons,alltags)):
        previous=alltags[:i] if i<3 else alltags[3:i]
        rows.append(dict(Name=t,DisplayName=name,Sound='/Game/Audio/MetaSounds/sfx_KillingSpree_nl_meta_Preset.sfx_KillingSpree_nl_meta_Preset',Icon='/Game/UI/Hud/Art/T_UI_Icon_Accolade_'+icon+'.T_UI_Icon_Accolade_'+icon,DisplayDuration=2.8,LocationTag=tg if False else '(TagName="HUD.Slot.TopAccolades")',AccoladeTags='(GameplayTags=((TagName="'+t+'")))',CancelAccoladesWithTag='(GameplayTags=('+','.join('(TagName="'+p+'")' for p in previous)+'))'))
    table=load('/ShooterCore/Accolades/DT_BasicShooterAccolades')
    assert u.DataTableFunctionLibrary.fill_data_table_from_json_string(table,json.dumps(rows)), 'table import'
    save(table)
    registry=load('/ShooterCore/Accolades/AccoladeDataRegistry')
    for n in ['RegistryType','ItemStruct','DataSources']:
        try: report[n]=str(registry.get_editor_property(n))
        except Exception as e: report[n]=str(e)
    sources=list(registry.get_editor_property('DataSources'))
    source=sources[0] if sources else u.new_object(u.load_class(None,'/Script/DataRegistry.DataRegistrySource_DataTable'),outer=registry,name='AccoladesTableSource')
    prop(source,'SourceTable',table)
    prop(registry,'DataSources',[source])
    save(registry)
    relay=load('/ShooterCore/Accolades/B_AccoladeRelay')
    B.reparent_blueprint(relay,u.load_class(None,'/Script/ShooterCoreRuntime.LyraAccoladeRelay'))
    clear_graph(relay,'EventGraph')
    override_call(relay,'RouteAward','/Script/ShooterCoreRuntime.LyraAccoladeRelay.SendAwardToOwner','Award')
    save(relay)
    toast=load('/ShooterCore/UserInterface/Notifications/Accolades/W_AccoladeToast')
    B.reparent_blueprint(toast,u.load_class(None,'/Script/ShooterCoreRuntime.LyraAccoladeToast'))
    tree=umg('GetWidgets',toast)
    for item in tree.widgets:
        if item.parent is None: umg('RemoveWidget',toast,item.widget)
    root=umg('AddWidget',toast,u.Border.static_class(),'AccoladeCard',None,-1).widget
    root.set_brush_color(u.LinearColor(0.015,0.035,0.07,0.92))
    root.set_padding(u.Margin(24,12,24,12))
    box=umg('AddWidget',toast,u.HorizontalBox.static_class(),'AccoladeContent',root,-1).widget
    icon=umg('AddWidget',toast,u.Image.static_class(),'AccoladeIcon',box,-1)
    brush=icon.widget.get_editor_property('Brush'); size=brush.get_editor_property('ImageSize'); size.import_text('(X=80,Y=80)'); brush.set_editor_property('ImageSize',size); prop(icon.widget,'Brush',brush)
    icon.slot.set_vertical_alignment(u.VerticalAlignment.V_ALIGN_CENTER)
    text=umg('AddWidget',toast,u.TextBlock.static_class(),'AccoladeName',box,-1)
    text.widget.set_text('ELIMINATION ACCOLADE')
    font=text.widget.get_editor_property('Font'); font.set_editor_property('Size',27); prop(text.widget,'Font',font)
    text.widget.set_color_and_opacity(u.SlateColor(specified_color=u.LinearColor(1,0.82,0.25,1)))
    text.slot.set_padding(u.Margin(18,0,0,0)); text.slot.set_vertical_alignment(u.VerticalAlignment.V_ALIGN_CENTER)
    save(toast)
    host=load('/ShooterCore/UserInterface/Notifications/Accolades/W_AccoladeHostWidget')
    tree=umg('GetWidgets',host)
    report['old_host_tree']=str(tree)
    for item in tree.widgets:
        if item.parent is None: umg('RemoveWidget',host,item.widget)
    umg('AddWidget',host,u.Overlay.static_class(),'AccoladePanel',None,-1)
    clear_graph(host,'EventGraph')
    # The Widget blueprint owns actual widget creation and removal, with its owning
    # player and editable class visibly wired. Native AttachToast only hosts/presents it.
    ed=clear_graph(host,'CreateAccoladeWidget')
    nodes=ed.list_all_nodes()
    entry=next(n for n in nodes if n.get_class().get_name()=='K2Node_FunctionEntry')
    result=next(n for n in nodes if n.get_class().get_name()=='K2Node_FunctionResult')
    create=ed.add_call_function_node('/Script/UMG.WidgetBlueprintLibrary.Create')
    create.set_node_pos(u.IntPoint(300,0))
    owner=ed.add_call_function_node('/Script/UMG.Widget.GetOwningPlayer')
    owner.set_node_pos(u.IntPoint(0,180))
    cls=ed.add_get_member_variable_node('ToastClass')
    cls.set_node_pos(u.IntPoint(0,280))
    attach=ed.add_call_function_node('/Script/ShooterCoreRuntime.LyraAccoladeHostWidget.AttachToast')
    attach.set_node_pos(u.IntPoint(600,0)); result.set_node_pos(u.IntPoint(950,0))
    connect(entry.find_then_pin(),create.find_execute_pin())
    connect(owner.find_output_pin('ReturnValue'),create.find_input_pin('OwningPlayer'))
    connect(cls.find_output_pin('ToastClass'),create.find_input_pin('WidgetType'))
    connect(create.find_then_pin(),attach.find_execute_pin())
    connect(create.find_output_pin('ReturnValue'),attach.find_input_pin('Widget'))
    connect(entry.find_output_pin('Entry'),attach.find_input_pin('Entry'))
    connect(attach.find_then_pin(),result.find_execute_pin())
    connect(attach.find_output_pin('ReturnValue'),result.find_input_pin('ReturnValue'))
    ed=G.get_graph_editor(B.find_event_graph(host))
    event=B.add_event_override(host,'DestroyAccoladeWidget',u.IntPoint(0,0))
    remove=ed.add_call_function_node('/Script/UMG.Widget.RemoveFromParent')
    remove.set_node_pos(u.IntPoint(350,0))
    connect(event.find_then_pin(),remove.find_execute_pin())
    connect(event.find_output_pin('Widget'),remove.find_self_pin())
    cdo=u.get_default_object(host.generated_class())
    prop(cdo,'LocationName',tag('HUD.Slot.TopAccolades'))
    prop(cdo,'ToastClass',toast.generated_class())
    registrytype=registry.get_editor_property('RegistryType')
    report['registry_type_final']=str(registrytype)
    # Retain the registry identity referenced by ShooterCore's existing registration action.
    prop(cdo,'RegistryType',registrytype)
    save(host)
    report['complete']=True
except Exception:
    report['error']=traceback.format_exc()
    u.log_error(report['error'])
finally:
    (OUT/'asset-authoring.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
if 'error' in report: raise RuntimeError(report['error'])
