"""Independent readback and Blueprint compile; never saves assets."""
import unreal as u, json, traceback
from pathlib import Path
OUT=Path(u.Paths.project_dir())/'Saved/Accolades'
OUT.mkdir(parents=True,exist_ok=True)
B=u.BlueprintEditorLibrary
report={'kind':'candidate-independent-readback','checks':[],'assets':{},'errors':[]}
def check(name,passed):
    report['checks'].append({'name':name,'passed':bool(passed)})
    assert passed,name
def load(path):
    a=u.load_asset(path); check('load '+path,a is not None); return a
def tagname(t): return t.export_text()
try:
    base='/ShooterCore/Accolades/'
    for name,field,keys in [('B_ElimChainProcessor','ElimChainTags',[2,3,4]),('B_ElimStreakProcessor','ElimStreakTags',[5,10,15,20])]:
        bp=load(base+name); cdo=u.get_default_object(bp.generated_class()); values=cdo.get_editor_property(field)
        check(name+' exact thresholds',sorted(values.keys())==keys)
        check(name+' nonempty tags',all('Lyra.ShooterGame.Accolade.' in tagname(v) for v in values.values()))
        report['assets'][name]={str(k):tagname(v) for k,v in values.items()}
        if name=='B_ElimChainProcessor': check('inclusive window configured 4.5',cdo.get_editor_property('ChainTimeLimit')==4.5)
    paths=[base+n for n in ['B_ElimChainProcessor','B_ElimStreakProcessor','B_AccoladeRelay']]+['/ShooterCore/UserInterface/Notifications/Accolades/'+n for n in ['W_AccoladeHostWidget','W_AccoladeToast']]
    for path in paths:
        bp=load(path)
        check('blueprint compile '+path,B.compile_blueprint(bp))
        report['assets'][path]={'graphs':{g.get_name():[n.get_node_title() for n in u.BlueprintGraphEditor.get_graph_editor(g).list_all_nodes()] for g in B.list_graphs(bp)}}
    table=load(base+'DT_BasicShooterAccolades')
    data=json.loads(u.DataTableFunctionLibrary.export_data_table_to_json_string(table))
    check('seven rows',len(data)==7)
    report['rows']=data
    for row in data:
        check('name '+row['Name'],bool(row['DisplayName']))
        check('duration '+row['Name'],row['DisplayDuration']>0)
        for field in ['Icon','Sound']: check('resolve '+field+' '+row['Name'],u.load_asset(row[field]) is not None)
    registry=load(base+'AccoladeDataRegistry')
    check('registry row type',registry.get_editor_property('ItemStruct').get_name()=='LyraAccoladeDefinitionRow')
    sources=list(registry.get_editor_property('DataSources'))
    check('registry has one source',len(sources)==1)
    report['registry']={'type':str(registry.get_editor_property('RegistryType')),'source':str(sources[0].get_editor_property('SourceTable'))}
    umg=u.get_default_object(u.load_class(None,'/Script/UMGToolSet.UMGToolSet'))
    for name in ['W_AccoladeHostWidget','W_AccoladeToast']:
        bp=load('/ShooterCore/UserInterface/Notifications/Accolades/'+name)
        tree=umg.call_method('GetWidgets',args=(bp,))
        report['assets'][name]={'widgets':[x.widget.get_name() for x in tree.widgets]}
        check(name+' saved widget tree',len(tree.widgets)>= (1 if name.endswith('HostWidget') else 4))
    host=u.get_default_object(u.load_asset(paths[-2]).generated_class())
    check('host position', 'HUD.Slot.TopAccolades' in tagname(host.get_editor_property('LocationName')))
    check('host toast class',host.get_editor_property('ToastClass') is not None)
    # Preserve and inspect shared experience registration rather than rewriting it.
    for path in [base+'EAS_BasicShooterAcolades','/ShooterCore/Experiences/LAS_ShooterGame_StandardHUD','/ShooterCore/ShooterCore','/ShooterCore/Experiences/B_ShooterGame_Elimination','/ShooterCore/Experiences/B_LyraShooterGame_ControlPoints']:
        a=load(path)
        if isinstance(a,u.Blueprint): a=u.get_default_object(a.generated_class())
        details={}
        for field in ['Actions','ActionSets']:
            try:
                values=a.get_editor_property(field)
                details[field]=str(values)
                if field=='Actions':
                    for action in values:
                        for sub in ['ComponentList','Widgets','Layout','RegistriesToAdd']:
                            try: details[action.get_name()+'.'+sub]=[v.export_text() if hasattr(v,'export_text') else str(v) for v in action.get_editor_property(sub)]
                            except: pass
            except: pass
        report['assets'][path]=details
    report['complete']=True
except Exception:
    report['errors'].append(traceback.format_exc())
    u.log_error(report['errors'][-1])
finally:
    (OUT/'asset-readback.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
if report['errors']: raise RuntimeError(report['errors'][-1])
