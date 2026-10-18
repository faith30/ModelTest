import unreal

EAL = unreal.EditorAssetLibrary
ROOT = '/Game/Benchmarks/ContextEffects'

def tag(name): return unreal.LyraContextEffectsSubsystem.resolve_context_effects_tag(unreal.Name(name))
def ctx(name): return unreal.LyraContextEffectsSubsystem.resolve_context_effects_tags([unreal.Name(name)])

default = unreal.load_asset('/Game/ContextEffects/CFX_DefaultSkin')
alternate = unreal.load_asset(ROOT + '/CFX_AlternateCharacter')
assert len(default.get_editor_property('context_effects')) == 6
assert len(alternate.get_editor_property('context_effects')) == 2
for library in [default, alternate]:
    library.load_effects()
    library.load_effects()

for event_name in ['AnimEffect.Footstep.Walk', 'AnimEffect.Footstep.Land']:
    for surface in ['SurfaceType.Default', 'SurfaceType.Concrete', 'SurfaceType.Glass']:
        sounds, systems = default.get_effects(tag(event_name), ctx(surface))
        assert len(sounds) >= 1 and len(systems) >= 1
        unreal.log('QUERY_OK event=%s surface=%s sounds=%d niagara=%d' % (event_name, surface, len(sounds), len(systems)))
sounds, systems = default.get_effects(tag('AnimEffect.Footstep.Jump'), ctx('SurfaceType.Glass'))
assert len(sounds) == 0 and len(systems) == 0
unreal.log('QUERY_NEGATIVE unmatched event => empty')

for path in [
    '/Game/Effects/Blueprints/B_FootStep',
    '/Game/Characters/Heroes/Mannequin/Animations/AnimModifiers/FootstepEffectTagModifier',
    ROOT + '/B_ContextEffectsValidation',
    ROOT + '/B_ContextEffectsValidationCharacter']:
    bp = unreal.load_asset(path)
    assert unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    graph = unreal.BlueprintEditorLibrary.find_event_graph(bp)
    count = len(unreal.BlueprintGraphEditor.get_graph_editor(graph).list_all_nodes()) if graph else 0
    unreal.log('BP_READBACK path=%s status=%s event_nodes=%d' % (path, str(bp.status), count))

for path in [ROOT + '/A_ContextFX_Walk', ROOT + '/A_ContextFX_Land', ROOT + '/L_ContextEffectsValidation']:
    assert EAL.does_asset_exist(path)
    assert unreal.load_asset(path)
    unreal.log('ASSET_READBACK ' + path)

# Load the saved map independently and inspect its actor labels and physical overrides.
unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level(ROOT + '/L_ContextEffectsValidation')
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).get_all_level_actors()
labels = {a.get_actor_label(): a for a in actors}
for label in ['Surface_Default', 'Surface_Concrete', 'Surface_Glass', 'ContextFX_Controls',
              'Character_DefaultLibrary', 'Character_AlternateLibrary']:
    assert label in labels
assert labels['Surface_Concrete'].static_mesh_component.get_editor_property('body_instance').get_editor_property('phys_material_override').get_name() == 'PM_Concrete'
assert labels['Surface_Glass'].static_mesh_component.get_editor_property('body_instance').get_editor_property('phys_material_override').get_name() == 'PM_Glass'
assert labels['Character_DefaultLibrary'].get_editor_property('initial_library').get_name() == 'CFX_DefaultSkin'
assert labels['Character_AlternateLibrary'].get_editor_property('initial_library').get_name() == 'CFX_AlternateCharacter'
unreal.log('MAP_READBACK actors=' + ','.join(sorted(labels.keys())))
unreal.log('VERIFY_DELIVERY_SUCCESS')
