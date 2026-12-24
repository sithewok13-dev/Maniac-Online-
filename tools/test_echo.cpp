// Scummverse: The Curse of Monkey Island's banjo challenge by its own rules
// (common/scummverse_duel_echo.h, from 0503): the echo file read and
// written (damaged ones refused), its rounds, notes, wrong notes and clock
// as its global scripts 213 to 217 and room 25's local scripts 2004 and
// 2011 to 2013 play them (numbers of their shape; its lines made up here,
// no game text).
// Build: c++ -std=c++11 -Wall -Wextra -Werror -fsanitize=address,undefined
//   -Iengine tools/test_echo.cpp engine/common/scummverse_duel_echo.cpp -lpthread
// (and with -fsanitize=thread).
#include "common/scummverse_duel_echo.h"
#include "common/scummverse_duel_echo_engine.h"

#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

using namespace Scummverse::Duel;
namespace EB = Scummverse::EchoBridge;

// (Its scripts' numbers: five strings, rounds from 3 to 5 with a clock of
// 60, or to 4 with 75 easy; lines made up.)
static Echo file() {
	Echo e;
	e.frameTicks = 5; e.strings = 5; e.firstRound = 3;
	e.normal.lastRound = 5; e.normal.clock = 60;
	e.easy.lastRound = 4; e.easy.clock = 75;
	e.lines[EB::kLineAgain] = "again (made up)"; e.lines[EB::kLineNotNow] = "not now (made up)";
	return e;
}

static void testFile() {
	const Echo e = file();
	assert(e.valid());
	const std::vector<uint8_t> b = writeEcho(e);
	assert(b.size() == 4 + 3 + 6 + 2 + e.lines[0].size() + e.lines[1].size());
	Echo g; std::string why;
	assert(parseEcho(b.data(), b.size(), g, why));
	assert(g.frameTicks == 5 && g.strings == 5 && g.firstRound == 3 && g.normal.lastRound == 5 && g.normal.clock == 60 && g.easy.lastRound == 4 && g.easy.clock == 75);
	assert(g.lines[0] == e.lines[0] && g.lines[1] == e.lines[1] && writeEcho(g) == b);
	// Damaged: cut short, more after, not its tag, its numbers out of range.
	assert(!parseEcho(b.data(), b.size() - 1, g, why) && why == "cut short");
	std::vector<uint8_t> more = b; more.push_back(0);
	assert(!parseEcho(more.data(), more.size(), g, why) && why == "more after its end");
	std::vector<uint8_t> tag = b; tag[3] = '2';
	assert(!parseEcho(tag.data(), tag.size(), g, why));
	assert(!parseEcho(nullptr, 0, g, why));
	for (int at : {4, 5, 7, 8, 10}) {
		std::vector<uint8_t> bad = b; bad[at] = 0; // (no ticks, no strings, a last round 0 under the first, no clock)
		if (at == 8) { bad[8] = 0; bad[9] = 0; }
		assert(!parseEcho(bad.data(), bad.size(), g, why) && g.strings == 0);
	}
	Echo noLine = e; noLine.lines[1].clear();
	assert(!noLine.valid());
	std::printf("echo file: ok\n");
}

// (Every note right, at once: won after its rounds; each round's notes as
// many as the round + 1.)
static void testRounds() {
	const Echo e = file();
	for (int easy = 0; easy < 2; ++easy) {
		EchoGame g;
		assert(g.start(e, easy != 0, 7) && !g.over() && g.round() == 3 && g.rounds() == (easy ? 2 : 3) && g.listening());
		assert(g.clockMost() == (easy ? 75 : 60));
		std::vector<int> perRound;
		for (int guard = 0; guard < 20 && !g.over(); ++guard) {
			assert(g.listening() && !g.play(1) && g.heard() && !g.listening() && !g.heard());
			perRound.push_back(g.notes());
			const int round = g.round();
			std::vector<int> these;
			for (int k = 0; k < g.notes(); ++k) these.push_back(g.note(k));
			for (int k = 0; k < (int)these.size(); ++k) {
				assert(these[k] >= 1 && these[k] <= 5);
				assert(g.play(these[k]));
				if (k + 1 < perRound.back()) assert(g.echoed() == k + 1 && g.round() == round && !g.over());
			}
		}
		assert(g.result() == EB::kWon);
		assert(perRound == (easy ? std::vector<int>{4, 5} : std::vector<int>{4, 5, 6}));
		// (Each round draws the last round + 1 notes, as 2004 does.)
		assert(g.draws() == (int)perRound.size() * ((easy ? 4 : 5) + 1));
		assert(!g.play(1) && !g.heard());
	}
	std::printf("echo rounds: ok\n");
}

// (A wrong note loses at once, the first, a middle or the last.)
static void testWrong() {
	const Echo e = file();
	for (int at = 0; at < 4; ++at) {
		EchoGame g;
		assert(g.start(e, false, 11 + at) && g.heard());
		for (int k = 0; k < at; ++k) assert(g.play(g.note(k)));
		const int wrong = g.note(at) % 5 + 1;
		assert(wrong != g.note(at) && g.play(wrong) && g.result() == EB::kWrongNote && g.over() && g.echoed() == at);
		assert(!g.play(1));
	}
	// (Out of range: not taken.)
	EchoGame g;
	assert(g.start(e, false, 3) && g.heard() && !g.play(0) && !g.play(6) && !g.over());
	std::printf("echo wrong notes: ok\n");
}

// (The clock: at its 688's frames still on, the next frame lost; begun
// again by each note; not running while notes are told.)
static void testClock() {
	const Echo e = file();
	for (int easy = 0; easy < 2; ++easy) {
		const int most = easy ? 75 : 60;
		EchoGame g;
		assert(g.start(e, easy != 0, 5));
		g.frames(500);
		assert(!g.over() && g.clock() == 0); // (told: no clock)
		assert(g.heard());
		g.frames(most);
		assert(!g.over() && g.clock() == most);
		g.frames(1);
		assert(g.result() == EB::kTimedOut);
		// (A note just in time begins it again.)
		assert(g.start(e, easy != 0, 5) && g.heard());
		g.frames(most);
		assert(g.play(g.note(0)) && g.clock() == 0 && !g.over());
		g.frames(most);
		assert(!g.over());
		{
			std::vector<int> rest;
			for (int k = 1; k < g.notes(); ++k) rest.push_back(g.note(k));
			for (int n : rest) assert(g.play(n));
		}
		// (The round over: the next told, no clock until heard.)
		assert(g.listening() && g.round() == 4 && g.echoed() == 0);
		g.frames(most + 10);
		assert(!g.over() && g.heard());
		g.frames(most + 1);
		assert(g.result() == EB::kTimedOut);
	}
	std::printf("echo clock: ok\n");
}

// (The draws: the same seed the same notes; another, others; each round's
// afresh.)
static void testDraws() {
	const Echo e = file();
	auto notesOf = [&](uint32_t seed, int rounds) {
		EchoGame g;
		g.start(e, false, seed);
		std::vector<int> all;
		for (int r = 0; r < rounds && !g.over(); ++r) {
			g.heard();
			std::vector<int> these;
			for (int k = 0; k < g.notes(); ++k) these.push_back(g.note(k));
			all.insert(all.end(), these.begin(), these.end());
			for (int n : these) g.play(n);
		}
		return all;
	};
	assert(notesOf(42, 3) == notesOf(42, 3));
	int differ = 0;
	for (uint32_t s = 1; s < 20; ++s) differ += notesOf(s, 1) != notesOf(s + 100, 1);
	assert(differ >= 15);
	// (Rounds 2 and 3 not round 1's notes again, as a fresh draw.)
	int fresh = 0;
	for (uint32_t s = 1; s < 20; ++s) {
		const std::vector<int> a = notesOf(s, 2);
		fresh += !std::equal(a.begin(), a.begin() + 4, a.begin() + 4);
	}
	assert(fresh >= 15);
	// (Every string drawn over many.)
	int seen[6] = {};
	for (uint32_t s = 1; s < 50; ++s) for (int n : notesOf(s, 1)) ++seen[n];
	for (int k = 1; k <= 5; ++k) assert(seen[k] > 0);
	assert(seen[0] == 0);
	EchoDraws d(9);
	for (int k = 0; k < 200; ++k) { const int n = d.range(1, 5); assert(n >= 1 && n <= 5); }
	assert(d.range(4, 4) == 4);
	std::printf("echo draws: ok\n");
}

static void testBridge() {
	const std::vector<uint8_t> b = writeEcho(file());
	char err[64];
	assert(!EB::load(9, b.data(), 3, err, sizeof(err)) && !EB::loaded(9));
	assert(EB::load(9, b.data(), b.size(), err, sizeof(err)) && EB::loaded(9));
	assert(EB::number(9, "frameTicks") == 5 && EB::number(9, "strings") == 5 && EB::number(9, "firstRound") == 3 && EB::number(9, "lastRound") == 5 &&
		EB::number(9, "clock") == 60 && EB::number(9, "easyLastRound") == 4 && EB::number(9, "easyClock") == 75 && EB::number(9, "nope") == -1 && EB::number(8, "clock") == -1);
	char text[64];
	assert(EB::line(9, EB::kLineAgain, text, sizeof(text)) && !std::strcmp(text, "again (made up)") && !EB::line(9, 2, text, sizeof(text)) && !EB::line(8, 0, text, sizeof(text)));
	assert(EB::state("result") == -1 && !EB::play(1) && !EB::begin(8, false, 1));
	assert(EB::begin(9, true, 3) && EB::state("result") == EB::kOn && EB::state("rounds") == 2 && EB::state("roundIndex") == 1 && EB::state("notes") == 4 && EB::state("listening") == 1);
	assert(EB::state("clockMost") == 75 && EB::note(0) >= 1 && EB::note(4) == -1 && !EB::play(EB::note(0)));
	assert(EB::heard() && EB::state("listening") == 0);
	EB::frames(10);
	assert(EB::state("clock") == 10);
	for (int r = 0; r < 2; ++r) {
		if (r) assert(EB::heard());
		std::vector<int> these;
		for (int k = 0; k < EB::state("notes"); ++k) these.push_back(EB::note(k));
		for (int v : these) assert(EB::play(v));
	}
	assert(EB::state("result") == EB::kWon);
	EB::end();
	assert(EB::state("result") == -1 && !EB::heard());
	// The export's side: what it builds, written and read back.
	const int numbers[7] = {5, 5, 3, 5, 60, 4, 75};
	EB::writeBegin(numbers);
	assert(EB::written(nullptr, 0) < 0); // (no lines yet)
	EB::writeLine(EB::kLineAgain, "a");
	EB::writeLine(EB::kLineNotNow, "b");
	const int n = EB::written(nullptr, 0);
	std::vector<unsigned char> out(n);
	assert(EB::written(out.data(), n) == n);
	assert(EB::load(10, out.data(), out.size(), err, sizeof(err)) && EB::number(10, "easyClock") == 75 && EB::line(10, EB::kLineNotNow, text, sizeof(text)) && !std::strcmp(text, "b"));
	// Threads (TSan): the bridge's lock.
	std::thread t1([&]() { for (int k = 0; k < 200; ++k) EB::number(9, "clock"); });
	std::thread t2([&]() { for (int k = 0; k < 50; ++k) { EB::begin(9, false, k + 1); EB::heard(); EB::play(EB::note(0)); EB::frames(3); EB::end(); } });
	t1.join(); t2.join();
	EB::clear();
	assert(!EB::loaded(9));
	std::printf("echo bridge: ok\n");
}

int main() {
	testFile();
	testRounds();
	testWrong();
	testClock();
	testDraws();
	testBridge();
	std::printf("test_echo: all passed\n");
	return 0;
}
