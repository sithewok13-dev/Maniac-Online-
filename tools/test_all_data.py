#!/usr/bin/env python3
"""Run every test that needs privately supplied original data, in order.

Usage: python3 tools/test_all_data.py game-data/mm-dos game-data/zak-dos
Original-interpreter reference tests run first because several sandbox tests
compare against their private outputs. Probes run one at a time (they share the
build tree). test_temple_legacy is excluded: it needs a patch-0037 engine and
build. Logs go to build/data-tests/. Native probes are not iPhone acceptance.
STOCK compares Story mode with stock ScummVM 2.9.1 in build/stock-2.9.1 (made
once, a few minutes, by tools/test_story_differential.py game-data/mm-dos
--make-stock). Without that build it is SKIPPED, loudly: a SKIP line, and the
summary says so (from 0683; before, a missing stock build was a silent pass).
--require-stock makes a missing stock build (or the differential skipping for
any reason) a failure. BOTH take the mansion's folder and Zak's.
"""
import argparse
from pathlib import Path
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parents[1]
# (Story mode against stock ScummVM 2.9.1; skipped, loudly, without that build.)
STOCK = ['test_story_differential']
# (The mansion's data and Zak's: Zak played to its ending in both modes.)
BOTH = ['test_playthrough_zak']
REFERENCE = ['test_mars_reference', 'test_temple_reference', 'test_source_reference',
             'test_perspective_reference']
SANDBOX = ['test_exploration', 'test_safety', 'test_roaming', 'test_ai_encounters', 'test_worlds',
           'test_airport', 'test_bus', 'test_flights', 'test_flight_join', 'test_companions',
           'test_companion_presence', 'test_seating', 'test_zak_paths', 'test_zak_cast',
           'test_portraits', 'test_walkboxes', 'test_perspective', 'test_chamber', 'test_temple',
           'test_mars', 'test_maze', 'test_san_francisco', 'test_dig_bridges', 'test_dig_tram', 'test_van', 'test_mars_air', 'test_appearance', 'test_camera_engine', 'test_expansion', 'test_net_engine', 'test_tram', 'test_world_visit', 'test_tour_engine', 'test_lights_doors', 'test_pool_valve', 'test_mansion_links', 'test_mansion_locks', 'test_cast', 'test_wander_engine', 'test_damaged_engine', 'test_sandbox_engine', 'test_story_engine', 'test_playthrough_engine']


def stock_skip_line(maniac):
    return (f'SKIP: story differential (no build/stock-2.9.1; run tools/test_story_differential.py {maniac} --make-stock)')


def main(argv=None, run=subprocess.run, stock=None, logs=None):
    """(From 0683 `run`, `stock` (the stock build's folder) and `logs` are given by tools/test_all_data_stock.py.)"""
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('maniac', type=Path)
    p.add_argument('zak', type=Path)
    p.add_argument('--only', nargs='*', help='run only these test names')
    p.add_argument('--require-stock', action='store_true', help='fail, not skip, when build/stock-2.9.1 is missing '
                   '(or the story differential skips for any other reason)')
    a = p.parse_args(argv)
    stock = ROOT/'build/stock-2.9.1' if stock is None else stock
    logs = ROOT/'build/data-tests' if logs is None else logs
    logs.mkdir(parents=True, exist_ok=True)
    plan = [(t, a.zak) for t in REFERENCE] + [(t, a.maniac) for t in SANDBOX + STOCK]
    plan += [(t, None) for t in BOTH]
    plan.append(('test_scene_authenticity', None))
    results = []
    for name, data in plan:
        if a.only and name not in a.only:
            continue
        # (From 0683 the story differential without its stock build: not run,
        # a SKIP said out loud, a failure with --require-stock.)
        if name in STOCK and not (stock/'scummvm').exists():
            status = 'FAIL' if a.require_stock else 'SKIP'
            (logs/f'{name}.log').write_text(stock_skip_line(a.maniac) + '\n')
            results.append((name, status))
            print(f'{status} {name}: ' + stock_skip_line(a.maniac) + (' (--require-stock)' if a.require_stock else ''), flush=True)
            continue
        args = [sys.executable, str(ROOT/'tools'/f'{name}.py')]
        args += [str(a.maniac.resolve()), str(a.zak.resolve())] if data is None else [str(data.resolve())]
        start = time.time()
        result = run(args, cwd=ROOT, capture_output=True, text=True)
        (logs/f'{name}.log').write_text(result.stdout + result.stderr)
        status = 'PASS' if result.returncode == 0 else 'FAIL'
        # (A differential that says it skipped, whatever the reason, is no pass.)
        if status == 'PASS' and name in STOCK and any(l.startswith('SKIP:') for l in result.stdout.splitlines()):
            status = 'FAIL' if a.require_stock else 'SKIP'
        results.append((name, status))
        print(f'{status} {name} ({time.time()-start:.0f}s)', flush=True)
    failed = [n for n, s in results if s == 'FAIL']
    skipped = [n for n, s in results if s == 'SKIP']
    passed = len(results) - len(failed) - len(skipped)
    print(f'{passed}/{len(results)} data tests passed' + (f'; failed: {failed}' if failed else '') +
          (f'; SKIPPED: {skipped} (Story mode against stock ScummVM 2.9.1 NOT checked; see the SKIP line above)' if skipped else ''))
    return 1 if failed else 0


if __name__ == '__main__':
    raise SystemExit(main())
