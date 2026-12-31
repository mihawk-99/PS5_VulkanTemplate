"""Revision and local-edit records for the generator, excluding title-owned files."""
# Copyright (C) 2026 Mihawk
# SPDX-License-Identifier: MIT
import hashlib
import json
import re
import subprocess
from pathlib import Path


def digest(file):
    return hashlib.sha256(file.read_bytes()).hexdigest()


def glm_revision(root, revision):
    return subprocess.check_output(["git", "-C", root, "rev-parse", revision + ":external/glm"],
                                   text=True).strip()


def record(root, target, revision, ui):
    files = {}
    for item in ('base', 'external', 'ps5', 'shaders/glsl/base', 'ps5v', 'LICENSE.md'):
        path = target/item
        for file in path.rglob('*') if path.is_dir() else [path]:
            name = file.relative_to(target).as_posix()
            if (file.is_file() and not name.startswith(('ps5/assets/', 'ps5/sce_sys/'))
                    and name not in ('ps5/programs.json', 'ps5/assets.json', 'ps5/ASSETS.md')):
                files[name] = digest(file)
    sdk = (target/'ps5/tools/setup-sdk.sh').read_text()
    kit = (target/'ps5/ui/setup-kit.sh').read_text() if ui else ''
    return dict(revision=revision, ui=ui, sdk=re.search(r'^sdk_revision=(\w+)', sdk, re.M)[1],
                kit=re.search(r'^revision=(\w+)', kit, re.M)[1] if ui else None,
                glm=glm_revision(root, revision), files=files)


def compare(folder, candidate):
    old = json.loads((folder/'foundation.lock.json').read_text())
    changes = {}
    for name in sorted(old['files'].keys() | candidate['files'].keys()):
        file = folder/name
        if not file.resolve().is_relative_to(folder.resolve()):
            raise ValueError(f'path outside title: {name}')
        have = digest(file) if file.is_file() else None
        before, after = old['files'].get(name), candidate['files'].get(name)
        if have == after:
            state = 'unchanged'
        elif have == before:
            state = 'update'
        else:
            state = 'local' if before == after else 'conflict'
        changes.setdefault(state, []).append(name)
    return dict(previous=old['revision'], candidate=candidate['revision'], files=changes)
