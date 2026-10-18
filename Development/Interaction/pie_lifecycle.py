import unreal as u, json, time, traceback
ROOT=u.Paths.project_dir()+'Development/Interaction/'
results={'kind':'PIE dedicated server plus two clients, NullRHI; no visual/audio verification','events':[]}
lib=u.LyraInteractionValidationLibrary
level=u.get_editor_subsystem(u.LevelEditorSubsystem)
level.load_level('/ShooterExplorer/Maps/L_InventoryTestMap')
u.EditorPythonScripting.set_keep_python_script_alive(True)
u.ExplorerPIEValidationLibrary.start_pie(True)
state=0;next_time=time.time()+5;deadline=time.time()+180;clients=[];server=None;baseline=None;target=None;second_client=None

def snapshot(label):
 d=json.loads(lib.snapshot());results['events'].append({'step':label,'state':d});open(ROOT+'pie-lifecycle.json','w').write(json.dumps(results,indent=2));return d

def pcs(world):return u.GameplayStatics.get_all_actors_of_class(world,u.PlayerController)
def local_pcs():
 arr=[]
 for w in lib.play_worlds():
  for pc in pcs(w):
   if pc.is_local_controller():arr.append(pc)
 return arr

def enlarge_fixture(label):
 for w in lib.play_worlds():
  for a in u.GameplayStatics.get_all_actors_of_class(w,u.Actor):
   if a.get_actor_label()==label:
    for c in a.get_components_by_class(u.StaticMeshComponent):c.set_world_scale3d(u.Vector(3,3,3))

def find_target(label):
 for a in u.GameplayStatics.get_all_actors_of_class(server,u.Actor):
  if a.get_actor_label()==label:return a
 raise RuntimeError('Missing persisted target '+label)

def keys(key,pressed,players=None):
 for pc in (players if players is not None else clients):lib.send_key(pc,key,pressed)

def finish(error=None):
 if error:results['error']=error
 snapshot('finish')
 u.unregister_slate_post_tick_callback(handle)
 level.editor_request_end_play()
 u.SystemLibrary.quit_editor()

def tick(dt):
 global state,next_time,server,clients,baseline,target,second_client
 now=time.time()
 if now<next_time:return
 try:
  if now>deadline:raise RuntimeError('PIE timed out at stage '+str(state))
  if state==0:
   data=json.loads(lib.snapshot());worlds=lib.play_worlds();clients=local_pcs()
   if len(clients)!=2 or any(p['pawn']=='None' for w in data for p in w['players'] if p['local']):next_time=now+1;return
   if not all(any('GA_Interact' in a and 'active=1' in a for a in p.get('abilities',[])) for w in data for p in w['players'] if p['local']):next_time=now+1;return
   server_name=next(w['world'] for w in data if w['netMode']==1)
   server=next(w for w in worlds if w.get_name()==server_name)
   baseline=snapshot('ready');enlarge_fixture('Explorer_Pickup_1');target=find_target('Explorer_Pickup_1');lib.place_players(target,380)
   state=1;next_time=now+3
  elif 1<=state<1.5:
   lib.aim_players(target);state=round(state+0.1,1);next_time=now+0.3
  elif state==1.5:
   snapshot('aimed_at_shared_pickup');keys('F',True);state=2;next_time=now+0.2
  elif state==2:
   keys('F',False);state=3;next_time=now+2
  elif state==3:
   data=snapshot('after_competing_pickup');cw=[w for w in data if w['netMode']==3];second_client=clients[next((i for i,w in enumerate(cw) if not any(item.startswith('TestID_') for p in w['players'] for item in p.get('items',[]))),0)];keys('Tab',True);state=4;next_time=now+0.2
  elif state==4:
   keys('Tab',False);state=5;next_time=now+1
  elif state==5:
   snapshot('inventory_open');enlarge_fixture('Explorer_Pickup_2');target=find_target('Explorer_Pickup_2');lib.place_players(target,380);state=6;next_time=now+2
  elif 6<=state<6.5:
   lib.aim_players(target);state=round(state+0.1,1);next_time=now+0.3
  elif state==6.5:
   snapshot('aimed_second_with_inventory_open');keys('F',True,[second_client]);state=7;next_time=now+0.2
  elif state==7:
   keys('F',False);state=8;next_time=now+2
  elif state==8:
   snapshot('second_pickup_screen_open');keys('Tab',True);state=9;next_time=now+0.2
  elif state==9:
   keys('Tab',False);state=10;next_time=now+1
  elif state==10:
   snapshot('inventory_closed');keys('Tab',True);state=11;next_time=now+0.2
  elif state==11:
   keys('Tab',False);state=12;next_time=now+2
  elif state==12:
   snapshot('inventory_reopened');keys('Tab',True);state=13;next_time=now+0.2
  elif state==13:
   keys('Tab',False);target=find_target('Explorer_Pickup_3');enlarge_fixture('Explorer_Pickup_3');lib.place_players(target,2000);state=14;next_time=now+3
  elif state==14:
   snapshot('outside_range');keys('F',True);state=15;next_time=now+0.2
  elif state==15:
   keys('F',False);state=16;next_time=now+0.2
  elif state==16:
   keys('F',True);state=17;next_time=now+0.2
  elif state==17:
   keys('F',False);snapshot('repeated_outside_range_input');lib.place_players(target,380);state=18;next_time=now+2
  elif 18<=state<18.5:
   lib.aim_players(target);state=round(state+0.1,1);next_time=now+0.3
  elif state==18.5:
   snapshot('before_target_destroyed');target.call_method('K2_DestroyActor');state=19;next_time=now+1
  elif state==19:
   snapshot('after_target_destroyed');keys('F',True);state=20;next_time=now+0.2
  elif state==20:
   keys('F',False);snapshot('input_after_destroy');gm=u.GameplayStatics.get_game_mode(server)
   for i,pc in enumerate(pcs(server)):
    pawn=u.GameplayStatics.get_player_pawn(server,i)
    if pawn:pawn.call_method('K2_DestroyActor')
    gm.call_method('RestartPlayer',(pc,))
   state=21;next_time=now+8
  else:
   snapshot('after_pawn_replacement');results['completed']=True;finish()
 except Exception:finish(traceback.format_exc())
handle=u.register_slate_post_tick_callback(tick)










