#!/usr/bin/env python3
"""tools/export_worlds.py says when its --timeout stops an export, and fails
(from 0687: before, a stopped export was seen only later, as missing files;
a full export had passed the old 1 h default)."""
import os
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
(ROOT/'build').mkdir(exist_ok=True)
with tempfile.TemporaryDirectory() as tmp:
    tmp = Path(tmp)
    fake = tmp/'fake.sh'
    out = tmp/'out'
    def run(body):
        fake.write_text('#!/bin/sh\n' + body + '\n')
        os.chmod(fake, 0o755)
        return subprocess.run([sys.executable, str(ROOT/'tools/export_worlds.py'), str(tmp), f'x={tmp}',
                               '--binary', str(fake), '--timeout', '2', '--out', str(out)],
                              capture_output=True, text=True, timeout=60)
    slow = run('while true; do echo working; sleep 0.5; done')
    if slow.returncode != 1 or 'stopped after --timeout 2 s' not in slow.stderr:
        raise SystemExit(f'FAIL: a stopped export gave rc {slow.returncode}, stderr {slow.stderr!r}')
    done = run("echo \"target 'maniac'\"; sleep 30")
    if 'stopped after --timeout' in done.stderr:
        raise SystemExit('FAIL: an export that finished was reported as stopped')
print('PASS: export_worlds reports and fails a stopped export; one that finishes is not reported')
