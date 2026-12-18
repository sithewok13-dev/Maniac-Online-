// Scummverse: insult sword fighting by a game's own rules
// (common/scummverse_duel.h, from 0298): the fight file read and written
// (damaged ones refused), and fights against the master and pirates played
// as their game's scripts play them, with rules made up here (no game text).
// From 0476 The Curse's sword fights too: its file, and fights against its
// ships' captains as its scripts play them (numbers of its shape).
// From 0364 boxing too: its file read and written, and bouts played as the
// Last Crusade's scripts play them, a turn at a time (numbers made up here).
// From 0427 bouts timed too, frame by frame as the scripts run them.
// From 0426 the biplane too: its flight file read and written (damaged ones
// refused), and flights flown as the Last Crusade's room 70 flies them, a
// turn at a time.
// Build: c++ -std=c++11 -Wall -Wextra -Werror -fsanitize=address,undefined
//   -Iengine tools/test_duel.cpp engine/common/scummverse_duel.cpp -lpthread
// (and with -fsanitize=thread).
#include "common/scummverse_duel.h"
#include "common/scummverse_duel_engine.h"

#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <set>
#include <string>
#include <thread>
#include <vector>

using namespace Scummverse::Duel;

// (Monkey Island's numbers, as its scripts have them; an accepted table of
// its shape: the pirates' insults 1..16 each their own comeback, the
// master's 17..33 the first sixteen again, four of them taking a second.)
static Rules rules() {
	Rules r;
	r.insults = 37; r.comebacks = 21;
	r.ownFirst = 1; r.ownLast = 16; r.masterFirst = 17; r.masterLast = 33;
	r.loseFrom = 17; r.repeat = 20; r.giveUp = 21; r.fallbackFrom = 34; r.insultGiveUp = 37;
	r.masterTarget = 5; r.pirateTarget = 3; r.tries = 20; r.skillRange = 10; r.wrongCount = 3; r.fallbackLines = 4;
	r.accepted.assign(3 * 38, 0);
	for (int n = 1; n <= 16; ++n) r.accepted[3 * n] = n;
	for (int n = 17; n <= 32; ++n) r.accepted[3 * n] = n - 16;
	r.accepted[3 * 33 + 1] = 16; r.accepted[3 * 33 + 2] = 4;
	r.accepted[3 * 21 + 1] = 16; r.accepted[3 * 19 + 1] = 11; r.accepted[3 * 25 + 1] = 14;
	return r;
}

static Data data() {
	Data d;
	d.rules = rules();
	for (int t = 1; t <= 7; ++t) { Type x; x.type = t; x.skill = t == 1 ? 10 : 3 + t; x.color = 10 + t; x.costume = t == 1 ? 45 : 87; d.types.push_back(x); }
	auto line = [&](int kind, int which, int speaker, int color, const char *text) { Line l; l.kind = kind; l.which = which; l.speaker = speaker; l.color = color; l.text = text; d.lines.push_back(l); };
	for (int n = 1; n <= 37; ++n) line(kLineInsult, n, kSpeakerOpponent, -1, ("insult " + std::to_string(n)).c_str());
	for (int n = 1; n <= 21; ++n) line(kLineComeback, n, kSpeakerPlayed, -1, ("comeback " + std::to_string(n)).c_str());
	line(kLineRepeat, 0, kSpeakerOpponent, -1, "again: ");
	line(kLineRepeat, 1, kSpeakerOpponent, -1, "!");
	for (int v = 0; v < 5; ++v) line(kLineLost, v, kSpeakerPlayed, -1, ("lost " + std::to_string(v)).c_str());
	line(kLineAnswer, 3, kSpeakerOpponent, 10, "first");
	line(kLineAnswer, 3, kSpeakerPlayed, -1, "second");
	line(kLineIntro, 0, kSpeakerNone, 7, "told over the place");
	Outcome o; o.kind = kLineAnswer; o.which = 6; o.flags = kFights; o.leaves = {0x8000 + 518, 1, 283, -2};
	d.outcomes.push_back(o);
	return d;
}

// (The first comeback an insult takes: insult 33's first slot is empty.)
static int rightFor(const Rules &r, int n) {
	for (int k = 0; k < 3; ++k) if (r.accepted[3 * n + k]) return r.accepted[3 * n + k];
	return 0;
}

static int failures = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); ++failures; } } while (0)

static void testFile() {
	const Data d = data();
	const std::vector<uint8_t> bytes = write(d);
	Data back;
	std::string error;
	CHECK(parse(bytes.data(), bytes.size(), back, error));
	CHECK(write(back) == bytes);
	CHECK(back.rules.accepts(33, 4) && back.rules.accepts(33, 16) && !back.rules.accepts(33, 0) && back.rules.accepts(17, 1) && !back.rules.accepts(17, 2));
	CHECK(back.said(kLineAnswer, 3).size() == 2 && back.said(kLineAnswer, 3)[0]->text == "first" && back.said(kLineAnswer, 3)[1]->speaker == kSpeakerPlayed);
	CHECK(back.said(kLineIntro, 0)[0]->color == 7 && back.said(kLineAnswer, 3)[1]->color == -1);
	CHECK(back.variants(kLineLost) == 5 && back.variants(kLineFallback) == 0 && back.type(1) && back.type(1)->costume == 45 && !back.type(8));
	CHECK(back.outcome(kLineAnswer, 6) && back.outcome(kLineAnswer, 6)->leaves.size() == 4 && back.outcome(kLineAnswer, 6)->leaves[3] == -2 && !back.outcome(kLineAnswer, 5));
	// (Every cut, and more after its end, refused, nothing read past it.)
	for (size_t n = 0; n < bytes.size(); ++n) {
		std::vector<uint8_t> cut(bytes.begin(), bytes.begin() + n);
		Data x;
		CHECK(!parse(cut.empty() ? nullptr : cut.data(), cut.size(), x, error) && x.lines.empty() && x.rules.insults == 0);
	}
	{
		std::vector<uint8_t> more = bytes;
		more.push_back(0);
		Data x;
		CHECK(!parse(more.data(), more.size(), x, error));
	}
	// (Rules out of range: a comeback past the last, a range past the
	// fallbacks, the give-up as the repeat, a skill past its draw.)
	auto refused = [&](void (*damage)(Data &)) {
		Data x = data();
		damage(x);
		const std::vector<uint8_t> b = write(x);
		Data y;
		return !parse(b.data(), b.size(), y, error);
	};
	CHECK(refused([](Data &x) { x.rules.accepted[3 * 5] = 22; }));
	CHECK(refused([](Data &x) { x.rules.masterLast = 34; }));
	CHECK(refused([](Data &x) { x.rules.giveUp = x.rules.repeat; }));
	CHECK(refused([](Data &x) { x.types[2].skill = 12; }));
	CHECK(refused([](Data &x) { x.lines[0].which = 0; }));
	CHECK(refused([](Data &x) { x.lines[3].text = std::string("a\0b", 3); }));
	CHECK(refused([](Data &x) { x.outcomes.push_back(x.outcomes[0]); }));
	CHECK(!refused([](Data &x) { x.rules.accepted[3 * 5 + 2] = 21; }));
	// (Every byte flipped: read or refused, never past its end.)
	for (size_t n = 4; n < bytes.size(); ++n) {
		std::vector<uint8_t> b = bytes;
		b[n] ^= 0xFF;
		Data x;
		if (parse(b.data(), b.size(), x, error)) CHECK(x.rules.valid());
	}
	std::puts("PASS: the fight file read and written, every cut and damaged one refused");
}

static void testMaster() {
	const Rules r = rules();
	Learned learned;
	std::set<int> heard;
	// (Her insults hers only, each new this fight while one is left; heard
	// the first time, learned but not listed in this fight; the comebacks
	// listed those learned and those that lose; a right one a point, a
	// wrong one hers; asked again, the same insult; first to five.)
	for (uint32_t seed = 1; seed <= 200; ++seed) {
		Fight f;
		f.start(r, true, 10, seed);
		CHECK(f.turn() == Fight::kOpponentInsults && f.target() == 5);
		std::set<int> used;
		int exchanges = 0;
		Learned before = learned;
		for (int guard = 0; !f.over() && guard < 64; ++guard) {
			const int n = f.opponentInsult(learned);
			CHECK(n >= 17 && n <= 33 && f.insultNow() == n && f.opponentInsult(learned) == n);
			CHECK(learned.insult(n));
			heard.insert(n);
			// (Learned here: not on the list for an insult of the one played.)
			for (int k : f.insults(learned)) CHECK(k >= 34 || before.insult(k));
			CHECK(f.answer(r.repeat) == Fight::kRepeated && f.insultNow() == n && f.turn() == Fight::kOpponentInsults);
			const std::vector<int> listed = f.comebacks(learned);
			for (int k : listed) CHECK(k >= 17 || learned.comeback(k));
			CHECK(listed.size() >= 5 && listed[listed.size() - 5] == 17 && listed.back() == 21);
			// (Seed by seed: right, a losing one, a wrong one learned.)
			const int right = rightFor(r, n);
			const int pick = seed % 3 == 0 ? right : seed % 3 == 1 ? 17 + (exchanges % 3) : (right % 16) + 1;
			const bool scores = pick < 17 && r.accepts(n, pick);
			const int was = f.playerScore(), theirs = f.opponentScore();
			CHECK(f.answer(pick) == (scores ? Fight::kPlayerPoint : Fight::kOpponentPoint));
			CHECK(f.playerScore() == was + (scores ? 1 : 0) && f.opponentScore() == theirs + (scores ? 0 : 1));
			CHECK(f.over() || f.turn() == Fight::kOpponentInsults);
			// (New each exchange while the 20 tries find one: 17 of hers, nine at most.)
			CHECK(used.count(n) == 0 || used.size() >= 6);
			used.insert(n);
			++exchanges;
		}
		CHECK(f.over() && (f.playerScore() == 5 || f.opponentScore() == 5));
		CHECK(f.playerWon() == (f.playerScore() == 5) && exchanges <= 9 && !f.gaveUp());
		CHECK(learned.comebacks == before.comebacks);
	}
	CHECK(heard.size() == 17 && *heard.begin() == 17 && *heard.rbegin() == 33);
	// (Given up: lost at once.)
	{
		Fight f;
		f.start(r, true, 10, 7);
		f.opponentInsult(learned);
		CHECK(f.answer(r.giveUp) == Fight::kGaveUp && f.over() && !f.playerWon() && f.gaveUp() && f.turn() == Fight::kOver);
		CHECK(f.answer(1) == Fight::kNone);
	}
	// (Every comeback known: won five to none.)
	{
		Learned all;
		for (int n = 1; n <= 16; ++n) all.learnComeback(n);
		for (uint32_t seed = 1; seed <= 50; ++seed) {
			Fight f;
			f.start(r, true, 10, seed);
			for (int guard = 0; !f.over() && guard < 64; ++guard) {
				const int n = f.opponentInsult(all);
				CHECK(f.answer(rightFor(r, n)) == Fight::kPlayerPoint);
			}
			CHECK(f.playerWon() && f.playerScore() == 5 && f.opponentScore() == 0);
		}
	}
	std::puts("PASS: against the master, as its scripts 80, 76, 78, 84 and 71 have it");
}

static void testPirate() {
	const Rules r = rules();
	// (The one played first; their insults from those learned, not used this
	// fight, and the fallbacks; a pirate of skill 0 always wrong, 11 always
	// right (that comeback learned); a fallback the pirate's, with one of its
	// lines; one of the master's the one played's; the one who won the last
	// exchange insults next; first to three.)
	for (int skill : {0, 11}) {
		Learned learned;
		learned.learnInsult(2); learned.learnInsult(8); learned.learnInsult(20);
		Fight f;
		f.start(r, false, skill, 99);
		CHECK(f.turn() == Fight::kPlayerInsults && f.target() == 3);
		std::vector<int> listed = f.insults(learned);
		CHECK((listed == std::vector<int>{2, 8, 20, 34, 35, 36, 37}));
		int reply = 0;
		const Fight::Result first = f.insult(2, learned, reply);
		if (skill == 0) {
			CHECK(first == Fight::kPlayerPoint && reply >= 17 && reply <= 19 && !learned.comeback(2) && f.turn() == Fight::kPlayerInsults);
			listed = f.insults(learned);
			CHECK(std::find(listed.begin(), listed.end(), 2) == listed.end());
			CHECK(f.insult(20, learned, reply) == Fight::kPlayerPoint && reply == Fight::kReplyMaster);
			CHECK(f.insult(8, learned, reply) == Fight::kPlayerPoint && f.over() && f.playerWon() && f.playerScore() == 3);
		} else {
			CHECK(first == Fight::kOpponentPoint && reply == 2 && learned.comeback(2) && f.turn() == Fight::kOpponentInsults);
			const int n = f.opponentInsult(learned);
			CHECK(n >= 1 && n <= 16 && learned.insult(n));
			CHECK(f.answer(17) == Fight::kOpponentPoint && f.turn() == Fight::kOpponentInsults);
			const int m = f.opponentInsult(learned);
			learned.learnComeback(m);
			CHECK(f.answer(m) == Fight::kPlayerPoint && f.turn() == Fight::kPlayerInsults);
			CHECK(f.insult(35, learned, reply) == Fight::kOpponentPoint && reply >= Fight::kReplyFallback && reply < Fight::kReplyFallback + 4);
			CHECK(f.over() && !f.playerWon() && f.opponentScore() == 3);
		}
	}
	// (Given up with the last insult: lost at once.)
	{
		Learned learned;
		Fight f;
		f.start(r, false, 5, 3);
		int reply;
		CHECK(f.insults(learned) == (std::vector<int>{34, 35, 36, 37}));
		CHECK(f.insult(37, learned, reply) == Fight::kGaveUp && f.over() && f.gaveUp() && !f.playerWon());
	}
	// (A skill's chance: right about skill in 11 times.)
	{
		int right = 0, tries = 0;
		for (uint32_t seed = 1; seed <= 2000; ++seed) {
			Learned learned;
			learned.learnInsult(5);
			Fight f;
			f.start(r, false, 6, seed);
			int reply;
			f.insult(5, learned, reply);
			right += reply == 5; ++tries;
		}
		CHECK(right > tries * 6 / 11 - 120 && right < tries * 6 / 11 + 120);
	}
	std::puts("PASS: against a pirate, as its scripts 77, 79, 81, 84 and 71 have it");
}

// A player learning from pirates until every comeback is known, then
// beating the master: as the new engine's own check plays it.
static void testLearning() {
	const Rules r = rules();
	Learned learned;
	learned.learnInsult(2); learned.learnInsult(8); learned.learnComeback(2); learned.learnComeback(8); // (as the trainer leaves them)
	int fights = 0, wins = 0;
	auto known = [&]() { int k = 0; for (int n = 1; n <= 16; ++n) k += learned.comeback(n); return k; };
	while ((known() < 16 || wins < 3) && fights < 400) {
		Fight f;
		f.start(r, false, 2 + fights % 6, 1000 + fights);
		for (int guard = 0; !f.over() && guard < 64; ++guard) {
			if (f.turn() == Fight::kPlayerInsults) {
				// (An insult whose comeback is not known yet, else any.)
				int pick = 0;
				for (int k : f.insults(learned)) if (!pick && k < 34 && !learned.comeback(k)) pick = k;
				for (int k : f.insults(learned)) if (!pick && k < 34) pick = k;
				if (!pick) pick = 34;
				int reply;
				f.insult(pick, learned, reply);
			} else {
				const int n = f.opponentInsult(learned);
				f.answer(learned.comeback(rightFor(r, n)) ? rightFor(r, n) : 17);
			}
		}
		wins += f.playerWon();
		++fights;
	}
	CHECK(known() == 16 && wins >= 3 && fights < 400);
	Fight f;
	f.start(r, true, 10, 5);
	for (int guard = 0; !f.over() && guard < 64; ++guard) { const int n = f.opponentInsult(learned); f.answer(rightFor(r, n)); }
	CHECK(f.playerWon() && f.playerScore() == 5);
	std::printf("PASS: every comeback learned from pirates in %d fights (%d won), then the master beaten\n", fights, wins);
}

// The same seed, the same fight, each in a thread of its own (no state
// shared between fights).
static void testSeeds() {
	const Rules r = rules();
	auto play = [&](uint32_t seed, std::vector<int> &out) {
		Learned learned;
		Fight f;
		f.start(r, true, 10, seed);
		for (int guard = 0; !f.over() && guard < 64; ++guard) { const int n = f.opponentInsult(learned); out.push_back(n); f.answer(n % 2 ? rightFor(r, n) : 18); }
		out.push_back(f.playerScore());
	};
	std::vector<int> a, b, c;
	std::thread one([&]() { play(42, a); }), two([&]() { play(42, b); });
	one.join(); two.join();
	play(43, c);
	CHECK(a == b && !a.empty() && a != c);
	Draws d(5), e(5);
	for (int k = 0; k < 1000; ++k) { const int x = d.upTo(16); CHECK(x >= 0 && x <= 16 && x == e.upTo(16)); }
	CHECK(d.upTo(0) == 0 && d.upTo(-3) == 0);
	std::puts("PASS: the same seed the same fight, in threads of their own");
}

// The engine's bridge: a file built as the export builds it, read back
// whole; its lines, types and outcomes; a fight through it the same as one
// of its own with the seed; a damaged file refused and none kept.
static void testBridge() {
	namespace B = Scummverse::DuelBridge;
	const Data d = data();
	int numbers[17] = {d.rules.insults, d.rules.comebacks, d.rules.ownFirst, d.rules.ownLast, d.rules.masterFirst, d.rules.masterLast, d.rules.loseFrom, d.rules.repeat,
		d.rules.giveUp, d.rules.fallbackFrom, d.rules.insultGiveUp, d.rules.masterTarget, d.rules.pirateTarget, d.rules.tries, d.rules.skillRange, d.rules.wrongCount, d.rules.fallbackLines};
	std::vector<int> accepted(d.rules.accepted.begin() + 3, d.rules.accepted.end());
	B::begin(numbers, accepted.data());
	for (const Type &t : d.types) B::addType(t.type, t.skill, t.color, t.costume);
	for (const Line &l : d.lines) B::addLine(l.kind, l.which, l.speaker, l.color, l.text.c_str());
	for (const Outcome &o : d.outcomes) B::addOutcome(o.kind, o.which, o.flags, o.leaves.data(), (int)o.leaves.size() / 2);
	const int size = B::written(nullptr, 0);
	std::vector<unsigned char> bytes(size);
	CHECK(size > 0 && B::written(bytes.data(), size) == size && std::vector<uint8_t>(bytes.begin(), bytes.end()) == write(d));
	char error[64];
	CHECK(!B::loaded(3) && B::load(3, bytes.data(), bytes.size(), error, sizeof(error)) && B::loaded(3));
	CHECK(B::rule(3, "masterTarget") == 5 && B::rule(3, "nothing") == -1 && B::rule(4, "insults") == -1 && B::accepts(3, 33, 4) && !B::accepts(3, 33, 5));
	int skill, color, costume, speaker, flags, leaves[16], count;
	char text[64];
	CHECK(B::type(3, 1, skill, color, costume) && costume == 45 && !B::type(3, 9, skill, color, costume));
	CHECK(B::lines(3, kLineAnswer, 3) == 2 && B::line(3, kLineAnswer, 3, 1, speaker, color, text, sizeof(text)) && speaker == kSpeakerPlayed && !std::strcmp(text, "second"));
	CHECK(B::line(3, kLineInsult, 7, 0, speaker, color, text, 4) && !std::strcmp(text, "ins") && !B::line(3, kLineAnswer, 3, 2, speaker, color, text, sizeof(text)));
	CHECK(B::variants(3, kLineLost) == 5 && B::outcome(3, kLineAnswer, 6, flags, leaves, count, 8) && flags == kFights && count == 2 && leaves[3] == -2 && !B::outcome(3, kLineAnswer, 7, flags, leaves, count, 8));
	// (Its fight as the module's own, seed for seed.)
	Learned own;
	Fight f;
	f.start(d.rules, true, 10, 77);
	unsigned long long insults = 0;
	unsigned comebacks = 0;
	CHECK(B::start(3, true, 10, 77) && B::turn() == B::kOpponentInsults && B::target() == 5);
	for (int guard = 0; !f.over() && guard < 64; ++guard) {
		const int n = f.opponentInsult(own), m = B::opponentInsult(insults, comebacks);
		CHECK(n == m && B::insultNow() == n && insults == own.insults);
		const int pick = n % 3 ? rightFor(d.rules, n) : 18;
		CHECK((int)f.answer(pick) == B::answer(pick) && f.playerScore() == B::playerScore() && f.opponentScore() == B::opponentScore());
	}
	CHECK(B::turn() == B::kOver && B::won() == f.playerWon() && !B::gaveUp());
	int listed[64];
	CHECK(B::start(3, false, 0, 5) && B::turn() == B::kPlayerInsults && B::insults(1ULL << 2, 0, listed, 64) == 5 && listed[0] == 2 && listed[1] == 34);
	int reply = 0;
	unsigned long long two = 1ULL << 2;
	CHECK(B::insult(2, two, comebacks, reply) == B::kPlayerPoint && reply >= 17 && B::comebacks(0, 0, listed, 64) == 5 && listed[4] == 21);
	// (Read again damaged while its fight is under way: refused, none kept,
	// the fight ended, nothing of it read after; and read again whole while
	// one is under way: that one ended too.)
	std::vector<unsigned char> cut(bytes.begin(), bytes.end() - 1);
	{
		unsigned long long ins = 0;
		unsigned comes = 0;
		int rep = 0;
		CHECK(B::start(3, true, 10, 9) && B::opponentInsult(ins, comes) >= 17);
		CHECK(!B::load(3, cut.data(), cut.size(), error, sizeof(error)) && !B::loaded(3));
		CHECK(B::turn() == B::kOver && B::opponentInsult(ins, comes) == 0 && B::insultNow() == 0 && B::answer(1) == B::kNone && B::insult(2, ins, comes, rep) == B::kNone &&
			B::comebacks(ins, comes, listed, 64) == 0 && B::insults(ins, comes, listed, 64) == 0 && B::target() == 0 && !B::won() && !B::gaveUp());
		CHECK(B::load(3, bytes.data(), bytes.size(), error, sizeof(error)) && B::start(3, false, 5, 9) && B::turn() == B::kPlayerInsults);
		CHECK(B::load(3, bytes.data(), bytes.size(), error, sizeof(error)) && B::turn() == B::kOver && B::insult(34, ins, comes, rep) == B::kNone);
	}
	// (Damaged: refused, none kept; another game's not touched.)
	CHECK(B::load(4, bytes.data(), bytes.size(), error, sizeof(error)) && !B::load(3, cut.data(), cut.size(), error, sizeof(error)) && !B::loaded(3) && B::loaded(4) && *error);
	CHECK(B::turn() == B::kOver || B::start(4, true, 1, 1));
	B::clear();
	CHECK(!B::loaded(4) && B::turn() == B::kOver && !B::start(4, true, 1, 1));
	std::puts("PASS: the engine's bridge: a file built as the export builds it, its lines, types and outcomes, its fight the module's");
}

// ---- Boxing (from 0364) ----

static Boxing boxing() {
	Boxing b;
	b.health = 1000; b.punchLight = 20; b.punchHeavy = 140; b.punchCost = 30; b.blockCost = 10; b.regen = 10;
	for (int k = 1; k <= 3; ++k) {
		Boxer x;
		x.kind = k; x.health = k == 3 ? 0 : 600 + 100 * k; x.windUp = 40; x.block = 10 * k; x.punchLight = 5 * k; x.punchHeavy = 50 * k; x.blockInAttack = 20 * k;
		x.attackCost = 30; x.blockCost = 10 + k; x.regen = 8; x.other = 20; x.attack = 15 * k; x.hitsBack = k + 1; x.combo = 40;
		x.ringLo = 80; x.ringHi = 240; x.playedX = 140; x.opponentX = 172; x.openingPunch = k != 3;
		b.boxers.push_back(x);
	}
	return b;
}

// (A boxer made up for one rule: never attacking, always blocking, ...)
static Boxer boxerOf(int block, int blockInAttack, int attack, int combo, int hitsBack) {
	Boxer x = boxing().boxers[0];
	x.kind = 9; x.block = block; x.blockInAttack = blockInAttack; x.attack = attack; x.combo = combo; x.hitsBack = hitsBack; x.openingPunch = false;
	return x;
}

static void testBoxingFile() {
	const Boxing b = boxing();
	const std::vector<uint8_t> bytes = writeBoxing(b);
	Boxing back;
	std::string error;
	CHECK(parseBoxing(bytes.data(), bytes.size(), back, error) && writeBoxing(back) == bytes);
	CHECK(back.health == 1000 && back.punchHeavy == 140 && back.boxers.size() == 3 && back.boxer(2) && back.boxer(2)->punchHeavy == 100 && back.boxer(3)->health == 0 &&
		!back.boxer(3)->openingPunch && back.boxer(1)->openingPunch && !back.boxer(4));
	for (size_t n = 0; n < bytes.size(); ++n) {
		std::vector<uint8_t> cut(bytes.begin(), bytes.begin() + n);
		Boxing x;
		CHECK(!parseBoxing(cut.empty() ? nullptr : cut.data(), cut.size(), x, error) && x.boxers.empty() && x.health == 0);
	}
	{
		std::vector<uint8_t> more = bytes;
		more.push_back(0);
		Boxing x;
		CHECK(!parseBoxing(more.data(), more.size(), x, error));
		Data fight;
		CHECK(!parse(bytes.data(), bytes.size(), fight, error)); // (not a fight file)
	}
	auto refused = [&](void (*damage)(Boxing &)) {
		Boxing x = boxing();
		damage(x);
		const std::vector<uint8_t> w = writeBoxing(x);
		Boxing y;
		return !parseBoxing(w.data(), w.size(), y, error);
	};
	CHECK(refused([](Boxing &x) { x.boxers[1].kind = 1; }));
	CHECK(refused([](Boxing &x) { x.boxers[0].block = 101; }));
	CHECK(refused([](Boxing &x) { x.boxers[0].playedX = 60; }));
	CHECK(refused([](Boxing &x) { x.boxers[0].opponentX = 140; }));
	CHECK(refused([](Boxing &x) { x.boxers[2].ringHi = 84; }));
	CHECK(refused([](Boxing &x) { x.health = 0; }));
	CHECK(refused([](Boxing &x) { x.boxers.clear(); }));
	CHECK(!refused([](Boxing &x) { x.boxers[0].playedX = x.boxers[0].opponentX = 0; }));
	{
		std::vector<uint8_t> w = bytes;
		w[16 + 1 + 35] = 4; // (the first boxer's flags (after its kind and seventeen numbers): none but 1 and 2)
		Boxing y;
		CHECK(!parseBoxing(w.data(), w.size(), y, error));
	}
	for (size_t n = 4; n < bytes.size(); ++n) {
		std::vector<uint8_t> w = bytes;
		w[n] ^= 0xFF;
		Boxing x;
		if (parseBoxing(w.data(), w.size(), x, error)) CHECK(x.valid());
	}
	std::puts("PASS: the boxing file read and written, every cut and damaged one refused");
}

// (The scripts' rules again, written as they run, step by step, apart from
// the module's: each draw where its script makes it.)
struct Scripts {
	Boxing u; Boxer x; Draws d;
	int v193, v194, v195, v196, v213, v214, v201, v202, v218 = 0, v192, attack = 0, px, ox, side, result = 0;
	bool first = true;
	Scripts(const Boxing &b, const Boxer &k, int health, uint32_t seed) : u(b), x(k), d(seed) {
		v193 = v194 = health; v195 = v196 = k.health; v213 = b.punchLight; v214 = b.punchHeavy; v201 = k.punchLight; v202 = k.punchHeavy;
		v192 = k.openingAttack ? 1 : 0; px = k.playedX; ox = k.opponentX; side = ox > px ? 8 : -8;
		if (k.openingPunch) turn(9);
		else s37(0);
		first = false;
	}
	void s37(int v191) {
		const bool now = first && v192;
		bool go = now;
		if (!now) { v192 = 7; if (v218 >= x.hitsBack) { v218 = 0; ox = ring(ox - (-side)); } else go = d.upTo(100) < x.attack; }
		if (go) s39(v191);
	}
	void s39(int v191) {
		if (apart() > 32) { ox = ring(ox + (-side)); v192 = 7; return; }
		const int l1 = d.upTo(1);
		attack = v191 == 6 ? (l1 ? 11 : 10) : v191 == 7 ? (l1 ? 11 : 9) : v191 == 8 ? (l1 ? 9 : 10) : 9;
		s43(x.attackCost); v192 = 12;
	}
	int apart() const { return side > 0 ? ox - px : px - ox; }
	void s42(int n) { n = n ? n : 1; v194 -= n; if (v194 < 0) { v194 = 0; v193 -= n; } if (v193 < 0) v193 = 0; }
	void s43(int n) { n = n ? n : 1; v196 -= n; if (v196 < 0) { v196 = 0; v195 -= n; } if (v195 < 0) v195 = 0; }
	int ring(int at) const { if (at < x.ringLo) at += 8; if (at > x.ringHi) at -= 8; return at; }
	void turn(int key) {
		int v191 = key;
		if (apart() > 32 && key >= 9 && key <= 11) v191 = 17;
		if (apart() < 32) v191 = 16;
		if (v191 == 16) px = ring(px - side);
		else if (v191 == 17) px = ring(px + side);
		else if (v191 <= 8) s42(u.blockCost);
		else {
			s42(u.punchCost);
			const int r = d.upTo(100);
			if (v192 >= 9 && v192 <= 12 ? r <= x.blockInAttack : r <= x.block) { v192 = v191 - 3; s43(x.blockCost); attack = 0; }
			if (apart() <= 32) {
				if (v192 == v191 - 3) { s43(v213); v218 = 0; } else { s43(v214); ++v218; if (d.upTo(100) > x.combo) attack = 0; }
				v213 = v214 = 1;
				if (!v195 && !v196) { result = 1; return; }
			}
		}
		if (attack) {
			const int height = attack;
			v192 = 7; attack = 0;
			if (apart() <= 32) {
				if (v191 == height - 3) s42(v201); else { s42(v202); v218 = 0; }
				v201 = v202 = 1;
				if (!v193 && !v194) { result = 2; return; }
			}
		} else {
			s37(v191);
		}
		auto up = [](int &v, int most) { if (v < most) v += most / 4 ? most / 4 : 1; if (v > most) v = most; };
		up(v213, u.punchLight); up(v214, u.punchHeavy); up(v201, x.punchLight); up(v202, x.punchHeavy);
		if (v196 < v195) v196 += x.regen;
		if (v196 > v195) v196 = v195;
		if (v194 < v193) v194 += u.regen;
		if (v194 > v193) v194 = v193;
	}
	bool same(const Bout &b) const {
		return b.playedHealth() == v193 && b.playedBuffer() == v194 && b.opponentHealth() == v195 && b.opponentBuffer() == v196 && b.winding() == attack &&
			b.distance() == apart() && (int)b.result() == result;
	}
};

static void testBoutRules() {
	const Boxing u = boxing();
	Bout b;
	// (Always blocking, never attacking: every punch blocked at its height,
	// the light charge dealt; his block's cost and the punch's; a tick.)
	CHECK(b.start(u, boxerOf(100, 100, 0, 100, 99), 1000, 3) && !b.over() && b.turns() == 0 && b.distance() == 32);
	CHECK(b.moves() == std::vector<int>({6, 7, 8, 9, 10, 11, 16}));
	CHECK(b.play(Bout::kPunchLow) && b.round().reaction == 8 && !b.round().landed && b.round().dealt == 20 && b.round().attack == 0 && b.round().turn == 0);
	CHECK(b.opponentBuffer() == 700 - 11 - 20 + 8 && b.playedBuffer() == 1000 - 30 + 10 && b.playedHealth() == 1000 && b.draws() == 3);
	// (Both charges at 1, a quarter back each tick: 1 + 5, the heavy's 1 + 35.)
	CHECK(b.play(Bout::kPunchHigh) && b.round().dealt == 6);
	CHECK(b.play(Bout::kBlockHigh) && b.play(Bout::kBlockHigh) && b.play(Bout::kBlockHigh) && b.play(Bout::kPunchHigh) && b.round().dealt == 20);
	CHECK(!b.play(Bout::kStepIn) && !b.play(0) && !b.play(12) && b.turns() == 6);
	// (Never reacting but at a draw of 0; at rest he guards the middle: the
	// middle punch blocked, the high one lands (the heavy charge); landed,
	// the hits counted, and at `hitsBack` he steps back: out of reach, the
	// punches are the step in.)
	uint32_t seed = 1;
	auto fresh = [&](const Boxer &x) {
		for (;; ++seed) { Draws d(seed); if (d.upTo(100) > 0 && d.upTo(100) > 0 && d.upTo(100) > 0 && d.upTo(100) > 0) break; }
		return b.start(u, x, 1000, seed);
	};
	CHECK(fresh(boxerOf(0, 0, 0, 100, 1)));
	CHECK(b.play(Bout::kPunchMiddle) && !b.round().landed && b.round().reaction == 0 && b.round().dealt == 20);
	CHECK(b.play(Bout::kPunchHigh) && b.round().landed && b.round().dealt == 36 && b.round().turn == Bout::kStepBack && b.distance() == 40 && b.opponentX() == 180);
	CHECK(b.moves() == std::vector<int>({6, 7, 8, 17, 16}) && !b.play(Bout::kPunchHigh) && b.play(Bout::kStepIn) && b.distance() == 32 && b.playedX() == 148);
	// (Closer than 32 only the step back; at the ring's end, a step undone.)
	{
		Boxer x = boxerOf(0, 0, 0, 100, 99);
		x.playedX = 84; x.opponentX = 104;
		CHECK(b.start(u, x, 1000, 1) && b.moves() == std::vector<int>({16}) && b.play(Bout::kStepBack) && b.playedX() == 84 && b.distance() == 20);
		x.playedX = 200; x.opponentX = 176; // (he stands to the left)
		CHECK(b.start(u, x, 1000, 1) && b.distance() == 24 && b.play(Bout::kStepBack) && b.playedX() == 208 && b.distance() == 32);
	}
	// (Always attacking: an attack begun is answered a turn on; blocked at
	// its height, his light charge; else his heavy one.)
	{
		Boxer x = boxerOf(0, 0, 100, 100, 99);
		bool blockedOnce = false, takenOnce = false;
		for (uint32_t s = 1; s < 200 && !(blockedOnce && takenOnce); ++s) {
			if (!b.start(u, x, 1000, s) || !b.winding() || !b.play(Bout::kBlockHigh) || !b.play(Bout::kBlockMiddle) || b.round().turn != 12) continue;
			const int height = b.winding(), before = b.playedBuffer();
			CHECK((height == 11 || height == 9) && b.stance() == 12);
			const bool block = s % 2;
			CHECK(b.play(block ? height - 3 : Bout::kBlockHigh) && b.round().attack == height);
			// (His charges at 1 after the opening attack landed, two ticks since: 1 + 1 + 1, 1 + 12 + 12.)
			if (block) { CHECK(b.round().blocked && b.round().taken == 3); blockedOnce = true; }
			else if (height != 9) { CHECK(!b.round().blocked && b.round().taken == 25 && b.playedBuffer() == before - 10 - 25 + 10); takenOnce = true; }
		}
		CHECK(blockedOnce && takenOnce);
		// (The height drawn against the one played's guard.)
		std::set<int> heights[4];
		for (uint32_t s = 1; s < 400; ++s)
			for (int m = 0; m < 4; ++m)
				if (b.start(u, x, 1000, s) && b.play(Bout::kBlockHigh) && b.play(m == 3 ? Bout::kStepBack : 6 + m) && b.round().turn == 12) heights[m].insert(b.winding());
		CHECK(heights[0] == std::set<int>({10, 11}) && heights[1] == std::set<int>({9, 11}) && heights[2] == std::set<int>({9, 10}));
		// (Stepped back while it winds: out of reach, it lands on nothing.)
		CHECK(heights[3].empty());
		bool missed = false;
		for (uint32_t s = 1; s < 200 && !missed; ++s)
			if (b.start(u, x, 1000, s) && b.winding() == 9 && b.play(Bout::kStepBack)) { CHECK(b.round().attack == 0 && b.round().taken == 0 && b.distance() == 40); missed = true; }
		CHECK(missed);
	}
	// (Damage off the buffer, then all of it off the health; never below 0;
	// health 0 and buffer 0: won at the next punch's hit, even blocked.)
	{
		Boxer x = boxerOf(100, 100, 0, 100, 99);
		x.health = 10;
		CHECK(b.start(u, x, 1000, 7) && b.play(Bout::kPunchHigh) && b.opponentBuffer() == 0 && b.opponentHealth() == 0 && b.result() == Bout::kWon && b.over() && b.moves().empty());
		// (25: his block's 11 off the buffer, then the punch's 20 past it all
		// off the health; the tick's regen within it.)
		x.health = 25;
		CHECK(b.start(u, x, 1000, 7) && b.play(Bout::kPunchHigh) && b.opponentHealth() == 5 && b.opponentBuffer() == 5 && !b.over());
		CHECK(b.start(u, boxing().boxers[2], 1000, 7) && b.turns() == 0 && b.play(Bout::kBlockHigh) && !b.over() && b.play(Bout::kPunchHigh) && b.result() == Bout::kWon);
	}
	// (Lost: the one played at 0 and 0 as his attack lands.)
	{
		Boxer x = boxerOf(0, 0, 100, 100, 99);
		bool lost = false;
		for (uint32_t s = 1; s < 100 && !lost; ++s) {
			if (!b.start(u, x, 30, s)) continue;
			for (int t = 0; t < 60 && !b.over(); ++t) b.play(Bout::kPunchHigh);
			lost = b.result() == Bout::kLost && b.playedHealth() == 0 && b.playedBuffer() == 0;
		}
		CHECK(lost);
	}
	// (The opening punch: played at its start; a reaction to it, or an
	// opening attack, has his first turn attack at once.)
	{
		Boxer x = boxerOf(100, 100, 0, 100, 99);
		x.openingPunch = true;
		CHECK(b.start(u, x, 1000, 5) && b.turns() == 1 && b.round().move == 9 && b.round().reaction == 6 && b.round().turn == 12 && b.winding() == 9);
		x.openingPunch = false; x.openingAttack = true;
		CHECK(b.start(u, x, 1000, 5) && b.turns() == 0 && b.round().turn == 12 && b.winding() == 9 && b.draws() == 1);
		CHECK(b.play(Bout::kBlockHigh) && b.round().blocked && b.round().taken == 5 && b.round().turn == 0 && !b.winding());
	}
	// (Every kind, a thousand bouts of random moves, turn for turn as the
	// scripts run.)
	int won = 0, lost = 0, mismatched = 0;
	for (uint32_t s = 1; s <= 1000; ++s) {
		const Boxer &x = u.boxers[s % 3];
		Scripts ref(u, x, 400 + s % 600, s);
		Draws moves(s * 7 + 1);
		if (!b.start(u, x, 400 + s % 600, s) || !ref.same(b)) { ++mismatched; continue; }
		for (int t = 0; t < 400 && !b.over(); ++t) {
			const std::vector<int> m = b.moves();
			const int move = m[moves.upTo((int)m.size() - 1)];
			ref.turn(move);
			if (!b.play(move) || !ref.same(b)) { if (!mismatched) std::printf("(seed %u turn %d move %d: %d %d %d %d %d %d against %d %d %d %d %d %d)\n", s, t, move, b.playedHealth(), b.playedBuffer(), b.opponentHealth(), b.opponentBuffer(), b.winding(), b.distance(), ref.v193, ref.v194, ref.v195, ref.v196, ref.attack, ref.apart()); ++mismatched; break; }
		}
		won += b.result() == Bout::kWon; lost += b.result() == Bout::kLost;
	}
	CHECK(!mismatched && won > 100 && lost > 0);
	std::printf("PASS: bouts as the scripts play them (%d won, %d lost of 1000 random)\n", won, lost);
}

// (The same seed, the same bout, each in a thread of its own; the bridge's
// the module's.)
// (From 0427 a bout timed as scripts 35 to 46 time it: 6 ticks a frame.)
static void testBoutTimed() {
	const Boxing u = boxing();
	// (The file: a timed boxer's ticks after its flags; none with flag 4 and
	// 0 ticks, nor more than 60.)
	{
		Boxing t = u;
		t.boxers[1].ticks = 6;
		const std::vector<uint8_t> bytes = writeBoxing(t);
		Boxing back;
		std::string error;
		CHECK(bytes.size() == writeBoxing(u).size() + 1 && parseBoxing(bytes.data(), bytes.size(), back, error) && back.boxers[1].ticks == 6 && !back.boxers[0].ticks && writeBoxing(back) == bytes);
		std::vector<uint8_t> zero = bytes;
		const size_t at = 4 + 12 + 1 + (1 + 2 * 17 + 1) + (1 + 2 * 17); // (the second boxer's flags, its ticks after)
		CHECK(zero[at] == (4 | 1) && zero[at + 1] == 6);
		zero[at + 1] = 0;
		CHECK(!parseBoxing(zero.data(), zero.size(), back, error));
		zero[at + 1] = 61;
		CHECK(!parseBoxing(zero.data(), zero.size(), back, error));
		zero.erase(zero.begin() + at + 1);
		zero[at] = 1;
		CHECK(parseBoxing(zero.data(), zero.size(), back, error) && !back.boxers[1].ticks);
	}
	Bout b;
	auto timed = [](Boxer x) { x.ticks = 6; return x; };
	auto quick = [&](Boxer x) { x.windUp = 12; return timed(x); };
	// (Never attacking, always blocking: frame 0 its middle block (10);
	// a block's turn till 36 looks again, no tick of 46 in it (the turn's
	// would have given 10 back); a wait, 10 frames, 46's tick at frame 10.)
	CHECK(b.start(u, timed(boxerOf(100, 100, 0, 100, 99)), 1000, 3) && b.timed() && b.frame() == 0 && b.playedBuffer() == 990 && b.playedMove() == Bout::kBlockMiddle);
	CHECK(b.moves() == std::vector<int>({6, 7, 8, 9, 10, 11, 16, 18}));
	CHECK(b.play(Bout::kBlockHigh) && b.round().frames == 3 && b.frame() == 3 && b.playedBuffer() == 980);
	CHECK(b.play(Bout::kWait) && b.round().move == Bout::kWait && b.round().frames == 10 && b.frame() == 13 && b.playedBuffer() == 990);
	// (A punch: 3 frames, blocked at its height, the light charge (20); its
	// hit begins 44 again: 1 + 5 three frames on, as the next punch lands.)
	CHECK(b.play(Bout::kPunchHigh) && b.round().frames == 3 && b.round().reaction == 6 && b.round().dealt == 20 && b.opponentBuffer() == 700 - 11 - 20);
	CHECK(b.play(Bout::kPunchLow) && b.round().dealt == 6 && b.play(Bout::kPunchLow) && b.round().dealt == 6);
	CHECK(b.play(Bout::kWait) && b.play(Bout::kPunchLow) && b.round().dealt == 20);
	// (A step: 6 frames, 8 on.)
	CHECK(b.play(Bout::kStepBack) && b.round().frames == 6 && b.distance() == 40 && b.moves() == std::vector<int>({6, 7, 8, 17, 16, 18}));
	// (Always attacking: begun at frame 0 against 191's middle block; out
	// two frames on (12 ticks), landing on the third. Blocked at its height
	// as 36 next looks: his light charge (5); waited for: his heavy (50),
	// the wait over as it lands.)
	{
		const Boxer x = quick(boxerOf(0, 0, 100, 100, 99));
		bool blocked = false, taken = false;
		for (uint32_t s = 1; s < 100 && !(blocked && taken); ++s) {
			if (!b.start(u, x, 1000, s) || b.round().turn != 12) continue;
			const int h = b.winding();
			if (h != 9 && h != 11) { CHECK(false); break; }
			if (s % 2) {
				CHECK(b.play(h - 3) && b.round().attack == h && b.round().blocked && b.round().taken == 5 && b.frame() == 3 && !b.winding());
				blocked = true;
			} else {
				CHECK(b.play(Bout::kWait) && b.round().frames == 3 && b.round().attack == h && !b.round().blocked && b.round().taken == 50 && b.playedBuffer() == 940);
				taken = true;
			}
		}
		CHECK(blocked && taken);
	}
	// (A punch thrown as his is out (192 his punch's height): its 40 lands
	// his on the one played (50), then 39's own (his charge at 1): neither
	// side's punch on him; his next begun the frame after (its cost again).)
	{
		uint32_t seed = 1;
		for (;; ++seed) { Draws d(seed); if (d.upTo(100) < 100 && (d.upTo(1), d.upTo(100) > 0)) break; }
		CHECK(b.start(u, quick(boxerOf(0, 0, 100, 100, 99)), 1000, seed) && b.winding() && b.play(Bout::kPunchHigh));
		CHECK(!b.round().landed && !b.round().dealt && b.round().taken == 1 && b.playedBuffer() == 1000 - 10 - 30 - 50 - 1 && b.opponentBuffer() == 700 - 30 - 30 && b.winding() && b.frame() == 4);
	}
	// (A fight that the turns lose and the frames win: his block 88 at rest
	// and 24 in his attack, his regen 28 every 10 frames (a turn's, every
	// turn), attacking at 32 a frame. Waiting, and punching at his height as
	// he winds up, wins; only blocking, never.)
	Boxer hard = boxerOf(88, 24, 32, 100, 10);
	hard.health = 1000; hard.windUp = 12; hard.punchLight = 20; hard.punchHeavy = 70; hard.attackCost = 30; hard.blockCost = 10; hard.regen = 28;
	hard.ringLo = 34; hard.ringHi = 220; hard.playedX = 123; hard.opponentX = 155;
	auto fight = [&](const Boxer &x, bool punch, long &frames) {
		int won = 0;
		frames = 0;
		for (uint32_t s = 1; s <= 200; ++s) {
			b.start(u, x, 1000, s);
			const int idle = x.ticks ? Bout::kWait : Bout::kBlockMiddle;
			for (int t = 0; t < 5000 && !b.over(); ++t) {
				const int w = b.winding();
				int m = w ? (punch ? w : w - 3) : idle;
				if (b.distance() > 32 && m >= 9) m = Bout::kStepIn;
				if (b.distance() < 32) m = Bout::kStepBack;
				if (!b.play(m)) break;
			}
			won += b.result() == Bout::kWon;
			frames += b.frame() + b.turns();
		}
		return won;
	};
	long f1 = 0, f2 = 0, f3 = 0;
	const int timedWon = fight(timed(hard), true, f1), again = fight(timed(hard), true, f2), turnsWon = fight(hard, true, f3), blocking = fight(timed(hard), false, f3);
	CHECK(timedWon >= 180 && timedWon == again && f1 == f2 && f1 == 44486 && turnsWon == 0 && blocking == 0);
	// (The bridge: a timed boxer's ticks, its wait offered, its frames.)
	{
		namespace B = Scummverse::DuelBridge;
		Boxing t = u;
		t.boxers[0] = timed(t.boxers[0]);
		const std::vector<uint8_t> bytes = writeBoxing(t);
		char error[64] = "";
		B::clear();
		CHECK(B::loadBoxing(3, bytes.data(), bytes.size(), error, sizeof(error)) && B::boxer(3, 1, "ticks") == 6 && B::boxer(3, 2, "ticks") == 0);
		int moves[16];
		CHECK(B::boutStart(3, 1, 1000, 5, 0) && B::bout("timed") == 1 && B::bout("guard") == B::kBlockMiddle);
		const int n = B::boutMoves(moves, 16);
		CHECK(n > 0 && moves[n - 1] == B::kWait && B::boutPlay(B::kWait) && B::bout("frames") > 0 && B::bout("frame") == B::bout("frames"));
		CHECK(B::boutStart(3, 2, 1000, 5, 0) && B::bout("timed") == 0 && !B::boutPlay(B::kWait));
		B::boutEnd();
		B::clear();
	}
	std::printf("timed bouts: %d of 200 won, %ld frames and turns; by turns %d; blocking %d\n", timedWon, f1, turnsWon, blocking);
}

static void testBoutBridge() {
	namespace B = Scummverse::DuelBridge;
	const Boxing u = boxing();
	auto play = [&](uint32_t seed, std::vector<int> &out) {
		Bout b;
		b.start(u, u.boxers[1], 1000, seed);
		for (int t = 0; t < 200 && !b.over(); ++t) { b.play(b.moves()[t % b.moves().size()]); out.push_back(b.playedHealth() * 4096 + b.opponentHealth()); }
	};
	std::vector<int> a, c, d;
	std::thread one([&]() { play(42, a); }), two([&]() { play(42, c); });
	one.join(); two.join();
	play(43, d);
	CHECK(a == c && !a.empty() && a != d);
	const std::vector<uint8_t> bytes = writeBoxing(u);
	char error[64] = "";
	B::clear();
	CHECK(!B::boxingLoaded(3) && !B::boutStart(3, 1, 1000, 1, -1) && B::bout("result") == -1 && B::boxer(3, 1, "health") == -1);
	CHECK(B::loadBoxing(3, bytes.data(), bytes.size(), error, sizeof(error)) && B::boxingLoaded(3) && !B::boxingLoaded(4));
	CHECK(B::boxer(3, 0, "punchHeavy") == 140 && B::boxer(3, 2, "punchHeavy") == 100 && B::boxer(3, 1, "openingPunch") == 1 && B::boxer(3, 1, "nothing") == -1 && B::boxer(3, 5, "health") == -1);
	Bout own;
	own.start(u, u.boxers[0], 900, 11);
	CHECK(B::boutStart(3, 1, 900, 11, -1) && B::bout("turns") == 1 && B::bout("move") == 9);
	int moves[16];
	for (int t = 0; t < 300 && !own.over(); ++t) {
		const std::vector<int> m = own.moves();
		const int n = B::boutMoves(moves, 16);
		CHECK(n == (int)m.size() && std::equal(m.begin(), m.end(), moves));
		const int move = m[t % m.size()];
		CHECK(own.play(move) && B::boutPlay(move));
		CHECK(B::bout("playedHealth") == own.playedHealth() && B::bout("opponentBuffer") == own.opponentBuffer() && B::bout("dealt") == own.round().dealt &&
			B::bout("taken") == own.round().taken && B::bout("begun") == own.round().winding && B::bout("result") == (int)own.result());
	}
	CHECK(own.over() && !B::boutPlay(Bout::kStepBack) && B::boutMoves(moves, 16) == 0);
	// (Its opening as the caller has it: none, an attack first.)
	CHECK(B::boutStart(3, 1, 900, 11, 0) && B::bout("turns") == 0 && B::boutStart(3, 1, 900, 11, 2) && B::bout("begun") == 9 && B::bout("winding") == 9);
	CHECK(!B::boutStart(3, 1, 900, 11, 4) && !B::boutStart(3, 1, 0, 11, -1) && B::bout("result") == -1);
	// (Read again damaged under a bout: refused, none kept, the bout ended.)
	std::vector<uint8_t> cut(bytes.begin(), bytes.end() - 1);
	CHECK(B::boutStart(3, 2, 900, 1, -1) && !B::loadBoxing(3, cut.data(), cut.size(), error, sizeof(error)) && *error && !B::boxingLoaded(3) &&
		B::bout("result") == -1 && B::boutMoves(moves, 16) == 0 && !B::boutPlay(Bout::kStepBack));
	CHECK(B::loadBoxing(3, bytes.data(), bytes.size(), error, sizeof(error)) && B::boutStart(3, 2, 900, 1, -1));
	B::boutEnd();
	CHECK(B::bout("result") == -1 && B::boxingLoaded(3));
	// (Built as the export builds it, the same bytes.)
	const int played[6] = {1000, 20, 140, 30, 10, 10};
	B::boxingBegin(played);
	for (const Boxer &x : u.boxers) {
		const int n[18] = {x.kind, x.health, x.windUp, x.block, x.punchLight, x.punchHeavy, x.blockInAttack, x.attackCost, x.blockCost, x.regen, x.other, x.attack,
			x.hitsBack, x.combo, x.ringLo, x.ringHi, x.playedX, x.opponentX};
		B::boxingAdd(n, (x.openingPunch ? 1 : 0) | (x.openingAttack ? 2 : 0));
	}
	std::vector<unsigned char> built(B::boxingWritten(nullptr, 0));
	CHECK(!built.empty() && B::boxingWritten(built.data(), (int)built.size()) == (int)bytes.size() && std::equal(built.begin(), built.end(), bytes.begin()));
	B::boxingBegin(nullptr);
	CHECK(B::boxingWritten(nullptr, 0) == 0);
	B::clear();
	CHECK(!B::boxingLoaded(3));
	std::puts("PASS: the boxing bridge: a file built as the export builds it, its bout the module's, in threads the same");
}

// From 0388 the road's fights (Full Throttle's INSANE): its numbers as
// initvars and its tables have them.
static Road road() {
	Road r;
	r.limit = 80; r.probability = 5; r.playedX = 100; r.enemyX = 250;
	const int w[9][3] = {{20, 80, 135}, {300, 40, 125}, {25, 80, 130}, {40, 40, 125}, {15, 80, 120}, {10, 80, 104}, {10, 40, 104}, {5, 50, 104}, {10, 40, 104}};
	for (int i = 0; i < 9; ++i) { RoadWeapon &x = i < 8 ? r.weapons[i] : r.bare; x.damage = w[i][0]; x.least = w[i][1]; x.most = w[i][2]; }
	const int e[9][2] = {{160, 2}, {250, 3}, {120, 6}, {60, 6}, {100, 0}, {250, 1}, {900, 5}, {60, 7}, {900, 6}};
	for (int i = 0; i < 9; ++i) { r.enemies[i].limit = e[i][0]; r.enemies[i].weapon = e[i][1]; }
	return r;
}

static void testRoadFile() {
	const Road r = road();
	CHECK(r.valid());
	const std::vector<uint8_t> bytes = writeRoad(r);
	CHECK(bytes.size() == 93);
	Road back;
	std::string why;
	CHECK(parseRoad(bytes.data(), bytes.size(), back, why) && writeRoad(back) == bytes && back.weapon(-1).most == 104 && back.weapon(1).damage == 300);
	for (size_t n = 0; n < bytes.size(); ++n) CHECK(!parseRoad(bytes.data(), n, back, why));
	std::vector<uint8_t> more = bytes;
	more.push_back(0);
	CHECK(!parseRoad(more.data(), more.size(), back, why) && why == "more after its end");
	auto refused = [&](void (*change)(Road &)) { Road x = road(); change(x); const std::vector<uint8_t> b = writeRoad(x); Road y; std::string e; return !x.valid() && !parseRoad(b.data(), b.size(), y, e); };
	CHECK(refused([](Road &x) { x.limit = 0; }));
	CHECK(refused([](Road &x) { x.probability = 1; }));
	CHECK(refused([](Road &x) { x.enemyX = x.playedX; }));
	CHECK(refused([](Road &x) { x.weapons[2].least = 131; }));
	CHECK(refused([](Road &x) { x.bare.damage = 0; }));
	CHECK(refused([](Road &x) { x.enemies[4].weapon = 8; }));
	CHECK(refused([](Road &x) { x.enemies[8].limit = 0; }));
	int flips = 0;
	for (size_t n = 0; n < bytes.size(); ++n)
		for (int bit = 0; bit < 8; ++bit) {
			std::vector<uint8_t> b = bytes;
			b[n] ^= 1 << bit;
			Road y;
			if (parseRoad(b.data(), b.size(), y, why)) { CHECK(y.valid() && writeRoad(y) == b); ++flips; }
		}
	CHECK(flips > 0 && flips < (int)bytes.size() * 8);
	std::puts("PASS: the road file read and written, every cut and damaged one refused");
}

// A draw of a list given, each draw's bound kept.
struct Given { std::vector<int> values; size_t at = 0; std::vector<int> asked; };
static int given(void *g, int n) {
	Given *q = (Given *)g;
	q->asked.push_back(n);
	const int v = q->at < q->values.size() ? q->values[q->at++] : 0;
	return v > n ? n : v;
}

static void testRoadFrames() {
	const Road r = road();
	int v[9][9] = {};
	RoadActors a;
	a.ownX = 250; a.otherX = 150; a.ownWeapon = 2; a.otherWeapon = 6;
	RoadFrame f;
	Given g;
	// A first frame: no block runs (each count at its draw), its counts up.
	CHECK(roadFrame(r, 0, v, a, f, given, &g) && g.asked.empty() && f.buttons == 0 && f.cursorX == 0 && !f.swingBlock && v[0][1] == 1 && v[0][3] == 1 && v[0][5] == 1);
	// Then each: its mood (30 more hurt: away but on a 1), its way, its swing.
	a.ownDamage = 40; a.otherDamage = 10; a.otherKicking = true;
	g = Given(); g.values = {0, 3, 2, 1, 0, 4};
	CHECK(roadFrame(r, 0, v, a, f, given, &g));
	CHECK((g.asked == std::vector<int>{4, 9, 4, 4, 9, 4}) && v[0][0] == 0 && v[0][2] == 3 && v[0][4] == 2 && v[0][6] == 2 && f.buttons == 1 && f.swingBlock);
	CHECK(f.cursorX == 101); // (away: within the hand's 104 of him, he to its left)
	// Wanting a fight: into its own reach (the mace's 80 to 130).
	int w[9][9] = {};
	for (int k = 1; k < 7; k += 2) w[0][k] = 1;
	a.ownDamage = a.otherDamage = 0; a.otherKicking = false; a.ownX = 300; a.otherX = 100;
	g = Given(); g.values = {0, 0, 0, 0};
	w[0][0] = 1;
	CHECK(roadFrame(r, 0, w, a, f, given, &g) && w[0][0] == 1 && f.cursorX == -160); // (its edge past 280 after its way's -101)
	a.ownX = 250; w[0][1] = w[0][3] = w[0][5] = 1; w[0][2] = w[0][4] = w[0][6] = 0;
	g = Given(); g.values = {0, 0, 0, 0};
	CHECK(roadFrame(r, 0, w, a, f, given, &g) && f.cursorX == -101 && f.buttons == 0); // (150 apart: past the mace's 130, toward)
	a.ownX = 200; w[0][3] = 1; w[0][4] = 0;
	g = Given();
	CHECK(roadFrame(r, 0, w, a, f, given, &g) && f.cursorX == 0); // (100 apart: within it)
	a.ownX = 150; w[0][1] = w[0][3] = 1; w[0][2] = w[0][4] = 0;
	g = Given();
	CHECK(roadFrame(r, 0, w, a, f, given, &g) && f.cursorX == 101); // (closer than 80: back)
	// Not 30 more hurt: 0 keeps its mood, 1 to 4 want a fight again.
	for (int n = 0; n < 5; ++n) {
		int x[9][9] = {};
		x[n][1] = 1;
		g = Given();
		roadFrame(r, n, x, a, f, given, &g);
		CHECK(x[n][0] == (n ? 1 : 0));
	}
	// Enemy 1 writes enemy 0's swing draws, its own count never cleared.
	int y[9][9] = {};
	y[1][5] = 3;
	g = Given(); g.values = {0, 3};
	roadFrame(r, 1, y, a, f, given, &g);
	CHECK(y[1][5] == 4 && y[0][5] == 0 && y[0][6] == 1 && y[1][6] == 0);
	// Enemy 2's swing back at the other's reach or past it; 0's within it.
	a.ownX = 250; a.otherX = 100; a.otherKicking = true; a.otherWeapon = 6; // (150 apart: past the hand's 104)
	for (int n : {0, 2}) {
		int x[9][9] = {};
		x[n][5] = 1;
		g = Given(); g.values = {0, 0};
		roadFrame(r, n, x, a, f, given, &g);
		CHECK(f.buttons == (n == 2 ? 1 : 0) && g.asked.size() == (n == 2 ? 2u : 1u));
	}
	// Enemy 3 keeping away swings only on its own swing.
	a.ownX = 200; a.otherX = 150;
	for (bool own : {false, true}) {
		int x[9][9] = {};
		x[3][5] = 1;
		a.ownKicking = own;
		g = Given(); g.values = {1, 0};
		roadFrame(r, 3, x, a, f, given, &g);
		CHECK(f.buttons == (own ? 1 : 0) && g.asked.front() == 4);
	}
	// A weapon of -1 swings for its weapon; the special handlers not played.
	a.ownWeapon = -1;
	int z[9][9] = {};
	g = Given();
	CHECK(roadFrame(r, 4, z, a, f, given, &g) && f.buttons == 2);
	for (int n : {-1, 5, 6, 7, 8, 9}) CHECK(!roadFrame(r, n, z, a, f, given, &g));
	std::puts("PASS: the road's handlers a frame at a time, as INSANE has them");
}

static void testBrawlRules() {
	const Road r = road();
	Brawl b;
	CHECK(!b.start(r, 5, 0, 1) && !b.start(r, -1, 0, 1) && b.weapons().empty() && !b.play(6));
	CHECK(b.start(r, 0, 0, 1) && (b.weapons() == std::vector<int>{5, 6}) && !b.play(0) && b.turns() == 0);
	CHECK(b.start(r, 0, 1 | 8, 1) && (b.weapons() == std::vector<int>{0, 3, 5, 6}));
	// A swing goes to its weapon's reach and lands; then the enemy's frames
	// up to its swing's block.
	CHECK(b.play(3) && b.distance() >= 0 && b.round().dealt == 40 && b.enemyDamage() == 40 && b.round().frames >= 2 && b.round().frames <= 64);
	// Every brawl ends; won, the weapon taken once (the 2x4 of enemy 1).
	int won = 0, lost = 0, taken = 0;
	for (uint32_t seed = 1; seed <= 1000; ++seed) {
		const int enemy = (int)(seed % 5);
		Brawl t;
		t.start(r, enemy, seed & 0xF, seed);
		int damage = 0;
		for (int k = 0; k < 400 && !t.over(); ++k) {
			const std::vector<int> ws = t.weapons();
			t.play(ws[(seed + k) % ws.size()]);
			CHECK(t.enemyDamage() >= damage && t.playedDamage() >= 0);
			damage = t.enemyDamage();
		}
		CHECK(t.over());
		if (t.result() == Brawl::kWon) {
			++won;
			CHECK(t.enemyDamage() >= r.enemies[enemy].limit && t.playedDamage() < r.limit);
			const int wpn = r.enemies[enemy].weapon;
			const bool had = (seed & 0xF) >> wpn & 1;
			CHECK(t.round().weaponTaken == (wpn <= 3 && !had) && (t.carried() >> wpn & 1) == (wpn <= 3 || wpn >= 5 || had ? 1u : 0u));
			taken += t.round().weaponTaken;
		} else {
			++lost;
			CHECK(t.result() == Brawl::kLost && t.playedDamage() >= r.limit && t.enemyDamage() < r.enemies[enemy].limit && !t.round().weaponTaken);
		}
	}
	CHECK(won > 0 && lost > 0 && taken > 0);
	std::printf("road brawls: %d won, %d lost, %d weapons taken\n", won, lost, taken);
	// The chainsaw's 300 ends any of them at a swing within its reach.
	Brawl c;
	c.start(r, 1, 2, 9);
	CHECK(c.play(1) && c.result() == Brawl::kWon && c.round().weaponTaken && (c.carried() & 8));
	// Of the other weapons none is taken (postCase10 lifts only those four):
	// an enemy of the wrench's, beaten, leaves it.
	Road wrench = road();
	wrench.enemies[0].weapon = 4;
	Brawl d;
	d.start(wrench, 0, 2, 9);
	CHECK(d.play(1) && d.result() == Brawl::kWon && !d.round().weaponTaken && !(d.carried() & 16));
	std::puts("PASS: the road's fights a turn at a time by their rules");
}

static void testBrawlBridge() {
	namespace B = Scummverse::DuelBridge;
	const Road r = road();
	auto play = [&](uint32_t seed, std::vector<int> &out) {
		Brawl t;
		t.start(r, 2, 0, seed);
		for (int k = 0; k < 300 && !t.over(); ++k) { t.play(k % 2 ? 5 : 6); out.push_back(t.playedDamage() * 4096 + t.enemyDamage()); }
	};
	std::vector<int> a, c, d;
	std::thread one([&]() { play(42, a); }), two([&]() { play(42, c); });
	one.join(); two.join();
	play(43, d);
	CHECK(a == c && !a.empty() && a != d);
	const std::vector<uint8_t> bytes = writeRoad(r);
	char error[64] = "";
	B::clear();
	CHECK(!B::roadLoaded(7) && !B::brawlStart(7, 0, 0, 1) && B::brawl("result") == -1 && B::road(7, "limit", 0) == -1);
	CHECK(B::loadRoad(7, bytes.data(), bytes.size(), error, sizeof(error)) && B::roadLoaded(7) && !B::roadLoaded(3));
	CHECK(B::road(7, "limit", 0) == 80 && B::road(7, "most", -1) == 104 && B::road(7, "damage", 1) == 300 && B::road(7, "enemyLimit", 8) == 900 &&
		B::road(7, "enemyWeapon", 4) == 0 && B::road(7, "nothing", 0) == -1 && B::road(7, "enemyLimit", 9) == -1);
	Brawl own;
	own.start(r, 4, 1, 11);
	CHECK(B::brawlStart(7, 4, 1, 11) && B::brawl("turns") == 0 && B::brawl("carried") == 0x61);
	int ws[8];
	for (int k = 0; k < 300 && !own.over(); ++k) {
		const std::vector<int> w = own.weapons();
		CHECK(B::brawlWeapons(ws, 8) == (int)w.size() && std::equal(w.begin(), w.end(), ws));
		const int pick = w[k % w.size()];
		CHECK(own.play(pick) && B::brawlPlay(pick));
		CHECK(B::brawl("playedDamage") == own.playedDamage() && B::brawl("enemyDamage") == own.enemyDamage() && B::brawl("frames") == own.round().frames &&
			B::brawl("weapon") == pick && B::brawl("distance") == own.distance());
	}
	CHECK(B::brawl("result") == (own.result() == Brawl::kWon ? B::kBoutWon : B::kBoutLost) && !B::brawlPlay(6));
	// A damaged file read under a brawl ends it; the export's bytes are the module's.
	CHECK(B::brawlStart(7, 0, 0, 3) && !B::loadRoad(7, bytes.data(), 10, error, sizeof(error)) && B::brawl("result") == -1 && !B::roadLoaded(7));
	int played[4] = {80, 5, 100, 250}, weapons[27], enemies[18];
	for (int i = 0; i < 9; ++i) { const RoadWeapon &x = r.weapon(i < 8 ? i : -1); weapons[i * 3] = x.damage; weapons[i * 3 + 1] = x.least; weapons[i * 3 + 2] = x.most; }
	for (int i = 0; i < 9; ++i) { enemies[i * 2] = r.enemies[i].limit; enemies[i * 2 + 1] = r.enemies[i].weapon; }
	unsigned char out[128];
	CHECK(B::roadWritten(played, weapons, enemies, out, sizeof(out)) == 93 && std::equal(bytes.begin(), bytes.end(), out));
	enemies[0] = 0;
	CHECK(B::roadWritten(played, weapons, enemies, out, sizeof(out)) == 0);
	// A frame for the export's check is the module's.
	B::loadRoad(7, bytes.data(), bytes.size(), error, sizeof(error));
	int v[9][9] = {}, u[9][9] = {};
	v[0][1] = u[0][1] = v[0][3] = u[0][3] = v[0][5] = u[0][5] = 1;
	const int actors[8] = {40, 0, 250, 150, 2, 6, 0, 1};
	int got[2] = {0, 0};
	Given g1, g2;
	g1.values = g2.values = {0, 3, 2, 1, 0, 4};
	RoadActors x;
	x.ownDamage = 40; x.ownX = 250; x.otherX = 150; x.ownWeapon = 2; x.otherWeapon = 6; x.otherKicking = true;
	RoadFrame f;
	CHECK(B::roadFrameOf(7, 0, v, actors, got, given, &g1) && roadFrame(r, 0, u, x, f, given, &g2) && got[0] == f.buttons && got[1] == f.cursorX &&
		std::equal(&v[0][0], &v[0][0] + 81, &u[0][0]));
	CHECK(!B::roadFrameOf(7, 5, v, actors, got, given, &g1) && !B::roadFrameOf(3, 0, v, actors, got, given, &g1));
	B::clear();
	std::puts("PASS: the road bridge: a file built as the export builds it, its fight the module's, in threads the same");
}


// From 0389 the road ridden.
static Ride ride() {
	Ride r;
	RideRow a;
	a.room = 43; a.object = 215; a.first = 43; a.second = 45;
	RideEnd e;
	e.end = 0; e.room = 130; e.x = 0; e.y = 0; e.facing = 2;
	a.ends.push_back(e);
	e.end = 4; e.room = 45; e.x = 9; e.y = 119;
	RideLeave l;
	l.var = 0x8000 + 288; l.value = 1;
	e.leaves.push_back(l);
	a.ends.push_back(e);
	e = RideEnd(); e.end = 9; e.room = 12; e.x = 156; e.y = 101; e.facing = 2; e.chained = 1;
	a.ends.push_back(e);
	// (From 0451 an end by other gates: the limo's crash from [4] and [6]
	// kept, the fender made touchable in room 144; then the highway's stop
	// again, end 0 under gates 5, after end 9 under gates 0.)
	e = RideEnd(); e.end = 0; e.room = 130; e.gates = 5;
	a.ends.push_back(e);
	e = RideEnd(); e.end = 8; e.room = 45; e.x = 177; e.y = 62; e.gates = 5;
	RideTouch t;
	t.room = 144; t.thing = 648; t.touchable = true;
	e.touches.push_back(t);
	a.ends.push_back(e);
	RideRow b;
	b.room = 12; b.object = 96; b.first = 12; b.second = 12;
	r.rows.push_back(a); r.rows.push_back(b);
	r.names.push_back(std::make_pair(98, std::string("a chain")));
	return r;
}

static void testRideFile() {
	const Ride r = ride();
	CHECK(r.valid());
	const std::vector<uint8_t> bytes = writeRide(r);
	Ride back;
	std::string why;
	CHECK(parseRide(bytes.data(), bytes.size(), back, why) && writeRide(back) == bytes && back.rows.size() == 2 && back.rows[0].ends[1].leaves[0].var == 0x8000 + 288 &&
		back.rows[0].ends[2].chained == 1 && back.rows[0].ends[0].chained == -1 && back.names[0].second == "a chain" &&
		back.rows[0].ends[4].gates == 5 && back.rows[0].ends[4].touches.size() == 1 && back.rows[0].ends[4].touches[0].thing == 648 && back.rows[0].ends[4].touches[0].touchable &&
		!std::memcmp(bytes.data(), "SVR2", 4)); // (from 0451)
	// (From 0451 a file of before, "SVRR": no gates or touches, every end of
	// gates 0, read as it was.)
	{
		Ride old = ride();
		old.rows[0].ends.resize(3);
		std::vector<uint8_t> was = {'S', 'V', 'R', 'R'};
		auto u8 = [&](int v) { was.push_back((uint8_t)v); };
		auto u16 = [&](int v) { u8(v & 0xFF); u8((v >> 8) & 0xFF); };
		u8((int)old.rows.size());
		for (const RideRow &row : old.rows) {
			u16(row.room); u16(row.object); u8(row.first); u8(row.second); u8((int)row.ends.size());
			for (const RideEnd &x : row.ends) {
				u8(x.end); u16(x.room); u16(x.x); u16(x.y); u8(x.facing); u8(x.chained < 0 ? 255 : x.chained); u8((int)x.leaves.size());
				for (const RideLeave &v : x.leaves) { u16(v.var); u16(v.value & 0xFFFF); }
			}
		}
		u8((int)old.names.size());
		for (const auto &n : old.names) { u16(n.first); u8((int)n.second.size()); for (char c : n.second) u8((uint8_t)c); }
		Ride read;
		CHECK(parseRide(was.data(), was.size(), read, why) && read.rows[0].ends.size() == 3 && read.rows[0].ends[1].gates == 0 && read.rows[0].ends[1].leaves.size() == 1 && writeRide(read) == writeRide(old));
	}
	for (size_t n = 0; n < bytes.size(); ++n) CHECK(!parseRide(bytes.data(), n, back, why));
	std::vector<uint8_t> more = bytes;
	more.push_back(0);
	CHECK(!parseRide(more.data(), more.size(), back, why) && why == "more after its end");
	auto refused = [&](void (*change)(Ride &)) { Ride x = ride(); change(x); const std::vector<uint8_t> b = writeRide(x); Ride y; std::string e; return !x.valid() && !parseRide(b.data(), b.size(), y, e); };
	CHECK(refused([](Ride &x) { x.rows.clear(); }));
	CHECK(refused([](Ride &x) { x.rows[0].ends[1].end = 0; })); // (an end twice)
	CHECK(refused([](Ride &x) { std::swap(x.rows[0].ends[0], x.rows[0].ends[1]); })); // (out of order)
	CHECK(refused([](Ride &x) { x.rows[0].ends[2].chained = 2; }));
	CHECK(refused([](Ride &x) { x.rows[0].ends[0].facing = 4; }));
	CHECK(refused([](Ride &x) { x.rows[0].ends[0].room = 0; }));
	CHECK(refused([](Ride &x) { x.rows[1].first = 0; }));
	CHECK(refused([](Ride &x) { x.rows[0].ends[1].leaves[0].var = 0; }));
	CHECK(refused([](Ride &x) { x.names[0].second.clear(); }));
	CHECK(refused([](Ride &x) { x.rows[0].ends[3].gates = 0; })); // (from 0451 gates out of order)
	CHECK(refused([](Ride &x) { x.rows[0].ends[3].gates = 8; }));
	CHECK(refused([](Ride &x) { x.rows[0].ends[4].touches[0].thing = 0; }));
	CHECK(refused([](Ride &x) { x.rows[0].ends[4].touches[0].room = 0; }));
	int flips = 0;
	for (size_t n = 0; n < bytes.size(); ++n)
		for (int bit = 0; bit < 8; ++bit) {
			std::vector<uint8_t> b = bytes;
			b[n] ^= 1 << bit;
			Ride y;
			if (parseRide(b.data(), b.size(), y, why)) { CHECK(y.valid() && writeRide(y) == b); ++flips; }
		}
	CHECK(flips > 0 && flips < (int)bytes.size() * 8);
	std::puts("PASS: the ride file read and written, every cut and damaged one refused");
}

static void testChooseEnemy() {
	int occ[9] = {}, empty[9] = {};
	RoadMet m;
	Given q;
	// (Father Torque first, while never met: no draw.)
	CHECK(chooseEnemy(occ, empty, false, m, &given, &q) == 8 && m.tail == 1 && m.list[1] == 8 && q.asked.empty());
	CHECK(chooseEnemy(occ, empty, true, m, &given, &q) == 8 && empty[8] == 1);
	for (int &o : occ) o = 1;
	empty[8] = 0;
	// (Each draw of 0 to 10, 9 for 6 and 10 for 7.)
	m = RoadMet(); q = Given(); q.values = {3};
	CHECK(chooseEnemy(occ, empty, false, m, &given, &q) == 3 && q.asked == std::vector<int>({10}) && m.tail == 1 && m.list[1] == 3);
	m = RoadMet(); q = Given(); q.values = {9};
	CHECK(chooseEnemy(occ, empty, false, m, &given, &q) == 6);
	m = RoadMet(); q = Given(); q.values = {10};
	CHECK(chooseEnemy(occ, empty, false, m, &given, &q) == 7);
	// (One met, or gone, drawn again.)
	m = RoadMet(); m.tail = 1; m.list[1] = 3; q = Given(); q.values = {3, 4};
	CHECK(chooseEnemy(occ, empty, false, m, &given, &q) == 4 && q.asked.size() == 2 && m.tail == 2 && m.list[2] == 4);
	m = RoadMet(); empty[5] = 1; q = Given(); q.values = {5, 2};
	CHECK(chooseEnemy(occ, empty, false, m, &given, &q) == 2 && q.asked.size() == 2);
	empty[5] = 0;
	// (Thirteen draws met, then the first not met, 0.)
	m = RoadMet(); m.tail = 1; m.list[1] = 3; q = Given(); q.values = std::vector<int>(20, 3);
	CHECK(chooseEnemy(occ, empty, false, m, &given, &q) == 0 && q.asked.size() == 13);
	// (The gone ones let go by their number, as INSANE's index: enemy 0
	// gone lets go of the list's first, 3, which is drawn then.)
	m = RoadMet(); m.tail = 2; m.list[1] = 3; m.list[2] = 4; empty[0] = 1; q = Given(); q.values = {3};
	CHECK(chooseEnemy(occ, empty, false, m, &given, &q) == 3 && m.tail == 2 && m.list[1] == 4 && m.list[2] == 3);
	empty[0] = 0;
	// (Fewer than four not gone: none.)
	int most[9] = {1, 1, 1, 1, 1, 1, 0, 0, 0};
	m = RoadMet(); q = Given();
	CHECK(chooseEnemy(occ, most, false, m, &given, &q) == -1);
	// (Seeded: never one in the list before it but by the thirteen, the
	// list bounded by those not gone less 4.)
	Draws d(77);
	struct D { static int of(void *x, int n) { return ((Draws *)x)->upTo(n); } };
	m = RoadMet();
	int seen[9] = {};
	for (int k = 0; k < 2000; ++k) {
		const RoadMet was = m;
		const int e = chooseEnemy(occ, empty, false, m, &D::of, &d);
		CHECK(e >= 0 && e < 9 && m.tail <= 4);
		bool before = false;
		for (int i = 1; i <= was.tail; ++i) before = before || was.list[i] == e;
		CHECK(!before);
		++seen[e];
	}
	for (int k = 0; k < 9; ++k) CHECK(seen[k] > 0);
	std::puts("PASS: who is met next as INSANE's chooseEnemy draws it");
}

static void testRideBridge() {
	using namespace Scummverse;
	DuelBridge::clear();
	const std::vector<uint8_t> bytes = writeRide(ride());
	char error[64];
	CHECK(!DuelBridge::loadRide(7, bytes.data(), 3, error, sizeof(error)) && !DuelBridge::rideLoaded(7));
	CHECK(DuelBridge::loadRide(7, bytes.data(), bytes.size(), error, sizeof(error)) && DuelBridge::rideLoaded(7) && DuelBridge::rideRows(7) == 2);
	CHECK(DuelBridge::ride(7, 0, -1, "ends") == 5 && DuelBridge::ride(7, 0, 1, "room") == 45 && DuelBridge::ride(7, 0, 1, "y") == 119 && DuelBridge::ride(7, 0, 2, "chained") == 1);
	// (From 0451 an end's gates and touches.)
	CHECK(DuelBridge::ride(7, 0, 4, "gates") == 5 && DuelBridge::ride(7, 0, 4, "touches") == 1 && DuelBridge::ride(7, 0, 1, "gates") == 0 && DuelBridge::ride(7, 0, 1, "touches") == 0);
	{
		int room = 0, thing = 0;
		bool on = false;
		CHECK(DuelBridge::rideTouch(7, 0, 4, 0, room, thing, on) && room == 144 && thing == 648 && on && !DuelBridge::rideTouch(7, 0, 4, 1, room, thing, on) && !DuelBridge::rideTouch(7, 0, 0, 0, room, thing, on));
	}
	CHECK(DuelBridge::ride(7, 0, 5, "room") == -1 && DuelBridge::ride(7, 2, -1, "room") == -1 && DuelBridge::ride(7, 0, -1, "nothing") == -1);
	int var = 0, value = 0;
	CHECK(DuelBridge::rideLeave(7, 0, 1, 0, var, value) && var == 0x8000 + 288 && value == 1 && !DuelBridge::rideLeave(7, 0, 0, 0, var, value));
	CHECK(DuelBridge::rideRowAt(7, 12, 96) == 1 && DuelBridge::rideRowAt(7, 12, 0) == -1 && DuelBridge::rideRowAt(7, 43, 216) == -1);
	char name[16];
	CHECK(DuelBridge::rideName(7, 98, name, sizeof(name)) && std::string(name) == "a chain" && !DuelBridge::rideName(7, 99, name, sizeof(name)));
	// (Who is met: the game's own list; the same seed the same once let go.)
	int occ[9] = {}, empty[9] = {};
	CHECK(DuelBridge::rideEnemy(7, occ, empty, false, 5) == 8);
	for (int &o : occ) o = 1;
	std::vector<int> first, again;
	for (int k = 0; k < 12; ++k) first.push_back(DuelBridge::rideEnemy(7, occ, empty, false, 100 + k));
	int met[12];
	CHECK(DuelBridge::rideMet(7, met, 12) >= 1 && DuelBridge::rideMet(7, met, 12) <= 4);
	DuelBridge::rideMetClear(7);
	CHECK(DuelBridge::rideMet(7, met, 12) == 0);
	const int never[9] = {};
	DuelBridge::rideEnemy(7, never, empty, false, 5);
	for (int k = 0; k < 12; ++k) again.push_back(DuelBridge::rideEnemy(7, occ, empty, false, 100 + k));
	CHECK(first == again);
	// (The export's builder writes the module's bytes.)
	const Ride r = ride();
	DuelBridge::rideBegin();
	for (const RideRow &row : r.rows) {
		DuelBridge::rideRow(row.room, row.object, row.first, row.second);
		for (const RideEnd &e : row.ends) {
			DuelBridge::rideEnd(e.end, e.room, e.x, e.y, e.facing, e.chained, e.gates);
			for (const RideLeave &l : e.leaves) DuelBridge::rideLeaveAdd(l.var, l.value);
			for (const RideTouch &t : e.touches) DuelBridge::rideTouchAdd(t.room, t.thing, t.touchable); // (from 0451)
		}
	}
	for (const auto &n : r.names) DuelBridge::rideNameAdd(n.first, n.second.c_str());
	std::vector<uint8_t> out(DuelBridge::rideWritten(nullptr, 0));
	CHECK(!out.empty() && DuelBridge::rideWritten(out.data(), out.size()) == (int)out.size() && out == bytes);
	DuelBridge::rideBegin();
	CHECK(DuelBridge::rideWritten(nullptr, 0) == 0); // (no rows: not a whole file)
	// (The special enemies by a handler of the general ones, else refused.)
	const std::vector<uint8_t> roadBytes = writeRoad(road());
	CHECK(DuelBridge::loadRoad(7, roadBytes.data(), roadBytes.size(), error, sizeof(error)));
	CHECK(!DuelBridge::brawlStart(7, 5, 0, 9) && !DuelBridge::brawlStart(7, 8, 0, 9, 0) && !DuelBridge::brawlStart(7, 6, 0, 9, 5));
	CHECK(DuelBridge::brawlStart(7, 5, 1u << 1, 9, 0) && DuelBridge::brawlPlay(1) && DuelBridge::brawl("result") == DuelBridge::kBoutWon && DuelBridge::brawl("weaponTaken") == 0);
	// (The nitro's Vulture, 900 past any weapon carried here, by the first
	// Rottwheeler's handler: it swings, he is beaten.)
	CHECK(DuelBridge::brawlStart(7, 6, 0, 9, 0));
	for (int t = 0; t < 500 && DuelBridge::brawl("result") == DuelBridge::kBoutOn; ++t) DuelBridge::brawlPlay(6);
	CHECK(DuelBridge::brawl("result") == DuelBridge::kBoutLost && DuelBridge::brawl("playedDamage") >= 80);
	CHECK(DuelBridge::brawlStart(7, 7, 0, 9, 0));
	for (int t = 0; t < 500 && DuelBridge::brawl("result") == DuelBridge::kBoutOn; ++t) DuelBridge::brawlPlay(6);
	CHECK(DuelBridge::brawl("result") != DuelBridge::kBoutOn && DuelBridge::brawl("weaponTaken") == 0);
	DuelBridge::clear();
	CHECK(!DuelBridge::rideLoaded(7) && DuelBridge::rideMet(7, met, 12) == 0);
	std::puts("PASS: the ride's bridge: its file, who is met, the export's bytes, the special enemies' stand-in");
}

// (From 0426) The biplane: its file, its keys, flights flown.
static FlightRules flightRules() {
	FlightRules r;
	static const int speeds[10] = {0, -900, -700, -300, -100, 0, 100, 300, 700, 900};
	for (int k = 0; k < 10; ++k) r.speeds[k] = speeds[k];
	r.startX = 150; r.startY = 0; r.diveHeading = 9; r.diveUntil = 60; r.wait = 50; r.planesNone = 7;
	r.left = 20; r.top = 20; r.right = 300; r.bottom = 150; r.jitterDraw = 4; r.jitterStep = 100; r.jitterBase = 200; r.sink = 80;
	r.sightStep = 5; r.sightLeast = -50; r.sightMost = 50; r.sightHigh = -50; r.sightLow = 30; r.kill = 1; r.fallen = 190; r.endWait = 60; r.respawn = 40;
	r.spawnAcross = 150; r.spawnDown = 90; r.spawnStep = 2; r.spawnBottom = 190; r.spawnRight = 310; r.hitBox = 18; r.hitsMost = 10;
	return r;
}

static void testFlight() {
	const FlightRules r = flightRules();
	CHECK(r.valid());
	const std::vector<uint8_t> bytes = writeFlight(r);
	CHECK(bytes.size() == 5 + 2 * FlightRules::kNumbers && !std::memcmp(bytes.data(), "SVF1", 4));
	FlightRules back;
	std::string error;
	CHECK(parseFlight(bytes.data(), bytes.size(), back, error) && writeFlight(back) == bytes && back.speeds[1] == -900 && back.hitsMost == 10 && back.sightLeast == -50);
	// (Damaged: its tag, its count, cut short, more after it, its numbers.)
	std::vector<uint8_t> bad = bytes;
	bad[3] = '2';
	CHECK(!parseFlight(bad.data(), bad.size(), back, error) && error == "not a flight file");
	bad = bytes; bad[4] = FlightRules::kNumbers - 1;
	CHECK(!parseFlight(bad.data(), bad.size(), back, error) && error == "its count");
	CHECK(!parseFlight(bytes.data(), bytes.size() - 1, back, error) && error == "cut short");
	bad = bytes; bad.push_back(0);
	CHECK(!parseFlight(bad.data(), bad.size(), back, error) && error == "more after its end");
	FlightRules wrong = r;
	wrong.speeds[5] = 10;
	bad = writeFlight(wrong);
	CHECK(!wrong.valid() && !parseFlight(bad.data(), bad.size(), back, error) && error == "its numbers");
	wrong = r; wrong.kill = wrong.sightStep;
	CHECK(!wrong.valid());
	// (Its keys, as room 70's 203 sets the heading: 7 up and left, 3 down
	// and right; none past 1 to 9, level.)
	static const int across[10] = {5, 1, 5, 9, 1, 5, 9, 1, 5, 9}, down[10] = {5, 9, 9, 9, 5, 5, 5, 1, 1, 1};
	for (int k = 0; k <= 9; ++k) CHECK(Flight::across(k) == across[k] && Flight::down(k) == down[k]);
	CHECK(Flight::across(10) == 5 && Flight::down(-1) == 5);
	// (Flown: the same seed, the same flight; the planes between those left
	// and shot; crashed only past its hits, won only with none left; a key
	// out of 1 to 9 refused; none once over.)
	int won = 0, crashed = 0;
	long frames = 0, shots = 0, hits = 0;
	for (uint32_t seed = 1; seed <= 120; ++seed) {
		Flight a, b;
		CHECK(a.start(r, 3, seed) && b.start(r, 3, seed) && !a.over() && a.planesLeft() == 3 && a.frames() > r.wait);
		CHECK(!a.play(0) && !a.play(10));
		for (int t = 0; t < 4000 && !a.over(); ++t) {
			int x, y, ex, ey;
			a.where(x, y, ex, ey);
			const int key = (ey < y - 8 ? 7 : ey > y + 8 ? 1 : 4) + (ex < x - 8 ? 0 : ex > x + 8 ? 2 : 1);
			CHECK(a.play(key) && b.play(key));
		}
		CHECK(a.over() && a.result() == b.result() && a.frames() == b.frames() && a.shot() == b.shot() && a.hits() == b.hits());
		CHECK(a.shot() + a.planesLeft() == 3 && (a.result() == Flight::kCrashed) == (a.hits() > r.hitsMost) && (a.result() == Flight::kWon) == (a.planesLeft() == 0));
		CHECK(!a.play(5));
		won += a.result() == Flight::kWon; crashed += a.result() == Flight::kCrashed;
		frames += a.frames(); shots += a.shot(); hits += a.hits();
	}
	CHECK(won > 0 && crashed > 0);
	// (As these rules fly them, frame for frame: the sums of the 120.)
	CHECK(won == 9 && crashed == 111 && frames == 24376 && shots == 80 && hits == 1289);
	Flight none;
	CHECK(none.start(r, 0, 9) && none.planesLeft() == r.planesNone);
	CHECK(!none.start(wrong, 3, 9) && none.over());
	// (Its bridge: a file loaded, damaged refused, a flight under way by
	// name; the export's bytes the file's.)
	using namespace Scummverse::DuelBridge;
	char why[64] = "";
	CHECK(!loadFlight(5, bad.data(), bad.size(), why, sizeof(why)) && !std::strcmp(why, "its numbers") && !flightLoaded(5));
	CHECK(loadFlight(5, bytes.data(), bytes.size(), why, sizeof(why)) && flightLoaded(5) && !flightStart(6, 3, 1) && flight("result") == -1);
	CHECK(flightStart(5, 3, 17) && flight("result") == kFlightOn && flight("planesLeft") == 3 && flight("hitsMost") == 10 && flight("turns") == 0 && flight("nothing") == -1);
	CHECK(flightPlay(5) && flight("turns") == 1 && !flightPlay(0));
	flightEnd();
	CHECK(flight("result") == -1 && !flightPlay(5));
	int numbers[kFlightNumbers];
	FlightRules copy = r;
	for (int k = 0; k < kFlightNumbers; ++k) numbers[k] = *copy.number(k);
	unsigned char out[256];
	const int size = flightWritten(numbers, out, sizeof(out));
	CHECK(size == (int)bytes.size() && !std::memcmp(out, bytes.data(), size) && flightWritten(numbers, out, 4) == size && !flightWritten(nullptr, out, sizeof(out)));
	numbers[5] = 3;
	CHECK(!flightWritten(numbers, out, sizeof(out)));
	std::puts("PASS: the biplane's flight: its file, its keys, flights flown a turn at a time, its bridge");
}

// ---- From 0476 The Curse's sword fights (numbers of its shape, made up
// here as its scripts have them; no game text) ----
static Swords swords() {
	Swords s;
	s.insults = 32; s.comebacks = 16; s.rivalFirst = 17; s.stockFrom = 33; s.giveUp = 35; s.repeat = 36; s.oneIn = 13;
	s.target = 3; s.rivalTarget = 5; s.easyTarget = 3; s.rivalKnows = 10; s.bonus = 4; s.bonusMost = 15; s.rivalShip = 7;
	s.startInsults = {1, 2, 33, 34}; s.easyInsults = {3, 4}; s.startComebacks = {1, 33, 34, 35, 36};
	const int knows[] = {4, 4, 8, 8, 10, 12, 0};
	for (int k = 1; k <= 7; ++k) { SwordShip x; x.ship = k; x.actor = k == 7 ? 2 : k + 2; x.knows = knows[k - 1]; x.color = 10 + k; x.costume = 254 + k; s.ships.push_back(x); }
	auto line = [&](int kind, int which, int speaker, const std::string &t) { Line l; l.kind = kind; l.which = which; l.speaker = speaker; l.text = t; s.lines.push_back(l); };
	for (int n = 1; n <= 34; ++n) line(kSwordInsult, n, kSpeakerPlayed, "i" + std::to_string(n));
	for (int c : {1, 2, 3, 16, 34, 35, 36}) line(kSwordComeback, c, kSpeakerPlayed, "c" + std::to_string(c));
	for (int v = 1; v <= 5; ++v) line(kSwordWrong, 2 * 8 + v, kSpeakerPlayed, "w" + std::to_string(v));
	for (int k = 1; k <= 7; ++k) {
		line(kSwordSays, k * 64 + (k == 7 ? 17 : 1), kSpeakerOpponent, "s");
		for (int v = 0; v < 4; ++v) line(kSwordLaugh, k * 8 + v, kSpeakerOpponent, "l" + std::to_string(v));
		for (int v = 0; v < 3; ++v) line(kSwordBlank, k * 8 + v, kSpeakerOpponent, "b" + std::to_string(v));
		line(kSwordRivalHeard, k, kSpeakerOpponent, "h1"); line(kSwordRivalHeard, k, kSpeakerOpponent, "h2");
	}
	return s;
}

static void testSwordsFile() {
	const Swords s = swords();
	CHECK(s.valid());
	const std::vector<uint8_t> bytes = writeSwords(s);
	Swords back;
	std::string why;
	CHECK(parseSwords(bytes.data(), bytes.size(), back, why));
	CHECK(writeSwords(back) == bytes && back.ships.size() == 7 && back.lines.size() == s.lines.size() && back.startComebacks == s.startComebacks);
	CHECK(back.variants(kSwordLaugh, 3) == 4 && back.variants(kSwordBlank, 3) == 3 && back.said(kSwordRivalHeard, 4).size() == 2 && back.ship(7)->actor == 2);
	// (Damaged: cut short, more after, not one, rules out of shape, a line of
	// no ship, a stock comeback's variant 0; each refused, none kept.)
	for (size_t cut = 0; cut < bytes.size(); cut += 7) { Swords x; CHECK(!parseSwords(bytes.data(), cut, x, why) && x.ships.empty()); }
	std::vector<uint8_t> more = bytes; more.push_back(0);
	CHECK(!parseSwords(more.data(), more.size(), back, why));
	std::vector<uint8_t> other = bytes; other[3] = '2';
	CHECK(!parseSwords(other.data(), other.size(), back, why));
	Swords bad = s; bad.comebacks = 15; CHECK(!bad.valid());
	bad = s; bad.rivalShip = 8; CHECK(!bad.valid());
	bad = s; bad.startComebacks.push_back(20); CHECK(!bad.valid());
	bad = s; bad.giveUp = bad.repeat; CHECK(!bad.valid());
	bad = s; bad.ships[2].knows = 17; CHECK(!bad.valid());
	bad = s; bad.lines[0].kind = kSwordSays; bad.lines[0].which = 9 * 64 + 1;
	std::vector<uint8_t> b2 = writeSwords(bad); CHECK(!parseSwords(b2.data(), b2.size(), back, why));
	bad = s; bad.lines[0].kind = kSwordWrong; bad.lines[0].which = 2 * 8;
	b2 = writeSwords(bad); CHECK(!parseSwords(b2.data(), b2.size(), back, why));
	std::puts("PASS: the sword fights' file read and written, damaged ones refused");
}

static void testSwordRules() {
	const Swords s = swords();
	// (Its start: the lists learned, the captain's insults drawn among its own.)
	for (int ship = 1; ship <= 7; ++ship)
		for (int easy = 0; easy < 2; ++easy)
			for (int bonus = 0; bonus < 2; ++bonus)
				for (uint32_t seed = 1; seed < 40; ++seed) {
					SwordFight f;
					SwordKnown k;
					CHECK(f.start(s, ship, easy, bonus, k, seed));
					CHECK(k.insult(1) && k.insult(2) && k.insult(33) && k.insult(34) && k.insult(3) == (easy != 0) && k.comeback(1) && k.comeback(36) && !k.comeback(2));
					const bool rival = ship == 7;
					int known = 0;
					for (int n = 1; n < 64; ++n) if (f.knows(n)) { ++known; CHECK(rival ? n >= 17 && n <= 32 : n >= 1 && n <= 16); }
					const int want = rival ? 10 : std::min(s.ship(ship)->knows + (bonus ? 4 : 0), 15);
					CHECK(known == want);
					CHECK(f.target() == (rival && !easy ? 5 : 3) && f.turn() == (rival ? SwordFight::kOpponentInsults : SwordFight::kPlayerInsults));
				}
	SwordFight none;
	SwordKnown k0;
	CHECK(!none.start(s, 9, false, false, k0, 1) && none.turn() == SwordFight::kOver);
	// (The one played insults a pirate: a stock insult laughed at, the point
	// the captain's, its turn; then it insults, heard and learned; the right
	// comeback the one played's point and turn.)
	{
		SwordFight f;
		SwordKnown k;
		CHECK(f.start(s, 3, false, false, k, 77));
		int kind, which;
		std::vector<int> listed = f.insults(k);
		CHECK((listed == std::vector<int>{1, 2, 33, 34}));
		CHECK(f.insult(33, k, kind, which) == SwordFight::kOpponentPoint && kind == kSwordLaugh && which / 8 == 3 && which % 8 < 4 && f.opponentScore() == 1);
		CHECK(f.insult(1, k, kind, which) == SwordFight::kNone); // (not its turn)
		CHECK(f.turn() == SwordFight::kOpponentInsults);
		const int n = f.opponentInsult(k);
		CHECK(n >= 1 && n <= 16 && f.knows(n) && k.insult(n) && f.right() == n && f.variant() >= 1 && f.variant() <= 5);
		std::vector<int> c = f.comebacks(k);
		CHECK((c == std::vector<int>{1, 33, 34, 35, 36}));
		CHECK(f.answer(2, k) == SwordFight::kNone); // (not listed)
		CHECK(f.answer(36, k) == SwordFight::kRepeated && f.insultNow() == n && f.opponentScore() == 1);
		k.learnComeback(n);
		CHECK(f.answer(n, k) == SwordFight::kPlayerPoint && f.playerScore() == 1 && f.turn() == SwordFight::kPlayerInsults);
		// (An insult it heard this fight is not listed.)
		listed = f.insults(k);
		CHECK(std::find(listed.begin(), listed.end(), n) == listed.end() && std::find(listed.begin(), listed.end(), 33) == listed.end());
	}
	// (Known insults answered and the comeback learned; unknown ones a blank,
	// the one played's point; the rival's, the first time, its pair; given up.)
	{
		int answered = 0, blanks = 0, heard = 0, learnedNew = 0;
		for (uint32_t seed = 1; seed < 200; ++seed) {
			SwordFight f;
			SwordKnown k;
			k.learnInsult(20); k.learnInsult(21);
			for (int n = 1; n <= 16; ++n) k.learnInsult(n);
			CHECK(f.start(s, 6, false, false, k, seed));
			int kind, which, heardHere = 0;
			while (f.turn() == SwordFight::kPlayerInsults) {
				const std::vector<int> listed = f.insults(k);
				int n = listed.front();
				for (int m : listed) if (m >= 2 && m <= 16 && (seed % 2 || !k.comeback(m))) { n = m; break; }
				for (int m : listed) if (m >= 17 && m <= 32 && seed % 3 == 0) { n = m; break; }
				const bool knew = f.knows(n), had = k.comeback(n);
				const SwordFight::Result r = f.insult(n, k, kind, which);
				if (n >= 17 && n <= 32) { CHECK(r == SwordFight::kPlayerPoint && (kind == kSwordRivalHeard ? (++heard, ++heardHere, which == 6) : kind == kSwordBlank) && heardHere <= 1); continue; }
				if (knew) { ++answered; learnedNew += !had; CHECK(r == SwordFight::kOpponentPoint && kind == kSwordAnswers && which == 6 * 64 + n && k.comeback(n)); }
				else { ++blanks; CHECK(r == SwordFight::kPlayerPoint && kind == kSwordBlank && which / 8 == 6 && which % 8 < 3 && k.comeback(n) == had); }
			}
			CHECK(f.playerScore() <= 3 && f.opponentScore() <= 3);
			if (!f.over()) {
				CHECK(f.opponentInsult(k) > 0);
				CHECK(f.answer(35, k) == SwordFight::kGaveUp && f.over() && !f.playerWon() && f.gaveUp() && f.turn() == SwordFight::kOver);
			}
		}
		CHECK(answered > 0 && blanks > 0 && heard > 0 && heard < 200 && learnedNew > 0);
	}
	// (A pirate prefers an insult used by neither side while one is left.)
	{
		int checked = 0;
		for (uint32_t seed = 1; seed < 300; ++seed) {
			SwordFight f;
			SwordKnown k;
			for (int n = 1; n <= 16; ++n) k.learnInsult(n);
			CHECK(f.start(s, 1, false, false, k, seed));
			int used = 0, kind, which;
			for (int n = 1; n <= 16 && !used; ++n) if (f.knows(n)) used = n;
			if (f.insult(used, k, kind, which) != SwordFight::kOpponentPoint) continue;
			const int n = f.opponentInsult(k);
			CHECK(n != used && f.knows(n));
			++checked;
		}
		CHECK(checked > 100);
	}
	// (The rival: it always insults, its comeback its number less 16; to 5,
	// 3 easy; every fight played at random ends, its scores within target.)
	for (int ship = 1; ship <= 7; ++ship)
		for (uint32_t seed = 1; seed < 150; ++seed) {
			SwordFight f, g;
			SwordKnown k, kg;
			Draws pick(seed * 7 + 1);
			CHECK(f.start(s, ship, seed % 2, seed % 3, k, seed) && g.start(s, ship, seed % 2, seed % 3, kg, seed));
			int exchanges = 0, kind, which;
			while (!f.over() && exchanges < 100) {
				++exchanges;
				if (f.turn() == SwordFight::kOpponentInsults) {
					const int n = f.opponentInsult(k);
					CHECK(n > 0 && n == g.opponentInsult(kg));
					if (ship == 7) CHECK(n >= 17 && f.right() == n - 16 && f.turn() == SwordFight::kOpponentInsults);
					std::vector<int> c = f.comebacks(k);
					c.erase(std::remove(c.begin(), c.end(), 35), c.end());
					c.erase(std::remove(c.begin(), c.end(), 36), c.end());
					const int chosen = c[pick.upTo((int)c.size() - 1)];
					const SwordFight::Result r = f.answer(chosen, k);
					CHECK(r == g.answer(chosen, kg) && r == (chosen == f.right() || (chosen == n - (ship == 7 ? 16 : 0)) ? SwordFight::kPlayerPoint : SwordFight::kOpponentPoint));
					if (r == SwordFight::kPlayerPoint && ship != 7) CHECK(f.turn() == SwordFight::kPlayerInsults || f.over());
					if (pick.upTo(2) == 0) k.learnComeback(n <= 16 ? n : n - 16), kg = k; // (learned meanwhile, as the arrays may be)
				} else {
					CHECK(ship != 7);
					const std::vector<int> listed = f.insults(k);
					CHECK(!listed.empty());
					const int n = listed[pick.upTo((int)listed.size() - 1)];
					int gk, gw;
					CHECK(f.insult(n, k, kind, which) == g.insult(n, kg, gk, gw) && kind == gk && which == gw);
				}
				CHECK(f.playerScore() <= f.target() && f.opponentScore() <= f.target());
			}
			CHECK(f.over() && exchanges < 100 && (f.playerScore() == f.target()) != (f.opponentScore() == f.target()) && f.playerWon() == (f.playerScore() == f.target()));
			CHECK(f.draws() == g.draws());
		}
	std::puts("PASS: the sword fights by The Curse's rules: its start, the captain's insults, answers, learning, the rival, seeds");
}

static void testSwordBridge() {
	namespace DuelBridge = Scummverse::DuelBridge;
	const std::vector<uint8_t> bytes = writeSwords(swords());
	char error[64];
	CHECK(!DuelBridge::swordsLoaded(9) && !DuelBridge::loadSwords(9, bytes.data(), 3, error, sizeof(error)) && error[0]);
	CHECK(DuelBridge::loadSwords(9, bytes.data(), bytes.size(), error, sizeof(error)) && DuelBridge::swordsLoaded(9));
	CHECK(DuelBridge::swords(9, "insults") == 32 && DuelBridge::swords(9, "rivalShip") == 7 && DuelBridge::swords(9, "repeat") == 36 && DuelBridge::swords(9, "nothing") == -1);
	CHECK(DuelBridge::swords(9, "actor", 7) == 2 && DuelBridge::swords(9, "knows", 6) == 12 && DuelBridge::swords(9, "actor", 8) == -1 && DuelBridge::swords(8, "insults") == -1);
	CHECK(DuelBridge::swordLines(9, kSwordRivalHeard, 2) == 2 && DuelBridge::swordVariants(9, kSwordLaugh, 2) == 4);
	int speaker, color;
	char text[8];
	CHECK(DuelBridge::swordLine(9, kSwordComeback, 16, 0, speaker, color, text, sizeof(text)) && !std::strcmp(text, "c16") && speaker == kSpeakerPlayed && color == -1);
	CHECK(!DuelBridge::swordLine(9, kSwordComeback, 16, 1, speaker, color, text, sizeof(text)));
	unsigned long long insults = 0, comebacks = 0;
	CHECK(DuelBridge::sword("own") == -1 && DuelBridge::swordTurn() == DuelBridge::kOver);
	CHECK(!DuelBridge::swordStart(9, 8, false, false, insults, comebacks, 5) && !DuelBridge::swordStart(4, 1, false, false, insults, comebacks, 5));
	CHECK(DuelBridge::swordStart(9, 7, true, false, insults, comebacks, 5) && (insults >> 3 & 1) && (comebacks >> 33 & 1));
	CHECK(DuelBridge::sword("rival") == 1 && DuelBridge::sword("target") == 3 && DuelBridge::swordTurn() == DuelBridge::kOpponentInsults);
	int list[64];
	while (DuelBridge::swordTurn() == DuelBridge::kOpponentInsults) {
		const int n = DuelBridge::swordOpponentInsult(insults, comebacks);
		CHECK(n >= 17 && (insults >> n & 1) && DuelBridge::sword("insult") == n && DuelBridge::sword("right") == n - 16);
		comebacks |= 1ULL << (n - 16);
		const int c = DuelBridge::swordComebacks(insults, comebacks, list, 64);
		CHECK(c > 0 && std::find(list, list + c, n - 16) != list + c);
		CHECK(DuelBridge::swordAnswer(n - 16, insults, comebacks) == DuelBridge::kPlayerPoint);
	}
	CHECK(DuelBridge::sword("won") == 1 && DuelBridge::sword("own") == 3 && DuelBridge::sword("theirs") == 0 && DuelBridge::sword("over") == 1);
	// (A pirate: the one played's list and insult through the bridge.)
	CHECK(DuelBridge::swordStart(9, 1, false, false, insults, comebacks, 6) && DuelBridge::swordTurn() == DuelBridge::kPlayerInsults);
	const int n = DuelBridge::swordInsults(insults, comebacks, list, 64);
	CHECK(n >= 4 && list[n - 1] == 34);
	int kind, which;
	CHECK(DuelBridge::swordInsult(34, insults, comebacks, kind, which) == DuelBridge::kOpponentPoint && kind == kSwordLaugh && which / 8 == 1);
	// (The export's: built, written, read back; none begun, none.)
	const Swords s = swords();
	const int numbers[14] = {s.insults, s.comebacks, s.rivalFirst, s.stockFrom, s.giveUp, s.repeat, s.oneIn, s.target, s.rivalTarget, s.easyTarget, s.rivalKnows, s.bonus, s.bonusMost, s.rivalShip};
	const int si[] = {1, 2, 33, 34, 0}, ei[] = {3, 4, 0}, sc[] = {1, 33, 34, 35, 36, 0};
	CHECK(DuelBridge::swordsWritten(nullptr, 0) == 0);
	DuelBridge::swordsBegin(numbers, si, ei, sc);
	for (const SwordShip &x : s.ships) DuelBridge::swordsShip(x.ship, x.actor, x.knows, x.color, x.costume);
	for (const Line &l : s.lines) DuelBridge::swordsLine(l.kind, l.which, l.speaker, l.color, l.text.c_str());
	std::vector<uint8_t> out(DuelBridge::swordsWritten(nullptr, 0));
	CHECK(!out.empty() && DuelBridge::swordsWritten(out.data(), (int)out.size()) == (int)out.size() && out == bytes);
	DuelBridge::swordsShip(9, 1, 1, 1, 1);
	CHECK(DuelBridge::swordsWritten(nullptr, 0) == 0); // (not a whole file: a ninth ship)
	DuelBridge::clear();
	CHECK(!DuelBridge::swordsLoaded(9) && DuelBridge::swordTurn() == DuelBridge::kOver);
	std::puts("PASS: the sword fights' bridge: its file, its numbers and lines, a fight, the export's bytes");
}

int main() {
	testFile();
	testBridge();
	testMaster();
	testPirate();
	testLearning();
	testSeeds();
	testBoxingFile();
	testBoutRules();
	testBoutBridge();
	testBoutTimed();
	testRoadFile();
	testRoadFrames();
	testBrawlRules();
	testBrawlBridge();
	testRideFile();
	testChooseEnemy();
	testRideBridge();
	testFlight();
	testSwordsFile();
	testSwordRules();
	testSwordBridge();
	if (failures) { std::printf("%d failed\n", failures); return 1; }
	std::puts("PASS: insult sword fighting");
	return 0;
}
