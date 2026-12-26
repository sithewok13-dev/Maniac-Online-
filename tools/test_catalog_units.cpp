// From 0680 the world catalog's helpers in two translation units: each unit's
// helpers return rows of its own copy of the tables, and the index helpers
// (worldGameIndex, worldValueClockIndex, worldLinkIndex: the door tap's index
// always in range) find every row. Built WITHOUT inlining, this unit first:
//   c++ -std=c++11 -O0 -fno-inline -Wall -Wextra -Werror
//     -fsanitize=address,undefined -Iengine tools/test_catalog_units.cpp
//     tools/test_catalog_units_b.cpp -o test_catalog_units
// (then also with -O2). Before 0680 (plain inline helpers) unit b's checks
// fail: the linker kept this unit's copies of the helpers, so unit b's
// helpers returned this unit's rows. -DTEST_CATALOG_UNITS_BEFORE_0680 leaves
// out the index helpers 0680 added, to build against the older header.
#include "test_catalog_units.h"
int checkCatalogUnitB();
int main() {
	const int failures = checkCatalogUnit("unit a") + checkCatalogUnitB();
	if (failures) { printf("FAIL: catalog helpers across translation units (%d)\n", failures); return 1; }
	printf("PASS: catalog helpers across translation units (each unit's own rows; door, game and clock indices)\n");
	return 0;
}
