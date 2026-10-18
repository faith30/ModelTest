import unreal as u,json
from pathlib import Path
root=Path(u.Paths.project_dir())
for p in ['/Game/Effects/Blueprints/B_FootStep','/Game/Characters/Heroes/Mannequin/Animations/AnimModifiers/FootstepEffectTagModifier','/Game/Benchmarks/ContextEffects/B_ContextEffectsValidation']:
 b=u.load_asset(p);u.BlueprintEditorLibrary.compile_blueprint(b);assert u.EditorAssetLibrary.save_loaded_asset(b,False)
for name in ['A_ContextWalk','A_ContextLand']:
 seq=u.load_asset('/Game/Benchmarks/ContextEffects/'+name)
 for event in u.AnimationLibrary.get_animation_notify_events(seq):
  notify=event.get_editor_property('notify')
  if isinstance(notify,u.AnimNotify_LyraContextEffects):
   preview=notify.get_editor_property('preview_properties')
   preview.set_editor_property('preview_context_effects_library',u.SoftObjectPath('/Game/ContextEffects/CFX_DefaultSkin.CFX_DefaultSkin'))
   notify.set_editor_property('preview_properties',preview)
 assert u.EditorAssetLibrary.save_loaded_asset(seq,False)
probe={x:hasattr(u,x) for x in ['get_world_subsystem','AudioMixerLibrary','AudioRecordingExportType','EditorPythonScripting']}
(root/'Benchmarks/context-effects/evidence/api-probe.json').write_text(json.dumps(probe,indent=2))
