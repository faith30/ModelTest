import unreal as u,json,traceback
P='/ShooterExplorer/';out={'blueprints':{},'configuration':{},'map':[]}
def load(p):
 o=u.load_object(None,P+p+'.'+p.split('/')[-1]);assert o,p;return o
def cd(p):return u.get_default_object(load(p).generated_class())
try:
 for p in ['Input/Abilities/GA_Interact','Input/Abilities/GA_ToggleInventory','Interact/GA_Interaction_Collect','Items/B_InteractableRock','Items/B_InteractablePine','Items/TestID_Rock','Items/TestID_Tree','UserInterface/W_InteractionPrompt','UserInterface/W_InventoryScreen','UserInterface/W_InventoryGrid','UserInterface/W_InventoryTile','UserInterface/W_ItemAcquiredList','UserInterface/W_ItemAcquiredToastRow','System/Experiences/B_TestInventoryExperience']:
  b=load(p);u.BlueprintEditorLibrary.compile_blueprint(b);assert b.status==u.BlueprintStatus.BS_UP_TO_DATE,(p,str(b.status))
  out['blueprints'][p]={'status':str(b.status),'parent':b.get_blueprint_parent_class().get_path_name()}
 for p,props in {
 'Input/Abilities/GA_Interact':['DefaultInteractionWidgetClass','InteractionScanRate','InteractionScanRange','ActivationPolicy'],
 'Input/Abilities/GA_ToggleInventory':['WidgetToSpawn'],
 'Items/B_InteractableRock':['Option','StaticInventory','bReplicates'],
 'Items/B_InteractablePine':['Option','StaticInventory','bReplicates'],
 'Items/TestID_Rock':['DisplayName','Fragments'], 'Items/TestID_Tree':['DisplayName','Fragments'],
 'Input/Abilities/AbilitySet_InventoryTest':['GrantedGameplayAbilities'],
 'Input/Actions/InputData_InventoryTest':['AbilityInputActions','NativeInputActions'],
 'Input/Mappings/IMC_InventoryTest':['DefaultKeyMappings'],
 'Input/Actions/IA_Interact':['ValueType','Triggers'],
 'Input/Actions/IA_ToggleInventory':['ValueType','Triggers']}.items():
  a=load(p);o=u.get_default_object(a.generated_class()) if isinstance(a,u.Blueprint) else a;d={}
  for k in props:
   v=o.get_editor_property(k)
   d[k]=v.export_text() if hasattr(v,'export_text') else ([x.export_text() if hasattr(x,'export_text') else str(x) for x in v] if isinstance(v,u.Array) else str(v))
  out['configuration'][p]=d
  if p.startswith('Items/TestID'):
   assert len(o.get_editor_property('Fragments'))>=2
  if p.endswith('IMC_InventoryTest'):
   assert 'Key=F)' in d['DefaultKeyMappings'] and 'Key=Tab)' in d['DefaultKeyMappings']
 for p in ['System/Experiences/B_TestInventoryExperience','System/Experiences/LAS_InventoryTest']:
  a=load(p);o=u.get_default_object(a.generated_class()) if isinstance(a,u.Blueprint) else a;out['configuration'][p]=[]
  for act in o.get_editor_property('Actions'):
   row={'type':act.get_class().get_name()}
   for k in ['Widgets','Layout','InputMappings','InputConfigs','AbilitiesList','ComponentList']:
    try:row[k]=[x.export_text() if hasattr(x,'export_text') else str(x) for x in act.get_editor_property(k)]
    except:pass
   out['configuration'][p].append(row)
 level=u.get_editor_subsystem(u.LevelEditorSubsystem);assert level.load_level(P+'Maps/L_InventoryTestMap')
 for a in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors():
  if a.get_actor_label().startswith('Explorer_Pickup_'):
   out['map'].append({'name':a.get_actor_label(),'class':a.get_class().get_path_name(),'pickup':a.get_editor_property('StaticInventory').export_text(),'replicates':a.get_editor_property('bReplicates')})
 assert len(out['map'])>=3
 out['result']='PASS: separate process load and Blueprint compile; not gameplay execution'
except Exception:out['error']=traceback.format_exc();u.log_error(out['error'])
open(u.Paths.project_dir()+'Development/Interaction/asset-readback.json','w').write(json.dumps(out,indent=2))
