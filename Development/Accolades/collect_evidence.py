"""Archive this task's actual logs only; does not infer test success."""
from pathlib import Path
import gzip,json,hashlib
ROOT=Path(__file__).resolve().parents[2]
source=ROOT/'Saved/Accolades'; out=ROOT/'Development/Accolades/Evidence'
out.mkdir(parents=True,exist_ok=True)
names=['Build4.log','Build5.log','Build7.log','Build8.log','Build9.log','Automation.log','Automation2.log','AutomationFinal.log','AutomationComplete.log','AutomationVerified.log','Readback.log','ReadbackFinal.log','Standalone.log','DedicatedServer.log','DedicatedClientA.log','DedicatedClientB.log','ListenHost.log','ListenClient.log','ControlPoints.log','VisualStandalone.log','VisualStandalone2.log','AimFire.log','AimFireIsolated.log','AimFireVerified.log']
names += [p.name for p in source.glob('Final*.log')]
names += ['Build10.log','AutomationFinalPass.log']
manifest={}
for name in names:
    path=source/name
    if not path.exists(): continue
    raw=path.read_bytes()
    (out/(name+'.gz')).write_bytes(gzip.compress(raw,mtime=0))
    lines=raw.decode('utf-8',errors='replace').splitlines()
    selected=[s for s in lines if any(k in s for k in ['Accolade server award','Accolade presented','Accolade sound','AccoladeCombatProbe','AccoladeAimFireProbe','Test Completed.','tests performed.','Result:','Fatal error:','Join succeeded:','OnExperienceLoadComplete'])]
    (out/(name+'.excerpt.txt')).write_bytes(('\n'.join(s.rstrip() for s in selected)+'\n').encode('utf-8'))
    manifest[name]={'sha256':hashlib.sha256(raw).hexdigest(),'bytes':len(raw),'excerpt_lines':len(selected)}
for name in ['asset-readback.json','asset-authoring.json','Final-processes.json']:
    if (source/name).exists(): (out/name).write_bytes((source/name).read_text(encoding='utf-8-sig').encode('utf-8'))
(out/'manifest.json').write_bytes(json.dumps(manifest,indent=2).encode('utf-8'))
