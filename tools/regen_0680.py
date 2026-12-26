#!/usr/bin/env python3
"""Regenerate Patch 0680's header half on any engine tree (from 0681).

Patch 0680 made every helper of the world catalog, door-map and story
headers `static inline` (each translation unit's helpers with its own copy of
the `static const` tables) and added three index helpers that find a row by
its fields, never by its address. A stack whose patches come before 0680 can
run this on its engine/ and then apply 0680's site fixes (sandbox.cpp, the
export and play .inc files) with `git apply -3`.

  python3 tools/regen_0680.py [ENGINE_DIR]          rewrite, then report
  python3 tools/regen_0680.py --check [ENGINE_DIR]  rewrite nothing; exit 1 if
                                                    a plain inline helper is left

It then reports every place that subtracts a table's address (`x - kWorldTable`, `x - map->links`) or
compares a row's address (`&table[i] == p`), in the units that include the
catalog (engines/scummverse, scumm.cpp and its scummverse .inc files,
base/main.cpp, the iOS scummverse files). Since 0680 those are only correct
when the row and the table come from the same translation unit. Each hit is
printed as file:line for a person to read; known same-unit hits are marked
`(known)`. Exit status: 0 done, 1 a plain inline helper left (--check), 2 the
headers were not found.
"""
import re
import sys
from pathlib import Path

HEADERS = ["common/scummverse_world_catalog.h", "common/scummverse_story.h",
           "common/scummverse_world_maps.h", "common/scummverse_world_maps.inc"]
PLAIN = re.compile(r"^(template<[^>]*>\s+)?inline\b", re.M)

CLOCK_INDEX = """// From 0680 a clock row's index in kWorldValueClocks, found by its fields
// (the first row equal to it, the row worldValueClockIn and
// worldValueClockAfter return), never by its address: a row's address from
// one translation unit's copy of the table is not in another's; -1 if none.
static inline int worldValueClockIndex(const WorldValueClock *c) {
	if (c) for (int k = 0; k < (int)(sizeof(kWorldValueClocks) / sizeof(kWorldValueClocks[0])); ++k) {
		const WorldValueClock &r = kWorldValueClocks[k];
		if (r.game == c->game && r.room == c->room && r.var == c->var && r.script == c->script && r.ticks == c->ticks && r.object == c->object && r.with == c->with && r.also == c->also) return k;
	}
	return -1;
}
"""
GAME_LINK_INDEX = """// From 0680 a game's index in kWorldGames, by its gameid, never by its
// row's address (see worldValueClockIndex); -1 if none.
static inline int worldGameIndex(const WorldGame *g) {
	if (g) for (int k = 0; k < worldGameCount(); ++k) if (sameId(kWorldGames[k].gameid, g->gameid)) return k;
	return -1;
}
// From 0680 a door's index in its map's links, by its fields (the first
// link equal to it, the one worldLinkFrom and worldLinkTo return), never by
// its address; -1 if the map has no such link. Always in range otherwise.
static inline int worldLinkIndex(const WorldMap *map, const WorldLink *link) {
	if (map && link) for (int i = 0; i < map->linkCount; ++i) {
		const WorldLink &l = map->links[i];
		if (l.room == link->room && l.object == link->object && l.target == link->target && l.arrival == link->arrival && l.switched == link->switched) return i;
	}
	return -1;
}
"""
# Same-unit address math 0680 left as it is (function names, so the list
# survives line moves): each row and its table are read in one unit.
KNOWN = ["kWorldClimbs", "kWorldCaptures", "kWorldWaitedOns", "kWorldRides", "kWorldMarkeds",
	"scummverseWorldRoomFor((int)(game - kWorldGames)", "&tries[0]", "&decks[0]", "&records[0]", "_supportsEGADithering"]


def static_inline(text):
	return PLAIN.sub(lambda m: (m.group(1) or "") + "static inline", text)


def function_end(text, start):
	"""Index just past the body of the function whose header starts at start."""
	i = text.index("{", start)
	depth = 0
	for j in range(i, len(text)):
		if text[j] == "{":
			depth += 1
		elif text[j] == "}":
			depth -= 1
			if depth == 0:
				return text.index("\n", j) + 1
	raise ValueError("unbalanced braces")


def add_helpers(catalog):
	added = []
	if "worldValueClockIndex(" not in catalog:
		m = re.search(r"^static inline const WorldValueClock \*worldValueClockAfter\(", catalog, re.M)
		if m:
			end = function_end(catalog, m.start())
			catalog = catalog[:end] + CLOCK_INDEX + catalog[end:]
			added.append("worldValueClockIndex")
		else:
			print("note: no worldValueClockAfter (before 0332's clocks?): worldValueClockIndex not added")
	if "worldGameIndex(" not in catalog:
		m = re.search(r"^static inline const WorldGame \*worldGame\(const char \*gameid\)", catalog, re.M)
		if not m or "worldLinkFrom(" not in catalog:
			print("note: no worldGame or no door maps: worldGameIndex and worldLinkIndex not added")
		else:
			end = function_end(catalog, m.start())
			catalog = catalog[:end] + GAME_LINK_INDEX + catalog[end:]
			added += ["worldGameIndex", "worldLinkIndex"]
	return catalog, added


def tables(engine):
	"""The names of the catalog's tables (arrays), so subtracted integers are not reported."""
	names = set()
	for h in HEADERS:
		p = engine / h
		if p.exists():
			names.update(re.findall(r"^static const [\w:<> ]+?\*?\s*(kWorld\w+)\s*\[", p.read_text(encoding="utf-8", errors="replace"), re.M))
	return names


def report(engine):
	arrays = tables(engine)
	subtract = re.compile(r"[\w\)\]]\s*-\s*(kWorld\w+|\w+(?:->|\.)links)\b(?!\s*\[)")
	address = re.compile(r"(?<![&\w])&(?!&)\s*[\w:]+(?:\([^()]*\))?(?:->|\.)?\w*\s*\[[^\]]*\]\s*[!=]=|[!=]=\s*&(?!&)\s*[\w:]+(?:\([^()]*\))?(?:->|\.)?\w*\s*\[")
	hits = 0
	# The units that include the catalog, and what they include.
	paths = sorted(set(list((engine / "engines/scummverse").glob("*")) + list((engine / "engines/scumm").glob("scummverse_*")) +
		[engine / "engines/scumm/scumm.cpp", engine / "base/main.cpp"] + list((engine / "backends/platform/ios7").glob("*scummverse*")) +
		[engine / "backends/platform/ios7/ios7_video.mm"]))
	for path in paths:
		if True:
			if path.suffix not in (".cpp", ".inc", ".h", ".mm") or not path.is_file():
				continue
			try:
				lines = path.read_text(encoding="utf-8", errors="replace").split("\n")
			except OSError:
				continue
			for n, line in enumerate(lines, 1):
				if line.lstrip().startswith("//"):
					continue
				found = [m.group(1) for m in subtract.finditer(line) if m.group(1) in arrays or m.group(1).endswith("links")]
				if not found and not address.search(line):
					continue
				hits += 1
				known = any(k in line for k in KNOWN)
				print("%s:%d: %s%s" % (path.relative_to(engine), n, line.strip()[:110], "  (known)" if known else ""))
	print("%d address-math lines to read (row and table must be of the same unit)" % hits)


def main(argv):
	check = "--check" in argv
	args = [a for a in argv if a != "--check"]
	engine = Path(args[0] if args else "engine").resolve()
	if not (engine / HEADERS[0]).exists():
		print("no %s under %s" % (HEADERS[0], engine))
		return 2
	left = 0
	for h in HEADERS:
		p = engine / h
		if not p.exists():
			continue
		text = p.read_text(encoding="utf-8")
		plain = len(PLAIN.findall(text))
		left += plain
		if check:
			print("%s: %d plain inline" % (h, plain))
			continue
		new = static_inline(text)
		added = []
		if h == HEADERS[0]:
			new, added = add_helpers(new)
		if new != text:
			p.write_text(new, encoding="utf-8")
		print("%s: %d made static inline%s" % (h, plain, (", added " + ", ".join(added)) if added else ""))
	report(engine)
	return 1 if check and left else 0


if __name__ == "__main__":
	sys.exit(main(sys.argv[1:]))
