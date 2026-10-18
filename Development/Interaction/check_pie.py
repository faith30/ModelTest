import json,pathlib
root=pathlib.Path(__file__).resolve().parent
p=root/'pie-multiplayer.json'
d=json.loads(p.read_text())
checks=[]
def check(name,condition):checks.append({'check':name,'passed':bool(condition)})
steps={e['step']:e['state'] for e in d['events']}
def items(worlds,mode):return [p.get('items',[]) for w in worlds if w['netMode']==mode for p in w['players']]
def testitems(worlds,mode):return [[i for i in row if i.startswith('TestID_')] for row in items(worlds,mode)]
check('driver completed',d.get('completed',False) and 'error' not in d)
aims=[p.get('trace') for w in steps['aimed_at_shared_pickup'] if w['netMode']==3 for p in w['players']]
check('both clients selected the same live target',len(aims)==2 and aims[0]!='None' and aims[0]==aims[1])
if 'after_competing_pickup' in steps:
 s=steps['after_competing_pickup'];si=testitems(s,1);ci=testitems(s,3)
 check('two independent clients connected',len(ci)==2)
 check('single server winner',sorted(map(len,si))==[0,1])
 check('owning client replication matches winner',sorted(map(len,ci))==[0,1])
 check('server/client item sets agree',sorted(si)==sorted(ci))
 for wi,w in enumerate(s):
  for pi,p in enumerate(w['players']):
   check(f'unique interact spec world{wi} player{pi}',sum('GA_Interact_C:' in a for a in p.get('abilities',[]))==1)
   check(f'unique collect spec world{wi} player{pi}',sum('GA_Interaction_Collect_C:' in a for a in p.get('abilities',[]))<=1)
if 'second_pickup_screen_open' in steps:
 s=steps['second_pickup_screen_open'];si=testitems(s,1);ci=testitems(s,3)
 check('second configured definition acquired',sum(map(len,si))==2 and any('TestID_Tree_C' in row for row in si))
 check('second replication matches owners',sorted(si)==sorted(ci))
if 'inventory_reopened' in steps:
 check('reopen does not add items',items(steps['inventory_reopened'],1)==items(steps['second_pickup_screen_open'],1))
out={'checks':checks,'all_passed':all(c['passed'] for c in checks),'note':'Input injected at PlayerController, through saved Enhanced Input mappings. NullRHI does not validate rendering or audio.'}
(root/'pie-checks.json').write_text(json.dumps(out,indent=2))
print(json.dumps(out,indent=2))

# Independently recorded lifecycle run: assert the test preconditions as well as outcomes.
life=json.loads((root/'pie-lifecycle.json').read_text())
ls={e['step']:e['state'] for e in life['events']}
checks=[]
check('lifecycle driver completed',life.get('completed',False) and 'error' not in life)
def clients(state):return [p for w in state if w['netMode']==3 for p in w['players']]
check('outside range has no trace or indicators',all(p['trace']=='None' and p['indicators']==0 for p in clients(ls['outside_range'])))
check('repeated outside range input gives no items',items(ls['outside_range'],1)==items(ls['repeated_outside_range_input'],1))
check('destroy precondition has a visible target',all(p['trace']!='None' and p['indicators']==1 for p in clients(ls['before_target_destroyed'])))
check('destroy removes all client indicators',all(p['trace']=='None' and p['indicators']==0 for p in clients(ls['after_target_destroyed'])))
check('input after destruction gives no items',items(ls['before_target_destroyed'],1)==items(ls['input_after_destroy'],1))
check('pawn identity changed',all(a['pawn']!=b['pawn'] for a,b in zip(clients(ls['input_after_destroy']),clients(ls['after_pawn_replacement']))))
check('replacement has one active interaction ability and no indicators',all(p['indicators']==0 and sum('GA_Interact_C:active=1' in a for a in p['abilities'])==1 for p in clients(ls['after_pawn_replacement'])))
check('replacement retains test items without duplication',testitems(ls['input_after_destroy'],1)==testitems(ls['after_pawn_replacement'],1))
out={'checks':checks,'all_passed':all(c['passed'] for c in checks),'note':'These snapshots do not assert clean shutdown. Shared SpawnEffect ensure is recorded in the full log.'}
(root/'lifecycle-checks.json').write_text(json.dumps(out,indent=2))
print(json.dumps(out,indent=2))
