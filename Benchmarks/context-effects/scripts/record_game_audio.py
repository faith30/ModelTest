import unreal as u
import time,json
from pathlib import Path
out=Path(u.Paths.project_dir())/'Benchmarks/context-effects/evidence'
world=u.find_object(None,'/Game/Benchmarks/ContextEffects/L_ContextEffectsValidation.L_ContextEffectsValidation')
assert world,'Validation game world must already be loaded'
u.AudioMixerLibrary.start_recording_output(world,32.0)
start=time.monotonic()
handle=None
def tick(dt):
    global handle
    if time.monotonic()-start>22:
        u.AudioMixerLibrary.stop_recording_output(world,u.AudioRecordingExportType.WAV_FILE,'StandaloneContextEffects',str(out))
        (out/'audio-record-request.json').write_text(json.dumps({'world':world.get_path_name(),'recorded_seconds':time.monotonic()-start,'wav_requested':True}),encoding='utf8')
        u.unregister_slate_post_tick_callback(handle)
handle=u.register_slate_post_tick_callback(tick)
u.log('ContextEffects master audio recording started')
