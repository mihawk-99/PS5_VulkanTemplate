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
import runpy

root = Path(__file__).resolve().parents[1]
out = root/'klog/patterns'
out.mkdir(exist_ok=True, parents=True)
states = json.loads((root/'ps5/ui/states.json').read_text())
reference = root/'ps5/screenshots/patterns'
limit = runpy.run_path(str(root/'ps5/tools/check-run.py'))['REFERENCE_TOLERANCE']
assert set(states) == {file.stem for file in reference.glob('*.png')}

for name in sys.argv[1:] or states:
    cmd = [root/'ps5v', 'preview', 'uikit', '--state', name]
    result = subprocess.run(cmd, text=True, stdout=subprocess.PIPE, env=dict(os.environ, FRAMES='150'))
    if result.returncode:
        sys.exit(result.stdout)
    folder = Path(result.stdout.split('pictures: ')[-1].strip()).parent
    shutil.copyfile(folder/'uikit.png', out/(name+'.png'))
    expected = Image.open(reference/(name+'.png')).convert('RGB')
    actual = Image.open(out/(name+'.png')).convert('RGB').resize(expected.size, Image.Resampling.LANCZOS)
    delta = ImageChops.difference(expected, actual)
    distance = sum(ImageStat.Stat(delta).mean) / 3
    if distance > limit:
        delta.save(out/(name+'.diff.png'))
        sys.exit(f'FAIL {name} differs by {distance:.2f} from {reference}/{name}.png')
    print(f'PASS {name} difference {distance:.2f}', flush=True)

if not sys.argv[1:]:
    def diff(a, b):
        delta = ImageChops.difference(Image.open(out/(a+'.png')), Image.open(out/(b+'.png')))
        return sum(ImageStat.Stat(delta).mean)/3
    assert diff('setup', 'resume') < 1
    # Heading/background contrast, in both light and dark previews.
    def luminance(pixel):
        channels = [v / 255 for v in pixel]
        return sum(w * (x / 12.92 if x <= 0.04045 else ((x + 0.055) / 1.055) ** 2.4)
                   for w, x in zip((0.2126, 0.7152, 0.0722), channels))
    for key in ('contrast', 'palette', 'shelf', 'large'):
        pixels = Image.open(out/(key+'.png')).convert('RGB').crop((90, 100, 620, 200))
        values = [luminance(color) for n, color in pixels.getcolors(100000) if n > 50]
        ratio = (max(values) + 0.05) / (min(values) + 0.05)
        assert ratio >= 4.5, (key, ratio)
        print(f'PASS {key} heading contrast {ratio:.1f} to 1')
    for pair in [('shelf','grid'), ('photo','return'), ('empty','loading'), ('shelf','return'),
                 ('contrast','large'), ('details','filter'), ('button','busy'), ('queue','retry')]:
        assert diff(*pair) > 0.1, pair
    print('PASS', len(states), 'transitions and state comparisons')
