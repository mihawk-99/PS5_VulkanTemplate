#!/usr/bin/env python3
"""Offline checks for the template, including intentional negative cases."""
# Copyright (C) 2026 Mihawk
# SPDX-License-Identifier: MIT
import contextlib
import io
import json
import os
from pathlib import Path
import re
import runpy
import subprocess
import sys
import tempfile
from PIL import Image, ImageOps

root = Path(__file__).resolve().parents[1]
os.chdir(root)
tools = root/'ps5/tools'
sys.path.insert(0, str(tools))
import catalogue

check = runpy.run_path(str(tools/'check-run.py'))
host = runpy.run_path(str(tools/'host-run.py'))
programs = catalogue.records(root/'ps5/programs.json')


def selection(*names):
    with contextlib.redirect_stdout(io.StringIO()) as stdout:
        check['resolve'](names)
    return stdout.getvalue().split()


def catalogue_checks(tmp):
    catalogue.generate(tmp)
    os.environ['PS5_BUILD_DIR'] = str(tmp)
    references = {file.stem for file in Path('ps5/reference').glob('*.png')}
    full = selection('full')
    assert len(set(full)) == len(full) and set(full) == references, set(full) ^ references
    assert set(full) - set(selection('all')) == {'start', 'launcher', 'themes', 'uikit'}
    assert 'uikit' not in selection('menu')
    assert selection('uikit', 'full').count('uikit') == 1
    try:
        selection('uikit.unknown')
    except SystemExit:
        pass
    else:
        raise AssertionError('accepted unknown variant')
    for path in ['examples', 'shaders']:
        (tmp/path).symlink_to(root/path)
    ui = tmp/'ps5/ui'
    ui.mkdir(parents=True)
    (tmp/'ps5/programs.json').write_text(json.dumps(programs))
    (ui/'designs').mkdir()
    (ui/'designs/fixture.cpp').touch()
    screens = catalogue.designs()
    assert not next(d for d in screens if d['id'] == 'components')['starter']
    for d in screens:
        if d['origin'] == 'template':
            for src in [catalogue.source(d), *[Path('ps5/ui')/f for f in d.get('helpers', [])]]:
                (tmp/src).parent.mkdir(exist_ok=True, parents=True)
                (tmp/src).symlink_to(root/src)
    screens.append(dict(screens[-1], id='fixture', origin='template', starter=True))
    file = ui/'designs.json'
    file.write_text(json.dumps(screens))
    catalogue.generate(tmp, tmp)
    assert 'fixture.cpp' in (tmp/'catalogue.cmake').read_text()
    assert 'make_fixture' in (tmp/'designs.inc').read_text()
    assert 'uikit.fixture' in selection('full')
    assert catalogue.designs(tmp)[-1]['starter']
    file.write_text(json.dumps(screens + screens[-1:]))
    try:
        catalogue.generate(tmp, tmp)
    except ValueError as error:
        assert 'duplicate' in str(error)
    else:
        raise AssertionError('duplicate ID accepted')
    print('PASS catalogue, fixture registration and', len(full), 'references')


def captures(tmp):
    folder = tmp/'screenshots'
    folder.mkdir()
    path = folder/'starter.ppm'
    path.write_bytes(b'stale')
    host['clear_captures'](tmp, ['starter'])
    assert not path.exists()
    log = 'test run: 1 samples, 300 frames each\nsample starter: ok, 300 frames\nends: status 0\n'
    (folder/'log.txt').write_text(log)

    def verdict(error):
        with contextlib.redirect_stdout(io.StringIO()) as result:
            assert check['check'](folder, ['starter'], host=True) == bool(error)
        assert error in result.getvalue(), result.getvalue()

    verdict('no screenshot')
    Image.new('RGB', (1920, 1080)).save(path)
    verdict('flat picture')
    frame = Image.open('ps5/reference/starter.png').convert('RGB').resize((1920, 1080))
    ImageOps.invert(frame).save(path)
    verdict('from the reference (tolerance')
    assert (folder/'starter.diff.png').exists()
    frame.save(path)
    verdict('')
    (folder/'log.txt').write_text(log.split('ends:')[0])
    verdict('Missing successful exit')
    print('PASS stale, missing, flat, changed, valid and incomplete runs')


def assets():
    entries = json.loads(Path('ps5/assets.json').read_text())['assets']
    known = {p['id'] for p in programs} | {'*', '@ui'}
    local = set()
    for a in entries:
        assert all(a[k] for k in ('licence', 'url', 'author', 'used_by', 'title')), a['path']
        assert set(a['used_by']) <= known, a['path']
        if a['from'] == 'file':
            path = Path(a['source'])
            assert path.exists(), path
            local.update(path.rglob('*') if path.is_dir() else [path])
    for program in programs:
        key = program['id']
        source = Path('examples', key, program['source']).read_text()
        for name in re.findall(r'getAssetPath\(\)\s*\+\s*"([^"]+)"', source):
            if name.startswith(('models/', 'textures/')):
                assert any((name == entry['path'] or name.startswith(entry['path'] + '/'))
                           and key in entry['used_by'] for entry in entries), f'{key}: unlisted {name}'
    for path in Path('ps5/assets').rglob('*'):
        assert path.is_dir() or path in local, f'unlisted asset {path}'
    notices = runpy.run_path(str(tools/'build-assets.py'))['markdown_notices']()
    assert notices == Path('ps5/ASSETS.md').read_text(), 'run python3 ps5/tools/build-assets.py --notices'
    print('PASS', len(entries), 'asset declarations and notices')


def shaders(tmp):
    count = 0
    for key in ['base', *[p['id'] for p in programs if p['shaders']]]:
        for path in sorted(Path('shaders/glsl', key).iterdir()):
            if path.suffix not in '.vert .frag .comp .geom .tesc .tese .mesh .task .rgen .rchit .rmiss .rahit .rint .rcall'.split():
                continue
            binary = str(path) + '.spv'
            assert Path(binary).exists(), binary
            subprocess.run(['glslangValidator', '-V', '--target-env', 'vulkan1.3', path,
                            '-o', tmp/'test.spv'], check=True)
            for shader in [binary, tmp/'test.spv']:
                subprocess.run(['spirv-val', '--target-env', 'vulkan1.3', shader], check=True)
            count += 1
    print('PASS', count, 'GLSL sources and committed SPIR-V binaries')


with tempfile.TemporaryDirectory() as folder:
    tmp = Path(folder)
    catalogue_checks(tmp)
    captures(tmp)
    assets()
    subprocess.run(['clang++', '-std=c++20', 'tests/patterns.cpp', 'ps5/src/run_config.cpp',
                    '-o', tmp/'unit'], check=True)
    subprocess.run([tmp/'unit'], check=True)
    print('PASS focus, pause, retry, setup corruption and launch isolation')
    shaders(tmp)
