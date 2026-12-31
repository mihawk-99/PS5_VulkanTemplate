#!/usr/bin/env python3
"""Disposable host fixtures only. Reuse the repository ID, never deploy them."""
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
        assert not (a/'ps5/reference').exists()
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
