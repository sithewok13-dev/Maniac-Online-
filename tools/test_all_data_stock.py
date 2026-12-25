#!/usr/bin/env python3
"""tools/test_all_data.py without its stock build (from 0683), no game data needed.

The data suite's story differential (Story mode against stock ScummVM 2.9.1 in
build/stock-2.9.1) is no silent pass when that build is missing: not run, a
SKIP line and a SKIPPED summary, exit 0; with --require-stock a FAIL, exit 1.
With a stock build the differential runs; one that says SKIP itself counts the
same way. The tests are not run: test_all_data's main is given a fake runner.
"""
import contextlib
import io
from pathlib import Path
import subprocess
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parent))
import test_all_data  # noqa: E402


def suite(argv, stock, out=''):
    calls = []

    def run(args, **kw):
        calls.append(Path(args[1]).stem)
        return subprocess.CompletedProcess(args, 0, out, '')
    text = io.StringIO()
    with contextlib.redirect_stdout(text):
        code = test_all_data.main(['maniac-data', 'zak-data', '--only', 'test_story_differential'] + argv, run=run, stock=stock, logs=stock.parent/'logs')
    return code, text.getvalue(), calls


def main():
    with tempfile.TemporaryDirectory() as tmp:
        none, built = Path(tmp)/'none', Path(tmp)/'built'
        built.mkdir()
        (built/'scummvm').write_text('')
        # Missing: not run, said, summed up as skipped; exit 0.
        code, text, calls = suite([], none)
        assert code == 0 and not calls, (code, calls)
        assert 'SKIP test_story_differential: SKIP: story differential (no build/stock-2.9.1; run tools/test_story_differential.py maniac-data --make-stock)' in text, text
        assert '0/1 data tests passed' in text and "SKIPPED: ['test_story_differential']" in text, text
        # Missing with --require-stock: a failure.
        code, text, calls = suite(['--require-stock'], none)
        assert code == 1 and not calls and 'FAIL test_story_differential' in text and "failed: ['test_story_differential']" in text, text
        # Built: run, and its pass a pass.
        code, text, calls = suite([], built, 'PASS: story differential\n')
        assert code == 0 and calls == ['test_story_differential'] and '1/1 data tests passed' in text and 'SKIP' not in text, text
        code, text, calls = suite(['--require-stock'], built, 'PASS: story differential\n')
        assert code == 0 and '1/1 data tests passed' in text, text
        # Built, but the differential skipped itself: skipped, or with --require-stock failed.
        code, text, _ = suite([], built, 'SKIP: story differential: no stock ScummVM 2.9.1 build\n')
        assert code == 0 and 'SKIP test_story_differential' in text and 'SKIPPED' in text, text
        code, text, _ = suite(['--require-stock'], built, 'SKIP: story differential: no stock ScummVM 2.9.1 build\n')
        assert code == 1 and 'FAIL test_story_differential' in text, text
    print('PASS: the data suite without its stock build: skipped out loud, a failure with --require-stock')


if __name__ == '__main__':
    main()
