import unreal,json
out={}
for p in ['/Game/Effects/Blueprints/B_FootStep','/Game/Characters/Heroes/Mannequin/Animations/AnimModifiers/FootstepEffectTagModifier','/Game/Characters/Heroes/B_Hero_Default']:
 b=unreal.load_asset(p); c=unreal.get_default_object(b.generated_class())
 v={}
 for n in unreal.BlueprintEditorLibrary.list_member_variable_names(b,False):
  try:v[n]=str(c.get_editor_property(n))
  except Exception as e:v[n]=str(e)
 out[p]={'parent':str(unreal.BlueprintEditorLibrary.get_blueprint_parent_class(b)),'vars':v}
 if 'B_FootStep' in p:
  sub=unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
  out[p]['components']=[str(unreal.SubobjectDataBlueprintFunctionLibrary.get_object(sub.k2_find_subobject_data_from_handle(h))) for h in sub.k2_gather_subobject_data_for_blueprint(b)]
for name in ['GameplayTag','GameplayTagContainer','NiagaraSystem','AnimationModifier','BlueprintEditorLibrary','EditorLevelLibrary']:
 out[name]=[x for x in dir(getattr(unreal,name)) if not x.startswith('_')]
open(unreal.Paths.project_dir()+'Benchmarks/context-effects/evidence/investigation2.json','w').write(json.dumps(out,indent=2))
