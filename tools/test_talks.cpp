// Scummverse: a person's or a shop's conversation as its game's scripts play
// it (common/scummverse_talks.h, from 0302): the talks file read and written
// (damaged ones refused), its talks begun by the value read and the money
// carried, their menus and choices played to their ends (a talk that comes
// back to its questions), the engine's bridge and the export's builder, and
// the catalog's rows (Monkey Island 2's), with talks made up here (no game
// text). From 0304 ("SVQ2") a talk begun by several values it reads, and a
// step that takes the one played to another place. From 0318 ("SVQ3") a
// talk's choices drawn by icons (made up here), files without them written
// "SVQ2" as before, and the catalog's menus of icons (Sam & Max's). From
// 0320 ("SVQ4", only where a step has any) what a step makes touchable or
// untouchable, every older file read as written ("SVQ1" too), a talk's own
// values setting its choices aside (a question asked once), and the
// catalog's rows of them (Mad Marty's talk), and of a place's entry turning
// one value into another. From 0421 ("SVQ5", only where a step has any)
// the things of other places a step leaves, and the catalog's rows of the
// scripts that leave them (Day of the Tentacle's kumquat tree felled), of a
// talk's place's idle and of a value a talk is never begun at.
// Build: c++ -std=c++11 -Wall -Wextra -Werror -Wshadow -fsanitize=address,undefined
//   -Iengine tools/test_talks.cpp engine/common/scummverse_talks.cpp -lpthread
// (and with -fsanitize=thread).
#include "common/scummverse_talks.h"
#include "common/scummverse_talks_engine.h"
#include "common/scummverse_world_catalog.h"

#include <cassert>
#include <cstdio>
#include <algorithm>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

using namespace Scummverse::Talks;
namespace Bridge = Scummverse::TalksBridge;

static Line said(int speaker, int costume, int color, const char *text) {
	Line l;
	l.speaker = speaker; l.costume = costume; l.color = color; l.text = text;
	return l;
}

static Choice choice(int id, const char *text, int next) {
	Choice c;
	c.id = id; c.text = text; c.step.next = next;
	c.step.lines.push_back(said(kSpeakerPlayed, 0, -1, text));
	return c;
}

// (A shop's sale: without enough money its line, nothing more; with it, a
// choice of two, the first the thing given and the price paid. A person's
// talk: three questions, two of them back to the questions (one set aside
// once asked), the third its end; and a chain asking again until given.)
static Data data() {
	Data d;
	d.money.var = 305; d.money.room = 9; d.money.object = 76;
	d.money.one = "one coin"; d.money.manyBefore = "a purse of "; d.money.manyAfter = " coins";
	Talk sale;
	sale.room = 48; sale.object = 540; sale.kind = 3;
	Opening poor;
	poor.moneyFrom = 0; poor.moneyTo = 24;
	poor.step.lines.push_back(said(kSpeakerPlayed, 0, -1, "May I buy this?"));
	poor.step.lines.push_back(said(kSpeakerSomeone, 40, 12, "Not with that purse."));
	Opening rich;
	rich.moneyFrom = 25;
	rich.step = poor.step;
	rich.step.lines[1].text = "That will be twenty-five.";
	rich.step.next = 0;
	sale.openings.push_back(poor);
	sale.openings.push_back(rich);
	Menu buy;
	buy.choices.push_back(choice(120, "Yes, please.", kEnd));
	buy.choices.push_back(choice(121, "No, thanks.", kEnd));
	Step &yes = buy.choices[0].step;
	yes.money = -25;
	Given saw;
	saw.room = 48; saw.object = 540; saw.name = "saw";
	yes.given.push_back(saw);
	yes.pictures.push_back(std::make_pair(517, 1));
	yes.leaves.push_back(std::make_pair(0x8000 + 86, 1));
	sale.menus.push_back(buy);
	d.talks.push_back(sale);
	Talk person;
	person.room = 14; person.object = 127; person.kind = 10; person.costume = 23;
	Opening hello;
	hello.step.lines.push_back(said(kSpeakerSomeone, 23, 11, "Yes?"));
	hello.step.next = 0;
	person.openings.push_back(hello);
	Menu questions; // (menu 0: all three; menu 1: the first asked, set aside)
	questions.choices.push_back(choice(120, "Who are you?", 1));
	questions.choices.push_back(choice(121, "Nice weather.", 0));
	questions.choices.push_back(choice(122, "Bye.", kEnd));
	Menu after;
	after.choices.push_back(choice(121, "Nice weather.", 1));
	after.choices.push_back(choice(122, "Bye.", kEnd));
	after.choices[1].step.taken.push_back(111);
	person.menus.push_back(questions);
	person.menus.push_back(after);
	d.talks.push_back(person);
	Talk bucket;
	bucket.room = 14; bucket.object = 124; bucket.kind = 3; bucket.reads = 0x8000 + 367;
	for (int value = 0; value < 2; ++value) {
		Opening o;
		o.value = value;
		o.step.lines.push_back(said(kSpeakerNone, 0, 7, value ? "Again?" : "Hands off."));
		o.step.next = 0;
		bucket.openings.push_back(o);
	}
	for (int k = 0; k < 4; ++k) {
		Menu m;
		m.choices.push_back(choice(120, "Please?", k < 3 ? k + 1 : kEnd));
		m.choices.push_back(choice(121, "Never mind.", kEnd));
		if (k == 3) {
			Given b;
			b.room = 14; b.object = 124;
			m.choices[0].step.given.push_back(b);
		}
		bucket.menus.push_back(m);
	}
	d.talks.push_back(bucket);
	// (From 0304 a person's talk read by three values: by the first and the
	// second its two ways, the third read but not told apart (0 either way);
	// its job taken pays and takes the one played elsewhere, the talk over.)
	Talk bar;
	bar.room = 9; bar.object = 73; bar.kind = 10; bar.costume = 17; bar.reads = 0x8000 + 74;
	bar.also.push_back(0x8000 + 71); bar.also.push_back(0x8000 + 77);
	for (int fired = 0; fired < 2; ++fired) {
		Opening o;
		o.value = 1; o.also.push_back(fired); o.also.push_back(0);
		o.step.lines.push_back(said(kSpeakerSomeone, 17, 187, fired ? "Still keen?" : "Something new?"));
		o.step.next = fired;
		bar.openings.push_back(o);
	}
	Opening plain;
	plain.value = 0; plain.also.push_back(0); plain.also.push_back(0);
	plain.step.lines.push_back(said(kSpeakerSomeone, 17, 187, "Evening."));
	bar.openings.push_back(plain);
	for (int k = 0; k < 2; ++k) {
		Menu m;
		m.choices.push_back(choice(120, "Count me in.", kEnd));
		m.choices.push_back(choice(121, "Not today.", kEnd));
		Step &hired = m.choices[0].step;
		hired.money = 420;
		hired.leaves.push_back(std::make_pair(0x8000 + 77, 1));
		if (!k) hired.leaves.push_back(std::make_pair(0x8000 + 71, 1));
		hired.goesRoom = 11; hired.goesX = 274; hired.goesY = 114; hired.goesFacing = 0;
		bar.menus.push_back(m);
	}
	d.talks.push_back(bar);
	return d;
}

static bool same(const Data &a, const Data &b) { return write(a) == write(b); }

// (From 0318 an icon made up here: `width` by `height`, its corners not
// drawn, the rest a colour of its own by `seed`.)
static Icon icon(int room, int id, int width, int height, int seed) {
	Icon i;
	i.room = room; i.id = id; i.width = width; i.height = height;
	for (int y = 0; y < height; ++y)
		for (int x = 0; x < width; ++x) {
			const bool corner = (x == 0 || x == width - 1) && (y == 0 || y == height - 1);
			i.picture.push_back(corner ? 0u : 0xFF000000u | (uint32_t)(seed * 37 + x * 11 + y * 5) << 8 | (uint32_t)(seed + x));
		}
	return i;
}

// (A talk of icons: a strip's choices with no text, two of them drawn in its
// place, one choice of text with them; another place's talk drawing one of
// the same numbers in its own colours.)
static Data iconData() {
	Data d = data();
	Talk strip;
	strip.room = 17; strip.object = 174; strip.kind = 10; strip.costume = 81;
	Opening hi;
	hi.step.lines.push_back(said(kSpeakerSomeone, 81, 9, "Hm?"));
	hi.step.next = 0;
	strip.openings.push_back(hi);
	Menu m;
	m.choices.push_back(choice(997, "", 0));
	m.choices.back().step.lines[0].text = "A question.";
	m.choices.push_back(choice(999, "", kEnd));
	m.choices.back().step.lines[0].text = "Bye.";
	m.choices.push_back(choice(120, "Anything else?", kEnd));
	strip.menus.push_back(m);
	d.talks.push_back(strip);
	Talk other = strip;
	other.room = 23; other.object = 0x8000 + 102; other.costume = 102;
	other.menus[0].choices.pop_back();
	d.talks.push_back(other);
	d.icons.push_back(icon(17, 997, 4, 3, 1));
	d.icons.push_back(icon(17, 999, 5, 2, 2));
	d.icons.push_back(icon(23, 997, 4, 3, 3));
	d.icons.push_back(icon(23, 999, 5, 2, 4));
	return d;
}

// (From 0462 a strip that pages: the icon talk's menu with ten more icons,
// eight on its first page in all, the rest on its second.)
static Data pagedData() {
	Data d = iconData();
	Menu &m = d.talks[4].menus[0];
	std::vector<Icon> more;
	for (int k = 0; k < 10; ++k) {
		m.choices.push_back(choice(1000 + k, "", 0));
		m.choices.back().step.lines[0].text = "Another question.";
		m.choices.back().page = k < 5 ? 0 : 1;
		more.push_back(icon(17, 1000 + k, 3, 3, 10 + k));
	}
	d.icons.insert(d.icons.begin() + 2, more.begin(), more.end());
	return d;
}

int main() {
	// ---- Read as written, written as read. ----
	const Data d = data();
	const std::vector<uint8_t> bytes = write(d);
	Data back;
	std::string error;
	assert(parse(bytes.data(), bytes.size(), back, error) && same(d, back));
	assert(back.talks.size() == 4 && back.talks[0].menus[0].choices[0].step == d.talks[0].menus[0].choices[0].step);
	assert(back.talks[1].menus[1].choices[1].step.taken.size() == 1 && back.talks[0].menus[0].choices[0].step.money == -25);
	assert(back.talks[0].openings[1].moneyTo == kNoMost && back.talks[2].reads == 0x8000 + 367);
	assert(back.talks[3].also.size() == 2 && back.talks[3].also[1] == 0x8000 + 77 && back.talks[3].openings[1].also[0] == 1 && back.talks[0].also.empty());
	assert(back.talks[3].menus[0].choices[0].step.goesRoom == 11 && back.talks[3].menus[0].choices[0].step.goesX == 274 && back.talks[3].menus[1].choices[1].step.goesRoom == 0);
	assert(bytes.size() > 4 && !std::memcmp(bytes.data(), "SVQ2", 4));
	std::puts("PASS: a talks file read as written (money, four talks, their openings by one value or by three, menus, choices and steps, one taking the one played elsewhere)");
	// ---- Damaged files refused. ----
	{
		// (Cut short anywhere, or one byte more: refused, nothing kept.)
		for (size_t n = 0; n < bytes.size(); ++n) {
			Data out;
			assert(!parse(bytes.data(), n, out, error) && out.talks.empty() && !out.money.var);
		}
		std::vector<uint8_t> longer = bytes;
		longer.push_back(0);
		assert(!parse(longer.data(), longer.size(), back, error) && error == "longer than it says" && back.talks.empty());
		std::vector<uint8_t> magic = bytes;
		magic[3] = '5'; // (from 0320 a version none writes)
		assert(!parse(magic.data(), magic.size(), back, error));
		// (From 0320 0302's "SVQ1" read as it was written: no further values
		// a talk reads, no step's way; written again "SVQ2", read the same.)
		std::vector<uint8_t> one = {'S', 'V', 'Q', '1', 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 14, 0, 127, 0, 10, 23, 0, 0, 0, 1, 0, 1,
			0, 0, 0, 0, 0, 0, 0xFF, 0xFF, 0xFF, 0xFF, 1, kSpeakerSomeone, 23, 0, 11, 0, 4, 'Y', 'e', 's', '?', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
			1, 120, 0, 4, 'B', 'y', 'e', '.', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0xFF};
		Data old;
		assert(parse(one.data(), one.size(), old, error) && old.talks.size() == 1 && old.talks[0].costume == 23 && old.talks[0].also.empty() && old.talks[0].openings[0].moneyTo == kNoMost);
		assert(old.talks[0].openings[0].step.lines[0].text == "Yes?" && old.talks[0].openings[0].step.next == 0 && old.talks[0].menus[0].choices[0].step.next == kEnd && !old.talks[0].menus[0].choices[0].step.goesRoom);
		const std::vector<uint8_t> oneAgain = write(old);
		Data oldAgain;
		assert(!std::memcmp(oneAgain.data(), "SVQ2", 4) && parse(oneAgain.data(), oneAgain.size(), oldAgain, error) && same(old, oldAgain));
		for (size_t n = 0; n < one.size(); ++n) { Data out; assert(!parse(one.data(), n, out, error)); }
		one.push_back(0);
		assert(!parse(one.data(), one.size(), old, error) && error == "longer than it says");
		// (Each byte flipped: refused, or read back as something it writes
		// again byte for byte; never a crash, never half a file.)
		int refused = 0;
		for (size_t at = 4; at < bytes.size(); ++at)
			for (int bit = 0; bit < 8; ++bit) {
				std::vector<uint8_t> flipped = bytes;
				flipped[at] ^= (uint8_t)(1 << bit);
				Data out;
				std::string why;
				if (!parse(flipped.data(), flipped.size(), out, why)) { ++refused; assert(out.talks.empty() && !why.empty()); continue; }
				const std::vector<uint8_t> again = write(out);
				Data twice;
				assert(parse(again.data(), again.size(), twice, why) && same(out, twice));
				for (const Talk &t : out.talks) {
					for (const Opening &o : t.openings) assert(o.step.next >= kEnd && o.step.next < (int)t.menus.size());
					for (const Menu &m : t.menus) for (const Choice &c : m.choices) assert(c.step.next >= kEnd && c.step.next < (int)t.menus.size());
				}
			}
		assert(refused > 0);
		// (Made so: each is refused.)
		auto refuses = [&](Data x, const char *why) {
			const std::vector<uint8_t> b = write(x);
			Data out;
			std::string e;
			const bool ok = parse(b.data(), b.size(), out, e);
			if (ok) std::printf("not refused: %s\n", why);
			assert(!ok && out.talks.empty());
		};
		Data x = data();
		x.talks[1].menus[0].choices[0].step.next = 2;
		refuses(x, "a menu led to that is none");
		x = data();
		x.talks[1].openings[0].step.next = -2;
		refuses(x, "a menu below none");
		x = data();
		x.talks[1].menus[0].choices[1].id = 120;
		refuses(x, "a choice's number twice in a menu");
		x = data();
		x.talks[0].openings[0].moneyTo = 30;
		refuses(x, "ways of beginning that overlap");
		x = data();
		x.talks[0].openings[1].moneyTo = 3;
		refuses(x, "money to below money from");
		x = data();
		x.talks[0].openings[0].step.lines[0].speaker = 2;
		refuses(x, "a line by no one known");
		x = data();
		x.talks[0].openings[0].step.lines[1].costume = 0;
		refuses(x, "someone's line with no costume");
		x = data();
		x.talks[1].menus[0].choices[0].text.clear();
		refuses(x, "a choice with no text");
		x = data();
		x.talks[1].menus[0].choices[0].text = std::string("a\0b", 3);
		refuses(x, "a text holding a zero");
		x = data();
		x.talks[2].openings.clear();
		refuses(x, "a talk that never begins");
		x = data();
		x.talks[1].menus[0].choices.clear();
		refuses(x, "a menu with no choice");
		x = data();
		for (int k = 0; k <= kMostChoices; ++k) x.talks[1].menus[0].choices.push_back(choice(200 + k, "more", kEnd));
		refuses(x, "a menu past its most");
		x = data();
		x.talks.push_back(x.talks[1]);
		refuses(x, "a talk twice");
		x = data();
		x.talks[0].menus[0].choices[0].step.leaves.push_back(std::make_pair(0x8000 + 86, 2));
		refuses(x, "a value left twice");
		x = data();
		x.money.object = 0;
		refuses(x, "money with no thing");
		x = data();
		x.talks[0].kind = 0;
		refuses(x, "a talk of no verb");
		// (From 0304.)
		x = data();
		x.talks[3].also[1] = x.talks[3].also[0];
		refuses(x, "a further value read twice");
		x = data();
		x.talks[3].also[0] = x.talks[3].reads;
		refuses(x, "a further value its first");
		x = data();
		x.talks[3].also[1] = 0;
		refuses(x, "a further value none");
		x = data();
		for (int k = 0; k < kMostAlso; ++k) x.talks[3].also.push_back(0x8000 + 600 + k);
		refuses(x, "further values past their most");
		x = data();
		x.talks[3].openings[2].also[0] = 1;
		x.talks[3].openings[2].value = 1;
		refuses(x, "ways of beginning by the same values that overlap");
		x = data();
		x.talks[3].menus[0].choices[0].step.next = 1;
		refuses(x, "a step that goes on to a menu and elsewhere");
		x = data();
		x.talks[3].menus[0].choices[0].step.goesFacing = 4;
		refuses(x, "a way facing none of four");
		x = data();
		x.talks[3].menus[0].choices[1].step.goesX = 5;
		refuses(x, "a spot with no place");
		// (Past its most menus: the builder's written() gives none.)
		Bridge::fileBegin(0, 0, 0, "", "", "");
		const int t = Bridge::fileTalk(1, 2, 3, 0, 0);
		int menus = 0;
		while (Bridge::fileMenu(t) >= 0) ++menus;
		assert(menus == kMostMenus);
	}
	std::puts("PASS: damaged talks files refused (cut short, longer, flipped, a menu that is none, choices twice, overlapping openings, lines by no one, past their most; from 0304 further values twice or none, a way facing none of four, a step going on and elsewhere)");
	// ---- Played: begun by the money carried, chosen to their ends. ----
	{
		Play p;
		const Talk &sale = d.talks[0];
		assert(p.begin(sale, 0, 0) && p.step()->lines[1].text == "Not with that purse." && !p.menu() && p.menuIndex() == kEnd);
		assert(p.begin(sale, 0, 24) && !p.menu());
		assert(p.begin(sale, 0, 25) && p.menu() && p.menu()->choices.size() == 2);
		assert(!p.begin(sale, 1, 99)); // (no way of beginning with that value)
		assert(p.begin(sale, 0, 99999) && p.choose(0) && p.step()->money == -25 && p.step()->given[0].object == 540 && !p.menu());
		assert(!p.choose(0)); // (over)
		const Talk &person = d.talks[1];
		assert(p.begin(person, 0, 0) && p.menu() == &person.menus[0]);
		assert(p.choose(1) && p.menuIndex() == 0); // (back to its questions)
		assert(p.choose(0) && p.menuIndex() == 1 && p.menu()->choices.size() == 2); // (the first set aside once asked)
		for (int k = 0; k < 50; ++k) assert(p.choose(0) && p.menuIndex() == 1); // (a loop, as long as one likes)
		assert(!p.choose(2) && !p.choose(-1));
		assert(p.choose(1) && !p.menu() && p.step()->taken[0] == 111 && p.active());
		p.end();
		assert(!p.active() && !p.step());
		const Talk &bucket = d.talks[2];
		assert(p.begin(bucket, 1, 0) && p.step()->lines[0].text == "Again?");
		int asked = 0;
		while (p.menu()) { assert(p.choose(0)); ++asked; }
		assert(asked == 4 && p.step()->given.size() == 1 && p.step()->given[0].object == 124);
		assert(d.find(14, 999, 10, 23) == 1 && d.find(14, 124, 3, 0) == 2 && d.find(14, 125, 3, 0) == -1 && d.find(48, 540, 4, 0) == -1);
		assert(d.money.name(1) == "one coin" && d.money.name(25) == "a purse of 25 coins" && d.money.name(0).empty());
		// (From 0304 by its further values too: those not given read as 0;
		// a way of beginning by none of them, none.)
		const Talk &bar = d.talks[3];
		assert(p.begin(bar, 1, std::vector<int>{0, 0}, 0) && p.step()->lines[0].text == "Something new?" && p.menuIndex() == 0);
		assert(p.begin(bar, 1, std::vector<int>{1, 0}, 0) && p.step()->lines[0].text == "Still keen?" && p.menuIndex() == 1);
		assert(p.begin(bar, 1, std::vector<int>{1}, 0) && p.menuIndex() == 1 && p.begin(bar, 0, 0) && p.step()->lines[0].text == "Evening." && !p.menu());
		assert(!p.begin(bar, 1, std::vector<int>{1, 1}, 0) && !p.begin(bar, 0, std::vector<int>{0, 1}, 0) && p.begin(bar, 1, 0) && p.menuIndex() == 0);
		assert(p.begin(bar, 1, std::vector<int>{0, 0}, 0) && p.choose(0) && p.step()->money == 420 && p.step()->goesRoom == 11 && p.step()->leaves.size() == 2 && !p.menu());
	}
	std::puts("PASS: talks played (by the money carried and the value read, from 0304 by several, their choices to their ends, back to their questions, a chain asked again)");
	// ---- The engine's bridge and the export's builder. ----
	{
		char why[64], text[64];
		assert(Bridge::load(1, bytes.data(), bytes.size(), why, sizeof(why)) && Bridge::loaded(1) && !Bridge::loaded(0) && Bridge::count(1) == 4);
		int var, room, object;
		assert(Bridge::money(1, var, room, object) && var == 305 && room == 9 && object == 76 && !Bridge::money(0, var, room, object));
		assert(Bridge::moneyName(1, 7, text, sizeof(text)) && !strcmp(text, "a purse of 7 coins") && !Bridge::moneyName(1, 0, text, sizeof(text)));
		assert(Bridge::find(1, 48, 540, 3, 0) == 0 && Bridge::find(1, 14, 0, 10, 23) == 1 && Bridge::find(1, 14, 0, 10, 24) == -1);
		// (From 0316 whether a step of any of its talks gives a thing: the saw,
		// a choice's; none of another game's, nor nothing.)
		assert(Bridge::gives(1, 540) && !Bridge::gives(1, 541) && !Bridge::gives(0, 540) && !Bridge::gives(1, 0));
		// (From 0373 its name as that step gives it: cut to the room given,
		// ended; none of another thing, game or nothing, nor into no room.)
		char named[4] = "x";
		assert(Bridge::givenName(1, 540, text, sizeof(text)) && !strcmp(text, "saw") && Bridge::givenName(1, 540, named, 3) && !strcmp(named, "sa"));
		assert(!Bridge::givenName(1, 541, named, sizeof(named)) && !*named && !Bridge::givenName(0, 540, named, sizeof(named)) && !Bridge::givenName(1, 0, named, sizeof(named)));
		assert(!Bridge::givenName(1, 540, named, 0) && !Bridge::givenName(1, 540, nullptr, 4));
		// (From 0387 the room that step gives it as of, where asked: the
		// saw's, 48; none (0) of another thing, nor into no name.)
		int givenRoom = -1;
		assert(Bridge::givenName(1, 540, text, sizeof(text), &givenRoom) && givenRoom == 48 && !strcmp(text, "saw"));
		assert(!Bridge::givenName(1, 541, text, sizeof(text), &givenRoom) && givenRoom == 0);
		givenRoom = -1;
		assert(!Bridge::givenName(1, 540, nullptr, 4, &givenRoom) && givenRoom == 0);
		int kind, costume, reads;
		assert(Bridge::talk(1, 2, room, object, kind, costume, reads) && reads == 0x8000 + 367 && Bridge::talk(1, 3, room, object, kind, costume, reads) && reads == 0x8000 + 74 && !Bridge::talk(1, 4, room, object, kind, costume, reads));
		assert(!Bridge::begin(1, 0, 1, 0) && !Bridge::active());
		assert(Bridge::begin(1, 0, 0, 30) && Bridge::active() && Bridge::stepLines() == 2 && Bridge::menuUp() && Bridge::choices() == 2);
		int speaker, color, id;
		assert(Bridge::stepLine(1, speaker, costume, color, text, sizeof(text)) && speaker == kSpeakerSomeone && costume == 40 && color == 12);
		assert(Bridge::choice(1, id, text, sizeof(text)) && id == 121 && !Bridge::choice(2, id, text, sizeof(text)));
		assert(Bridge::choose(0) && Bridge::stepMoney() == -25 && Bridge::stepGiven() == 1 && !Bridge::menuUp());
		char name[16];
		assert(Bridge::stepGive(0, room, object, name, sizeof(name)) && room == 48 && object == 540 && !strcmp(name, "saw"));
		int picture;
		assert(Bridge::stepPictures() == 1 && Bridge::stepPicture(0, object, picture) && object == 517 && picture == 1);
		assert(Bridge::stepLeaves() == 1 && Bridge::stepLeave(0, var, picture) && var == 0x8000 + 86 && picture == 1);
		// (A text cut to its room, never past it.)
		char small[5];
		assert(Bridge::stepLine(0, speaker, costume, color, small, sizeof(small)) && !strcmp(small, "Yes,"));
		int place, goesX, goesY, facing;
		assert(!Bridge::stepGoes(place, goesX, goesY, facing));
		// (From 0304 a talk's further values, a talk begun by them, and a step's way.)
		assert(Bridge::talkAlso(1, 3, 0) == 0x8000 + 71 && Bridge::talkAlso(1, 3, 1) == 0x8000 + 77 && !Bridge::talkAlso(1, 3, 2) && !Bridge::talkAlso(1, 0, 0) && !Bridge::talkAlso(1, 9, 0));
		const int fired[] = {1, 1, 0}, hired[] = {1, 1, 1};
		assert(!Bridge::begin(1, 3, hired, 3, 0) && Bridge::begin(1, 3, fired, 3, 0) && Bridge::menuIndex() == 1 && Bridge::begin(1, 3, fired, 1, 0) && Bridge::menuIndex() == 0);
		assert(Bridge::choose(0) && Bridge::stepMoney() == 420 && Bridge::stepGoes(place, goesX, goesY, facing) && place == 11 && goesX == 274 && goesY == 114 && facing == 0 && !Bridge::menuUp());
		Bridge::end();
		assert(!Bridge::active() && !Bridge::menuUp() && Bridge::stepLines() == 0);
		// (A damaged file drops the one before; a talk under way of its game ends.)
		assert(Bridge::begin(1, 1, 0, 0) && Bridge::active());
		assert(!Bridge::load(1, bytes.data(), bytes.size() - 1, why, sizeof(why)) && !Bridge::loaded(1) && !Bridge::active() && Bridge::find(1, 48, 540, 3, 0) == -1);
		// (The builder: the same file as the module writes.)
		Bridge::fileBegin(305, 9, 76, "one coin", "a purse of ", " coins");
		for (const Talk &t : d.talks) {
			const int ti = t.also.empty() ? Bridge::fileTalk(t.room, t.object, t.kind, t.costume, t.reads) : Bridge::fileTalk(t.room, t.object, t.kind, t.costume, t.reads, t.also.data(), (int)t.also.size());
			for (size_t m = 0; m < t.menus.size(); ++m) assert(Bridge::fileMenu(ti) == (int)m);
			auto build = [&](const Step &s) {
				Bridge::stepNew();
				for (const Line &l : s.lines) Bridge::stepAddLine(l.speaker, l.costume, l.color, l.text.c_str());
				for (const auto &l : s.leaves) Bridge::stepAddLeave(l.first, l.second);
				Bridge::stepSetMoney(s.money);
				for (const Given &g : s.given) Bridge::stepAddGiven(g.room, g.object, g.name.c_str());
				for (int k : s.taken) Bridge::stepAddTaken(k);
				for (const auto &x : s.pictures) Bridge::stepAddPicture(x.first, x.second);
				Bridge::stepSetNext(s.next);
				if (s.goesRoom) Bridge::stepSetGoes(s.goesRoom, s.goesX, s.goesY, s.goesFacing);
			};
			for (const Opening &o : t.openings) {
				build(o.step);
				assert(o.also.empty() ? Bridge::fileOpening(ti, o.value, o.moneyFrom, o.moneyTo) : Bridge::fileOpening(ti, o.value, o.also.data(), (int)o.also.size(), o.moneyFrom, o.moneyTo));
			}
			for (size_t m = 0; m < t.menus.size(); ++m)
				for (const Choice &c : t.menus[m].choices) {
					const int ci = Bridge::fileChoice(ti, (int)m, c.id, c.text.c_str());
					build(c.step);
					assert(ci >= 0 && Bridge::fileChoiceStep(ti, (int)m, ci));
				}
		}
		const int size = Bridge::written(nullptr, 0);
		assert(size == (int)bytes.size());
		std::vector<uint8_t> out(size);
		assert(Bridge::written(out.data(), size) == size && out == bytes);
		// (Not a whole file: none.)
		Bridge::stepNew();
		Bridge::stepSetNext(7);
		assert(Bridge::fileOpening(0, 5, 0, kNoMost) && Bridge::written(nullptr, 0) == 0);
		assert(Bridge::fileTalk(1, 1, 1, 0, 0) >= 0 && Bridge::fileChoice(0, 99, 1, "x") == -1 && !Bridge::fileChoiceStep(0, 99, 0));
		const int many[] = {1, 2, 3, 4};
		assert(Bridge::fileTalk(2, 2, 2, 0, 5, many, kMostAlso + 1) == -1 && Bridge::fileTalk(2, 2, 2, 0, 5, many, -1) == -1); // (from 0304: past their most)
		Bridge::clear();
		assert(!Bridge::loaded(1));
	}
	std::puts("PASS: the bridge (a file loaded per game, a talk under way step by step, a damaged file dropping the one before) and the builder (the same bytes)");
	// ---- Read at once on several threads (the module's own reading keeps
	// nothing of its own). ----
	{
		std::vector<std::thread> threads;
		std::vector<int> fine(4, 0);
		for (int k = 0; k < 4; ++k)
			threads.push_back(std::thread([&, k]() {
				for (int n = 0; n < 50; ++n) {
					Data out;
					std::string e;
					fine[k] += parse(bytes.data(), bytes.size(), out, e) && same(out, d);
				}
			}));
		for (std::thread &t : threads) t.join();
		for (int f : fine) assert(f == 50);
	}
	std::puts("PASS: talks files read on four threads at once");
	// ---- From 0318 choices drawn by icons ("SVQ3"). ----
	{
		const Data di = iconData();
		const std::vector<uint8_t> three = write(di);
		Data in;
		assert(three.size() > 4 && !std::memcmp(three.data(), "SVQ3", 4) && parse(three.data(), three.size(), in, error) && same(di, in));
		assert(in.icons.size() == 4 && in.icon(17, 997) && in.icon(17, 997)->width == 4 && in.icon(17, 997)->height == 3 && !in.icon(17, 120) && !in.icon(16, 997));
		assert(in.icon(17, 997)->picture == di.icons[0].picture && in.icon(23, 997)->picture != in.icon(17, 997)->picture && in.icon(17, 997)->picture[0] == 0u);
		assert(in.talks[4].menus[0].choices[0].text.empty() && in.talks[4].menus[0].choices[2].text == "Anything else?");
		// (Without icons, "SVQ2" as before: the same bytes.)
		Data none = di;
		none.icons.clear();
		none.talks.resize(4);
		assert(write(none) == bytes && !std::memcmp(bytes.data(), "SVQ2", 4));
		// (A pixel not drawn reads back as none, whatever its colour.)
		Data stray = di;
		stray.icons[1].picture[0] = 0x00123456u;
		std::vector<uint8_t> sb = write(stray);
		assert(parse(sb.data(), sb.size(), in, error) && in.icon(17, 999)->picture[0] == 0u && write(in) == three);
		// (An older reader's file read as before: an "SVQ2" that holds the same
		// talks, its icons' part none; "SVQ3" with no icons the same talks.)
		std::vector<uint8_t> zero = bytes;
		zero[3] = '3'; zero.push_back(0); zero.push_back(0);
		assert(parse(zero.data(), zero.size(), in, error) && in.icons.empty() && write(in) == bytes);
		// (Damaged: cut short anywhere, longer, "SVQ2" holding empty texts, each
		// byte flipped refused or read back whole.)
		for (size_t n = 0; n < three.size(); n += (n < 64 || three.size() - n < 64) ? 1 : 7) {
			Data out;
			assert(!parse(three.data(), n, out, error) && out.talks.empty() && out.icons.empty());
		}
		std::vector<uint8_t> longer = three;
		longer.push_back(0);
		assert(!parse(longer.data(), longer.size(), in, error) && error == "longer than it says" && in.icons.empty());
		std::vector<uint8_t> two = three;
		two[3] = '2';
		assert(!parse(two.data(), two.size(), in, error) && in.talks.empty());
		int refused = 0;
		for (size_t at = 4; at < three.size(); ++at)
			for (int bit = 0; bit < 8; ++bit) {
				std::vector<uint8_t> flipped = three;
				flipped[at] ^= (uint8_t)(1 << bit);
				Data out;
				std::string why;
				if (!parse(flipped.data(), flipped.size(), out, why)) { ++refused; assert(out.talks.empty() && out.icons.empty() && !why.empty()); continue; }
				const std::vector<uint8_t> again = write(out);
				Data twice;
				assert(parse(again.data(), again.size(), twice, why) && same(out, twice));
				for (const Icon &i : out.icons) assert(i.width >= 1 && i.height >= 1 && i.width <= kMostIconSide && i.height <= kMostIconSide && i.picture.size() == (size_t)i.width * i.height);
			}
		assert(refused > 0);
		auto refuses = [&](Data x, const char *why) {
			const std::vector<uint8_t> b = write(x);
			Data out;
			std::string e;
			const bool ok = parse(b.data(), b.size(), out, e);
			if (ok) std::printf("not refused: %s\n", why);
			assert(!ok && out.talks.empty() && out.icons.empty());
		};
		Data x = iconData();
		x.icons[1] = x.icons[0];
		refuses(x, "an icon twice");
		x = iconData();
		std::swap(x.icons[0], x.icons[1]);
		refuses(x, "icons out of order");
		x = iconData();
		std::swap(x.icons[1], x.icons[2]);
		refuses(x, "icons out of order by place");
		x = iconData();
		x.icons[3].room = 24;
		refuses(x, "an icon of no talk's place");
		x = iconData();
		x.icons[1].id = 121;
		refuses(x, "an icon of no choice there");
		x = iconData();
		x.icons[0].width = 0; x.icons[0].picture.clear();
		refuses(x, "an icon of no size");
		x = iconData();
		x.icons[0] = icon(17, 997, kMostIconSide + 1, 1, 5);
		refuses(x, "an icon past its most side");
		x = iconData();
		x.icons.erase(x.icons.begin() + 1);
		refuses(x, "a choice with no text and no icon");
		x = iconData();
		x.talks[4].menus[0].choices[2].text.clear();
		refuses(x, "a choice of text with neither");
		x = iconData();
		for (int k = 0; k < kMostIcons; ++k) { x.talks[4].menus[0].choices.push_back(choice(2000 + k, "", kEnd)); x.icons.push_back(icon(17, 2000 + k, 1, 1, k)); }
		std::sort(x.icons.begin(), x.icons.end(), [](const Icon &a, const Icon &b) { return a.room != b.room ? a.room < b.room : a.id < b.id; });
		x.talks[4].menus[0].choices.resize(kMostChoices);
		refuses(x, "icons past their most");
		std::vector<uint8_t> mask = three;
		size_t at = mask.size() - 4 * 5 * 2 + 3; // (the last icon's mask, its fourth pixel)
		mask[at] = 2;
		assert(!parse(mask.data(), mask.size(), in, error) && error == "an icon's mask");
		// (The bridge: a talk of icons begun, its choices' pictures; a choice of
		// text none.)
		char why[64];
		assert(Bridge::load(6, three.data(), three.size(), why, sizeof(why)) && Bridge::count(6) == 6);
		int w = 0, h = 0, id;
		const unsigned int *picture = nullptr;
		char text[32];
		assert(Bridge::begin(6, 4, 0, 0) && Bridge::menuUp() && Bridge::choices() == 3);
		assert(Bridge::choice(0, id, text, sizeof(text)) && id == 997 && !*text && Bridge::choiceIcon(0, w, h, picture) && w == 4 && h == 3 && picture && picture[1] == di.icons[0].picture[1]);
		assert(Bridge::choiceIcon(1, w, h, picture) && w == 5 && h == 2 && !Bridge::choiceIcon(2, w, h, picture) && !Bridge::choiceIcon(3, w, h, picture));
		assert(Bridge::begin(6, 5, 0, 0) && Bridge::choiceIcon(0, w, h, picture) && picture[1] == di.icons[2].picture[1]); // (its own place's)
		assert(Bridge::begin(6, 1, 0, 0) && Bridge::choices() == 3 && !Bridge::choiceIcon(0, w, h, picture)); // (a talk of texts)
		Bridge::end();
		assert(!Bridge::choiceIcon(0, w, h, picture));
		// (A file of texts loaded after drops the pictures with the talk.)
		assert(Bridge::begin(6, 4, 0, 0) && Bridge::load(6, bytes.data(), bytes.size(), why, sizeof(why)) && !Bridge::active() && !Bridge::choiceIcon(0, w, h, picture));
		// (The builder: icons by place and number, in any order, each once;
		// the same bytes as the module writes.)
		Bridge::fileBegin(305, 9, 76, "one coin", "a purse of ", " coins");
		for (const Talk &t : di.talks) {
			const int ti = t.also.empty() ? Bridge::fileTalk(t.room, t.object, t.kind, t.costume, t.reads) : Bridge::fileTalk(t.room, t.object, t.kind, t.costume, t.reads, t.also.data(), (int)t.also.size());
			for (size_t m = 0; m < t.menus.size(); ++m) assert(Bridge::fileMenu(ti) == (int)m);
			auto build = [&](const Step &st) {
				Bridge::stepNew();
				for (const Line &l : st.lines) Bridge::stepAddLine(l.speaker, l.costume, l.color, l.text.c_str());
				for (const auto &l : st.leaves) Bridge::stepAddLeave(l.first, l.second);
				Bridge::stepSetMoney(st.money);
				for (const Given &gv : st.given) Bridge::stepAddGiven(gv.room, gv.object, gv.name.c_str());
				for (int k : st.taken) Bridge::stepAddTaken(k);
				for (const auto &pc : st.pictures) Bridge::stepAddPicture(pc.first, pc.second);
				Bridge::stepSetNext(st.next);
				if (st.goesRoom) Bridge::stepSetGoes(st.goesRoom, st.goesX, st.goesY, st.goesFacing);
			};
			for (const Opening &o : t.openings) {
				build(o.step);
				assert(o.also.empty() ? Bridge::fileOpening(ti, o.value, o.moneyFrom, o.moneyTo) : Bridge::fileOpening(ti, o.value, o.also.data(), (int)o.also.size(), o.moneyFrom, o.moneyTo));
			}
			for (size_t m = 0; m < t.menus.size(); ++m)
				for (const Choice &ch : t.menus[m].choices) {
					const int ci = Bridge::fileChoice(ti, (int)m, ch.id, ch.text.c_str());
					build(ch.step);
					assert(ci >= 0 && Bridge::fileChoiceStep(ti, (int)m, ci));
				}
		}
		assert(Bridge::written(nullptr, 0) == 0); // (choices with no text, no icons yet: not a whole file)
		for (int k = 3; k >= 0; --k) {
			const Icon &i = di.icons[k];
			std::vector<uint8_t> m, rgb;
			for (uint32_t px : i.picture) { m.push_back(px >> 24 ? 1 : 0); rgb.push_back(px >> 16 & 0xFF); rgb.push_back(px >> 8 & 0xFF); rgb.push_back(px & 0xFF); }
			assert(!Bridge::fileHasIcon(i.room, i.id) && Bridge::fileIcon(i.room, i.id, i.width, i.height, m.data(), rgb.data()) && Bridge::fileHasIcon(i.room, i.id));
			assert(!Bridge::fileIcon(i.room, i.id, i.width, i.height, m.data(), rgb.data())); // (once)
		}
		const unsigned char one[3] = {1, 0, 0};
		assert(!Bridge::fileIcon(17, 5, 0, 1, one, one) && !Bridge::fileIcon(17, 5, kMostIconSide + 1, 1, one, one) && !Bridge::fileIcon(17, 5, 1, 1, nullptr, one));
		const int size = Bridge::written(nullptr, 0);
		std::vector<uint8_t> out(size > 0 ? size : 0);
		assert(size == (int)three.size() && Bridge::written(out.data(), size) == size && out == three);
		Bridge::clear();
		// (Read at once on several threads.)
		std::vector<std::thread> threads;
		std::vector<int> fine(4, 0);
		for (int k = 0; k < 4; ++k)
			threads.push_back(std::thread([&, k]() {
				for (int n = 0; n < 50; ++n) {
					Data o;
					std::string e;
					fine[k] += parse(three.data(), three.size(), o, e) && same(o, di);
				}
			}));
		for (std::thread &t : threads) t.join();
		for (int f : fine) assert(f == 50);
	}
	// ---- From 0320 what a step makes touchable or untouchable ("SVQ4"). ----
	{
		Data dt = data();
		dt.talks[0].menus[0].choices[0].step.touches.push_back(std::make_pair(517, kTouchable));
		dt.talks[0].menus[0].choices[0].step.touches.push_back(std::make_pair(518, kUntouchable));
		const std::vector<uint8_t> four = write(dt);
		Data in;
		assert(!std::memcmp(four.data(), "SVQ4", 4) && parse(four.data(), four.size(), in, error) && same(dt, in) && in.icons.empty());
		assert(in.talks[0].menus[0].choices[0].step.touches.size() == 2 && in.talks[0].menus[0].choices[0].step.touches[1].second == kUntouchable && in.talks[0].menus[0].choices[1].step.touches.empty());
		// (With icons too: both kept; with no touches, as before: "SVQ2", "SVQ3".)
		Data both = iconData();
		both.talks[4].menus[0].choices[0].step.touches.push_back(std::make_pair(600, kTouchable));
		const std::vector<uint8_t> b = write(both);
		assert(!std::memcmp(b.data(), "SVQ4", 4) && parse(b.data(), b.size(), in, error) && same(both, in) && in.icons.size() == 4);
		assert(write(data()) == bytes && !std::memcmp(write(iconData()).data(), "SVQ3", 4));
		// (Damaged: cut short anywhere, longer, a touch of none, of no thing, of
		// a thing twice, past their most.)
		for (size_t n = 0; n < four.size(); ++n) { Data out; assert(!parse(four.data(), n, out, error) && out.talks.empty()); }
		std::vector<uint8_t> longer = four;
		longer.push_back(0);
		assert(!parse(longer.data(), longer.size(), in, error) && error == "longer than it says");
		auto refuses = [&](Data x, const char *why) {
			const std::vector<uint8_t> w = write(x);
			Data out;
			std::string e;
			const bool ok = parse(w.data(), w.size(), out, e);
			if (ok) std::printf("not refused: %s\n", why);
			assert(!ok && out.talks.empty());
		};
		Data x = dt;
		x.talks[0].menus[0].choices[0].step.touches[0].second = 3;
		refuses(x, "a touch of none");
		x = dt;
		x.talks[0].menus[0].choices[0].step.touches[0].first = 0;
		refuses(x, "a touch of no thing");
		x = dt;
		x.talks[0].menus[0].choices[0].step.touches[1].first = 517;
		refuses(x, "a thing touched twice");
		x = dt;
		for (int k = 0; k <= kMostPictures; ++k) x.talks[0].menus[0].choices[1].step.touches.push_back(std::make_pair(600 + k, kTouchable));
		refuses(x, "touches past their most");
		// (The bridge's, and the builder's the same bytes.)
		char why[64];
		int object, touch;
		assert(Bridge::load(1, four.data(), four.size(), why, sizeof(why)) && Bridge::begin(1, 0, 0, 30) && Bridge::choose(0));
		assert(Bridge::stepTouches() == 2 && Bridge::stepTouch(0, object, touch) && object == 517 && touch == kTouchable && Bridge::stepTouch(1, object, touch) && object == 518 && touch == kUntouchable && !Bridge::stepTouch(2, object, touch));
		Bridge::fileBegin(305, 9, 76, "one coin", "a purse of ", " coins");
		for (const Talk &t : dt.talks) {
			const int ti = t.also.empty() ? Bridge::fileTalk(t.room, t.object, t.kind, t.costume, t.reads) : Bridge::fileTalk(t.room, t.object, t.kind, t.costume, t.reads, t.also.data(), (int)t.also.size());
			for (size_t m = 0; m < t.menus.size(); ++m) assert(Bridge::fileMenu(ti) == (int)m);
			auto build = [&](const Step &st) {
				Bridge::stepNew();
				for (const Line &l : st.lines) Bridge::stepAddLine(l.speaker, l.costume, l.color, l.text.c_str());
				for (const auto &l : st.leaves) Bridge::stepAddLeave(l.first, l.second);
				Bridge::stepSetMoney(st.money);
				for (const Given &g : st.given) Bridge::stepAddGiven(g.room, g.object, g.name.c_str());
				for (int k : st.taken) Bridge::stepAddTaken(k);
				for (const auto &p : st.pictures) Bridge::stepAddPicture(p.first, p.second);
				Bridge::stepSetNext(st.next);
				if (st.goesRoom) Bridge::stepSetGoes(st.goesRoom, st.goesX, st.goesY, st.goesFacing);
				for (const auto &p : st.touches) { Bridge::stepAddTouch(p.first, p.second); Bridge::stepAddTouch(p.first, kUntouchable); } // (a thing twice: its first)
			};
			for (const Opening &o : t.openings) {
				build(o.step);
				assert(o.also.empty() ? Bridge::fileOpening(ti, o.value, o.moneyFrom, o.moneyTo) : Bridge::fileOpening(ti, o.value, o.also.data(), (int)o.also.size(), o.moneyFrom, o.moneyTo));
			}
			for (size_t m = 0; m < t.menus.size(); ++m)
				for (const Choice &c : t.menus[m].choices) {
					const int ci = Bridge::fileChoice(ti, (int)m, c.id, c.text.c_str());
					build(c.step);
					assert(ci >= 0 && Bridge::fileChoiceStep(ti, (int)m, ci));
				}
		}
		const int size = Bridge::written(nullptr, 0);
		std::vector<uint8_t> out(size > 0 ? size : 0);
		assert(size == (int)four.size() && Bridge::written(out.data(), size) == size && out == four);
		Bridge::clear();
	}
	// ---- From 0462 a strip's pages ("SVQ6", only where a choice is past
	// its first page). ----
	{
		const Data dp = pagedData();
		const std::vector<uint8_t> five = write(dp);
		Data in;
		assert(!std::memcmp(five.data(), "SVQ6", 4) && parse(five.data(), five.size(), in, error) && same(dp, in) && in.icons.size() == 14);
		const Menu &pm = in.talks[4].menus[0];
		assert(pm.choices.size() == 13 && pm.choices[0].page == 0 && pm.choices[7].page == 0 && pm.choices[8].page == 1 && pm.choices[12].page == 1 && in.talks[5].menus[0].choices[1].page == 0);
		// (Every choice on its first page: as before, "SVQ3", the same bytes as
		// such a talk's; with a step's touches "SVQ6" keeps them too.)
		Data flat = dp;
		for (Choice &c : flat.talks[4].menus[0].choices) c.page = 0;
		const std::vector<uint8_t> three = write(flat);
		assert(!std::memcmp(three.data(), "SVQ3", 4) && !std::memcmp(write(iconData()).data(), "SVQ3", 4));
		Data touched = dp;
		touched.talks[4].menus[0].choices[9].step.touches.push_back(std::make_pair(600, kUntouchable));
		const std::vector<uint8_t> tb = write(touched);
		assert(!std::memcmp(tb.data(), "SVQ6", 4) && parse(tb.data(), tb.size(), in, error) && same(touched, in) && in.talks[4].menus[0].choices[9].step.touches.size() == 1 && in.talks[4].menus[0].choices[9].page == 1);
		// (From 0462, as stacked on 0421's "SVQ5": a step's things of other
		// places and a choice's page together, "SVQ6", read back whole; the
		// same with every choice on its first page, "SVQ5" as 0421 writes it.)
		Data away = touched;
		Elsewhere there; there.room = 57; there.object = 600; there.picture = 1; there.touch = kTouchable;
		away.talks[4].menus[0].choices[9].step.elsewhere.push_back(there);
		const std::vector<uint8_t> ab = write(away);
		assert(!std::memcmp(ab.data(), "SVQ6", 4) && parse(ab.data(), ab.size(), in, error) && same(away, in) && in.talks[4].menus[0].choices[9].step.elsewhere.size() == 1 && in.talks[4].menus[0].choices[9].page == 1 && in.talks[4].menus[0].choices[12].page == 1);
		Data awayFlat = away;
		for (Choice &c : awayFlat.talks[4].menus[0].choices) c.page = 0;
		const std::vector<uint8_t> af = write(awayFlat);
		assert(!std::memcmp(af.data(), "SVQ5", 4) && parse(af.data(), af.size(), in, error) && same(awayFlat, in) && in.talks[4].menus[0].choices[9].step.elsewhere.size() == 1);
		// (Older files read as written, each choice on page 0: "SVQ3" and
		// "SVQ4" of the same talks.)
		assert(parse(three.data(), three.size(), in, error) && same(flat, in));
		for (const Choice &c : in.talks[4].menus[0].choices) assert(c.page == 0);
		Data flatTouched = touched;
		for (Choice &c : flatTouched.talks[4].menus[0].choices) c.page = 0;
		const std::vector<uint8_t> four = write(flatTouched);
		assert(!std::memcmp(four.data(), "SVQ4", 4) && parse(four.data(), four.size(), in, error) && same(flatTouched, in) && in.talks[4].menus[0].choices[12].page == 0);
		// (Damaged: cut short anywhere, longer, a version past it, each byte
		// flipped refused or read back whole, its pages as they may be.)
		for (size_t n = 0; n < five.size(); n += (n < 64 || five.size() - n < 64) ? 1 : 5) { Data out; assert(!parse(five.data(), n, out, error) && out.talks.empty()); }
		std::vector<uint8_t> longer = five;
		longer.push_back(0);
		assert(!parse(longer.data(), longer.size(), in, error) && error == "longer than it says");
		std::vector<uint8_t> seven = five;
		// (From 0508 a version past the newest refused; from 0570, stacked, the
		// newest is kNewestVersion, "SVQ8".)
		seven[3] = (uint8_t)('0' + kNewestVersion + 1); // (from 0570 the first past the newest a file may be)
		assert(!parse(seven.data(), seven.size(), in, error) && error == "not a talks file");
		int refused = 0;
		for (size_t at = 4; at < five.size(); at += at < 1200 ? 1 : 3)
			for (int bit = 0; bit < 8; bit += 3) {
				std::vector<uint8_t> flipped = five;
				flipped[at] ^= (uint8_t)(1 << bit);
				Data out;
				std::string why;
				if (!parse(flipped.data(), flipped.size(), out, why)) { ++refused; assert(out.talks.empty() && !why.empty()); continue; }
				const std::vector<uint8_t> again = write(out);
				Data twice;
				assert(parse(again.data(), again.size(), twice, why) && same(out, twice));
				for (const Talk &t : out.talks)
					for (const Menu &m : t.menus)
						for (size_t k = 0; k < m.choices.size(); ++k) assert(k ? m.choices[k].page >= m.choices[k - 1].page && m.choices[k].page <= m.choices[k - 1].page + 1 : m.choices[k].page == 0);
			}
		assert(refused > 0);
		auto refuses = [&](Data x, const char *why) {
			const std::vector<uint8_t> w = write(x);
			Data out;
			std::string e;
			const bool ok = parse(w.data(), w.size(), out, e);
			if (ok) std::printf("not refused: %s\n", why);
			assert(!ok && out.talks.empty() && e == "a choice's page");
		};
		Data x = dp;
		x.talks[4].menus[0].choices[0].page = 1;
		refuses(x, "a menu's first choice past its first page");
		x = dp;
		x.talks[4].menus[0].choices[12].page = 3;
		refuses(x, "a page passed over");
		x = dp;
		x.talks[4].menus[0].choices[10].page = 0;
		refuses(x, "a page back");
		x = dp;
		x.talks[0].menus[0].choices[1].page = 2;
		refuses(x, "a text's choice two pages on");
		// (The bridge's: each choice's page as its menu shows them, none past
		// its choices; the builder's the same bytes.)
		char why[64];
		assert(Bridge::load(6, five.data(), five.size(), why, sizeof(why)) && Bridge::begin(6, 4, 0, 0) && Bridge::menuUp() && Bridge::choices() == 13);
		int id;
		char text[64];
		assert(Bridge::choicePage(0) == 0 && Bridge::choicePage(7) == 0 && Bridge::choicePage(8) == 1 && Bridge::choicePage(12) == 1 && Bridge::choicePage(13) == 0 && Bridge::choicePage(-1) == 0);
		assert(Bridge::choice(12, id, text, sizeof(text)) && id == 1009 && Bridge::choose(12) && Bridge::menuUp() && Bridge::choicePage(10) == 1);
		Bridge::end();
		assert(Bridge::choicePage(0) == 0);
		Bridge::fileBegin(305, 9, 76, "one coin", "a purse of ", " coins");
		assert(!Bridge::fileChoicePage(0, 0, 0, 1));
		for (const Talk &t : dp.talks) {
			const int ti = t.also.empty() ? Bridge::fileTalk(t.room, t.object, t.kind, t.costume, t.reads) : Bridge::fileTalk(t.room, t.object, t.kind, t.costume, t.reads, t.also.data(), (int)t.also.size());
			for (size_t m = 0; m < t.menus.size(); ++m) assert(Bridge::fileMenu(ti) == (int)m);
			auto build = [&](const Step &st) {
				Bridge::stepNew();
				for (const Line &l : st.lines) Bridge::stepAddLine(l.speaker, l.costume, l.color, l.text.c_str());
				for (const auto &l : st.leaves) Bridge::stepAddLeave(l.first, l.second);
				Bridge::stepSetMoney(st.money);
				for (const Given &g : st.given) Bridge::stepAddGiven(g.room, g.object, g.name.c_str());
				for (int k : st.taken) Bridge::stepAddTaken(k);
				for (const auto &p : st.pictures) Bridge::stepAddPicture(p.first, p.second);
				Bridge::stepSetNext(st.next);
				if (st.goesRoom) Bridge::stepSetGoes(st.goesRoom, st.goesX, st.goesY, st.goesFacing);
			};
			for (const Opening &o : t.openings) {
				build(o.step);
				assert(o.also.empty() ? Bridge::fileOpening(ti, o.value, o.moneyFrom, o.moneyTo) : Bridge::fileOpening(ti, o.value, o.also.data(), (int)o.also.size(), o.moneyFrom, o.moneyTo));
			}
			for (size_t m = 0; m < t.menus.size(); ++m)
				for (const Choice &c : t.menus[m].choices) {
					const int ci = Bridge::fileChoice(ti, (int)m, c.id, c.text.c_str());
					build(c.step);
					assert(ci >= 0 && Bridge::fileChoiceStep(ti, (int)m, ci) && Bridge::fileChoicePage(ti, (int)m, ci, c.page));
					assert(!Bridge::fileChoicePage(ti, (int)m, ci + 1, 0) && !Bridge::fileChoicePage(ti, (int)m, ci, -1) && !Bridge::fileChoicePage(ti, (int)m, ci, 256));
				}
		}
		for (const Icon &i : dp.icons) {
			std::vector<uint8_t> mask, rgb;
			for (uint32_t c : i.picture) { mask.push_back(c >> 24 ? 1 : 0); rgb.push_back(c >> 16 & 0xFF); rgb.push_back(c >> 8 & 0xFF); rgb.push_back(c & 0xFF); }
			assert(Bridge::fileIcon(i.room, i.id, i.width, i.height, mask.data(), rgb.data()));
		}
		const int size = Bridge::written(nullptr, 0);
		std::vector<uint8_t> out(size > 0 ? size : 0);
		assert(size == (int)five.size() && Bridge::written(out.data(), size) == size && out == five);
		Bridge::clear();
	}
	std::puts("PASS: from 0462 a strip's pages (\"SVQ6\" only where a choice is past its first page, with touches too; \"SVQ3\" and \"SVQ4\" read as written, each choice on page 0; damaged ones refused, a choice's page out of turn refused; the bridge's pages, the builder's same bytes)");
	// ---- From 0508 a wait ("SVQ7", only where a menu is one). ----
	{
		Data dw = data();
		Menu waits;
		waits.wait = 27;
		waits.choices.push_back(choice(333, "", kEnd));
		waits.choices[0].step.lines.clear(); // (the thing given: no line of the one played)
		waits.choices[0].step.money = 478;
		waits.choices[0].step.leaves.push_back(std::make_pair(0x8000 + 103, 1));
		waits.choices[0].step.taken.push_back(333);
		dw.talks[1].menus.push_back(waits);
		dw.talks[1].openings[0].step.next = (int)dw.talks[1].menus.size() - 1;
		const std::vector<uint8_t> w7 = write(dw);
		Data in;
		assert(!std::memcmp(w7.data(), "SVQ7", 4) && parse(w7.data(), w7.size(), in, error) && same(dw, in));
		assert(in.talks[1].menus.back().wait == 27 && in.talks[1].menus.back().choices.size() == 1 && in.talks[1].menus.back().choices[0].text.empty() && !in.talks[1].menus[0].wait);
		// (With no wait: as before, the same bytes.)
		assert(write(data())[3] == '2');
		// (Refused: a wait of two choices, a wait's thing 0, another menu's
		// choice of no text; cut short anywhere.)
		auto refused = [&](const Data &x, const char *why) {
			const std::vector<uint8_t> b = write(x);
			Data out;
			std::string e;
			const bool ok = parse(b.data(), b.size(), out, e);
			if (ok) std::printf("not refused: %s\n", why);
			assert(!ok && out.talks.empty());
		};
		Data x = dw;
		x.talks[1].menus.back().choices.push_back(choice(334, "", kEnd));
		refused(x, "a wait of two choices");
		x = dw;
		x.talks[1].menus.back().choices[0].id = 0;
		refused(x, "a wait's thing 0");
		x = dw;
		x.talks[1].menus[0].choices[0].text.clear();
		refused(x, "a choice of no text, not a wait's");
		for (size_t n = 0; n < w7.size(); ++n) { Data out; assert(!parse(w7.data(), n, out, error) && out.talks.empty()); }
		// (The bridge's: begun, the wait up, its costume and its one choice,
		// chosen; the builder's the same bytes.)
		char why[64];
		assert(Bridge::load(7, w7.data(), w7.size(), why, sizeof(why)) && Bridge::begin(7, 1, 0, 0) && Bridge::menuUp() && Bridge::menuWait() == 27 && Bridge::choices() == 1);
		int id;
		char text[64];
		assert(Bridge::choice(0, id, text, sizeof(text)) && id == 333 && !*text && Bridge::choose(0) && Bridge::stepMoney() == 478 && !Bridge::menuUp() && !Bridge::menuWait());
		Bridge::end();
		assert(Bridge::begin(7, 0, 0, 30) && Bridge::menuUp() && !Bridge::menuWait());
		Bridge::end();
		Bridge::fileBegin(305, 9, 76, "one coin", "a purse of ", " coins");
		assert(!Bridge::fileMenuWait(0, 0, 27));
		for (const Talk &t : dw.talks) {
			const int ti = t.also.empty() ? Bridge::fileTalk(t.room, t.object, t.kind, t.costume, t.reads) : Bridge::fileTalk(t.room, t.object, t.kind, t.costume, t.reads, t.also.data(), (int)t.also.size());
			for (size_t m = 0; m < t.menus.size(); ++m) {
				assert(Bridge::fileMenu(ti) == (int)m);
				if (t.menus[m].wait) assert(!Bridge::fileMenuWait(ti, (int)m, 0) && Bridge::fileMenuWait(ti, (int)m, t.menus[m].wait));
			}
			auto build = [&](const Step &st) {
				Bridge::stepNew();
				for (const Line &l : st.lines) Bridge::stepAddLine(l.speaker, l.costume, l.color, l.text.c_str());
				for (const auto &l : st.leaves) Bridge::stepAddLeave(l.first, l.second);
				Bridge::stepSetMoney(st.money);
				for (const Given &g : st.given) Bridge::stepAddGiven(g.room, g.object, g.name.c_str());
				for (int k : st.taken) Bridge::stepAddTaken(k);
				for (const auto &p : st.pictures) Bridge::stepAddPicture(p.first, p.second);
				Bridge::stepSetNext(st.next);
				if (st.goesRoom) Bridge::stepSetGoes(st.goesRoom, st.goesX, st.goesY, st.goesFacing);
			};
			for (const Opening &o : t.openings) {
				build(o.step);
				assert(o.also.empty() ? Bridge::fileOpening(ti, o.value, o.moneyFrom, o.moneyTo) : Bridge::fileOpening(ti, o.value, o.also.data(), (int)o.also.size(), o.moneyFrom, o.moneyTo));
			}
			for (size_t m = 0; m < t.menus.size(); ++m)
				for (const Choice &c : t.menus[m].choices) {
					const int ci = Bridge::fileChoice(ti, (int)m, c.id, c.text.c_str());
					build(c.step);
					assert(ci >= 0 && Bridge::fileChoiceStep(ti, (int)m, ci));
				}
		}
		const int size = Bridge::written(nullptr, 0);
		std::vector<uint8_t> out(size > 0 ? size : 0);
		assert(size == (int)w7.size() && Bridge::written(out.data(), size) == size && out == w7);
		Bridge::clear();
	}
	std::puts("PASS: from 0508 a wait (\"SVQ7\" only where a menu is one: its costume, its one choice the thing given, of no text; read as written, as before without; refused of two choices, of thing 0, cut short; the bridge's wait up and chosen, the builder's same bytes)");
	std::puts("PASS: from 0320 a step's touches (\"SVQ4\" only where a step has any, with icons too; read as written, damaged ones refused, the bridge's, the builder's same bytes), 0302's \"SVQ1\" read as written");
	// ---- From 0421 what a step leaves of other places' things ("SVQ5"). ----
	{
		auto at = [](int room, int object, int picture, int touch) { Elsewhere e; e.room = room; e.object = object; e.picture = picture; e.touch = touch; return e; };
		Data dt = data();
		Step &st = dt.talks[0].menus[0].choices[0].step;
		st.touches.push_back(std::make_pair(517, kTouchable));
		st.elsewhere.push_back(at(57, 600, 1, kTouchable));
		st.elsewhere.push_back(at(57, 598, 0, kUntouchable));
		st.elsewhere.push_back(at(13, 93, 1, 0));
		const std::vector<uint8_t> five = write(dt);
		Data in;
		assert(!std::memcmp(five.data(), "SVQ5", 4) && parse(five.data(), five.size(), in, error) && same(dt, in) && in.icons.empty());
		const Step &got = in.talks[0].menus[0].choices[0].step;
		assert(got.elsewhere.size() == 3 && got.elsewhere[0] == at(57, 600, 1, kTouchable) && got.elsewhere[2] == at(13, 93, 1, 0) && got.touches.size() == 1);
		assert(in.talks[0].menus[0].choices[1].step.elsewhere.empty() && !(got == in.talks[0].menus[0].choices[1].step));
		// (One of another picture is another step.)
		Step other = got;
		other.elsewhere[0].picture = 2;
		assert(!(other == got));
		// (With none: as before, "SVQ2" and "SVQ4"; with icons, "SVQ5" too.)
		assert(write(data()) == bytes);
		Data touchOnly = data();
		touchOnly.talks[0].menus[0].choices[0].step.touches.push_back(std::make_pair(517, kTouchable));
		assert(!std::memcmp(write(touchOnly).data(), "SVQ4", 4));
		Data both = iconData();
		both.talks[4].menus[0].choices[0].step.elsewhere.push_back(at(11, 52, 1, kUntouchable));
		const std::vector<uint8_t> b = write(both);
		assert(!std::memcmp(b.data(), "SVQ5", 4) && parse(b.data(), b.size(), in, error) && same(both, in) && in.icons.size() == 4);
		// (Damaged: cut short anywhere, longer, of no room, of no thing, a touch
		// of none, a thing of a room twice, past their most.)
		for (size_t n = 0; n < five.size(); ++n) { Data out; assert(!parse(five.data(), n, out, error) && out.talks.empty()); }
		std::vector<uint8_t> longer = five;
		longer.push_back(0);
		assert(!parse(longer.data(), longer.size(), in, error) && error == "longer than it says");
		auto refuses = [&](Data x, const char *why) {
			const std::vector<uint8_t> w = write(x);
			Data out;
			std::string e;
			const bool ok = parse(w.data(), w.size(), out, e);
			if (ok) std::printf("not refused: %s\n", why);
			assert(!ok && out.talks.empty());
		};
		Data x = dt;
		x.talks[0].menus[0].choices[0].step.elsewhere[0].room = 0;
		refuses(x, "a thing elsewhere of no room");
		x = dt;
		x.talks[0].menus[0].choices[0].step.elsewhere[1].object = 0;
		refuses(x, "a thing elsewhere of no thing");
		x = dt;
		x.talks[0].menus[0].choices[0].step.elsewhere[1].touch = 3;
		refuses(x, "a thing elsewhere's touch of none");
		x = dt;
		x.talks[0].menus[0].choices[0].step.elsewhere[1].object = 600;
		refuses(x, "a thing of a room twice");
		x = dt;
		x.talks[0].menus[0].choices[0].step.elsewhere[1].room = 58; // (another room's thing of that number: fine)
		assert(parse(write(x).data(), write(x).size(), in, error));
		x = dt;
		for (int k = 0; k <= kMostElsewhere; ++k) x.talks[0].menus[0].choices[1].step.elsewhere.push_back(at(57, 700 + k, 1, 0));
		refuses(x, "things elsewhere past their most");
		// (The bridge's, and the builder's the same bytes: a thing of a room
		// twice its first.)
		char why[64];
		int room, object, picture, touch;
		assert(Bridge::load(1, five.data(), five.size(), why, sizeof(why)) && Bridge::begin(1, 0, 0, 30) && Bridge::choose(0));
		assert(Bridge::stepElsewheres() == 3 && Bridge::stepElsewhere(0, room, object, picture, touch) && room == 57 && object == 600 && picture == 1 && touch == kTouchable);
		assert(Bridge::stepElsewhere(2, room, object, picture, touch) && room == 13 && object == 93 && picture == 1 && touch == 0 && !Bridge::stepElsewhere(3, room, object, picture, touch));
		Bridge::fileBegin(305, 9, 76, "one coin", "a purse of ", " coins");
		for (const Talk &t : dt.talks) {
			const int ti = t.also.empty() ? Bridge::fileTalk(t.room, t.object, t.kind, t.costume, t.reads) : Bridge::fileTalk(t.room, t.object, t.kind, t.costume, t.reads, t.also.data(), (int)t.also.size());
			for (size_t m = 0; m < t.menus.size(); ++m) assert(Bridge::fileMenu(ti) == (int)m);
			auto build = [&](const Step &s) {
				Bridge::stepNew();
				for (const Line &l : s.lines) Bridge::stepAddLine(l.speaker, l.costume, l.color, l.text.c_str());
				for (const auto &l : s.leaves) Bridge::stepAddLeave(l.first, l.second);
				Bridge::stepSetMoney(s.money);
				for (const Given &g : s.given) Bridge::stepAddGiven(g.room, g.object, g.name.c_str());
				for (int k : s.taken) Bridge::stepAddTaken(k);
				for (const auto &p : s.pictures) Bridge::stepAddPicture(p.first, p.second);
				Bridge::stepSetNext(s.next);
				if (s.goesRoom) Bridge::stepSetGoes(s.goesRoom, s.goesX, s.goesY, s.goesFacing);
				for (const auto &p : s.touches) Bridge::stepAddTouch(p.first, p.second);
				for (const Elsewhere &e : s.elsewhere) { Bridge::stepAddElsewhere(e.room, e.object, e.picture, e.touch); Bridge::stepAddElsewhere(e.room, e.object, 9, kUntouchable); }
			};
			for (const Opening &o : t.openings) {
				build(o.step);
				assert(o.also.empty() ? Bridge::fileOpening(ti, o.value, o.moneyFrom, o.moneyTo) : Bridge::fileOpening(ti, o.value, o.also.data(), (int)o.also.size(), o.moneyFrom, o.moneyTo));
			}
			for (size_t m = 0; m < t.menus.size(); ++m)
				for (const Choice &c : t.menus[m].choices) {
					const int ci = Bridge::fileChoice(ti, (int)m, c.id, c.text.c_str());
					build(c.step);
					assert(ci >= 0 && Bridge::fileChoiceStep(ti, (int)m, ci));
				}
		}
		const int size = Bridge::written(nullptr, 0);
		std::vector<uint8_t> out(size > 0 ? size : 0);
		assert(size == (int)five.size() && Bridge::written(out.data(), size) == size && out == five);
		Bridge::clear();
		// (The catalog's: Day of the Tentacle's global script 19 its talks'
		// only script of kWorldTalkCutAways, Washington's idle and his talk's
		// 216 at 5, each of its row's place; no other game's.)
		using namespace Scummverse::WorldCatalog;
		const int tentacle = 5;
		assert(worldTalkCutAway(tentacle, 19) && !worldTalkCutAway(tentacle, 15) && worldTalkCutAways(tentacle) && !worldTalkCutAways(1) && !worldTalkCutAways(9));
		assert(worldTalkIdle(tentacle, 13, 206) && !worldTalkIdle(tentacle, 13, 203) && !worldTalkIdle(tentacle, 11, 206));
		assert(worldTalkNever(tentacle, 13, 86, 216, 5) && !worldTalkNever(tentacle, 13, 86, 216, 6) && !worldTalkNever(tentacle, 13, 86, 0x8000 + 12, 1));
		bool talk = false;
		for (const WorldTalk &t : kWorldTalks)
			if (t.game == tentacle && t.room == 13 && t.object == 86 && t.kind == kWorldVerbTalk) talk = t.reads == 0x8000 + 12 && t.also[0] == 0x8000 + 188 && t.also[1] == 216 && !t.also[2];
		assert(talk && worldKeptValue(tentacle, 0x8000 + 12) && worldKeptValue(tentacle, 0x8000 + 188) && worldKeptValue(tentacle, 216));
		for (const WorldTalkNever &n : kWorldTalkNevers) assert(worldKeptValue(n.game, n.var));
		assert(sizeof(kWorldTalkCutAways) / sizeof(kWorldTalkCutAways[0]) == 2 && worldTalkCutAway(tentacle, 82) && sizeof(kWorldTalkIdles) / sizeof(kWorldTalkIdles[0]) == 1);
	}
	std::puts("PASS: from 0421 a step's things of other places (\"SVQ5\" only where a step has any, with icons too; read as written, damaged ones refused, the bridge's, the builder's same bytes), the catalog's rows of the scripts that leave them (Day of the Tentacle's global script 19), of a talk's place's idle and of a value a talk is never begun at");
	std::puts("PASS: from 0318 choices drawn by icons (\"SVQ3\": by place and number, read as written, an older file and one of texts as before, damaged ones refused, the bridge's pictures, the builder's same bytes, on four threads)");

	// ---- From 0320 a talk's own values: each question asked once. ----
	{
		// (Menu 0: a question setting 112 (back to it), one leading to menu 1,
		// goodbye; menu 1: two questions setting 113 and 114, each back to 0.)
		Data q;
		Talk t;
		t.room = 14; t.object = 127; t.kind = 10; t.costume = 23;
		Opening o;
		o.step.next = 0;
		t.openings.push_back(o);
		Menu top, sub;
		top.choices.push_back(choice(120, "Cargo?", 0));
		top.choices[0].step.leaves.push_back(std::make_pair(0x8000 + 112, 1));
		top.choices.push_back(choice(123, "More?", 1));
		top.choices.push_back(choice(125, "Bye.", kEnd));
		sub.choices.push_back(choice(120, "This?", 0));
		sub.choices[0].step.leaves.push_back(std::make_pair(0x8000 + 113, 1));
		sub.choices.push_back(choice(121, "That?", 0));
		sub.choices[1].step.leaves.push_back(std::make_pair(0x8000 + 114, 1));
		t.menus.push_back(top);
		t.menus.push_back(sub);
		q.talks.push_back(t);
		const std::vector<int> none, cargo = {0x8000 + 112}, both = {0x8000 + 113, 0x8000 + 114}, one = {0x8000 + 113};
		assert(!setAside(t, 0, 0, none) && setAside(t, 0, 0, cargo) && !setAside(t, 0, 1, cargo) && !setAside(t, 0, 2, both));
		assert(setAside(t, 0, 1, both) && !setAside(t, 0, 1, one) && setAside(t, 1, 0, one) && !setAside(t, 1, 1, one) && !setAside(t, 9, 0, both) && !setAside(t, 0, 9, both));
		// (A menu leading back to itself not followed; nor one past the most deep.)
		Talk loop = t;
		loop.menus[1].choices[1].step.next = 1;
		loop.menus[1].choices[1].step.leaves.clear();
		assert(!setAside(loop, 1, 1, both) && !setAside(loop, 0, 1, both) && !setAside(t, 0, 1, both, kMostAsideDepth));
		const std::vector<uint8_t> b = write(q);
		char why[64], text[64];
		int id;
		assert(Bridge::load(3, b.data(), b.size(), why, sizeof(why)) && Bridge::begin(3, 0, 0, 0));
		const int vars[] = {0x8000 + 112, 0x8000 + 113, 0x8000 + 114}, clear[] = {0, 0, 0}, asked[] = {1, 1, 1};
		Bridge::ownValues(vars, clear, 3);
		assert(Bridge::choices() == 3 && Bridge::choose(0) && Bridge::choices() == 2 && Bridge::choice(0, id, text, sizeof(text)) && id == 123);
		assert(Bridge::choose(0) && Bridge::choices() == 2 && Bridge::choose(1) && Bridge::choices() == 2 && Bridge::choose(0) && Bridge::choices() == 1 && Bridge::choice(0, id, text, sizeof(text)) && id == 120);
		assert(Bridge::choose(0) && Bridge::menuUp() && Bridge::choices() == 1 && Bridge::choice(0, id, text, sizeof(text)) && id == 125 && !Bridge::choose(1));
		// (Begun with them asked already: set aside from the start; with none
		// of them its own, none set aside.)
		assert(Bridge::begin(3, 0, 0, 0));
		Bridge::ownValues(vars, asked, 3);
		assert(Bridge::choices() == 1 && Bridge::choose(0) && !Bridge::menuUp());
		assert(Bridge::begin(3, 0, 0, 0));
		Bridge::ownValues(nullptr, nullptr, 0);
		assert(Bridge::choices() == 3);
		// (A menu of none left: none, the talk over.)
		Data all = q;
		all.talks[0].menus[0].choices.erase(all.talks[0].menus[0].choices.begin() + 2);
		all.talks[0].menus[0].choices.erase(all.talks[0].menus[0].choices.begin() + 1);
		const std::vector<uint8_t> c = write(all);
		assert(Bridge::load(3, c.data(), c.size(), why, sizeof(why)) && Bridge::begin(3, 0, 0, 0) && Bridge::active());
		Bridge::ownValues(vars, asked, 3);
		assert(!Bridge::menuUp() && Bridge::choices() == 0 && !Bridge::choose(0));
		Bridge::clear();
	}
	std::puts("PASS: from 0320 a talk's own values setting its choices aside (a question asked once; one leading to a menu of only such; a menu of none the talk's end), through the bridge");
	// ---- From 0352 choices not shown: things to show not carried. ----
	{
		// (Menu 0: a question back to it, "show" leading to menu 1; menu 1:
		// its cancel back to 0 and two things to show.)
		Data q;
		Talk t;
		t.room = 132; t.object = 0x6C00; t.kind = 10;
		Opening o;
		o.step.next = 0;
		t.openings.push_back(o);
		Menu top, show;
		top.choices.push_back(choice(120, "Hello?", 0));
		top.choices.push_back(choice(124, "Show.", 1));
		show.choices.push_back(choice(14, "Never mind.", 0));
		show.choices.push_back(choice(337, "Pass.", kEnd));
		show.choices.push_back(choice(520, "Other pass.", kEnd));
		t.menus.push_back(top);
		t.menus.push_back(show);
		q.talks.push_back(t);
		const std::vector<uint8_t> b = write(q);
		char why[64], text[64];
		int id;
		assert(Bridge::load(3, b.data(), b.size(), why, sizeof(why)) && Bridge::begin(3, 0, 0, 0));
		const int neither[] = {337, 520}, other[] = {520};
		Bridge::notShown(neither, 2);
		assert(Bridge::choices() == 2 && Bridge::choose(1) && Bridge::choices() == 1 && Bridge::choice(0, id, text, sizeof(text)) && id == 14 && !Bridge::choose(1));
		Bridge::notShown(other, 1);
		assert(Bridge::choices() == 2 && Bridge::choice(1, id, text, sizeof(text)) && id == 337 && Bridge::choose(1) && !Bridge::menuUp());
		// (Begun again: none hidden; ended, likewise.)
		assert(Bridge::begin(3, 0, 0, 0) && Bridge::choose(1) && Bridge::choices() == 3);
		Bridge::notShown(neither, 2);
		Bridge::end();
		assert(Bridge::begin(3, 0, 0, 0) && Bridge::choose(1) && Bridge::choices() == 3);
		// (A menu of every choice hidden: none, the talk over.)
		const int all[] = {14, 337, 520};
		Bridge::notShown(all, 3);
		assert(!Bridge::menuUp() && Bridge::choices() == 0 && !Bridge::choose(0));
		Bridge::notShown(nullptr, 0);
		assert(Bridge::menuUp() && Bridge::choices() == 3);
		Bridge::clear();
	}
	std::puts("PASS: from 0352 choices not shown (things to show not carried; a menu of none the talk's end), through the bridge");
	// ---- The catalog's rows (from 0302). ----
	{
		using namespace Scummverse::WorldCatalog;
		const int games = worldGameCount();
		assert(kWorldTalkAlso <= kMostAlso);
		for (const WorldTalk &t : kWorldTalks) {
			assert(t.game >= 0 && t.game < games && !worldHome(t.game) && (worldTalkChoices(t.game) || worldTalkIcons(t.game) || worldTalkTopics(t.game)) && t.object > 0 && t.kind >= kWorldVerbWalk && t.kind < 32);
			assert(!worldTalkChoices(t.game) || !worldTalkIcons(t.game)); // (from 0318: one way of choosing)
			assert(!worldTalkTopics(t.game) || (!worldTalkChoices(t.game) && !worldTalkIcons(t.game))); // (from 0463 topics, The Dig's)
			// (From 0318 one of its cast talked to, as its thing: a game of icons'.)
			// (From 0397 a game's of verb menus too whose Talk to one of its cast
			// is its place's talk script, kWorldTalkPeople: Fate of Atlantis's.)
			assert(t.object < kWorldPersonThing || t.object == kWorldArrivalAnswer || ((worldTalkIcons(t.game) || worldTalkPerson(t.game) || worldTalkTopics(t.game)) && t.costume && t.object == kWorldPersonThing + t.costume));
			assert(!worldTalkPerson(t.game) || (worldTalkChoices(t.game) && !worldTalkIcons(t.game)));
			assert(!t.reads || worldKeptValue(t.game, t.reads) || worldDuelValue(t.game, t.reads) || worldCarriedValue(t.game, t.reads) || worldValueBits(t.game, t.reads)); // (from 0316 a fight's: the Sword Master beaten; from 0363 things carried; from 0536 several kept at once, kWorldValueBits: Day of the Tentacle's judges')
			// (From 0316 one begun by arriving: Walk, nobody's, by a value kept.
			// From 0445 or begun only by a value kept, kWorldTalkBegins: The
			// Curse's swamp, Murray's, by bit 366.)
			bool begunByKept = false;
			for (const WorldTalkBegin &b : kWorldTalkBegins) begunByKept = begunByKept || (b.game == t.game && b.room == t.room && b.object == kWorldArrivalAnswer && worldKeptValue(t.game, b.var));
			assert(t.object != kWorldArrivalAnswer || (t.kind == kWorldVerbWalk && !t.costume && (t.reads || (worldTalkBoxes(t.game, t.room) && worldTalkBoxes(t.game, t.room)->aimer) || begunByKept) && worldArrivalTalkRow(t.game, t.room) == &t)); // (from 0370 none read by a cannon's)
			// (From 0304 its further values: kept, after its first, each once, none
			// after a none.)
			for (int k = 0; k < kWorldTalkAlso; ++k) {
				// (From 0383 after none read where it is begun by a value written so,
				// kWorldTalkBegins: Rapp Scallion's, a script's at 0.)
				const bool begun = !t.reads && worldScriptTalk(t.game, t.object) && worldTalkBegin(t.game, t.room, t.object);
				assert(!t.also[k] || ((t.reads || begun) && (worldKeptValue(t.game, t.also[k]) || worldCarriedValue(t.game, t.also[k])) && t.also[k] != t.reads && (!k || t.also[k - 1]))); // (from 0330 things carried too)
				for (int j = 0; j < k; ++j) assert(!t.also[k] || t.also[j] != t.also[k]);
			}
			const WorldTalkChoices *c = worldTalkChoices(t.game);
			// (From 0627 or a game with no menus at all, its choices an empty range
			// and no choice variable read: Loom's, {game, 0, 1, 0}.)
			const bool noMenus = c && !c->choice && c->first == 1 && !c->last;
			assert(!c || noMenus || (c->first > 0 && c->last >= c->first && c->last - c->first < kMostChoices && c->choice > 0));
			assert(t.object != kWorldArrivalAnswer || t.object <= 0xFFFF); // (from 0316 written as its u16)
			// (A person's: of its game's cast in that place.)
			bool cast = !t.costume;
			for (const WorldCastGuest &g : kWorldCast) cast = cast || (g.game == t.game && g.room == t.room && g.guest.costume == t.costume);
			for (const WorldCastWhile &w : kWorldCastWhiles) cast = cast || (w.game == t.game && w.room == t.room && w.costume == t.costume); // (from 0397 there by kWorldCastWhiles: Sophia in the temple)
			// (From 0463 one of a game of topics who goes with the one played,
			// of kWorldSpeakers: The Dig's Brink.)
			for (const WorldSpeaker &sp : kWorldSpeakers) cast = cast || (worldTalkTopics(t.game) && sp.game == t.game && sp.costume == t.costume);
			assert(cast);
			int same = 0;
			for (const WorldTalk &o : kWorldTalks) same += o.game == t.game && o.room == t.room && o.kind == t.kind && o.costume == t.costume && (t.costume || o.object == t.object);
			assert(same == 1 && (!t.gives || worldTalkGives(t.game, t.gives)));
		}
		// (From 0437 each game's within a talks file's most, its talks and its
		// scripts' talks: a file is a game's. All games' rows together are past
		// it from 0437, Monkey Island 2's two more.)
		for (int g = 0; g < games; ++g) {
			int filed = 0;
			for (const WorldTalk &t : kWorldTalks) filed += t.game == g;
			for (const WorldScriptTalk &t : kWorldScriptTalks) filed += t.game == g;
			assert(filed <= kMostTalks);
		}
		// (From 0590 a money with no names is a count, as The Dig's life
		// crystals: then its setting script given, its place a room or 0.)
		for (const WorldMoney &m : kWorldMoneys) {
			assert(m.game >= 0 && m.game < games && m.var > 0 && m.object > 0 && (m.names > 0 || (m.names == 0 && m.set > 0)) && m.set >= 0 && m.place >= 0 && worldMoney(m.game) == &m && worldMoneyValue(m.game, m.var));
			assert(!worldKeptValue(m.game, m.var) && !worldKeptCount(m.game, m.var) && !worldDuelValue(m.game, m.var));
		}
		for (const WorldDoorValue &v : kWorldDoorValues) {
			assert(v.game >= 0 && v.game < games && worldKeptValue(v.game, v.var) && worldKeptValue(v.game, v.sets) && v.value && (v.var != v.sets || !v.to)); // (from 0601b one clearing its own value: `to` 0)
			const WorldLink *link = worldLinkFrom(v.game, v.room, v.door);
			assert(link);
		}
		// (From 0590 or a count, kWorldMoneys': The Dig's life crystals'.)
		for (const WorldEntryValue &v : kWorldEntryValues) assert(v.game >= 0 && v.game < games && (worldKeptValue(v.game, v.var) || (worldMoney(v.game) && !worldMoney(v.game)->names && worldMoney(v.game)->var == v.var)));
		// (From 0601b a door's walk by its own verb: only where kWorldVerbs names none.)
		for (const WorldDoorWalk &w : kWorldDoorWalks) {
			assert(w.game >= 0 && w.game < games && w.verb > 0);
			for (const WorldVerb &v : kWorldVerbs) assert(!(v.game == w.game && v.kind == kWorldVerbWalk));
		}
		// (From 0320 one an entry turns into another: both kept, neither the
		// other, its value one it can hold; a talk's own values: of a later
		// game with a talk, kept, each once, none a talk reads or its money.)
		for (const WorldEntryTurn &v : kWorldEntryTurns)
			assert(v.game >= 0 && v.game < games && worldKeptValue(v.game, v.var) && worldKeptValue(v.game, v.sets) && v.var != v.sets && worldKeptValueAs(v.game, v.var, v.value) == v.value && v.value && worldKeptValueAs(v.game, v.sets, v.to) == v.to);
		for (const WorldTalkOnce &o : kWorldTalkOnces) {
			assert(o.game >= 0 && o.game < games && !worldHome(o.game) && worldTalks(o.game) && worldKeptValue(o.game, o.var) && worldTalkOnce(o.game, o.var) && !worldMoneyValue(o.game, o.var));
			int same = 0;
			for (const WorldTalkOnce &x : kWorldTalkOnces) same += x.game == o.game && x.var == o.var;
			assert(same == 1);
			for (const WorldTalk &t : kWorldTalks) {
				assert(t.game != o.game || t.reads != o.var);
				for (int a : t.also) assert(t.game != o.game || a != o.var);
			}
		}
		// (Monkey Island 2's: the saw's sale, the bucket, the dealer; the pieces
		// of eight; the peg leg sawn, kept as its class, its way out calling the
		// woodsmith away, as 0301's rows read it; the mud in the bucket.)
		int mi2 = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "monkey2")) mi2 = g;
		assert(mi2 == 1 && worldExportVersion("monkey2") >= 40 && worldTalks(mi2));
		// (From 0627 Loom's one talk, room 47's first walk-in, begun by arriving
		// there; none before its version 58.)
		assert(worldTalks(2) == (worldExportVersion("loom") >= 58) && worldArrivalTalk(2, 47) && !worldArrivalTalk(2, 46));
		// (From 0316 Monkey Island's: the dock's and Meathook's house's begun by
		// arriving, the Sword Master's by her object talked to, her costume;
		// its things a talk gives the note; its version 42 on.)
		assert(worldTalks(0) && worldArrivalTalk(0, 83) && worldArrivalTalk(0, 37) && !worldArrivalTalk(0, 61) && worldTalkGives(0, 940) && !worldTalkGives(1, 940) && worldExportVersion("monkey") >= 42);
		// (From 0304 the bartender's talk by the rat in the soup, the cook
		// fired and the job taken, each kept; the job offered kept too.)
		int bar = 0;
		for (const WorldTalk &t : kWorldTalks)
			bar += t.game == mi2 && t.room == 9 && t.kind == kWorldVerbTalk && t.costume == 17 && t.reads == 0x8000 + 74 && t.also[0] == 0x8000 + 71 && t.also[1] == 0x8000 + 77 && t.also[2] == 0x8000 + 72 && t.gives == 85 && t.also[3] == kWorldCarriedLibraryCard; // (from 0670 the straw, 85, given; by the library card carried, 306)
		// (from 0330 by Largo's business, 72, too)
		assert(bar == 1 && worldKeptValue(mi2, 0x8000 + 94) && worldKeptValueAs(mi2, 0x8000 + 77, 1) == 1 && worldKeptValueAs(mi2, 0x8000 + 77, 2) == -1);
		assert(worldTalkGives(mi2, 540) && worldTalkGives(mi2, 124) && !worldTalkGives(mi2, 76) && worldTalkGives(mi2, 85) && !worldTalkGives(0, 85)); // (from 0670 85)
		const WorldMoney *money = worldMoney(mi2);
		assert(money && money->var == 305 && money->object == 76 && worldMoney(0) && worldMoney(0)->var == 194); // (from 0491 Monkey Island's pieces of eight too)
		const WorldKeptClass *leg = worldKeptClass(mi2, kWorldClassValue + 1);
		assert(leg && leg->object == 130 && leg->cls == 6 && worldKeptValue(mi2, kWorldClassValue + 1));
		int sawn = 0, mud = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			sawn += v.game == mi2 && v.room == 14 && v.object == 130 && v.kind == kWorldVerbUse && v.with == 540 && v.reads == kWorldClassValue + 1;
			mud += v.game == mi2 && v.room == 20 && v.kind == kWorldVerbUse && v.with == 124 && v.reads == 0x8000 + 367;
		}
		assert(sawn == 1 && mud == 3);
		bool away = false, cleared = false;
		for (const WorldDoorValue &v : kWorldDoorValues) away = away || (v.game == mi2 && v.room == 14 && v.door == 126 && v.var == 166 && v.sets == 0x8000 + 361 && v.to == 1);
		for (const WorldEntryValue &v : kWorldEntryValues) cleared = cleared || (v.game == mi2 && v.room == 14 && v.var == 166 && v.value == 0);
		assert(away && cleared);
		// (From 0320 Mad Marty's talk by his name's bit (753), his ten
		// questions' bits his own; the laundry's entry turning Largo under the
		// mud (368) into his laundry left (369).)
		int marty = 0, own = 0, turned = 0;
		for (const WorldTalk &t : kWorldTalks) marty += t.game == mi2 && t.room == 14 && t.object == 127 && t.kind == kWorldVerbTalk && t.costume == 23 && t.reads == 0x8000 + 753 && t.also[0] == kWorldCarriedValue + 0 && !t.also[1] && !t.gives; // (from 0330 by the ticket carried)
		for (int b = 112; b <= 121; ++b) own += worldTalkOnce(mi2, 0x8000 + b);
		for (const WorldEntryTurn &v : kWorldEntryTurns) turned += v.game == mi2 && v.room == 14 && v.var == 0x8000 + 368 && v.value == 1 && v.sets == 0x8000 + 369 && v.to == 1;
		assert(marty == 1 && own == 10 && !worldTalkOnce(mi2, 0x8000 + 753) && !worldTalkOnce(mi2, 0x8000 + 111) && !worldTalkOnce(0, 0x8000 + 112) && turned == 1 && worldExportVersion("monkey2") >= 41);
		// (Its start's scroll script let go elsewhere; Fate of Atlantis's left as
		// it is, its export as before; from 0307 Fate of Atlantis's let go too,
		// its export version 34 on.)
		int atlantis = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "atlantis")) atlantis = g;
		assert(worldScrollStart(mi2) && atlantis >= 0 && worldScrollStart(atlantis) && worldExportVersion("atlantis") >= 34 && !worldScrollStart(0));
		// (From 0318 Sam & Max's menus of icons: its strip, its talks, its
		// version.)
		int snm = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "samnmax")) snm = g;
		const WorldTalkIcons *strip = snm >= 0 ? worldTalkIcons(snm) : nullptr;
		assert(strip && strip->choice == 171 && strip->icons == 190 && strip->slots == 8 && strip->stripY == 176 && strip->slotWidth == 40 && strip->slots * strip->slotWidth <= 320);
		assert(strip->before == 1005 && strip->after == 1004 && strip->blankFirst == 1064 && strip->blankLast == 1067 && strip->with == 224 && strip->script == 194);
		assert(!worldTalkIcons(mi2) && !worldTalkChoices(snm) && worldTalks(snm) && worldExportVersion("samnmax") >= 34);
		for (const WorldTalkIcons &i : kWorldTalkIcons) assert(worldTalkIcons(i.game) == &i && i.slots > 0 && i.blankFirst <= i.blankLast && i.choice > 0);
		int people = 0, things = 0, cone = 0, doug = 0, freaks = 0, gives = 0;
		for (const WorldTalk &t : kWorldTalks) {
			if (t.game != snm || t.room == 57 || t.room == 11 || t.room == 48) continue; // (from 0521 room 57's, by its bits and giving the gourd; from 0539 room 11's, by the hand carried; from 0657 room 48's, the VR attendant's: tools/test_panel.cpp's cases)
			people += t.object == kWorldPersonThing + t.costume;
			things += t.object < kWorldPersonThing;
			cone += t.room == 17 && t.object == 174 && t.costume == 81;
			doug += t.room == 23 && t.costume == 102;
			freaks += t.room == 16 && !t.costume && t.object >= 153 && t.object <= 155;
			// (From 0401 the psychic repairman's tool and the bouncer's
			// pamphlets given, the only ones that give.)
			assert(t.kind == kWorldVerbTalk && !t.reads && (!t.gives || (t.room == 30 && t.costume == 158 && t.gives == 298) || (t.room == 52 && t.costume == 253 && t.gives == 485)));
			gives += t.gives != 0;
		}
		assert(people == 12 && things == 4 && cone == 1 && doug == 1 && freaks == 3 && gives == 2 && worldExportVersion("samnmax") >= 37); // (from 0401: 5 people before, none giving; from 0449 9, room 53's of costume 267; from 0462 13, the four whose strips page; from 0539 12, room 11's in its own case)
	}
	// (From 0330 things carried a talk reads, kWorldCarriedValues: of a later
	// game, one to four things each of a place of it, once, none a value
	// kept; a place whose talk begins as the one played walks in, of an
	// arrival's talk. Monkey Island 2's ticket and Largo's four things; the
	// voodoo lady's talk by 62, 107, the four and 509, giving the doll.)
	{
		using namespace Scummverse::WorldCatalog;
		const int games = worldGameCount();
		const int rows = (int)(sizeof(kWorldCarriedValues) / sizeof(kWorldCarriedValues[0]));
		for (int k = 0; k < rows; ++k) {
			const WorldCarriedValue &w = kWorldCarriedValues[k];
			if (w.game == -1) { // (from 0564 a row held: no game's, nothing in it)
				for (int j = 0; j < kWorldCarriedMost; ++j) assert(!w.things[j] && !w.rooms[j]);
				for (int g = 0; g < games; ++g) assert(!worldCarriedValue(g, kWorldCarriedValue + k));
				continue;
			}
			assert(w.game >= 0 && w.game < games && !worldHome(w.game) && worldCarriedValue(w.game, kWorldCarriedValue + k) == &w && !worldKeptValue(w.game, kWorldCarriedValue + k) && w.things[0] > 0);
			for (int j = 0; j < kWorldCarriedMost; ++j) {
				assert((w.things[j] > 0) == (w.rooms[j] > 0) && (!j || w.things[j - 1] || !w.things[j]));
				for (int i = 0; i < j; ++i) assert(!w.things[j] || w.things[i] != w.things[j]);
			}
		}
		assert(!worldCarriedValue(0, kWorldCarriedValue) && !worldCarriedValue(1, kWorldCarriedValue + rows) && !worldCarriedValue(1, kWorldCarriedValue - 1));
		for (const WorldArrivalSpot &a : kWorldArrivalSpots) assert(a.game >= 0 && a.game < games && worldArrivalTalk(a.game, a.room) && worldArrivalSpot(a.game, a.room) == &a);
		const WorldCarriedValue *ticket = worldCarriedValue(1, kWorldCarriedValue + 0), *four = worldCarriedValue(1, kWorldCarriedValue + 1);
		assert(ticket && ticket->things[0] == 111 && ticket->rooms[0] == 13 && !ticket->things[1]);
		assert(four && four->things[0] == 112 && four->things[1] == 74 && four->things[2] == 179 && four->things[3] == 128 && four->rooms[3] == 14);
		const WorldTalk *voodoo = worldArrivalTalkRow(1, 21);
		assert(voodoo && voodoo->reads == 0x8000 + 62 && voodoo->also[0] == 0x8000 + 107 && voodoo->also[1] == kWorldCarriedValue + 1 && voodoo->also[2] == 0x8000 + 509 && voodoo->also[3] == 0x8000 + 535 && voodoo->also[4] == 0x8000 + 341 && voodoo->also[5] == 0x8000 + 259 && voodoo->gives == 117); // (from 0342 by 535 too)
		assert(worldArrivalSpot(1, 21) && worldArrivalSpot(1, 21)->x > 210 && !worldArrivalSpot(0, 21) && worldKeptValue(1, 0x8000 + 72) && worldExportVersion("monkey2") >= 42);
		assert(kMostMenus >= 16384 && kMostMenus < 32768 && kMostOpenings >= 128 && kMostAlso >= 6 && kWorldTalkAlso <= kMostAlso); // (from 0342 32 and 4; from 0347 4096, 128 and 6; from 0446 8192, a step's next 16 bits signed: The Curse's barber's talk by its rubber tree too; from 0458 16384: by him won over and the toss tried too)
		assert(worldCarriedRoom(1, 117) == 13 && worldCarriedRoom(1, 128) == 14 && !worldCarriedRoom(1, 118) && !worldCarriedRoom(0, 117)); // (from 0342)
	}
	std::puts("PASS: from 0330 things carried a talk reads and a talk begun as the one played walks in, in the catalog (Monkey Island 2's ticket, Largo's four things, the voodoo lady's talk)");
	// ---- From 0350 a later game's talk, its menus of verbs (Full Throttle's
	// Mo, room 17): as many menus as her talk has (788, each of its asked
	// questions its own menu: no own values set its choices aside, as its
	// scripts number and place them anew), up to four choices each of its
	// verbs 120 to 128, each said first by the one played, some back to
	// earlier menus, some its end; read as written, played to its end. One
	// menu more than a file holds refused. ----
	{
		using Scummverse::WorldCatalog::kWorldVerbTalk;
		static const int kMo = 788;
		Data dm;
		Talk mo;
		mo.room = 17; mo.object = 106; mo.kind = kWorldVerbTalk;
		Opening start;
		start.step.lines.push_back(said(kSpeakerPlayed, 0, -1, "Hello there."));
		start.step.lines.push_back(said(kSpeakerSomeone, 70, 7, "What is it?"));
		start.step.next = 0;
		mo.openings.push_back(start);
		std::vector<std::string> texts;
		for (int id = 120; id <= 128; ++id) texts.push_back("question " + std::to_string(id));
		for (int m = 0; m < kMo; ++m) {
			Menu menu;
			const int count = 3 + m % 2;
			for (int k = 0; k < count; ++k) {
				const int id = k + 1 == count ? 128 : 120 + (m + 2 * k) % 8;
				bool twice = false;
				for (const Choice &c : menu.choices) twice = twice || c.id == id;
				if (twice) continue;
				// (On to a later menu, back to an earlier one, or its end.)
				const int next = id == 128 ? kEnd : k == 0 && m + 1 < kMo ? m + 1 : (m * 7 + k) % kMo;
				Choice c = choice(id, texts[id - 120].c_str(), next);
				c.step.lines.push_back(said(kSpeakerSomeone, 70, 7, "An answer."));
				if (id == 122 && m == 0) c.step.leaves.push_back(std::make_pair(0x8000 + 44, 1));
				menu.choices.push_back(c);
			}
			mo.menus.push_back(menu);
		}
		dm.talks.push_back(mo);
		const std::vector<uint8_t> moBytes = write(dm);
		Data moBack;
		assert(parse(moBytes.data(), moBytes.size(), moBack, error) && same(dm, moBack) && !std::memcmp(moBytes.data(), "SVQ2", 4));
		const Talk &t = moBack.talks[0];
		assert(moBack.find(17, 106, kWorldVerbTalk, 0) == 0 && moBack.find(23, 156, kWorldVerbTalk, 0) < 0 && (int)t.menus.size() == kMo);
		// (Played: the first choice of each menu on to the next, to its last
		// menu; then its goodbye, the end.)
		Play p;
		assert(p.begin(t, 0, 0) && p.step()->lines.size() == 2 && p.menuIndex() == 0);
		assert(p.choose(1) && p.step()->lines[0].speaker == kSpeakerPlayed && p.step()->lines[0].text == "question 122" && p.step()->leaves.size() == 1 && p.step()->leaves[0].first == 0x8000 + 44);
		assert(p.begin(t, 0, 0));
		for (int m = 0; m + 1 < kMo; ++m) assert(p.menuIndex() == m && p.choose(0) && p.step()->lines[0].speaker == kSpeakerPlayed && p.step()->lines[0].text == t.menus[m].choices[0].text);
		assert(p.menuIndex() == kMo - 1);
		const size_t last = p.menu()->choices.size() - 1;
		assert(p.menu()->choices[last].id == 128 && p.choose((int)last) && !p.menu() && !p.choose(0));
		// (One menu more than a file holds: refused, as any count past its most.)
		Data more = dm;
		while ((int)more.talks[0].menus.size() <= kMostMenus) more.talks[0].menus.push_back(more.talks[0].menus[0]);
		const std::vector<uint8_t> moreBytes = write(more);
		Data refused;
		assert(!parse(moreBytes.data(), moreBytes.size(), refused, error) && refused.talks.empty());
		// (And each read on its own thread at once: the same.)
		std::vector<std::thread> readers;
		std::vector<int> fine(4, 0);
		for (int r = 0; r < 4; ++r) readers.emplace_back([&, r]() { Data mine; std::string why; fine[r] = parse(moBytes.data(), moBytes.size(), mine, why) && same(mine, dm); });
		for (std::thread &r : readers) r.join();
		for (int r = 0; r < 4; ++r) assert(fine[r]);
	}
	std::puts("PASS: from 0350 a later game's talk of verbs as many menus as Full Throttle's Mo's (788), read as written, played to its end, one menu past a file's most refused, read on four threads at once");
	// (From 0350 Full Throttle's in the catalog: its menus of verbs, 120 to
	// 128 into 255 (its global script 3 shows them, 12 takes a tap: Day of the
	// Tentacle's way, in a version 7 game); Mo's talk (room 17, 106: Talk, no
	// person's costume, no value read, nothing given); bit 44, the bike asked
	// about, kept; nothing of Todd's (room 23's 156, 163 and 164 answer no
	// Talk: no talk); its export from version 36.)
	{
		using namespace Scummverse::WorldCatalog;
		const WorldTalkChoices *ft = worldTalkChoices(7);
		assert(ft && ft->choice == 255 && ft->first == 120 && ft->last == 128 && !worldTalkIcons(7) && kWorldGames[7].version == 7 && sameId(kWorldGames[7].gameid, "ft"));
		int mo = 0, rows = 0, cab = 0, guard = 0;
		for (const WorldTalk &w : kWorldTalks) {
			if (w.game != 7) continue;
			++rows;
			mo += w.room == 17 && w.object == 106 && w.kind == kWorldVerbTalk && !w.costume && !w.reads && !w.gives && !w.also[0];
			cab += w.room == 28 && w.object == kWorldArrivalAnswer && w.kind == kWorldVerbWalk && w.reads == 392 && !w.gives; // (from 0355)
			guard += w.room == 54 && w.object == 292 && w.kind == kWorldVerbTalk && !w.costume && !w.reads && !w.gives && !w.also[0]; // (from 0527 room 54's guard, as Mo: no own values)
			assert(w.room != 23);
		}
		assert(rows >= 3 && mo == 1 && cab == 1 && guard == 1 && worldTalks(7) && !worldArrivalTalk(7, 17) && worldKeptValue(7, 0x8000 + 44) && !worldTalkOnce(7, 0x8000 + 44));
		assert(worldExportVersion("ft") >= 36 && worldTalks(8) == (worldExportVersion("dig") >= 59) && worldTalks(9) == (worldExportVersion("comi") >= 34)); // (from 0369 The Curse's small pirate's; from 0463 The Dig's topics)
	}
	std::puts("PASS: from 0350 Full Throttle's talks in the catalog (its menus of verbs into 255, Mo's talk, bit 44 kept, nothing of Todd's)");
	// ---- From 0355 a talk of a place's buttons (Full Throttle's crane cab,
	// kWorldTalkBoxesTable): begun by arriving, by the dog's car (two ways
	// of beginning, one graph: as its export files it, each way its own
	// opening onto the same menus), a choice of its buttons each a move,
	// some back to the menu they leave (a button that does nothing there),
	// one the way out (its step's place, the talk over there), a menu with
	// one of its buttons set aside (fewer choices than buttons, as the export
	// leaves one a car moved about would take). Read as written, played. ----
	{
		using namespace Scummverse::WorldCatalog;
		Data dm;
		Talk crane;
		crane.room = 28; crane.object = kWorldArrivalAnswer; crane.kind = kWorldVerbWalk; crane.reads = 392;
		for (int car : {11, 13}) {
			Opening o;
			o.value = car; o.step.next = car == 11 ? 0 : 2;
			crane.openings.push_back(o);
		}
		const char *labels[] = {"Up", "Down", "Lift"};
		for (int m = 0; m < 4; ++m) {
			Menu menu;
			for (int b = 1; b <= 3; ++b) {
				if (m == 1 && b == 3) continue; // (set aside there)
				Choice c;
				c.id = b; c.text = labels[b - 1];
				c.step.next = b == 1 ? (m % 2 ? m : m + 1) : b == 2 ? m - m % 2 : m; // (up a menu, back down one, or nothing)
				if (b == 3 && m == 2) c.step.leaves.push_back(std::make_pair(0x8000 + 101, 1));
				menu.choices.push_back(c);
			}
			Choice out;
			out.id = 192; out.text = "Out"; out.step.goesRoom = 91; out.step.goesX = 470; out.step.goesY = 71;
			menu.choices.push_back(out);
			crane.menus.push_back(menu);
		}
		dm.talks.push_back(crane);
		const std::vector<uint8_t> craneBytes = write(dm);
		Data craneBack;
		assert(parse(craneBytes.data(), craneBytes.size(), craneBack, error) && same(dm, craneBack));
		const Talk &t = craneBack.talks[0];
		Play p;
		assert(!p.begin(t, 0, 0) && !p.begin(t, 12, 0)); // (no dog in a car, or one the meat is not taken to: no way of beginning)
		assert(p.begin(t, 11, 0) && p.menuIndex() == 0 && p.menu()->choices.size() == 4);
		assert(p.choose(0) && p.menuIndex() == 1 && p.menu()->choices.size() == 3 && p.choose(0) && p.menuIndex() == 1); // (up, then nothing there)
		assert(p.choose(1) && p.menuIndex() == 0 && p.choose(2) && p.menuIndex() == 0 && p.step()->leaves.empty());
		assert(p.begin(t, 13, 0) && p.menuIndex() == 2 && p.choose(2) && p.step()->leaves.size() == 1 && p.step()->leaves[0].first == 0x8000 + 101);
		assert(p.choose(3) && p.step()->goesRoom == 91 && !p.menu());
		// (The catalog's: Full Throttle's cab, its seven buttons, its way out,
		// the dog's car a value kept at 11 and 13 (the cars the meat is taken
		// to on foot), its talk begun only with one, each label its own.)
		const WorldTalkBoxes *b = worldTalkBoxes(7, 28);
		assert(b && !worldTalkBoxes(7, 91) && !worldTalkBoxes(5, 28) && b->verbScript == 2009 && b->leave == 192 && b->leaveLabel && b->held == 409 && b->dogVar == 392);
		int buttons = 0;
		for (int k = 0; k < kWorldTalkBoxesMost && b->boxes[k]; ++k) {
			++buttons;
			assert(b->labels[k] && *b->labels[k] && b->boxes[k] != b->leave);
			for (int j = 0; j < k; ++j) assert(b->boxes[j] != b->boxes[k] && std::strcmp(b->labels[j], b->labels[k]));
		}
		assert(buttons == 7 && b->busyFirst <= b->busyLast && worldKeptValue(7, 392) && worldKeptValue(7, 0x8000 + 101) && worldKeptValue(7, 0x8000 + 277));
		const WorldTalkElsewhere *least = worldTalkElsewhere(7, 28, kWorldArrivalAnswer, kWorldVerbWalk);
		assert(least && least->least == 11 && worldArrivalTalk(7, 28) && worldArrivalTalkRow(7, 28)->reads == b->dogVar && worldExportVersion("ft") >= 37);
		// (From 0360 begun only through room 91's crane, kWorldTalkDoors.)
		assert(worldTalkDoor(7, 28) && worldTalkDoor(7, 28)->from == 91 && worldTalkDoor(7, 28)->door == 460 && !worldTalkDoor(7, 17) && worldExportVersion("ft") >= 38);
	}
	std::puts("PASS: from 0355 a talk of a place's buttons read as written and played (two ways of beginning, a button set aside, the way out), and Full Throttle's crane cab in the catalog");
	// ---- From 0468 a choice naming the money carried (Talks::kCountMark):
	// three ways of beginning by the money (none, some, enough), the middle
	// one's choice naming the count, put in by the bridge as the money then
	// (the opening's, then each step's taken since), and in the one played's
	// line saying it as the money was as its step began; written and read as is,
	// a mark at no count put in as 0; and the catalog's woman in the big hat
	// (Monkey Island 2's, room 46), her voyage's steps set aside. ----
	{
		using namespace Scummverse::WorldCatalog;
		Data dm;
		dm.money.var = 305; dm.money.room = 9; dm.money.object = 76; dm.money.manyBefore = "a purse of "; dm.money.manyAfter = " coins";
		Talk hat;
		hat.room = 46; hat.object = 480; hat.kind = 10; hat.costume = 78;
		for (int k = 0; k < 3; ++k) {
			Opening o;
			o.moneyFrom = k == 0 ? 0 : k == 1 ? 1 : 6000; o.moneyTo = k == 0 ? 0 : k == 1 ? 5999 : kNoMost;
			o.step.next = k;
			if (k == 1) o.step.money = 5; // (a tip found as it begins)
			hat.openings.push_back(o);
		}
		const std::string named = std::string("I have ") + kCountMark + " coins, no more.";
		for (int k = 0; k < 3; ++k) {
			Menu m;
			m.choices.push_back(k == 0 ? choice(121, "I have none.", kEnd) : k == 1 ? choice(122, named.c_str(), 1) : choice(123, "Here.", kEnd));
			if (k == 1) { Choice tip = choice(124, "A tip.", 1); tip.step.money = -10; m.choices.push_back(tip); }
			if (k == 2) m.choices.back().step.money = -6000;
			hat.menus.push_back(m);
		}
		dm.talks.push_back(hat);
		const std::vector<uint8_t> hatBytes = write(dm);
		Data hatBack;
		assert(parse(hatBytes.data(), hatBytes.size(), hatBack, error) && same(dm, hatBack) && hatBack.talks[0].menus[1].choices[0].text == named);
		char why[64], text[64];
		int id;
		assert(Bridge::load(1, hatBytes.data(), hatBytes.size(), why, sizeof(why)));
		assert(Bridge::begin(1, 0, 0, 0) && Bridge::choice(0, id, text, sizeof(text)) && id == 121 && !std::strcmp(text, "I have none."));
		assert(Bridge::begin(1, 0, 0, 1234) && Bridge::choice(0, id, text, sizeof(text)) && id == 122 && !std::strcmp(text, "I have 1239 coins, no more."));
		assert(Bridge::choose(1) && Bridge::choice(0, id, text, sizeof(text)) && !std::strcmp(text, "I have 1229 coins, no more."));
		assert(Bridge::choose(0) && Bridge::choice(0, id, text, sizeof(text)) && !std::strcmp(text, "I have 1229 coins, no more."));
		int speaker, costume, color;
		assert(Bridge::stepLines() == 1 && Bridge::stepLine(0, speaker, costume, color, text, sizeof(text)) && speaker == kSpeakerPlayed && !std::strcmp(text, "I have 1229 coins, no more."));
		assert(Bridge::choose(1) && Bridge::stepLine(0, speaker, costume, color, text, sizeof(text)) && !std::strcmp(text, "A tip.") && Bridge::choice(0, id, text, sizeof(text)) && !std::strcmp(text, "I have 1219 coins, no more."));
		assert(Bridge::choose(0) && Bridge::stepLine(0, speaker, costume, color, text, sizeof(text)) && !std::strcmp(text, "I have 1219 coins, no more.")); // (as the step began: none of its own)
		char cut[6];
		assert(Bridge::choice(0, id, cut, sizeof(cut)) && !std::strcmp(cut, "I hav")); // (cut to what it holds)
		assert(Bridge::begin(1, 0, 0, 5999) && Bridge::choice(0, id, text, sizeof(text)) && !std::strcmp(text, "I have 6004 coins, no more."));
		assert(Bridge::begin(1, 0, 0, 6000) && Bridge::choice(0, id, text, sizeof(text)) && id == 123 && Bridge::choose(0) && Bridge::stepMoney() == -6000 && !Bridge::menuUp());
		// (Begun with less than nothing (a damaged state's): 0 put in.)
		assert(Bridge::begin(1, 0, 0, -20) == false || (Bridge::choice(0, id, text, sizeof(text)) && !std::strstr(text, "-")));
		Bridge::clear();
		// (The catalog's: her talk by the values it reads, her leaflet given,
		// her questions asked once kept, her voyage's place set aside.)
		const WorldTalk *row = nullptr;
		for (const WorldTalk &t : kWorldTalks) if (t.game == 1 && t.room == 46 && t.object == 480) row = &t;
		assert(row && row->kind == kWorldVerbTalk && row->costume == 78 && row->reads == 0x8000 + 374 && row->gives == 481 && row->also[0] == 0x8000 + 375 && row->also[3] == kWorldClassValue + 55);
		for (int k = 0; k < kWorldTalkAlso && row->also[k]; ++k) assert(worldKeptValue(1, row->also[k]));
		assert(worldKeptValue(1, row->reads) && kWorldKeptClasses[55].game == 1 && kWorldKeptClasses[55].object == 481 && kWorldKeptClasses[55].cls == 6);
		for (int bit : {376, 380, 611}) assert(worldTalkOnce(1, 0x8000 + bit) && worldKeptValue(1, 0x8000 + bit));
		assert(worldTalkVoyage(1, 46, 480, 82) && !worldTalkVoyage(1, 46, 480, 81) && !worldTalkVoyage(1, 46, 481, 82) && !worldTalkVoyage(0, 46, 480, 82));
		assert(worldMoney(1) && worldMoney(1)->var == 305 && worldExportVersion("monkey2") >= 59);
		const WorldTalkMoneyCount *cuts = worldTalkMoneyCount(1, 46, 480, kWorldVerbTalk);
		assert(cuts && cuts->counts[0] == 6000 && !cuts->counts[1] && !worldTalkMoneyCount(1, 46, 480, kWorldVerbPickUp) && !worldTalkMoneyCount(1, 48, 540, kWorldVerbPickUp));
		for (const WorldTalkMoneyCount &m : kWorldTalkMoneyCounts) {
			bool talked = false;
			for (const WorldTalk &t : kWorldTalks) talked = talked || (t.game == m.game && t.room == m.room && t.object == m.object && t.kind == m.kind);
			assert(talked && worldMoney(m.game) && m.counts[0] > 0);
			for (int k = 1; k < kWorldTalkMoneyCuts; ++k) assert(!m.counts[k] || m.counts[k] > m.counts[k - 1]);
		}
	}
	// ---- From 0570 a step taking a share of the money (Talks::kShareAll,
	// kShareHalf), its lines naming what is offered by Talks::kCountMark and
	// kHalfMark: written "SVQ7" only so, read back the same; a file without
	// one written as before; a share of what is carried as the step begins
	// (half rounded down), and a mark at none 0; a share with an amount, or
	// one past half, refused; the catalog's road guards' bands. ----
	{
		using namespace Scummverse::WorldCatalog;
		Data dr;
		dr.money.var = 246; dr.money.room = 76; dr.money.object = 842; dr.money.manyAfter = " marks";
		Talk road;
		road.room = 187; road.object = 0x6C00 + 13; road.kind = 1; road.costume = 80;
		Opening o;
		o.moneyFrom = 0; o.moneyTo = kNoMost; o.step.next = 0;
		road.openings.push_back(o);
		Menu m;
		Choice all = choice(120, "All.", kEnd), half = choice(121, "Half.", kEnd), fifty = choice(122, "Fifty.", kEnd);
		all.step.share = kShareAll;
		half.step.share = kShareHalf;
		Line said;
		said.speaker = kSpeakerSomeone; said.costume = 80; said.color = 12; said.text = std::string("Only ") + kHalfMark + "? No.";
		half.step.lines.push_back(said);
		fifty.step.money = -50;
		m.choices.push_back(all); m.choices.push_back(half); m.choices.push_back(fifty);
		road.menus.push_back(m);
		dr.talks.push_back(road);
		const std::vector<uint8_t> roadBytes = write(dr);
		Data roadBack;
		assert(roadBytes.size() > 4 && roadBytes[3] == '0' + kSharesVersion && !std::memcmp(roadBytes.data(), "SVQ", 3) && parse(roadBytes.data(), roadBytes.size(), roadBack, error) && same(dr, roadBack));
		assert(roadBack.talks[0].menus[0].choices[0].step.share == kShareAll && roadBack.talks[0].menus[0].choices[1].step.share == kShareHalf && !roadBack.talks[0].menus[0].choices[2].step.share);
		assert(roadBack.talks[0].menus[0].choices[0].step.paid(301) == -301 && roadBack.talks[0].menus[0].choices[1].step.paid(301) == -150 && roadBack.talks[0].menus[0].choices[2].step.paid(301) == -50);
		// (Without a share: as before, "SVQ2"; its steps read as their amounts.)
		Data plain = dr;
		plain.talks[0].menus[0].choices[0].step.share = kShareNone; plain.talks[0].menus[0].choices[0].step.money = -7;
		plain.talks[0].menus[0].choices[1].step.share = kShareNone;
		const std::vector<uint8_t> plainBytes = write(plain);
		Data plainBack;
		assert(!std::memcmp(plainBytes.data(), "SVQ2", 4) && parse(plainBytes.data(), plainBytes.size(), plainBack, error) && same(plain, plainBack) && plainBack.talks[0].menus[0].choices[0].step.paid(301) == -7);
		// (A share with an amount too, or a share past half: refused.)
		std::vector<uint8_t> bad = roadBytes;
		size_t shareAt = 0;
		for (size_t n = 4; n + 5 < bad.size(); ++n) if (bad[n] == 'A' && bad[n + 1] == 'l' && bad[n + 2] == 'l' && bad[n + 3] == '.') shareAt = n + 4 + 1 + 4; // (its line's text, the choice's own said, then u8 leaves, s32 money)
		assert(shareAt && bad[shareAt] == kShareAll);
		Data badBack;
		bad[shareAt] = 3;
		assert(!parse(bad.data(), bad.size(), badBack, error));
		bad[shareAt] = kShareAll; bad[shareAt - 4] = 1;
		assert(!parse(bad.data(), bad.size(), badBack, error));
		// (Played by the bridge: what is carried as each step begins.)
		char why[64], text[64];
		int id, speaker, costume, color;
		assert(Bridge::load(3, roadBytes.data(), roadBytes.size(), why, sizeof(why)));
		assert(Bridge::begin(3, 0, 0, 301) && Bridge::choose(0) && Bridge::stepMoney() == -301 && !Bridge::menuUp());
		assert(Bridge::begin(3, 0, 0, 301) && Bridge::choose(1) && Bridge::stepMoney() == -150 && Bridge::stepLines() == 2 && Bridge::stepLine(1, speaker, costume, color, text, sizeof(text)) && !std::strcmp(text, "Only 150? No."));
		assert(Bridge::begin(3, 0, 0, 1) && Bridge::choose(1) && Bridge::stepMoney() == 0 && Bridge::stepLine(1, speaker, costume, color, text, sizeof(text)) && !std::strcmp(text, "Only 0? No."));
		assert(Bridge::begin(3, 0, 0, 301) && Bridge::choose(2) && Bridge::stepMoney() == -50);
		assert(Bridge::begin(3, 0, 0, 0) && Bridge::choice(0, id, text, sizeof(text)) && id == 120);
		Bridge::clear();
		// (The catalog's: the ticket taker's 225, the road guards' bands from
		// 50, by shares; the marks a money, never kept.)
		const WorldTalkMoneyCount *taker = worldTalkMoneyCount(3, 39, kWorldScriptTalk + 11, kWorldVerbWalk);
		assert(taker && taker->counts[0] == 225 && !taker->counts[1] && taker->shares == 1);
		int roads = 0;
		for (const WorldTalkMoneyCount &c : kWorldTalkMoneyCounts) {
			if (c.game != 3 || c.room < 185 || c.room > 192) continue;
			++roads;
			const bool high = c.room == 186 || c.room == 191;
			assert(c.shares == 1 && c.counts[0] == 50 && c.object == kWorldScriptTalk + (c.room == 185 ? 9 : c.room - 174) && (high ? c.counts[1] == 150 && c.counts[2] == 300 : c.counts[1] == 100 && !c.counts[2]));
		}
		assert(roads == 8 && worldMoney(3) && worldMoney(3)->var == 246 && worldMoney(3)->object == 842 && !worldKeptValue(3, 246) && worldExportVersion("indy3") >= 60);
	}
	std::puts("PASS: from 0570 a step taking all or half of the money carried, its lines naming what is offered (written \"SVQ7\" only so, read back the same, refused damaged, played by the bridge) and the catalog's Last Crusade marks' counts (the ticket taker's 225, the road guards' bribes by shares)");
	std::puts("PASS: from 0468 a choice naming the money carried (three ways of beginning by it, the count put in by the bridge as the talk goes on, written and read as is) and the catalog's woman in the big hat (her values, her questions asked once, her money's counts, her voyage set aside)");
	// ---- From 0602 a talk cut at its depth (kWorldTalkDepths; the export
	// files a choice whose step comes to a menu past it as the talk's end):
	// an ordinary file, its version as the same talk's without the values its
	// cut steps leave, read as written; played, a cut step the talk's end, its
	// value left; set aside by it as any step leaving it. Made-up texts. ----
	{
		using namespace Scummverse::WorldCatalog;
		const int bit27 = 0x8000 + 27, bit285 = 0x8000 + 285;
		Talk lady;
		lady.room = 30; lady.object = 711; lady.kind = 7; lady.reads = bit27;
		Opening first, later;
		first.value = 0; first.step.next = kEnd;
		later.value = 1; later.step.next = 0;
		lady.openings.push_back(first); lady.openings.push_back(later);
		Menu m0, m1, m2;
		m0.choices.push_back(choice(500, "One.", kEnd)); m0.choices.push_back(choice(501, "Two.", 1));
		m0.choices.push_back(choice(502, "Three.", kEnd)); m0.choices.push_back(choice(503, "Four.", 2));
		m1.choices.push_back(choice(500, "Five.", kEnd)); m1.choices.push_back(choice(503, "Six.", kEnd));
		m2.choices.push_back(choice(500, "Seven.", kEnd)); m2.choices.push_back(choice(501, "Eight.", kEnd));
		lady.menus.push_back(m0); lady.menus.push_back(m1); lady.menus.push_back(m2);
		Data bare;
		bare.talks.push_back(lady);
		Data cut = bare;
		Talk &lt = cut.talks[0];
		lt.menus[0].choices[0].step.leaves.push_back(std::make_pair(bit285, 1));
		lt.menus[0].choices[2].step.leaves.push_back(std::make_pair(bit285, 1));
		lt.menus[2].choices[1].step.leaves.push_back(std::make_pair(bit285, 1));
		const std::vector<uint8_t> cutBytes = write(cut), bareBytes = write(bare);
		Data cutBack;
		assert(cutBytes.size() > 4 && bareBytes.size() > 4 && cutBytes[3] == bareBytes[3] && cutBytes[3] == '2' && cutBytes[3] <= '6');
		assert(parse(cutBytes.data(), cutBytes.size(), cutBack, error) && same(cut, cutBack) && cutBack.talks.size() == 1 && cutBack.talks[0].menus.size() == 3);
		const Talk &lb = cutBack.talks[0];
		Play lp;
		assert(lp.begin(lb, 1, 0) && lp.menu() && lp.menuIndex() == 0 && lp.menu()->choices.size() == 4);
		assert(lp.choose(0) && lp.step() && lp.step()->leaves.size() == 1 && lp.step()->leaves[0].first == bit285 && lp.step()->leaves[0].second == 1 && lp.menu() == nullptr && !lp.choose(0));
		assert(lp.begin(lb, 1, 0) && lp.choose(1) && lp.step()->leaves.empty() && lp.menuIndex() == 1 && lp.choose(1) && lp.step()->leaves.empty() && lp.menu() == nullptr); // (501 to 289's menu, its 503 cut: nothing left)
		assert(lp.begin(lb, 1, 0) && lp.choose(2) && lp.step()->leaves.size() == 1 && lp.menu() == nullptr);
		assert(lp.begin(lb, 1, 0) && lp.choose(3) && lp.menuIndex() == 2 && lp.choose(1) && lp.step()->leaves.size() == 1 && lp.menu() == nullptr);
		assert(lp.begin(lb, 0, 0) && lp.menu() == nullptr && lp.step()->leaves.empty());
		const std::vector<int> unset, set285(1, bit285);
		assert(setAside(lb, 0, 0, set285) && setAside(lb, 0, 2, set285) && !setAside(lb, 0, 1, set285) && !setAside(lb, 0, 0, unset) && !setAside(lb, 0, 2, unset));
		assert(!setAside(lb, 0, 3, set285) && setAside(lb, 2, 1, set285) && !setAside(lb, 2, 0, set285));
		// (The catalog's: her row by 27, one depth row by 27 at 1.)
		const WorldTalkDepth *depthRow = worldTalkDepth(9, 30, 711, kWorldVerbHand, 1);
		assert(depthRow && depthRow->depth == 2 && depthRow->must == bit285 && !worldTalkDepth(9, 30, 711, kWorldVerbHand, 0) && worldKeptValue(9, bit27) && worldKeptValue(9, bit285));
	}
	std::puts("PASS: from 0602 a talk cut at its depth (its cut steps the talk's end, the value they leave left and set aside by, its file's version as without them, read as written)");
	std::puts("PASS: the catalog's talks, money, doors' and entries' values (Monkey Island 2's sale of the saw, its bucket, its antique dealer, from 0304 its bartender by three values, its pieces of eight, its peg leg sawn and its way out; from 0318 Sam & Max's menus of icons, its nine talks; from 0320 Mad Marty's talk, its own values, the laundry's entry turning Largo under the mud into his laundry left)");
	return 0;
}
