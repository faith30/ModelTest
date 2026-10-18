import unreal as u
import sys,json
from pathlib import Path
sys.path.insert(0,str(Path(__file__).parent))
import build_assets as a

BASE='/Game/Benchmarks/ContextEffects/'
out={}
def create_bp(name,parent):
    if a.ASSETS.does_asset_exist(BASE+name): return u.load_asset(BASE+name)
    factory=u.BlueprintFactory(); factory.set_editor_property('parent_class',parent)
    return u.AssetToolsHelpers.get_asset_tools().create_asset(name,BASE[:-1],u.Blueprint,factory)

def fixture():
    bp=create_bp('B_ContextEffectsValidation',u.LyraContextEffectsValidationActor.static_class())
    a.B.compile_blueprint(bp)
    cdo=u.get_default_object(bp.generated_class())
    cdo.set_editor_property('primary_library',u.load_asset('/Game/ContextEffects/CFX_DefaultSkin'))
    cdo.set_editor_property('alternate_library',u.load_asset(BASE+'CFX_AlternateSkin'))
    cdo.get_editor_property('mesh').set_skeletal_mesh_asset(u.load_asset('/Game/Characters/Heroes/Mannequin/Meshes/SKM_Manny'))
    cdo.get_editor_property('footsteps').set_editor_property('child_actor_class',u.load_asset('/Game/Effects/Blueprints/B_FootStep').generated_class())
    cdo.get_editor_property('context_effects').set_editor_property('default_context_effects_libraries',[u.load_asset('/Game/ContextEffects/CFX_DefaultSkin')])
    cdo.set_editor_property('walk_animation',u.load_asset(BASE+'A_ContextWalk'))
    cdo.set_editor_property('land_animation',u.load_asset(BASE+'A_ContextLand'))
    e=a.G.get_graph_editor_by_name(bp,'EventGraph'); a.clear(e)
    choices=e.list_available_nodes([])
    out['input_actions']=[n for n in choices if 'Keyboard' in n][:150]
    for key,fn,second in [('W','Walk',False),('L','Land',False),('J','Walk',True),('K','Land',True),('T','ReplaceLibrary',False),('C','ClearLibrary',False),('R','RestoreLibrary',False),('X','ToggleContext',False)]:
        candidates=[n for n in choices if n.endswith('|'+key) and 'Keyboard' in n]
        assert candidates,(key,out['input_actions'])
        node=e.create_node_from_name(candidates[0],u.Vector2D(0,0),[])
        node.set_editor_property('consume_input',False)
        branch=e.add_branch_node(); a.wire(a.get(e,'bSecondCharacter'),'bSecondCharacter',branch,'Condition'); a.chain(node,branch,'Pressed')
        action=a.call(e,'/Script/LyraGame.LyraContextEffectsValidationActor.'+fn)
        a.chain(branch,action,'then' if second else 'else')
    for index,key in enumerate(['One','Two','Three']):
        candidates=[n for n in choices if n.endswith('|'+str(index+1)) and 'Keyboard' in n]
        if not candidates: candidates=[n for n in choices if n.endswith('|'+key) and 'Keyboard' in n]
        assert candidates,key
        node=e.create_node_from_name(candidates[0],u.Vector2D(0,0),[]); node.set_editor_property('consume_input',False)
        action=a.call(e,'/Script/LyraGame.LyraContextEffectsValidationActor.SelectSurface',SurfaceIndex=index); a.chain(node,action,'Pressed')
    e.add_comment_node('1/2/3: surface. A: W Walk, L Land, T alternate, C clear, R restore, X context accent. B: J Walk, K Land. All input is explicitly routed per actor.',u.Vector2D(0,-200),u.Vector2D(1800,150))
    a.finish(bp)
    return bp

def animations():
    cls=u.load_asset('/Game/Characters/Heroes/Mannequin/Animations/AnimModifiers/FootstepEffectTagModifier').generated_class()
    for event,original,name in [('Walk','MM_Unarmed_Walk_Fwd','A_ContextWalk'),('Land','MM_Unarmed_Jump_Fall_Land','A_ContextLand')]:
        seq=u.load_asset(BASE+name) or a.ASSETS.duplicate_asset('/Game/Characters/Heroes/Mannequin/Animations/Locomotion/Unarmed/'+original,BASE+name)
        assert seq,name
        mods=[]
        for ud in seq.get_editor_property('asset_user_data'):
            if isinstance(ud,u.AnimationModifiersAssetUserData):
                mods=[m for m in ud.get_editor_property('animation_modifier_instances') if m.get_class()==cls]
        if not mods:
            assert u.AnimationModifiersAssetUserData.add_animation_modifier_of_class(seq,cls)
            for ud in seq.get_editor_property('asset_user_data'):
                if isinstance(ud,u.AnimationModifiersAssetUserData):
                    mods=[m for m in ud.get_editor_property('animation_modifier_instances') if m.get_class()==cls]
        assert len(mods)==1
        mods[0].set_editor_property('Effect In',a.tag('AnimEffect.Footstep.'+event))
        u.LyraContextEffectsAuthoringLibrary.apply_modifier(mods[0],seq)
        first=list(u.LyraContextEffectsAuthoringLibrary.describe_notify_events(seq))
        u.LyraContextEffectsAuthoringLibrary.apply_modifier(mods[0],seq)
        second=list(u.LyraContextEffectsAuthoringLibrary.describe_notify_events(seq))
        assert first==second,(first,second)
        assert len(second)==(2 if event=='Walk' else 1),second
        for notify_event in u.AnimationLibrary.get_animation_notify_events(seq):
            notify=notify_event.get_editor_property('notify')
            if isinstance(notify,u.AnimNotify_LyraContextEffects):
                preview=notify.get_editor_property('preview_properties')
                preview.set_editor_property('preview_context_effects_library',u.SoftObjectPath('/Game/ContextEffects/CFX_DefaultSkin.CFX_DefaultSkin'))
                notify.set_editor_property('preview_properties',preview)
        assert a.ASSETS.save_loaded_asset(seq,False)
        out[name]={'first_application':first,'second_application':second,'stable':first==second}

def material(name,color):
    path=BASE+'M_Validation_'+name
    m=u.load_asset(path)
    if not m:
        m=u.AssetToolsHelpers.get_asset_tools().create_asset(path.rsplit('/',1)[1],BASE[:-1],u.Material,u.MaterialFactoryNew())
        expr=u.MaterialEditingLibrary.create_material_expression(m,u.MaterialExpressionConstant3Vector,0,0)
        expr.set_editor_property('constant',u.LinearColor(*color,1))
        u.MaterialEditingLibrary.connect_material_property(expr,'',u.MaterialProperty.MP_BASE_COLOR)
        u.MaterialEditingLibrary.recompile_material(m)
        a.ASSETS.save_loaded_asset(m,False)
    return m

def level(bp):
    levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
    actors=u.get_editor_subsystem(u.EditorActorSubsystem)
    if a.ASSETS.does_asset_exist(BASE+'L_ContextEffectsValidation'):
        assert levels.load_level(BASE+'L_ContextEffectsValidation')
        for actor in actors.get_all_level_actors():
            if isinstance(actor,(u.StaticMeshActor,u.TextRenderActor,u.LyraContextEffectsValidationActor,u.DirectionalLight,u.SkyLight,u.CameraActor,u.PlayerStart)):
                actors.destroy_actor(actor)
    else:
        assert levels.new_level(BASE+'L_ContextEffectsValidation')
    world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    world.get_world_settings().set_editor_property('default_game_mode',u.GameModeBase.static_class())
    for i,(name,color) in enumerate([('Default',(0.35,0.35,0.35)),('Concrete',(0.16,0.45,0.22)),('Glass',(0.08,0.3,0.8))]):
        cube=actors.spawn_actor_from_class(u.StaticMeshActor,u.Vector(i*400,0,0))
        cube.set_actor_label('Surface_'+name)
        comp=cube.static_mesh_component
        comp.set_static_mesh(u.load_asset('/Engine/BasicShapes/Cube'))
        cube.set_actor_scale3d(u.Vector(3.6,6,0.2))
        comp.set_material(0,material(name,color))
        if name!='Default':comp.set_phys_material_override(u.load_asset('/Game/PhysicsMaterials/PM_'+name))
        text=actors.spawn_actor_from_class(u.TextRenderActor,u.Vector(i*400,-310,25),u.Rotator(90,0,0))
        text.set_actor_label('Label_'+name)
        text.text_render.set_text(name)
        text.text_render.set_world_size(40)
        text.text_render.set_horizontal_alignment(u.HorizTextAligment.EHTA_CENTER)
    for second in [False,True]:
        actor=actors.spawn_actor_from_class(bp.generated_class(),u.Vector(0,120 if second else -120,25),u.Rotator(0,-90,0))
        actor.set_actor_label('Character_B_Alternate' if second else 'Character_A_Default')
        actor.set_editor_property('second_character',second)
        if second:
            actor.set_editor_property('primary_library',u.load_asset(BASE+'CFX_AlternateSkin'))
            actor.context_effects.set_editor_property('default_context_effects_libraries',[u.load_asset(BASE+'CFX_AlternateSkin')])
    light=actors.spawn_actor_from_class(u.DirectionalLight,u.Vector(300,-300,600),u.Rotator(-45,-40,0))
    light.light_component.set_editor_property('intensity',6.0)
    sky=actors.spawn_actor_from_class(u.SkyLight,u.Vector(400,0,500))
    sky.light_component.set_editor_property('intensity',1.0)
    camera=actors.spawn_actor_from_class(u.CameraActor,u.Vector(400,-1050,900),u.Rotator(-38,90,0))
    camera.set_editor_property('auto_activate_for_player',u.AutoReceiveInput.PLAYER0)
    actors.spawn_actor_from_class(u.PlayerStart,u.Vector(400,-600,120))
    instructions=actors.spawn_actor_from_class(u.TextRenderActor,u.Vector(400,310,50),u.Rotator(90,0,0))
    instructions.text_render.set_text('CONTEXT EFFECTS\n1 / 2 / 3 : SURFACE\nA : W WALK / L LAND\nB : J WALK / K LAND\nA : T SWAP / C CLEAR / R RESTORE / X CONTEXT')
    instructions.text_render.set_world_size(22)
    instructions.text_render.set_horizontal_alignment(u.HorizTextAligment.EHTA_CENTER)
    assert levels.save_current_level()
    out['level']={'path':BASE+'L_ContextEffectsValidation','actors':[x.get_actor_label() for x in actors.get_all_level_actors()]}

try:
    animations(); bp=fixture(); level(bp)
    out['niagara_parameters']=list(u.LyraContextEffectsAuthoringLibrary.describe_niagara_parameters(u.load_asset('/Game/Effects/Particles/Footsteps/NS_Footsteps')))
finally:
    (a.EVIDENCE/'validation-authoring.json').write_text(json.dumps(out,indent=2),encoding='utf8')
    (a.EVIDENCE/'validation-blueprints.json').write_text(json.dumps(a.report,indent=2),encoding='utf8')

