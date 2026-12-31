#!/usr/bin/env python3
"""Compile each standalone screen with the host's UI flags after a host build."""
# Copyright (C) 2026 Mihawk
# SPDX-License-Identifier: MIT
from pathlib import Path
import runpy
import shlex
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root/'ps5/tools'))
generator = runpy.run_path(str(root/'ps5/tools/new-title.py'))
build = root/'build/ps5-host'
commands = subprocess.check_output(['ninja', '-C', build, '-t', 'commands', 'title_ui'], text=True)
flags = shlex.split(next(line for line in commands.splitlines() if line.endswith('/ui/gallery.cpp')))
flags = flags[:flags.index('-MD')]
kit = root/'.deps/hui'
rev = subprocess.check_output(['git', '-C', root, 'rev-parse', 'HEAD'], text=True).strip()
choices = generator['ui_designs'](rev)
assert 'components' not in choices
with tempfile.TemporaryDirectory() as folder:
    screen = Path(folder)/'screen.cpp'
    for key, source in choices.items():
        origin = root if source.parent == generator['TEMPLATE_DESIGNS'] else kit
        pin = rev if origin == root else (kit/'.revision').read_text().split()[0]
        screen.write_text(generator['screen_source'](origin, source, pin, 'Fixture', 'fixture'))
        subprocess.run([*flags, '-fsyntax-only', screen], cwd=build, check=True)
        print('PASS standalone screen', key, flush=True)
