import unreal as u, json, traceback
ROOT=u.Paths.project_dir()+'Development/Interaction/'
P='/ShooterExplorer/'
report={}
def asset(p):
 a=u.load_asset(P+p); assert a, p; return a
def cls(p):return asset(p).generated_class()
def cdo(p):return u.get_default_object(cls(p))
def save(a):
 if isinstance(a,u.Blueprint):
  u.BlueprintEditorLibrary.compile_blueprint(a)
  assert a.status!=u.BlueprintStatus.BS_ERROR, a.get_path_name()
 assert u.EditorAssetLibrary.save_loaded_asset(a,False)
 report[a.get_path_name()]=str(a.status) if isinstance(a,u.Blueprint) else 'saved'
def prop(o,n,v):o.set_editor_property(n,v)
def struct(typ,txt):
 s=typ();s.import_text(txt);return s
tool=u.get_default_object(u.UMGToolSet)
def widgets(b):return tool.call_method('GetWidgets',(b,)).widgets
def add(b,typ,name,parent=None):return tool.call_method('AddWidget',(b,typ,name,parent,-1)).widget
def reset(p,parent):
 b=asset('UserInterface/'+p)
 b.remove_event_dispatcher('OnToastExpired')
 # Clear empty interface implementations so the native parent receives events.
 for g in list(u.BlueprintEditorLibrary.list_graphs(b)):
  if str(g.get_name())!='EventGraph':u.BlueprintEditorLibrary.remove_graph(b,g)
 u.BlueprintEditorLibrary.reparent_blueprint(b,parent)
 ws=widgets(b)
 for w in ws:
  if not w.parent and not w.named_slot_host:
   tool.call_method('RemoveWidget',(b,w.widget))
 return b
def label(b,name,text,parent,size=20):
 w=add(b,u.TextBlock,name,parent);w.set_text(text)
 f=w.get_editor_property('font');f.size=size;w.set_editor_property('font',f)
 return w
try:
 # Author and import two actual texture assets.
 for name in ['Rock','Pine']:
  task=u.AssetImportTask();task.filename=ROOT+'Icon_'+name+'.png';task.destination_path=P+'Items/Icons';task.destination_name='T_Icon_'+name;task.automated=True;task.replace_existing=True;task.save=True
  u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
  t=asset('Items/Icons/T_Icon_'+name);prop(t,'LODGroup',u.TextureGroup.TEXTUREGROUP_UI);save(t)
 for path,name in [('TestID_Rock','Rock'),('TestID_Tree','Pine')]:
  b=asset('Items/'+path);o=u.get_default_object(b.generated_class());prop(o,'DisplayName',name)
  pickup=u.new_object(u.InventoryFragment_PickupIcon,outer=o);prop(pickup,'DisplayName',name)
  icon=u.new_object(u.InventoryFragment_QuickBarIcon,outer=o)
  brush=u.SlateBrush();brush.set_editor_property('resource_object',asset('Items/Icons/T_Icon_'+name))
  prop(icon,'Brush',brush);prop(icon,'DisplayNameWhenEquipped',name);prop(o,'Fragments',[pickup,icon]);save(b)
 # Saved Designer trees with native per-widget responsibilities.
 for path in ['W_InventoryTile','W_ItemAcquiredToastRow']:
  b=reset(path,u.LyraInventoryTileWidget)
  border=add(b,u.Border,'ItemBorder');border.set_brush_color(u.LinearColor(0.035,0.055,0.08,0.94));border.set_padding(u.Margin(12,8,12,8))
  row=add(b,u.HorizontalBox,'ItemRow',border)
  box=add(b,u.SizeBox,'IconSize',row);box.set_width_override(56);box.set_height_override(56)
  icon=add(b,u.Image,'ItemIcon',box)
  text=label(b,'ItemName','Item x1',row,20);text.slot.set_padding(u.Margin(12,12,8,8))
  save(b)
 b=reset('W_InventoryGrid',u.LyraInventoryGridWidget)
 scroll=add(b,u.ScrollBox,'InventoryScroll');add(b,u.VerticalBox,'InventoryEntries',scroll)
 prop(u.get_default_object(b.generated_class()),'TileClass',cls('UserInterface/W_InventoryTile'));save(b)
 b=reset('W_ItemAcquiredList',u.LyraItemAcquiredWidget)
 size=add(b,u.SizeBox,'ToastWidth');size.set_width_override(300)
 add(b,u.VerticalBox,'AcquiredEntries',size)
 prop(u.get_default_object(b.generated_class()),'RowClass',cls('UserInterface/W_ItemAcquiredToastRow'));save(b)
 b=reset('W_InventoryScreen',u.LyraInventoryScreenWidget)
 canvas=add(b,u.CanvasPanel,'InventoryCanvas')
 border=add(b,u.Border,'InventoryPanel',canvas);border.set_brush_color(u.LinearColor(0.012,0.022,0.04,0.96));border.set_padding(u.Margin(24,24,24,24))
 slot=border.slot;slot.set_anchors(struct(u.Anchors,'(Minimum=(X=0.5,Y=0.5),Maximum=(X=0.5,Y=0.5))'));slot.set_alignment(u.Vector2D(0.5,0.5));slot.set_position(u.Vector2D(0,0));slot.set_size(u.Vector2D(620,600))
 col=add(b,u.VerticalBox,'InventoryColumn',border)
 label(b,'InventoryHeading','BACKPACK',col,32)
 label(b,'InventoryHelp','Tab / Esc to close   |   F to collect',col,16)
 grid=add(b,cls('UserInterface/W_InventoryGrid'),'InventoryGrid',col)
 grid.slot.set_size(struct(u.SlateChildSize,'(SizeRule=Fill,Value=1)'));grid.slot.set_padding(u.Margin(0,20,0,0));save(b)
 b=reset('W_InteractionPrompt',u.LyraInteractionPromptWidget)
 border=add(b,u.Border,'PromptBorder');border.set_padding(u.Margin(14,8,14,8));border.set_brush_color(u.LinearColor(0.02,0.04,0.06,0.95))
 label(b,'PromptText','[F]  Collect',border,20);save(b)
 # Ability assets keep their paths and store configurable class references.
 b=asset('Interact/GA_Interaction_Collect');u.BlueprintEditorLibrary.reparent_blueprint(b,u.LyraGameplayAbility_Collect);o=u.get_default_object(b.generated_class());prop(o,'NetExecutionPolicy',u.GameplayAbilityNetExecutionPolicy.SERVER_ONLY);prop(o,'NetSecurityPolicy',u.GameplayAbilityNetSecurityPolicy.SERVER_ONLY);save(b)
 b=asset('Input/Abilities/GA_ToggleInventory');u.BlueprintEditorLibrary.reparent_blueprint(b,u.LyraGameplayAbility_ToggleInventory);o=u.get_default_object(b.generated_class());prop(o,'WidgetToSpawn',cls('UserInterface/W_InventoryScreen'));prop(o,'NetExecutionPolicy',u.GameplayAbilityNetExecutionPolicy.LOCAL_ONLY);prop(o,'ActivationPolicy',u.LyraAbilityActivationPolicy.ON_INPUT_TRIGGERED);save(b)
 b=asset('Input/Abilities/GA_Interact');o=u.get_default_object(b.generated_class());prop(o,'DefaultInteractionWidgetClass',cls('UserInterface/W_InteractionPrompt'));prop(o,'InteractionScanRange',500.0);prop(o,'InteractionScanRate',0.1);prop(o,'ActivationPolicy',u.LyraAbilityActivationPolicy.ON_SPAWN);prop(o,'NetExecutionPolicy',u.GameplayAbilityNetExecutionPolicy.LOCAL_PREDICTED);save(b)
 b=asset('Items/B_InteractableRock');o=u.get_default_object(b.generated_class())
 option=u.InteractionOption();prop(option,'Text','Collect');prop(option,'InteractionAbilityToGrant',cls('Interact/GA_Interaction_Collect'));prop(option,'InteractionWidgetClass',cls('UserInterface/W_InteractionPrompt'));prop(o,'Option',option)
 template=u.PickupTemplate();prop(template,'StackCount',1);prop(template,'ItemDef',cls('Items/TestID_Rock'))
 pickup=u.InventoryPickup();prop(pickup,'Templates',[template]);prop(o,'StaticInventory',pickup);prop(o,'bReplicates',True);save(b)
 b2=u.load_object(None,P+'Items/B_InteractablePine.B_InteractablePine')
 if not b2:b2=u.EditorAssetLibrary.duplicate_asset(P+'Items/B_InteractableRock',P+'Items/B_InteractablePine')
 o=u.get_default_object(b2.generated_class());prop(template,'ItemDef',cls('Items/TestID_Tree'));prop(pickup,'Templates',[template]);prop(o,'StaticInventory',pickup);save(b2)
 abilityset=asset('Input/Abilities/AbilitySet_InventoryTest'); entries=list(abilityset.get_editor_property('GrantedGameplayAbilities'))
 config=asset('Input/Actions/InputData_InventoryTest'); inputs=list(config.get_editor_property('AbilityInputActions'))
 context=asset('Input/Mappings/IMC_InventoryTest')
 for ability,action,tag,key in [('GA_Interact','IA_Interact','InputTag.Interact','F'),('GA_ToggleInventory','IA_ToggleInventory','InputTag.ToggleInventory','Tab')]:
  ac=cls('Input/Abilities/'+ability);ia=asset('Input/Actions/'+action)
  prop(ia,'ValueType',u.InputActionValueType.BOOLEAN)
  # Pressed emits once per physical press, not once per held frame.
  prop(ia,'Triggers',[u.new_object(u.InputTriggerPressed,outer=ia)]);save(ia)
  entries=[x for x in entries if x.get_editor_property('Ability')!=ac]
  entry=struct(u.LyraAbilitySet_GameplayAbility,'(Ability="'+ac.get_path_name()+'",AbilityLevel=1,InputTag=(TagName="'+tag+'"))');entries.append(entry)
  inputs=[x for x in inputs if x.get_editor_property('InputAction')!=ia]
  entry=struct(u.LyraInputAction,'(InputAction="'+ia.get_path_name()+'",InputTag=(TagName="'+tag+'"))');inputs.append(entry)
  context.unmap_all_keys_from_action(ia);context.map_key(ia,struct(u.Key,key))
 prop(abilityset,'GrantedGameplayAbilities',entries);save(abilityset);prop(config,'AbilityInputActions',inputs);save(config);save(context)
 # A single grant path and a single input binding path. Other mode actions remain intact.
 experience=asset('System/Experiences/B_TestInventoryExperience');exp=u.get_default_object(experience.generated_class())
 for act in exp.get_editor_property('Actions'):
  if act.get_class().get_name()=='GameFeatureAction_AddAbilities':
   entries=list(act.get_editor_property('AbilitiesList'))
   for e in entries:
    sets=[x for x in e.get_editor_property('GrantedAbilitySets') if 'AbilitySet_InventoryTest' not in str(x)]
    prop(e,'GrantedAbilitySets',sets)
   prop(act,'AbilitiesList',[e for e in entries if e.get_editor_property('GrantedAbilitySets') or e.get_editor_property('GrantedAbilities') or e.get_editor_property('GrantedAttributes')])
  if act.get_class().get_name()=='GameFeatureAction_AddWidgets':
   entries=[x for x in act.get_editor_property('Widgets') if 'W_ItemAcquiredList' not in x.export_text()]
   entry=entries[0].copy();entry.import_text('(WidgetClass="/ShooterExplorer/UserInterface/W_ItemAcquiredList.W_ItemAcquiredList_C",SlotID=(TagName="HUD.Slot.TopAccolades"))');entries.append(entry)
   prop(act,'Widgets',entries)
 prop(exp,'Actions',[a for a in exp.get_editor_property('Actions') if a.get_class().get_name()!='GameFeatureAction_AddAbilities' or a.get_editor_property('AbilitiesList')])
 save(experience)
 las=asset('System/Experiences/LAS_InventoryTest')
 for act in las.get_editor_property('Actions'):
  if act.get_class().get_name()=='GameFeatureAction_AddInputBinding':
   prop(act,'InputConfigs',[x for x in act.get_editor_property('InputConfigs') if 'InputData_InventoryTest' not in str(x)])
 prop(las,'Actions',[a for a in las.get_editor_property('Actions') if a.get_class().get_name()!='GameFeatureAction_AddInputBinding' or a.get_editor_property('InputConfigs')])
 save(las)
 # Existing experience wiring is retained; inspect exact native property names.
 for p in ['System/Experiences/B_TestInventoryExperience','System/Experiences/LAS_InventoryTest','Game/HeroData_Explorer']:
  a=asset(p);o=u.get_default_object(a.generated_class()) if isinstance(a,u.Blueprint) else a
  data={}
  for k in ['Actions','DefaultPawnData','ActionSets','InputConfig','AbilitySets']:
   try:data[k]=str(o.get_editor_property(k))
   except:pass
  if 'Actions' in data:
   data['details']=[]
   for action in o.get_editor_property('Actions'):
    d={'class':str(action.get_class())}
    for k in ['Widgets','Layout','InputMappings','InputConfigs','AbilitiesList','ComponentList']:
     try:d[k]=str(action.get_editor_property(k))
     except Exception as ex:d[k+'_error']=str(ex)
    data['details'].append(d)
  report[p]=data;save(a)
 # Three placed, replicated pickups near existing player starts. Existing art and actors remain.
 level=u.get_editor_subsystem(u.LevelEditorSubsystem);assert level.load_level(P+'Maps/L_InventoryTestMap')
 actors=u.get_editor_subsystem(u.EditorActorSubsystem)
 allactors=actors.get_all_level_actors(); starts=[a for a in allactors if isinstance(a,u.PlayerStart)]
 report['starts']=[(a.get_name(),str(a.get_actor_location()),str(a.get_actor_rotation())) for a in starts]
 # Use a deterministic display group near the first spawn; never delete existing scene objects.
 if starts:
  start=starts[0];origin=start.get_actor_location();rot=start.get_actor_rotation();forward=u.MathLibrary.get_forward_vector(rot);right=u.MathLibrary.get_right_vector(rot)
 else:origin=u.Vector(0,0,100);forward=u.Vector(1,0,0);right=u.Vector(0,1,0)
 for i,path in enumerate(['B_InteractableRock','B_InteractablePine','B_InteractableRock']):
  labelname='Explorer_Pickup_'+str(i+1)
  actor=next((a for a in allactors if a.get_actor_label()==labelname),None)
  if not actor:actor=actors.spawn_actor_from_class(cls('Items/'+path),origin+forward*250+right*((i-1)*160)+u.Vector(0,0,-40))
  actor.set_actor_label(labelname);actor.set_replicates(True)
  # A blocking collision body is required for both scene occlusion and the interaction trace.
  for comp in actor.get_components_by_class(u.StaticMeshComponent):
   comp.set_collision_profile_name('BlockAll')
  report[labelname]={'class':str(actor.get_class()),'location':str(actor.get_actor_location())}
 assert level.save_current_level()
 report['result']='completed'
except Exception:
 report['error']=traceback.format_exc();u.log_error(report['error'])
finally:
 open(ROOT+'asset-authoring.json','w').write(json.dumps(report,indent=2))










