// Shared body of test_catalog_units.cpp and test_catalog_units_b.cpp (from
// 0680): two translation units that both include the world catalog, each
// checking that the catalog's helpers hand back rows of ITS OWN copy of the
// tables (they are static const, one copy a unit) and that the index
// helpers find each row. Before 0680 the helpers were plain inline: built
// without inlining (-O0, as test_catalog_units.cpp's build is), the linker
// kept one unit's copies, so the other unit's helpers returned rows of the
// first unit's tables and its address math (`row - kWorldTable`) was garbage.
#include "common/scummverse_world_catalog.h"
#include <stdint.h>
#include <stdio.h>

namespace {
using namespace Scummverse::WorldCatalog;

template<typename T> bool within(const T *p, const T *first, int count) {
	return (uintptr_t)p >= (uintptr_t)first && (uintptr_t)p < (uintptr_t)(first + count);
}

int checkCatalogUnit(const char *unit) {
	int failures = 0, checks = 0;
#define CHECK(cond, ...) do { ++checks; if (!(cond)) { ++failures; if (failures <= 8) { printf("FAIL %s: ", unit); printf(__VA_ARGS__); printf("\n"); } } } while (0)
	const int clocks = (int)(sizeof(kWorldValueClocks) / sizeof(kWorldValueClocks[0]));
	for (int k = 0; k < clocks; ++k) {
		const WorldValueClock &r = kWorldValueClocks[k];
		const WorldValueClock *p = r.object ? worldValueClockAfter(r.game, r.room, r.object, r.with) : worldValueClockIn(r.game, r.room);
		CHECK(p && within(p, kWorldValueClocks, clocks), "clock row %d not in this unit's table", k);
		if (p && within(p, kWorldValueClocks, clocks)) CHECK(p - kWorldValueClocks <= k, "clock row %d at %d", k, (int)(p - kWorldValueClocks));
#ifndef TEST_CATALOG_UNITS_BEFORE_0680
		CHECK(worldValueClockIndex(p) >= 0 && worldValueClockIndex(p) <= k && (!p || !within(p, kWorldValueClocks, clocks) || worldValueClockIndex(p) == (int)(p - kWorldValueClocks)), "clock row %d index %d", k, worldValueClockIndex(p));
#endif
	}
	const int sessions = (int)(sizeof(kWorldSessions) / sizeof(kWorldSessions[0]));
	for (int k = 0; k < sessions; ++k)
		CHECK(worldSession(kWorldSessions[k].game, kWorldSessionValue + k) == &kWorldSessions[k], "session row %d not this unit's", k);
	for (int k = 0; k < worldGameCount(); ++k) {
		const WorldGame *g = worldGame(kWorldGames[k].gameid);
		CHECK(g && within(g, kWorldGames, worldGameCount()), "game %d not in this unit's table", k);
#ifndef TEST_CATALOG_UNITS_BEFORE_0680
		CHECK(worldGameIndex(g) >= 0 && worldGameIndex(g) <= k && sameId(kWorldGames[worldGameIndex(g)].gameid, kWorldGames[k].gameid), "game %d index %d", k, worldGameIndex(g));
		CHECK(worldGameIndex(nullptr) == -1, "game index of none");
#endif
		const WorldMap *map = worldMap(k);
		if (!map) continue;
		const int maps = (int)(sizeof(kWorldMaps) / sizeof(kWorldMaps[0]));
		CHECK(within(map, kWorldMaps, maps), "game %d map not in this unit's table", k);
		const WorldMap &own = kWorldMaps[k];
		for (int i = 0; i < own.linkCount; ++i) {
			const WorldLink &l = own.links[i];
			const WorldLink *from = worldLinkFrom(k, l.room, l.object);
			const WorldLink *to = worldLinkTo(k, l.room, l.target);
			CHECK(from && within(from, own.links, own.linkCount), "game %d door %d (from) not in this unit's links", k, i);
			CHECK(to && within(to, own.links, own.linkCount), "game %d door %d (to) not in this unit's links", k, i);
#ifndef TEST_CATALOG_UNITS_BEFORE_0680
			// The door tap's index (sandbox's _door): always in range.
			const int fi = worldLinkIndex(map, from), ti = worldLinkIndex(map, to);
			CHECK(fi >= 0 && fi <= i && fi < map->linkCount && map->links[fi].room == l.room && map->links[fi].object == l.object, "game %d door %d index %d", k, i, fi);
			CHECK(ti >= 0 && ti <= i && ti < map->linkCount && map->links[ti].room == l.room && map->links[ti].target == l.target, "game %d door %d index (to) %d", k, i, ti);
			CHECK(worldLinkIndex(map, &l) >= 0 && worldLinkIndex(map, &l) <= i, "game %d door %d own index", k, i);
#endif
		}
#ifndef TEST_CATALOG_UNITS_BEFORE_0680
		WorldLink none = {-1, -1, -1, -1, 0};
		CHECK(worldLinkIndex(map, &none) == -1 && worldLinkIndex(map, nullptr) == -1 && worldLinkIndex(nullptr, &none) == -1, "game %d no door", k);
#endif
	}
#undef CHECK
	printf("%s: %d checks, %d failed\n", unit, checks, failures);
	return failures;
}
} // namespace
