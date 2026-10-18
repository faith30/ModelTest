import unreal,json
out={}
for p in ['/Game/Effects/Blueprints/B_FootStep','/Game/Characters/Heroes/Mannequin/Animations/AnimModifiers/FootstepEffectTagModifier','/Game/Characters/Heroes/B_Hero_Default']:
 b=unreal.load_asset(p); c=unreal.get_default_object(b.generated_class())
 out[p]={'class':str(type(c)),'props':str(c),'dir':[x for x in dir(c) if not x.startswith('_')], 'graphs':{}}
 for g in unreal.BlueprintEditorLibrary.list_graphs(b):
  e=unreal.BlueprintGraphEditor.get_graph_editor(g)
  out[p]['graphs'][g.get_name()]=[{'name':n.get_name(),'pins':[(str(x.get_pin_name()),x.get_pin_value()) for x in n.list_all_pins()]} for n in e.list_all_nodes()]
for p in ['/Game/ContextEffects/DT_AnimEffectTags','/Game/ContextEffects/DT_SurfaceTypes']:
 out[p]=unreal.DataTableFunctionLibrary.export_data_table_to_json_string(unreal.load_asset(p))
open(unreal.Paths.project_dir()+'Benchmarks/context-effects/evidence/investigation.json','w').write(json.dumps(out,indent=2))


