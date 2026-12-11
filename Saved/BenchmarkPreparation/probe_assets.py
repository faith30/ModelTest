import unreal, json, traceback
from pathlib import Path

paths = [
 '/ShooterCore/Accolades/B_AccoladeRelay',
 '/ShooterCore/UserInterface/Notifications/Accolades/W_AccoladeHostWidget',
 '/Game/Effects/Blueprints/B_FootStep',
 '/ShooterExplorer/Input/Abilities/GA_Interact',
]
report = {'project': unreal.Paths.project_dir(), 'assets': [], 'errors': []}
for path in paths:
 try:
  obj = unreal.load_asset(path)
  if not obj: raise RuntimeError('Missing ' + path)
  entry = {'path': path, 'class': obj.get_class().get_name(), 'graphs': []}
  if isinstance(obj, unreal.Blueprint):
   for graph in unreal.BlueprintEditorLibrary.list_graphs(obj):
    editor = unreal.BlueprintGraphEditor.get_graph_editor(graph)
    nodes = editor.list_all_nodes()
    entry['graphs'].append({'name': graph.get_name(), 'nodes': len(nodes), 'classes': sorted(set(n.get_class().get_name() for n in nodes))})
  report['assets'].append(entry)
 except Exception:
  report['errors'].append(traceback.format_exc())
out = Path(unreal.Paths.project_saved_dir()) / 'BenchmarkPreparation' / 'probe.json'
out.parent.mkdir(parents=True, exist_ok=True)
out.write_text(json.dumps(report, indent=2), encoding='utf-8')
print('BENCHMARK_PROBE ' + str(out))
