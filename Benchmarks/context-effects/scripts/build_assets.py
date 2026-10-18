"""Native editor APIs only. Idempotent authoring of the requested asset shells."""
import unreal as u
import json
from pathlib import Path

ROOT = Path(u.Paths.project_dir())
EVIDENCE = ROOT / 'Benchmarks/context-effects/evidence'
B = u.BlueprintEditorLibrary
G = u.BlueprintGraphEditor
ASSETS = u.EditorAssetLibrary
report = {}

def tag(s):
    v=u.GameplayTag(); v.import_text('(TagName="'+s+'")'); return v

def tags(*names):
    return u.GameplayTagContainer(gameplay_tags=[tag(n) for n in names])

def pin(n,name,output=False):
    p=n.find_output_pin(name) if output else n.find_input_pin(name)
    if not p.is_valid():
        raise RuntimeError('Missing pin '+n.get_name()+'.'+name+' available='+str([str(x.get_pin_name()) for x in n.list_all_pins()]))
    return p

def wire(a,an,b,bn):
    assert pin(a,an,True).try_create_connection(pin(b,bn)), (a.get_name(),an,b.get_name(),bn)

def val(n,p,v):
    assert pin(n,p).set_pin_value(str(v)), (n.get_name(),p,v)

def call(e,path,**values):
    n=e.add_call_function_node(path) if path.startswith('/Script/') else u.LyraContextEffectsAuthoringLibrary.add_function_call(e.get_graph(),path)
    assert n, path
    for p,v in values.items(): val(n,p,v)
    return n

def get(e,name): return e.add_get_member_variable_node(name)

def setvar(e,name,src,srcpin):
    n=e.add_set_member_variable_node(name); wire(src,srcpin,n,name); return n

def chain(a,b,out='then'): wire(a,out,b,'execute'); return b

def clear(e,keep_entry=False):
    e.remove_nodes([n for n in e.list_all_nodes() if not (keep_entry and isinstance(n,u.K2Node_FunctionEntry))])
    for c in e.list_comment_nodes(): e.remove_comment_node(c)

def finish(bp):
    B.compile_blueprint(bp)
    errors=[]; graphs={}
    for graph in B.list_graphs(bp):
        ed=G.get_graph_editor(graph)
        errors += [str(n) for n in ed.list_nodes_with_errors()]
        graphs[graph.get_name()]=len(ed.list_all_nodes())
        for i,n in enumerate(ed.list_all_nodes()):
            n.set_node_pos(u.IntPoint((i%7)*330,(i//7)*300))
    report[bp.get_path_name()]={'graphs':graphs,'errors':errors}
    assert not errors, errors
    assert ASSETS.save_loaded_asset(bp,False)

def component(bp,cls,name):
    sub=u.get_engine_subsystem(u.SubobjectDataSubsystem)
    handles=sub.k2_gather_subobject_data_for_blueprint(bp)
    for h in handles:
        data=sub.k2_find_subobject_data_from_handle(h)
        obj=u.SubobjectDataBlueprintFunctionLibrary.get_object(data)
        if obj and obj.get_name().startswith(name+'_'): return obj
    h,reason=sub.add_new_subobject(u.AddNewSubobjectParams(parent_handle=handles[0],new_class=cls,blueprint_context=bp))
    assert not str(reason),str(reason)
    assert sub.rename_subobject(h,u.Text(name))
    return u.SubobjectDataBlueprintFunctionLibrary.get_object(sub.k2_find_subobject_data_from_handle(h))

def libraries():
    sounds={
      ('Walk','Default'):'/Game/Audio/Sounds/Movement/Movement_Footstep-Default_L_01',
      ('Walk','Concrete'):'/Game/Audio/MetaSounds/sfx_Character_FS_Concrete_nl_meta',
      ('Walk','Glass'):'/Game/Audio/Sounds/Movement/Movement_Footstep-Glass_L_01',
      ('Land','Default'):'/Game/Audio/Sounds/Footsteps/Lyra_Plyr_Land_Generic_01',
      ('Land','Concrete'):'/Game/Audio/MetaSounds/sfx_Character_Land_Concrete_nl_meta',
      ('Land','Glass'):'/Game/Audio/Sounds/Footsteps/Lyra_Plyr_Land_Glass_01'}
    for alternate,path in [(False,'/Game/ContextEffects/CFX_DefaultSkin'),(True,'/Game/Benchmarks/ContextEffects/CFX_AlternateSkin')]:
        lib=u.load_asset(path)
        if not lib:
            lib=u.AssetToolsHelpers.get_asset_tools().create_asset(path.split('/')[-1],path.rsplit('/',1)[0],u.LyraContextEffectsLibrary,u.LyraContextEffectsLibraryFactory())
        entries=[]
        for (event,surface),sound in sounds.items():
            if alternate:
                sound='/Game/Audio/Sounds/Movement/Movement_Footstep-Glass_R_04' if event=='Walk' else '/Game/Audio/Sounds/Footsteps/Lyra_Plyr_Land_Glass_04'
            asset=u.load_asset(sound); assert asset,sound
            effects=[u.SoftObjectPath(asset.get_path_name())]
            if event=='Land':
                fx=u.load_asset('/Game/Effects/Particles/Impacts/NS_ImpactGlass' if surface=='Glass' else '/Game/Effects/Particles/Impacts/NS_ImpactConcrete')
                effects.append(u.SoftObjectPath(fx.get_path_name()))
            entries.append(u.LyraContextEffects(effect_tag=tag('AnimEffect.Footstep.'+event),context=tags('SurfaceType.'+surface),effects=effects))
        # A second matching entry provides an audible accent when the character context is enabled.
        accent=u.load_asset('/Game/Audio/Sounds/Footsteps/Lyra_Plyr_Land_Generic_04')
        entries.append(u.LyraContextEffects(effect_tag=tag('AnimEffect.Footstep.Walk'),context=tags('SurfaceType.Concrete','SurfaceType.Character'),effects=[u.SoftObjectPath(accent.get_path_name())]))
        lib.set_editor_property('context_effects',entries)
        assert ASSETS.save_loaded_asset(lib,False)
        report[path]={'entries':[x.export_text() for x in entries]}

def footstep():
    bp=u.load_asset('/Game/Effects/Blueprints/B_FootStep')
    niagara=component(bp,u.NiagaraComponent,'FootprintFX')
    niagara.set_editor_property('asset',u.load_asset('/Game/Effects/Particles/Footsteps/NS_Footsteps'))
    niagara.set_editor_property('auto_activate',False)
    B.compile_blueprint(bp)
    cdo=u.get_default_object(bp.generated_class())
    cdo.set_editor_property('FootStepRightFootBone','foot_r')
    e=G.get_graph_editor_by_name(bp,'EventGraph'); clear(e)
    begin=B.add_event_override(bp,'ReceiveBeginPlay',u.IntPoint(0,0))
    dedicated=call(e,'/Script/Engine.KismetSystemLibrary.IsDedicatedServer')
    branch=e.add_branch_node(); wire(dedicated,'ReturnValue',branch,'Condition'); chain(begin,branch)
    fx=get(e,'FootprintFX')
    activate=call(e,'/Script/Engine.ActorComponent.Activate',bReset='true'); wire(fx,'FootprintFX',activate,'self'); chain(branch,activate,'else')
    event=B.add_event_override(bp,'AnimMotionEffect',u.IntPoint(0,600))
    hit=e.add_branch_node(); wire(event,'bHitSuccess',hit,'Condition'); chain(event,hit)
    enabled=e.add_branch_node(); wire(get(e,'Enable FootPlantEffect'),'Enable FootPlantEffect',enabled,'Condition'); chain(hit,enabled)
    server=e.add_branch_node(); wire(dedicated,'ReturnValue',server,'Condition'); chain(enabled,server)
    br=call(e,'/Script/Engine.GameplayStatics.BreakHitResult'); wire(event,'HitResult',br,'Hit')
    loc=setvar(e,'FootStepHitLocation',br,'ImpactPoint'); chain(server,loc,'else')
    normal=setvar(e,'FootStepHitNormal',br,'ImpactNormal'); chain(loc,normal)
    eq=call(e,'/Script/Engine.KismetMathLibrary.EqualEqual_NameName'); wire(event,'Bone',eq,'A'); wire(get(e,'FootStepRightFootBone'),'FootStepRightFootBone',eq,'B')
    side=setvar(e,'FootStepSide',eq,'ReturnValue'); chain(normal,side)
    rot=call(e,'/Script/Engine.KismetMathLibrary.MakeRotFromZ'); wire(br,'ImpactNormal',rot,'Z')
    quat=call(e,'/Script/Engine.KismetMathLibrary.Conv_RotatorToQuaternion'); wire(rot,'ReturnValue',quat,'InRot')
    orientation=setvar(e,'FootStepOrientation',quat,'ReturnValue'); chain(side,orientation)
    surface=call(e,'/Script/Engine.GameplayStatics.GetSurfaceType'); wire(event,'HitResult',surface,'Hit')
    surfaceint=call(e,'/Script/Engine.KismetMathLibrary.Conv_ByteToInt'); wire(surface,'ReturnValue',surfaceint,'InByte')
    last=orientation
    for fn,name,source,sourcepin in [
      ('SetVariablePosition','User.StepLocation',br,'ImpactPoint'),
      ('SetVariableQuat','User.Orientation',quat,'ReturnValue'),
      ('SetVariableBool','User.StepSide',eq,'ReturnValue'),
      ('SetVariableInt','User.SurfaceType',surfaceint,'ReturnValue')]:
        n=call(e,'/Script/Niagara.NiagaraComponent.'+fn,InVariableName=name)
        wire(fx,'FootprintFX',n,'self'); wire(source,sourcepin,n,'InValue'); last=chain(last,n)
    flip=call(e,'/Script/Engine.KismetMathLibrary.Not_PreBool'); wire(get(e,'FootPrintTrigger'),'FootPrintTrigger',flip,'A')
    toggle=setvar(e,'FootPrintTrigger',flip,'ReturnValue'); last=chain(last,toggle)
    trigger=call(e,'/Script/Niagara.NiagaraComponent.SetVariableBool',InVariableName='User.Trigger')
    wire(fx,'FootprintFX',trigger,'self'); wire(toggle,'Output_Get',trigger,'InValue'); chain(last,trigger)
    e.add_comment_node('One persistent Niagara component per footprint actor. Hit location / normal, right-foot comparison, surface and trigger are authored here.',u.Vector2D(0,-200),u.Vector2D(1500,150))
    finish(bp)

def modifier():
    u.log('CFX AUTHOR modifier start')
    bp=u.load_asset('/Game/Characters/Heroes/Mannequin/Animations/AnimModifiers/FootstepEffectTagModifier')
    B.set_blueprint_variable_instance_editable(bp,'Effect In',True)
    B.set_blueprint_variable_instance_editable(bp,'NotifyTrackName',True)
    cdo=u.get_default_object(bp.generated_class()); cdo.set_editor_property('Effect In',tag('AnimEffect.Footstep.Walk'))
    cdo.set_editor_property('NotifyTrackName','ContextFX')
    for name,fn in [('RemoveExistingNotifies','RemoveAnimationNotifyTrack'),('AddNotifyTrack','AddAnimationNotifyTrack')]:
        u.log('CFX AUTHOR '+name)
        e=G.get_graph_editor_by_name(bp,name); clear(e,True); entry=e.find_graph_entry_pin().get_owning_node()
        n=call(e,'/Script/AnimationBlueprintLibrary.AnimationBlueprintLibrary.'+fn)
        wire(entry,'AnimSequence',n,'AnimationSequenceBase'); wire(get(e,'NotifyTrackName'),'NotifyTrackName',n,'NotifyTrackName'); chain(entry,n)
    e=G.get_graph_editor_by_name(bp,'AddEffectNotifyAndSetParams'); clear(e,True); entry=e.find_graph_entry_pin().get_owning_node()
    u.log('CFX AUTHOR notify creation')
    add=call(e,'/Script/AnimationBlueprintLibrary.AnimationBlueprintLibrary.AddAnimationNotifyEvent',NotifyClass='/Script/LyraGame.AnimNotify_LyraContextEffects')
    wire(entry,'AnimSequence',add,'AnimationSequenceBase'); wire(entry,'StartTime',add,'StartTime'); wire(get(e,'NotifyTrackName'),'NotifyTrackName',add,'NotifyTrackName'); chain(entry,add)
    # The cast node is the standard editor node; keep notify parameters in the Blueprint.
    cast=u.LyraContextEffectsAuthoringLibrary.add_dynamic_cast(e.get_graph(),u.AnimNotify_LyraContextEffects.static_class())
    wire(add,'ReturnValue',cast,'Object'); chain(add,cast)
    params=call(e,'/Script/LyraGame.AnimNotify_LyraContextEffects.SetParameters',bAttachedIn='true',bPerformTraceIn='true',LocationOffsetIn='0,0,10',VFXPropertiesIn='(Scale=(X=1,Y=1,Z=1))',AudioPropertiesIn='(VolumeMultiplier=1,PitchMultiplier=1)',TracePropertiesIn='(TraceChannel=ECC_Visibility,EndTraceLocationOffset=(X=0,Y=0,Z=-100),bIgnoreActor=True)')
    castout=[p for p in cast.list_output_pins() if str(p.get_pin_name()).startswith('As')][0]
    assert castout.try_create_connection(pin(params,'self'))
    chain(cast,params); wire(get(e,'Effect In'),'Effect In',params,'EffectIn'); wire(entry,'SocketName',params,'SocketNameIn')
    e=G.get_graph_editor_by_name(bp,'EventGraph'); clear(e)
    u.log('CFX AUTHOR OnApply')
    event=B.add_event_override(bp,'OnApply',u.IntPoint(0,0))
    # Avoid the editor library's warning when the track does not exist.
    valid=call(e,'/Script/AnimationBlueprintLibrary.AnimationBlueprintLibrary.IsValidAnimNotifyTrackName')
    wire(event,'AnimationSequence',valid,'AnimationSequenceBase'); wire(get(e,'NotifyTrackName'),'NotifyTrackName',valid,'NotifyTrackName')
    branch=e.add_branch_node(); wire(valid,'ReturnValue',branch,'Condition'); chain(event,branch)
    path=''
    remove=call(e,path+'RemoveExistingNotifies'); wire(event,'AnimationSequence',remove,'AnimSequence'); chain(branch,remove)
    addtrack=call(e,path+'AddNotifyTrack'); wire(event,'AnimationSequence',addtrack,'AnimSequence'); chain(remove,addtrack); chain(branch,addtrack,'else')
    previous=addtrack
    for fraction,socket in [('0.1','foot_l'),('0.6','foot_r')]:
        u.log('CFX AUTHOR foot '+socket)
        add=call(e,path+'AddEffectNotifyAndSetParams',SocketName=socket,StartTime=fraction)
        wire(event,'AnimationSequence',add,'AnimSequence'); chain(previous,add); previous=add
        if socket=='foot_l':
            eq=call(e,'/Script/GameplayTags.BlueprintGameplayTagLibrary.MatchesTag',TagTwo='(TagName="AnimEffect.Footstep.Walk")',bExactMatch='true'); wire(get(e,'Effect In'),'Effect In',eq,'TagOne')
            onlywalk=e.add_branch_node(); wire(eq,'ReturnValue',onlywalk,'Condition'); chain(add,onlywalk); previous=onlywalk
    u.log('CFX AUTHOR OnRevert')
    revert=B.add_event_override(bp,'OnRevert',u.IntPoint(0,1500)); remove=call(e,path+'RemoveExistingNotifies'); wire(revert,'AnimationSequence',remove,'AnimSequence'); chain(revert,remove)
    e.add_comment_node('Rebuild only the dedicated ContextFX track. Walk: left at 0.1s, right at 0.6s; Land: one event at 0.1s. Reapply is deterministic.',u.Vector2D(0,-200),u.Vector2D(1500,150))
    u.log('CFX AUTHOR compile modifier')
    finish(bp)

def hero():
    bp=u.load_asset('/Game/Characters/Heroes/B_Hero_Default')
    comp=component(bp,u.LyraContextEffectComponent,'ContextEffects')
    comp.set_editor_property('default_context_effects_libraries',[u.load_asset('/Game/ContextEffects/CFX_DefaultSkin')])
    e=G.get_graph_editor_by_name(bp,'EventGraph')
    # The existing spawned footprint actor is attached, not a ChildActorComponent.
    # Clean it on character teardown without changing spawn/death/weapon paths.
    end=e.find_event_node('ReceiveEndPlay')
    if not end:
        end=B.add_event_override(bp,'ReceiveEndPlay',u.IntPoint(3000,3000))
        foot=get(e,'FootStep')
        valid=call(e,'/Script/Engine.KismetSystemLibrary.IsValid'); wire(foot,'FootStep',valid,'Object')
        branch=e.add_branch_node(); wire(valid,'ReturnValue',branch,'Condition'); chain(end,branch)
        destroy=call(e,'/Script/Engine.Actor.K2_DestroyActor'); wire(foot,'FootStep',destroy,'self'); chain(branch,destroy)
    finish(bp)

if __name__=='__main__':
    try:
        libraries(); footstep(); modifier(); hero()
    finally:
        (EVIDENCE/'asset-authoring.json').write_text(json.dumps(report,indent=2),encoding='utf8')
