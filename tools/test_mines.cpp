// Minefield (common/scummverse_mines.cpp): 2007's cells, 2011's laying under
// 64 seeds, the seed kept and put back, a bunny's steps by forced draws
// (frames exact), mines and craters, the sides and top, past life, the
// battery rule (195, 196, 482), the exit rule, 2012's trails, 2008's walk
// check (stops, reactions, the goal), the release, placing, catching, slots;
// from 0631 another source of draws and the bridge (its file, its checks).
// c++ -std=c++11 -Wall -Wextra -Werror -fsanitize=address,undefined -I.
//   tools/test_mines.cpp common/scummverse_mines.cpp
#include "common/scummverse_mines.h"
#include "common/scummverse_mines_engine.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>
using namespace Scummverse::Mines;

static int count(const std::vector<Event> &events, Event::Kind kind, int a = -9999) {
	int n = 0;
	for (size_t i = 0; i < events.size(); ++i) n += events[i].kind == kind && (a == -9999 || events[i].a == a);
	return n;
}
static const Event *find(const std::vector<Event> &events, Event::Kind kind) {
	for (size_t i = 0; i < events.size(); ++i) if (events[i].kind == kind) return &events[i];
	return nullptr;
}
static void clearGrid(Field &f) { for (int c = 0; c < kCols; ++c) for (int r = 0; r < kRows; ++r) f.setCell(c, r, 0); }
static std::vector<int> repeat(std::vector<int> v, int times) {
	std::vector<int> out;
	for (int i = 0; i < times; ++i) out.insert(out.end(), v.begin(), v.end());
	return out;
}
static Walker at(int x, int y, bool moving = true, int box = 0) { Walker w = { x, y, moving, box }; return w; }
static Walker onCell(int c, int r, bool moving = true) { return at(kLeft + c * kCellW + 5, kTop + r * kCellH + 2, moving); }

int main() {
	// 2007: both bounds included; x 285 col 25, y 155 row 12; -1 outside.
	{
		int c, r;
		assert(cellOf(35, 95, c, r) && c == 0 && r == 0);
		assert(cellOf(285, 155, c, r) && c == 25 && r == 12);
		assert(cellOf(44, 99, c, r) && c == 0 && r == 0 && cellOf(45, 100, c, r) && c == 1 && r == 1);
		assert(!cellOf(34, 100, c, r) && c == -1 && r == -1);
		assert(!cellOf(286, 100, c, r) && !cellOf(100, 94, c, r) && !cellOf(100, 156, c, r) && c == -1);
		Draws d(5);
		for (int i = 0; i < 500; ++i) { const int a = d.number(7), b = d.range(30, 125); assert(a >= 0 && a <= 7 && b >= 30 && b <= 125); }
		assert(d.number(0) == 0);
	}
	puts("PASS: 2007's cells and the draws' ranges");

	// 2011 under 64 seeds: rows 0..5 exact (col 25 too), rows 6..10 with no
	// laid mine beside (left) or above another except in column 0, column 25
	// and rows 11, 12 empty there.
	int vertical0 = 0, mines = 0;
	for (uint32_t seed = 1; seed <= 64; ++seed) {
		Field f;
		f.draws.reseed(seed * 2654435761u);
		f.lay();
		for (int c = 0; c < kCols; ++c) for (int r = 0; r < 6; ++r)
			assert(f.cell(c, r) == ((c % 2) == (r % 2) ? kMine : kUnknown));
		assert(f.cell(25, 1) == kMine && f.cell(25, 3) == kMine && f.cell(25, 5) == kMine && f.cell(25, 0) == kUnknown);
		for (int r = 6; r <= 10; ++r) {
			assert(f.cell(25, r) == kUnknown);
			for (int c = 0; c <= 24; ++c) {
				if (f.cell(c, r) != kMine) continue;
				++mines;
				if (c == 0) { vertical0 += f.cell(0, r - 1) == kMine && r > 6; continue; }
				assert(f.cell(c - 1, r) != kMine && f.cell(c, r - 1) != kMine && f.cell(c + 1, r) != kMine);
			}
		}
		for (int c = 0; c < kCols; ++c) assert(f.cell(c, 11) == kUnknown && f.cell(c, 12) == kUnknown);
	}
	assert(mines > 64 * 5); // (some random mines in every field)
	printf("PASS: 2011's predicate under 64 seeds (%d random mines; %d vertical pairs in column 0)\n", mines, vertical0);

	// The same seed, the same field; a seed saved and put back.
	{
		Field a, b;
		a.draws.reseed(77); b.draws.reseed(77);
		a.lay(); b.lay();
		for (int c = 0; c < kCols; ++c) for (int r = 0; r < kRows; ++r) assert(a.cell(c, r) == b.cell(c, r));
		const uint32_t kept = a.draws.state();
		std::vector<int> first;
		a.lay();
		for (int c = 0; c < kCols; ++c) for (int r = 6; r <= 10; ++r) first.push_back(a.cell(c, r));
		a.draws.setState(kept);
		a.lay();
		size_t i = 0;
		for (int c = 0; c < kCols; ++c) for (int r = 6; r <= 10; ++r) assert(a.cell(c, r) == first[i++]);
		// A whole release played twice from one seed: the same events.
		Field x, y;
		x.draws.reseed(9); y.draws.reseed(9);
		x.enter(); y.enter(); x.release(); y.release();
		x.advance(900); y.advance(900);
		const std::vector<Event> ex = x.takeEvents(), ey = y.takeEvents();
		assert(ex.size() == ey.size() && ex.size() > 100);
		for (size_t k = 0; k < ex.size(); ++k) assert(memcmp(&ex[k], &ey[k], sizeof(Event)) == 0);
	}
	puts("PASS: determinism; the seed saved and put back");

	// A bunny's steps by forced draws, frames exact: up (held 0), a pause,
	// then up-right held 5; its cells 0 -> 4, the last one -> 2 on leaving.
	{
		Field f;
		f.enter(); clearGrid(f); f.setBit(195, false); f.takeEvents();
		f.draws.force({ 1, 0, 3, 0, 2, 5 });
		const int a = f.startBunny(105, 125, false);
		assert(a == 5 && f.bunny(5)->life == kPlacedLife);
		f.advance(5); assert(f.bunny(5)->y == 125);
		f.advance(1); assert(f.bunny(5)->x == 105 && f.bunny(5)->y == 124 && f.cell(7, 5) == kBunnyCell);
		f.advance(2); assert(f.bunny(5)->y == 124 && f.draws.forced() == 2); // the pause: 3 frames
		f.advance(1); assert(f.draws.forced() == 0 && f.bunny(5)->dir == 2);
		f.advance(6); assert(f.bunny(5)->x == 106 && f.bunny(5)->y == 123 && f.cell(7, 5) == kBunnyCell);
		f.advance(6 * 4);
		assert(f.bunny(5)->x == 110 && f.bunny(5)->y == 119);
		assert(f.cell(7, 5) == kTrail && f.cell(7, 4) == kBunnyCell);
		const std::vector<Event> ev = f.takeEvents();
		assert(count(ev, Event::kBunnyMoved) == 6 && count(ev, Event::kCellChanged) == 3);
		// Turn-based: turn() plays up to the next move (6 frames); moveNow
		// moves one now.
		const int st = f.bunny(5)->step, n = f.turn();
		assert((n == 6 || n == 3) && f.bunny(5)->step == st + 1);
		assert(f.moveNow(5) && f.bunny(5)->step == st + 2 && !f.moveNow(6));
	}
	puts("PASS: a bunny's steps and trail by forced draws (frames exact; turn-based)");

	// Onto a mine: class 32 and a frame, 2009: the crater after 3 frames,
	// the slot freed 19 after; bit 200 set.
	{
		Field f;
		f.enter(); clearGrid(f); f.setBit(195, false); f.takeEvents();
		f.setCell(7, 5, kMine);
		f.draws.force({ 1, 5 });
		f.startBunny(105, 125, false);
		f.advance(6); assert(f.bunny(5)->phase == Bunny::kDying && f.bunny(5)->untouchable);
		assert(f.catchBunny(5, 0) == -1);
		f.advance(1);
		std::vector<Event> ev = f.takeEvents();
		const Event *blown = find(ev, Event::kBunnyBlown);
		assert(blown && blown->a == 5 && blown->d == 1);
		f.advance(2); assert(f.cell(7, 5) == kMine && !f.bit(200));
		f.advance(1); assert(f.cell(7, 5) == kCrater && f.bit(200));
		f.advance(18); assert(f.used() == 1);
		f.advance(1); assert(f.used() == 0 && !f.bunny(5));
		ev = f.takeEvents();
		assert(count(ev, Event::kBunnyFreed, 5) == 1 && count(ev, Event::kBatteryShown) == 0);
	}
	puts("PASS: blown on a mine: crater, 200, slot freed (frames exact)");

	// Leaving the side (its last cell to 2) or the top: blown, no crater.
	// Below the field nothing is checked; past its life inside: a crater.
	{
		Field f;
		f.enter(); clearGrid(f); f.setBit(195, false); f.takeEvents();
		f.draws.force({ 0, 5 });
		f.startBunny(36, 100, false);
		f.advance(6); assert(f.cell(0, 0) == kBunnyCell);
		f.advance(7); assert(f.cell(0, 0) == kTrail);
		std::vector<Event> ev = f.takeEvents();
		assert(find(ev, Event::kBunnyBlown) && find(ev, Event::kBunnyBlown)->d == 0);
		f.advance(30);
		f.draws.force({ 1, 5 });
		f.startBunny(150, 95, false);
		f.advance(7 + 30);
		ev = f.takeEvents();
		assert(find(ev, Event::kBunnyBlown) && find(ev, Event::kBunnyBlown)->d == 0 && f.used() == 0);
		for (int c = 0; c < kCols; ++c) for (int r = 0; r < kRows; ++r) assert(f.cell(c, r) != kCrater);
		// Released from y 200 with a life of 30 (a forced 0): 45 steps up to
		// y 155 (row 12) before anything is checked; then past its life.
		f.draws.force({ 0 });
		f.draws.force(repeat({ 1, 5 }, 10));
		f.startBunny(150, 200, true);
		assert(f.bunny(5)->life == 30);
		for (int s = 0; s < 44; ++s) assert(f.moveNow(5));
		assert(f.bunny(5)->y == 156 && f.bunny(5)->phase == Bunny::kMoving);
		assert(f.moveNow(5) && f.bunny(5)->y == 155 && f.bunny(5)->phase == Bunny::kDying);
		f.advance(1 + 3);
		assert(f.cell(11, 12) == kCrater);
	}
	puts("PASS: the sides and top: no crater; below: nothing; past life: a crater (row 12)");

	// The battery: with 195 set every start sets 196; a catch clears it; the
	// first blow-up shows 482 and clears both; later starts set nothing.
	{
		Field f;
		f.enter(); clearGrid(f); f.takeEvents();
		assert(f.bit(195) && !f.bit(196));
		f.draws.force({ 1, 5 });
		const int a = f.startBunny(100, 200, false);
		assert(f.bit(196));
		assert(f.catchBunny(a, 0) == kFirstCarried && !f.bit(196) && f.bit(195));
		f.setCell(7, 5, kMine);
		f.draws.force({ 1, 5 });
		f.startBunny(105, 125, false);
		assert(f.bit(196));
		f.advance(6 + 1 + 3); assert(f.bit(195) && f.bit(196));
		f.takeEvents();
		f.advance(19);
		std::vector<Event> ev = f.takeEvents();
		assert(count(ev, Event::kBatteryShown) == 1 && !f.bit(195) && !f.bit(196));
		assert(count(ev, Event::kBitChanged, 195) == 1 && count(ev, Event::kBitChanged, 196) == 1);
		f.startBunny(100, 200, false);
		assert(!f.bit(196));
	}
	puts("PASS: the battery rule (every start sets 196; a catch clears it; the first blow-up shows 482)");

	// The exit: with 196 set, 482 shown, 195 and 196 cleared; after a catch
	// (196 cleared), nothing.
	{
		Field f;
		f.enter(); f.startBunny(100, 200, false); f.takeEvents();
		f.leave();
		std::vector<Event> ev = f.takeEvents();
		assert(count(ev, Event::kBatteryShown) == 1 && !f.bit(195) && !f.bit(196) && f.used() == 0 && !f.walking());
		Field g;
		g.enter(); const int a = g.startBunny(100, 200, false);
		g.catchBunny(a, 0); g.takeEvents(); g.leave();
		ev = g.takeEvents();
		assert(count(ev, Event::kBatteryShown) == 0 && g.bit(195));
	}
	puts("PASS: the exit rule");

	// 2012 on a hand-made grid: a fill, a mine overwritten, a write into row
	// 12, a side that blocks, and a write that feeds the same pass.
	{
		Field f;
		f.enter(); clearGrid(f); f.takeEvents();
		f.setCell(5, 3, kTrail); f.setCell(4, 4, kTrail);                                      // -> [5][4]
		f.setCell(10, 3, kCrater); f.setCell(11, 4, kTrail); f.setCell(11, 3, kMine); f.setCell(10, 4, kMine); // -> [10][4]
		f.setCell(8, 11, kTrail); f.setCell(7, 12, kCrater);                                   // -> [8][12]
		f.setCell(15, 3, kTrail); f.setCell(14, 4, kTrail); f.setCell(14, 3, kTrail);          // blocked
		f.setCell(16, 3, kBunnyCell);
		f.setCell(20, 1, kTrail); f.setCell(19, 2, kTrail); f.setCell(21, 3, kTrail);          // -> [20][2] then [20][3]
		f.fill();
		assert(f.cell(5, 4) == kTrail && f.cell(10, 4) == kTrail && f.cell(8, 12) == kTrail);
		assert(f.cell(15, 4) == kUnknown && f.cell(14, 4) == kTrail);
		assert(f.cell(20, 2) == kTrail && f.cell(20, 3) == kTrail && f.cell(20, 4) == kUnknown);
		assert(count(f.takeEvents(), Event::kCellChanged) == 5);
	}
	puts("PASS: 2012's trails (a mine overwritten; row 12; in place)");

	// 2008: 0, 1 and 4 stop and put back (4 with its line); 2 and 3 pass;
	// a reaction only once 8 moving frames have been counted; the mapping;
	// unchecked col 25 and row 12; the goal box.
	{
		Field f;
		f.enter(); clearGrid(f);
		f.setCell(3, 3, kMine); f.setCell(4, 3, kBunnyCell); f.setCell(5, 3, kTrail); f.setCell(6, 3, kCrater);
		WalkResult r = f.walk(at(200, 192, false));
		assert(!r.stopped);
		r = f.walk(onCell(2, 3)); assert(r.stopped && r.backX == 200 && r.backY == 192 && r.reaction == -1 && !r.cellLine);
		r = f.walk(at(200, 192, false));
		r = f.walk(onCell(3, 3)); assert(r.stopped && r.backX == 200 && !r.cellLine);
		r = f.walk(at(200, 192, false));
		r = f.walk(onCell(4, 3)); assert(r.stopped && r.cellLine && r.reaction == -1);
		r = f.walk(onCell(5, 3)); assert(!r.stopped);
		r = f.walk(onCell(6, 3)); assert(!r.stopped);
		r = f.walk(onCell(5, 3, false));
		r = f.walk(at(285, 100)); assert(!r.stopped); // col 25: unchecked
		r = f.walk(at(100, 155)); assert(!r.stopped); // row 12: unchecked
		// Seven moving frames: still no reaction; eight: a reaction.
		const int mapping[8] = { 0, 1, 0, 2, 4, 3, 0, 0 };
		for (int moving = 7; moving <= 8; ++moving) {
			f.walk(at(200, 192, false));
			for (int i = 0; i < moving; ++i) f.walk(at(200, 192 - i));
			f.draws.force({ 1 });
			r = f.walk(onCell(2, 3));
			assert(r.stopped && r.reaction == (moving == 7 ? -1 : 1) && r.backY == 192 - moving + 1);
			f.draws.unforce();
		}
		for (int d = 0; d < 8; ++d) {
			f.walk(at(200, 192, false));
			for (int i = 0; i < 8; ++i) f.walk(at(200, 192));
			f.draws.force({ d });
			r = f.walk(onCell(3, 3));
			assert(r.reaction == mapping[d]);
		}
		f.takeEvents();
		r = f.walk(at(150, 170, true, kGoalBox));
		assert(r.goal && !f.walking() && count(f.takeEvents(), Event::kGoal) == 1);
		r = f.walk(onCell(3, 3)); assert(!r.stopped && !r.goal);
	}
	puts("PASS: 2008's walk check (stops, put back, reactions 0..7, unchecked edges, box 11)");

	// The release: refused inside x 35..285, y 95..154; acts within < 5 of
	// 200,192; 302, 110 (once), 316; 8 bunnies from 152,184, 5 frames apart.
	{
		assert(Field::releaseRefused(100, 154) && !Field::releaseRefused(100, 155));
		assert(Field::releaseRefused(35, 95) && Field::releaseRefused(285, 154));
		assert(!Field::releaseRefused(34, 120) && !Field::releaseRefused(286, 120) && !Field::releaseRefused(100, 94));
		assert(Field::releaseActs(204, 192) && !Field::releaseActs(205, 192) && Field::releaseActs(196, 188));
		assert(!Field::releaseActs(200, 197) && Field::releaseActs(200, 192));
		Field f;
		f.enter(); f.takeEvents();
		assert(f.release().firstTime && f.bit(302) && f.bit(110) && f.bit(316));
		assert(f.used() == 1 && f.bunny(5)->x == kReleaseX && f.bunny(5)->y == kReleaseY);
		assert(f.bunny(5)->life >= kLifeMin && f.bunny(5)->life <= kLifeMax);
		f.advance(4); assert(f.used() == 1);
		f.advance(1); assert(f.used() == 2);
		f.advance(30); assert(f.used() == 8);
		f.advance(100); assert(f.used() == 8);
		assert(count(f.takeEvents(), Event::kBunnyStarted) == 8);
		// Catch all eight: 316 cleared after the last.
		for (int a = 5; a <= 12; ++a) { assert(f.bit(316)); assert(f.catchBunny(a, 0) == kFirstCarried); }
		assert(!f.bit(316) && f.used() == 0);
		f.leave(); f.enter();
		assert(!f.release().firstTime);
	}
	puts("PASS: the release (bounds y 154/155, distance 4/5, eight bunnies 5 frames apart, 316)");

	// Placing (2015): in the grid at (col*10+40, row*5+95) with a life of
	// 5000; outside at (x-8, y-2); with no slot, lost. 18 slots, 19th none.
	{
		Field f;
		f.enter(); f.takeEvents();
		assert(f.place(471, 100, 120) == 5 && f.bunny(5)->x == 100 && f.bunny(5)->y == 120 && f.bunny(5)->life == kPlacedLife);
		assert(f.place(472, 289, 121) == 6 && f.bunny(6)->x == 281 && f.bunny(6)->y == 119);
		assert(f.place(473, 285, 155) == 7 && f.bunny(7)->x == 25 * 10 + 40 && f.bunny(7)->y == 12 * 5 + 95);
		for (int i = 0; i < 15; ++i) assert(f.startBunny(100, 200, false) == 8 + i);
		assert(f.used() == kSlots && f.startBunny(100, 200, false) == 0);
		f.takeEvents();
		assert(f.place(474, 100, 120) == 0);
		std::vector<Event> ev = f.takeEvents();
		assert(count(ev, Event::kBunnyLost, 474) == 1 && count(ev, Event::kBunnyStarted) == 0);
		f.startRelease();
		assert(f.used() == kSlots && count(f.takeEvents(), Event::kBunnyStarted) == 0);
	}
	puts("PASS: placing in and outside the grid; no free slot (lost); 18 slots exhausted");

	// A catch with all ten carried: a line, the bunny stays (slot held,
	// standing); then with 471 back on the field, 471 is given.
	{
		Field f;
		f.enter(); f.takeEvents();
		f.draws.force({ 1, 5 });
		const int a = f.startBunny(100, 200, false);
		assert(f.catchBunny(a, 0x3FF) == 0 && f.used() == 1);
		std::vector<Event> ev = f.takeEvents();
		assert(count(ev, Event::kBunnyCaught, a) == 1 && count(ev, Event::kBunnyGiven) == 0 && count(ev, Event::kBunnyFreed) == 0);
		f.advance(6); assert(f.bunny(a)->phase == Bunny::kStanding && f.bunny(a)->y == 199);
		f.advance(60); assert(f.bunny(a)->y == 199);
		assert(f.catchBunny(a, 0x3FE) == kFirstCarried && f.used() == 0);
		const int b = f.startBunny(100, 200, false);
		assert(f.catchBunny(b, 0x007) == kFirstCarried + 3);
		ev = f.takeEvents();
		assert(count(ev, Event::kBunnyGiven, 474) == 1 && f.catchBunny(9, 0) == -1);
	}
	puts("PASS: a catch with all ten carried; the first not carried given");

	// Robustness: whole visits under 16 seeds with a wandering player;
	// nothing out of range (sanitizers), every slot freed in the end.
	for (uint32_t seed = 1; seed <= 16; ++seed) {
		Field f;
		f.draws.reseed(seed);
		f.enter(); f.release();
		Draws walk(seed + 100);
		int x = 200, y = 192;
		for (int t = 0; t < 4000; ++t) {
			const int nx = x + walk.range(-2, 2), ny = y + walk.range(-2, 2);
			const WalkResult r = f.walk(at(nx, ny, true, walk.number(500) == 0 ? kGoalBox : 0));
			x = r.stopped ? r.backX : nx; y = r.stopped ? r.backY : ny;
			x = x < 0 ? 0 : x > 320 ? 320 : x; y = y < 60 ? 60 : y > 200 ? 200 : y;
			f.frame();
			if (t % 97 == 0) f.catchBunny(5 + walk.number(17), walk.number(1022));
			if (t % 211 == 0) f.place(471, x, y);
			f.takeEvents();
		}
		f.advance(6000);
		assert(f.used() == 0 && !f.bit(316));
		f.leave();
	}
	puts("PASS: robustness (16 seeded visits, every slot freed)");
	// (From 0631) Another source of draws (the export's: its game's
	// generator), and the bridge: its file written and read back, a file of
	// other numbers refused, the export's checks by the module's rules.
	{
		struct Counter { uint32_t state; };
		auto source = [](void *context, int n) { Counter *k = (Counter *)context; k->state = k->state * 1103515245u + 12345u; return (int)((k->state >> 8) % (uint32_t)(n + 1)); };
		Counter one = { 77 }, two = { 77 };
		Field a, b;
		a.draws.setSource(source, &one); b.draws.setSource(source, &two);
		a.lay(); b.lay();
		int grid[kCols * kRows];
		for (int c = 0; c < kCols; ++c) for (int r = 0; r < kRows; ++r) { assert(a.cell(c, r) == b.cell(c, r)); grid[c * kRows + r] = a.cell(c, r); }
		namespace B = Scummverse::MinesBridge;
		Counter three = { 77 };
		assert(B::layDiffers(grid, kCols * kRows, source, &three) == 0);
		grid[1 * kRows + 0] = kMine; // (row 0's parity swapped at one cell)
		Counter four = { 77 };
		assert(B::layDiffers(grid, kCols * kRows, source, &four) == 1 && B::layDiffers(grid, 5, source, &four) == -1);
		// (2012's fill as the module has it: none differs from its own.)
		int before[kCols * kRows] = {}, after[kCols * kRows] = {};
		before[5 * kRows + 5] = kTrail; before[4 * kRows + 6] = kCrater;
		memcpy(after, before, sizeof(after)); after[5 * kRows + 6] = kTrail;
		assert(B::fillDiffers(before, after, kCols * kRows) == 0);
		after[5 * kRows + 6] = 0;
		assert(B::fillDiffers(before, after, kCols * kRows) == 1);
		// (A bunny run on a grid: the same places from the same draws.)
		int places[2][400], grids[2][kCols * kRows];
		bool blown[2];
		Counter five = { 9 }, six = { 9 };
		const int n0 = B::bunnyRun(152, 184, true, grid, kCols * kRows, source, &five, 3000, places[0], 400, grids[0], blown[0]);
		const int n1 = B::bunnyRun(152, 184, true, grid, kCols * kRows, source, &six, 3000, places[1], 400, grids[1], blown[1]);
		assert(n0 > 0 && n0 == n1 && blown[0] && blown[1] && !memcmp(places[0], places[1], sizeof(int) * 2 * n0) && !memcmp(grids[0], grids[1], sizeof(grids[0])));
		// (The file: written, read back; another module's numbers refused.)
		B::writeBegin(); B::writeModuleNumbers(); B::writeNumber(B::kFrameTicks, 6);
		B::writeLine(0, "a"); B::writeLine(B::kLineRefused, "bb");
		B::writeItem(B::kRecordRelease, B::kItemValue, 0x8000 + 302, 1); B::writeItem(B::kRecordGoal, B::kItemRoom, 53, 0);
		const unsigned char pixels[6] = { 1, 2, 255, 3, 4, 255 };
		unsigned char colours[768] = {};
		B::writeStamp(B::kStampCrater, 3, 2, -1, 0, pixels); B::writePalette(colours);
		std::vector<unsigned char> file(B::written(nullptr, 0));
		assert(B::written(file.data(), (int)file.size()) == (int)file.size());
		char error[64];
		assert(B::load(file.data(), file.size(), error, sizeof(error)) && B::number(B::kGoalBox) == kGoalBox && B::number(B::kFrameTicks) == 6);
		assert(!strcmp(B::line(B::kLineRefused), "bb") && !strcmp(B::line(3), "") && B::record(B::kRecordRelease, nullptr, 0) == 1);
		int items[6];
		assert(B::record(B::kRecordGoal, items, 6) == 1 && items[0] == B::kItemRoom && items[1] == 53);
		int w, h, dx, dy; const unsigned char *px;
		assert(B::stamp(B::kStampCrater, w, h, dx, dy, px) && w == 3 && h == 2 && dx == -1 && px[3] == 3 && !B::stamp(B::kStampTrail, w, h, dx, dy, px) && B::palette());
		std::vector<unsigned char> other = file;
		other[8 + 4 * B::kGoalBox] ^= 1; // (another goal box)
		assert(!B::load(other.data(), other.size(), error, sizeof(error)) && !B::loaded());
		assert(!B::load(file.data(), file.size() - 1, error, sizeof(error)) && B::load(file.data(), file.size(), error, sizeof(error)));
		// (The field played through it: as a Field of the same seed.)
		Field f;
		f.draws.reseed(4242);
		f.enter();
		B::begin(4242); B::enter();
		for (int c = 0; c < kCols; ++c) for (int r = 0; r < kRows; ++r) assert(B::cell(c, r) == f.cell(c, r));
		int out[6];
		B::walk(kLeft + 5, kTop + 2, true, 0, out);
		assert(out[0] == 1 && B::walking() && B::bit(195) && B::release() && B::used() == 1 && !B::release());
		int ev[B::kEventInts * 16];
		assert(B::events(ev, B::kEventInts * 16) >= 3 && B::events(ev, 0) == 0);
		assert((int)B::kEventBunnyStarted == (int)Event::kBunnyStarted && (int)B::kEventCellChanged == (int)Event::kCellChanged && (int)B::kEventGoal == (int)Event::kGoal && (int)B::kEventBitChanged == (int)Event::kBitChanged);
		assert((int)B::kCellMine == (int)kMine && (int)B::kCellBunny == (int)kBunnyCell && B::moduleNumber(B::kGoalBox) == kGoalBox && B::moduleNumber(B::kPauseFrames) == kPauseFrames && B::moduleNumber(B::kFrameTicks) == -1);
		{ int c, r; assert(B::cellOf(285, 155, c, r) && c == 25 && r == 12 && !B::cellOf(34, 95, c, r)); }
		// (Events beyond what is asked for wait for the next ask.)
		B::begin(7); B::enter(); B::release();
		for (int t = 0; t < 60; ++t) B::frame();
		int single[B::kEventInts], taken = 0;
		while (B::events(single, B::kEventInts) == 1) ++taken;
		assert(taken > 8);
		B::setCell(3, 7, kTrail); assert(B::cell(3, 7) == kTrail);
		B::leave(); B::end();
		assert(!B::on() && B::cell(0, 0) == -1);
		B::clear();
	}
	puts("PASS: another source of draws; the bridge's file and the export's checks (0631)");
	return 0;
}
