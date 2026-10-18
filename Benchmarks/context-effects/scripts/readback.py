"""Run in a new editor process after authoring, without saving any loaded asset."""
import unreal as u
import json,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent))
import build_assets as a

out={'kind':'fresh-process asset readback and native query tests','checks':[],'blueprints':{},'libraries':{}}
def check(name,passed,detail=None):
    out['checks'].append({'name':name,'passed':bool(passed),'detail':detail})
    assert passed,(name,detail)

try:
    for path in ['/Game/Effects/Blueprints/B_FootStep','/Game/Characters/Heroes/Mannequin/Animations/AnimModifiers/FootstepEffectTagModifier','/Game/Characters/Heroes/B_Hero_Default','/Game/Benchmarks/ContextEffects/B_ContextEffectsValidation','/Game/Effects/Blueprints/B_WeaponDecals']:
        bp=u.load_asset(path); check('load '+path,bp is not None)
        a.B.compile_blueprint(bp)
        graphs={}; errors=[]
        for graph in a.B.list_graphs(bp):
            ed=a.G.get_graph_editor(graph)
            errors+=list(ed.list_nodes_with_errors())
            graphs[graph.get_name()]=[{'class':n.get_class().get_name(),'pins':[{'name':str(p.get_pin_name()),'value':p.get_pin_value(),'links':[str(q.get_owning_node().get_name())+'.'+str(q.get_pin_name()) for q in p.list_connected_pins()]} for p in n.list_all_pins()]} for n in ed.list_all_nodes()]
        out['blueprints'][path]=graphs
        check('blueprint compile '+path,not errors,[str(n) for n in errors])
    for path in ['/Game/ContextEffects/CFX_DefaultSkin','/Game/Benchmarks/ContextEffects/CFX_AlternateSkin']:
        lib=u.load_asset(path); check('load library '+path,lib is not None)
        entries=lib.get_editor_property('context_effects')
        out['libraries'][path]={'entries':[e.export_text() for e in entries],'queries':[]}
        lib.load_effects()
        for event in ['Walk','Land']:
            for surface in ['Default','Concrete','Glass']:
                sounds,fx=lib.get_effects(a.tag('AnimEffect.Footstep.'+event),a.tags('SurfaceType.'+surface))
                check(path+' '+event+' '+surface,len(sounds)==1 and (event!='Land' or len(fx)>=1))
                out['libraries'][path]['queries'].append({'event':event,'surface':surface,'sounds':[x.get_path_name() for x in sounds],'niagara':[x.get_path_name() for x in fx]})
        sounds,fx=lib.get_effects(a.tag('AnimEffect.Footstep.Walk'),a.tags('SurfaceType.Concrete','SurfaceType.Character'))
        check('two matching entries contribute '+path,len(sounds)==2)
        lib.load_effects()
        sounds,fx=lib.get_effects(a.tag('AnimEffect.Footstep.Walk'),a.tags('SurfaceType.Concrete'))
        check('reload stable '+path,len(sounds)==1)
        for effect,contexts in [('AnimEffect.Footstep',a.tags('SurfaceType.Concrete')),('AnimEffect.Footstep.Jump',a.tags('SurfaceType.Concrete')),('AnimEffect.Footstep.Walk',a.tags()),('AnimEffect.Footstep.Walk',a.tags('SurfaceType'))]:
            sounds,fx=lib.get_effects(a.tag(effect),contexts)
            check('negative exact query '+effect+' '+contexts.export_text(),not sounds and not fx)
    for name,count in [('A_ContextWalk',2),('A_ContextLand',1)]:
        seq=u.load_asset('/Game/Benchmarks/ContextEffects/'+name)
        snapshot=list(u.LyraContextEffectsAuthoringLibrary.describe_notify_events(seq))
        out[name]=snapshot; check('saved notify count '+name,len(snapshot)==count,snapshot)
        preview_paths=[]
        for event in u.AnimationLibrary.get_animation_notify_events(seq):
            notify=event.get_editor_property('notify')
            if isinstance(notify,u.AnimNotify_LyraContextEffects):
                preview_paths.append(notify.get_editor_property('preview_properties').get_editor_property('preview_context_effects_library').export_text())
        out[name+'_preview_libraries']=preview_paths
        check('saved editor preview library '+name,all('CFX_DefaultSkin' in p for p in preview_paths))
    scratch=u.new_object(u.LyraContextEffectsLibrary)
    good='/Game/Audio/Sounds/Movement/Movement_Footstep-Default_L_01.Movement_Footstep-Default_L_01'
    scratch.set_editor_property('context_effects',[u.LyraContextEffects(effect_tag=a.tag('AnimEffect.Footstep.Walk'),context=a.tags(),effects=[u.SoftObjectPath('/Game/Benchmarks/ContextEffects/IntentionallyMissing.IntentionallyMissing'),u.SoftObjectPath('/Engine/BasicShapes/Cube.Cube'),u.SoftObjectPath(good)])])
    scratch.load_effects()
    sounds,fx=scratch.get_effects(a.tag('AnimEffect.Footstep.Walk'),a.tags())
    check('bad path and wrong class do not block valid resource; empty matches empty',len(sounds)==1 and not fx)
    sounds,fx=scratch.get_effects(a.tag('AnimEffect.Footstep.Walk'),a.tags('SurfaceType.Default'))
    check('empty entry rejects nonempty request',not sounds and not fx)
    mapping=u.get_default_object(u.load_class(None,"/Script/LyraGame.LyraContextEffectsSettings")).get_editor_property('SurfaceTypeToContextMap')
    out['surface_map']={str(k):v.export_text() for k,v in mapping.items()}
    check('three project surface mappings',len(mapping)==3)
    levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
    check('map opens',levels.load_level('/Game/Benchmarks/ContextEffects/L_ContextEffectsValidation'))
    actors=u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
    fixtures=[x for x in actors if isinstance(x,u.LyraContextEffectsValidationActor)]
    out['fixtures']=[{'actor':x.get_actor_label(),'library':str(x.get_editor_property('primary_library')),'second':x.second_character} for x in fixtures]
    check('two fixture actors',len(fixtures)==2)
    out['passed']=True
finally:
    (a.EVIDENCE/'readback.json').write_text(json.dumps(out,indent=2),encoding='utf8')
