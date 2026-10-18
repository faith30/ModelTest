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
