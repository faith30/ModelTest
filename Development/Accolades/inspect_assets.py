import unreal, json
from pathlib import Path
out = Path(unreal.Paths.project_dir()) / 'Saved/Accolades'
out.mkdir(parents=True, exist_ok=True)
paths = ['/ShooterCore/Accolades/'+n for n in ['B_AccoladeRelay','AccoladeDataRegistry','EAS_BasicShooterAcolades']]+['/ShooterCore/Experiences/LAS_ShooterGame_StandardHUD','/ShooterCore/ShooterCore','/ShooterCore/UserInterface/Notifications/Accolades/W_AccoladeHostWidget']
result={}
for p in paths:
    a=unreal.load_asset(p)
    result[p]={'class':str(a.get_class()),'text':unreal.TextLibrary.conv_object_to_text(a).to_string() if False else str(a)}
    if isinstance(a,unreal.Blueprint):
        result[p]['parent']=str(unreal.BlueprintEditorLibrary.get_blueprint_parent_class(a))
        result[p]['graphs']={str(g.get_name()):[str(n.get_name()) for n in unreal.BlueprintGraphEditor.get_graph_editor(g).list_all_nodes()] for g in unreal.BlueprintEditorLibrary.list_graphs(a)}
        a=unreal.get_default_object(a.generated_class())
    for key in ['actions','registry_type','item_struct','data_sources','location_name','widget_tree']:
        try: result[p][key]=str(a.get_editor_property(key))
        except: pass
    if p.endswith('W_AccoladeHostWidget'):
        try: result[p]['widgets']=str(unreal.UMGToolSet.get_widgets(unreal.load_asset(p)))
        except Exception as e: result[p]['widgets_error']=str(e)
result['api']={n:getattr(unreal,n).__doc__ for n in ['DataRegistrySource_DataTable','DataRegistrySource','UMGToolSet'] if hasattr(unreal,n)}
result['registry_source_api']=[x for x in dir(unreal) if 'DataRegistry' in x or 'UMGTool' in x]
(out/'inspection.json').write_text(json.dumps(result,indent=2),encoding='utf-8')
