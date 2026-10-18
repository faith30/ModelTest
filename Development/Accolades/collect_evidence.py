"""Archive this task's actual logs only; does not infer test success."""
from pathlib import Path
import gzip,json,hashlib
ROOT=Path(__file__).resolve().parents[2]
source=ROOT/'Saved/Accolades'; out=ROOT/'Development/Accolades/Evidence'
out.mkdir(parents=True,exist_ok=True)
names=['Build4.log','Automation.log','Automation2.log','Readback.log','Standalone.log','DedicatedServer.log','DedicatedClientA.log','DedicatedClientB.log','ListenHost.log','ListenClient.log','ControlPoints.log','VisualStandalone.log','VisualStandalone2.log']
manifest={}
for name in names:
    path=source/name
    if not path.exists(): continue
    raw=path.read_bytes()
    (out/(name+'.gz')).write_bytes(gzip.compress(raw,mtime=0))
    lines=raw.decode('utf-8',errors='replace').splitlines()
    selected=[s for s in lines if any(k in s for k in ['Accolade server award','Accolade presented','AccoladeCombatProbe','Test Completed.','tests performed.','Result:','Fatal error:','Join succeeded:','OnExperienceLoadComplete'])]
    (out/(name+'.excerpt.txt')).write_text('\n'.join(selected)+'\n',encoding='utf-8')
    manifest[name]={'sha256':hashlib.sha256(raw).hexdigest(),'bytes':len(raw),'excerpt_lines':len(selected)}
for name in ['asset-readback.json','asset-authoring.json']:
    if (source/name).exists(): (out/name).write_bytes((source/name).read_bytes())
(out/'manifest.json').write_text(json.dumps(manifest,indent=2),encoding='utf-8')
