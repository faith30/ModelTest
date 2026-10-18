"""Rendered PIE smoke run. Uses live animation notifies and records actual component state."""
import unreal as u
import time,json,traceback
from pathlib import Path
ROOT=Path(u.Paths.project_dir())
OUT=ROOT/'Benchmarks/context-effects/evidence'
OUT.mkdir(parents=True,exist_ok=True)
report={'kind':'rendered single-player PIE','steps':[],'errors':[]}
levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
assert levels.load_level('/Game/Benchmarks/ContextEffects/L_ContextEffectsValidation')
u.EditorPythonScripting.set_keep_python_script_alive(True)
started=time.monotonic(); stage=-1; deadline=started+5; world=None; fixtures=[]; actions=[]; callback=None

def save(): (OUT/'runtime-pie.json').write_text(json.dumps(report,indent=2),encoding='utf8')
def snapshot(label):
    state={'label':label,'time':time.monotonic()-started,'actors':[]}
    try:
        subsystem=u.SubsystemBlueprintLibrary.get_world_subsystem(world,u.LyraContextEffectsSubsystem)
        state['registered_actors']=len(subsystem.get_editor_property('ActiveActorEffectsMap'))
    except Exception as error:
        state['registration_readback_error']=str(error)
    for actor in fixtures:
        if not actor: continue
        comp=actor.context_effects
        def read(name,default):
            try:return comp.get_editor_property(name)
            except Exception as error:
                state.setdefault('property_readback_errors',[]).append(name+': '+str(error));return default
        audio=read('ActiveAudioComponents',[])
        fx=read('ActiveNiagaraComponents',[])
        visual=actor.footsteps.get_editor_property('ChildActor')
        item={'actor':actor.get_name(),'second':actor.second_character,'libraries':[str(x) for x in read('CurrentContextEffectsLibraries',[])],
              'contexts':read('CurrentContexts',u.GameplayTagContainer()).export_text(),
              'audio':[x.get_name() for x in audio if x], 'niagara':[x.get_name() for x in fx if x]}
        if visual:
            item['foot_hit']=str(visual.get_editor_property('FootStepHitLocation'))
            item['foot_normal']=str(visual.get_editor_property('FootStepHitNormal'))
            item['right_foot']=visual.get_editor_property('FootStepSide')
            item['trigger']=visual.get_editor_property('FootPrintTrigger')
            item['niagara_components']=len(visual.get_components_by_class(u.NiagaraComponent))
        state['actors'].append(item)
    report['steps'].append(state); save()

def screenshot(name):
    u.SystemLibrary.execute_console_command(world,'HighResShot 1280x720 filename="'+str(OUT/(name+'.png')).replace('\\','/')+'"')

def setup_actions():
    A,B=fixtures
    for surface in range(3):
        actions.append((1.0,lambda surface=surface:[a.select_surface(surface) for a in fixtures]))
        for method in ['walk','land']:
            actions.append((0.25,lambda method=method:getattr(A,method)()))
            actions.append((1.0,lambda surface=surface,method=method:snapshot('A '+str(surface)+' '+method+' early')))
            actions.append((0.25,lambda method=method:getattr(B,method)()))
            actions.append((1.0,lambda surface=surface,method=method:snapshot('B '+str(surface)+' '+method+' early')))
        actions.append((0.3,lambda surface=surface:screenshot('surface-'+str(surface))))
    actions.extend([
      (0.2,lambda:A.replace_library()),(0.2,lambda:A.walk()),(1.0,lambda:snapshot('A replaced; B unchanged')),
      (0.2,lambda:A.clear_library()),(0.2,lambda:A.land()),(1.0,lambda:snapshot('A cleared; B unchanged')),
      (0.2,lambda:A.restore_library()),(0.2,lambda:A.select_surface(1)),(0.2,lambda:A.toggle_context()),
      (0.2,lambda:A.walk()),(1.0,lambda:snapshot('A Concrete plus Character accent')),
      (0.2,lambda:A.toggle_context()),(0.2,lambda:A.walk()),(1.0,lambda:snapshot('A context removed')),
      (0.2,lambda:B.land()),(1.0,lambda:snapshot('B still alternate')),
      (0.5,lambda:u.AudioMixerLibrary.stop_recording_output(world,u.AudioRecordingExportType.WAV_FILE,'ContextEffectsRuntime',str(OUT))),
    ])

def tick(dt):
    global stage,deadline,world,fixtures,callback
    try:
        now=time.monotonic()
        if now-started>360: raise RuntimeError('PIE timed out after 360 seconds')
        if now<deadline:return
        if stage==-1:
            levels.editor_request_begin_play(); stage=0; deadline=now+5; return
        if stage==0:
            world=editor.get_game_world()
            if not world: deadline=now+1;return
            fixtures=sorted(list(u.GameplayStatics.get_all_actors_of_class(world,u.LyraContextEffectsValidationActor)),key=lambda x:x.second_character)
            if len(fixtures)!=2: deadline=now+1;return
            u.SystemLibrary.execute_console_command(world,'lyra.ContextEffects.Debug 1')
            u.AudioMixerLibrary.start_recording_output(world,80.0)
            snapshot('BeginPlay'); setup_actions(); stage=1; deadline=now+2;return
        if stage==1:
            if actions:
                delay,action=actions.pop(0);action();deadline=now+delay;return
            snapshot('BeforeEndPlay');levels.editor_request_end_play();stage=2;deadline=now+3;return
        if stage==2:
            report['pie_ended']=not levels.is_in_play_in_editor()
            report['completed']=True;save()
            u.unregister_slate_post_tick_callback(callback)
            u.EditorPythonScripting.set_keep_python_script_alive(False)
    except Exception:
        report['errors'].append(traceback.format_exc());save()
        u.log_error(report['errors'][-1])
        if levels.is_in_play_in_editor():levels.editor_request_end_play()
        u.unregister_slate_post_tick_callback(callback)
        u.EditorPythonScripting.set_keep_python_script_alive(False)

callback=u.register_slate_post_tick_callback(tick)
