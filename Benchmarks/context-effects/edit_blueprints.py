import unreal

EAL = unreal.EditorAssetLibrary

def connect(a, b, label):
    if not a.try_create_connection(b):
        raise RuntimeError('connection failed: ' + label)

def input_pin(node, *names):
    for name in names:
        pin = node.find_input_pin(name)
        if pin.is_valid(): return pin
    raise RuntimeError('missing input pin on %s: %s' % (node.get_node_title(), names))

# B_FootStep: interface event -> hit gate -> left/right gate -> impact point/normal -> Niagara.
foot = unreal.load_asset('/Game/Effects/Blueprints/B_FootStep')
event_graph = unreal.BlueprintEditorLibrary.find_event_graph(foot)
editor = unreal.BlueprintGraphEditor.get_graph_editor(event_graph)
event = editor.find_event_node('AnimMotionEffect')
if not event:
    event = unreal.BlueprintEditorLibrary.add_event_override(foot, 'AnimMotionEffect', unreal.IntPoint(-900, 0))
    editor = unreal.BlueprintGraphEditor.get_graph_editor(event_graph)
if not event:
    raise RuntimeError('AnimMotionEffect interface event unavailable on B_FootStep')

# Only generate once; comments are stable markers and preserve the shell's existing variables/interface.
if not any('CONTEXTFX GENERATED' in unreal.BlueprintEditorLibrary.get_comment_text(c) for c in editor.list_comment_nodes()):
    hit_branch = editor.add_branch_node()
    foot_branch = editor.add_branch_node()
    break_hit = editor.add_call_function_node('/Script/Engine.GameplayStatics.BreakHitResult')
    name_equal = editor.add_call_function_node('/Script/Engine.KismetMathLibrary.EqualEqual_NameName')
    make_rot = editor.add_call_function_node('/Script/Engine.KismetMathLibrary.MakeRotFromZ')
    left_spawn = editor.add_call_function_node('/Script/Niagara.NiagaraFunctionLibrary.SpawnSystemAtLocation')
    right_spawn = editor.add_call_function_node('/Script/Niagara.NiagaraFunctionLibrary.SpawnSystemAtLocation')
    nodes = [hit_branch, foot_branch, break_hit, name_equal, make_rot, left_spawn, right_spawn]
    for node, pos in zip(nodes, [(-600,0),(-300,0),(-600,350),(-600,220),(-250,350),(80,-80),(80,140)]):
        node.set_node_pos(unreal.IntPoint(pos[0], pos[1]))
    connect(event.find_then_pin(), hit_branch.find_execute_pin(), 'event -> hit branch')
    connect(event.find_output_pin('bHitSuccess'), hit_branch.find_condition_pin(), 'hit bool')
    connect(hit_branch.find_then_pin(), foot_branch.find_execute_pin(), 'hit -> foot branch')
    connect(event.find_output_pin('HitResult'), break_hit.find_input_pin('Hit'), 'hit result')
    connect(event.find_output_pin('Bone'), name_equal.find_input_pin('A'), 'bone name')
    name_equal.find_input_pin('B').set_pin_value('foot_l')
    connect(name_equal.find_result_pin(), foot_branch.find_condition_pin(), 'left foot test')
    connect(break_hit.find_output_pin('ImpactPoint'), left_spawn.find_input_pin('Location'), 'left location')
    connect(break_hit.find_output_pin('ImpactPoint'), right_spawn.find_input_pin('Location'), 'right location')
    connect(break_hit.find_output_pin('ImpactNormal'), make_rot.find_input_pin('Z'), 'normal')
    connect(make_rot.find_result_pin(), left_spawn.find_input_pin('Rotation'), 'left normal rotation')
    connect(make_rot.find_result_pin(), right_spawn.find_input_pin('Rotation'), 'right normal rotation')
    connect(foot_branch.find_then_pin(), left_spawn.find_execute_pin(), 'left exec')
    connect(foot_branch.find_else_pin(), right_spawn.find_execute_pin(), 'right exec')
    system_path = '/Game/Effects/Particles/Footsteps/NS_Footsteps.NS_Footsteps'
    left_spawn.find_input_pin('SystemTemplate').set_pin_value(system_path)
    right_spawn.find_input_pin('SystemTemplate').set_pin_value(system_path)
    left_spawn.find_input_pin('Scale').set_pin_value('(X=0.75,Y=0.75,Z=0.75)')
    right_spawn.find_input_pin('Scale').set_pin_value('(X=1.15,Y=1.15,Z=1.15)')
    editor.add_comment_to_nodes('CONTEXTFX GENERATED: validate hit; orient to normal; left/right have distinct scale', nodes, 40)
assert unreal.BlueprintEditorLibrary.compile_blueprint(foot)
assert EAL.save_loaded_asset(foot, False)
unreal.log('BP_COMPILE B_FootStep success')

# Modifier: deterministic rebuild of one dedicated track, then configure each returned notify.
modifier = unreal.load_asset('/Game/Characters/Heroes/Mannequin/Animations/AnimModifiers/FootstepEffectTagModifier')
mod_graph = unreal.BlueprintEditorLibrary.find_event_graph(modifier)
mod_editor = unreal.BlueprintGraphEditor.get_graph_editor(mod_graph)
on_apply = mod_editor.find_event_node('OnApply')
if not on_apply:
    on_apply = unreal.BlueprintEditorLibrary.add_event_override(modifier, 'OnApply', unreal.IntPoint(-900, 0))
    mod_editor = unreal.BlueprintGraphEditor.get_graph_editor(mod_graph)
if not on_apply:
    raise RuntimeError('OnApply event unavailable on modifier')
if not any('CONTEXTFX MODIFIER' in unreal.BlueprintEditorLibrary.get_comment_text(c) for c in mod_editor.list_comment_nodes()):
    remove = mod_editor.add_call_function_node('/Script/AnimationBlueprintLibrary.AnimationBlueprintLibrary.RemoveAnimationNotifyTrack')
    add_track = mod_editor.add_call_function_node('/Script/AnimationBlueprintLibrary.AnimationBlueprintLibrary.AddAnimationNotifyTrack')
    add_left = mod_editor.add_call_function_node('/Script/AnimationBlueprintLibrary.AnimationBlueprintLibrary.AddAnimationNotifyEvent')
    cfg_left = mod_editor.add_call_function_node('/Script/LyraGame.LyraContextEffectsSubsystem.ConfigureContextEffectsNotify')
    add_right = mod_editor.add_call_function_node('/Script/AnimationBlueprintLibrary.AnimationBlueprintLibrary.AddAnimationNotifyEvent')
    cfg_right = mod_editor.add_call_function_node('/Script/LyraGame.LyraContextEffectsSubsystem.ConfigureContextEffectsNotify')
    nodes = [remove, add_track, add_left, cfg_left, add_right, cfg_right]
    for node, x in zip(nodes, [-650,-400,-120,160,430,710]): node.set_node_pos(unreal.IntPoint(x, 0))
    anim_pin = on_apply.find_output_pin('AnimationSequence')
    for node in [remove, add_track, add_left, add_right]:
        connect(anim_pin, input_pin(node, 'AnimationSequence', 'AnimationSequenceBase'), 'modifier animation')
    for node in [remove, add_track, add_left, add_right]:
        input_pin(node, 'NotifyTrackName', 'TrackName').set_pin_value('ContextFX_Modifier')
    connect(on_apply.find_then_pin(), remove.find_execute_pin(), 'apply -> remove')
    connect(remove.find_then_pin(), add_track.find_execute_pin(), 'remove -> track')
    connect(add_track.find_then_pin(), add_left.find_execute_pin(), 'track -> left')
    connect(add_left.find_then_pin(), cfg_left.find_execute_pin(), 'left -> configure')
    connect(cfg_left.find_then_pin(), add_right.find_execute_pin(), 'configure -> right')
    connect(add_right.find_then_pin(), cfg_right.find_execute_pin(), 'right -> configure')
    connect(add_left.find_result_pin(), cfg_left.find_input_pin('Notify'), 'left notify')
    connect(add_right.find_result_pin(), cfg_right.find_input_pin('Notify'), 'right notify')
    for add_node, time in [(add_left, '0.15'), (add_right, '0.55')]:
        add_node.find_input_pin('StartTime').set_pin_value(time)
        add_node.find_input_pin('NotifyClass').set_pin_value('/Script/LyraGame.AnimNotify_LyraContextEffects')
    for cfg, socket in [(cfg_left, 'foot_l'), (cfg_right, 'foot_r')]:
        cfg.find_input_pin('EffectTagName').set_pin_value('AnimEffect.Footstep.Walk')
        cfg.find_input_pin('SocketName').set_pin_value(socket)
    mod_editor.add_comment_to_nodes('CONTEXTFX MODIFIER: replace dedicated track, create/configure left and right; repeated apply is stable', nodes, 40)
assert unreal.BlueprintEditorLibrary.compile_blueprint(modifier)
assert EAL.save_loaded_asset(modifier, False)
unreal.log('BP_COMPILE FootstepEffectTagModifier success')
