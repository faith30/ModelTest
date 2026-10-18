"""Validate observed headless runs; this is not a visual/audio or manual shooting test."""
from pathlib import Path
import json,re,sys
root=Path(__file__).resolve().parents[2]
src=root/'Saved/Accolades'
results=[]
prefix=sys.argv[1] if len(sys.argv)>1 else ''
def log(name): return (src/(prefix+name+'.log')).read_text(encoding='utf-8',errors='replace')
def check(label,value):
    results.append({'name':label,'passed':bool(value)})
def presentations(s): return re.findall(r'Accolade presented player=(\S+) tag=(\S+) widget=(\S+)',s)
tags=['Lyra.ShooterGame.Accolade.EliminationChain.'+str(n)+'x' for n in [2,3,4]]+['Lyra.ShooterGame.Accolade.EliminationStreak.5']
s=log('DedicatedServer'); a=log('DedicatedClientA'); b=log('DedicatedClientB')
check('dedicated two actual connections',s.count('Join succeeded:')==2)
check('dedicated real five rifle damage deaths','finished real kills=5 requested=5' in s and s.count('health=100.0->0.0 kills=')>=5)
check('dedicated no server HUD',not presentations(s))
winner=b if presentations(b) else a
loser=a if presentations(b) else b
check('dedicated no loser HUD',not presentations(loser))
check('dedicated winner ordered exact four HUD notifications',[x[1] for x in presentations(winner)]==tags)
check('dedicated actual Toast widgets',all(x[2].startswith('W_AccoladeToast_C_') for x in presentations(winner)))
host=log('ListenHost'); client=log('ListenClient')
check('listen both real five-kill probes',host.count('finished real kills=5 requested=5')==2)
check('listen local award path',len(re.findall(r'Accolade server award .*mode=2 local=1',host))==4)
check('listen remote award path',len(re.findall(r'Accolade server award .*mode=2 local=0',host))==4)
check('listen host receives exact four own awards',[x[1] for x in presentations(host)]==tags)
check('listen remote receives exact four own awards',[x[1] for x in presentations(client)]==tags)
check('listen isolated local PlayerStates',set(x[0] for x in presentations(host))=={'LyraPlayerState_0'} and set(x[0] for x in presentations(client))=={'LyraPlayerState_9'})
cp=log('ControlPoints')
check('control points experience active','OnExperienceLoadComplete(CurrentExperience = LyraExperienceDefinition:B_LyraShooterGame_ControlPoints' in cp)
check('control points full owner HUD path',[x[1] for x in presentations(cp)]==tags)
report={'kind':'runtime-log-assertions','checks':results,'passed':all(x['passed'] for x in results),'limitations':'nullrhi/nosound; real rifle effect application, not manual firing; no screenshot/audio claims'}
(root/('Development/Accolades/Evidence/'+prefix+'runtime-assertions.json')).write_text(json.dumps(report,indent=2),encoding='utf-8')
print(json.dumps(report,indent=2))
raise SystemExit(0 if report['passed'] else 1)
