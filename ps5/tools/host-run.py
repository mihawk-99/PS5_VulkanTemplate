#!/usr/bin/env python3
"""Stage this build's assets and run deterministic PC captures under the host lock."""
# Copyright (C) 2026 Mihawk
# SPDX-License-Identifier: MIT
import argparse
import datetime
import hashlib
import os
import runpy
import subprocess
import sys
from pathlib import Path

TOOLS = Path(__file__).resolve().parent
ROOT = TOOLS.parents[1]


def stage(build, app):
    fingerprint = hashlib.sha256()
    sources = [build/'catalogue.json', ROOT/'ps5/assets.json', TOOLS/'build-assets.py',
               TOOLS/'generate_assets.py', ROOT/'.deps/hui/.revision', build/'ui.txt']
    sources.extend(sorted((ROOT/'ps5/assets').rglob('*')))
    for file in sources:
        if file.is_file():
            fingerprint.update(str(file).encode() + b'\0')
            fingerprint.update(hashlib.sha256(file.read_bytes()).digest())
    stamp = app/'assets/.inputs'
    if stamp.exists() and stamp.read_text() == fingerprint.hexdigest():
        return
    subprocess.run([sys.executable, TOOLS/'build-assets.py', '--install', app], check=True)
    stamp.write_text(fingerprint.hexdigest())


def clear_captures(app, names):
    for name in names:
        (app/'screenshots'/(name+'.ppm')).unlink(missing_ok=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--save', action='store_true')
    parser.add_argument('--press', action='append', default=[], metavar='FRAME:ACTION')
    parser.add_argument('samples', nargs='*', default=['all'])
    args = parser.parse_args()
    frames = int(os.getenv('FRAMES', '300'))
    if frames < 1 or (args.save and (frames != 300 or args.press)):
        parser.error("use positive frames and only save unscripted frame 300")
    checker = TOOLS/'check-run.py'
    names = subprocess.check_output([sys.executable, checker, '--resolve', *args.samples], text=True).split()
    build = Path(os.environ['PS5_BUILD_DIR'])
    app = build/'app'
    script = [f'frames {frames}', 'screenshot', 'samples ' + ' '.join(names)]
    for command in args.press:
        frame, _, action = command.partition(':')
        if (len(names) != 1 or not frame.isdigit() or int(frame) >= frames
                or action not in 'up down left right circle cross triangle square options l1 l2 r1 r2'.split()):
            parser.error(f'invalid scripted press {command}')
        script.append(f'press {names[0]} {frame} {action}')
    stage(build, app)
    out = ROOT/'klog'/datetime.datetime.now().strftime('host-%Y%m%d-%H%M%S-%f')
    out.mkdir(parents=True)
    clear_captures(app, names)
    plan = '\n'.join(script) + '\n'
    (out/'inputs.txt').write_text(plan)
    (app/'test-run.txt').write_text(plan)
    with (out/'log.txt').open('w') as log:
        run = subprocess.run([build/'ps5-samples-host'], stdout=log, stderr=subprocess.STDOUT)
    for name in names:
        path = app/'screenshots'/(name+'.ppm')
        if path.is_file():
            path.replace(out/path.name)
    status = runpy.run_path(str(checker))['check'](out, names, host=True, save=args.save and not run.returncode,
                                                   scripted=bool(args.press))
    if run.returncode:
        print((out/'log.txt').read_text(errors='replace')[-1200:], file=sys.stderr)
    return int(bool(status or run.returncode))


if __name__ == '__main__':
    sys.exit(main())
