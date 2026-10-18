import unreal as u,json
from pathlib import Path
root=Path(u.Paths.project_dir())
results=list(u.LyraContextEffectsAuthoringLibrary.run_native_tests())
(root/'Benchmarks/context-effects/evidence/native-tests.json').write_text(json.dumps(results,indent=2),encoding='utf8')
for result in results:u.log(result)
assert sum(': PASS ' in x for x in results)==2,results
exec(compile((root/'Benchmarks/context-effects/scripts/readback.py').read_text(encoding='utf-8-sig'),str(root/'Benchmarks/context-effects/scripts/readback.py'),'exec'))
