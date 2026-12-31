#!/usr/bin/env python3
"""Build the static catalogue from the same sources as the title."""
# SPDX-License-Identifier: GPL-3.0-or-later
import ast
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile

here = Path(__file__).resolve().parent
root = here.parent
sys.path.insert(0, str(root / 'ps5/tools'))
import catalogue

repo = 'https://github.com/mihawk-99/PS5_VulkanTemplate'
output = here / 'public/catalogue'


def palettes(kit):
    # Isolate the registry from the console-only includes and drawing functions.
    shell = (root / 'ps5/ui/shell.cpp').read_text()
    registry = shell[shell.index('namespace ps5ui'):shell.index('void masthead(')]
    registry = registry.replace('using hui::ui::text;', '')
    with tempfile.TemporaryDirectory() as workspace:
        work = Path(workspace)
        (work / 'registry.inc').write_text(registry + '\n}\n')
        subprocess.run([os.getenv('CXX', 'c++'), '-std=c++20', '-I', str(kit/'src'), '-I', workspace,
                        here/'themes.cpp', kit/'src/ui/theme.cpp', '-o', work/'themes'], check=True)
        rows = subprocess.check_output([work/'themes'], text=True)
    result = []
    for row in rows.splitlines():
        key, name, family, dark, radius, card, *values = row.split('\t')
        roles = ['page', 'surface', 'text', 'primary', 'accent', 'onPrimary', 'pageText']
        colours = dict(zip(roles, values, strict=True))
        result.append(dict(id=key, name=name, family=family, dark=dark == '1',
                           radius=float(radius), card=float(card), colours=colours))
    if not result or len({t['id'] for t in result}) != len(result):
        raise ValueError('Invalid palette registry')
    return result


def frame(key, design=False):
    name = ('uikit.' if design else '') + key
    # Prefer console captures, with a labelled host reference for new entries.
    candidates = [(root/f'docs/artwork/screens/{key}.webp', 'PS5'),
                  (root/'ps5/screenshots'/('designs' if design else '')/f'{key}.jpg', 'PS5 archive'),
                  (root/f'ps5/reference/{name}.png', 'Linux reference')]
    path, origin = next((p, tag) for p, tag in candidates if p.is_file())
    dest = name + path.suffix
    shutil.copyfile(path, output/dest)
    reference = root/f'ps5/reference/{name}.png'
    if path != reference:
        shutil.copyfile(reference, output/reference.name)
    return dict(image='catalogue/' + dest, origin=origin, reference='catalogue/' + reference.name,
                command='./ps5v preview ' + name)


def build():
    kit = Path(subprocess.check_output([root/'ps5/ui/setup-kit.sh'], text=True).strip())
    pin = (kit/'.revision').read_text().split()[0]
    themes = palettes(kit)
    if output.exists():
        shutil.rmtree(output)
    output.mkdir(parents=True)
    shutil.copyfile(here/'node_modules/@fontsource-variable/inter/LICENSE', output/'Inter-LICENSE.txt')
    shutil.copyfile(root/'ps5/licenses/GPL-3.0.txt', output/'GPL-3.0.txt')
    layouts = []
    for d in catalogue.designs():
        base = (f'https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/{pin}'
                if d['origin'] == 'kit' else repo + '/blob/main')
        layouts.append({'slot': len(layouts), **d, **frame(d['id'], True), 'source': f'{base}/{catalogue.source(d)}'})
    results = {key: dict(fps=fps, error=error) for key, fps, error in re.findall(
        r'^\| `(\w+)` \| .*? \| ([\d.]+) fps \| ([\d.]+) \|$', (root/'ps5/README.md').read_text(), re.M)}
    samples = []
    for p in catalogue.records(root/'ps5/programs.json'):
        key = p['id']
        if key in ('uikit', 'uioverlay', 'uiscreen'):
            continue
        samples.append(dict(id=key, name=p['title'], features=p['features'], custom=p['description'],
                            source=f"{repo}/blob/main/examples/{key}/{p['source']}", stats=results.get(key),
                            shaders=f'{repo}/tree/main/shaders/glsl/{key}' if p['shaders'] else '',
                            **frame(key)))
    script = ast.parse((root/'ps5/tools/new-title.py').read_text())
    reserved = next(list(ast.literal_eval(n.value)) for n in script.body if isinstance(n, ast.Assign)
                    and isinstance(n.targets[0], ast.Name) and n.targets[0].id == 'TAKEN')
    data = dict(repo=repo, themes=themes, layouts=layouts, samples=samples, reserved=reserved)
    (here/'src/data.json').write_text(json.dumps(data, indent=2, ensure_ascii=False))
    print(f'Built {len(themes)} themes, {len(layouts)} layouts and {len(samples)} samples')


if __name__ == '__main__':
    build()
