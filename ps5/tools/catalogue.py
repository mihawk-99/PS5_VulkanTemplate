#!/usr/bin/env python3
"""Validate and project the program and optional design catalogues into build inputs."""
# Copyright (C) 2026 Mihawk
# SPDX-License-Identifier: MIT
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]


RESERVED = {'all', 'menu', 'full', 'start', 'themes', 'launcher', 'base'}


def records(path):
    rows = json.loads(path.read_text())
    seen = set()
    for row in rows:
        key = row['id']
        if not re.fullmatch('[a-z][a-z0-9_]*', key) or key in seen:
            raise ValueError(f'{path}: invalid or duplicate ID {key!r}')
        seen.add(key)
    return rows


def designs(root=ROOT):
    path = root / 'ps5/ui/designs.json'
    return records(path) if path.exists() else []


def source(d):
    return Path('ps5/ui/designs' if d['origin'] == 'template' else 'src/concepts') / (d['id'] + '.cpp')


def write(path, data):
    if not path.exists() or path.read_text() != data:
        path.write_text(data)


def generate(out, root=ROOT):
    programs = records(root / 'ps5/programs.json')
    if not programs:
        raise ValueError('at least one program is required')
    screens = designs(root)
    q = json.dumps
    declarations, entries, variants, cmake = [], [], [], []
    for p in programs:
        key = p['id']
        if key in RESERVED:
            raise ValueError(f'{key}: reserved program ID')
        if not isinstance(p['menu'], bool) or not isinstance(p['shaders'], bool) or not p['features']:
            raise ValueError(f'{key}: invalid menu, shaders or features')
        src = root / 'examples' / key / p['source']
        if not src.is_file() or src.parent != root / 'examples' / key or not re.fullmatch(r'\w+\.cpp', src.name):
            raise ValueError(f'invalid source {src}')
        factory = p.get('factory')
        if factory:
            if not re.fullmatch(r'[A-Za-z_]\w*', factory):
                raise ValueError(factory)
            declarations.append(f'VulkanExampleBase *{factory}();')
        else:
            declarations.append(f'namespace sample_{key} {{ VulkanExampleBase *createExample(); }}')
            factory = f'sample_{key}::createExample'
        entries.append('{' + ', '.join([q(key), q(p['title']), q(p['description']), q(p['menu']), factory]) + '}')
        cmake.append(f'set(source_{key} "{src.as_posix()}")')
        if p.get('factory'):
            cmake.append(f'set(native_{key} ON)')
        if p['shaders']:
            if not list((root / 'shaders/glsl' / key).glob('*.spv')):
                raise ValueError(f'{key}: missing SPIR-V')
            cmake.append(f'list(APPEND shader_dirs {key})')
        p['variants'] = [d['id'] for d in screens] if key == 'uikit' and not p.get('factory') else p.get('variants', [])
        if len(set(p['variants'])) != len(p['variants']) or any(
                not re.fullmatch('[a-z][a-z0-9_]*', v) for v in p['variants']):
            raise ValueError(f'{key}: invalid variants')
        if p['variants']:
            variants.append('{' + q(key) + ', ' + q(' '.join(p['variants'])) + '}')
    write(out/'programs.inc', '\n'.join(declarations) + '\nconst Ps5Sample ps5Samples[] = {\n' +
          ',\n'.join(entries) + '\n};\nconst Ps5Variants ps5Variants[] = {\n' +
          ',\n'.join(variants + ['{nullptr, nullptr}']) + '\n};\n')
    ids = [p['id'] for p in programs]
    cmake.append('set(PS5_SAMPLES ' + ' '.join(ids) + ')')
    menus = ['launcher'] if len(ids) > 1 else []
    if any(p['id'] == 'uikit' and not p.get('factory') for p in programs) and len(ids) > 1 and screens:
        menus.extend(['start', 'themes'])
    write(out/'catalogue.json', json.dumps(dict(programs=programs, menus=menus), indent=2))
    if screens:
        factories, meta, declarations = [], [], []
        for d in screens:
            key = d['id']
            if d['origin'] == 'template':
                for path in [str(source(d).relative_to('ps5/ui')), *d.get('helpers', [])]:
                    if not re.fullmatch(r'designs/[\w/]+\.cpp', path) or not (root/'ps5/ui'/path).is_file():
                        raise ValueError(f'{key}: missing source {path}')
                    cmake.append(f'list(APPEND design_sources "${{ROOT}}/ps5/ui/{path}")')
                declarations.append(f'std::unique_ptr<app::Concept> make_{key}(app::Context &);')
            elif d['origin'] != 'kit':
                raise ValueError(key)
            factories.append(f'concepts::make_{key}')
            meta.append('{' + ', '.join(map(q, [key, d['category'], str(source(d)), d['custom'], d['starter'], d['origin']=='template'])) + '}')
        write(out/'designs.inc', 'namespace hui::concepts {\n' + '\n'.join(declarations) +
              '\n}\nnamespace hui::app {\nstd::span<const ConceptFactory> concept_registry() {\n'
              'static constexpr ConceptFactory entries[] = {' + ',\n'.join(factories) +
              '};\nreturn entries;\n}\n}\nnamespace ps5ui {\nconstexpr DesignInfo designInfo[] = {\n' +
              ',\n'.join(meta) + '\n};\n}\n')
    write(out/'catalogue.cmake', '\n'.join(cmake) + '\n')


if __name__ == '__main__':
    generate(Path(sys.argv[1]))
