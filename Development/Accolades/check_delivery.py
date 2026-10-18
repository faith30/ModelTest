from pathlib import Path
import subprocess,json,hashlib
root=Path(__file__).resolve().parents[2]
def git(*args): return subprocess.check_output(['git',*args],cwd=root,text=True).strip()
baseline=git('rev-list','--max-parents=0','HEAD')
changed=set(git('diff','--name-only',baseline).splitlines())
scope=json.loads((root/'Benchmarks/accolades/scope.json').read_text(encoding='utf-8-sig'))
protected=scope['protected_shared_files']+['Benchmarks/accolades/TASK.md','Benchmarks/accolades/scope.json','baseline-validation.json']
checks=[{'name':'protected shared/task/baseline files unchanged','passed':not(set(protected)&changed)}]
assets=[]
for entry in scope['asset_shell_plan']:
    path=root/entry['path']; data=path.read_bytes()
    checks.append({'name':'real saved package '+entry['path'],'passed':len(data)>512 and not data.startswith(b'version https://git-lfs')})
    assets.append({'path':entry['path'],'bytes':len(data),'sha256':hashlib.sha256(data).hexdigest()})
check=subprocess.run(['git','diff',baseline,'--check'],cwd=root,text=True,capture_output=True)
checks.append({'name':'git diff --check','passed':check.returncode==0,'output':check.stdout+check.stderr})
report={'kind':'static-delivery-check-not-runtime','baseline_commit':baseline,'head':git('rev-parse','HEAD'),'checks':checks,'assets':assets,'passed':all(c['passed'] for c in checks)}
(root/'Development/Accolades/Evidence/delivery-check.json').write_bytes(json.dumps(report,indent=2).encode('utf-8'))
print(json.dumps(report,indent=2))
raise SystemExit(0 if report['passed'] else 1)
