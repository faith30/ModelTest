import hashlib, json, re, shutil, subprocess
from pathlib import Path

base = Path('C:/Users/huaqijiang/.codex/worktrees')
staging = Path('D:/ModelTest/Saved/BenchmarkPreparation')
reference = subprocess.check_output(['git', '-C', 'D:/ModelTest', 'rev-parse', 'HEAD'], text=True).strip()
for feature in ('interaction', 'accolades', 'context-effects'):
    root = base / ('benchmark-' + feature) / 'ModelTest'
    folder = root / 'Benchmarks' / feature
    scope_path = folder / 'scope.json'
    scope = json.loads(scope_path.read_text(encoding='utf-8-sig'))
    readback = json.loads((root / 'Saved/BenchmarkPreparation/readback.json').read_text(encoding='utf-8'))
    assert readback['passed'] and not readback['errors']
    build = (root / 'Saved/BenchmarkPreparation/project-modules-build.log').read_text(encoding='utf-8', errors='replace')
    assert 'Result: Succeeded' in build
    source_files = scope.get('source_files', scope.get('source_stripped', scope.get('source_stubs')))
    expected_assets = scope.get('blueprint_shell_assets', [])
    if feature == 'interaction':
        expected_assets = set(expected_assets) | {x['asset'] for x in scope['configuration_shells']}
    else:
        expected_assets = {x['package'] for x in scope['asset_shell_plan']}
    def disk_path(package):
        parts = package.strip('/').split('/')
        prefix = 'Content' if parts[0] == 'Game' else 'Plugins/GameFeatures/' + parts[0] + '/Content'
        return prefix + '/' + '/'.join(parts[1:]) + '.uasset'
    asset_files = sorted(disk_path(p) for p in expected_assets)
    changed = set(subprocess.check_output(['git', '-C', str(root), 'diff', '--name-only', reference], text=True).splitlines())
    expected = set(source_files + asset_files)
    if feature == 'context-effects':
        expected.add('Config/DefaultGame.ini')
    # Before this script, only authorized code/config/asset edits should exist.
    assert changed - {'README.md'} == expected, (feature, changed ^ expected)
    scope['asset_preparation_status'] = 'completed_and_independently_read_back'
    scope['baseline_validation'] = 'baseline-validation.json'
    if feature == 'interaction':
        scope['asset_strategy'] = '指定图行为与配置已由 UE 原生 API 清除并独立回读；保留资产路径、继承、接口、组件外观及 Widget Designer 布局。'
        scope['validation_boundary'] = '项目模块构建、蓝图编译及独立资产回读通过；完整Target受共享引擎DLL占用阻挡；未做PIE、多人或打包。详见 baseline-validation.json。'
    elif feature == 'accolades':
        scope['asset_shell_plan'][-1]['action'] = 'recreate_empty_widget_blueprint_same_parent_and_path'
        scope['asset_shell_plan'][-1]['intent'] = '通过 UE 原生删除/创建工厂重建为同路径、同 UserWidget 父类的空 Widget Blueprint；专属图、布局、动画与变量已移除，独立回读通过。'
        scope['toast_reference_check'] = '清图后 UE Asset Registry 对 Toast 的包引用查询为空；仅重建本题 Toast 包，其他资源保留兼容接口。'
    else:
        scope['preparation_validation_boundary'] = 'Project module build and independent native asset reload/Blueprint compile passed. Full target build hit an externally locked engine DLL. No PIE, multiplayer or packaging result is asserted.'
    scope_path.write_text(json.dumps(scope, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    task_path = folder / 'TASK.md'
    task = task_path.read_text(encoding='utf-8-sig').replace('相关蓝图和配置会在基线准备阶段清空指定行为', '相关蓝图行为和指定配置已清空')
    if '基线核验记录' not in task:
        task += '\n基线核验记录：[baseline-validation.json](baseline-validation.json)。该记录仅证明测试起点的准备状态，不计入候选实现的功能得分。\n'
    task_path.write_text(task, encoding='utf-8')
    build_actions = re.search(r'to run (\d+) action', build)
    record = {
        'schema_version': 1,
        'feature': feature,
        'state': 'stripped_starter',
        'engine': '5.8.3',
        'source_reference_commit': reference,
        'source_files_stripped': len(source_files),
        'assets_stripped': len(asset_files),
        'preparation': 'UE native graph editing, data editing, Blueprint compilation and package saves; Toast recreated as an empty same-parent package through the native factory.',
        'project_modules_build': {'result': 'passed', 'exit_code': 0, 'target': 'LyraEditor Win64 Development', 'modules': ['LyraGame', 'LyraEditor', 'ShooterCoreRuntime'], 'final_pass_actions': int(build_actions.group(1)) if build_actions else None, 'log_sha256': hashlib.sha256(build.encode('utf-8')).hexdigest()},
        'full_target_build': {'result': 'not_run' if feature == 'accolades' else 'blocked_by_existing_engine_dll_lock', 'note': 'Shared UnrealEditor-NetCore.dll was in use by the existing editor/debugger during the full builds. User processes were left running; affected project modules compiled and linked successfully.'},
        'asset_readback': {'result': 'passed', 'separate_process': True, 'uses_rebuilt_branch_project_modules': True, 'assertions_passed': len(readback['checks']), 'shell_blueprints_compiled': len(readback['blueprints']), 'errors': readback['errors']},
        'gameplay_validation': {'PIE': 'not_run', 'multiplayer': 'not_run', 'packaging': 'not_run'},
        'files': [{'path': p, 'bytes': (root / p).stat().st_size, 'sha256': hashlib.sha256((root / p).read_bytes()).hexdigest()} for p in asset_files],
    }
    if feature != 'accolades':
        record['preparation'] = 'UE native graph editing, data editing, Blueprint compilation and package saves. Compatible package paths and reflected interfaces retained.'
    else:
        reset = json.loads((root / 'Saved/BenchmarkPreparation/toast-reset.json').read_text(encoding='utf-8'))
        assert not reset['errors'] and reset['compile_succeeded'] and reset['save_succeeded'] and reset['widget_count'] == 0
        lines = (root / 'Saved/readback-console.log').read_text(encoding='utf-8', errors='replace').splitlines()
        for prop in ('Animations', 'Bindings'):
            matches = [i for i, line in enumerate(lines) if 'W_AccoladeToast.' + prop + ' =' in line]
            assert len(matches) == 1
            assert not re.search(r'\]\s+\d+:', lines[matches[0] + 1]), prop
        record['asset_readback']['empty_toast_animations_and_bindings_confirmed_in_native_GETALL'] = True
    (folder / 'baseline-validation.json').write_text(json.dumps(record, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    (folder / 'baseline-readback.json').write_text(json.dumps(readback, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')
    shutil.copy2(staging / 'verify_assets.py', root / 'Benchmarks/tools/verify_assets.py')
    readme_path = root / 'README.md'
    readme = readme_path.read_text(encoding='utf-8-sig')
    marker = '> **模型测试基线**'
    if marker not in readme:
        readme = readme.replace('# ModelTest\n', '# ModelTest\n\n' + marker + '：本分支有意剥离了一个功能。请先阅读 [统一说明](Benchmarks/README.md) 和 [本题需求](Benchmarks/' + feature + '/TASK.md)。下方原工程构建记录属于完整参考版本；本分支验证见 [基线记录](Benchmarks/' + feature + '/baseline-validation.json)。\n', 1)
    readme_path.write_text(readme, encoding='utf-8')
    print(feature, len(source_files), len(asset_files), 'verified')
