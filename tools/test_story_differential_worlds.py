#!/usr/bin/env python3
"""tools/test_story_differential.py's worlds check (from 0685), no game data needed.

Without a full export of this tree (each compared game's marker
"<game>-v<N>.svx" at the export version this build's catalog gives it) our
build would export at launch before the story, a spurious difference; so the
differential stops at once, exit 2, nothing compared. Checked here: the
versions read from a catalog (a made-up one, and this tree's engine/ when it
is there), the build's source from its Makefile, the check's cases, and the
script itself run with a made-up build: exit 2 without the markers, and past
the check with them (on to its stock build's SKIP: nothing run).
"""
from pathlib import Path
import subprocess
import sys
import tempfile

TOOLS = Path(__file__).resolve().parent
sys.path.insert(0, str(TOOLS))
import test_story_differential as d  # noqa: E402

CATALOG = '''static const int kWorldExportVersion = 25;
static inline int worldExportVersion(const char *gameid) {
	auto same = [](const char *a, const char *b) { while (*a && *a == *b) { ++a; ++b; } return *a == *b; };
	return kWorldExportVersion + (same(gameid, "maniac") ? 29 : same(gameid, "monkey") ? 20 : /* (monkey 3 from 0001, same(gameid, "zak") ? 99) */
		same(gameid, "zak") ? 17 : // (zak 9 from 0393, same(gameid, "dig") ? 98)
		0);
}
'''


def main():
	with tempfile.TemporaryDirectory() as tmp:
		tmp = Path(tmp)
		engine, build, worlds, stock = tmp/'engine', tmp/'build', tmp/'worlds', tmp/'no-stock'
		(engine/'common').mkdir(parents=True)
		(engine/'common/scummverse_world_catalog.h').write_text(CATALOG)
		build.mkdir()
		(build/'Makefile').write_text(f'# made up\nsrcdir = {engine}\nvpath %.h $(srcdir)\n')
		# The versions: base and each game's own, comments ignored; 0 own for the rest.
		v = d.export_versions(engine)
		assert v['maniac'] == 54 and v['monkey'] == 45 and v['zak'] == 42 and v['dig'] == 25 and set(v) == set(d.ORDER), v
		assert d.export_versions(tmp/'none') == {}
		assert d.build_source(build) == engine and d.build_source(tmp/'none') == d.ROOT/'engine'
		real = d.export_versions(d.ROOT/'engine')
		if (d.ROOT/'engine/common/scummverse_world_catalog.h').exists():
			assert real and all(n >= 25 for n in real.values()) and len(set(real.values())) > 1, real
		# The check's cases.
		assert 'could not be read' in d.worlds_problem(worlds, ['maniac'], {})
		assert 'no worlds folder' in d.worlds_problem(worlds, ['maniac'], v)
		worlds.mkdir()
		assert 'lacks maniac-v54.svx, zak-v42.svx (it has no markers)' in d.worlds_problem(worlds, ['maniac', 'zak'], v)
		(worlds/'maniac-v53.svx').write_bytes(b'SVX1')  # (an older export: not this tree's)
		assert 'lacks maniac-v54.svx' in d.worlds_problem(worlds, ['maniac'], v)
		(worlds/'maniac-v54.svx').write_bytes(b'SVX1')
		assert 'lacks zak-v42.svx' in d.worlds_problem(worlds, ['maniac', 'zak'], v)
		assert d.worlds_problem(worlds, ['maniac'], v) is None
		# The script itself: stopped at once, exit 2, nothing compared.
		cmd = [sys.executable, str(TOOLS/'test_story_differential.py'), str(tmp/'mm'), f'zak={tmp/"zak"}',
			   '--ours', str(build), '--stock', str(stock), '--worlds', str(worlds)]
		r = subprocess.run(cmd, capture_output=True, text=True, timeout=120)
		assert r.returncode == 2 and '--worlds <a full export of this tree> is required' in r.stdout and 'zak-v42.svx' in r.stdout, (r.returncode, r.stdout, r.stderr)
		r = subprocess.run(cmd[:-1] + [str(tmp/'nowhere')], capture_output=True, text=True, timeout=120)
		assert r.returncode == 2 and 'no worlds folder' in r.stdout, (r.returncode, r.stdout, r.stderr)
		# With every marker: past the check (to the missing stock build's SKIP, nothing run).
		(worlds/'zak-v42.svx').write_bytes(b'SVX1')
		r = subprocess.run(cmd, capture_output=True, text=True, timeout=120)
		assert r.returncode == 0 and 'ERROR' not in r.stdout and 'SKIP: story differential: no stock' in r.stdout, (r.returncode, r.stdout, r.stderr)
	print('PASS: the story differential without a full export of this tree: stopped at once, exit 2, nothing compared'
		  + (f' (this tree: {len(real)} games\' export versions read)' if real else ''))


if __name__ == '__main__':
	main()
