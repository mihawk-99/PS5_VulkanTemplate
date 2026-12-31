#!/usr/bin/env python3
"""Render the visual index from the same records as the build."""
# Copyright (C) 2026 Mihawk
# SPDX-License-Identifier: MIT
import argparse
import json
from pathlib import Path
import re
import sys

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(root/'ps5/tools'))
import catalogue

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--check', action='store_true')
args = parser.parse_args()
programs = catalogue.records(root/'ps5/programs.json')
designs = catalogue.designs()
assets = json.loads((root/'ps5/assets.json').read_text())['assets']
pin = re.search(r'^revision=(\w+)', (root/'ps5/ui/setup-kit.sh').read_text(), re.M)[1]
kit = f'https://github.com/mihawk-99/PS5_VKHomebrewUI/blob/{pin}/'
lines = ['# Visual catalogue', '',
         'These are PC references at frame 300. I keep [console measurements](ps5/README.md#the-samples) '
         'separate, including the full PS5 run and the checks after reopening.', '',
         '[PC setup](README.md#preview-on-linux) · [Create a title](README.md#make-a-homebrew) · '
         '[Patterns and data](ps5/ui/README.md#reusable-patterns) · [Vulkan programs](#programs)', '',
         f'## {len(designs)} designs', '',
         'Run ~./ps5v preview uikit.mariachii~ with any ID below after ~uikit.~. '
         'In Designs use L2/R2 to filter, Square for details and Triangle for patterns. '
         'Cross opens the selection. Hold OPTIONS to leave.', '',
         'Add the starter flag to ~python3 ps5/tools/new-title.py ../MyTitle --name "My Title" --title-id PPSA12345~ '
         'using your own unique ID. I edit the copy in ~examples/mytitle/kit/screen.cpp~. '
         'The UI module uses the [kit fonts and sound sets](ps5/ASSETS.md) and is GPL-3.0-or-later.', '']


def preview(key, title):
    path = f'ps5/reference/{key}.png'
    if not (root/path).is_file():
        sys.exit('Missing ' + path)
    return f'<a href="{path}"><img src="{path}" width="224" alt="{title}"></a>'


for category in dict.fromkeys(d['category'] for d in designs):
    lines += [f'### {category}', '', '| Host frame | Design and source | Try this | Starter |',
              '| --- | --- | --- | --- |']
    for d in designs:
        if d['category'] != category:
            continue
        key = d['id']
        source = (kit if d['origin'] == 'kit' else '') + str(catalogue.source(d))
        starter = f'~--ui {key}~' if d['starter'] else 'Gallery only'
        label = f"[{d['name']}]({source})<br>~{key}~"
        lines.append(f"| {preview('uikit.'+key, d['name'])} | {label} | {d['controls']}.<br>{d['custom']} | {starter} |")
    lines.append('')

lines += ['## Programs', '',
          'Render one with ~./ps5v test --host starter~, replacing ~starter~ with its ID. '
          'I list the main GPU features here. The linked source requests individual device features. '
          'All builds include Roboto Medium. The UI programs also use the shared ~@ui~ assets. '
          '[Asset sources and licences](ps5/ASSETS.md) · [Earlier console results for the UI](ps5/README.md#the-ui-module)', '',
          '| Host frame | Program and source | Technique and GPU features | Additional assets |',
          '| --- | --- | --- | --- |']
for p in programs:
    key = p['id']
    label = f"[{p['title']}](examples/{key}/{p['source']})<br>~{key}~"
    if p['shaders']:
        label += f'<br>[GLSL](shaders/glsl/{key})'
    files = [a['path'].split('/')[-1] for a in assets if key in a['used_by']]
    if key in ('uikit', 'uioverlay', 'uiscreen'):
        files.append('@ui')
    data = '<br>'.join(files) or 'None'
    lines.append(f"| {preview(key, p['title'])} | {label} | {p['description']}<br>**{p['features']}** | {data} |")
lines += ['', 'I regenerate this page with ~python3 tests/visual_catalogue.py~.', '']
content = '\n'.join(lines).replace('~', chr(96))
target = root/'CATALOGUE.md'
if args.check:
    if not target.is_file() or target.read_text() != content:
        sys.exit('CATALOGUE.md is stale. Run python3 tests/visual_catalogue.py')
else:
    target.write_text(content)
print(f'PASS {len(programs)} programs and {len(designs)} designs')
