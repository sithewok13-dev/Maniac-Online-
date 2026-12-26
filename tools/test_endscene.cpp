// SPDX-License-Identifier: GPL-3.0-or-later
// The end scene file (common/scummverse_endscene.h, from 0628a), without any
// game: written by the bridge as the export writes it, read back the same;
// every malformed file refused. Plain C++:
//   g++ -std=c++11 -Iengine -fsanitize=address,undefined tools/test_endscene.cpp engine/common/scummverse_endscene.cpp engine/common/scummverse_world.cpp
// (from 0628c the world's too: its character files read by its parseSprite)
#include "common/scummverse_endscene.h"
#include "common/scummverse_endscene_engine.h"
#include "common/scummverse_world.h"

#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>

using namespace Scummverse;

static std::vector<unsigned char> made() {
	namespace B = EndSceneBridge;
	B::begin();
	const int limbs[3] = {0, 7, 0xFFFF};
	unsigned char palette[768];
	for (int k = 0; k < 768; ++k) palette[k] = (unsigned char)(k * 7);
	const unsigned char pixels[6] = {1, 2, 3, 4, 5, 6}, mask[6] = {1, 1, 0, 1, 1, 1}, other[6] = {1, 2, 3, 4, 5, 7};
	const int still = B::image(-1, -3, 2, 3, pixels, mask);
	assert(still == 0 && B::image(-1, -3, 2, 3, pixels, mask) == 0 && B::image(-1, -3, 2, 3, other, mask) == 1 && B::image(-1, -3, 3, 2, pixels, mask) == 2);
	assert(B::image(0, 0, 0, 3, pixels, mask) == -1 && B::image(0, 0, 2, 3, nullptr, mask) == -1 && B::image(0, 0, 1025, 1, pixels, mask) == -1);
	B::room(0, 2, 392, palette);
	B::actor(0, 12, 87, 555, 106, 0, 270, 2, limbs, 3, still);
	B::object(0, 157, 1);
	B::actor(12, 12, 87, 540, 106, 0, 270, 2, limbs, 3, 1);
	B::room(300, 23, 312);
	B::room(300, 23, 312); // (the same room again: one in turn)
	B::camera(320, 300);
	B::text(400, 5, 160, 160, "abc");
	B::text(500, 5, 160, 160, "");
	B::actor(520, 12, 0, 0, 0, 0, 0, 0, nullptr, 0, 1); // (gone: no image, whatever is asked)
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
	assert(s.version == 2 && s.length == 1200 && s.events.size() == 13 && s.images.size() == 3);
	assert(s.events[0].palette.size() == 768 && s.events[0].palette[1] == 7 && s.events[0].palette[767] == (unsigned char)(767 * 7) && s.events[4].palette.size() == 768 && !s.events[4].palette[5]);
	assert(s.events[1].image == 0 && s.events[3].image == 1 && s.events[9].costume == 0 && s.events[9].image == EndScene::kNoImage);
	assert(s.images[0].dx == -1 && s.images[0].dy == -3 && s.images[0].width == 2 && s.images[0].height == 3 && s.images[0].pixels[5] == 6 && s.images[0].mask[2] == 0 && s.images[1].pixels[5] == 7 && s.images[2].width == 3);
	const std::vector<int> r = EndScene::rooms(s);
	assert((r == std::vector<int>{2, 23, 34, 2}));
	assert(s.events[1].kind == EndScene::kActor && s.events[1].costume == 87 && s.events[1].x == 555 && s.events[1].facing == 270 && s.events[1].limbs.size() == 3 && s.events[1].limbs[2] == 0xFFFF);
	assert(s.events[7].kind == EndScene::kText && s.events[7].text == "abc" && s.events[7].color == 5 && s.events[8].text.empty());
	assert(s.events[2].kind == EndScene::kObject && s.events[2].object == 157 && s.events[2].picture == 1);
	assert(B::read(b.data(), (int)b.size()) && B::eventCount() == 13 && B::length() == 1200 && B::version() == 2 && B::imageCount() == 3 && B::actorsWithoutImage() == 0 && B::costumesWithoutImage() == 0 && B::roomsWithoutPalette() == 4); // (rooms after the first given none)
	int rooms[8], room = 0, verbs = 0;
	assert(B::rooms(rooms, 8) == 4 && rooms[0] == 2 && rooms[1] == 23 && rooms[2] == 34 && rooms[3] == 2 && B::rooms(rooms, 2) == 4);
	assert(B::ending(room, verbs) && room == 2 && verbs == 115);
	assert(B::countOf(EndScene::kActor) == 3 && B::countOf(EndScene::kRoom) == 5 && B::countOf(EndScene::kText) == 2 && B::countOf(EndScene::kEnd) == 1);
	// Written again from what was read: the same bytes.
	std::vector<unsigned char> again(EndScene::write(s, nullptr, 0));
	EndScene::write(s, again.data(), again.size());
	assert(again == b);
	printf("PASS: an end scene file written and read back the same (its rooms in turn 2, 23, 34, 2; its end in room 2 with verb script 115; from 0628b its palettes and its actors' images, each distinct one once)\n");
	// (An "SVE1" file, 0628a's: read as before, no images.)
	{
		EndScene::Scene one = s;
		one.version = 1; one.images.clear();
		for (EndScene::Event &e : one.events) { e.palette.clear(); e.image = EndScene::kNoImage; }
		std::vector<unsigned char> old(EndScene::write(one, nullptr, 0));
		EndScene::write(one, old.data(), old.size());
		assert(old[3] == '1' && old.size() < b.size());
		EndScene::Scene t;
		assert(EndScene::parse(old.data(), old.size(), t) && t.version == 1 && t.images.empty() && t.events.size() == 13 && EndScene::rooms(t) == r);
		assert(B::read(old.data(), (int)old.size()) && B::version() == 1 && B::imageCount() == 0 && B::actorsWithoutImage() == 2 && B::costumesWithoutImage() == 1 && B::roomsWithoutPalette() == 5);
	}
	printf("PASS: an SVE1 end scene file (0628a's) read as before, without images\n");
	// (From 0628c, for its player: its events one by one, and a costume's
	// images as a character file the world reads, in a room's palette, each
	// image a frame in their order.)
	{
		assert(B::read(b.data(), (int)b.size()));
		int eroom = 0, cam = 0, actor = 0, costume = 0, x = 0, y = 0, elevation = 0, image = 0, color = 0, object = 0, picture = 0;
		char text[8];
		assert(B::eventKind(0) == EndScene::kRoom && B::roomEvent(0, eroom, cam) && eroom == 2 && cam == 392 && !B::cameraEvent(0, cam));
		assert(B::actorEvent(1, actor, costume, x, y, elevation, image) && actor == 12 && costume == 87 && x == 555 && y == 106 && image == 0);
		assert(B::objectEvent(2, object, picture) && object == 157 && picture == 1 && B::eventTick(3) == 12);
		assert(B::cameraEvent(6, cam) && cam == 300 && B::textEvent(7, color, x, y, text, sizeof(text)) && color == 5 && !strcmp(text, "abc"));
		assert(B::textEvent(7, color, x, y, text, 3) && !strcmp(text, "ab") && B::eventKind(12) == EndScene::kEnd && !B::eventKind(13) && !B::eventKind(-1));
		assert(B::frameOf(87, 0) == 0 && B::frameOf(87, 1) == 1 && B::frameOf(87, 2) == -1 && B::frameOf(88, 0) == -1);
		const int n = B::character(87, 0, nullptr, 0);
		assert(n > 8 + 768 && B::character(88, 0, nullptr, 0) == 0 && B::character(87, 1, nullptr, 0) == 0);
		std::vector<unsigned char> svc(n);
		assert(B::character(87, 0, svc.data(), n) == n);
		World::SourceSprite sprite;
		std::string error;
		assert(World::parseSprite(svc.data(), svc.size(), sprite, error));
		assert(sprite.costume == 87 && sprite.frames.size() == 2 && sprite.palette[1] == 7 && sprite.palette[767] == (unsigned char)(767 * 7));
		for (int k = 0; k < 2; ++k) {
			const World::SourceFrame &f = sprite.frames[k];
			const EndScene::Image &i = s.images[k];
			assert(f.dir == 0 && f.kind == 1 && f.index == k && f.dx == i.dx && f.dy == i.dy && f.width == i.width && f.height == i.height && f.pixels == i.pixels && f.mask == i.mask);
		}
		const int later = B::character(87, 4, nullptr, 0); // (room 23's: no palette given, all black)
		std::vector<unsigned char> dark(later);
		assert(later == n && B::character(87, 4, dark.data(), later) == n && World::parseSprite(dark.data(), dark.size(), sprite, error) && !sprite.palette[1]);
	}
	printf("PASS: its events one by one and a costume's images as a character file the world reads (its frames in their order, in a room's palette)\n");
	// Malformed: refused, and nothing read then.
	assert(!EndScene::parse(nullptr, 0, s) && !B::read(b.data(), 0) && B::eventCount() == 0 && !B::ending(room, verbs));
	for (size_t cut = 0; cut < b.size(); ++cut) assert(!EndScene::parse(b.data(), cut, s)); // (every shorter file)
	std::vector<unsigned char> bad = b;
	bad[3] = '3';
	assert(!EndScene::parse(bad.data(), bad.size(), s)); // (not "SVE1" or "SVE2")
	// (From 0628b: an image past those it has, a mask other than 0 or 1, an
	// image of none wide.)
	{
		assert(EndScene::parse(b.data(), b.size(), s));
		const EndScene::Scene whole = s;
		EndScene::Scene t = whole;
		t.events[1].image = 3;
		std::vector<unsigned char> past(EndScene::write(t, nullptr, 0)); EndScene::write(t, past.data(), past.size());
		assert(!EndScene::parse(past.data(), past.size(), s));
		t = whole; t.events[9].image = 0; // (one gone: written with none, whatever it holds)
		std::vector<unsigned char> gone(EndScene::write(t, nullptr, 0)); EndScene::write(t, gone.data(), gone.size());
		assert(gone == b);
		bad = b; bad[bad.size() - 1] = 2;
		assert(!EndScene::parse(bad.data(), bad.size(), s));
		t = whole; t.images[2].width = 0; t.images[2].pixels.clear(); t.images[2].mask.clear();
		std::vector<unsigned char> none(EndScene::write(t, nullptr, 0)); EndScene::write(t, none.data(), none.size());
		assert(!EndScene::parse(none.data(), none.size(), s));
		assert(EndScene::parse(b.data(), b.size(), s));
		// (One drawn as nothing once, its costume drawn otherwise: none of its
		// costumes never drawn; one never drawn: one.)
		t = whole; t.events[3].image = EndScene::kNoImage;
		std::vector<unsigned char> blink(EndScene::write(t, nullptr, 0)); EndScene::write(t, blink.data(), blink.size());
		assert(B::read(blink.data(), (int)blink.size()) && B::actorsWithoutImage() == 1 && B::costumesWithoutImage() == 0);
		t.events[1].image = EndScene::kNoImage;
		std::vector<unsigned char> never(EndScene::write(t, nullptr, 0)); EndScene::write(t, never.data(), never.size());
		assert(B::read(never.data(), (int)never.size()) && B::actorsWithoutImage() == 2 && B::costumesWithoutImage() == 1);
	}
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
	printf("PASS: a malformed end scene file refused (cut short, not SVE1, more after its end, past its length, an unknown kind, ticks back, no end or more after it, too many limbs; an image past its images, of none wide, a mask not 0 or 1)\n");
	return 0;
}
