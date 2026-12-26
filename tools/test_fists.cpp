// Scummverse: Fate of Atlantis's fist fights by its own rules
// (common/scummverse_duel_fists.h, from 0466): the fists file read and
// written (damaged ones refused), a foe's numbers drawn as its script draws
// them, and fights played frame by frame as its global scripts 24, 25, 27
// to 29, 46 to 48 and 51 to 54 time them (numbers made up here, of their
// shape; no game text).
// Build: c++ -std=c++11 -Wall -Wextra -Werror -fsanitize=address,undefined
//   -Iengine tools/test_fists.cpp engine/common/scummverse_duel_fists.cpp -lpthread
// (and with -fsanitize=thread).
#include "common/scummverse_duel_fists.h"
#include "common/scummverse_duel_fists_engine.h"

#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

using namespace Scummverse::Duel;
namespace FB = Scummverse::FistsBridge;

static std::vector<FistsNumber> setNumbers(const int *v) {
	std::vector<FistsNumber> n;
	for (int k = 0; k < FB::kFoeNumbers; ++k) { FistsNumber x; x.var = kFoeVars[k]; x.how = FB::kSet; x.a = v[k]; n.push_back(x); }
	return n;
}

// (Made up: Indy's of global 1's shape; a default foe of global 72's.)
static Fists file() {
	Fists f;
	f.tick = 6; f.mostHealth = 300; f.light = 5; f.heavy = 100; f.regen = 10; f.opening = 0;
	const int d[FB::kFoeNumbers] = {300, 40, 10, 10, 50, 10, 8, 50, 90, 1};
	f.defaults = setNumbers(d);
	FistsRow a; // (a drawn foe of the desert chaser's shape)
	a.room = 32; a.script = 212; a.set = 0; a.actor = 5; a.costume = -1; a.ringA = 252; a.ringB = 28; a.playedX = 154; a.opponentX = 195;
	const int lo[FB::kFoeNumbers] = {-10, 20, 35, 7, 0, 35, 7, 40, 50, 5}, span[FB::kFoeNumbers] = {20, 10, 15, 13, 0, 15, 6, 50, 40, 15};
	for (int k = 0; k < FB::kFoeNumbers; ++k) {
		FistsNumber x; x.var = kFoeVars[k]; x.how = FB::kDrawn; x.a = lo[k]; x.b = span[k]; x.c = k == 0;
		if (k == 4) { x.how = FB::kTimes; x.a = 4; x.b = 329; x.c = 0; }
		a.numbers.push_back(x);
	}
	f.rows.push_back(a);
	FistsRow b; // (one of global 72's own foes)
	b.room = 65; b.script = 203; b.actor = 7; b.costume = 30; b.ringA = 275; b.ringB = 213; b.backs = 205; b.playedX = 220; b.opponentX = 250; b.preset = false;
	f.rows.push_back(b);
	FistsRow c = b; // (room 97's: no knock-out)
	c.room = 97; c.script = 202; c.knockOut = false; c.backs = 0; c.preset = true; c.ringA = 100; c.ringB = 310; c.playedX = 180; c.opponentX = 205;
	const int p[FB::kFoeNumbers] = {600, 20, 80, 15, 50, 10, 40, 80, 90, 4};
	c.numbers = setNumbers(p);
	f.rows.push_back(c);
	return f;
}

static void testFile() {
	const Fists f = file();
	assert(f.valid());
	const std::vector<uint8_t> b = writeFists(f);
	Fists g; std::string why;
	assert(parseFists(b.data(), b.size(), g, why));
	assert(writeFists(g) == b && g.rows.size() == 3 && g.rows[0].numbers[4].how == FB::kTimes && !g.rows[1].preset && !g.rows[2].knockOut);
	assert(g.row(32, 212, 0) && !g.row(32, 212, 1) && g.row(65, 203, 0)->backs == 205);
	// Damaged ones refused.
	std::vector<uint8_t> d = b; d[0] = 'X';
	assert(!parseFists(d.data(), d.size(), g, why));
	assert(!parseFists(b.data(), b.size() - 1, g, why) && why == "cut short");
	d = b; d.push_back(0);
	assert(!parseFists(d.data(), d.size(), g, why) && why == "more after its end");
	Fists e = f; e.tick = 0; d = writeFists(e);
	assert(!parseFists(d.data(), d.size(), g, why) && why == "its numbers");
	e = f; e.rows[0].numbers[3].how = FB::kTimes; e.rows[0].numbers[3].a = 2; e.rows[0].numbers[3].b = 330; d = writeFists(e); // (times one not yet drawn)
	assert(!parseFists(d.data(), d.size(), g, why));
	e = f; e.rows[0].numbers[2].var = 999; d = writeFists(e);
	assert(!parseFists(d.data(), d.size(), g, why));
	e = f; e.rows[0].ringB = e.rows[0].ringA; d = writeFists(e);
	assert(!parseFists(d.data(), d.size(), g, why));
	d = b; d[4 + 12 + FB::kFoeNumbers * 9 + 1 + 22] = 4; // (the first row's flags)
	assert(!parseFists(d.data(), d.size(), g, why) && why == "a row's flags");
	std::printf("fists file: ok\n");
}

static void testFoe() {
	const Fists f = file();
	for (uint32_t seed = 1; seed < 300; ++seed) {
		FistsDraws dr(seed);
		const Fisticuffs::Foe x = Fisticuffs::foeOf(f, f.row(32, 212, 0), dr);
		assert(x.health >= 290 && x.health <= 310 && x.windUp >= 20 && x.windUp <= 30 && x.light >= 7 && x.light <= 20 && x.heavy == 4 * x.light);
		assert(x.hitsBack >= 5 && x.hitsBack <= 20 && x.combo >= 50 && x.combo <= 90);
	}
	FistsDraws dr(7);
	const Fisticuffs::Foe y = Fisticuffs::foeOf(f, f.row(65, 203, 0), dr);
	assert(y.health == 300 && y.windUp == 40 && y.heavy == 50 && y.hitsBack == 1 && y.combo == 90);
	std::printf("fists foe: ok\n");
}

static Fisticuffs::Foe calm(int health) {
	Fisticuffs::Foe x;
	x.health = health; x.windUp = 40; x.block = 0; x.light = 10; x.heavy = 50; x.blockInAttack = 0; x.regen = 8; x.attack = 0; x.combo = 100; x.hitsBack = 100;
	return x;
}

static void testFrames() {
	const Fists f = file();
	Fisticuffs b;
	// Out of reach: no punches, a step in by 8 in five frames.
	assert(b.start(f, calm(300), 300, 100, 150, 20, 250, true, 1));
	assert(b.distance() == 50 && !b.over());
	std::vector<int> m = b.moves();
	assert(m.size() == 7 && m[3] == FB::kStepIn);
	assert(!b.play(FB::kPunchHigh));
	assert(b.play(FB::kStepIn) && b.round().move == 17 && b.playedX() == 108 && b.round().frames == 5);
	assert(b.play(FB::kBlockHigh) && b.round().frames == 3 && b.round().move == 6);
	assert(b.play(FB::kWait) && b.round().frames == 3 && b.round().move == 0);
	// Within reach: a punch (four frames) at a foe at rest who never blocks:
	// landed, his heavy charge's four fifths of 100.
	assert(b.start(f, calm(300), 300, 100, 126, 20, 250, true, 1));
	assert(b.moves().size() == 10);
	assert(b.play(FB::kPunchHigh) && b.round().landed == 1 && b.round().dealt == 80 && b.opponentHealth() == 220 && b.round().frames == 4);
	// His middle guard at rest: a middle punch is blocked (the light charge's
	// 4 of 5).
	assert(b.start(f, calm(300), 300, 100, 126, 20, 250, true, 1));
	assert(b.play(FB::kPunchMiddle) && b.round().blocked == 1 && b.round().landed == 0 && b.round().dealt == 4);
	// The 0 key's punch: won four frames on; not where it is off.
	assert(b.start(f, calm(300), 300, 100, 126, 20, 250, true, 1));
	assert(b.play(FB::kKnockOut) && b.round().knockedOut && b.opponentHealth() == 0 && b.result() == FB::kWon && b.round().frames == 5); // (54 four frames after its own, the rest frozen)
	// Against one whose punch is always out (no wind-up, attacking every
	// frame): 25 resolves his punch first, so the 0 key never knocks him out.
	Fisticuffs::Foe quick = calm(300); quick.attack = 101; quick.windUp = 0;
	for (uint32_t seed = 1; seed < 20; ++seed) {
		assert(b.start(f, quick, 300, 100, 126, 20, 250, true, seed));
		bool knocked = false;
		for (int t = 0; t < 50 && !b.over(); ++t) { b.play(b.distance() < 22 ? FB::kStepBack : b.distance() > 30 ? FB::kStepIn : FB::kKnockOut); knocked = knocked || b.round().knockedOut; }
		assert(b.result() == FB::kLost && !knocked);
	}
	assert(b.start(f, calm(300), 300, 100, 126, 20, 250, false, 1));
	m = b.moves();
	for (int x : m) assert(x != FB::kKnockOut);
	assert(!b.play(FB::kKnockOut));
	// Esc: backed off at once.
	assert(b.start(f, calm(300), 300, 100, 126, 20, 250, true, 1));
	assert(b.play(FB::kBackOff) && b.result() == FB::kBackedOff);
	// Steps back in a row: the fourth backs off (the first not counted).
	assert(b.start(f, calm(300), 300, 100, 126, 20, 250, true, 1));
	for (int k = 0; k < 3; ++k) assert(b.play(FB::kStepBack) && !b.over() && b.round().frames == 5);
	assert(b.play(FB::kStepBack) && b.result() == FB::kBackedOff);
	// Another move between them begins the count again.
	assert(b.start(f, calm(300), 300, 100, 126, 20, 250, true, 1));
	for (int k = 0; k < 10; ++k) assert(b.play(k % 3 == 2 ? FB::kWait : FB::kStepBack) && !b.over());
	// The ring's end: backed off.
	assert(b.start(f, calm(300), 300, 24, 50, 20, 250, true, 1));
	assert(b.play(FB::kStepBack) && b.result() == FB::kBackedOff && b.playedX() == 24);
	// Too close: only the step back (and Esc).
	assert(b.start(f, calm(300), 300, 100, 110, 20, 250, true, 1) && b.playedX() == 92); // (its first look, the middle block, already a step back)
	assert(b.moves().size() == 2);
	// At 23 apart: within reach, not too close (22).
	assert(b.start(f, calm(300), 300, 100, 123, 20, 250, true, 1) && b.playedX() == 100 && b.moves().size() == 10);
	assert(b.play(FB::kWait) && b.playedX() == 100 && b.distance() == 23);
	// Punching a calm foe down: won, his health 0.
	assert(b.start(f, calm(300), 300, 100, 126, 20, 250, true, 3));
	for (int t = 0; t < 400 && !b.over(); ++t) b.play(FB::kPunchHigh);
	assert(b.result() == FB::kWon && b.opponentHealth() == 0);
	// One who attacks every frame, the one played only waiting: lost.
	Fisticuffs::Foe hard = calm(300); hard.attack = 101; hard.windUp = 6;
	assert(b.start(f, hard, 300, 100, 126, 20, 250, true, 5));
	int hisLanded = 0;
	for (int t = 0; t < 400 && !b.over(); ++t) { b.play(FB::kWait); hisLanded += b.round().hisLanded; }
	assert(b.result() == FB::kLost && b.playedHealth() == 0 && hisLanded >= 6);
	// Blocking his punch at its height as he winds it up (he picks it
	// against the stance; the wind-up of 40 ticks is seven frames): blocked,
	// his light charge taken (10), then halved (5), with no refill.
	Fisticuffs::Foe swinger = calm(3000); swinger.attack = 101; swinger.regen = 0;
	assert(b.start(f, swinger, 300, 100, 126, 20, 250, true, 7));
	std::vector<int> blockedTaken;
	for (int t = 0; t < 200 && !b.over() && blockedTaken.size() < 2; ++t) {
		const int w = b.round().winding;
		assert(b.play(b.distance() < 22 ? FB::kStepBack : w ? w - 3 : FB::kWait));
		if (b.round().hisBlocked == 1 && !b.round().hisLanded) blockedTaken.push_back(b.round().taken);
	}
	assert(blockedTaken.size() == 2 && blockedTaken[0] == 10 && blockedTaken[1] == 5);
	std::printf("fists frames: ok\n");
}

// Seeded bouts with the desert chaser's shape: the same twice, both ends
// reached; their sums as these rules play them.
static long runMany(int strategy, int &won, int &lost, int &backed) {
	const Fists f = file();
	long sum = 0; won = lost = backed = 0;
	for (uint32_t seed = 1; seed <= 200; ++seed) {
		FistsDraws dr(seed * 7);
		const Fisticuffs::Foe x = Fisticuffs::foeOf(f, f.row(32, 212, 0), dr);
		Fisticuffs b;
		assert(b.start(f, x, 300, 154, 195, 252, 28, true, seed));
		for (int t = 0; t < 3000 && !b.over(); ++t) {
			const std::vector<int> m = b.moves();
			int pick = m[0];
			if (strategy == 0) pick = b.distance() > 30 ? FB::kStepIn : b.distance() < 22 ? FB::kStepBack : (b.round().winding ? FB::kPunchHigh : FB::kWait);
			else if (strategy == 1) pick = b.distance() > 30 ? FB::kStepIn : b.distance() < 22 ? FB::kStepBack : FB::kPunchHigh;
			else if (strategy == 3) pick = b.distance() > 30 ? FB::kStepIn : b.distance() < 22 ? FB::kStepBack : b.round().winding ? b.round().winding - 3 : FB::kWait; // (blocking his punch to come)
			else pick = b.distance() < 22 ? FB::kStepBack : FB::kWait;
			assert(b.play(pick));
		}
		assert(b.over());
		won += b.result() == FB::kWon; lost += b.result() == FB::kLost; backed += b.result() == FB::kBackedOff;
		sum += b.frames() + b.turns() * 7 + b.draws() * 3 + b.playedHealth() + b.opponentHealth();
	}
	return sum;
}

static void testMany() {
	int w[4], l[4], k[4];
	long s[4];
	for (int st = 0; st < 4; ++st) {
		int w2, l2, k2;
		s[st] = runMany(st, w[st], l[st], k[st]);
		assert(runMany(st, w2, l2, k2) == s[st] && w2 == w[st]);
		std::printf("strategy %d: won %d, lost %d, backed off %d, sum %ld\n", st, w[st], l[st], k[st], s[st]);
	}
	assert(w[1] > 0 && l[2] > 0 && w[2] == 0);
	// (As these rules play them, from 0466: a change to the frames' rules moves them.)
	assert(s[0] == 174072 && s[1] == 222515 && s[2] == 117048 && s[3] == 237774 && w[0] == 63 && w[1] == 159);
	std::printf("fists many: ok\n");
}

static void testBridge() {
	const std::vector<uint8_t> b = writeFists(file());
	char err[64];
	assert(!FB::load(4, b.data(), 3, err, sizeof(err)) && !FB::loaded(4));
	assert(FB::load(4, b.data(), b.size(), err, sizeof(err)) && FB::loaded(4));
	assert(FB::number(4, "tick") == 6 && FB::number(4, "rows") == 3 && FB::number(4, "nope") == -1 && FB::number(3, "tick") == -1);
	assert(FB::row(4, 0, "room") == 32 && FB::row(4, 1, "backs") == 205 && FB::row(4, 2, "knockOut") == 0 && FB::row(4, 3, "room") == -1);
	assert(FB::foe(4, 0, 4, "how") == FB::kTimes && FB::foe(4, -1, 0, "a") == 300 && FB::foe(4, 1, 0, "var") == -1);
	assert(!FB::begin(4, 32, 212, 1, 300, 1) && FB::bout("result") == -1);
	assert(FB::begin(4, 32, 212, 0, 300, 9) && FB::bout("result") == FB::kOn && FB::bout("distance") <= 41 && FB::bout("distance") > 30);
	int m[16];
	assert(FB::moves(m, 16) == 7 && m[3] == FB::kStepIn);
	assert(FB::play(FB::kStepIn) && FB::bout("move") == 17 && FB::bout("turns") == 1);
	assert(FB::bout("heavy") == 4 * FB::bout("light"));
	assert(FB::play(FB::kBackOff) && FB::bout("result") == FB::kBackedOff && FB::moves(m, 16) == 0);
	FB::end();
	assert(FB::bout("result") == -1 && !FB::play(FB::kWait));
	// The export's side: what it builds, written and read back.
	const int played[6] = {6, 300, 5, 100, 10, 0};
	int numbers[FB::kFoeNumbers * 5];
	for (int k = 0; k < FB::kFoeNumbers; ++k) { numbers[k * 5] = kFoeVars[k]; numbers[k * 5 + 1] = FB::kSet; numbers[k * 5 + 2] = 10 + k; numbers[k * 5 + 3] = 0; numbers[k * 5 + 4] = 0; }
	FB::writeBegin(played);
	assert(FB::written(nullptr, 0) < 0); // (no defaults yet)
	FB::writeDefaults(numbers);
	const int row[13] = {65, 203, 0, 0, 7, 30, 275, 213, 205, 220, 250, 1, 0};
	FB::writeRow(row, nullptr);
	const int n = FB::written(nullptr, 0);
	std::vector<unsigned char> out(n);
	assert(FB::written(out.data(), n) == n);
	assert(FB::load(5, out.data(), out.size(), err, sizeof(err)) && FB::row(5, 0, "backs") == 205 && FB::foe(5, -1, 9, "a") == 19);
	// Threads (TSan): the bridge's lock.
	std::thread t1([&]() { for (int k = 0; k < 200; ++k) FB::number(4, "tick"); });
	std::thread t2([&]() { for (int k = 0; k < 50; ++k) { FB::begin(4, 65, 203, 0, 300, k + 1); FB::play(FB::kWait); FB::end(); } });
	t1.join(); t2.join();
	FB::clear();
	assert(!FB::loaded(4));
	std::printf("fists bridge: ok\n");
}

int main() {
	testFile();
	testFoe();
	testFrames();
	testMany();
	testBridge();
	std::printf("test_fists: all passed\n");
	return 0;
}
