#!/usr/bin/env python3
"""Replay the gallery's named states, retaining the actual frames and checking return paths."""
# Copyright (C) 2026 Mihawk
# SPDX-License-Identifier: MIT
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
from PIL import Image, ImageChops, ImageStat

root = Path(__file__).resolve().parents[1]
out = root/'klog/patterns'
out.mkdir(exist_ok=True, parents=True)
states = json.loads((root/'ps5/ui/states.json').read_text())
for name in sys.argv[1:] or states:
    cmd = [root/'ps5v', 'preview', 'uikit', '--state', name]
    result = subprocess.run(cmd, text=True, stdout=subprocess.PIPE, env=dict(os.environ, FRAMES='150'))
    print(name, result.stdout.splitlines()[0], flush=True)
    if result.returncode:
        sys.exit(result.stdout)
    folder = Path(result.stdout.split('pictures: ')[-1].strip()).parent
    shutil.copyfile(folder/'uikit.png', out/(name+'.png'))

if not sys.argv[1:]:
    def diff(a, b):
        delta = ImageChops.difference(Image.open(out/(a+'.png')), Image.open(out/(b+'.png')))
        return sum(ImageStat.Stat(delta).mean)/3
    assert diff('setup', 'resume') < 1
    for pair in [('shelf','grid'), ('photo','return'), ('empty','loading'), ('shelf','return'),
                 ('contrast','large'), ('details','filter'), ('button','busy'), ('queue','retry')]:
        assert diff(*pair) > 0.1, pair
    print('PASS', len(states), 'transitions and state comparisons')
