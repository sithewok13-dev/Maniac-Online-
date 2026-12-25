// SPDX-License-Identifier: GPL-3.0-or-later
// The end scene file (common/scummverse_endscene.h, from 0628a), without any
// game: written by the bridge as the export writes it, read back the same;
// every malformed file refused. Plain C++:
//   g++ -std=c++11 -Iengine -fsanitize=address,undefined tools/test_endscene.cpp engine/common/scummverse_endscene.cpp
#include "common/scummverse_endscene.h"
#include "common/scummverse_endscene_engine.h"

#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>

using namespace Scummverse;

static std::vector<unsigned char> made() {
	namespace B = EndSceneBridge;
	B::begin();
	const int limbs[3] = {0, 7, 0xFFFF};
	B::room(0, 2, 392);
	B::actor(0, 12, 87, 555, 106, 0, 270, 2, limbs, 3);
	B::object(0, 157, 1);
	B::actor(12, 12, 87, 540, 106, 0, 270, 2, limbs, 3);
	B::room(300, 23, 312);
	B::room(300, 23, 312); // (the same room again: one in turn)
	B::camera(320, 300);
	B::text(400, 5, 160, 160, "abc");
	B::text(500, 5, 160, 160, "");
	B::actor(520, 12, 0, 0, 0, 0, 0, 0, nullptr, 0);
	B::room(600, 34, 464);
	B::room(900, 2, 160);
	B::end(1200, 2, 115);
	const int n = B::written(nullptr, 0);
	assert(n > 12);
	std::vector<unsigned char> b(n);
	assert(B::written(b.data(), n) == n && B::written(b.data(), n - 1) == n);
	return b;
}

int main() {
	namespace B = EndSceneBridge;
	const std::vector<unsigned char> b = made();
	// Read back as written: its rooms in turn, its end, its kinds.
	EndScene::Scene s;
	assert(EndScene::parse(b.data(), b.size(), s));
	assert(s.length == 1200 && s.events.size() == 13);
	const std::vector<int> r = EndScene::rooms(s);
	assert((r == std::vector<int>{2, 23, 34, 2}));
	assert(s.events[1].kind == EndScene::kActor && s.events[1].costume == 87 && s.events[1].x == 555 && s.events[1].facing == 270 && s.events[1].limbs.size() == 3 && s.events[1].limbs[2] == 0xFFFF);
	assert(s.events[7].kind == EndScene::kText && s.events[7].text == "abc" && s.events[7].color == 5 && s.events[8].text.empty());
	assert(s.events[2].kind == EndScene::kObject && s.events[2].object == 157 && s.events[2].picture == 1);
	assert(B::read(b.data(), (int)b.size()) && B::eventCount() == 13 && B::length() == 1200);
	int rooms[8], room = 0, verbs = 0;
	assert(B::rooms(rooms, 8) == 4 && rooms[0] == 2 && rooms[1] == 23 && rooms[2] == 34 && rooms[3] == 2 && B::rooms(rooms, 2) == 4);
	assert(B::ending(room, verbs) && room == 2 && verbs == 115);
	assert(B::countOf(EndScene::kActor) == 3 && B::countOf(EndScene::kRoom) == 5 && B::countOf(EndScene::kText) == 2 && B::countOf(EndScene::kEnd) == 1);
	// Written again from what was read: the same bytes.
	std::vector<unsigned char> again(EndScene::write(s, nullptr, 0));
	EndScene::write(s, again.data(), again.size());
	assert(again == b);
	printf("PASS: an end scene file written and read back the same (its rooms in turn 2, 23, 34, 2; its end in room 2 with verb script 115)\n");
	// Malformed: refused, and nothing read then.
	assert(!EndScene::parse(nullptr, 0, s) && !B::read(b.data(), 0) && B::eventCount() == 0 && !B::ending(room, verbs));
	for (size_t cut = 0; cut < b.size(); ++cut) assert(!EndScene::parse(b.data(), cut, s)); // (every shorter file)
	std::vector<unsigned char> bad = b;
	bad[3] = '2';
	assert(!EndScene::parse(bad.data(), bad.size(), s)); // (not "SVE1")
	bad = b; bad.push_back(0);
	assert(!EndScene::parse(bad.data(), bad.size(), s)); // (bytes after its end)
	bad = b; bad[4] = 0x10; bad[5] = 0; bad[6] = 0; bad[7] = 0;
	assert(!EndScene::parse(bad.data(), bad.size(), s)); // (an event past its length)
	bad = b; bad[12 + 4] = 9;
	assert(!EndScene::parse(bad.data(), bad.size(), s)); // (a kind it has not)
	// (Ticks going back.)
	{
		B::begin(); B::room(10, 2, 0); B::room(5, 23, 0); B::end(20, 2, 115);
		std::vector<unsigned char> back(B::written(nullptr, 0));
		B::written(back.data(), (int)back.size());
		assert(!EndScene::parse(back.data(), back.size(), s));
	}
	// (No end, or an event after it.)
	{
		B::begin(); B::room(10, 2, 0);
		std::vector<unsigned char> open(B::written(nullptr, 0));
		B::written(open.data(), (int)open.size());
		assert(!EndScene::parse(open.data(), open.size(), s));
		B::begin(); B::room(10, 2, 0); B::end(20, 2, 115); B::room(20, 23, 0);
		std::vector<unsigned char> past(B::written(nullptr, 0));
		B::written(past.data(), (int)past.size());
		assert(!EndScene::parse(past.data(), past.size(), s));
	}
	// (Too many limbs.)
	{
		EndScene::Scene t;
		t.length = 1;
		EndScene::Event e; e.kind = EndScene::kActor; e.limbs.assign(EndScene::kMostLimbs + 1, 0); t.events.push_back(e);
		EndScene::Event x; x.tick = 1; x.kind = EndScene::kEnd; t.events.push_back(x);
		std::vector<unsigned char> many(EndScene::write(t, nullptr, 0));
		EndScene::write(t, many.data(), many.size());
		assert(!EndScene::parse(many.data(), many.size(), s));
	}
	printf("PASS: a malformed end scene file refused (cut short, not SVE1, more after its end, past its length, an unknown kind, ticks back, no end or more after it, too many limbs)\n");
	return 0;
}
