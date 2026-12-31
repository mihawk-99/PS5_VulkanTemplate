#!/usr/bin/env python3
"""Disposable test projects. Reuse the repository ID, never deploy them."""
# Copyright (C) 2026 Mihawk
# SPDX-License-Identifier: MIT
import argparse
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[1]
tool = [sys.executable, root/'ps5/tools/new-title.py']
parser = argparse.ArgumentParser()
parser.add_argument('--render', action='store_true')
parser.add_argument('--package', action='store_true', help='also cross-build locally without deployment')
parser.add_argument('designs', nargs='*', default=['plain', 'settings', 'mariachii'])
args = parser.parse_args()
os.environ.setdefault('PS5_VKHOMEBREWUI', str(root.parent/'PS5_VKHomebrewUI'))
os.environ.setdefault('PS5_ASSET_CACHE', str(root/'build/ps5'))
(root/'build').mkdir(exist_ok=True)
for design in args.designs:
    with tempfile.TemporaryDirectory(dir=root/'build') as temp:
        a, b = Path(temp)/'a', Path(temp)/'b'
        for dest in (a, b):
            subprocess.run([*tool, dest, '--title-id', 'PPSA99130', '--force', '--name', 'Fixture',
                            *([] if design == 'plain' else ['--ui', design])], check=True)
        def tree(path):
            return subprocess.check_output(['git', '-C', path, 'rev-parse', 'HEAD^{tree}'])
        assert tree(a) == tree(b)
        assert (a/'ps5/ui').exists() == (design != 'plain')
        assert (a/'examples/fixture/kit/screen.cpp').exists() == (design != 'plain')
        lock = json.loads((a/'foundation.lock.json').read_text())
        assert lock['ui'] == bool(lock['kit']) == (design != 'plain') and lock['sdk']
        for directory in ('reference', 'releases', 'screenshots'):
            assert not (a/'ps5'/directory).exists()
        manifest = json.loads((a/'ps5/assets.json').read_text())['assets']
        assert any('@ui' in entry['used_by'] for entry in manifest) == (design != 'plain')
        if args.render:
            cache = root/'build/ps5-host/libcxx'
            if cache.is_dir():
                (a/'build/ps5-host').mkdir(parents=True)
                (a/'build/ps5-host/libcxx').symlink_to(cache, target_is_directory=True)
            subprocess.run([a/'ps5v', 'test', '--host', 'full'], cwd=a, check=True)
            build = a/'build/ps5-host'
            assert (build/'ui.txt').exists() == (design != 'plain')
            assert (build/'app/assets/hui').exists() == (design != 'plain')
            assert ('ui_kit.dir/' in (build/'build.ninja').read_text()) == (design != 'plain')
        if args.package:
            sdk = root/'.deps/native/ps5-payload-sdk'
            if sdk.is_dir():
                (a/'.deps/native').mkdir(parents=True, exist_ok=True)
                (a/'.deps/native/ps5-payload-sdk').symlink_to(sdk, target_is_directory=True)
            env = os.environ.copy()
            env.setdefault('PS5_VULKAN_DIR', str(root.parent/'PS5_Vulkan'))
            env.setdefault('PS5_PAYLOAD_SDK_FORK', str(root.parent/'PS5_PayloadSDK'))
            subprocess.run([a/'ps5v', 'build', '--ps5'], cwd=a, env=env, check=True)
            package = a/'dist/PPSA99130'
            assert (package/'eboot.bin').stat().st_size > 0
            assert (package/'assets/hui').exists() == (design != 'plain')
            parts = json.loads((package/'licenses/components.json').read_text())
            assert not parts[0]['source']['submodules']
            assert any(p['id'] == 'ui-kit' for p in parts) == (design != 'plain')
        custom = a/'ps5/src/main.cpp'
        custom.write_text(custom.read_text() + '\n// local\n')
        changes = json.loads(subprocess.check_output([*tool, '--preview-upgrade', a]))['files']
        assert changes['local'] == ['ps5/src/main.cpp'] and custom.read_text().endswith('// local\n')
        assert not changes.get('update') and not changes.get('conflict')
        lock['files']['ps5/src/main.cpp'] = 'older'
        (a/'foundation.lock.json').write_text(json.dumps(lock))
        changes = json.loads(subprocess.check_output([*tool, '--preview-upgrade', a]))['files']
        assert changes['conflict'] == ['ps5/src/main.cpp'] and custom.read_text().endswith('// local\n')
        print('PASS', design, 'reproducible export and upgrade preview', flush=True)
