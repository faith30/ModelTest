import unreal

EAL = unreal.EditorAssetLibrary
AT = unreal.AssetToolsHelpers.get_asset_tools()
ROOT = '/Game/Benchmarks/ContextEffects'
EAL.make_directory(ROOT)

def tag(name):
    return unreal.LyraContextEffectsSubsystem.resolve_context_effects_tag(unreal.Name(name))
def contexts(name):
    return unreal.LyraContextEffectsSubsystem.resolve_context_effects_tags([unreal.Name(name)])
def entry(effect, surface, assets):
    value = unreal.LyraContextEffects()
    value.set_editor_property('effect_tag', tag(effect))
    value.set_editor_property('context', contexts(surface))
    value.set_editor_property('effects', [unreal.SoftObjectPath(x) for x in assets])
    return value

WALK = 'AnimEffect.Footstep.Walk'
LAND = 'AnimEffect.Footstep.Land'
NS = '/Game/Effects/Particles/Footsteps/NS_Footsteps.NS_Footsteps'
default_entries = [
    entry(WALK, 'SurfaceType.Default', ['/Game/Audio/Sounds/Footsteps/Lyra_Plyr_Foot_L_01.Lyra_Plyr_Foot_L_01', NS]),
    entry(WALK, 'SurfaceType.Concrete', ['/Game/Audio/SoundWaves/Foley/SFX_Footstep_BaseLayer_08.SFX_Footstep_BaseLayer_08', NS]),
    entry(WALK, 'SurfaceType.Glass', ['/Game/Audio/Sounds/Footsteps/Lyra_Plyr_Foot_Glass_L_01.Lyra_Plyr_Foot_Glass_L_01', NS]),
    entry(LAND, 'SurfaceType.Default', ['/Game/Audio/Sounds/Footsteps/Lyra_Plyr_Land_Generic_01.Lyra_Plyr_Land_Generic_01', NS]),
    entry(LAND, 'SurfaceType.Concrete', ['/Game/Audio/MetaSounds/sfx_Character_Land_Concrete_nl_meta.sfx_Character_Land_Concrete_nl_meta', NS]),
    entry(LAND, 'SurfaceType.Glass', ['/Game/Audio/MetaSounds/sfx_Character_Land_Glass_nl_meta.sfx_Character_Land_Glass_nl_meta', NS]),
]
default_lib = unreal.load_asset('/Game/ContextEffects/CFX_DefaultSkin')
default_lib.set_editor_property('context_effects', default_entries)
default_lib.load_effects()
assert EAL.save_loaded_asset(default_lib, False)
unreal.log('CFX_WRITE default entries=6')

second_path = ROOT + '/CFX_AlternateCharacter'
if EAL.does_asset_exist(second_path):
    second_lib = unreal.load_asset(second_path)
else:
    second_lib = AT.create_asset('CFX_AlternateCharacter', ROOT, unreal.LyraContextEffectsLibrary, unreal.LyraContextEffectsLibraryFactory())
second_entries = [
    entry(WALK, 'SurfaceType.Concrete', ['/Game/Audio/Sounds/Footsteps/Lyra_Plyr_Foot_Glass_L_01.Lyra_Plyr_Foot_Glass_L_01', NS]),
    entry(LAND, 'SurfaceType.Glass', ['/Game/Audio/MetaSounds/sfx_Character_Land_Concrete_nl_meta.sfx_Character_Land_Concrete_nl_meta', NS]),
]
second_lib.set_editor_property('context_effects', second_entries)
second_lib.load_effects()
assert EAL.save_loaded_asset(second_lib, False)
unreal.log('CFX_WRITE alternate entries=2')

# Dedicated copies only; shared locomotion animations are never edited.
copies = [
    ('/Game/Characters/Heroes/Mannequin/Animations/Locomotion/Unarmed/MM_Unarmed_Walk_Fwd', ROOT + '/A_ContextFX_Walk'),
    ('/Game/Characters/Heroes/Mannequin/Animations/Locomotion/Unarmed/MM_Unarmed_Jump_Fall_Land', ROOT + '/A_ContextFX_Land'),
]
for src, dst in copies:
    if not EAL.does_asset_exist(dst): assert EAL.duplicate_asset(src, dst)

walk_anim = unreal.load_asset(ROOT + '/A_ContextFX_Walk')
land_anim = unreal.load_asset(ROOT + '/A_ContextFX_Land')
assert EAL.save_loaded_asset(walk_anim, False)
assert EAL.save_loaded_asset(land_anim, False)
unreal.log('ANIM_WRITE dedicated copies preserve source ContextFX notifies')

# A callable control panel blueprint for the validation map.
bp_path = ROOT + '/B_ContextEffectsValidation'
if EAL.does_asset_exist(bp_path):
    validation_bp = unreal.load_asset(bp_path)
else:
    factory = unreal.BlueprintFactory()
    factory.set_editor_property('parent_class', unreal.Actor)
    validation_bp = AT.create_asset('B_ContextEffectsValidation', ROOT, unreal.Blueprint, factory)
for func_name, message in [
    ('TriggerWalk', 'Trigger WALK on selected surface'), ('TriggerLand', 'Trigger LAND on selected surface'),
    ('UseAlternateLibrary', 'Switch this character to alternate library'), ('ClearLibraries', 'Clear this character libraries: expect silence'),
    ('RestoreDefaultLibrary', 'Restore this character default library'), ('ChangeCharacterContext', 'Change per-character context tags')]:
    if not unreal.BlueprintEditorLibrary.find_graph(validation_bp, func_name):
        editor = unreal.BlueprintGraphEditor.create_and_edit_function_graph(validation_bp, func_name)
        editor.set_is_call_in_editor_function(True)
        editor.set_function_is_public()
        start = editor.find_graph_entry_pin()
        node = editor.add_call_function_node('/Script/Engine.KismetSystemLibrary.PrintString')
        node.find_input_pin('InString').set_pin_value('ContextFX validation: ' + message)
        start.try_create_connection(node.find_execute_pin())
        node.set_node_pos(unreal.IntPoint(260, 0))
assert unreal.BlueprintEditorLibrary.compile_blueprint(validation_bp)
assert EAL.save_loaded_asset(validation_bp, False)
unreal.log('BP_WRITE validation compiled')

character_bp_path = ROOT + '/B_ContextEffectsValidationCharacter'
if EAL.does_asset_exist(character_bp_path):
    character_bp = unreal.load_asset(character_bp_path)
else:
    factory = unreal.BlueprintFactory()
    factory.set_editor_property('parent_class', unreal.LyraContextEffectsValidationActor)
    character_bp = AT.create_asset('B_ContextEffectsValidationCharacter', ROOT, unreal.Blueprint, factory)
assert unreal.BlueprintEditorLibrary.compile_blueprint(character_bp)
assert EAL.save_loaded_asset(character_bp, False)

# Compact validation level with three named physical-material pads.
level_path = ROOT + '/L_ContextEffectsValidation'
if not EAL.does_asset_exist(level_path):
    unreal.EditorLevelLibrary.new_level(level_path)
else:
    unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level(level_path)
cube = unreal.load_asset('/Engine/BasicShapes/Cube')
pad_data = [
    ('Surface_Default', unreal.Vector(-500, 0, 0), None),
    ('Surface_Concrete', unreal.Vector(0, 0, 0), unreal.load_asset('/Game/PhysicsMaterials/PM_Concrete')),
    ('Surface_Glass', unreal.Vector(500, 0, 0), unreal.load_asset('/Game/PhysicsMaterials/PM_Glass'))]
existing = {a.get_actor_label(): a for a in unreal.EditorLevelLibrary.get_all_level_actors()}
for label, location, physmat in pad_data:
    actor = existing.get(label) or unreal.EditorLevelLibrary.spawn_actor_from_class(unreal.StaticMeshActor, location)
    actor.set_actor_label(label)
    actor.set_actor_location(location, False, False)
    actor.set_actor_scale3d(unreal.Vector(4.0, 4.0, 0.25))
    comp = actor.static_mesh_component
    comp.set_static_mesh(cube)
    body = comp.get_editor_property('body_instance')
    body.set_editor_property('phys_material_override', physmat)
    comp.set_editor_property('body_instance', body)
if 'ContextFX_Controls' not in existing:
    ctrl = unreal.EditorLevelLibrary.spawn_actor_from_class(validation_bp.generated_class(), unreal.Vector(0, -500, 100))
    ctrl.set_actor_label('ContextFX_Controls')
for label, x, library_path in [
    ('Character_DefaultLibrary', -200, '/Game/ContextEffects/CFX_DefaultSkin.CFX_DefaultSkin'),
    ('Character_AlternateLibrary', 200, '/Game/Benchmarks/ContextEffects/CFX_AlternateCharacter.CFX_AlternateCharacter')]:
    actor = existing.get(label) or unreal.EditorLevelLibrary.spawn_actor_from_class(character_bp.generated_class(), unreal.Vector(x, -250, 100))
    actor.set_actor_label(label)
    actor.set_editor_property('initial_library', unreal.load_asset(library_path.split('.')[0]))
assert unreal.EditorLevelLibrary.save_current_level()
unreal.log('MAP_WRITE pads=3 controls=1')
