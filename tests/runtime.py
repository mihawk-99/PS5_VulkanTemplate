#!/usr/bin/env python3
"""Exercise the built Linux runtime, including teardown on three failure paths."""
# Copyright (C) 2026 Mihawk
# SPDX-License-Identifier: MIT
import fcntl
import json
import os
from pathlib import Path
import re
import resource
import subprocess
from PIL import Image, ImageChops, ImageStat

root = Path(__file__).resolve().parents[1]
build = root/'build/ps5-host'
app = build/'app'
out = root/'klog/runtime'
out.mkdir(parents=True, exist_ok=True)
subprocess.run([root/'ps5v', 'preview', 'themes'], check=True)
lock = (build/'preview.lock').open('w')
fcntl.flock(lock, fcntl.LOCK_EX)


def run(label, cases, extra='', fault=None, eager=False):
    env = os.environ.copy()
    if fault:
        env['PS5_TEST_FAIL_ONCE'] = fault
    if eager:
        env['PS5_EAGER_GALLERY'] = '1'
    (app/'test-run.txt').write_text(f'frames 140\nscreenshot\nsamples {cases}\n{extra}')
    process = subprocess.run([build/'ps5-samples-host'], env=env, timeout=120,
                             text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    log = process.stdout
    (out/(label+'.log')).write_text(log)
    assert process.returncode == int(bool(fault)), label
    assert f'ends: status {process.returncode}' in log, label
    assert log.count(' frames in ') == len(cases.split()) - int(bool(fault)), label
    return log


for step in ['init', 'prepare', 'render']:
    stale = app/'screenshots/themes.ppm'
    stale.write_bytes(b'stale')
    log = run(step, 'themes starter', fault=step)
    assert 'test failure at ' + step in log and 'sample starter: ok' in log
    assert not stale.exists()
    print('PASS cleanup and recovery at', step)

run('original', 'themes')
original = Image.open(app/'screenshots/themes.ppm').copy()
run('cancel', 'themes', 'press themes 10 right\npress themes 30 circle\n')
delta = ImageChops.difference(original, Image.open(app/'screenshots/themes.ppm'))
assert max(ImageStat.Stat(delta).mean) < 1
print('PASS reopen and cancel preview')
report = {}
for eager in [True, False]:
    label = 'eager' if eager else 'visible'
    log = run(label, 'uikit uikit uikit', 'press uikit 64 r1\npress uikit 110 r1\n', eager=eager)
    samples = re.findall(r'gallery: (first page|page \d+) ([\d.]+) ms, (\d+) preview bytes', log)
    assert len(samples) == 12, (label, samples)
    report[label] = [dict(page=p, ms=float(ms), rgba_bytes=int(n)) for p, ms, n in samples]
    report[label+'_timing'] = [s for s in log.splitlines() if 'timing:' in s]
    assert len(report[label+'_timing']) == 3
assert report['visible'][0]['rgba_bytes'] < report['eager'][0]['rgba_bytes']
report['peak_child_rss_kib'] = resource.getrusage(resource.RUSAGE_CHILDREN).ru_maxrss
(out/'measurements.json').write_text(json.dumps(report, indent=2) + '\n')
print('PASS repeated open, preload and page turns', out)
