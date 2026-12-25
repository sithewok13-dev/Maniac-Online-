// Sandbox verb panel (common/scummverse_panel.cpp) with synthetic panels and
// scenes (no game data): the file read whole or not at all, where it goes
// under the scene and what a tap is on, drawing (a verb lit, the sentence
// line, things carried as names or pictures, arrows when there is more),
// the game's lettering (widths, wrapping, speech at the scene's scale),
// the plain rules for each verb, things carried from a scene, what a
// thing's own script answers (the things files, SVO1 to SVOD), from 0290
// one with no picture of its own carried by its name, from 0292 an answer
// of two going elsewhere read by its second, controls
// over the scene (Sam & Max's box, button and pointer), Full Throttle's
// coin and box, and Loom's distaff; from 0298 a talk's or a fight's
// choices over the panel.
// c++ -std=c++11 -Wall -Wextra -Werror -Wshadow -fsanitize=address,undefined -Iengine
//   tools/test_panel.cpp engine/common/scummverse_panel.cpp engine/common/scummverse_world.cpp
#include "common/scummverse_panel.h"
#include "common/scummverse_panel_engine.h"
#include "common/scummverse_world.h"
#include "common/scummverse_world_catalog.h"
#include "common/scummverse_talks_engine.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <vector>
using namespace Scummverse;
using namespace Scummverse::Panel;

// (The panel's verb kinds are the catalog's, passed through the bridge.)
static_assert((int)kWalk == (int)WorldCatalog::kWorldVerbWalk && (int)kWhatIs == (int)WorldCatalog::kWorldVerbWhatIs &&
	(int)kTakeOff == (int)WorldCatalog::kWorldVerbTakeOff && (int)kAct == (int)WorldCatalog::kWorldVerbAct &&
	(int)kHand == (int)WorldCatalog::kWorldVerbHand && (int)kNote == (int)WorldCatalog::kWorldVerbNote, "verb kinds");
// (From 0271 Loom's drafts' answer kinds: past every verb's, each in a byte.)
static_assert(WorldCatalog::kWorldVerbDraft > (int)kNote && WorldCatalog::kWorldVerbDraft + 31 < 256, "draft kinds");

static void put16(std::vector<uint8_t> &v, int x) { v.push_back((uint8_t)(x & 255)); v.push_back((uint8_t)((x >> 8) & 255)); }
static void put(std::vector<uint8_t> &v, std::initializer_list<int> bytes) { for (int b : bytes) v.push_back((uint8_t)b); }

// A test panel 64x16 (palette c = (c, 2c, 255-c)): two verbs (Open at 2,2
// 12x5 lit in 200; a walk verb only named), the sentence centred at 32,0 in
// colour 9, slots 4 of 8x4 at x 40..56 in two rows (names in colour 7, or
// pictures), arrows (up 34,6 4x4, down 34,11 4x4), talk colour 11; two fonts
// of 5 rows: 'A' 3 wide (advance 4: ink, one pixel colour 50), 'B' 2 wide.
// (plainArrows: the arrows' rectangles one colour, 4, as the games' panels
// are exported with nothing carried.)
// (From 0442 `switchVerb`: a third, "New kid" 34 at 20,9 6x3, not drawn in
// the picture, lit in 200 where its letters are, every other pixel of it, as
// a verb its game turns on only where it offers it.)
struct Spec { int slotKind = 1; bool trailing = false; int verbX = 2; int slotW = 8, slotH = 4; bool twiceA = false; bool emptySlot = false; bool plainArrows = false; bool switchVerb = false; };
static std::vector<uint8_t> panelBytes(const Spec &s = Spec()) {
	const int W = 64, rows = 16;
	std::vector<uint8_t> d = {'S', 'V', 'I', '1'};
	for (int f : {W, 200, 184, rows}) put16(d, f);
	for (int c = 0; c < 256; ++c) put(d, {c, (2 * c) & 255, 255 - c});
	for (int i = 0; i < W * rows; ++i) {
		const int x = i % W, y = i / W;
		d.push_back((uint8_t)(s.plainArrows && x >= 34 && x < 38 && ((y >= 6 && y < 10) || (y >= 11 && y < 15)) ? 4 : i % 5 + 1));
	}
	d.push_back(s.switchVerb ? 3 : 2);
	put(d, {kOpen}); put16(d, 1); for (int f : {s.verbX, 2, 12, 5}) put16(d, f);
	d.push_back(4); d.insert(d.end(), {'O', 'p', 'e', 'n'});
	for (int i = 0; i < 12 * 5; ++i) d.push_back(200);
	put(d, {kWalk}); put16(d, 10); for (int f : {0, 0, 0, 0}) put16(d, f);
	d.push_back(7); d.insert(d.end(), {'W', 'a', 'l', 'k', ' ', 't', 'o'});
	if (s.switchVerb) {
		put(d, {kNewKid}); put16(d, 34); for (int f : {20, 9, 6, 3}) put16(d, f);
		d.push_back(5); d.insert(d.end(), {'H', 'e', 'n', 'r', 'y'});
		for (int i = 0; i < 6 * 3; ++i) d.push_back(i % 2 ? 200 : (uint8_t)(((9 + i / 6) * W + 20 + i % 6) % 5 + 1));
	}
	put16(d, 32); put16(d, 0); put(d, {1, 9});
	put(d, {s.slotKind, 7, 13, 4});
	for (int k = 0; k < 4; ++k) {
		const bool none = s.emptySlot && k == 0;
		for (int f : {none ? 0 : 40 + (k % 2) * 8, none ? 0 : 6 + (k / 2) * 5, none ? 0 : s.slotW, none ? 0 : s.slotH}) put16(d, f);
	}
	for (int f : {34, 6, 4, 4, 34, 11, 4, 4}) put16(d, f);
	d.push_back(11);
	for (int font = 0; font < 2; ++font) {
		put(d, {5, 77, 255, s.twiceA ? 3 : 2});
		auto glyph = [&](int code, int adv, int w) {
			put(d, {code, adv, 0, 0, w, 5});
			for (int i = 0; i < w * 5; ++i) d.push_back((uint8_t)(i == 0 ? 50 : i % 2 ? 77 : 255));
		};
		glyph('A', 4, 3); glyph('B', 3, 2);
		if (s.twiceA) glyph('A', 4, 3);
	}
	if (s.trailing) d.push_back(0);
	return d;
}
static uint32_t rgb(int c) { return 0xFF000000u | (uint32_t)c << 16 | (uint32_t)((2 * c) & 255) << 8 | (uint32_t)(255 - c); }

// An "SVW5" scene 32x16 with one object 50 at 4,4 8x6: pictures 0 (index 3
// everywhere) and 1 (a 2x2 block of 9 in the middle, else 3), shown `shown`.
static std::vector<uint8_t> sceneBytes(int shown, bool pictures = true) {
	const int w = 32, h = 16;
	std::vector<uint8_t> d = {'S', 'V', 'W', '5'};
	put16(d, 7); put16(d, w); put16(d, h); d.push_back(0); d.push_back(0);
	for (int c = 0; c < 256; ++c) put(d, {c, 255 - c, c / 2});
	for (int i = 0; i < w * h; ++i) d.push_back(3);
	put16(d, 1);
	for (int f : {50, 4, 4, 8, 6, 8, 12, 1}) put16(d, f);
	d.push_back(0); // no cycles (and, without boxes, no box connections)
	d.push_back(3); d.insert(d.end(), {'m', 'u', 'g'});
	if (!pictures) { d.push_back(0); return d; }
	d.push_back(2); d.push_back((uint8_t)shown);
	for (int f : {4, 4, 8, 6}) put16(d, f);
	for (int i = 0; i < 48; ++i) d.push_back(3);
	for (int y = 0; y < 6; ++y) for (int x = 0; x < 8; ++x) d.push_back((uint8_t)(x >= 3 && x < 5 && y >= 2 && y < 4 ? 9 : 3));
	return d;
}

// Controls over the scene ("SVI2", Sam & Max's way): a box 32x20 from row
// 0 of a 32x20 screen, drawn (mask 1) at x 4..27, y 2..17; a walk verb only
// named, look and use icons at 6,3 and 14,3 (6x4, lit 200 and 201), two
// cells 6x4 at 6,10 and 14,10, the icon that shuts it at 22,3 4x4; each
// verb's pointer 3x2 (hot spot 1,1, its top left left clear, colour 60 +
// verb); the button 4x4 at 0,16 in colour 90.
struct OverSpec { int pointerVerb = 2; bool twice = false; int buttonY = 16; int closeX = 22; bool trailing = false; int maskValue = 1; bool shaded = false; };
static std::vector<uint8_t> overBytes(const OverSpec &o = OverSpec()) {
	const int W = 32, rows = 20;
	std::vector<uint8_t> d = {'S', 'V', 'I', '2'};
	for (int f : {W, 20, 0, rows}) put16(d, f);
	for (int c = 0; c < 256; ++c) put(d, {c, (2 * c) & 255, 255 - c});
	for (int i = 0; i < W * rows; ++i) d.push_back((uint8_t)(i % 5 + 1));
	// (Shaded: its bottom rows, 14..17, darken the scene, The Dig's way.)
	for (int y = 0; y < rows; ++y) for (int x = 0; x < W; ++x)
		d.push_back((uint8_t)(x >= 4 && x < 28 && y >= 2 && y < 18 ? (o.shaded && y >= 14 ? 2 : (x == 4 && y == 2 ? o.maskValue : 1)) : 0));
	d.push_back(3);
	put(d, {kWalk}); put16(d, 7); for (int f : {0, 0, 0, 0}) put16(d, f); d.push_back(0);
	put(d, {kLook}); put16(d, 4); for (int f : {6, 3, 6, 4}) put16(d, f); d.push_back(0);
	for (int i = 0; i < 24; ++i) d.push_back(200);
	put(d, {kUse}); put16(d, 5); for (int f : {14, 3, 6, 4}) put16(d, f); d.push_back(0);
	for (int i = 0; i < 24; ++i) d.push_back(201);
	put16(d, 0); put16(d, 0); put(d, {0, 0});
	put(d, {2, 0, 0, 2});
	for (int f : {6, 10, 6, 4, 14, 10, 6, 4}) put16(d, f);
	for (int f = 0; f < 8; ++f) put16(d, 0);
	d.push_back(11);
	for (int font = 0; font < 2; ++font) {
		put(d, {5, 77, 255, 1});
		put(d, {'A', 4, 0, 0, 3, 5});
		for (int i = 0; i < 15; ++i) d.push_back(77);
	}
	d.push_back(o.twice ? 4 : 3);
	for (int k = 0; k < (o.twice ? 4 : 3); ++k) {
		d.push_back((uint8_t)(k == 2 ? o.pointerVerb : k % 3));
		put16(d, 1); put16(d, 1); put16(d, 3); put16(d, 2);
		for (int i = 0; i < 6; ++i) d.push_back((uint8_t)(60 + k));
		for (int i = 0; i < 6; ++i) d.push_back(i ? 1 : 0);
	}
	put16(d, 0); put16(d, o.buttonY); put16(d, 4); put16(d, 4);
	for (int i = 0; i < 16; ++i) d.push_back(90);
	for (int i = 0; i < 16; ++i) d.push_back(1);
	for (int f : {o.closeX, 3, 4, 4}) put16(d, f);
	d.push_back(128); // (a shaded pixel keeps half its brightness)
	if (o.trailing) d.push_back(0);
	return d;
}

// A coin game's controls ("SVI3", 32x20 as overBytes): the box at 4..27 x
// 2..17 with no button (a right click opens it), two cells in one row at
// 8,10 and 14,10 (6x4), its arrows (up 5,4 3x2 in 150; down 20,4 in 151);
// one pointer (3x2 in 60, hot spot 1,1); a coin 12x10 (anchor 6,5; pixels
// 100..102, a hole at 4..7 x 6..8 and its corner clear), two verbs on it:
// look at 2,1 6x4 lit in 200 (its first pixel clear), the hand at 1,0
// 10x8 lit in 201 (around look); the name centred at 6,7 in colour 33.
// (As The Curse's: the name on a line of its own, centred at 16,18; a box
// with no arrows.)
struct CoinSpec { bool trailing = false; int lookX = 2, handWidth = 10, handHeight = 8, coinWidth = 12, lookKind = kLook; bool line = false, arrows = true; };
static std::vector<uint8_t> coinBytes(const CoinSpec &o = CoinSpec()) {
	const int W = 32, rows = 20;
	std::vector<uint8_t> d = {'S', 'V', 'I', '3'};
	for (int f : {W, 20, 0, rows}) put16(d, f);
	for (int c = 0; c < 256; ++c) put(d, {c, (2 * c) & 255, 255 - c});
	for (int i = 0; i < W * rows; ++i) d.push_back((uint8_t)(i % 5 + 1));
	for (int y = 0; y < rows; ++y) for (int x = 0; x < W; ++x) d.push_back((uint8_t)(x >= 4 && x < 28 && y >= 2 && y < 18));
	d.push_back(2);
	put(d, {o.lookKind}); put16(d, 8); for (int f : {o.lookX, 1, 6, 4}) put16(d, f); d.push_back(0);
	for (int i = 0; i < 24; ++i) d.push_back(200);
	put(d, {kHand}); put16(d, 9); for (int f : {1, 0, o.handWidth, o.handHeight}) put16(d, f); d.push_back(0);
	for (int i = 0; i < o.handWidth * o.handHeight; ++i) d.push_back(201);
	put16(d, o.line ? 16 : 0); put16(d, o.line ? 18 : 0); put(d, {o.line ? 1 : 0, o.line ? 33 : 0});
	put(d, {2, 0, 0, 2});
	for (int f : {8, 10, 6, 4, 14, 10, 6, 4}) put16(d, f);
	for (int f : {5, 4, 3, 2, 20, 4, 3, 2}) put16(d, o.arrows ? f : 0);
	d.push_back(11);
	for (int font = 0; font < 2; ++font) {
		put(d, {5, 77, 255, 1});
		put(d, {'A', 4, 0, 0, 3, 5});
		for (int i = 0; i < 15; ++i) d.push_back(77);
	}
	d.push_back(1);
	d.push_back(0); put16(d, 1); put16(d, 1); put16(d, 3); put16(d, 2);
	for (int i = 0; i < 6; ++i) d.push_back(60);
	for (int i = 0; i < 6; ++i) d.push_back(1);
	for (int f : {0, 0, 0, 0}) put16(d, f); // (no button)
	for (int f : {0, 0, 0, 0}) put16(d, f);
	d.push_back(255);
	put16(d, 6); put16(d, 5); put16(d, o.coinWidth); put16(d, 10);
	for (int i = 0; i < o.coinWidth * 10; ++i) d.push_back((uint8_t)(100 + i % 3));
	for (int y = 0; y < 10; ++y) for (int x = 0; x < o.coinWidth; ++x) d.push_back((uint8_t)!((x >= 4 && x < 8 && y >= 6 && y < 9) || (!x && !y)));
	put16(d, 6); put16(d, 7); d.push_back(33);
	for (int i = 0; i < 24; ++i) d.push_back(i ? 1 : 0);
	for (int i = 0; i < o.handWidth * o.handHeight; ++i) d.push_back(1);
	for (int k = 0; k < 2 && o.arrows; ++k) { for (int i = 0; i < 6; ++i) d.push_back((uint8_t)(150 + k)); for (int i = 0; i < 6; ++i) d.push_back(1); }
	if (o.trailing) d.push_back(0);
	return d;
}

// Loom's distaff ("SVI4", 64x16 under the scene from row 184, as
// panelBytes): three notes, c (id 0) at 2,2, e (2) at 10,2 and g (4) at
// 18,2, 6x4 each, lit in 200, 201, 202; no slots; the thing chosen shown at
// 40,4 16x8; three drafts: Opening g c g e, Sleep c e e c (the same both
// ways), Calm c c c e.
struct DistaffSpec { bool trailing = false; int noteId = 0, noteKind = kNote, iconX = 40, draftBits = 0; bool asPanel = false; };
static std::vector<uint8_t> distaffBytes(const DistaffSpec &o = DistaffSpec()) {
	const int W = 64, rows = 16;
	std::vector<uint8_t> d = {'S', 'V', 'I', (uint8_t)(o.asPanel ? '1' : '4')};
	for (int f : {W, 200, 184, rows}) put16(d, f);
	for (int c = 0; c < 256; ++c) put(d, {c, (2 * c) & 255, 255 - c});
	for (int i = 0; i < W * rows; ++i) d.push_back((uint8_t)(i % 5 + 1));
	d.push_back(3);
	const int ids[3] = {o.noteId, 2, 4};
	for (int k = 0; k < 3; ++k) {
		put(d, {o.noteKind}); put16(d, ids[k]); for (int f : {2 + 8 * k, 2, 6, 4}) put16(d, f);
		d.push_back(1); d.push_back((uint8_t)"ceg"[k]);
		for (int i = 0; i < 24; ++i) d.push_back((uint8_t)(200 + k));
	}
	put16(d, 0); put16(d, 0); put(d, {0, 9});
	put(d, {2, 0, 0, 0});
	for (int f = 0; f < 8; ++f) put16(d, 0);
	d.push_back(11);
	for (int font = 0; font < 2; ++font) {
		put(d, {5, 77, 255, 1});
		put(d, {'A', 4, 0, 0, 3, 5});
		for (int i = 0; i < 15; ++i) d.push_back(77);
	}
	if (!o.asPanel) {
		for (int f : {o.iconX, 4, 16, 8}) put16(d, f);
		d.push_back(3);
		const char *names[3] = {"Opening", "Sleep", "Calm"};
		const int notes[3][4] = {{4, 0, 4, 2}, {0, 2, 2, 0}, {0, 0, 0, 2}};
		for (int i = 0; i < 3; ++i) {
			d.push_back((uint8_t)std::strlen(names[i])); for (const char *c = names[i]; *c; ++c) d.push_back((uint8_t)*c);
			put16(d, notes[i][0] | notes[i][1] << 3 | notes[i][2] << 6 | notes[i][3] << 9 | (i ? 0 : o.draftBits));
		}
	}
	if (o.trailing) d.push_back(0);
	return d;
}

int main() {
	std::string error;
	// The file whole or not at all.
	{
		const std::vector<uint8_t> data = panelBytes();
		Source s;
		assert(parse(data.data(), data.size(), s, error));
		assert(s.screenWidth == 64 && s.screenHeight == 200 && s.top == 184 && s.rows == 16 && s.pixels.size() == 64 * 16);
		assert(s.verbs.size() == 2 && s.verbs[0].kind == kOpen && s.verbs[0].name == "Open" && s.verbs[0].rect.width == 12 && s.verbs[0].lit.size() == 60);
		assert(s.verbs[1].kind == kWalk && s.verbs[1].rect.width == 0 && s.verbs[1].name == "Walk to");
		assert(s.sentenceX == 32 && s.sentenceCentred && s.sentenceColor == 9 && s.slotKind == 1 && s.slotColor == 7 && s.slots.size() == 4);
		assert(s.up.x == 34 && s.down.y == 11 && s.talkColor == 11);
		assert(s.fonts[0].has['A'] && s.fonts[0].glyphs['A'].advance == 4 && s.fonts[1].has['B'] && !s.fonts[1].has['C']);
		for (size_t cut = 1; cut < data.size(); cut += 37) assert(!parse(data.data(), data.size() - cut, s, error));
		Spec trailing; trailing.trailing = true;
		Spec outside; outside.verbX = 60;
		Spec wide; wide.slotW = 30;
		Spec kind; kind.slotKind = 3;
		Spec twice; twice.twiceA = true;
		Spec flat; flat.slotH = 0; // (a slot with width but no height)
		for (const Spec &bad : {trailing, outside, wide, kind, twice, flat}) {
			const std::vector<uint8_t> b = panelBytes(bad);
			assert(!parse(b.data(), b.size(), s, error));
		}
		std::vector<uint8_t> tag = data; tag[3] = '2';
		assert(!parse(tag.data(), tag.size(), s, error) && !parse(nullptr, 0, s, error));
	}
	std::puts("PASS: the panel file (read whole; cut short, left over, outside, bad kinds and doubled letters refused)");

	// Under the scene: its rows at the scene's scale, its columns centred;
	// what a tap is on.
	{
		const std::vector<uint8_t> data = panelBytes();
		Panel::Panel p;
		assert(p.load(data.data(), data.size(), error));
		assert(p.rowsAt(3.0) == 48);
		p.layout(400, 1000, 100, 3.0, 2.5); // 64 columns 160 wide, from 120
		assert(p.top() == 100 && p.screenRows() == 48);
		assert(p.hit(10, 99).panel == false && p.hit(10, 148).panel == false && p.hit(10, 100).panel && p.hit(10, 100).verb < 0);
		// Open at 2..14 x 2..7: screen 125..155, 106..121; a few pixels off
		// (6 panel pixels: 15 across, 18 down) still for it, farther not.
		assert(p.hit(140, 112).verb == 0 && p.hit(124, 112).verb == 0 && p.hit(156 + 12, 112).verb == 0);
		assert(p.hit(140, 100 + 12 * 3).verb == 0 && p.hit(140, 100 + 13 * 3).verb < 0 && p.hit(120 + 22 * 2.5, 112).verb < 0);
		// Arrows; slots only where something is carried.
		assert(p.hit(120 + 35 * 2.5, 100 + 7 * 3).arrow == -1 && p.hit(120 + 35 * 2.5, 100 + 12 * 3).arrow == 1);
		assert(p.hit(120 + 42 * 2.5, 100 + 7 * 3).item == -1);
		std::vector<Item> items(3);
		items[0].name = "AB"; items[1].name = "B"; items[2].name = "BA";
		p.setItems(items);
		assert(p.hit(120 + 42 * 2.5, 100 + 7 * 3).item == 0 && p.hit(120 + 50 * 2.5, 100 + 7 * 3).item == 1);
		assert(p.hit(120 + 42 * 2.5, 100 + 12 * 3).item == 2 && p.hit(120 + 50 * 2.5, 100 + 12 * 3).item == -1);
		// Where a verb is on screen holds the taps for it.
		const Rect r = p.onScreen(p.source().verbs[0].rect);
		assert(p.hit(r.x, r.y).verb == 0 && p.hit(r.x + r.width - 1, r.y + r.height - 1).verb == 0);
		assert(p.walkVerb() == 1 && p.verbName(-1) == "Walk to" && p.verbName(0) == "Open" && p.kindOf(-1) == kWalk);
	}
	std::puts("PASS: under the scene at its scale, columns centred; taps on verbs (and near them), arrows, things carried");

	// Where each verb is on screen is exactly where taps are for it, at any
	// scale (its corners are for it, not a neighbour); rows kept on screen.
	{
		const std::vector<uint8_t> data = panelBytes();
		Panel::Panel p;
		assert(p.load(data.data(), data.size(), error));
		for (double rs = 1.0; rs < 6.0; rs += 0.0137)
			for (double cs : {rs / 1.2, rs, rs * 0.9}) {
				p.layout(1000, 2000, 37, rs, cs);
				const Rect r = p.onScreen(p.source().verbs[0].rect);
				assert(r.width > 0 && r.height > 0);
				for (int x : {r.x, r.x + r.width - 1}) for (int y : {r.y, r.y + r.height - 1}) assert(p.hit(x, y).verb == 0);
				const Rect slot = p.onScreen(p.source().slots[3]);
				std::vector<Item> four(4);
				p.setItems(four);
				for (int x : {slot.x, slot.x + slot.width - 1}) for (int y : {slot.y, slot.y + slot.height - 1}) assert(p.hit(x, y).item == 3);
			}
		p.layout(400, 120, 100, 3.0, 2.5);
		assert(p.screenRows() == 20); // (48 rows, 20 left on screen)
	}
	std::puts("PASS: where verbs and slots are on screen holds exactly their taps at any scale; rows kept on screen");

	// Drawing: the panel as the game drew it; a verb lit; the sentence line
	// centred; names in their slots (cut at the slot), pictures fitted.
	{
		const std::vector<uint8_t> data = panelBytes();
		Panel::Panel p;
		assert(p.load(data.data(), data.size(), error));
		std::vector<uint32_t> canvas;
		p.compose(canvas);
		for (size_t i = 0; i < canvas.size(); ++i) assert(canvas[i] == rgb(p.source().pixels[i]));
		p.select(0);
		p.compose(canvas);
		assert(canvas[2 * 64 + 2] == rgb(200) && canvas[6 * 64 + 13] == rgb(200) && canvas[7 * 64 + 2] == rgb(p.source().pixels[7 * 64 + 2]));
		p.select(-1);
		p.setSentence("AB");
		assert(p.textWidth(0, "AB") == 7 && p.textWidth(0, "ABC") == 7);
		p.compose(canvas);
		// Centred at 32: from 32 - 3 = 29; 'A' at 29..31, ink (77) in colour 9, its own colour 50 kept.
		assert(canvas[0 * 64 + 29] == rgb(50) && canvas[0 * 64 + 30] == rgb(9) && canvas[0 * 64 + 31] == rgb(p.source().pixels[31]));
		assert(canvas[1 * 64 + 29] == rgb(9));
		p.setSentence("");
		std::vector<Item> items(1);
		items[0].name = "ABABAB"; // 4*3+3*3 = 21 wide: cut at the slot's 8
		p.setItems(items);
		p.compose(canvas);
		assert(canvas[6 * 64 + 40] == rgb(50) && canvas[6 * 64 + 41] == rgb(7));
		for (int y = 6; y < 10; ++y) for (int x = 48; x < 56; ++x) assert(canvas[y * 64 + x] == rgb(p.source().pixels[y * 64 + x]));
		// Pictures: a 16x8 one halved into its 8x4 slot; a 2x2 one 1:1 in the middle; see-through left alone.
		Spec pictureSlots; pictureSlots.slotKind = 2;
		const std::vector<uint8_t> pictureData = panelBytes(pictureSlots);
		assert(p.load(pictureData.data(), pictureData.size(), error));
		assert(p.items().size() == 1); // (carried on from panel to panel)
		std::vector<Item> pictures(2);
		pictures[0].width = 16; pictures[0].height = 8;
		for (int i = 0; i < 128; ++i) pictures[0].picture.push_back(0xFF000000u | (uint32_t)(i % 16));
		pictures[1].width = 2; pictures[1].height = 2;
		pictures[1].picture = {0xFF123456u, 0u, 0xFF123456u, 0xFF123456u};
		p.setItems(pictures);
		p.compose(canvas);
		for (int x = 0; x < 8; ++x) assert(canvas[6 * 64 + 40 + x] == (0xFF000000u | (uint32_t)(x * 2)));
		assert(canvas[7 * 64 + 51] == 0xFF123456u && canvas[7 * 64 + 52] == rgb(p.source().pixels[7 * 64 + 52]) && canvas[8 * 64 + 52] == 0xFF123456u);
	}
	// A slot the panel has none of: nothing drawn there, nothing hit.
	{
		Spec gap; gap.slotKind = 2; gap.emptySlot = true;
		const std::vector<uint8_t> data = panelBytes(gap);
		Panel::Panel p;
		assert(p.load(data.data(), data.size(), error));
		std::vector<Item> pictures(2);
		for (Item &item : pictures) { item.width = 3; item.height = 3; item.picture.assign(9, 0xFF00FF00u); }
		p.setItems(pictures);
		std::vector<uint32_t> canvas;
		p.compose(canvas);
		int green = 0;
		for (uint32_t c : canvas) green += c == 0xFF00FF00u;
		assert(green == 9); // (only the second, in slot 1)
		p.layout(64, 16, 0, 1.0, 1.0);
		assert(p.hit(0, 0).item == -1 && p.hit(50, 7).item == 1);
	}
	std::puts("PASS: drawn as the game drew it; a verb lit, the sentence centred, names cut at their slot, pictures fitted; no slot, nothing");

	// More than the slots: a row at a time, arrows (drawn for names lists
	// only when there is more).
	{
		const std::vector<uint8_t> data = panelBytes();
		Panel::Panel p;
		assert(p.load(data.data(), data.size(), error));
		std::vector<Item> items(7);
		for (size_t i = 0; i < items.size(); ++i) items[i].name = std::string(1 + i % 2, 'A');
		p.setItems(items);
		std::vector<uint32_t> canvas;
		p.compose(canvas);
		const uint32_t ink = rgb(7);
		auto arrow = [&](const Rect &a) { int n = 0; for (int y = 0; y < a.height; ++y) for (int x = 0; x < a.width; ++x) n += canvas[(a.y + y) * 64 + a.x + x] == ink; return n; };
		assert(p.firstItem() == 0 && arrow(p.source().up) == 0 && arrow(p.source().down) > 0);
		p.scroll(1); p.compose(canvas);
		assert(p.firstItem() == 2 && arrow(p.source().up) > 0 && arrow(p.source().down) > 0);
		p.scroll(5); p.compose(canvas);
		assert(p.firstItem() == 4 && arrow(p.source().down) == 0 && arrow(p.source().up) > 0);
		p.scroll(-9);
		assert(p.firstItem() == 0);
		p.setItems(std::vector<Item>(2)); p.compose(canvas);
		assert(arrow(p.source().up) == 0 && arrow(p.source().down) == 0);
	}
	// (Pictures carried, the arrows' places plain as exported (Monkey Island
	// 2's, Day of the Tentacle's): an arrow drawn there, in the sentence's
	// colour, where there is more; none where the art has its own.)
	{
		Spec pictures; pictures.slotKind = 2; pictures.plainArrows = true;
		const std::vector<uint8_t> data = panelBytes(pictures);
		Panel::Panel p;
		assert(p.load(data.data(), data.size(), error));
		std::vector<Item> items(7);
		for (Item &i : items) { i.width = 2; i.height = 2; i.picture.assign(4, 0xFF00FF00u); }
		p.setItems(items);
		std::vector<uint32_t> canvas;
		p.compose(canvas);
		const uint32_t ink = rgb(9);
		auto arrow = [&](const Rect &a) { int n = 0; for (int y = 0; y < a.height; ++y) for (int x = 0; x < a.width; ++x) n += canvas[(a.y + y) * 64 + a.x + x] == ink; return n; };
		assert(arrow(p.source().up) == 0 && arrow(p.source().down) > 0);
		p.scroll(5); p.compose(canvas);
		assert(arrow(p.source().up) > 0 && arrow(p.source().down) == 0);
		Spec drawn; drawn.slotKind = 2;
		const std::vector<uint8_t> art = panelBytes(drawn);
		Panel::Panel q;
		assert(q.load(art.data(), art.size(), error));
		q.setItems(items); q.compose(canvas);
		assert(arrow(q.source().down) == 0);
	}
	std::puts("PASS: more than the slots: a row at a time, the arrows only when there is more (drawn where the panel's places for them are plain)");

	// On screen: each row and column from the panel's own, black either side.
	{
		const std::vector<uint8_t> data = panelBytes();
		Panel::Panel p;
		assert(p.load(data.data(), data.size(), error));
		p.select(0); p.setSentence("BA");
		const int sw = 300, sh = 200, top = 140;
		p.layout(sw, sh, top, 3.7, 3.1);
		std::vector<uint32_t> screen((size_t)sw * sh, 0x12345678u), canvas;
		p.render(screen.data(), sw, sh);
		p.compose(canvas);
		const int columns = (int)std::lround(64 * 3.1), left = (sw - columns) / 2;
		for (int y = 0; y < sh; ++y)
			for (int x = 0; x < sw; ++x) {
				const uint32_t got = screen[(size_t)y * sw + x];
				if (y < top || y >= top + p.screenRows()) { assert(got == 0x12345678u); continue; }
				if (x < left || x >= left + columns) { assert(got == 0xFF000000u); continue; }
				const int cy = std::min(15, (int)((y - top) / 3.7)), cx = std::min(63, (int)((x - left) / 3.1));
				assert(got == canvas[(size_t)cy * 64 + cx]);
			}
	}
	std::puts("PASS: on screen at the scene's scale, rows and columns from the panel's own, black either side");

	// Lettering: lines wrapped at a width; speech scaled, centred, kept on
	// screen and off the panel's rows.
	{
		const std::vector<uint8_t> data = panelBytes();
		Panel::Panel p;
		assert(p.load(data.data(), data.size(), error));
		const std::vector<std::string> lines = p.wrap(1, "AB AB AB", 15); // 7 + space(0) ...
		assert(lines.size() == 2 && lines[0] == "AB AB" && lines[1] == "AB");
		assert(p.wrap(1, "ABABABAB", 5).size() == 1); // (a word longer than a line stays whole)
		const int sw = 200, limit = 100;
		std::vector<uint32_t> screen((size_t)sw * 140, 0);
		p.say(screen.data(), sw, sw, limit, "AB", 100, 60, 2.0, 2.0, 0xFFABCDEFu);
		int inked = 0, own = 0, x0 = sw, x1 = 0, y0 = 140, y1 = 0;
		for (int y = 0; y < 140; ++y)
			for (int x = 0; x < sw; ++x) {
				const uint32_t c = screen[(size_t)y * sw + x];
				if (!c) continue;
				inked += c == 0xFFABCDEFu; own += c == rgb(50);
				x0 = std::min(x0, x); x1 = std::max(x1, x + 1); y0 = std::min(y0, y); y1 = std::max(y1, y + 1);
			}
		// Width 7 at 2: 14 across, centred on 100 (93..107); 5 rows at 2 ending at 60.
		assert(x0 == 93 && x1 <= 107 && y0 == 50 && y1 == 60 && inked > 0 && own == 8);
		std::fill(screen.begin(), screen.end(), 0);
		p.say(screen.data(), sw, sw, limit, "AB", 2, 104, 2.0, 2.0, 0xFFABCDEFu); // at the left edge, under the limit
		for (int y = limit; y < 140; ++y) for (int x = 0; x < sw; ++x) assert(!screen[(size_t)y * sw + x]);
		int left = sw;
		for (int y = 0; y < limit; ++y) for (int x = 0; x < sw; ++x) if (screen[(size_t)y * sw + x]) left = std::min(left, x);
		assert(left == 0);
	}
	std::puts("PASS: lettering: widths, wrapping, speech scaled, centred, on screen and off the panel");

	// The plain rules.
	{
		Thing door; door.door = true; door.pictures = 2; door.shown = 0; door.differs = true; door.width = 20; door.height = 40;
		Thing mug; mug.pictures = 2; mug.shown = 1; mug.differs = true; mug.width = 8; mug.height = 6;
		Thing big = mug; big.width = 120; big.height = 80;
		Thing hidden = mug; hidden.shown = 0;
		Thing plain; plain.width = 30; plain.height = 30;
		Thing three = mug; three.pictures = 3; three.shown = 2;
		Outcome o = decide(kLook, mug, "mug");
		assert(o.result == kSay && o.say == "Mug.");
		assert(decide(kWhatIs, mug, "grog?").say == "Grog?" && decide(kLook, mug, "").say == "Nothing special.");
		o = decide(kPickUp, mug, "mug");
		assert(o.result == kTake && o.picture == 0);
		for (const Thing &t : {door, big, hidden, plain}) assert(decide(kPickUp, t, "x").result == kSay && decide(kPickUp, t, "x").say == "I can't pick that up.");
		assert(decide(kOpen, door, "door").result == kShow && decide(kOpen, door, "door").picture == 1);
		Thing open = door; open.shown = 1;
		assert(decide(kOpen, open, "door").say == "It's already open." && decide(kClose, open, "door").picture == 0);
		assert(decide(kClose, door, "door").say == "It's already closed." && decide(kOpen, plain, "x").say == "It doesn't open.");
		assert(decide(kTurnOn, door, "lamp").picture == 1 && decide(kTurnOff, open, "lamp").picture == 0 && decide(kTurnOn, plain, "x").say == "It doesn't turn on.");
		// (Two pictures: there and not; more: through those showing it.)
		Thing none3 = three; none3.shown = 0;
		assert(decide(kPush, three, "x").picture == 1 && decide(kPull, mug, "x").picture == 0 && decide(kPush, plain, "x").say == "It won't budge.");
		assert(decide(kPush, none3, "x").picture == 1 && decide(kPull, hidden, "x").picture == 1);
		assert(decide(kUse, mug, "x").say == "That doesn't seem to work." && decide(kGive, mug, "x").result == kSay && decide(kTalk, mug, "x").result == kSay);
		assert(decide(kWalk, mug, "x").result == kNothing);
		// Where the game's script is known: only what it answers.
		Thing pirate = mug; pirate.answers = 1 << kTalk | 1 << kLook;
		Thing grog = mug; grog.answers = 1 << kPickUp;
		Thing hatch = door; hatch.answers = 1 << kClose; // (either of open and close will do)
		assert(decide(kPickUp, pirate, "pirate").say == "I can't pick that up." && decide(kPickUp, grog, "mug").result == kTake);
		assert(decide(kOpen, hatch, "hatch").picture == 1 && decide(kOpen, pirate, "x").say == "It doesn't open.");
		assert(decide(kPush, pirate, "x").say == "It won't budge." && decide(kTurnOn, pirate, "x").say == "It doesn't turn on.");
		assert(decide(kLook, pirate, "pirate").say == "Pirate." && decide(kUse, grog, "x").result == kSay);
		// Its catch-all entry alone: not known (all will do); with its own: those.
		Thing any = mug; any.answers = PanelBridge::kThingAnswersAny;
		Thing pirateAny = pirate; pirateAny.answers |= PanelBridge::kThingAnswersAny;
		Thing grogAny = grog; grogAny.answers |= PanelBridge::kThingAnswersAny | PanelBridge::kThingAway;
		assert(decide(kPickUp, any, "x").result == kTake && decide(kOpen, any, "x").say == "It's already open.");
		assert(decide(kPickUp, pirateAny, "x").say == "I can't pick that up." && decide(kPickUp, grogAny, "x").result == kTake);
		Thing nothing = mug; nothing.answers = 0;
		assert(decide(kPickUp, nothing, "x").say == "I can't pick that up." && decide(kPush, nothing, "x").say == "It won't budge.");
		// The oldest games' own verbs: read names it, unlock opens, the rest said.
		assert(decide(kRead, mug, "note").say == "Note." && decide(kUnlock, door, "door").picture == 1);
		assert(decide(kUnlock, plain, "x").say == "It isn't locked." && decide(kUnlock, open, "door").say == "It's already open.");
		assert(decide(kFix, mug, "x").result == kSay && decide(kPutOn, mug, "x").result == kSay && decide(kTakeOff, mug, "x").result == kSay);
		assert(decide(kNewKid, mug, "x").result == kNothing);
		// Their things are there in picture 0 and taken in 1 ("on").
		Thing old = mug; old.takenShown = true; old.shown = 0;
		o = decide(kPickUp, old, "key");
		assert(o.result == kTake && o.picture == 1);
		Thing oldGone = old; oldGone.shown = 1;
		assert(decide(kPickUp, oldGone, "key").say == "I can't pick that up.");
	}
	std::puts("PASS: the plain rules (look names, pick up small shown things, open, close, on, off, push, pull; the rest said; what the game's script answers; the oldest games' verbs and their way of taking)");

	// Where a game puts things: per room each object's picture and what it
	// answers; read whole or not at all; kept per game.
	{
		std::vector<uint8_t> d = {'S', 'V', 'O', '1'};
		put16(d, 2);
		put16(d, 28); put16(d, 2); put16(d, 373); d.push_back(1); put16(d, 1 << kPickUp); put16(d, 341); d.push_back(1); put16(d, 1 << kTalk);
		put16(d, 33); put16(d, 0);
		GameThings things;
		assert(parseThings(d.data(), d.size(), things, error) && things.rooms.size() == 2);
		const GameThing *mug = things.find(28, 373);
		assert(mug && mug->picture == 1 && mug->answers == 1 << kPickUp && !things.find(28, 999) && !things.find(33, 373));
		for (size_t cut = 1; cut < d.size() - 4; ++cut) assert(!parseThings(d.data(), d.size() - cut, things, error));
		std::vector<uint8_t> extra = d; extra.push_back(0);
		assert(!parseThings(extra.data(), extra.size(), things, error) && things.rooms.empty());
		char problem[64];
		int picture = -1, answers = -1;
		assert(PanelBridge::loadThings(0, d.data(), d.size(), problem, sizeof(problem)) && PanelBridge::thingsLoaded(0) && !PanelBridge::thingsLoaded(1));
		assert(PanelBridge::gameThing(0, 28, 341, picture, answers) && picture == 1 && answers == 1 << kTalk && !PanelBridge::gameThing(1, 28, 341, picture, answers));
		// (One that cannot be read: kept as none, not read again.)
		assert(!PanelBridge::loadThings(0, extra.data(), extra.size(), problem, sizeof(problem)) && PanelBridge::thingsLoaded(0));
		assert(!PanelBridge::gameThing(0, 28, 341, picture, answers) && std::strlen(problem) > 0);
		PanelBridge::clearThings();
		assert(!PanelBridge::thingsLoaded(0));
		// In any order in the file; a room only once; at most so many.
		std::vector<uint8_t> mixed = {'S', 'V', 'O', '1'};
		put16(mixed, 3);
		put16(mixed, 90); put16(mixed, 1); put16(mixed, 7); mixed.push_back(2); put16(mixed, PanelBridge::kThingAway);
		put16(mixed, 12); put16(mixed, 3);
		for (int id : {30, 10, 20}) { put16(mixed, id); mixed.push_back((uint8_t)(id / 10)); put16(mixed, 1 << kLook); }
		put16(mixed, 50); put16(mixed, 0);
		assert(parseThings(mixed.data(), mixed.size(), things, error) && things.rooms.size() == 3);
		assert(things.rooms[0].first == 12 && things.rooms[2].first == 90);
		for (int id : {10, 20, 30}) assert(things.find(12, id) && things.find(12, id)->picture == id / 10);
		assert(things.find(90, 7)->answers == PanelBridge::kThingAway && !things.find(50, 7) && !things.find(11, 10) && !things.find(91, 7));
		std::vector<uint8_t> twice = {'S', 'V', 'O', '1'};
		put16(twice, 2);
		put16(twice, 28); put16(twice, 0); put16(twice, 28); put16(twice, 0);
		assert(!parseThings(twice.data(), twice.size(), things, error) && things.rooms.empty());
		std::vector<uint8_t> rooms = {'S', 'V', 'O', '1'};
		put16(rooms, kMostThingRooms + 1);
		for (int i = 0; i <= kMostThingRooms; ++i) { put16(rooms, i); put16(rooms, 0); }
		assert(!parseThings(rooms.data(), rooms.size(), things, error) && error == "too many rooms");
		std::vector<uint8_t> crowd = {'S', 'V', 'O', '1'};
		put16(crowd, 1); put16(crowd, 1); put16(crowd, kMostThings + 1);
		for (int i = 0; i <= kMostThings; ++i) { put16(crowd, i); crowd.push_back(0); put16(crowd, 0); }
		assert(!parseThings(crowd.data(), crowd.size(), things, error) && error == "too many things" && things.rooms.empty());
	}
	std::puts("PASS: where a game puts things (read whole or not at all, any order, a room once, at most so many; per room and object, kept per game)");

	// What a thing's own script does to a verb ("SVO2"): from a picture, its
	// picture after, the others it changes, its line; looked up whatever the
	// file's order; read whole or not at all; "SVO1" has none.
	{
		std::vector<uint8_t> d = {'S', 'V', 'O', '2'};
		put16(d, 1); put16(d, 24); put16(d, 1); put16(d, 115); d.push_back(1); put16(d, 1 << kOpen | 1 << kClose);
		put16(d, 3);
		put16(d, 24); put16(d, 253); d.push_back(kTurnOn); d.push_back(1); d.push_back(0); d.push_back(0); d.push_back(0);
		put16(d, 24); put16(d, 115); d.push_back(kOpen); d.push_back(1); d.push_back(0); d.push_back(2);
		put16(d, 24); put16(d, 116); d.push_back(0); put16(d, 6); put16(d, 139); d.push_back(1);
		const std::string line = "Not now.";
		d.push_back((uint8_t)line.size()); d.insert(d.end(), line.begin(), line.end());
		put16(d, 7); put16(d, 88); d.push_back(kClose); d.push_back(0); d.push_back(0); d.push_back(0); d.push_back(0);
		GameThings things;
		assert(parseThings(d.data(), d.size(), things, error) && things.effects.size() == 3 && things.find(24, 115));
		const ThingEffect *e = things.effect(24, 115, kOpen, 1);
		assert(e && e->after == 0 && e->others.size() == 2 && e->others[1].room == 6 && e->others[1].id == 139 && e->others[1].picture == 1 && e->line == line);
		assert(things.effect(24, 253, kTurnOn, 1) && things.effect(24, 253, kTurnOn, 1)->line.empty() && things.effect(7, 88, kClose, 0));
		assert(!things.effect(24, 115, kOpen, 0) && !things.effect(24, 115, kClose, 1) && !things.effect(25, 115, kOpen, 1));
		for (size_t cut = 1; cut < d.size() - 4; ++cut) assert(!parseThings(d.data(), d.size() - cut, things, error));
		std::vector<uint8_t> bad = d; bad[4 + 2 + 2 + 2 + 2 + 1 + 2 + 2 + 2 + 2 + 1 + 1] = 4; // (a picture past 1, not taken)
		assert(!parseThings(bad.data(), bad.size(), things, error) && error == "bad effect");
		// (From 0161: bit 1 of the picture after, taken by the one who used it.)
		std::vector<uint8_t> took = d; took[4 + 2 + 2 + 2 + 2 + 1 + 2 + 2 + 2 + 2 + 1 + 1] = 3;
		assert(parseThings(took.data(), took.size(), things, error) && things.effect(24, 253, kTurnOn, 1)->taken && things.effect(24, 253, kTurnOn, 1)->after == 1);
		assert(!things.effect(24, 115, kOpen, 1)->taken);
		char problem[64], said[16];
		int after = -1, others[6], count = -1, room, id, kind, from;
		assert(PanelBridge::loadThings(3, d.data(), d.size(), problem, sizeof(problem)) && PanelBridge::effectCount(3) == 3);
		bool taken = true;
		assert(PanelBridge::thingEffect(3, 24, 115, kOpen, 1, after, others, count, 2, said, sizeof(said), &taken) && after == 0 && !taken && count == 2 && others[3] == 6 && others[4] == 139 && others[5] == 1 && line == said);
		assert(PanelBridge::thingEffect(3, 24, 115, kOpen, 1, after, others, count, 1, said, sizeof(said)) && count == 1);
		assert(!PanelBridge::thingEffect(3, 24, 115, kOpen, 0, after, others, count, 2, said, sizeof(said)) && !PanelBridge::thingEffect(4, 24, 115, kOpen, 1, after, others, count, 2, said, sizeof(said)));
		assert(PanelBridge::effectAt(3, 0, room, id, kind, from) && room == 7 && id == 88 && kind == kClose && from == 0 && !PanelBridge::effectAt(3, 3, room, id, kind, from));
		// ("SVO3", from 0168: then what each thing is inside, and the
		// picture that one shows it in; looked up whatever the order; one
		// inside itself or listed twice refused.)
		std::vector<uint8_t> three = d;
		three[3] = '3';
		put16(three, 2);
		put16(three, 7); put16(three, 90); put16(three, 89); three.push_back(1);
		put16(three, 1); put16(three, 55); put16(three, 54); three.push_back(1);
		assert(parseThings(three.data(), three.size(), things, error) && things.parents.size() == 2 && things.effects.size() == 3);
		assert(things.parent(1, 55) && things.parent(1, 55)->parent == 54 && things.parent(7, 90)->picture == 1 && !things.parent(7, 89) && !things.parent(1, 90));
		for (size_t cut = 1; cut < 16; ++cut) assert(!parseThings(three.data(), three.size() - cut, things, error));
		std::vector<uint8_t> self = three;
		self[self.size() - 3] = 55; self[self.size() - 2] = 0; // (the key inside itself)
		assert(!parseThings(self.data(), self.size(), things, error) && error == "bad parent");
		std::vector<uint8_t> twice = d;
		twice[3] = '3';
		put16(twice, 2);
		for (int k = 0; k < 2; ++k) { put16(twice, 1); put16(twice, 55); put16(twice, 54); twice.push_back(1); }
		assert(!parseThings(twice.data(), twice.size(), things, error) && error == "a parent twice");
		// (From export version 23 every game's but the mansion's: "SVO3"
		// with no effects, then what each thing is inside.)
		std::vector<uint8_t> inside = {'S', 'V', 'O', '3'};
		put16(inside, 1); put16(inside, 2); put16(inside, 2);
		for (int id : {15, 92}) { put16(inside, id); inside.push_back(0); put16(inside, 0); }
		put16(inside, 0);
		put16(inside, 1); put16(inside, 2); put16(inside, 15); put16(inside, 92); inside.push_back(1);
		assert(parseThings(inside.data(), inside.size(), things, error) && things.effects.empty() && things.parents.size() == 1);
		assert(things.parent(2, 15) && things.parent(2, 15)->parent == 92 && things.parent(2, 15)->picture == 1 && things.find(2, 92));
		for (size_t cut = 1; cut < inside.size() - 4; ++cut) assert(!parseThings(inside.data(), inside.size() - cut, things, error));
		int parent = -1, parentPicture = -1;
		assert(PanelBridge::loadThings(3, three.data(), three.size(), problem, sizeof(problem)) && PanelBridge::thingParent(3, 7, 90, parent, parentPicture) && parent == 89 && parentPicture == 1);
		assert(!PanelBridge::thingParent(3, 7, 89, parent, parentPicture) && !PanelBridge::thingParent(4, 7, 90, parent, parentPicture));
		assert(parseThings(d.data(), d.size(), things, error) && things.parents.empty()); // ("SVO2": none)
		// ("SVO4", from 0171: each effect names its second thing (0 none,
		// 0xFFFF any other), its after's bits 2 and 3 the first or second
		// used up, an other's picture 2 one had then. Looked up: that second's
		// own, else the usual; single things as before.)
		{
			std::vector<uint8_t> four = {'S', 'V', 'O', '4'};
			put16(four, 1); put16(four, 1); put16(four, 1); put16(four, 50); four.push_back(0); put16(four, 0);
			put16(four, 3);
			auto effect = [&](int thing, int verb, int with, int bits, int otherPicture, const std::string &spoken) {
				put16(four, 1); put16(four, thing); four.push_back((uint8_t)verb); four.push_back(0); put16(four, with); four.push_back((uint8_t)bits);
				four.push_back(otherPicture >= 0 ? 1 : 0);
				if (otherPicture >= 0) { put16(four, 7); put16(four, 90); four.push_back((uint8_t)otherPicture); }
				four.push_back((uint8_t)spoken.size()); four.insert(four.end(), spoken.begin(), spoken.end());
			};
			effect(55, kUse, 50, 1 | 8, 2, "Click.");
			effect(55, kUse, 0xFFFF, 0, -1, "It doesn't work.");
			effect(55, kOpen, 0, 0, -1, "");
			put16(four, 0);
			assert(parseThings(four.data(), four.size(), things, error) && things.effects.size() == 3);
			const ThingEffect *own = things.effect(1, 55, kUse, 0, 50), *usual = things.effect(1, 55, kUse, 0, kAnyOther);
			assert(own && own->with == 50 && own->after == 1 && own->secondGone && !own->firstGone && !own->taken && own->others[0].picture == 2 && own->line == "Click.");
			assert(usual && usual->line == "It doesn't work." && things.effect(1, 55, kOpen, 0) && !things.effect(1, 55, kUse, 0));
			int flags;
			char reply[32];
			assert(PanelBridge::loadThings(5, four.data(), four.size(), problem, sizeof(problem)));
			assert(PanelBridge::pairEffect(5, 1, 55, kUse, 0, 50, after, others, count, 1, reply, sizeof(reply), flags) && flags == (4 | 8) && count == 1 && others[2] == 2 && std::string(reply) == "Click.");
			assert(PanelBridge::pairEffect(5, 1, 55, kUse, 0, 61, after, others, count, 1, reply, sizeof(reply), flags) && flags == 0 && count == 0 && std::string(reply) == "It doesn't work.");
			assert(!PanelBridge::pairEffect(5, 1, 55, kUnlock, 0, 50, after, others, count, 1, reply, sizeof(reply), flags));
			int with = -1;
			assert(PanelBridge::effectAt(5, 0, room, id, kind, from, &with) && kind == kOpen && with == 0);
			std::vector<uint8_t> badAfter = four;
			badAfter[4 + 2 + 2 + 2 + 2 + 1 + 2 + 2 + 2 + 2 + 1 + 1 + 2] = 16; // (an after past its bits)
			assert(!parseThings(badAfter.data(), badAfter.size(), things, error) && error == "bad effect");
			std::vector<uint8_t> asThree = four;
			asThree[3] = '3'; // (read as "SVO3": the seconds misread, refused whole)
			assert(!parseThings(asThree.data(), asThree.size(), things, error));
		}
		// ("SVO5", from 0195: then the main power, its picture off and the
		// places dark while it is off; found by game and place.)
		{
			// (Rooms 1 and 8, the power one of 8's things, in its picture 0.)
			std::vector<uint8_t> five = {'S', 'V', 'O', '5'};
			put16(five, 2); put16(five, 1); put16(five, 1); put16(five, 50); five.push_back(0); put16(five, 0);
			put16(five, 8); put16(five, 1); put16(five, 157); five.push_back(0); put16(five, 0);
			put16(five, 0); // (no effects)
			put16(five, 0); // (no parents)
			put16(five, 8); put16(five, 157); five.push_back(1);
			put16(five, 3); put16(five, 9); put16(five, 3); put16(five, 22);
			assert(parseThings(five.data(), five.size(), things, error) && things.powerRoom == 8 && things.powerId == 157 && things.powerOff == 1);
			assert(things.unpowered.size() == 3 && things.unpowered[0] == 3 && things.unpowered[2] == 22);
			assert(PanelBridge::loadThings(6, five.data(), five.size(), problem, sizeof(problem)));
			int off = 0;
			room = id = 0;
			assert(PanelBridge::mainPower(6, room, id, off) && room == 8 && id == 157 && off == 1);
			assert(PanelBridge::unpowered(6, 9) && PanelBridge::unpowered(6, 3) && !PanelBridge::unpowered(6, 1) && !PanelBridge::unpowered(7, 9) && !PanelBridge::mainPower(5, room, id, off));
			std::vector<uint8_t> cut(five.begin(), five.end() - 2); // (one place short)
			assert(!parseThings(cut.data(), cut.size(), things, error));
			std::vector<uint8_t> odd = five;
			odd[odd.size() - 9] = 2; // (an off picture past 1)
			assert(!parseThings(odd.data(), odd.size(), things, error) && error == "bad main power");
			std::vector<uint8_t> none = {'S', 'V', 'O', '5'};
			put16(none, 0); put16(none, 0); put16(none, 0); put16(none, 0); put16(none, 0); none.push_back(0); put16(none, 0);
			assert(parseThings(none.data(), none.size(), things, error) && !things.powerId && things.unpowered.empty());
			// (One that is none of its things, or starts in its picture off: read,
			// the power dropped, so nothing is dark from the start.)
			std::vector<uint8_t> stranger = five;
			stranger[stranger.size() - 11] = 158 & 0xFF; // (power object 158)
			assert(parseThings(stranger.data(), stranger.size(), things, error) && !things.powerId && things.unpowered.empty());
			std::vector<uint8_t> startsOff = five;
			startsOff[4 + 2 + 2 + 2 + 2 + 1 + 2 + 2 + 2 + 2] = 1; // (157 drawn in its picture 1 at the start)
			assert(parseThings(startsOff.data(), startsOff.size(), things, error) && !things.powerId && things.unpowered.empty());
			// ("SVO6", from 0240: then the close-ups a thing's script shows,
			// the mansion's wall safe's keypad: its verbs, the scene and the
			// part shown, the keys and their lines, the code, each answer.)
			std::vector<uint8_t> six = five;
			six[3] = '6';
			const size_t sixth = six.size();
			six.push_back(1);
			put16(six, 9); put16(six, 219); put16(six, 1 << kOpen | 1 << kUse); put16(six, 43); put16(six, 0);
			six.push_back(3);
			for (int key : {300, 429, 430}) { put16(six, key); six.push_back((uint8_t)(key % 10)); six.push_back(1); six.push_back((uint8_t)('0' + key % 10)); }
			six.push_back(4); put(six, {9, 0, 0, 0});
			six.push_back(1); six.push_back(0);
			six.push_back(0); six.push_back(4); put(six, {'N', 'o', 'p', 'e'});
			assert(parseThings(six.data(), six.size(), things, error) && things.closeUps.size() == 1 && things.powerId == 157);
			const CloseUp &safe = things.closeUps[0];
			assert(safe.room == 9 && safe.id == 219 && safe.closeUp == 43 && safe.keys.size() == 3 && safe.keys[1].id == 429 && safe.keys[1].value == 9 && safe.keys[1].line == "9");
			assert(safe.code.size() == 4 && safe.code[0] == 9 && safe.code[1] == 0 && safe.right == 1 && safe.rightLine.empty() && safe.wrong == 0 && safe.wrongLine == "Nope");
			assert(PanelBridge::loadThings(7, six.data(), six.size(), problem, sizeof(problem)) && PanelBridge::closeUpCount(7) == 1 && PanelBridge::closeUpCount(6) == 0);
			int kinds = 0, left = -1, keys = 0, presses = 0, picture = -1, value = -1;
			char shows[8];
			assert(PanelBridge::closeUpThing(7, 0, room, id, kinds) && room == 9 && id == 219 && kinds == (1 << kOpen | 1 << kUse) && !PanelBridge::closeUpThing(7, 1, room, id, kinds));
			assert(PanelBridge::closeUpScene(7, 0, room, left, keys, presses) && room == 43 && left == 0 && keys == 3 && presses == 4);
			assert(PanelBridge::closeUpKey(7, 0, 2, id, value, shows, sizeof(shows)) && id == 430 && value == 0 && std::string(shows) == "0" && !PanelBridge::closeUpKey(7, 0, 3, id, value, shows, sizeof(shows)));
			assert(PanelBridge::closeUpCode(7, 0, 0) == 9 && PanelBridge::closeUpCode(7, 0, 3) == 0 && PanelBridge::closeUpCode(7, 0, 4) == -1);
			assert(PanelBridge::closeUpAnswer(7, 0, true, picture, shows, sizeof(shows)) && picture == 1 && !*shows);
			assert(PanelBridge::closeUpAnswer(7, 0, false, picture, shows, sizeof(shows)) && picture == 0 && std::string(shows) == "Nope");
			for (size_t cut = 1; cut < six.size() - sixth; ++cut) {
				std::vector<uint8_t> shorter(six.begin(), six.end() - cut);
				assert(!parseThings(shorter.data(), shorter.size(), things, error));
			}
			std::vector<uint8_t> past = six;
			past[sixth + 1 + 10 + 1 + 3 * 5 + 1 + 1] = 7; // (a press no key gives)
			assert(!parseThings(past.data(), past.size(), things, error) && error == "bad close-up");
			std::vector<uint8_t> unseen = six;
			unseen[sixth + 1 + 4] = unseen[sixth + 1 + 5] = 0; // (shown by no verb)
			assert(!parseThings(unseen.data(), unseen.size(), things, error) && error == "bad close-up");
			std::vector<uint8_t> asFive = six;
			asFive[3] = '5'; // (read as "SVO5": the close-ups left over, refused whole)
			assert(!parseThings(asFive.data(), asFive.size(), things, error));
			std::vector<uint8_t> noneShown(five.begin(), five.end());
			noneShown[3] = '6'; noneShown.push_back(0);
			assert(parseThings(noneShown.data(), noneShown.size(), things, error) && things.closeUps.empty() && things.powerId == 157);
			// ("SVO7", from 0242: each close-up goes on with a view's turns, the
			// thing seen, its buttons and coins; a keypad has none, a view no
			// keys and no code: the mansion's telescope, turned by two buttons
			// a step at a time, a coin in its slot paying a turn, the part shown
			// at one turn following the painting.)
			const std::vector<uint8_t> keypad(six.begin() + sixth + 1, six.end());
			auto seven = [&](int start, int turnCount, int firstAfter, bool keypadTurns, int coins, bool coded) {
				std::vector<uint8_t> v = five;
				v[3] = '7';
				v.push_back(2);
				v.insert(v.end(), keypad.begin(), keypad.end());
				v.push_back(0); // (its start)
				if (keypadTurns) { put(v, {1, 0}); for (int k = 0; k < 6; ++k) put16(v, 0); } else v.push_back(0);
				put16(v, 0); put16(v, 0); put(v, {0, 0});
				put16(v, 28); put16(v, 413); put16(v, 1 << kUse); put16(v, 34); put16(v, 640);
				put(v, {0}); // (no keys)
				if (coded) put(v, {1, 1}); else v.push_back(0);
				put(v, {0, 0, 0, 0});
				put(v, {start, turnCount});
				static const int values[] = {1, 0, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16};
				for (int t = 0; t < turnCount; ++t) {
					v.push_back(values[t]);
					for (int seen = 0; seen < 2; ++seen) { put16(v, values[t] ? 34 : 35); put16(v, values[t] == 2 && seen ? 0 : values[t] * 320 % 1280); put16(v, values[t] ? 240 : 120); }
				}
				put16(v, 9); put16(v, 218);
				v.push_back(2);
				put16(v, 411); v.push_back(kPush); put(v, {1, '<'});
				for (int t = 0; t < turnCount; ++t) v.push_back(t ? (t == 1 ? 1 : 0) : firstAfter);
				put16(v, 412); v.push_back(kPush); put(v, {1, '>'});
				for (int t = 0; t < turnCount; ++t) v.push_back(t == 0 ? 2 : t == 1 ? 0 : t);
				v.push_back(coins);
				for (int k = 0; k < coins; ++k) { put16(v, 414); put16(v, 36 + k); }
				return v;
			};
			std::vector<uint8_t> scope = seven(1, 3, 1, false, 1, false);
			assert(parseThings(scope.data(), scope.size(), things, error) && things.closeUps.size() == 2 && !things.closeUps[0].view() && things.closeUps[1].view());
			assert(things.closeUps[0].keys.size() == 3 && things.closeUps[0].turns.empty() && things.closeUps[1].turns.size() == 3 && things.closeUps[1].coins.size() == 1);
			assert(PanelBridge::loadThings(8, scope.data(), scope.size(), problem, sizeof(problem)) && PanelBridge::closeUpCount(8) == 2);
			int start = -1, turns = 0, seenRoom = 0, seen = 0, ticks = 0, verb = 0, next = -1, slot = 0, coin = 0;
			assert(!PanelBridge::closeUpView(8, 0, start, turns, seenRoom, seen) && PanelBridge::closeUpScene(8, 0, room, left, keys, presses) && keys == 3 && presses == 4);
			assert(PanelBridge::closeUpView(8, 1, start, turns, seenRoom, seen) && start == 1 && turns == 3 && seenRoom == 9 && seen == 218);
			assert(PanelBridge::closeUpThing(8, 1, room, id, kinds) && room == 28 && id == 413 && kinds == 1 << kUse);
			assert(PanelBridge::closeUpScene(8, 1, room, left, keys, presses) && room == 34 && left == 640 && keys == 0 && presses == 0);
			assert(PanelBridge::closeUpTurn(8, 1, 0, 0, value, room, left, ticks) && value == 1 && room == 34 && left == 320 && ticks == 240);
			assert(PanelBridge::closeUpTurn(8, 1, 1, 1, value, room, left, ticks) && value == 0 && room == 35 && left == 0 && ticks == 120);
			assert(PanelBridge::closeUpTurn(8, 1, 2, 0, value, room, left, ticks) && value == 2 && left == 640 && PanelBridge::closeUpTurn(8, 1, 2, 1, value, room, left, ticks) && left == 0);
			assert(!PanelBridge::closeUpTurn(8, 1, 3, 0, value, room, left, ticks) && !PanelBridge::closeUpTurn(8, 1, 0, 2, value, room, left, ticks) && !PanelBridge::closeUpTurn(8, 0, 0, 0, value, room, left, ticks));
			assert(PanelBridge::closeUpButtons(8, 1) == 2 && PanelBridge::closeUpButtons(8, 0) == 0);
			assert(PanelBridge::closeUpButton(8, 1, 0, 0, id, verb, next, shows, sizeof(shows)) && id == 411 && verb == kPush && next == 1 && std::string(shows) == "<");
			assert(PanelBridge::closeUpButton(8, 1, 1, 0, id, verb, next, shows, sizeof(shows)) && id == 412 && next == 2);
			assert(PanelBridge::closeUpButton(8, 1, 1, 2, id, verb, next, shows, sizeof(shows)) && next == 2); // (at its end)
			assert(!PanelBridge::closeUpButton(8, 1, 2, 0, id, verb, next, shows, sizeof(shows)) && !PanelBridge::closeUpButton(8, 1, 0, 3, id, verb, next, shows, sizeof(shows)));
			assert(PanelBridge::closeUpCoin(8, 1, 0, slot, coin) && slot == 414 && coin == 36 && !PanelBridge::closeUpCoin(8, 1, 1, slot, coin) && !PanelBridge::closeUpCoin(8, 0, 0, slot, coin));
			assert(PanelBridge::closeUpCode(8, 0, 0) == 9 && PanelBridge::closeUpCode(8, 1, 0) == -1);
			for (size_t less = 1; less < scope.size() - sixth; ++less) {
				std::vector<uint8_t> shorter(scope.begin(), scope.end() - less);
				assert(!parseThings(shorter.data(), shorter.size(), things, error));
			}
			std::vector<uint8_t> asSix = scope;
			asSix[3] = '6'; // (read as "SVO6": its turns left over, refused whole)
			assert(!parseThings(asSix.data(), asSix.size(), things, error));
			// (Refused: a start that is none of its turns; a turn after past its
			// turns; two turns of one value; a keypad with turns; a view with a
			// code; more turns or coins than a file holds. As many as it holds:
			// read.)
			for (const std::vector<uint8_t> &refused : {seven(4, 3, 1, false, 1, false), seven(1, 3, 3, false, 1, false), seven(1, 3, 1, true, 1, false), seven(1, 3, 1, false, 1, true),
				seven(1, PanelBridge::kMostTurns + 1, 1, false, 1, false), seven(1, 3, 1, false, PanelBridge::kMostCoins + 1, false)})
				assert(!parseThings(refused.data(), refused.size(), things, error) && error == "bad close-up");
			std::vector<uint8_t> again = scope;
			const size_t turnsAt = scope.size() - (1 + 4) - (1 + 2 * (2 + 1 + 2 + 3)) - 4 - 3 * 13; // (before the thing seen, the buttons, the coin)
			assert(scope[turnsAt] == 1 && scope[turnsAt + 13] == 0);
			again[turnsAt + 13] = 1; // (the second turn's value the first's)
			assert(!parseThings(again.data(), again.size(), things, error) && error == "bad close-up");
			std::vector<uint8_t> most = seven(1, PanelBridge::kMostTurns, 1, false, PanelBridge::kMostCoins, false);
			assert(parseThings(most.data(), most.size(), things, error) && things.closeUps[1].turns.size() == (size_t)PanelBridge::kMostTurns && things.closeUps[1].coins.size() == (size_t)PanelBridge::kMostCoins);
			PanelBridge::clearThings();
			assert(PanelBridge::closeUpCount(8) == 0);
			// ("SVO8", from 0248: each close-up goes on with a film (none: u16
			// 0), then the marks and the answers that read them. The mansion's
			// TV: on first a while, then its studio, the one there saying his
			// lines and the sign blinking, its mark left for the kid; the
			// typewriter's answers by the marks.)
			auto line = [](std::vector<uint8_t> &v, const char *text) { v.push_back((uint8_t)std::strlen(text)); for (const char *c = text; *c; ++c) v.push_back((uint8_t)*c); };
			struct Ev { int tick, id, picture; const char *line; };
			int leadTicks = 126;
			auto eight = [&](const std::vector<Ev> &evs, int length, int mark, int facing, int leadPicture, int markCount, std::initializer_list<int> answerMarks, bool keyedFilm) {
				std::vector<uint8_t> v = five;
				v[3] = '8';
				v.push_back(3);
				v.insert(v.end(), keypad.begin(), keypad.end());
				put(v, {0, 0}); put16(v, 0); put16(v, 0); put(v, {0, 0}); // (a keypad: no turns, nothing seen, no buttons, no coins)
				put16(v, 0); // (no film)
				put16(v, 28); put16(v, 413); put16(v, 1 << kUse); put16(v, 34); put16(v, 640);
				put(v, {0, 0, 0, 0, 0, 0}); // (no keys, no code, its answers none)
				put(v, {1, 1, 1}); for (int k = 0; k < 2; ++k) { put16(v, 34); put16(v, 640); put16(v, 240); }
				put16(v, 0); put16(v, 0); put(v, {0, 0});
				put16(v, 0); // (no film)
				put16(v, 17); put16(v, 190); put16(v, 1 << kTurnOn | 1 << kUse); put16(v, 40); put16(v, 0);
				if (keyedFilm) { v.push_back(1); put16(v, 300); v.push_back(0); line(v, "0"); put(v, {1, 0}); } else put(v, {0, 0});
				put(v, {0, 0, 0, 0});
				put(v, {0, 0}); put16(v, 0); put16(v, 0); put(v, {0, 0});
				put16(v, length); put16(v, leadTicks); v.push_back(leadPicture);
				put16(v, 17); put16(v, 136); put16(v, 104); v.push_back(facing); v.push_back(3);
				v.push_back(evs.size());
				for (const Ev &e : evs) { put16(v, e.tick); put16(v, e.id); v.push_back(e.picture); line(v, e.line); }
				put(v, {0, mark, 1}); line(v, "Off");
				v.push_back(markCount);
				for (int k = 0; k < markCount; ++k) v.push_back(k & 1);
				put16(v, answerMarks.size());
				int n = 0;
				for (int marks : answerMarks) {
					const bool mailbox = n++ == 2;
					put16(v, mailbox ? 1 : 27); put16(v, mailbox ? 276 : 416); put(v, {kUse, mailbox ? 1 : 0}); put16(v, 222); put16(v, mailbox ? 50 : 0); v.push_back(marks);
					if (mailbox) { put(v, {1 | 2, 1}); put16(v, 1); put16(v, 58); put(v, {1, 0}); line(v, "Taken"); }
					else { put(v, {0, 0, marks == 1 ? 2 : 0}); line(v, marks == 1 ? "Typed" : "No"); }
				}
				return v;
			};
			const std::vector<Ev> film = {{66, 0, 1, "Hi"}, {102, 266, 0, ""}, {168, 266, 1, ""}, {1308, 0, 0, ""}};
			std::vector<uint8_t> tv = eight(film, 1308, 0, 2, 1, 2, {0, 1, 2}, false);
			assert(parseThings(tv.data(), tv.size(), things, error) && things.closeUps.size() == 3 && things.closeUps[2].isFilm() && !things.closeUps[2].view());
			assert(!things.closeUps[0].isFilm() && !things.closeUps[1].isFilm() && things.closeUps[1].view() && things.marks.size() == 2 && things.marked.size() == 3);
			assert(PanelBridge::loadThings(9, tv.data(), tv.size(), problem, sizeof(problem)) && PanelBridge::closeUpCount(9) == 3);
			int length = 0, lead = 0, leadPicture = 0, costume = 0, fx = 0, fy = 0, facing = 0, color = 0, events = 0, filmAfter = -1, mark = -1, tick = 0, need = -1, flags = 0, sets = 0;
			bool powered = false;
			char offSaid[8], said[16];
			assert(PanelBridge::closeUpFilm(9, 2, length, lead, leadPicture, costume, fx, fy, facing, color, events, filmAfter, mark, powered, offSaid, sizeof(offSaid)));
			assert(length == 1308 && lead == 126 && leadPicture == 1 && costume == 17 && fx == 136 && fy == 104 && facing == 2 && color == 3 && events == 4 && filmAfter == 0 && mark == 0 && powered && std::string(offSaid) == "Off");
			assert(!PanelBridge::closeUpFilm(9, 0, length, lead, leadPicture, costume, fx, fy, facing, color, events, filmAfter, mark, powered, offSaid, sizeof(offSaid)) &&
				!PanelBridge::closeUpFilm(9, 1, length, lead, leadPicture, costume, fx, fy, facing, color, events, filmAfter, mark, powered, offSaid, sizeof(offSaid)) &&
				!PanelBridge::closeUpFilm(9, 3, length, lead, leadPicture, costume, fx, fy, facing, color, events, filmAfter, mark, powered, offSaid, sizeof(offSaid)));
			assert(!PanelBridge::closeUpView(9, 2, start, turns, seenRoom, seen) && PanelBridge::closeUpView(9, 1, start, turns, seenRoom, seen) && PanelBridge::closeUpCode(9, 2, 0) == -1);
			assert(PanelBridge::closeUpThing(9, 2, room, id, kinds) && room == 17 && id == 190 && kinds == (1 << kTurnOn | 1 << kUse));
			assert(PanelBridge::closeUpScene(9, 2, room, left, keys, presses) && room == 40 && keys == 0 && presses == 0);
			assert(PanelBridge::closeUpFilmEvent(9, 2, 0, tick, id, picture, said, sizeof(said)) && tick == 66 && id == 0 && picture == 1 && std::string(said) == "Hi");
			assert(PanelBridge::closeUpFilmEvent(9, 2, 2, tick, id, picture, said, sizeof(said)) && tick == 168 && id == 266 && picture == 1 && !*said);
			assert(PanelBridge::closeUpFilmEvent(9, 2, 3, tick, id, picture, said, sizeof(said)) && tick == 1308 && !id && !picture && !PanelBridge::closeUpFilmEvent(9, 2, 4, tick, id, picture, said, sizeof(said)));
			assert(PanelBridge::markCount(9) == 2 && PanelBridge::markKind(9, 0) == 0 && PanelBridge::markKind(9, 1) == 1 && PanelBridge::markKind(9, 2) == -1 && PanelBridge::markCount(8) == 0);
			assert(PanelBridge::markReader(9, 27, 416, kUse, 222, need) && need == 0 && PanelBridge::markReader(9, 1, 276, kUse, 222, need) && need == 50);
			assert(!PanelBridge::markReader(9, 27, 416, kUse, 221, need) && !PanelBridge::markReader(9, 27, 416, kOpen, 222, need) && !PanelBridge::markReader(8, 27, 416, kUse, 222, need));
			int others[3 * 4], count = 0;
			assert(PanelBridge::markedAnswer(9, 27, 416, kUse, 0, 222, 1, after, others, count, 4, said, sizeof(said), flags, sets) && std::string(said) == "Typed" && sets == 2 && !count && !flags && after == 0);
			assert(PanelBridge::markedAnswer(9, 27, 416, kUse, 0, 222, 0, after, others, count, 4, said, sizeof(said), flags, sets) && std::string(said) == "No" && sets == 0);
			assert(!PanelBridge::markedAnswer(9, 27, 416, kUse, 0, 222, 3, after, others, count, 4, said, sizeof(said), flags, sets)); // (not recorded so)
			assert(!PanelBridge::markedAnswer(9, 27, 416, kUse, 1, 222, 0, after, others, count, 4, said, sizeof(said), flags, sets));
			assert(PanelBridge::markedAnswer(9, 1, 276, kUse, 1, 222, 2, after, others, count, 4, said, sizeof(said), flags, sets) && after == 1 && flags == 1 && count == 1 &&
				others[0] == 1 && others[1] == 58 && others[2] == 1 && std::string(said) == "Taken");
			// (Any order of the answers: the same.)
			std::vector<uint8_t> reordered = eight(film, 1308, 0, 2, 1, 2, {1, 0, 2}, false);
			assert(parseThings(reordered.data(), reordered.size(), things, error) && things.marked[0].room == 1 && things.marked[1].marks == 0 && things.marked[2].marks == 1);
			// (No close-ups, no marks: read.)
			std::vector<uint8_t> bare = five;
			bare[3] = '8'; put(bare, {0, 0}); put16(bare, 0);
			assert(parseThings(bare.data(), bare.size(), things, error) && things.closeUps.empty() && things.marks.empty() && things.marked.empty() && things.powerId == 157);
			// (Cut short anywhere: refused whole; read as "SVO7", the film left over.)
			for (size_t less = 1; less < tv.size() - sixth; ++less) {
				std::vector<uint8_t> shorter(tv.begin(), tv.end() - less);
				assert(!parseThings(shorter.data(), shorter.size(), things, error));
			}
			std::vector<uint8_t> asSeven = tv;
			asSeven[3] = '7';
			assert(!parseThings(asSeven.data(), asSeven.size(), things, error));
			// (Refused: an event past its end, events out of order, a way past
			// four, a picture past 1 meanwhile, a mark past the marks, a film
			// with keys; marks past those a file holds, an answer's marks past
			// the marks, an answer twice; more events than a file holds.)
			for (const std::vector<uint8_t> &refused : {eight({{1400, 0, 1, "Hi"}}, 1308, 0, 2, 1, 2, {0, 1, 2}, false), eight({{168, 0, 1, "Hi"}, {66, 266, 0, ""}}, 1308, 0, 2, 1, 2, {0, 1, 2}, false),
				eight(film, 1308, 0, 4, 1, 2, {0, 1, 2}, false), eight(film, 1308, 0, 2, 2, 2, {0, 1, 2}, false), eight(film, 1308, 0, 2, 1, 2, {0, 1, 2}, true)})
				assert(!parseThings(refused.data(), refused.size(), things, error) && error == "bad close-up");
			for (const std::vector<uint8_t> &refused : {eight(film, 1308, 2, 2, 1, 2, {0, 1, 2}, false), eight(film, 1308, 0, 2, 1, PanelBridge::kMostMarksNarrow + 1, {0, 1, 2}, false), eight(film, 1308, 0, 2, 1, 1, {0, 1, 2}, false),
				eight(film, 1308, 0, 2, 1, 2, {0, 4, 2}, false)})
				assert(!parseThings(refused.data(), refused.size(), things, error) && error == "bad marks");
			// (From a review of 0248: its lead past kMostFilmLead (its thing
			// shown, taps waiting, meanwhile): refused; at the most, read. From
			// 0287 its length no bound on it: below.)
			for (int tooLong : {1309, PanelBridge::kMostFilmLead + 1, 65535}) {
				leadTicks = tooLong;
				std::vector<uint8_t> refused = eight(film, 2000, 0, 2, 1, 2, {0, 1, 2}, false);
				assert(!parseThings(refused.data(), refused.size(), things, error) && error == "bad close-up");
				refused = eight(film, 1308, 0, 2, 1, 2, {0, 1, 2}, false);
				assert(!parseThings(refused.data(), refused.size(), things, error) && error == "bad close-up");
			}
			leadTicks = PanelBridge::kMostFilmLead;
			std::vector<uint8_t> longest = eight(film, 1308, 0, 2, 1, 2, {0, 1, 2}, false);
			assert(parseThings(longest.data(), longest.size(), things, error) && things.closeUps[2].film.lead == PanelBridge::kMostFilmLead);
			leadTicks = 1308;
			longest = eight(film, 1308, 0, 2, 1, 2, {0, 1, 2}, false);
			assert(!parseThings(longest.data(), longest.size(), things, error) && error == "bad close-up");
			// (From 0287 a lead longer than a short film, within kMostFilmLead:
			// read, as Meteor Mess's high score shows a while after it is played.)
			leadTicks = 432;
			const std::vector<Ev> brief = {{66, 0, 1, "Hi"}, {300, 0, 0, ""}};
			std::vector<uint8_t> shortFilm = eight(brief, 300, 0, 2, 1, 2, {0, 1, 2}, false);
			assert(parseThings(shortFilm.data(), shortFilm.size(), things, error) && things.closeUps[2].film.lead == 432 && things.closeUps[2].film.length == 300);
			leadTicks = 126;
			std::vector<uint8_t> twice = eight(film, 1308, 0, 2, 1, 2, {0, 0, 2}, false);
			assert(!parseThings(twice.data(), twice.size(), things, error) && error == "an answer twice");
			// (As many events as a file holds: read; one more: refused.)
			std::vector<Ev> many;
			for (int k = 0; k <= PanelBridge::kMostFilmEvents; ++k) many.push_back({k, 266, k & 1, ""});
			std::vector<uint8_t> crowded = eight(many, 1308, 0, 2, 1, 2, {0, 1, 2}, false);
			assert(!parseThings(crowded.data(), crowded.size(), things, error) && error == "bad close-up");
			many.pop_back();
			crowded = eight(many, 1308, 0, 2, 1, 2, {0, 1, 2}, false);
			assert(parseThings(crowded.data(), crowded.size(), things, error) && things.closeUps[2].film.events.size() == (size_t)PanelBridge::kMostFilmEvents);
			PanelBridge::clearThings();
			assert(PanelBridge::markCount(9) == 0 && PanelBridge::closeUpCount(9) == 0);
		}
		// (From 0247, Sam & Max's: "SVO7" with one thing's answers only (no
		// second), no main power and no close-ups; one taken from its picture
		// 0, its place then in picture 1; one saying a line and giving
		// another (an other's picture 2) after setting its picture. Read whole
		// or not at all.)
		{
			std::vector<uint8_t> snm = {'S', 'V', 'O', '7'};
			put16(snm, 1); put16(snm, 20); put16(snm, 2);
			put16(snm, 205); snm.push_back(0); put16(snm, 1 << kUse | 1 << kPickUp);
			put16(snm, 209); snm.push_back(0); put16(snm, PanelBridge::kThingAway);
			put16(snm, 2);
			put16(snm, 20); put16(snm, 205); put(snm, {kUse, 0}); put16(snm, 0); put(snm, {1 | 2, 0, 5, 'M', 'i', 'n', 'e', '.'});
			put16(snm, 20); put16(snm, 205); put(snm, {kPickUp, 0}); put16(snm, 0); put(snm, {0, 2});
			put16(snm, 20); put16(snm, 209); snm.push_back(1); put16(snm, 20); put16(snm, 209); snm.push_back(2);
			put(snm, {5, 'H', 'e', 'r', 'e', '.'});
			put16(snm, 0); // (no parents)
			put16(snm, 0); put16(snm, 0); snm.push_back(0); put16(snm, 0); // (no main power)
			snm.push_back(0); // (no close-ups)
			assert(parseThings(snm.data(), snm.size(), things, error) && things.effects.size() == 2 && !things.powerId && things.unpowered.empty() && things.closeUps.empty());
			const ThingEffect *took = things.effect(20, 205, kUse, 0), *gave = things.effect(20, 205, kPickUp, 0);
			assert(took && took->taken && took->after == 1 && took->others.empty() && took->line == "Mine." && !things.effect(20, 205, kUse, 1));
			assert(gave && !gave->taken && gave->after == 0 && gave->others.size() == 2 && gave->others[0].picture == 1 && gave->others[1].picture == 2 && gave->line == "Here.");
			for (size_t cut = 1; cut < snm.size() - 4; ++cut) assert(!parseThings(snm.data(), snm.size() - cut, things, error));
			bool taken = false;
			assert(PanelBridge::loadThings(6, snm.data(), snm.size(), problem, sizeof(problem)) && PanelBridge::effectCount(6) == 2);
			assert(PanelBridge::thingEffect(6, 20, 205, kUse, 0, after, others, count, 2, said, sizeof(said), &taken) && taken && after == 1 && !count && std::string(said) == "Mine.");
			assert(PanelBridge::thingEffect(6, 20, 205, kPickUp, 0, after, others, count, 2, said, sizeof(said), &taken) && !taken && count == 2 && others[5] == 2);
			// (From 0258: read whole through the newer reader too: given, its
			// one line by the one played.)
			int afterOld = -1, flagsOld = -1, othersOld[4 * 2], countOld = -1, linesOld = -1;
			assert(PanelBridge::thingAnswer(6, 20, 205, kPickUp, 0, 0, afterOld, flagsOld, othersOld, countOld, 2, linesOld) && countOld == 2 && linesOld == 1 && !flagsOld);
			assert(othersOld[2] == 1 && !othersOld[3] && !othersOld[6] && othersOld[7] == 1);
			assert(PanelBridge::thingAnswer(6, 20, 205, kUse, 0, 0, afterOld, flagsOld, othersOld, countOld, 2, linesOld) && flagsOld == 1 && afterOld == 1 && linesOld == 1);
			PanelBridge::clearThings();
		// (From 0258, "SVO9": SVO8 with its answers whole. Sam & Max-shaped:
		// one answer from its thing's picture 3 to 4, taken, saying said3
		// lines (the one played's, Max's in his costume and colour, no one's
		// in its colour); another setting an other to its picture 3, giving
		// one from a place and one in no place (room 0), its line the one
		// played's; no marks; the two given's own inventory pictures. Every
		// version's lines and given filled; the bridge's older readers as
		// before (given: picture 2, one past 1 left out). Cut short anywhere,
		// or anything out of range: refused whole.)
		{
			auto text = [](std::vector<uint8_t> &v, const char *s) { v.push_back((uint8_t)std::strlen(s)); for (const char *c = s; *c; ++c) v.push_back((uint8_t)*c); };
			struct Said { int speaker, costume, color; const char *line; };
			struct Other { int room, id, picture, given; };
			struct Icon { int id; const char *name; int width, height, mask; };
			auto nine = [&](int flags, const std::vector<Said> &lines, const std::vector<Other> &others9, const std::vector<Icon> &icons, int iconCount = -1) {
				std::vector<uint8_t> v = {'S', 'V', 'O', '9'};
				put16(v, 1); put16(v, 20); put16(v, 2);
				put16(v, 205); v.push_back(3); put16(v, 1 << kUse | 1 << kPickUp);
				put16(v, 209); v.push_back(0); put16(v, 0);
				put16(v, 2);
				put16(v, 20); put16(v, 205); put(v, {kUse, 3}); put16(v, 0); put(v, {4, flags, 0});
				v.push_back((uint8_t)lines.size());
				for (const Said &s : lines) {
					v.push_back((uint8_t)s.speaker);
					if (s.speaker != 0 && s.speaker != 255) put16(v, s.costume);
					if (s.speaker != 0) v.push_back((uint8_t)s.color);
					text(v, s.line);
				}
				put16(v, 20); put16(v, 205); put(v, {kPickUp, 0}); put16(v, 0); put(v, {0, 0, (int)others9.size()});
				for (const Other &o : others9) { put16(v, o.room); put16(v, o.id); put(v, {o.picture, o.given}); }
				put(v, {1, 0}); text(v, "Here.");
				put16(v, 0);                                      // (no parents)
				put16(v, 0); put16(v, 0); v.push_back(0); put16(v, 0); // (no main power)
				v.push_back(0);                                   // (no close-ups)
				v.push_back(0); put16(v, 0);                      // (no marks, no answers by them)
				put16(v, iconCount >= 0 ? iconCount : (int)icons.size());
				for (const Icon &c : icons) {
					put16(v, c.id); text(v, c.name); put16(v, c.width); put16(v, c.height);
					for (int k = 0; k < c.width * c.height; ++k) v.push_back(k ? (uint8_t)c.mask : 1);
					for (int k = 0; k < c.width * c.height; ++k) put(v, {10 * k, 20, 30});
				}
				return v;
			};
			const std::vector<Said> said3 = {{0, 0, 0, "Mine."}, {3, 3, 15, "Me too!"}, {255, 0, 2, "Beep."}};
			const std::vector<Other> others9 = {{20, 209, 3, 0}, {22, 221, 0, 1}, {0, 547, 0, 1}};
			const std::vector<Icon> icons = {{547, "Plum", 3, 2, 1}, {221, "Torch", 2, 1, 0}};
			std::vector<uint8_t> whole = nine(1, said3, others9, icons);
			assert(parseThings(whole.data(), whole.size(), things, error) && things.effects.size() == 2 && things.icons.size() == 2 && !things.powerId);
			const ThingEffect *took9 = things.effect(20, 205, kUse, 3), *gave9 = things.effect(20, 205, kPickUp, 0);
			assert(took9 && took9->taken && !took9->firstGone && took9->after == 4 && took9->line == "Mine." && took9->lines.size() == 3);
			assert(took9->lines[0].speaker == kSpeakerPlayed && took9->lines[0].color == -1 && took9->lines[1].speaker == 3 && took9->lines[1].costume == 3 && took9->lines[1].color == 15 &&
				took9->lines[1].text == "Me too!" && took9->lines[2].speaker == kSpeakerNone && !took9->lines[2].costume && took9->lines[2].color == 2 && took9->lines[2].text == "Beep.");
			assert(gave9 && !gave9->taken && gave9->others.size() == 3 && gave9->others[0].picture == 3 && !gave9->others[0].given && gave9->others[1].given && gave9->others[1].room == 22 &&
				gave9->others[2].given && !gave9->others[2].room && gave9->lines.size() == 1 && gave9->line == "Here.");
			const ThingIcon *plum = things.icon(547), *torch = things.icon(221);
			assert(things.icons[0].id == 221 && plum && torch && !things.icon(209) && plum->name == "Plum" && plum->width == 3 && plum->height == 2 && plum->picture.size() == 6);
			assert(plum->picture[0] == 0xFF00141Eu && plum->picture[1] == (0xFF000000u | 10u << 16 | 20u << 8 | 30u) && torch->picture[0] >> 24 == 0xFF && !torch->picture[1]);
			// (Through the bridge: whole, its lines one by one, the given carried by
			// their icons; the older readers as before.)
			assert(PanelBridge::loadThings(6, whole.data(), whole.size(), problem, sizeof(problem)) && PanelBridge::effectCount(6) == 2);
			int after9 = -1, flags9 = -1, others4[4 * 4], count9 = -1, lines9 = -1, speaker = -1, costume = -1, color = 0;
			char line9[16];
			assert(PanelBridge::thingAnswer(6, 20, 205, kUse, 3, 0, after9, flags9, others4, count9, 4, lines9) && after9 == 4 && flags9 == 1 && !count9 && lines9 == 3);
			assert(PanelBridge::answerLine(6, 20, 205, kUse, 3, 0, 1, speaker, costume, color, line9, sizeof(line9)) && speaker == 3 && costume == 3 && color == 15 && std::string(line9) == "Me too!");
			assert(PanelBridge::answerLine(6, 20, 205, kUse, 3, 0, 2, speaker, costume, color, line9, sizeof(line9)) && speaker == PanelBridge::kSpeakerNone && color == 2);
			assert(!PanelBridge::answerLine(6, 20, 205, kUse, 3, 0, 3, speaker, costume, color, line9, sizeof(line9)) && !PanelBridge::thingAnswer(6, 20, 205, kUse, 1, 0, after9, flags9, others4, count9, 4, lines9));
			assert(PanelBridge::thingAnswer(6, 20, 205, kPickUp, 0, 0, after9, flags9, others4, count9, 4, lines9) && count9 == 3 && lines9 == 1 && !flags9);
			assert(others4[2] == 3 && !others4[3] && others4[4] == 22 && others4[5] == 221 && !others4[6] && others4[7] == 1 && !others4[8] && others4[9] == 547 && others4[11] == 1);
			assert(PanelBridge::thingAnswer(6, 20, 205, kPickUp, 0, 0, after9, flags9, others4, count9, 1, lines9) && count9 == 1); // (as many as asked)
			int others3[3 * 4];
			assert(PanelBridge::thingEffect(6, 20, 205, kPickUp, 0, after, others3, count, 4, said, sizeof(said), &taken) && count == 2 && others3[2] == 2 && !others3[3] && others3[5] == 2 && std::string(said) == "Here.");
			assert(PanelBridge::thingEffect(6, 20, 205, kUse, 3, after, others3, count, 4, said, sizeof(said), &taken) && taken && after == 4 && std::string(said) == "Mine.");
			PanelBridge::clearItems();
			char item[16];
			assert(PanelBridge::addIcon(6, 547, nullptr) && PanelBridge::itemCount() == 1 && PanelBridge::itemName(0, item, sizeof(item)) == 4 && !std::strcmp(item, "Plum"));
			assert(PanelBridge::addIcon(6, 221, "lamp") && PanelBridge::itemName(1, item, sizeof(item)) == 4 && !std::strcmp(item, "lamp"));
			assert(!PanelBridge::addIcon(6, 209, nullptr) && !PanelBridge::addIcon(7, 547, nullptr) && PanelBridge::itemCount() == 2);
			PanelBridge::clearItems();
			PanelBridge::clearThings();
			// (Every version fills lines and given: the SVO7 above, one line by
			// the one played, its picture 2 given.)
			assert(parseThings(snm.data(), snm.size(), things, error) && things.effect(20, 205, kUse, 0)->lines.size() == 1 && things.effect(20, 205, kUse, 0)->lines[0].speaker == kSpeakerPlayed &&
				things.effect(20, 205, kPickUp, 0)->others[1].given && !things.effect(20, 205, kPickUp, 0)->others[0].given && things.icons.empty());
			// (No lines, no others, no icons: read.)
			std::vector<uint8_t> bare9 = nine(0, {}, {}, {});
			assert(parseThings(bare9.data(), bare9.size(), things, error) && things.effect(20, 205, kUse, 3)->lines.empty() && things.effect(20, 205, kUse, 3)->line.empty() && things.icons.empty());
			// (Cut short anywhere: refused whole; read as SVO8: refused.)
			for (size_t cut = 1; cut < whole.size() - 4; ++cut) assert(!parseThings(whole.data(), whole.size() - cut, things, error) && things.effects.empty() && things.icons.empty());
			std::vector<uint8_t> asEight = whole;
			asEight[3] = '8';
			assert(!parseThings(asEight.data(), asEight.size(), things, error));
			// (Refused: lines past kMostLines, an empty line, flags past 7, a
			// given past 1, one given in a picture, one in no place not given;
			// an icon of no thing, none wide, wider than kMostIconSide, a mask
			// past 1, icons past kMostIcons, an icon twice.)
			std::vector<Said> many(PanelBridge::kMostLines + 1, Said{0, 0, 0, "x"});
			std::vector<uint8_t> lots = nine(1, many, others9, icons);
			assert(!parseThings(lots.data(), lots.size(), things, error) && error == "too many lines" && things.effects.empty());
			many.pop_back();
			lots = nine(1, many, others9, icons);
			assert(parseThings(lots.data(), lots.size(), things, error) && things.effect(20, 205, kUse, 3)->lines.size() == (size_t)PanelBridge::kMostLines);
			for (const std::vector<uint8_t> &refused : {nine(1, {{0, 0, 0, ""}}, others9, icons), nine(8, said3, others9, icons), nine(1, said3, {{22, 221, 0, 2}}, icons),
				nine(1, said3, {{22, 221, 1, 1}}, icons), nine(1, said3, {{0, 209, 1, 0}}, icons)})
				assert(!parseThings(refused.data(), refused.size(), things, error) && error == "bad effect" && things.effects.empty());
			for (const std::vector<uint8_t> &refused : {nine(1, said3, others9, {{0, "None", 1, 1, 0}}), nine(1, said3, others9, {{547, "Flat", 0, 1, 0}}),
				nine(1, said3, others9, {{547, "Wide", PanelBridge::kMostIconSide + 1, 1, 0}}), nine(1, said3, others9, {{547, "Odd", 2, 2, 2}}),
				nine(1, said3, others9, {}, PanelBridge::kMostIcons + 1)})
				assert(!parseThings(refused.data(), refused.size(), things, error) && error == "bad icons" && things.icons.empty());
			std::vector<uint8_t> twice9 = nine(1, said3, others9, {{547, "Plum", 1, 1, 0}, {547, "Plum", 1, 1, 0}});
			assert(!parseThings(twice9.data(), twice9.size(), things, error) && error == "an icon twice");
			std::vector<uint8_t> biggest = nine(1, said3, others9, {{547, "Big", PanelBridge::kMostIconSide, PanelBridge::kMostIconSide, 1}});
			assert(parseThings(biggest.data(), biggest.size(), things, error) && things.icon(547)->picture.size() == (size_t)(PanelBridge::kMostIconSide * PanelBridge::kMostIconSide));
			// (From 0267, "SVOA": SVO9 whose answers say what they make
			// touchable or untouchable. The first answer leaves its thing
			// untouchable (flags bit 3, not taken); the second shows 209 in its
			// picture 3 and makes it touchable, makes 210 untouchable and only
			// that (its picture as it was, 1), gives two. Read whole; through
			// the bridge: the older readers leave out one only made so,
			// answerTouches has each and the thing itself's, thingsTouch says
			// the file says so (an SVO9's does not). The same bits in an SVO9:
			// refused. Cut short anywhere, or out of range (both bits, with
			// given or taken, only that with neither, past their bits): refused
			// whole.)
			auto tenth = [&](int flags, const std::vector<Other> &others10) {
				std::vector<uint8_t> v = nine(flags, said3, others10, icons);
				v[3] = 'A';
				return v;
			};
			const std::vector<Other> others10 = {{20, 209, 3, 2}, {20, 210, 1, 4 | 8}, {22, 221, 0, 1}, {0, 547, 0, 1}};
			std::vector<uint8_t> ten = tenth(8, others10);
			assert(parseThings(ten.data(), ten.size(), things, error) && things.touches && things.effects.size() == 2 && things.icons.size() == 2);
			const ThingEffect *self10 = things.effect(20, 205, kUse, 3), *shown10 = things.effect(20, 205, kPickUp, 0);
			assert(self10 && self10->touch == PanelBridge::kMadeUntouchable && !self10->taken && self10->after == 4 && self10->lines.size() == 3);
			assert(shown10 && !shown10->touch && shown10->others.size() == 4 && shown10->others[0].touch == PanelBridge::kMadeTouchable && !shown10->others[0].touchOnly &&
				shown10->others[0].picture == 3 && !shown10->others[0].given && shown10->others[1].touch == PanelBridge::kMadeUntouchable && shown10->others[1].touchOnly &&
				shown10->others[1].picture == 1 && shown10->others[2].given && !shown10->others[2].touch && shown10->others[3].given && !shown10->others[3].room);
			assert(parseThings(whole.data(), whole.size(), things, error) && !things.touches && !things.effect(20, 205, kUse, 3)->touch && !things.effect(20, 205, kPickUp, 0)->others[0].touch);
			assert(PanelBridge::loadThings(6, ten.data(), ten.size(), problem, sizeof(problem)) && PanelBridge::thingsTouch(6) && !PanelBridge::thingsTouch(7));
			int touched10[3 * 4], count10 = -1, self = -1;
			assert(PanelBridge::answerTouches(6, 20, 205, kPickUp, 0, 0, touched10, count10, 4, self) && count10 == 2 && !self);
			assert(touched10[0] == 20 && touched10[1] == 209 && touched10[2] == PanelBridge::kMadeTouchable && touched10[3] == 20 && touched10[4] == 210 && touched10[5] == PanelBridge::kMadeUntouchable);
			assert(PanelBridge::answerTouches(6, 20, 205, kPickUp, 0, 0, touched10, count10, 1, self) && count10 == 1); // (as many as asked)
			assert(PanelBridge::answerTouches(6, 20, 205, kUse, 3, 0, touched10, count10, 4, self) && !count10 && self == PanelBridge::kMadeUntouchable);
			assert(!PanelBridge::answerTouches(6, 20, 205, kUse, 0, 0, touched10, count10, 4, self) && !count10 && !self);
			assert(PanelBridge::thingAnswer(6, 20, 205, kPickUp, 0, 0, after9, flags9, others4, count9, 4, lines9) && count9 == 3 && others4[1] == 209 && others4[2] == 3 && !others4[3] &&
				others4[5] == 221 && others4[7] == 1 && others4[9] == 547 && !flags9);
			assert(PanelBridge::thingAnswer(6, 20, 205, kUse, 3, 0, after9, flags9, others4, count9, 4, lines9) && flags9 == 0 && after9 == 4);
			assert(PanelBridge::thingEffect(6, 20, 205, kPickUp, 0, after, others3, count, 4, said, sizeof(said), &taken) && count == 2 && others3[1] == 221 && others3[2] == 2 && others3[4] == 547);
			int flags10 = -1;
			assert(PanelBridge::pairEffect(6, 20, 205, kPickUp, 0, 0, after, others3, count, 4, said, sizeof(said), flags10) && count == 2 && others3[1] == 221);
			assert(PanelBridge::loadThings(6, whole.data(), whole.size(), problem, sizeof(problem)) && !PanelBridge::thingsTouch(6) &&
				PanelBridge::answerTouches(6, 20, 205, kPickUp, 0, 0, touched10, count10, 4, self) && !count10 && !self);
			PanelBridge::clearThings();
			assert(!PanelBridge::thingsTouch(6));
			std::vector<uint8_t> asNine = ten;
			asNine[3] = '9';
			assert(!parseThings(asNine.data(), asNine.size(), things, error) && error == "bad effect" && things.effects.empty() && !things.touches);
			std::vector<uint8_t> selfOnly = tenth(16, {{20, 209, 3, 0}});
			assert(parseThings(selfOnly.data(), selfOnly.size(), things, error) && things.touches && things.effect(20, 205, kUse, 3)->touch == PanelBridge::kMadeTouchable &&
				!things.effect(20, 205, kPickUp, 0)->others[0].touch);
			for (size_t cut = 1; cut < ten.size() - 4; ++cut) assert(!parseThings(ten.data(), ten.size() - cut, things, error) && things.effects.empty() && !things.touches);
			for (const std::vector<uint8_t> &refused : {tenth(24, others10), tenth(8 | 1, others10), tenth(16 | 1, others10), tenth(32, others10), tenth(8, {{20, 209, 3, 2 | 4}}),
				tenth(8, {{22, 221, 0, 1 | 2}}), tenth(8, {{22, 221, 0, 1 | 4 | 8}}), tenth(8, {{20, 209, 3, 8}}), tenth(8, {{20, 209, 3, 16 | 2}}), tenth(8, {{0, 209, 3, 2}})})
				assert(!parseThings(refused.data(), refused.size(), things, error) && error == "bad effect" && things.effects.empty() && !things.touches);
			// (From 0278, the same "SVOA": an other's byte 16 alone, a verb the
			// answer hands on to that thing, its picture byte the verb's kind.
			// The second answer hands Open on to 211, then Pick up to 209, after
			// what it shows, touches and gives: read whole; answerHands has them
			// in order (as many as asked; none for an answer handing nothing on,
			// nor for one not there); the older readers and answerTouches leave
			// them out. In an SVO9, or out of range (kind 0 or past 31, in no
			// place, with another bit): refused whole.)
			const std::vector<Other> others11 = {{20, 209, 3, 2}, {22, 221, 0, 1}, {20, 211, kOpen, 16}, {20, 209, kPickUp, 16}};
			std::vector<uint8_t> handing = tenth(8, others11);
			assert(parseThings(handing.data(), handing.size(), things, error) && things.touches && things.effects.size() == 2);
			const ThingEffect *hands11 = things.effect(20, 205, kPickUp, 0);
			assert(hands11 && hands11->others.size() == 4 && hands11->others[2].handed == kOpen && hands11->others[2].id == 211 && hands11->others[2].room == 20 &&
				!hands11->others[2].touch && !hands11->others[2].given && !hands11->others[2].touchOnly && hands11->others[3].handed == kPickUp && hands11->others[3].id == 209 &&
				!hands11->others[0].handed && !hands11->others[1].handed);
			assert(PanelBridge::loadThings(6, handing.data(), handing.size(), problem, sizeof(problem)));
			int hands11Out[3 * 4];
			assert(PanelBridge::answerHands(6, 20, 205, kPickUp, 0, 0, hands11Out, 4) == 2 && hands11Out[0] == 20 && hands11Out[1] == 211 && hands11Out[2] == kOpen &&
				hands11Out[3] == 20 && hands11Out[4] == 209 && hands11Out[5] == kPickUp);
			assert(PanelBridge::answerHands(6, 20, 205, kPickUp, 0, 0, hands11Out, 1) == 1 && hands11Out[1] == 211); // (as many as asked)
			assert(!PanelBridge::answerHands(6, 20, 205, kUse, 3, 0, hands11Out, 4) && !PanelBridge::answerHands(6, 20, 205, kUse, 0, 0, hands11Out, 4) &&
				!PanelBridge::answerHands(7, 20, 205, kPickUp, 0, 0, hands11Out, 4));
			assert(PanelBridge::thingEffect(6, 20, 205, kPickUp, 0, after, others3, count, 4, said, sizeof(said), &taken) && count == 1 && others3[1] == 221 && others3[2] == 2);
			assert(PanelBridge::pairEffect(6, 20, 205, kPickUp, 0, 0, after, others3, count, 4, said, sizeof(said), flags10) && count == 1 && others3[1] == 221);
			assert(PanelBridge::thingAnswer(6, 20, 205, kPickUp, 0, 0, after9, flags9, others4, count9, 4, lines9) && count9 == 2 && others4[1] == 209 && others4[2] == 3 && others4[5] == 221);
			assert(PanelBridge::answerTouches(6, 20, 205, kPickUp, 0, 0, touched10, count10, 4, self) && count10 == 1 && touched10[1] == 209 && touched10[2] == PanelBridge::kMadeTouchable);
			PanelBridge::clearThings();
			std::vector<uint8_t> handingNine = handing;
			handingNine[3] = '9';
			assert(!parseThings(handingNine.data(), handingNine.size(), things, error) && error == "bad effect" && things.effects.empty());
			for (size_t cut = 1; cut < handing.size() - 4; ++cut) assert(!parseThings(handing.data(), handing.size() - cut, things, error) && things.effects.empty());
			for (const std::vector<uint8_t> &refused : {tenth(8, {{20, 211, 0, 16}}), tenth(8, {{20, 211, 32, 16}}), tenth(8, {{0, 211, kOpen, 16}}), tenth(8, {{20, 211, kOpen, 16 | 1}}),
				tenth(8, {{20, 211, kOpen, 16 | 4}}), tenth(8, {{20, 211, kOpen, 16 | 8}})})
				assert(!parseThings(refused.data(), refused.size(), things, error) && error == "bad effect" && things.effects.empty());
			// (From 0282, "SVOB": all SVOA has, then the answers played with a
			// value kept. 205 turned on from 0 with nothing wanted, played with
			// 25: it shows 209 in its picture 3, touchable, says a line, leaves
			// 157 at 25 and has two later steps (300 ticks after: 209 in its
			// picture 1; 72300, past a u16: 205 in 0, made untouchable); with
			// 191 wanted, played with 0: nothing. Written out of order, read in
			// order; through the bridge by its key (thingAnswer, answerLine,
			// answerTouches, answerHands; valueLeaves and valueLater as many as
			// asked); none for another key, another game or an SVOA; the usual
			// answers as before. Cut short anywhere, read as an SVOA (bytes past
			// its end), or out of range (more answers, values or steps than its
			// limits, a variable 0, a step in no place or past kMostLaterTicks or
			// before the one before it, a touch past 2, a kind 0, a key twice):
			// refused whole; a step at kMostLaterTicks read.)
			struct Step { int tick, room, id, picture, touch; };
			struct Valued { int kind, from, need, value; std::vector<Other> others; const char *line; std::vector<std::pair<int, int> > leaves; std::vector<Step> later; };
			auto eleventh = [&](const std::vector<Valued> &values, int valueCount = -1) {
				std::vector<uint8_t> v = tenth(8, others10);
				v[3] = 'B';
				put16(v, valueCount >= 0 ? valueCount : (int)values.size());
				for (const Valued &a : values) {
					put16(v, 20); put16(v, 205); put(v, {a.kind, a.from}); put16(v, 0); put16(v, a.need); put16(v, a.value);
					put(v, {1, 0, (int)a.others.size()});
					for (const Other &o : a.others) { put16(v, o.room); put16(v, o.id); put(v, {o.picture, o.given}); }
					v.push_back(*a.line ? 1 : 0);
					if (*a.line) { v.push_back(0); text(v, a.line); }
					v.push_back((uint8_t)a.leaves.size());
					for (const std::pair<int, int> &l : a.leaves) { put16(v, l.first); put16(v, l.second); }
					v.push_back((uint8_t)a.later.size());
					for (const Step &st : a.later) { put16(v, st.tick & 0xFFFF); put16(v, st.tick >> 16); put16(v, st.room); put16(v, st.id); put(v, {st.picture, st.touch}); }
				}
				return v;
			};
			const Valued played = {kTurnOn, 0, 0, 25, {{20, 209, 3, 2}}, "Plays.", {{157, 25}}, {{300, 20, 209, 1, 0}, {72300, 20, 205, 0, 2}}};
			const Valued quiet = {kTurnOn, 0, 191, 0, {}, "", {}, {}};
			std::vector<uint8_t> valuing = eleventh({quiet, played});
			assert(parseThings(valuing.data(), valuing.size(), things, error) && things.touches && things.effects.size() == 2 && things.icons.size() == 2 && things.valued.size() == 2);
			const ValueAnswer *played11 = things.value(20, 205, kTurnOn, 0, 0, 0, 25);
			assert(played11 && played11 == &things.valued[0] && played11->answer.after == 1 && played11->answer.others.size() == 1 && played11->answer.others[0].id == 209 &&
				played11->answer.others[0].picture == 3 && played11->answer.others[0].touch == PanelBridge::kMadeTouchable && played11->answer.line == "Plays." &&
				played11->leaves.size() == 1 && played11->leaves[0].first == 157 && played11->leaves[0].second == 25 && played11->later.size() == 2 && played11->later[0].tick == 300 &&
				played11->later[0].id == 209 && played11->later[0].picture == 1 && !played11->later[0].touch && played11->later[1].tick == 72300 && played11->later[1].id == 205 &&
				played11->later[1].touch == PanelBridge::kMadeUntouchable);
			assert(things.value(20, 205, kTurnOn, 0, 0, 191, 0) && !things.value(20, 205, kTurnOn, 0, 0, 0, 0) && !things.value(20, 205, kTurnOn, 1, 0, 0, 25) &&
				!things.value(20, 205, kPickUp, 0, 0, 0, 25) && things.effect(20, 205, kPickUp, 0)->others.size() == 4);
			assert(PanelBridge::loadThings(6, valuing.data(), valuing.size(), problem, sizeof(problem)));
			const int key11[2] = {0, 25};
			int leaves11[2 * 4], later11[5 * 4], speaker11, costume11, color11;
			assert(PanelBridge::valueAnswered(6, 20, 205, kTurnOn, 0, 0, 0, 25) && PanelBridge::valueAnswered(6, 20, 205, kTurnOn, 0, 0, 191, 0) &&
				!PanelBridge::valueAnswered(6, 20, 205, kTurnOn, 0, 0, 0, 0) && !PanelBridge::valueAnswered(7, 20, 205, kTurnOn, 0, 0, 0, 25));
			assert(PanelBridge::thingAnswer(6, 20, 205, kTurnOn, 0, 0, after9, flags9, others4, count9, 4, lines9, key11) && after9 == 1 && !flags9 && count9 == 1 && others4[1] == 209 &&
				others4[2] == 3 && !others4[3] && lines9 == 1);
			assert(PanelBridge::answerLine(6, 20, 205, kTurnOn, 0, 0, 0, speaker11, costume11, color11, said, sizeof(said), key11) && std::string(said) == "Plays." && speaker11 == kSpeakerPlayed);
			assert(PanelBridge::answerTouches(6, 20, 205, kTurnOn, 0, 0, touched10, count10, 4, self, key11) && count10 == 1 && touched10[1] == 209 && touched10[2] == PanelBridge::kMadeTouchable && !self);
			assert(!PanelBridge::answerHands(6, 20, 205, kTurnOn, 0, 0, hands11Out, 4, key11));
			assert(PanelBridge::valueLeaves(6, 20, 205, kTurnOn, 0, 0, 0, 25, leaves11, 4) == 1 && leaves11[0] == 157 && leaves11[1] == 25 && !PanelBridge::valueLeaves(6, 20, 205, kTurnOn, 0, 0, 0, 25, leaves11, 0));
			assert(PanelBridge::valueLater(6, 20, 205, kTurnOn, 0, 0, 0, 25, later11, 4) == 2 && later11[0] == 300 && later11[1] == 20 && later11[2] == 209 && later11[3] == 1 && !later11[4] &&
				later11[5] == 72300 && later11[7] == 205 && !later11[8] && later11[9] == PanelBridge::kMadeUntouchable && PanelBridge::valueLater(6, 20, 205, kTurnOn, 0, 0, 0, 25, later11, 1) == 1);
			assert(!PanelBridge::valueLeaves(6, 20, 205, kTurnOn, 0, 0, 191, 0, leaves11, 4) && !PanelBridge::valueLater(6, 20, 205, kTurnOn, 0, 0, 191, 0, later11, 4) &&
				!PanelBridge::valueLater(6, 20, 205, kTurnOn, 0, 0, 0, 44, later11, 4));
			assert(!PanelBridge::thingAnswer(6, 20, 205, kTurnOn, 0, 0, after9, flags9, others4, count9, 4, lines9) &&
				PanelBridge::thingAnswer(6, 20, 205, kPickUp, 0, 0, after9, flags9, others4, count9, 4, lines9) && count9 == 3); // (the usual answers as before)
			assert(PanelBridge::loadThings(6, ten.data(), ten.size(), problem, sizeof(problem)) && !PanelBridge::valueAnswered(6, 20, 205, kTurnOn, 0, 0, 0, 25) &&
				!PanelBridge::thingAnswer(6, 20, 205, kTurnOn, 0, 0, after9, flags9, others4, count9, 4, lines9, key11));
			PanelBridge::clearThings();
			for (size_t cut = 1; cut < valuing.size() - 4; ++cut) assert(!parseThings(valuing.data(), valuing.size() - cut, things, error) && things.valued.empty() && things.effects.empty());
			std::vector<uint8_t> valuingA = valuing;
			valuingA[3] = 'A';
			assert(!parseThings(valuingA.data(), valuingA.size(), things, error) && error == "truncated things file" && things.effects.empty());
			Valued manyLeaves = played, manySteps = played, noVar = played, noPlace = played, tooLate = played, backwards = played, touchy = played, noKind = played;
			manyLeaves.leaves.assign(PanelBridge::kMostLeaves + 1, std::make_pair(157, 25));
			manySteps.later.assign(PanelBridge::kMostLaterSteps + 1, Step{300, 20, 209, 1, 0});
			noVar.leaves[0].first = 0;
			noPlace.later[0].room = 0;
			tooLate.later[1].tick = PanelBridge::kMostLaterTicks + 1;
			backwards.later[1].tick = 299;
			touchy.later[0].touch = 3;
			noKind.kind = 0;
			for (const std::vector<uint8_t> &refused : {eleventh({played}, PanelBridge::kMostValued + 1), eleventh({manyLeaves}), eleventh({manySteps}), eleventh({noVar}), eleventh({noPlace}),
				eleventh({tooLate}), eleventh({backwards}), eleventh({touchy}), eleventh({noKind})})
				assert(!parseThings(refused.data(), refused.size(), things, error) && error == "bad values" && things.valued.empty() && things.effects.empty());
			std::vector<uint8_t> twice11 = eleventh({played, quiet, played});
			assert(!parseThings(twice11.data(), twice11.size(), things, error) && error == "an answer twice" && things.valued.empty());
			Valued latest = played;
			latest.later[1].tick = PanelBridge::kMostLaterTicks;
			std::vector<uint8_t> latestFile = eleventh({latest});
			assert(parseThings(latestFile.data(), latestFile.size(), things, error) && things.valued.size() == 1 && things.valued[0].later[1].tick == PanelBridge::kMostLaterTicks);
			// (From 0312 a kind below 64: Loom's drafts, kWorldVerbDraft (32) and
			// its index, backwards 16 more, read by their key; 64 refused whole.
			// Before, any past 31: Loom's sky's answers with a value kept.)
			Valued drafted = played, lastDraft = played, pastDrafts = played;
			drafted.kind = 32; lastDraft.kind = 63; pastDrafts.kind = 64;
			std::vector<uint8_t> draftFile = eleventh({lastDraft, drafted}), pastFile = eleventh({pastDrafts});
			assert(parseThings(draftFile.data(), draftFile.size(), things, error) && things.valued.size() == 2 && things.value(20, 205, 32, 0, 0, 0, 25) &&
				things.value(20, 205, 63, 0, 0, 0, 25) && !things.value(20, 205, 48, 0, 0, 0, 25) && things.value(20, 205, 32, 0, 0, 0, 25)->leaves.size() == 1);
			assert(!parseThings(pastFile.data(), pastFile.size(), things, error) && error == "bad values" && things.valued.empty() && things.effects.empty());
			// (From 0283, the same "SVOA": an other's byte 32 alone, the place
			// the answer takes the one played to (its room), their x there (its
			// object) and the way they face (its picture, 0 to 3); 64 alone, the
			// same place and their y. The second answer goes to room 31, at 140,
			// 118, facing right, after what it shows and gives (the two in any
			// order among its others): read into the effect, never its others;
			// answerGoes has it (none for an answer going nowhere, nor one not
			// there); the older readers, answerTouches and answerHands leave it
			// out. In an SVO9, cut short, or out of range (one without the
			// other, either twice, two places, no place, a way past 3, a y with
			// a picture, with another bit): refused whole.)
			const std::vector<Other> others12 = {{20, 209, 3, 2}, {31, 140, 1, 32}, {22, 221, 0, 1}, {31, 118, 0, 64}};
			std::vector<uint8_t> going = tenth(8, others12);
			assert(parseThings(going.data(), going.size(), things, error) && things.effects.size() == 2);
			const ThingEffect *goes12 = things.effect(20, 205, kPickUp, 0), *stays12 = things.effect(20, 205, kUse, 3);
			assert(goes12 && goes12->goes == 31 && goes12->goesX == 140 && goes12->goesY == 118 && goes12->goesFacing == 1 && goes12->others.size() == 2 &&
				goes12->others[0].id == 209 && goes12->others[1].id == 221 && goes12->others[1].given);
			assert(stays12 && !stays12->goes && !stays12->goesX && !stays12->goesY && !stays12->goesFacing);
			assert(PanelBridge::loadThings(6, going.data(), going.size(), problem, sizeof(problem)));
			int place12 = -1, x12 = -1, y12 = -1, facing12 = -1;
			assert(PanelBridge::answerGoes(6, 20, 205, kPickUp, 0, 0, place12, x12, y12, facing12) && place12 == 31 && x12 == 140 && y12 == 118 && facing12 == 1);
			assert(!PanelBridge::answerGoes(6, 20, 205, kUse, 3, 0, place12, x12, y12, facing12) && !PanelBridge::answerGoes(6, 20, 205, kUse, 0, 0, place12, x12, y12, facing12) &&
				!PanelBridge::answerGoes(7, 20, 205, kPickUp, 0, 0, place12, x12, y12, facing12));
			assert(PanelBridge::thingAnswer(6, 20, 205, kPickUp, 0, 0, after9, flags9, others4, count9, 4, lines9) && count9 == 2 && others4[1] == 209 && others4[5] == 221);
			assert(PanelBridge::thingEffect(6, 20, 205, kPickUp, 0, after, others3, count, 4, said, sizeof(said), &taken) && count == 1 && others3[1] == 221 && others3[2] == 2);
			assert(PanelBridge::pairEffect(6, 20, 205, kPickUp, 0, 0, after, others3, count, 4, said, sizeof(said), flags10) && count == 1 && others3[1] == 221);
			assert(PanelBridge::answerTouches(6, 20, 205, kPickUp, 0, 0, touched10, count10, 4, self) && count10 == 1 && touched10[1] == 209);
			assert(!PanelBridge::answerHands(6, 20, 205, kPickUp, 0, 0, hands11Out, 4));
			PanelBridge::clearThings();
			assert(!PanelBridge::answerGoes(6, 20, 205, kPickUp, 0, 0, place12, x12, y12, facing12));
			std::vector<uint8_t> goingNine = going;
			goingNine[3] = '9';
			assert(!parseThings(goingNine.data(), goingNine.size(), things, error) && error == "bad effect" && things.effects.empty());
			for (size_t cut = 1; cut < going.size() - 4; ++cut) assert(!parseThings(going.data(), going.size() - cut, things, error) && things.effects.empty());
			for (const std::vector<uint8_t> &refused : {tenth(8, {{31, 140, 1, 32}}), tenth(8, {{31, 118, 0, 64}}), tenth(8, {{31, 140, 1, 32}, {31, 141, 1, 32}, {31, 118, 0, 64}}),
				tenth(8, {{31, 140, 1, 32}, {31, 118, 0, 64}, {31, 119, 0, 64}}), tenth(8, {{31, 140, 1, 32}, {32, 118, 0, 64}}), tenth(8, {{0, 140, 1, 32}, {0, 118, 0, 64}}),
				tenth(8, {{31, 140, 4, 32}, {31, 118, 0, 64}}), tenth(8, {{31, 140, 1, 32}, {31, 118, 1, 64}}), tenth(8, {{31, 140, 1, 32 | 1}, {31, 118, 0, 64}}),
				tenth(8, {{31, 140, 1, 32}, {31, 118, 0, 64 | 2}}), tenth(8, {{31, 140, 1, 32 | 64}, {31, 118, 0, 64}})})
				assert(!parseThings(refused.data(), refused.size(), things, error) && error == "bad effect" && things.effects.empty());
			// (From 0292 an answer of two that takes the one played elsewhere,
			// its second a thing (Monkey Island's troll given the red herring;
			// the herring picked up while the seagull is away is one of two
			// likewise, the plank its second): read with where it goes, found
			// by its second only, the answer of one without it going nowhere.)
			std::vector<uint8_t> goingWith = going;
			const uint8_t second12[] = {20, 0, 205, 0, (uint8_t)kPickUp, 0, 0, 0};
			size_t at12 = 0;
			while (at12 + sizeof(second12) <= goingWith.size() && memcmp(&goingWith[at12], second12, sizeof(second12))) ++at12;
			assert(at12 + sizeof(second12) <= goingWith.size());
			goingWith[at12 + 6] = 902 & 0xFF; goingWith[at12 + 7] = 902 >> 8;
			assert(parseThings(goingWith.data(), goingWith.size(), things, error) && things.effects.size() == 2 && things.effect(20, 205, kPickUp, 0, 902) &&
				things.effect(20, 205, kPickUp, 0, 902)->goes == 31 && !things.effect(20, 205, kPickUp, 0, 0));
			assert(PanelBridge::loadThings(6, goingWith.data(), goingWith.size(), problem, sizeof(problem)));
			place12 = x12 = y12 = facing12 = -1;
			assert(PanelBridge::answerGoes(6, 20, 205, kPickUp, 0, 902, place12, x12, y12, facing12) && place12 == 31 && x12 == 140 && y12 == 118 && facing12 == 1);
			assert(!PanelBridge::answerGoes(6, 20, 205, kPickUp, 0, 0, place12, x12, y12, facing12) && !PanelBridge::answerGoes(6, 20, 205, kPickUp, 0, 901, place12, x12, y12, facing12));
			assert(PanelBridge::thingAnswer(6, 20, 205, kPickUp, 0, 902, after9, flags9, others4, count9, 4, lines9) && count9 == 2 && others4[1] == 209);
			PanelBridge::clearThings();
			// (From 0283 in an "SVOB" likewise: an answer played with a value
			// kept read with where it takes the one played, through the bridge
			// by its key only; one without its y refused whole.)
			Valued goesValued = played;
			goesValued.others = {{20, 209, 3, 2}, {31, 140, 1, 32}, {31, 118, 0, 64}};
			std::vector<uint8_t> goingValued = eleventh({goesValued});
			assert(parseThings(goingValued.data(), goingValued.size(), things, error) && things.valued.size() == 1 && things.valued[0].answer.goes == 31 &&
				things.valued[0].answer.goesX == 140 && things.valued[0].answer.goesY == 118 && things.valued[0].answer.goesFacing == 1 && things.valued[0].answer.others.size() == 1);
			assert(PanelBridge::loadThings(6, goingValued.data(), goingValued.size(), problem, sizeof(problem)));
			place12 = x12 = y12 = facing12 = -1;
			assert(PanelBridge::answerGoes(6, 20, 205, kTurnOn, 0, 0, place12, x12, y12, facing12, key11) && place12 == 31 && x12 == 140 && y12 == 118 && facing12 == 1);
			assert(!PanelBridge::answerGoes(6, 20, 205, kTurnOn, 0, 0, place12, x12, y12, facing12) && !PanelBridge::answerGoes(6, 20, 205, kPickUp, 0, 0, place12, x12, y12, facing12, key11));
			assert(PanelBridge::thingAnswer(6, 20, 205, kTurnOn, 0, 0, after9, flags9, others4, count9, 4, lines9, key11) && count9 == 1 && others4[1] == 209);
			PanelBridge::clearThings();
			goesValued.others.pop_back();
			std::vector<uint8_t> halfValued = eleventh({goesValued});
			assert(!parseThings(halfValued.data(), halfValued.size(), things, error) && error == "bad effect" && things.valued.empty() && things.effects.empty());
			// (From 0377 in an "SVOB" too: the things an answer takes from the
			// one played (an other's byte 128 alone, room 0, picture 0), read
			// into the answer in order, through the bridge by its key only; in
			// a place, in a picture or twice: refused whole.)
			Valued takesValued = played;
			takesValued.others = {{20, 209, 3, 2}, {0, 403, 0, 128}, {0, 359, 0, 128}};
			std::vector<uint8_t> takingValued = eleventh({takesValued});
			assert(parseThings(takingValued.data(), takingValued.size(), things, error) && things.valued.size() == 1 && things.valued[0].answer.others.size() == 1 &&
				things.valued[0].answer.takes == std::vector<int>({403, 359}) && !things.valued[0].answer.goes);
			assert(PanelBridge::loadThings(6, takingValued.data(), takingValued.size(), problem, sizeof(problem)));
			int takes12[4] = {0, 0, 0, 0};
			assert(PanelBridge::answerTakes(6, 20, 205, kTurnOn, 0, 0, takes12, 4, key11) == 2 && takes12[0] == 403 && takes12[1] == 359);
			assert(PanelBridge::answerTakes(6, 20, 205, kTurnOn, 0, 0, takes12, 1, key11) == 1 && !PanelBridge::answerTakes(6, 20, 205, kTurnOn, 0, 0, takes12, 4));
			assert(PanelBridge::thingAnswer(6, 20, 205, kTurnOn, 0, 0, after9, flags9, others4, count9, 4, lines9, key11) && count9 == 1 && others4[1] == 209);
			PanelBridge::clearThings();
			for (const std::vector<Other> &bad : {std::vector<Other>{{20, 209, 3, 2}, {20, 403, 0, 128}}, std::vector<Other>{{0, 403, 1, 128}}, std::vector<Other>{{0, 403, 0, 128}, {0, 403, 0, 128}}, std::vector<Other>{{0, 0, 0, 128}}}) {
				takesValued.others = bad;
				std::vector<uint8_t> refused = eleventh({takesValued});
				assert(!parseThings(refused.data(), refused.size(), things, error) && error == "bad effect" && things.valued.empty());
			}
			// (From 0286, "SVOC": all SVOB has, a later step of object 0 a line,
			// then where the one played's feet must be for it (x0, x1) and the
			// line. 205 turned on with 25: its later steps 300 (209 in its
			// picture 1), 420 a line from 272 to 367, 72300 (205 in 0); read in
			// order; through the bridge (valueLater lists it with object 0,
			// valueLaterLine has its bounds and line, none for a step that is
			// no line, past the steps, another key or game). A value read with
			// marks set (its high byte) is a key like another. In an SVOB, cut
			// short, or out of range (an empty line, a picture or a touch, x0
			// past x1): refused whole.)
			struct LineStep { int tick, room, id, picture, touch, x0, x1; const char *line; };
			auto twelfth = [&](const std::vector<LineStep> &steps, int value = 25, char tag = 'C') {
				std::vector<uint8_t> v = tenth(8, others10);
				v[3] = tag;
				put16(v, 1);
				put16(v, 20); put16(v, 205); put(v, {kTurnOn, 0}); put16(v, 0); put16(v, 0); put16(v, value);
				put(v, {1, 0, 0});
				v.push_back(0);
				v.push_back(0);
				v.push_back((uint8_t)steps.size());
				for (const LineStep &st : steps) {
					put16(v, st.tick & 0xFFFF); put16(v, st.tick >> 16); put16(v, st.room); put16(v, st.id); put(v, {st.picture, st.touch});
					if (!st.id) { put16(v, st.x0); put16(v, st.x1); text(v, st.line); }
				}
				return v;
			};
			const std::vector<LineStep> lineSteps = {{300, 20, 209, 1, 0, 0, 0, ""}, {420, 3, 0, 0, 0, 272, 367, "Look out!"}, {72300, 20, 205, 0, 2, 0, 0, ""}};
			std::vector<uint8_t> lining = twelfth(lineSteps);
			assert(parseThings(lining.data(), lining.size(), things, error) && things.valued.size() == 1 && things.valued[0].later.size() == 3 && things.valued[0].later[1].id == 0 &&
				things.valued[0].later[1].x0 == 272 && things.valued[0].later[1].x1 == 367 && things.valued[0].later[1].line == "Look out!" && things.valued[0].later[1].tick == 420 &&
				things.valued[0].later[2].id == 205 && things.valued[0].later[0].line.empty());
			assert(PanelBridge::loadThings(6, lining.data(), lining.size(), problem, sizeof(problem)));
			int later12[5 * 4], x0 = -1, x1 = -1;
			char line12[32];
			assert(PanelBridge::valueLater(6, 20, 205, kTurnOn, 0, 0, 0, 25, later12, 4) == 3 && later12[5] == 420 && later12[6] == 3 && !later12[7]);
			assert(PanelBridge::valueLaterLine(6, 20, 205, kTurnOn, 0, 0, 0, 25, 1, x0, x1, line12, sizeof(line12)) && x0 == 272 && x1 == 367 && std::string(line12) == "Look out!");
			assert(!PanelBridge::valueLaterLine(6, 20, 205, kTurnOn, 0, 0, 0, 25, 0, x0, x1, line12, sizeof(line12)) && !PanelBridge::valueLaterLine(6, 20, 205, kTurnOn, 0, 0, 0, 25, 3, x0, x1, line12, sizeof(line12)) &&
				!PanelBridge::valueLaterLine(6, 20, 205, kTurnOn, 0, 0, 0, 44, 1, x0, x1, line12, sizeof(line12)) && !PanelBridge::valueLaterLine(7, 20, 205, kTurnOn, 0, 0, 0, 25, 1, x0, x1, line12, sizeof(line12)));
			assert(PanelBridge::valueLaterLine(6, 20, 205, kTurnOn, 0, 0, 0, 25, 1, x0, x1, line12, 5) && std::string(line12) == "Look");
			PanelBridge::clearThings();
			std::vector<uint8_t> marked12 = twelfth({{300, 20, 209, 1, 0, 0, 0, ""}}, 2 | 0x50 << 8);
			assert(parseThings(marked12.data(), marked12.size(), things, error) && things.value(20, 205, kTurnOn, 0, 0, 0, 2 | 0x50 << 8) && !things.value(20, 205, kTurnOn, 0, 0, 0, 2));
			for (size_t cut = 1; cut < lining.size() - 4; ++cut) assert(!parseThings(lining.data(), lining.size() - cut, things, error) && things.valued.empty() && things.effects.empty());
			std::vector<uint8_t> liningB = twelfth(lineSteps, 25, 'B');
			assert(!parseThings(liningB.data(), liningB.size(), things, error) && things.valued.empty() && things.effects.empty());
			for (const std::vector<uint8_t> &refused : {twelfth({{420, 3, 0, 0, 0, 272, 367, ""}}), twelfth({{420, 3, 0, 1, 0, 272, 367, "Look out!"}}),
				twelfth({{420, 3, 0, 0, 1, 272, 367, "Look out!"}}), twelfth({{420, 3, 0, 0, 0, 368, 367, "Look out!"}}), twelfth({{420, 0, 0, 0, 0, 272, 367, "Look out!"}})})
				assert(!parseThings(refused.data(), refused.size(), things, error) && error == "bad values" && things.valued.empty() && things.effects.empty());
		}
		}
		// (From 0251, The Dig's and Full Throttle's, the same "SVO7": the
		// answers by their own verbs' kinds, The Dig's tap and Full Throttle's
		// hand, look and kick; one taken from its picture 0 leaving it 0 (as
		// The Dig's leaves it), one opening another. Each found by its own
		// kind only, from its own picture only.)
		{
			std::vector<uint8_t> v7 = {'S', 'V', 'O', '7'};
			put16(v7, 1); put16(v7, 23); put16(v7, 2);
			put16(v7, 182); v7.push_back(0); put16(v7, 0);
			put16(v7, 154); v7.push_back(0); put16(v7, 0);
			put16(v7, 4);
			put16(v7, 23); put16(v7, 182); put(v7, {kAct, 0}); put16(v7, 0); put(v7, {2, 0, 3, 'R', 'o', 'd'});
			put16(v7, 23); put16(v7, 154); put(v7, {kAct, 0}); put16(v7, 0); put(v7, {1, 1}); put16(v7, 23); put16(v7, 155); v7.push_back(1); v7.push_back(0);
			put16(v7, 23); put16(v7, 154); put(v7, {kHand, 1}); put16(v7, 0); put(v7, {0, 0, 2, 'N', 'o'});
			put16(v7, 23); put16(v7, 154); put(v7, {kPush, 0}); put16(v7, 0); put(v7, {0, 0, 4, 'O', 'w', '!', '!'});
			put16(v7, 0); // (no parents)
			put16(v7, 0); put16(v7, 0); v7.push_back(0); put16(v7, 0); // (no main power)
			v7.push_back(0); // (no close-ups)
			assert(parseThings(v7.data(), v7.size(), things, error) && things.effects.size() == 4);
			const ThingEffect *rod = things.effect(23, 182, kAct, 0), *lid = things.effect(23, 154, kAct, 0), *hand = things.effect(23, 154, kHand, 1), *kick = things.effect(23, 154, kPush, 0);
			assert(rod && rod->taken && rod->after == 0 && rod->line == "Rod" && !things.effect(23, 182, kPickUp, 0) && !things.effect(23, 182, kAct, 1));
			assert(lid && !lid->taken && lid->after == 1 && lid->others.size() == 1 && lid->others[0].id == 155 && lid->others[0].picture == 1 && lid->line.empty());
			assert(hand && hand->line == "No" && !things.effect(23, 154, kHand, 0) && kick && kick->line == "Ow!!" && !things.effect(23, 154, kLook, 0));
			for (size_t cut = 1; cut < v7.size() - 4; ++cut) assert(!parseThings(v7.data(), v7.size() - cut, things, error));
			bool taken = false;
			assert(PanelBridge::loadThings(8, v7.data(), v7.size(), problem, sizeof(problem)) && PanelBridge::effectCount(8) == 4);
			assert(PanelBridge::thingEffect(8, 23, 182, kAct, 0, after, others, count, 2, said, sizeof(said), &taken) && taken && after == 0 && !count && std::string(said) == "Rod");
			assert(PanelBridge::thingEffect(8, 23, 154, kAct, 0, after, others, count, 2, said, sizeof(said), &taken) && !taken && after == 1 && count == 1 && others[1] == 155 && others[2] == 1);
			assert(!PanelBridge::thingEffect(8, 23, 154, kAct, 1, after, others, count, 2, said, sizeof(said), &taken));
			PanelBridge::clearThings();
		}
		// (From 0271, Loom's "SVOA": the answers by its controls' kinds, a tap
		// (kWalk), a second tap (kLook) and a draft spun on the thing chosen
		// (kWorldVerbDraft and the draft's index: Opening 32, backwards 48;
		// Unmaking backwards 62), each found by its own kind and picture only;
		// one by someone else (255, no one), one a draft leaves untouchable
		// (itself, flags bit 3) and another shown; through the bridge whole,
		// effectAt telling each kind; cut short anywhere: refused.)
		{
			const int opening = WorldCatalog::kWorldVerbDraft + WorldCatalog::kWorldDraftOpening, closing = opening + 16, unmaking = WorldCatalog::kWorldVerbDraft + 16 + 14;
			std::vector<uint8_t> va = {'S', 'V', 'O', 'A'};
			put16(va, 1); put16(va, 24); put16(va, 2);
			put16(va, 431); va.push_back(0); put16(va, PanelBridge::kThingAnswersAny);
			put16(va, 432); va.push_back(1); put16(va, 0);
			put16(va, 5);
			put16(va, 24); put16(va, 431); put(va, {kWalk, 0}); put16(va, 0); put(va, {0, 0, 0, 1, 0}); va.push_back(3); va.insert(va.end(), {'S', 'o', '.'});
			put16(va, 24); put16(va, 431); put(va, {kLook, 0}); put16(va, 0); put(va, {0, 0, 0, 1, 255, 7}); va.push_back(4); va.insert(va.end(), {'H', 'u', 'm', '.'});
			put16(va, 24); put16(va, 431); put(va, {opening, 0}); put16(va, 0); put(va, {1, 0, 1}); put16(va, 24); put16(va, 432); put(va, {0, 0});
			va.push_back(1); va.push_back(0); va.push_back(5); va.insert(va.end(), {'O', 'p', 'e', 'n', '!'});
			put16(va, 24); put16(va, 431); put(va, {closing, 1}); put16(va, 0); put(va, {0, 8, 0, 1, 0}); va.push_back(4); va.insert(va.end(), {'S', 'h', 'u', 't'});
			put16(va, 24); put16(va, 431); put(va, {unmaking, 0}); put16(va, 0); put(va, {0, 0, 0, 1, 0}); va.push_back(2); va.insert(va.end(), {'N', 'o'});
			put16(va, 0); // (no parents)
			put16(va, 0); put16(va, 0); va.push_back(0); put16(va, 0); // (no main power)
			va.push_back(0); // (no close-ups)
			va.push_back(0); put16(va, 0); // (no marks, no answers by them)
			put16(va, 0); // (no icons)
			assert(parseThings(va.data(), va.size(), things, error) && things.touches && things.effects.size() == 5);
			const ThingEffect *tapped = things.effect(24, 431, kWalk, 0), *looked = things.effect(24, 431, kLook, 0), *opened = things.effect(24, 431, opening, 0),
				*closed = things.effect(24, 431, closing, 1), *unmade = things.effect(24, 431, unmaking, 0);
			assert(tapped && tapped->line == "So." && looked && looked->lines.size() == 1 && looked->lines[0].speaker == kSpeakerNone && looked->lines[0].color == 7 && looked->line == "Hum.");
			assert(opened && opened->after == 1 && opened->others.size() == 1 && opened->others[0].id == 432 && opened->others[0].picture == 0 && opened->line == "Open!" && !opened->touch);
			assert(closed && closed->touch == PanelBridge::kMadeUntouchable && closed->after == 0 && unmade && unmade->line == "No");
			assert(!things.effect(24, 431, opening, 1) && !things.effect(24, 431, closing, 0) && !things.effect(24, 431, opening + 1, 0) && !things.effect(24, 431, kOpen, 0) &&
				!things.effect(24, 431, kWalk, 1) && !things.effect(24, 432, opening, 0));
			for (size_t cut = 1; cut < va.size() - 4; ++cut) assert(!parseThings(va.data(), va.size() - cut, things, error));
			assert(PanelBridge::loadThings(2, va.data(), va.size(), problem, sizeof(problem)) && PanelBridge::effectCount(2) == 5 && PanelBridge::thingsTouch(2));
			int afterA, flagsA, othersA[4 * 2], countA, linesA, speakerA, costumeA, colorA, room, id, kind, from;
			char textA[16];
			assert(PanelBridge::thingAnswer(2, 24, 431, opening, 0, 0, afterA, flagsA, othersA, countA, 2, linesA) && afterA == 1 && countA == 1 && othersA[1] == 432 && linesA == 1);
			assert(PanelBridge::answerLine(2, 24, 431, kLook, 0, 0, 0, speakerA, costumeA, colorA, textA, sizeof(textA)) && speakerA == kSpeakerNone && colorA == 7 && std::string(textA) == "Hum.");
			int touchedA[3 * 2], touchesA = -1, selfA = -1;
			assert(PanelBridge::answerTouches(2, 24, 431, closing, 1, 0, touchedA, touchesA, 2, selfA) && !touchesA && selfA == PanelBridge::kMadeUntouchable);
			assert(!PanelBridge::thingAnswer(2, 24, 431, closing, 0, 0, afterA, flagsA, othersA, countA, 2, linesA));
			bool kinds[5] = {};
			for (int k = 0; k < PanelBridge::effectCount(2); ++k) {
				assert(PanelBridge::effectAt(2, k, room, id, kind, from) && room == 24 && id == 431);
				kinds[0] = kinds[0] || kind == kWalk; kinds[1] = kinds[1] || kind == kLook; kinds[2] = kinds[2] || (kind == opening && !from);
				kinds[3] = kinds[3] || (kind == closing && from == 1); kinds[4] = kinds[4] || kind == unmaking;
			}
			assert(kinds[0] && kinds[1] && kinds[2] && kinds[3] && kinds[4]);
			PanelBridge::clearThings();
		}
		// (From 0254, Monkey Island's, the same "SVO7": the answers by its
		// panel's verbs' kinds (turned on, opened, pulled, picked up; none for
		// giving or walking), one taken from its picture 0 leaving it in 1 (its
		// game's picture of the place without it), the same line from both
		// pictures, one saying nothing but setting another. Each found by its
		// kind and picture only.)
		{
			std::vector<uint8_t> mi = {'S', 'V', 'O', '7'};
			put16(mi, 1); put16(mi, 29); put16(mi, 2);
			put16(mi, 391); mi.push_back(0); put16(mi, 0);
			put16(mi, 392); mi.push_back(0); put16(mi, 0);
			put16(mi, 5);
			put16(mi, 29); put16(mi, 391); put(mi, {kPickUp, 0}); put16(mi, 0); put(mi, {1 | 2, 0, 4, 'M', 'i', 'n', 'e'});
			put16(mi, 29); put16(mi, 391); put(mi, {kTurnOn, 0}); put16(mi, 0); put(mi, {0, 0, 2, 'N', 'o'});
			put16(mi, 29); put16(mi, 391); put(mi, {kTurnOn, 1}); put16(mi, 0); put(mi, {1, 0, 2, 'N', 'o'});
			put16(mi, 29); put16(mi, 392); put(mi, {kOpen, 0}); put16(mi, 0); put(mi, {0, 0, 4, 'S', 't', 'u', 'b'});
			put16(mi, 29); put16(mi, 392); put(mi, {kPull, 0}); put16(mi, 0); put(mi, {1, 1}); put16(mi, 29); put16(mi, 391); mi.push_back(1); mi.push_back(0);
			put16(mi, 0); // (no parents)
			put16(mi, 0); put16(mi, 0); mi.push_back(0); put16(mi, 0); // (no main power)
			mi.push_back(0); // (no close-ups)
			assert(parseThings(mi.data(), mi.size(), things, error) && things.effects.size() == 5);
			const ThingEffect *chicken = things.effect(29, 391, kPickUp, 0), *on0 = things.effect(29, 391, kTurnOn, 0), *on1 = things.effect(29, 391, kTurnOn, 1);
			const ThingEffect *opened = things.effect(29, 392, kOpen, 0), *pulled = things.effect(29, 392, kPull, 0);
			assert(chicken && chicken->taken && chicken->after == 1 && chicken->line == "Mine" && !things.effect(29, 391, kPickUp, 1) && !things.effect(29, 391, kGive, 0));
			assert(on0 && on1 && on0->line == "No" && on1->line == "No" && on0->after == 0 && on1->after == 1 && !things.effect(29, 391, kTurnOff, 0));
			assert(opened && opened->line == "Stub" && !opened->taken && pulled && pulled->line.empty() && pulled->after == 1 && pulled->others.size() == 1 && pulled->others[0].id == 391);
			for (size_t cut = 1; cut < mi.size() - 4; ++cut) assert(!parseThings(mi.data(), mi.size() - cut, things, error));
			bool taken = false;
			assert(PanelBridge::loadThings(0, mi.data(), mi.size(), problem, sizeof(problem)) && PanelBridge::effectCount(0) == 5);
			assert(PanelBridge::thingEffect(0, 29, 391, kPickUp, 0, after, others, count, 2, said, sizeof(said), &taken) && taken && after == 1 && !count && std::string(said) == "Mine");
			assert(PanelBridge::thingEffect(0, 29, 392, kPull, 0, after, others, count, 2, said, sizeof(said), &taken) && !taken && after == 1 && count == 1 && others[0] == 29 && others[1] == 391 && others[2] == 1 && !*said);
			assert(!PanelBridge::thingEffect(0, 29, 392, kPush, 0, after, others, count, 2, said, sizeof(said), &taken));
			PanelBridge::clearThings();
		}
		// (From 0260, Day of the Tentacle's and both Monkey Islands' two
		// things, the same "SVO7": Use of a thing carried (210) with one here
		// (392, from each picture: its own answer to 210, its usual one to any
		// other; one using the thing carried up and setting another), and Give
		// to someone, filed under kWorldPersonThing and their costume (24): their
		// own answer to 210 (used up: given), their usual one to any other. Each
		// found by its key and second only; none by a lookup of one thing.)
		{
			const int person = WorldCatalog::kWorldPersonThing + 24;
			std::vector<uint8_t> two = {'S', 'V', 'O', '7'};
			put16(two, 1); put16(two, 29); put16(two, 2);
			put16(two, 392); two.push_back(0); put16(two, 0);
			put16(two, 210); two.push_back(0); put16(two, 0);
			put16(two, 6);
			put16(two, 29); put16(two, 392); put(two, {kUse, 0}); put16(two, 210); put(two, {1 | 8, 1}); put16(two, 29); put16(two, 391); two.push_back(1); put(two, {3, 'Y', 'e', 's'});
			put16(two, 29); put16(two, 392); put(two, {kUse, 0}); put16(two, 0xFFFF); put(two, {0, 0, 2, 'N', 'o'});
			put16(two, 29); put16(two, 392); put(two, {kUse, 1}); put16(two, 0xFFFF); put(two, {1, 0, 4, 'N', 'o', 'p', 'e'});
			put16(two, 29); put16(two, 392); put(two, {kOpen, 0}); put16(two, 0); put(two, {1, 0, 0});
			put16(two, 29); put16(two, person); put(two, {kGive, 0}); put16(two, 210); put(two, {8, 0, 6, 'T', 'h', 'a', 'n', 'k', 's'});
			put16(two, 29); put16(two, person); put(two, {kGive, 0}); put16(two, 0xFFFF); put(two, {0, 0, 7, 'N', 'o', ' ', 't', 'h', 'x', '.'});
			put16(two, 0); // (no parents)
			put16(two, 0); put16(two, 0); two.push_back(0); put16(two, 0); // (no main power)
			two.push_back(0); // (no close-ups)
			assert(parseThings(two.data(), two.size(), things, error) && things.effects.size() == 6);
			const ThingEffect *used = things.effect(29, 392, kUse, 0, 210), *usual0 = things.effect(29, 392, kUse, 0, kAnyOther), *usual1 = things.effect(29, 392, kUse, 1, kAnyOther);
			const ThingEffect *given = things.effect(29, person, kGive, 0, 210), *refused = things.effect(29, person, kGive, 0, kAnyOther);
			assert(used && used->secondGone && !used->firstGone && !used->taken && used->after == 1 && used->others.size() == 1 && used->others[0].id == 391 && used->line == "Yes");
			assert(usual0 && usual0->line == "No" && usual0->after == 0 && usual1 && usual1->line == "Nope" && usual1->after == 1 && !things.effect(29, 392, kUse, 1, 210));
			assert(given && given->secondGone && given->line == "Thanks" && refused && !refused->secondGone && refused->line == "No thx.");
			assert(!things.effect(29, 392, kUse, 0) && !things.effect(29, person, kGive, 0) && !things.effect(29, 210, kGive, 0, person) && things.effect(29, 392, kOpen, 0));
			for (size_t cut = 1; cut < two.size() - 4; ++cut) assert(!parseThings(two.data(), two.size() - cut, things, error));
			int flags = 0;
			bool alone = false;
			assert(PanelBridge::loadThings(5, two.data(), two.size(), problem, sizeof(problem)) && PanelBridge::effectCount(5) == 6);
			assert(PanelBridge::pairEffect(5, 29, 392, kUse, 0, 210, after, others, count, 2, said, sizeof(said), flags) && flags == (4 | 8) && after == 1 && count == 1 && others[1] == 391 && std::string(said) == "Yes");
			assert(PanelBridge::pairEffect(5, 29, 392, kUse, 0, 211, after, others, count, 2, said, sizeof(said), flags) && flags == 0 && after == 0 && !count && std::string(said) == "No");
			assert(PanelBridge::pairEffect(5, 29, 392, kUse, 1, 210, after, others, count, 2, said, sizeof(said), flags) && flags == 0 && after == 1 && std::string(said) == "Nope");
			assert(PanelBridge::pairEffect(5, 29, person, kGive, 0, 210, after, others, count, 2, said, sizeof(said), flags) && flags == (4 | 8) && std::string(said) == "Thanks");
			assert(PanelBridge::pairEffect(5, 29, person, kGive, 0, 391, after, others, count, 2, said, sizeof(said), flags) && flags == 0 && std::string(said) == "No thx.");
			assert(!PanelBridge::pairEffect(5, 29, WorldCatalog::kWorldPersonThing + 25, kGive, 0, 210, after, others, count, 2, said, sizeof(said), flags));
			assert(!PanelBridge::thingEffect(5, 29, 392, kUse, 0, after, others, count, 2, said, sizeof(said), &alone) && PanelBridge::thingEffect(5, 29, 392, kOpen, 0, after, others, count, 2, said, sizeof(said), &alone) && after == 1);
			PanelBridge::clearThings();
		}
		std::vector<uint8_t> plain = {'S', 'V', 'O', '1'};
		put16(plain, 0);
		assert(PanelBridge::loadThings(3, plain.data(), plain.size(), problem, sizeof(problem)) && PanelBridge::effectCount(3) == 0);
		PanelBridge::clearThings();
	}
	std::puts("PASS: what a thing's own script does to a verb (from a picture: its picture after, the others, its line; any order; whole or not at all); a close-up's keypad, view (its turns, buttons, coins) or film (its lead, the one there, its events on their ticks, its mark); the marks and the answers that read them; Sam & Max's (taken, a thing given; no power, no close-ups); The Dig's and Full Throttle's (by their own verbs' kinds); Monkey Island's (by its panel's verbs' kinds); from 0258 SVO9, its answers whole (pictures past the second, flags apart, each line with who says it, the things given with their own pictures; cut short or out of range: refused whole; older readers as before); from 0267 SVOA, what its answers make touchable or untouchable (the thing itself, each other, one only that; refused in an SVO9, cut short or out of range; older readers leave out one only that; from 0278 the verbs an answer hands on, in order, left out by the older readers; in an SVO9 or out of range: refused; from 0283 where an answer takes the one played, read into the answer (an SVOB one's too), left out by the older readers; in an SVO9, half or out of range: refused); from 0282 SVOB, the answers played with a value kept, what they leave of them and their later steps (by their key; read in order; cut short, as an SVOA or out of range: refused whole; from 0312 of a kind up to 63, Loom's drafts); from 0286 SVOC, a later step a line with where it is said (its bounds and line through the bridge; in an SVOB, cut short or out of range: refused whole); two things of the later games (Use with one here, Give to someone, own and usual answers); from 0271 Loom's (by its controls' kinds: a tap, a second tap, each draft forwards or backwards)");

	// (From 0502, "SVOD": all SVOC has, wide: up to 16 marks, each answer by
	// them with its marks and sets a u16, each value read a u32 key, the value
	// in bits 0 to 7, a second value 8 to 15, the marks 16 to 31
	// (PanelBridge::valueKey). A file of 12 marks: an answer by mark 10 that
	// sets mark 11, answers by a value and a second value with marks 10 and 11
	// set, and one with neither; read through the bridge by valueKey's keys,
	// wideValues so; of 16 marks, a key reaching bit 31. Refused: 17 marks,
	// an SVOC (or older) of 9, a key's marks past the file's, cut short
	// anywhere, read as an SVOC. The key not wide as before: worldValueKey's
	// where it has no marks, the same wide.)
	{
		assert(PanelBridge::valueKey(false, 0x1FF, 0, 5) == 0x5FFu && PanelBridge::valueKey(false, 3, 2, 5) == 0x203u && PanelBridge::valueKey(false, 3, 0, 0x105) == 0x503u);
		assert(PanelBridge::valueKey(true, 3, 2, 5) == 0x50203u && PanelBridge::valueKey(true, 0x103, 0x1FE, 0xFFFF) == 0xFFFFFE03u && PanelBridge::valueKey(true, 3, 0, 0x8000) == 0x80000003u);
		for (int read : {0, 1, 7, 255, 1018}) for (int also : {0, 1, 4, 444})
			assert(PanelBridge::valueKey(true, read, also, 0) == PanelBridge::valueKey(false, read, also, 0) && PanelBridge::valueKey(false, read, also, 0) == (unsigned)WorldCatalog::worldValueKey(read, also));
		struct Wide { int marks; std::vector<int> marked; std::vector<unsigned> keys; };
		auto thirteenth = [](const Wide &w, char tag = 'D') {
			const bool wide = tag == 'D';
			std::vector<uint8_t> v = {'S', 'V', 'O', (uint8_t)tag};
			put16(v, 1); put16(v, 30); put16(v, 1); put16(v, 300); v.push_back(0); put16(v, 0); // (a place, its thing)
			put16(v, 0); put16(v, 0);                              // (no answers, no parents)
			put16(v, 0); put16(v, 0); v.push_back(0); put16(v, 0); // (no main power)
			v.push_back(0);                                        // (no close-ups)
			v.push_back((uint8_t)w.marks);
			for (int k = 0; k < w.marks; ++k) v.push_back(k & 1);
			put16(v, (int)w.marked.size());
			for (int m : w.marked) {
				put16(v, 30); put16(v, 300); put(v, {kUse, 0}); put16(v, 0); put16(v, 0);
				if (wide) put16(v, m); else v.push_back((uint8_t)m);
				put(v, {0, 0});
				if (wide) put16(v, m << 1); else v.push_back((uint8_t)(m << 1));
				v.push_back(3); put(v, {'S', 'e', 't'});
			}
			put16(v, 0); // (no icons)
			put16(v, (int)w.keys.size());
			for (unsigned key : w.keys) {
				put16(v, 30); put16(v, 300); put(v, {kTurnOn, 0}); put16(v, 0); put16(v, 0);
				if (wide) { put16(v, (int)(key & 0xFFFF)); put16(v, (int)(key >> 16)); } else put16(v, (int)key);
				put(v, {1, 0, 0, 0}); // (its picture after 1, no flags, others or lines)
				v.push_back(1); put16(v, 157); put16(v, (int)(key & 0xFF) + 1); // (a value it leaves: the key's low byte and 1)
				v.push_back(0);
			}
			return v;
		};
		GameThings things;
		std::string error;
		char problem[64];
		const unsigned both = PanelBridge::valueKey(true, 3, 2, 1 << 10 | 1 << 11), plain = PanelBridge::valueKey(true, 3, 0, 0), marksOnly = PanelBridge::valueKey(true, 0, 0, 1 << 11);
		const Wide twelve = {12, {1 << 10}, {both, plain, marksOnly}};
		const std::vector<uint8_t> wide = thirteenth(twelve);
		assert(parseThings(wide.data(), wide.size(), things, error) && things.wide && things.marks.size() == 12 && things.marked.size() == 1 && things.marked[0].marks == 1 << 10 &&
			things.marked[0].sets == 1 << 11 && things.marked[0].line == "Set" && things.valued.size() == 3);
		assert(things.value(30, 300, kTurnOn, 0, 0, 0, both) && things.value(30, 300, kTurnOn, 0, 0, 0, plain) && things.value(30, 300, kTurnOn, 0, 0, 0, marksOnly) &&
			!things.value(30, 300, kTurnOn, 0, 0, 0, both & 0xFFFF) && !things.value(30, 300, kTurnOn, 0, 0, 0, PanelBridge::valueKey(false, 3, 2, 0)));
		assert(PanelBridge::loadThings(6, wide.data(), wide.size(), problem, sizeof(problem)) && PanelBridge::wideValues(6) && !PanelBridge::wideValues(7));
		assert(PanelBridge::markCount(6) == 12 && PanelBridge::markKind(6, 11) == 1 && PanelBridge::markKind(6, 12) == -1);
		int after = -1, others[3 * 4], count = -1, flags = -1, sets = -1, leaves[2 * 4];
		char said[8];
		assert(PanelBridge::markedAnswer(6, 30, 300, kUse, 0, 0, 1 << 10, after, others, count, 4, said, sizeof(said), flags, sets) && sets == 1 << 11 && std::string(said) == "Set");
		assert(!PanelBridge::markedAnswer(6, 30, 300, kUse, 0, 0, 0, after, others, count, 4, said, sizeof(said), flags, sets));
		assert(PanelBridge::valueAnswered(6, 30, 300, kTurnOn, 0, 0, 0, both) && PanelBridge::valueLeaves(6, 30, 300, kTurnOn, 0, 0, 0, both, leaves, 4) == 1 && leaves[0] == 157 && leaves[1] == 4);
		assert(PanelBridge::valueAnswered(6, 30, 300, kTurnOn, 0, 0, 0, marksOnly) && !PanelBridge::valueAnswered(6, 30, 300, kTurnOn, 0, 0, 0, PanelBridge::valueKey(true, 0, 0, 1 << 10)));
		const int keyed[2] = {0, (int)both}; // (a key in a pair, an int: read as unsigned)
		int after13 = -1, flags13 = -1, others13[4 * 4], count13 = -1, lines13 = -1;
		assert(PanelBridge::thingAnswer(6, 30, 300, kTurnOn, 0, 0, after13, flags13, others13, count13, 4, lines13, keyed) && after13 == 1 && !count13 && !lines13);
		// (16 marks: the last at bit 31 of a key.)
		const unsigned top = PanelBridge::valueKey(true, 1, 0, 1 << 15);
		const std::vector<uint8_t> sixteen = thirteenth({PanelBridge::kMostMarks, {1 << 14}, {top}});
		assert(top == 0x80000001u && parseThings(sixteen.data(), sixteen.size(), things, error) && things.marks.size() == 16 && things.marked[0].sets == 1 << 15 && things.value(30, 300, kTurnOn, 0, 0, 0, top));
		assert(PanelBridge::loadThings(6, sixteen.data(), sixteen.size(), problem, sizeof(problem)) && PanelBridge::valueAnswered(6, 30, 300, kTurnOn, 0, 0, 0, top));
		const int topKeyed[2] = {0, (int)top};
		assert(PanelBridge::thingAnswer(6, 30, 300, kTurnOn, 0, 0, after13, flags13, others13, count13, 4, lines13, topKeyed) && after13 == 1);
		// (A file not wide: wideValues not so; up to 8 marks read, 9 refused.)
		const std::vector<uint8_t> eight = thirteenth({PanelBridge::kMostMarksNarrow, {1 << 7}, {PanelBridge::valueKey(false, 3, 0, 1 << 7)}}, 'C');
		assert(parseThings(eight.data(), eight.size(), things, error) && !things.wide && things.marks.size() == 8 && things.marked[0].marks == 1 << 7 && things.value(30, 300, kTurnOn, 0, 0, 0, 0x8003u));
		assert(PanelBridge::loadThings(6, eight.data(), eight.size(), problem, sizeof(problem)) && !PanelBridge::wideValues(6) && PanelBridge::valueAnswered(6, 30, 300, kTurnOn, 0, 0, 0, 0x8003u));
		for (char tag : {'8', '9', 'A', 'B', 'C'}) {
			const std::vector<uint8_t> nine = thirteenth({PanelBridge::kMostMarksNarrow + 1, {}, {}}, tag);
			assert(!parseThings(nine.data(), nine.size(), things, error) && error == "bad marks" && things.marks.empty());
		}
		const std::vector<uint8_t> seventeen = thirteenth({PanelBridge::kMostMarks + 1, {}, {}});
		assert(!parseThings(seventeen.data(), seventeen.size(), things, error) && error == "bad marks" && things.marks.empty());
		const std::vector<uint8_t> past = thirteenth({12, {}, {PanelBridge::valueKey(true, 3, 0, 1 << 12)}}), pastMarked = thirteenth({12, {1 << 12}, {}});
		assert(!parseThings(past.data(), past.size(), things, error) && error == "bad values" && things.valued.empty());
		assert(!parseThings(pastMarked.data(), pastMarked.size(), things, error) && error == "bad marks" && things.marked.empty());
		for (size_t cut = 1; cut < wide.size() - 4; ++cut) assert(!parseThings(wide.data(), wide.size() - cut, things, error) && things.valued.empty() && things.marks.empty());
		std::vector<uint8_t> asTwelfth = wide;
		asTwelfth[3] = 'C';
		assert(!parseThings(asTwelfth.data(), asTwelfth.size(), things, error) && things.valued.empty());
		PanelBridge::clearThings();
		assert(!PanelBridge::wideValues(6));
	}
	std::puts("PASS: from 0502 SVOD, its marks and value keys wide (16 marks, each answer's marks and sets in a u16, a key's value, second value and marks each in its own bits, bit 31 reached; read through the bridge by valueKey's keys, wideValues so; 17 marks, 9 in an older file, a key's marks past the file's, cut short or read as an SVOC: refused whole); valueKey not wide as before (worldValueKey's where it has no marks, the same wide)");

	// Things carried from a scene (the bridge; its picture below): only what differs from the
	// place without it, through the scene's palette; kept panel to panel and
	// without a panel; cleared.
	{
		PanelBridge::clear();
		const std::vector<uint8_t> scene = sceneBytes(1), bare = sceneBytes(1, false);
		assert(!PanelBridge::addItem(bare.data(), bare.size(), 50, "mug") && !PanelBridge::addItem(scene.data(), scene.size(), 51, "mug"));
		assert(PanelBridge::addItem(scene.data(), scene.size(), 50, "mug") && PanelBridge::itemCount() == 1);
		char name[16];
		assert(PanelBridge::itemName(0, name, sizeof(name)) == 3 && !strcmp(name, "mug"));
		const std::vector<uint8_t> data = panelBytes();
		char problem[64];
		assert(PanelBridge::load(data.data(), data.size(), problem, sizeof(problem)) && PanelBridge::itemCount() == 1);
		std::vector<uint8_t> broken = data; broken.pop_back();
		assert(!PanelBridge::load(broken.data(), broken.size(), problem, sizeof(problem)) && !PanelBridge::loaded() && PanelBridge::itemCount() == 1);
		assert(PanelBridge::load(data.data(), data.size(), problem, sizeof(problem)));
		// A line in one of the panel's colours, else (none, or none of its
		// colours) in its talk colour.
		assert(PanelBridge::talkColor(-1) == rgb(11) && PanelBridge::talkColor(256) == rgb(11) && PanelBridge::talkColor(5) == rgb(5));
		for (int color : {5, -1}) {
			std::vector<uint32_t> said((size_t)200 * 140, 0);
			PanelBridge::say(said.data(), 200, 200, 100, "AB", 100, 60, 2.0, 2.0, color);
			int inked = 0, other = 0;
			for (uint32_t c : said) { inked += c == rgb(color < 0 ? 11 : color); other += c == rgb(color < 0 ? 5 : 11); }
			assert(inked > 0 && !other);
		}
		PanelBridge::unload();
		assert(!PanelBridge::loaded() && PanelBridge::itemCount() == 1);
		PanelBridge::clear();
		assert(PanelBridge::itemCount() == 0 && !PanelBridge::loaded());
		// (One shown as none: its last picture.)
		const std::vector<uint8_t> unshown = sceneBytes(0);
		assert(PanelBridge::addItem(unshown.data(), unshown.size(), 50, nullptr) && PanelBridge::itemName(0, name, sizeof(name)) == 3);
		PanelBridge::removeItem(0);
		assert(PanelBridge::itemCount() == 0);
		// (The oldest games' way: picture 0, against the place without it, 1.)
		assert(PanelBridge::addItem(scene.data(), scene.size(), 50, "key", 0, 1) && PanelBridge::itemCount() == 1);
		PanelBridge::removeItem(0);
		// (From 0269 one held as the pointer: held still as one before it
		// goes, let go as it goes, as all go, past those carried none.)
		for (int k = 0; k < 3; ++k) assert(PanelBridge::addItem(scene.data(), scene.size(), 50, "mug"));
		PanelBridge::holdItem(3);
		assert(PanelBridge::heldItem() == -1);
		PanelBridge::holdItem(2);
		assert(PanelBridge::heldItem() == 2);
		PanelBridge::removeItem(0);
		assert(PanelBridge::heldItem() == 1 && PanelBridge::itemCount() == 2);
		PanelBridge::removeItem(1);
		assert(PanelBridge::heldItem() == -1);
		PanelBridge::holdItem(0);
		PanelBridge::clearItems();
		assert(PanelBridge::heldItem() == -1 && PanelBridge::itemCount() == 0);
		// The rules through the bridge.
		int picture; char say[64];
		assert(PanelBridge::decide(kOpen, true, 2, 0, true, 10, 10, -1, "door", picture, say, sizeof(say)) == kShow && picture == 1);
		assert(PanelBridge::decide(kLook, false, 0, 0, false, 0, 0, -1, "sign", picture, say, sizeof(say)) == kSay && !strcmp(say, "Sign."));
		assert(PanelBridge::decide(kOpen, true, 2, 0, true, 10, 10, 1 << kLook, "door", picture, say, sizeof(say)) == kSay && !strcmp(say, "It doesn't open."));
		assert(PanelBridge::decide(kPickUp, false, 2, 0, true, 8, 8, -1, "key", picture, say, sizeof(say), true) == kTake && picture == 1);
	}
	{
		// (From 0290) A thing with no picture of its own in its scene (as Day
		// of the Tentacle's hamster): addItem refuses it; addNamed carries it
		// by the name given, else the scene's, and none the scene has not; a
		// names list shows its name as any other's, a slot of pictures its
		// name in the panel's lettering (the sentence's, in its colour), and
		// a pointer holding it over the scene the same (the talk's colour
		// where the panel has no sentence colour); one with a picture as before.
		PanelBridge::clear();
		const std::vector<uint8_t> bare = sceneBytes(1, false);
		char name[16], problem[64];
		assert(!PanelBridge::addItem(bare.data(), bare.size(), 50, "AB") && !PanelBridge::addNamed(bare.data(), bare.size(), 51, "AB") && PanelBridge::itemCount() == 0);
		assert(PanelBridge::addNamed(bare.data(), bare.size(), 50, nullptr) && PanelBridge::itemName(0, name, sizeof(name)) == 3 && !strcmp(name, "mug"));
		PanelBridge::removeItem(0);
		assert(PanelBridge::addNamed(bare.data(), bare.size(), 50, "AB") && PanelBridge::itemCount() == 1 && PanelBridge::itemName(0, name, sizeof(name)) == 2);
		for (int kind = 2; kind >= 1; --kind) {
			Spec slots; slots.slotKind = kind;
			const std::vector<uint8_t> data = panelBytes(slots);
			assert(PanelBridge::load(data.data(), data.size(), problem, sizeof(problem)));
			PanelBridge::layout(64, 16, 0, 1.0, 1.0);
			std::vector<uint32_t> screen(64 * 16, 0), empty(64 * 16, 0);
			PanelBridge::render(screen.data(), 64, 16);
			int inked = 0, elsewhere = 0;
			for (int y = 6; y < 10; ++y) for (int x = 40; x < 48; ++x) inked += screen[y * 64 + x] == rgb(kind == 2 ? 9 : 7);
			assert(inked > 0);
			PanelBridge::removeItem(0);
			PanelBridge::render(empty.data(), 64, 16);
			// (A name drawn from the top of its slot, its letters' rows: a row past a slot of 4.)
			for (int i = 0; i < 64 * 16; ++i) elsewhere += screen[i] != empty[i] && !(i % 64 >= 40 && i % 64 < 48 && i / 64 >= 6 && i / 64 < (kind == 1 ? 11 : 10));
			assert(!elsewhere);
			assert(PanelBridge::addNamed(bare.data(), bare.size(), 50, "AB"));
		}
		PanelBridge::clear();
		// (A thing with a picture: drawn by it, not its name.)
		auto byName = [](const char *text) { Item i; i.name = text; return i; };
		Panel::Panel p;
		Spec pictureSlots; pictureSlots.slotKind = 2;
		const std::vector<uint8_t> data = panelBytes(pictureSlots);
		assert(p.load(data.data(), data.size(), error));
		Item pictured; pictured.name = "AB"; pictured.width = 1; pictured.height = 1; pictured.picture.assign(1, 0xFF00FF00u);
		const Item same = p.lettered(pictured), named = p.lettered(byName("AB"));
		assert(same.picture == pictured.picture && named.width == 7 && named.height == 5 && named.picture.size() == 35 && named.name == "AB");
		assert(p.lettered(byName("")).picture.empty());
		// (From 0295 never shrunk past what its lettering reads, 0.85 of its
		// size for lettering of 18 rows or fewer: slots 8 wide and 5 tall, a
		// line of 5. A word that fits at that scale stays whole (11 wide in
		// slots 10 wide); one too wide even so broken between its letters, and
		// lines past the slot's height left out ("AAAAAA", 24 wide: its first
		// two letters; "AB AB": its first word), drawn at its own size. Before,
		// "AAAAAA" was a line 24 wide drawn at a third of its size, "AB AB"
		// two lines at half.)
		{
			Spec small; small.slotKind = 2; small.slotW = 8; small.slotH = 5;
			const std::vector<uint8_t> smallBytes = panelBytes(small);
			Panel::Panel s;
			assert(s.load(smallBytes.data(), smallBytes.size(), error));
			const Item words = s.lettered(byName("AB AB")), letters = s.lettered(byName("AAAAAA"));
			assert(words.width == 7 && words.height == 5);
			assert(letters.width == 8 && letters.height == 5 && letters.picture.size() == 40);
			Spec wider = small; wider.slotW = 10;
			const std::vector<uint8_t> widerBytes = panelBytes(wider);
			Panel::Panel w;
			assert(w.load(widerBytes.data(), widerBytes.size(), error));
			const Item whole = w.lettered(byName("AAB"));
			assert(whole.width == 11 && whole.height == 5);
			// (In its slot: drawn at its own size, every pixel of its letters.)
			s.setItems(std::vector<Item>(1, byName("AAAAAA")));
			std::vector<uint32_t> canvas;
			s.compose(canvas);
			int inked = 0, expected = 0;
			for (int y = 6; y < 11; ++y) for (int x = 40; x < 48; ++x) inked += canvas[y * 64 + x] == rgb(9);
			for (uint32_t c : letters.picture) expected += c == rgb(9);
			assert(inked == expected && expected > 0);
		}
		// (From 0294 an icon of a things file drawn nowhere, its mask empty
		// (a thing given that its place's scene lists not, as its export
		// writes it, 1 by 1): read as any icon (an older reader's too);
		// addIcon carries it by its name as addNamed does, lettered in a slot
		// of pictures; one drawn nowhere with no name is refused; one drawn
		// as before.)
		{
			auto iconFile = [](const std::vector<std::pair<int, const char *> > &blank) {
				std::vector<uint8_t> v = {'S', 'V', 'O', '9'};
				put16(v, 0); put16(v, 0); put16(v, 0);             // (no places, no answers, no parents)
				put16(v, 0); put16(v, 0); v.push_back(0); put16(v, 0); // (no main power)
				v.push_back(0); v.push_back(0); put16(v, 0);       // (no close-ups, no marks, no answers by them)
				put16(v, (int)blank.size() + 1);
				put16(v, 105); v.push_back(2); put(v, {'K', 'G'}); put16(v, 1); put16(v, 1); v.push_back(1); put(v, {10, 20, 30});
				for (const auto &b : blank) {
					put16(v, b.first); v.push_back((uint8_t)std::strlen(b.second)); for (const char *c = b.second; *c; ++c) v.push_back((uint8_t)*c);
					put16(v, 1); put16(v, 1); v.push_back(0); put(v, {0, 0, 0});
				}
				return v;
			};
			const std::vector<uint8_t> blanks = iconFile({{106, "AB"}, {107, ""}});
			GameThings read;
			assert(parseThings(blanks.data(), blanks.size(), read, error) && read.icons.size() == 3 && read.icon(106) && read.icon(106)->name == "AB" && read.icon(106)->picture == std::vector<uint32_t>(1, 0u));
			assert(PanelBridge::loadThings(6, blanks.data(), blanks.size(), problem, sizeof(problem)));
			Spec slots; slots.slotKind = 2;
			const std::vector<uint8_t> panel2 = panelBytes(slots);
			assert(PanelBridge::load(panel2.data(), panel2.size(), problem, sizeof(problem)));
			PanelBridge::layout(64, 16, 0, 1.0, 1.0);
			PanelBridge::clearItems();
			assert(!PanelBridge::addIcon(6, 107, nullptr) && PanelBridge::itemCount() == 0);
			assert(PanelBridge::addIcon(6, 106, nullptr) && PanelBridge::itemCount() == 1 && PanelBridge::itemName(0, name, sizeof(name)) == 2 && !strcmp(name, "AB"));
			std::vector<uint32_t> screen(64 * 16, 0);
			PanelBridge::render(screen.data(), 64, 16);
			int inked = 0;
			for (int y = 6; y < 10; ++y) for (int x = 40; x < 48; ++x) inked += screen[y * 64 + x] == rgb(9);
			assert(inked > 0);
			PanelBridge::clearItems();
			assert(PanelBridge::addIcon(6, 105, nullptr) && PanelBridge::itemName(0, name, sizeof(name)) == 2 && !strcmp(name, "KG"));
			std::fill(screen.begin(), screen.end(), 0u);
			PanelBridge::render(screen.data(), 64, 16);
			inked = 0;
			for (int y = 6; y < 10; ++y) for (int x = 40; x < 48; ++x) inked += screen[y * 64 + x] == rgb(9);
			assert(!inked);
			PanelBridge::clear();
			PanelBridge::clearThings();
		}
		// Held as the pointer over the scene: its name, in the talk's colour.
		const std::vector<uint8_t> over = overBytes();
		Panel::Panel q;
		assert(q.load(over.data(), over.size(), error));
		q.layout(64, 40, 0, 2.0, 2.0);
		q.setItems(std::vector<Item>(1, byName("A")));
		q.hold(0);
		std::vector<uint32_t> screen(64 * 40, 7);
		q.renderControls(screen.data(), 64, 64, 40, 20, 20, true);
		int talked = 0;
		for (int y = 14; y < 26; ++y) for (int x = 14; x < 26; ++x) talked += screen[y * 64 + x] == rgb(11);
		assert(talked > 0 && q.controlsBounds(64, 40, 20, 20, true).contains(20, 20));
	}
	std::puts("PASS: from 0290 a thing with no picture of its own carried by its name: in a names list as any other, in a slot of pictures and as the pointer holding it in the panel's lettering");
	{
		// The picture itself (Panel side): through a scene parsed here.
		World::SourceScene source;
		const std::vector<uint8_t> scene = sceneBytes(1);
		assert(World::parseScene(scene.data(), scene.size(), source, error) && source.objects[0].shown == 1);
		PanelBridge::clear();
		assert(PanelBridge::addItem(scene.data(), scene.size(), 50, "mug"));
		Spec pictureSlots; pictureSlots.slotKind = 2;
		const std::vector<uint8_t> pictureData = panelBytes(pictureSlots);
		char problem[64];
		assert(PanelBridge::load(pictureData.data(), pictureData.size(), problem, sizeof(problem)));
		PanelBridge::layout(64, 16, 0, 1.0, 1.0);
		std::vector<uint32_t> screen(64 * 16, 0);
		PanelBridge::render(screen.data(), 64, 16);
		// Slot 0 at 40,6 8x4; the 8x6 picture fitted to 4 rows (2/3): 5x4 from 41,6.
		const uint32_t block = 0xFF000000u | 9u << 16 | 246u << 8 | 4u;
		int blocks = 0;
		for (int y = 6; y < 10; ++y) for (int x = 40; x < 48; ++x) blocks += screen[y * 64 + x] == block;
		assert(blocks > 0 && blocks <= 4);
		for (int y = 6; y < 10; ++y) for (int x = 40; x < 48; ++x)
			assert(screen[y * 64 + x] == block || screen[y * 64 + x] == rgb(pictureData[12 + 768 + y * 64 + x]));
		PanelBridge::clear();
	}
	{
		// (Its two pictures the same, as the mansion's garage's two: drawn
		// whole, not nothing.)
		std::vector<uint8_t> same = sceneBytes(1);
		for (size_t i = same.size() - 48; i < same.size(); ++i) same[i] = 3;
		PanelBridge::clear();
		assert(PanelBridge::addItem(same.data(), same.size(), 50, "box"));
		Spec pictureSlots; pictureSlots.slotKind = 2;
		const std::vector<uint8_t> pictureData = panelBytes(pictureSlots);
		char problem[64];
		assert(PanelBridge::load(pictureData.data(), pictureData.size(), problem, sizeof(problem)));
		PanelBridge::layout(64, 16, 0, 1.0, 1.0);
		std::vector<uint32_t> screen(64 * 16, 0);
		PanelBridge::render(screen.data(), 64, 16);
		const uint32_t plain = 0xFF000000u | 3u << 16 | 252u << 8 | 1u;
		int drawn = 0;
		for (int y = 6; y < 10; ++y) for (int x = 40; x < 48; ++x) drawn += screen[y * 64 + x] == plain && rgb(pictureData[12 + 768 + y * 64 + x]) != plain;
		assert(drawn > 0);
		PanelBridge::clear();
	}
	std::puts("PASS: things carried from a scene (only the thing itself; whole where its pictures are the same), kept panel to panel and without one, cleared");
	{
		// Controls over the scene (Sam & Max): the file whole or not at all.
		const std::vector<uint8_t> data = overBytes();
		Source s;
		assert(parse(data.data(), data.size(), s, error));
		assert(s.over && s.rows == 20 && s.mask.size() == 32 * 20 && s.mask[2 * 32 + 4] == 1 && s.mask[0] == 0);
		assert(s.verbs.size() == 3 && s.cursors.size() == 3 && s.cursors[1].rect.width == 3 && s.cursors[2].hotX == 1 && s.cursors[0].mask[0] == 0);
		assert(s.button.rect.x == 0 && s.button.rect.y == 16 && s.button.rect.width == 4 && s.close.x == 22 && s.slotKind == 2 && s.slots.size() == 2 && s.shade == 128);
		for (size_t cut = 1; cut < data.size(); cut += 29) assert(!parse(data.data(), data.size() - cut, s, error));
		OverSpec trailing; trailing.trailing = true;
		OverSpec badVerb; badVerb.pointerVerb = 3;
		OverSpec again; again.pointerVerb = 1;
		OverSpec low; low.buttonY = 18;
		OverSpec farClose; farClose.closeX = 30;
		OverSpec badMask; badMask.maskValue = 3;
		for (const OverSpec &bad : {trailing, badVerb, again, low, farClose, badMask}) {
			const std::vector<uint8_t> b = overBytes(bad);
			assert(!parse(b.data(), b.size(), s, error));
			// (Cut short anywhere, bad or not: refused, nothing written past.)
			for (size_t cut = bad.trailing ? 2 : 1; cut < b.size(); ++cut) assert(!parse(b.data(), b.size() - cut, s, error));
		}
		// (A panel under the scene is none of this.)
		const std::vector<uint8_t> under = panelBytes();
		assert(parse(under.data(), under.size(), s, error) && !s.over && s.cursors.empty());
		// Over a scene at twice the size: shut, only its button; open, every
		// tap the box's (off it or its icon that shuts it, shut).
		Panel::Panel p;
		assert(p.load(data.data(), data.size(), error) && p.over() && !p.isOpen());
		p.layout(64, 40, 0, 2.0, 2.0);
		const Rect b = p.buttonOnScreen();
		assert(b.x == 0 && b.y == 32 && b.width == 8 && b.height == 8);
		Panel::Panel::Hit h = p.hit(2, 34);
		assert(h.panel && h.button && h.verb < 0);
		h = p.hit(30, 20);
		assert(!h.panel && h.verb < 0 && !h.close);
		p.open(true);
		assert(p.isOpen());
		assert(p.hit(0, 0).close && !p.hit(0, 0).icon && p.hit(63, 39).close && p.hit(46, 8).close && p.hit(46, 8).icon);
		h = p.hit(14, 8);
		assert(h.verb == 1 && !h.close);
		assert(p.hit(30, 8).verb == 2 && p.hit(14, 22).item == -1 && !p.hit(14, 22).close);
		std::vector<Item> items(1);
		items[0].name = "rat"; items[0].width = 2; items[0].height = 2; items[0].picture.assign(4, 0xFF00FF00u);
		p.setItems(items);
		assert(p.hit(14, 22).item == 0 && p.hit(30, 22).item == -1);
		// The pointer: walking, look, use, then walking again.
		assert(p.pointerVerb() == 0);
		p.nextVerb(); assert(p.selected() == 1 && p.pointerVerb() == 1);
		p.nextVerb(); assert(p.selected() == 2);
		p.nextVerb(); assert(p.selected() == -1 && p.pointerVerb() == 0);
		// Drawn: the box only where it is drawn, only while open; the
		// button and the pointer (its hot spot where asked), not while open.
		std::vector<uint32_t> screen(64 * 40, 7);
		p.render(screen.data(), 64, 40);
		assert(screen[0] == 7 && screen[63 * 1] == 7 && screen[4 * 64 + 8] == rgb(data[12 + 768 + 2 * 32 + 4]));
		assert(screen[22 * 64 + 16] == 0xFF00FF00u && screen[22 * 64 + 14] != 0xFF00FF00u); // (the rat in the middle of its cell)
		p.open(false);
		std::fill(screen.begin(), screen.end(), 7);
		p.render(screen.data(), 64, 40);
		for (uint32_t c : screen) assert(c == 7);
		p.select(1);
		p.renderControls(screen.data(), 64, 64, 40, 20, 20, true);
		assert(screen[33 * 64 + 1] == rgb(90) && screen[39 * 64 + 7] == rgb(90));
		// (Look's pointer, 3x2 at twice the size, hot spot 1,1 on 20,20: from 18,18.)
		assert(screen[18 * 64 + 18] == 7 && screen[18 * 64 + 20] == rgb(61) && screen[21 * 64 + 23] == rgb(61) && screen[22 * 64 + 24] == 7);
		std::fill(screen.begin(), screen.end(), 7);
		p.renderControls(screen.data(), 64, 64, 40, 20, 20, false);
		assert(screen[18 * 64 + 20] == 7 && screen[33 * 64 + 1] == rgb(90));
		// From 0269 a thing held: its picture the pointer (the rat, 2x2 at
		// twice the size, centred on 20,20: 18,18 to 21,21), the button as
		// before; none past the things carried; let go, the verb's again.
		p.hold(0);
		assert(p.held() == 0);
		std::fill(screen.begin(), screen.end(), 7);
		p.renderControls(screen.data(), 64, 64, 40, 20, 20, true);
		assert(screen[18 * 64 + 18] == 0xFF00FF00u && screen[21 * 64 + 21] == 0xFF00FF00u && screen[17 * 64 + 18] == 7 && screen[18 * 64 + 22] == 7 && screen[22 * 64 + 21] == 7);
		assert(screen[33 * 64 + 1] == rgb(90));
		Rect held = p.controlsBounds(64, 40, 20, 20, true);
		assert(held.contains(18, 18) && held.contains(21, 21) && held.contains(1, 33));
		std::fill(screen.begin(), screen.end(), 7);
		p.renderControls(screen.data(), 64, 64, 40, 20, 20, false);
		assert(screen[18 * 64 + 18] == 7 && screen[33 * 64 + 1] == rgb(90));
		p.hold(1);
		assert(p.held() == -1);
		p.hold(0); p.setItems(std::vector<Item>());
		assert(p.held() == -1);
		p.setItems(items); p.hold(-1);
		std::fill(screen.begin(), screen.end(), 7);
		p.renderControls(screen.data(), 64, 64, 40, 20, 20, true);
		assert(screen[18 * 64 + 20] == rgb(61) && screen[21 * 64 + 21] != 0xFF00FF00u);
		// (One larger than a slot (6x4): fitted to it, 6x3 at twice the size.)
		std::vector<Item> big(1);
		big[0].name = "pole"; big[0].width = 12; big[0].height = 6; big[0].picture.assign(72, 0xFF0000FFu);
		p.setItems(big); p.hold(0);
		std::fill(screen.begin(), screen.end(), 7);
		p.renderControls(screen.data(), 64, 64, 40, 20, 20, true);
		int blue = 0;
		for (uint32_t c : screen) blue += c == 0xFF0000FFu;
		assert(blue == 12 * 6 && screen[17 * 64 + 14] == 0xFF0000FFu && screen[22 * 64 + 25] == 0xFF0000FFu && screen[16 * 64 + 14] == 7);
		p.setItems(items); p.hold(-1);
		// Under the scene: no button, nothing drawn, never open.
		Panel::Panel under2;
		assert(under2.load(under.data(), under.size(), error) && !under2.over());
		under2.open(true);
		assert(!under2.isOpen() && under2.buttonOnScreen().width == 0);
		// The bridge's codes: 5 the button, 6 off the box, 7 its icon.
		char problem[64];
		int index;
		assert(PanelBridge::load(data.data(), data.size(), problem, sizeof(problem)) && PanelBridge::over());
		PanelBridge::layout(64, 40, 0, 2.0, 2.0);
		assert(PanelBridge::hit(2, 34, index) == 5);
		PanelBridge::open(true);
		assert(PanelBridge::isOpen() && PanelBridge::hit(0, 0, index) == 6 && PanelBridge::hit(46, 8, index) == 7);
		assert(PanelBridge::hit(14, 8, index) == 2 && index == 1);
		int x, y, w, hh;
		assert(PanelBridge::buttonRect(x, y, w, hh) && x == 0 && y == 32 && PanelBridge::closeRect(x, y, w, hh) && x == 44 && y == 6);
		PanelBridge::nextVerb();
		assert(PanelBridge::pointerVerb() == 1);
		PanelBridge::clear();
		// More carried than the box's cells (Sam & Max's, The Dig's): the last
		// cell turns the page (an arrow drawn there), the others show the
		// things on it; past the last page, the first again; as many as the
		// cells, none to turn.
		{
			Panel::Panel m;
			assert(m.load(data.data(), data.size(), error));
			m.layout(64, 40, 0, 2.0, 2.0);
			m.open(true);
			std::vector<Item> three(3, items[0]);
			m.setItems(three);
			assert(m.hit(14, 22).item == 0 && m.hit(30, 22).item == -1 && m.hit(30, 22).arrow == 1);
			std::vector<uint32_t> shown(64 * 40, 7);
			m.render(shown.data(), 64, 40);
			int white = 0;
			for (int y = 20; y < 28; ++y) for (int x = 28; x < 40; ++x) white += shown[y * 64 + x] == 0xFFFFFFFFu;
			assert(white > 0 && shown[22 * 64 + 16] == 0xFF00FF00u);
			m.scroll(1); assert(m.firstItem() == 1 && m.hit(14, 22).item == 1);
			m.scroll(1); assert(m.firstItem() == 2 && m.hit(14, 22).item == 2);
			m.scroll(1); assert(m.firstItem() == 0);
			m.scroll(-1); assert(m.firstItem() == 2);
			m.setItems(std::vector<Item>(2, items[0]));
			assert(m.firstItem() == 0 && m.hit(30, 22).item == 1 && m.hit(30, 22).arrow == 0);
		}
		// Shaded (The Dig's grid): the scene there darkened by the shade, a
		// thing carried in a cell drawn over it; a tap there is the box's.
		OverSpec shadedSpec; shadedSpec.shaded = true;
		const std::vector<uint8_t> grid = overBytes(shadedSpec);
		Panel::Panel q;
		assert(q.load(grid.data(), grid.size(), error));
		q.layout(64, 40, 0, 2.0, 2.0);
		q.open(true);
		std::vector<uint32_t> scene(64 * 40, 0xFF6040C8u);
		q.render(scene.data(), 64, 40);
		assert(scene[30 * 64 + 20] == (0xFF000000u | (0x60 * 128 / 255) << 16 | (0x40 * 128 / 255) << 8 | (0xC8 * 128 / 255)));
		assert(scene[0] == 0xFF6040C8u && scene[10 * 64 + 20] == rgb(grid[12 + 768 + 5 * 32 + 10]));
		assert(!q.hit(20, 30).close && q.hit(20, 30).panel);
	}
	{
		// One tap does what fits (The Dig's): what can be taken is, what is
		// shut opens, else it is looked at.
		Thing small; small.pictures = 2; small.shown = 1; small.differs = true; small.width = small.height = 10;
		Outcome o = decide(kAct, small, "rock");
		assert(o.result == kTake && o.picture == 0);
		Thing shut; shut.pictures = 2; shut.shown = 0; shut.differs = true; shut.width = shut.height = 100;
		o = decide(kAct, shut, "hatch");
		assert(o.result == kShow && o.picture == 1);
		Thing wall; wall.pictures = 0; wall.width = wall.height = 100;
		o = decide(kAct, wall, "space");
		assert(o.result == kSay && o.say == "Space.");
		// (No walking, the first verb the tap: the pointer is it.)
		std::vector<uint8_t> tapOnly = overBytes();
		tapOnly[4 + 8 + 768 + 2 * 32 * 20 + 1] = kAct;
		Panel::Panel t;
		assert(t.load(tapOnly.data(), tapOnly.size(), error) && t.walkVerb() == -1 && t.pointerVerb() == 0 && t.kindOf(0) == kAct);
	}
	std::puts("PASS: controls over the scene (a box from its button, shut off it or by its icon; the pointer round its verbs; drawn only where drawn, darkened where shaded; one tap doing what fits)");
	{
		// Full Throttle's coin ("SVI3"): the file whole or not at all.
		const std::vector<uint8_t> data = coinBytes();
		Source s;
		assert(parse(data.data(), data.size(), s, error));
		assert(s.coin && s.over && s.button.pixels.empty() && s.cursors.size() == 2 && s.cursors[0].rect.width == 3);
		assert(s.coinPicture.rect.width == 12 && s.coinPicture.rect.height == 10 && s.coinPicture.hotX == 6 && s.coinPicture.hotY == 5);
		assert(s.coinPicture.mask[0] == 0 && s.coinPicture.mask[1] == 1 && s.nameX == 6 && s.nameY == 7 && s.nameInk == 33);
		assert(s.verbs.size() == 2 && s.verbs[0].litMask.size() == 24 && s.verbs[0].litMask[0] == 0 && s.verbs[1].kind == kHand && s.verbs[1].litMask.size() == 80);
		assert(s.upPicture.rect.x == 5 && s.upPicture.pixels[0] == 150 && s.downPicture.rect.x == 20 && s.downPicture.pixels[5] == 151);
		for (size_t cut = 1; cut < data.size(); ++cut) assert(!parse(data.data(), data.size() - cut, s, error));
		CoinSpec trailing; trailing.trailing = true;
		CoinSpec off; off.lookX = 8; // (a part off the coin)
		CoinSpec none; none.handWidth = none.handHeight = 0; // (a part of nothing)
		CoinSpec big; big.coinWidth = 300;
		CoinSpec kind; kind.lookKind = kHand + 1;
		for (const CoinSpec &bad : {trailing, off, none, big, kind}) {
			const std::vector<uint8_t> b = coinBytes(bad);
			assert(!parse(b.data(), b.size(), s, error));
		}
		// (Sam & Max's controls are not a coin.)
		const std::vector<uint8_t> sam = overBytes();
		assert(parse(sam.data(), sam.size(), s, error) && !s.coin);
		Panel::Panel q;
		assert(q.load(sam.data(), sam.size(), error));
		q.layout(64, 40, 0, 2.0, 2.0);
		q.openCoin(32, 20, "rat");
		assert(!q.coin() && !q.coinOpen() && q.coinVerb(26, 14) == -1);
		// At twice the size: the pointer walks; no button.
		Panel::Panel p;
		assert(p.load(data.data(), data.size(), error) && p.coin() && p.over());
		p.layout(64, 40, 0, 2.0, 2.0);
		assert(p.pointerVerb() == -1 && p.buttonOnScreen().width == 0 && !p.hit(30, 20).panel);
		// Held at 32,20: its anchor there (its top left 20,10), the parts
		// under a point (the smaller where one lies in another), none off them.
		p.openCoin(32, 20, "A");
		assert(p.coinOpen() && p.coinLit() == -1);
		Rect c = p.coinOnScreen();
		assert(c.x == 20 && c.y == 10 && c.width == 24 && c.height == 20);
		assert(p.coinVerb(26, 14) == 0 && p.coinVerb(22, 24) == 1 && p.coinVerb(20, 28) == -1 && p.coinVerb(19, 14) == -1 && p.coinVerb(44, 14) == -1);
		const Rect part = p.partOnScreen(0);
		assert(part.x == 24 && part.y == 12 && part.width == 12 && part.height == 8 && p.partOnScreen(2).width == 0);
		// Kept on the screen near its edges.
		p.openCoin(0, 0, "A");
		assert(p.coinOnScreen().x == 0 && p.coinOnScreen().y == 0);
		p.openCoin(64, 40, "A");
		assert(p.coinOnScreen().x == 40 && p.coinOnScreen().y == 20);
		// Drawn over the scene: the coin where it is drawn, the scene through
		// its hole and corner; the part lit (the scene where its lit picture
		// is clear); the name in its colour over it.
		p.openCoin(32, 20, "A");
		std::vector<uint32_t> screen(64 * 40, 7);
		p.renderCoin(screen.data(), 64, 64, 40);
		assert(screen[10 * 64 + 20] == 7 && screen[10 * 64 + 22] == rgb(101) && screen[22 * 64 + 34] == 7 && screen[9 * 64 + 22] == 7);
		assert(screen[24 * 64 + 28] == rgb(33)); // (the name's 'A' at 4,7 of the coin)
		// (A long name past the coin's edges, not cut at them.)
		p.openCoin(32, 20, "AAAAAAAA");
		std::fill(screen.begin(), screen.end(), 7);
		p.renderCoin(screen.data(), 64, 64, 40);
		assert(screen[24 * 64 + 2] == rgb(33) && screen[24 * 64 + 60] == rgb(33));
		p.openCoin(32, 20, "A");
		p.lightCoin(0);
		assert(p.coinLit() == 0);
		std::fill(screen.begin(), screen.end(), 7);
		p.renderCoin(screen.data(), 64, 64, 40);
		assert(screen[12 * 64 + 24] == 7 && screen[12 * 64 + 26] == rgb(200) && screen[18 * 64 + 34] == rgb(200));
		p.lightCoin(5);
		assert(p.coinLit() == -1);
		p.shutCoin();
		std::fill(screen.begin(), screen.end(), 7);
		p.renderCoin(screen.data(), 64, 64, 40);
		for (uint32_t v : screen) assert(v == 7);
		assert(p.coinVerb(26, 14) == -1);
		p.lightCoin(0);
		assert(p.coinLit() == -1);
		// Its pointer is the one, wherever: drawn at its hot spot.
		p.renderControls(screen.data(), 64, 64, 40, 20, 20, true);
		assert(screen[18 * 64 + 18] == rgb(60) && screen[21 * 64 + 23] == rgb(60));
		// Its box: its arrows (not the coin's verbs) and cells; a thing at a
		// time each way; an arrow drawn only where there is more that way.
		p.open(true);
		Panel::Panel::Hit h = p.hit(12, 9);
		assert(h.arrow == -1 && !h.close && p.hit(42, 9).arrow == 1 && p.hit(12, 6).verb == -1 && p.hit(12, 6).arrow == 0 && !p.hit(12, 6).close && p.hit(0, 0).close);
		std::vector<Item> items(5);
		for (Item &i : items) { i.name = "rat"; i.width = 2; i.height = 2; i.picture.assign(4, 0xFF00FF00u); }
		p.setItems(items);
		assert(p.hit(18, 22).item == 0 && p.hit(30, 22).item == 1);
		std::fill(screen.begin(), screen.end(), 7);
		p.render(screen.data(), 64, 40);
		assert(screen[8 * 64 + 10] != rgb(150) && screen[8 * 64 + 40] == rgb(151));
		p.scroll(1);
		assert(p.firstItem() == 1 && p.hit(18, 22).item == 1);
		p.render(screen.data(), 64, 40);
		assert(screen[8 * 64 + 10] == rgb(150) && screen[8 * 64 + 40] == rgb(151));
		p.scroll(10);
		assert(p.firstItem() == 3);
		std::fill(screen.begin(), screen.end(), 7);
		p.render(screen.data(), 64, 40);
		assert(screen[8 * 64 + 10] == rgb(150) && screen[8 * 64 + 40] != rgb(151));
		p.scroll(-10);
		assert(p.firstItem() == 0);
		items.resize(2);
		p.setItems(items);
		std::fill(screen.begin(), screen.end(), 7);
		p.render(screen.data(), 64, 40);
		assert(screen[8 * 64 + 10] != rgb(150) && screen[8 * 64 + 40] != rgb(151));
		// The bridge: the coin, its parts, the box's arrows (code 4); its
		// parts are not on the panel.
		char problem[64];
		int index, x, y, w, hh;
		assert(PanelBridge::load(data.data(), data.size(), problem, sizeof(problem)) && PanelBridge::coin() && PanelBridge::over());
		PanelBridge::layout(64, 40, 0, 2.0, 2.0);
		assert(!PanelBridge::verbShown(0) && !PanelBridge::verbRect(0, x, y, w, hh) && PanelBridge::pointerVerb() == -1);
		assert(!PanelBridge::coinOpen() && !PanelBridge::coinRect(x, y, w, hh) && !PanelBridge::partRect(0, x, y, w, hh));
		PanelBridge::openCoin(32, 20, "rat");
		assert(PanelBridge::coinOpen() && PanelBridge::coinRect(x, y, w, hh) && x == 20 && y == 10 && w == 24 && hh == 20);
		assert(PanelBridge::partRect(1, x, y, w, hh) && x == 22 && y == 10 && w == 20 && hh == 16);
		assert(PanelBridge::coinVerb(26, 14) == 0 && PanelBridge::verbKind(1) == kHand);
		PanelBridge::lightCoin(1);
		assert(PanelBridge::coinLit() == 1);
		PanelBridge::shutCoin();
		assert(!PanelBridge::coinOpen() && PanelBridge::coinLit() == -1);
		PanelBridge::open(true);
		assert(PanelBridge::hit(12, 9, index) == 4 && index == -1 && PanelBridge::hit(42, 9, index) == 4 && index == 1 && PanelBridge::hit(0, 0, index) == 6);
		assert(PanelBridge::arrows());
		PanelBridge::clear();
		assert(!PanelBridge::coin());
		// The Curse's: the name on its own line at the bottom, wherever the
		// coin is (not on the coin); a box with no arrows to show or tap.
		CoinSpec curse; curse.line = true; curse.arrows = false;
		const std::vector<uint8_t> chest = coinBytes(curse);
		Panel::Panel k;
		assert(k.load(chest.data(), chest.size(), error) && k.coin() && !k.arrows());
		k.layout(64, 40, 0, 2.0, 2.0);
		k.openCoin(32, 20, "A");
		std::fill(screen.begin(), screen.end(), 7);
		k.renderCoin(screen.data(), 64, 64, 40);
		// ('A' 4 wide, 3 rows at twice the size: centred on 32, from row 36.)
		assert(screen[36 * 64 + 28] == rgb(33) && screen[24 * 64 + 28] != rgb(33));
		k.openCoin(10, 8, "A");
		std::fill(screen.begin(), screen.end(), 7);
		k.renderCoin(screen.data(), 64, 64, 40);
		assert(screen[36 * 64 + 28] == rgb(33));
		k.open(true);
		assert(k.hit(12, 9).arrow == 0 && k.hit(42, 9).arrow == 0);
		std::vector<Item> many(5);
		for (Item &i : many) { i.name = "rat"; i.width = 2; i.height = 2; i.picture.assign(4, 0xFF00FF00u); }
		k.setItems(many);
		std::fill(screen.begin(), screen.end(), 7);
		k.render(screen.data(), 64, 40);
		for (uint32_t v : screen) assert(v != rgb(150) && v != rgb(151));
		assert(PanelBridge::load(chest.data(), chest.size(), problem, sizeof(problem)) && !PanelBridge::arrows());
		PanelBridge::clear();
	}
	{
		// Full Throttle's hand: what can be taken is, what is shut opens, what
		// is open shuts, else it doesn't work.
		Thing small; small.pictures = 2; small.shown = 1; small.differs = true; small.width = small.height = 10;
		Outcome o = decide(kHand, small, "wrench");
		assert(o.result == kTake && o.picture == 0);
		Thing shut; shut.pictures = 2; shut.shown = 0; shut.differs = true; shut.width = shut.height = 100;
		o = decide(kHand, shut, "door");
		assert(o.result == kShow && o.picture == 1);
		shut.shown = 1;
		o = decide(kHand, shut, "door");
		assert(o.result == kShow && o.picture == 0);
		Thing wall; wall.pictures = 0; wall.width = wall.height = 100;
		o = decide(kHand, wall, "wall");
		assert(o.result == kSay && o.say == "That doesn't seem to work.");
	}
	std::puts("PASS: Full Throttle's coin (read whole; held over a thing where it is, kept on screen; the part under a point, the smaller in another; drawn with the scene through, a part lit, the name; its box's arrows a thing at a time, shown where there is more; its pointer; the hand; The Curse's name on its own line, its box without arrows)");
	{
		// Loom's distaff ("SVI4"): the file whole or not at all.
		const std::vector<uint8_t> data = distaffBytes();
		Source s;
		assert(parse(data.data(), data.size(), s, error));
		assert(s.distaff && !s.over && s.verbs.size() == 3 && s.verbs[1].kind == kNote && s.verbs[1].id == 2 && s.icon.x == 40 && s.icon.height == 8);
		assert(s.drafts.size() == 3 && s.drafts[0].name == "Opening" && s.drafts[0].notes[0] == 4 && s.drafts[0].notes[3] == 2 && s.drafts[1].notes[2] == 2);
		for (size_t cut = 1; cut < data.size(); ++cut) assert(!parse(data.data(), data.size() - cut, s, error));
		DistaffSpec trailing; trailing.trailing = true;
		DistaffSpec far; far.noteId = 8; // (no such note)
		DistaffSpec notNote; notNote.noteKind = kLook; // (a verb that is no note)
		DistaffSpec off; off.iconX = 60; // (its box off the panel)
		DistaffSpec bits; bits.draftBits = 0x1000;
		DistaffSpec panel; panel.asPanel = true; // (notes on a panel that is no distaff)
		for (const DistaffSpec &bad : {trailing, far, notNote, off, bits, panel}) {
			const std::vector<uint8_t> b = distaffBytes(bad);
			assert(!parse(b.data(), b.size(), s, error));
		}
		// Notes played: each lit; the fourth spins the draft they make (its
		// index; 16 more backwards; one the same both ways forwards; none -2).
		Panel::Panel p;
		assert(p.load(data.data(), data.size(), error) && p.distaff() && !p.coin() && !p.over());
		assert(p.play(2) == -1 && p.selected() == 2 && p.play(0) == -1 && p.play(2) == -1 && p.played() == 3);
		assert(p.play(1) == 0 && p.played() == 0);
		assert(p.play(1) == -1 && p.play(2) == -1 && p.play(0) == -1 && p.play(2) == 16);
		assert(p.play(0) == -1 && p.play(1) == -1 && p.play(1) == -1 && p.play(0) == 1);
		assert(p.play(1) == -1 && p.play(1) == -1 && p.play(1) == -1 && p.play(1) == -2 && p.played() == 0);
		assert(p.play(5) == -1 && p.play(-1) == -1 && p.played() == 0);
		p.play(0); p.clearPlayed();
		assert(p.played() == 0);
		// Drawn under the scene: the note lit; no sentence line; the thing
		// chosen fitted in its box, until let go.
		p.layout(64, 200, 184, 1.0, 1.0);
		p.select(1);
		p.setSentence("A");
		std::vector<uint32_t> screen(64 * 200, 7);
		p.render(screen.data(), 64, 200);
		assert(screen[186 * 64 + 10] == rgb(201) && screen[186 * 64 + 2] == rgb(data[12 + 768 + 2 * 64 + 2]) && screen[184 * 64] == rgb(data[12 + 768]));
		Item thing; thing.name = "leaf"; thing.width = thing.height = 2; thing.picture.assign(4, 0xFF00FF00u);
		p.choose(thing);
		assert(p.hasChosen());
		p.render(screen.data(), 64, 200);
		assert(screen[(184 + 7) * 64 + 47] == 0xFF00FF00u && screen[(184 + 4) * 64 + 40] != 0xFF00FF00u);
		p.unchoose();
		p.render(screen.data(), 64, 200);
		assert(!p.hasChosen() && screen[(184 + 7) * 64 + 47] != 0xFF00FF00u);
		// (From 0348 the notes not known yet greyed, a third as bright: with
		// three known, g (id 4) greyed, c and e (0 and 2) as drawn; with all,
		// none.)
		auto greyed = [](uint32_t c) {
			const uint32_t v = (((c >> 16) & 0xFF) + ((c >> 8) & 0xFF) + (c & 0xFF)) / 9;
			return (c & 0xFF000000u) | v << 16 | v << 8 | v;
		};
		p.select(-1);
		assert(p.notesKnown() == 8);
		p.setNotesKnown(3);
		p.render(screen.data(), 64, 200);
		const uint32_t g = rgb(data[12 + 768 + 2 * 64 + 18]), cNote = rgb(data[12 + 768 + 2 * 64 + 2]), eNote = rgb(data[12 + 768 + 3 * 64 + 12]);
		assert(p.notesKnown() == 3 && screen[186 * 64 + 18] == greyed(g) && greyed(g) != g && screen[186 * 64 + 2] == cNote && screen[187 * 64 + 12] == eNote);
		assert(screen[186 * 64 + 30] == rgb(data[12 + 768 + 2 * 64 + 30])); // (not a note: as drawn)
		p.setNotesKnown(8);
		p.render(screen.data(), 64, 200);
		assert(screen[186 * 64 + 18] == g);
		p.setNotesKnown(-2); assert(p.notesKnown() == 0); p.setNotesKnown(12); assert(p.notesKnown() == 8);
		// (Not a distaff: no notes played.)
		const std::vector<uint8_t> under = panelBytes();
		Panel::Panel q;
		assert(q.load(under.data(), under.size(), error) && !q.distaff() && q.play(0) == -1);
		// The bridge: its notes' verbs, drafts, the thing chosen from a scene.
		char problem[64], name[16];
		int verb, notes[4], x, y, w, h;
		assert(PanelBridge::load(data.data(), data.size(), problem, sizeof(problem)) && PanelBridge::distaff() && !PanelBridge::coin());
		PanelBridge::layout(64, 200, 184, 1.0, 1.0);
		assert(PanelBridge::draftCount() == 3 && PanelBridge::draftName(2, name, sizeof(name)) == 4 && !std::strcmp(name, "Calm"));
		assert(PanelBridge::draftNotes(1, notes) && notes[0] == 0 && notes[1] == 2 && !PanelBridge::draftNotes(3, notes));
		assert(PanelBridge::noteVerb(4, verb) && verb == 2 && !PanelBridge::noteVerb(7, verb));
		assert(PanelBridge::hit(12, 187, verb) == 2 && verb == 1 && PanelBridge::play(verb) == -1 && PanelBridge::playedNotes() == 1);
		PanelBridge::clearPlayed();
		assert(PanelBridge::playedNotes() == 0 && PanelBridge::iconRect(x, y, w, h) && x == 40 && y == 188 && w == 16 && h == 8);
		const std::vector<uint8_t> scene = sceneBytes(1);
		assert(!PanelBridge::choose(scene.data(), scene.size(), 51, "mug") && !PanelBridge::chosen());
		assert(PanelBridge::choose(scene.data(), scene.size(), 50, "mug") && PanelBridge::chosen());
		PanelBridge::unchoose();
		assert(!PanelBridge::chosen());
		// (One shown in its picture 0, a thing shut: drawn whole, centred.)
		const std::vector<uint8_t> shut = sceneBytes(0);
		assert(PanelBridge::choose(shut.data(), shut.size(), 50, "mug", 0) && PanelBridge::chosen());
		std::vector<uint32_t> box(64 * 200, 7);
		PanelBridge::render(box.data(), 64, 200);
		assert(box[192 * 64 + 48] == (0xFF000000u | 3u << 16 | 252u << 8 | 1u) && box[192 * 64 + 42] != (0xFF000000u | 3u << 16 | 252u << 8 | 1u));
		PanelBridge::unchoose();
		PanelBridge::clear();
		assert(!PanelBridge::distaff() && !PanelBridge::iconRect(x, y, w, h));
		// (A panel that is no distaff takes no thing chosen.)
		assert(PanelBridge::load(under.data(), under.size(), problem, sizeof(problem)) && !PanelBridge::choose(scene.data(), scene.size(), 50, "mug"));
		PanelBridge::clear();
	}
	std::puts("PASS: Loom's distaff (read whole; its notes lit, four spinning a draft forwards or backwards, or none; no sentence line; the thing chosen in its box; from 0348 the notes not known greyed)");

	// Where each draws (from 0243, the screen drawn in parts): every pixel
	// render, the coin, the controls and speech draw is inside the bounds
	// each says (drawn onto screens of one colour, three colours, so none is
	// missed), for panels under the scene (names and pictures), over it
	// (open and shut, the pointer anywhere, half off the screen), a coin
	// held anywhere and a distaff, at several scales; none when nothing is
	// drawn. The panel composed: as render composes it.
	{
		auto inside = [](const Rect &r, int W, int H, const std::function<void(uint32_t *)> &draw) {
			bool any = false;
			for (uint32_t fill : {0x00000000u, 0xFFFFFFFFu, 0x80123456u}) {
				std::vector<uint32_t> s((size_t)W * H, fill);
				draw(s.data());
				for (int y = 0; y < H; ++y)
					for (int x = 0; x < W; ++x)
						if (s[(size_t)y * W + x] != fill) { assert(r.contains(x, y)); any = true; }
			}
			return any;
		};
		Spec pictures; pictures.slotKind = 2;
		const std::vector<std::vector<uint8_t> > panels = {panelBytes(), panelBytes(pictures), overBytes(), coinBytes(), distaffBytes()};
		int drew = 0;
		for (size_t k = 0; k < panels.size(); ++k) {
			Panel::Panel p;
			std::string problem;
			assert(p.load(panels[k].data(), panels[k].size(), problem));
			std::vector<Item> items(5);
			for (size_t i = 0; i < items.size(); ++i) { items[i].name = "AB"; items[i].width = 3; items[i].height = 2; items[i].picture.assign(6, 0xFF0000FFu); }
			p.setItems(items);
			p.setSentence("ABBA");
			for (const double scale : {1.0, 2.0, 3.5}) {
				const int W = (int)(64 * scale) + 7, H = (int)(40 * scale) + 9;
				p.layout(W, H, p.over() ? 3 : H - p.rowsAt(scale), scale, scale / 1.2);
				for (int state = 0; state < 4; ++state) {
					p.select(state - 1);
					p.hold(state == 3 ? 4 : -1); // (from 0269 a thing held as the pointer)
					p.open(state & 1);
					if (p.coin()) { if (state) p.openCoin(state * W / 3, state * H / 3, "AAAAAAAAAAAA"); else p.shutCoin(); p.lightCoin(state - 1); }
					drew += inside(p.renderBounds(H), W, H, [&](uint32_t *s) { p.render(s, W, H); });
					drew += inside(p.coinBounds(W, H), W, H, [&](uint32_t *s) { p.renderCoin(s, W, W, H); });
					for (const int px : {-30, 5, W / 2, W - 2})
						drew += inside(p.controlsBounds(W, H, px, px / 2, state != 2), W, H, [&](uint32_t *s) { p.renderControls(s, W, W, H, px, px / 2, state != 2); });
					for (const int cx : {-40, 3, W / 2, W + 20}) {
						const int from = 5, across = W - 9, limit = H - 4 * state;
						Rect r = p.sayBounds(across, limit, "AB BA AAB BBA ABAB AB", cx, cx / 3 + 4, scale, scale / 1.2);
						r.x += from;
						drew += inside(r, W, H, [&](uint32_t *s) { p.say(s + from, W, across, limit, "AB BA AAB BBA ABAB AB", cx, cx / 3 + 4, scale, scale / 1.2, 0xFFABCDEFu); });
					}
				}
			}
			// (Shut over the scene, a coin not held: nothing, and no bounds.)
			if (p.over()) { p.open(false); assert(p.renderBounds(1000).width == 0); }
			if (p.coin()) { p.shutCoin(); assert(p.coinBounds(1000, 1000).width == 0); }
		}
		assert(drew > 100);
		// Through the bridge: the same, and the panel as composed.
		const std::vector<uint8_t> under = panelBytes();
		char problem[64];
		assert(PanelBridge::load(under.data(), under.size(), problem, sizeof(problem)));
		PanelBridge::layout(200, 100, 60, 2.0, 2.0);
		int x, y, w, h;
		assert(PanelBridge::renderBounds(100, x, y, w, h) && x == 0 && y == 60 && w == 200 && h == 32);
		assert(!PanelBridge::coinBounds(200, 100, x, y, w, h) && !PanelBridge::controlsBounds(200, 100, 10, 10, true, x, y, w, h));
		assert(PanelBridge::sayBounds(200, 60, "AB", 100, 50, 2.0, 2.0, x, y, w, h) && y + h <= 60 && x >= 0 && x + w <= 200);
		assert(!PanelBridge::sayBounds(200, 60, "", 100, 50, 2.0, 2.0, x, y, w, h));
		const int pixels = PanelBridge::composed(nullptr, 0);
		assert(pixels == PanelBridge::columns() * PanelBridge::rows());
		std::vector<unsigned int> canvas(pixels);
		assert(PanelBridge::composed(canvas.data(), pixels) == pixels);
		Panel::Panel same;
		std::string why;
		assert(same.load(under.data(), under.size(), why));
		std::vector<uint32_t> composed;
		same.compose(composed);
		assert(std::equal(composed.begin(), composed.end(), canvas.begin()));
		PanelBridge::clear();
	}
	std::puts("PASS: where each draws (the panel, its box over the scene, the coin, the controls, speech: every pixel drawn inside its bounds, at several scales, half off the screen; none when nothing is); the panel as composed");
	// (From 0294) Who stands under a thing their game gives to them through
	// (kWorldGivesThrough's rule, worldStandsUnder): within its box, or no
	// more than 16 pixels to either side and 32 above or below it, how far;
	// else none (Monkey Island 2's cartographer 23 below his thing; Monkey
	// Island's Otis 11 to its left, the jail's rat 54 away). Each game named
	// once, a later one, by entry 80; each of kWorldGivenAs one of its cast
	// in that place. (From 0394 Zak's too, an oldest game's: entry 19, class
	// 4, its classOfIs mask; never the mansion's.)
	{
		using namespace WorldCatalog;
		assert(worldStandsUnder(161, 119, 152, 72, 16, 24) == 23 && worldStandsUnder(21, 122, 32, 72, 40, 48) == 13 && worldStandsUnder(126, 112, 32, 72, 40, 48) == -1);
		assert(worldStandsUnder(160, 80, 152, 72, 16, 24) == 0 && worldStandsUnder(135, 152, 120, 72, 32, 48) == 32 && worldStandsUnder(135, 153, 120, 72, 32, 48) == -1);
		assert(worldStandsUnder(168, 80, 152, 72, 16, 24) == 0 && worldStandsUnder(184, 80, 152, 72, 16, 24) == 16 && worldStandsUnder(185, 80, 152, 72, 16, 24) == -1 && worldStandsUnder(136, 40, 152, 72, 16, 24) == 48);
		for (const WorldGivesThrough &g : kWorldGivesThrough) {
			assert(g.game >= 0 && g.game < (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0])) && worldGivesThrough(g.game) == &g && strcmp(kWorldGames[g.game].gameid, "maniac"));
			if (!strcmp(kWorldGames[g.game].gameid, "zak")) assert(g.entry == 19 && g.cls == 4);
			else assert(g.entry == 80 && (g.cls == 0 || g.cls == 5) && !worldHome(g.game));
		}
		assert(worldGivesThrough(0) && worldGivesThrough(0)->cls == 5 && !worldGivesThrough(2) && !worldGivesThrough(10));
		for (const WorldGivenAs &a : kWorldGivenAs) {
			bool cast = false;
			for (const WorldCastGuest &c : kWorldCast) cast = cast || (c.game == a.game && c.room == a.room && c.guest.costume == a.costume);
			assert(cast && a.object > 0 && worldGivenAs(a.game, a.room, a.costume) == &a);
		}
	}
	std::puts("PASS: who is given to through a thing (the one standing under it, by how far; the games and their rows)");
	// (From 0296) A later game's values kept (kWorldKeptValues): each value
	// reader of one reads a value its game keeps, or none, and asks nothing
	// the export does not play for one (its people, kids, marks, power, later
	// steps); each place whose entry reads one (kWorldValueArrivals) reads a
	// kept value, from `first` to `last` among the values it holds, a place
	// once, found by its game and room; its answer's object none of a thing
	// nor of the cast. Monkey Island's: the ghost crew (236), the trials (195)
	// and the SCUMM Bar at 3.
	{
		using namespace WorldCatalog;
		auto holds = [](int game, int var, int value) {
			for (const WorldKeptValue &k : kWorldKeptValues) for (short x : k.values) if (k.game == game && k.var == var && x == value && x) return true;
			if (const WorldValueBits *b = worldValueBits(game, var)) for (short x : b->values) if (x == value && x) return true; // (from 0444 several bits at once: Loom's room 38)
			return false;
		};
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (!strcmp(kWorldGames[v.game].gameid, "maniac")) continue;
			assert(!v.reads || worldKeptValue(v.game, v.reads) || worldCarriedValue(v.game, v.reads) || worldValueBits(v.game, v.reads)); // (from 0347 things carried too; from 0379 several bits at once)
			// (From 0311 one of its people as its `need` where kWorldCastActors
			// names the actor its entries make them. From 0313 one of the cast
			// given to through a thing of the place: see below. From 0506 one
			// of the people of a game of things held (kWorldHeldThings), given
			// to as they stand: Sam & Max's psychic repairman, room 30. From 0642 or in a place whose watchers answer Gives,
			// kWorldGiveWatchers.)
			assert((!worldValueNeedsPerson(v) || worldCastActor(v.game, v.need - kWorldPersonThing)) && (v.object < kWorldPersonThing || (v.kind == kWorldVerbGive && (worldGivenAs(v.game, v.room, v.object - kWorldPersonThing) || worldHeldThing(v.game) || worldGiveWatcherStand(v.game, v.room) > 0))) && (!v.kids || worldSwitchChooses(v.game)) /* (from 0640 a game whose switch chooses its players) */ && !v.marks && !v.powered && !v.later);
		}
		for (const WorldValueArrival &w : kWorldValueArrivals) {
			// (From 0465 a game's money too, any count from `first`: Fate of
			// Atlantis's beads, Iceland's ice cave.)
			assert(w.game >= 0 && w.game < (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0])) && (worldKeptValue(w.game, w.var) || worldValueBits(w.game, w.var) || worldMoneyValue(w.game, w.var)) && w.first > 0 && w.first <= w.last); // (from 0444 or several bits at once)
			for (int x = w.first; !worldMoneyValue(w.game, w.var) && x <= w.last; ++x) assert(holds(w.game, w.var, x));
			// (From 0353 a place's later rows another value's: Loom's room 18.)
			const WorldValueArrival *firstRow = worldValueArrival(w.game, w.room);
			assert(firstRow == &w || (firstRow && firstRow < &w && (firstRow->var != w.var || firstRow->first != w.first ||
				(firstRow->also == w.also && firstRow->alsoValue != w.alsoValue && worldArrivalNeed(w) == w.also)))); // (from 0356 or another value of it: room 22's levels; from 0424 or its `also` at another, its own need: Day of the Tentacle's lab)
		}
		assert(kWorldArrivalAnswer > kWorldPersonThing && kWorldArrivalAnswer < 0xFFFF);
		assert(worldKeptValue(0, 236) && worldKeptValue(0, 195) && holds(0, 195, 3) && !holds(0, 195, 4) && !worldKeptValue(1, 195));
		assert(worldValueArrival(0, 28) && worldValueArrival(0, 28)->var == 195 && !worldValueArrival(0, 29) && !worldValueArrival(10, 28));
	}
	std::puts("PASS: a later game's values kept (its value readers, the places whose entries read one; Monkey Island's rows)");
	// (From 0297) Monkey Island's trials and its grog: a value kept that its
	// game only adds to (kWorldKeptCounts) is a kept value; the trials' rows
	// read the treasure's own bit and the trials done; the holders
	// (kWorldHolders) are things of a place, their fill one of their uses, the
	// values their answers are filed under told apart (worldHolderCode), their
	// clock as long as its parts and a wad from before its end; their kept
	// values (kWorldHeld, kWorldHeldFor) no game variable, nor kept values of
	// another game; a cast member gone so goes by a kept value; the dock
	// (room 83) a place of its map, its two ways to the harbour street.
	{
		using namespace WorldCatalog;
		for (const WorldKeptCount &k : kWorldKeptCounts) assert(worldKeptValue(k.game, k.var));
		assert(worldKeptCount(0, 195) && !worldKeptCount(0, 236) && !worldKeptCount(10, 195));
		assert(worldKeptCount(3, 182)); // (from 0364 the Last Crusade's knock-outs)
		bool dig = false, idol = false;
		for (const WorldValueReader &v : kWorldValueReaders) {
			dig = dig || (v.game == 0 && v.room == 64 && v.object == 726 && v.kind == kWorldVerbUse && v.with == 410 && v.reads == 0x8000 + 86);
			idol = idol || (v.game == 0 && v.room == 42 && v.object == 586 && v.kind == kWorldVerbPickUp && !v.with && v.reads == 195);
		}
		assert(dig && idol && worldKeptValue(0, 0x8000 + 85) && worldKeptValue(0, 0x8000 + 86));
		for (const WorldHolder &h : kWorldHolders) {
			assert(h.game >= 0 && h.game < (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0])) && h.first > 0 && h.first <= h.last && h.script > 0 && h.frame > 0 && h.rate > 0 && h.amount > 0);
			assert(worldHolderOf(h.game) == &h && worldHolder(h.game, h.room, h.first) && worldHolder(h.game, h.room, h.last) && !worldHolder(h.game, h.room, h.last + 1) && !worldHolder(h.game, h.room + 1, h.first));
			assert(worldHolderUse(h.game, h.fillRoom, h.fill) && !worldHolder(h.game, h.fillRoom, h.fill));
			for (int k = 0; k < 3; ++k) assert(h.rooms[k] > 0 && h.rates[k] > 0);
			assert(worldHolderWaits(h, 300) == 306 || h.frame != 6);
			assert(worldHolderWad(h) < worldHolderClock(h) && worldHolderClock(h) == worldHolderWad(h) + worldHolderWaits(h, h.wad));
			assert(!worldKeptValue(h.game, kWorldHeld) && !worldKeptValue(h.game, kWorldHeldFor) && worldHeldValue(h.game, kWorldHeld) && worldHeldValue(h.game, kWorldHeldFor) && !worldHeldValue(h.game + 1, kWorldHeld));
		}
		for (const WorldHolderUse &u : kWorldHolderUses) assert(worldHolderOf(u.game) && worldHolderUse(u.game, u.room, u.object) == &u && (!u.reads || worldKeptValue(u.game, u.reads)));
		std::vector<int> codes;
		for (int with = 1; with <= 3; ++with)
			for (int target = 0; target <= 3; ++target)
				for (int third = 0; third < 2; ++third)
					for (int read = 0; read < 2; ++read) codes.push_back(worldHolderCode(with, target, third, read));
		std::sort(codes.begin(), codes.end());
		assert(std::unique(codes.begin(), codes.end()) == codes.end() && codes.front() > 0 && codes.back() < 256);
		assert(kWorldHolderAnswer != kWorldArrivalAnswer && kWorldHolderAnswer > kWorldPersonThing && kWorldHeld > 0x2000 && kWorldHeldFor < 0x8000);
		for (const WorldCastGone &c : kWorldCastGones) assert(c.var ? worldKeptValue(c.game, c.var) : c.room > 0); // (from 0422 `var` 0: from its room always)
		const WorldMap *monkey = worldMap(0);
		bool dock = false;
		int ways = 0;
		for (int i = 0; monkey && i < monkey->roomCount; ++i) dock = dock || monkey->rooms[i].room == 83;
		for (int i = 0; monkey && i < monkey->linkCount; ++i) {
			ways += monkey->links[i].room == 83 && monkey->links[i].target == 33;
			assert(monkey->links[i].target != 83);
		}
		assert(dock && ways == 2);
	}
	std::puts("PASS: Monkey Island's trials and grog in the catalog (a value only added to, the trials' rows, its holders and their uses, the cast gone so, the dock)");
	// (From 0298) A talk's or a fight's choices over the panel: from the
	// screen's bottom over the panel, each row at least a ninth of the
	// screen tall, in the sentence's lettering at the panel's scale, the one
	// lit in the talk's colour; taps on a row, on the box elsewhere, off it;
	// more than half the screen: arrows at its right turning its page a row
	// at a time, each only where there is more that way; a long one on two
	// lines, cut; its stamp changing with what is drawn; cleared, none.
	// And Monkey Island's insult sword fighting in the catalog: its values
	// kept (each learned insult and comeback, the fights, the talks' own),
	// none of another game's; the Sword Master no door now.
	{
		const std::vector<uint8_t> data = panelBytes();
		Panel::Panel p;
		assert(p.load(data.data(), data.size(), error));
		const int sw = 640, sh = 360, top = 300;
		p.layout(sw, sh, top, 3.75, 10.0);
		assert(p.choicesOnScreen(sw, sh).width == 0 && p.choiceAt(10, 350, sw, sh) == Panel::Panel::kChoiceOff);
		const unsigned stamp0 = p.choiceStamp();
		p.setChoices({"A", "AB", "B"});
		assert(p.choiceStamp() != stamp0);
		const Rect box = p.choicesOnScreen(sw, sh);
		assert(box.x == 0 && box.width == sw && box.y + box.height == sh && box.height >= sh - top && box.height <= sh / 2);
		Rect rows[3];
		for (int k = 0; k < 3; ++k) {
			rows[k] = p.choiceOnScreen(k, sw, sh);
			assert(rows[k].height >= sh / 9 && rows[k].width == sw && (k == 0 ? rows[k].y == box.y : rows[k].y == rows[k - 1].y + rows[k - 1].height));
			assert(p.choiceAt(5, rows[k].y + rows[k].height / 2, sw, sh) == k);
		}
		assert(p.choiceAt(5, box.y - 1, sw, sh) == Panel::Panel::kChoiceOff);
		const unsigned stamp1 = p.choiceStamp();
		p.lightChoice(1);
		assert(p.litChoice() == 1 && p.choiceStamp() != stamp1);
		p.lightChoice(1);
		assert(p.choiceStamp() == stamp1 + 1);
		std::vector<uint32_t> screen((size_t)sw * sh, 0x12345678u);
		p.renderChoices(screen.data(), sw, sw, sh);
		int ink[3] = {0, 0, 0}, lit[3] = {0, 0, 0};
		for (int y = 0; y < sh; ++y)
			for (int x = 0; x < sw; ++x) {
				const uint32_t c = screen[(size_t)y * sw + x];
				if (y < box.y) { assert(c == 0x12345678u); continue; }
				assert(c != 0x12345678u);
				for (int k = 0; k < 3; ++k) if (rows[k].contains(x, y)) { ink[k] += c == p.color(9); lit[k] += c == p.color(11); }
			}
		assert(ink[0] && !lit[0] && lit[1] && !ink[1] && ink[2] && !lit[2]);
		// (Twelve: arrows, their page turned.)
		std::vector<std::string> many;
		for (int k = 0; k < 12; ++k) many.push_back(k % 2 ? "AB" : "BA");
		p.setChoices(many);
		const Rect mbox = p.choicesOnScreen(sw, sh);
		assert(mbox.height <= sh / 2 && p.firstChoice() == 0 && p.choiceOnScreen(0, sw, sh).width < sw && p.choiceOnScreen(11, sw, sh).width == 0);
		assert(p.choiceAt(sw - 2, mbox.y + 2, sw, sh) == Panel::Panel::kChoiceNone && p.choiceAt(sw - 2, mbox.y + mbox.height - 2, sw, sh) == Panel::Panel::kChoiceDown);
		const unsigned stamp2 = p.choiceStamp();
		p.scrollChoices(1, sw, sh);
		assert(p.firstChoice() == 1 && p.choiceStamp() != stamp2 && p.choiceAt(sw - 2, mbox.y + 2, sw, sh) == Panel::Panel::kChoiceUp && p.choiceOnScreen(0, sw, sh).width == 0);
		for (int k = 0; k < 20; ++k) p.scrollChoices(1, sw, sh);
		assert(p.choiceOnScreen(11, sw, sh).width > 0 && p.choiceAt(sw - 2, mbox.y + mbox.height - 2, sw, sh) == Panel::Panel::kChoiceNone);
		for (int k = 0; k < 20; ++k) p.scrollChoices(-1, sw, sh);
		assert(p.firstChoice() == 0);
		// (A long one: two lines, cut; its row taller.)
		std::string longOne;
		for (int k = 0; k < 60; ++k) longOne += k ? " AB" : "AB";
		p.setChoices({longOne, "A"});
		assert(p.choiceOnScreen(0, sw, sh).height > p.choiceOnScreen(1, sw, sh).height || p.choiceOnScreen(1, sw, sh).height > sh / 9);
		p.clearChoices();
		assert(p.choices().empty() && p.choicesOnScreen(sw, sh).width == 0);
		std::vector<uint32_t> untouched((size_t)sw * sh, 0x12345678u);
		p.renderChoices(untouched.data(), sw, sw, sh);
		for (uint32_t c : untouched) assert(c == 0x12345678u);
		// (A screen wider than the panel's columns (a phone in landscape, its
		// notch at a side): the box, its rows and arrows within the panel's
		// columns, nothing drawn or hit beside them.)
		{
			const int ww = 800, wh = 360;
			p.layout(ww, wh, 300, 3.75, 10.0); // (640 columns from 80)
			p.setChoices(many);
			const Rect wbox = p.choicesOnScreen(ww, wh);
			assert(wbox.x == 80 && wbox.width == 640 && wbox.y + wbox.height == wh && wbox.height <= wh / 2);
			for (int k = 0; k < 12; ++k) {
				const Rect r = p.choiceOnScreen(k, ww, wh);
				assert(r.width == 0 || (r.x >= 80 && r.x + r.width <= 720 && r.height >= wh / 9));
			}
			assert(p.choiceAt(40, wh - 10, ww, wh) == Panel::Panel::kChoiceOff && p.choiceAt(760, wh - 10, ww, wh) == Panel::Panel::kChoiceOff);
			assert(p.choiceAt(718, wh - 2, ww, wh) == Panel::Panel::kChoiceDown && p.choiceAt(82, wbox.y + 2, ww, wh) == 0);
			std::vector<uint32_t> wide((size_t)ww * wh, 0x12345678u);
			p.renderChoices(wide.data(), ww, ww, wh);
			int inside = 0;
			for (int y = 0; y < wh; ++y)
				for (int x = 0; x < ww; ++x) {
					const uint32_t c = wide[(size_t)y * ww + x];
					if (x < 80 || x >= 720 || y < wbox.y) assert(c == 0x12345678u);
					else inside += c != 0x12345678u;
				}
			assert(inside == 640 * wbox.height);
			p.layout(sw, sh, top, 3.75, 10.0);
			p.clearChoices();
		}
		// (The bridge's.)
		PanelBridge::clear();
		assert(PanelBridge::load(data.data(), data.size(), nullptr, 0));
		PanelBridge::layout(sw, sh, top, 3.75, 10.0);
		const char *texts[] = {"A", "B"};
		PanelBridge::setChoices(texts, 2);
		int cx, cy, cw, ch;
		assert(PanelBridge::choiceCount() == 2 && PanelBridge::choiceRect(1, sw, sh, cx, cy, cw, ch) && PanelBridge::choiceAt(cx + 1, cy + 1, sw, sh) == 1);
		PanelBridge::clearChoices();
		assert(!PanelBridge::choiceCount() && !PanelBridge::choicesBounds(sw, sh, cx, cy, cw, ch));
		// (From 0318 choices drawn by their pictures (a talk's icons, Sam &
		// Max's strip): one with no text a cell as wide and tall as its
		// picture at the panel's scale and a margin round it, the cells in
		// turn across a row while they fit, a tap on one choosing it, its
		// picture's own colours drawn (a pixel not drawn the box's), the lit
		// one framed in the talk's colour; one with a text its picture before
		// it; more than fit, its arrows; texts alone laid out as before; the
		// bridge's copied.)
		{
			auto pictureOf = [](int w, int h, uint32_t colour) {
				std::vector<uint32_t> px((size_t)w * h, colour);
				px[0] = 0; // (a corner not drawn)
				return px;
			};
			const uint32_t colours[5] = {0xFF102030u, 0xFF405060u, 0xFF708090u, 0xFFA0B0C0u, 0xFF0F1F2Fu};
			std::vector<Panel::Panel::ChoiceIcon> icons(4);
			for (int k = 0; k < 4; ++k) { icons[k].width = 8; icons[k].height = 4; icons[k].picture = pictureOf(8, 4, colours[k]); }
			p.setChoices({"", "", "", ""}, icons);
			Rect cell[4];
			for (int k = 0; k < 4; ++k) {
				cell[k] = p.choiceOnScreen(k, sw, sh);
				assert(p.choicePictured(k) && cell[k].width >= 80 && cell[k].height >= 15 && cell[k].height >= sh / 9 && cell[k].width < sw);
				assert(p.choiceAt(cell[k].x + cell[k].width / 2, cell[k].y + cell[k].height / 2, sw, sh) == k);
				if (k && cell[k].y == cell[k - 1].y) assert(cell[k].x == cell[k - 1].x + cell[k - 1].width);
				else if (k) assert(cell[k].y == cell[k - 1].y + cell[k - 1].height && cell[k].x == 0);
			}
			assert(cell[1].y == cell[0].y && cell[0].x == 0 && !p.choicePictured(4) && !p.choicePictured(-1));
			p.lightChoice(1);
			std::vector<uint32_t> drawn((size_t)sw * sh, 0x12345678u);
			p.renderChoices(drawn.data(), sw, sw, sh);
			for (int k = 0; k < 4; ++k) {
				int own = 0, frame = 0;
				for (int y = cell[k].y; y < cell[k].y + cell[k].height; ++y)
					for (int x = cell[k].x; x < cell[k].x + cell[k].width; ++x) {
						const uint32_t c = drawn[(size_t)y * sw + x];
						own += c == colours[k];
						frame += c == p.color(11);
						for (int j = 0; j < 4; ++j) assert(j == k || c != colours[j]);
					}
				assert(own >= 8 * 4 * 10 * 3 && (k == 1 ? frame > 0 : frame == 0));
				assert(drawn[(size_t)(cell[k].y + cell[k].height / 2) * sw + cell[k].x + cell[k].width / 2] == colours[k]);
			}
			// (One with a text: its picture, then its text after it.)
			std::vector<Panel::Panel::ChoiceIcon> withText(2);
			withText[0].width = 8; withText[0].height = 4; withText[0].picture = pictureOf(8, 4, colours[4]);
			p.setChoices({"AB", "A"}, withText);
			const Rect both = p.choiceOnScreen(0, sw, sh), plain = p.choiceOnScreen(1, sw, sh);
			assert(both.width == sw && plain.width == sw && both.height >= 15 && p.choicePictured(0) && !p.choicePictured(1));
			std::vector<uint32_t> mixed((size_t)sw * sh, 0x12345678u);
			p.renderChoices(mixed.data(), sw, sw, sh);
			int pictureRight = 0, inkLeft = sw, inkPlain = sw;
			for (int y = both.y; y < both.y + both.height; ++y)
				for (int x = 0; x < sw; ++x) {
					const uint32_t c = mixed[(size_t)y * sw + x];
					if (c == colours[4]) pictureRight = std::max(pictureRight, x);
					if (c == p.color(9)) inkLeft = std::min(inkLeft, x);
				}
			for (int y = plain.y; y < plain.y + plain.height; ++y)
				for (int x = 0; x < sw; ++x) if (mixed[(size_t)y * sw + x] == p.color(9)) inkPlain = std::min(inkPlain, x);
			assert(pictureRight > 0 && inkLeft > pictureRight && inkPlain < inkLeft);
			// (Many: arrows, their page turned a choice at a time.)
			std::vector<Panel::Panel::ChoiceIcon> strip(30);
			for (auto &i : strip) { i.width = 8; i.height = 4; i.picture = pictureOf(8, 4, colours[0]); }
			p.setChoices(std::vector<std::string>(30), strip);
			const Rect sbox = p.choicesOnScreen(sw, sh);
			assert(sbox.height <= sh / 2 && p.choiceOnScreen(29, sw, sh).width == 0 && p.choiceAt(sw - 2, sbox.y + sbox.height - 2, sw, sh) == Panel::Panel::kChoiceDown);
			for (int k = 0; k < 40; ++k) p.scrollChoices(1, sw, sh);
			assert(p.choiceOnScreen(29, sw, sh).width > 0 && p.choiceOnScreen(0, sw, sh).width == 0 && p.choiceAt(sw - 2, sbox.y + 2, sw, sh) == Panel::Panel::kChoiceUp);
			// (From 0462 a strip's pages: a cell of another page than the one
			// before it a row of its own, though it would fit (the box the
			// taller by it); the bridge's pages copied, null none.)
			std::vector<Panel::Panel::ChoiceIcon> paged = icons;
			paged[2].page = paged[3].page = 1;
			p.setChoices({"", "", "", ""}, paged);
			Rect at[4];
			for (int k = 0; k < 4; ++k) at[k] = p.choiceOnScreen(k, sw, sh);
			assert(cell[2].y == cell[1].y && at[0].x == cell[0].x && at[1].x == cell[1].x && at[1].y == at[0].y && at[1].x + at[1].width + at[2].width <= sw); // (all four on one row before)
			assert(at[2].x == 0 && at[2].y == at[1].y + at[1].height && at[3].y == at[2].y && at[3].x == at[2].x + at[2].width);
			assert(p.choiceAt(at[2].x + at[2].width / 2, at[2].y + at[2].height / 2, sw, sh) == 2 && p.choiceAt(at[1].x + at[1].width + 2, at[1].y + 2, sw, sh) == Panel::Panel::kChoiceNone);
			{
				std::vector<unsigned int> px = pictureOf(8, 4, colours[1]);
				const unsigned int *four[4] = {px.data(), px.data(), px.data(), px.data()};
				const int w4[4] = {8, 8, 8, 8}, h4[4] = {4, 4, 4, 4}, pages[4] = {0, 0, 1, 1};
				const char *blank[4] = {"", "", "", ""};
				PanelBridge::setChoices(blank, 4, w4, h4, four, pages);
				int x, y, w, h, x1, y1, w1, h1;
				assert(PanelBridge::choiceRect(2, sw, sh, x, y, w, h) && PanelBridge::choiceRect(1, sw, sh, x1, y1, w1, h1) && y > y1 && x <= x1);
				PanelBridge::setChoices(blank, 4, w4, h4, four, nullptr);
				assert(PanelBridge::choiceRect(2, sw, sh, x, y, w, h) && PanelBridge::choiceRect(1, sw, sh, x1, y1, w1, h1) && y == y1 && x > x1);
				PanelBridge::clearChoices();
			}
			// (Texts alone, with no pictures given: as before.)
			p.setChoices({"A", "AB", "B"}, std::vector<Panel::Panel::ChoiceIcon>(3));
			for (int k = 0; k < 3; ++k) {
				const Rect r = p.choiceOnScreen(k, sw, sh);
				assert(r.x == rows[k].x && r.y == rows[k].y && r.width == rows[k].width && r.height == rows[k].height && !p.choicePictured(k));
			}
			// (The bridge's: copied; a null picture or no size none.)
			std::vector<unsigned int> one = pictureOf(8, 4, colours[2]);
			const unsigned int *pictures[3] = {one.data(), nullptr, one.data()};
			const int widths[3] = {8, 8, 0}, heights[3] = {4, 4, 4};
			const char *none[3] = {"", "B", "C"};
			PanelBridge::setChoices(none, 3, widths, heights, pictures);
			one.assign(one.size(), colours[3]);
			std::vector<uint32_t> copied((size_t)sw * sh, 0x12345678u);
			PanelBridge::renderChoices(copied.data(), sw, sw, sh);
			int seen = 0;
			for (uint32_t c : copied) { seen += c == colours[2]; assert(c != colours[3]); }
			assert(PanelBridge::choicePictured(0) && !PanelBridge::choicePictured(1) && !PanelBridge::choicePictured(2) && seen >= 8 * 4 * 10 * 3);
			PanelBridge::clearChoices();
			assert(!PanelBridge::choicePictured(0));
			p.clearChoices();
		}
		PanelBridge::clear();
	}
	{
		using namespace WorldCatalog;
		const WorldDuel *duel = worldDuel(0);
		assert(duel && !worldDuel(10) && duel->ownLast < duel->masterFirst && duel->masterLast < duel->fallbackFrom && duel->loseFrom <= duel->repeat && duel->repeat < duel->giveUp);
		for (int n = 1; n < duel->fallbackFrom; ++n) assert(worldDuelValue(0, 0x8000 + duel->insultBits + n) && !worldDuelValue(10, 0x8000 + duel->insultBits + n));
		for (int n = 1; n < duel->loseFrom; ++n) assert(worldDuelValue(0, 0x8000 + duel->comebackBits + n));
		assert(!worldDuelValue(0, 0x8000 + duel->insultBits + duel->fallbackFrom) && !worldDuelValue(0, 0x8000 + duel->comebackBits + duel->loseFrom) && !worldDuelValue(0, 0x8000 + duel->insultBits));
		for (int v : {duel->trained, duel->won, 0x8000 + duel->trialBit, duel->wins, duel->losses, duel->fought, duel->visits, duel->introSeen, duel->heardLong, duel->lostOnce, duel->met, duel->secondAsked, duel->lastType})
			assert(worldDuelValue(0, v) && !worldKeptValue(0, v));
		assert(worldKeptCount(0, duel->trialsVar) && 0x8000 + duel->trialBit == 0x8000 + 83 + duel->trial);
		assert(!worldLinkFrom(0, duel->masterRoom, duel->masterObject));
	}
	std::puts("PASS: a talk's or a fight's choices over the panel (rows a finger can tap, its page turned by arrows, lit, long ones cut), Monkey Island's sword fighting in the catalog");
	// (From 0301) A value kept that is a thing's class (kWorldKeptClasses):
	// each row a thing of its game and a class of its 32, kept as
	// kWorldClassValue and its row (a kept value of that game alone, found
	// by worldKeptClass; none past the rows), a number no variable of a game
	// is (under the bit variables, 0x8000 on) nor a holder's value. Monkey
	// Island 2's rows: the skull's (room 92: 864's and 865's Pick up read
	// 864's class 19), the woodsmith's hammer and nails (room 15: Pick up
	// reads bit 361), his shop arrived at with it, he gone while it is set,
	// his cast's place that shop; its export's version 38 on. A class that
	// goes with a variable (kWorldValueClasses) is never one kept as a value.
	{
		using namespace WorldCatalog;
		const int classes = (int)(sizeof(kWorldKeptClasses) / sizeof(kWorldKeptClasses[0]));
		for (int k = 0; k < classes; ++k) {
			const WorldKeptClass &c = kWorldKeptClasses[k];
			if (c.game < 0) { // (rows of no game: other patches' slots, held until their rows are stacked; from 0505 wherever they are)
				assert(c.game == -1 && !c.object && !c.cls);
				for (int g = 0; g < (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0])); ++g) assert(!worldKeptClass(g, kWorldClassValue + k) && !worldKeptValue(g, kWorldClassValue + k));
				continue;
			}
			assert(c.game >= 0 && c.game < (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0])) && !worldHome(c.game) && c.object > 0 && worldKeptClassNumber(c) >= 1 && worldKeptClassNumber(c) <= 32); // (from 0305 one given as its negative too)
			assert(worldKeptClass(c.game, kWorldClassValue + k) == &c && worldKeptValue(c.game, kWorldClassValue + k) && !worldKeptClass(c.game + 1, kWorldClassValue + k));
		}
		assert(!worldKeptClass(1, kWorldClassValue - 1) && !worldKeptClass(1, kWorldClassValue + classes) && !worldKeptClass(1, 0x8000 + 361));
		assert(kWorldClassValue > kWorldHeldFor && kWorldClassValue + classes < 0x8000 && kWorldClassValue != kWorldArrivalAnswer);
		int skull = 0, tools = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != 1) continue;
			skull += v.room == 92 && (v.object == 864 || v.object == 865) && v.kind == kWorldVerbPickUp && !v.with && worldKeptClass(1, v.reads) && worldKeptClass(1, v.reads)->object == 864 && worldKeptClass(1, v.reads)->cls == 19;
			tools += v.room == 15 && (v.object == 140 || v.object == 141) && v.kind == kWorldVerbPickUp && !v.with && v.reads == 0x8000 + 361;
		}
		assert(skull == 2 && tools == 2 && worldKeptValue(1, 0x8000 + 361) && !worldKeptValue(0, 0x8000 + 361));
		assert(worldValueArrival(1, 15) && worldValueArrival(1, 15)->var == 0x8000 + 361 && worldValueArrival(1, 15)->first == 1 && !worldValueArrival(1, 14));
		bool gone = false, smith = false;
		for (const WorldCastGone &c : kWorldCastGones) gone = gone || (c.game == 1 && c.costume == 25 && c.var == 0x8000 + 361);
		for (const WorldCastGuest &c : kWorldCast) smith = smith || (c.game == 1 && c.room == 15 && c.guest.costume == 25);
		assert(gone && smith && worldExportVersion("monkey2") >= 38);
		for (const WorldValueClass &c : kWorldValueClasses) assert(!worldKeptClass(c.game, c.var)); // (0300's: each with a variable of its game)
		// (No game with holders has one yet, from 0316 but none of its
		// holders' things (Monkey Island's: the island's path, 597, and
		// Meathook's beast's door, 486), nor is one a class 0300's
		// kWorldValueClasses sets with a variable.)
		for (const WorldKeptClass &k : kWorldKeptClasses) {
			const WorldHolder *h = worldHolderOf(k.game);
			assert(!h || ((k.object < h->first || k.object > h->last) && k.object != h->fill));
			for (const WorldValueClass &c : kWorldValueClasses) assert(!(c.game == k.game && c.object == k.object && c.cls == k.cls));
		}
		// (A value kept read back from a state, as an answer
		// leaves it, worldKeptValueAs: 0 or one its row lists, else let go
		// (864's class at 2, bit 361 at 2, the mansion's cassette at 30); one
		// only added to within 0 and its largest (the trials, 195); a row
		// listing none, any (the Green Tentacle's friends, bits); none kept,
		// let go.)
		assert(worldKeptValueAs(1, kWorldClassValue, 0) == 0 && worldKeptValueAs(1, kWorldClassValue, 1) == 1 && worldKeptValueAs(1, kWorldClassValue, 2) == -1);
		assert(worldKeptValueAs(1, 0x8000 + 361, 1) == 1 && worldKeptValueAs(1, 0x8000 + 361, 2) == -1 && worldKeptValueAs(1, 0x8000 + 361, -1) == -1);
		assert(worldKeptValueAs(10, 157, 44) == 44 && worldKeptValueAs(10, 157, 30) == -1 && worldKeptValueAs(10, 2960, 6) == 6);
		assert(worldKeptCount(0, 195) && worldKeptValueAs(0, 195, 2) == 2 && worldKeptValueAs(0, 195, 7) == 3 && worldKeptValueAs(0, 195, -2) == 0);
		assert(worldKeptValueAs(1, 195, 1) == -1 && worldKeptValueAs(0, 0x8000 + 361, 1) == -1);
	}
	std::puts("PASS: a value kept that is a thing's class (kept as its row's, of its game alone; no game's variable), Monkey Island 2's skull, hammer and nails in the catalog; a value kept read back only as an answer leaves it");
	// (From 0303) A thing a game's start gives one of its players where its
	// code lies in a room no place exports (kWorldStartThings): a later
	// game's, in a room none of its places is, a thing once, found by its
	// game and number alone; the value its being given is kept by
	// (kWorldStartGiven) its games' alone, no kept value, holder's value,
	// class kept or need of a value reader. A place's arrival's `need` none
	// or a thing of a place (not one of the cast, nor its own answer). Day of
	// the Tentacle's: the kids' three things from room 61; the wine in the
	// time capsule (bit 6) kept, read by the wine's three answers in the past
	// and by the future's capsule opened with the can-opener and its vinegar
	// taken (picked up or pulled) with the capsule open; room 44 arrived at
	// with it and the capsule open; its export's version 36 on.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		// (From 0396 an oldest game's too, by an `entry` of its bit variables:
		// Zak's peanuts.)
		for (const WorldStartThing &s : kWorldStartThings) {
			assert(s.game >= 0 && s.game < games && (!worldHome(s.game) || s.entry >= 0x8000) && s.object > 0 && s.room > 0 && worldStartThing(s.game, s.object) == &s && !worldStartThing(s.game + 1, s.object));
			const WorldMap *map = worldMap(s.game);
			assert(map);
			// (From 0310 a row of after 0308 may lie in a place whose scene
			// lists not the thing: its export checks that. The Dig's arming
			// key, room 2. From 0314 one a place's entry gives (`entry`): that
			// place one of its game's places, its value a variable.)
			bool place = false;
			for (int i = 0; i < map->roomCount; ++i) place = place || map->rooms[i].room == s.room || map->rooms[i].resource == s.room;
			place = place || (worldHome(s.game) && worldRidePlayed(s.game, s.room)); // (from 0396: Zak's cabin, a ride's inside played)
			// (From 0333 or one it gives by its owner, kWorldEntryOwned.)
			assert(s.entry ? place && (s.entry > 0 || s.entry == kWorldEntryOwned) && !s.before0308 : !s.before0308 || !place);
			assert(worldStartGivenValue(s.game, kWorldStartGiven) && worldStartGivenValue(s.game, kWorldStartGivenRows) && !worldStartGivenValue(s.game, kWorldStartGivenRows + 1));
			assert(!worldKeptValue(s.game, kWorldStartGiven) && !worldHeldValue(s.game, kWorldStartGiven) && !worldKeptValue(s.game, kWorldStartGivenRows) && !worldHeldValue(s.game, kWorldStartGivenRows));
		}
		assert(kWorldStartGiven != kWorldHeld && kWorldStartGiven != kWorldHeldFor && kWorldStartGiven != kWorldKidsNeed && kWorldStartGiven < kWorldClassValue);
		assert(kWorldStartGivenRows != kWorldHeld && kWorldStartGivenRows != kWorldHeldFor && kWorldStartGivenRows != kWorldKidsNeed && kWorldStartGivenRows < kWorldClassValue && kWorldStartGivenRows != kWorldStartGiven);
		for (const WorldValueArrival &w : kWorldValueArrivals) assert(w.need >= 0 && w.need < kWorldPersonThing && w.need != kWorldArrivalAnswer);
		int dott = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "tentacle")) dott = g;
		assert(dott >= 0 && worldStartThing(dott, 709) && worldStartThing(dott, 710) && worldStartThing(dott, 711) && worldStartThing(dott, 711)->room == 61 && !worldStartThing(dott, 712));
		assert(!worldStartGivenValue(0, kWorldStartGiven) && !worldStartGivenValue(1, kWorldStartGiven) && !worldStartGivenValue(10, kWorldStartGiven));
		const int wine = 0x8000 + 6;
		int past = 0, capsule = 0, vinegar = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != dott || v.reads != wine) continue;
			past += v.room == 13 && (v.object == 84 || v.object == 85) && v.with == 128 && (v.kind == kWorldVerbUse || (v.kind == kWorldVerbGive && v.object == 85)) && !v.need;
			capsule += v.room == 44 && v.object == 441 && v.kind == kWorldVerbUse && v.with == 711 && !v.need;
			vinegar += v.room == 44 && v.object == 442 && (v.kind == kWorldVerbPickUp || v.kind == kWorldVerbPull) && !v.with && v.need == 441;
		}
		assert(past == 3 && capsule == 1 && vinegar == 2 && worldKeptValue(dott, wine) && !worldKeptValue(0, wine) && worldKeptValueAs(dott, wine, 1) == 1 && worldKeptValueAs(dott, wine, 2) == -1);
		const WorldValueArrival *future = worldValueArrival(dott, 44);
		assert(future && future->var == wine && future->first == 1 && future->last == 1 && future->need == 441 && !worldValueArrival(dott, 13));
		assert(worldValueArrival(0, 28) && !worldValueArrival(0, 28)->need && worldExportVersion("tentacle") >= 36);
	}
	std::puts("PASS: what a game's start gives its players from a room no place exports (its rows, the value kept given; Day of the Tentacle's kids' own), a place arrived at with a thing of it in its picture 1 too, Day of the Tentacle's time capsule and vinegar in the catalog");
	// (From 0306) Sam & Max's Max, whom its start gives Sam in room 1 (no
	// place of its exports): a row of kWorldStartThings of a game whose box
	// holds a thing as the pointer (kWorldHeldThings), so carried in its
	// answers of two as held, given by the value its start's things are kept
	// by; its export's version 32 on. One row of his alone, none of another
	// game's object 35.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int snm = -1, rows = 0;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "samnmax")) snm = g;
		for (const WorldStartThing &s : kWorldStartThings) rows += s.game == snm && !s.entry; // (from 0314 its start's alone: not the free ride pass)
		assert(snm >= 0 && rows == 1 && worldStartThing(snm, 35) && worldStartThing(snm, 35)->room == 1 && !worldStartThing(snm, 35)->entry && worldHeldThing(snm) && !worldHeldThing(snm)->heldFirst);
		assert(worldStartGivenValue(snm, kWorldStartGiven) && !worldKeptValue(snm, kWorldStartGiven) && worldExportVersion("samnmax") >= 32);
		for (int g = 0; g < games; ++g) assert(g == snm || !worldStartThing(g, 35));
	}
	std::puts("PASS: Sam & Max's Max from its start (room 1) in the catalog, a thing its box holds");
	// (From 0314) Sam & Max's free ride pass, which the freak show's entry
	// gives the first time (room 16, while bit 32 is clear): a row of
	// kWorldStartThings with its `entry`, a place of its game, after Max's
	// (its bit 1), of after 0308, found by its game and number alone; the
	// lost and found (actor 14) that keeps what the Cone of Tragedy's ride
	// gives, its game's alone; Max's answer to a call (bits 2 and 3, as its
	// follower script answers), The Dig's none; its export's version 33 on.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int snm = -1, entries = 0;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "samnmax")) snm = g;
		const WorldStartThing *pass = snm >= 0 ? worldStartThing(snm, 151) : nullptr;
		assert(pass && pass->room == 16 && pass->entry == 0x8000 + 32 && !pass->before0308 && worldStartBit(snm, 151) == 1 && !worldStartThing(snm + 1, 151));
		for (const WorldStartThing &s : kWorldStartThings) entries += s.entry != 0;
		assert(entries == 3 && !worldStartThing(snm, 35)->entry); // (from 0333 the Last Crusade's whip too; from 0396 Zak's peanuts)
		assert(worldKeeper(snm) == 14);
		for (int g = 0; g < games; ++g) assert(g == snm || !worldKeeper(g));
		const WorldOverlay *snmOverlay = worldOverlay(snm), *dig = nullptr;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "dig")) dig = worldOverlay(g);
		assert(snmOverlay && snmOverlay->with == 3 && snmOverlay->asks == 0x8000 + 2 && snmOverlay->answers == 0x8000 + 3 && dig && !dig->asks && !dig->answers && !dig->with);
		assert(worldExportVersion("samnmax") >= 33 && worldExportVersion("tentacle") >= 37 && worldExportVersion("atlantis") >= 34);
	}
	std::puts("PASS: Sam & Max's free ride pass from the freak show's entry (room 16), its lost and found and Max's answer to a call in the catalog");
	// (From 0324) Sam & Max's box playing one carried thing on another, and its
	// travel map's temporary save, in the catalog: its rows only, none of
	// another game's; the held thing's variable its held things' own.
	{
		using namespace WorldCatalog;
		const int games = worldGameCount();
		int snm = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "samnmax")) snm = g;
		const WorldBoxUse *box = snm >= 0 ? worldBoxUse(snm) : nullptr;
		assert(box && box->verb == 3 && box->generic == 63 && box->target == 7 && worldHeldThing(snm) && box->held == worldHeldThing(snm)->held);
		assert(sizeof(kWorldBoxUses) / sizeof(kWorldBoxUses[0]) == 1 && sizeof(kWorldTemporarySaves) / sizeof(kWorldTemporarySaves[0]) == 1);
		for (const WorldBoxUse &b : kWorldBoxUses) assert(b.game >= 0 && b.game < games && worldHeldThing(b.game) && b.verb > 0 && b.verb < 256 && b.generic > 0 && b.held > 0 && b.target > 0 && worldBoxUse(b.game) == &b);
		for (int g = 0; g < games; ++g) assert(g == snm || (!worldBoxUse(g) && !worldTemporarySave(g)));
		assert(worldTemporarySave(snm) && kWorldInBox > 1 && kWorldInBox < 256 && worldExportVersion("samnmax") >= 35);
		// (From 0326 the classes its box's answers give things carried, kept,
		// and its rows of two reading them, each in its box's place.)
		const WorldKeptClass *lit = worldKeptClass(snm, kWorldClassValue + 11), *hand = worldKeptClass(snm, kWorldClassValue + 12);
		const WorldKeptClass *magnet = worldKeptClass(snm, kWorldClassValue + 13), *cup = worldKeptClass(snm, kWorldClassValue + 14);
		assert(lit && lit->object == 221 && lit->cls == 6 && hand && hand->object == 242 && hand->cls == 12 && magnet && magnet->cls == 6 && cup && cup->cls == 7);
		for (int k = 11; k <= 14; ++k) assert(worldKeptValue(snm, kWorldClassValue + k) && !worldKeptClass(snm + 1, kWorldClassValue + k) && worldKeptClass(snm, kWorldClassValue + k)->game == snm);
		int boxRows = 0;
		for (const WorldValueReader &v : kWorldValueReaders)
			if (v.game == snm && v.room != 35 && v.room != 56 && v.room != 28 && v.room != 26 && v.room != 30 && v.room != 53 && v.room != 40 && v.room != 54 && v.room != 55 && v.room != 57 && v.room != 59 && v.room != 45 && v.reads != kWorldClassValue + 214) { ++boxRows; assert(v.kind == kWorldVerbUse && v.with && !v.need && (v.reads == kWorldClassValue + 11 || v.reads == kWorldClassValue + 12)); } // (from 0402 not the World of Fish's, below; from 0449 nor room 56's freezer's; from 0496 nor room 28's ball of twine's; from 0505 nor room 26's dunk booth's; from 0506 nor rooms 30's and 53's, the ice pick's and the cork's; from 0519 nor room 40's, the mini-vortex booth's; from 0520 nor rooms 54's and 55's, the hot tub's and its totems'; from 0521 nor room 57's, the gourd's person's; from 0537 nor room 59's, Rex's; from 0539 nor room 45's, the bowling ball's, nor the hand's on the retriever, by its class 6)
		assert(boxRows == 4 && worldExportVersion("samnmax") >= 36);
	}
	std::puts("PASS: from 0324 Sam & Max's box playing one carried thing on another, and its travel map's temporary save, in the catalog");
	// (From 0401) Sam & Max's later talks in the catalog: the psychic
	// repairman's (room 30, costume 158) giving his tool (298), the bouncer's
	// (room 52, 253) the pamphlets (485), room 61's (310), each by its person
	// of the cast, a Talk; its talks before them as they were (nine, none
	// giving); none of these of another game; the version.
	{
		using namespace WorldCatalog;
		const int games = worldGameCount();
		int snm = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "samnmax")) snm = g;
		assert(snm >= 0);
		static const int rows[][3] = {{30, 158, 298}, {52, 253, 485}, {61, 310, 0}};
		int talks = 0, giving = 0;
		bool found[3] = {false, false, false};
		for (const WorldTalk &t : kWorldTalks) {
			if (t.game != snm) { for (const auto &r : rows) assert(!(t.room == r[0] && t.costume == r[1] && t.object == kWorldPersonThing + r[1])); continue; }
			if (t.room == 57) continue; // (from 0521 room 57's, by its bits: its own case below)
			if (t.room == 11) continue; // (from 0539 room 11's, Snuckey's clerk's, by the hand carried: its own case below)
			++talks; giving += t.gives != 0;
			assert(t.kind == kWorldVerbTalk && !t.reads);
			for (int k = 0; k < 3; ++k)
				if (t.room == rows[k][0] && t.object == kWorldPersonThing + rows[k][1]) { assert(!found[k] && t.costume == rows[k][1] && t.gives == rows[k][2]); found[k] = true; }
		}
		assert(found[0] && found[1] && found[2] && talks == 16 && giving == 2); // (from 0539 16 here: room 11's in its own case; from 0449 13: room 53's of costume 267; from 0462 17: room 53's of 265 and 266, room 54's, room 55's)
		assert(worldExportVersion("samnmax") >= 37);
	}
	std::puts("PASS: from 0401 Sam & Max's later talks in the catalog (the psychic repairman's tool, the bouncer's pamphlets, room 61's)");
	// (From 0402) Sam & Max's World of Fish in the catalog: the bolt (325)
	// kept by its class 6 taken (its game starts it with it) and the big fish
	// (324) by its class 18 (Sam on it), as kWorldClassValue + 38 and + 39, the
	// two rows last (no other's index moved), each a value kept of 1; the
	// tool (298) on the bolt and on the fish reading the bolt's, the fish used
	// alone reading Sam on it (and the bolt's, kWorldValueAlsos), Max (35) on
	// the fish reading both; the vortex, the jungle inn and the tar slide
	// (rooms 36, 51, 60) arrived at as a player arrives; none of another
	// game; the version.
	{
		using namespace WorldCatalog;
		const int games = worldGameCount();
		int snm = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "samnmax")) snm = g;
		assert(snm >= 0);
		const int classes = (int)(sizeof(kWorldKeptClasses) / sizeof(kWorldKeptClasses[0]));
		assert(classes == 324 /* (from 0633 324: room 61's 321 an exit, + 323; from 0631 323: the minefield, + 320 to + 322, + 281 to + 319 held; from 0590 281: + 238 to + 279 held, + 280 the lockup's crystal; from 0556 238: + 222 to + 236 held, + 237 its 863) */); // (from 0542 222: the desert dig's hatch, + 220 and + 221, after + 216 to + 219, rows of no game; from 0540 216: the patrol halted, + 215; from 0539 215: the hand, + 214, after + 209 to + 213, rows of no game; from 0537 209: the string tied, + 208; from 0505 203: the dunk booth's hatch, + 202, after rows of no game; from 0499 73: + 60 to + 71 held, + 72 the generator; from 0414 41: Loom's 828 after them; from 0418 42: The Dig's Brink trapped; from 0426 43: the ticket taker met; from 0436 48: Monkey Island 2's five coffins after, + 43 to + 47; from 0446 51: The Curse's three after, + 48 to + 50; from 0449 53: Sam & Max's 529 and 482 after, + 51 and + 52; from 0452 54: The Dig's Maggie taken after, + 53; from 0455 55: the Last Crusade's radioman beaten after, + 54; from 0468 56: Monkey Island 2's leaflet given, + 55; from 0473 57: Monkey Island's meat drugged, + 56; from 0474 58: Monkey Island's foyer's door, + 57; from 0478 60: Full Throttle's bike and ramp at the gorge, + 58 and + 59; from 0489 62: Full Throttle's place kept for 0487 (+ 60) and its cave ramp, + 61; from 0491 64: kept + 60 and + 61, Monkey Island's Otis given the mints and his cake opened, + 62 and + 63; from 0493 70: Loom's room 46's holes, + 64 to + 69, after four stand-ins at + 60 to + 63 that other patches fill; from 0497 74: The Curse's dapper pirate, + 73, after + 60 to + 72 (rows of no game, other patches' slots); from 0498 72: + 61 to + 69 kept for others, The Dig's Maggie dead and the sixth light, + 70 and + 71; from 0499 73: + 60 to + 71 held, Fate of Atlantis's generator + 72)
		const WorldKeptClass &bolt = kWorldKeptClasses[38], &fish = kWorldKeptClasses[39];
		assert(bolt.game == snm && bolt.object == 325 && bolt.cls == -6 && fish.game == snm && fish.object == 324 && fish.cls == 18);
		assert(worldKeptClass(snm, kWorldClassValue + 38) == &bolt && worldKeptClass(snm, kWorldClassValue + 39) == &fish);
		assert(worldKeptClassValue(bolt, false) == 1 && worldKeptClassValue(bolt, true) == 0 && worldKeptClassValue(fish, true) == 1);
		int kept = 0;
		for (const WorldKeptValue &k : kWorldKeptValues)
			if (k.game == snm && (k.var == kWorldClassValue + 38 || k.var == kWorldClassValue + 39)) { assert(k.values[0] == 1 && !k.values[1]); ++kept; }
		assert(kept == 2);
		static const int rows[][4] = {{325, 298, kWorldClassValue + 38, 0}, {324, 298, kWorldClassValue + 38, kWorldClassValue + 39},
			{324, 0, kWorldClassValue + 39, kWorldClassValue + 38}, {324, 35, kWorldClassValue + 38, kWorldClassValue + 39}};
		bool found[4] = {false, false, false, false};
		for (const WorldValueReader &v : kWorldValueReaders)
			for (int k = 0; k < 4; ++k) {
				if (v.room != 35 || v.object != rows[k][0] || v.with != rows[k][1] || v.kind != kWorldVerbUse || v.reads < kWorldClassValue + 38 || v.reads > kWorldClassValue + 39) continue;
				assert(v.game == snm && !found[k] && v.reads == rows[k][2] && worldValueAlso(v) == rows[k][3] && !v.need && !v.later && !v.kids && !v.marks);
				found[k] = true;
			}
		assert(found[0] && found[1] && found[2] && found[3]);
		for (int room : {36, 51, 60}) assert(worldPlayerArrival(snm, room));
		assert(!worldPlayerArrival(snm, 35) && !worldPlayerArrival(snm, 32));
		for (int g = 0; g < games; ++g) if (g != snm) for (int room : {36, 51, 60}) assert(!worldPlayerArrival(g, room) || sameId(kWorldGames[g].gameid, "dig"));
		assert(worldExportVersion("samnmax") >= 38);
	}
	std::puts("PASS: from 0402 Sam & Max's World of Fish in the catalog (the bolt's class, Sam on the big fish, Max on it; the vortex, the jungle inn and the tar slide)");
	// (From 0403) Sam & Max's jungle inn (room 51), arrived at as a player
	// arrives (0402's row), its volcano and sign used from where its game's
	// walk takes the one played: its export's own version, 39 on, nothing
	// else of its catalog's (the export's change), the arrival still a row.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int snm = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "samnmax")) snm = g;
		assert(snm >= 0 && worldPlayerArrival(snm, 51) && worldExportVersion("samnmax") >= kWorldExportVersion + 14); // (from 0449 on: its own case asks its version)
	}
	std::puts("PASS: from 0403 Sam & Max's jungle inn's things in the catalog (its arrival a row, export version 39)");
	// (From 0449) Sam & Max's freezer of room 56 (529) no door (its Use an
	// answer that goes on to room 55), kept by its class 18 given and 482's
	// class 6 taken (kWorldClassValue + 51 and + 52, the two rows last), each
	// a value kept of 1; its Use alone and with Max (35) reading its own;
	// room 55's person (costume 228) there by 482's; room 53's person of
	// costume 267 a talk; Sam taken off the World of Fish's big fish by a tap
	// on anything else (kWorldTapEnds: + 39 kept by 324, not by Max's talk or
	// use); none of another game; the version, 40.
	{
		using namespace WorldCatalog;
		const int games = worldGameCount();
		int snm = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "samnmax")) snm = g;
		assert(snm >= 0);
		const int classes = (int)(sizeof(kWorldKeptClasses) / sizeof(kWorldKeptClasses[0]));
		assert(classes == 324 /* (from 0633 324: room 61's 321 an exit, + 323; from 0631 323: the minefield, + 320 to + 322, + 281 to + 319 held; from 0590 281: + 238 to + 279 held, + 280 the lockup's crystal; from 0556 238: + 222 to + 236 held, + 237 its 863) */); // (from 0542 222: the desert dig's hatch, + 220 and + 221, after + 216 to + 219, rows of no game; from 0540 216: the patrol halted, + 215; from 0539 215: the hand, + 214, after + 209 to + 213, rows of no game; from 0537 209: the string tied, + 208; from 0505 203: the dunk booth's hatch, + 202, after rows of no game; from 0499 73: + 60 to + 71 held, + 72 the generator; from 0452 54: The Dig's Maggie taken after them, + 53; from 0455 55: the Last Crusade's radioman beaten, + 54; from 0468 56: Monkey Island 2's leaflet given, + 55; from 0473 57: Monkey Island's meat drugged, + 56; from 0474 58: Monkey Island's foyer's door, + 57; from 0478 60: Full Throttle's bike and ramp at the gorge, + 58 and + 59; from 0489 62: Full Throttle's place kept for 0487 (+ 60) and its cave ramp, + 61; from 0491 64: kept + 60 and + 61, Monkey Island's Otis given the mints and his cake opened, + 62 and + 63; from 0493 70: Loom's room 46's holes, + 64 to + 69, after four stand-ins at + 60 to + 63 that other patches fill; from 0497 74: The Curse's dapper pirate, + 73, after + 60 to + 72 (rows of no game, other patches' slots); from 0498 72: + 61 to + 69 kept for others, The Dig's Maggie dead and the sixth light, + 70 and + 71; from 0499 73: + 60 to + 71 held, Fate of Atlantis's generator + 72)
		const WorldKeptClass &used = kWorldKeptClasses[51], &come = kWorldKeptClasses[52];
		assert(used.game == snm && used.object == 529 && used.cls == 18 && come.game == snm && come.object == 482 && come.cls == -6);
		assert(worldKeptClassValue(used, true) == 1 && worldKeptClassValue(come, false) == 1 && worldKeptClassValue(come, true) == 0);
		int kept = 0;
		for (const WorldKeptValue &k : kWorldKeptValues)
			if (k.var == kWorldClassValue + 51 || k.var == kWorldClassValue + 52) { assert(k.game == snm && k.values[0] == 1 && !k.values[1]); ++kept; }
		assert(kept == 2);
		int readers = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.room != 56 || v.object != 529) continue;
			assert(v.game == snm && v.kind == kWorldVerbUse && (v.with == 0 || v.with == 35) && v.reads == kWorldClassValue + 51 && !worldValueAlso(v) && !v.need && !v.later && !v.kids && !v.marks);
			++readers;
		}
		assert(readers == 2);
		const WorldMap *map = worldMap(snm);
		assert(map && !worldLinkFrom(snm, 56, 529) && worldLinkFrom(snm, 56, 528));
		int whiles = 0;
		// (From 0462 also room 53's of costume 266 and room 54's of 264
		// always; room 53's three talks, and room 54's and room 55's, room
		// 55's begun only with its person come.)
		for (const WorldCastWhile &w : kWorldCastWhiles)
			if (w.game == snm) {
				assert((w.room == 55 && w.costume == 228 && w.var == kWorldClassValue + 52) || (w.room == 53 && w.costume == 266 && !w.var) || (w.room == 54 && w.costume == 264 && !w.var));
				assert(!w.unless); ++whiles;
			}
		assert(whiles == 3);
		int talks53 = 0, talks5455 = 0;
		for (const WorldTalk &t : kWorldTalks) {
			if (t.game != snm || t.room < 53 || t.room > 55) continue;
			assert(t.object == kWorldPersonThing + t.costume && !t.reads && !t.gives && t.kind == kWorldVerbTalk);
			if (t.room == 53) { assert(t.costume == 267 || t.costume == 265 || t.costume == 266); ++talks53; }
			else { assert((t.room == 54 && t.costume == 264) || (t.room == 55 && t.costume == 228)); ++talks5455; }
		}
		assert(talks53 == 3 && talks5455 == 2);
		const WorldTalkBegin *come55 = worldTalkBegin(snm, 55, kWorldPersonThing + 228);
		assert(come55 && come55->var == kWorldClassValue + 52 && come55->value == 1 && !worldTalkBegin(snm, 53, kWorldPersonThing + 265) && !worldTalkBegin(snm, 54, kWorldPersonThing + 264));
		int ends = 0;
		for (const WorldTapEnd &t : kWorldTapEnds) {
			assert(t.game == snm && t.room == 35 && t.var == kWorldClassValue + 39 && t.keeps == 324 && t.person == 3);
			assert(t.kinds == (1 << kWorldVerbTalk | 1 << kWorldVerbUse));
			++ends;
		}
		assert(ends == 1 && worldExportVersion("samnmax") >= kWorldExportVersion + 16); // (from 0462 + 16, export version 41; from 0469 on: its own case asks its version)
	}
	std::puts("PASS: from 0449 Sam & Max's freezer of room 56, room 55's person, room 53's talk and Sam off the big fish by another tap in the catalog (export version 40); from 0462 the talks whose strips page, their people and room 55's begun with its person come (export version 41)");
	// (From 0469) Sam & Max's Gator Golf (room 25, kWorldGatorsRows): one
	// row, its door still a door (252 to room 26), its numbers as its game's
	// start sets them; the pond laid by the states kept; 79's rule for a fish
	// in a lane, traced by hand from its script: past spot 2 and back, a turn's
	// shift, no move at either end or outside the lane's spots; the walk
	// across only with var309, 310, 312 and 313 at 2 and 311 not 1; its kept
	// values; none of another game; the version, 41.
	{
		using namespace WorldCatalog;
		int snm = -1;
		for (int g = 0; g < worldGameCount(); ++g) if (sameId(kWorldGames[g].gameid, "samnmax")) snm = g;
		assert(snm >= 0);
		int rows = 0;
		for (const WorldGators &g : kWorldGatorsRows) { assert(g.game == snm && g.room == 25); ++rows; }
		const WorldGators *g = worldGators(snm, 25);
		assert(rows == 1 && g && !worldGators(snm, 26) && !worldGators(snm - 1, 25) && g->door == 252 && g->tee == 244 && g->fish == 322);
		const WorldLink *across = worldLinkFrom(snm, 25, 252);
		assert(across && across->target == 26 && across->arrival == 271);
		for (int k = 0; k < 5; ++k) assert(g->lanes[k] == 253 + k);
		assert(g->x[0][0] == 37 && g->x[0][1] == 80 && g->x[0][2] == 268 && g->x[1][1] == 190 && g->x[2][0] == 0 && g->x[2][2] == 174 && g->x[4][2] == 213);
		assert(g->turn[0] == 108 && g->turn[4] == 46 && g->starts[0] == 1 && g->starts[1] == 3 && g->starts[2] == 3 && g->starts[3] == 1 && g->starts[4] == 3);
		assert(worldGatorsValue(snm, kWorldGatorValue) && worldGatorsValue(snm, kWorldGatorValue + 5) && !worldGatorsValue(snm, kWorldGatorValue + 6) && !worldGatorsValue(snm - 1, kWorldGatorValue));
		assert(kWorldGatorValue != kWorldPieceValue && kWorldGatorValue + 5 < kWorldCastAway && !worldPiecesValue(snm, kWorldGatorValue) && !worldKeptValue(snm, kWorldGatorValue));
		for (int g = 0; g < worldGameCount(); ++g) for (int k = 0; k <= 5; ++k) assert(!worldDialValue(g, kWorldGatorValue + k) && !worldProbeValue(g, kWorldGatorValue + k) && !worldRoadValue(g, kWorldGatorValue + k)); // (not the dials' 0x7B00 nor the probes' 0x7C00)
		int none[5] = {0, 0, 0, 0, 0};
		WorldPond p;
		worldPondLaid(*g, none, p);
		assert(p.state[0] == 1 && p.x[0] == 37 && p.facing[0] == 0 && p.state[1] == 3 && p.x[1] == 252 && p.facing[1] == 1 && !worldGatorsAcross(*g, p));
		for (int k = 0; k < 5; ++k) assert(!worldPondKept(*g, p, k));
		// (Lane 2's gator, state 3 at 252 facing right: a fish at 120 turns it
		// (252 - 97 = 155), down to 2, past spot 2 (190) to 1, to 120, to 11.)
		assert(worldGatorLane(*g, p, 1, 120) && p.state[1] == 1 && p.x[1] == 11 && p.facing[1] == 0 && worldPondKept(*g, p, 1) == 1);
		assert(!worldGatorLane(*g, p, 1, 5) && p.state[1] == 1); // (left of it in state 1: nothing; nor outside the spots)
		// (At 150: turned (11 + 97 = 108), up to 2, to 150, to 190, facing right.)
		assert(worldGatorLane(*g, p, 1, 150) && p.state[1] == 2 && p.x[1] == 190 && p.facing[1] == 1);
		assert(!worldGatorLane(*g, p, 1, 252) && !worldGatorLane(*g, p, 1, 11) && !worldGatorLane(*g, p, 5, 100) && !worldGatorLane(*g, p, -1, 100));
		// (Lane 1's at 37 facing left: at 60 turned to 145, up to 2, back to 80.)
		assert(worldGatorLane(*g, p, 0, 60) && p.state[0] == 2 && p.x[0] == 80 && p.facing[0] == 0);
		// (Lane 4's at 70: at 101, past spot 2 (100), to 3, to 208.)
		assert(worldGatorLane(*g, p, 3, 101) && p.state[3] == 3 && p.x[3] == 208 && p.facing[3] == 1);
		// (At 150, left of it: turned (208 - 58 = 150), down to 2, to 100.)
		assert(worldGatorLane(*g, p, 3, 150) && p.state[3] == 2 && p.x[3] == 100 && p.facing[3] == 0);
		assert(!worldGatorsAcross(*g, p));
		assert(worldGatorLane(*g, p, 4, 190) && p.state[4] == 2 && p.x[4] == 170 && worldGatorsAcross(*g, p));
		const int kept[5] = {worldPondKept(*g, p, 0), worldPondKept(*g, p, 1), worldPondKept(*g, p, 2), worldPondKept(*g, p, 3), worldPondKept(*g, p, 4)};
		assert(kept[0] == 2 && kept[1] == 2 && kept[2] == 0 && kept[3] == 2 && kept[4] == 2);
		WorldPond back;
		worldPondLaid(*g, kept, back);
		assert(back.state[2] == 3 && back.x[1] == 190 && back.facing[1] == 1 && back.facing[0] == 0 && worldGatorsAcross(*g, back));
		// (Lane 3's at 3 (174): to 2 by a fish at 100 is still across; to 1 is not.)
		assert(worldGatorLane(*g, back, 2, 100) && back.state[2] == 1 && !worldGatorsAcross(*g, back));
		back.state[2] = 2;
		assert(worldGatorsAcross(*g, back));
		back.state[0] = 3;
		assert(!worldGatorsAcross(*g, back));
		// (Lane 5's as it starts, 3 at 213 facing right: a fish at 200 turns
		// it (213 - 46 = 167), down to 2, not to the fish (right of it now),
		// to 170 facing right, as the entry faces a 2; unturned it would face
		// left.)
		WorldPond fresh;
		worldPondLaid(*g, none, fresh);
		assert(worldGatorLane(*g, fresh, 4, 200) && fresh.state[4] == 2 && fresh.x[4] == 170 && fresh.facing[4] == 1 && fresh.facing[4] == g->facing[4][1]);
		assert(worldExportVersion("samnmax") >= kWorldExportVersion + 17); // (from 0470 on: its own case asks its version)
	}
	std::puts("PASS: from 0469 Sam & Max's Gator Golf, its pond of gators turn by turn and its walk across, in the catalog (export version 42)");
	// (From 0470) Sam & Max's Mystery Vortex (rooms 37 and 38,
	// kWorldVortexRows): one row, its doors still doors to room 39 and its
	// mirror now a way to room 38 (and back); the code its levers set (1, 2
	// and 4, as room 38's local 202 adds their states); the doors its exit
	// (local 201) leaves open by their codes, the first two 1 and 3 as local
	// 221 sets them; a door's walk-through (local 216): shut, turned round, or
	// on; four codes drawn as local 205 draws them, each unlike those before;
	// its kept values, none another's; the version, 42.
	{
		using namespace WorldCatalog;
		int snm = -1;
		for (int g = 0; g < worldGameCount(); ++g) if (sameId(kWorldGames[g].gameid, "samnmax")) snm = g;
		assert(snm >= 0);
		int rows = 0;
		for (const WorldVortex &v : kWorldVortexRows) { assert(v.game == snm); ++rows; }
		const WorldVortex *v = worldVortexHall(snm, 37);
		assert(rows == 1 && v && v == worldVortexMagnets(snm, 38) && !worldVortexHall(snm, 38) && !worldVortexMagnets(snm, 37) && !worldVortexHall(snm - 1, 37));
		assert(v->mirror == 349 && v->codes[0] == 1 && v->codes[1] == 3);
		for (int k = 0; k < 4; ++k) {
			assert(v->doors[k] == 345 + k && worldVortexDoor(*v, 345 + k) == k);
			const WorldLink *door = worldLinkFrom(snm, 37, 345 + k);
			assert(door && door->target == 39 && door->arrival == 365);
		}
		for (int k = 0; k < 3; ++k) assert(v->levers[k] == 359 + k && worldVortexLever(*v, 359 + k) == k);
		assert(worldVortexDoor(*v, 349) < 0 && worldVortexDoor(*v, 344) < 0 && worldVortexLever(*v, 362) < 0);
		const WorldLink *mirror = worldLinkFrom(snm, 37, 349), *back = worldLinkFrom(snm, 38, 355);
		assert(back && back->target == 37 && back->arrival == 349);
		assert(worldExportVersion("samnmax") >= kWorldExportVersion + 20 ? !mirror : mirror && mirror->target == 38 && mirror->arrival == 355); // (from 0504 no door: its answer goes, see its own case)
		// (The code: the first lever's state, twice the second's, four times
		// the third's; a picture other than 1 counts as 0.)
		const int none[3] = {0, 0, 0}, first[3] = {1, 0, 0}, last[3] = {0, 0, 1}, all[3] = {1, 1, 1}, odd[3] = {2, 1, 0};
		assert(worldVortexCode(none) == 0 && worldVortexCode(first) == 1 && worldVortexCode(last) == 4 && worldVortexCode(all) == 7 && worldVortexCode(odd) == 2);
		int codes[4];
		worldVortexCodes(*v, 5, 6, codes);
		assert(codes[0] == 1 && codes[1] == 3 && codes[2] == 5 && codes[3] == 6);
		assert(worldVortexOpen(codes, 0) == 0 && worldVortexOpen(codes, 1) == 1 && worldVortexOpen(codes, 3) == 2 && worldVortexOpen(codes, 6) == 8 && worldVortexOpen(codes, 7) == 0);
		worldVortexCodes(*v, 3, 2, codes); // (a drawn code may be one local 221 sets: both doors open)
		assert(worldVortexOpen(codes, 3) == (2 | 4) && worldVortexOpen(codes, 2) == 8);
		// (A door's walk: shut while its bit is clear; open, on only the drawn.)
		assert(worldVortexWay(0, 1, 0) == 0 && worldVortexWay(1, 1, 0) == 2 && worldVortexWay(1, 2, 0) == 1 && worldVortexWay(6, 3, 2) == 2 && worldVortexWay(6, 3, 1) == 1 && worldVortexWay(6, 3, 3) == 0);
		assert(worldVortexWay(15, 0, 0) == 1 && worldVortexWay(15, 4, 4) == 0 && worldVortexWay(15, 4, -1) == 0);
		// (The draws: each unlike those before, a repeat drawn again.)
		const int seq[] = {4, 4, 7, 4, 7, 1, 2};
		int at = 0, drawn[4];
		worldVortexDraw([&]() { return seq[at++]; }, drawn);
		assert(at == 7 && drawn[0] == 4 && drawn[1] == 7 && drawn[2] == 1 && drawn[3] == 2);
		assert(std::string(kWorldVortexColours[0]) == "dark" && std::string(kWorldVortexColours[1]) == "red" && std::string(kWorldVortexColours[7]) == "white");
		assert(worldVortexValue(snm, kWorldVortexValue) && worldVortexValue(snm, kWorldVortexValue + 3) && !worldVortexValue(snm, kWorldVortexValue + 4) && !worldVortexValue(snm - 1, kWorldVortexValue));
		assert(!worldKeptValue(snm, kWorldVortexValue) && !worldPiecesValue(snm, kWorldVortexValue) && kWorldVortexValue + 3 < kWorldTiedNeed && kWorldVortexValue > kWorldRoadMet + 8);
		for (int g = 0; g < worldGameCount(); ++g) for (int k = 0; k <= 3; ++k)
			assert(!worldDialValue(g, kWorldVortexValue + k) && !worldProbeValue(g, kWorldVortexValue + k) && !worldGatorsValue(g, kWorldVortexValue + k) && !worldRoadValue(g, kWorldVortexValue + k));
		assert(worldExportVersion("samnmax") >= kWorldExportVersion + 18); // (from 0496 on: its own case asks its version)
	}
	std::puts("PASS: from 0470 Sam & Max's Mystery Vortex, its magnets' levers opening its hall's doors and its mirror to them, in the catalog (export version 43)");
	// (From 0496) Sam & Max's mood ring: the ball retriever (242) used on the
	// ball of twine (room 28, 285), one row read by the magnet on it (its
	// class 6, kWorldClassValue + 13) and bit 220 too (kWorldValueAlsos),
	// that bit kept; the ring (286) carried late; room 39's entry played
	// through, its game's alone; the hall's door drawn preset, the first of
	// its doors; the version, 44.
	{
		using namespace WorldCatalog;
		int snm = -1;
		for (int g = 0; g < worldGameCount(); ++g) if (sameId(kWorldGames[g].gameid, "samnmax")) snm = g;
		assert(snm >= 0);
		int rows = 0;
		const WorldValueReader *ball = nullptr;
		for (const WorldValueReader &v : kWorldValueReaders) if (v.game == snm && v.room == 28) { ball = &v; ++rows; }
		assert(rows == 1 && ball->object == 285 && ball->kind == kWorldVerbUse && ball->with == 242 && !ball->need && ball->reads == kWorldClassValue + 13 && !ball->later && !ball->kids && !ball->marks);
		const WorldKeptClass *magnet = worldKeptClass(snm, ball->reads);
		assert(magnet && magnet->object == 242 && magnet->cls == 6 && worldKeptValue(snm, ball->reads));
		assert(worldValueAlso(*ball) == 0x8000 + 220 && worldKeptValue(snm, 0x8000 + 220) && !worldKeptValue(snm, 0x8000 + 221) && !worldKeptValue(snm - 1, 0x8000 + 220));
		int alsos = 0;
		for (const WorldValueAlso &a : kWorldValueAlsos) if (a.game == snm && a.room == 28) { ++alsos; assert(a.object == 285 && a.kind == kWorldVerbUse && a.with == 242 && a.reads == ball->reads && a.also == 0x8000 + 220); }
		assert(alsos == 1);
		int late = 0;
		for (const WorldLateCarried &l : kWorldLateCarried) if (l.game == snm) { ++late; assert(l.thing == 286 || l.thing == 571); } // (from 0537 the tooth too: its own case)
		assert(late == 2);
		int played = 0;
		for (const WorldEntryPlayed &e : kWorldEntriesPlayed) { ++played; assert(e.game == snm && e.room == 39); }
		assert(played == 1 && worldEntryPlayed(snm, 39) && !worldEntryPlayed(snm, 37) && !worldEntryPlayed(snm, 38) && !worldEntryPlayed(snm - 1, 39));
		for (int r : {15, 16, 25, 45, 53}) assert(!worldEntryPlayed(snm, r));
		const WorldVortex *v = worldVortexHall(snm, 37);
		int presets = 0;
		for (const WorldPresetVar &p : kWorldPresetVars) if (p.game == snm) { ++presets; assert(p.var == 252 && v && p.value == v->doors[0]); }
		assert(presets == 1);
		const WorldLink *back = worldLinkFrom(snm, 39, 365);
		assert(back && back->target == 37 && !back->arrival);
		assert(worldExportVersion("samnmax") >= kWorldExportVersion + 19); // (from 0504 on: its own case asks its version)
	}
	std::puts("PASS: from 0496 Sam & Max's mood ring, given by the ball of twine and to Shuv-Oohl, back into the vortex's hall, in the catalog (export version 44)");
	// (From 0504) Sam & Max's vortex mirror (room 37, 349) no door again: no
	// link of the hall to room 38, its answers filed as any thing's, its pick
	// up (verb 3) played on into room 38 at 355 (kWorldGoesOn, alone only); room 38's 355
	// still a door back to 349; the vortex row's mirror the same; the
	// version, 45.
	{
		using namespace WorldCatalog;
		int snm = -1;
		for (int g = 0; g < worldGameCount(); ++g) if (sameId(kWorldGames[g].gameid, "samnmax")) snm = g;
		assert(snm >= 0);
		assert(!worldLinkFrom(snm, 37, 349) && worldGoesOn(snm, 37, 349, 0) && !worldGoesOn(snm, 37, 349, 35) && worldGoesOnAny(snm, 37, 349));
		const WorldLink *back = worldLinkFrom(snm, 38, 355);
		assert(back && back->target == 37 && back->arrival == 349);
		const WorldVortex *v = worldVortexHall(snm, 37);
		assert(v && v->mirror == 349 && v->magnets == 38);
		int toMagnets = 0;
		const WorldMap *map = worldMap(snm);
		assert(map);
		for (int i = 0; i < map->linkCount; ++i) if (map->links[i].room == 37 && map->links[i].target == 38) ++toMagnets;
		assert(toMagnets == 0 && map->linkCount == 92);
		assert(worldExportVersion("samnmax") >= kWorldExportVersion + 20); // (from 0505 on: its own case asks its version)
	}
	std::puts("PASS: from 0504 Sam & Max's vortex mirror no door, its answer going on to room 38, in the catalog (export version 45)");
	// (From 0505) Sam & Max's dunk booth (rooms 25 and 26): room 25's entry
	// sets bit 67 while bit 66 is clear and bit 66 always, both kept; the
	// booth's door (273) used alone read by bit 67, the hatch (270) used
	// alone read by its class 32 taken (kWorldClassValue + 202, its negative,
	// 1 while touchable), kept; the snow globe (272) run as one the hatch's
	// answer shows (kWorldValueRevealeds); no box rows; the slots before it
	// rows of no game; the version, 46.
	{
		using namespace WorldCatalog;
		int snm = -1;
		for (int g = 0; g < worldGameCount(); ++g) if (sameId(kWorldGames[g].gameid, "samnmax")) snm = g;
		assert(snm >= 0);
		const int inBooth = 0x8000 + 67, entered = 0x8000 + 66, hatch = kWorldClassValue + 202;
		int entries = 0;
		const WorldEntryValue *first = nullptr, *second = nullptr;
		for (const WorldEntryValue &e : kWorldEntryValues) if (e.game == snm) { ++entries; if (!first) first = &e; else second = &e; }
		assert(entries == 2 && first->room == 25 && first->var == inBooth && first->value == 1 && first->unless == entered);
		assert(second->room == 25 && second->var == entered && second->value == 1 && !second->unless && first < second);
		for (int var : {inBooth, entered, hatch}) assert(worldKeptValue(snm, var) && worldKeptValueAs(snm, var, 1) == 1 && worldKeptValueAs(snm, var, 2) < 0);
		const WorldKeptClass *c = worldKeptClass(snm, hatch);
		assert(c && c == &kWorldKeptClasses[202] && c->object == 270 && c->cls == -32 && worldKeptClassNumber(*c) == 32 && worldKeptClassValue(*c, false) == 1 && worldKeptClassValue(*c, true) == 0);
		for (int k = 60; k < 202; ++k) assert(kWorldKeptClasses[k].game != snm && !worldKeptClass(snm, kWorldClassValue + k));
		int door = 0, opened = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != snm || v.room != 26) continue;
			if (v.object == 272) continue; // (from 0506 the globe's in the box: its own case)
			assert(v.kind == kWorldVerbUse && !v.with && !v.need && !v.later && !v.kids && !v.marks && !worldValueAlso(v));
			if (v.object == 273) { ++door; assert(v.reads == inBooth); }
			else { ++opened; assert(v.object == 270 && v.reads == hatch); }
		}
		assert(door == 1 && opened == 1);
		assert(worldValueRevealed(snm, 26, 272) && !worldValueRevealed(snm, 26, 270) && !worldValueRevealed(snm, 26, 269));
		assert(worldExportVersion("samnmax") >= kWorldExportVersion + 21); // (from 0506 on: its own case asks its version)
	}
	std::puts("PASS: from 0505 Sam & Max's dunk booth, Max in it by room 25's first entry, its door, its hatch and the snow globe, in the catalog (export version 46)");
	// (From 0506) Sam & Max's ice pick, cork and snow globe corked: three
	// kept classes after the hatch's (+ 203 the pick's class 6 taken, + 204
	// the cork's, both negatives; + 205 the globe's class 7), each kept at 1;
	// the pick given to the psychic repairman (costume 158) read by + 203;
	// the pick and the cork on each other in the box by + 203; the cork and
	// the globe on each other in the box by + 204; none another game's; the
	// version, 47.
	{
		using namespace WorldCatalog;
		int snm = -1;
		for (int g = 0; g < worldGameCount(); ++g) if (sameId(kWorldGames[g].gameid, "samnmax")) snm = g;
		assert(snm >= 0);
		const int pick = kWorldClassValue + 203, cork = kWorldClassValue + 204, corked = kWorldClassValue + 205;
		const WorldKeptClass *a = worldKeptClass(snm, pick), *b = worldKeptClass(snm, cork), *c = worldKeptClass(snm, corked);
		assert(a == &kWorldKeptClasses[203] && a->object == 530 && a->cls == -6 && worldKeptClassValue(*a, false) == 1);
		assert(b == &kWorldKeptClasses[204] && b->object == 496 && b->cls == -6 && worldKeptClassValue(*b, false) == 1);
		assert(c == &kWorldKeptClasses[205] && c->object == 272 && c->cls == 7 && worldKeptClassValue(*c, true) == 1 && worldKeptClassValue(*c, false) == 0);
		for (int var : {pick, cork, corked}) assert(worldKeptValue(snm, var) && worldKeptValueAs(snm, var, 1) == 1 && worldKeptValueAs(snm, var, 2) < 0 && !worldKeptValue(snm - 1, var));
		static const int rows[5][5] = {{30, kWorldPersonThing + 158, kWorldVerbGive, 530, kWorldClassValue + 203}, {53, 496, kWorldVerbUse, 530, kWorldClassValue + 203},
			{56, 530, kWorldVerbUse, 496, kWorldClassValue + 203}, {26, 272, kWorldVerbUse, 496, kWorldClassValue + 204}, {53, 496, kWorldVerbUse, 272, kWorldClassValue + 204}};
		int found[5] = {0, 0, 0, 0, 0};
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.reads < pick || v.reads > corked) continue;
			assert(v.game == snm && !v.need && !v.later && !v.kids && !v.marks && !worldValueAlso(v));
			bool row = false;
			for (int k = 0; k < 5; ++k)
				if (v.room == rows[k][0] && v.object == rows[k][1] && v.kind == rows[k][2] && v.with == rows[k][3]) { assert(v.reads == rows[k][4]); ++found[k]; row = true; }
			assert(row);
		}
		for (int k = 0; k < 5; ++k) assert(found[k] == 1);
		assert(worldExportVersion("samnmax") >= kWorldExportVersion + 22); // (from 0519 on: its own case asks its version)
	}
	std::puts("PASS: from 0506 Sam & Max's ice pick read by the psychic repairman, the cork cut free and the snow globe corked, in the catalog (export version 47)");
	// (From 0519) Sam & Max's mini-vortex booth and the snow globe charged:
	// its session, kWorldSessions' second row (room 40, local script 204, its
	// game's own verbs), held (kWorldSessionHolds: begun by 378, an `over`),
	// no clock of DOTT's kind, kept at 1; two kept classes after the cork's
	// (+ 206 the globe's class 29, + 207 its 12), each kept at 1; the booth
	// used alone and the globe on it read by the session, the globe's row by
	// its charge too (kWorldValueAlsos); the globe looked at carried (a row of
	// kWorldCarriedNeed) by kWorldBitsValue + 26 (+ 205, + 206, + 207); room
	// 40's exit taking + 206 while + 205 is 0 (kWorldLeftSets); none another
	// game's; the version, 48.
	{
		using namespace WorldCatalog;
		int snm = -1;
		for (int g = 0; g < worldGameCount(); ++g) if (sameId(kWorldGames[g].gameid, "samnmax")) snm = g;
		assert(snm >= 0);
		const int session = kWorldSessionValue + 1, charged = kWorldClassValue + 206, unlooked = kWorldClassValue + 207, corked = kWorldClassValue + 205, bitsVar = kWorldBitsValue + 26;
		const WorldSession *k = worldSession(snm, session);
		assert(k && k == &kWorldSessions[1] && k->room == 40 && k->script == 204 && !k->verbs && !k->clock && !k->late && worldSessionIn(snm, 40) == session && !worldSessionIn(snm, 39));
		const WorldSessionHold *h = worldSessionHold(snm, session);
		assert(h && h->start == 378 && h->over > 0 && !worldSessionClock(snm, session) && !worldSessionHold(snm, kWorldSessionValue + 0) && !worldSessionHold(snm - 1, session));
		assert(sizeof(kWorldSessionHolds) / sizeof(kWorldSessionHolds[0]) == 1 && sizeof(kWorldLeftSets) / sizeof(kWorldLeftSets[0]) >= 1); // (from 0521 at least: room 57's after it)
		const WorldKeptClass *a = worldKeptClass(snm, charged), *b = worldKeptClass(snm, unlooked);
		assert(a == &kWorldKeptClasses[206] && a->object == 272 && a->cls == 29 && worldKeptClassValue(*a, true) == 1 && worldKeptClassValue(*a, false) == 0);
		assert(b == &kWorldKeptClasses[207] && b->object == 272 && b->cls == 12 && worldKeptClassValue(*b, true) == 1);
		for (int var : {session, charged, unlooked}) assert(worldKeptValue(snm, var) && worldKeptValueAs(snm, var, 1) == 1 && worldKeptValueAs(snm, var, 2) < 0 && !worldKeptValue(snm - 1, var));
		const WorldValueBits *bits = worldValueBits(snm, bitsVar);
		for (int k = 16; k < 26; ++k) assert(!worldValueBits(snm, kWorldBitsValue + k)); // (+ 16 to + 25 others')
		assert(bits && bits->vars[0] == corked && bits->vars[1] == charged && bits->vars[2] == unlooked && !bits->vars[3] && !worldKeptValue(snm, bitsVar));
		int values = 0;
		for (short x : bits->values) if (x) { assert(x > 0 && x < 8 && x != 2 && x != 3); ++values; }
		assert(values == 5);
		int alone = 0, globeOn = 0, looked = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.reads != session && v.reads != bitsVar) continue;
			assert(v.game == snm && !v.later && !v.kids && !v.marks);
			if (v.reads == bitsVar) { ++looked; assert(v.room == 26 && v.object == 272 && v.kind == kWorldVerbLook && !v.with && v.need == kWorldCarriedNeed && !worldValueAlso(v)); continue; }
			assert(v.room == 40 && v.object == 378 && v.kind == kWorldVerbUse && !v.need);
			if (!v.with) { ++alone; assert(!worldValueAlso(v)); }
			else { ++globeOn; assert(v.with == 272 && worldValueAlso(v) == charged); }
		}
		assert(alone == 1 && globeOn == 1 && looked == 1);
		const WorldLeftSet &l = kWorldLeftSets[0];
		assert(l.game == snm && l.room == 40 && l.var == charged && l.to == 0 && l.whileVar == corked && l.whileValue == 0);
		assert(worldExportVersion("samnmax") >= kWorldExportVersion + 23); // (from 0520 on: its own case asks its version)
	}
	std::puts("PASS: from 0519 Sam & Max's mini-vortex booth's session, the snow globe charged, its charge lost leaving uncorked and looked at carried, in the catalog (export version 48)");
	// (From 0520) Sam & Max's hot tub's gifts and the totems: bits 169 to 172
	// kept at 1; the hot tub (room 54, 515) given the snow globe by its
	// charge (kWorldClassValue + 206) and the pillow (428) by bit 172; the
	// totems (room 55, 522 to 525) looked at each by its own bit; no other
	// row of rooms 54 and 55 reading them; the version, 49.
	{
		using namespace WorldCatalog;
		int snm = -1;
		for (int g = 0; g < worldGameCount(); ++g) if (sameId(kWorldGames[g].gameid, "samnmax")) snm = g;
		assert(snm >= 0);
		for (int b = 169; b <= 172; ++b) assert(worldKeptValue(snm, 0x8000 + b) && worldKeptValueAs(snm, 0x8000 + b, 1) == 1 && worldKeptValueAs(snm, 0x8000 + b, 2) < 0 && !worldKeptValue(snm - 1, 0x8000 + b));
		int globe = 0, pillow = 0, totems[4] = {0, 0, 0, 0};
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != snm || (v.room != 54 && v.room != 55)) continue;
			assert(!v.need && !v.later && !v.kids && !v.marks && !worldValueAlso(v));
			if (v.room == 54) {
				assert(v.object == 515 && v.kind == kWorldVerbUse);
				if (v.with == 272) { ++globe; assert(v.reads == kWorldClassValue + 206); }
				else if (v.with == 548) assert(v.reads == 0x8000 + 171); // (from 0521 the gourd's)
				else if (v.with == 571) assert(v.reads == 0x8000 + 170); // (from 0537 the tooth's)
				else { ++pillow; assert(v.with == 428 && v.reads == 0x8000 + 172); }
				continue;
			}
			assert(v.object >= 522 && v.object <= 525 && v.kind == kWorldVerbLook && !v.with && v.reads == 0x8000 + 169 + (v.object - 522));
			++totems[v.object - 522];
		}
		assert(globe == 1 && pillow == 1 && totems[0] == 1 && totems[1] == 1 && totems[2] == 1 && totems[3] == 1);
		assert(worldExportVersion("samnmax") >= kWorldExportVersion + 24); // (from 0521 on: its own case asks its version)
	}
	std::puts("PASS: from 0520 Sam & Max's hot tub given the charged snow globe and the pillow, its totems by their bits, in the catalog (export version 49)");
	// (From 0521) Sam & Max's gourd: room 57's person (costume 296) of its
	// cast; given John Muir's portrait (408) read by bit 135, its only row of
	// room 57; the gourd given to the hot tub (room 54, 515) by bit 171; its talk by bit 137 and also 135 and 136, giving the gourd
	// (548); 137 set by its exit while 135 is 1 (kWorldLeftSets' second
	// row); 135 to 137 kept at 1; the version, 50.
	{
		using namespace WorldCatalog;
		int snm = -1;
		for (int g = 0; g < worldGameCount(); ++g) if (sameId(kWorldGames[g].gameid, "samnmax")) snm = g;
		assert(snm >= 0);
		bool cast = false;
		for (const WorldCastGuest &c : kWorldCast) cast = cast || (c.game == snm && c.room == 57 && c.guest.costume == 296);
		assert(cast);
		for (int b = 135; b <= 137; ++b) assert(worldKeptValue(snm, 0x8000 + b) && worldKeptValueAs(snm, 0x8000 + b, 1) == 1 && worldKeptValueAs(snm, 0x8000 + b, 2) < 0 && !worldKeptValue(snm - 1, 0x8000 + b));
		int rows = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != snm || v.room != 57) continue;
			++rows;
			assert(v.object == kWorldPersonThing + 296 && v.kind == kWorldVerbGive && v.with == 408 && v.reads == 0x8000 + 135 && !v.need && !v.later && !v.kids && !v.marks && !worldValueAlso(v));
		}
		assert(rows == 1);
		int gourdOn = 0;
		for (const WorldValueReader &v : kWorldValueReaders) gourdOn += v.game == snm && v.room == 54 && v.object == 515 && v.kind == kWorldVerbUse && v.with == 548 && v.reads == 0x8000 + 171 && !v.need;
		assert(gourdOn == 1);
		int talks = 0;
		for (const WorldTalk &t : kWorldTalks) {
			if (t.game != snm || t.room != 57) continue;
			++talks;
			assert(t.object == kWorldPersonThing + 296 && t.kind == kWorldVerbTalk && t.costume == 296 && t.reads == 0x8000 + 137 && t.gives == 548 && t.also[0] == 0x8000 + 135 && t.also[1] == 0x8000 + 136 && !t.also[2]);
		}
		assert(talks == 1);
		int sets = 0;
		for (const WorldLeftSet &l : kWorldLeftSets) {
			if (l.game != snm || l.room != 57) continue;
			++sets;
			assert(l.var == 0x8000 + 137 && l.to == 1 && l.whileVar == 0x8000 + 135 && l.whileValue == 1);
		}
		assert(sets == 1 && sizeof(kWorldLeftSets) / sizeof(kWorldLeftSets[0]) == 2);
		assert(worldExportVersion("samnmax") >= kWorldExportVersion + 25); // (from 0537 on: its own case asks its version)
	}
	std::puts("PASS: from 0521 Sam & Max's gourd: room 57's person given John Muir's portrait, its exit, its talk giving the gourd, in the catalog (export version 50)");
	// (From 0537) Sam & Max's dinosaur's tooth: Rex's machine (room 59, the
	// box 564, the mouth 569, scripts 204, 202 and 201, its pictures 2, 3,
	// 2, 1, 1 to 5 frames each, 2 put in 1 by a stop, 3 held, `unless` the
	// string tied); its pure rules: the clock's picture, and a stop in
	// three cases (3 kept, 2 put in 1, 1 and 0 kept); the mouth's picture a
	// value kept (kWorldPictureValues, 1 to 3); the string's class 32 taken,
	// + 208 (its negative), kept; the box by + 208, the loose end on the
	// mouth by its picture, Max on the string by + 208, the tooth on the hot
	// tub by bit 170; the string with Max played on (kWorldGoesOn, not with
	// nothing); the tooth carried late; the version, 51.
	{
		using namespace WorldCatalog;
		int snm = -1;
		for (int g = 0; g < worldGameCount(); ++g) if (sameId(kWorldGames[g].gameid, "samnmax")) snm = g;
		assert(snm >= 0);
		const WorldMachine *m = worldMachine(snm, 59);
		assert(m && m == &kWorldMachines[0] && sizeof(kWorldMachines) / sizeof(kWorldMachines[0]) == 1 && !worldMachine(snm, 58) && !worldMachine(snm - 1, 59));
		assert(m->box == 564 && m->mouth == 569 && m->script == 204 && m->cycle == 202 && m->stop == 201 && m->least == 1 && m->most == 5 && m->each >= m->least && m->each <= m->most && m->frameTicks == 6);
		assert(m->pictures[0] == 2 && m->pictures[1] == 3 && m->pictures[2] == 2 && m->pictures[3] == 1 && m->slip == 2 && m->slipTo == 1 && m->holdAt == 3 && m->unless == kWorldClassValue + 208);
		// (The clock: 2 from the start for `each` frames, then 3, 2, 1, again.)
		const int frame = m->frameTicks, turn = m->each * m->frameTicks;
		assert(worldMachinePicture(*m, 0) == 2 && worldMachinePicture(*m, turn - 1) == 2 && worldMachinePicture(*m, turn) == 3 && worldMachinePicture(*m, 2 * turn) == 2 && worldMachinePicture(*m, 3 * turn) == 1);
		assert(worldMachinePicture(*m, 4 * turn) == 2 && worldMachinePicture(*m, 5 * turn + frame) == 3 && worldMachinePicture(*m, -5) == 2);
		// (A stop, three cases: in 3, left wide open; in 2, put in 1; in 1 (and
		// 0, as its script leaves it about the roars), left so.)
		assert(worldMachineStop(*m, m->holdAt) == 3);
		assert(worldMachineStop(*m, 2) == 1);
		assert(worldMachineStop(*m, 1) == 1 && worldMachineStop(*m, 0) == 0);
		// (Only a stop in `holdAt` leaves the mouth as the loose end's row ties
		// it: some tick of each turn is so.)
		int open = 0;
		for (int t = 0; t < 4 * turn; t += frame) open += worldMachineStop(*m, worldMachinePicture(*m, t)) == m->holdAt;
		assert(open == m->each);
		const int mouth = kWorldThingPicture + 569, tied = kWorldClassValue + 208;
		const WorldPictureValue *pv = worldPictureValue(snm, mouth);
		assert(pv && pv->room == 59 && pv->object == 569 && !worldPictureValue(snm - 1, mouth));
		assert(worldKeptValue(snm, mouth) && worldKeptValueAs(snm, mouth, 1) == 1 && worldKeptValueAs(snm, mouth, 3) == 3 && worldKeptValueAs(snm, mouth, 4) < 0);
		const WorldKeptClass *s = worldKeptClass(snm, tied);
		assert(s && s == &kWorldKeptClasses[208] && s->object == 570 && s->cls == -32 && worldKeptClassValue(*s, false) == 1 && worldKeptClassValue(*s, true) == 0 && worldKeptValue(snm, tied) && worldKeptValueAs(snm, tied, 1) == 1);
		assert(worldKeptValue(snm, 0x8000 + 170) && worldKeptValueAs(snm, 0x8000 + 170, 1) == 1 && !worldKeptValue(snm, 0x8000 + 124));
		// (Each of its game's values kept once: a row twice gives its readers'
		// answers twice, and the things file is refused.)
		for (const WorldKeptValue &a : kWorldKeptValues) { int same = 0; for (const WorldKeptValue &b : kWorldKeptValues) same += a.game == snm && b.game == a.game && b.var == a.var; assert(a.game != snm || same == 1); }
		int box = 0, tie = 0, pull = 0, toothOn = 0, rows = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != snm) continue;
			if (v.room == 54 && v.with == 571) { ++toothOn; assert(v.object == 515 && v.kind == kWorldVerbUse && v.reads == 0x8000 + 170 && !v.need); }
			if (v.room != 59) continue;
			++rows;
			assert(v.kind == kWorldVerbUse && !v.need && !v.later && !v.kids && !v.marks && !worldValueAlso(v));
			if (v.object == 564) { ++box; assert(!v.with && v.reads == tied); }
			else if (v.object == 569) { ++tie; assert(v.with == 315 && v.reads == mouth); }
			else { ++pull; assert(v.object == 570 && v.with == 35 && v.reads == tied); }
		}
		assert(rows == 3 && box == 1 && tie == 1 && pull == 1 && toothOn == 1);
		assert(worldGoesOn(snm, 59, 570, 35) && !worldGoesOn(snm, 59, 570, 0) && !worldGoesOn(snm, 59, 568, 570) && !worldLinkFrom(snm, 59, 570));
		int late = 0;
		for (const WorldLateCarried &l : kWorldLateCarried) late += l.game == snm && l.thing == 571;
		assert(late == 1);
		assert(worldExportVersion("samnmax") >= kWorldExportVersion + 26); // (from 0539 on: its own case asks its version)
	}
	std::puts("PASS: from 0537 Sam & Max's dinosaur's tooth: Rex's mouth on its clock and stopped by a tap, the loose end tied by its picture, Max on the string, the tooth carried, in the catalog (export version 51)");
	// (From 0539) Sam & Max's hand and bowling ball: the hand's class 6 kept
	// as its negative at + 214 (after + 208 to + 213, rows of no game); bit 38
	// and + 214 kept at 1; the hand carried a row of kWorldCarriedValues
	// (kWorldSamnmaxHandCarried: room 16's 152 alone, not kept itself);
	// Snuckey's clerk's talk (room 11, costume 63) by it, also 38 and + 214,
	// giving nothing; the hand on the retriever in the box (room 24's 242)
	// read by + 214; the bowling ball (room 45, 430) with the retriever read
	// by kWorldBitsValue + 46 (+ 12, + 13, + 14; at 1, 3 and 5), after + 27 to
	// + 45, rows of no game; the version, 52.
	{
		using namespace WorldCatalog;
		int snm = -1;
		for (int g = 0; g < worldGameCount(); ++g) if (sameId(kWorldGames[g].gameid, "samnmax")) snm = g;
		assert(snm >= 0);
		const int handFree = kWorldClassValue + 214, trained = 0x8000 + 38, ballBits = kWorldBitsValue + 46;
		for (int k = 209; k < 214; ++k) assert(kWorldKeptClasses[k].game == -1 && !worldKeptClass(snm, kWorldClassValue + k)); // (+ 209 to + 213 others'; + 208 0537's, as stacked)
		const WorldKeptClass *free = worldKeptClass(snm, handFree);
		assert(free == &kWorldKeptClasses[214] && free->object == 152 && free->cls == -6 && worldKeptClassValue(*free, false) == 1 && worldKeptClassValue(*free, true) == 0);
		for (int var : {handFree, trained}) assert(worldKeptValue(snm, var) && worldKeptValueAs(snm, var, 1) == 1 && worldKeptValueAs(snm, var, 2) < 0 && !worldKeptValue(snm + 1, var)); // (Day of the Tentacle's bit 38 kept too)
		const WorldCarriedValue *handCarried = worldCarriedValue(snm, kWorldSamnmaxHandCarried);
		assert(handCarried && handCarried->things[0] == 152 && handCarried->rooms[0] == 16 && !handCarried->things[1] && !worldKeptValue(snm, kWorldSamnmaxHandCarried));
		int clerk = 0;
		for (const WorldTalk &t : kWorldTalks) {
			if (t.game != snm || t.room != 11) continue;
			++clerk;
			assert(t.object == kWorldPersonThing + 63 && t.kind == kWorldVerbTalk && t.costume == 63 && t.reads == kWorldSamnmaxHandCarried && !t.gives && t.also[0] == trained && t.also[1] == handFree && !t.also[2]);
		}
		assert(clerk == 1);
		for (int k = 27; k < 46; ++k) assert(!worldValueBits(snm, kWorldBitsValue + k) && (kWorldValueBits[k].game == -1 || k == 44)); // (+ 27 to + 45 others'; + 44 Day of the Tentacle's, 0536, as stacked)
		const WorldValueBits *bits = worldValueBits(snm, ballBits);
		assert(bits && bits == &kWorldValueBits[46] && bits->vars[0] == kWorldClassValue + 12 && bits->vars[1] == kWorldClassValue + 13 && bits->vars[2] == kWorldClassValue + 14 && !bits->vars[3] && !worldKeptValue(snm, ballBits));
		assert(bits->values[0] == 1 && bits->values[1] == 3 && bits->values[2] == 5 && !bits->values[3]);
		int handOn = 0, ballOn = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != snm) continue;
			if (v.reads == handFree) { ++handOn; assert(v.room == 24 && v.object == 242 && v.kind == kWorldVerbUse && v.with == 152 && !v.need && !worldValueAlso(v)); }
			if (v.room == 45) { ++ballOn; assert(v.object == 430 && v.kind == kWorldVerbUse && v.with == 242 && v.reads == ballBits && !v.need && !v.later && !worldValueAlso(v)); }
		}
		assert(handOn == 1 && ballOn == 1);
		assert(worldExportVersion("samnmax") >= kWorldExportVersion + 27); // (from 0540 on: its own case asks its version)
	}
	std::puts("PASS: from 0539 Sam & Max's hand freed by Snuckey's clerk's talk, on the ball retriever, the bowling ball got by it, in the catalog (export version 52)");
	// (From 0540) Sam & Max's patrol's panel: room 50 a scene of
	// kWorldAnswerScenes, the one played unseen there (kWorldSceneUnseen),
	// no place's; the ball given to room 43's droid by its row (global 94,
	// bits 155 and 213), no reader of room 43; its row
	// of kWorldPatrolPanels: jacks 466 to 470, holes 471 to 475, pictures 461
	// to 465, jack 0 kept as + 215 (466's class 32, after + 214), its count's
	// start 84 by 80 under 20 (halted pulled out, not plugged in), its alarm's
	// bits 77 and 206; the values kept; the version, 53.
	{
		using namespace WorldCatalog;
		int snm = -1;
		for (int g = 0; g < worldGameCount(); ++g) if (sameId(kWorldGames[g].gameid, "samnmax")) snm = g;
		assert(snm >= 0);
		const WorldAnswerScene *panelScene = worldAnswerScene(snm, 50);
		assert(panelScene && panelScene->costume == kWorldSceneUnseen && kWorldSceneUnseen < -1 && worldRoomKind(snm, 50) == kWorldScene);
		const WorldPatrolPanel *p = worldPatrolPanel(snm, 50);
		assert(p && p == &kWorldPatrolPanels[0] && sizeof(kWorldPatrolPanels) / sizeof(kWorldPatrolPanels[0]) == 1 && !worldPatrolPanel(snm, 43) && !worldPatrolPanel(snm - 1, 50));
		assert(p->from == 43 && p->person == kWorldPersonThing + 219 && p->actor == 7 && p->gives == 94 && p->verb == 3 && p->with == 430 && p->given == 0x8000 + 155 && p->once == 0x8000 + 213 && p->ready == 0x8000 + 3 && p->verbScript == 200 && p->first == 466 && p->jacks == 5 && p->pictures == 461 && p->haltJack == 0 && p->halted == kWorldClassValue + 215);
		assert(p->counts == 261 && p->start == 84 && p->step == 80 && p->threshold == 20 && p->setup == 89 && p->walk == 91 && p->alarm == 92 && p->sets == 0x8000 + 77 && p->also == 0x8000 + 206);
		assert(worldPatrolHalted(*p, 1) && !worldPatrolHalted(*p, 0));
		bool plugged = false;
		assert(worldPatrolJack(*p, 466, plugged) == 0 && plugged && worldPatrolJack(*p, 470, plugged) == 4 && plugged && worldPatrolJack(*p, 471, plugged) == 0 && !plugged);
		assert(worldPatrolJack(*p, 475, plugged) == 4 && !plugged && worldPatrolJack(*p, 465, plugged) == -1 && worldPatrolJack(*p, 476, plugged) == -1);
		const WorldKeptClass *jack = worldKeptClass(snm, p->halted);
		assert(jack == &kWorldKeptClasses[215] && jack->object == 466 && jack->cls == 32 && worldKeptClassValue(*jack, true) == 1 && worldKeptClassValue(*jack, false) == 0);
		for (int var : {p->halted, 0x8000 + 155, 0x8000 + 213, p->sets, p->also}) assert(worldKeptValue(snm, var) && worldKeptValueAs(snm, var, 1) == 1 && worldKeptValueAs(snm, var, 2) < 0 && !worldKeptValue(snm - 1, var));
		for (const WorldValueReader &v : kWorldValueReaders) assert(v.game != snm || v.room != 43); // (the droid given the ball by the row: see kWorldPatrolPanels)
		const WorldMap *map = worldMap(snm);
		for (int i = 0; map && i < map->roomCount; ++i) assert(map->rooms[i].room != 50);
		assert(map && worldExportVersion("samnmax") == kWorldExportVersion + 28);
	}
	std::puts("PASS: from 0540 Sam & Max's patrol's panel: the ball given to the droid, room 50 unseen, its jacks, jack 0 halting the patrol, its alarm, in the catalog (export version 53)");
	// (From 0310) The Dig's start's three, which Boston's boot script gives
	// him: the Pen Ultimate (40, room 1), the arming key (43, room 2, its
	// cockpit, a place) and the flashlight (139, room 17); rows of a game
	// whose grid holds a thing as the pointer, of after 0308 (none given by
	// the value of before: read back as none), bits 0 to 2; its export's own
	// version, 34 on (it shared Zak's before). The wreck's device (room 19,
	// 155) no door: its carried use is not one (tools/world_maps.py's
	// CARRIED_USES), the wreck's way out (151) still one; 138 doors.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int dig = -1, rows = 0;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "dig")) dig = g;
		for (const WorldStartThing &s : kWorldStartThings) rows += s.game == dig;
		assert(dig >= 0 && rows == 3 && worldHeldThing(dig) && worldOverlay(dig));
		const int things[3] = {40, 43, 139}, rooms[3] = {1, 2, 17};
		for (int k = 0; k < 3; ++k)
			assert(worldStartThing(dig, things[k]) && worldStartThing(dig, things[k])->room == rooms[k] && !worldStartThing(dig, things[k])->before0308 && worldStartBit(dig, things[k]) == k);
		assert(worldStartRows(dig) == 7 && worldStartRows(dig, true) == 0 && worldStartGivenValue(dig, kWorldStartGiven) && worldKeptValueAs(dig, kWorldStartGivenRows, 7) == 7 &&
			worldKeptValueAs(dig, kWorldStartGivenRows, 8) == -1 && !worldStartThing(dig, 42) && !worldStartThing(dig, 155));
		const WorldMap *map = worldMap(dig);
		bool cockpit = false;
		for (int i = 0; map && i < map->roomCount; ++i) cockpit = cockpit || map->rooms[i].room == 2;
		assert(map && cockpit && map->linkCount == 138 + 4 + 13 - 1 + 2 + 2 - 1 + 3 + 4 && // (from 0335 the tunnel's and the core's four; from 0336 thirteen more; from 0371 the water's gone; from 0372 the tomb's two; from 0417 the power room's two; from 0418 the crevice's Brink no door; from 0434 the crystal cave's two and the nexus's 196; from 0487 the lab's four)
			 !worldLinkFrom(dig, 19, 155) && worldLinkFrom(dig, 19, 151) && worldLinkFrom(dig, 19, 151)->target == 18);
		assert(worldExportVersion("dig") >= 34);
	}
	std::puts("PASS: The Dig's start's three (the Pen Ultimate, the arming key, the flashlight) in the catalog, things its grid holds; the wreck's device no door");
	// (From 0317) The Dig's Pen Ultimate, whose own tap in its grid plays
	// its own answer (kWorldOwnTaps): a thing its start gives, of a game
	// whose grid holds things, its screen (room 79) no place, no ride's inside
	// nor a close-up of kWorldCloseUps; one row, and of no other game. Its
	// call (kWorldCalls): Miles's button (543) of that screen, 13 in
	// variable 263, her topic global script 91, from the cockpit (room 2, a
	// place), whose Flying Pig (44) is the door to room 4 that the call
	// releases; Borden (544) no row (his detonation wants charges set from
	// things that lie in no place; from 0327 a row, with `needs`, below). Its
	// export's version 35 on.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int dig = -1, taps = 0, calls = 0;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "dig")) dig = g;
		for (const WorldOwnTap &t : kWorldOwnTaps) {
			assert(t.game >= 0 && t.game < games && worldHeldThing(t.game) && worldStartThing(t.game, t.object) && t.screen > 0);
			assert(!worldRideScene(t.game, t.screen) && !worldCloseUpScene(t.game, t.screen) && worldOwnTapScreen(t.game, t.screen) == &t && worldOwnTap(t.game, t.object) == &t);
			const WorldMap *map = worldMap(t.game);
			for (int i = 0; map && i < map->roomCount; ++i) assert(map->rooms[i].room != t.screen);
			for (int i = 0; i < kWorldGames[t.game].sceneCount; ++i) assert(kWorldGames[t.game].scenes[i].room != t.screen);
			taps += t.game == dig;
		}
		for (const WorldCall &c : kWorldCalls) {
			assert(worldOwnTapScreen(c.game, c.screen) && worldCall(c.game, c.screen, c.button) == &c && c.var > 0 && c.who > 0 && c.topic > 0);
			bool place = false;
			const WorldMap *map = worldMap(c.game);
			for (int i = 0; map && i < map->roomCount; ++i) place = place || map->rooms[i].room == c.from;
			assert(place);
			calls += c.game == dig;
		}
		assert(dig >= 0 && taps == 1 && calls == 2 && // (from 0327 Borden's too)
			 worldOwnTap(dig, 40) && worldOwnTap(dig, 40)->screen == 79 && !worldOwnTap(dig, 43) && !worldOwnTap(dig, 139) && !worldOwnTap(5, 40));
		const WorldCall *miles = worldCall(dig, 79, 543);
		assert(miles && miles->var == 263 && miles->who == 13 && miles->topic == 91 && miles->from == 2 && !worldCall(dig, 2, 543)); // (from 0327 Borden a row: below)
		assert(worldLinkFrom(dig, 2, 44) && worldLinkFrom(dig, 2, 44)->target == 4 && worldExportVersion("dig") >= 35);
	}
	std::puts("PASS: The Dig's Pen Ultimate's own tap in its grid (its screen, room 79, no place) and Miles's call from the cockpit in the catalog");
	// (From 0321) The Dig's Flying Pig: its flight played as the cockpit's
	// door (room 2, 44) is gone through from its picture 1 (kWorldDoorTaps),
	// a door to room 4; its inside (room 17) shown by room 4's pig (58,
	// kWorldInsides), no place, ride or close-up, its things listed as a
	// place's but the flashlight (its start's); the target surfaces of rooms
	// 5 and 6 played with things from their pictures past 1 or revealed
	// (kWorldPairPictures). Its export's version 36 on.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int dig = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "dig")) dig = g;
		for (const WorldDoorTap &d : kWorldDoorTaps) assert(d.game >= 0 && d.game < games && worldLinkFrom(d.game, d.room, d.object) && d.from >= 0 && worldDoorTap(d.game, d.room, d.object) == &d);
		for (const WorldInside &i : kWorldInsides) {
			assert(i.game >= 0 && i.game < games && !worldRideScene(i.game, i.screen) && !worldCloseUpScene(i.game, i.screen) && !worldOwnTapScreen(i.game, i.screen) &&
				(worldInsideScreen(i.game, i.screen) == &i || (worldInsideScreen(i.game, i.screen)->room == i.room && worldInsideTap(i.game, i.screen)))); // (from 0424 or a second of its place showing it too, its things answered by one verb: Day of the Tentacle's VCR)
			const WorldMap *map = worldMap(i.game);
			bool place = false;
			for (int k = 0; map && k < map->roomCount; ++k) { assert(map->rooms[k].room != i.screen); place = place || map->rooms[k].room == i.room; }
			assert(place && !worldLinkFrom(i.game, i.room, i.object));
		}
		for (const WorldPairPicture &w : kWorldPairPictures) assert(w.game >= 0 && w.game < games && !worldHome(w.game) && w.picture >= 0 && worldPairPicture(w.game, w.room, w.object, w.picture) == &w);
		assert(dig >= 0 && worldDoorTap(dig, 2, 44) && worldDoorTap(dig, 2, 44)->from == 1 && worldLinkFrom(dig, 2, 44)->target == 4 && !worldDoorTap(dig, 2, 46));
		assert(worldInside(dig, 4, 58) && worldInside(dig, 4, 58)->screen == 17 && worldInsideScreen(dig, 17) && !worldInsideScreen(dig, 79) && worldStartThing(dig, 139) && worldStartThing(dig, 139)->room == 17);
		assert(worldPairPicture(dig, 5, 63, 3) && worldPairPicture(dig, 6, 68, 0) && !worldPairPicture(dig, 5, 63, 0) && !worldPairPicture(5, 5, 63));
		assert(worldExportVersion("dig") >= 36);
	}
	std::puts("PASS: The Dig's Flying Pig's flight through its door, its inside (room 17) and the target surfaces of rooms 5 and 6 in the catalog");
	// (From 0327) Room 4's pig drawn as an actor (costume 7, kWorldActorThings);
	// its hatch (58's class 7), the charges' bits (193, 194) and their arming
	// (63's and 68's class 17) kept values, each read by its rows of
	// kWorldValueReaders (the thing held its `with`, of a game whose grid holds
	// things); Borden's call from the cockpit, needing both armed, 315 set at
	// 1 and kept (its values 1 and 2); Miles's needing none. Version 37 on.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int dig = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "dig")) dig = g;
		assert(dig >= 0 && worldActorThing(dig, 4, 58) && worldActorThing(dig, 4, 58)->costume == 7 && worldInside(dig, 4, 58));
		int hatch = 0, armed5 = 0, armed6 = 0;
		const int classes = (int)(sizeof(kWorldKeptClasses) / sizeof(kWorldKeptClasses[0]));
		for (int k = 0; k < classes; ++k) {
			const WorldKeptClass &w = kWorldKeptClasses[k];
			if (w.game != dig) continue;
			assert(worldKeptClass(dig, kWorldClassValue + k) == &w && worldKeptValue(dig, kWorldClassValue + k));
			hatch = w.object == 58 && w.cls == 7 ? kWorldClassValue + k : hatch;
			armed5 = w.object == 63 && w.cls == 17 ? kWorldClassValue + k : armed5;
			armed6 = w.object == 68 && w.cls == 17 ? kWorldClassValue + k : armed6;
		}
		assert(hatch && armed5 && armed6 && worldKeptValue(dig, 0x8000 + 193) && worldKeptValue(dig, 0x8000 + 194) && worldKeptValue(dig, 315));
		int rows = 0, money = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != dig) continue;
			++rows;
			assert((worldKeptValue(dig, v.reads) || (!v.reads && worldMoney(dig))) && !v.kids && !v.marks && !v.later && v.object < kWorldPersonThing); // (from 0590 one by none, the life crystals counted: see there)
			if (!v.reads || (v.room == 82 && v.object == 560)) { ++money; continue; } // (from 0590 the life crystals' answers: see there)
			if (v.room == 19 && v.object == 152 && v.reads == 0x8000 + 45) continue; // (from 0354 the wreck's hanging wire: see below)
			if (v.room == 32 && v.reads >= kWorldClassValue + 30) continue; // (from 0368 the pool creature's: see below)
			if (v.room == 88 && (v.object == 579 || v.object == 585)) continue; // (from 0372 the tomb's door; from 0404 its guardian's bones: see below)
			if (v.room == 90 && v.reads == 0x8000 + 189) continue; // (from 0418 the alcove's holders: kWorldGatherings' case)
			if (v.room == 90 && v.reads == 0x8000 + 206) continue; // (from 0434 the alcove's ways back to the nexus: see below)
			if (v.room == 105 && v.object == 791) continue; // (from 0487 the crystal cave's slot: see there)
			if (v.room == 73 && v.object == 501) continue; // (from 0498 Maggie's body: see there)
			assert(v.reads == hatch ? v.room == 4 && v.object == 58 && v.kind == kWorldVerbAct && !v.with :
				v.kind == kWorldVerbUse && (v.with == 43 || v.with == 142 || v.with == 143) && (v.room == 5 ? v.object == 63 && v.reads == 0x8000 + 193 : v.room == 6 && v.object == 68 && v.reads == 0x8000 + 194));
		}
		assert(rows - money >= 5 + 1 + 2 + 1 + 1 + 1 + 4 + 4 + 2 + 1 && money >= 8); // (from 0590 less the life crystals' eight; from 0354 the hanging wire's; from 0368 the pool creature's two; from 0371 the water's; from 0372 the tomb's door; from 0404 its guardian's bones; from 0418 the alcove's four holders; from 0434 its four ways back; from 0487 the slot's two; from 0498 the body)
		const WorldCall *borden = worldCall(dig, 79, 544), *miles = worldCall(dig, 79, 543);
		assert(borden && borden->who == 12 && borden->topic == 93 && borden->from == 2 && borden->needs[0] == armed5 && borden->needs[1] == armed6 && borden->sets == 315 && borden->setsValue == 1);
		assert(miles && !miles->needs[0] && !miles->needs[1] && !miles->sets && worldKeptValueAs(dig, 315, 2) == 2 && worldExportVersion("dig") >= 37);
	}
	std::puts("PASS: The Dig's pig drawn, its hatch, the charges armed and Borden's go-ahead in the catalog");
	// (From 0329) The pig drawn in its animation 7, its hatch open (its class
	// 7, kept) in its 8, picture 2; Borden's go-ahead taking the arming key;
	// the asteroid's surface (room 8) a story place reached from the cockpit,
	// a place of its door map no door leads into. Version 38 on.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int dig = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "dig")) dig = g;
		const WorldActorThing *pig = worldActorThing(dig, 4, 58);
		assert(pig && pig->anim == 7 && pig->openAnim == 8 && pig->openClass == 7);
		for (const WorldActorThing &t : kWorldActorThings) assert(t.game == dig || (!t.anim && !t.openAnim && !t.openClass));
		bool hatchKept = false;
		for (int k = 0; k < (int)(sizeof(kWorldKeptClasses) / sizeof(kWorldKeptClasses[0])); ++k) hatchKept = hatchKept || (kWorldKeptClasses[k].game == dig && kWorldKeptClasses[k].object == 58 && kWorldKeptClasses[k].cls == pig->openClass);
		assert(hatchKept && worldCall(dig, 79, 544)->takes == 43 && !worldCall(dig, 79, 543)->takes && worldStartThing(dig, 43));
		bool story = false;
		for (const WorldStoryPlace &p : kWorldStoryPlaces) story = story || (p.game == dig && p.room == 8 && p.from == 2);
		const WorldMap *map = worldMap(dig);
		bool place = false, into = false;
		for (int i = 0; map && i < map->roomCount; ++i) place = place || map->rooms[i].room == 8;
		for (int i = 0; map && i < map->linkCount; ++i) into = into || map->links[i].target == 8;
		// (From 0335 the tunnel's way up leads into the surface: no story
		// place then, its story area's first room, kWorldMap_digAreas.)
		bool area = false;
		for (int i = 0; map && i < map->areaCount; ++i) area = area || map->areas[i].room == 8;
		assert(!story && area && place && worldExportVersion("dig") >= 38);
		for (int i = 0; map && i < map->linkCount; ++i) if (map->links[i].target == 8) assert(map->links[i].room == 10 && map->links[i].object == 82);
		(void)into;
	}
	std::puts("PASS: The Dig's pig's hatch drawn open, the arming key taken by the go-ahead and the asteroid's surface a story place in the catalog");
	// (From 0335) The Dig's tunnel (room 10, taller than the screen) and core
	// (room 9): places of its door map (no story places: doors lead in),
	// their doors as their scripts take the one played: the crack
	// (8, 77) and the tunnel's way up (10, 82) between the surface and the
	// tunnel, the tunnel's dark tunnel (10, 83) and the core's way back (9,
	// 80); each one way's way back the other. Version 39 on.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int dig = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "dig")) dig = g;
		const WorldMap *map = worldMap(dig);
		bool nine = false, ten = false;
		for (int i = 0; map && i < map->roomCount; ++i) { nine = nine || map->rooms[i].room == 9; ten = ten || map->rooms[i].room == 10; }
		assert(map && nine && ten && map->roomCount == 63 + 3 + 1 + 1 + 1 + 1); // (from 0336 the pedestal's, the squares' and the canyon's; from 0372 the tomb; from 0417 the power room; from 0434 the crystal cave; from 0487 the lab)
		const int doors[4][3] = {{8, 77, 10}, {10, 82, 8}, {10, 83, 9}, {9, 80, 10}};
		for (const auto &d : doors) {
			const WorldLink *l = worldLinkFrom(dig, d[0], d[1]);
			assert(l && l->target == d[2] && worldLinkTo(dig, d[2], d[0]));
		}
		for (const WorldStoryPlace &p : kWorldStoryPlaces) assert(p.game != dig);
		assert(worldExportVersion("dig") >= 39);
	}
	std::puts("PASS: The Dig's tunnel and core in its door map");
	// (From 0336) The Dig's pedestal (room 12) and squares (room 14) in its
	// door map with their ways back, Cocytus's canyon (room 15) and its
	// clearings into the first chamber (16) and back; the squares' completion
	// (kWorldCompletions: its four things, its script) of a place of the map;
	// the last two plates carried late (kWorldLateCarried). Version 40 on.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int dig = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "dig")) dig = g;
		const WorldMap *map = worldMap(dig);
		assert(map && map->roomCount == 66 + 1 + 1 + 1 + 1 && map->linkCount == 155 - 1 + 2 + 2 - 1 + 3 + 4); // (from 0371 the water's gone; from 0372 the tomb and its two; from 0417 the power room and its two; from 0418 the crevice's Brink no door; from 0434 the crystal cave and its two, the nexus's 196; from 0487 the lab and its four)
		const int doors[][3] = {{9, 79, 12}, {12, 101, 9}, {12, 104, 9}, {12, 105, 14}, {14, 111, 12}, {14, 114, 12}, {15, 119, 16}, {15, 120, 16}, {16, 133, 15}};
		for (const auto &d : doors) { const WorldLink *l = worldLinkFrom(dig, d[0], d[1]); assert(l && l->target == d[2] && worldLinkTo(dig, d[2], d[0])); }
		const WorldCompletion *w = worldCompletion(dig, 14, -1);
		assert(w && w->script == 158 && w->things[0] == 115 && w->things[3] == 118 && worldCompletion(dig, 14, 158) == w && !worldCompletion(dig, 12, -1));
		for (const WorldCompletion &c : kWorldCompletions) {
			bool place = false;
			const WorldMap *m = worldMap(c.game);
			for (int i = 0; m && i < m->roomCount; ++i) place = place || m->rooms[i].room == c.room;
			assert(place && c.script > 0);
			for (int i = 0; m && i < m->linkCount; ++i) assert(!(m->links[i].room == c.room && m->links[i].object == c.script));
		}
		int late = 0;
		for (const WorldLateCarried &l : kWorldLateCarried) late += l.game == dig && (l.thing == 108 || l.thing == 109);
		assert(late == 2 && worldExportVersion("dig") >= 40);
	}
	std::puts("PASS: The Dig's pedestal, squares and canyon in its door map, the squares' completion and its late plates in the catalog");
	// (From 0337) The Dig's squares' script taking the zero-G digger
	// (kWorldCompletions' `takes`): a thing of its game's, carried (found
	// inside the pig, kWorldInsides), none of the four it checks; each
	// completion's taken none of its things. Version 41 on.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int dig = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "dig")) dig = g;
		const WorldCompletion *w = worldCompletion(dig, 14, 158);
		assert(w && w->takes == 140 && worldExportVersion("dig") >= 41);
		for (const WorldCompletion &c : kWorldCompletions) {
			assert(c.takes >= 0);
			for (short t : c.things) assert(!c.takes || t != c.takes);
		}
		bool inside = false;
		for (const WorldInside &i : kWorldInsides) inside = inside || (i.game == dig && i.screen == 17);
		assert(inside);
	}
	std::puts("PASS: The Dig's squares' script taking the zero-G digger in the catalog");
	// (From 0345) The Dig's wreck's device's own tap at the ramp's clearing
	// (kWorldOwnTapPlaces): a thing of a place of its game (the wreck, room
	// 19) played in another place of its map (21), no screen of its own
	// (kWorldOwnTaps); and The Dig the game whose pictures asked for between
	// its answers of one and of two are played (kWorldAskedBetween), no other
	// game's export changed. Version 42 on.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int dig = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "dig")) dig = g;
		const WorldOwnTapPlace *t = worldOwnTapPlace(dig, 155, 21);
		assert(t && t->from == 19 && !worldOwnTapPlace(dig, 155, 19) && !worldOwnTap(dig, 155));
		for (const WorldOwnTapPlace &p : kWorldOwnTapPlaces) {
			const WorldMap *m = worldMap(p.game);
			bool room = false, from = false;
			for (int i = 0; m && i < m->roomCount; ++i) { room = room || m->rooms[i].room == p.room; from = from || m->rooms[i].room == p.from; }
			// (From 0434 a row by a value may be of a thing with a screen, or
			// of one filed in no place: the Pen Ultimate, its code in room 1.)
			assert(room && p.room != p.from && (p.var ? worldKeptValue(p.game, p.var) : from && !worldOwnTap(p.game, p.object)));
		}
		int between = 0;
		for (const WorldAskedBetween &w : kWorldAskedBetween) between += w.game == dig ? 1 : 100;
		assert(between == 1 && worldAskedBetween(dig) && worldExportVersion("dig") >= 42);
	}
	std::puts("PASS: The Dig's device's own tap at the ramp's clearing and its pictures asked for between in the catalog");
	// (From 0354) The Dig's way out of the first chamber's group: the wreck's
	// hanging wire keeping bit 45 (kWorldValueReaders, kWorldKeptValues), the
	// canyon arrived at with it (kWorldValueArrivals, with bit 37 `also`) and
	// as a player (kWorldPlayerArrivals), its small hole played from picture 0
	// with things held (kWorldPairPictures) and going on into the nexus (room
	// 23, kWorldGoesOn: the shovel's, and its tap once dug), no door of the
	// map there. Version 43 on.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int dig = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "dig")) dig = g;
		const WorldValueArrival *canyon = worldValueArrival(dig, 15);
		assert(canyon && canyon->var == 0x8000 + 45 && canyon->first == 1 && canyon->also == 0x8000 + 37 && canyon->alsoValue == 1);
		bool kept = false, read = false, hole = false;
		for (const WorldKeptValue &k : kWorldKeptValues) kept = kept || (k.game == dig && k.var == 0x8000 + 45 && k.values[0] == 1);
		for (const WorldValueReader &v : kWorldValueReaders) read = read || (v.game == dig && v.room == 19 && v.object == 152 && v.kind == kWorldVerbAct && v.reads == 0x8000 + 45);
		for (const WorldPairPicture &w : kWorldPairPictures) hole = hole || (w.game == dig && w.room == 15 && w.object == 121 && w.picture == 0);
		assert(kept && read && hole && worldPlayerArrival(dig, 15) && !worldPlayerArrival(dig, 16));
		assert(worldGoesOn(dig, 15, 121, 137) && worldGoesOn(dig, 15, 121, 0) && worldGoesOnAny(dig, 15, 121) && !worldGoesOn(dig, 15, 121, 139));
		for (const WorldGoesOn &w : kWorldGoesOn) assert(!worldLinkFrom(w.game, w.room, w.object));
		const WorldMap *map = worldMap(dig);
		bool nexus = false;
		for (int i = 0; map && i < map->roomCount; ++i) nexus = nexus || map->rooms[i].room == 23;
		int also = 0;
		for (const WorldValueArrival &w : kWorldValueArrivals) also += w.also != 0 && w.alsoValue && !worldKeptValue(w.game, w.also); // (from 0380 not one at 0: see below; from 0423 not one kept, which the new engine reads)
		assert(nexus && also == 1 && worldExportVersion("dig") >= 43); // (from 0443 Loom's room 37 by bit 217.5 too, its `also` 217.10 kept, so not counted; from 0453 the nest's, room 44, bit 72 with Maggie taken, until 0463 keeps 72; from 0456 Monkey Island 2's jail's `also` 373 kept, so not counted)
	}
	std::puts("PASS: The Dig's way from the first chamber's group into the nexus in the catalog");
	// (From 0357) The nexus's way up into the canyon (kWorldGoesOn, room 23,
	// 174: no door of its map), the map's (room 77) spires each a way into
	// its place with its way back; Day of the Tentacle's export one past
	// 0332's (Oozo's shreds' answers), The Dig's 44 on.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int dig = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "dig")) dig = g;
		assert(worldGoesOn(dig, 23, 174, 0) && !worldLinkFrom(dig, 23, 174) && worldGoesOnAny(dig, 23, 174));
		const int spires[5][3] = {{523, 56, 394}, {524, 75, 511}, {526, 49, 367}, {527, 31, 252}, {528, 61, 427}};
		for (const auto &sp : spires) {
			const WorldLink *l = worldLinkFrom(dig, 77, sp[0]);
			assert(l && l->target == sp[1] && l->arrival == sp[2] && worldLinkFrom(dig, sp[1], sp[2]) && worldLinkFrom(dig, sp[1], sp[2])->target == 77);
		}
		assert(worldExportVersion("tentacle") >= 48 && worldExportVersion("dig") >= 44);
	}
	std::puts("PASS: The Dig's nexus's way up and its map's spires, and Day of the Tentacle's export with Oozo's shreds' answers, in the catalog");
	// (From 0361) The Dig's MU spire's light bridge (kWorldLightBridges): its
	// place and its way to the map (its light a door to room 77), its
	// controls an inside of its device (kWorldInsides), its setting and its
	// devices' count values kept, its place arrived at as a player with its
	// first arrival seen. Version 45 on.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int dig = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "dig")) dig = g;
		const WorldLightBridge *b = worldLightBridge(dig, 31);
		assert(b && b == worldLightBridge(dig, 35) && b->device == 250 && b->lens == 253 && b->light == 252 && b->sw == 275 && b->lamp == 281 && b->setting == 336 && b->count == 281);
		const WorldInside *in = worldInside(dig, 31, 250);
		assert(in && in->screen == b->screen && worldInsideScreen(dig, b->screen) == in);
		const WorldLink *l = worldLinkFrom(dig, b->room, b->light);
		assert(l && l->target == 77 && !worldLinkFrom(dig, b->room, b->device));
		bool setting = false, count = false, seen = false;
		for (const WorldKeptValue &k : kWorldKeptValues) { setting = setting || (k.game == dig && k.var == b->setting && k.values[0] == 1 && k.values[2] == 3); count = count || (k.game == dig && k.var == b->count); }
		for (const WorldArrivalVar &a : kWorldArrivalVars) seen = seen || (a.game == dig && a.room == b->room && a.var == 0x8000 + 58 && a.value == 1);
		assert(setting && count && seen && worldPlayerArrival(dig, b->room) && worldExportVersion("dig") >= 45);
	}
	std::puts("PASS: The Dig's MU spire's light bridge, its controls and its kept setting in the catalog");
	// (From 0367) The Dig's other spires' light bridges (kWorldLightBridges):
	// each its device's inside its controls (kWorldInsides), its light a way
	// to the map, its setting a value kept (none for the cathedral's, which
	// reads its nest); each controls' lamps for the other four bridges
	// (kWorldBridgeLamps), every bridge on from the start (its preset). The
	// pool creature's bones laid at their tap (kWorldLaidPuzzles), the dead
	// creature's answers of two played from its picture 0 (kWorldPairPictures)
	// and the crystals' revival played on (kWorldPlaysOn). Version 46 on.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int dig = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "dig")) dig = g;
		const int rooms[5] = {31, 49, 56, 61, 75}, lights[5] = {252, 367, 394, 427, 511}, screens[5] = {35, 51, 59, 69, 76};
		for (int k = 0; k < 5; ++k) {
			const WorldLightBridge *b = worldLightBridge(dig, rooms[k]);
			assert(b && b->light == lights[k] && b->screen == screens[k] && worldLightBridge(dig, screens[k]) == b && worldLightBridgeOf(dig, lights[k]) == b);
			const WorldInside *in = worldInside(dig, b->room, b->device);
			assert(in && in->screen == b->screen);
			const WorldLink *l = worldLinkFrom(dig, b->room, b->light);
			assert(l && l->target == 77);
			bool kept = false;
			for (const WorldKeptValue &v : kWorldKeptValues) kept = kept || (v.game == dig && b->setting && v.var == b->setting && v.values[0] == 1 && v.values[2] == 3);
			assert(b->lens ? kept && b->count == 281 && !b->nest : !b->setting && b->nest == 512);
			int lamps = 0;
			for (const WorldBridgeLamp &m : kWorldBridgeLamps) {
				if (m.game != dig || m.screen != b->screen) continue;
				++lamps;
				assert(m.light != b->light && m.lamp != b->lamp && worldLightBridgeOf(dig, m.light));
			}
			assert(lamps == 4);
			int preset = 0;
			for (const WorldPresetClass &p : kWorldPresetClassesOff) preset += p.game == dig && p.object == b->light && p.cls == 32;
			assert(preset == 1);
		}
		int bridges = 0;
		for (const WorldPresetVar &v : kWorldPresetVars) bridges += v.game == dig && v.var == 430 && v.value == 5;
		assert(bridges == 1);
		const WorldLaidPuzzle *p = worldLaidPuzzle(dig, 32, 256);
		assert(p && p == worldLaidPuzzleShown(dig, 32, 257) && p->screen == 36 && p->var == 0x8000 + 129 && p->from == 1 && p->check == 2002 && p->pieces == 13 && p->firstPiece == 6);
		assert(p->spots[0] == 289 && p->spots[7] == 296 && p->spots[8] == 310 && p->spots[12] == 314 && !worldLaidPuzzle(dig, 32, 257));
		assert(worldPairPicture(dig, 32, 257, 0) && worldPlaysOn(dig, 32, 257, 661) && worldPlaysOn(dig, 32, 256, 661) && !worldPlaysOn(dig, 32, 257, 559));
		assert(worldPlaysOnWith(dig, 661) && !worldPlaysOnWith(dig, 559) && !worldGoesOnAny(dig, 32, 257) && worldExportVersion("dig") >= 46);
	}
	std::puts("PASS: The Dig's other spires' light bridges, their controls' lamps, and the pool creature's bones and revival in the catalog");
	// (From 0368) The Dig's beams over the canyon (kWorldLightBridges'
	// `beam`): one for each bridge, all in the canyon (room 15), none twice.
	// The pool creature's canister and full revival: the creature's class 17
	// and the water's class 24 kept (kWorldKeptClasses, kWorldKeptValues),
	// the canister's and the crystals' answers on the creature read the
	// first (kWorldValueReaders). Version 47 on.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int dig = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "dig")) dig = g;
		const int rooms[5] = {31, 49, 56, 61, 75}, beams[5] = {959, 960, 962, 961, 958};
		for (int k = 0; k < 5; ++k) {
			const WorldLightBridge *b = worldLightBridge(dig, rooms[k]);
			assert(b && b->beamRoom == 15 && b->beam == beams[k]);
			for (const WorldLightBridge &o : kWorldLightBridges) assert(&o == b || o.game != dig || o.beam != b->beam);
		}
		int canister = -1, alive = -1;
		for (int k = 0; k < (int)(sizeof(kWorldKeptClasses) / sizeof(kWorldKeptClasses[0])); ++k) {
			const WorldKeptClass &c = kWorldKeptClasses[k];
			if (c.game == dig && c.object == 257 && c.cls == 17) canister = k;
			if (c.game == dig && c.object == 255 && c.cls == 24) alive = k;
		}
		assert(canister == 30 && alive == 31 && worldKeptClass(dig, kWorldClassValue + canister) == &kWorldKeptClasses[canister] && worldKeptClass(dig, kWorldClassValue + alive) == &kWorldKeptClasses[alive]);
		assert(worldKeptValue(dig, kWorldClassValue + canister) && worldKeptValue(dig, kWorldClassValue + alive));
		int reads = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != dig || v.room != 32) continue;
			if (v.object == 257) { assert(v.kind == kWorldVerbUse && (v.with == 559 || v.with == 661) && v.reads == kWorldClassValue + canister && !v.need); ++reads; }
		}
		assert(reads == 2 && worldPlaysOn(dig, 32, 257, 661) && worldLaidPuzzleShown(dig, 32, 257) && worldExportVersion("dig") >= 47);
	}
	std::puts("PASS: The Dig's beams over the canyon, and the pool creature's canister and full revival in the catalog");
	// (From 0371) The Dig's water (room 32, 255): no door (before, one into
	// room 33 at any time), its tap read by the creature alive (the water's
	// class 24, kWorldClassValue + 31: kWorldValueReaders), the ride to room
	// 33 its record's; room 33's way back still a door into the pool's room;
	// the cavern's view (24) and room 33, reached by no other door, a story
	// area of their own. Version 48 on.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int dig = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "dig")) dig = g;
		assert(!worldLinkFrom(dig, 32, 255) && worldLinkFrom(dig, 33, 258) && worldLinkFrom(dig, 33, 258)->target == 32 && worldLinkFrom(dig, 33, 258)->arrival == 255);
		int reads = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != dig || v.room != 32 || v.object != 255) continue;
			assert(v.kind == kWorldVerbAct && !v.with && !v.need && !v.bare && v.reads == kWorldClassValue + 31 && worldKeptClass(dig, v.reads) && worldKeptClass(dig, v.reads)->object == 255);
			++reads;
		}
		assert(worldLinkFrom(dig, 32, 254) && worldLinkFrom(dig, 32, 254)->target == 30);
		const WorldMap *map = worldMap(dig);
		bool area = false;
		for (int i = 0; map && i < map->areaCount; ++i) area = area || (map->areas[i].room == 24 && map->areas[i].name && map->areas[i].name[0]);
		for (int i = 0; map && i < map->linkCount; ++i) assert(map->links[i].target != 33 || map->links[i].room == 24);
		assert(reads == 1 && area && !worldGoesOnAny(dig, 32, 255) && worldExportVersion("dig") >= 48);
	}
	std::puts("PASS: The Dig's water no door, its tap by the creature alive (the ride to room 33) in the catalog");
	// (From 0372) The Dig's tomb (room 88) a place: in from the pyramid's
	// room's 589 onto its door, on through 580 into its inner room (58), which
	// is then no story area of its own; its door (579) no door, its tap read
	// by bit 95 (kWorldValueReaders, kWorldKeptValues), the way back to 589
	// its record's. Version 49 on.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int dig = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "dig")) dig = g;
		const WorldMap *map = worldMap(dig);
		bool tomb = false, inner = false;
		for (int i = 0; map && i < map->roomCount; ++i) tomb = tomb || (map->rooms[i].room == 88 && map->rooms[i].resource == 88 && map->rooms[i].kind == 0);
		for (int i = 0; map && i < map->areaCount; ++i) inner = inner || map->areas[i].room == 58 || map->areas[i].room == 88;
		const WorldLink *in = worldLinkFrom(dig, 89, 589), *on = worldLinkFrom(dig, 88, 580);
		assert(tomb && !inner && in && in->target == 88 && in->arrival == 579 && on && on->target == 58 && !worldLinkFrom(dig, 88, 579));
		for (int i = 0; map && i < map->linkCount; ++i) assert(map->links[i].target != 88 || (map->links[i].room == 89 && map->links[i].object == 589));
		for (int i = 0; map && i < map->linkCount; ++i) assert(map->links[i].target != 58 || (map->links[i].room == 88 && map->links[i].object == 580));
		int reads = 0;
		bool kept = false;
		for (const WorldKeptValue &k : kWorldKeptValues) kept = kept || (k.game == dig && k.var == 0x8000 + 95 && k.values[0] == 1 && !k.values[1]);
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != dig || v.room != 88 || v.object == 585) continue; // (from 0404 the guardian's bones too: below)
			assert(v.object == 579 && v.kind == kWorldVerbAct && !v.with && !v.need && !v.bare && v.reads == 0x8000 + 95);
			++reads;
		}
		assert(reads == 1 && kept && !worldGoesOnAny(dig, 88, 579) && worldExportVersion("dig") >= 49);
	}
	std::puts("PASS: The Dig's tomb a place, in by the pyramid's room and on to its inner room, its door's tap by bit 95 in the catalog");
	// (From 0404) The Dig's tomb's guardian dealt with as its game deals with
	// him: the life crystals (661) used on his bones (585) read by bit 95, the
	// bit the tomb's door reads (kWorldValueReaders), its only other row of
	// the tomb; bit 95 kept; nothing else in the tomb reads it. Version 50 on.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int dig = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "dig")) dig = g;
		int crystals = 0, door = 0, others = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != dig) continue;
			if (v.room == 88 && v.object == 585) { assert(v.kind == kWorldVerbUse && v.with == 661 && !v.need && !v.bare && !v.powered && !v.later && !v.kids && !v.marks && v.reads == 0x8000 + 95); ++crystals; }
			else if (v.room == 88) { assert(v.object == 579); ++door; }
			else others += v.reads == 0x8000 + 95;
		}
		bool kept = false;
		for (const WorldKeptValue &k : kWorldKeptValues) kept = kept || (k.game == dig && k.var == 0x8000 + 95 && k.values[0] == 1);
		assert(crystals == 1 && door == 1 && !others && kept && !worldLinkFrom(dig, 88, 585) && worldExportVersion("dig") >= 50);
	}
	std::puts("PASS: The Dig's tomb's guardian dealt with by the life crystals on his bones, read by bit 95, in the catalog");
	// (From 0405) The Dig's bones' screen (room 36) shown by the pool's loose
	// bones (kWorldInsides) and its drag played by its rules
	// (kWorldLaidPuzzles: worldPiecesTap, worldPiecesTurn): each piece on its
	// start turned as named until moved; one taken up at a tap on it (of them
	// all the one whose feet are nearest), drawn at the tap, its spot freed;
	// kept over an exit or a taken spot, put on a free spot, let go where
	// nothing is; turned a quarter back by a right click; an exit tapped with
	// none held leaves; the count right and the bones' picture by it; kept
	// as values and read back the same, only its own read back. Version 51 on.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int dig = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "dig")) dig = g;
		const WorldLaidPuzzle *p = worldLaidPuzzle(dig, 32, 256);
		assert(p && worldLaidPuzzleScreen(dig, 36) == p && !worldLaidPuzzleScreen(dig, 32) && worldInside(dig, 32, 256) && worldInside(dig, 32, 256)->screen == 36 && worldInsideScreen(dig, 36));
		assert(p->costume == 121 && p->right == 180 && p->turn == -90 && p->count == 441 && p->exits[0] == 288 && p->exits[1] == 286 && p->exits[2] == 287 && p->exits[3] == 834);
		for (int k = 0; k < p->pieces; ++k) {
			assert(p->starts[k] == 297 + k && p->facings[k] % 90 == 0 && p->facings[k] >= 0 && p->facings[k] < 360);
			for (int j = 0; j < p->pieces; ++j) assert(p->spots[j] != p->starts[k] && (j == k || p->spots[j] != p->spots[k]));
			for (int exit : p->exits) assert(exit != p->spots[k] && exit != p->starts[k]);
		}
		assert(p->steps[0] == 4 && p->steps[1] == 6 && p->steps[2] == 9 && p->steps[3] == 11);
		const int pictures[14] = {1, 1, 1, 1, 2, 2, 3, 3, 3, 4, 4, 5, 5, 5};
		for (int right = 0; right <= 13; ++right) assert(worldPiecesPicture(*p, right) == pictures[right]);
		WorldPieces s = WorldPieces();
		for (int k = 0; k < p->pieces; ++k) { s.spotX[k] = 20 + 20 * k; s.spotY[k] = 150; s.startX[k] = 20 + 20 * k; s.startY[k] = 40; }
		int kept[16] = {};
		worldPiecesSet(*p, s, kept);
		for (int k = 0; k < p->pieces; ++k) assert(s.x[k] == s.startX[k] && s.y[k] == s.startY[k] && s.facing[k] == p->facings[k]);
		assert(s.held == -1 && !s.taken && worldPiecesRight(*p, s) == 0 && !worldPiecesTurn(*p, s));
		// (A tap reporting piece 1 nearer piece 2's feet takes piece 2.)
		assert(worldPiecesTap(*p, s, 58, 41, 0, 1) == 1 && s.held == 2 && s.x[2] == 58 && s.y[2] == 41);
		const int f = s.facing[2];
		assert(worldPiecesTurn(*p, s) && s.facing[2] == (f + 270) % 360 && worldPiecesTurn(*p, s) && worldPiecesTurn(*p, s) && worldPiecesTurn(*p, s) && s.facing[2] == f);
		for (int t = 0; t < 4 && s.facing[2] != 180; ++t) worldPiecesTurn(*p, s);
		assert(s.facing[2] == 180 && worldPiecesTap(*p, s, 5, 5, 288, -1) == 0 && s.held == 2);
		assert(worldPiecesTap(*p, s, 60, 155, p->spots[2], -1) == 2 && s.held == -1 && s.x[2] == 60 && s.y[2] == 150 && s.taken == 4 && worldPiecesRight(*p, s) == 1);
		assert(worldPiecesTap(*p, s, 20, 40, 0, 0) == 1 && s.held == 0 && worldPiecesTap(*p, s, 60, 150, p->spots[2], -1) == 0 && s.held == 0);
		assert(worldPiecesTap(*p, s, 200, 100, 0, -1) == 3 && s.held == -1 && s.x[0] == 200 && s.y[0] == 100 && s.taken == 4);
		assert(worldPiecesTap(*p, s, 60, 150, 0, 2) == 1 && s.held == 2 && !s.taken && worldPiecesTap(*p, s, 60, 150, p->spots[2], -1) == 2 && s.taken == 4);
		assert(worldPiecesTap(*p, s, 300, 100, 0, -1) == 0 && s.held == -1 && worldPiecesTap(*p, s, 300, 100, 287, -1) == 4);
		worldPiecesTap(*p, s, 41, 40, 0, 1);
		worldPiecesKept(*p, s, kept);
		assert(kept[0] && kept[1] && !kept[3] && kept[13] == 4 && kept[14] == 2);
		WorldPieces back = s;
		for (int k = 0; k < p->pieces; ++k) back.x[k] = back.y[k] = back.facing[k] = -1;
		worldPiecesSet(*p, back, kept);
		for (int k = 0; k < p->pieces; ++k) assert(back.x[k] == s.x[k] && back.y[k] == s.y[k] && back.facing[k] == s.facing[k]);
		assert(back.taken == s.taken && back.held == 1);
		for (int k = 0; k < p->pieces; ++k) {
			s.x[k] = s.spotX[k]; s.y[k] = s.spotY[k]; s.facing[k] = p->right;
		}
		assert(worldPiecesRight(*p, s) == p->pieces);
		s.x[0] = s.y[0] = 2000; s.facing[0] = 270;
		worldPiecesKept(*p, s, kept);
		assert(kept[0] == 1 + 1023 + 1024 * (1023 + 1024 * 3) && kept[0] <= 0x400000);
		for (int k = 0; k < 15; ++k) assert(worldPieceKept(*p, k) == kWorldPieceValue + k && worldPiecesValue(dig, worldPieceKept(*p, k)) && !worldKeptValue(dig, worldPieceKept(*p, k)));
		assert(!worldPiecesValue(dig, kWorldPieceValue + 15) && !worldPiecesValue(dig, kWorldPieceValue - 1) && (dig == 0 || !worldPiecesValue(0, kWorldPieceValue)));
		assert(worldExportVersion("dig") >= 51);
	}
	std::puts("PASS: The Dig's bones' screen and its drag's rules (taken up, turned, put on a spot, let go, left) in the catalog");
	// (From 0416) The Dig's nexus door's lock (kWorldDialLocks): room 23's
	// panel (178) shows its screen (room 96, kWorldInsides), four dials
	// (costumes 282 to 285, actors 6 to 9) by values 449 to 452, buttons 706
	// to 709, its code 337 to 340, 15 values, the power bit 39, the door 175
	// opened by bit 47 (kept); its engravings (room 50) by the rod 182
	// examined (the Examine, 653), costume 319's glyphs where 2001 puts them,
	// 155 for 2, 7 and 12, else 175; the other codes' first values. The
	// rules: the poses, the scales, the draws refused (all 1, a known code),
	// a tap turning its dial (15 round to 1), then checking them (right with
	// the power on: the door opened; with it off: lit; a code not drawn
	// never right); the kept values,
	// only its own 8 taken as these. Version 52 on. (From 0591 its row of
	// kWorldDialScreens, its code's of kWorldDialCodes, its engravings'
	// kWorldDialEngravings: the same in effect, its keys the same.)
	{
		using namespace WorldCatalog;
		int dig = -1;
		for (int g = 0; g < (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0])); ++g) if (sameId(kWorldGames[g].gameid, "dig")) dig = g;
		assert(dig >= 0 && sizeof(kWorldDialScreens) / sizeof(kWorldDialScreens[0]) >= 1 && &kWorldDialScreens[0] == worldDialLock(dig, 23, 178)); // (from 0591 its row 0 of several)
		const WorldDialScreen *l = worldDialLock(dig, 23, 178);
		const WorldDialCode *lc = l ? worldDialCode(dig, l->codes[0]) : nullptr;
		const WorldDialEngraving *le = worldDialEngraving(dig);
		assert(l && lc && le && l == worldDialScreen(dig, 96) && le == worldDialEngraving(dig, 50) && !worldDialScreen(dig, 50) && !worldDialScreen(dig, 23) && !worldDialLock(dig, 23, 175) && !worldDialLock(dig - 1, 23, 178));
		assert(lc == &kWorldDialCodes[0] && lc == worldDialRod(dig, 182) && l->codes[0] == 337 && !l->codes[1] && l->check == 280 && lc->drawer == 278 && lc->rodRoom == 23);
		for (int c = 0; c < kWorldDialCodesMost; ++c) assert(!l->effects[c].set && !l->effects[c].also && !l->effects[c].touch && !l->effects[c].topic); // (its own: the panel and the door)
		const WorldInside *in = worldInside(dig, 23, 178);
		assert(in && in->screen == 96 && worldInsideScreen(dig, 96) == in && !worldInsideScreen(dig, 50));
		for (int k = 0; k < 4; ++k) assert(l->buttons[k] == 706 + k && l->costumes[k] == 282 + k && l->dials[k] == 449 + k && lc->code[k] == 337 + k);
		assert(l->firstDial == 6 && l->values == 15 && l->power == 0x8000 + 39 && l->door == 175 && l->opened == 0x8000 + 47 && lc->rod == 182 && le->examine == 653 && le->costume == 319);
		const int gx[4] = {162, 205, 249, 293}, gy[4] = {93, 67, 41, 15}, others[4] = {349, 344, 360, 364};
		for (int k = 0; k < 4; ++k) assert(le->glyphX[k] == gx[k] && le->glyphY[k] == gy[k] && worldDialCode(dig, others[k]) && worldDialCode(dig, others[k]) != lc); // (from 0591 the others, kWorldDialCodes' other rows)
		bool opened = false;
		for (const WorldKeptValue &k : kWorldKeptValues) opened = opened || (k.game == dig && k.var == l->opened && k.values[0] == 1);
		assert(opened);
		assert(worldDialPose(1) == 6 && worldDialPose(15) == 34 && worldGlyphPose(1) == 6 && worldGlyphPose(15) == 20);
		for (int v = 1; v <= 15; ++v) assert(worldGlyphScale(*le, v) == (v == 2 || v == 7 || v == 12 ? 155 : 175));
		int known[5][4];
		for (int c = 0; c < 5; ++c) for (int k = 0; k < 4; ++k) known[c][k] = c == 2 ? 4 + k : -1;
		const int ones[4] = {1, 1, 1, 1}, twin[4] = {4, 5, 6, 7}, near[4] = {4, 5, 6, 8}, notDrawn[4] = {-1, -1, -1, -1};
		assert(worldDialRefused(ones, known) && worldDialRefused(twin, known) && !worldDialRefused(near, known));
		int dials[4] = {3, 15, 1, 6};
		const int code[4] = {3, 15, 1, 7};
		assert(worldDialPress(*l, dials, notDrawn, 0, true) == 0 && dials[0] == 4);
		dials[0] = 3;
		assert(worldDialPress(*l, dials, code, 3, false) == 1 && dials[3] == 7 && dials[0] == 3);
		assert(worldDialPress(*l, dials, code, 1, true) == 0 && dials[1] == 1);
		dials[1] = 14;
		assert(worldDialPress(*l, dials, code, 1, true) == 2 && dials[0] == 3 && dials[1] == 15 && dials[2] == 1 && dials[3] == 7);
		assert(worldDialPress(*l, dials, code, 2, false) == 0 && dials[2] == 2);
		for (int k = 0; k < 8; ++k) assert(worldDialKept(*l, k) == kWorldDialValue + k && worldDialValue(dig, worldDialKept(*l, k)) && !worldKeptValue(dig, worldDialKept(*l, k)));
		for (int k = 0; k < 4; ++k) assert(worldDialCodeKept(*lc, k) == kWorldDialValue + 4 + k); // (from 0591: the code's keys as 0416 kept them)
		assert(!worldDialValue(dig, kWorldDialValue + 8) && !worldDialValue(dig, kWorldDialValue - 1) && !worldDialValue(dig - 1, kWorldDialValue) && !worldPiecesValue(dig, kWorldDialValue));
		assert(worldExportVersion("dig") >= 52);
	}
	std::puts("PASS: The Dig's nexus door's lock (its dials' screen, its code's engravings, its taps' rules) in the catalog");
	// (From 0591) The Dig's map spire's control (kWorldDialScreens' row 1):
	// room 48's 364 shows its screen (room 40, kWorldInsides), four dials
	// (costumes 278 to 281, actors 6 on) by 461 to 464, buttons 325 to 328,
	// checked by 277 against five codes in turn (kWorldDialCodes: 337, 344,
	// 349, 360, 364, each its rod and the global that draws it, 364's by
	// none there), their effects: 337 and 349 bit 80; 344 bit 55 while
	// matched and 80; 360 bit 78, 80 and topic 365 (kWorldTopics, by 78); 364
	// the eye part (room 22, 171) touchable, no 80. 364's look, which reads
	// 80, has no row: the new engine gives The Dig no look (its tap and Use
	// only, kWorldVerbs), so the export never plays one; 55, 78 and 80 kept. The keys: row 1's dials at
	// 0x7B10, the four new codes' at 0x7B80 on, none shared, 0416's kept; at
	// most 8 rows. The rules: a tap's turn (15 round to 1), the matches in
	// turn, the effects (a while's let go). Version 66 on.
	{
		using namespace WorldCatalog;
		const int dig = 8;
		assert(sameId(kWorldGames[dig].gameid, "dig") && worldExportVersion("dig") >= 66);
		// (The codes' values: after every screen row's 16, up to the probes'
		// 0x7C00, none in 0416's dial values but the first code's, which are
		// 0416's own keys; the base derived, not a number.)
		static_assert(kWorldDialCodeValue == kWorldDialValue + 16 * kWorldDialRows, "the dial codes' base not after the screens' rows");
		static_assert(kWorldDialCodeValue + 4 * (int)(sizeof(kWorldDialCodes) / sizeof(kWorldDialCodes[0])) <= kWorldProbeValue, "the dial codes' values past 0x7C00, the probes'");
		for (unsigned n = 0; n < sizeof(kWorldDialCodes) / sizeof(kWorldDialCodes[0]); ++n) {
			const WorldDialCode &c = kWorldDialCodes[n];
			assert(n == 0 ? c.kept == kWorldDialValue + 4 : c.kept >= kWorldDialCodeValue && c.kept + 4 <= kWorldProbeValue);
			for (unsigned m = 0; m < n; ++m) assert(c.kept + 4 <= kWorldDialCodes[m].kept || kWorldDialCodes[m].kept + 4 <= c.kept);
		}
		const WorldDialScreen *s = worldDialLock(dig, 48, 364);
		assert(s && s == worldDialScreen(dig, 40) && s == &kWorldDialScreens[1] && !worldDialScreen(dig, 48) && s->check == 277 && !s->door && !s->power && !s->opened);
		const WorldInside *in = worldInside(dig, 48, 364);
		assert(in && in->screen == 40 && worldInsideScreen(dig, 40) == in);
		for (int k = 0; k < 4; ++k) assert(s->buttons[k] == 325 + k && s->costumes[k] == 278 + k && s->dials[k] == 461 + k);
		assert(s->firstDial == 6 && s->values == 15);
		const int codes[5] = {337, 344, 349, 360, 364}, rods[5] = {182, 447, 213, 264, 891}, rodRooms[5] = {23, 65, 24, 34, 46}, drawers[5] = {278, 281, 284, 287, 0};
		for (int c = 0; c < 5; ++c) {
			const WorldDialCode *dc = worldDialCode(dig, codes[c]);
			assert(s->codes[c] == codes[c] && dc && dc == worldDialRod(dig, rods[c]) && dc->rodRoom == rodRooms[c] && dc->drawer == drawers[c]);
			for (int k = 0; k < 4; ++k) assert(dc->code[k] == codes[c] + k);
		}
		// (The effects, by code.)
		const WorldDialEffect *e = s->effects;
		assert(!e[0].set && e[0].also == 0x8000 + 80 && !e[0].touch && !e[0].topic);
		assert(e[1].set == 0x8000 + 55 && e[1].value == 1 && e[1].held && e[1].also == 0x8000 + 80 && !e[1].touch && !e[1].topic);
		assert(!e[2].set && e[2].also == 0x8000 + 80 && !e[2].touch && !e[2].topic);
		assert(e[3].set == 0x8000 + 78 && e[3].value == 1 && !e[3].held && e[3].also == 0x8000 + 80 && e[3].topic == 365 && !e[3].touch);
		assert(!e[4].set && !e[4].also && e[4].touch == 171 && e[4].touchRoom == 22 && !e[4].topic);
		for (int c = 0; c < 5; ++c) {
			if (e[c].set) assert(worldKeptValue(dig, e[c].set) && worldKeptValueAs(dig, e[c].set, e[c].value) == 1);
			if (e[c].also) assert(worldKeptValue(dig, e[c].also));
			if (e[c].topic) {
				int found = 0;
				for (const WorldTopic &w : kWorldTopics) if (w.game == dig && w.topic == e[c].topic) { assert(w.script == 100 && w.when[0] == e[c].set && w.at[0] == e[c].value); ++found; }
				assert(found == 1);
			}
		}
		bool look = false;
		for (const WorldValueReader &v : kWorldValueReaders) look = look || (v.game == dig && v.kind == kWorldVerbLook);
		for (const WorldVerb &v : kWorldVerbs) look = look || (v.game == dig && v.kind == kWorldVerbLook);
		assert(!look && worldKeptValue(dig, 0x8000 + 55) && worldKeptValue(dig, 0x8000 + 78) && worldKeptValue(dig, 0x8000 + 80));
		// (Its talks read 78: topic 365 offered by it.)
		int reading = 0;
		for (const WorldTalk &t : kWorldTalks) if (t.game == dig) for (int k = 0; k < kWorldTalkAlso; ++k) reading += t.also[k] == 0x8000 + 78;
		assert(reading >= 2); // (Brink's in the nest and the crystal cave)
		// (The keys: each screen's row its own 16, at most 8 rows; each code's
		// four its own, the first 0416's, the others from 0x7B80; none shared.)
		assert(kWorldDialScreenCount >= 2 && kWorldDialScreenCount <= kWorldDialRows && kWorldDialCodeValue == 0x7B80);
		for (int k = 0; k < 4; ++k) assert(worldDialKept(*s, k) == kWorldDialValue + 16 + k && worldDialValue(dig, kWorldDialValue + 16 + k) && !worldKeptValue(dig, kWorldDialValue + 16 + k));
		std::vector<int> keys;
		for (int r = 0; r < kWorldDialScreenCount; ++r) for (int k = 0; k < 4; ++k) keys.push_back(worldDialKept(kWorldDialScreens[r], k));
		for (const WorldDialCode &dc : kWorldDialCodes) {
			assert(dc.kept == kWorldDialValue + 4 || (dc.kept >= kWorldDialCodeValue && dc.kept + 4 <= kWorldProbeValue && (dc.kept - kWorldDialCodeValue) % 4 == 0));
			for (int k = 0; k < 4; ++k) { keys.push_back(worldDialCodeKept(dc, k)); assert(worldDialValue(dc.game, worldDialCodeKept(dc, k))); }
		}
		for (size_t i = 0; i < keys.size(); ++i) for (size_t j = i + 1; j < keys.size(); ++j) assert(keys[i] != keys[j]);
		for (size_t i = 0; i < keys.size(); ++i) assert(keys[i] >= kWorldDialValue && keys[i] < kWorldProbeValue && !worldPiecesValue(dig, keys[i]) && !worldProbeValue(dig, keys[i]));
		assert(worldDialCodeKept(*worldDialCode(dig, 344), 0) == kWorldDialCodeValue + 4 && worldDialCodeKept(*worldDialCode(dig, 364), 3) == kWorldDialCodeValue + 19);
		// (The rules: the turn, the matches in turn, the effects.)
		int dials[4] = {15, 3, 4, 5};
		int known[kWorldDialCodesMost][4];
		for (int c = 0; c < kWorldDialCodesMost; ++c) for (int k = 0; k < 4; ++k) known[c][k] = c == 0 ? (k ? 2 + k : 1) : c + 5 + k;
		assert(worldDialTurn(*s, 15) == 1 && worldDialTurn(*s, 1) == 2 && worldDialTurn(*s, 14) == 15);
		assert(worldDialPress(*s, dials, known[0], 0, false) == 1 && dials[0] == 1); // (337's {1, 3, 4, 5}, from 15 round to 1)
		assert(worldDialMatches(*s, dials, known) == 1);
		const int at344[4] = {known[1][0], known[1][1], known[1][2], known[1][3]};
		assert(worldDialMatches(*s, at344, known) == 2);
		const int nearly[4] = {known[3][0], known[3][1], known[3][2] - 1, known[3][3]};
		assert(worldDialMatches(*s, nearly, known) == 0);
		int unknown[kWorldDialCodesMost][4];
		for (int c = 0; c < kWorldDialCodesMost; ++c) for (int k = 0; k < 4; ++k) unknown[c][k] = -1;
		const int minus[4] = {-1, -1, -1, -1};
		assert(!worldDialMatches(*s, minus, unknown));
		int v55 = 1, v78 = 0, v80 = 0, touched = 0;
		auto put = [&](int var, int value) { if (var == 0x8000 + 55) v55 = value; else if (var == 0x8000 + 78) v78 = value; else if (var == 0x8000 + 80) v80 = value; else assert(false); };
		auto touch = [&](int room, int id) { assert(room == 22 && id == 171); ++touched; };
		worldDialEffects(*s, 0, put, touch);
		assert(v55 == 0 && !v78 && !v80 && !touched); // (344's while let go at any other check)
		worldDialEffects(*s, 2, put, touch);
		assert(v55 == 1 && !v78 && v80 == 1 && !touched);
		worldDialEffects(*s, 1, put, touch);
		assert(v55 == 0 && !v78 && v80 == 1);
		v80 = 0;
		worldDialEffects(*s, 8, put, touch);
		assert(v78 == 1 && v80 == 1 && v55 == 0 && !touched);
		v80 = 0; v78 = 0;
		worldDialEffects(*s, 16, put, touch);
		assert(touched == 1 && !v80 && !v78 && v55 == 0); // (364's: no 80)
		// (The nexus door's row gives none of these.)
		v55 = 1;
		worldDialEffects(kWorldDialScreens[0], 1, put, touch);
		assert(v55 == 1 && touched == 1);
		// (Every code's engravings by its rod; one game's engravings.)
		assert(worldDialEngraving(dig, 50) && !worldDialEngraving(dig, 40) && !worldDialEngraving(dig - 1));
	}
	std::puts("PASS: from 0591 The Dig's map spire's control (room 40's dials, five codes and their effects, every rod's engravings, the keys) in the catalog");

	// From 0593 The Dig's nexus screens 98 and 99 (by 184 and 181), doors'
	// screens with no power: 349 and 360 checked by 286 and 289, their doors
	// 183 and 177 locked at picture 0 (kWorldDoorLocks, no key), read as a
	// thing's picture (kWorldPictureValues); 99's first effect 195 at 2 and 199
	// at 1 (pictures); their keys rows 2 and 3, apart from every other's.
	{
		using namespace WorldCatalog;
		int dig = -1;
		for (int i = 0; i < (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0])); ++i) if (sameId(kWorldGames[i].gameid, "dig")) dig = i;
		assert(dig >= 0 && worldExportVersion("dig") >= 67);
		const int screens[2] = {98, 99}, panels[2] = {184, 181}, doors[2] = {183, 177}, buttons[2] = {738, 754}, costumes[2] = {290, 294}, dials[2] = {453, 445}, codes[2] = {349, 360}, checks[2] = {286, 289};
		std::vector<int> keys;
		for (int n = 0; n < 2; ++n) {
			const WorldDialScreen *s = worldDialScreen(dig, screens[n]);
			assert(s && s == worldDialLock(dig, 23, panels[n]) && s == worldDialDoor(dig, 23, doors[n]) && s->room == 23 && s->door == doors[n] && !s->power && !s->opened && s->check == checks[n]);
			assert(s->codes[0] == codes[n] && !s->codes[1] && worldDialCode(dig, codes[n]) && s->firstDial == 6 && s->values == 15);
			for (int k = 0; k < 4; ++k) assert(s->buttons[k] == buttons[n] + k && s->costumes[k] == costumes[n] + k && s->dials[k] == dials[n] + k);
			const WorldInside *in = worldInside(dig, 23, panels[n]);
			assert(in && in->screen == screens[n] && worldInsideScreen(dig, screens[n]) == in);
			const WorldDoorLock *l = worldDoorLock(dig, 23, doors[n]);
			assert(l && l->var == kWorldThingPicture + doors[n] && !l->key && l->locked == 0 && !worldDoorLockAfter(dig, 23, doors[n], l));
			const WorldPictureValue *pv = worldPictureValue(dig, kWorldThingPicture + doors[n]);
			assert(pv && pv->room == 23 && pv->object == doors[n]);
			// (No power: right is opened.)
			int d[4] = {3, 4, 5, 5}, c[4] = {3, 4, 5, 6};
			assert(worldDialPress(*s, d, c, 3, true) == 2 && d[3] == 6);
			for (int k = 0; k < 4; ++k) { assert(worldDialValue(dig, worldDialKept(*s, k))); keys.push_back(worldDialKept(*s, k)); }
		}
		const WorldDialEffect *e = worldDialScreen(dig, 98)->effects, *f = worldDialScreen(dig, 99)->effects;
		assert(!e[0].set && !e[0].also && !e[0].touch && !e[0].topic && !e[0].held);
		assert(f[0].set == kWorldThingPicture + 195 && f[0].value == 2 && !f[0].held && f[0].also == kWorldThingPicture + 199 && !f[0].touch && !f[0].topic);
		int put195 = -1, put199 = -1;
		worldDialEffects(*worldDialScreen(dig, 99), 1, [&](int var, int value) { if (var == kWorldThingPicture + 195) put195 = value; if (var == kWorldThingPicture + 199) put199 = value; }, [](int, int) { assert(false); });
		assert(put195 == 2 && put199 == 1);
		put195 = put199 = -1;
		worldDialEffects(*worldDialScreen(dig, 99), 0, [&](int var, int value) { if (var == kWorldThingPicture + 195) put195 = value; if (var == kWorldThingPicture + 199) put199 = value; }, [](int, int) { assert(false); });
		assert(put195 == -1 && put199 == -1);
		// (Their keys apart from every other screen's and code's.)
		for (const WorldDialScreen &o : kWorldDialScreens) if (o.game == dig && o.screen != 98 && o.screen != 99) for (int k = 0; k < 4; ++k) keys.push_back(worldDialKept(o, k));
		for (const WorldDialCode &o : kWorldDialCodes) if (o.game == dig) for (int k = 0; k < 4; ++k) keys.push_back(worldDialCodeKept(o, k));
		for (size_t i = 0; i < keys.size(); ++i) for (size_t j = i + 1; j < keys.size(); ++j) assert(keys[i] != keys[j]);
		assert(worldDialKept(*worldDialScreen(dig, 98), 0) == kWorldDialValue + 32 && worldDialKept(*worldDialScreen(dig, 99), 0) == kWorldDialValue + 48);
		// (0416's door 175 still powered, 611 still no screen's.)
		assert(worldDialLock(dig, 23, 178)->power == 0x8000 + 39 && !worldDialDoor(dig, 91, 611) && worldDialDoor(dig, 23, 175) == worldDialLock(dig, 23, 178));
	}
	std::puts("PASS: from 0593 The Dig's nexus screens 98 and 99 (doors 183 and 177 locked till their codes, no power) in the catalog");
	// (From 0417) The Dig's power room (kWorldProbes): a place of its door
	// map, up the nexus's ramp (23, 185) and back by 229; its control panel
	// (232) shows its program's screen (room 107, kWorldInsides), its buttons
	// 800, 799, 797, 798 and 802 (right, left, up, down, act; their larger
	// doubles too), 801 back, 803 clear, its program array 401 and length
	// 402, 67 long; the triangular button (233) runs it while the loose plate
	// (236) is touchable; the lens (238) and its slot (237) where findObject
	// finds them (their right and bottom edges too), the probe from (251,
	// 1115) 15 a step within 16 to 511 and 900 to 1154, 400 above it, put at
	// (175, 1135) by the lens; bits 171, 195, 39 and 218 kept, the nexus's 191
	// and 187 lit. The rules: the buttons (an act on an act refused, the
	// 68th refused, back, clear), the runs (to the lens, then the slot; a
	// bound held; the stale end of the program read on; nothing found
	// elsewhere), the kept values, only its own taken as these. The alcove's
	// plates (room 90): a completion of its four images by local script
	// 2000. Version 53 on.
	{
		using namespace WorldCatalog;
		int dig = -1;
		for (int g = 0; g < (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0])); ++g) if (sameId(kWorldGames[g].gameid, "dig")) dig = g;
		assert(dig >= 0 && sizeof(kWorldProbes) / sizeof(kWorldProbes[0]) == 1);
		const WorldProbe *p = worldProbe(dig, 27);
		assert(p && p == worldProbeScreen(dig, 107) && !worldProbe(dig, 23) && !worldProbeScreen(dig, 27) && !worldProbe(dig - 1, 27));
		const WorldInside *in = worldInside(dig, 27, 232);
		assert(in && in->screen == 107 && worldInsideScreen(dig, 107) == in);
		const WorldLink *up = worldLinkFrom(dig, 23, 185), *down = worldLinkFrom(dig, 27, 229);
		assert(up && up->target == 27 && up->arrival == 229 && down && down->target == 23 && down->arrival == 185);
		assert(p->panel == 232 && p->run == 233 && p->cover == 236 && p->program == 401 && p->count == 402 && p->most == 67 && p->lens == 238 && p->slot == 237);
		assert(worldProbeButton(*p, 800) == 1 && worldProbeButton(*p, 799) == 2 && worldProbeButton(*p, 797) == 3 && worldProbeButton(*p, 798) == 4 && worldProbeButton(*p, 802) == 6);
		assert(worldProbeButton(*p, 801) == -1 && worldProbeButton(*p, 803) == -2 && worldProbeButton(*p, 865) == -2 && worldProbeButton(*p, 869) == 2 && worldProbeButton(*p, 874) == 3 &&
			worldProbeButton(*p, 873) == 6 && worldProbeButton(*p, 872) == 0 && worldProbeButton(*p, 804) == 0 && worldProbeButton(*p, 233) == 0);
		assert(p->startX == 251 && p->startY == 1115 && p->step == 15 && p->left == 16 && p->right == 511 && p->top == 900 && p->bottom == 1154 && p->rise == 400 && p->lensX == 175 && p->lensY == 1135);
		assert(p->carrying == 0x8000 + 171 && p->seen == 0x8000 + 195 && p->power == 0x8000 + 39 && p->near == 0x8000 + 218 && p->litRoom == 23 && p->lit[0] == 191 && p->lit[1] == 187);
		assert(worldDialLock(dig, 23, 178) && worldDialLock(dig, 23, 178)->power == p->power);
		for (int var : {p->carrying, p->seen, p->power, p->near}) {
			bool kept = false;
			for (const WorldKeptValue &k : kWorldKeptValues) kept = kept || (k.game == dig && k.var == var && k.values[0] == 1);
			assert(kept);
		}
		// (On the rectangles' edges, as its findObject finds them.)
		assert(worldProbeOn(p->slotRect, 160, 640) && worldProbeOn(p->slotRect, 192, 664) && !worldProbeOn(p->slotRect, 193, 650) && !worldProbeOn(p->slotRect, 170, 665));
		assert(worldProbeOn(p->lensRect, 168, 736) && worldProbeOn(p->lensRect, 192, 752) && !worldProbeOn(p->lensRect, 167, 740));
		int program[128] = {0}, count = 0;
		assert(worldProbePress(*p, program, count, 6) && count == 1 && program[1] == 6 && !worldProbePress(*p, program, count, 6) && count == 1);
		assert(worldProbePress(*p, program, count, 2) && worldProbePress(*p, program, count, 6) && count == 3 && program[3] == 6);
		assert(worldProbePress(*p, program, count, -1) && count == 2 && program[3] == 6 && worldProbePress(*p, program, count, 6) && count == 3);
		while (count < 67) assert(worldProbePress(*p, program, count, 1 + count % 4));
		assert(!worldProbePress(*p, program, count, 1) && count == 67 && !worldProbePress(*p, program, count, 0));
		assert(worldProbePress(*p, program, count, -2) && count == 0 && program[1] == 0 && program[67] == 0 && worldProbePress(*p, program, count, -1) && count == 0);
		auto load = [&](std::initializer_list<int> moves) { for (int k = 0; k <= 67; ++k) program[k] = 0; count = 0; for (int m : moves) program[++count] = m; };
		bool carrying = false, seen = false;
		int x, y;
		load({2, 2, 2, 2, 2, 4, 4, 6, 3, 3, 3, 3, 3, 6});
		assert(worldProbeRun(*p, program, count, carrying, seen, true, x, y) && !carrying && seen && x == 175 && y == 1060);
		carrying = seen = false;
		assert(!worldProbeRun(*p, program, count, carrying, seen, false, x, y) && carrying && seen);
		carrying = seen = false;
		load({2, 2, 2, 2, 2, 4, 4, 6});
		assert(!worldProbeRun(*p, program, count, carrying, seen, true, x, y) && carrying && seen && x == 175 && y == 1135);
		load({2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 6});
		assert(worldProbeRun(*p, program, count, carrying, seen, true, x, y) && !carrying && seen && x == 176 && y == 1040);
		// (Held at a bound: 20 right to 511, 22 left to 181, on the lens; not
		// held, 221.)
		carrying = seen = false;
		load({1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 4, 4, 6});
		assert(!worldProbeRun(*p, program, count, carrying, seen, true, x, y) && carrying && seen);
		// (Seen before, the lens gone: not found again.)
		carrying = false; seen = true;
		load({2, 2, 2, 2, 2, 4, 4, 6});
		assert(!worldProbeRun(*p, program, count, carrying, seen, true, x, y) && !carrying && x == 176 && y == 1145);
		// (The program's stale end read on: its last run's moves as many as
		// its entries past its length.)
		load({3, 3, 3, 3});
		count = 2;
		carrying = seen = false;
		assert(!worldProbeRun(*p, program, count, carrying, seen, true, x, y) && x == 251 && y == 1055);
		// (Nothing found elsewhere: an act on the other lenses.)
		load({1, 4, 6, 6});
		assert(!worldProbeRun(*p, program, count, carrying, seen, true, x, y) && !carrying && !seen && x == 266 && y == 1130);
		for (int k = 0; k <= 67; ++k) assert(worldProbeValue(dig, kWorldProbeValue + k) && !worldKeptValue(dig, kWorldProbeValue + k) && !worldDialValue(dig, kWorldProbeValue + k));
		assert(!worldProbeValue(dig, kWorldProbeValue + 68) && !worldProbeValue(dig, kWorldProbeValue - 1) && !worldProbeValue(dig - 1, kWorldProbeValue) && !worldProbeValue(dig, kWorldDialValue));
		const WorldCompletion *plates = worldCompletion(dig, 90, -1);
		assert(plates && plates->script == 2000 && !plates->takes && worldCompletion(dig, 90, 2000) == plates && worldCompletion(dig, 14, -1) != plates);
		for (int k = 0; k < 4; ++k) assert(plates->things[k] == 601 + k);
		assert(worldExportVersion("dig") >= 53);
	}
	std::puts("PASS: The Dig's power room (its program's screen, its buttons' and its runs' rules, the power) and the alcove's plates in the catalog");
	// (From 0418) The Dig's map plates gathered (kWorldGatherings): the four
	// plates where they lie, their images in the alcove (room 90); gathered
	// only with each carried or shown; bits 189 and 20 kept, the alcove's
	// holders answered by 189; the tremor by the entries of 39, 61, 80, 83
	// and 94 (not 79, no place, nor 64), its bit 207 and Brink's class 25
	// (actor 5, kWorldKeptClasses) kept, the crevice (room 64) arrived at by
	// it; the rescue: the jaw bone (164, carried late) on Brink (445), the
	// things of rooms 94 and 60 it changes, and 262's bits 206 cleared and
	// 118 set; Brink no door of the map (room 64's one way, 444, left).
	// Version 54 on.
	{
		using namespace WorldCatalog;
		int dig = -1;
		for (int g = 0; g < (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0])); ++g) if (sameId(kWorldGames[g].gameid, "dig")) dig = g;
		assert(dig >= 0 && sizeof(kWorldGatherings) / sizeof(kWorldGatherings[0]) == 1 && !worldGathering(dig - 1));
		const WorldGathering *g = worldGathering(dig);
		assert(g && g->shownRoom == 90 && g->refused == 0x8000 + 189 && g->tremor == 0x8000 + 20 && g->heard == 0x8000 + 207 && g->crevice == 64 && g->trappedOne == 445 && g->lever == 164 && g->leverRoom == 20);
		const int plates[4] = {212, 452, 52, 192}, rooms[4] = {24, 65, 3, 23};
		for (int k = 0; k < 4; ++k) assert(g->things[k] == plates[k] && g->rooms[k] == rooms[k] && g->shown[k] == 601 + k);
		// (Gathered: each carried or shown, in any mix; three of them not.)
		assert(worldGathered(*g, 15, 0) && worldGathered(*g, 0, 15) && worldGathered(*g, 5, 10) && worldGathered(*g, 7, 8) && worldGathered(*g, 7, 12));
		for (int k = 0; k < 4; ++k) assert(!worldGathered(*g, 15 & ~(1 << k), 0) && !worldGathered(*g, 0, 15 & ~(1 << k)) && !worldGathered(*g, 15 & ~(1 << k), 15 & ~(1 << k)));
		for (int room : {39, 61, 80, 83, 94}) assert(worldTremorRoom(*g, room));
		for (int room : {79, 64, 90, 23, 0}) assert(!worldTremorRoom(*g, room));
		// (Brink's class kept: actor 5's class 25.)
		const WorldKeptClass *brink = worldKeptClass(dig, g->trapped);
		assert(brink && brink->object == 5 && brink->cls == 25);
		for (int var : {g->refused, g->tremor, g->heard, g->trapped, g->done[0], g->done[1]}) assert(worldKeptValue(dig, var));
		assert(g->done[0] == 0x8000 + 206 && g->doneValue[0] == 0 && g->done[1] == 0x8000 + 118 && g->doneValue[1] == 1);
		// (The holders answered by bit 189, each with its plate.)
		const int holders[4] = {593, 594, 595, 597};
		for (int k = 0; k < 4; ++k) {
			bool found = false;
			for (const WorldValueReader &v : kWorldValueReaders) found = found || (v.game == dig && v.room == 90 && v.object == holders[k] && v.kind == kWorldVerbUse && v.with == plates[k] && v.reads == g->refused);
			assert(found);
		}
		bool arrived = false;
		for (const WorldValueArrival &w : kWorldValueArrivals) arrived = arrived || (w.game == dig && w.room == 64 && w.var == g->trapped && w.first == 1 && w.last == 1);
		bool late = false;
		for (const WorldLateCarried &l : kWorldLateCarried) late = late || (l.game == dig && l.thing == 164);
		assert(arrived && late);
		const int pictures[4][3] = {{94, 698, 1}, {94, 938, 1}, {60, 841, 0}, {60, 896, 0}}, touches[3][3] = {{94, 697, 1}, {60, 420, 0}, {64, 445, 0}};
		for (int k = 0; k < 4; ++k) for (int j = 0; j < 3; ++j) assert(g->pictures[k][j] == pictures[k][j]);
		for (int k = 0; k < 3; ++k) for (int j = 0; j < 3; ++j) assert(g->touches[k][j] == touches[k][j]);
		// (Brink no door: room 64's way out to 61 left, none to the alcove.)
		const WorldMap *map = worldMap(dig);
		bool out = false;
		for (int i = 0; map && i < map->linkCount; ++i) {
			assert(!(map->links[i].room == 64 && map->links[i].object == 445));
			out = out || (map->links[i].room == 64 && map->links[i].object == 444 && map->links[i].target == 61);
		}
		assert(map && out);
		assert(worldExportVersion("dig") >= 54);
	}
	std::puts("PASS: The Dig's map plates gathered, the tremor, Brink trapped and freed, and 262's bits in the catalog");
	// (From 0434) The Dig's crystal cave (room 105), where the plates' script
	// puts Brink: a place, in from room 57's platform (397) and back by 788;
	// the nexus's second door (196) a door to room 81 as 176 is. The answers
	// by bit 206 (kept: from the rescue until the plates are set): the
	// alcove's four ways back to the nexus (596, 598 to 600, their tap), and
	// the Pen Ultimate (40, its code in room 1) and the device (155, of room
	// 19) tapped in the alcove (kWorldOwnTapPlaces' `var`), the device's row
	// at the ramp's clearing by none; the rescue's tram pictures and touches
	// all of a station of kWorldTramLines (the new engine's to show). Version
	// 55 on.
	{
		using namespace WorldCatalog;
		int dig = -1;
		for (int g = 0; g < (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0])); ++g) if (sameId(kWorldGames[g].gameid, "dig")) dig = g;
		assert(dig >= 0);
		const WorldMap *map = worldMap(dig);
		bool cave = false;
		for (int i = 0; map && i < map->roomCount; ++i) cave = cave || map->rooms[i].room == 105;
		const WorldLink *in = worldLinkFrom(dig, 57, 397), *out = worldLinkFrom(dig, 105, 788), *second = worldLinkFrom(dig, 23, 196), *first = worldLinkFrom(dig, 23, 176);
		assert(cave && in && in->target == 105 && in->arrival == 788 && out && out->target == 57 && out->arrival == 397);
		assert(second && first && second->target == 81 && first->target == 81 && second->arrival == first->arrival);
		const int ways[4] = {596, 598, 599, 600};
		for (int w : ways) {
			int found = 0;
			for (const WorldValueReader &v : kWorldValueReaders)
				found += v.game == dig && v.room == 90 && v.object == w && v.kind == kWorldVerbAct && !v.with && !v.need && v.reads == 0x8000 + 206;
			assert(found == 1);
		}
		assert(worldKeptValue(dig, 0x8000 + 206));
		const WorldOwnTapPlace *pen = worldOwnTapPlace(dig, 40, 90), *device = worldOwnTapPlace(dig, 155, 90), *pointing = worldOwnTapPlace(dig, 155, 21);
		assert(pen && pen->from == 1 && pen->var == 0x8000 + 206 && worldOwnTap(dig, 40));
		assert(device && device->from == 19 && device->var == 0x8000 + 206 && pointing && !pointing->var && !worldOwnTapPlace(dig, 40, 21));
		assert(sizeof(kWorldOwnTapPlaces) / sizeof(kWorldOwnTapPlaces[0]) == 3);
		// (The rescue's pictures and touches, each of a tram's station: its car
		// or one of its pictures.)
		const WorldGathering *g = worldGathering(dig);
		assert(g);
		auto ofStation = [&](int room, int thing) {
			for (const WorldTramLine &l : kWorldTramLines)
				for (const WorldTramStop &s : l.ends) if (l.game == dig && s.room == room && (s.car == thing || s.picture[0] == thing || s.picture[1] == thing)) return true;
			return false;
		};
		for (const int *q : g->pictures) assert(ofStation(q[0], q[1]));
		int cars = 0;
		for (const int *q : g->touches) cars += ofStation(q[0], q[1]);
		assert(cars == 2 && !ofStation(64, 445));
		int line, end;
		assert(worldTramStop(dig, 94, line, end) && end == 0 && kWorldTramLines[line].ends[1].room == 60);
		assert(worldExportVersion("dig") >= 55);
	}
	std::puts("PASS: The Dig's crystal cave, the nexus's second door, the answers by bit 206 and the rescue's tram in the catalog");
	// (From 0435) The Dig's crystal cave (room 105) arrived at once the plates
	// are set (bit 118, kWorldValueArrivals: its entry's 790 in its picture
	// 3), the export arriving with Brink's class 8 (following) cleared, as the
	// plates' script (262) leaves it (kWorldValueClasses); the cave's only
	// row; the version 56.
	{
		using namespace WorldCatalog;
		int dig = -1;
		for (int g = 0; g < (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0])); ++g) if (sameId(kWorldGames[g].gameid, "dig")) dig = g;
		assert(dig >= 0);
		const WorldValueArrival *cave = worldValueArrival(dig, 105);
		assert(cave && cave->var == 0x8000 + 118 && cave->first == 1 && cave->last == 1 && !cave->need && !cave->at && !worldArrivalNeed(*cave));
		assert(cave->also == kWorldClassValue + 53 && !cave->alsoValue); // (from 0452 only while Maggie is not taken)
		int rows = 0, classes = 0;
		for (const WorldValueArrival &w : kWorldValueArrivals) rows += w.game == dig && w.room == 105;
		for (const WorldValueClass &c : kWorldValueClasses)
			if (c.game == dig && c.var == 0x8000 + 118) { ++classes; assert(c.value == 1 && c.room == 105 && c.object == 5 && c.cls == 8 && !c.set); }
		assert(rows == 1 && classes == 1);
		const WorldGathering *g = worldGathering(dig);
		assert(g && g->done[1] == cave->var && g->doneValue[1] == 1);
		assert(worldExportVersion("dig") >= 56);
	}
	std::puts("PASS: The Dig's crystal cave arrived at as the plates leave it in the catalog");
	// (From 0452) Maggie taken (kWorldTakings): the life crystals (661) on the
	// corpse (889) in the sarcophagus chamber (room 46), a place of the map,
	// with the pyramid (886) in its picture 1, the revival 2004, the talk's
	// end 305 with actor 20 in variable 263; `taken` kWorldKeptClasses' row of
	// Maggie's (actor 4) class 25, kept, she to the nest (room 44); the
	// pictures and touches 305, 200 and 198 leave, each of a place of the
	// map; the crystal cave's arrival by bit 118 only while she is not taken;
	// the version 57.
	{
		using namespace WorldCatalog;
		int dig = -1;
		for (int g = 0; g < (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0])); ++g) if (sameId(kWorldGames[g].gameid, "dig")) dig = g;
		assert(dig >= 0);
		const WorldTaking *t = worldTaking(dig);
		assert(t && t->room == 46 && t->thing == 889 && t->with == 661 && t->opened == 886 && t->openedPicture == 1 && t->revival == 2004 && t->talkVar == 263 && t->who == 20 && t->end == 305);
		assert(sizeof(kWorldTakings) / sizeof(kWorldTakings[0]) == 1);
		const WorldKeptClass *k = worldKeptClass(dig, t->taken);
		assert(t->taken == kWorldClassValue + 53 && k && k->object == 4 && k->cls == 25 && t->actor == 4 && t->takenRoom == 44 && worldKeptValue(dig, t->taken));
		const WorldMap *map = worldMap(dig);
		auto placed = [&](int room) { for (int r = 0; map && r < map->roomCount; ++r) if (map->rooms[r].room == room) return true; return false; };
		assert(placed(t->room) && placed(t->takenRoom));
		auto picture = [&](int room, int thing) { for (const int *q : t->pictures) if (q[0] == room && q[1] == thing) return q[2]; return -1; };
		auto touch = [&](int room, int thing) { for (const int *q : t->touches) if (q[0] == room && q[1] == thing) return q[2]; return -1; };
		for (const int *q : t->pictures) assert(placed(q[0]));
		for (const int *q : t->touches) assert(placed(q[0]));
		assert(picture(46, 886) == 0 && picture(89, 592) == 0 && picture(89, 590) == 1 && picture(105, 789) == 1 && picture(105, 790) == 2 && picture(43, 349) == 1 && picture(44, 355) == 1);
		assert(touch(89, 592) == 0 && touch(89, 590) == 1 && touch(46, 888) == 1 && touch(105, 789) == 1 && touch(43, 349) == 1 && touch(44, 354) == 1);
		const WorldValueArrival *cave = worldValueArrival(dig, 105);
		assert(cave && cave->also == t->taken && cave->alsoValue == 0);
		assert(worldExportVersion("dig") >= 57);
	}
	std::puts("PASS: The Dig's Maggie taken by the creature in the catalog");
	// (From 0453) The nest arrived at with Maggie taken (kWorldValueArrivals:
	// room 44 by her class, bit 72 set with it) and the bat creatures' while
	// (kWorldWindows): the flashlight (139) on them (398) in room 57, a place
	// of the map, read with Maggie taken, Brink not following (bit 118,
	// kWorldValueClasses' row clearing his class 8), 105 (him following again)
	// and 184; global scripts 209 and 210, 25 seconds; the stash (room 105's
	// 789), a place of the map, 2019 taking the crystals (661) to its picture
	// 3, 2017 the confrontation; 184 and 105 kept, 106 not; the version 58.
	{
		using namespace WorldCatalog;
		int dig = -1;
		for (int g = 0; g < (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0])); ++g) if (sameId(kWorldGames[g].gameid, "dig")) dig = g;
		assert(dig >= 0);
		const WorldValueArrival *nest = worldValueArrival(dig, 44);
		assert(nest && nest->var == kWorldClassValue + 53 && nest->first == 1 && nest->last == 1 && nest->also == 0x8000 + 72 && nest->alsoValue == 1 && !nest->need && !nest->at && !worldArrivalNeed(*nest));
		int rows = 0;
		for (const WorldValueArrival &a : kWorldValueArrivals) rows += a.game == dig && a.room == 44;
		assert(rows == 1);
		const WorldWindow *w = worldWindow(dig);
		assert(w && w->room == 57 && w->thing == 398 && w->with == 139 && w->taken == worldTaking(dig)->taken && w->apart == 0x8000 + 118 && w->back == 0x8000 + 105);
		assert(w->shut == 0x8000 + 184 && w->open == 0x8000 + 106 && w->seconds == 25 && w->opens == 209 && w->closes == 210);
		assert(w->stashRoom == 105 && w->stash == 789 && w->takenPicture == 3 && w->takes == 2019 && w->misses == 2017 && w->crystals == 661);
		assert(sizeof(kWorldWindows) / sizeof(kWorldWindows[0]) == 1);
		int apart = 0;
		for (const WorldValueClass &c : kWorldValueClasses) apart += c.game == dig && c.var == w->apart && c.value == 1 && c.object == 5 && c.cls == 8 && !c.set;
		assert(apart == 1);
		assert(worldKeptValue(dig, w->taken) && worldKeptValue(dig, w->apart) && worldKeptValue(dig, w->back) && worldKeptValue(dig, w->shut) && !worldKeptValue(dig, w->open));
		assert(worldKeptValueAs(dig, w->shut, 1) == 1 && worldKeptValueAs(dig, w->back, 1) == 1);
		const WorldMap *map = worldMap(dig);
		auto placed = [&](int room) { for (int r = 0; map && r < map->roomCount; ++r) if (map->rooms[r].room == room) return true; return false; };
		assert(placed(44) && placed(w->room) && placed(w->stashRoom));
		assert(worldExportVersion("dig") >= 58);
	}
	std::puts("PASS: The Dig's nest with Maggie taken and the bat creatures' while in the catalog");
	// (From 0463) The Dig's talks as topics (kWorldTalkTopicsTable): its one
	// row (124, 263, arrays 228 and 229, 230, 226, goodbye 656, 122 and 123);
	// its topics (kWorldTopics) 353, 348, 172 and 499 by their scripts, each
	// shown by values kept; its talk rows (Brink, costume 15, kWorldSpeakers'
	// actor 5) in places of its map (44, 105), reading kept values; the
	// taking leaving bit 72 kept; no other game of topics. Version 59 on.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int dig = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "dig")) dig = g;
		assert(dig == 8);
		const WorldTalkTopics *tt = worldTalkTopics(dig);
		assert(tt && tt->talk == 124 && tt->who == 263 && tt->scripts == 228 && tt->topics == 229 && tt->count == 230 && tt->choice == 226 && tt->goodbye == 656 && tt->add == 122 && tt->remove == 123);
		for (int g = 0; g < games; ++g) assert(g == dig || !worldTalkTopics(g));
		assert(!worldTalkIcons(dig) && !worldTalkChoices(dig) && worldTalkTouches(dig));
		const int topic[5] = {353, 348, 172, 499, 365}, script[5] = {190, 192, 99, 104, 100}; // (from 0591 365)
		int rows = 0;
		for (const WorldTopic &w : kWorldTopics) {
			assert(w.game == dig && (rows >= 5 || (w.topic == topic[rows] && w.script == script[rows])));
			for (int k = 0; k < kWorldTopicWhens; ++k) assert(!w.when[k] || worldKeptValue(dig, w.when[k]));
			assert(w.when[0]);
			++rows;
		}
		assert(rows >= 5); // (from 0591 365's too)
		assert(kWorldTopics[4].when[0] == 0x8000 + 78 && kWorldTopics[4].at[0] == 1 && !kWorldTopics[4].sets); // (from 0591)
		assert(kWorldTopics[0].when[0] == 0x8000 + 72 && kWorldTopics[1].when[1] == 0x8000 + 73 && kWorldTopics[2].when[0] == 0x8000 + 117);
		const int bits[7] = {72, 73, 75, 76, 117, 128, 120};
		for (int b : bits) assert(worldKeptValue(dig, 0x8000 + b));
		int talks = 0;
		const WorldMap *map = worldMap(dig);
		for (const WorldTalk &t : kWorldTalks) {
			if (t.game != dig) continue;
			const int costume = t.room == 73 ? 18 : 15; // (from 0487 Maggie's in the lab)
			assert(t.object == kWorldPersonThing + costume && t.costume == costume && t.kind == kWorldVerbTalk && worldKeptValue(dig, t.reads));
			for (int k = 0; k < kWorldTalkAlso; ++k) assert(!t.also[k] || worldKeptValue(dig, t.also[k]));
			bool placed = false;
			for (int r = 0; map && r < map->roomCount; ++r) placed = placed || map->rooms[r].room == t.room;
			assert(placed && (t.room == 44 || t.room == 105 || t.room == 73));
			++talks;
		}
		assert(talks == 3 && worldSpeakerCostume(dig, 5, 0) == 15 && worldSpeakerCostume(dig, 4, 0) == 18); // (from 0487 3: Maggie's in the lab)
		int leaves = 0;
		for (const WorldTakingLeave &l : kWorldTakingLeaves) { assert(l.game == dig && l.var == 0x8000 + 72 && l.value == 1 && worldKeptValue(dig, l.var)); ++leaves; }
		assert(leaves == 1 && worldExportVersion("dig") >= 59);
	}
	std::puts("PASS: The Dig's talks as topics in the catalog");
	// (From 0487) The Dig's eye part, lab, crystal cave's slot and machine:
	// the eye part (room 22, 171) preset touchable (kWorldPresetClassesOff,
	// class 32); the lab (room 73) a place, its doors 495 and 496 into rooms
	// 70 (493) and 75 (509) and back; its panel (911) an inside, room 74;
	// its entry with the eye part carried (from room 22) setting bit 117,
	// kWorldEntryCarrieds' one row; Brink dead (actor 5's class 12) kept as
	// kWorldClassValue + 60, read by the slot's tap (room 105, 791); Maggie's
	// talk in the lab reading 117 and the three parts' pictures (497, 498,
	// 502, kWorldPictureValues), each kept at 1. Version 60 on.
	{
		using namespace WorldCatalog;
		const int dig = 8, dead = kWorldClassValue + 60;
		assert(sameId(kWorldGames[dig].gameid, "dig") && worldExportVersion("dig") >= 60);
		int preset = 0;
		for (const WorldPresetClass &p : kWorldPresetClassesOff) preset += p.game == dig && p.object == 171 && p.cls == 32;
		assert(preset == 1);
		const WorldMap *map = worldMap(dig);
		bool lab = false;
		for (int r = 0; map && r < map->roomCount; ++r) lab = lab || map->rooms[r].room == 73;
		assert(lab && worldLinkFrom(dig, 73, 495) && worldLinkFrom(dig, 73, 495)->target == 70 && worldLinkFrom(dig, 73, 496) && worldLinkFrom(dig, 73, 496)->target == 75);
		assert(worldLinkFrom(dig, 70, 493) && worldLinkFrom(dig, 70, 493)->target == 73 && worldLinkFrom(dig, 75, 509) && worldLinkFrom(dig, 75, 509)->target == 73);
		assert(worldInside(dig, 73, 911) && worldInside(dig, 73, 911)->screen == 74 && worldInsideScreen(dig, 74) == worldInside(dig, 73, 911));
		int carrieds = 0;
		for (const WorldEntryCarried &e : kWorldEntryCarrieds) {
			if (e.var != 0x8000 + 117) continue; // (from 0590 not the only row: see below)
			assert(e.game == dig && e.room == 73 && e.thing == 171 && e.from == 22 && e.value == 1 && !e.unless && worldKeptValue(dig, e.var));
			++carrieds;
		}
		assert(carrieds == 1);
		const WorldKeptClass *brink = worldKeptClass(dig, dead);
		assert(brink && brink == &kWorldKeptClasses[60] && brink->object == 5 && brink->cls == 12 && worldKeptClassHas(*brink, 1) && !worldKeptClassHas(*brink, 0));
		assert(worldKeptValue(dig, dead) && worldKeptValueAs(dig, dead, 1) == 1 && !worldKeptStart(dig, dead));
		int slot = 0;
		for (const WorldValueReader &v : kWorldValueReaders) slot += v.game == dig && v.room == 105 && v.object == 791 && v.reads == dead && ((v.kind == kWorldVerbAct && !v.with) || (v.kind == kWorldVerbUse && v.with == 171));
		int revealed = 0;
		for (const WorldValueRevealed &r : kWorldValueRevealeds) revealed += r.game == dig && r.room == 105 && r.object == 791;
		assert(slot == 2 && revealed == 1);
		int maggie = 0;
		for (const WorldTalk &t : kWorldTalks) {
			if (t.game != dig || t.room != 73) continue;
			assert(t.costume == 18 && t.reads == 0x8000 + 117 && t.also[0] == kWorldThingPicture + 497 && t.also[1] == kWorldThingPicture + 498 && t.also[2] == kWorldThingPicture + 502 && !t.also[3]);
			for (int k = 0; k < 3; ++k) {
				const WorldPictureValue *pv = worldPictureValue(dig, t.also[k]);
				assert(pv && pv->room == 73 && pv->object == t.also[k] - kWorldThingPicture && worldKeptValueAs(dig, t.also[k], 1) == 1);
			}
			++maggie;
		}
		assert(maggie == 1 && worldKeptValue(dig, 0x8000 + 120));
	}
	std::puts("PASS: from 0487 The Dig's eye part, lab, crystal cave's slot and machine in the catalog");
	// (From 0498) The Dig's Maggie dead (actor 4's class 12) and the sixth
	// light (500's class 26) kept as kWorldClassValue + 70 and + 71, each at
	// 1; Brink (costume 15) gone by + 60 and Maggie (18) by + 70
	// (kWorldCastGones); her body (room 73, 501) revealed, its picture a
	// value kept at 1, used with the life crystals (661) read by + 70; rows
	// + 61 to + 69 of no game. Version 61 on.
	{
		using namespace WorldCatalog;
		const int dig = 8, dead = kWorldClassValue + 70, light = kWorldClassValue + 71;
		assert(sameId(kWorldGames[dig].gameid, "dig") && worldExportVersion("dig") >= 61);
		for (int k = 61; k < 70; ++k) assert(kWorldKeptClasses[k].game != dig && !worldKeptClass(dig, kWorldClassValue + k)); // (as stacked other games' rows)
		const WorldKeptClass *maggie = worldKeptClass(dig, dead), *sixth = worldKeptClass(dig, light);
		assert(maggie && maggie == &kWorldKeptClasses[70] && maggie->object == 4 && maggie->cls == 12 && worldKeptClassHas(*maggie, 1) && !worldKeptClassHas(*maggie, 0));
		assert(sixth && sixth == &kWorldKeptClasses[71] && sixth->object == 500 && sixth->cls == 26);
		assert(worldKeptValueAs(dig, dead, 1) == 1 && worldKeptValueAs(dig, light, 1) == 1 && !worldKeptStart(dig, dead) && !worldKeptStart(dig, light));
		int gones = 0;
		for (const WorldCastGone &c : kWorldCastGones) gones += c.game == dig && ((c.costume == 15 && c.var == kWorldClassValue + 60) || (c.costume == 18 && c.var == dead)) && !c.room;
		assert(gones == 2);
		int revealed = 0, reader = 0;
		for (const WorldValueRevealed &r : kWorldValueRevealeds) revealed += r.game == dig && r.room == 73 && r.object == 501;
		for (const WorldValueReader &v : kWorldValueReaders) reader += v.game == dig && v.room == 73 && v.object == 501 && v.kind == kWorldVerbUse && v.with == 661 && v.reads == dead;
		const WorldPictureValue *body = worldPictureValue(dig, kWorldThingPicture + 501);
		assert(revealed == 1 && reader == 1 && body && body->room == 73 && worldKeptValueAs(dig, kWorldThingPicture + 501, 1) == 1);
	}
	std::puts("PASS: from 0498 The Dig's Maggie dead, the sixth light and her revival in the catalog");
	// (From 0513) The Dig's Eye's door (room 91, 611) and its guardian
	// (kWorldGuardians): 611's class 7 kept as kWorldClassValue + 74, at 1,
	// rows + 72 and + 73 of no game; bits 121, 186, 209 and 236 kept at 1,
	// 174 and 175 not (his while is the new engine's clock); the row as its
	// scripts have it, its controls the cathedral bridge's (kWorldLightBridges)
	// and its lights the game's bridges and the sixth; the door locked by two
	// rows in turn (the sixth light at 0, the guardian at 1), its map's way to
	// room 78 by 534. Version 62 on.
	{
		using namespace WorldCatalog;
		const int dig = 8, door = kWorldClassValue + 74;
		assert(sameId(kWorldGames[dig].gameid, "dig") && worldExportVersion("dig") >= 62);
		for (int k = 72; k < 74; ++k) assert(kWorldKeptClasses[k].game != dig && !worldKeptClass(dig, kWorldClassValue + k));
		const WorldKeptClass *c = worldKeptClass(dig, door);
		assert(c && c == &kWorldKeptClasses[74] && c->object == 611 && c->cls == 7 && worldKeptValueAs(dig, door, 1) == 1 && !worldKeptStart(dig, door));
		const WorldGuardian *w = worldGuardian(dig);
		assert(w && (int)(sizeof(kWorldGuardians) / sizeof(kWorldGuardians[0])) == 1 && worldGuardianDoor(dig, 91, 611) == w && !worldGuardianDoor(dig, 91, 610) && !worldGuardianDoor(dig, 78, 534) && !worldGuardian(dig + 1) && !worldGuardian(dig - 1));
		assert(w->hub == 91 && w->door == 611 && w->doorClass == door && w->sixth == kWorldClassValue + 71 && w->level == 203 && w->count == 430 && w->lit == 6);
		assert(w->guard == 0x8000 + 121 && w->onBridge == 0x8000 + 174 && w->chased == 0x8000 + 175 && w->first == 0x8000 + 209 && w->gone == 0x8000 + 236 && w->walked == 0x8000 + 186);
		assert(w->came == 218 && w->entry == 2000 && w->shows == 2001 && w->sends == 2005 && w->to == 75 && w->at == 510 && w->chase == 2004 && w->clock == 233 && w->frames == 300 && w->ticks == 5);
		assert(w->controls == 76 && w->sw == 514 && w->light == 511 && w->off == 2002 && w->killed == 235 && w->far == 78 && w->farAt == 534);
		for (int v : {w->guard, w->first, w->gone, w->walked}) assert(worldKeptValue(dig, v) && worldKeptValueAs(dig, v, 1) == 1 && !worldKeptStart(dig, v));
		assert(!worldKeptValue(dig, w->onBridge) && !worldKeptValue(dig, w->chased));
		const WorldLightBridge *b = worldLightBridge(dig, w->controls);
		assert(b && b->room == w->to && b->screen == w->controls && b->sw == w->sw && b->light == w->light && b->device == w->at);
		int bridges = 0;
		for (const WorldLightBridge &l : kWorldLightBridges) bridges += l.game == dig;
		assert(bridges + 1 == w->lit);
		const WorldDoorLock *first = worldDoorLock(dig, w->hub, w->door), *second = first ? worldDoorLockAfter(dig, w->hub, w->door, first) : nullptr;
		assert(first && second && !worldDoorLockAfter(dig, w->hub, w->door, second) && first->var == w->sixth && !first->key && first->locked == 0 && second->var == w->guard && !second->key && second->locked == 1);
		assert(!worldDoorLock(dig, w->far, w->farAt) && worldDoorLock(3, 25, 361) && !worldDoorLockAfter(3, 25, 361, worldDoorLock(3, 25, 361)));
		const WorldMap *map = worldMap(dig);
		int ways = 0;
		for (int i = 0; map && i < map->linkCount; ++i) ways += map->links[i].room == w->hub && map->links[i].object == w->door && map->links[i].target == w->far && map->links[i].arrival == w->farAt;
		assert(ways == 1);
	}
	std::puts("PASS: from 0513 The Dig's Eye's door and its guardian in the catalog");
	// (From 0514) The Dig's ending (kWorldEndTaps): room 78's 535 tapped
	// (its verb 3) starts global 237, which reads room 73's 501's picture
	// (kWorldPictureValues), 0 ending at 1, else at 2, kept in its own value
	// (kWorldEndTapValue + the game, a range no other value's, as 0482's
	// ending keeps its own: worldTrialValue, not kWorldKeptValues); Brink and
	// Maggie (the cast's 15 and 18, gone once dead: kWorldCastGones) in room
	// 78 by it (kWorldCastWhiles).
	{
		using namespace WorldCatalog;
		const int dig = 8;
		assert(sameId(kWorldGames[dig].gameid, "dig") && worldExportVersion("dig") >= 63);
		assert(sizeof(kWorldEndTaps) / sizeof(kWorldEndTaps[0]) == 1);
		const WorldEndTap *e = worldEndTap(dig, 78);
		assert(e && e->thing == 535 && e->kind == kWorldVerbAct && e->verb == 3 && e->script == 237 && e->readsRoom == 73 && e->reads == kWorldThingPicture + 501 && e->atZero == 1 && e->otherwise == 2 && e->ends == kWorldEndTapValue + dig);
		const WorldPictureValue *body = worldPictureValue(dig, e->reads);
		assert(body && body->room == e->readsRoom && body->object == 501);
		assert(worldTrialValue(dig, e->ends) && !worldKeptValue(dig, e->ends) && worldEndTapOf(dig, e->ends) == e && !worldEndTapOf(dig, e->ends + 1) && !worldEndTapOf(0, e->ends) && !worldTrialValue(dig, e->ends + 1));
		assert(kWorldEndTapValue == 0x5C00 && kWorldBitsValue + 0x100 <= kWorldEndTapValue && kWorldEndTapValue + 0x100 <= kWorldAlsoCarried && kWorldDraftHeard < kWorldBitsValue);
		for (const WorldKeptValue &k : kWorldKeptValues) assert(k.var < kWorldEndTapValue || k.var >= kWorldEndTapValue + 0x100);
		int cast = 0;
		for (const WorldCastWhile &w : kWorldCastWhiles)
			if (w.var == e->ends) { assert(w.game == dig && w.room == e->room && !w.unless && (w.costume == 15 || w.costume == 18)); ++cast; }
		assert(cast == 2);
		int gone = 0;
		for (const WorldCastGone &c : kWorldCastGones) gone += c.game == dig && ((c.costume == 15 && c.var == kWorldClassValue + 60) || (c.costume == 18 && c.var == kWorldClassValue + 70)) && !c.room;
		assert(gone == 2);
		const WorldGuardian *eye = worldGuardian(dig);
		assert(eye && eye->far == e->room);
		assert(!worldEndTap(dig, 77) && !worldEndTap(0, 78) && !worldEnding(dig, 78));
	}
	std::puts("PASS: from 0514 The Dig's ending in the catalog: room 78's 535 by the body's picture, its two ends kept, Brink and Maggie there by it");
	// (From 0515) The Dig's Brink placed: the lockup's (room 82) first entry
	// keeping bits 57 and 170 (kWorldEntryValues, 170's row first, by 57 at
	// 0); the pool creature's revival (room 32, the life crystals on
	// 257) read by 170 too (kWorldValueAlsos), sending Brink to the crystal
	// cave: bits 131 and 163 kept, his class 8 cleared (kWorldValueClasses),
	// there by 131 until dead (kWorldCastWhiles).
	{
		using namespace WorldCatalog;
		const int dig = 8;
		assert(sameId(kWorldGames[dig].gameid, "dig") && worldExportVersion("dig") >= 64);
		const int b57 = 0x8000 + 57, b170 = 0x8000 + 170, b131 = 0x8000 + 131, b163 = 0x8000 + 163;
		for (int b : {b57, b170, b131, b163}) assert(worldKeptValue(dig, b) && worldKeptValueAs(dig, b, 1) == 1 && worldKeptValueAs(dig, b, 2) == -1);
		int at170 = -1, at57 = -1, n = 0, entries = 0;
		for (const WorldEntryValue &e : kWorldEntryValues) {
			if (e.game == dig && e.room == 82) {
				if (e.var == b170) { assert(e.value == 1 && e.unless == b57); at170 = n; }
				else if (e.var == b57) { assert(e.value == 1 && !e.unless); at57 = n; }
				entries += e.var == b170 || e.var == b57; // (from 0590 the crystals' row too, before them: see its own test)
			}
			++n;
		}
		assert(entries == 2 && at170 >= 0 && at57 == at170 + 1);
		int alsos = 0;
		for (const WorldValueAlso &a : kWorldValueAlsos)
			if (a.game == dig && a.also == b170) { assert(a.room == 32 && a.object == 257 && a.kind == kWorldVerbUse && a.with == 661 && a.reads == kWorldClassValue + 30); ++alsos; }
		assert(alsos == 1);
		int classes = 0;
		for (const WorldValueClass &c : kWorldValueClasses) classes += c.game == dig && c.var == b131 && c.value == 1 && c.room == 105 && c.object == 5 && c.cls == 8 && !c.set;
		assert(classes == 1);
		int whiles = 0;
		for (const WorldCastWhile &w : kWorldCastWhiles)
			if (w.game == dig && w.var == b131) { assert(w.room == 105 && w.costume == 15 && w.unless == kWorldClassValue + 60); ++whiles; }
		assert(whiles == 1);
		const WorldKeptClass *dead = worldKeptClass(dig, kWorldClassValue + 60);
		assert(dead && dead->object == 5);
	}
	std::puts("PASS: from 0515 The Dig's Brink placed in the catalog: the lockup's first entry, the revival by bit 170 sending him to the crystal cave");
	// (From 0590) The Dig's life crystals counted (var280) as its money
	// counted by its own thing (661, of room 93; no verb names it), set by
	// global 20 (kWorldCountSetValue + 8); never a value kept as well; the
	// answers adding, taking or setting them read (kWorldValueReaders); the
	// lockup's crystal's class 20 kept cleared at + 280 (its start 0), read
	// by its tap; the lockup's first entry's 16 before 170's row; the lab's
	// arrival with the eye part taking them, emptying 498, 502, 909 and 910
	// and clearing 560's class 20, each by 117 at 0 and before 117's row.
	{
		using namespace WorldCatalog;
		const int dig = 8, lockup = kWorldClassValue + 280, b117 = 0x8000 + 117, b57 = 0x8000 + 57;
		assert(sameId(kWorldGames[dig].gameid, "dig") && worldExportVersion("dig") >= 65);
		const WorldMoney *m = worldMoney(dig);
		assert(m && m->var == 280 && m->room == 93 && m->object == 661 && !m->names && m->set == 20 && m->place == 82 && worldMoneyValue(dig, 280) && !worldKeptValue(dig, 280));
		assert(worldMoneySet(dig, kWorldCountSetValue + dig) && !worldMoneySet(dig, kWorldCountSetValue + 4) && !worldMoneySet(4, kWorldCountSetValue + 4) && kWorldCountSetValue == 0x5D00);
		for (const WorldMoney &o : kWorldMoneys) assert(o.game == dig || (!o.set && o.names));
		const WorldKeptClass *c = worldKeptClass(dig, lockup);
		assert(c && c == &kWorldKeptClasses[280] && c->object == 560 && c->cls == -20 && worldKeptClassHas(*c, 0) && !worldKeptClassHas(*c, 1));
		assert(worldKeptValue(dig, lockup) && worldKeptValueAs(dig, lockup, 1) == 1 && !worldKeptStart(dig, lockup));
		for (int o : {909, 910}) { const WorldPictureValue *pv = worldPictureValue(dig, kWorldThingPicture + o); assert(pv && pv->room == 74 && worldKeptValue(dig, kWorldThingPicture + o)); }
		int readers = 0, tap = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != dig) continue;
			const bool counted = (v.room == 34 && v.object == 265 && v.kind == kWorldVerbAct) || (v.room == 74 && (v.object == 909 || v.object == 910) && ((v.kind == kWorldVerbAct && !v.with) || (v.kind == kWorldVerbUse && v.with == 661))) ||
				(v.room == 105 && v.object == 792 && v.kind == kWorldVerbAct) || (v.room == 23 && v.object == 186 && v.with == 661);
			if (counted) { assert(!v.reads && !v.need); ++readers; }
			if (v.room == 82 && v.object == 560 && v.kind == kWorldVerbAct && !v.with) { assert(v.reads == lockup); ++tap; }
		}
		assert(readers == 7 && tap == 1);
		int n = 0, at16 = -1, at170 = -1;
		for (const WorldEntryValue &e : kWorldEntryValues) {
			if (e.game == dig && e.room == 82 && e.var == 280) { assert(e.value == 16 && e.unless == b57); at16 = n; }
			if (e.game == dig && e.room == 82 && e.var == 0x8000 + 170) at170 = n;
			++n;
		}
		assert(at16 >= 0 && at170 == at16 + 1);
		int lab = 0, at117 = -1;
		n = 0;
		for (const WorldEntryCarried &e : kWorldEntryCarrieds) {
			if (e.game == dig && e.room == 73 && e.var == b117) at117 = n;
			else if (e.game == dig && e.room == 73) {
				assert(e.thing == 171 && e.from == 22 && e.unless == b117 && at117 < 0);
				assert((e.var == 280 && !e.value) || (e.var == lockup && e.value == 1) || (!e.value && (e.var == kWorldThingPicture + 498 || e.var == kWorldThingPicture + 502 || e.var == kWorldThingPicture + 909 || e.var == kWorldThingPicture + 910)));
				++lab;
			}
			++n;
		}
		assert(lab == 6 && at117 >= 0);
	}
	std::puts("PASS: from 0590 The Dig's life crystals counted in the catalog: its money by its thing, set by global 20, its answers read, the lockup's crystal's class, the lab's arrival taking them");
	// (From 0479) Monkey Island 2's great tree (kWorldClimbs): room 60, a
	// place of the map, its holes 668 to 673 above the ground (667), the
	// planks 685 to 689, the oar (691) giving way to the broken oar (690),
	// the reinforced oar (692) climbing it, bit 97 kept, to room 61 by 693
	// (room 61's way back to room 60, while no way leads up); the broken and
	// the reinforced oar carried late (kWorldLateCarried); none in any other
	// place; the version 60.
	{
		using namespace WorldCatalog;
		int monkey2 = -1;
		for (int g = 0; g < (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0])); ++g) if (sameId(kWorldGames[g].gameid, "monkey2")) monkey2 = g;
		assert(monkey2 == 1);
		const WorldClimb *c = worldClimb(monkey2, 60);
		assert(c && c->ground == 667 && c->first == 668 && c->last == 673 && c->planks[0] == 685 && c->planks[1] == 689);
		assert(c->oar == 691 && c->broken == 690 && c->holds == 692 && c->bit == 0x8000 + 97 && c->to == 61 && c->at == 693);
		assert(sizeof(kWorldClimbs) / sizeof(kWorldClimbs[0]) == 1 && !worldClimb(monkey2, 61) && !worldClimb(0, 60));
		assert(worldKeptValue(monkey2, c->bit) && worldKeptValueAs(monkey2, c->bit, 1) == 1);
		int late = 0;
		for (const WorldLateCarried &l : kWorldLateCarried) late += l.game == monkey2 && (l.thing == c->broken || l.thing == c->holds);
		assert(late == 2);
		const WorldMap *map = worldMap(monkey2);
		bool placed = false, down = false, up = false;
		for (int r = 0; map && r < map->roomCount; ++r) placed = placed || map->rooms[r].room == c->room;
		for (int i = 0; map && i < map->linkCount; ++i) {
			down = down || (map->links[i].room == c->to && map->links[i].object == c->at && map->links[i].target == c->room);
			up = up || (map->links[i].room == c->room && map->links[i].target == c->to);
		}
		assert(placed && down && !up);
		assert(worldExportVersion("monkey2") >= 60);
	}
	std::puts("PASS: from 0479 Monkey Island 2's great tree climbed (the oar given way, the reinforced oar) in the catalog");
	// (From 0484) Monkey Island 2's bar stool (room 39, 422): its Use read by
	// what the mug holds (458) and bit 33 (kWorldValueAlsos), with the mug
	// (391) carried (kWorldAlsoCarried) and without, played in the
	// bar's scene (kWorldRowScenes: its rows' var); and the pieces of the map
	// counted (532, kWorldKeptCounts and kept 1 to 4): the skeleton's (room
	// 40, 424) and 613 (room 55) picked up by it, each piece's Use carried by
	// it (kWorldCarriedNeed), but Rapp Scallion's (room 19, 200); the version 61.
	{
		using namespace WorldCatalog;
		const int monkey2 = 1;
		assert(sameId(kWorldGames[monkey2].gameid, "monkey2"));
		int stool = 0, picked = 0, used = 0, rapp = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != monkey2) continue;
			stool += v.room == 39 && v.object == 422 && v.kind == kWorldVerbUse && !v.with && (!v.need || v.need == kWorldAlsoCarried + 391) && v.reads == 458;
			picked += ((v.room == 40 && v.object == 424) || (v.room == 55 && v.object == 613)) && v.kind == kWorldVerbPickUp && !v.need && v.reads == 532;
			used += v.kind == kWorldVerbUse && !v.with && v.need == kWorldCarriedNeed && v.reads == 532;
			rapp += v.room == 19 && v.object == 200 && v.reads == 532;
		}
		assert(stool == 2 && picked == 2 && used == 4 && !rapp);
		int also = 0;
		for (const WorldValueAlso &a : kWorldValueAlsos) also += a.game == monkey2 && a.room == 39 && a.object == 422 && a.kind == kWorldVerbUse && !a.with && a.reads == 458 && a.also == 0x8000 + 33;
		assert(also == 1);
		const WorldRowScene *scene = worldRowScene(monkey2, 39, 458);
		assert(scene && scene->waits == 207 && scene->unless == 0x8000 + 33 && !worldRowScene(monkey2, 39, 532));
		assert(worldKeptCount(monkey2, 532) && !worldKeptCount(monkey2, 458) && !worldKeptCount(0, 532));
		assert(worldKeptValue(monkey2, 532) && worldKeptValueAs(monkey2, 532, 4) == 4);
		assert(worldExportVersion("monkey2") >= 61);
		// (Its mug touchable on entering the bar, the contest not won.)
		int entryTouches = 0;
		for (const WorldEntryTouch &t : kWorldEntryTouches) entryTouches += t.game == monkey2 && t.room == 39 && t.thing == 391 && t.unless == 0x8000 + 33;
		assert(entryTouches == 1 && sizeof(kWorldEntryTouches) == sizeof(WorldEntryTouch));
		// (Its stool played with the mug carried, taken every way.)
		const WorldRowCarried *mug = worldRowCarried(monkey2, 39, 422, kWorldVerbUse);
		assert(mug && mug->things[0] == 391 && !mug->things[1] && !mug->actor && !mug->costume && !worldRowCarried(monkey2, 39, 391, kWorldVerbUse));
	}
	std::puts("PASS: from 0484 Monkey Island 2's bar stool by what the mug holds, its pieces of the map counted, its mug touchable on entering and taken by the stool, in the catalog");
	// (From 0392) One of a game's cast its game keeps at home
	// (kWorldCastHomes): the mansion's Green Tentacle (costume 14) in his room
	// (20), one of the mansion's cast there, a place of its map; nobody twice,
	// nor one who is a thing of a place too (kWorldCastThings).
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int maniac = -1, homes = 0;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "maniac")) maniac = g;
		for (const WorldCastHome &h : kWorldCastHomes) {
			assert(h.game >= 0 && h.game < games);
			bool cast = false, placed = false;
			for (const WorldCastGuest &c : kWorldCast) cast = cast || (c.game == h.game && c.room == h.room && c.guest.costume == h.costume);
			const WorldMap *map = worldMap(h.game);
			for (int r = 0; map && r < map->roomCount; ++r) placed = placed || map->rooms[r].room == h.room;
			assert(cast && placed);
			for (const WorldCastThing &t : kWorldCastThings) assert(t.game != h.game || t.costume != h.costume);
			for (const WorldCastHome &o : kWorldCastHomes) assert(&o == &h || o.game != h.game || o.costume != h.costume);
			homes += h.game == maniac && h.costume == 14 && h.room == 20;
		}
		assert(maniac == 10 && homes == 1 && sizeof(kWorldCastHomes) / sizeof(kWorldCastHomes[0]) == 1);
	}
	std::puts("PASS: the mansion's Green Tentacle kept at home in the catalog");
	// (From 0393) Zak's Lou's Loans (room 7): its six things sold by Pick up
	// as its entry's verb 17 (kWorldSoldThings), each read by a row of
	// kWorldValueReaders wanting the CashCard (18) carried too; the tool kit
	// (34) opened carried (kWorldCarriedNeed), its four things held by owner
	// 12 (kWorldHeldIns); the CashCard, those six and those four carried in
	// the answers of two (kWorldLateCarried); the Lotto (189) not sold so; no
	// other game's thing sold so. Version 34 on.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int zak = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "zak")) zak = g;
		assert(zak == 11);
		const int sold[6] = {34, 39, 40, 41, 43, 44};
		int rows = 0;
		for (const WorldSoldThing &t : kWorldSoldThings) { assert(t.game == zak && t.room == 7 && t.kind == kWorldVerbPickUp && t.verb == 17); ++rows; }
		assert(rows == 6);
		for (int k = 0; k < 6; ++k) {
			assert(worldSoldVerb(zak, 7, sold[k], kWorldVerbPickUp) == 17 && !worldSoldVerb(zak, 7, sold[k], kWorldVerbOpen) && !worldSoldVerb(zak, 1, sold[k], kWorldVerbPickUp));
			int readers = 0;
			for (const WorldValueReader &v : kWorldValueReaders)
				if (v.game == zak && v.room == 7 && v.object == sold[k] && v.kind == kWorldVerbPickUp) { assert(!v.with && worldValueAlsoCarried(v) == 18 && !v.reads && !v.kids && !v.marks); ++readers; }
			assert(readers == 1);
		}
		assert(!worldSoldVerb(zak, 7, 189, kWorldVerbPickUp) && !worldSoldVerb(zak - 1, 7, 34, kWorldVerbPickUp));
		int opened = 0;
		for (const WorldValueReader &v : kWorldValueReaders) if (v.game == zak && v.object == 34 && v.kind == kWorldVerbOpen) { assert(v.room == 7 && v.need == kWorldCarriedNeed && !v.with); ++opened; }
		int held = 0;
		for (const WorldHeldIn &h : kWorldHeldIns) { assert(h.game == zak && h.thing == 34 && h.first == 35 && h.last == 38 && h.owner == 12); ++held; }
		int late = 0;
		for (const WorldLateCarried &l : kWorldLateCarried)
			if (l.game == zak) { bool known = l.thing == 18 || (l.thing >= 35 && l.thing <= 38) || l.thing == 49 || l.thing == 53; for (int k = 0; k < 6; ++k) known = known || l.thing == sold[k]; assert(known); ++late; } // (from 0459 the lighter and room 13's log too)
		assert(opened == 1 && held == 1 && late == 13 && worldExportVersion("zak") >= 34);
	}
	std::puts("PASS: Zak's Lou's Loans in the catalog (its things sold with the CashCard, the tool kit's)");
	// (From 0394) Zak's Give: its sentence script 2 hands Give to a thing of
	// class 4 to its script 32, which plays that thing's entry 19 (the bus
	// driver, the squirrel); its people given to as actors. One row, of
	// version 35 on; the mansion none (its Give is pairPersonValued's).
	{
		using namespace WorldCatalog;
		int zak = -1, maniac = -1;
		for (int g = 0; g < (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0])); ++g) {
			if (sameId(kWorldGames[g].gameid, "zak")) zak = g;
			if (sameId(kWorldGames[g].gameid, "maniac")) maniac = g;
		}
		assert(zak == 11 && maniac >= 0 && worldHome(zak) && worldHome(maniac));
		const WorldGivesThrough *g = worldGivesThrough(zak);
		assert(g && g->game == zak && g->entry == 19 && g->cls == 4 && !worldGivesThrough(maniac) && worldExportVersion("zak") >= 35);
		bool wants = false;
		for (const WorldWantsSecond &w : kWorldWantsSecond) wants = wants || (w.game == zak && w.kind == kWorldVerbGive && !w.first && !w.last);
		assert(wants);
	}
	std::puts("PASS: Zak's Give in the catalog (to a thing of class 4 by its entry 19; never the mansion's)");
	// (From 0395) The plane's cabin played on the way: Zak's room 11, the
	// plane's inside, played (worldRidePlayed), the Shuttle Bug's cockpit
	// (room 30) and every other place not; Zak's export of version 36 or
	// later.
	{
		using namespace Scummverse::WorldCatalog;
		int zak = -1, played = 0;
		for (int g = 0; g < (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0])); ++g) if (sameId(kWorldGames[g].gameid, "zak")) zak = g;
		assert(zak == 11);
		const WorldRideScene *plane = worldRideInside(zak, kWorldRidePlane), *van = worldRideInside(zak, kWorldRideVan);
		assert(plane && plane->room == 11 && worldRidePlayed(zak, 11) && van && van->room == 30 && !worldRidePlayed(zak, 30));
		for (int g = 0; g < (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0])); ++g)
			for (int r = 0; r < 256; ++r) played += worldRidePlayed(g, r);
		assert(played == 1 && worldExportVersion("zak") >= 36);
	}
	std::puts("PASS: the plane's cabin played on the way (Zak's room 11 only; never the Shuttle Bug's cockpit)");
	// (From 0396) The cabin's stewardess and its peanuts: Zak's bathroom box
	// (room 11, box 1) switched by its door (246), the only such row; the
	// stewardess (actor 9) stood at the galley's 262 by bit 1575 alone; the
	// cushion, the galley, the bins and the tank answered by 248 (the bins
	// by 101 too, the tank by 1575 too), each of those values kept; the
	// galley turned on by its food (262 bare, else its need); the peanuts
	// (51) given by the cabin's entry, its bit 1475 plus Zak's 1 (a V2 bit
	// variable), Zak's only start row; Zak's export of version 37 or later.
	{
		using namespace Scummverse::WorldCatalog;
		const int zak = 11;
		int boxes = 0, stands = 0, starts = 0, readers = 0, bins = 0;
		for (const WorldDoorBox &d : kWorldDoorBoxes) if (d.game != 4) { ++boxes; assert(d.game == zak && ((d.room == 11 && d.box == 1 && d.door == 246) || ((d.room == 139 || d.room == 140) && d.box == 2 && d.door == 400) || (d.room == 5 && d.box == 14 && d.door == 162) /* (from 0641 the Society's) */ || (d.room == 133 && (d.box == 2 || d.box == 3) && d.door == 643) /* (from 0642 past Stonehenge's fence) */)); } // (from 0495 the Sphinx's legs' too) (from 0531 Fate of Atlantis's two: see its case)
		assert(boxes == 6 /* (from 0641 4; from 0642 6) */ && worldDoorBoxes(zak, 11) && !worldDoorBoxes(zak, 12) && !worldDoorBoxes(10, 11));
		for (const WorldValueStand &w : kWorldValueStands) { ++stands; assert(w.game == zak && w.room == 11 && w.var == 0x8000 + 1575 && w.value == 1 && w.actor == 9 && w.at == 262); }
		assert(stands == 1 && worldValueStand(zak, 11, 0x8000 + 1575, 1) && !worldValueStand(zak, 11, 0x8000 + 1575, 0) && !worldValueStand(zak, 11, 248, 1));
		for (const WorldStartThing &st : kWorldStartThings) if (st.game == zak) { ++starts; assert(st.room == 11 && st.object == 51 && st.entry == 0x8000 + 1475 + 1 && !st.before0308); }
		assert(starts == 1 && worldStartRows(zak) == 1 && worldStartBit(zak, 51) == 0);
		for (int var : {248, 0x8000 + 1575, 101}) assert(worldKeptValue(zak, var));
		bool cooks = false, line = false;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != zak || v.room != 11) continue;
			++readers;
			assert(v.reads == 248 && !v.later && !v.kids && !v.marks);
			const int also = worldValueAlso(v);
			if (v.object >= 249 && v.object <= 254) { ++bins; assert(v.kind == kWorldVerbOpen && also == 101); }
			else if (v.object == 50) assert(v.kind == kWorldVerbPickUp && also == 0x8000 + 1575);
			else assert(!also && (v.object == 48 || v.object == 260));
			if (v.object == 260 && v.kind == kWorldVerbTurnOn) { if (v.bare == 262 && !v.need) cooks = true; else if (v.need == 262 && !v.bare) line = cooks; }
		}
		assert(readers == 15 && bins == 6 && cooks && line && worldExportVersion("zak") >= 37);
	}
	std::puts("PASS: the plane's cabin's stewardess and its peanuts in the catalog (the bathroom's box by its door, her stand at the galley, the values she leaves, the peanuts by the cabin's entry)");
	// (From 0447) Seattle's tree and the blue crystal: Zak's 147 kept (the
	// squirrel fed: its Give through 268 reads it), the tree's loose bark
	// (room 12, 267) used with each of the things of class 2 a player can
	// carry but the guitar, reading 147; its door into the tree switched (a
	// door only while it shows); 21 used alone in the crystal's chamber (room
	// 129) carried (kWorldCarriedIns, reading none); the crystal picked up
	// with 298 shown, its 147 held (kWorldHeldStarts); nothing of the
	// mansion's.
	{
		using namespace WorldCatalog;
		const int zak = 11;
		assert(sameId(kWorldGames[zak].gameid, "zak") && worldKeptValue(zak, 147) && !worldKeptValue(0, 147));
		const int pried[] = {26, 29, 35, 38, 44, 52};
		int bark = 0, fed = 0, lit = 0, taken = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != zak || (v.room != 12 && v.room != 129)) continue;
			if (v.room == 12 && v.object == 267) {
				bool known = false;
				for (int t : pried) known = known || v.with == t;
				assert(known && v.kind == kWorldVerbUse && v.reads == 147 && !v.need && !v.bare && !v.later && !v.kids && !v.marks); ++bark;
			} else if (v.room == 12) { assert(v.object == 268 && v.kind == kWorldVerbGive && v.with == 51 && v.reads == 147 && !v.need); ++fed; }
			else if (v.object == 21) { assert(v.kind == kWorldVerbUse && !v.with && v.need == kWorldCarriedNeed && !v.reads && worldCarriedIn(zak, 129, 21, kWorldVerbUse)); ++lit; }
			else { assert(v.object == 55 && v.kind == kWorldVerbPickUp && v.need == 298 && !v.with && !v.reads && worldHeldStart(zak, 129, 55, kWorldVerbPickUp) == 147); ++taken; }
		}
		assert(bark == 6 && fed == 1 && lit == 1 && taken == 1 && !worldCarriedIn(zak, 2, 21, kWorldVerbUse) && !worldHeldStart(zak, 129, 55, kWorldVerbUse));
		const WorldLink *tree = worldLinkFrom(zak, 12, 267), *down = worldLinkFrom(zak, 13, 272);
		assert(tree && tree->target == 13 && tree->switched && down && !down->switched);
		int switched = 0;
		for (int g = 0; g < (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0])); ++g)
			for (int room = 1; room < 256; ++room) for (int o = 1; worldHome(g) && o < 800; ++o) { const WorldLink *l = worldLinkFrom(g, room, o); switched += l && l->room == room && l->object == o && l->switched; }
		assert(switched == 6 && worldExportVersion("zak") >= 38); // (from 0459 two: the crystal's chamber's door too; from 0495 six: the Sphinx's leg's secret entry and Mars's three doorways)
	}
	std::puts("PASS: Seattle's tree and the blue crystal in the catalog (147 kept, the bark pried loose by it, its door switched, 21 lighting the chamber, the crystal taken then)");
	// (From 0459) The fire inside Seattle's tree (room 13): Zak's 153 kept at
	// 1 to 4; the fireplace (273) used with the log 53, the branch (52) and
	// the lighter (49), and its Pick up, Push and Pull, reading 153; the
	// drawing (282) used with 25 reading it; the lighter and the log carried
	// late; the door into the crystal's chamber (281) switched, its way back
	// (room 129's 297) not; the other log (54) no row (147 at 2 not kept).
	{
		using namespace WorldCatalog;
		const int zak = 11;
		const WorldKeptValue *fire = nullptr;
		for (const WorldKeptValue &k : kWorldKeptValues) if (k.game == zak && k.var == 153) fire = &k;
		assert(fire && fire->values[0] == 1 && fire->values[1] == 2 && fire->values[2] == 3 && fire->values[3] == 4 && !fire->values[4] && !worldKeptValue(0, 153));
		int laid = 0, lines = 0, drawing = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != zak || v.room != 13) continue;
			assert(v.reads == 153 && !v.need && !v.bare && !v.powered && !v.later && !v.kids && !v.marks);
			if (v.object == 273 && v.kind == kWorldVerbUse) { assert(v.with == 53 || v.with == 52 || v.with == 49); ++laid; }
			else if (v.object == 273) { assert(!v.with && (v.kind == kWorldVerbPickUp || v.kind == kWorldVerbPush || v.kind == kWorldVerbPull)); ++lines; }
			else { assert(v.object == 282 && v.kind == kWorldVerbUse && v.with == 25); ++drawing; }
		}
		int late = 0;
		for (const WorldLateCarried &l : kWorldLateCarried) late += l.game == zak && (l.thing == 49 || l.thing == 53 || l.thing == 54 || l.thing == 25);
		const WorldLink *door = worldLinkFrom(zak, 13, 281), *back = worldLinkFrom(zak, 129, 297);
		assert(laid == 3 && lines == 3 && drawing == 1 && late == 2 && door && door->target == 129 && door->switched && back && !back->switched && worldExportVersion("zak") >= 39);
	}
	std::puts("PASS: the fire inside Seattle's tree in the catalog (153 kept, laid and lit by its rows, the drawing lit by it, the chamber's door switched)");
	// (From 0460) The crystals' map and the yellow crystal's trips: Zak's 193
	// and 194 kept at 1 and 2, bit 1456 at 1, the crystal's charge (its state
	// bit 4, kWorldThingCharged) at 1, of nobody else's; the crayons (25, room
	// 2) used with the torn wallpaper (17) and the phone bill (15, room 1),
	// either way round, reading 1456; the crystal (81) Zak's only, never from
	// room 19, charged, by the wallpaper's 193 then the bill's 194; its five
	// places, each one of Zak's places other than where it is used from and
	// its thing there as room 29's code names it, Mars only at 2, every one
	// a list request below the sandbox's game requests; version 40.
	{
		using namespace WorldCatalog;
		const int zak = 11, charged = kWorldThingCharged + 81;
		assert(worldKeptValue(zak, 193) && worldKeptValue(zak, 194) && worldKeptValue(zak, 0x8000 + 1456) && worldKeptValue(zak, charged) && !worldKeptValue(0, charged));
		for (const WorldKeptValue &k : kWorldKeptValues) {
			if (k.game != zak || (k.var != 193 && k.var != 194 && k.var != 0x8000 + 1456 && k.var != charged)) continue;
			const bool map = k.var == 193 || k.var == 194;
			assert(k.values[0] == 1 && k.values[1] == (map ? 2 : 0) && !k.values[2]);
		}
		const WorldThingState *st = worldThingState(zak, charged);
		assert(st && st->object == 81 && !worldThingState(zak, charged + 1) && !worldThingState(0, charged) && !worldThingState(zak, kWorldThingPicture + 81) && !worldThingOwner(zak, charged));
		assert(kWorldThingCharged > kWorldThingPicture + 0x3FF && kWorldThingCharged + 0x3FF < kWorldPieceValue && !worldPictureValue(zak, charged));
		int drawn = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != zak || v.reads != 0x8000 + 1456) continue;
			const bool crayons = v.room == 2 && v.object == 25 && (v.with == 17 || v.with == 15);
			const bool maps = v.room == 1 && (v.object == 17 || v.object == 15) && v.with == 25;
			assert((crayons || maps) && v.kind == kWorldVerbUse && !v.need && !v.bare && !v.later && !v.kids && !v.marks); ++drawn;
		}
		assert(drawn == 4);
		const WorldTripThing *t = worldTripThing(zak, 81);
		assert(t && t->actor == 1 && t->notFrom == 19 && t->charged == charged && t->maps[0] == 17 && t->reads[0] == 193 && t->maps[1] == 15 && t->reads[1] == 194 && !worldTripThing(zak, 55) && !worldTripThing(0, 81));
		const int rooms[] = {129, 130, 137, 25, 193}, at[] = {309, 309, 632, 437, 296};
		assert(kWorldTripPlaceCount == 5 && kWorldTripPlaceCount <= 10 && kWorldSandboxTripRequest + 10 <= kWorldSandboxGameRequest && kWorldSandboxTripRequest > kWorldSandboxStayRequest);
		const WorldMap *map = worldMap(zak);
		for (int i = 0; i < kWorldTripPlaceCount; ++i) {
			const WorldTripPlace &p = kWorldTripPlaces[i];
			bool place = false;
			for (int r = 0; map && r < map->roomCount; ++r) place = place || map->rooms[r].room == p.room;
			assert(p.game == zak && p.thing == 81 && p.room == rooms[i] && p.arrival == at[i] && p.value == (p.room == 193 ? 2 : 1) && place && p.label && *p.label && p.room != t->notFrom);
		}
		assert(worldExportVersion("zak") >= 40);
	}
	std::puts("PASS: the crystals' map and the yellow crystal's trips in the catalog (193 and 194 kept at 1 and 2, the crayons' rows reading bit 1456, its charge kept, Zak only, never from room 19, five places at their things, Mars at 2)");
	// (From 0475) The markings: Zak's grid screen (room 48, 672 to 695), its
	// patterns from global script 48 (53, 33 of them); the values (three
	// patterns, three drawings) apart from every other range; Mars's two and
	// Egypt's one read, Mexico's, the Sphinx's legs' (both) and Mars's
	// chamber's drawn with the crayons, each pattern its game's for there,
	// Mexico's only while 307 is in its picture 0; a match's things;
	// version 41.
	{
		using namespace WorldCatalog;
		const int zak = 11;
		const WorldMarkings *m = worldMarkings(zak);
		assert(m && m->screen == 48 && m->first == 672 && m->count == 24 && m->script == 48 && m->var == 53 && m->patterns == 33 && !worldMarkings(0));
		assert(worldMarkingsScreen(zak, 48) && !worldMarkingsScreen(zak, 14) && !worldMarkingsScreen(0, 48));
		assert(worldMarksValue(zak, kWorldMarksValue) && worldMarksValue(zak, kWorldMarksValue + 5) && !worldMarksValue(zak, kWorldMarksValue + 6) && !worldMarksValue(0, kWorldMarksValue));
		assert(kWorldMarksValue > kWorldThingCharged + 0x3FF && kWorldMarksValue + 5 < kWorldPieceValue && !worldKeptValue(zak, kWorldMarksValue));
		int reads = 0, draws = 0;
		for (const WorldMarked &r : kWorldMarkeds) {
			assert(r.game == zak);
			if (r.kind == kWorldVerbRead) {
				assert(!r.with && r.slot < 0 && !r.need && r.pattern == (r.room == 34 ? 0 : r.room == 32 ? 1 : 2) && (r.room != 152 || r.object == 310)); ++reads;
			} else {
				assert(r.kind == kWorldVerbUse && r.with == 25 && r.pattern == r.slot + (r.slot == 0 ? 1 : r.slot == 1 ? -1 : 0) && (r.room == 130) == (r.need == 307) && !r.needPicture); ++draws;
			}
		}
		assert(reads == 3 && draws == 4 && worldMarked(zak, 140, 399, kWorldVerbUse, 25) && !worldMarked(zak, 140, 399, kWorldVerbUse, 26) && worldMarked(zak, 34, 541, kWorldVerbRead, 0));
		int opens = 0;
		for (const WorldMarkedOpen &o : kWorldMarkedOpens) { assert(o.game == zak && (o.room == 130 || o.room == 139 || o.room == 140 || o.room == 193) && o.touch >= 1 && o.touch <= 2); ++opens; }
		assert(opens == 14 && worldExportVersion("zak") >= 41); // (from 0495 Mars's seven too)
	}
	std::puts("PASS: the markings in the catalog (room 48's grid, script 48's 33 patterns, three read and four drawn on, a match's things)");
	// (From 0495) The markings' matches' ways: the Sphinx's legs (rooms 139
	// and 140) exported with their cover (402) hidden and their box 2 on,
	// the box walkable by the secret entry (400) shown, which at 140 is a
	// door into the maze (207) only while shown; Mars's chamber (193): its
	// match shows its doorways (300, 302, 304), each a door only while
	// shown, its shut doors and markings (293) untouchable; Mexico's shard
	// (130, 56) picked up by 307; version 42.
	{
		using namespace WorldCatalog;
		const int zak = 11;
		int covers = 0, boxes = 0, mars = 0, doorways = 0, shard = 0;
		for (const WorldPresetState &p : kWorldPresetStates) if (p.game == zak) { assert((p.room == 139 || p.room == 140) && p.object == 402 && p.state == 0); ++covers; }
		for (const WorldPresetBox &p : kWorldPresetBoxes) if (p.game == zak && p.room != 5 && p.room != 133) { assert((p.room == 139 || p.room == 140) && p.box == 2 && p.flags == 0); ++boxes; } // (from 0641 room 5's its own, from 0642 room 133's: see below)
		assert(covers == 2 && boxes == 2 && worldStagedRoom(zak, 139) && worldStagedRoom(zak, 140) && !worldStagedRoom(zak, 22) && !worldStagedRoom(zak, 193));
		for (const WorldMarkedOpen &o : kWorldMarkedOpens) {
			if (o.room != 193) continue;
			++mars;
			if (o.object == 300 || o.object == 302 || o.object == 304) { assert(o.picture == 1 && o.touch == 1); ++doorways; }
			else assert(o.picture == -1 && o.touch == 2 && (o.object == 299 || o.object == 301 || o.object == 303 || o.object == 293));
		}
		assert(mars == 7 && doorways == 3);
		const int ways[][3] = {{140, 400, 207}, {193, 300, 202}, {193, 302, 199}, {193, 304, 204}};
		for (const auto &w : ways) { const WorldLink *l = worldLinkFrom(zak, w[0], w[1]); assert(l && l->room == w[0] && l->object == w[1] && l->target == w[2] && l->switched); }
		const WorldLink *leg = worldLinkFrom(zak, 139, 398), *maze = worldLinkFrom(zak, 207, 403);
		assert(leg && !leg->switched && maze && maze->target == 140 && !maze->switched);
		for (const WorldValueReader &v : kWorldValueReaders) if (v.game == zak && v.room == 130) { assert(v.object == 56 && v.kind == kWorldVerbPickUp && !v.with && v.need == 307 && !v.reads && !v.bare); ++shard; }
		assert(shard == 1 && !worldHeldStart(zak, 130, 56, kWorldVerbPickUp) && worldExportVersion("zak") >= 42);
	}
	std::puts("PASS: the markings' matches' ways in the catalog (the Sphinx's legs' cover hidden, box 2 by the secret entry, a door while shown; Mars's doorways; Mexico's shard by 307)");
	// (From 0304) Monkey Island 2's money's way in: the rat trapped in the
	// laundry's box and put in the Bloody Lip's soup. A thing put back where
	// its game lays it (kWorldPutBacks) is a thing of its place; one carried
	// though only an answer after its answers of two gives it
	// (kWorldLateCarried) once each, of a later game; a picture past 1 its
	// rows are played from too (kWorldPastPictures) past 1, a thing once,
	// with a row of it; a value a place holds while a thing lies there
	// (kWorldLyingValues) no value kept, its thing one put back there. Monkey
	// Island 2's rows: the box (131) from its picture 2, the stick, string
	// and cheese laid there, the string pulled with the cheese there (the rat
	// at it, 165) and without, the box opened and the rat picked up by the
	// rat trapped (135's class 6, kept), the rat in the soup (bit 74); the
	// rat and the cook gone so, the rat while carried; the kitchen arrived at
	// with the job offered (bit 94).
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		for (const WorldLateCarried &l : kWorldLateCarried) {
			assert(l.game >= 0 && l.game < games && (!worldHome(l.game) || sameId(kWorldGames[l.game].gameid, "zak")) && l.thing > 0 && l.thing < kWorldPersonThing); // (from 0393 Zak's too)
			int same = 0;
			for (const WorldLateCarried &o : kWorldLateCarried) same += o.game == l.game && o.thing == l.thing;
			assert(same == 1);
		}
		for (const WorldPastPicture &p : kWorldPastPictures) {
			// (From 0465 a thing's rows here each its own picture, in turn.)
			int nth = 0;
			while (worldPastPictureAt(p.game, p.room, p.object, nth) && worldPastPictureAt(p.game, p.room, p.object, nth) != p.picture) ++nth;
			assert(p.game >= 0 && p.game < games && !worldHome(p.game) && p.picture > 1 && p.picture < 256 && worldPastPictureAt(p.game, p.room, p.object, nth) == p.picture);
			for (int k = 0; k < nth; ++k) assert(worldPastPictureAt(p.game, p.room, p.object, k) != p.picture);
			int rows = 0;
			for (const WorldValueReader &v : kWorldValueReaders) rows += v.game == p.game && v.room == p.room && v.object == p.object;
			assert(rows > 0);
		}
		assert(!worldPastPicture(1, 14, 130) && !worldPastPicture(0, 14, 131));
		for (const WorldLyingValue &l : kWorldLyingValues)
			assert(l.game >= 0 && l.game < games && !worldHome(l.game) && worldPutBack(l.game, l.room, l.object) && l.var > 0 && !worldKeptValue(l.game, l.var) && l.value && l.picture >= 0);
		auto row = [](int room, int object, int kind, int with, int need, int reads) {
			int n = 0;
			for (const WorldValueReader &v : kWorldValueReaders)
				n += v.game == 1 && v.room == room && v.object == object && v.kind == kind && v.with == with && v.need == need && v.reads == reads && !v.bare && !v.later;
			return n;
		};
		const int trapped = kWorldClassValue + 2;
		const WorldKeptClass *rat = worldKeptClass(1, trapped);
		assert(rat && rat->object == 135 && rat->cls == 6 && worldKeptValue(1, trapped) && worldKeptValueAs(1, trapped, 1) == 1 && worldKeptValueAs(1, trapped, 2) == -1);
		assert(row(14, 131, kWorldVerbUse, 133, 0, 0) == 1 && row(14, 131, kWorldVerbUse, 132, 0, 0) == 1 && row(14, 131, kWorldVerbClose, 0, 133, 0) == 1 && row(14, 133, kWorldVerbUse, 134, 0, 0) == 1);
		assert(row(14, 134, kWorldVerbPull, 0, 132, 0) == 1 && row(14, 134, kWorldVerbPull, 0, 0, 0) == 1 && row(14, 131, kWorldVerbOpen, 0, 0, trapped) == 1 && row(14, 135, kWorldVerbPickUp, 0, 0, trapped) == 1);
		assert(row(11, 96, kWorldVerbUse, 135, 0, 0x8000 + 74) == 1 && worldKeptValue(1, 0x8000 + 74) && !worldKeptValue(0, 0x8000 + 74));
		// (The string pulled with the cheese there first, as its rows are looked
		// up in turn: the rat at it.)
		int withCheese = -1, without = -1, n = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game == 1 && v.room == 14 && v.object == 134 && v.kind == kWorldVerbPull) { if (v.need == 132) withCheese = n; else without = n; }
			++n;
		}
		assert(withCheese >= 0 && without > withCheese);
		assert(worldPastPicture(1, 14, 131) == 2 && worldPutBack(1, 14, 132) && worldPutBack(1, 14, 133) && worldPutBack(1, 14, 134) && !worldPutBack(1, 14, 135) && worldPutBack(0, 41, 331));
		bool cheese = false, ratCarried = false, lying = false;
		for (const WorldLateCarried &l : kWorldLateCarried) { cheese = cheese || (l.game == 1 && l.thing == 132); ratCarried = ratCarried || (l.game == 1 && l.thing == 135); }
		for (const WorldLyingValue &l : kWorldLyingValues) lying = lying || (l.game == 1 && l.room == 14 && l.object == 132 && l.picture == 1 && l.var == 165 && l.value == 1);
		assert(cheese && ratCarried && lying);
		int gone = 0, posted = 0;
		for (const WorldCastGone &c : kWorldCastGones) gone += c.game == 1 && ((c.costume == 73 && (c.var == trapped || c.var == 0x8000 + 74)) || (c.costume == 29 && c.var == 0x8000 + 71));
		for (const WorldCastThing &c : kWorldCastThings) posted += c.game == 1 && c.costume == 73 && c.room == 14 && c.object == 135;
		bool ratCast = false, cook = false;
		for (const WorldCastGuest &c : kWorldCast) { ratCast = ratCast || (c.game == 1 && c.room == 14 && c.guest.costume == 73); cook = cook || (c.game == 1 && c.room == 9 && c.guest.costume == 29); }
		assert(gone == 3 && posted == 1 && ratCast && cook);
		const WorldValueArrival *kitchen = worldValueArrival(1, 11);
		assert(kitchen && kitchen->var == 0x8000 + 94 && kitchen->first == 1 && kitchen->last == 1 && !kitchen->need && worldKeptValue(1, 0x8000 + 94) && worldExportVersion("monkey2") >= 40);
	}
	std::puts("PASS: things put back where their game lays them, carried though given late, played from a picture past 1, a place's value while a thing lies there (Monkey Island 2's rat trap and soup in the catalog)");
	// (From 0305) A class kept as its negative (kWorldKeptClasses): one its
	// game starts the thing with, kept as 1 while the thing is without it, so
	// that 0 is the thing as its game starts it; a class given as itself kept
	// as 1 while the thing has it, as before. The Last Crusade's rows: Henry's
	// house's table cloth (room 7, 134) pulled or picked up with its plant
	// (131) moved, the sticky tape (133) made the small key at Indy's
	// office's jar (room 2, 71) and the chest (135) unlocked with it by the
	// tape's class 6, the chest opened by its own class 6 taken (kept as its
	// negative), Venice's wine bottle (room 15, 203) looked at and picked up
	// by its class 6, carried late; its export's version 32 on.
	{
		using namespace WorldCatalog;
		int indy3 = -1;
		for (int g = 0; g < (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0])); ++g) if (sameId(kWorldGames[g].gameid, "indy3")) indy3 = g;
		assert(indy3 >= 0);
		const int key = kWorldClassValue + 3, unlocked = kWorldClassValue + 4, bottle = kWorldClassValue + 5;
		const WorldKeptClass *tape = worldKeptClass(indy3, key), *chest = worldKeptClass(indy3, unlocked), *wine = worldKeptClass(indy3, bottle);
		assert(tape && tape->object == 133 && tape->cls == 6 && chest && chest->object == 135 && chest->cls == -6 && wine && wine->object == 203 && wine->cls == 6);
		assert(worldKeptClassNumber(*tape) == 6 && worldKeptClassNumber(*chest) == 6 && !worldKeptClass(1, key) && !worldKeptClass(indy3, kWorldClassValue + 2));
		// (Read and written so: as itself, 1 while it has it; as its negative, 1
		// while it is without it; either way back as it was.)
		assert(worldKeptClassHas(*tape, 1) && !worldKeptClassHas(*tape, 0) && worldKeptClassValue(*tape, true) == 1 && worldKeptClassValue(*tape, false) == 0);
		assert(!worldKeptClassHas(*chest, 1) && worldKeptClassHas(*chest, 0) && worldKeptClassValue(*chest, true) == 0 && worldKeptClassValue(*chest, false) == 1);
		for (const WorldKeptClass &c : kWorldKeptClasses)
			for (int value = 0; value < 2; ++value) assert(worldKeptClassValue(c, worldKeptClassHas(c, value)) == value);
		for (int var : {key, unlocked, bottle}) assert(worldKeptValue(indy3, var) && worldKeptValueAs(indy3, var, 1) == 1 && worldKeptValueAs(indy3, var, 0) == 0 && worldKeptValueAs(indy3, var, 2) == -1);
		auto row = [&](int room, int object, int kind, int with, int need, int reads) {
			int n = 0;
			for (const WorldValueReader &v : kWorldValueReaders)
				n += v.game == indy3 && v.room == room && v.object == object && v.kind == kind && v.with == with && v.need == need && v.reads == reads && !v.bare && !v.later && !v.powered && !v.kids && !v.marks;
			return n;
		};
		assert(row(7, 134, kWorldVerbPull, 0, 131, 0) == 1 && row(7, 134, kWorldVerbPickUp, 0, 131, 0) == 1);
		assert(row(2, 71, kWorldVerbUse, 133, 0, key) == 1 && row(7, 135, kWorldVerbUse, 133, 0, key) == 1 && row(7, 135, kWorldVerbOpen, 0, 0, unlocked) == 1);
		assert(row(15, 203, kWorldVerbLook, 0, 0, bottle) == 1 && row(15, 203, kWorldVerbPickUp, 0, 0, bottle) == 1);
		assert(row(15, 204, kWorldVerbUse, 133, 0, key) == 1 && row(1, 24, kWorldVerbUse, 133, 0, key) == 1 && row(55, 707, kWorldVerbUse, 133, 0, key) == 1);
		int rows = 0;
		for (const WorldValueReader &v : kWorldValueReaders) rows += v.game == indy3;
		bool carried = false;
		for (const WorldLateCarried &l : kWorldLateCarried) carried = carried || (l.game == indy3 && l.thing == 203);
		assert(rows == 10 + 45 + 5 + 8 + 12 + 2 + 6 + 15 + 4 + 2 + 4 + 3 + 1 + 2 /* (from 0570 room 142's 350 and room 164's 513, the marks) */ && carried && worldExportVersion("indy3") >= 32); // (from 0333 the library's slabs and the catacombs' plug too; from 0338 the doors' own, the brick, the fountains and the torch; from 0340 the diary, the window, the shield and the manhole; from 0358 the uniform and the stamping machine; from 0373 Indy's own clothes, the uniform 406 twice, the hook, its key and pass 337 stamped; from 0374 the cells' doors, five a cell; from 0375 the alarm's 466 and 467; from 0377 room 25's door and fireplace; from 0410 room 77's gate, twice, and motorcycle, twice; from 0440 room 40's radio, three; from 0455 room 39's 584)
	}
	std::puts("PASS: a class kept as its negative (one its game starts the thing with, taken), the Last Crusade's Henry's house and wine bottle in the catalog");
	// (From 0333) The Last Crusade's Venice: its places' things listed with
	// the one played there (kWorldEntriesWithPlayed), its game's alone; each
	// library slab (rooms 179 to 183, 253 to 261) a row of two with the metal
	// post (272) while the diary (68) is carried (kWorldAlsoCarried), reading
	// no value, and no door; the pit (19) a place only an answer reaches, no
	// story place; the whip (202) given by the piazza's entry by its owner
	// (kWorldEntryOwned), its game's only row, bit 0; the catacombs' wooden
	// plug (room 61, 749) by its class 6 (kept as itself) read by the hook
	// (676) and the whip used with it, its Look, Pick up and Pull; its
	// export's version 33 on.
	{
		using namespace WorldCatalog;
		int indy3 = -1;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "indy3")) indy3 = g;
		assert(indy3 >= 0 && worldEntryWithPlayed(indy3));
		for (int g = 0; g < games; ++g) assert(g == indy3 || !worldEntryWithPlayed(g));
		int slabs = 0, others = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != indy3 || v.room < 179 || v.room > 183 || v.object == 68 || v.object == 250) continue; // (from 0340 the diary's and the window's rows too: see below)
			const bool slab = v.object >= 253 && v.object <= 261 && v.kind == kWorldVerbUse && v.with == 272 && worldValueAlsoCarried(v) == 68 && !v.reads &&
				!v.bare && !v.later && !v.powered && !v.kids && !v.marks && worldValueNeed(v) == kWorldAlsoCarried + 68;
			slabs += slab; others += !slab;
			assert(!worldLinkFrom(indy3, v.room, v.object));
		}
		assert(slabs == 45 && !others);
		for (int room = 179; room <= 183; ++room)
			for (int slab = 253; slab <= 261; ++slab) {
				int n = 0;
				for (const WorldValueReader &v : kWorldValueReaders) n += v.game == indy3 && v.room == room && v.object == slab && v.with == 272;
				assert(n == 1);
			}
		int pits = 0;
		for (const WorldAnswerPlace &p : kWorldAnswerPlaces) {
			pits += p.game == indy3 && p.room == 19 && p.from >= 179 && p.from <= 183 && p.back == 272 && p.backRoom >= 179 && p.backRoom <= 183;
			for (const WorldStoryPlace &q : kWorldStoryPlaces) assert(q.game != p.game || q.room != p.room);
		}
		assert(pits == 1 && worldNoWayBackInto(indy3, 19) && !worldNoWayBackInto(indy3, 180)); // (from 0338 none back into the pit)
		const WorldStartThing *whip = worldStartThing(indy3, 202);
		int rows = 0;
		for (const WorldStartThing &st : kWorldStartThings) rows += st.game == indy3;
		assert(whip && whip->room == 15 && whip->entry == kWorldEntryOwned && !whip->before0308 && rows == 2 && worldStartBit(indy3, 202) == 0 && worldStartRows(indy3) == 3); // (from 0442 Henry's coins its second row, kWorldSwitches)
		assert(kWorldEntryOwned < 0 && worldStartGivenValue(indy3, kWorldStartGivenRows));
		const int plug = kWorldClassValue + 19;
		const WorldKeptClass *hooked = worldKeptClass(indy3, plug);
		assert(hooked && hooked->object == 749 && hooked->cls == 6 && worldKeptClassNumber(*hooked) == 6 && !worldKeptClass(indy3 + 1, plug));
		assert(worldKeptValue(indy3, plug) && worldKeptValueAs(indy3, plug, 1) == 1 && worldKeptValueAs(indy3, plug, 2) == -1);
		int reads = 0, hookRow = 0, whipRow = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != indy3 || v.reads != plug) continue;
			assert(v.room == 61 && v.object == 749 && !v.need && !v.bare && !v.later && !v.powered && !v.kids && !v.marks);
			++reads; hookRow += v.kind == kWorldVerbUse && v.with == 676; whipRow += v.kind == kWorldVerbUse && v.with == 202;
		}
		assert(reads == 5 && hookRow == 1 && whipRow == 1 && worldExportVersion("indy3") >= 33);
	}
	std::puts("PASS: the Last Crusade's Venice in the catalog: its places' things listed with the one played there, the library's slabs used with the post and the diary, no doors, the pit an answer's place, the whip given by the piazza by its owner, the catacombs' plug by its hook");
	// (From 0338) The Last Crusade's catacombs and castle. The water level
	// (118) kept at 1 and 2, turned from 1 to 2 as room 61 is left by its
	// door 757 (kWorldLeftValues: global script 51), read by room 61's gap's
	// own walk (758) and by room 47's 638, a way into room 56 at 709 at 2, a
	// place with its own way back (kWorldValueWays, a game of no talks); room
	// 61 arrived at with it at 2 (kWorldValueArrivals), every thing its entry
	// draws listed (`drawn`, its row alone). The guard's captures (132) kept
	// and only added to (kWorldKeptCounts), read by the pit's hole's own walk
	// (278), a door of its map onto the piazza, played a while in reading
	// room 180 (kWorldAwayAnswers) with the slab last broken (kWorldRowVars:
	// 133, 119 and bit 1495, its row's alone). The castle's brick (room 13,
	// 164) with the whip, a row of no value of kWorldLedges. The bottle's
	// water (203's class 10) and the torch's mud washed (669's class 6, as
	// its negative), kept: the three fountains and the torch used with the
	// bottle reading the water (the torch its wine too, kWorldValueAlsos), the
	// torch's own pull (kWorldDoorVerbs, a door of its map) the mud; its
	// export's version 34 on.
	{
		using namespace WorldCatalog;
		int indy3 = -1;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "indy3")) indy3 = g;
		assert(indy3 >= 0 && worldExportVersion("indy3") >= 34); // (from 0349 a game of talks too)
		const int water = 118, captures = 132, filled = kWorldClassValue + 21, washed = kWorldClassValue + 22, wine = kWorldClassValue + 5;
		for (int v : {1, 2}) assert(worldKeptValueAs(indy3, water, v) == v && worldKeptValueAs(indy3, captures, v) == v);
		assert(worldKeptValueAs(indy3, water, 3) == -1 && worldKeptCount(indy3, captures) && !worldKeptCount(indy3, water));
		int left = 0;
		for (const WorldLeftValue &l : kWorldLeftValues) {
			assert(l.game >= 0 && l.game < games && worldKeptValueAs(l.game, l.var, l.value) == l.value && worldKeptValueAs(l.game, l.var, l.to) == l.to && l.value != l.to && l.value);
			assert(worldLinkFrom(l.game, l.room, l.door) && l.script > 0);
			left += l.game == indy3 && l.room == 61 && l.var == water && l.value == 1 && l.to == 2 && l.door == 757 && l.script == 51;
		}
		assert(left == 1);
		auto reads = [&](int room, int object, int kind, int with, int var) {
			int n = 0;
			for (const WorldValueReader &v : kWorldValueReaders)
				n += v.game == indy3 && v.room == room && v.object == object && v.kind == kind && v.with == with && v.reads == var && !v.need && !v.bare && !v.later && !v.powered && !v.kids && !v.marks;
			return n;
		};
		assert(reads(61, 758, kWorldVerbWalk, 0, water) == 1 && reads(19, 278, kWorldVerbWalk, 0, captures) == 1 && reads(51, 669, kWorldVerbPull, 0, washed) == 1);
		for (int door : {758, 278, 669}) {
			const int room = door == 758 ? 61 : door == 278 ? 19 : 51;
			assert(worldLinkFrom(indy3, room, door) && worldDoorVerb(indy3, room, door) == (door == 669 ? kWorldVerbPull : kWorldVerbWalk));
		}
		assert(worldDoorVerb(indy3, 51, 671) == kWorldVerbWalk && worldDoorVerb(indy3 + 1, 51, 669) == kWorldVerbWalk);
		const WorldValueWay *down = nullptr;
		for (const WorldValueWay &w : kWorldValueWays) if (w.game == indy3) { assert(!down); down = &w; }
		assert(down && down->room == 47 && down->door == 638 && down->to == 56 && down->arrival == 709 && down->var == water && down->value == 2 && down->needs[0] == water && down->at[0] == 2 && !down->needs[1]);
		assert(worldLinkFrom(indy3, 47, 638)->target == 55 && worldLinkFrom(indy3, 56, 709)->target == 47 && !worldNoWayBackInto(indy3, 56));
		const WorldValueArrival *dry = worldValueArrival(indy3, 61);
		assert(dry && dry->var == water && dry->first == 2 && dry->last == 2 && dry->drawn && !dry->need && !dry->wade);
		for (const WorldValueArrival &w : kWorldValueArrivals) assert(!w.drawn || &w == dry);
		const WorldAwayAnswer *capture = worldAwayAnswer(indy3, 19, 278, kWorldVerbWalk, 0);
		assert(capture && capture->away == 180);
		int rowVars = 0;
		for (const WorldRowVar &r : kWorldRowVars) {
			if (r.room != 19) continue; // (from 0374 the cells' own: see below)
			assert(reads(r.room, r.object, r.kind, 0, captures) == 1 && r.game == indy3);
			rowVars += (r.var == 133 && r.value == 180) || (r.var == 119 && r.value == 253) || (r.var == 0x8000 + 1495 && !r.value);
		}
		assert(rowVars == 3 && (int)(sizeof(kWorldRowVars) / sizeof(kWorldRowVars[0])) >= 3 + 18 + 11 + 1 + 12); // (from 0374 six a cell; from 0478 Full Throttle's gorge's path and cave ramp; from 0489 its ways into and out of the cave; from 0490 its way to the mine road; from 0525 that way with the cave's lever pulled; from 0526 room 51's road out and the three ways back; from 0532 the mansion's microwave; from 0633 Full Throttle's room 61's kick, 12)
		int ledges = 0;
		for (const WorldLedge &l : kWorldLedges) {
			ledges += l.game == indy3 && l.room == 13 && l.object == 164 && l.kind == kWorldVerbUse && l.with == 202;
			assert(reads(l.room, l.object, l.kind, l.with, 0) == 1 && worldLedge(l.game, l.room, l.object, l.kind, l.with) && !worldLedge(l.game, l.room, l.object, l.kind, 0));
		}
		assert(ledges == 1 && (int)(sizeof(kWorldLedges) / sizeof(kWorldLedges[0])) == 1);
		const WorldKeptClass *bottle = worldKeptClass(indy3, filled), *torch = worldKeptClass(indy3, washed);
		assert(bottle && bottle->object == 203 && bottle->cls == 10 && torch && torch->object == 669 && torch->cls == -6 && worldKeptValue(indy3, filled) && worldKeptValue(indy3, washed));
		assert(reads(15, 204, kWorldVerbUse, 203, filled) == 1 && reads(1, 24, kWorldVerbUse, 203, filled) == 1 && reads(55, 707, kWorldVerbUse, 203, filled) == 1 && reads(51, 669, kWorldVerbUse, 203, filled) == 1);
		for (const WorldValueReader &v : kWorldValueReaders)
			if (v.game == indy3 && v.room == 51 && v.object == 669 && v.kind == kWorldVerbUse) assert(worldValueAlso(v) == wine);
	}
	std::puts("PASS: the Last Crusade's catacombs and castle in the catalog: the water level kept, turned as room 61 is left, read by its gap and by room 47's way down; the guard's captures counted, read by the pit's hole; the brick's swing within its place; the bottle's water and the torch's mud");
	// (From 0340) The Last Crusade's diary's page and the way to Brunwald.
	// A thing carried used in another place than it lies in
	// (kWorldCarriedIns): each a row of kWorldCarriedNeed there, of no `with`,
	// reading a value kept, its screen no place of its map: the diary (68)
	// opened in each reading room (179 to 183) by its name (bit 1503), its
	// page room 75, each window (250) looked at by the page seen (bit 1501);
	// the knight's tomb (room 58, 718) looked at in its picture 1 (723),
	// played a while in room 78 (kWorldAwayAnswers), reading the shield seen
	// (bit 1511), which the catacombs' manhole's own walk (room 53, 679, a
	// door of its map) reads; its export's version 35 on.
	{
		using namespace WorldCatalog;
		int indy3 = -1;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "indy3")) indy3 = g;
		assert(indy3 >= 0 && worldExportVersion("indy3") >= 35);
		const int named = 0x8000 + 1503, seen = 0x8000 + 1501, shield = 0x8000 + 1511;
		for (int var : {named, seen, shield}) assert(worldKeptValueAs(indy3, var, 1) == 1 && worldKeptValueAs(indy3, var, 2) == -1);
		auto rows = [&](int room, int object, int kind, int need, int reads) {
			int n = 0;
			for (const WorldValueReader &v : kWorldValueReaders)
				n += v.game == indy3 && v.room == room && v.object == object && v.kind == kind && !v.with && v.need == need && v.reads == reads && !v.bare && !v.later && !v.powered && !v.kids && !v.marks;
			return n;
		};
		int pages = 0;
		for (const WorldCarriedIn &c : kWorldCarriedIns) {
			assert(c.game >= 0 && c.game < games && worldCarriedIn(c.game, c.room, c.object, c.kind) == &c && !worldCarriedIn(c.game, c.room, c.object, c.kind + 1));
			assert(!c.screen || (worldCarriedInScreen(c.game, c.screen) && !worldLinkFrom(c.game, c.screen, 0) && worldRoomKind(c.game, c.screen) < 0));
			int n = 0;
			for (const WorldValueReader &v : kWorldValueReaders) n += v.game == c.game && v.room == c.room && v.object == c.object && v.kind == c.kind && !v.with && v.need == kWorldCarriedNeed && (v.reads || worldHome(c.game)); // (from 0447 Zak's reads none)
			assert(n == 1);
			pages += c.game == indy3 && c.room >= 179 && c.room <= 183 && c.object == 68 && c.kind == kWorldVerbOpen && c.screen == 75;
		}
		assert(pages == 5 && (int)(sizeof(kWorldCarriedIns) / sizeof(kWorldCarriedIns[0])) == 6 && !worldCarriedInScreen(indy3, 78) && !worldCarriedIn(indy3, 2, 68, kWorldVerbOpen));
		for (int room = 179; room <= 183; ++room) {
			assert(rows(room, 68, kWorldVerbOpen, kWorldCarriedNeed, named) == 1 && rows(room, 250, kWorldVerbLook, 0, seen) == 1);
			const WorldAwayAnswer *page = worldAwayAnswer(indy3, room, 68, kWorldVerbOpen, 0);
			assert(page && page->away == 75);
		}
		const WorldAwayAnswer *tomb = worldAwayAnswer(indy3, 58, 718, kWorldVerbLook, 0);
		assert(rows(58, 718, kWorldVerbLook, 723, shield) == 1 && tomb && tomb->away == 78 && rows(53, 679, kWorldVerbWalk, 0, shield) == 1);
		assert(worldLinkFrom(indy3, 53, 679) && worldLinkFrom(indy3, 53, 679)->target == 15 && worldDoorVerb(indy3, 53, 679) == kWorldVerbWalk);
	}
	std::puts("PASS: the Last Crusade's diary's page and the way to Brunwald in the catalog: things carried used where they are, the diary's page a screen, the window by it, the shield seen read by the manhole");
	// (From 0343) Full Throttle's opening: its bar's bit 104 let go (room 7,
	// to 0, no value kept); three rows of its game reading no value: the
	// bartender's hand (room 7, 80), the keys (59) used on the bike (room 6,
	// 60) and the hand on it while they are carried (kWorldAlsoCarried), none
	// a door; the bartender's scene (global script 68) coming back, leaving
	// no value kept, and no row for the ride by the road (room 13: an answer
	// that goes elsewhere) to Mo's garage (17), a place of its door map; the
	// keys carried late, once,
	// and named as room 7's 83 (kWorldNamedAs), its game's only row, no
	// thing of another game named so; its export's version 35 on.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int ft = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "ft")) ft = g;
		assert(ft >= 0 && worldExportVersion("ft") >= 35);
		int bar = 0;
		for (const WorldLetGoValue &l : kWorldLetGoValues) bar += l.game == ft && l.room == 7 && l.var == 0x8000 + 104 && l.value == 0 && !worldKeptValue(ft, l.var);
		assert(bar == 1);
		int hand = 0, used = 0, ridden = 0, others = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != ft) continue;
			const bool plain = !v.reads && !v.bare && !v.later && !v.powered && !v.kids && !v.marks && !worldValueAlso(v);
			hand += plain && v.room == 7 && v.object == 80 && v.kind == kWorldVerbHand && !v.with && !v.need;
			used += plain && v.room == 6 && v.object == 60 && v.kind == kWorldVerbUse && v.with == 59 && !v.need;
			ridden += plain && v.room == 6 && v.object == 60 && v.kind == kWorldVerbHand && !v.with && worldValueAlsoCarried(v) == 59;
			others += !(v.room == 7 && v.object == 80) && !(v.room == 6 && v.object == 60) && !(v.room == 91 && v.object == 456) && !(v.room == 25 && v.object == 167) && !(v.room == 28 && v.object < 30) && v.room != 76 && v.room != 130 && v.room != 131 && v.room != 49 && v.room != 45 && v.room != 50 && v.room != 144 && v.room != 46 && v.room != 51 && v.room != 95 && v.room != 53 && v.room != 90 && v.room != 54 && v.room != 61; // (from 0489 the cave and the fender's room too; from 0501 room 46's plaque; from 0526 room 51's bike and road out, the ways back; from 0527 room 54's pen; from 0633 room 61's kick and 321's walk)
			// // (from 0355 the parts pile and the torch, from 0365 the cars and the gas tower: below) (from 0478 room 130's wheels and trailer, room 131's pillow, the cave ramp and the gorge's path: see below)
			assert(!worldLinkFrom(ft, v.room, v.object) || worldDoorVerb(ft, v.room, v.object) == v.kind); // (from 0478 a door's own verb's row, kWorldDoorVerbs: the cave ramp's hand, the gorge's path's walk)
		}
		assert(hand == 1 && used == 1 && ridden == 1 && !others);
		const WorldComesBack *scene = worldComesBack(ft, 68);
		assert(scene && !scene->var && !scene->value && !scene->to && !scene->via && !worldComesBack(ft, 82) && !worldComesBackVia(ft, 77) && !worldComesBackVia(ft, 13));
		const WorldMap *map = worldMap(ft);
		bool garage = false;
		for (int i = 0; map && i < map->roomCount; ++i) garage = garage || map->rooms[i].room == 17;
		assert(garage);
		int late = 0;
		for (const WorldLateCarried &l : kWorldLateCarried) late += l.game == ft && l.thing == 59;
		assert(late == 1);
		const WorldNamedAs *keys = worldNamedAs(ft, 59);
		assert(keys && keys->room == 7 && keys->as == 83 && !worldNamedAs(ft, 83) && !worldNamedAs(ft + 1, 59) && !worldStartThing(ft, 59));
		for (const WorldNamedAs &n : kWorldNamedAs) assert(n.game == ft && n.thing != n.as && n.thing > 0 && n.as > 0);
	}
	std::puts("PASS: Full Throttle's opening in the catalog: its bar's bit let go, the bartender's hand, the keys on the bike and the hand on it with them, his scene coming back, the keys carried late by another's name");
	// (From 0349) A value kept its game starts otherwise (kWorldKeptStarts):
	// a value kept of its game, its start nonzero, none twice, 0 for any
	// other; the Last Crusade's bit 1493 (1), read by the butler's talk on
	// arriving at room 22 (kWorldTalks), its choices (kWorldTalkChoices: 114,
	// 120 to 125); its export's version 36 on.
	{
		using namespace WorldCatalog;
		int indy3 = -1;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "indy3")) indy3 = g;
		assert(indy3 >= 0 && worldExportVersion("indy3") >= 36);
		for (const WorldKeptStart &k : kWorldKeptStarts) {
			int rows = 0;
			for (const WorldKeptStart &o : kWorldKeptStarts) rows += o.game == k.game && o.var == k.var;
			assert(k.game >= 0 && k.game < games && k.value && rows == 1 && worldKeptValue(k.game, k.var) && worldKeptStart(k.game, k.var) == k.value && !worldKeptClass(k.game, k.var));
			assert((k.var < 0x8000 || k.value == 1) && !worldKeptStart(k.game == 0 ? 1 : 0, k.var));
		}
		const int entered = 0x8000 + 1493;
		assert(worldKeptStart(indy3, entered) == 1 && worldKeptValueAs(indy3, entered, 1) == 1 && !worldKeptStart(indy3, 0x8000 + 1511) && !worldKeptStart(indy3, 118));
		const WorldTalkChoices *how = worldTalkChoices(indy3);
		const WorldTalk *butler = worldArrivalTalkRow(indy3, 22);
		assert(how && how->choice == 114 && how->first == 120 && how->last == 125 && butler && butler->reads == entered && butler->kind == kWorldVerbWalk && !butler->gives && worldTalks(indy3));
	}
	std::puts("PASS: a value kept its game starts otherwise in the catalog: the Last Crusade's castle not yet entered, read by its butler's talk, its choices");
	// (From 0350) Full Throttle's Mo talked to (room 17, 106), its game's
	// menus of verbs: its talks' row her own thing's (no person's costume:
	// Talk on it, no door), by the coin's teeth (its Talk); the one value it
	// leaves kept, bit 44 (the bike asked about: 1), read by no row of
	// kWorldValueReaders yet; its export's version 36 on.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int ft = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "ft")) ft = g;
		assert(ft >= 0 && worldExportVersion("ft") >= 36);
		int mo = 0, teeth = 0, kept = 0;
		for (const WorldTalk &t : kWorldTalks) if (t.game == ft) { mo += t.room == 17 && t.object == 106 && t.kind == kWorldVerbTalk && !t.costume; assert(!worldLinkFrom(ft, t.room, t.object)); }
		for (const WorldVerb &v : kWorldVerbs) teeth += v.game == ft && v.kind == kWorldVerbTalk && v.verb == 10;
		for (const WorldKeptValue &k : kWorldKeptValues) if (k.game == ft && k.var == 0x8000 + 44) { ++kept; assert(k.values[0] == 1 && !k.values[1]); }
		assert(mo == 1 && teeth == 1 && kept == 1 && worldKeptValueAs(ft, 0x8000 + 44, 1) == 1);
		for (const WorldValueReader &v : kWorldValueReaders) assert(v.game != ft || v.reads != 0x8000 + 44);
	}
	std::puts("PASS: from 0350 Full Throttle's Mo talked to in the catalog: her talk by its coin's teeth, bit 44 kept");
	// (From 0352) A talk begun by a global script with an argument
	// (kWorldScriptTalks, kWorldTalks' `object` kWorldScriptTalk): its row's
	// own, Walk, no one's costume, reading a value kept by which its scripts
	// begin it (each at 0 or a value its row lists, none twice), its end
	// value a variable, the things it carries none twice; its show menu
	// (kWorldTalkShows) a game of talks' whose cancel is no choice of its
	// menus'; a catch (kWorldCatches) a place of its game on a floor plan,
	// its talk such a row's, the value it sets once passed a bit kept, none
	// twice. The Last Crusade's guards: six (types 1 to 5 and 7: global 71 in
	// Indy's own clothes, 70 in the uniform 406, 103 in 405; 6, global 86's,
	// none), over the corridor's close-up (room 132), ending in 115, the
	// passes 337 (room 23) and 520 (room 34) carried, read by their class 10
	// (kWorldKeptClasses' 26 and 27); its outfit (180) kept from 403
	// (kWorldKeptStarts: 5 and 6 its uniforms); its floors' catches, two on
	// room 20, two on 28, two on 32, each guard passed by bit 1450 and his
	// type; its show menu its verb 14 and slots 101 to 106 (83 on); its
	// export's version 37 on.
	{
		using namespace WorldCatalog;
		int indy3 = -1;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "indy3")) indy3 = g;
		assert(indy3 >= 0 && worldExportVersion("indy3") >= 37);
		const int scripts = (int)(sizeof(kWorldScriptTalks) / sizeof(kWorldScriptTalks[0]));
		const int carriedRows = (int)(sizeof(kWorldCarriedValues) / sizeof(kWorldCarriedValues[0]));
		assert(kWorldScriptTalk >= kWorldCarriedValue + carriedRows && kWorldScriptTalk + scripts <= kWorldThingPicture && kWorldScriptTalk != kWorldArrivalAnswer && kWorldScriptTalk < kWorldPersonThing);
		assert(!worldScriptTalk(indy3, kWorldScriptTalk - 1) && !worldScriptTalk(indy3, kWorldScriptTalk + scripts) && !worldScriptTalk(indy3 == 0 ? 1 : 0, kWorldScriptTalk));
		for (int k = 0; k < scripts; ++k) {
			const WorldScriptTalk &s = kWorldScriptTalks[k];
			int rows = 0;
			for (const WorldTalk &t : kWorldTalks) rows += t.game == s.game && t.object == kWorldScriptTalk + k;
			const WorldTalk *t = worldScriptTalkRow(s.game, kWorldScriptTalk + k);
			assert(s.game >= 0 && s.game < games && rows == 1 && t && worldScriptTalk(s.game, kWorldScriptTalk + k) == &s && t->kind == kWorldVerbWalk && !t->costume);
			// (From 0383 one that gives a thing, or reads no value (begun by a
			// value written so, kWorldTalkBegins, its script's at 0): Monkey
			// Island 2's Rapp Scallion's, his piece; begun by an answer of two,
			// kWorldTalkUses.)
			assert(!t->gives || (t->gives > 0 && !t->reads));
			// (From 0375 or reading nothing, its one script at 0: the Last
			// Crusade's captor's.)
			// (From 0425 or no end value where its place's steps may end its
			// game, kWorldTalkGameEnds: the Last Crusade's Berlin, its ways out
			// room 35 or its game's end.)
			// (From 0454 or no end value where an answer of two begins it,
			// kWorldTalkUses, the values it reads its own: the Last Crusade's
			// bowl's, its four questions.)
			bool used = false;
			for (const WorldTalkUse &u : kWorldTalkUses) used = used || (u.game == s.game && u.room == t->room && u.talk == kWorldScriptTalk + k);
			assert((t->reads ? worldKeptValue(s.game, t->reads) : worldTalkBegin(s.game, t->room, kWorldScriptTalk + k) != nullptr || (s.scripts[0] && !s.at[0] && !s.scripts[1] && !s.scripts[2])) && (s.ends > 0 || (!s.ends && (worldTalkGameEnd(s.game, t->room) || (used && t->also[0])))) && s.who > 0 && worldTalkChoices(s.game));
			for (int w = 0; w < kWorldScriptTalkWays; ++w) {
				if (!s.scripts[w]) continue;
				int same = 0;
				for (int o = 0; o < kWorldScriptTalkWays; ++o) same += s.scripts[o] && s.at[o] == s.at[w];
				assert(same == 1 && (t->reads ? worldKeptValueAs(s.game, t->reads, s.at[w]) == s.at[w] : s.at[w] == 0) && worldScriptTalkScript(s, s.at[w]) == s.scripts[w]);
			}
			for (int c = 0; c < kWorldScriptTalkCarries; ++c)
				for (int o = c + 1; o < kWorldScriptTalkCarries; ++o) assert(!s.carries[c] || s.carries[c] != s.carries[o]);
		}
		for (const WorldTalkShow &w : kWorldTalkShows) {
			const WorldTalkChoices *how = worldTalkChoices(w.game);
			assert(w.game >= 0 && w.game < games && how && worldTalkShow(w.game) == &w && (w.cancel < how->first || w.cancel > how->last) && w.first > 0 && w.first <= w.last && w.slots > 0);
		}
		for (const WorldCatch &c : kWorldCatches) {
			int twice = 0;
			for (const WorldCatch &o : kWorldCatches) twice += o.game == c.game && o.passed == c.passed;
			const WorldTalk *t = worldScriptTalkRow(c.game, c.talk);
			// (From 0373 one caught in his own place: his talk's room the
			// catch's, no screen; passed only by his own bit beaten, no end
			// passing him. From 0411 one with a way on, kWorldCatchOnwards: his
			// talk's end passing him takes the one played on, its `passed` a
			// first entry's gate there, kWorldEntryClears.)
			// (From 0425 two passed by the same first entry's gate, its place
			// the end of the way on of each: the Last Crusade's first checkpoint
			// and Berlin, both by 1494, the airport's.)
			// (From 0426 or one passed with no way on whose end its script
			// reads by a threshold, kWorldCatchEnds: the zeppelin's ticket
			// taker, met for good by a class kept.)
			// (From 0440 or one passed by none (`passed` 0, no type): a place of
			// a road's car left only on past him, with no way back into it,
			// the road's checkpoints 186 to 192.)
			const bool none = !c.passed && !c.type && !c.beaten && worldRoadCarRoom(c.game, c.room) && worldCatchOnward(c.game, c.room) && worldNoWayBackInto(c.game, c.room) && !worldCatchBeaten(c.game, c);
			// (From 0455 or one of the cast away in his place, kWorldCastAways:
			// passed by none, beaten by his row's `unless`, talked past sending
			// the one played out by its door: the zeppelin's radioman.)
			const WorldCastAway *away = worldCastAwayIn(c.game, c.room);
			const bool sends = away && !c.passed && !c.type && c.beaten == away->unless && worldLinkFrom(c.game, c.room, away->door) && !worldCatchOnward(c.game, c.room);
			if (t && t->room == c.room) assert(c.game >= 0 && c.game < games && (twice == 1 || worldEntryClearGate(c.game, c.passed) || none || sends) && !worldCatchScreen(c.game, c.room) && (c.beaten == c.passed || sends) && (!c.passes || worldCatchOnward(c.game, c.room) || worldCatchEnd(c.game, c.room) || sends));
			else assert(c.game >= 0 && c.game < games && twice == 1 && t && worldRoomKind(c.game, c.room) == kWorldFloorPlan && worldCatchScreen(c.game, t->room) && !worldCatchScreen(c.game, c.room) && c.passes > 0);
			const WorldCatchOnward *on = worldCatchOnward(c.game, c.room);
			// (From 0425 or of the place its way on's place leads on to: the
			// first checkpoint's on to Berlin, Berlin's talk on to room 35.)
			const WorldCatchOnward *then = on ? worldCatchOnward(c.game, on->to) : nullptr;
			const bool berlin = !on && worldTalkGameEnd(c.game, c.room) && worldEntryClearGate(c.game, c.passed);
			if (!none && !sends) assert((c.passed >= 0x8000 || (worldKeptClass(c.game, c.passed) && worldCatchEnd(c.game, c.room))) && ((worldKeptValue(c.game, c.passed) && worldKeptValueAs(c.game, c.passed, 1) == 1) || berlin ||
				(on && worldEntryClear(c.game, on->to) && worldEntryClear(c.game, on->to)->gate == c.passed) || (on && !then && worldEntryClearGate(c.game, c.passed) && worldNoWayBackInto(c.game, on->to)))); // (from 0411 the gate of the first entry of its way on's place)
		}
		int guards = 0;
		static const short types[] = {1, 2, 3, 4, 5, 7}, costumes[] = {32, 33, 33, 32, 33, 31}, floors[] = {20, 20, 28, 28, 32, 32};
		for (int k = 0; k < scripts; ++k) {
			const WorldScriptTalk &s = kWorldScriptTalks[k];
			if (s.game != indy3 || worldScriptTalkRow(indy3, kWorldScriptTalk + k)->room != 132) continue; // (from 0373 not the officer's)
			const WorldTalk *t = worldScriptTalkRow(indy3, kWorldScriptTalk + k);
			assert(guards < 6 && s.arg == types[guards] && s.costume == costumes[guards] && s.color == 12 && s.who == 10 && s.ends == 115 && t->room == 132 && t->reads == 180);
			assert(worldScriptTalkScript(s, 0) == 71 && worldScriptTalkScript(s, 5) == 70 && worldScriptTalkScript(s, 6) == 103 && !worldScriptTalkScript(s, 1));
			assert(t->also[0] == kWorldClassValue + 26 && t->also[1] == kWorldClassValue + 27 && !t->also[2] && s.carries[0] == 337 && s.from[0] == 23 && s.carries[1] == 520 && s.from[1] == 34);
			const WorldCatch &c = kWorldCatches[guards];
			assert(c.game == indy3 && c.room == floors[guards] && c.talk == kWorldScriptTalk + k && c.passed == 0x8000 + 1450 + types[guards] && c.passes == 2);
			++guards;
		}
		assert(guards == 6 && (int)(sizeof(kWorldCatches) / sizeof(kWorldCatches[0])) == 18 && worldCatchScreen(indy3, 132) && !worldCatchScreen(indy3, 22)); // (from 0373 the officer's the seventh; from 0411 the road guard's the eighth; from 0425 Berlin's the ninth; from 0426 the ticket taker's the tenth; from 0440 the checkpoints' seven; from 0455 the radioman's)
		const WorldTalkShow *shows = worldTalkShow(indy3);
		assert(shows && shows->cancel == 14 && shows->first == 101 && shows->last == 106 && shows->slots == 83 && !worldTalkShow(indy3 == 0 ? 1 : 0));
		assert(worldKeptStart(indy3, 180) == 403 && worldKeptValueAs(indy3, 180, 5) == 5 && worldKeptValueAs(indy3, 180, 6) == 6 && worldKeptValueAs(indy3, 180, 403) == -1);
		const WorldKeptClass *stamped = worldKeptClass(indy3, kWorldClassValue + 26), *signedPass = worldKeptClass(indy3, kWorldClassValue + 27);
		assert(stamped && stamped->object == 337 && stamped->cls == 10 && signedPass && signedPass->object == 520 && signedPass->cls == 10);
		assert(!worldKeptValue(indy3, 0x8000 + 1456) && !worldKeptValue(indy3, 115));
	}
	std::puts("PASS: a talk begun by a script with an argument, its show menu and a guard's catch in the catalog: the Last Crusade's castle guards, the outfit and the passes they read");
	// (From 0355) Full Throttle's crane cab and what it leads to: the dog's
	// car (392) kept at 11 and 13 only, bits 101 and 277 (held up, held), 280,
	// 72 and 73 (the forks had and brought to Mo, the torch brought), 100 (the
	// dog seen) kept, each at 1; the parts pile (room 91, 456) by the hand
	// reading 101 and also 280 (kWorldValueAlsos), the torch (room 25, 167)
	// reading 73, neither a door now (the door map edited by hand: they were
	// doors into room 18), the pile's yard's door into the cab's place (462)
	// still one, and room 18 a place of the map; the cab no door's.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int ft = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "ft")) ft = g;
		assert(ft >= 0 && worldExportVersion("ft") >= 37);
		int car = 0;
		for (const WorldKeptValue &k : kWorldKeptValues) if (k.game == ft && k.var == 392) { ++car; assert(k.values[0] == 11 && k.values[1] == 13 && !k.values[2]); }
		assert(car == 1);
		for (int bit : {101, 277, 280, 72, 73, 100}) assert(worldKeptValue(ft, 0x8000 + bit) && worldKeptValueAs(ft, 0x8000 + bit, 1) == 1);
		int pile = 0, torch = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != ft) continue;
			pile += v.room == 91 && v.object == 456 && v.kind == kWorldVerbHand && !v.with && v.reads == 0x8000 + 101 && worldValueAlso(v) == kWorldBitsValue + 13; // (from 0450 by kWorldValueBits' fourteenth row: 280, 71, 73)
			torch += v.room == 25 && v.object == 167 && v.kind == kWorldVerbHand && !v.with && v.reads == 0x8000 + 71 && worldValueAlso(v) == 0x8000 + 72; // (from 0365 by the gas and the forks brought)
		}
		assert(pile == 1 && torch == 1);
		assert(!worldLinkFrom(ft, 91, 456) && !worldLinkFrom(ft, 25, 167) && worldLinkFrom(ft, 91, 462) && worldLinkFrom(ft, 28, 192));
		const WorldMap *map = worldMap(ft);
		bool shop = false;
		for (int i = 0; map && i < map->roomCount; ++i) shop = shop || map->rooms[i].room == 18;
		int links = 0;
		for (int i = 0; map && i < map->linkCount; ++i) { ++links; assert(map->links[i].room > 0 && map->links[i].object > 0); }
		assert(shop && links >= 94);
	}
	std::puts("PASS: from 0355 Full Throttle's crane cab and what it leads to in the catalog: the dog's car and the cab's bits kept, the parts pile's forks and the torch by the hand, neither a door");
	// (From 0358) The Last Crusade's uniform put on and its pass signed, by
	// the values kept they leave (kWorldValueReaders): the uniform (room 27,
	// 405) used alone once carried (a row of kWorldCarriedNeed) by the outfit
	// (180); the pass of room 34 (520) used with the stamping machine (room
	// 26, 395) by its class 10 (kWorldClassValue + 27); each once, none
	// with another value; its export's version 38 on.
	{
		using namespace WorldCatalog;
		int indy3 = -1;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "indy3")) indy3 = g;
		assert(indy3 >= 0 && worldExportVersion("indy3") >= 38);
		int uniform = 0, stamp = 0, aloneUses = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			uniform += v.game == indy3 && v.room == 27 && v.object == 405 && v.kind == kWorldVerbUse && !v.with && v.need == kWorldCarriedNeed && v.reads == 180;
			stamp += v.game == indy3 && v.room == 26 && v.object == 395 && v.kind == kWorldVerbUse && v.with == 520 && !v.need && v.reads == kWorldClassValue + 27;
			aloneUses += v.kind == kWorldVerbUse && !v.with && v.need == kWorldCarriedNeed; // (from 0447 four: Zak's 21 in its crystal's chamber too)
			if (v.game == indy3 && (v.object == 405 || v.object == 395)) assert(worldKeptValue(indy3, v.reads));
		}
		assert(uniform == 1 && stamp == 1 && aloneUses == 11 && worldKeptValueAs(indy3, 180, 6) == 6 && worldKeptClass(indy3, kWorldClassValue + 27)->object == 520); // (from 0373 Indy's own clothes and 406 too; from 0457 five: Day of the Tentacle's gum; from 0477 six: Day of the Tentacle's flag; from 0484 ten: Monkey Island 2's four pieces of the map; from 0491 seven: Monkey Island's cake opened)
	}
	std::puts("PASS: from 0358 the Last Crusade's uniform put on and its pass signed in the catalog, by the values kept they leave");
	// (From 0360) The cab's real way in: room 91's crane (460) a door of the
	// map into room 28 by the cab's 192, the cab's talk begun only through
	// it (kWorldTalkDoors), not through the yard's own door (462, on foot),
	// which still leads there; 95 links now.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int ft = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "ft")) ft = g;
		assert(ft >= 0 && worldExportVersion("ft") >= 38);
		const WorldLink *crane = worldLinkFrom(ft, 91, 460), *foot = worldLinkFrom(ft, 91, 462);
		assert(crane && crane->target == 28 && crane->arrival == 192 && foot && foot->target == 28 && foot->arrival == 195);
		const WorldTalkDoor *d = worldTalkDoor(ft, 28);
		assert(d && d->from == 91 && d->door == 460 && worldArrivalTalk(ft, 28) && !worldTalkDoor(ft, 91) && !worldTalkDoor(ft + 1, 28));
		for (const WorldTalkDoor &t : kWorldTalkDoors) { const WorldLink *l = worldLinkFrom(t.game, t.from, t.door); assert(l && l->target == t.room && worldArrivalTalk(t.game, t.room)); }
		assert(worldMap(ft)->linkCount >= 95);
	}
	std::puts("PASS: from 0360 Full Throttle's cab by room 91's crane: a door of the map, its talk begun only through it");
	// (From 0364) A game's boxing (kWorldBoxings): one row a game, its scripts
	// and its kinds; where each stands as it begins apart, 32 apart for a
	// guard; the guards beaten its bit and their type, the knock-outs a value
	// kept only added to, at most 4. A catch's guard (kWorldCatches): his
	// type his passed bit's (1450 and it), his kind one of the boxing's, his
	// fight's end another than his passing one, each guard beaten a kept bit,
	// none twice. The Last Crusade's: global 62 its kinds 1 to 6, 107 the
	// officer, 35 the fight, 60 the catch, 54 the castle's start; the floors'
	// kinds 1 and 2, 3 and 3, 2 and 3 (types 1, 2; 3, 4; 5, 7), each fight
	// at 115 at 1; the type-6 guard's bit (1446) not kept; its export's
	// version 39 on.
	{
		using namespace WorldCatalog;
		int indy3 = -1;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "indy3")) indy3 = g;
		assert(indy3 >= 0 && worldExportVersion("indy3") >= 39);
		for (const WorldBoxing &b : kWorldBoxings) {
			int rows = 0;
			for (const WorldBoxing &o : kWorldBoxings) rows += o.game == b.game;
			assert(b.game >= 0 && b.game < games && rows == 1 && worldBoxing(b.game) == &b && b.kinds >= 1 && b.kinds < 7 && b.setup > 0 && b.officerScript > 0 && b.fightScript > 0);
			assert(b.opponentX - b.playedX == 32 && b.officerX != b.officerPlayedX && b.beaten >= 0x8000 && worldKeptValue(b.game, b.knockOuts) && worldKeptCount(b.game, b.knockOuts));
			assert(worldKeptValueAs(b.game, b.knockOuts, 4) == 4 && worldKeptValueAs(b.game, b.knockOuts, 5) == 4);
		}
		const WorldBoxing *box = worldBoxing(indy3);
		assert(box && box->setup == 62 && box->kinds == 6 && box->officerScript == 107 && box->fightScript == 35 && box->catchScript == 60 && box->startScript == 54);
		assert(box->playedX == 140 && box->opponentX == 172 && box->officerX == 174 && box->officerPlayedX == 198 && box->beaten == 0x8000 + 1440 && box->knockOuts == 182);
		assert(!worldBoxing(indy3 == 0 ? 1 : 0));
		static const short types[] = {1, 2, 3, 4, 5, 7}, kinds[] = {1, 2, 3, 3, 2, 3};
		int guards = 0;
		for (const WorldCatch &c : kWorldCatches) {
			const WorldBoxing *b = worldBoxing(c.game);
			if (c.beaten) continue; // (from 0373 the officer's: see below)
			if (!c.passed && !c.type && worldRoadBoxer(c.game, c.room)) continue; // (from 0440 a road checkpoint's, passed by none: see below)
			assert(b && c.passed == 0x8000 + 1450 + c.type && c.kind >= 1 && c.kind <= b->kinds && c.fights > 0 && c.fights != c.passes);
			assert(worldKeptValue(c.game, b->beaten + c.type) && worldKeptValueAs(c.game, b->beaten + c.type, 1) == 1 && b->beaten + c.type != c.passed && worldCatchBeaten(c.game, c) == b->beaten + c.type);
			int twice = 0;
			for (const WorldCatch &o : kWorldCatches) twice += o.game == c.game && o.type == c.type;
			assert(twice == 1);
			if (c.game == indy3) { assert(guards < 6 && c.type == types[guards] && c.kind == kinds[guards] && c.fights == 1); ++guards; }
		}
		assert(guards == 6 && !worldKeptValue(indy3, 0x8000 + 1446) && !worldKeptValue(indy3, 183));
	}
	std::puts("PASS: from 0364 a game's boxing and its guards' fights in the catalog (the Last Crusade's kinds, the guards beaten, the knock-outs)");
	// (From 0365) The things a place has no object for but an actor its
	// scripts take as one (kWorldActorObjects): each of a game whose scripts
	// take numbers below 30 as actors, its actor's number such, drawn as
	// kWorldActorThings draws one (a row of its own there at a spot inside
	// its rectangle), once a place. Full Throttle's cars 11 and 13 of the
	// yard (room 28), the meat used on each read by the dog's car (392) and
	// bit 99 kept; no other of its cars (10, 12: the meat not taken to them).
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int ft = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "ft")) ft = g;
		assert(ft >= 0 && worldExportVersion("ft") >= 39);
		int cars = 0;
		for (const WorldActorObject &a : kWorldActorObjects) {
			assert(a.game >= 0 && a.game < games && sameId(kWorldGames[a.game].gameid, "ft") && a.actor > 0 && a.actor < 30 && a.width > 0 && a.height > 0);
			assert(worldActorObject(a.game, a.room, a.actor) == &a && !worldLinkFrom(a.game, a.room, a.actor));
			const WorldActorThing *t = worldActorThing(a.game, a.room, a.actor);
			assert(t && t->costume > 0 && t->x >= a.x && t->x < a.x + a.width && t->y > a.y && t->y <= a.y + a.height);
			cars += a.game == ft && a.room == 28;
			int meat = 0;
			for (const WorldValueReader &v : kWorldValueReaders) meat += v.game == a.game && v.room == a.room && v.object == a.actor && v.kind == kWorldVerbUse && v.with == 155 && v.reads == 392;
			assert(meat == 1);
		}
		assert(cars == 2 && worldActorObject(ft, 28, 11) && worldActorObject(ft, 28, 13) && !worldActorObject(ft, 28, 10) && !worldActorObject(ft, 28, 12));
		assert(worldKeptValue(ft, 0x8000 + 99) && worldKeptValueAs(ft, 392, 11) == 11 && worldKeptValueAs(ft, 392, 13) == 13);
	}
	std::puts("PASS: from 0365 Full Throttle's cars as things of the yard (actors 11 and 13), the meat used on each read by the dog's car");
	// (From 0365) Full Throttle's gas tower and the bike fixed: room 76 a
	// place of its map, by room 26's gate (175) and back (396); its ladder by
	// the hand reading 29 (the cops gone), the cops' global 261 coming back
	// leaving 29, its timed check (262) put in box 13 (kWorldTimedSpots); the
	// hose and the can used on the cap; the cap talked into from its picture 2
	// (kWorldPastPictures) with the can set (399, its `need`), by the forks
	// and also the torch brought; the torch by the gas, also the forks; the
	// parts' cut-scenes, 86 and 87, and 257 coming back, played on, not
	// skipped (87 leaving 85 in room 20, 257 71 in room 18).
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int ft = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "ft")) ft = g;
		assert(ft >= 0 && worldExportVersion("ft") >= 39);
		const WorldMap *map = worldMap(ft);
		bool tower = false;
		for (int i = 0; map && i < map->roomCount; ++i) tower = tower || map->rooms[i].room == 76;
		const WorldLink *gate = worldLinkFrom(ft, 26, 175), *back = worldLinkFrom(ft, 76, 396);
		assert(tower && gate && gate->target == 76 && gate->arrival == 396 && back && back->target == 26 && back->arrival == 175 && map->linkCount >= 97); // (from 0451 98: room 48's way to 49)
		const WorldTimedSpot *spot = worldTimedSpot(ft, 262);
		assert(spot && spot->room == 76 && spot->box == 13 && !worldTimedSpot(ft, 261) && !worldTimedSpot(ft + 1, 262));
		assert(worldPastPicture(ft, 76, 400) == 2);
		int ladder = 0, hose = 0, can = 0, siphon = 0, torch = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != ft) continue;
			ladder += v.room == 76 && v.object == 397 && v.kind == kWorldVerbHand && v.reads == 0x8000 + 29;
			hose += v.room == 76 && v.object == 400 && v.kind == kWorldVerbUse && v.with == 109;
			can += v.room == 76 && v.object == 400 && v.kind == kWorldVerbUse && v.with == 108;
			siphon += v.room == 76 && v.object == 400 && v.kind == kWorldVerbTalk && v.need == 399 && v.reads == 0x8000 + 72 && worldValueAlso(v) == 0x8000 + 73;
			torch += v.room == 25 && v.object == 167 && v.kind == kWorldVerbHand && v.reads == 0x8000 + 71 && worldValueAlso(v) == 0x8000 + 72;
		}
		assert(ladder == 1 && hose == 1 && can == 1 && siphon == 1 && torch == 1);
		const WorldComesBack *cops = worldComesBack(ft, 261), *gas = worldComesBack(ft, 257), *bike = worldComesBack(ft, 87), *part = worldComesBack(ft, 86);
		assert(cops && cops->var == 0x8000 + 29 && cops->value == 1 && gas && gas->var == 0x8000 + 71 && gas->to == 18 && bike && bike->var == 0x8000 + 85 && bike->to == 20 && part && !part->var && part->to == 18);
		for (int bit : {29, 33, 71, 85}) assert(worldKeptValue(ft, 0x8000 + bit));
	}
	std::puts("PASS: from 0365 Full Throttle's gas tower and the bike fixed in the catalog (room 76, its ladder, cap, hose and can, the parts' cut-scenes played on)");
	// (From 0373) The Last Crusade's officer (room 140): a script's talk over
	// his own room (kWorldScriptTalks' seventh row: global 108 begun itself,
	// by bit 1527, kept, at 0 and 1; actor 5 in costume 86, talk colour 12,
	// at 174,101, Indy at 198,101; its end 115; who opens his fight 107, then
	// 108; carrying nothing), its row of kWorldTalks (room 140, Walk); a
	// thing a script's talk gives of the room the guards' rows carry it from
	// (337 of 23, 520 of 34, none else); his catch in place (kWorldCatches'
	// seventh: room 140, passed and beaten by bit 1496, kept, no end passing
	// him, the boxing's officer's kind 7, a fight at 1, his search giving 337
	// of 23), no screen, the guards' beaten bits still the boxing's and their
	// types; the uniforms (kWorldValueReaders): Indy's own clothes (403) and
	// 406 used alone carried by the outfit, 406 picked up with the hook (407)
	// open, the hook used with its key (357) by its class 6 (kept,
	// kWorldKeptClasses' 33), the key looked at carried by it, 337 used with
	// the stamping machine by its class 10 (26); 403, 406 and 337 carried
	// late (kWorldLateCarried); its export's version 40 on.
	{
		using namespace WorldCatalog;
		int indy3 = -1;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "indy3")) indy3 = g;
		assert(indy3 >= 0 && worldExportVersion("indy3") >= 40);
		const WorldScriptTalk *s = worldScriptTalk(indy3, kWorldScriptTalk + 6);
		const WorldTalk *t = worldScriptTalkRow(indy3, kWorldScriptTalk + 6);
		const int handed = 0x8000 + 1527, beaten = 0x8000 + 1496;
		assert(s && t && t->room == 140 && t->kind == kWorldVerbWalk && t->reads == handed && worldKeptValue(indy3, handed) && worldKeptValueAs(indy3, handed, 1) == 1 && !t->also[0]);
		assert(s->who == 5 && s->costume == 86 && s->color == 12 && s->whoX == 174 && s->whoY == 101 && s->x == 198 && s->y == 101 && s->ends == 115 && !s->arg);
		assert(worldScriptTalkScript(*s, 0) == 108 && worldScriptTalkScript(*s, 1) == 108 && !worldScriptTalkScript(*s, 2) && s->opens[0] == 107 && s->opens[1] == 108 && !s->carries[0] && !s->carries[1]);
		for (int k = 0; k < 6; ++k) assert(!kWorldScriptTalks[k].opens[0] && !kWorldScriptTalks[k].opens[1]);
		assert(!worldKeptValue(indy3, 107) && !worldKeptValue(indy3, 108));
		assert(worldScriptTalkFrom(indy3, 337) == 23 && worldScriptTalkFrom(indy3, 520) == 34 && !worldScriptTalkFrom(indy3, 403) && !worldScriptTalkFrom(indy3, 0) && !worldScriptTalkFrom(indy3 == 0 ? 1 : 0, 337));
		const WorldCatch &o = kWorldCatches[6];
		const WorldBoxing *box = worldBoxing(indy3);
		assert(o.game == indy3 && o.room == 140 && o.talk == kWorldScriptTalk + 6 && o.passed == beaten && o.beaten == beaten && !o.passes && !o.type && o.fights == 1 && o.search == 337 && o.searchFrom == 23);
		assert(box && o.kind == 7 && o.kind > box->kinds && worldKeptValue(indy3, beaten) && worldKeptValueAs(indy3, beaten, 1) == 1 && worldCatchBeaten(indy3, o) == beaten && !worldCatchScreen(indy3, 140));
		for (int k = 0; k < 6; ++k) assert(!kWorldCatches[k].beaten && !kWorldCatches[k].search && worldCatchBeaten(indy3, kWorldCatches[k]) == box->beaten + kWorldCatches[k].type);
		const int keyed = kWorldClassValue + 33;
		const WorldKeptClass *key = worldKeptClass(indy3, keyed);
		assert(key && key->object == 357 && key->cls == 6 && worldKeptValue(indy3, keyed) && worldKeptValueAs(indy3, keyed, 1) == 1);
		int clothes = 0, offHook = 0, worn406 = 0, hook = 0, looked = 0, stamp = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != indy3) continue;
			clothes += v.room == 27 && v.object == 403 && v.kind == kWorldVerbUse && !v.with && v.need == kWorldCarriedNeed && v.reads == 180;
			offHook += v.room == 27 && v.object == 406 && v.kind == kWorldVerbPickUp && !v.with && v.need == 407 && !v.reads;
			worn406 += v.room == 27 && v.object == 406 && v.kind == kWorldVerbUse && !v.with && v.need == kWorldCarriedNeed && v.reads == 180;
			hook += v.room == 27 && v.object == 407 && v.kind == kWorldVerbUse && v.with == 357 && !v.need && v.reads == keyed;
			looked += v.room == 142 && v.object == 357 && v.kind == kWorldVerbLook && !v.with && v.need == kWorldCarriedNeed && v.reads == keyed;
			stamp += v.room == 26 && v.object == 395 && v.kind == kWorldVerbUse && v.with == 337 && !v.need && v.reads == kWorldClassValue + 26;
		}
		assert(clothes == 1 && offHook == 1 && worn406 == 1 && hook == 1 && looked == 1 && stamp == 1);
		int late = 0;
		for (const WorldLateCarried &l : kWorldLateCarried) late += l.game == indy3 && (l.thing == 403 || l.thing == 406 || l.thing == 337);
		assert(late == 3);
	}
	std::puts("PASS: from 0373 the Last Crusade's officer in the catalog (his talk over room 140, who opens his fight, his catch in place, his own bit, his search), its uniforms off and on, the hook's key, pass 337 stamped");
	// (From 0374) The Last Crusade's cells (rooms 164 to 166, of the
	// template room 33; their corridors 131 to 129, of 21): Henry's cell a
	// value drawn (181, kWorldKeptDraws: 164 and the two after it, in room 22,
	// where global 54 draws it, Henry, actor 2, put there), kept at 164 to
	// 166 only, never at 0's neighbours; each cell's door and its corridor's
	// locked by bit 1437 + its number (kWorldDoorLocks, kept, the key 359),
	// none else locked; their rows (kWorldValueReaders): Open and the key's
	// Use on both by that bit, the cell's own door walked out of by Henry's
	// cell, the guards' passes set as it is played (kWorldRowVars, six a
	// cell); Henry found (bit 1487) kept; the fights won since (183, not
	// kept) added to the knock-outs (182, a count kept: kWorldKeptLaters);
	// its export's version 41 on.
	{
		using namespace WorldCatalog;
		int indy3 = -1;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "indy3")) indy3 = g;
		assert(indy3 >= 0 && worldExportVersion("indy3") >= 41);
		const WorldKeptDraw *d = worldKeptDraw(indy3, 181);
		assert(d && d->first == 164 && d->count == 3 && d->room == 22 && d->actor == 2 && !worldKeptDraw(indy3, 180) && !worldKeptDraw(indy3 == 0 ? 1 : 0, 181));
		assert((int)(sizeof(kWorldKeptDraws) / sizeof(kWorldKeptDraws[0])) == 5 && /* (from 0436 three: Monkey Island 2's two after; from 0541 five: Fate of Atlantis's two) */ worldKeptValue(indy3, 181) && !worldKeptStart(indy3, 181) && !worldKeptCount(indy3, 181));
		for (int v = 164; v <= 166; ++v) assert(worldKeptValueAs(indy3, 181, v) == v);
		assert(worldKeptValueAs(indy3, 181, 0) == 0 && worldKeptValueAs(indy3, 181, 163) == -1 && worldKeptValueAs(indy3, 181, 167) == -1 && worldKeptValueAs(indy3, 181, 1) == -1);
		const int found = 0x8000 + 1487;
		assert(worldKeptValue(indy3, found) && worldKeptValueAs(indy3, found, 1) == 1 && !worldKeptValue(indy3, 183) && worldKeptCount(indy3, 182));
		assert((int)(sizeof(kWorldKeptLaters) / sizeof(kWorldKeptLaters[0])) == 1 && kWorldKeptLaters[0].game == indy3 && kWorldKeptLaters[0].var == 183 && kWorldKeptLaters[0].count == 182);
		int locks = 0;
		for (const WorldDoorLock &l : kWorldDoorLocks) {
			if (l.locked || worldCastAway(l.game, l.var) || worldGuardianDoor(l.game, l.room, l.door) || worldDialDoor(l.game, l.room, l.door)) continue; // (from 0377 room 25's door, below; from 0455 the radio room's, its own case; from 0513 The Dig's Eye's, its own case; from 0593 The Dig's nexus screens' doors, their own case)
			assert(l.game == indy3 && l.key == 359 && worldKeptValue(indy3, l.var) && worldKeptValueAs(indy3, l.var, 1) == 1 && worldDoorLock(indy3, l.room, l.door) == &l);
			const int n = l.door == 500 ? l.room - 164 : 131 - l.room;
			assert(n >= 0 && n < 3 && l.var == 0x8000 + 1437 + n && (l.door == 500 || l.door == 311));
			++locks;
		}
		assert(locks == 6 && !worldDoorLock(indy3, 164, 501) && !worldDoorLock(indy3, 132, 311) && !worldDoorLock(indy3 == 0 ? 1 : 0, 164, 500));
		for (int n = 0; n < 3; ++n) {
			const int cell = 164 + n, corridor = 131 - n, bit = 0x8000 + 1437 + n;
			int opens = 0, keys = 0, walks = 0, passes = 0;
			for (const WorldValueReader &v : kWorldValueReaders) {
				if (v.game != indy3 || !((v.room == cell && v.object == 500) || (v.room == corridor && v.object == 311))) continue;
				opens += v.kind == kWorldVerbOpen && !v.with && !v.need && v.reads == bit;
				keys += v.kind == kWorldVerbUse && v.with == 359 && !v.need && v.reads == bit;
				walks += v.room == cell && v.kind == kWorldVerbWalk && !v.with && !v.need && v.reads == 181;
			}
			for (const WorldRowVar &r : kWorldRowVars)
				if (r.game == indy3 && r.room == cell) { assert(r.object == 500 && r.kind == kWorldVerbWalk && r.value == 1 && worldKeptValue(indy3, r.var) && r.var >= 0x8000 + 1451 && r.var <= 0x8000 + 1457 && r.var != 0x8000 + 1456); ++passes; }
			assert(opens == 2 && keys == 2 && walks == 1 && passes == 6);
		}
	}
	std::puts("PASS: from 0374 the Last Crusade's cells in the catalog (Henry's cell drawn, their doors locked by their bits and the key, Henry found and the guards' passes let go as his is left)");
	// (From 0375) The Last Crusade's alarm by Henry's cell (room 31's 467):
	// its class 10 kept (kWorldKeptClasses' 34, kept 1 while it has it: its
	// game starts it without, armed), read by 466's and 467's Look and by
	// 466's Use with either pass (337, 520), each also by that pass's own
	// class 10 (kWorldValueAlsos: stamped or signed, kWorldClassValue + 26,
	// + 23); none of the others reads it; its export's version 42 on.
	{
		using namespace WorldCatalog;
		int indy3 = -1;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "indy3")) indy3 = g;
		assert(indy3 >= 0 && worldExportVersion("indy3") >= 42);
		const int alarm = kWorldClassValue + 34;
		const WorldKeptClass *k = worldKeptClass(indy3, alarm);
		assert(k && k->object == 467 && k->cls == 10 && worldKeptClassNumber(*k) == 10 && !worldKeptClassHas(*k, 0) && worldKeptClassValue(*k, true) == 1);
		assert((int)(sizeof(kWorldKeptClasses) / sizeof(kWorldKeptClasses[0])) == 324 /* (from 0633 324: room 61's 321 an exit, + 323; from 0631 323: the minefield, + 320 to + 322, + 281 to + 319 held; from 0590 281: + 238 to + 279 held, + 280 the lockup's crystal; from 0556 238) */ && /* (from 0542 222: the desert dig's hatch, + 220 and + 221, after + 216 to + 219, rows of no game; from 0540 216: the patrol halted, + 215; from 0539 215: the hand, + 214, after + 209 to + 213, rows of no game; from 0537 209: the string tied, + 208; from 0414 41; from 0418 42, The Dig's Brink trapped; from 0426 43, the ticket taker met, 583; from 0436 48; from 0446 51; from 0449 53; from 0452 54, The Dig's Maggie taken; from 0455 55, the radioman beaten, 593; from 0468 56: Monkey Island 2's leaflet given, + 55; from 0473 57: Monkey Island's meat drugged, + 56; from 0474 58: Monkey Island's foyer's door, + 57; from 0478 60: Full Throttle's bike and ramp at the gorge, + 58 and + 59; from 0489 62: Full Throttle's place kept for 0487 (+ 60) and its cave ramp, + 61; from 0491 64: kept + 60 and + 61, Monkey Island's Otis given the mints and his cake opened, + 62 and + 63; from 0493 70: Loom's room 46's holes, + 64 to + 69, after four stand-ins; from 0497 74: The Curse's dapper pirate, + 73, after + 60 to + 72 (rows of no game, other patches' slots); from 0498 72: + 61 to + 69 kept for others, The Dig's Maggie dead and the sixth light, + 70 and + 71; from 0499 73: + 60 to + 71 held, Fate of Atlantis's generator + 72) */ worldKeptValue(indy3, alarm) && worldKeptValueAs(indy3, alarm, 1) == 1 && !worldKeptStart(indy3, alarm));
		int looks = 0, uses = 0, alsos = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.reads != alarm) continue;
			assert(v.game == indy3 && v.room == 31 && !v.need && !v.bare && !v.powered && !v.later && !v.kids && !v.marks);
			looks += v.kind == kWorldVerbLook && !v.with && (v.object == 466 || v.object == 467);
			uses += v.kind == kWorldVerbUse && v.object == 466 && (v.with == 337 || v.with == 520);
			const int also = worldValueAlso(v);
			alsos += also == (v.with == 337 ? kWorldClassValue + 26 : v.with == 520 ? kWorldClassValue + 27 : -1);
		}
		assert(looks == 2 && uses == 2 && alsos == 2);
		for (const WorldValueAlso &a : kWorldValueAlsos) assert(a.reads != alarm || (a.game == indy3 && a.room == 31 && a.object == 466 && a.kind == kWorldVerbUse));
		// (Henry's captor's talk: global 104 begun itself over room 31,
		// reading nothing, actor 6 in costume 11, its end 115, the diary and
		// the old book its show menu's.)
		const WorldScriptTalk *t = worldScriptTalk(indy3, kWorldScriptTalk + 7);
		const WorldTalk *row = worldScriptTalkRow(indy3, kWorldScriptTalk + 7);
		assert((int)(sizeof(kWorldScriptTalks) / sizeof(kWorldScriptTalks[0])) == 21 && t && t->who == 6 && t->costume == 11 && t->color == 11 && !t->arg); // (from 0411 ten: the road guard's; from 0425 eleven: Berlin's; from 0426 twelve: the ticket taker's; from 0440 nineteen: the checkpoints'; from 0454 twenty: the bowl's; from 0455 twenty-one: the radioman's)
		assert(worldScriptTalkScript(*t, 0) == 104 && !t->scripts[1] && !t->scripts[2] && t->ends == 115 && !t->opens[0] && !t->opens[1]);
		assert(t->carries[0] == 68 && t->from[0] == 2 && t->carries[1] == 136 && t->from[1] == 7 && worldScriptTalkFrom(indy3, 136) == 7);
		assert(row && row->room == 31 && row->kind == kWorldVerbWalk && !row->reads && !row->also[0] && !row->gives);
		for (const WorldCatch &k : kWorldCatches) assert(k.talk != kWorldScriptTalk + 7);
	}
	std::puts("PASS: from 0375 the Last Crusade's alarm by Henry's cell in the catalog (467's class 10 kept, let go by a pass stamped or signed used with 466), his captor's talk (global 104 over room 31)");
	// (From 0376) The Last Crusade's capture: each cell's door (room 164 to
	// 166's 500, their corridors' 311) a locked door's (kWorldDoorLocks), its
	// catch while the cell is Henry's (181 at the cell's room) and the alarm
	// armed (kWorldClassValue + 34), Henry found as it begins (bit 1487); its
	// talk the captor's (kWorldScriptTalk + 7), shown as a screen (room 31),
	// caught by no guard; its capture at his talk's end 2 (115: talked past),
	// global 85: eight things taken, 180 at 403 (Indy's own clothes, kept 0),
	// bits 1430 and 1431 (kept), in room 25 at 177,103; its export's version
	// 43 on.
	{
		using namespace WorldCatalog;
		int indy3 = -1;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "indy3")) indy3 = g;
		assert(indy3 >= 0 && worldExportVersion("indy3") >= 43);
		const int talk = kWorldScriptTalk + 7, alarm = kWorldClassValue + 34;
		int doors = 0;
		for (const WorldDoorCatch &d : kWorldDoorCatches) {
			const WorldDoorLock *l = worldDoorLock(d.game, d.room, d.door);
			assert(d.game == indy3 && l && d.talk == talk && d.armed == alarm && d.var == 181 && d.sets == 0x8000 + 1487 && worldKeptValue(indy3, d.sets) && worldKeptValue(indy3, d.armed));
			assert(l->var == 0x8000 + 1437 + d.value - 164 && (d.door == 500 ? d.room == d.value : d.door == 311 && d.room == 295 - d.value));
			assert(worldDoorCatch(d.game, d.room, d.door) == &d);
			++doors;
		}
		assert(doors == 6 && !worldDoorCatch(indy3, 31, 466) && worldCatchScreen(indy3, 31) && !worldCatchScreen(indy3, 25));
		for (const WorldCatch &k : kWorldCatches) assert(k.talk != talk);
		const WorldCapture *c = worldCapture(indy3, talk);
		assert((int)(sizeof(kWorldCaptures) / sizeof(kWorldCaptures[0])) == 1 && c && c->end == 2 && c->script == 85 && c->room == 25 && c->x == 177 && c->y == 103);
		const int takes[kWorldCaptureTakes] = {403, 405, 406, 337, 520, 402, 359, 357};
		for (int t = 0; t < kWorldCaptureTakes; ++t) assert(c->takes[t] == takes[t]);
		assert(c->sets[0] == 180 && c->to[0] == 403 && (c->to[0] ^ worldKeptStart(indy3, 180)) == 0);
		for (int v = 1; v < 3; ++v) assert(c->sets[v] == 0x8000 + 1429 + v && c->to[v] == 1 && worldKeptValue(indy3, c->sets[v]) && worldKeptValueAs(indy3, c->sets[v], 1) == 1);
		assert(!worldCapture(indy3, kWorldScriptTalk + 6) && !worldCapture(0, talk));
	}
	std::puts("PASS: from 0376 the Last Crusade's capture in the catalog (Henry's cell's doors left with the alarm armed, his captor's talk begun; caught: eight things taken, his own clothes, bits 1430 and 1431, room 25)");
	// (From 0377) The Last Crusade's room 25 after the capture: its door (361)
	// shut and given class 6 by it (kWorldKeptClasses' 35, kept), a lock at 1
	// with no key (kWorldDoorLocks' `locked`), its Open read by it; Henry
	// (actor 2) put there with Indy, shown by his cast's costume (7), which
	// room 25's cast has; tied up there (kWorldTieds) by the capture's bits
	// 1430 and 1431, Henry the one rocked with, 4 across from 137 to 477, the
	// capture's spot on that grid, the suit of armor (365) at 397 freeing them
	// (367 shown, at 410 and 375, row 107), from 389 to 405 the end, its
	// rocking and its fire local scripts (202, 204); the fireplace (363) walked
	// into by bit 1487 while its back (364) is open, carrying the capture's
	// eight things (kWorldRowCarries) with Henry beside; its export's version
	// 44 on.
	{
		using namespace WorldCatalog;
		int indy3 = -1;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "indy3")) indy3 = g;
		assert(indy3 >= 0 && worldExportVersion("indy3") >= 44);
		const int lock = kWorldClassValue + 35;
		const WorldKeptClass *k = worldKeptClass(indy3, lock);
		assert(k && k->object == 361 && k->cls == 6 && worldKeptValue(indy3, lock) && worldKeptValueAs(indy3, lock, 1) == 1 && !worldKeptStart(indy3, lock));
		const WorldDoorLock *l = worldDoorLock(indy3, 25, 361);
		assert(l && l->var == lock && !l->key && l->locked == 1 && !worldDoorLock(indy3, 25, 363));
		int locked = 0, opens = 0, walks = 0;
		for (const WorldDoorLock &d : kWorldDoorLocks) locked += d.locked != 0 && !worldGuardianDoor(d.game, d.room, d.door); // (from 0513 not The Dig's Eye's: its own case)
		for (const WorldValueReader &v : kWorldValueReaders) {
			opens += v.game == indy3 && v.room == 25 && v.object == 361 && v.kind == kWorldVerbOpen && !v.with && !v.need && v.reads == lock;
			walks += v.game == indy3 && v.room == 25 && v.object == 363 && v.kind == kWorldVerbWalk && !v.with && v.need == 364 && v.reads == 0x8000 + 1487;
		}
		assert(locked == 2 && opens == 1 && walks == 1); // (from 0508 2: Monkey Island's circus tent too)
		const WorldCapture *c = worldCapture(indy3, kWorldScriptTalk + 7);
		assert(c && c->sets[3] == lock && c->to[3] == 1 && c->shut == 361 && c->actor == 2 && c->costume == 7);
		bool cast = false;
		for (const WorldCastGuest &g : kWorldCast) cast = cast || (g.game == indy3 && g.room == c->room && g.guest.costume == c->costume);
		assert(cast);
		const WorldTied *t = worldTied(indy3, 25);
		assert((int)(sizeof(kWorldTieds) / sizeof(kWorldTieds[0])) == 1 && t && t->bit == c->sets[1] && t->also == c->sets[2] && t->costume == c->costume && t->y == c->y);
		assert(t->step == 4 && t->least == 137 && t->most == 477 && t->least < c->x && c->x < t->most && (c->x - t->least) % t->step == 0 && t->verbVar == 59);
		for (int x : {t->freeX, t->burnFirst, t->burnLast}) assert((x - t->least) % t->step == 0 && x > c->x && x < t->most);
		assert(t->burnFirst < t->freeX && t->freeX < t->burnLast && t->freeX == 397 && t->burnFirst == 389 && t->burnLast == 405);
		assert(t->thing == 365 && t->shows == 367 && t->rock == 202 && t->fire == 204 && t->freedX == 410 && t->otherX == 375 && t->freedY == 107);
		assert(!worldTied(indy3, 31) && !worldTied(indy3 == 0 ? 1 : 0, 25));
		const WorldRowCarried *r = worldRowCarried(indy3, 25, 363, kWorldVerbWalk);
		assert((int)(sizeof(kWorldRowCarries) / sizeof(kWorldRowCarries[0])) == 3 && r && r->actor == c->actor && !worldRowCarried(indy3, 25, 363, kWorldVerbOpen) && !worldRowCarried(indy3, 25, 361, kWorldVerbWalk)); // (from 0484 Monkey Island 2's bar stool's too)
		for (int n = 0; n < kWorldRowCarriedMost; ++n) assert(r->things[n] == c->takes[n]);
	}
	std::puts("PASS: from 0377 the Last Crusade's room 25 in the catalog (its door locked by the capture, Henry put there; tied up, rocked to the suit of armor and freed; the fireplace's way out by Henry found, everything carried then taken)");
	// (From 0386) The lines said while tied up the game's own, recorded by its
	// export under kWorldTiedNeed (no other need of a value reader's: not a
	// thing carried's, an arrival's or a person's), four kinds; room 25's refusals from its
	// local 201 (verb in 59, the thing in 60), on Henry (the capture's actor)
	// and on the statue (362, a thing of room 25 but the suit); its export's
	// version 45 on.
	{
		using namespace WorldCatalog;
		int indy3 = -1;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "indy3")) indy3 = g;
		assert(indy3 >= 0 && worldExportVersion("indy3") >= 45 && kWorldTiedLines == 4 && kWorldTiedTooFar == 0 && kWorldTiedRefusedThing == 3);
		assert(kWorldTiedNeed != kWorldCarriedNeed && kWorldTiedNeed != kWorldArrivalAnswer && kWorldTiedNeed < kWorldPersonThing && kWorldTiedNeed < 0xFFFF);
		for (const WorldValueReader &v : kWorldValueReaders) assert(v.need != kWorldTiedNeed);
		const WorldTied *t = worldTied(indy3, 25);
		const WorldTiedRefuse *r = worldTiedRefuse(indy3, 25);
		assert(t && r && (int)(sizeof(kWorldTiedRefuses) / sizeof(kWorldTiedRefuses[0])) == 1 && r->refuse == 201 && r->objectVar == 60 && r->refused == 362 && r->refused != t->thing && r->objectVar != t->verbVar);
		assert(!worldTiedRefuse(indy3, 77) && !worldTiedRefuse(indy3 == 0 ? 1 : 0, 25));
	}
	std::puts("PASS: from 0386 the Last Crusade's lines while tied up in the catalog (recorded from its scripts under their own need: too far, freed, refused on Henry and on a thing)");
	// (From 0410) Room 77's ways by Henry found (bit 1487): its gate's two
	// (845, 846) walked, the motorcycle (847) used, its way (kWorldDoorVerbs)
	// on to room 35, and turned on, each read by 1487, the motorcycle's two by
	// the diary's owner too (kWorldValueAlsos); the diary (68) by owner 14, a
	// value kept of its own range (kWorldThingOwners), no other game's; the
	// fireplace's row bringing Henry along by the capture's costume; its
	// export's version 46 on.
	{
		using namespace WorldCatalog;
		int indy3 = -1;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "indy3")) indy3 = g;
		assert(indy3 >= 0 && worldExportVersion("indy3") >= 46);
		const int owned = kWorldThingOwned + 68, found = 0x8000 + 1487;
		const WorldThingOwner *o = worldThingOwner(indy3, owned);
		assert(o && o->object == 68 && o->owner == 14 && (int)(sizeof(kWorldThingOwners) / sizeof(kWorldThingOwners[0])) >= 8 /* (from 0643 Zak's golf club) */); // (from 0478 Full Throttle's goggles too; from 0489 its fender, three weapons and the fertilizer; from 0630 a shared table: at least, the RC car's battery after)
		assert(!worldThingOwner(indy3, owned + 1) && !worldThingOwner(indy3 == 0 ? 1 : 0, owned) && !worldThingOwner(indy3, kWorldThingPicture + 68));
		assert(worldKeptValue(indy3, owned) && worldKeptValueAs(indy3, owned, 1) == 1 && !worldKeptStart(indy3, owned) && !worldKeptClass(indy3, owned) && !worldCarriedValue(indy3, owned) && !worldPictureValue(indy3, owned));
		assert(kWorldThingOwned + 0x3FF < kWorldCarriedValue && kWorldThingOwned > kWorldAlsoCarried + 0xFF && kWorldThingOwned > kWorldSessionValue + 0xFF);
		int walks = 0, rides = 0, alsos = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != indy3 || v.room != 77) continue;
			assert(v.reads == found && !v.with && !v.need && !v.later && !v.marks);
			walks += (v.object == 845 || v.object == 846) && v.kind == kWorldVerbWalk;
			rides += v.object == 847 && (v.kind == kWorldVerbUse || v.kind == kWorldVerbTurnOn);
		}
		for (const WorldValueAlso &a : kWorldValueAlsos)
			if (a.game == indy3 && a.room == 77) { assert(a.object == 847 && a.reads == found && a.also == owned && !a.with); ++alsos; }
		assert(walks == 2 && rides == 2 && alsos == 2);
		assert(worldDoorVerb(indy3, 77, 847) == kWorldVerbUse && worldDoorVerb(indy3, 77, 845) == kWorldVerbWalk && worldLinkFrom(indy3, 77, 847) && worldLinkFrom(indy3, 77, 847)->target == 35);
		const WorldRowCarried *r = worldRowCarried(indy3, 25, 363, kWorldVerbWalk);
		const WorldCapture *c = worldCapture(indy3, kWorldScriptTalk + 7);
		assert(r && c && r->costume == c->costume && r->actor == c->actor);
	}
	std::puts("PASS: from 0410 the Last Crusade's room 77 in the catalog (its gate and motorcycle by Henry found, the ride by the diary's owner, Henry brought along from the fireplace)");
	// (From 0411) The road's first checkpoint (room 185, an instance of the
	// template room 72): a place of its map, no door; the motorcycle's away
	// rows into it; its guard's talk (global 95, actor 11, its show menu's
	// 519 and 241, his fight opened by 99 or 100) a catch in his own place,
	// passed for good by bit 1494, his fight a kind of the boxing past the
	// officer's, 7, within the module's 16 (kWorldRoadBoxers: global 94, Indy at 293 and him at 325
	// within the ring the boxing allows); on to room 35 by 522 at 36,112 once
	// past him, the diary's owner let go (kWorldCatchOnwards: global 117,
	// chained by 94); room 35's first entry clearing 116 to 189 by its gate
	// 1494, which no row reads and no export files (kWorldEntryClears), its
	// game's alone; its export's version 47 on.
	{
		using namespace WorldCatalog;
		int indy3 = -1;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "indy3")) indy3 = g;
		assert(indy3 >= 0 && worldExportVersion("indy3") >= 47);
		const WorldMap *map = worldMap(indy3);
		int places = 0;
		for (int i = 0; map && i < map->roomCount; ++i) places += map->rooms[i].room == 185 && map->rooms[i].resource == 72 && map->rooms[i].kind == 0;
		for (int i = 0; map && i < map->linkCount; ++i) assert(map->links[i].room != 185 && map->links[i].target != 185);
		assert(places == 1);
		assert(worldValueAway(indy3, 77, 847, kWorldVerbUse, 185) && worldValueAway(indy3, 77, 847, kWorldVerbTurnOn, 185));
		const int gate = 0x8000 + 1494, talk = kWorldScriptTalk + 9;
		const WorldScriptTalk *s = worldScriptTalk(indy3, talk);
		const WorldTalk *row = worldScriptTalkRow(indy3, talk);
		assert(s && row && row->room == 185 && s->who == 11 && s->costume == 79 && worldScriptTalkScript(*s, 0) == 95 && s->ends == 115 && s->opens[0] == 99 && s->opens[1] == 100);
		assert(s->carries[0] == 519 && s->carries[1] == 241 && worldScriptTalkFrom(indy3, 519) == 34 && worldScriptTalkFrom(indy3, 241) == 17);
		int catches = 0;
		for (const WorldCatch &c : kWorldCatches)
			if (c.game == indy3 && c.room == 185) { assert(c.talk == talk && c.passed == gate && c.passes == 2 && c.fights == 1 && c.kind == 8 && worldCatchBeaten(indy3, c) == gate && !c.search); ++catches; }
		assert(catches == 1);
		const WorldRoadBoxer *b = worldRoadBoxer(indy3, 185);
		const WorldBoxing *w = worldBoxing(indy3);
		assert(b && w && b->script == 94 && b->kind == 8 && b->kind > 7 && b->kind <= 16 && b->playedX == 293 && b->opponentX == 325 && !worldRoadBoxer(indy3, 193) && !worldRoadBoxer(indy3 == 0 ? 1 : 0, 185)); // (from 0440 186 to 192 too)
		const WorldCatchOnward *o = worldCatchOnward(indy3, 185);
		// (From 0425 on to Berlin's rally, room 46, which 117 loads itself,
		// Indy at 182,109.)
		assert(o && o->script == 94 && o->chain == 117 && o->to == 46 && !o->arrival && o->x == 182 && o->y == 109 && !o->clears && o->thing == 68 && o->owner == 1 && !worldCatchOnward(indy3, 140));
		const WorldEntryClear *e = worldEntryClear(indy3, 35);
		assert(e && e->gate == gate && e->first == 116 && e->last == 189 && worldEntryClearGate(indy3, gate) && !worldEntryClearGate(indy3, gate + 1) && !worldEntryClear(indy3, 36));
		assert(!worldKeptValue(indy3, gate) && !worldKeptStart(indy3, gate));
		for (int g = 0; g < games; ++g) assert(g == indy3 || (!worldEntryClear(g, 35) && !worldEntryClearGate(g, gate)));
		int inRun = 0;
		for (const WorldKeptValue &k : kWorldKeptValues) inRun += k.game == indy3 && k.var >= e->first && k.var <= e->last;
		assert(inRun == 6); // (118, 132, 180, 181 and 182; from 0427 116, the zeppelin's alarm)
		for (const WorldValueReader &v : kWorldValueReaders) assert(v.game != indy3 || (v.reads != gate && worldValueAlso(v) != gate));
	}
	std::puts("PASS: from 0411 the Last Crusade's road's first checkpoint and room 35's first entry in the catalog (room 185 a place, its guard's catch, fight and way on, the castle's values cleared)");
	// (From 0425) Berlin's rally (room 46, its own resource): a place of its
	// map, no door, reached from room 185 alone (kWorldAnswerPlaces), its
	// way on there (kWorldCatchOnwards, above); its talk global 117 begun by
	// itself, reading nothing, no end value (kWorldScriptTalks' eleventh:
	// actor 9 in costume 17, colour 15, its show menu's 519 and 241), played
	// in room 45 too (kWorldTalksElsewhere), a catch in its own place with no
	// end passing it and no fight, over once the airport is reached (bit
	// 1494, its first entry's gate); its show menu with no cancel while 117
	// runs, its verb script 18 (kWorldTalkShowsBare); its steps may end the
	// game (global 83: kWorldTalkGameEnds), of no other place; its export's
	// version 48 on.
	{
		using namespace WorldCatalog;
		int indy3 = -1;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "indy3")) indy3 = g;
		assert(indy3 >= 0 && worldExportVersion("indy3") >= 48);
		const WorldMap *map = worldMap(indy3);
		int places = 0, from = 0;
		for (int i = 0; map && i < map->roomCount; ++i) places += map->rooms[i].room == 46 && map->rooms[i].resource == 46 && map->rooms[i].kind == 0;
		for (int i = 0; map && i < map->linkCount; ++i) assert(map->links[i].room != 46 && map->links[i].target != 46 && map->links[i].room != 45 && map->links[i].target != 45);
		for (const WorldAnswerPlace &p : kWorldAnswerPlaces) from += p.game == indy3 && p.room == 46 && p.from == 185 && !p.back && !p.backRoom;
		assert(places == 1 && from == 1 && worldRoomKind(indy3, 45) < 0);
		const int gate = 0x8000 + 1494, talk = kWorldScriptTalk + 10;
		const WorldScriptTalk *s = worldScriptTalk(indy3, talk);
		const WorldTalk *row = worldScriptTalkRow(indy3, talk);
		assert(s && row && row->room == 46 && !row->reads && s->who == 9 && s->costume == 17 && s->color == 15 && s->x == 182 && s->y == 109 && worldScriptTalkScript(*s, 0) == 117 && !s->ends && !s->opens[0] && !s->opens[1]);
		const WorldTalkBegin *begun = worldTalkBegin(indy3, 46, talk);
		assert(s->carries[0] == 519 && s->carries[1] == 241 && s->from[0] == 34 && s->from[1] == 17 && begun && begun->var == kWorldThingOwned + 68 && begun->value == 1 && !begun->x && !begun->y);
		assert(worldThingOwner(indy3, kWorldThingOwned + 68) && worldThingOwner(indy3, kWorldThingOwned + 68)->owner == 14 && worldScriptTalkFrom(indy3, 68) == 2);
		const WorldTalkElsewhere *e = worldTalkElsewhere(indy3, 46, talk, kWorldVerbWalk);
		assert(e && e->rooms[0] == 45 && !e->rooms[1] && !e->least);
		int catches = 0;
		for (const WorldCatch &c : kWorldCatches)
			if (c.game == indy3 && c.room == 46) { assert(c.talk == talk && c.passed == gate && !c.passes && !c.fights && !c.kind && worldCatchBeaten(indy3, c) == gate && !c.search); ++catches; }
		assert(catches == 1 && !worldCatchOnward(indy3, 46) && worldCatchOnward(indy3, 185)->to == 46 && worldEntryClear(indy3, 35)->gate == gate);
		int bare = 0;
		for (const WorldTalkShowBare &b : kWorldTalkShowsBare) { assert(worldTalkShow(b.game) && b.script > 0 && b.verbScript > 0); bare += b.game == indy3 && b.script == 117 && b.verbScript == 18; }
		assert(bare == 1 && (int)(sizeof(kWorldTalkShowsBare) / sizeof(kWorldTalkShowsBare[0])) == 1);
		const WorldTalkGameEnd *end = worldTalkGameEnd(indy3, 46);
		assert(end && end->script == 83 && !worldTalkGameEnd(indy3, 185) && !worldTalkGameEnd(indy3, 45) && (int)(sizeof(kWorldTalkGameEnds) / sizeof(kWorldTalkGameEnds[0])) == 2); // (from 0612 two: Day of the Tentacle's lab too)
		for (int g = 0; g < games; ++g) assert(g == indy3 || !worldTalkGameEnd(g, 46));
	}
	std::puts("PASS: from 0425 the Last Crusade's Berlin in the catalog (room 46 a place past the first checkpoint, global 117's talk, its show menu with no cancel, its game's end)");
	// (From 0426) The zeppelin's ticket taker (room 39): his talk global 93
	// begun by itself, reading nothing (kWorldScriptTalks' twelfth: actor 10
	// in costume 4, colour 3, at 155,118, Indy at 123,118, the tickets 534
	// and 535 of room 35 carried, its end 115, neither opening), a catch in
	// his own place, met for good by 583's class 6 (a class kept), passed at
	// 2, a fight at 1 (kind 9: kWorldRoadBoxers, global 92's inline, no
	// branch by its place), begun met (kWorldTalkBegins: the export's
	// alone), its end read by global 92 at 2 or more
	// (kWorldCatchEnds), of no other place; no way on; its export's version
	// 49 on. The biplane too (kWorldFlights).
	{
		using namespace WorldCatalog;
		int indy3 = -1;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "indy3")) indy3 = g;
		assert(indy3 >= 0 && worldExportVersion("indy3") >= 49);
		const int talk = kWorldScriptTalk + 11, met = kWorldClassValue + 42;
		const WorldScriptTalk *s = worldScriptTalk(indy3, talk);
		const WorldTalk *row = worldScriptTalkRow(indy3, talk);
		assert(s && row && row->room == 39 && !row->reads && s->who == 10 && s->costume == 4 && s->color == 3 && s->whoX == 155 && s->whoY == 118 && s->x == 123 && s->y == 118);
		assert(worldScriptTalkScript(*s, 0) == 93 && s->ends == 115 && !s->opens[0] && !s->opens[1] && s->carries[0] == 534 && s->carries[1] == 535 && s->from[0] == 35 && s->from[1] == 35);
		const WorldKeptClass *k = worldKeptClass(indy3, met);
		assert(k && k->object == 583 && k->cls == 6 && worldKeptValue(indy3, met) && worldKeptValueAs(indy3, met, 1) == 1);
		const WorldTalkBegin *begun = worldTalkBegin(indy3, 39, talk);
		assert(begun && begun->var == met && begun->value == 1 && !begun->x && !begun->y);
		int catches = 0;
		for (const WorldCatch &c : kWorldCatches)
			if (c.game == indy3 && c.room == 39) { assert(c.talk == talk && c.passed == met && c.passes == 2 && c.fights == 1 && c.kind == 9 && worldCatchBeaten(indy3, c) == met && !c.search && !c.type); ++catches; }
		assert(catches == 1 && !worldCatchOnward(indy3, 39));
		const WorldRoadBoxer *b = worldRoadBoxer(indy3, 39);
		assert(b && b->script == 92 && b->kind == 9 && b->kind != worldRoadBoxer(indy3, 185)->kind && b->kind <= 16 && b->playedX == s->x && b->opponentX == s->whoX);
		const WorldCatchEnd *e = worldCatchEnd(indy3, 39);
		assert(e && e->script == 92 && e->at == 2 && !worldCatchEnd(indy3, 185) && !worldCatchEnd(indy3, 46) && (int)(sizeof(kWorldCatchEnds) / sizeof(kWorldCatchEnds[0])) == 1);
		for (int g = 0; g < games; ++g) assert(g == indy3 || !worldCatchEnd(g, 39));
		const WorldMap *map = worldMap(indy3);
		int places = 0;
		for (int i = 0; map && i < map->roomCount; ++i) places += map->rooms[i].room == 39;
		assert(places == 1);
		// (The biplane, kWorldFlights: room 41's 601 by its Walk, 117 at 9 and
		// bit 1499, room 70 flown (201 begins it, 209 ends it), on to room 71;
		// its values kept as a flight's, of no other game, not kept values of
		// kWorldKeptValues (no reader of theirs filed yet).)
		const WorldFlight *f = worldFlight(indy3);
		assert(f && worldFlightAt(indy3, 41, 601, kWorldVerbWalk) == f && !worldFlightAt(indy3, 41, 601, kWorldVerbUse) && !worldFlightAt(indy3, 40, 601, kWorldVerbWalk));
		assert(f->flight == 70 && f->begins == 201 && f->ends == 209 && f->to == 71 && f->planes == 117 && f->planesAt == 9 && f->bit == 0x8000 + 1499 && f->shot == 99);
		assert(worldFlightValue(indy3, 117) && worldFlightValue(indy3, 99) && worldFlightValue(indy3, 0x8000 + 1499) && !worldFlightValue(indy3, 116) && (int)(sizeof(kWorldFlights) / sizeof(kWorldFlights[0])) == 1);
		assert(!worldKeptValue(indy3, 117) && !worldKeptValue(indy3, 99) && !worldKeptValue(indy3, 0x8000 + 1499));
		for (int g = 0; g < games; ++g) assert(g == indy3 || (!worldFlight(g) && !worldFlightValue(g, 117)));
		int to = 0;
		for (int i = 0; map && i < map->roomCount; ++i) to += map->rooms[i].room == f->to || map->rooms[i].room == f->room;
		assert(to == 2);
		// (The ticket taker's Local[2] counted up to 1, kWorldTalkCounts; Rapp
		// Scallion's variable as before.)
		assert(worldTalkLocalCounted(indy3, 93, 2, 5) == 1 && worldTalkLocalCounted(indy3, 93, 2, 0) == 0 && worldTalkLocalCounted(indy3, 93, 1, 5) == 5 && worldTalkLocalCounted(indy3, 92, 2, 5) == 5);
		assert(worldTalkCounted(indy3, 0, 5) == 5 && worldTalkLocalCounted(1, 0, 0, 7) == 7);
	}
	std::puts("PASS: from 0426 the Last Crusade's zeppelin's ticket taker and biplane in the catalog (room 39, global 93's talk, his catch met for good by 583's class, his end read by 92, his fight inline; room 41's 601 into the flight, on to room 71)");
	// (From 0427) The zeppelin's alarm, 116: room 39's entry sets it to 1
	// only while the ticket taker is not met (kWorldEntryValues' `unless`,
	// 583's class kept, 40), kept at 1 to 3 (global 79's 2, room 40's 3),
	// cleared by the airport's first entry (kWorldEntryClears' run); no other
	// row has an `unless` (from 0515 but The Dig's lockup's bit 170); not a flight's value.
	{
		using namespace WorldCatalog;
		int indy3 = -1;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "indy3")) indy3 = g;
		assert(indy3 >= 0 && worldExportVersion("indy3") >= 50);
		int rows = 0, unlessRows = 0;
		for (const WorldEntryValue &e : kWorldEntryValues) {
			unlessRows += e.unless != 0;
			if (e.game == indy3 && e.room == 39) { assert(e.var == 116 && e.value == 1 && e.unless == kWorldClassValue + 42 && worldKeptValue(indy3, e.unless)); ++rows; }
		}
		assert(rows == 1 && unlessRows == 4); // (from 0505 2: Sam & Max's room 25's bit 67 too; from 0515 3: The Dig's lockup's bit 170 too, by 57: see its own test; from 0590 4: its crystals too, likewise)
		assert(worldKeptValue(indy3, 116) && worldKeptValueAs(indy3, 116, 3) == 3 && worldKeptValueAs(indy3, 116, 4) < 0 && !worldKeptStart(indy3, 116) && !worldFlightValue(indy3, 116));
		const WorldEntryClear *c = worldEntryClear(indy3, 35);
		assert(c && c->first <= 116 && c->last >= 116);
		for (int g = 0; g < games; ++g) assert(g == indy3 || !worldKeptValue(g, 116));
		// (The road's guards, both timed by the export: kWorldRoadBoxers,
		// kinds within the module's 16.)
		int road = 0;
		for (const WorldRoadBoxer &r : kWorldRoadBoxers) { assert(r.game == indy3 && r.kind >= 8 && r.kind <= 17); ++road; }
		assert(road == 10); // (from 0440 the checkpoints' seven too; from 0455 the radioman's)
	}
	std::puts("PASS: from 0427 the Last Crusade's zeppelin's alarm in the catalog (116 set by room 39's entry while the ticket taker is not met, kept, cleared at the airport)");
	// (From 0440) The road's car and its checkpoints: room 71's 793 (its
	// Walk, in its picture 1) on to the checkpoint the planes left, the
	// biplane's bit and the alarm choose (kWorldRoadCars: 189 - 117 / 3 +
	// 116, else 192 - 117 / 3, 117 within 3 to 18 when not 0), always one of
	// 186 to 192 for the flight's 0 to 9 and the alarm's 0 to 3; the health
	// (193) the car's 1000, gaining 250 at most 1000 at each map, not a value
	// kept of its rows; each checkpoint 186 to 192 a place of resource 72 with
	// no door, from room 71, its guard's talk (global 95, actor 11 in costume
	// 79, his colour by the room) a catch passed by none with a fight of
	// kinds 10 to 16 (global 94's), and on by the map (global 110) to the
	// next, past 192 room 81; 101 as 94 sets it before each talk
	// (kWorldTalkPlaceSets); its export's version 51 on.
	{
		using namespace WorldCatalog;
		int indy3 = -1;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "indy3")) indy3 = g;
		assert(indy3 >= 0 && worldExportVersion("indy3") >= 51);
		const WorldRoadCar *car = worldRoadCarAt(indy3, 71, 793, kWorldVerbWalk);
		assert(car && worldRoadCar(indy3) == car && car->picture == 1 && car->planes == 117 && car->bit == 0x8000 + 1499 && car->alarm == 116 && car->map == 110 && car->health == 193);
		assert(!worldRoadCarAt(indy3, 71, 793, kWorldVerbUse) && !worldRoadCarAt(indy3, 70, 793, kWorldVerbWalk) && !worldRoadCar(indy3 == 0 ? 1 : 0));
		const WorldFlight *flight = worldFlight(indy3);
		assert(flight && flight->planes == car->planes && flight->bit == car->bit && flight->to == car->room && worldKeptValue(indy3, car->alarm));
		for (int planes = 0; planes <= flight->planesAt; ++planes)
			for (int alarm = 0; alarm <= 3; ++alarm) { const int to = worldRoadCarStart(*car, planes, true, alarm); assert(to >= car->first && to <= car->last); }
		assert(worldRoadCarStart(*car, 6, true, 1) == 188 && worldRoadCarStart(*car, 0, true, 0) == 189 && worldRoadCarStart(*car, 2, true, 0) == 188 && worldRoadCarStart(*car, 9, true, 0) == 186);
		assert(worldRoadCarStart(*car, 0, true, 3) == 192 && worldRoadCarStart(*car, 30, false, 0) == 186 && worldRoadCarStart(*car, 0, false, 2) == 192);
		assert(worldRoadCarNext(*car, 186) == 187 && worldRoadCarNext(*car, 191) == 192 && worldRoadCarNext(*car, 192) == 81 && !worldRoadCarNext(*car, 185) && !worldRoadCarNext(*car, 193));
		assert(worldRoadCarHealth(*car, 1000) == 1000 && worldRoadCarHealth(*car, 600) == 850 && worldRoadCarHealth(*car, 0) == 250 && worldRoadCarHealth(*car, car->healthAt) == 1000);
		assert(worldRoadCarValue(indy3, 193) && !worldRoadCarValue(indy3, 117) && !worldKeptValue(indy3, 193) && !worldFlightValue(indy3, 193) && worldRoadCarMap(indy3, 110) == car && !worldRoadCarMap(indy3, 117));
		assert(!worldRoadCarRoom(indy3, 185) && worldRoadCarRoom(indy3, 186) && worldRoadCarRoom(indy3, 192) && !worldRoadCarRoom(indy3, 81));
		const WorldMap *map = worldMap(indy3);
		static const short colors[] = {9, 13, 11, 12, 3, 5, 7};
		int kinds = 0, sets = 0;
		for (int room = car->first; room <= car->last; ++room) {
			const int k = room - car->first, talk = kWorldScriptTalk + 12 + k;
			int places = 0;
			for (int i = 0; map && i < map->roomCount; ++i) places += map->rooms[i].room == room && map->rooms[i].resource == 72 && map->rooms[i].kind == 0;
			for (int i = 0; map && i < map->linkCount; ++i) assert(map->links[i].room != room && map->links[i].target != room);
			assert(places == 1 && worldNoWayBackInto(indy3, room));
			int from = 0;
			for (const WorldAnswerPlace &p : kWorldAnswerPlaces) from += p.game == indy3 && p.room == room && p.from == car->room && !p.back && !p.backRoom;
			assert(from == 1);
			const WorldScriptTalk *t = worldScriptTalk(indy3, talk);
			const WorldTalk *row = worldScriptTalkRow(indy3, talk);
			assert(t && row && row->room == room && !row->reads && t->who == 11 && t->costume == 79 && t->color == colors[k] && worldScriptTalkScript(*t, 0) == 95 && t->ends == 115 && t->opens[0] == 99 && t->opens[1] == 100);
			int catches = 0;
			for (const WorldCatch &c : kWorldCatches)
				if (c.game == indy3 && c.room == room) { assert(c.talk == talk && !c.passed && c.passes == 2 && c.fights == 1 && c.kind == 10 + k && !c.type && !worldCatchBeaten(indy3, c) && !c.search); ++catches; }
			assert(catches == 1);
			const WorldRoadBoxer *b = worldRoadBoxer(indy3, room);
			assert(b && b->script == 94 && b->kind == 10 + k && b->kind <= 16 && b->playedX == 293 && b->opponentX == 325);
			kinds |= 1 << b->kind;
			const WorldCatchOnward *o = worldCatchOnward(indy3, room);
			assert(o && o->script == 94 && o->chain == car->map && o->to == worldRoadCarNext(*car, room) && !o->arrival && !o->clears && !o->thing && !o->owner);
			assert(room < car->last ? o->x == car->x && o->y == car->y : o->x == 140 && o->y == 108);
			for (const WorldTalkPlaceSet &p : kWorldTalkPlaceSets)
				if (p.game == indy3 && p.room == room) { assert(p.talk == talk && p.script == 94 && p.var == 101 && p.value == (room == 186 || room == 187 || room == 189 || room == 191)); ++sets; }
		}
		assert(kinds == 0x7F << 10 && sets == 7 && worldRoomKind(indy3, car->end) >= 0 && !worldCatchOnward(indy3, car->end));
		for (const WorldTalkPlaceSet &p : kWorldTalkPlaceSets) assert(p.game == indy3 && (p.room == 185 ? p.talk == kWorldScriptTalk + 9 && !p.value : worldRoadCarRoom(indy3, p.room)));
		// (The zeppelin's radio, room 40's 594: its Open, Push and Pull,
		// reading nothing, leave the alarm at 3, a value kept.)
		int radio = 0;
		for (const WorldValueReader &v : kWorldValueReaders)
			if (v.game == indy3 && v.room == 40 && v.object == 594) { assert(!v.with && !v.reads && !v.later && (v.kind == kWorldVerbOpen || v.kind == kWorldVerbPush || v.kind == kWorldVerbPull)); ++radio; }
		assert(radio == 3 && worldKeptValueAs(indy3, car->alarm, 3) == 3);
	}
	std::puts("PASS: from 0440 the Last Crusade's road's car and checkpoints 186 to 192 in the catalog (room 71's 793, global 110's map and the health it carries, each guard's talk, fight and way on, on to room 81; room 40's radio setting the alarm at 3)");
	// (From 0441) Room 81's first entry: while bit 1502 is clear, every thing
	// carried but the whip (202) and the diary (68) taken, 1502 set
	// (kWorldEntryTakes: its gate a bit, no value kept of kWorldKeptValues nor
	// a gate of kWorldEntryClears; the road's last way on goes there); room
	// 38's bowl (582) no door, its doorway (575) still room 39's; its export's
	// version 52 on.
	{
		using namespace WorldCatalog;
		int indy3 = -1;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "indy3")) indy3 = g;
		assert(indy3 >= 0 && worldExportVersion("indy3") >= 52);
		const WorldEntryTake *t = worldEntryTake(indy3, 81);
		assert(t && t->gate == 0x8000 + 1502 && worldEntryTakeGate(indy3, t->gate) && !worldEntryTakeGate(indy3, 0x8000 + 1494) && !worldEntryClearGate(indy3, t->gate));
		assert(worldEntryTakeKeeps(*t, 202) && worldEntryTakeKeeps(*t, 68) && !worldEntryTakeKeeps(*t, 337) && !worldEntryTakeKeeps(*t, 0) && !worldKeptValue(indy3, t->gate));
		assert(!worldEntryTake(indy3, 82) && !worldEntryTake(indy3 == 0 ? 1 : 0, 81) && (int)(sizeof(kWorldEntryTakes) / sizeof(kWorldEntryTakes[0])) == 1);
		const WorldCatchOnward *last = worldCatchOnward(indy3, 192);
		assert(last && last->to == 81 && last->x == 140 && last->y == 108);
		assert(!worldLinkFrom(indy3, 38, 582) && worldLinkFrom(indy3, 38, 575) && worldLinkFrom(indy3, 38, 575)->target == 39);
	}
	std::puts("PASS: from 0441 the Last Crusade's room 81 taking all carried but the whip and the diary the first time, in the catalog; room 38's bowl no door");
	// (From 0442) A verb its game turns on only where it offers it (its
	// switch to another of its players): optional, not offered, neither drawn
	// (the picture as it is there) nor tapped nor lit when chosen; offered,
	// drawn in its verbs' usual colour (the picture's where Open's lit
	// drawing differs: 1) where its own lit drawing differs from the picture,
	// tapped; let go when no longer offered while chosen. The Last Crusade's
	// rows: Indy (verb 33, actor 1, costume 2, its lead) and Henry (34, actor
	// 2, costume 7, holding the coins, 843, which its start gives from room
	// 76: a row of kWorldStartThings), offered in rooms 35 and 38 to 40, not
	// 36 nor 41; both "New kid" verbs of its; its export's version 53 on.
	{
		const std::vector<uint8_t> data = panelBytes([] { Spec s; s.switchVerb = true; return s; }());
		Panel::Panel p;
		assert(p.load(data.data(), data.size(), error) && p.source().verbs.size() == 3 && p.source().verbs[2].kind == kNewKid && p.source().verbs[2].id == 34);
		p.layout(400, 1000, 100, 3.0, 2.5); // (as above: from 120, panel x at 120 + 2.5x, y at 100 + 3y)
		std::vector<uint32_t> before, canvas;
		p.compose(before);
		assert(p.tappable(p.source().verbs[2]) && p.hit(120 + 21 * 2.5, 100 + 10 * 3).verb == 2);
		assert(p.setOffered({34}, 0) && !p.setOffered({34}, 0) && p.offered() == 0 && !p.tappable(p.source().verbs[2]) && p.tappable(p.source().verbs[0]));
		assert(p.hit(120 + 21 * 2.5, 100 + 10 * 3).verb < 0 && p.hit(120 + 3 * 2.5, 100 + 3 * 3).verb == 0);
		p.compose(canvas);
		assert(canvas == before);
		p.select(2);
		p.compose(canvas);
		assert(canvas == before);
		assert(p.setOffered({34}, 34) && p.selected() == 2 && p.tappable(p.source().verbs[2]) && p.hit(120 + 21 * 2.5, 100 + 10 * 3).verb == 2);
		p.select(-1);
		p.compose(canvas);
		for (int y = 9; y < 12; ++y)
			for (int x = 20; x < 26; ++x) {
				const int i = (y - 9) * 6 + x - 20;
				assert(canvas[(size_t)y * 64 + x] == (i % 2 ? rgb(1) : rgb((y * 64 + x) % 5 + 1)));
			}
		for (size_t i = 0; i < canvas.size(); ++i) if (i % 64 < 20 || i % 64 >= 26 || i / 64 < 9 || i / 64 >= 12) assert(canvas[i] == before[i]);
		p.select(2);
		assert(p.setOffered({34}, 0) && p.selected() == -1);
		using namespace WorldCatalog;
		int indy3 = -1;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "indy3")) indy3 = g;
		assert(indy3 >= 0 && worldExportVersion("indy3") >= 53);
		const WorldSwitch *indy = worldSwitch(indy3, 33), *henry = worldSwitch(indy3, 34);
		assert(indy && indy->actor == 1 && indy->costume == 2 && !indy->holds && henry && henry->actor == 2 && henry->costume == 7 && henry->holds == 843);
		assert(worldSwitchOf(indy3, 7) == henry && worldSwitchOf(indy3, 2) == indy && !worldSwitchOf(indy3, 4) && worldSwitchActor(indy3, 2) && !worldSwitchActor(indy3, 10));
		assert(worldVerbKind(indy3, 33) == kWorldVerbNewKid && worldVerbKind(indy3, 34) == kWorldVerbNewKid && !worldSwitch(indy3, 13));
		for (int room : {35, 38, 39, 40}) assert(worldSwitchPlace(indy3, room));
		for (int room : {34, 36, 37, 41, 25, 81}) assert(!worldSwitchPlace(indy3, room));
		bool lead = false;
		for (const WorldLead &l : kWorldLeads) lead = lead || (l.game == indy3 && l.costume == indy->costume);
		const WorldStartThing *coins = worldStartThing(indy3, 843);
		assert(lead && coins && coins->room == 76 && !coins->entry && worldStartBit(indy3, 843) == 1 && worldStartBit(indy3, 202) == 0);
		for (const WorldSwitch &w : kWorldSwitches) assert(w.game == indy3 || worldSwitchChooses(w.game) || !worldSwitchPlace(w.game, 1)); // (from 0640 but Zak's, which lists its players)
	}
	std::puts("PASS: from 0442 a verb its game turns on only where it offers it drawn and tapped only then; the Last Crusade's switch to Henry and back, his coins, in the catalog");
	// (From 0640) Zak McKracken's four players (kWorldSwitches): one verb, 45,
	// for all (its kWorldVerbs row a New kid), listed to pick from; actors and
	// costumes 1 to 4; offered in its places but the guru's (19) and the
	// plane's inside (11), only while the mail box (169) is locked (Annie
	// joined), kept so (kWorldThingStates, kWorldKeptValues); the verb added
	// later to its panel (kWorldPanelLates: global 19 by 199 and 169); room 6's
	// 176 and 179 answering Annie apart (`kids` rows of an oldest game); the
	// players' values in their own ranges; zak-v43.
	{
		using namespace WorldCatalog;
		int zak = -1, indy3 = -1;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		for (int g = 0; g < games; ++g) { if (sameId(kWorldGames[g].gameid, "zak")) zak = g; if (sameId(kWorldGames[g].gameid, "indy3")) indy3 = g; }
		assert(zak >= 0 && indy3 >= 0 && worldExportVersion("zak") >= 43);
		int rows = 0;
		for (const WorldSwitch &w : kWorldSwitches) if (w.game == zak) { ++rows; assert(w.verb == 45 && w.actor == w.costume && w.actor >= 1 && w.actor <= 4 && !w.holds && worldSwitchOfActor(zak, w.actor) == &w); }
		assert(rows == 4 && worldSwitch(zak, 45) && worldSwitch(zak, 45)->actor == 1 && worldSwitchChooser(zak, 45) && worldSwitchChooses(zak) && !worldSwitchChooses(indy3) && !worldSwitchChooser(indy3, 33));
		assert(worldVerbKind(zak, 45) == kWorldVerbNewKid && !worldSwitch(zak, 46) && worldSwitchOf(zak, 2)->actor == 2 && !worldSwitchOf(zak, 5));
		for (int room : {1, 5, 6, 10, 12, 18, 20, 133, 150, 185, 206, 220}) assert(worldSwitchPlace(zak, room));
		for (int room : {11, 19, 221, 0}) assert(!worldSwitchPlace(zak, room));
		int gates = 0;
		for (const WorldSwitchGate &g : kWorldSwitchGates) if (g.game == zak) { ++gates; assert(g.var == kWorldThingCharged + 169 && g.value == 1 && worldKeptValue(zak, g.var)); }
		const WorldThingState *box = worldThingState(zak, kWorldThingCharged + 169);
		assert(gates == 1 && box && box->object == 169);
		int lates = 0;
		for (const WorldPanelLate &l : kWorldPanelLates) if (l.game == zak) { ++lates; assert(l.script == 19 && l.var == 199 && l.value == 1 && l.object == 169); }
		assert(lates == 1);
		int annie = 0, others = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != zak || !v.kids || (v.room == 5 && v.object == 169) || v.room == 133 || v.room == 151) continue; // (from 0641 the mail box's, from 0642 the sentry's, from 0643 the shaman's: see below)
			assert(v.room == 6 && (v.object == 176 || v.object == 179) && !v.need && !v.reads && !v.with && worldValueNeed(v) == kWorldKidsNeed + v.kids);
			for (int k = 0; k < 16; ++k) if (v.kids & 1 << k) assert(worldSwitchOfActor(zak, k));
			if (v.kids == 1 << 2) ++annie; else if (v.kids == (1 << 1 | 1 << 3 | 1 << 4)) ++others; else assert(false);
		}
		assert(annie >= 7 && others == annie);
		assert(worldPlayerValue(zak, kWorldPlayerHeld) && worldPlayerValue(zak, kWorldPlayerHeld + 774) && worldPlayerValue(zak, kWorldPlayerAt + 3 * 4 + 2) && !worldPlayerValue(zak, kWorldPlayerAt + 16) && !worldPlayerValue(indy3, kWorldPlayerHeld + 1));
		// (The ranges, as the coordinator's ledger assigns them: none overlaps
		// another, nor kWorldArrayValue's, nor the values and requests beside.)
		struct Range { int from, to; }; // [from, to)
		const Range values[] = {{kWorldPlayerAt, kWorldPlayerAt + 16}, {kWorldPlayerHeld, kWorldPlayerHeld + 0x400},
			{kWorldArrayValue, kWorldArrayValue + kWorldArrayMost * kWorldArrayRows}, {kWorldKidsNeed, kWorldKidsNeed + 0x100},
			{kWorldStartGiven, kWorldStartGivenRows + 1}, {kWorldClassValue, kWorldClassValue + 1}};
		// (Each of the two, the first, against every other; the others' own
		// spans, as 0x4000 + kids and kWorldStartGiven, are not this check's.)
		for (int i = 0; i < 2; ++i) for (const Range &y : values) assert(&values[i] == &y || values[i].to <= y.from || y.to <= values[i].from);
		const Range requests[] = {{kWorldSandboxSwitchRequest, kWorldSandboxSwitchRequest + 8}, {kWorldSandboxRequest, kWorldSandboxTripRequest},
			{kWorldSandboxTripRequest, kWorldSandboxTripRequest + 10}, {kWorldSandboxGameRequest, kWorldSandboxGameRequest + games},
			{kWorldStoryModeRequest, kWorldStoryRequest + 1}};
		for (const Range &y : requests) assert(&requests[0] == &y || requests[0].to <= y.from || y.to <= requests[0].from);
		for (int a = 1; a <= 7; ++a) if (worldSwitchOfActor(zak, a)) assert(kWorldPlayerAt + 3 * a + 2 < kWorldPlayerAt + 16); // (each player's three)
		for (int i = 0; i < (int)(sizeof(kWorldSwitches) / sizeof(kWorldSwitches[0])); ++i) // (a listed row's request, kWorldSandboxSwitchRequest + its index in the table: within the 8)
			if (worldSwitchChooser(kWorldSwitches[i].game, kWorldSwitches[i].verb)) assert(i < 8);
	}
	std::puts("PASS: from 0640 Zak's four players switched between by one verb listing them, while Annie has joined, in its places, the verb added later to its panel, room 6 answering Annie apart, in the catalog");
	// (From 0641) Annie joins: room 5's mail box (169) used with a thing of
	// class 32 (55, 56, 33) by Zak (kids 1 << 1) and by the others (Annie,
	// Melissa, Leslie), each reading 169's lock; 169's Open and the door 162's
	// Open reading their locks (kWorldThingStates, kWorldKeptValues; 162 kept
	// as it differs from its start, kWorldKeptStarts); 162's box 14 exported
	// on and switched by it; global script 62 played on into room 6 with what
	// it leaves there (kWorldComesBacks `to` and `keeps`); zak-v44.
	{
		using namespace WorldCatalog;
		int zak = -1;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "zak")) zak = g;
		assert(zak >= 0 && worldExportVersion("zak") >= 44);
		int zakUses = 0, othersUses = 0, opens = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != zak || v.room != 5 || (v.object != 169 && v.object != 162)) continue;
			if (v.kind == kWorldVerbUse) {
				assert(v.object == 169 && (v.with == 55 || v.with == 56 || v.with == 33) && v.reads == kWorldThingCharged + 169 && !v.need && worldValueNeed(v) == kWorldKidsNeed + v.kids);
				if (v.kids == 1 << 1) ++zakUses; else if (v.kids == (1 << 2 | 1 << 3 | 1 << 4)) ++othersUses; else assert(false);
			} else {
				assert(v.kind == kWorldVerbOpen && !v.with && !v.kids && v.reads == kWorldThingCharged + v.object);
				++opens;
			}
		}
		assert(zakUses == 3 && othersUses == 3 && opens == 2);
		const WorldThingState *door = worldThingState(zak, kWorldThingCharged + 162);
		assert(door && door->object == 162 && worldKeptValue(zak, kWorldThingCharged + 162) && worldKeptStart(zak, kWorldThingCharged + 162) == 1 && worldKeptStart(zak, kWorldThingCharged + 169) == 0);
		int doorBox = 0, presetBox = 0;
		for (const WorldDoorBox &d : kWorldDoorBoxes) doorBox += d.game == zak && d.room == 5 && d.box == 14 && d.door == 162;
		for (const WorldPresetBox &p : kWorldPresetBoxes) presetBox += p.game == zak && p.room == 5 && p.box == 14 && p.flags == 0;
		assert(doorBox == 1 && presetBox == 1 && worldDoorBoxes(zak, 5) && !worldDoorBoxes(zak, 6));
		const WorldComesBack *join = worldComesBack(zak, 62);
		assert(join && join->var == kWorldThingCharged + 169 && join->value == 1 && join->to == 6 && join->keeps && !join->plays && !join->via);
		int lateCrystal = 0;
		for (const WorldLateCarried &l : kWorldLateCarried) lateCrystal += l.game == zak && (l.thing == 55 || l.thing == 56); // (carried by their own Pick up's rows instead)
		assert(lateCrystal == 0);
	}
	std::puts("PASS: from 0641 Annie joining Zak in the catalog: the mail box used with a shard or the blue crystal by who is played, the Society's door locked till then and its walk box, global script 62 played on into room 6");
	// (From 0642) Zak's Stonehenge (room 133): the sentry's watchers
	// (kWorldGiveWatchers, by the way back 639) answering Gives; the bottle
	// (46) given him by Zak and by the others (`kids`), carried from room 143
	// (kWorldGivenFroms), its cut-scene skipped (kWorldSkippeds); the switch
	// (642) revealed, its seven verbs, its picture a value kept; the fence
	// (643) used with the wire cutters (38) reading 642's picture; boxes 2
	// and 3 exported on and switched by 643; the sentry cast in 133; zak-v45.
	{
		using namespace WorldCatalog;
		int zak = -1;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "zak")) zak = g;
		assert(zak >= 0 && worldExportVersion("zak") >= 45);
		assert(worldGiveWatcher(zak, 133, 655) && worldGiveWatcher(zak, 133, 652) && !worldGiveWatcher(zak, 133, 656) && worldGiveWatcherStand(zak, 133) == 639 && !worldGiveWatcherStand(zak, 134));
		const int sentry = kWorldPersonThing + 24;
		int zakGives = 0, othersGives = 0, switchVerbs = 0, cuts = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != zak || v.room != 133) continue;
			if (v.object == sentry) {
				assert(v.kind == kWorldVerbGive && v.with == 46 && !v.reads && !v.need && worldValueNeed(v) == kWorldKidsNeed + v.kids);
				if (v.kids == 1 << 1) ++zakGives; else if (v.kids == (1 << 2 | 1 << 3 | 1 << 4)) ++othersGives; else assert(false);
				assert(worldSkipped(zak, 133, sentry, kWorldVerbGive, 46));
			} else if (v.object == 642) {
				assert(!v.with && !v.reads && !v.kids);
				++switchVerbs;
			} else if (v.object == 643) {
				assert(v.kind == kWorldVerbUse && v.with == 38 && v.reads == kWorldThingPicture + 642 && !v.kids);
				++cuts;
			}
		}
		assert(zakGives == 1 && othersGives == 1 && switchVerbs == 7 && cuts == 1);
		const WorldPictureValue *power = worldPictureValue(zak, kWorldThingPicture + 642);
		assert(power && power->room == 133 && power->object == 642 && worldKeptValue(zak, kWorldThingPicture + 642) && worldValueRevealed(zak, 133, 642));
		int given = 0;
		for (const WorldGivenFrom &f : kWorldGivenFroms) given += f.game == zak && f.room == 143 && f.thing == 46;
		assert(given == 1);
		int doorBox = 0, presetBox = 0;
		for (const WorldDoorBox &d : kWorldDoorBoxes) doorBox += d.game == zak && d.room == 133 && (d.box == 2 || d.box == 3) && d.door == 643;
		for (const WorldPresetBox &p : kWorldPresetBoxes) presetBox += p.game == zak && p.room == 133 && (p.box == 2 || p.box == 3) && p.flags == 0;
		assert(doorBox == 2 && presetBox == 2 && worldDoorBoxes(zak, 133) && !worldDoorBoxes(zak, 134));
		int in133 = 0, in134 = 0;
		for (const WorldCastGuest &c : kWorldCast) if (c.game == zak && c.guest.costume == 24) { in133 += c.room == 133; in134 += c.room == 134; }
		assert(in133 == 1 && in134 == 0);
	}
	std::puts("PASS: from 0642 Zak's Stonehenge in the catalog: the sentry's watchers answering the bottle by who is played, the switch revealed and its verbs, the fence cut reading the switch, its walk boxes, the sentry cast in room 133");
	// (From 0643) Zak's shaman (room 151, costume 21): his watcher 585
	// (kWorldGiveWatchers, by the hut's door 579); the golf club (44) given
	// by anyone, global script 70 played into room 150, the club his
	// (kWorldThingOwners, owner 0, a value kept); the yellow crystal (81)
	// given reading the club's owner, Zak's row and the others' (`kids`),
	// global script 45 into room 150 charging it; 81 carried from room 134
	// (kWorldGivenFroms); zak-v46.
	{
		using namespace WorldCatalog;
		int zak = -1;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "zak")) zak = g;
		assert(zak >= 0 && worldExportVersion("zak") >= 46);
		assert(worldGiveWatcher(zak, 151, 585) && worldGiveWatcherStand(zak, 151) == 579 && !worldGiveWatcherStand(zak, 150));
		const int shaman = kWorldPersonThing + 21;
		int clubs = 0, zakCrystals = 0, othersCrystals = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != zak || v.room != 151) continue;
			assert(v.object == shaman && v.kind == kWorldVerbGive && !v.need && !v.marks && !v.later);
			if (v.with == 44) { assert(!v.reads && !v.kids); ++clubs; }
			else {
				assert(v.with == 81 && v.reads == kWorldThingOwned + 44 && worldValueNeed(v) == kWorldKidsNeed + v.kids);
				if (v.kids == 1 << 1) ++zakCrystals; else if (v.kids == (1 << 2 | 1 << 3 | 1 << 4)) ++othersCrystals; else assert(false);
			}
		}
		assert(clubs == 1 && zakCrystals == 1 && othersCrystals == 1);
		const WorldThingOwner *club = worldThingOwner(zak, kWorldThingOwned + 44);
		assert(club && club->object == 44 && club->owner == 0 && worldKeptValue(zak, kWorldThingOwned + 44));
		const WorldComesBack *dance = worldComesBack(zak, 70), *charge = worldComesBack(zak, 45);
		assert(dance && dance->var == kWorldThingOwned + 44 && dance->value == 1 && dance->to == 150 && dance->keeps && !dance->plays && !dance->via);
		assert(charge && charge->var == kWorldThingCharged + 81 && charge->value == 1 && charge->to == 150 && charge->keeps && !charge->plays && !charge->via);
		int given = 0;
		for (const WorldGivenFrom &f : kWorldGivenFroms) given += f.game == zak && f.room == 134 && f.thing == 81;
		assert(given == 1 && worldKeptValue(zak, kWorldThingCharged + 81));
	}
	std::puts("PASS: from 0643 Zak's shaman in the catalog: the golf club given, global script 70 into the village and the club his; the yellow crystal given reading it by who is played, global script 45 charging it");
	// (From 0454) The Last Crusade's zeppelin's bowl (room 38, 582): its talk,
	// room 38's local 202 (a local script: 200 on, its game's globals fewer),
	// begun by Henry's coins (843, of room 76) used on it (kWorldTalkUses),
	// over room 38 itself, the pianist (actor 10, costume 75, colour 13) at
	// 92,72, the one played at the bowl's walk-to spot 129,88, carrying only
	// the coins; reading nothing, its four questions' bits 1477 to 1480 its
	// `also`, each kept (1); no end value; the coins Henry's (kWorldSwitches).
	{
		using namespace WorldCatalog;
		int indy3 = -1;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "indy3")) indy3 = g;
		assert(indy3 >= 0 && worldExportVersion("indy3") >= 54);
		const int bowl = kWorldScriptTalk + 19;
		const WorldScriptTalk *s = worldScriptTalk(indy3, bowl);
		const WorldTalk *t = worldScriptTalkRow(indy3, bowl);
		assert(s && s->who == 10 && s->costume == 75 && s->color == 13 && s->whoX == 92 && s->whoY == 72 && s->x == 129 && s->y == 88 && !s->arg);
		assert(worldScriptTalkScript(*s, 0) == 202 && !s->scripts[1] && !s->scripts[2] && !s->ends && !s->opens[0] && !s->opens[1]);
		assert(s->carries[0] == 843 && s->from[0] == 76 && !s->carries[1] && worldScriptTalkFrom(indy3, 843) == 76);
		assert(t && t->room == 38 && t->kind == kWorldVerbWalk && !t->reads && !t->gives && !t->costume && t->also[4] == 0 && t->also[5] == 0);
		for (int k = 0; k < 4; ++k) assert(t->also[k] == 0x8000 + 1477 + k && worldKeptValue(indy3, t->also[k]) && worldKeptValueAs(indy3, t->also[k], 1) == 1);
		const WorldTalkUse *use = worldTalkUse(indy3, 38, 582, kWorldVerbUse, 843);
		assert(use && use->talk == bowl && !worldTalkUse(indy3, 38, 582, kWorldVerbUse, 842) && !worldTalkUse(indy3, 38, 582, kWorldVerbGive, 843) && !worldTalkUse(indy3, 39, 582, kWorldVerbUse, 843));
		const WorldSwitch *henry = worldSwitch(indy3, 34);
		assert(henry && henry->holds == s->carries[0] && worldSwitchPlace(indy3, t->room) && !worldTalkGameEnd(indy3, 38) && !worldCatchEnd(indy3, 38));
		const WorldTalkBegin *met = worldTalkBegin(indy3, 38, bowl);
		assert(met && met->var == kWorldClassValue + 42 && met->value == 1 && !met->x && !met->y && worldKeptClass(indy3, met->var) && worldKeptClass(indy3, met->var)->object == 583);
		assert((int)(sizeof(kWorldTalkUses) / sizeof(kWorldTalkUses[0])) == 2);
	}
	std::puts("PASS: from 0454 the Last Crusade's zeppelin's bowl's talk in the catalog: room 38's local 202 begun by Henry's coins, its four questions kept");
	// (From 0455) The Last Crusade's zeppelin's radioman (actor 7, room 40):
	// away (kWorldCastAway + 7, a value kept, 1) by a step of the bowl's talk
	// unless beaten (593's class 6, kWorldKeptClasses' 41), in room 38; room
	// 39's 584 locked while he is not (kWorldDoorLocks, no key, at 0), its
	// Open read by it; his talk (global 78, costume 37, colour 12, at
	// 145,110, the one played at 177,110, ends 115) over room 40, reading
	// nothing; his catch there (talked past at 2, a fight at 1, kind 17,
	// beaten by 593's class 6, passed by none); his fight global 67's (Indy
	// at 177, him at 145, the ring at 124, walked by global 68); talked past
	// sent out by 592; beaten, global 79 raising 116 to 2.
	{
		using namespace WorldCatalog;
		int indy3 = -1;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "indy3")) indy3 = g;
		assert(indy3 >= 0 && worldExportVersion("indy3") >= 55);
		const int away = kWorldCastAway + 7, beaten = kWorldClassValue + 54, radioman = kWorldScriptTalk + 20;
		const WorldCastAway *a = worldCastAway(indy3, away);
		assert(a && a->actor == 7 && a->room == 40 && a->away == 38 && a->talk == kWorldScriptTalk + 19 && a->unless == beaten && a->door == 592 && a->after == 79 && a->raises == 116 && a->to == 2);
		assert(worldCastAwayIn(indy3, 40) == a && !worldCastAwayIn(indy3, 39) && !worldCastAway(indy3, kWorldCastAway + 10) && !worldCastAway(indy3 == 0 ? 1 : 0, away));
		assert((int)(sizeof(kWorldCastAways) / sizeof(kWorldCastAways[0])) == 2); // (from 0509 2: Monkey Island's storekeeper too)
		assert(worldKeptValue(indy3, away) && worldKeptValueAs(indy3, away, 1) == 1 && worldKeptValue(indy3, beaten) && worldKeptValueAs(indy3, beaten, 1) == 1);
		assert(worldKeptClass(indy3, beaten) && worldKeptClass(indy3, beaten)->object == 593 && worldKeptClass(indy3, beaten)->cls == 6);
		assert(away > kWorldThingPicture + 2000 && away < kWorldRoadMet && worldKeptValue(indy3, 116));
		const WorldDoorLock *lock = worldDoorLock(indy3, 39, 584);
		assert(lock && lock->var == away && !lock->key && !lock->locked && !worldDoorLock(indy3, 40, 592));
		bool opens = false;
		for (const WorldValueReader &v : kWorldValueReaders) opens = opens || (v.game == indy3 && v.room == 39 && v.object == 584 && v.kind == kWorldVerbOpen && !v.with && v.reads == away);
		assert(opens);
		const WorldLink *out = worldLinkFrom(indy3, 40, a->door);
		assert(out && out->target == 39 && out->arrival == 584);
		const WorldScriptTalk *s = worldScriptTalk(indy3, radioman);
		const WorldTalk *t = worldScriptTalkRow(indy3, radioman);
		assert(s && s->who == 7 && s->costume == 37 && s->color == 12 && s->whoX == 145 && s->whoY == 110 && s->x == 177 && s->y == 110 && !s->arg);
		assert(worldScriptTalkScript(*s, 0) == 78 && !s->scripts[1] && !s->scripts[2] && s->ends == 115 && !s->opens[0] && !s->opens[1] && !s->carries[0] && !s->carries[1]);
		assert(t && t->room == 40 && t->kind == kWorldVerbWalk && !t->reads && !t->also[0] && !worldTalkBegin(indy3, 40, radioman));
		const WorldCatch *c = nullptr;
		for (const WorldCatch &k : kWorldCatches) if (k.game == indy3 && k.room == 40) { assert(!c); c = &k; }
		assert(c && c->talk == radioman && !c->passed && c->passes == 2 && c->fights == 1 && c->kind == 17 && !c->type && c->beaten == beaten && worldCatchBeaten(indy3, *c) == beaten && !worldCatchEnd(indy3, 40));
		const WorldRoadBoxer *r = worldRoadBoxer(indy3, 40);
		assert(r && r->script == 67 && r->kind == 17 && r->playedX == s->x && r->opponentX == s->whoX && r->ring == 124 && r->walker == 68);
		for (const WorldRoadBoxer &b : kWorldRoadBoxers) assert(b.game != indy3 || b.room == 40 || (!b.ring && !b.walker));
		assert(!worldCatchOnward(indy3, 40) && !worldCatchScreen(indy3, 40));
	}
	std::puts("PASS: from 0455 the Last Crusade's zeppelin's radioman in the catalog: away by the bowl's talk, room 39's 584 locked while he is in room 40, his talk and fight there");
	// (From 0471) The Last Crusade's Grail temple's trials (kWorldTrials):
	// room 82 by 861 on into room 83 at 40,108; room 83's line (878 passes,
	// x 288 or past falls) into 84 at 132,108; room 84's grid (its last
	// column 21) into 85 at 45,94; room 85's leap (880 at y 94) into 86 at
	// 522,90; each fall bit 1506 and back by room 82's 861; their verb
	// scripts; the grid's cells (22 by 7 from row 1, 24 apart from 120,0,
	// begun at 0,4, strings 25 to 31, six words of string 32 by 116, safe 46),
	// at its start's cell; the word a value of the new engine alone, not 116.
	{
		using namespace WorldCatalog;
		int indy3 = -1;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "indy3")) indy3 = g;
		assert(indy3 >= 0 && worldExportVersion("indy3") >= 56);
		const int fell = 0x8000 + 1506;
		const WorldTrial *door = worldTrial(indy3, 82), *line = worldTrial(indy3, 83), *grid = worldTrial(indy3, 84), *leap = worldTrial(indy3, 85);
		assert(door && door->kind == kWorldTrialThrough && door->pass == 861 && door->to == 83 && door->toX == 40 && door->toY == 108 && door->bit == fell);
		assert(line && line->kind == kWorldTrialLine && line->script == 200 && line->pass == 878 && line->at == 288 && line->to == 84 && line->toX == 132 && line->toY == 108);
		assert(grid && grid->kind == kWorldTrialGrid && grid->script == 202 && !grid->pass && grid->at == 21 && grid->to == 85 && grid->toX == 45 && grid->toY == 94);
		assert(leap && leap->kind == kWorldTrialLeap && leap->script == 200 && leap->pass == 880 && leap->at == 94 && leap->to == 86 && leap->toX == 522 && leap->toY == 90);
		for (const WorldTrial *t : {line, grid, leap}) assert(t->back == door->room && t->backObject == door->pass && t->bit == fell && worldTrial(indy3, t->to) != t);
		assert((!worldTrial(indy3, 86) || worldTrial(indy3, 86)->kind == kWorldTrialChoice) && !worldTrial(indy3, 81) && !worldTrial(indy3 == 0 ? 1 : 0, 83) && (int)(sizeof(kWorldTrials) / sizeof(kWorldTrials[0])) >= 4); // (from 0472 room 86's choice too)
		const WorldTrialGrid *cells = worldTrialGrid(indy3, 84);
		assert(cells && cells->left == 120 && !cells->top && cells->cell == 24 && cells->cols == 22 && cells->first == 1 && cells->rows == 7 && !cells->startCol && cells->startRow == 4);
		assert(cells->strings == 25 && cells->word == 32 && cells->words == 6 && cells->safe == 46 && cells->by == 116 && grid->at == cells->cols - 1 && !worldTrialGrid(indy3, 83));
		assert(grid->toX != line->toX || grid->toY != line->toY);
		assert(line->toX == cells->left + cells->startCol * cells->cell + cells->cell / 2 && line->toY == cells->top + cells->startRow * cells->cell + cells->cell / 2);
		assert(worldTrialValue(indy3, kWorldTrialWord) && worldTrialValue(indy3, 0x8000 + 1506) && !worldTrialValue(indy3, 0x8000 + 1505) && !worldTrialValue(indy3, 116) && !worldKeptValue(indy3, kWorldTrialWord) && !worldTrialValue(indy3 == 0 ? 1 : 0, kWorldTrialWord));
		assert(kWorldTrialWord > kWorldCastAway + 0x7F && kWorldTrialWord < kWorldRoadMet && worldKeptValue(indy3, 116));
		// (From 0472 bit 1504 is kept, by room 86's choice: 1505 above, kept by none.)
		const WorldMap *map = worldMap(indy3);
		int places = 0;
		for (int k = 0; map && k < map->roomCount; ++k) places += map->rooms[k].room >= 82 && map->rooms[k].room <= 86 && map->rooms[k].kind == 0 && map->rooms[k].resource == map->rooms[k].room;
		assert(places == 5);
	}
	std::puts("PASS: from 0471 the Last Crusade's Grail temple's three trials in the catalog: room 82's door on into them, each by its own verb script, a fall back to the door");
	// (From 0472) The Last Crusade's Grail temple's choice (kWorldTrialChoices):
	// room 86's font (898) and its ten cups (888 to 897) by global 122, the
	// right one by 253 (global 119's draw, 1 to 10), bit 1504 its right, kept;
	// into room 82 by 862 at 523,117; its fall as the trials' (bit 1506, back
	// by room 82's 861); the other trials' rows as before.
	{
		using namespace WorldCatalog;
		int indy3 = -1;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "indy3")) indy3 = g;
		assert(indy3 >= 0 && worldExportVersion("indy3") >= 57);
		const WorldTrial *font = worldTrial(indy3, 86), *door = worldTrial(indy3, 82);
		const WorldTrialChoice *cups = worldTrialChoice(indy3, 86);
		assert(font && door && cups && font->kind == kWorldTrialChoice && font->script == 122 && font->pass == 898 && font->to == 82 && font->toX == 523 && font->toY == 117);
		assert(font->back == door->room && font->backObject == door->pass && font->bit == door->bit && font->bit == 0x8000 + 1506);
		assert(cups->first == 888 && cups->count == 10 && cups->verb == kWorldVerbUse && cups->var == 253 && cups->draws == 119 && cups->right == 0x8000 + 1504 && cups->by == 862);
		assert(font->pass < cups->first || font->pass >= cups->first + cups->count);
		assert(worldTrialValue(indy3, cups->right) && worldTrialValue(indy3, font->bit) && !worldTrialValue(indy3, cups->var) && !worldTrialValue(indy3, 0x8000 + 1505));
		assert(!worldTrialChoice(indy3, 85) && !worldTrialChoice(indy3 == 0 ? 1 : 0, 86) && (int)(sizeof(kWorldTrials) / sizeof(kWorldTrials[0])) == 5);
		for (const WorldTrialChoice &c : kWorldTrialChoices) assert(worldTrial(c.game, c.room) && worldTrial(c.game, c.room)->kind == kWorldTrialChoice);
		for (const WorldTrial &t : kWorldTrials) assert(t.kind != kWorldTrialChoice || worldTrialChoice(t.game, t.room));
	}
	std::puts("PASS: from 0472 the Last Crusade's Grail temple's choice in the catalog: room 86's cups used with the font, the right one by its game's draw into room 82 by 862, a wrong one a fall back to the door");
	// (From 0482) The Last Crusade's ending (kWorldEndings): room 82 while
	// the right cup's bit (1504) is kept, its cast there by it (Henry 7,
	// Marcus 6, the knight 84, Elsa 12 until she falls, 1497), the Grail
	// (873) given to the knight the end at 1, to Elsa her taking of it, the
	// crack (864, drawn with 863 to 872), the walk left of x 300 by what is
	// carried, its end kept in Var[99] as a trial's value; no other row.
	{
		using namespace WorldCatalog;
		int indy3 = -1;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "indy3")) indy3 = g;
		assert(indy3 >= 0 && worldExportVersion("indy3") >= 58);
		const WorldEnding *e = worldEnding(indy3, 82);
		const WorldTrialChoice *cups = worldTrialChoice(indy3, 86);
		const WorldTrial *font = worldTrial(indy3, 86);
		assert(e && cups && font && e->on == cups->right && e->room == font->to && e->thing == 873 && e->near == 50 && e->keeper == 84 && e->taker == 12);
		assert(e->drawn == 863 && e->drawnLast == 872 && e->crack == 864 && e->crack >= e->drawn && e->crack <= e->drawnLast && e->fell == 0x8000 + 1497 && e->leftX == 300 && e->ends == 99);
		assert(e->leftX < font->toX - e->near && (e->thing < e->drawn || e->thing > e->drawnLast));
		assert(kWorldEndGiven == 1 && kWorldEndCarried == 2 && kWorldEndWatched == 3 && kWorldEndWithout == 4);
		assert(worldTrialValue(indy3, e->ends) && worldTrialValue(indy3, e->fell) && !worldTrialValue(indy3, 98) && !worldTrialValue(indy3, 0x8000 + 1498) && !worldKeptValue(indy3, e->ends) && !worldTrialValue(indy3 == 0 ? 1 : 0, e->ends));
		assert(!worldEnding(indy3, 86) && !worldEnding(indy3 == 0 ? 1 : 0, 82) && (int)(sizeof(kWorldEndings) / sizeof(kWorldEndings[0])) == 1);
		int cast = 0, keeper = 0, taker = 0;
		for (const WorldCastWhile &w : kWorldCastWhiles) {
			if (w.game != indy3 || w.room != e->room) continue;
			assert(w.var == e->on && (w.costume == 7 || w.costume == 6 || w.costume == e->keeper || w.costume == e->taker));
			assert(w.costume == e->taker ? w.unless == e->fell : !w.unless);
			++cast; keeper += w.costume == e->keeper; taker += w.costume == e->taker;
		}
		assert(cast == 4 && keeper == 1 && taker == 1);
	}
	std::puts("PASS: from 0482 the Last Crusade's ending in the catalog: room 82's cast by the right cup, the Grail given to the knight or taken by Elsa, the crack, its four ends by Var[99]");
	// (From 0494) The ending's way down and lines (kWorldEndings' `down` to
	// `credits`, kWorldEndingSpeakers): room 93 (a place of the maps, no
	// door), Indy at 136,101 there, the Grail on its ledge (945) and the whip
	// (202, a thing the game starts carried, room 15's), its way up (944);
	// global 65's lines, room 94 its credits; the speakers Henry (2, 7),
	// Elsa (3, the taker's costume), Marcus (4, 6) and the knight (10, the
	// keeper's), each of the cast of room 82 by the right cup, Indy (1) none
	// of them; nothing else's.
	{
		using namespace WorldCatalog;
		int indy3 = -1;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "indy3")) indy3 = g;
		assert(indy3 >= 0 && worldExportVersion("indy3") >= 59);
		const WorldEnding *e = worldEnding(indy3, 82);
		assert(e && e->down == 93 && e->downX == 136 && e->downY == 101 && e->ledge == 945 && e->with == 202 && e->up == 944 && e->lines == 65 && e->credits == 94);
		assert(worldEndingDown(indy3, 93) == e && !worldEndingDown(indy3, 82) && !worldEnding(indy3, 93) && !worldEndingDown(indy3 == 0 ? 1 : 0, 93));
		const WorldMap &m = kWorldMaps[indy3];
		bool place = false;
		for (int k = 0; k < m.roomCount; ++k) place = place || (m.rooms[k].room == e->down && m.rooms[k].resource == e->down);
		assert(place && !worldLinkFrom(indy3, e->down, e->up) && !worldLinkFrom(indy3, e->down, e->ledge) && !worldLinkFrom(indy3, e->room, e->crack));
		bool whip = false;
		for (const WorldStartThing &t : kWorldStartThings) whip = whip || (t.game == indy3 && t.object == e->with);
		assert(whip);
		assert(worldEndingSpeaker(indy3, 2) == 7 && worldEndingSpeaker(indy3, 3) == e->taker && worldEndingSpeaker(indy3, 4) == 6 && worldEndingSpeaker(indy3, 10) == e->keeper);
		assert(!worldEndingSpeaker(indy3, 1) && !worldEndingSpeaker(indy3, 5) && !worldEndingSpeaker(indy3 == 0 ? 1 : 0, 2) && worldEndingActor(indy3, e->taker) == 3 && !worldEndingActor(indy3, 2));
		int speakers = 0;
		for (const WorldEndingSpeaker &sp : kWorldEndingSpeakers) {
			bool cast = false;
			for (const WorldCastWhile &w : kWorldCastWhiles) cast = cast || (w.game == sp.game && w.room == e->room && w.var == e->on && w.costume == sp.costume);
			assert(sp.game == indy3 && cast);
			++speakers;
		}
		assert(speakers == 4);
	}
	std::puts("PASS: from 0494 the Last Crusade's ending's way down and lines in the catalog: room 93 a place, the whip on the Grail's ledge and its way up back to room 82 by the crack, global 65's speakers of room 82's cast");
	// (From 0570) The Last Crusade's marks a money (kWorldMoneys: 246, 842
	// of room 76, its verb 250), never kept as a value too; room 142's 350
	// looked at by bit 1492 and room 164's 513 opened by its class 6 (+ 133,
	// after + 74 to + 132, rows the stacker places), both kept; a won fight's search by
	// the guard's type (kWorldCatchMoneys: 1 gives 15 unless bit 1507, kept;
	// 7 gives 25; no other type); the ticket taker's 225 and the road
	// guards' bands, by shares; indy3-v60.
	{
		using namespace WorldCatalog;
		int indy3 = -1;
		for (int g = 0; g < (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0])); ++g) if (sameId(kWorldGames[g].gameid, "indy3")) indy3 = g;
		assert(indy3 == 3);
		const WorldMoney *marks = worldMoney(indy3);
		assert(marks && marks->var == 246 && marks->room == 76 && marks->object == 842 && marks->names == 250 && worldMoneyValue(indy3, 246) && !worldKeptValue(indy3, 246));
		const int opened = kWorldClassValue + 133;
		const WorldKeptClass *lid = worldKeptClass(indy3, opened);
		assert(lid && lid->object == 513 && lid->cls == 6 && worldKeptValue(indy3, opened) && worldKeptValueAs(indy3, opened, 1) == 1 && worldKeptValueAs(indy3, opened, 2) == -1);
		for (int k = 74; k < 133; ++k) assert(kWorldKeptClasses[k].game != indy3 && !worldKeptClass(indy3, kWorldClassValue + k)); // (stacked: other games' rows there, none the Last Crusade's)
		for (int bit : {1492, 1507}) assert(worldKeptValue(indy3, 0x8000 + bit) && worldKeptValueAs(indy3, 0x8000 + bit, 1) == 1 && !worldKeptStart(indy3, 0x8000 + bit));
		int drawer = 0, lidRows = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != indy3) continue;
			if (v.object == 350) { assert(v.room == 142 && v.kind == kWorldVerbLook && !v.with && !v.need && v.reads == 0x8000 + 1492); ++drawer; }
			if (v.object == 513) { assert(v.room == 164 && v.kind == kWorldVerbOpen && !v.with && !v.need && v.reads == opened); ++lidRows; }
		}
		assert(drawer == 1 && lidRows == 1);
		const WorldCatchMoney *one = worldCatchMoney(indy3, 1), *seven = worldCatchMoney(indy3, 7);
		assert(one && one->script == 120 && one->amount == 15 && one->unless == 0x8000 + 1507 && seven && seven->script == 120 && seven->amount == 25 && !seven->unless);
		for (int type : {0, 2, 3, 4, 5, 6, 8, 9, 11}) assert(!worldCatchMoney(indy3, type));
		for (const WorldCatchMoney &m : kWorldCatchMoneys) {
			bool caught = false;
			for (const WorldCatch &c : kWorldCatches) caught = caught || (c.game == m.game && c.type == m.type);
			assert(caught && worldMoney(m.game) && m.amount > 0 && (!m.unless || worldKeptValue(m.game, m.unless)));
		}
		const WorldTalkMoneyCount *taker = worldTalkMoneyCount(indy3, 39, kWorldScriptTalk + 11, kWorldVerbWalk);
		assert(taker && taker->counts[0] == 225 && taker->shares == 1 && worldTalkMoneyCount(indy3, 186, kWorldScriptTalk + 12, kWorldVerbWalk)->shares == 1);
		// (Each row's counts rising, none after a 0; the road's bands as
		// global 95 compares: 50 offered from 50, refused below 150 in
		// rooms 186 and 191, else below 50, half from twice that.)
		for (const WorldTalkMoneyCount &m : kWorldTalkMoneyCounts)
			for (int k = 1; k < kWorldTalkMoneyCuts; ++k) assert(!m.counts[k] || (m.counts[k - 1] && m.counts[k] > m.counts[k - 1]));
		for (int room = 185; room <= 192; ++room) {
			const WorldTalkMoneyCount *road = worldTalkMoneyCount(indy3, room, kWorldScriptTalk + (room == 185 ? 9 : room - 174), kWorldVerbWalk);
			const int least = room == 186 || room == 191 ? 150 : 50;
			assert(road && road->shares == 1 && road->counts[0] == 50 && road->counts[least == 150 ? 1 : 0] == least && road->counts[least == 150 ? 2 : 1] == 2 * least);
		}
		assert(worldExportVersion("indy3") >= 60);
	}
	std::puts("PASS: from 0570 the Last Crusade's marks in the catalog: a money never kept, its things answers once (room 142's 350 by bit 1492, room 164's 513 by + 133), a won fight's search by the guard's type, the ticket taker's 225 and the road guards' bribes by shares");
	// (From 0307) Fate of Atlantis's Tikal temple. A row of kWorldCarriedNeed
	// (its thing carried) a later game's, a verb of one thing reading a value
	// kept, its need none of the others (one of the cast, its kids, an
	// arrival's or a holder's answer, a class kept, its start's given value).
	// Fate of Atlantis's rows: the kerosene lamp's (room 76, 1050) class 6
	// kept as its negative (lit), read by its Open and Close carried and by
	// the spiral design (room 77, 1056) used with it; the spiral's class 6
	// kept as its negative (loose), read by its Pick up and Pull and by the
	// animal head (1053) used with it, the spiral carried late
	// (kWorldLateCarried); its export's version 34 on.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		assert(kWorldCarriedNeed < kWorldPersonThing && (kWorldCarriedNeed < kWorldKidsNeed || kWorldCarriedNeed > kWorldKidsNeed + 0xFF) && kWorldCarriedNeed != kWorldArrivalAnswer && kWorldCarriedNeed != kWorldHolderAnswer);
		assert(kWorldCarriedNeed > kWorldClassValue + (int)(sizeof(kWorldKeptClasses) / sizeof(kWorldKeptClasses[0])) && kWorldCarriedNeed > kWorldStartGiven);
		int carried = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.need != kWorldCarriedNeed) continue;
			// (From 0391 a `with` too: another thing carried, used with it, both
			// carried: Day of the Tentacle's sweater and hamster.)
			// (From 0393 Zak's tool kit's, reading none: kWorldHeldIns. From
			// 0457 Day of the Tentacle's gum's too, its script reading only its
			// owner: kWorldPairCarrieds.)
			const bool zak = v.game >= 0 && v.game < games && sameId(kWorldGames[v.game].gameid, "zak");
			assert(v.game >= 0 && v.game < games && (!worldHome(v.game) || zak) && (!v.with || (v.with > 0 && v.with < kWorldPersonThing && v.with != v.object && v.kind == kWorldVerbUse)) && v.object > 0 && v.object < kWorldPersonThing && (zak || worldPairCarried(v.game, v.object) ? !v.reads : v.reads && (worldKeptValue(v.game, v.reads) || worldValueBits(v.game, v.reads))) && !v.kids && !v.marks && !v.later && !v.bare); // (from 0519 its `reads` several at once too, kWorldValueBits: Sam & Max's snow globe looked at)
			assert(worldValueNeed(v) == kWorldCarriedNeed && !worldValueNeedsPerson(v));
			carried += sameId(kWorldGames[v.game].gameid, "atlantis"); // (from 0331 Day of the Tentacle's kite's string too)
		}
		int atlantis = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "atlantis")) atlantis = g;
		assert(atlantis == 4);
		const int lampLit = kWorldClassValue + 6, spiralLoose = kWorldClassValue + 7;
		const WorldKeptClass *lamp = worldKeptClass(atlantis, lampLit), *spiral = worldKeptClass(atlantis, spiralLoose);
		assert(lamp && lamp->object == 1050 && lamp->cls == -6 && spiral && spiral->object == 1056 && spiral->cls == -6);
		assert(worldKeptClassNumber(*lamp) == 6 && worldKeptClassHas(*lamp, 0) && !worldKeptClassHas(*lamp, 1) && worldKeptClassValue(*spiral, false) == 1);
		assert(worldKeptValue(atlantis, lampLit) && worldKeptValue(atlantis, spiralLoose) && !worldKeptValue(1, lampLit) && worldKeptValueAs(atlantis, lampLit, 1) == 1 && worldKeptValueAs(atlantis, spiralLoose, 2) == -1);
		auto row = [&](int room, int object, int kind, int with, int need, int reads) {
			int n = 0;
			for (const WorldValueReader &v : kWorldValueReaders)
				n += v.game == atlantis && v.room == room && v.object == object && v.kind == kind && v.with == with && v.need == need && v.reads == reads && !v.bare && !v.later && !v.kids && !v.marks;
			return n;
		};
		assert(row(76, 1050, kWorldVerbOpen, 0, kWorldCarriedNeed, lampLit) == 1 && row(76, 1050, kWorldVerbClose, 0, kWorldCarriedNeed, lampLit) == 1 && carried == 3); // (from 0512 the Thera dig's 1013 used with a bead too)
		assert(row(77, 1056, kWorldVerbUse, 1050, 0, lampLit) == 1 && row(77, 1056, kWorldVerbPickUp, 0, 0, spiralLoose) == 1 && row(77, 1056, kWorldVerbPull, 0, 0, spiralLoose) == 1);
		assert(row(77, 1053, kWorldVerbUse, 1056, 0, spiralLoose) == 1 && row(76, 1050, kWorldVerbOpen, 0, 0, lampLit) == 0);
		bool late = false;
		for (const WorldLateCarried &l : kWorldLateCarried) late = late || (l.game == atlantis && l.thing == 1056);
		assert(late && worldExportVersion("atlantis") >= 34);
	}
	std::puts("PASS: a value reader answered with its thing carried, Fate of Atlantis's Tikal temple in the catalog (its classes kept as their negatives)");
	// (From 0311) A later game's row whose `need` is one of its cast: a verb
	// of one thing, its thing's own (not a person's, not given), filed under
	// them (worldValueNeed), the actor its game's entries make them where the
	// export finds nobody so dressed (kWorldCastActors: a later game's, an
	// actor of its game, a costume of its cast, once each). Fate of
	// Atlantis's kerosene lamp (room 76, 1050) picked up in front of
	// Sternhart (costume 62, of its cast in room 76; actor 11, talk colour 11),
	// reading no value; its other rows as 0307's; its export's version 35 on.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int later = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (worldHome(v.game) || !worldValueNeedsPerson(v)) continue;
			// (From 0342 one used with a second too, Use: Monkey Island 2's pins on
			// the voodoo doll before Largo.)
			assert(v.game >= 0 && v.game < games && v.object > 0 && v.object < kWorldPersonThing && (!v.with || v.kind == kWorldVerbUse) && !v.kids && !v.marks && !v.later && !v.bare && v.kind != kWorldVerbGive);
			assert(worldValueNeed(v) == v.need && worldCastActor(v.game, v.need - kWorldPersonThing) != nullptr);
			bool cast = false;
			for (const WorldCastGuest &c : kWorldCast) cast = cast || (c.game == v.game && c.room == v.room && c.guest.costume == v.need - kWorldPersonThing);
			for (const WorldCastWhile &w : kWorldCastWhiles) cast = cast || (w.game == v.game && w.room == v.room && w.costume == v.need - kWorldPersonThing); // (from 0342: there while a value is so)
			assert(cast);
			++later;
		}
		for (const WorldCastActor &a : kWorldCastActors) {
			assert(a.game >= 0 && a.game < games && !worldHome(a.game) && a.costume > 0 && a.actor > 0 && a.actor < 256 && worldCastActor(a.game, a.costume) == &a);
			bool cast = false;
			for (const WorldCastGuest &c : kWorldCast) cast = cast || (c.game == a.game && c.guest.costume == a.costume);
			assert(cast);
		}
		const int atlantis = 4;
		assert(sameId(kWorldGames[atlantis].gameid, "atlantis"));
		int lamp = 0;
		for (const WorldValueReader &v : kWorldValueReaders)
			lamp += v.game == atlantis && v.room == 76 && v.object == 1050 && v.kind == kWorldVerbPickUp && !v.with && v.need == kWorldPersonThing + 62 && !v.reads;
		const WorldCastActor *sternhart = worldCastActor(atlantis, 62);
		assert(lamp == 1 && later == 2 /* (from 0342 Largo's too) */ && sternhart && sternhart->actor == 11 && sternhart->color == 11 && !worldCastActor(atlantis, 2) && !worldCastActor(1, 62));
		int rows = 0;
		for (const WorldValueReader &v : kWorldValueReaders) rows += v.game == atlantis;
		assert(rows == 53 /* (from 0556 the market's 307's man's Give of 309 and the booth's curtain's Push, two; from 0542 the desert dig's hatch, six; from 0541 room 7's figurines' Look and Pick up by the cat's, eight; from 0531 the stone lock's pedestal and stone, six; from 0512 the Thera dig off the fists path, six; from 0397 the nose's Pull by 174; from 0399 the jar by 238; from 0400 Barnett College's case, urn and chest, six; from 0465 the shiny bead and Iceland's ice, four; from 0485 room 7's books, two; from 0486 room 3's furnace; from 0499 the Thera dig's 1010, 1004 and 1005, three) */ && worldExportVersion("atlantis") >= 35);
	}
	std::puts("PASS: a later game's value reader needing one of its cast there, Fate of Atlantis's kerosene lamp picked up in front of Sternhart in the catalog");
	// (From 0308) Each start's thing given kept apart: a bit a
	// row of its game, in order, 31 at most; its game's rows' bits and 0303's
	// (from the review of 0308 Sam & Max's Max among them, 0306's);
	// read back (worldKeptValueAs) only as bits of its rows, 0303's one value
	// only at 1. A thing its game draws as an actor (kWorldActorThings): a
	// later game's thing of a place exported, a costume, found by its game,
	// room and number alone. Day of the Tentacle's: Oozo's box (26, 185) in
	// costume 116; Oozo (costume 107) of the cast, gone with 191 (room 26)
	// so; the horse asleep (bit 104) kept, read by the textbook read to the
	// horse and its Talk, and by the glass's five verbs.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		for (int g = 0; g < games; ++g) {
			int k = 0, before0308 = 0;
			for (const WorldStartThing &s : kWorldStartThings) {
				if (s.game != g) continue;
				assert(worldStartBit(g, s.object) == k);
				if (s.before0308) before0308 |= 1 << k;
				++k;
			}
			assert(k <= 31 && worldStartRows(g) == (k ? (int)((1u << k) - 1) : 0) && worldStartRows(g, true) == before0308);
			if (!k) assert(!worldStartGivenValue(g, kWorldStartGivenRows) && worldKeptValueAs(g, kWorldStartGivenRows, 1) == -1);
		}
		int dott = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "tentacle")) dott = g;
		assert(worldStartRows(dott) == 7 && worldStartRows(dott, true) == 7 && worldStartBit(dott, 710) == 1 && worldStartBit(dott, 712) == -1 && worldStartBit(dott + 1, 710) == -1);
		assert(worldKeptValueAs(dott, kWorldStartGivenRows, 5) == 5 && worldKeptValueAs(dott, kWorldStartGivenRows, 8) == -1 && worldKeptValueAs(dott, kWorldStartGivenRows, -1) == -1);
		assert(worldKeptValueAs(dott, kWorldStartGiven, 1) == 1 && worldKeptValueAs(dott, kWorldStartGiven, 2) == -1 && worldKeptValueAs(dott, kWorldStartGiven, 0) == -1);
		// (Sam & Max's Max, of 0306: its own bit; from the review of 0308 of
		// before 0308, as the value of before has him given.)
		int snm = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "samnmax")) snm = g;
		// (From 0314 the free ride pass's row after his: bit 1, not of before 0308.)
		assert(snm >= 0 && worldStartRows(snm) == 3 && worldStartRows(snm, true) == 1 && worldStartBit(snm, 35) == 0 && worldStartThing(snm, 35)->before0308);
		assert(worldKeptValueAs(snm, kWorldStartGivenRows, 1) == 1 && worldKeptValueAs(snm, kWorldStartGivenRows, 2) == 2 && worldKeptValueAs(snm, kWorldStartGivenRows, 4) == -1);
		for (const WorldActorThing &t : kWorldActorThings) {
			assert(t.game >= 0 && t.game < games && !worldHome(t.game) && t.object > 0 && t.costume > 0 && t.x >= 0 && t.y >= 0 && (t.facing == 0 || t.facing == 90 || t.facing == 180 || t.facing == 270));
			assert(worldActorThing(t.game, t.room, t.object) == &t && !worldActorThing(t.game, t.room + 1, t.object) && !worldActorThing(t.game + 1, t.room, t.object));
			const WorldMap *map = worldMap(t.game);
			bool place = false;
			for (int i = 0; map && i < map->roomCount; ++i) place = place || map->rooms[i].room == t.room;
			assert(place);
		}
		assert(worldActorThing(dott, 26, 185) && worldActorThing(dott, 26, 185)->costume == 116 && !worldActorThing(dott, 26, 186));
		bool oozo = false, cast = false;
		for (const WorldCastThing &t : kWorldCastThings) oozo = oozo || (t.game == dott && t.costume == 107 && t.room == 26 && t.object == 191);
		for (const WorldCastGuest &c : kWorldCast) cast = cast || (c.game == dott && c.room == 26 && c.guest.costume == 107);
		const int asleep = 0x8000 + 104;
		int horse = 0, glass = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != dott || v.reads != asleep) continue;
			horse += v.room == 21 && v.object == 145 && ((v.kind == kWorldVerbUse && v.with == 710) || (v.kind == kWorldVerbTalk && !v.with));
			glass += v.room == 21 && v.object == 146 && !v.with && (v.kind == kWorldVerbLook || v.kind == kWorldVerbPickUp || v.kind == kWorldVerbPush || v.kind == kWorldVerbPull || v.kind == kWorldVerbUse);
		}
		assert(oozo && cast && horse == 2 && glass == 5 && worldKeptValue(dott, asleep) && worldKeptValueAs(dott, asleep, 1) == 1 && worldKeptValueAs(dott, asleep, 2) == -1 && worldExportVersion("tentacle") >= 37);
	}
	std::puts("PASS: each start's thing given kept apart (its rows' bits, 0303's one value), a thing its game draws as an actor, Day of the Tentacle's Oozo, his box and its horse asleep in the catalog");
	// (From 0312) Leaving Loom Island in the catalog: the sky over the cliff
	// (room 2, 156) read by bit 3493 for Opening, Closing and Night Vision
	// (its drafts' kinds), bits 3493 and 3530 kept; the shore (room 10)
	// arrived at with 3530 set, waded into from its walk box 3; the boat (295)
	// drawn as an actor in costume 19; the cliff's bit 3450 let go on
	// arriving; every let-go row of a place of its game's map.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int loom = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "loom")) loom = g;
		const int opened = 0x8000 + 3493, called = 0x8000 + 3530;
		int sky = 0;
		for (const WorldValueReader &v : kWorldValueReaders)
			if (v.game == loom) sky += v.room == 2 && v.object == 156 && v.reads == opened && !v.with && !v.need &&
				(v.kind == kWorldVerbDraft + kWorldDraftOpening || v.kind == kWorldVerbDraft + kWorldDraftOpening + 16 || v.kind == kWorldVerbDraft + 3);
		assert(loom >= 0 && sky == 3 && !strcmp(kWorldDrafts[3], "Night Vision") && worldKeptValue(loom, opened) && worldKeptValue(loom, called) &&
			worldKeptValueAs(loom, called, 1) == 1 && worldKeptValueAs(loom, called, 2) == -1);
		const WorldValueArrival *shore = worldValueArrival(loom, 10);
		assert(shore && shore->var == called && shore->first == 1 && shore->last == 1 && !shore->need && shore->wade == 3 && !worldValueArrival(loom, 2));
		for (const WorldValueArrival &w : kWorldValueArrivals) assert(w.wade >= 0 && w.wade < 255 && (!w.wade || w.game == loom));
		assert(worldActorThing(loom, 10, 295) && worldActorThing(loom, 10, 295)->costume == 19 && worldActorThing(loom, 10, 295)->facing == 270 && !worldActorThing(loom, 10, 294));
		for (const WorldLetGoValue &l : kWorldLetGoValues) {
			const WorldMap *map = worldMap(l.game);
			bool place = false;
			for (int i = 0; map && i < map->roomCount; ++i) place = place || map->rooms[i].room == l.room;
			assert(l.game >= 0 && l.game < games && place && l.var > 0 && !worldKeptValue(l.game, l.var));
		}
		assert(sizeof(kWorldLetGoValues) / sizeof(kWorldLetGoValues[0]) == 2 && kWorldLetGoValues[0].game == loom && kWorldLetGoValues[0].room == 2 && kWorldLetGoValues[0].var == 0x8000 + 3450); // (from 0343 Full Throttle's bar's too)
		assert(worldExportVersion("loom") >= 28);
	}
	std::puts("PASS: leaving Loom Island in the catalog (the sky's Opening by its bits kept, the shore waded into with the boat called, the boat drawn as an actor, the cliff's bit let go)");
	// (From 0334) Loom's sanctuary and its drafts heard in the catalog: the
	// Elders' sanctuary (room 8, 255) tapped, read by the egg's class 24 kept
	// as its negative (270), no door of its map now (its door, 254, leads to
	// the sanctuary); the sanctuary (room 9) arrived at with the egg there;
	// the egg drawn as an actor in costume 50; a draft heard a value of its
	// own, read by the things that teach it (each a second tap), none of them
	// one its game's start knows (Opening, Transcendence) nor Night Vision.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int loom = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "loom")) loom = g;
		const int classes = (int)(sizeof(kWorldKeptClasses) / sizeof(kWorldKeptClasses[0]));
		int egg = 0;
		for (int k = 0; k < classes; ++k) if (kWorldKeptClasses[k].game == loom && kWorldKeptClasses[k].object == 270 && kWorldKeptClasses[k].cls == -24) egg = kWorldClassValue + k;
		assert(loom >= 0 && egg && worldKeptValue(loom, egg) && worldKeptValueAs(loom, egg, 1) == 1 && worldKeptValueAs(loom, egg, 2) == -1);
		int sanctuary = 0, taught = 0, heard = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != loom) continue;
			sanctuary += v.room == 8 && v.object == 255 && v.kind == kWorldVerbWalk && v.reads == egg && !v.with && !v.need;
			if (worldDraftHeard(v.reads) < 0) continue;
			++taught;
			assert(v.kind == kWorldVerbLook && !v.with && !v.need && !v.later && !v.kids && !v.marks && worldKeptValue(loom, v.reads));
		}
		for (const WorldKeptValue &k : kWorldKeptValues) {
			if (worldDraftHeard(k.var) < 0) continue;
			++heard;
			const int d = worldDraftHeard(k.var);
			assert(k.game == loom && d != kWorldDraftOpening && d != 3 && d != 15 && k.values[0] == 1 && !k.values[1]);
		}
		assert(sanctuary == 1 && taught == 6 && heard == 6 && worldValueTap(loom, 8, 255) /* (from 0353 Terror too, heard in the sphere: an arrival's answer, no reader) */ && !worldValueTap(loom, 9, 270) && !worldValueTap(loom, 2, 156));
		assert(!worldLinkFrom(loom, 8, 255) && worldLinkFrom(loom, 8, 254) && worldLinkFrom(loom, 8, 254)->target == 9);
		const WorldValueArrival *inside = worldValueArrival(loom, 9);
		assert(inside && inside->var == egg && inside->first == 1 && inside->last == 1 && !inside->need && !inside->wade);
		const WorldActorThing *drawn = worldActorThing(loom, 9, 270);
		assert(drawn && drawn->costume == 50 && drawn->x == 140 && drawn->y == 134 && !worldActorThing(loom, 9, 271));
		assert(worldDraftHeard(kWorldDraftHeard) == 0 && worldDraftHeard(kWorldDraftHeard + 15) == 15 && worldDraftHeard(kWorldDraftHeard + 16) == -1 && worldDraftHeard(kWorldDraftHeard - 1) == -1);
		assert(kWorldDraftHeard > kWorldClassValue + classes && kWorldDraftHeard >= kWorldSessionValue + (int)(sizeof(kWorldSessions) / sizeof(kWorldSessions[0])) && kWorldDraftHeard + 16 <= kWorldAlsoCarried && !worldSession(loom, kWorldDraftHeard) && worldExportVersion("loom") >= 29);
	}
	std::puts("PASS: Loom's sanctuary and its drafts heard in the catalog (the Elders' sanctuary tapped, by the egg's class kept, no door; the sanctuary arrived at with the egg, drawn as an actor; each draft heard a value read by the thing that teaches it)");
	// (From 0339) Loom's waterspout and its notes known in the catalog: the
	// way on (room 13, 323) and Twisting spun backwards on the waterspout
	// (325) read by its class 24 kept (calm), no door now; the beach (12)
	// arrived at with its boat there (322's class 24 kept as its negative),
	// drawn as an actor in costume 19, a story place from the waterspout; the
	// waterspout calm arrived at so, its entry live for the export's runs; three notes at the
	// start, a fourth by Opening, Straw into Gold and Dyeing used, a fifth by
	// the way on calm; each row of a draft used a draft spun on a thing of its
	// map, once; its own values apart from every other's.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int loom = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "loom")) loom = g;
		const int classes = (int)(sizeof(kWorldKeptClasses) / sizeof(kWorldKeptClasses[0]));
		int calm = 0, boat = 0;
		for (int k = 0; k < classes; ++k) {
			if (kWorldKeptClasses[k].game == loom && kWorldKeptClasses[k].object == 325 && kWorldKeptClasses[k].cls == 24) calm = kWorldClassValue + k;
			if (kWorldKeptClasses[k].game == loom && kWorldKeptClasses[k].object == 322 && kWorldKeptClasses[k].cls == -24) boat = kWorldClassValue + k;
		}
		assert(loom >= 0 && calm && boat && worldKeptValue(loom, calm) && worldKeptValue(loom, boat) && worldKeptValueAs(loom, calm, 1) == 1 && worldKeptValueAs(loom, boat, 2) == -1);
		int way = 0, untwist = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != loom || v.room != 13) continue;
			way += v.object == 323 && v.kind == kWorldVerbWalk && v.reads == calm && !v.with && !v.need;
			untwist += v.object == 325 && v.kind == kWorldVerbDraft + 4 + 16 && v.reads == calm && !v.with && !v.need;
		}
		assert(way == 1 && untwist == 1 && worldValueTap(loom, 13, 323) && !worldLinkFrom(loom, 13, 323) && worldLinkFrom(loom, 13, 324) && worldLiveEntry(loom, 13) && !worldLiveEntry(loom, 12));
		const WorldValueArrival *beach = worldValueArrival(loom, 12), *spout = worldValueArrival(loom, 13);
		assert(beach && beach->var == boat && beach->first == 1 && beach->last == 1 && !beach->need && !beach->wade);
		assert(spout && spout->var == calm && spout->first == 1 && spout->last == 1 && !spout->need && !spout->wade);
		const WorldActorThing *drawn = worldActorThing(loom, 12, 322);
		assert(drawn && drawn->costume == 19 && drawn->x == 64 && drawn->y == 119 && drawn->facing == 270 && !drawn->anim && !drawn->openAnim);
		int story = 0;
		for (const WorldStoryPlace &p : kWorldStoryPlaces) story += p.game == loom && p.room == 12 && p.from == 13;
		assert(story == 1 && worldNoWayBackInto(loom, 12) && worldNoWayBackInto(loom, 13) && !worldNoWayBackInto(loom, 15));
		int start = 0, byDrafts = 0, byWay = 0;
		for (const WorldNotesLearned &n : kWorldNotesLearned) {
			if (n.game != loom) continue;
			start += n.notes == 3 && !n.drafts && !n.room;
			byDrafts += n.notes == 4 && n.drafts == (1 << kWorldDraftOpening | 1 << 1 | 1 << 2) && !n.room;
			byWay += n.notes == 5 && !n.drafts && n.room == 13 && n.object == 323 && n.kind == kWorldVerbWalk && n.var == calm && n.value == 1;
			assert(n.notes >= 1 && n.notes <= 8);
		}
		assert(start == 1 && byDrafts == 1 && byWay == 1 && worldNotesFirst(loom) == 3 && !worldNotesFirst(loom + 1));
		int uses = 0;
		for (uint i = 0; i < sizeof(kWorldDraftUses) / sizeof(kWorldDraftUses[0]); ++i) {
			const WorldDraftUse &u = kWorldDraftUses[i];
			assert(u.game == loom && u.kind >= kWorldVerbDraft && u.kind < kWorldVerbDraft + 32 && worldRoomKind(loom, u.room) >= 0 && worldDraftUse(loom, u.room, u.object, u.kind) == &u);
			++uses;
		}
		// (From 0464 39: the cage's Opening in room 43 too; from 0493 45: room
		// 46's 682 to 684 sealed, Closing and Healing each.)
		assert(uses == 45 && worldDraftUse(loom, 43, 643, kWorldVerbDraft) && worldDraftUse(loom, 23, 425, kWorldVerbDraft + 8) && worldDraftUse(loom, 22, 405, kWorldVerbDraft + 6) && worldDraftUse(loom, 2, 156, kWorldVerbDraft) && worldDraftUse(loom, 62, 809, kWorldVerbDraft + 1) && worldDraftUse(loom, 6, 207, kWorldVerbDraft + 2) && !worldDraftUse(loom, 9, 270, kWorldVerbDraft)); // (from 0366 31: the shepherds' eight; from 0413 34, the straw's three; from 0414 35, 469's Sleep backwards; from 0428 37, Rusty's two; from 0429 38, his corpse's Healing)
		assert(worldNotesValue(loom, kWorldNotesKnown) && worldNotesValue(loom, kWorldDraftUsed) && worldNotesValue(loom, kWorldDraftUsed + 15) && !worldNotesValue(loom, kWorldDraftUsed + 16) && !worldNotesValue(loom + 1, kWorldNotesKnown));
		assert(kWorldNotesKnown >= kWorldDraftHeard + 16 && kWorldDraftUsed > kWorldNotesKnown && kWorldDraftUsed + 16 <= kWorldAlsoCarried && !worldKeptValue(loom, kWorldNotesKnown) && !worldKeptValue(loom, kWorldDraftUsed));
		assert(worldExportVersion("loom") >= 30);
	}
	// (From 0348) Loom's sixth note, its waterspout's walk box and room 18 in
	// the catalog: the sixth by Straw into Gold backwards on each of room
	// 28's 470 to 472; box 2 of the waterspout playing the way on's tap while
	// it twists; 372's class 24 kept, read by its second tap and by both ways
	// on (no doors now), room 18 arrived at so, its furnace's door still a
	// door of its map.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int loom = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "loom")) loom = g;
		const int classes = (int)(sizeof(kWorldKeptClasses) / sizeof(kWorldKeptClasses[0]));
		int calm = 0, gone = 0;
		for (int k = 0; k < classes; ++k) {
			if (kWorldKeptClasses[k].game == loom && kWorldKeptClasses[k].object == 325 && kWorldKeptClasses[k].cls == 24) calm = kWorldClassValue + k;
			if (kWorldKeptClasses[k].game == loom && kWorldKeptClasses[k].object == 372 && kWorldKeptClasses[k].cls == 24) gone = kWorldClassValue + k;
		}
		assert(loom >= 0 && calm && gone && worldKeptValue(loom, gone) && worldKeptValueAs(loom, gone, 1) == 1);
		int sixth = 0;
		for (const WorldNotesLearned &n : kWorldNotesLearned)
			sixth += n.game == loom && n.notes == 6 && !n.drafts && n.room == 28 && n.object >= 470 && n.object <= 472 && n.kind == kWorldVerbDraft + 1 + 16 && !n.var;
		assert(sixth == 3);
		const WorldBoxAnswer *box = worldBoxAnswer(loom, 13, 2);
		assert(box && box->object == 323 && box->kind == kWorldVerbWalk && box->var == calm && box->value == 0 && !worldBoxAnswer(loom, 13, 1) && !worldBoxAnswer(loom + 1, 13, 2));
		int readers = 0;
		for (const WorldValueReader &v : kWorldValueReaders)
			// (From 0356 not the sphere: its visions' count.)
			if (v.game == loom && v.room == 18 && v.object != 370) { assert(v.reads == gone && !v.with && !v.need); readers += (v.object == 372 && v.kind == kWorldVerbLook) || ((v.object == 367 || v.object == 368) && v.kind == kWorldVerbWalk); }
		assert(readers == 3 && worldValueTap(loom, 18, 367) && worldValueTap(loom, 18, 368) && !worldValueTap(loom, 18, 372));
		assert(!worldLinkFrom(loom, 18, 367) && !worldLinkFrom(loom, 18, 368) && worldLinkFrom(loom, 18, 371) && worldLinkFrom(loom, 18, 371)->target == 20);
		const WorldValueArrival *hall = nullptr; // (from 0353 its second row: the upper hall's first)
		for (const WorldValueArrival &w : kWorldValueArrivals) if (w.game == loom && w.room == 18 && w.var == gone) hall = &w;
		assert(hall && hall->var == gone && hall->first == 1 && hall->last == 1 && !hall->need && !hall->wade);
		assert(worldExportVersion("loom") >= 31);
	}
	// (From 0353) Loom's Crystalgard in the catalog: 372's class 24 kept as
	// its touch (as each class 24 of Loom's); Master Crucible and Bishop
	// Mandible gone from room 18 only; its upper hall by where the one played
	// came from (room 20), 113 itself the value its entry reads, the bell its
	// door, the furnace's door shut there, arrived at so before the two gone;
	// Terror heard a value kept.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int loom = -1, mi = -1;
		for (int g = 0; g < games; ++g) { if (sameId(kWorldGames[g].gameid, "loom")) loom = g; if (sameId(kWorldGames[g].gameid, "monkey")) mi = g; }
		const int classes = (int)(sizeof(kWorldKeptClasses) / sizeof(kWorldKeptClasses[0]));
		int gone = 0, touches = 0;
		for (int k = 0; k < classes; ++k) {
			const WorldKeptClass &c = kWorldKeptClasses[k];
			if (c.game == loom && c.object == 372 && c.cls == 24) gone = kWorldClassValue + k;
			touches += worldKeptTouch(c, c.game == loom);
			assert(!worldKeptTouch(c, false) && worldKeptTouch(c, true) == (c.cls == 24 || c.cls == -24));
		}
		assert(loom >= 0 && mi >= 0 && gone && touches == 13); // (from 0366 6: 422's and 419's too; from 0379 7: 433's; from 0414 8: 828's; from 0493 12: room 46's four holes; from 0523 13: room 47's 703)
		int castGone = 0;
		for (const WorldCastGone &c : kWorldCastGones) {
			assert(c.room >= 0 && (!c.room || c.game == loom || (c.game == 4 && c.costume == 62 && c.room == 76) || (c.game == 5 && c.costume == 145 && c.room == 29 && !c.var) || (c.game == 5 && c.var == 0x8000 + 103 && ((c.costume == 263 && c.room == 52) || (c.costume == 275 && c.room == 47))) || (c.game == 4 && c.costume == 46 && c.room == 27) || (c.game == 4 && (c.costume == 67 || c.costume == 68 || c.costume == 97) && c.room == 29) /* (from 0556) */)); // (from 0397 Fate of Atlantis's Sternhart kept busy; from 0422 the kids as one never in Dr. Fred's lab; from 0517 the registrar and the show's host gone from the desk and the lobby once the show has begun; from 0550 Trottier gone from Monte Carlo)
			castGone += c.game == loom && (c.costume == 73 || c.costume == 79) && c.var == gone && c.room == 18;
		}
		assert(castGone == 2);
		int upper = 0;
		for (const WorldEntryFrom &f : kWorldEntriesFrom) {
			if (f.prev || f.room != 18) continue; // (from 0356 room 22's: see below)
			++upper;
			assert(f.game == loom && f.room == 18 && f.var == 113 && f.value == 369 && f.from == 20 && f.opens == 369 && f.shuts == 371 && worldKeptValue(loom, 113) && !worldKeptClass(loom, 113));
			assert(worldLinkFrom(loom, 18, 369) && worldLinkFrom(loom, 18, 369)->target == 20 && worldLinkFrom(loom, 18, 371) && worldEntryFromDoor(loom, 18, 369) && worldEntryFromDoor(loom, 18, 371) && !worldEntryFromDoor(loom, 18, 367));
		}
		const WorldValueArrival *hall = worldValueArrival(loom, 18);
		int halls = 0;
		for (const WorldValueArrival &w : kWorldValueArrivals) halls += w.game == loom && w.room == 18;
		assert(upper == 1 && halls == 2 && hall && hall->var == 113 && hall->first == 369 && hall->last == 369);
		assert(worldKeptValue(loom, kWorldDraftHeard + 8) && worldExportVersion("loom") >= 32);
	}
	// (From 0356) Loom's sphere's visions and glass tower in the catalog: the
	// sphere's second tap read by its count (198) and by 113, its upper hall;
	// room 22 by where one came from, three rows of two values (17: its top,
	// 353; 16 and 18: its middle, 348), no doors of their own, each value
	// arrived at; the chalice's second tap by its story told (bit 3514), its
	// Emptying and backwards by its being full (3509), each by 113 too;
	// Emptying used by both.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int loom = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "loom")) loom = g;
		int readers = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != loom) continue;
			if (v.room == 18 && v.object == 370) { assert(v.kind == kWorldVerbLook && v.reads == 198 && worldValueAlso(v) == 113); ++readers; }
			if (v.room == 22 && v.object == 405) {
				assert(worldValueAlso(v) == 113 && (v.kind == kWorldVerbLook ? v.reads == 0x8000 + 3514 : (v.kind == kWorldVerbDraft + 6 || v.kind == kWorldVerbDraft + 6 + 16) && v.reads == 0x8000 + 3509));
				++readers;
			}
		}
		assert(loom >= 0 && readers == 4 && worldKeptValue(loom, 198) && worldKeptValueAs(loom, 198, 2) == 2 && worldKeptValueAs(loom, 198, 3) == -1 && worldKeptValue(loom, 0x8000 + 3509) && worldKeptValue(loom, 0x8000 + 3514));
		assert(worldKeptValueAs(loom, 113, 353) == 353 && worldKeptValueAs(loom, 113, 348) == 348 && worldKeptValueAs(loom, 113, 369) == 369 && worldKeptValueAs(loom, 113, 368) == -1);
		int tower = 0, levels = 0;
		for (const WorldEntryFrom &f : kWorldEntriesFrom)
			if (f.game == loom && f.room == 22) { assert(!f.prev && f.var == 113 && !f.opens && !f.shuts && ((f.value == 353 && f.from == 17) || (f.value == 348 && (f.from == 16 || f.from == 18)))); ++tower; }
		for (const WorldValueArrival &w : kWorldValueArrivals)
			if (w.game == loom && w.room == 22) { assert(w.var == 113 && w.first == w.last && (w.first == 353 || w.first == 348)); ++levels; }
		assert(tower == 3 && levels == 2 && worldExportVersion("loom") >= 33);
		// (The castle's way in by bit 215.11, which the entries of rooms 26, 45,
		// 46 and 47 set; from 0522 room 49's too.)
		const int past = 0x8000 + 3451;
		int entries = 0, ways = 0;
		for (const WorldEntryValue &e : kWorldEntryValues) if (e.game == loom) { assert(e.var == past && e.value == 1 && (e.room == 26 || e.room == 45 || e.room == 46 || e.room == 47 || e.room == 49 || e.room == 50)); ++entries; } // (from 0524 room 50's too)
		for (const WorldValueWay &w : kWorldValueWays) if (w.game == loom && w.room != 25 && w.room != 28 && w.room != 7 && w.to != 46) { assert(w.room == 43 && w.door == 639 && w.to == 45 && w.arrival == 655 && w.needs[0] == past && w.at[0] == 1 && !w.needs[1]); ++ways; } // (from 0379 room 25's apart; from 0414 room 28's; from 0481 its way on to room 46, see its case)
		assert(entries == 6 && ways == 1 && worldKeptValue(loom, past) && worldValueWayDoor(loom, 43, 639) && worldLinkFrom(loom, 43, 639) && worldLinkFrom(loom, 43, 639)->target == 44);
	}
	// (From 0366) Loom's shepherds in the catalog: 422's and 419's class 24
	// kept as their touch; room 23 arrived at with the meadow's way open
	// first (filing that door), then with the shepherds out, at one, under
	// its own need; walked left past x 125 they come out, right past x 242
	// they go back, neither once the way is open; the way shut until Terror
	// on one; Invisibility and Terror on each used.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int loom = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "loom")) loom = g;
		const int out = kWorldClassValue + 28, open = kWorldClassValue + 29;
		const WorldKeptClass *shepherds = worldKeptClass(loom, out), *way = worldKeptClass(loom, open);
		assert(loom >= 0 && shepherds && shepherds->object == 422 && shepherds->cls == -24 && way && way->object == 419 && way->cls == -24 && worldKeptValue(loom, out) && worldKeptValue(loom, open));
		const WorldValueArrival *first = worldValueArrival(loom, 23);
		assert(first && first->var == open && first->first == 1 && !first->at && !worldArrivalNeed(*first));
		const WorldValueArrival *second = first + 1;
		assert(second < kWorldValueArrivals + sizeof(kWorldValueArrivals) / sizeof(kWorldValueArrivals[0]) && second->game == loom && second->room == 23 && second->var == out && second->first == 1 && second->at == 422 && worldArrivalNeed(*second) == out);
		for (const WorldValueArrival &w : kWorldValueArrivals) if ((w.game != loom || w.room != 23) && !(w.game == 4 && w.room == 29 && w.var == 238 && w.at == 324) /* (from 0556 the market's, at its 324) */) assert((!w.at || (sameId(kWorldGames[w.game].gameid, "tentacle") && w.room == 31 && w.var == 0x8000 + 186 && w.at == 260)) && (!worldArrivalNeed(w) || (w.game == loom && w.room == 28 && w.var == 0x8000 + 3476) || (w.game == loom && w.room == 34 && w.var == 0x8000 + 3485) || (w.game == loom && w.room == 37 && w.var == 0x8000 + 3482) || (w.game == loom && w.room == 43 && w.var == 0x8000 + 3510) || (w.also && worldArrivalNeed(w) == w.also) ||
			(sameId(kWorldGames[w.game].gameid, "tentacle") && w.room == 31 && w.var == 0x8000 + 186 && worldArrivalNeed(w) == w.var))); /* (from 0610 the lobby in the finale) */ // (from 0414 the dragon asleep's; from 0429 Rusty dead's; from 0424 or its `also`'s: Day of the Tentacle's lab; from 0443 the halls' walk-in had; from 0481 the cathedral freed's, after its caged one)
		int walks = 0;
		for (const WorldWalkPast &p : kWorldWalkPasts) {
			assert(p.game == loom && p.room == 23 && p.var == out && p.unless == open && p.unlessValue == 1);
			if (p.dir < 0) { assert(p.x == 125 && p.value == 1 && worldWalkedPast(p, 130, 120) && worldWalkedPast(p, 125, 124) && !worldWalkedPast(p, 124, 100) && !worldWalkedPast(p, 120, 130)); ++walks; }
			else { assert(p.dir == 1 && p.x == 242 && p.value == 0 && worldWalkedPast(p, 240, 250) && !worldWalkedPast(p, 243, 260) && !worldWalkedPast(p, 250, 240)); walks += 2; }
		}
		assert(walks == 3);
		const WorldShutDoor *gate = worldShutDoor(loom, 23, 419);
		assert(gate && gate->thing == 422 && gate->kind == kWorldVerbDraft + 8 && gate->var == out && gate->value == 1 && !worldShutDoor(loom, 23, 421) && !worldShutDoor(loom, 24, 419) && !worldShutDoor(loom + 1, 23, 419));
		for (int o = 422; o <= 425; ++o) assert(worldDraftUse(loom, 23, o, kWorldVerbDraft + 7) && worldDraftUse(loom, 23, o, kWorldVerbDraft + 8) && !worldDraftUse(loom, 23, o, kWorldVerbDraft + 0));
		assert(worldExportVersion("loom") >= 35);
	}
	std::puts("PASS: Loom's shepherds in the catalog (422's and 419's class kept; room 23's two arrivals, the way open first, the shepherds out at one under their own need; walked past each way; the way shut until Terror)");
	// (From 0378) Loom's room 20 glassmakers in the catalog: 390 and 391 no
	// doors, their Invisibility backwards read by bit 216.15 (room 16's
	// workers' two still); Bobbin dressed as one (costume 88) in room 20 only,
	// while the bit is set, the lead only.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int loom = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "loom")) loom = g;
		const int seen = 0x8000 + 3471;
		int glass = 0;
		for (const WorldValueReader &v : kWorldValueReaders)
			if (v.game == loom && v.room == 20 && v.object != 386) { assert((v.object == 390 || v.object == 391) && v.kind == kWorldVerbDraft + 7 + 16 && v.reads == seen && !v.need && !worldValueAlso(v)); ++glass; }
		assert(loom >= 0 && glass == 2 && !worldLinkFrom(loom, 20, 390) && !worldLinkFrom(loom, 20, 391) && worldLinkFrom(loom, 20, 388) && worldLinkFrom(loom, 20, 389));
		const WorldLeadDress *dress = worldLeadDress(loom, 20, 1);
		int dresses = 0;
		for (const WorldLeadDress &d : kWorldLeadDresses) dresses += d.game == loom;
		assert(dress && dress->var == seen && dress->value == 1 && dress->costume == 88 && dresses == 2 && !worldLeadDress(loom, 20, 88) && !worldLeadDress(loom + 1, 20, 1)); // (from 0428 2: Rusty's look, any place)
		assert(worldLeadDress(loom, 16, 1) && !worldLeadDress(loom, 16, 1)->room && worldLeadDress(loom, 16, 1)->var != seen); // (from 0428 room 16 by the row of any place only)
		bool lead = false;
		for (const WorldLead &l : kWorldLeads) lead = lead || (l.game == loom && l.costume == dress->lead);
		assert(lead && worldKeptValue(loom, seen) && worldExportVersion("loom") >= 36);
	}
	std::puts("PASS: Loom's room 20 glassmakers in the catalog (no doors; Invisibility backwards on them by bit 216.15; Bobbin dressed as one there while it is set)");
	// (From 0379) Loom's Fleece's cottage in the catalog: its six bits read as
	// one value (not kept itself, of no other game, its bits each kept at 1),
	// with the values its script comes to; the lamb's tap read by it; its
	// walk boxes 4, 3 and 2 each its own answer at 0, 2 and 6, from a box
	// beside it, filed apart from the tap's (kWorldBoxNeed), the waterspout's
	// box still a tap's; its door still to room 24 at 430, by three bits
	// setting 219.11 (not a need of its own); room 24 arrived at with 433's
	// class 24 clear (kept, its touch), 196 kept.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int loom = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "loom")) loom = g;
		const int bitsVar = kWorldBitsValue;
		const WorldValueBits *bits = worldValueBits(loom, bitsVar);
		assert(loom >= 0 && bits && !worldValueBits(loom + 1, bitsVar) && !worldValueBits(loom, bitsVar + 13) && !worldValueBits(loom, bitsVar - 1) && !worldKeptValue(loom, bitsVar));
		const int want[kWorldBitsMost] = {0x8000 + 3515, 0x8000 + 3474, 0x8000 + 3475, 0x8000 + 3494, 0x8000 + 3495, 0x8000 + 3496};
		for (int k = 0; k < kWorldBitsMost; ++k) assert(bits->vars[k] == want[k] && worldKeptValue(loom, want[k]) && worldKeptValueAs(loom, want[k], 1) == 1 && worldKeptValueAs(loom, want[k], 2) == -1);
		// (Its values: those its script comes to, each at most all six bits, the
		// visit over only with greeting, story and first talk had.)
		int values = 0;
		for (short x : bits->values) if (x) { assert(x > 0 && x < 64 && (!(x & 1) || (x & 15) == 15)); ++values; }
		assert(values == 8 && kWorldBitsValue >= kWorldDraftHeard + 16 && kWorldBitsValue + (int)(sizeof(kWorldValueBits) / sizeof(kWorldValueBits[0])) <= kWorldAlsoCarried);
		int lamb = 0;
		for (const WorldValueReader &v : kWorldValueReaders) if (v.game == loom && v.room == 25) { assert(v.object == 447 && v.kind == kWorldVerbLook && v.reads == bitsVar && !v.need && !worldValueAlso(v)); ++lamb; }
		assert(lamb == 1); // (from 0443 its twelfth row, bitsVar + 11, the straw's: see that case)
		const int boxValue[5] = {-1, -1, 6, 2, 0};
		int boxes = 0;
		for (int box = 0; box < 5; ++box) {
			const WorldBoxAnswer *b = worldBoxAnswer(loom, 25, box);
			assert(!b == (boxValue[box] < 0));
			if (!b) continue;
			assert(b->own == 1 && b->object == 447 && b->kind == kWorldVerbWalk && b->var == bitsVar && b->value == boxValue[box] && b->from != box && b->from >= 2 && b->from <= 4);
			++boxes;
		}
		const WorldBoxAnswer *spout = worldBoxAnswer(loom, 13, 2);
		assert(boxes == 3 && spout && !spout->own && kWorldBoxNeed + 15 < kWorldChaseAnswer && kWorldBoxNeed > kWorldCarriedNeed);
		int doors = 0;
		for (const WorldValueWay &w : kWorldValueWays)
			if (w.game == loom && w.room == 25) {
				assert(w.door == 446 && w.to == 24 && w.arrival == 430 && w.var == want[0] && w.value == 1 && w.needs[0] == want[1] && w.needs[1] == want[2] && w.needs[2] == want[3] && !w.needs[3]);
				for (int k = 0; k < 3; ++k) assert(w.at[k] == 1 && w.needs[k] != w.var);
				++doors;
			}
		assert(doors == 1 && worldValueWayDoor(loom, 25, 446) && worldLinkFrom(loom, 25, 446) && worldLinkFrom(loom, 25, 446)->target == 24);
		const WorldValueArrival *meadow = worldValueArrival(loom, 24);
		const WorldKeptClass *ledge = meadow ? worldKeptClass(loom, meadow->var) : nullptr;
		int ledges = 0;
		for (const WorldKeptClass &c : kWorldKeptClasses) ledges += c.game == loom && c.object == 433;
		assert(ledge && ledge->object == 433 && ledge->cls == -24 && worldKeptTouch(*ledge, true) && ledges == 1 && meadow->first == 1 && meadow->last == 1 && !worldArrivalNeed(*meadow) && worldKeptValue(loom, meadow->var));
		assert(worldKeptValue(loom, 196) && worldKeptValueAs(loom, 196, 444) == 444);
		assert(worldExportVersion("loom") >= 37);
	}
	std::puts("PASS: Loom's Fleece's cottage in the catalog (six bits read as one; the lamb by them; its walk boxes' own answers; its door by three, ending the visit; room 24 by her story)");
	// (From 0412) Loom's meadow's flock dyed in the catalog: the export plays a
	// click's camera pan to its end (no row), so the dye on the flock (room
	// 24's 433, touchable by its arrival after Fleece's story) is recorded
	// going to the dragon's lair; room 28 a place with its way on to room 30.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int loom = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "loom")) loom = g;
		assert(loom >= 0);
		const WorldValueArrival *meadow = worldValueArrival(loom, 24);
		const WorldKeptClass *flock = meadow ? worldKeptClass(loom, meadow->var) : nullptr;
		assert(flock && flock->object == 433 && worldMap(loom) && worldLinkFrom(loom, 28, 465) && worldLinkFrom(loom, 28, 465)->target == 65); // (from 0414 the dark path, 65; 30 by kWorldValueWays)
		assert(!worldGoesOnAny(loom, 24, 433)); // (from 0413 465 shut: below)
		assert(worldExportVersion("loom") >= 38);
	}
	std::puts("PASS: Loom's meadow's flock dyed in the catalog (its arrival after Fleece's story; room 28's way on; the version)");
	// (From 0413) Loom's dragon's lair in the catalog: 202 kept (1 straw, 2
	// the dragon gone), room 28 arrived at with each (at 1 with 471's and
	// 472's class 24, as local script 200 leaves them), the gold's
	// and the straw's Straw into Gold and the dragon's Terror, Sleep and Sleep
	// backwards read by it, the asleep dragon played touchable, global 76 a
	// cut-scene coming back with 202 at 2, and 465 a shut door Terror on 466
	// opens, filed open by the arrival at 2 (its `opens`; 0366's row none).
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int loom = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "loom")) loom = g;
		assert(loom >= 0);
		assert(worldKeptValue(loom, 202) && worldKeptValueAs(loom, 202, 1) == 1 && worldKeptValueAs(loom, 202, 2) == 2 && worldKeptValueAs(loom, 202, 3) == -1 && !worldKeptValue(loom + 1, 202));
		int arrivals = 0, readers = 0;
		for (const WorldValueArrival &w : kWorldValueArrivals)
			if (w.game == loom && w.room == 28 && w.var == 202) { ++arrivals; assert(w.first == w.last && (w.first == 1 || w.first == 2) && !w.need && !w.at && !w.also && !worldArrivalNeed(w)); } // (from 0414 202's only: the dragon asleep's below)
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != loom || v.room != 28) continue;
			++readers;
			assert(v.reads == 202 && !v.with && !v.need && !v.later);
			assert((v.object >= 470 && v.object <= 472 && v.kind == kWorldVerbDraft + 1 + 16) || (v.object >= 473 && v.object <= 475 && v.kind == kWorldVerbDraft + 1) ||
				((v.object == 466 || v.object == 467) && (v.kind == kWorldVerbDraft + 8 || v.kind == kWorldVerbDraft + 5)) || (v.object == 468 && v.kind == kWorldVerbDraft + 5 + 16));
		}
		assert(arrivals == 2 && readers == 11);
		int golds = 0;
		for (const WorldArrivalClass &c : kWorldArrivalClasses) if (c.room != 41 && c.room != 46 && c.room != 49 && !(c.game == 4 && (c.room == 7 || c.room == 29)) /* (from 0556 its market's; from 0510 Fate of Atlantis's trap figurine: see its case) */) { golds += c.game == loom; assert(c.game == loom && c.room == 28 && c.var == 202 && c.value == 1 && (c.object == 471 || c.object == 472) && c.cls == 24); }
		assert(golds == 2);
		assert(worldValueRevealed(loom, 28, 468) && !worldValueRevealed(loom, 28, 469) && !worldValueRevealed(loom, 28, 466));
		for (int straw = 473; straw <= 475; ++straw) assert(worldDraftUse(loom, 28, straw, kWorldVerbDraft + 1));
		const WorldComesBack *flies = worldComesBack(loom, 76);
		assert(flies && flies->var == 202 && flies->value == 2 && !flies->to && !flies->via && !worldComesBack(loom, 75));
		const WorldShutDoor *way = worldShutDoor(loom, 28, 465), *meadowWay = worldShutDoor(loom, 23, 419);
		assert(way && way->thing == 466 && way->kind == kWorldVerbDraft + 8 && way->var == 202 && way->value == 1 && way->opens == 202 && way->openValue == 2);
		assert(meadowWay && !meadowWay->opens && !meadowWay->openValue);
		assert(worldShutDoorOpened(loom, 28, 202, 2) == way && !worldShutDoorOpened(loom, 28, 202, 1) && !worldShutDoorOpened(loom, 23, meadowWay->var, 1) && !worldShutDoorOpened(loom + 1, 28, 202, 2));
		assert(worldLinkFrom(loom, 28, 465) && worldLinkFrom(loom, 28, 465)->target == 65); // (from 0414 the dark path)
		assert(worldExportVersion("loom") >= 39);
	}
	std::puts("PASS: Loom's dragon's lair in the catalog (202 kept; its arrivals; the gold's, the straw's and the dragon's answers by it; her flight; the way out shut until she is gone; the version)");
	// (From 0414) Loom's dragon asleep and its dark path in the catalog: bit
	// 217.4 kept, room 28 arrived at with it after 202's rows (told apart by
	// its `var`), the gold's Straw into Gold backwards and her Sleep backwards
	// read by it too, the lair's entry run again in their runs (her snoring),
	// 469's Sleep backwards a draft used; room 65 a place of the map, dark all
	// over, its near end drawn, 465 to it at 827 and 827 back to 465, 828's
	// class 24 kept (kWorldClassValue + 40), 465 to room 30 at 507 by it,
	// global 78 (Night Vision on 828) no row of kWorldComesBacks; the version.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int loom = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "loom")) loom = g;
		assert(loom >= 0);
		const int asleep = 0x8000 + 3476;
		assert(worldKeptValue(loom, asleep) && worldKeptValueAs(loom, asleep, 1) == 1 && worldKeptValueAs(loom, asleep, 2) == -1 && !worldKeptValue(loom + 1, asleep));
		int rows = 0, sleeping = -1, of202 = -1;
		for (const WorldValueArrival &w : kWorldValueArrivals) {
			if (w.game != loom || w.room != 28) continue;
			if (w.var == 202 && of202 < 0) of202 = rows;
			if (w.var == asleep) { sleeping = rows; assert(w.first == 1 && w.last == 1 && !w.need && !w.also && !w.at && worldArrivalNeed(w) == asleep); }
			++rows;
		}
		assert(rows == 3 && sleeping == 2 && of202 == 0 && worldValueArrival(loom, 28)->var == 202);
		int alsos = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != loom || v.room != 28 || !worldValueAlso(v)) continue;
			++alsos;
			assert(worldValueAlso(v) == asleep && v.reads == 202 && (((v.object == 470 || v.object == 472) && v.kind == kWorldVerbDraft + 1 + 16) || (v.object == 468 && v.kind == kWorldVerbDraft + 5 + 16)));
		}
		assert(alsos == 3 && worldLiveEntry(loom, 28) && !worldLiveEntry(loom, 27) && worldDraftUse(loom, 28, 469, kWorldVerbDraft + 5 + 16));
		assert(worldValueKey(0, 1) == 256 && worldValueKey(2, 0) == 2);
		const WorldKeptClass *night = worldKeptClass(loom, kWorldClassValue + 40);
		assert(night && night->game == loom && night->object == 828 && night->cls == 24 && worldKeptTouch(*night, true) && worldKeptValue(loom, kWorldClassValue + 40));
		assert(worldDarkPlace(loom, 65) && !worldDarkPlace(loom, 28) && !worldDarkPlace(loom + 1, 65) && worldStagedRoom(loom, 65) && worldRoomKind(loom, 65) >= 0);
		const WorldLink *out = worldLinkFrom(loom, 28, 465), *back = worldLinkFrom(loom, 65, 827);
		assert(out && out->target == 65 && out->arrival == 827 && back && back->target == 28 && back->arrival == 465 && !worldLinkFrom(loom, 65, 828));
		int ways = 0;
		for (const WorldValueWay &w : kWorldValueWays) {
			if (w.game != loom || w.room != 28) continue;
			++ways;
			assert(w.door == 465 && w.to == 30 && w.arrival == 507 && w.var == kWorldClassValue + 40 && w.value == 1 && w.needs[0] == w.var && w.at[0] == 1 && !w.needs[1]);
		}
		assert(ways == 1 && worldValueWayDoor(loom, 28, 465) && worldShutDoor(loom, 28, 465));
		assert(!worldComesBack(loom, 78) && !worldComesBack(loom, 77) && !worldComesBack(loom, 72)); // (78 ends outside its cut-scene: an answer that goes there)
		assert(worldExportVersion("loom") >= 40);
	}
	std::puts("PASS: Loom's dragon asleep and its dark path in the catalog (bit 217.4 kept, its arrival and readers; room 65 a dark place, its doors; 828's class kept, 465 to the woods by it; the version)");
	// (From 0428) Loom's Forge and its gate in the catalog: 209 (1, 2) and
	// bits 217.8 and 220.13 kept; global scripts 85 and 112 back to the
	// Forge leaving 209 at 1 and 220.13 at 1; every draft on Rusty (561) read
	// by 209, Sleep backwards and Reflection by 217.8 too, his second tap by
	// 220.13, those two drafts used; Bobbin dressed in costume 103 by 217.8 in
	// every place but room 20 (its own row first); the gate's ways in (room
	// 35's 588 and 596) read by 217.8 at their tap, revealed, shut doors
	// opened by Opening on 589 and filed open by the gate's arrival with it
	// (wading into its box 1); no arrival of room 34; the version; at most
	// 4096 answers with a value kept.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int loom = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "loom")) loom = g;
		assert(loom >= 0);
		const int met = 209, looks = 0x8000 + 3480, vision = 0x8000 + 3533;
		assert(worldKeptValueAs(loom, met, 1) == 1 && worldKeptValueAs(loom, met, 2) == 2 && worldKeptValueAs(loom, met, 3) == -1);
		assert(worldKeptValueAs(loom, looks, 1) == 1 && worldKeptValueAs(loom, looks, 2) == -1 && worldKeptValue(loom, vision) && !worldKeptValue(loom + 1, met));
		const WorldComesBack *woken = worldComesBack(loom, 85), *seen = worldComesBack(loom, 112);
		assert(woken && woken->var == met && woken->value == 1 && !woken->to && !woken->via && seen && seen->var == vision && seen->value == 1 && !seen->to && !worldComesBack(loom, 88));
		int drafts = 0, taps = 0, alsos = 0, gate = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != loom || (v.room != 34 && v.room != 35) || v.object == 586) continue; // (from 0429 the corpse's: see below)
			assert(!v.need && !v.with && !v.later);
			if (v.room == 35) { assert((v.object == 588 || v.object == 596) && v.kind == kWorldVerbWalk && v.reads == looks && worldValueRevealed(loom, 35, v.object)); ++gate; continue; }
			assert(v.object == 561);
			if (v.kind == kWorldVerbLook) { assert(v.reads == vision); ++taps; continue; }
			assert(v.kind >= kWorldVerbDraft && v.kind < kWorldVerbDraft + 32 && v.reads == met);
			++drafts;
			if (worldValueAlso(v)) { assert(worldValueAlso(v) == looks && (v.kind == kWorldVerbDraft + 5 + 16 || v.kind == kWorldVerbDraft + 10)); ++alsos; }
		}
		assert(drafts == 27 && taps == 1 && alsos == 2 && gate == 2 && !worldValueRevealed(loom, 35, 589));
		assert(worldDraftUse(loom, 34, 561, kWorldVerbDraft + 5 + 16) && worldDraftUse(loom, 34, 561, kWorldVerbDraft + 10) && !worldDraftUse(loom, 34, 561, kWorldVerbDraft + 5));
		const WorldLeadDress *look = worldLeadDress(loom, 34, 1);
		assert(look && !look->room && look->var == looks && look->value == 1 && look->costume == 103 && worldLeadDress(loom, 35, 1) == look && worldLeadDress(loom, 20, 1) != look && !worldLeadDress(loom, 34, 103) && !worldLeadDress(loom + 1, 34, 1));
		for (int way : {588, 596}) {
			const WorldShutDoor *d = worldShutDoor(loom, 35, way);
			assert(d && d->thing == 589 && d->kind == kWorldVerbDraft && !d->var && d->opens == looks && d->openValue == 1 && worldLinkFrom(loom, 35, way) && worldLinkFrom(loom, 35, way)->target == 36);
			assert(worldShutDoorOpens(loom, 35, way, looks, 1) && !worldShutDoorOpens(loom, 35, way, looks, 0) && !worldShutDoorOpens(loom, 35, 587, looks, 1) && !worldShutDoorOpens(loom + 1, 35, way, looks, 1));
		}
		assert(worldShutDoorOpens(loom, 28, 465, 202, 2) && !worldShutDoorOpens(loom, 28, 465, 202, 1));
		const WorldValueArrival *gated = worldValueArrival(loom, 35);
		assert(gated && gated->var == looks && gated->first == 1 && gated->last == 1 && gated->wade == 1 && !gated->need && !gated->at && !gated->also && worldValueArrival(loom, 34) && worldValueArrival(loom, 34)->var != looks); // (from 0429 room 34's by Rusty's death and healing only: see below)
		assert(PanelBridge::kMostValued == 4096 && worldExportVersion("loom") >= 41);
	}
	std::puts("PASS: Loom's Forge and its gate in the catalog (209 and bits 217.8 and 220.13 kept, 85 and 112 back to the Forge, Rusty's readers, Bobbin dressed in his look anywhere, the gate's ways in by it, shut and filed open by its arrival; the version)");
	// (From 0429) Loom's halls and Rusty's death in the catalog: bits 217.13
	// (dead) and 220.8 (healed) kept; global script 87 (room 38's straw's
	// second tap) back to room 38 leaving 217.13 at 1, 98 (the corpse's
	// walk-onto) back to room 34 leaving 220.7 at 1; room 37's way back
	// (601) read by 217.8 at its tap, Bobbin's costume 119 and 120 set with
	// it; the straw's second tap by 217.13; the corpse's (room 34's 586) tap
	// and Healing by 220.7 and 217.13, revealed, its draft used; room 38's
	// bit 217.10 on every arrival; room 34 arrived at by 220.8 first, then
	// 217.13; the version.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int loom = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "loom")) loom = g;
		assert(loom >= 0);
		const int looks = 0x8000 + 3480, dead = 0x8000 + 3485, ghost = 0x8000 + 3527, healed = 0x8000 + 3528;
		assert(worldKeptValueAs(loom, dead, 1) == 1 && worldKeptValueAs(loom, dead, 2) == -1 && worldKeptValueAs(loom, healed, 1) == 1 && !worldKeptValue(loom + 1, dead));
		const WorldComesBack *killed = worldComesBack(loom, 87);
		assert(killed && killed->var == dead && killed->value == 1 && !killed->to && !killed->via && !killed->keeps); // (from 0443 86 too: see below)
		const WorldComesBack *vision = worldComesBack(loom, 98);
		assert(vision && vision->var == ghost && vision->value == 1 && !vision->to && worldKeptValueAs(loom, ghost, 1) == 1);
		const WorldValueWith *dressed = nullptr;
		int withs = 0;
		for (const WorldValueWith &w : kWorldValuesWith) if (w.game == loom) { assert(w.var == looks && !w.from && w.value == 1 && ((w.also == 119 && w.alsoValue == 103) || (w.also == 120 && w.alsoValue == 104))); dressed = &w; ++withs; }
		assert(dressed && withs == 2);
		int always = 0;
		for (const WorldArrivalVar &a : kWorldArrivalVars) if (a.always && a.room != 41 && a.room != 44 && a.room != 47 && a.game == loom /* (from 0510 not Fate of Atlantis's room 7: see its case) */) { assert(a.game == loom && a.room == 38 && a.var == 0x8000 + 3482 && a.value == 1); ++always; } // (from 0464 room 41's too: see below; from 0481 room 44's)
		assert(always == 1);
		int halls = 0, straw = 0, corpse = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != loom) continue;
			if (v.room == 37 && v.object == 601) { assert(v.kind == kWorldVerbWalk && v.reads == looks && !v.need && !v.with && !worldValueAlso(v)); ++halls; } // (from 0443 604's too: see below)
			if (v.room == 38 && v.kind == kWorldVerbLook) { assert(v.object == 610 && v.reads == kWorldBitsValue + 11 && !v.need && !v.with && !worldValueAlso(v)); ++straw; } // (from 0443 by 217.12 too, kWorldValueBits' twelfth row)
			if (v.room == 34 && v.object == 586 && (v.kind == kWorldVerbDraft + 11 || v.kind == kWorldVerbWalk)) { assert(v.reads == ghost && !v.need && !v.with && worldValueAlso(v) == dead); ++corpse; } // (from 0443 its other drafts too)
		}
		assert(halls == 1 && straw == 1 && corpse == 2 && worldValueRevealed(loom, 34, 586) && !worldValueRevealed(loom, 34, 561));
		assert(worldDraftUse(loom, 34, 586, kWorldVerbDraft + 11) && !worldDraftUse(loom, 34, 586, kWorldVerbDraft + 5));
		assert(worldLinkFrom(loom, 37, 601) && worldLinkFrom(loom, 37, 601)->target == 36);
		int arrivals = 0;
		for (const WorldValueArrival &w : kWorldValueArrivals) {
			if (w.game != loom || w.room != 34) continue;
			assert(w.var == (arrivals ? dead : healed) && w.first == 1 && w.last == 1 && !w.need && !w.wade && !w.at && !w.also);
			++arrivals;
		}
		assert(arrivals == 2 && worldValueArrival(loom, 34)->var == healed); // (from 0443 rooms 37 and 38 too: see below)
		assert(worldExportVersion("loom") >= 42);
	}
	std::puts("PASS: Loom's halls and Rusty's death in the catalog (bits 217.13 and 220.8 kept, 87 back to room 38, 98 back to the Forge, the way back by Bobbin's look, the straw's second tap and the corpse's Healing by 217.13, room 34's arrivals; the version)");
	// (From 0443) Loom's halls' first walk-in and the straw spun to gold in
	// the catalog: bits 217.10, 217.12 and 217.5 kept; room 37's box 8 an
	// answer of its own at 217.10 = 0, from box 0, global script 86 on to room
	// 38; its ways on (602, 603) shut, filed open by its arrival with 217.10,
	// and by its arrival with 217.5 (605), first, by its `also`; the straw's
	// second tap by kWorldValueBits' twelfth row (217.12, 217.13, 217.8), its
	// Straw into Gold and backwards by 217.12, room 38's arrival with it;
	// 604's three by 217.5; the corpse's other drafts by 220.7 and 217.13;
	// the version.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int loom = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "loom")) loom = g;
		assert(loom >= 0);
		const int walkedIn = 0x8000 + 3482, gold = 0x8000 + 3484, drawn = 0x8000 + 3477, dead = 0x8000 + 3485, looks = 0x8000 + 3480, ghost = 0x8000 + 3527;
		assert(worldKeptValueAs(loom, walkedIn, 1) == 1 && worldKeptValueAs(loom, gold, 1) == 1 && worldKeptValueAs(loom, drawn, 1) == 1 && worldKeptValueAs(loom, gold, 2) == -1);
		const WorldBoxAnswer *hall = worldBoxAnswer(loom, 37, 8);
		assert(hall && hall->own && hall->from == 0 && hall->var == walkedIn && hall->value == 0 && hall->object == 604 && hall->kind == kWorldVerbWalk && !worldBoxAnswer(loom, 37, 0) && !worldBoxAnswer(loom + 1, 37, 8));
		const WorldComesBack *walkIn = worldComesBack(loom, 86);
		assert(walkIn && walkIn->var == walkedIn && walkIn->value == 1 && walkIn->to == 38 && !walkIn->via && !walkIn->keeps);
		for (int way : {602, 603}) {
			const WorldShutDoor *d = worldShutDoor(loom, 37, way);
			assert(d && d->opens == walkedIn && d->openValue == 1 && worldLinkFrom(loom, 37, way) && worldShutDoorOpens(loom, 37, way, walkedIn, 1) && !worldShutDoorOpens(loom, 37, way, drawn, 1));
		}
		assert(!worldShutDoor(loom, 37, 601) && worldLinkFrom(loom, 37, 602)->target == 38 && worldLinkFrom(loom, 37, 603)->target == 41);
		const WorldValueArrival *first = worldValueArrival(loom, 37);
		assert(first && first->var == drawn && first->first == 1 && first->also == walkedIn && first->alsoValue == 1 && !worldArrivalNeed(*first));
		const WorldValueArrival *second = first + 1;
		assert(second->game == loom && second->room == 37 && second->var == walkedIn && second->first == 1 && !second->also && worldArrivalNeed(*second) == walkedIn);
		const WorldValueArrival *pile = worldValueArrival(loom, 38);
		assert(pile && pile->var == kWorldBitsValue + 12 && pile->first == 3 && pile->last == 3 && !pile->also && !worldArrivalNeed(*pile)); // (from 0444 by the door too: see below)
		const WorldValueBits *bits = worldValueBits(loom, kWorldBitsValue + 11);
		assert(bits && bits->vars[0] == gold && bits->vars[1] == dead && bits->vars[2] == looks && !bits->vars[3] && worldValueBits(loom, kWorldBitsValue) != bits && !worldValueBits(loom, kWorldBitsValue + 13) && !worldValueBits(loom + 1, kWorldBitsValue + 11));
		int spun = 0, emptied = 0, corpse = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != loom) continue;
			if (v.room == 38 && v.object == 610 && v.kind != kWorldVerbLook) { assert((v.kind == kWorldVerbDraft + 1 || v.kind == kWorldVerbDraft + 1 + 16) && v.reads == kWorldBitsValue + 12 && !worldValueAlso(v)); ++spun; } // (from 0444 by the door too)
			if (v.room == 37 && v.object != 601) { assert(v.object == 604 && (v.kind == kWorldVerbLook || v.kind == kWorldVerbDraft + 6 || v.kind == kWorldVerbDraft + 6 + 16) && v.reads == drawn && !worldValueAlso(v)); ++emptied; }
			if (v.room == 34 && v.object == 586) { assert(v.reads == ghost && worldValueAlso(v) == dead && !v.need && !v.with); ++corpse; }
		}
		assert(spun == 2 && emptied == 3 && corpse == 29);
		int always = 0;
		for (const WorldArrivalVar &a : kWorldArrivalVars) if (a.always && a.room != 41 && a.room != 44 && a.room != 47 && a.game == loom /* (from 0510 not Fate of Atlantis's room 7: see its case) */) { assert(a.room == 38 && a.var == walkedIn); ++always; } // (from 0464 room 41's too; from 0481 room 44's)
		assert(always == 1 && worldExportVersion("loom") >= 43);
	}
	std::puts("PASS: Loom's halls' first walk-in and the straw spun to gold in the catalog (bits 217.10, 217.12 and 217.5 kept, room 37's box 8 by 86 to room 38, its ways on shut and filed open, the straw's taps by three bits, 604's by 217.5, the corpse's other drafts; the version)");
	// (From 0444) Loom's straw room's door in the catalog: bit 3459 kept, as
	// its negative (its start's 1, open); kWorldValueBits' thirteenth row (217.12,
	// 3459) read and written so by the export; room 38's three arrivals by it
	// in order (gold shut, shut, gold open); the straw's spins and the door's
	// Closing and Opening by it, the way back (609) by 3459; 623 shut, filed
	// by each arrival; the version.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int loom = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "loom")) loom = g;
		assert(loom >= 0);
		const int shut = 0x8000 + 3459, gold = 0x8000 + 3484, pileBits = kWorldBitsValue + 12;
		assert(worldKeptValueAs(loom, shut, 1) == 1 && worldKeptValueAs(loom, shut, 2) == -1 && worldKeptStart(loom, shut) == 1 && !worldKeptStart(loom, gold) && !worldKeptStart(loom + 1, shut));
		const WorldValueBits *bits = worldValueBits(loom, pileBits);
		assert(bits && bits->vars[0] == gold && bits->vars[1] == shut && !bits->vars[2] && bits->values[0] == 1 && bits->values[1] == 2 && bits->values[2] == 3 && !bits->values[3]);
		const WorldValueArrival *row = worldValueArrival(loom, 38);
		const short order[3] = {3, 2, 1};
		for (int k = 0; k < 3; ++k) assert(row[k].game == loom && row[k].room == 38 && row[k].var == pileBits && row[k].first == order[k] && row[k].last == order[k] && !row[k].also && !row[k].need && !worldArrivalNeed(row[k]));
		int rows = 0;
		for (const WorldValueArrival &w : kWorldValueArrivals) if (w.game == loom && w.room == 38) ++rows;
		assert(rows == 3);
		int pile = 0, doors = 0, way = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != loom || v.room != 38) continue;
			if (v.object == 610 && v.kind != kWorldVerbLook) { assert(v.reads == pileBits); ++pile; }
			if ((v.object == 616 && v.kind == kWorldVerbDraft + 16) || (v.object == 617 && v.kind == kWorldVerbDraft)) { assert(v.reads == pileBits && !worldValueAlso(v) && !v.need && !v.with); ++doors; }
			if (v.object == 609) { assert(v.kind == kWorldVerbWalk && v.reads == shut && !worldValueAlso(v)); ++way; }
		}
		assert(pile == 2 && doors == 2 && way == 1 && worldValueTap(loom, 38, 609) && worldLinkFrom(loom, 38, 609) && !worldShutDoor(loom, 38, 609));
		const WorldShutDoor *back = worldShutDoor(loom, 38, 623);
		assert(back && back->thing == 617 && back->kind == kWorldVerbDraft && worldLinkFrom(loom, 38, 623) && worldLinkFrom(loom, 38, 623)->target == 37);
		for (int v = 1; v <= 3; ++v) assert(worldShutDoorOpens(loom, 38, 623, pileBits, v));
		assert(!worldShutDoorOpens(loom, 38, 623, pileBits, 0) && !worldShutDoorOpens(loom, 38, 623, shut, 1) && !worldShutDoorOpens(loom, 38, 609, pileBits, 1));
		assert(worldExportVersion("loom") >= 44);
	}
	std::puts("PASS: Loom's straw room's door in the catalog (bit 3459 kept as its negative, the pile by it and the gold, room 38's arrivals in order, the door's drafts and the way back by it, 623 shut and filed by each arrival; the version)");
	// (From 0464) Loom's sword on the anvil (room 41) in the catalog: var 207
	// at its scene's end (18) and bit 221.7 set (the sword ground) on every
	// arrival there (kWorldArrivalVars' `always`), 632 and 631 with class 3
	// (kWorldArrivalClasses' rows of `var` 0), its entry's scripts
	// running again in its runs (kWorldLiveEntries); bit 218.2 kept, no
	// start of its own; the sword's Twisting and Dulling read by it, no other
	// row of room 41; global script 90 on to room 43 by it; room 43's arrival
	// by it; the version.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int loom = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "loom")) loom = g;
		assert(loom >= 0);
		const int caged = 0x8000 + 3490;
		int arrivals = 0;
		for (const WorldArrivalVar &a : kWorldArrivalVars) {
			if (a.game != loom || a.room != 41) continue;
			assert(a.always && ((a.var == 207 && a.value == 18) || (a.var == 0x8000 + 3543 && a.value == 1)));
			++arrivals;
		}
		assert(arrivals == 2 && worldLiveEntry(loom, 41) && !worldLiveEntry(loom, 43));
		int classed = 0;
		for (const WorldArrivalClass &c : kWorldArrivalClasses) {
			if (c.game == 4 && (c.room == 7 || c.room == 29)) continue; // (from 0510 Fate of Atlantis's trap figurine: see its case; from 0556 its market's)
			if (c.room != 41) { assert(c.var || (c.room == 46 && c.object == 682)); continue; } // (from 0493 room 46's 682 on every arrival too: see below)
			assert(c.game == loom && !c.var && !c.value && c.cls == 3 && (c.object == 632 || c.object == 631));
			++classed;
		}
		assert(classed == 2);
		for (const WorldPresetVar &p : kWorldPresetVars) assert(p.game != loom);
		assert(worldKeptValueAs(loom, caged, 1) == 1 && worldKeptValueAs(loom, caged, 2) == -1 && !worldKeptStart(loom, caged));
		int sword = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != loom || v.room != 41) continue;
			assert(v.object == 633 && (v.kind == kWorldVerbDraft + 4 || v.kind == kWorldVerbDraft + 9 + 16) && v.reads == caged && !v.with && !v.need && !worldValueAlso(v));
			++sword;
		}
		assert(sword == 2);
		const WorldComesBack *caught = worldComesBack(loom, 90);
		assert(caught && caught->var == caged && caught->value == 1 && caught->to == 43 && !caught->via && !caught->keeps);
		const WorldValueArrival *row = worldValueArrival(loom, 43);
		assert(row && row->game == loom && row->var == caged && row->first == 1 && row->last == 1 && !row->also && !row->need && !worldArrivalNeed(*row));
		int rows = 0;
		for (const WorldValueArrival &w : kWorldValueArrivals) if (w.game == loom && w.room == 43 && w.var == caged) ++rows; // (from 0481 its others by bits 3510 and 218.3: see below)
		assert(rows == 1 && worldExportVersion("loom") >= 45);
	}
	std::puts("PASS: Loom's sword on the anvil in the catalog (var 207 at its scene's end on arrival, 632 and 631 with class 3, its entry live, bit 218.2 kept, the sword's Twisting and Dulling by it, global script 90 on to room 43, room 43's arrival by it; the version)");
	// (From 0481) Loom's cathedral freed and its way on in the catalog: bits
	// 3510 (Cob's scene seen) and 218.3 (the Bishop's ritual seen) kept, no
	// start of their own; 650's tap read by 3510, room 44's 653 tapped twice
	// by 218.3, no other row of rooms 43 and 44; global scripts 93 (back to
	// the place) and 95 (on to room 45) by them; room 43's arrivals in order,
	// caged first, then by 3510 (none by 218.3: the answers of the things an
	// arrival shows are filed by its value alone); its way on (639) shut
	// until 650's tap, filed open by that arrival; 653 no door; 639's ways
	// by values kept, room 46 with 218.3 before room 45; room 45 a story
	// place from room 44, no way back into either; room 44 always with
	// bit 3512 set (the Bishop there), not kept; the version.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int loom = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "loom")) loom = g;
		assert(loom >= 0);
		const int caged = 0x8000 + 3490, coached = 0x8000 + 3510, ritual = 0x8000 + 3491, past = 0x8000 + 3451;
		assert(worldKeptValueAs(loom, coached, 1) == 1 && worldKeptValueAs(loom, coached, 2) == -1 && !worldKeptStart(loom, coached));
		assert(worldKeptValueAs(loom, ritual, 1) == 1 && worldKeptValueAs(loom, ritual, 2) == -1 && !worldKeptStart(loom, ritual));
		int bishop = 0;
		for (const WorldArrivalVar &a : kWorldArrivalVars) if (a.game == loom && a.room == 44) { assert(a.always && a.var == 0x8000 + 3512 && a.value == 1); ++bishop; }
		assert(bishop == 1 && !worldKeptValue(loom, 0x8000 + 3512));
		int readers = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != loom || (v.room != 43 && v.room != 44)) continue;
			assert(!v.with && !v.need && !worldValueAlso(v) && ((v.room == 43 && v.object == 650 && v.kind == kWorldVerbWalk && v.reads == coached) || (v.room == 44 && v.object == 653 && v.kind == kWorldVerbLook && v.reads == ritual)));
			++readers;
		}
		assert(readers == 2);
		const WorldComesBack *scene = worldComesBack(loom, 93), *rite = worldComesBack(loom, 95);
		assert(scene && scene->var == coached && scene->value == 1 && !scene->to && !scene->via && !scene->keeps && !scene->plays);
		assert(rite && rite->var == ritual && rite->value == 1 && rite->to == 45 && !rite->via && !rite->keeps && !rite->plays);
		const int order[2] = {caged, coached};
		int rows = 0;
		for (const WorldValueArrival &w : kWorldValueArrivals) {
			if (w.game != loom || w.room != 43) continue;
			assert(rows < 2 && w.var == order[rows] && w.first == 1 && w.last == 1 && !w.need && !w.also && worldArrivalNeed(w) == (rows ? w.var : 0));
			++rows;
		}
		assert(rows == 2);
		const WorldShutDoor *way = worldShutDoor(loom, 43, 639);
		assert(way && way->thing == 650 && way->kind == kWorldVerbWalk && !way->var && worldLinkFrom(loom, 43, 639) && worldLinkFrom(loom, 43, 639)->target == 44);
		assert(worldShutDoorOpens(loom, 43, 639, coached, 1) && !worldShutDoorOpens(loom, 43, 639, coached, 0) && !worldShutDoorOpens(loom, 43, 639, caged, 1));
		assert(!worldLinkFrom(loom, 44, 653) && worldLinkFrom(loom, 44, 652) && worldLinkFrom(loom, 45, 655));
		int story = 0;
		for (const WorldStoryPlace &p : kWorldStoryPlaces) story += p.game == loom && p.room == 45 && p.from == 44;
		assert(story == 1 && worldNoWayBackInto(loom, 45) && worldNoWayBackInto(loom, 44) && !worldNoWayBackInto(loom, 43));
		int ways = 0;
		for (const WorldValueWay &w : kWorldValueWays) {
			if (w.game != loom || w.room != 43) continue;
			assert(w.door == 639 && (ways ? w.to == 45 && w.arrival == 655 && w.var == past && w.needs[0] == past && !w.needs[1] :
				w.to == 46 && w.arrival == 684 && w.var == ritual && w.value == 1 && w.needs[0] == past && w.needs[1] == ritual && w.at[0] == 1 && w.at[1] == 1 && !w.needs[2]));
			++ways;
		}
		assert(ways == 2 && worldExportVersion("loom") >= 46);
	}
	std::puts("PASS: Loom's cathedral freed and its way on in the catalog (bits 3510 and 218.3 kept, 650's tap and 653 tapped twice by them, global scripts 93 and 95, room 43's arrivals in order, 639 shut until 650's tap, 653 no door, 639 on to room 46 with 218.3; the version)");
	// (From 0493) Loom's room 46's holes in the catalog: 683's and 684's
	// class 3 (gone through) and the four's class 24 (sealed) kept at
	// kWorldClassValue + 64 to + 69, each 0 or 1, no start of their own;
	// 682's class 3 on every arrival; 683 and 684 tapped twice by their class
	// 3 and no doors (683's answer to room 26, a story place from room 46; 684's
	// global script 97 on to the Forge); Closing (48) and Healing (43) on
	// each by kWorldValueBits' seventeenth to twentieth rows, their own class
	// 3 first (683, 684), the other three's class 24 after, at every value
	// its game comes to; the last one's the seventh note (bit 220.5 kept);
	// room 47's way on (695) a door as before (its arrival by 220.5 is none
	// the export makes); the draft uses; the version.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int loom = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "loom")) loom = g;
		assert(loom >= 0);
		const int holes[6][2] = {{683, 3}, {684, 3}, {682, 24}, {683, 24}, {684, 24}, {685, 24}};
		for (int k = 0; k < 6; ++k) {
			const WorldKeptClass *c = worldKeptClass(loom, kWorldClassValue + 64 + k);
			assert(c && c->object == holes[k][0] && c->cls == holes[k][1] && worldKeptTouch(*c, true) == (holes[k][1] == 24));
			assert(worldKeptValueAs(loom, kWorldClassValue + 64 + k, 1) == 1 && worldKeptValueAs(loom, kWorldClassValue + 64 + k, 2) == -1 && !worldKeptStart(loom, kWorldClassValue + 64 + k));
		}
		const int last = 0x8000 + 3525;
		assert(worldKeptValueAs(loom, last, 1) == 1 && worldKeptValueAs(loom, last, 2) == -1 && !worldKeptStart(loom, last));
		int given = 0;
		for (const WorldArrivalClass &a : kWorldArrivalClasses) if (a.game == loom && a.room == 46) ++given;
		assert(given == 0); // (from 0522 none: 682's class 3 kept, + 126, as room 49 is gone to)
		const int c3 = kWorldClassValue + 64, s682 = kWorldClassValue + 66, c682 = kWorldClassValue + 126;
		const int bits[4][4] = {{c682, s682 + 1, s682 + 2, s682 + 3}, {c3, s682, s682 + 2, s682 + 3}, {c3 + 1, s682, s682 + 1, s682 + 3}, {s682, s682 + 1, s682 + 2, 0}}; // (from 0522 682's own class 3 first)
		for (int h = 0; h < 4; ++h) {
			const WorldValueBits *b = worldValueBits(loom, kWorldBitsValue + 16 + h);
			assert(b);
			for (int n = 0; n < 4; ++n) assert(b->vars[n] == bits[h][n]);
			assert(!b->vars[4] && !b->vars[5]);
			const bool visited = h <= 2; // (from 0522 682's too)
			for (int n = 0; n < kWorldBitsValues; ++n) assert(visited ? b->values[n] == 2 * n + 1 : b->values[n] == (n < 7 ? n + 1 : 0));
		}
		int readers = 0, taps = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != loom || v.room != 46) continue;
			assert(!v.with && !v.need && !worldValueAlso(v));
			if (v.kind == kWorldVerbLook) { assert((v.object == 683 && v.reads == c3) || (v.object == 684 && v.reads == c3 + 1) || (v.object == 682 && v.reads == c682)); ++taps; continue; } // (from 0522 682's too)
			assert(v.object >= 682 && v.object <= 685 && (v.kind == kWorldVerbDraft + 16 || v.kind == kWorldVerbDraft + 11) && v.reads == kWorldBitsValue + 16 + (v.object - 682));
			++readers;
		}
		assert(readers == 8 && taps == 3);
		const WorldComesBack *forge = worldComesBack(loom, 97);
		assert(forge && !forge->var && !forge->value && forge->to == 34 && !forge->via && !forge->keeps && !forge->plays);
		assert(!worldLinkFrom(loom, 46, 683) && !worldLinkFrom(loom, 46, 684) && worldLinkFrom(loom, 46, 681) && worldLinkFrom(loom, 26, 449) && worldLinkFrom(loom, 26, 449)->target == 46 && worldLinkFrom(loom, 34, 559));
		int story = 0;
		for (const WorldStoryPlace &p : kWorldStoryPlaces) story += p.game == loom && p.room == 26 && p.from == 46;
		assert(story == 1);
		int seventh = 0, uses = 0;
		for (const WorldNotesLearned &n : kWorldNotesLearned) {
			if (n.game != loom || n.notes != 7) continue;
			assert(n.room == 46 && n.object >= 682 && n.object <= 685 && (n.kind == kWorldVerbDraft + 16 || n.kind == kWorldVerbDraft + 11) && !n.drafts &&
				n.var == kWorldBitsValue + 16 + (n.object - 682) && n.value == (n.object == 685 ? 7 : 15)); // (from 0522 682's at 15, its class 3 too)
			++seventh;
		}
		for (int o = 682; o <= 685; ++o) uses += (worldDraftUse(loom, 46, o, kWorldVerbDraft + 16) != nullptr) + (worldDraftUse(loom, 46, o, kWorldVerbDraft + 11) != nullptr);
		assert(worldLinkFrom(loom, 47, 695) && worldLinkFrom(loom, 47, 695)->target == 50); // (from 0523 shut until bit 220.5, its arrival by it: see below)
		assert(seventh == 8 && uses == 8 && worldExportVersion("loom") >= 47);
	}
	std::puts("PASS: Loom's room 46's holes in the catalog (683's and 684's class 3 and the four's class 24 kept, from 0522 682's kept at + 126, 683 and 684 tapped twice by theirs, no doors, room 26 a story place, global script 97 on to the Forge, Closing and Healing on each by four rows of bits, the last one the seventh note; the version)");
	// (From 0522) Loom's room 49 through 682 in the catalog: 682's class 3
	// kept at kWorldClassValue + 126 (0 or 1, no start of its own), after +
	// 70 to + 125, rows of no game; no class given on arrival at room 46 any
	// more; 682 tapped twice by it, no door; room 49 a scene of its map and a
	// story place from room 46, its 704 back to room 46 at 682; bit 220.2 kept,
	// global script 99 back to room 49 by it at 1; room 49 arrived at with it,
	// 707 untouchable then (its class 24); its entry's bit 215.11; the
	// version.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int loom = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "loom")) loom = g;
		assert(loom >= 0);
		const int through = kWorldClassValue + 126, gone = 0x8000 + 3522;
		const WorldKeptClass *c = worldKeptClass(loom, through);
		assert(c && c == &kWorldKeptClasses[126] && c->object == 682 && c->cls == 3 && !worldKeptTouch(*c, true));
		assert(worldKeptValueAs(loom, through, 1) == 1 && worldKeptValueAs(loom, through, 2) == -1 && !worldKeptStart(loom, through));
		assert(worldKeptValueAs(loom, gone, 1) == 1 && worldKeptValueAs(loom, gone, 2) == -1 && !worldKeptStart(loom, gone));
		int at46 = 0, at49 = 0;
		for (const WorldArrivalClass &a : kWorldArrivalClasses) {
			at46 += a.game == loom && a.room == 46;
			if (a.game == loom && a.room == 49) { assert(a.var == gone && a.value == 1 && a.object == 707 && a.cls == 24); ++at49; }
		}
		assert(!at46 && at49 == 1);
		int taps = 0;
		for (const WorldValueReader &v : kWorldValueReaders)
			if (v.game == loom && v.room == 46 && v.object == 682 && v.kind == kWorldVerbLook) { assert(v.reads == through && !v.with && !v.need && !worldValueAlso(v)); ++taps; }
		assert(taps == 1);
		int scenes707 = 0, drafts = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != loom || v.room != 49) continue;
			assert(v.object == 707 && v.reads == gone && !v.with && !v.need && !v.later && !v.kids && !v.marks && !worldValueAlso(v));
			assert(v.kind == kWorldVerbLook || (v.kind >= kWorldVerbDraft && v.kind < kWorldVerbDraft + 32 && v.kind != 51 && v.kind != 56 && v.kind != 58 && v.kind != 59));
			++scenes707; drafts += v.kind != kWorldVerbLook;
		}
		assert(scenes707 == 28 && drafts == 27); // (707 tapped twice and each of the 27 draft kinds of its controls)
		const WorldValueBits *seal = worldValueBits(loom, kWorldBitsValue + 16);
		assert(seal && seal->vars[0] == through);
		const WorldMap *map = worldMap(loom);
		int place = 0;
		for (int i = 0; map && i < map->roomCount; ++i) place += map->rooms[i].room == 49 && map->rooms[i].resource == 49 && map->rooms[i].kind == 0;
		assert(map && place == 1 && map->roomCount == 42 && map->linkCount == 86); // (from 0524 86: room 50's 721 no door)
		assert(!worldLinkFrom(loom, 46, 682) && worldLinkFrom(loom, 49, 704) && worldLinkFrom(loom, 49, 704)->target == 46 && worldLinkFrom(loom, 49, 704)->arrival == 682);
		for (int i = 0; i < map->linkCount; ++i) assert(map->links[i].target != 49);
		int story = 0;
		for (const WorldStoryPlace &p : kWorldStoryPlaces) story += p.game == loom && p.room == 49 && p.from == 46;
		assert(story == 1 && worldNoWayBackInto(loom, 49) && worldNoWayBackInto(loom, 46));
		const WorldComesBack *scene = worldComesBack(loom, 99);
		assert(scene && scene->var == gone && scene->value == 1 && !scene->to && !scene->via && !scene->keeps && !scene->plays);
		const WorldValueArrival *arrival = worldValueArrival(loom, 49);
		assert(arrival && arrival->var == gone && arrival->first == 1 && arrival->last == 1 && !arrival->need && !arrival->also && !arrival->at && !arrival->wade && !arrival->drawn);
		int entered = 0;
		for (const WorldEntryValue &e : kWorldEntryValues) entered += e.game == loom && e.room == 49 && e.var == 0x8000 + 3451 && e.value == 1 && !e.unless;
		assert(entered == 1 && worldExportVersion("loom") >= 48);
	}
	std::puts("PASS: Loom's room 49 through 682 in the catalog (682's class 3 kept at + 126, none given on arrival, 682 tapped twice by it, room 49 a scene and a story place, its 704 back, bit 220.2 kept, global script 99 back to room 49 by it, room 49 arrived at with it, 707 untouchable then; the version)");
	// (From 0523) Loom's room 47 in the catalog: 697 touchable from the
	// export's start (its class 24 cleared, as the first walk-in leaves it)
	// and Var[211] at 1 on every arrival; 697's class 3 and 703's touch kept
	// at kWorldClassValue + 127 and + 128 (0 or 1, no start of their own);
	// 697 tapped twice by + 127, bit 220.5 too; 703's tap by kWorldValueBits'
	// twenty-first row (682's, 683's and 684's class 24 at each of its seven
	// values), 685's too: the sixteen ways; global script 100 back to room 47
	// by + 127 at 1; room 47 arrived at by bit 220.5 with 703 touchable (+ 128 its `also`), then without; its way
	// on, 695, shut, filed open by the arrival with 220.5; the version.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int loom = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "loom")) loom = g;
		assert(loom >= 0);
		const int vision = kWorldClassValue + 127, touch = kWorldClassValue + 128, last = 0x8000 + 3525, sealed = kWorldClassValue + 66;
		const WorldKeptClass *v = worldKeptClass(loom, vision), *t = worldKeptClass(loom, touch);
		assert(v && v == &kWorldKeptClasses[127] && v->object == 697 && v->cls == 3 && !worldKeptTouch(*v, true));
		assert(t && t == &kWorldKeptClasses[128] && t->object == 703 && t->cls == -24 && worldKeptTouch(*t, true));
		for (int k : {vision, touch}) assert(worldKeptValueAs(loom, k, 1) == 1 && worldKeptValueAs(loom, k, 2) == -1 && !worldKeptStart(loom, k));
		int preset = 0, always = 0;
		for (const WorldPresetClass &p : kWorldPresetClassesOff) if (p.game == loom) { assert(p.object == 697 && p.cls == 24); ++preset; }
		for (const WorldArrivalVar &a : kWorldArrivalVars) if (a.game == loom && a.room == 47) { assert(a.var == 211 && a.value == 1 && a.always); ++always; }
		assert(preset == 1 && always == 1);
		const WorldValueBits *count = worldValueBits(loom, kWorldBitsValue + 20);
		assert(count && count->vars[0] == sealed && count->vars[1] == sealed + 1 && count->vars[2] == sealed + 2 && !count->vars[3] && !count->vars[4] && !count->vars[5]);
		for (int n = 0; n < kWorldBitsValues; ++n) assert(count->values[n] == (n < 7 ? n + 1 : 0));
		assert(!worldValueBits(loom, kWorldBitsValue + 21) || worldValueBits(loom, kWorldBitsValue + 21)->game != loom);
		int taps = 0, counts = 0;
		for (const WorldValueReader &r : kWorldValueReaders) {
			if (r.game != loom || r.room != 47) continue;
			assert(!r.with && !r.need && !r.bare && !r.powered && !r.later && !r.kids && !r.marks);
			if (r.object == 697) { assert(r.kind == kWorldVerbLook && r.reads == vision && worldValueAlso(r) == last); ++taps; }
			else { assert(r.object == 703 && r.kind == kWorldVerbWalk && r.reads == kWorldBitsValue + 20 && worldValueAlso(r) == sealed + 3); ++counts; }
		}
		assert(taps == 1 && counts == 1 && worldValueRevealed(loom, 47, 703) && !worldValueRevealed(loom, 47, 697));
		const WorldComesBack *back = worldComesBack(loom, 100);
		assert(back && back->var == vision && back->value == 1 && !back->to && !back->via && !back->keeps && !back->plays);
		int arrivals = 0;
		for (const WorldValueArrival &w : kWorldValueArrivals) {
			if (w.game != loom || w.room != 47) continue;
			assert(w.var == last && w.first == 1 && w.last == 1 && !w.need && w.also == touch && w.alsoValue == (arrivals ? 0 : 1) && !w.at && !w.wade && !w.drawn);
			assert(worldArrivalNeed(w) == (arrivals ? touch : 0)); // (the second its own need: each its own arrival)
			++arrivals;
		}
		assert(arrivals == 2);
		const WorldShutDoor *way = worldShutDoor(loom, 47, 695);
		assert(way && !way->thing && !way->kind && !way->var && way->opens == last && way->openValue == 1 && worldShutDoorOpened(loom, 47, last, 1) == way && worldShutDoorOpens(loom, 47, 695, last, 1) && !worldShutDoorOpens(loom, 47, 695, touch, 1));
		assert(worldLinkFrom(loom, 47, 695) && worldLinkFrom(loom, 47, 695)->target == 50 && worldLinkFrom(loom, 47, 696) && worldLinkFrom(loom, 47, 696)->target == 46);
		assert(worldExportVersion("loom") >= 49);
	}
	std::puts("PASS: Loom's room 47 in the catalog (697 touchable from the start, Var[211] at 1 on every arrival, 697's class 3 and 703's touch kept at + 127 and + 128, 697 tapped twice by its class 3, bit 220.5 too, 703's tap by the twenty-first bits row and 685's seal, global script 100 back to room 47, room 47 arrived at by 220.5 and then by 703's touch, its way on shut until 220.5; the version)");
	// (From 0524) Loom's room 50 and the way home in the catalog: bit 220.3
	// kept (0 or 1, no start of its own); 721 no door, tapped by it; global
	// script 89 on to room 7 by it at 1; room 7's 251 to room 50 at 721 and
	// 252 to room 9 at 267 with bit 215.11, their links to rooms 5 and 8
	// otherwise; room 50's entry's 215.11; the version.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int loom = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "loom")) loom = g;
		assert(loom >= 0);
		const int seen = 0x8000 + 3523, past = 0x8000 + 3451;
		assert(worldKeptValueAs(loom, seen, 1) == 1 && worldKeptValueAs(loom, seen, 2) == -1 && !worldKeptStart(loom, seen));
		int taps = 0;
		for (const WorldValueReader &r : kWorldValueReaders)
			if (r.game == loom && r.room == 50) { assert(r.object == 721 && r.kind == kWorldVerbWalk && r.reads == seen && !r.with && !r.need && !worldValueAlso(r)); ++taps; }
		assert(taps == 1 && !worldLinkFrom(loom, 50, 721) && worldLinkFrom(loom, 50, 722) && worldLinkFrom(loom, 50, 722)->target == 47);
		const WorldComesBack *scene = worldComesBack(loom, 89);
		assert(scene && scene->var == seen && scene->value == 1 && scene->to == 7 && !scene->via && !scene->keeps && !scene->plays);
		int ways = 0;
		for (const WorldValueWay &w : kWorldValueWays) {
			if (w.game != loom || w.room != 7) continue;
			assert((w.door == 251 && w.to == 50 && w.arrival == 721) || (w.door == 252 && w.to == 9 && w.arrival == 267));
			assert(w.var == past && w.value == 1 && w.needs[0] == past && w.at[0] == 1 && !w.needs[1]);
			++ways;
		}
		assert(ways == 2 && worldValueWayDoor(loom, 7, 251) && worldValueWayDoor(loom, 7, 252));
		assert(worldLinkFrom(loom, 7, 251) && worldLinkFrom(loom, 7, 251)->target == 5 && worldLinkFrom(loom, 7, 252) && worldLinkFrom(loom, 7, 252)->target == 8);
		int entered = 0;
		for (const WorldEntryValue &e : kWorldEntryValues) entered += e.game == loom && e.room == 50 && e.var == past && e.value == 1 && !e.unless;
		assert(entered == 1 && worldExportVersion("loom") >= 50);
	}
	std::puts("PASS: Loom's room 50 and the way home in the catalog (bit 220.3 kept, 721 tapped by it, no door, global script 89 on to room 7 by it, room 7's 251 to room 50 and 252 to room 9 by bit 215.11, room 50's entry's 215.11; the version)");
	// (From 0362) Loom's tower and workers in the catalog: room 22 a place of
	// levels, every door of it its levels' (its arrivals file them), room 18's
	// none; room 16's workers' Invisibility and backwards read by bit 216.15.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int loom = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "loom")) loom = g;
		assert(loom >= 0 && worldEntryLevels(loom, 22) && !worldEntryLevels(loom, 18) && !worldEntryLevels(loom, 13) && !worldEntryLevels(loom + 1, 22));
		assert(worldEntryFromDoor(loom, 22, 400) && worldEntryFromDoor(loom, 22, 401) && worldEntryFromDoor(loom, 22, 402) && !worldEntryFromDoor(loom, 22, 0) && !worldEntryFromDoor(loom, 18, 367));
		const int seen = 0x8000 + 3471;
		int workers = 0;
		for (const WorldValueReader &v : kWorldValueReaders)
			if (v.game == loom && v.room == 16) { assert(v.object == 350 && v.reads == seen && (v.kind == kWorldVerbDraft + 7 || v.kind == kWorldVerbDraft + 7 + 16) && !worldValueAlso(v)); ++workers; }
		assert(workers == 2 && worldKeptValue(loom, seen) && worldExportVersion("loom") >= 34);
	}
	std::puts("PASS: Loom's tower and workers in the catalog (room 22 a place of levels, its doors theirs; room 16's workers by bit 216.15)");
	std::puts("PASS: Loom's sphere's visions and glass tower in the catalog (the sphere by its count and its hall; room 22's levels by where one came from; its chalice by its story and its being full; the castle's way in by where one has been)");
	std::puts("PASS: Loom's Crystalgard in the catalog (372's class kept as its touch; the two gone from room 18 only; its upper hall by where one came from, its bell and the furnace's door, arrived at first; Terror heard)");
	std::puts("PASS: Loom's sixth note, its waterspout's walk box and room 18 in the catalog (the straw's three rows; box 2 while it twists; 372's class kept, read by its second tap and both ways on, the arrival)");
	std::puts("PASS: Loom's waterspout and its notes known in the catalog (the way on and Twisting backwards by its class kept, no door; the beach with its boat, drawn; the waterspout calm; story places; notes by drafts used and by the way on)");
	// (From 0313) A later game's value reader of one of its cast given to
	// (Give, `with` the thing given, filed under kWorldPersonThing and their
	// costume): only where they are given to through a thing of the place
	// (kWorldGivenAs), no need, kids, marks or later. Day of the Tentacle's
	// lab coat (room 16, 112): its class 6 kept as its negative (freed), read
	// by Red Edison (83) given the help-wanted sign (300) and by the coat's
	// Pick up. One of the cast posed (kWorldCastPoses): a later game's, of
	// its cast, a value kept, found by game and costume alone; the horse
	// (room 21, costume 89) asleep in its animation 9 by bit 104.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (worldHome(v.game) || v.object < kWorldPersonThing) continue;
			assert(v.kind == kWorldVerbGive && v.with > 0 && !v.need && !v.kids && !v.marks && !v.later && !v.bare && (worldGivenAs(v.game, v.room, v.object - kWorldPersonThing) || worldHeldThing(v.game))); // (from 0506 or one of a game of things held, given to as they stand: Sam & Max's psychic repairman)
		}
		int dott = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "tentacle")) dott = g;
		const int coatFree = kWorldClassValue + 8;
		const WorldKeptClass *coat = worldKeptClass(dott, coatFree);
		assert(coat && coat->object == 112 && coat->cls == -6 && worldKeptClassHas(*coat, 0) && !worldKeptClassHas(*coat, 1) && !worldKeptClass(dott + 1, coatFree));
		assert(worldKeptValue(dott, coatFree) && worldKeptValueAs(dott, coatFree, 1) == 1 && worldKeptValueAs(dott, coatFree, 2) == -1);
		int sign = 0, pick = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != dott || v.reads != coatFree) continue;
			sign += v.room == 16 && v.object == kWorldPersonThing + 83 && v.kind == kWorldVerbGive && v.with == 300 && worldValueNeed(v) == 0;
			pick += v.room == 16 && v.object == 112 && v.kind == kWorldVerbPickUp && !v.with && !v.need;
		}
		assert(sign == 1 && pick == 1 && worldGivenAs(dott, 16, 83) && worldGivenAs(dott, 16, 83)->object == 113);
		for (const WorldCastPose &p : kWorldCastPoses) {
			assert(p.game >= 0 && p.game < games && !worldHome(p.game) && p.pose >= 0 && worldKeptValue(p.game, p.var) && worldCastPose(p.game, p.costume) == &p);
			bool cast = false;
			for (const WorldCastGuest &c : kWorldCast) cast = cast || (c.game == p.game && c.guest.costume == p.costume);
			assert(cast);
		}
		assert(worldCastPose(dott, 89) && worldCastPose(dott, 89)->var == 0x8000 + 104 && worldCastPose(dott, 89)->pose == 9 && !worldCastPose(dott, 88) && !worldCastPose(dott + 1, 89));
		assert(worldExportVersion("tentacle") >= 38);
	}
	std::puts("PASS: a later game's value reader of one of its cast given to, Day of the Tentacle's lab coat and its horse posed asleep in the catalog");
	// (From 0316) What comes after Monkey Island's three trials. A talk begun
	// by arriving (kWorldTalks' `object` kWorldArrivalAnswer, Walk), of a
	// game with its way of choosing (kWorldTalkChoices), at a place of its
	// map, reading a value kept; one not begun below its least or played in
	// other rooms too (kWorldTalksElsewhere) a row of kWorldTalks. A way by
	// values kept (kWorldValueWays): of a door of its map, its rows' values
	// kept, its first rows the crew's (3) then the lookout's (2), to a story
	// place, at one of that place's doors. A place whose entry reads where
	// the one played came from (kWorldEntriesFrom): its value a class kept,
	// its arrival by it, `from` a place one of its doors leads to, its two
	// doors doors of it; set apart from the doors' other checks. An answer
	// played a while elsewhere (kWorldAwayAnswers) a row of
	// kWorldValueReaders. Things a place's own animation draws
	// (kWorldTalkAnimated) a range. Monkey Island's rows: the dock (83) by
	// 276 (1 to 5, least 1); Meathook's house (37) by 88 and 304; the Sword
	// Master (61, 720, Talk) by bit 20 and 304, least 1, in rooms 44 and 62,
	// her costume 25; given the note (940) by 89, played in room 44, she gone
	// with 89 and her place arrived at with it; Meathook's island (48), its far
	// side from 37 by 597's class 24, 596 opened and 597 shut there, the cable
	// (602 to 605) ridden with the chicken (391) by it; his beast's door (37,
	// 486) no door now, opened with 481 shown and picked up by its class 6
	// taken (kept as its negative); its export's version 42 on.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		const int mi = 0;
		assert(sameId(kWorldGames[mi].gameid, "monkey") && worldExportVersion("monkey") >= 42);
		const WorldTalkChoices *how = worldTalkChoices(mi);
		assert(how && how->choice == 193 && how->first == 120 && how->last >= 123);
		auto inMap = [](int game, int room) {
			const WorldMap *map = worldMap(game);
			for (int i = 0; map && i < map->roomCount; ++i) if (map->rooms[i].room == room) return true;
			return false;
		};
		auto linkOf = [](int game, int room, int door) { return worldLinkFrom(game, room, door); };
		for (const WorldTalk &t : kWorldTalks) {
			if (t.object != kWorldArrivalAnswer) continue;
			assert(t.game >= 0 && t.game < games && !worldHome(t.game) && t.kind == kWorldVerbWalk && !t.costume && worldTalkChoices(t.game)); // (from 0369 by things carried too)
			// (From 0370 none read only by a cannon's, kWorldTalkBoxesTable's `aimer`.
			// From 0445 or one begun only by a value kept, kWorldTalkBegins: The
			// Curse's swamp, Murray's, by bit 366.)
			bool begunByKept = false;
			for (const WorldTalkBegin &b : kWorldTalkBegins) begunByKept = begunByKept || (b.game == t.game && b.room == t.room && b.object == kWorldArrivalAnswer && worldKeptValue(t.game, b.var));
			assert(t.reads ? worldKeptValue(t.game, t.reads) || worldCarriedValue(t.game, t.reads) : (worldTalkBoxes(t.game, t.room) && worldTalkBoxes(t.game, t.room)->aimer) || begunByKept);
			assert(inMap(t.game, t.room) && worldArrivalTalkRow(t.game, t.room) == &t && worldArrivalTalk(t.game, t.room) && !worldArrivalTalk(t.game, t.room + 1000));
		}
		for (const WorldTalkElsewhere &e : kWorldTalksElsewhere) {
			int rows = 0;
			for (const WorldTalk &t : kWorldTalks) rows += t.game == e.game && t.room == e.room && t.object == e.object && t.kind == e.kind;
			assert(rows == 1 && e.least >= 0 && worldTalkElsewhere(e.game, e.room, e.object, e.kind) == &e && !worldTalkElsewhere(e.game, e.room, e.object, e.kind + 1));
		}
		const WorldTalk *dock = worldArrivalTalkRow(mi, 83), *house = worldArrivalTalkRow(mi, 37);
		const WorldTalkElsewhere *dockLeast = worldTalkElsewhere(mi, 83, kWorldArrivalAnswer, kWorldVerbWalk);
		assert(dock && dock->reads == 276 && dock->gives == 940 && dockLeast && dockLeast->least == 1);
		assert(house && house->reads == 0x8000 + 88 && house->also[0] == 0x8000 + 304 && !worldTalkElsewhere(mi, 37, kWorldArrivalAnswer, kWorldVerbWalk));
		for (int v = 1; v <= 5; ++v) assert(worldKeptValueAs(mi, 276, v) == v);
		assert(worldKeptValueAs(mi, 276, 6) == -1 && worldKeptValueAs(mi, 276, 0) == 0 && !worldKeptValue(1, 276));
		assert(worldDuelValue(mi, 0x8000 + 20) && !worldKeptValue(mi, 0x8000 + 20));
		for (int bit : {449, 304, 88, 89, 51}) assert(worldKeptValue(mi, 0x8000 + bit) && worldKeptValueAs(mi, 0x8000 + bit, 1) == 1 && worldKeptValueAs(mi, 0x8000 + bit, 2) == -1);
		int master = 0;
		for (const WorldTalk &t : kWorldTalks)
			master += t.game == mi && t.room == 61 && t.object == 720 && t.kind == kWorldVerbTalk && t.costume == 25 && t.reads == 0x8000 + 20 && t.also[0] == 0x8000 + 304;
		const WorldTalkElsewhere *clearing = worldTalkElsewhere(mi, 61, 720, kWorldVerbTalk);
		assert(master == 1 && clearing && clearing->least == 1 && clearing->rooms[0] == 44 && clearing->rooms[1] == 62);
		// (The ways onto the dock: each door's crew row first. From 0338 one
		// to a place with its own ways back too, a game's of no talks: the
		// Last Crusade's.)
		for (const WorldValueWay &w : kWorldValueWays) {
			// (From 0461 the mansion's two into room 52 too, which no talks export goes through: the verbs self-test does.)
			assert(w.game >= 0 && w.game < games && (!worldHome(w.game) || (sameId(kWorldGames[w.game].gameid, "maniac") && w.to == 52)) && linkOf(w.game, w.room, w.door) && worldValueWayDoor(w.game, w.room, w.door) && (w.game != mi || worldNoWayBackInto(w.game, w.to))); // (from 0349 the Last Crusade's, a game of talks now too; from 0356 Loom's castle's to a place of its map)
			// (From 0493 Loom's way to room 46 arriving at 684, no door since: the
			// one played put there all the same.)
			// (From 0524 likewise its way back to room 50 arriving at 721, no door
			// since: global script 89's, a value reader.)
			const bool holeArrival = sameId(kWorldGames[w.game].gameid, "loom") && ((w.to == 46 && w.arrival == 684) || (w.to == 50 && w.arrival == 721)) && !linkOf(w.game, w.to, w.arrival);
			assert((linkOf(w.game, w.to, w.arrival) || holeArrival) && worldKeptValue(w.game, w.var) && worldKeptValueAs(w.game, w.var, w.value) == w.value);
			bool ended = false;
			for (int k = 0; k < kWorldValueWayNeeds; ++k) {
				if (!w.needs[k]) { ended = true; continue; }
				assert(!ended && worldKeptValue(w.game, w.needs[k]) && worldKeptValueAs(w.game, w.needs[k], w.at[k]) == w.at[k]);
			}
		}
		for (int door : {458, 494, 872}) {
			const int room = door == 458 ? 35 : door == 494 ? 38 : 85;
			const WorldValueWay *first = nullptr, *second = nullptr;
			for (const WorldValueWay &w : kWorldValueWays) if (w.game == mi && w.room == room && w.door == door) (first ? second : first) = &w;
			assert(first && second && first->value == 3 && second->value == 2 && first->to == 83 && second->to == 83 && linkOf(mi, room, door)->target == 33);
			assert(first->needs[0] == 195 && first->at[0] == 3 && second->needs[1] == 0x8000 + 449 && second->at[1] == 0);
		}
		assert(!worldValueWayDoor(mi, 33, 435) && !worldValueWayDoor(1, 35, 458));
		// (Meathook's island's sides.)
		for (const WorldEntryFrom &f : kWorldEntriesFrom) {
			if (!f.prev) continue; // (from 0353's: see below)
			const WorldKeptClass *c = worldKeptClass(f.game, f.var);
			const WorldValueArrival *w = worldValueArrival(f.game, f.room);
			assert(c && worldKeptValue(f.game, f.var) && f.value == 1 && w && w->var == f.var && w->first == f.value && w->last == f.value);
			assert(linkOf(f.game, f.room, f.opens) && linkOf(f.game, f.room, f.shuts) && f.opens != f.shuts && linkOf(f.game, f.room, f.opens)->target == f.from);
			assert(worldEntryFromDoor(f.game, f.room, f.opens) && worldEntryFromDoor(f.game, f.room, f.shuts) && !worldEntryFromDoor(f.game, f.room, f.from) && f.prev > 0);
		}
		const WorldKeptClass *side = worldKeptClass(mi, kWorldClassValue + 9), *beast = worldKeptClass(mi, kWorldClassValue + 10);
		assert(side && side->object == 597 && side->cls == 24 && beast && beast->object == 486 && beast->cls == -6);
		int cable = 0, door = 0, note = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			cable += v.game == mi && v.room == 48 && v.object >= 602 && v.object <= 605 && v.kind == kWorldVerbUse && v.with == 391 && v.reads == kWorldClassValue + 9;
			door += v.game == mi && v.room == 37 && v.object == 486 && v.reads == kWorldClassValue + 10 && ((v.kind == kWorldVerbOpen && v.need == 481) || (v.kind == kWorldVerbPickUp && !v.need));
			note += v.game == mi && v.room == 61 && v.object == 720 && v.kind == kWorldVerbGive && v.with == 940 && v.reads == 0x8000 + 89;
		}
		assert(cable == 4 && door == 2 && note == 1 && !linkOf(mi, 37, 486) && linkOf(mi, 37, 477));
		for (const WorldAwayAnswer &a : kWorldAwayAnswers) {
			int rows = 0;
			for (const WorldValueReader &v : kWorldValueReaders) rows += v.game == a.game && v.room == a.room && v.object == a.object && v.kind == a.kind && v.with == a.with;
			assert(rows == 1 && worldAwayAnswer(a.game, a.room, a.object, a.kind, a.with) == &a && a.away != a.room && a.away >= 0);
		}
		const WorldAwayAnswer *given = worldAwayAnswer(mi, 61, 720, kWorldVerbGive, 940);
		assert(given && given->away == 44 && !worldAwayAnswer(mi, 61, 720, kWorldVerbGive, 0));
		for (const WorldTalkAnimated &a : kWorldTalkAnimated) assert(a.game >= 0 && a.game < games && a.first > 0 && a.first <= a.last && worldTalkAnimated(a.game, a.room, a.last) && !worldTalkAnimated(a.game, a.room, a.last + 1));
		bool gone = false;
		for (const WorldCastGone &c : kWorldCastGones) gone = gone || (c.game == mi && c.costume == 25 && c.var == 0x8000 + 89);
		const WorldValueArrival *house61 = worldValueArrival(mi, 61);
		assert(gone && house61 && house61->var == 0x8000 + 89 && house61->first == 1 && house61->last == 1 && !house61->need);
	}
	std::puts("PASS: talks begun by arriving, played elsewhere or not below a value, ways by values kept, a place's sides by where one came from, answers played a while elsewhere (Monkey Island after its trials in the catalog)");
	// (From 0319) Day of the Tentacle's founding fathers' story. 216 kept at
	// each of its steps (2, 4, 5 and 6; 3, which global script 21 passes on
	// its way, let go), bits 41, 61, 52, 75, 69 and 70; the rows reading
	// them: the letter used on Dwayne, the gag lighter picked up, the
	// lighters swapped, the cigar given to George Washington only with the
	// real lighter carried too (kWorldAlsoCarried, filed under it, no person,
	// no thing of the place), the teeth given, the blanket on the chimney, the
	// quill pen and the teeth picked up; Dwayne gone by bit 41; the things
	// only those give carried in the answers of two (kWorldLateCarried); the
	// salesman's talk (choices 120 to 128 into 177, as Monkey Island 2's
	// verbs, by 61 with 52 and 75, giving the cigar). A chase (kWorldChases):
	// a later game's, its thing drawn as an actor once caught
	// (kWorldActorThings), its two values kept, its answer filed apart from an
	// arrival's and a holder's. Global scripts 21 and 28 come back
	// (kWorldComesBacks) leaving 216 at 4 and 5, which kWorldValuesWith sets
	// with bits 11 and 135; room 13's entry run again (kWorldLiveEntries).
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int dott = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "tentacle")) dott = g;
		assert(dott >= 0 && worldExportVersion("tentacle") >= 39);
		const int fathers = 216;
		assert(worldKeptValue(dott, fathers) && !worldKeptCount(dott, fathers));
		for (int x : {0, 2, 4, 5, 6}) assert(worldKeptValueAs(dott, fathers, x) == x);
		assert(worldKeptValueAs(dott, fathers, 3) == -1 && worldKeptValueAs(dott, fathers, 7) == -1);
		for (int bit : {41, 61, 52, 75, 69, 70}) assert(worldKeptValue(dott, 0x8000 + bit) && worldKeptValueAs(dott, 0x8000 + bit, 1) == 1 && worldKeptValueAs(dott, 0x8000 + bit, 2) == -1);
		auto rows = [&](int room, int object, int kind, int with, int need, int reads) {
			int n = 0;
			for (const WorldValueReader &v : kWorldValueReaders)
				n += v.game == dott && v.room == room && v.object == object && v.kind == kind && v.with == with && v.need == need && v.reads == reads && !v.kids && !v.marks && !v.later && !v.bare && !v.powered;
			return n;
		};
		assert(rows(30, 253, kWorldVerbUse, 26, 0, 0x8000 + 41) == 1 && rows(30, 252, kWorldVerbPickUp, 0, 0, 0x8000 + 41) == 1 && rows(26, 187, kWorldVerbUse, 252, 0, 0x8000 + 61) == 1);
		assert(rows(13, 86, kWorldVerbGive, 184, kWorldAlsoCarried + 187, fathers) == 1 && rows(13, 86, kWorldVerbGive, 182, 0, fathers) == 1);
		assert(rows(24, 168, kWorldVerbUse, 88, 0, fathers) == 1 && rows(13, 82, kWorldVerbPickUp, 0, 0, fathers) == 1 && rows(26, 182, kWorldVerbPickUp, 0, 0, 0x8000 + 69) == 1);
		for (const WorldValueReader &v : kWorldValueReaders) {
			const int also = worldValueAlsoCarried(v);
			const bool zak = sameId(kWorldGames[v.game].gameid, "zak"); // (from 0393 Lou's things, the CashCard carried)
			assert(also >= 0 && (!also || (!worldValueNeedsPerson(v) && v.need != kWorldCarriedNeed && worldValueNeed(v) == v.need && (!worldHome(v.game) || zak))));
			if (v.game == dott && v.room == 13 && v.object == 86 && v.with == 184) assert(also == 187);
			else if (v.game == dott && v.room == 7 && v.object == 25 && v.with == 105) assert(also == 106); // (from 0325 the rain)
			else if (sameId(kWorldGames[v.game].gameid, "indy3") && v.room >= 179 && v.room <= 183 && v.with == 272) assert(also == 68); // (from 0333 the library's slabs)
			else if (v.game == dott && v.room == 37 && v.object == 357) assert(also == 352); // (from 0341 the diamond ordered)
			else if (sameId(kWorldGames[v.game].gameid, "ft") && v.room == 6 && v.object == 60 && v.kind == kWorldVerbHand) assert(also == 59); // (from 0343 the bike, the keys carried)
			else if (zak && v.room == 7 && worldSoldVerb(v.game, v.room, v.object, v.kind)) assert(also == 18 && !v.with); // (from 0393)
			else if (sameId(kWorldGames[v.game].gameid, "monkey2") && v.room == 39 && v.object == 422 && v.need) assert(also == 391 && !v.with); // (from 0484 the bar's stool with the mug carried)
			else assert(!also);
		}
		WorldValueReader plain = {(short)dott, 13, 86, kWorldVerbGive, 182, 0, 0, 0, fathers, 0, 0, 0};
		assert(!worldValueAlsoCarried(plain));
		plain.need = kWorldAlsoCarried; assert(!worldValueAlsoCarried(plain));
		plain.need = kWorldAlsoCarried + 0x1000; assert(!worldValueAlsoCarried(plain));
		plain.need = kWorldCarriedNeed; assert(!worldValueAlsoCarried(plain));
		int dwayne = 0;
		for (const WorldCastGone &c : kWorldCastGones) dwayne += c.game == dott && c.costume == 157 && c.var == 0x8000 + 41;
		assert(dwayne == 1);
		for (int thing : {252, 187, 184, 182, 88}) {
			int late = 0;
			for (const WorldLateCarried &l : kWorldLateCarried) late += l.game == dott && l.thing == thing;
			assert(late == 1);
		}
		const WorldTalkChoices *choices = worldTalkChoices(dott);
		assert(choices && choices->choice == 177 && choices->first == 120 && choices->last == 128 && worldTalks(dott) && worldTalkGives(dott, 184) && !worldTalkGives(dott, 182));
		int salesman = 0;
		for (const WorldTalk &t : kWorldTalks)
			if (t.game == dott && t.room != 9 && t.room != 29 && t.room != 13 && t.room != 55) { // (from 0536 room 55's, the human show's judges': see there; from 0332 room 9's: see below; from 0346 room 29's, Dr. Fred's: see the end; from 0421 room 13's, George Washington's: see there)
				assert(t.room == 26 && t.object == 188 && t.kind == kWorldVerbTalk && t.costume == 110 && t.reads == 0x8000 + 61 && t.gives == 184 && worldKeptValue(dott, t.reads));
				for (int a = 0; a < kWorldTalkAlso; ++a) assert(!t.also[a] || (worldKeptValue(dott, t.also[a]) && t.also[a] != t.reads));
				assert(t.also[0] == 0x8000 + 52 && t.also[1] == 0x8000 + 75 && !t.also[2]);
				++salesman;
			}
		assert(salesman == 1);
		assert(kWorldChaseAnswer != kWorldArrivalAnswer && kWorldChaseAnswer != kWorldHolderAnswer && kWorldChaseAnswer > 0xFF00);
		int chases = 0;
		for (const WorldChase &w : kWorldChases) {
			// (From 0380 one that leaves, `goes`: no `need`, its thing a door
			// of its place's into `goes`, by its `reads` kept; else as before.)
			assert(w.game >= 0 && w.game < games && !worldHome(w.game) && w.thing > 0 && w.thing < 0x4000 && w.need >= 0 && w.need < 0x4000 && w.need != w.thing && w.costume > 0 && w.reach > 0);
			assert(w.goes ? !w.need && worldLinkFrom(w.game, w.room, w.thing) && worldLinkFrom(w.game, w.room, w.thing)->target == w.goes && w.reads && worldKeptValue(w.game, w.reads) && w.reads != w.caught :
				w.need > 0 && !w.reads && worldActorThing(w.game, w.room, w.thing));
			assert(worldKeptValue(w.game, w.caught) && worldKeptValue(w.game, w.gone) && w.caught != w.gone);
			assert(w.fromX >= 0 && w.fromY >= 0 && w.x >= 0 && w.y >= 0 && (w.fromX - w.x >= w.reach || w.x - w.fromX >= w.reach || w.fromY - w.y >= w.reach || w.y - w.fromY >= w.reach));
			chases += w.game == dott;
		}
		assert(chases == 1 && kWorldChases[0].room == 26 && kWorldChases[0].thing == 182 && kWorldChases[0].need == 190 && kWorldChases[0].costume == 115 &&
			worldActorThing(dott, 26, 182)->costume == 115 && worldActorThing(dott, 26, 182)->x == 187 && worldActorThing(dott, 26, 182)->y == 103);
		for (const WorldComesBack &c : kWorldComesBacks) {
			// (From 0331 by `via` with no script, or ending at `to`, its value
			// what it leaves then, 0 too.)
			// (From 0343 or leaving none, `var` and `value` 0; from 0344 then a
			// script and nothing else, an answer of one thing's.)
			assert(c.game >= 0 && c.game < games && (!worldHome(c.game) || worldSwitchChooses(c.game))); // (from 0641 an oldest game's whose switch lists its players: Zak's)
			assert(c.var ? worldKeptValue(c.game, c.var) && worldKeptValueAs(c.game, c.var, c.value) == c.value && (c.value || c.to) : c.script > 0 && !c.value && !c.via); // (from 0365 a `to` too)
			assert(c.script > 0 ? worldComesBack(c.game, c.script) == &c && !c.via : c.via > 0 && worldComesBackVia(c.game, c.via) == &c);
		}
		assert(worldComesBack(dott, 21) && worldComesBack(dott, 21)->value == 4 && worldComesBack(dott, 28) && worldComesBack(dott, 28)->value == 5 && !worldComesBack(dott, 23) && !worldComesBack(dott + 1, 21)); // (from 0391 23, not 22: the vacuum's invention comes back)
		int with4 = 0, with5 = 0;
		for (const WorldValueWith &w : kWorldValuesWith) {
			assert(w.game >= 0 && w.game < games && worldKeptValue(w.game, w.var) && !worldKeptValue(w.game, w.also) && w.also != w.var && w.from != w.value &&
				worldKeptValueAs(w.game, w.var, w.from) == w.from && worldKeptValueAs(w.game, w.var, w.value) == w.value);
			with4 += w.game == dott && w.var == fathers && w.from == 2 && w.value == 4 && w.also == 0x8000 + 11 && w.alsoValue == 1;
			with5 += w.game == dott && w.var == fathers && w.from == 4 && w.value == 5 && (w.also == 0x8000 + 11 || w.also == 0x8000 + 135) && w.alsoValue == 1;
		}
		assert(with4 == 1 && with5 == 2);
		assert(worldLiveEntry(dott, 13) && !worldLiveEntry(dott, 24) && !worldLiveEntry(dott + 1, 13));
		for (const WorldLiveEntry &l : kWorldLiveEntries) assert(l.game >= 0 && l.game < games && !worldHome(l.game));
	}
	std::puts("PASS: Day of the Tentacle's founding fathers' story in the catalog (216 and its bits kept, their rows, the lighter carried too, the salesman's talk, the teeth's chase, the cut-scenes that come back)");
	// (From 0322) A later game's row's `also`, a second value kept it reads:
	// both kept, never with `marks`, filed under worldValueKey (`reads`' value
	// in the low byte, `also`'s in the next). Red Edison's battery: the paper
	// given reading bit 7, the oil, the vinegar and the quill pen given
	// reading 213 (a count) with bit 7, the battery's Pick up reading 215; the
	// vinegar and the quill pen carried in the answers of two.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int dott = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "tentacle")) dott = g;
		assert(dott >= 0 && worldExportVersion("tentacle") >= 40);
		assert(worldValueKey(2, 1) == 0x102 && worldValueKey(3, 0) == 3 && worldValueKey(0x1FF, 0x101) == 0x1FF);
		int alsoRows = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			const int also = worldValueAlso(v);
			if (!also) continue;
			assert((!worldHome(v.game) || v.game == 11 || v.game == 10) && !v.marks && (!v.kids || v.game == 10) && v.reads && also != v.reads && (worldKeptValue(v.game, v.reads) || worldValueBits(v.game, v.reads)) && (worldKeptValue(v.game, also) || worldValueBits(v.game, also))); // (from 0396 Zak's cabin's too, an oldest game's: not the mansion's; from 0408 several bits at once, Day of the Tentacle's plug; from 0409 an `also` so too, its battery and diamond; from 0436 `reads` several at once, kWorldValueBits, Monkey Island 2's statue and coffins; from 0532 the mansion's, its export playing them)
			alsoRows += v.game == dott || v.game == 3 || sameId(kWorldGames[v.game].gameid, "loom"); // (from 0338 the Last Crusade's torch's too; from 0356 Loom's too)
		}
		int alsoTable = 0;
		for (const WorldValueAlso &a : kWorldValueAlsos) {
			int rows = 0;
			for (const WorldValueReader &v : kWorldValueReaders) rows += v.game == a.game && v.room == a.room && v.object == a.object && v.kind == a.kind && v.with == a.with && v.reads == a.reads;
			assert(rows == 1 || (rows == 2 && sameId(kWorldGames[a.game].gameid, "monkey2") && a.room == 39 && a.object == 422)); // (from 0484 the bar's stool's two, with the mug carried and without)
			alsoTable += a.game == dott || a.game == 3 || sameId(kWorldGames[a.game].gameid, "loom"); // (from 0355 Day of the Tentacle's and the Last Crusade's: Full Throttle's parts pile's row is another game's; from 0356 Loom's too)
		}
		assert(alsoRows == alsoTable && alsoTable >= 3); // (from 0328 the soap's row too)
		const int edison = kWorldPersonThing + 83, paper = 0x8000 + 7;
		auto row = [&](int room, int object, int kind, int with, int reads, int also) {
			int n = 0;
			for (const WorldValueReader &v : kWorldValueReaders)
				n += v.game == dott && v.room == room && v.object == object && v.kind == kind && v.with == with && v.reads == reads && worldValueAlso(v) == also && !v.need;
			return n;
		};
		assert(row(16, edison, kWorldVerbGive, 218, paper, 0) == 1 && row(16, edison, kWorldVerbGive, 98, 213, paper) == 1 && row(16, edison, kWorldVerbGive, 442, 213, paper) == 1 &&
			row(16, edison, kWorldVerbGive, 82, 213, paper) == 1 && row(16, 114, kWorldVerbPickUp, 0, 215, 0) == 1);
		assert(worldKeptCount(dott, 213) && worldKeptValueAs(dott, 213, 3) == 3 && worldKeptValueAs(dott, 213, 5) == 3 && worldKeptValueAs(dott, 213, -1) == 0);
		assert(worldKeptValue(dott, paper) && worldKeptValueAs(dott, 215, 4) == 4 && worldKeptValueAs(dott, 215, 2) == -1);
		for (int thing : {442, 82}) {
			int late = 0;
			for (const WorldLateCarried &l : kWorldLateCarried) late += l.game == dott && l.thing == thing;
			assert(late == 1);
		}
	}
	std::puts("PASS: a later game's row reading two values kept at once, Day of the Tentacle's battery in the catalog");
	// (From 0325) Day of the Tentacle's rain: 214 kept (2 the bucket filled,
	// 3 soapy), bits 8 and 13; the well's row and the weather vane's with 106
	// carried too; global script 10 come back with bit 8; room 19 arrived at
	// with bit 13 (Ben Franklin indoors).
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int dott = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "tentacle")) dott = g;
		assert(dott >= 0 && worldExportVersion("tentacle") >= 41);
		assert(worldKeptValueAs(dott, 214, 2) == 2 && worldKeptValueAs(dott, 214, 3) == 3 && worldKeptValueAs(dott, 214, 1) == -1);
		assert(worldKeptValue(dott, 0x8000 + 8) && worldKeptValue(dott, 0x8000 + 13));
		int well = 0, vane = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			well += v.game == dott && v.room == 14 && v.object == 97 && v.kind == kWorldVerbUse && v.with == 105 && v.reads == 214 && !v.need;
			vane += v.game == dott && v.room == 7 && v.object == 25 && v.kind == kWorldVerbUse && v.with == 105 && v.reads == 214 && worldValueAlsoCarried(v) == 106;
		}
		assert(well == 1 && vane == 1);
		assert(worldComesBack(dott, 10) && worldComesBack(dott, 10)->var == 0x8000 + 8 && worldComesBack(dott, 10)->value == 1);
		const WorldValueArrival *indoors = worldValueArrival(dott, 19);
		assert(indoors && indoors->var == 0x8000 + 13 && indoors->first == 1 && indoors->last == 1 && !indoors->need && !indoors->wade);
	}
	std::puts("PASS: Day of the Tentacle's rain in the catalog (the bucket filled and soapy, the weather vane, global script 10 come back, Ben Franklin indoors)");
	// (From 0328) The maid's soap: 121's class 32 kept as its negative (out),
	// the bell's Pull with room 18's 125 open leaving it, 125 open with it
	// (kWorldValuesWith, kWorldThingPicture), the soap's Pick up by it and
	// its Use with the bucket by 214 and it (kWorldValueAlsos); the maid
	// gone from room 17 while it is out.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int dott = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "tentacle")) dott = g;
		assert(dott >= 0 && worldExportVersion("tentacle") >= 42);
		const int out = kWorldClassValue + 18;
		const WorldKeptClass *soap = worldKeptClass(dott, out);
		assert(soap && soap->object == 121 && soap->cls == -32 && worldKeptValue(dott, out) && worldKeptValueAs(dott, out, 1) == 1);
		int bell = 0, pick = 0, use = 0, with = 0, gone = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			bell += v.game == dott && v.room == 18 && v.object == 126 && v.kind == kWorldVerbPull && v.need == 125 && v.reads == out;
			pick += v.game == dott && v.room == 17 && v.object == 121 && v.kind == kWorldVerbPickUp && !v.need && v.reads == out;
			use += v.game == dott && v.room == 17 && v.object == 121 && v.kind == kWorldVerbUse && v.with == 105 && v.reads == 214 && worldValueAlso(v) == out;
		}
		for (const WorldValueWith &w : kWorldValuesWith)
			with += w.game == dott && w.var == out && w.from == 0 && w.value == 1 && w.also == kWorldThingPicture + 125 && w.alsoValue == 1;
		for (const WorldCastGone &g : kWorldCastGones) gone += g.game == dott && g.costume == 86 && g.var == out;
		assert(bell == 1 && pick == 1 && use == 1 && with == 1 && gone == 1);
	}
	std::puts("PASS: Day of the Tentacle's maid's soap in the catalog (kept as her soap out, the bell with 125 open, 125 open with it, the soap's rows, the maid gone)");
	// (From 0320) A wait played on (kWorldWaitedOns) and a cut-scene skipped
	// (kWorldSkippeds): each a row of kWorldValueReaders of a later game, one
	// row each, a script and clock of its own, ticks past 1. Monkey Island 2's
	// rows: the bucket of mud (124, by bit 367) over Largo's door (room 13,
	// 123), its local script 208 waiting on VAR_TMR_3 (13) to 7200, Largo
	// under it kept (bit 368); the door shut and pushed by his laundry left
	// (369), his claim ticket (111) carried in the answers of two; his spit
	// (room 9, 74) taken on the paper (68), no value read; his grandfather's
	// grave (room 17, 175) dug with the shovel (45) by bit 100, its
	// cut-scene skipped.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		auto rows = [](int game, int room, int object, int kind, int with) {
			int n = 0;
			for (const WorldValueReader &v : kWorldValueReaders) n += v.game == game && v.room == room && v.object == object && v.kind == kind && v.with == with;
			return n;
		};
		for (const WorldWaitedOn &w : kWorldWaitedOns) {
			assert(w.game >= 0 && w.game < games && !worldHome(w.game) && w.script > 0 && w.clock > 0 && w.ticks > 1 && rows(w.game, w.room, w.object, w.kind, w.with) == 1);
			assert(worldWaitedOn(w.game, w.room, w.object, w.kind, w.with) == &w && !worldSkipped(w.game, w.room, w.object, w.kind, w.with));
		}
		for (const WorldSkipped &w : kWorldSkippeds) assert(w.game >= 0 && w.game < games && (!worldHome(w.game) || worldGiveWatcherStand(w.game, w.room) > 0) && rows(w.game, w.room, w.object, w.kind, w.with) >= 1); // (from 0642 one row or more, by who is played (`kids`), and an oldest game's in a place its watchers answer, kWorldGiveWatchers: Zak's sentry)
		auto reads = [](int room, int object, int kind, int with) {
			for (const WorldValueReader &v : kWorldValueReaders)
				if (v.game == 1 && v.room == room && v.object == object && v.kind == kind && v.with == with && !v.need && !v.bare && !v.later && !v.kids && !v.marks) return v.reads;
			return -1;
		};
		const WorldWaitedOn *mud = worldWaitedOn(1, 13, 123, kWorldVerbUse, 124);
		assert(mud && mud->script == 208 && mud->clock == 13 && mud->ticks == 7200 && !worldWaitedOn(0, 13, 123, kWorldVerbUse, 124) && !worldWaitedOn(1, 13, 123, kWorldVerbUse, 0));
		assert(reads(13, 123, kWorldVerbUse, 124) == 0x8000 + 367 && reads(13, 123, kWorldVerbClose, 0) == 0x8000 + 369 && reads(13, 123, kWorldVerbPush, 0) == 0x8000 + 369);
		assert(reads(9, 74, kWorldVerbUse, 68) == 0 && reads(17, 175, kWorldVerbUse, 45) == 0x8000 + 100 && reads(13, 123, kWorldVerbOpen, 0) == -1);
		assert(worldSkipped(1, 17, 175, kWorldVerbUse, 45) && !worldSkipped(1, 17, 175, kWorldVerbUse, 0) && !worldSkipped(0, 17, 175, kWorldVerbUse, 45));
		for (int v : {0x8000 + 368, 0x8000 + 369, 0x8000 + 100, 0x8000 + 367}) assert(worldKeptValue(1, v) && worldKeptValueAs(1, v, 1) == 1 && worldKeptValueAs(1, v, 2) == -1 && !worldKeptValue(0, v));
		assert(worldLinkFrom(1, 13, 123) && !worldPutBack(1, 13, 124));
		bool ticket = false;
		for (const WorldLateCarried &l : kWorldLateCarried) ticket = ticket || (l.game == 1 && l.thing == 111);
		assert(ticket && worldExportVersion("monkey2") >= 41);
	}
	std::puts("PASS: from 0320 a wait played on and a cut-scene skipped, Monkey Island 2's bucket of mud over Largo's door, his claim ticket, spit and grandfather's grave in the catalog");
	// (From 0331) A script session (kWorldSessions): a later game's, its place
	// exported, its value kept (1), its rows of kWorldValueReaders reading it
	// (the kite's: the battery used with the key, the key picked up and pushed,
	// the string pushed carried, each reading 215 too); the place arrived at
	// in it; global script 11 ending there (`to`), the string's way through
	// room 10 (`via`); the battery on the key's class with 215 at 5.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int dott = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "tentacle")) dott = g;
		assert(dott >= 0 && worldExportVersion("tentacle") >= 43);
		const int count = (int)(sizeof(kWorldSessions) / sizeof(kWorldSessions[0]));
		for (int k = 0; k < count; ++k) {
			const WorldSession &w = kWorldSessions[k];
			if (w.game == -1) { assert(!w.room && !w.script && !w.shows && !worldSession(4, kWorldSessionValue + k)); continue; } // (from 0556 held for others' rows)
			// (From 0556 one whose verbs are its game's own verb script, `late` 0:
			// Fate of Atlantis's knife trick, room 29's local 207, global 4.)
			assert(w.game >= 0 && w.game < games && !worldHome(w.game) && w.script >= 200 && (w.verbs >= 200 || (!w.verbs && worldSessionHold(w.game, kWorldSessionValue + k)) || (w.game == 4 && w.room == 29 && w.verbs == 4 && !w.late)) && w.verbs != w.script && w.clock != w.script); // (from 0519 `verbs` 0, its game's own: a session held, kWorldSessionHolds)
			assert(worldSession(w.game, kWorldSessionValue + k) == &w && worldSessionIn(w.game, w.room) == kWorldSessionValue + k && worldKeptValueAs(w.game, kWorldSessionValue + k, 1) == 1);
			assert(!worldSession(w.game + 1, kWorldSessionValue + k) && !worldSessionIn(w.game, w.room + 1) && !worldKeptClass(w.game, kWorldSessionValue + k));
		}
		const int kite = worldSessionIn(dott, 9);
		assert(kite && worldSession(dott, kite)->script == 203 && worldSession(dott, kite)->verbs == 204 && worldSession(dott, kite)->clock == 202 && worldSession(dott, kite)->late == 33);
		int rows = 0;
		for (const WorldValueReader &v : kWorldValueReaders)
			if (v.game == dott && v.room == 9 && v.reads == 215 && worldValueAlso(v) == kite) {
				++rows;
				assert((v.object == 34 && (v.with == 114 || !v.with) && !v.need) || (v.object == 33 && v.kind == kWorldVerbPush && v.need == kWorldCarriedNeed));
			}
		assert(rows == 4);
		const WorldValueArrival *flown = worldValueArrival(dott, 9);
		assert(flown && flown->var == kite && flown->first == 1);
		assert(worldComesBack(dott, 11) && worldComesBack(dott, 11)->to == 9 && worldComesBackVia(dott, 10) && worldComesBackVia(dott, 10)->var == 215 && worldComesBackVia(dott, 10)->value == 6);
		int key = 0, coat = 0;
		for (const WorldValueClass &c : kWorldValueClasses) key += c.game == dott && c.var == 215 && c.value == 5 && c.room == 9 && c.object == 34 && c.cls == 21 && c.set;
		for (const WorldValueReader &v : kWorldValueReaders) coat += v.game == dott && v.room == 19 && v.object == 130 && v.kind == kWorldVerbGive && v.with == 112 && v.reads == 0x8000 + 13;
		assert(key == 1 && coat == 1);
	}
	std::puts("PASS: a script session in the catalog (Day of the Tentacle's kite: its rows, its arrival, the coat's way there, the string's way through the sky, the key's class)");
	// (From 0332) A session's clock (kWorldSessionClocks): a session's own,
	// its `late` before `over`, its talk (kWorldTalks' row of the session's
	// value, Walk) in its place; a talk begun only with a value so
	// (kWorldTalkBegins): an arrival's in its place, its value kept, one of
	// its rows of kWorldTalksElsewhere setting its least; none of another
	// game's.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int dott = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "tentacle")) dott = g;
		assert(dott >= 0 && worldExportVersion("tentacle") >= 44);
		for (const WorldSessionClock &c : kWorldSessionClocks) {
			const WorldSession *k = worldSession(c.game, kWorldSessionValue + c.session);
			if (k && !k->late) { // (from 0556 one of `late` 0: no talk, its clock its own: Fate of Atlantis's knife trick)
				int talks = 0;
				for (const WorldTalk &t : kWorldTalks) talks += t.game == c.game && t.object == kWorldSessionValue + c.session;
				const WorldSessionClock *own = worldSessionClock(c.game, kWorldSessionValue + c.session);
				assert(!c.late && c.over > 0 && !c.waited && !c.overVar && !talks && own && own->game == c.game && own->session == c.session && own->over == c.over);
				continue;
			}
			assert(k && k->late && c.late > 0 && c.over > c.late && c.waited > 0 && c.overVar > 0 && c.waited != c.overVar && c.waited != k->lateVar && worldSessionClock(c.game, kWorldSessionValue + c.session) == &c);
			int talks = 0;
			for (const WorldTalk &t : kWorldTalks) talks += t.game == c.game && t.room == k->room && t.object == kWorldSessionValue + c.session && t.kind == kWorldVerbWalk && !t.costume;
			assert(talks == 1 && !worldSessionClock(c.game + 1, kWorldSessionValue + c.session));
		}
		const WorldSessionClock *kite = worldSessionClock(dott, kWorldSessionValue + 0);
		assert(kite && kite->late == 5 * 60 && kite->over == 20 * 60 && kite->waited == 158 && kite->overVar == 159);
		for (const WorldTalkBegin &b : kWorldTalkBegins) {
			if (b.game == 4 && b.room == 29) { assert(b.object == 305 || b.object == 306 || b.object == 307 || b.object == kWorldPersonThing + 12 || b.object == kWorldPersonThing + 97); continue; } // (from 0556 the market's: see its case)
			if (b.game == 9 && b.room == 29) continue; // (from 0445 The Curse's Murray's, begun by a value kept, his arrival's reading nothing: see its own case)
			if (b.game == 0 && ((b.room == 30 && b.object == 401) || (b.room == 43 && b.object == 592))) continue; // (from 0507 Monkey Island's shop's door and Captain Smirk's: see their own case)
			if (b.object != kWorldArrivalAnswer && worldScriptTalk(b.game, b.object)) { assert(((b.game == 1 && b.room == 19) || (b.game == 3 && (b.room == 46 || b.room == 39 || b.room == 38))) && !b.x && !b.y); continue; } // (from 0383 Rapp Scallion's: see its own case; from 0425 Berlin's likewise; from 0426 the ticket taker's; from 0454 the bowl's)
			if (b.object != kWorldArrivalAnswer && b.game == 1) { assert(b.room == 21 && b.object == 219 && !b.x && !b.y); continue; } // (from 0384 the voodoo lady's by her jar: see its own case)
			if (b.object != kWorldArrivalAnswer) { assert((b.game == dott && b.room == 29 && b.object == 222) || (b.game == 4 && b.room == 76 && (b.object == kWorldPersonThing + 62 || b.object == kWorldPersonThing + 72)) || (b.game == 6 && b.room == 55 && b.object == kWorldPersonThing + 228) || (b.game == dott && b.room == 55 && b.object == 579 && b.var == 222 && b.value == 54) || (b.game == 4 && b.room == 27 && b.object == kWorldPersonThing + 46)); continue; } /* (from 0550 Trottier's: see its own case) */ // (from 0536 the human show's judges': see its own case; from 0346 Dr. Fred's: see the end; from 0397 Fate of Atlantis's Sternhart's and its parrot's; from 0462 Sam & Max's room 55's person's: see its own case)
			if (b.game == 1 && b.room == 56) continue; // (from 0381 Elaine's, of no other room: see its own case)
			if (b.game == 0 && b.room == 59) continue; // (from 0660 Stan's tour, two rows, met first with bit 17 clear: see its own case)
			const WorldTalk *t = worldArrivalTalkRow(b.game, b.room);
			const WorldTalkElsewhere *e = worldTalkElsewhere(b.game, b.room, b.object, kWorldVerbWalk);
			if (worldTalkBoxes(b.game, b.room) && worldTalkBoxes(b.game, b.room)->aimer) { assert(t && !t->reads && !e && worldKeptValue(b.game, b.var)); continue; } // (from 0370 a cannon's: see there)
			// (From 0399 a row whose value is not kept, its game's story before,
			// the export's only: Fate of Atlantis's office, its three; its talk
			// by things carried, the Lost Dialogue.)
			const bool kept = worldKeptValue(b.game, b.var);
			assert(b.object == kWorldArrivalAnswer && t && t->reads && (worldKeptValue(b.game, t->reads) || (b.game == 4 && worldCarriedValue(b.game, t->reads))) &&
				(kept ? worldKeptValueAs(b.game, b.var, b.value) == b.value : b.game == 4 && b.room == 1));
			assert(e && e->least >= 1 && worldTalkBegin(b.game, b.room, b.object) && (worldTalkBegin(b.game, b.room, b.object) == &b || b.game == 4) && !worldTalkBegin(b.game, b.room + 1, b.object));
		}
		const WorldTalkBegin *offer = worldTalkBegin(dott, 9, kWorldArrivalAnswer);
		assert(offer && offer->var == 0x8000 + 8 && offer->value == 1 && worldArrivalTalkRow(dott, 9)->reads == 0x8000 + 76 && worldKeptValue(dott, 0x8000 + 216));
		assert(sizeof(kWorldSessionClocks) / sizeof(kWorldSessionClocks[0]) == 2 /* (from 0556 the knife trick's) */ && sizeof(kWorldTalkBegins) / sizeof(kWorldTalkBegins[0]) == 38 /* (from 0660 + 2, Stan's tour's; from 0550 + 1, Trottier's; from 0556 + 12, the market's) */); // (from 0536 23: the human show's judges'; from 0346 3: Dr. Fred's two; from 0370 4: The Curse's cannon; from 0381 5: Elaine's; from 0383 6: Rapp Scallion's; from 0384 8: the voodoo lady's two by her jar; from 0397 11: Fate of Atlantis's three; from 0399 14, its office's three; from 0425 15, Berlin's; from 0426 16, the ticket taker's; from 0445 18: Murray's two; from 0454 19, the bowl's; from 0462 20, Sam & Max's room 55's person; from 0507 22: Monkey Island's shop's door and Captain Smirk's)
	}
	std::puts("PASS: from 0332 a session's clock and its talk, a talk begun only with a value so, in the catalog (Day of the Tentacle's kite: Franklin's talk, his offer)");
	// (From 0341) Day of the Tentacle's contract and diamond in the catalog:
	// the contract's rows by 221 (room 7's 24 by Dr. Fred's word too), the
	// telephone's by the contract mailed and the number known with the
	// credit card carried, the mailbox's cut-scene coming back; all kept.
	{
		using namespace WorldCatalog;
		int dott = -1;
		for (int g = 0; g < (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0])); ++g) if (sameId(kWorldGames[g].gameid, "tentacle")) dott = g;
		assert(dott >= 0 && worldExportVersion("tentacle") >= 45);
		int mailbox = 0, phone = 0, ink = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != dott) continue;
			ink += v.room == 43 && v.object == 439 && v.kind == kWorldVerbUse && v.with == 347 && v.reads == 221 && !v.need;
			mailbox += v.room == 7 && v.object == 24 && v.kind == kWorldVerbUse && v.with == 347 && v.reads == 221 && worldValueAlso(v) == 0x8000 + 37;
			phone += v.room == 37 && v.object == 357 && v.kind == kWorldVerbPickUp && v.need == kWorldAlsoCarried + 352 && v.reads == 0x8000 + 38 && worldValueAlso(v) == kWorldBitsValue + 3; // (from 0409 bit 39 among bits 9 and 10)
		}
		assert(ink == 1 && mailbox == 1 && phone == 1);
		for (int var : {221, 0x8000 + 37, 0x8000 + 38, 0x8000 + 39, 0x8000 + 331}) assert(worldKeptValue(dott, var));
		assert(worldKeptValueAs(dott, 221, 2) == 2 && worldComesBack(dott, 7) && worldComesBack(dott, 7)->var == 0x8000 + 38 && worldComesBack(dott, 7)->value == 1);
		int late = 0;
		for (const WorldLateCarried &l : kWorldLateCarried) late += l.game == dott && (l.thing == 347 || l.thing == 352);
		assert(late == 2);
	}
	std::puts("PASS: from 0341 Day of the Tentacle's contract and diamond in the catalog");
	// (From 0342) One of the cast while a value is so (kWorldCastWhiles): of
	// a later game's cast, by a value kept or things carried, its `unless`
	// kept; a value an answer's way leaves (kWorldGoesWith): kept, read by the
	// arrival's talk there. Monkey Island 2's Largo in his room with the doll
	// carried, before 56; the pins on the doll there needing him, by 56; 535
	// on the way to the voodoo lady, her talk by it; Largo gone by 56.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		for (const WorldCastWhile &w : kWorldCastWhiles) {
			assert(w.game >= 0 && w.game < games && !worldHome(w.game) && (!w.var /* (from 0397 there always) */ || worldKeptValue(w.game, w.var) || worldCarriedValue(w.game, w.var) || worldTrialValue(w.game, w.var) /* (from 0482 a trial's bit) */) && (!w.unless || worldKeptValue(w.game, w.unless) || worldTrialValue(w.game, w.unless)));
			bool cast = false;
			for (const WorldCastGuest &c : kWorldCast) cast = cast || (c.game == w.game && c.guest.costume == w.costume);
			assert(cast);
		}
		for (const WorldGoesWith &w : kWorldGoesWith) {
			const WorldTalk *t = worldArrivalTalkRow(w.game, w.to);
			bool read = t && t->reads == w.var;
			for (int k = 0; t && k < kWorldTalkAlso; ++k) read = read || t->also[k] == w.var;
			assert(w.game >= 0 && w.game < games && worldKeptValue(w.game, w.var) && worldKeptValueAs(w.game, w.var, w.value) == w.value && w.from != w.to && read);
		}
		const WorldCarriedValue *doll = worldCarriedValue(1, kWorldCarriedValue + 2);
		assert(doll && doll->things[0] == 117 && doll->rooms[0] == 13 && kWorldCastWhiles[0].room == 13 && kWorldCastWhiles[0].costume == 16 && kWorldCastWhiles[0].var == kWorldCarriedValue + 2 && kWorldCastWhiles[0].unless == 0x8000 + 56);
		int pins = 0, gone = 0;
		for (const WorldValueReader &v : kWorldValueReaders) pins += v.game == 1 && v.room == 13 && v.object == 117 && v.kind == kWorldVerbUse && v.with == 118 && v.need == kWorldPersonThing + 16 && v.reads == 0x8000 + 56;
		for (const WorldCastGone &c : kWorldCastGones) gone += c.game == 1 && c.costume == 16 && c.var == 0x8000 + 56;
		assert(pins == 1 && gone == 1 && worldCastActor(1, 16) && worldCastActor(1, 16)->actor == 6 && kWorldGoesWith[0].to == 21 && kWorldGoesWith[0].var == 0x8000 + 535 && worldExportVersion("monkey2") >= 43);
	}
	std::puts("PASS: from 0342 one of the cast while a value is so, a value an answer's way leaves, Monkey Island 2's Part I's end in the catalog");
	// (From 0344) An answer of one thing's cut-scene that comes back
	// (kWorldComesBacks' row of no value): The Curse of Monkey Island's
	// Voodoo Lady's pin (room 30, 707), whose hand starts global script 223
	// (room 72 shown, the shop again); its only row, none of another game's
	// of no value but Full Throttle's bartender's scene (0343); its export
	// version 33 on.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int comi = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "comi")) comi = g;
		assert(comi >= 0 && worldExportVersion("comi") >= 33 && worldExportVersion("comi") >= kWorldExportVersion + 8); // (from 0369 34)
		const WorldComesBack *pin = worldComesBack(comi, 223);
		assert(pin && pin->var == 0 && pin->value == 0 && pin->to == 0 && pin->via == 0 && !worldComesBackVia(comi, 72) && !worldComesBack(comi, 222) && !worldComesBack(comi + 1, 223));
		int rows = 0, unvalued = 0;
		for (const WorldComesBack &c : kWorldComesBacks) { rows += c.game == comi; unvalued += !c.var; }
		assert(rows == 1 && unvalued >= 8); // (from 0493 8: Loom's 684 tapped twice, global 97, on to the Forge; from 0633 a shared table: at least, Full Throttle's room 61's 321 walked through as an exit, global 191, too) (and 0343's Full Throttle's, from 0365 its part brought to Mo, global 86; from 0422 Day of the Tentacle's Dr. Fred hauled into his lab, global 64; from 0423 Dead Cousin Ted hauled up the chimney, global 63; from 0424 the opening's end, global 44; from 0436 Monkey Island 2's statue, global 159)
	}
	std::puts("PASS: from 0344 an answer of one thing's cut-scene that comes back in the catalog (The Curse of Monkey Island's Voodoo Lady's pin)");
	// (From 0369) The Curse of Monkey Island's small pirate's talk (room 9,
	// 277): its row (its parrot's Talk, Wally's costume, begun by bits 495 and
	// 117, both kept), its menus its verbs 500 to 539 into 255, its
	// asked-once bits, its scratch, its phase (bit 182: the insults' values
	// forgotten), recorded from saved states (its game alone), its touches;
	// the hook and Wally its talk shows (their rows of kWorldValueReaders, of
	// no value), the hook and the gaff carried late, the gaff's two rows; its
	// export version 34 on.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int comi = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "comi")) comi = g;
		assert(comi >= 0 && worldExportVersion("comi") >= 34 && worldExportVersion("comi") >= kWorldExportVersion + 9); // (from 0370 a later one too)
		int rows = 0;
		for (const WorldTalk &t : kWorldTalks) {
			if (t.game != comi || t.object == kWorldArrivalAnswer || t.room != 9) continue; // (from 0370 its cannon's arrival: see there; from 0430 Plunder Island's: see there)
			++rows;
			assert(t.room == 9 && t.object == 277 && t.kind == kWorldVerbTalk && t.costume == 25 && t.reads == 0x8000 + 495 && t.also[0] == 0x8000 + 117 && !t.also[1] && !t.gives);
			assert(worldKeptValue(comi, t.reads) && worldKeptValue(comi, t.also[0]));
		}
		assert(rows == 1 && worldTalks(comi));
		const WorldTalkChoices *how = worldTalkChoices(comi);
		assert(how && how->choice == 255 && how->first == 500 && how->last == 515 && worldTalkTouches(comi));
		int once = 0;
		for (const WorldTalkOnce &o : kWorldTalkOnces) if (o.game == comi) { ++once; assert(o.var > 0x8000 && o.var != 0x8000 + 182 && o.var != 0x8000 + 111 && o.var != 0x8000 + 114); }
		assert(once == 6 && worldTalkOnce(comi, 0x8000 + 115) && worldTalkOnce(comi, 0x8000 + 197) && !worldTalkOnce(comi, 0x8000 + 187));
		assert(worldTalkScratch(comi, 14) && worldTalkScratch(comi, 235) && worldTalkScratch(comi, 598) && !worldTalkScratch(comi, 494) && !worldTalkScratch(comi, 497) && !worldTalkScratch(comi + 1, 235));
		assert(worldTalkScratch(6, 25) && worldTalkScratch(6, 301) && !worldTalkScratch(6, 193) && !worldTalkScratch(6, 192) && !worldTalkScratch(5, 301)); // (from 0462 Sam & Max's: who spoke last, a loop's count; not its strip's page nor its count of icons asked)
		int phases = 0;
		for (const WorldTalkPhase &p : kWorldTalkPhases) {
			assert(p.game >= 0 && p.game < games && p.when[0]);
			for (int k = 0; k < kWorldTalkForgets; ++k) for (int w = 0; w < kWorldTalkWhens; ++w) assert(!p.forgets[k] || p.forgets[k] != p.when[w]);
			phases += p.game == comi && p.room == 9 && p.object == 277 && p.when[0] == 0x8000 + 182 && p.forgets[0] == 494 && p.forgets[1] == 497;
		}
		assert(phases == 1);
		int resumes = 0;
		for (const WorldTalkResume &r : kWorldTalkResumes) resumes += r.game == comi;
		assert(resumes == 1 && (int)(sizeof(kWorldTalkResumes) / sizeof(kWorldTalkResumes[0])) == 1 && worldTalkResumes(comi) && !worldTalkResumes(comi - 1));
		assert(worldTalkShown(comi, 9, 280) && worldTalkShown(comi, 9, 288) && !worldTalkShown(comi, 9, 277) && worldTalkShown(comi, 9, 289) == (worldExportVersion("comi") >= 35)); // (from 0370 the cannon he leaves too)
		int hookRows = 0, gaffRows = 0, late = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != comi || v.room != 9 || v.object == 282 || v.object == 289) continue; // (from 0370 the rope and the cannon: see there)
			assert(!v.reads && !v.need && !v.later && !v.kids && !v.marks && (worldTalkShown(comi, 9, v.object) || v.object == 279));
			hookRows += v.object == 280 && !v.with; gaffRows += (v.object == 280 && v.with == 279) || (v.object == 279 && v.with == 280);
		}
		for (const WorldLateCarried &l : kWorldLateCarried) late += l.game == comi && (l.thing == 280 || l.thing == 281);
		assert(sizeof(kWorldTalkShowns) / sizeof(kWorldTalkShowns[0]) == 3); // (from 0370 3: the cannon)
		assert(hookRows == 2 && gaffRows == 2 && late == 2);
	}
	std::puts("PASS: from 0369 The Curse of Monkey Island's small pirate's talk in the catalog (its row, menus, asked-once bits, scratch, phase, saved states, what its end shows, the gaff)");
	// (From 0370) The Curse of Monkey Island's cannon on LeChuck's ship (room
	// 10): a talk begun by arriving (no value read), only while bit 159 is
	// clear (kWorldTalkBegins), its controls a cannon (kWorldTalkBoxesTable's
	// `aimer`, actor 3, turned by 234 and 235): its four buttons the ships'
	// walk boxes 1, 4, 2 and 3, each its own label and aim, the aims within
	// the ranges its scripts turn it in (140 to 520 by 10; 0 to 15); no way
	// out of its own, nothing held, its menus told apart by 496 and array
	// 467; bit 159 kept; its export version 35 on; Full Throttle's cab's row
	// no cannon.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int comi = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "comi")) comi = g;
		assert(comi >= 0 && worldExportVersion("comi") >= 35 && worldExportVersion("comi") >= kWorldExportVersion + 10); // (from 0415 a later one too)
		const WorldTalkBoxes *b = worldTalkBoxes(comi, 10);
		assert(b && !worldTalkBoxes(comi, 9) && b->verbScript == 2004 && b->aimer == 3 && b->aimVars[0] == 234 && b->aimVars[1] == 235 && !b->leave && !b->leaveLabel);
		assert(!b->held && !b->dogVar && !b->footBit && !b->meat && !b->timer && b->state[0] == 496 && !b->state[1] && b->stacks[0] == 467 && !b->stacks[1]);
		assert(b->busyFirst == 2008 && b->busyLast >= 2012 && b->busyAlso[0] == 2006 && b->busyAlso[1] == 2017);
		static const short kBoxes[] = {1, 4, 2, 3};
		int buttons = 0;
		for (int k = 0; k < kWorldTalkBoxesMost && b->boxes[k]; ++k) {
			assert(k < 4 && b->boxes[k] == kBoxes[k] && b->labels[k] && *b->labels[k]);
			assert(b->aims[k][0] >= 140 && b->aims[k][0] <= 520 && b->aims[k][0] % 10 == 0 && b->aims[k][1] >= 0 && b->aims[k][1] <= 15);
			for (int j = 0; j < k; ++j) assert(std::strcmp(b->labels[j], b->labels[k]) && (b->aims[j][0] != b->aims[k][0] || b->aims[j][1] != b->aims[k][1]));
			++buttons;
		}
		assert(buttons == 4);
		const WorldTalk *t = worldArrivalTalkRow(comi, 10);
		assert(t && t->kind == kWorldVerbWalk && !t->reads && !t->gives && !t->also[0] && !worldArrivalTalk(comi, 9) && !worldTalkDoor(comi, 10));
		const WorldTalkBegin *begins = worldTalkBegin(comi, 10, kWorldArrivalAnswer);
		assert(begins && begins->var == 0x8000 + 159 && begins->value == 0 && !begins->x && !begins->y && worldKeptValue(comi, 0x8000 + 159));
		const WorldTalkBoxes *cab = worldTalkBoxes(7, 28);
		assert(cab && !cab->aimer && cab->leave == 192 && cab->held == 409);
	}
	std::puts("PASS: from 0370 The Curse of Monkey Island's cannon in the catalog (begun by arriving while bit 159 is clear, its four ships' boxes fired at by their aims, no way out of its own, bit 159 kept)");
	// (From 0370) The Curse of Monkey Island outside the hull and Part I's
	// end: room 11 in its door map (a place), by room 9's gunport (278) and
	// back by its 333; arrived at with bit 159 set (kWorldValueArrivals);
	// the gaff on the debris (334) by 159, the cutlass and the skeleton's arm
	// carried late; the cutlass on the cannon's rope (282) by its class 6,
	// kept as its negative (kWorldClassValue + 32), bit 168 kept; the cannon
	// (289) a door gone through by the hand, by the rope and 159 (its second
	// value), a thing his talk shows.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int comi = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "comi")) comi = g;
		assert(comi >= 0 && worldExportVersion("comi") >= 35);
		const WorldMap *map = worldMap(comi);
		int hull = 0;
		for (int i = 0; map && i < map->roomCount; ++i) hull += map->rooms[i].room == 11;
		assert(hull == 1);
		const WorldLink *out = worldLinkFrom(comi, 9, 278), *back = worldLinkFrom(comi, 11, 333);
		assert(out && out->target == 11 && out->arrival == 333 && back && back->target == 9 && back->arrival == 278 && worldLinkFrom(comi, 9, 289) && worldLinkFrom(comi, 9, 289)->target == 10);
		int arrivals = 0;
		for (const WorldValueArrival &w : kWorldValueArrivals) arrivals += w.game == comi && w.room == 11 && w.var == 0x8000 + 159 && w.first == 1 && w.last == 1 && !w.need && !w.at;
		assert(arrivals == 1);
		static const int kRows[][5] = {{11, 334, kWorldVerbUse, 281, 0x8000 + 159}, {9, 282, kWorldVerbUse, 335, kWorldClassValue + 32}, {9, 289, kWorldVerbHand, 0, kWorldClassValue + 32}};
		for (const int *r : kRows) {
			int rows = 0;
			for (const WorldValueReader &v : kWorldValueReaders) rows += v.game == comi && v.room == r[0] && v.object == r[1] && v.kind == r[2] && v.with == r[3] && v.reads == r[4] && !v.need && !v.later && !v.kids && !v.marks;
			assert(rows == 1 && worldKeptValue(comi, r[4]));
		}
		int also = 0;
		for (const WorldValueAlso &a : kWorldValueAlsos) also += a.game == comi && a.room == 9 && a.object == 289 && a.kind == kWorldVerbHand && !a.with && a.reads == kWorldClassValue + 32 && a.also == 0x8000 + 159;
		const WorldKeptClass *rope = worldKeptClass(comi, kWorldClassValue + 32);
		assert(also == 1 && rope && rope->object == 282 && rope->cls == -6 && worldKeptValue(comi, 0x8000 + 168));
		assert((int)(sizeof(kWorldKeptClasses) / sizeof(kWorldKeptClasses[0])) == 324 /* (from 0633 324: room 61's 321 an exit, + 323; from 0631 323: the minefield, + 320 to + 322, + 281 to + 319 held; from 0590 281: + 238 to + 279 held, + 280 the lockup's crystal; from 0556 238) */ && rope->game == kWorldKeptClasses[32].game && rope->object == kWorldKeptClasses[32].object && rope->cls == kWorldKeptClasses[32].cls /* (from 0638 by its fields, not its address) */); // (from 0542 222: the desert dig's hatch, + 220 and + 221, after + 216 to + 219, rows of no game; from 0540 216: the patrol halted, + 215; from 0539 215: the hand, + 214, after + 209 to + 213, rows of no game; from 0537 209: the string tied, + 208; from 0414 41; from 0418 42, The Dig's Brink trapped; from 0426 43, the ticket taker met; from 0436 48, Monkey Island 2's five coffins; from 0446 51, The Curse's three; from 0449 53, Sam & Max's two; from 0452 54, The Dig's Maggie taken; from 0455 55, the radioman beaten; from 0468 56: Monkey Island 2's leaflet given, + 55; from 0473 57: Monkey Island's meat drugged, + 56; from 0474 58: Monkey Island's foyer's door, + 57; from 0478 60: Full Throttle's bike and ramp at the gorge, + 58 and + 59; from 0489 62: Full Throttle's place kept for 0487 (+ 60) and its cave ramp, + 61; from 0491 64: kept + 60 and + 61, Monkey Island's Otis given the mints and his cake opened, + 62 and + 63; from 0493 70: Loom's room 46's holes, + 64 to + 69, after four stand-ins; from 0497 74: The Curse's dapper pirate, + 73, after + 60 to + 72 (rows of no game, other patches' slots); from 0498 72: + 61 to + 69 kept for others, The Dig's Maggie dead and the sixth light, + 70 and + 71; from 0499 73: + 60 to + 71 held, Fate of Atlantis's generator + 72)
		assert(worldDoorVerb(comi, 9, 289) == kWorldVerbHand && worldDoorVerb(comi, 9, 278) == kWorldVerbWalk && worldTalkShown(comi, 9, 289));
		int late = 0;
		for (const WorldLateCarried &l : kWorldLateCarried) late += l.game == comi && (l.thing == 335 || l.thing == 336);
		assert(late == 2);
	}
	std::puts("PASS: from 0370 The Curse of Monkey Island outside the hull and Part I's end in the catalog (room 11 by the gunport, its debris by 159, the gaff on it; the rope cut with the cutlass, kept; the cannon's hand by the rope and 159)");
	// (From 0415) The Curse of Monkey Island's Part I's last steps: the
	// cannon's hand with the rope cut (room 9, 289) played carrying the
	// cutlass (335) and the gaff (281), which global script 131 takes
	// (kWorldRowCarries, no one beside); LeChuck's hold (room 12): the ring
	// (344) used on the porthole (342) played on to Part II (kWorldGoesOn),
	// no row of a value kept there, the porthole no
	// door (its link gone, 144 of them; from 0430 142), room 12 still a place of the map
	// and room 14 still joined (by the map's 373); its export version 36.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int comi = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "comi")) comi = g;
		assert(comi >= 0 && worldExportVersion("comi") >= kWorldExportVersion + 11); // (from 0430 a later one too)
		const WorldRowCarried *sinks = worldRowCarried(comi, 9, 289, kWorldVerbHand);
		assert(sinks && sinks->things[0] == 335 && sinks->things[1] == 281 && !sinks->actor && !worldRowCarried(comi, 9, 289, kWorldVerbUse) && !worldRowCarried(comi, 9, 282, kWorldVerbUse));
		for (int k = 2; k < kWorldRowCarriedMost; ++k) assert(!sinks->things[k]);
		int cannon = 0, ring = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != comi) continue;
			cannon += v.room == 9 && v.object == 289 && v.kind == kWorldVerbHand && !v.with && v.reads == kWorldClassValue + 32;
			ring += v.room == 12;
		}
		assert(cannon == 1 && !ring && worldGoesOn(comi, 12, 342, 344) && !worldGoesOn(comi, 12, 342, 0) && !worldGoesOnAny(comi, 12, 343) && !worldGoesOnAny(comi, 9, 289));
		const WorldMap *map = worldMap(comi);
		int hold = 0;
		for (int i = 0; map && i < map->roomCount; ++i) hold += map->rooms[i].room == 12 || map->rooms[i].room == 14;
		for (int i = 0; map && i < map->linkCount; ++i) assert(map->links[i].room != 12);
		assert(map && map->linkCount == 140 && hold == 2 && !worldLinkFrom(comi, 12, 342) && worldLinkFrom(comi, 13, 373) && worldLinkFrom(comi, 13, 373)->target == 14);
	}
	std::puts("PASS: from 0415 The Curse of Monkey Island's Part I's end in the catalog (the cutlass and the gaff taken as the ship sinks; the ring on the porthole played on into Part II, the porthole no door)");
	// (From 0430) Plunder Island's talks in the catalog, in its story's
	// order: the barbershop's (room 21) Captain Rottingham's (552), the
	// barber's (551, by bits 31 and 311), the dapper pirate's (556, by 200)
	// and the salty pirate's (553, by 206); Captain Blondebeard's (room 16,
	// 446, by 262); each a thing's talk (no costume), its bits kept (one
	// value each); no talk of the sunbather (room 28, 684), the theater's
	// actor (room 19, 493), Murray's (room 29, 703) nor the cabana boy's
	// (room 26, 670); the barber and the dapper pirate no doors to room 22
	// (its links gone, 142 of them; from 0445 141, the tongue's too); its export version 37 (from 0431 a later
	// one, its other talks after them: see there).
	{
		using namespace WorldCatalog;
		int comi = -1;
		for (int g = 0; g < (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0])); ++g) if (sameId(kWorldGames[g].gameid, "comi")) comi = g;
		assert(comi >= 0 && worldExportVersion("comi") >= kWorldExportVersion + 12);
		struct Want { short room; int object, reads, also; };
		static const Want kWant[] = {{21, 552, 0, 0}, {21, 551, 0x8000 + 31, 0x8000 + 311}, {21, 556, 0x8000 + 200, 0}, {21, 553, 0x8000 + 206, 0}, {16, 446, 0x8000 + 262, 0}};
		int at = -1, found = 0;
		for (int n = 0; n < (int)(sizeof(kWorldTalks) / sizeof(kWorldTalks[0])); ++n) {
			const WorldTalk &t = kWorldTalks[n];
			if (t.game != comi) continue;
			for (int w = 0; w < (int)(sizeof(kWant) / sizeof(kWant[0])); ++w) {
				if (t.room != kWant[w].room || t.object != kWant[w].object) continue;
				assert(w > at && t.kind == kWorldVerbTalk && !t.costume && t.reads == kWant[w].reads && t.also[0] == kWant[w].also && !t.gives);
				assert(!t.also[1] || (t.object == 551 && t.also[1] == kWorldClassValue + 49 && (!t.also[2] || t.also[2] == kWorldClassValue + 50))); // (from 0446 the barber's by the rubber tree blown up too; from 0458 more: see there)
				at = w; ++found;
			}
		}
		assert(found == 5);
		for (int var : {0x8000 + 31, 0x8000 + 311, 0x8000 + 200, 0x8000 + 206, 0x8000 + 262}) {
			int rows = 0;
			for (const WorldKeptValue &k : kWorldKeptValues) if (k.game == comi && k.var == var) { ++rows; assert(k.values[0] == 1 && !k.values[1]); }
			assert(rows == 1);
		}
		assert(worldTalkResumes(comi) && worldTalkChoices(comi) && worldTalkChoices(comi)->first == 500);
		// (The barber and the dapper pirate talked to, no doors to room 22,
		// which the town's 415 still joins.)
		assert(!worldLinkFrom(comi, 21, 551) && !worldLinkFrom(comi, 21, 556) && worldLinkFrom(comi, 15, 415) && worldLinkFrom(comi, 15, 415)->target == 22 && worldLinkFrom(comi, 21, 544));
	}
	std::puts("PASS: from 0430 Plunder Island's talks in the catalog (the barbershop's four and Captain Blondebeard's, in its story's order, by their bits kept)");
	// (From 0431) The rest of Plunder Island's talks in the catalog, after
	// Blondebeard's, by their places: the theater's actor's (room 19, 493),
	// the cabana boy's (room 26, 670, by bit 285) and the sunbather's (room
	// 28, 684); each a thing's talk, its bit kept (one value); not yet
	// Murray's (room 29, 703), nor his bit 374 kept (from 0445 both: see there); the theater's actor's moves (global scripts 170
	// and 171) the scripts its menus wait on, The Curse's alone; its export
	// version 38.
	{
		using namespace WorldCatalog;
		int comi = -1;
		for (int g = 0; g < (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0])); ++g) if (sameId(kWorldGames[g].gameid, "comi")) comi = g;
		assert(comi >= 0 && worldExportVersion("comi") >= kWorldExportVersion + 13); // (from 0445 a later one too)
		struct Want { short room; int object, reads; };
		static const Want kWant[] = {{16, 446, 0x8000 + 262}, {19, 493, 0}, {26, 670, 0x8000 + 285}, {28, 684, 0}};
		int at = -1, found = 0;
		for (int n = 0; n < (int)(sizeof(kWorldTalks) / sizeof(kWorldTalks[0])); ++n) {
			const WorldTalk &t = kWorldTalks[n];
			if (t.game != comi) continue;
			for (int w = 0; w < (int)(sizeof(kWant) / sizeof(kWant[0])); ++w) {
				if (t.room != kWant[w].room || t.object != kWant[w].object) continue;
				assert(w == at + 1 && t.kind == kWorldVerbTalk && !t.costume && t.reads == kWant[w].reads && !t.also[0] && !t.gives);
				at = w; ++found;
			}
		}
		assert(found == 4);
		for (int var : {0x8000 + 285}) {
			int rows = 0;
			for (const WorldKeptValue &k : kWorldKeptValues) if (k.game == comi && k.var == var) { ++rows; assert(k.values[0] == 1 && !k.values[1]); }
			assert(rows == 1); // (from 0445 Murray's 374 kept too: see there)
		}
		int settles = 0;
		for (const WorldTalkSettle &w : kWorldTalkSettles) { assert(w.game == comi); settles += w.script == 170 || w.script == 171; }
		assert(settles == 2 && (int)(sizeof(kWorldTalkSettles) / sizeof(kWorldTalkSettles[0])) == 2 && worldTalkSettles(comi) && !worldTalkSettles(comi - 1));
	}
	std::puts("PASS: from 0431 the rest of Plunder Island's talks in the catalog (the theater's actor's, the cabana boy's and the sunbather's, after Blondebeard's; the actor's moves its menus wait on; not yet Murray's)");
	// (From 0445) Murray's talks in the swamp (room 29) and the Voodoo Lady's
	// first (room 30) in the catalog, after the sunbather's: Murray's begun on
	// arriving (kWorldArrivalAnswer) with bit 366 clear, the one played put in
	// walk box 8 (kWorldTalkBegins), then his Talk to (703, by bit 374, begun
	// with 366 set); the Voodoo Lady's by the hand on the alligator's tongue
	// (711, reading nothing); 366 and 374 kept (one value), her 27 not; the
	// tongue no door (141 links); its export version 39.
	{
		using namespace WorldCatalog;
		int comi = -1;
		for (int g = 0; g < (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0])); ++g) if (sameId(kWorldGames[g].gameid, "comi")) comi = g;
		assert(comi >= 0 && worldExportVersion("comi") >= kWorldExportVersion + 14); // (from 0446 a later one too)
		struct Want { short room; int object, kind, reads; };
		static const Want kWant[] = {{28, 684, kWorldVerbTalk, 0}, {29, kWorldArrivalAnswer, kWorldVerbWalk, 0}, {29, 703, kWorldVerbTalk, 0x8000 + 374}, {30, 711, kWorldVerbHand, 0}};
		int at = -1, found = 0;
		for (int n = 0; n < (int)(sizeof(kWorldTalks) / sizeof(kWorldTalks[0])); ++n) {
			const WorldTalk &t = kWorldTalks[n];
			if (t.game != comi) continue;
			for (int w = 0; w < (int)(sizeof(kWant) / sizeof(kWant[0])); ++w) {
				if (t.room != kWant[w].room || t.object != kWant[w].object) continue;
				assert(w == at + 1 && t.kind == kWant[w].kind && !t.costume && t.reads == kWant[w].reads && !t.also[0] && !t.gives);
				at = w; ++found;
			}
		}
		assert(found == 4);
		for (int var : {0x8000 + 366, 0x8000 + 374, 0x8000 + 27}) {
			int rows = 0;
			for (const WorldKeptValue &k : kWorldKeptValues) if (k.game == comi && k.var == var) { ++rows; assert(k.values[0] == 1 && !k.values[1]); }
			assert(rows == (var == 0x8000 + 27 ? 0 : 1));
		}
		int arrival = 0, talk = 0, other = 0;
		for (const WorldTalkBegin &b : kWorldTalkBegins) {
			if (b.game != comi || (b.room != 29 && b.room != 30)) continue;
			if (b.room == 29 && b.object == kWorldArrivalAnswer && b.var == 0x8000 + 366 && b.value == 0 && b.x >= 138 && b.x <= 202 && b.y >= 348 && b.y <= 354) ++arrival;
			else if (b.room == 29 && b.object == 703 && b.var == 0x8000 + 366 && b.value == 1 && !b.x && !b.y) ++talk;
			else ++other;
		}
		assert(arrival == 1 && talk == 1 && !other);
		assert(!worldLinkFrom(comi, 30, 711) && worldLinkFrom(comi, 30, 706) && worldLinkFrom(comi, 30, 706)->target == 29 && worldLinkFrom(comi, 13, 368) && worldLinkFrom(comi, 13, 368)->target == 29);
		const WorldMap *map = worldMap(comi);
		assert(map && map->linkCount == 140); // (from 0483 140: room 22's banjo player no door)
	}
	std::puts("PASS: from 0445 Murray's talks in the swamp and the Voodoo Lady's first in the catalog (his on arriving in walk box 8 by bit 366, then his Talk to by 374; hers by the alligator's tongue, no door)");
	// (From 0446) The Curse's caber toss in the catalog: room 23's keg
	// rolled (628's class 32), its rubber tree blown up (626's class 32) and
	// the barber won over (551's class 6 cleared, its negative) kept, one
	// value each, the rows 40 to 42; the breadknife (454) on the sawhorse
	// (629) by the keg rolled, the ember (385) on the trail of rum (631) by
	// the tree blown up; the barber's talk by
	// bits 31 and 311 and then the tree; its export version 40 (a talks file's
	// menus of one 8192: tools/test_talks.cpp).
	{
		using namespace WorldCatalog;
		int comi = -1;
		for (int g = 0; g < (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0])); ++g) if (sameId(kWorldGames[g].gameid, "comi")) comi = g;
		assert(comi >= 0 && worldExportVersion("comi") >= kWorldExportVersion + 15); // (from 0458 a later one too)
		const int keg = kWorldClassValue + 48, tree = kWorldClassValue + 49, won = kWorldClassValue + 50;
		const WorldKeptClass *kc[3] = {worldKeptClass(comi, keg), worldKeptClass(comi, tree), worldKeptClass(comi, won)};
		assert(kc[0] && kc[0]->object == 628 && kc[0]->cls == 32 && kc[1] && kc[1]->object == 626 && kc[1]->cls == 32 && kc[2] && kc[2]->object == 551 && kc[2]->cls == -6);
		assert(!worldKeptClass(comi, kWorldClassValue + 51) && !worldKeptClass(comi - 1, tree));
		// (The barber's class 6 is his game's start's: kept 1 once cleared.)
		assert(worldKeptClassHas(*kc[2], 0) && !worldKeptClassHas(*kc[2], 1) && worldKeptClassValue(*kc[2], false) == 1 && worldKeptClassValue(*kc[1], true) == 1);
		for (int var : {keg, tree, won}) {
			int rows = 0;
			for (const WorldKeptValue &k : kWorldKeptValues) if (k.game == comi && k.var == var) { ++rows; assert(k.values[0] == 1 && !k.values[1]); }
			assert(rows == 1);
		}
		int knife = 0, ember = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != comi || v.room != 23) continue;
			assert(v.kind == kWorldVerbUse && !v.need && !v.kids && !v.marks && !v.later && !worldValueAlso(v));
			if (v.object == 629 && v.with == 454 && v.reads == keg) ++knife;
			else if (v.object == 631 && v.with == 385 && v.reads == tree) ++ember;
			else assert(false);
		}
		assert(knife == 1 && ember == 1);
		int barber = 0;
		for (const WorldTalk &t : kWorldTalks)
			if (t.game == comi && t.room == 21 && t.object == 551) { ++barber; assert(t.reads == 0x8000 + 31 && t.also[0] == 0x8000 + 311 && t.also[1] == tree && (!t.also[2] || t.also[2] == won)); } // (from 0458 more: see there)
		assert(barber == 1);
	}
	std::puts("PASS: from 0446 The Curse's caber toss in the catalog (the keg rolled, the rubber tree blown up and the barber won over kept; the knife on the sawhorse, the ember on the trail from its picture 1; the barber's talk by the tree)");
	// (From 0458) The Curse's barber's talk by him won over and by the toss
	// tried in the catalog: bit 521 kept (one value), his talk by bits 31
	// and 311, the tree blown up, him won over and 521, in that order; its
	// phase once won over (551's class 6 cleared, the row 42) forgetting
	// the tree and 521 (no other Curse phase but the small pirate's); its
	// export version 41 (a talks file's menus of one 16384:
	// tools/test_talks.cpp).
	{
		using namespace WorldCatalog;
		int comi = -1;
		for (int g = 0; g < (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0])); ++g) if (sameId(kWorldGames[g].gameid, "comi")) comi = g;
		assert(comi >= 0 && worldExportVersion("comi") >= kWorldExportVersion + 16); // (from 0476 a later one too)
		const int tree = kWorldClassValue + 49, won = kWorldClassValue + 50, tried = 0x8000 + 521;
		int rows = 0;
		for (const WorldKeptValue &k : kWorldKeptValues) if (k.game == comi && k.var == tried) { ++rows; assert(k.values[0] == 1 && !k.values[1]); }
		assert(rows == 1 && worldKeptValue(comi, tried) && !worldKeptValue(comi - 1, tried));
		int barber = 0;
		for (const WorldTalk &t : kWorldTalks)
			if (t.game == comi && t.room == 21 && t.object == 551) {
				++barber;
				assert(t.reads == 0x8000 + 31 && t.also[0] == 0x8000 + 311 && t.also[1] == tree && t.also[2] == won && t.also[3] == tried && !t.also[4]);
			}
		assert(barber == 1);
		int phases = 0, barberPhase = 0;
		for (const WorldTalkPhase &p : kWorldTalkPhases) {
			if (p.game != comi) continue;
			++phases;
			if (p.room != 21 || p.object != 551) continue;
			++barberPhase;
			assert(p.when[0] == won && !p.when[1] && worldKeptClass(comi, p.when[0]) && worldKeptClass(comi, p.when[0])->object == 551);
			assert(p.forgets[0] == tree && p.forgets[1] == tried && !p.forgets[2]);
		}
		assert(phases == 2 && barberPhase == 1);
	}
	std::puts("PASS: from 0458 The Curse's barber's talk by him won over and the toss tried in the catalog (521 kept; his phase once won over forgetting the tree and 521)");
	// (From 0476) The Curse's arrays kept and its sword fights in the
	// catalog: kWorldKeptArrays' rows (443 and 444, 1 to 36, 0 to 1; the loot
	// 402, 1 to 6, ship i's at i, -1 to 99; the cannons 390 [1], at 3), their
	// values in their own range (0x4800 on: no other value's, none of
	// another game's, none past a row's elements), each element's start;
	// kWorldSwords' row (the rival ship 7, bits 65, 680 and 130, wins 452 to
	// 10, the loot's 99) and its values kept; its export version 41.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int comi = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "comi")) comi = g;
		assert(comi >= 0 && worldExportVersion("comi") >= kWorldExportVersion + 17); // (from 0483 a later one too)
		assert(kWorldKeptArrayCount == 4 && kWorldKeptArrayCount <= kWorldArrayRows && kWorldArrayValue + kWorldArrayRows * kWorldArrayMost == 0x5000 && kWorldArrayValue + kWorldArrayRows * kWorldArrayMost <= kWorldClassValue);
		struct Want { int array, from, to, start, step, lo, hi; };
		static const Want kWant[] = {{443, 1, 36, 0, 0, 0, 1}, {444, 1, 36, 0, 0, 0, 1}, {402, 1, 6, 1, 1, -1, 99}, {390, 1, 1, 3, 0, 1, 9}};
		for (int k = 0; k < kWorldKeptArrayCount; ++k) {
			const WorldKeptArray &a = kWorldKeptArrays[k];
			const Want &w = kWant[k];
			assert(a.game == comi && a.array == w.array && a.from == w.from && a.to == w.to && a.start == w.start && a.step == w.step && a.lo == w.lo && a.hi == w.hi);
			assert(a.from >= 0 && a.to < kWorldArrayMost && a.from <= a.to && worldKeptArrayIn(a, worldKeptArrayStart(a, a.from)) && worldKeptArrayIn(a, worldKeptArrayStart(a, a.to)));
			for (int e = 0; e < kWorldArrayMost; ++e) {
				const int var = worldKeptArrayValue(comi, a.array, e);
				int at = -1;
				if (e < a.from || e > a.to) { assert(var == -1 && !worldKeptArrayOf(comi, kWorldArrayValue + k * kWorldArrayMost + e, at)); continue; }
				assert(var == kWorldArrayValue + k * kWorldArrayMost + e && worldKeptArrayOf(comi, var, at) == &a && at == e);
				assert(!worldKeptArrayOf(comi - 1, var, at) && !worldKeptValue(comi, var) && !worldKeptClass(comi, var) && !worldSwordValue(comi, var));
			}
		}
		assert(worldKeptArrayStart(kWorldKeptArrays[2], 4) == 4 && worldKeptArrayStart(kWorldKeptArrays[3], 1) == 3 && !worldKeptArrayIn(kWorldKeptArrays[2], 100) && !worldKeptArrayIn(kWorldKeptArrays[0], 2));
		int at;
		assert(worldKeptArrayValue(comi, 445, 1) == -1 && worldKeptArrayValue(comi - 1, 443, 1) == -1 && !worldKeptArrayOf(comi, kWorldArrayValue - 1, at) && !worldKeptArrayOf(comi, kWorldArrayValue + kWorldKeptArrayCount * kWorldArrayMost, at));
		// (No other value of any game in the arrays' range.)
		for (const WorldKeptValue &k : kWorldKeptValues) assert(k.var < kWorldArrayValue || k.var >= kWorldArrayValue + kWorldArrayRows * kWorldArrayMost);
		const WorldSwords *w = worldSwords(comi);
		assert(w && w->firstRoom == 44 && w->rivalShip == 7 && w->easyBit == 65 && w->bonusBit == 680 && w->beatenBit == 130 && w->wins == 452 && w->winsMost == 10);
		assert(w->insults == 443 && w->comebacks == 444 && w->loot == 402 && w->lootFrom == 1 && w->lootTo == 6 && w->beaten == 99);
		assert(worldKeptArrayValue(comi, w->insults, 32) >= 0 && worldKeptArrayValue(comi, w->comebacks, 36) >= 0 && worldKeptArrayValue(comi, w->loot, w->lootTo) >= 0 && worldKeptArrayIn(kWorldKeptArrays[2], w->beaten));
		assert(worldSwordValue(comi, 452) && worldSwordValue(comi, 0x8000 + 130) && worldSwordValue(comi, 0x8000 + 680) && !worldSwordValue(comi, 0x8000 + 65) && !worldSwordValue(comi - 1, 452));
		for (int g = 0; g < games; ++g) assert((worldSwords(g) != nullptr) == (g == comi));
	}
	std::puts("PASS: from 0476 The Curse's arrays kept (443, 444, 402, 390 [1]: their values' range, each element's start) and its sword fights in the catalog");
	// (From 0483) The Curse's banjo duel in the catalog: bit 59 kept, one
	// value; room 22 arrived at with 59; no row of room 22 read by it yet
	// (the duel won is not played); the duelling field (room 24) a screen shown from 588 by its hand with
	// 59, not while 649 is carried, its things answered by the hand; the
	// banjo's runs (kWorldTouchRuns): local script 2004 by 59, its three
	// turns and its run as read, frames of 5 ticks, sums of turns as the
	// script makes them; 590 no door (140 links); its export version 42.
	{
		using namespace WorldCatalog;
		int comi = -1;
		for (int g = 0; g < (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0])); ++g) if (sameId(kWorldGames[g].gameid, "comi")) comi = g;
		assert(comi >= 0 && worldExportVersion("comi") >= kWorldExportVersion + 18); // (from 0497 a later one too)
		const int duel = 0x8000 + 59;
		int rows = 0;
		for (const WorldKeptValue &k : kWorldKeptValues) if (k.game == comi && k.var == duel) { ++rows; assert(k.values[0] == 1 && !k.values[1]); }
		assert(rows == 1 && worldKeptValue(comi, duel) && !worldKeptStart(comi, duel) && !worldKeptClass(comi, kWorldClassValue + 60));
		int arrivals = 0;
		for (const WorldValueArrival &w : kWorldValueArrivals)
			if (w.game == comi && w.room == 22) { ++arrivals; assert(w.var == duel && w.first == 1 && w.last == 1 && !w.need && !w.also && !w.at); }
		assert(arrivals == 1);
		for (const WorldValueReader &v : kWorldValueReaders) assert(v.game != comi || v.room != 22 || (v.object == 590 && v.with == 649 && v.reads == duel)); // (from 0497 the duel won: see below)
		const WorldInside *field = worldInside(comi, 22, 588);
		const WorldInsideVerb *by = worldInsideVerb(comi, 22, 588, kWorldVerbHand);
		assert(field && field->screen == 24 && worldInsideScreen(comi, 24) == field && by && by->var == duel && by->tap == kWorldVerbHand && by->unless == 649);
		assert(worldInsideTap(comi, 24) == kWorldVerbHand && !worldInsideVerb(comi, 22, 588, kWorldVerbLook) && !worldLinkFrom(comi, 22, 588));
		for (const WorldInsideVerb &v : kWorldInsideVerbs) assert(v.game == comi || !v.unless); // (Day of the Tentacle's none)
		const WorldTouchRun *r = worldTouchRun(comi, 22);
		assert(r && r->thing == 590 && r->script == 2004 && r->var == duel && r->frameTicks == 5 && r->run == 2 && !worldTouchRun(comi, 21) && !worldTouchRun(comi - 1, 22));
		static const short turns[3][4] = {{12, 2, 4, 0}, {4, 2, 4, 12}, {3, 2, 6, 12}};
		for (int k = 0; k < 3; ++k) assert(r->turns[k].each == turns[k][0] && r->turns[k].least == turns[k][1] && r->turns[k].most == turns[k][2] && r->turns[k].extra == turns[k][3]);
		// (Runs of 18 to 30 frames, one after another joined: 33 none; the
		// whiles between of 20 frames or more.)
		for (int f : {18, 21, 30, 36, 39, 48}) assert(worldTouchTurns(*r, 1 << 2, f));
		for (int f : {0, 3, 17, 19, 33, 35}) assert(!worldTouchTurns(*r, 1 << 2, f));
		for (int f : {20, 24, 28, 36, 40, 44}) assert(worldTouchTurns(*r, 3, f));
		for (int f : {0, 6, 18, 19, 21, 23}) assert(!worldTouchTurns(*r, 3, f));
		const WorldMap *map = worldMap(comi);
		assert(map && map->linkCount == 140 && !worldLinkFrom(comi, 22, 590) && worldLinkFrom(comi, 22, 583));
		for (int i = 0; i < map->roomCount; ++i) assert(map->rooms[i].room != 24 && map->rooms[i].room != 25);
	}
	std::puts("PASS: from 0483 The Curse's banjo duel in the catalog (59 kept; room 22 by 59; the duelling field a screen of 588's hand; the banjo's runs; 590 no door)");
	// (From 0497) The Curse's banjo duel won in the catalog: one row of room
	// 22, the pistol (649) used on the banjo player (590), read by bit 59,
	// nothing more (no need, not bare, not later); the dapper pirate's class
	// 6 kept as its negative (556, -6: its game starts him with it, global
	// script 196 takes it), kWorldClassValue + 73, after + 60 to + 72 (rows of
	// no game), kept at one value, 0 at its start, 1 once taken; + 73 the last
	// row; neither + 73 nor bit 59 another game's; its export version 44.
	{
		using namespace WorldCatalog;
		int comi = -1;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "comi")) comi = g;
		assert(comi >= 0 && worldExportVersion("comi") >= kWorldExportVersion + 19); // (from 0503 a later one too)
		const int duel = 0x8000 + 59, won = kWorldClassValue + 73;
		int rows = 0;
		for (const WorldValueReader &v : kWorldValueReaders)
			if (v.game == comi && v.room == 22) {
				++rows;
				assert(v.object == 590 && v.kind == kWorldVerbUse && v.with == 649 && !v.need && !v.bare && !v.powered && v.reads == duel && !v.later && !v.kids && !v.marks && !worldValueAlso(v));
			}
		assert(rows == 1);
		const int classes = (int)(sizeof(kWorldKeptClasses) / sizeof(kWorldKeptClasses[0]));
		const WorldKeptClass *pirate = worldKeptClass(comi, won);
		assert(classes == 324 /* (from 0633 324: room 61's 321 an exit, + 323; from 0631 323: the minefield, + 320 to + 322, + 281 to + 319 held; from 0590 281: + 238 to + 279 held, + 280 the lockup's crystal; from 0556 238: + 222 to + 236 held, + 237 its 863; from 0542 222: the desert dig's hatch, + 220 and + 221, after + 216 to + 219, rows of no game; from 0540 216: the patrol halted, + 215; from 0539 215: the hand, + 214) */ && pirate == &kWorldKeptClasses[73] && pirate->object == 556 && pirate->cls == -6 && worldKeptClassNumber(*pirate) == 6);
		assert(worldKeptClassHas(*pirate, 0) && !worldKeptClassHas(*pirate, 1) && worldKeptClassValue(*pirate, true) == 0 && worldKeptClassValue(*pirate, false) == 1);
		for (int k = 60; k < 73; ++k) assert(kWorldKeptClasses[k].game != comi && !worldKeptClass(comi, kWorldClassValue + k)); // (as stacked: other games' rows, or a row of no game till filled)
		for (int g = 0; g < games; ++g) assert(g == comi || !worldKeptClass(g, won));
		int kept = 0;
		for (const WorldKeptValue &k : kWorldKeptValues) if (k.game == comi && k.var == won) { ++kept; assert(k.values[0] == 1 && !k.values[1]); }
		assert(kept == 1 && worldKeptValue(comi, won) && !worldKeptStart(comi, won) && worldKeptValueAs(comi, won, 1) == 1 && worldKeptValueAs(comi, won, 0) == 0);
		assert(!worldKeptValue(comi - 1, won) && worldKeptValue(comi, duel) && !worldLinkFrom(comi, 22, 590) && worldTouchRun(comi, 22) && worldTouchRun(comi, 22)->thing == 590);
	}
	std::puts("PASS: from 0497 The Curse's banjo duel won in the catalog (590 with 649 by bit 59; 556's class 6 kept as its negative, + 73)");
	// (From 0503) The Curse's banjo challenge in the catalog: one row, The
	// Curse's (room 25, global 216, its easy bit 65), won by 191 into the
	// clearing (room 22, at 700, 402) with bit 59 (kept, as 0483 keeps it:
	// the row reads no value of its own), back to the barbershop (room 21,
	// the dapper pirate 556); no other game's; 65 not kept (its start read);
	// its export version 45.
	{
		using namespace WorldCatalog;
		int comi = -1;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "comi")) comi = g;
		assert(comi >= 0 && worldExportVersion("comi") >= kWorldExportVersion + 20); // (from 0538 a later one too)
		assert((int)(sizeof(kWorldEchoes) / sizeof(kWorldEchoes[0])) == 1);
		const WorldEcho *e = worldEcho(comi);
		assert(e == &kWorldEchoes[0] && e->room == 25 && e->script == 216 && e->easyBit == 65 && e->wonBit == 0x8000 + 59 && e->won == 191);
		assert(e->wonRoom == 22 && e->wonX == 700 && e->wonY == 402 && e->fromRoom == 21 && e->person == 556);
		for (int g = 0; g < games; ++g) assert(g == comi || !worldEcho(g));
		assert(worldKeptValue(comi, e->wonBit) && worldKeptValueAs(comi, e->wonBit, 1) == 1 && !worldKeptStart(comi, e->wonBit) && !worldKeptValue(comi, 0x8000 + e->easyBit));
		assert(worldValueArrival(comi, 22) && worldTouchRun(comi, e->wonRoom) && worldTouchRun(comi, e->wonRoom)->var == e->wonBit);
		const WorldMap *map = worldMap(comi);
		assert(map);
		for (int i = 0; i < map->roomCount; ++i) assert(map->rooms[i].room != e->room);
	}
	std::puts("PASS: from 0503 The Curse's banjo challenge in the catalog (room 25, global 216, easy bit 65; won by 191 into room 22 with bit 59)");
	// (From 0538) The Curse's banjo challenge's way in in the catalog: one
	// row, The Curse's, in the barbershop (room 21, the dapper pirate 556, as
	// kWorldEchoes' `fromRoom` and `person`), 474 used on him as his verb 64,
	// global 183 then 184; the field (193: room 24, bit 50; 651's hand, verb
	// 7: 212, bit 47 then 195) or declined (646, 647, 663: 192, bit 406);
	// gone with 0497's kept negative (+ 73); bit 47 kept at one value, 0 at
	// its start; 406 and 50 not kept; no other game's; its export version 46.
	{
		using namespace WorldCatalog;
		int comi = -1;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "comi")) comi = g;
		assert(comi >= 0 && worldExportVersion("comi") == kWorldExportVersion + 21);
		assert((int)(sizeof(kWorldEchoWays) / sizeof(kWorldEchoWays[0])) == 1);
		const WorldEchoWay *w = worldEchoWay(comi);
		const WorldEcho *e = worldEcho(comi);
		assert(w == &kWorldEchoWays[0] && e && w->room == e->fromRoom && w->person == e->person && w->item == 474 && w->verb == 64 && w->first == 183 && w->way == 184);
		assert(w->field == 193 && w->met == 212 && w->walk == 195 && w->declined == 192 && w->fieldRoom == 24 && w->fieldThing == 651 && w->fieldVerb == 7);
		assert(w->decline[0] == 646 && w->decline[1] == 647 && w->decline[2] == 663 && w->gone == kWorldClassValue + 73 && worldKeptClass(comi, w->gone) && worldKeptClass(comi, w->gone)->object == w->person);
		assert(w->metBit == 0x8000 + 47 && w->fieldBit == 0x8000 + 50 && w->declinedBit == 0x8000 + 406);
		int rows = 0;
		for (const WorldKeptValue &k : kWorldKeptValues) if (k.game == comi && k.var == w->metBit) { ++rows; assert(k.values[0] == 1 && !k.values[1]); }
		assert(rows == 1 && worldKeptValue(comi, w->metBit) && !worldKeptStart(comi, w->metBit) && !worldKeptValue(comi, w->declinedBit) && !worldKeptValue(comi, w->fieldBit));
		for (int g = 0; g < games; ++g) assert(g == comi || !worldEchoWay(g));
	}
	std::puts("PASS: from 0538 The Curse's banjo challenge's way in in the catalog (474 on the dapper pirate, 183 and 184; the field by bit 47 kept)");
	// (From 0346) Day of the Tentacle's stamp, Dr. Fred's talk and the
	// diamond delivered in the catalog: the ink's and the television's rows,
	// the cut-scenes coming back (the stamps' to room 43 with what they
	// leave there, the delivery's to room 29, begun without an override),
	// his talk by the contract carried and his word, begun with him in his
	// lab, its game's saves loaded back at once, the lab's own verb script.
	{
		using namespace WorldCatalog;
		int dott = -1;
		for (int g = 0; g < (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0])); ++g) if (sameId(kWorldGames[g].gameid, "tentacle")) dott = g;
		assert(dott >= 0 && worldExportVersion("tentacle") >= 46);
		int ink = 0, tv = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != dott) continue;
			ink += v.room == 42 && v.object == 428 && v.kind == kWorldVerbUse && v.with == 251 && v.reads == 0x8000 + 66 && !v.need;
			tv += v.room == 30 && v.object == 249 && (v.kind == kWorldVerbUse || v.kind == kWorldVerbLook) && !v.with && v.reads == 0x8000 + 41;
		}
		assert(ink == 1 && tv == 2);
		const WorldComesBack *stamps = worldComesBack(dott, 66), *delivery = worldComesBack(dott, 8);
		assert(stamps && stamps->var == 0x8000 + 66 && stamps->to == 43 && stamps->keeps && delivery && delivery->var == 0x8000 + 40 && delivery->to == 29 && !delivery->keeps);
		for (const WorldComesBack &b : kWorldComesBacks) assert(!b.keeps || b.to);
		for (int var : {0x8000 + 66, 0x8000 + 198, 0x8000 + 41, 0x8000 + 39, 0x8000 + 40}) assert(worldKeptValue(dott, var));
		int fred = 0;
		for (const WorldTalk &t : kWorldTalks)
			fred += t.game == dott && t.room == 29 && t.object == 222 && t.kind == kWorldVerbTalk && t.reads == 0x8000 + 198 && worldCarriedValue(dott, t.also[0]) &&
				worldCarriedValue(dott, t.also[0])->things[0] == 347 && t.also[1] == 0x8000 + 37;
		assert(fred == 1);
		int begins = 0;
		for (const WorldTalkBegin &b : kWorldTalkBegins) begins += b.game == dott && b.room == 29 && b.object == 222 && ((b.var == 223 && b.value == (29 ^ worldKeptStart(dott, 223))) || (b.var == 256 && b.value == 0)); // (from 0422 223 kept, kWorldKeptStarts)
		assert(begins == 2 && worldTalkBegin(dott, 29, 222));
		assert(worldTalkReloads(dott) && worldPlaceVerbs(dott, 29) == 207 && worldPlaceVerbs(dott, 30) < 0);
	}
	std::puts("PASS: from 0346 Day of the Tentacle's stamp, Dr. Fred's talk and the diamond delivered in the catalog");
	// (From 0347) Things carried an answer takes (kWorldCarriedTakes): a row
	// of kWorldCarriedValues of a later game, its value read by a row of
	// kWorldValueReaders, the value it leaves kept. Monkey Island 2's four
	// pieces of the map to Big Whoop given to Wally (room 8, 65), the
	// skeleton's (424) so, bit 341; Wally gone by 259; the voodoo lady's talk
	// by 341 and 259; the juju bag carried late, not the dog's piece nor the
	// antique dealer's.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		for (const WorldCarriedTake &t : kWorldCarriedTakes) {
			int readers = 0;
			for (const WorldValueReader &v : kWorldValueReaders) readers += v.game == t.game && v.reads == t.carried;
			assert(t.game >= 0 && t.game < games && !worldHome(t.game) && worldCarriedValue(t.game, t.carried) && readers > 0 && worldKeptValue(t.game, t.var) && worldKeptValueAs(t.game, t.var, t.value) == t.value);
		}
		const WorldCarriedValue *pieces = worldCarriedValue(1, kWorldCarriedValue + 4);
		assert(pieces && pieces->things[0] == 700 && pieces->things[1] == 519 && pieces->things[2] == 424 && pieces->things[3] == 200 && pieces->rooms[3] == 19 && worldCarriedRoom(1, 200) == 19);
		int given = 0, gone = 0, late = 0;
		for (const WorldValueReader &v : kWorldValueReaders) given += v.game == 1 && v.room == 8 && v.object == 65 && v.kind == kWorldVerbGive && v.reads == kWorldCarriedValue + 4 && (v.with == 424 || v.with == 519 || v.with == 700);
		for (const WorldCastGone &c : kWorldCastGones) gone += c.game == 1 && c.costume == 22 && c.var == 0x8000 + 259;
		for (const WorldLateCarried &l : kWorldLateCarried) late += l.game == 1 && (l.thing == 231 || l.thing == 519) ? (l.thing == 231 ? 1 : 100) : 0; // (from 0359 700 carried late too: see below)
		const WorldTalk *voodoo = worldArrivalTalkRow(1, 21);
		assert(given == 3 /* (from 0359: 519, 700 too) */ && gone == 1 && late == 1 && voodoo && voodoo->also[4] == 0x8000 + 341 && voodoo->also[5] == 0x8000 + 259 && worldExportVersion("monkey2") >= 44);
	}
	std::puts("PASS: from 0347 things carried an answer takes, Monkey Island 2's Part II's end in the catalog");
	// (From 0351) Day of the Tentacle's Dr. Fred asleep in his lab in the
	// catalog: the lab's arrival by bit 36 (his talk's begins written too),
	// 290 and the coffee on him by it, the coffee by his mouth open too.
	{
		using namespace WorldCatalog;
		int dott = -1;
		for (int g = 0; g < (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0])); ++g) if (sameId(kWorldGames[g].gameid, "tentacle")) dott = g;
		assert(dott >= 0 && worldExportVersion("tentacle") >= 47);
		const WorldValueArrival *lab = worldValueArrival(dott, 29);
		// (From 0423 by 223 at 29, kept 1018, with bit 36: see 0423's below.)
		assert(lab && lab->var == 223 && lab->first == 1018 && lab->last == 1018 && lab->also == 0x8000 + 36 && lab->alsoValue == 1 && !lab->need && !lab->wade && worldTalkBegin(dott, 29, 222));
		int rows = 0;
		for (const WorldValueReader &v : kWorldValueReaders)
			rows += v.game == dott && v.room == 29 && v.reads == 0x8000 + 36 && v.kind == kWorldVerbUse && ((v.object == 233 && (v.with == 290 || v.with == 197)) || (v.object == 239 && v.with == 197));
		assert(rows == 3);
		int open = 0;
		for (const WorldValueAlso &a : kWorldValueAlsos) open += a.game == dott && a.room == 29 && a.object == 233 && a.with == 197 && a.reads == 0x8000 + 36 && a.also == 0x8000 + 45;
		assert(open == 1 && worldKeptValue(dott, 0x8000 + 36) && worldKeptValue(dott, 0x8000 + 45) && worldKeptValue(dott, 0x8000 + 198));
	}
	std::puts("PASS: from 0351 Day of the Tentacle's Dr. Fred asleep in his lab, woken by the coffee, in the catalog");
	// (From 0385) Day of the Tentacle's hamster and the Chron-o-John's plug in
	// the catalog: 219 kept at 1 to 7 and read by its answers in rooms 31, 46,
	// 48 and 53, the generator's by bit 23 too; two things of a place used
	// together (the vac and the mouse hole, the lab's cord's end and the
	// generator, the cord's other end and its plug), the last by bit 22 and
	// room 53's 545 in its picture (a picture read as a value, its place
	// named); asked for its held one only.
	{
		using namespace WorldCatalog;
		int dott = -1;
		for (int g = 0; g < (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0])); ++g) if (sameId(kWorldGames[g].gameid, "tentacle")) dott = g;
		assert(dott >= 0 && worldExportVersion("tentacle") >= 49);
		const short want[7] = {1, 2, 3, 4, 5, 6, 7};
		int hamster = 0;
		for (const WorldKeptValue &k : kWorldKeptValues) if (k.game == dott && k.var == 219) { ++hamster; for (int i = 0; i < 7; ++i) assert(k.values[i] == want[i]); }
		assert(hamster == 1 && worldKeptValue(dott, 0x8000 + 22) && worldKeptValue(dott, 0x8000 + 23) && worldKeptValue(dott, 0x8000 + 10) && worldKeptValue(dott, kWorldThingPicture + 545));
		int rows = 0, plug = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			rows += v.game == dott && v.reads == 219 && ((v.room == 31 && v.object == 270 && v.kind == kWorldVerbUse && v.with == 429) || (v.room == 46 && v.object == 467 && v.kind == kWorldVerbLook) ||
				(v.room == 46 && v.object == 468 && v.kind == kWorldVerbPickUp) || (v.room == 48 && v.object == 494 && v.with == 429) || (v.room == 53 && v.object == 541 && v.with == 429) ||
				(v.room == 53 && v.object == 539 && v.with == 540) || (v.room == 53 && v.object == 547 && v.kind == kWorldVerbOpen) || (v.room == 53 && v.object == 549 && v.kind == kWorldVerbPickUp));
			plug += v.game == dott && v.room == 57 && v.object == 600 && v.kind == kWorldVerbUse && v.with == 594 && v.reads == kWorldBitsValue + 1; // (from 0408 bit 22 among bits 9 and 40)
		}
		assert(rows == 8 && plug == 1);
		int alsos = 0;
		for (const WorldValueAlso &a : kWorldValueAlsos)
			alsos += a.game == dott && ((a.room == 53 && a.object == 541 && a.with == 429 && a.reads == 219 && a.also == 0x8000 + 23) || (a.room == 57 && a.object == 600 && a.with == 594 && a.reads == kWorldBitsValue + 1 && a.also == kWorldThingPicture + 545));
		assert(alsos == 2);
		const WorldPictureValue *hooked = worldPictureValue(dott, kWorldThingPicture + 545);
		assert(hooked && hooked->room == 53 && hooked->object == 545 && !worldPictureValue(dott, kWorldThingPicture + 544) && !worldPictureValue(dott, 219));
		assert(worldThingPair(dott, 57, 600, 594) && worldThingPair(dott, 53, 539, 540) && worldThingPair(dott, 53, 541, 543) && !worldThingPair(dott, 57, 594, 600));
		assert(worldThingPair(dott, 57, 594, 0) == worldThingPair(dott, 57, 600, 594) && worldThingPair(dott, 53, 540, 0) && worldThingPair(dott, 53, 543, 0));
		assert(!worldThingPair(dott, 57, 600, 0) && !worldThingPair(dott, 53, 539, 0) && !worldThingPair(dott, 53, 541, 0) && !worldThingPair(dott, 53, 594, 0));
		for (const WorldThingPair &t : kWorldThingPairs) assert(t.game == dott); // (no other game's: their exports as before)
		for (const WorldPictureValue &t : kWorldPictureValues) assert(t.game == dott || (t.game == 1 && t.room == 39 && (t.object == 386 || t.object == 389)) || (t.game == 1 && t.room == 27 && t.object == 263) || (sameId(kWorldGames[t.game].gameid, "maniac") && t.room == 15 && t.object == 225) || (sameId(kWorldGames[t.game].gameid, "ft") && ((t.room == 131 && t.object == 573) || (t.room == 144 && t.object == 648))) || (sameId(kWorldGames[t.game].gameid, "dig") && t.room == 73 && (t.object == 497 || t.object == 498 || t.object == 502 || t.object == 501)) || (t.game == 0 && t.room == 30 && t.object == 401) || (sameId(kWorldGames[t.game].gameid, "samnmax") && t.room == 59 && t.object == 569) || (t.game == 4 && t.room == 67 && t.object == 929) /* (from 0542 Fate of Atlantis's desert dig's hatch) */ || (sameId(kWorldGames[t.game].gameid, "dig") && t.room == 74 && (t.object == 909 || t.object == 910)) /* (from 0590 The Dig's lab's machine's crystal holders, emptied by Brink at the lab) */ || (sameId(kWorldGames[t.game].gameid, "dig") && t.room == 23 && (t.object == 183 || t.object == 177)) /* (from 0593 The Dig's nexus doors 183 and 177, read by their locks) */ || (sameId(kWorldGames[t.game].gameid, "zak") && t.room == 133 && t.object == 642) /* (from 0642 Stonehenge's switch) */); // (from 0507 Monkey Island's shop's door, read by its kWorldTalkBegins row) (from 0489 its fender too) (from 0487 The Dig's lab's machine's three parts, read by Maggie's talk; from 0498 her body) (from 0436 Monkey Island 2's shutters and mirror frame too, read by kWorldValueBits only; from 0456 its poster, room 27, an `also` of kWorldValueAlsos; from 0467 the mansion's arcade's wires; from 0478 Full Throttle's 573, read by the pillow's hand; from 0537 Sam & Max's Rex's mouth, read by the loose end used on it)
	}
	std::puts("PASS: from 0385 Day of the Tentacle's hamster and the Chron-o-John's plug, two things of a place, in the catalog");
	// (From 0391) Day of the Tentacle's sweater and the vacuum's invention in
	// the catalog: 220 kept at 1, 2 and 4 and bit 190, read by the sweater's
	// pick up in room 58 (shown there in its picture 2 by 220 at 2, a
	// picture past 1, carried only by that row); the sweater used with the
	// hamster, both carried (kWorldCarriedNeed and a `with`), by 219 and bit
	// 190; the flier used with the suggestion box by 216, global script 22
	// coming back with bit 14 (kept).
	{
		using namespace WorldCatalog;
		int dott = -1;
		for (int g = 0; g < (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0])); ++g) if (sameId(kWorldGames[g].gameid, "tentacle")) dott = g;
		assert(dott >= 0 && worldExportVersion("tentacle") >= 50);
		int dried = 0;
		for (const WorldKeptValue &k : kWorldKeptValues) if (k.game == dott && k.var == 220) { ++dried; assert(k.values[0] == 1 && k.values[1] == 2 && k.values[2] == 4 && !k.values[3]); }
		assert(dried == 1 && worldKeptValue(dott, 0x8000 + 190) && worldKeptValue(dott, 0x8000 + 14));
		int pick = 0, warm = 0, flier = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != dott) continue;
			pick += v.room == 58 && v.object == 613 && v.kind == kWorldVerbPickUp && !v.with && !v.need && v.reads == 220;
			if (v.room == 58 && v.object == 613 && v.kind == kWorldVerbUse && v.with == 429 && v.need == kWorldCarriedNeed && v.reads == 219) { ++warm; assert(worldValueAlso(v) == 0x8000 + 190); }
			flier += v.room == 13 && v.object == 81 && v.kind == kWorldVerbUse && v.with == 301 && !v.need && v.reads == 216 && !worldValueAlso(v);
		}
		assert(pick == 1 && warm == 1 && flier == 1);
		const WorldValueArrival *dryer = nullptr;
		for (const WorldValueArrival &w : kWorldValueArrivals) if (w.game == dott && w.room == 58 && w.var == 220) { assert(!dryer); dryer = &w; } // (from 0457 its row by bit 21 too: see below)
		assert(dryer && dryer->var == 220 && dryer->first == 2 && dryer->last == 2 && !dryer->need);
		assert(worldPastPicture(dott, 58, 613) == 2 && !worldPastPicture(dott, 58, 610));
		int late = 0;
		for (const WorldLateCarried &l : kWorldLateCarried) late += l.game == dott && l.thing == 613;
		assert(late == 1);
		const WorldComesBack *vacuum = worldComesBack(dott, 22);
		assert(vacuum && vacuum->var == 0x8000 + 14 && vacuum->value == 1 && !vacuum->to && !vacuum->via && !vacuum->keeps);
		// (No other game's row of two carried, which its export files from 0 now;
		// from 0437 but Monkey Island 2's near-grog on the grog mug, room 39;
		// from 0473 Monkey Island's meat and yellow petal, each on the other;
		// from 0512 Fate of Atlantis's figurine with a bead, room 73.)
		for (const WorldValueReader &v : kWorldValueReaders) assert(!(v.need == kWorldCarriedNeed && v.with) || (v.game == dott && v.room == 58 && v.object == 613) || (v.game == 1 && v.room == 39 && v.object == 391 && v.with == 282) ||
			(v.game == 0 && ((v.room == 41 && v.object == 331 && v.with == 670) || (v.room == 201 && v.object == 670 && v.with == 331))) || (v.game == 4 && v.room == 73 && v.object == 1013 && v.with == 933));
	}
	std::puts("PASS: from 0391 Day of the Tentacle's sweater by 220 and bit 190, two things carried, and the vacuum's invention, in the catalog");
	// (From 0408) Day of the Tentacle's ending in the catalog: the plug's
	// reader by kWorldValueBits' second row, bits 22, 9 and 40 (bit 0 the
	// generator charged, so its first records' value, 1, is as before), every
	// one of its seven values, each bit kept; global script 30 coming back to
	// room 32 with bit 354 (kept), Bernard played (`plays` 1, the player of
	// room 32 in kWorldPlayedIn), no other row with a `plays`.
	{
		using namespace WorldCatalog;
		int dott = -1;
		for (int g = 0; g < (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0])); ++g) if (sameId(kWorldGames[g].gameid, "tentacle")) dott = g;
		assert(dott >= 0 && worldExportVersion("tentacle") >= 51);
		const WorldValueBits *bits = worldValueBits(dott, kWorldBitsValue + 1);
		assert(bits && !worldValueBits(dott, kWorldBitsValue) && !worldValueBits(dott + 1, kWorldBitsValue + 1) && !worldKeptValue(dott, kWorldBitsValue + 1)); // (from 0409 its third and fourth rows too: see below)
		assert(bits->vars[0] == 0x8000 + 22 && bits->vars[1] == 0x8000 + 9 && bits->vars[2] == 0x8000 + 40 && !bits->vars[3]);
		for (int k = 0; k < 3; ++k) assert(worldKeptValue(dott, bits->vars[k]));
		int seen = 0;
		for (int k = 0; k < kWorldBitsValues; ++k) if (bits->values[k]) { assert(bits->values[k] >= 1 && bits->values[k] <= 7 && !(seen & 1 << bits->values[k])); seen |= 1 << bits->values[k]; }
		assert(seen == 0xFE);
		int plug = 0;
		for (const WorldValueReader &v : kWorldValueReaders) if (v.game == dott && v.reads == kWorldBitsValue + 1) { ++plug; assert(v.room == 57 && v.object == 600 && v.with == 594 && worldValueAlso(v) == kWorldThingPicture + 545); }
		assert(plug == 1);
		const WorldComesBack *ending = worldComesBack(dott, 30);
		assert(ending && ending->var == 0x8000 + 354 && ending->value == 1 && ending->to == 32 && ending->plays == 1 && !ending->via && !ending->keeps);
		assert(worldKeptValue(dott, 0x8000 + 354) && worldPlayedIn(dott, 32) == ending->plays && worldPlayedIn(dott, 57) != ending->plays);
		for (const WorldComesBack &c : kWorldComesBacks) assert(!c.plays || (c.to && c.plays == worldPlayedIn(c.game, c.to)));
		int plays = 0;
		for (const WorldComesBack &c : kWorldComesBacks) plays += c.plays != 0;
		assert(plays == 2); // (from 0424 the opening's end too, global 44: Hoagie in room 11)
	}
	std::puts("PASS: from 0408 Day of the Tentacle's ending begun by the Chron-o-John's plug (bits 22, 9 and 40 at once) and global script 30 to room 32, Bernard played, in the catalog");
	// (From 0409) Day of the Tentacle's ending from the other two orders in
	// the catalog: the battery's reader (room 11's 64 with 114, by 215) also
	// by kWorldValueBits' third row (bits 40 and 10, its values 1 to 3), the
	// diamond's (room 37's 357 picked up, by bit 38) by its fourth (bits 39,
	// 9 and 10, every value: bit 39 its first, so its records at 1 are as
	// before), each bit kept, the rows read by none but those; global script
	// 30's cut-scene leaving 219 at 0 (kWorldComesBackLeaves, the only row: a
	// row of kWorldComesBacks, its value kept); the kids as one (costume 145,
	// of its cast) in room 32 while bit 354 is set.
	{
		using namespace WorldCatalog;
		int dott = -1;
		for (int g = 0; g < (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0])); ++g) if (sameId(kWorldGames[g].gameid, "tentacle")) dott = g;
		assert(dott >= 0 && worldExportVersion("tentacle") >= 52);
		const WorldValueBits *last = worldValueBits(dott, kWorldBitsValue + 2), *ordered = worldValueBits(dott, kWorldBitsValue + 3);
		assert(last && ordered && !worldValueBits(dott, kWorldBitsValue + 11) && worldValueBits(dott, kWorldBitsValue + 10)->vars[0] == 0x8000 + 32 && !worldKeptValue(dott, kWorldBitsValue + 2) && !worldKeptValue(dott, kWorldBitsValue + 3)); // (from 0438 an eleventh row, the VCR's play: see 0438's below)
		assert(last->vars[0] == 0x8000 + 40 && last->vars[1] == 0x8000 + 10 && !last->vars[2]);
		assert(ordered->vars[0] == 0x8000 + 39 && ordered->vars[1] == 0x8000 + 9 && ordered->vars[2] == 0x8000 + 10 && !ordered->vars[3]);
		auto seenOf = [](const WorldValueBits *b) {
			int seen = 0;
			for (int k = 0; k < kWorldBitsValues; ++k) if (b->values[k]) { assert(!(seen & 1 << b->values[k])); seen |= 1 << b->values[k]; }
			return seen;
		};
		assert(seenOf(last) == 0xE && seenOf(ordered) == 0xFE);
		for (int k = 0; k < 3; ++k) assert(worldKeptValue(dott, ordered->vars[k]) && (k == 2 || worldKeptValue(dott, last->vars[k])));
		int battery = 0, diamond = 0, others = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != dott) continue;
			const int also = worldValueAlso(v);
			battery += v.room == 11 && v.object == 64 && v.kind == kWorldVerbUse && v.with == 114 && v.reads == 215 && also == kWorldBitsValue + 2 && !v.need;
			diamond += v.room == 37 && v.object == 357 && v.kind == kWorldVerbPickUp && v.reads == 0x8000 + 38 && also == kWorldBitsValue + 3 && v.need == kWorldAlsoCarried + 352;
			others += (also == kWorldBitsValue + 2 || also == kWorldBitsValue + 3 || v.reads == kWorldBitsValue + 2 || v.reads == kWorldBitsValue + 3);
		}
		assert(battery == 1 && diamond == 1 && others == 2 && worldKeptValueAs(dott, 215, 6) == 6);
		assert(sizeof(kWorldComesBackLeaves) / sizeof(kWorldComesBackLeaves[0]) == 1);
		for (const WorldComesBackLeave &l : kWorldComesBackLeaves) assert(worldComesBack(l.game, l.script) && worldKeptValue(l.game, l.var) && (!l.value || worldKeptValueAs(l.game, l.var, l.value) == l.value));
		assert(kWorldComesBackLeaves[0].game == dott && kWorldComesBackLeaves[0].script == 30 && kWorldComesBackLeaves[0].var == 219 && kWorldComesBackLeaves[0].value == 0);
		int merged = 0;
		for (const WorldCastWhile &w : kWorldCastWhiles) merged += w.game == dott && w.room == 32 && w.costume == 145 && w.var == 0x8000 + 354 && !w.unless;
		assert(merged == 1 && worldComesBack(dott, 30)->to == 32);
	}
	std::puts("PASS: from 0409 Day of the Tentacle's ending from the battery and the diamond last (kWorldValueBits as an `also`), its 219 cleared and the kids as one in room 32, in the catalog");
	// (From 0421) Day of the Tentacle's kumquat tree felled in the catalog: the
	// red paint (room 23's 157) used on the tree (room 11's 52) read by bit 12,
	// kept, as are 188 and 216; George Washington's talk (room 13, 86, Talk) by
	// bit 12, then 188 and 216, none of them its own; global script 19 the
	// only script of kWorldTalkCutAways (none of kWorldComesBacks, whose rows
	// the things export plays), his idle (room 13's local 206) the only row of
	// kWorldTalkIdles, 216's 5 the only value his talk is never begun at; the
	// plug's pair (room 57, 600 with 594) still a row; export version 53.
	{
		using namespace WorldCatalog;
		int dott = -1;
		for (int g = 0; g < (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0])); ++g) if (sameId(kWorldGames[g].gameid, "tentacle")) dott = g;
		assert(dott >= 0 && worldExportVersion("tentacle") >= 53);
		const int painted = 0x8000 + 12, felled = 0x8000 + 188;
		assert(worldKeptValue(dott, painted) && worldKeptValue(dott, felled) && worldKeptValue(dott, 216) && !worldKeptValue(dott, 0x8000 + 177));
		int paint = 0, readers = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != dott) continue;
			paint += v.room == 11 && v.object == 52 && v.kind == kWorldVerbUse && v.with == 157 && !v.need && v.reads == painted && !worldValueAlso(v);
			readers += v.reads == painted || worldValueAlso(v) == painted;
		}
		assert(paint == 1 && readers == 1);
		int talks = 0;
		for (const WorldTalk &t : kWorldTalks) {
			if (t.game != dott || t.room != 13) continue;
			assert(t.object == 86 && t.kind == kWorldVerbTalk && !t.costume && t.reads == painted && !t.gives && t.also[0] == felled && t.also[1] == 216);
			for (int a = 2; a < kWorldTalkAlso; ++a) assert(!t.also[a]);
			for (int a = 0; a < 2; ++a) assert(worldKeptValue(dott, t.also[a]) && !worldTalkOnce(dott, t.also[a]));
			++talks;
		}
		assert(talks == 1 && worldPlayedIn(dott, 13) == 3 && worldPlayedIn(dott, 11) == 3);
		int cutAways = 0;
		for (const WorldTalkCutAway &c : kWorldTalkCutAways) {
			assert(c.game == dott && (c.script == 19 || c.script == 82) && !worldComesBack(c.game, c.script) && worldTalkCutAway(c.game, c.script)); // (from 0536 global script 82 too, the human show's judging won)
			++cutAways;
		}
		assert(cutAways == 2 && worldTalkCutAways(dott) && !worldTalkCutAway(dott, 15) && !worldTalkCutAways(dott + 1));
		int idles = 0;
		for (const WorldTalkIdle &i : kWorldTalkIdles) { assert(i.game == dott && i.room == 13 && i.script == 206); ++idles; }
		assert(idles == 1 && worldTalkIdle(dott, 13, 206) && !worldTalkIdle(dott, 26, 206));
		int nevers = 0;
		for (const WorldTalkNever &n : kWorldTalkNevers) {
			assert(n.game == dott && n.room == 13 && n.object == 86 && n.var == 216 && n.value == 5 && worldKeptValue(n.game, n.var));
			bool listed = false;
			for (const WorldKeptValue &k : kWorldKeptValues) for (short x : k.values) listed = listed || (k.game == n.game && k.var == n.var && x == n.value);
			assert(listed);
			++nevers;
		}
		assert(nevers == 1 && !worldTalkNever(dott, 13, 86, 216, 6) && !worldTalkNever(dott, 13, 86, painted, 1));
		int plug = 0;
		for (const WorldThingPair &p : kWorldThingPairs) plug += p.game == dott && p.room == 57 && p.object == 600 && p.with == 594;
		assert(plug == 1);
	}
	std::puts("PASS: from 0421 Day of the Tentacle's kumquat tree felled (the red paint by bit 12, George Washington's talk by bits 12 and 188 and 216, global script 19 of kWorldTalkCutAways, his idle, 216's 5 never) in the catalog");
	// (From 0422) Day of the Tentacle's Dr. Fred into his lab in the catalog:
	// where he is (223) kept as it differs from its boot's 999 (kWorldKeptStarts),
	// its values his lab (29) and his bed (39) so; room 40's rope (402) pulled
	// and the chimney's rope's end (room 39's 379) used on him in his bed (378,
	// two things of a place) read by bit 35, kept, the only readers of it;
	// global script 64 of kWorldComesBacks, to room 29, no value; room 39
	// arrived at with him in his bed; his talk begun with him in his lab; the
	// kids as one gone from room 29 always (kWorldCastGones' `var` 0), in room
	// 32 after the ending still; export version 54.
	{
		using namespace WorldCatalog;
		int dott = -1;
		for (int g = 0; g < (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0])); ++g) if (sameId(kWorldGames[g].gameid, "tentacle")) dott = g;
		assert(dott >= 0 && worldExportVersion("tentacle") >= 54);
		const int where = 223, tied = 0x8000 + 35, start = 999, inLab = 29 ^ start, inBed = 39 ^ start;
		assert(worldKeptStart(dott, where) == start && inLab == 1018 && inBed == 960 && worldKeptValue(dott, where) && worldKeptValue(dott, tied) && worldKeptValue(dott, 0x8000 + 34)); // (from 0423 bit 34 kept)
		assert(worldKeptValueAs(dott, where, inLab) == inLab && worldKeptValueAs(dott, where, inBed) == inBed && worldKeptValueAs(dott, tied, 1) == 1 && !worldKeptStart(dott, tied));
		int pulled = 0, tiedTo = 0, readers = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != dott) continue;
			pulled += v.room == 40 && v.object == 402 && v.kind == kWorldVerbPull && !v.with && !v.need && v.reads == tied && worldValueAlso(v) == 0x8000 + 34; // (from 0423 by bit 34 too)
			tiedTo += v.room == 39 && v.object == 378 && v.kind == kWorldVerbUse && v.with == 379 && !v.need && v.reads == tied && !worldValueAlso(v);
			readers += v.reads == tied || worldValueAlso(v) == tied || v.reads == where || worldValueAlso(v) == where;
		}
		assert(pulled == 1 && tiedTo == 1 && readers == 5); // (from 0423 the decaf's, by 223; from 0424 the record button's and the opening's)
		int pair = 0;
		for (const WorldThingPair &p : kWorldThingPairs) pair += p.game == dott && p.room == 39 && p.object == 378 && p.with == 379;
		assert(pair == 1);
		const WorldComesBack *haul = worldComesBack(dott, 64);
		assert(haul && !haul->var && !haul->value && haul->to == 29 && !haul->via && !haul->keeps && !haul->plays && worldComesBack(dott, 63) != haul); // (from 0423 63 a row too)
		const WorldValueArrival *bed = nullptr;
		for (const WorldValueArrival &w : kWorldValueArrivals) if (w.game == dott && w.room == 39 && w.var == where) bed = &w; // (from 0423 after the rope's row)
		assert(bed && bed->var == where && bed->first == inBed && bed->last == inBed && !bed->need && !bed->also);
		int begins = 0;
		for (const WorldTalkBegin &b : kWorldTalkBegins) begins += b.game == dott && b.var == where && b.room == 29 && b.object == 222 && b.value == inLab;
		assert(begins == 1);
		int gone = 0, whiles = 0;
		for (const WorldCastGone &c : kWorldCastGones) gone += c.game == dott && c.costume == 145 && !c.var && c.room == 29;
		for (const WorldCastWhile &w : kWorldCastWhiles) whiles += w.game == dott && w.costume == 145 && w.room == 32 && w.var == 0x8000 + 354;
		bool listed = false;
		for (const WorldCastGuest &c : kWorldCast) listed = listed || (c.game == dott && c.guest.costume == 145);
		assert(gone == 1 && whiles == 1 && listed);
	}
	std::puts("PASS: from 0422 Day of the Tentacle's Dr. Fred into his lab (223 kept as it differs from 999, room 40's rope and room 39's by bit 35, global script 64 to room 29, his talk with him there; the kids as one never in his lab) in the catalog");
	// (From 0423) Day of the Tentacle's Dr. Fred's chain before in the
	// catalog: the decaf on him in his lab read by where he is (223, its 37
	// kept 962 too); Dead Cousin Ted's paint and rope (room 36's 333 with 157
	// and with 335, two things of a place) by bits 106 and 34; room 40's rope
	// by bit 34 too (kWorldValueAlsos), global script 63 of kWorldComesBacks
	// to room 36, keeping; Ted put in the bed (room 39's 377 with 381, a
	// pair) by bit 106; the rope by the bed (394) carried late, room 39 by
	// bit 329 with 223 at 39 before its row of 223 alone; the lab by 223 at
	// 29 with bit 36, its only row; export version 55.
	{
		using namespace WorldCatalog;
		int dott = -1;
		for (int g = 0; g < (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0])); ++g) if (sameId(kWorldGames[g].gameid, "tentacle")) dott = g;
		assert(dott >= 0 && worldExportVersion("tentacle") >= 55);
		const int where = 223, start = 999, inLab = 29 ^ start, inBed = 39 ^ start, byTelevision = 37 ^ start;
		const int asleep = 0x8000 + 36, rope = 0x8000 + 329, tedTied = 0x8000 + 34, dressed = 0x8000 + 106, tied = 0x8000 + 35;
		assert(byTelevision == 962 && worldKeptValueAs(dott, where, byTelevision) == byTelevision);
		for (int b : {rope, tedTied, dressed}) assert(worldKeptValue(dott, b) && worldKeptValueAs(dott, b, 1) == 1 && !worldKeptStart(dott, b));
		int decaf = 0, paint = 0, tedRope = 0, bed = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != dott || v.need || v.kind != kWorldVerbUse) continue;
			decaf += v.room == 29 && v.object == 222 && v.with == 198 && v.reads == where && !worldValueAlso(v);
			paint += v.room == 36 && v.object == 333 && v.with == 157 && v.reads == dressed && !worldValueAlso(v);
			tedRope += v.room == 36 && v.object == 333 && v.with == 335 && v.reads == tedTied && !worldValueAlso(v);
			bed += v.room == 39 && v.object == 377 && v.with == 381 && v.reads == dressed && !worldValueAlso(v);
		}
		assert(decaf == 1 && paint == 1 && tedRope == 1 && bed == 1);
		int pairs = 0;
		for (const WorldThingPair &p : kWorldThingPairs) pairs += p.game == dott && ((p.room == 36 && p.object == 333 && p.with == 335) || (p.room == 39 && p.object == 377 && p.with == 381));
		assert(pairs == 2 && worldThingPair(dott, 36, 333, 335) && !worldThingPair(dott, 36, 333, 157));
		int pulled = 0;
		for (const WorldValueAlso &a : kWorldValueAlsos) pulled += a.game == dott && a.room == 40 && a.object == 402 && a.kind == kWorldVerbPull && !a.with && a.reads == tied && a.also == tedTied;
		assert(pulled == 1);
		const WorldComesBack *ted = worldComesBack(dott, 63);
		assert(ted && !ted->var && !ted->value && ted->to == 36 && !ted->via && ted->keeps == 1 && !ted->plays);
		bool late = false;
		for (const WorldLateCarried &l : kWorldLateCarried) late = late || (l.game == dott && l.thing == 394);
		assert(late);
		const WorldValueArrival *ropeRow = nullptr, *bedRow = nullptr, *lab = nullptr;
		int labs = 0;
		for (const WorldValueArrival &w : kWorldValueArrivals) {
			if (w.game != dott) continue;
			if (w.room == 39 && w.var == rope) { assert(!bedRow); ropeRow = &w; }
			if (w.room == 39 && w.var == where) bedRow = &w;
			if (w.room == 29) { lab = &w; ++labs; }
		}
		assert(ropeRow && bedRow && ropeRow->first == 1 && ropeRow->last == 1 && ropeRow->also == where && ropeRow->alsoValue == inBed && !ropeRow->need);
		assert(worldArrivalNeed(*ropeRow) == 0 && worldArrivalNeed(*bedRow) == 0 && ropeRow->first != bedRow->first);
		lab = worldValueArrival(dott, 29); // (from 0424 its first: him awake there after, see 0424's below)
		assert(labs == 2 && lab->var == where && lab->first == inLab && lab->last == inLab && lab->also == asleep && lab->alsoValue == 1 && worldKeptValue(dott, lab->also));
		// (The decaf's wait on Dr. Fred's while, his lab's entry live; the rope's
		// pick up filed with what it leaves; Dr. Fred in his bed and Ted played
		// touchable, two things lying there.)
		assert(worldLiveEntry(dott, 29) && worldArrivalLeave(dott, 39, 394) && !worldArrivalLeave(dott, 39, 377));
		assert(worldValueRevealed(dott, 39, 377) && worldValueRevealed(dott, 39, 381) && worldThingPair(dott, 39, 377, 381));
		int leaves = 0;
		for (const WorldArrivalLeave &a : kWorldArrivalLeaves) { assert(a.game == dott && worldValueArrival(a.game, a.room)); ++leaves; }
		assert(leaves == 1);
		// (The new engine reads an `also` only where it is kept: The Dig's 37 is not.)
		int digs = 0;
		for (const WorldValueArrival &w : kWorldValueArrivals) digs += w.also && w.alsoValue && !worldKeptValue(w.game, w.also);
		assert(digs == 1); // (from 0453 the nest's, room 44, bit 72 with Maggie taken; from 0463 72 kept, so not counted)
	}
	std::puts("PASS: from 0423 Day of the Tentacle's Dr. Fred's chain before (the decaf by 223, Dead Cousin Ted dressed, tied by bits 106 and 34, room 40's rope by bit 34 too, global script 63 to room 36, Ted in the bed by bit 106, the rope by the bed by bit 329, the lab by 223 with bit 36) in the catalog");
	// (From 0424) Day of the Tentacle's tape and the opening's end in the
	// catalog: the VCR's close-up (room 35) shown by room 28's 205 (Use) and
	// 207 (Look) while bit 30 is set, its things answered by Use
	// (kWorldInsideVerbs; The Dig's insides by none); the tape (419) on the
	// VCR by bit 30, the record button (318) by 223 with bit 32, bits 30 and
	// 32 kept; room 29's 218 picked up by 223, global script 44 to room 11
	// with Hoagie played; the lab by 223 at 29 with bit 36 clear after its
	// row with it set, each its own need; export version 56.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int dott = -1, dig = -1;
		for (int g = 0; g < games; ++g) { if (sameId(kWorldGames[g].gameid, "tentacle")) dott = g; if (sameId(kWorldGames[g].gameid, "dig")) dig = g; }
		assert(dott >= 0 && dig >= 0 && worldExportVersion("tentacle") >= 56);
		const int where = 223, start = 999, inLab = 29 ^ start, byTelevision = 37 ^ start, out = 0x8000 + 30, tapeIn = 0x8000 + 32, asleep = 0x8000 + 36;
		for (int b : {out, tapeIn}) assert(worldKeptValue(dott, b) && worldKeptValueAs(dott, b, 1) == 1 && !worldKeptStart(dott, b));
		const WorldInsideVerb *vcr = worldInsideVerb(dott, 28, 205, kWorldVerbUse), *tv = worldInsideVerb(dott, 28, 207, kWorldVerbLook);
		assert(vcr && vcr->var == out && vcr->tap == kWorldVerbUse && tv && tv->var == out && tv->tap == kWorldVerbUse);
		assert(!worldInsideVerb(dott, 28, 205, kWorldVerbLook) && !worldInsideVerb(dott, 28, 207, kWorldVerbUse) && !worldInsideVerb(dig, 4, 58, kWorldVerbAct));
		assert(worldInside(dott, 28, 205) && worldInside(dott, 28, 205)->screen == 35 && worldInside(dott, 28, 207) && worldInside(dott, 28, 207)->screen == 35);
		assert(worldInsideScreen(dott, 35) && worldInsideTap(dott, 35) == kWorldVerbUse && !worldInsideTap(dig, 17) && !worldInsideTap(dott, 28));
		for (const WorldInsideVerb &v : kWorldInsideVerbs) assert(worldInside(v.game, v.room, v.object) && worldKeptValue(v.game, v.var) && v.tap);
		int tape = 0, record = 0, paper = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != dott || v.need) continue;
			tape += v.room == 28 && v.object == 205 && v.kind == kWorldVerbUse && v.with == 419 && v.reads == out && !worldValueAlso(v);
			record += v.room == 35 && v.object == 318 && v.kind == kWorldVerbUse && !v.with && v.reads == where && worldValueAlso(v) == tapeIn;
			paper += v.room == 29 && v.object == 218 && v.kind == kWorldVerbPickUp && !v.with && v.reads == where && !worldValueAlso(v);
		}
		assert(tape == 1 && record == 1 && paper == 1 && byTelevision == 962 && worldKeptValueAs(dott, where, byTelevision) == byTelevision);
		const WorldComesBack *opening = worldComesBack(dott, 44);
		assert(opening && !opening->var && !opening->value && opening->to == 11 && !opening->via && !opening->keeps && opening->plays == 3 && worldPlayedIn(dott, 11) == 3 && worldPlayedIn(dott, 29) != 3);
		const WorldValueArrival *asleepRow = nullptr, *awakeRow = nullptr;
		for (const WorldValueArrival &w : kWorldValueArrivals) {
			if (w.game != dott || w.room != 29) continue;
			assert(w.var == where && w.first == inLab && w.last == inLab && w.also == asleep && !w.need && !w.at);
			if (w.alsoValue) { assert(!awakeRow); asleepRow = &w; } else awakeRow = &w;
		}
		assert(asleepRow && awakeRow && asleepRow < awakeRow && worldArrivalNeed(*asleepRow) == 0 && worldArrivalNeed(*awakeRow) == asleep);
	}
	std::puts("PASS: from 0424 Day of the Tentacle's tape and the opening's end (the VCR's close-up by bit 30, its things by Use, the tape put in by bit 30, the record button by 223 with bit 32, room 29's 218 by 223 to room 11 as Hoagie, the lab awake by 223 with bit 36 clear, its own need) in the catalog");
	// (From 0438) Day of the Tentacle's Dr. Fred out of his office in the
	// catalog: room 28's 204 and 206 (where he paces) pushed, each by its
	// door's picture (202's, kept as a thing's picture, kWorldPictureValues,
	// at 1), no second thing, no `also`; the opening over (bit 31) preset
	// for its export, a bit, not kept; The Dig's preset as before; export
	// version 57.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int dott = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "tentacle")) dott = g;
		assert(dott >= 0 && worldExportVersion("tentacle") >= 57);
		const int door = kWorldThingPicture + 202, over = 0x8000 + 31;
		const WorldPictureValue *p = worldPictureValue(dott, door);
		assert(p && p->room == 28 && p->object == 202 && worldKeptValue(dott, door) && worldKeptValueAs(dott, door, 1) == 1 && !worldKeptStart(dott, door));
		int pushes = 0, others = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != dott || v.reads != door) continue;
			pushes += v.room == 28 && (v.object == 204 || v.object == 206) && v.kind == kWorldVerbPush && !v.with && !v.need && !v.later && !worldValueAlso(v);
			++others;
		}
		assert(pushes == 2 && others == 2);
		// (The VCR's other buttons and the safe: bits 87, 98, 99 and 46 kept;
		// the play by kWorldValueBits' eleventh row, the tape in its first bit,
		// each value with it set; the rewind and fast forward by bit 99 with
		// bit 32, the speed by bit 98 alone, the eject by bit 32; the safe
		// opened or pulled by bit 46.)
		const int tapeIn = 0x8000 + 32, recorded = 0x8000 + 87, slow = 0x8000 + 98, atEnd = 0x8000 + 99, numbers = 0x8000 + 46;
		for (int b : {recorded, slow, atEnd, numbers}) assert(worldKeptValue(dott, b) && worldKeptValueAs(dott, b, 1) == 1 && !worldKeptStart(dott, b));
		const WorldValueBits *play = worldValueBits(dott, kWorldBitsValue + 10);
		assert(play && play->vars[0] == tapeIn && play->vars[1] == atEnd && play->vars[2] == recorded && play->vars[3] == slow && !play->vars[4]);
		for (int k = 0; k < kWorldBitsValues; ++k) assert(play->values[k] == 2 * k + 1);
		int buttons = 0, safe = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != dott || v.with || v.need) continue;
			if (v.room == 35 && v.kind == kWorldVerbUse) {
				const int also = worldValueAlso(v);
				buttons += (v.object == 317 && v.reads == tapeIn && !also) + (v.object == 319 && v.reads == atEnd && also == tapeIn) + (v.object == 320 && v.reads == atEnd && also == tapeIn) +
					(v.object == 323 && v.reads == slow && !also) + (v.object == 321 && v.reads == kWorldBitsValue + 10 && !also);
			}
			safe += v.room == 37 && v.object == 356 && (v.kind == kWorldVerbOpen || v.kind == kWorldVerbPull) && v.reads == numbers && !worldValueAlso(v);
		}
		assert(buttons == 5 && safe == 2);
		for (const WorldValueReader &v : kWorldValueReaders) if (v.game == dott && v.room == 35) assert(worldInsideScreen(dott, 35) && v.kind == worldInsideTap(dott, 35));
		int presets = 0;
		for (const WorldPresetVar &v : kWorldPresetVars) if (v.game == dott) { assert(v.var == over && v.value == 1); ++presets; }
		assert(presets == 1 && !worldKeptValue(dott, over) && !worldKeptStart(dott, over));
		const WorldInsideVerb *vcr = worldInsideVerb(dott, 28, 205, kWorldVerbUse), *tv = worldInsideVerb(dott, 28, 207, kWorldVerbLook);
		assert(vcr && tv && vcr->var == 0x8000 + 30 && tv->var == 0x8000 + 30); // (the bit his push sets)
	}
	std::puts("PASS: from 0438 Day of the Tentacle's Dr. Fred out of his office (room 28's 204 and 206 pushed by its door's picture, 202 at 1, the opening over, bit 31, preset for its export), the VCR's other buttons (bits 32, 99, 87 and 98) and the safe by bit 46 in the catalog");
	// (From 0439) Day of the Tentacle's present-day sweater and quarters in
	// the catalog: the guest's bed (room 32's 276) used with either dime, 304
	// or 309, by bit 57; the sweater (275) picked up by bit 58, its `also`
	// bit 57; the dryer (room 33's 289) used with the sweater by 220; room
	// 31's 266 used with 364 and the quarters (267) picked up, each by bit
	// 110; the dryer, 289 and its 294, used with the quarters by 220. Bits
	// 57, 58 and 110 kept, none at the start; the quarters revealed, the
	// dryer's picture 2 past; 275, 267, 364 and 309 carried late; export
	// version 58.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int dott = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "tentacle")) dott = g;
		assert(dott >= 0 && worldExportVersion("tentacle") >= 58);
		const int shaken = 0x8000 + 57, thrown = 0x8000 + 58, shown = 0x8000 + 110;
		for (int b : {shaken, thrown, shown}) assert(worldKeptValue(dott, b) && worldKeptValueAs(dott, b, 1) == 1 && !worldKeptStart(dott, b));
		int bed = 0, sweater = 0, dryer = 0, quarters = 0, rows = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != dott || v.need || v.later) continue;
			const int also = worldValueAlso(v);
			bed += v.room == 32 && v.object == 276 && v.kind == kWorldVerbUse && (v.with == 304 || v.with == 309) && v.reads == shaken && !also;
			sweater += v.room == 32 && v.object == 275 && v.kind == kWorldVerbPickUp && !v.with && v.reads == thrown && also == shaken;
			if (v.room == 33 && v.kind == kWorldVerbUse && v.reads == 220 && !also) dryer += v.with == 267 && (v.object == 289 || v.object == 294) ? 10 : v.with == 275 && v.object == 289 ? 100 : 1000;
			quarters += v.room == 31 && ((v.object == 266 && v.kind == kWorldVerbUse && v.with == 364) || (v.object == 267 && v.kind == kWorldVerbPickUp && !v.with)) && v.reads == shown && !also;
			rows += v.reads == shaken || v.reads == thrown || v.reads == shown;
		}
		assert(bed == 2 && sweater == 1 && dryer == 120 && quarters == 2 && rows == 5);
		assert(worldValueRevealed(dott, 31, 267) && worldPastPicture(dott, 33, 289) == 2 && worldPastPicture(dott, 58, 613) == 2);
		int late = 0;
		for (const WorldLateCarried &l : kWorldLateCarried) late += l.game == dott && (l.thing == 275 || l.thing == 267 || l.thing == 364 || l.thing == 309);
		assert(late == 4);
	}
	std::puts("PASS: from 0439 Day of the Tentacle's present-day sweater (room 32's bed by bits 57 and 58, the dryer by 220) and quarters (room 31's 266 and 267 by bit 110, the dryer by 220) in the catalog");
	// (From 0457) Day of the Tentacle's gum and dryers in the catalog: the
	// gum (room 34's 307) used alone carried, a row of kWorldCarriedNeed
	// reading none, played with its sentence after the frame's scripts
	// (kWorldSentenceAfters), carried only in that row (kWorldPairCarrieds,
	// not kWorldLateCarried, which would carry it in its answers of two);
	// the chewed gum (308) carried late. The present's dryer (room 33's 289)
	// looked at, opened and used by bit 20, its Use's `also` 220; room 33
	// arrived at by bit 20; room 58 by bit 21 with 220 at 2, first of its
	// rows, played on (kWorldLongArrivals), its entry clearing bit 21
	// (kWorldEntryValues). Bits 20 and 21 kept, neither at the start; no
	// other row reads them; export version 59.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int dott = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "tentacle")) dott = g;
		assert(dott >= 0 && worldExportVersion("tentacle") >= 59);
		const int running = 0x8000 + 20, stopping = 0x8000 + 21;
		for (int b : {running, stopping}) assert(worldKeptValue(dott, b) && worldKeptValueAs(dott, b, 1) == 1 && !worldKeptStart(dott, b));
		int gum = 0, dryer = 0, rows = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != dott) continue;
			const int also = worldValueAlso(v);
			gum += v.room == 34 && v.object == 307 && v.kind == kWorldVerbUse && !v.with && v.need == kWorldCarriedNeed && !v.reads && !also;
			if (v.room == 33 && v.object == 289 && !v.with && !v.need && v.reads == running)
				dryer += v.kind == kWorldVerbLook && !also ? 1 : v.kind == kWorldVerbOpen && !also ? 10 : v.kind == kWorldVerbUse && also == 220 ? 100 : 1000;
			rows += v.reads == running || v.reads == stopping || also == running || also == stopping;
		}
		assert(gum == 1 && dryer == 111 && rows == 3);
		assert(worldPairCarried(dott, 307) == 34 && worldSentenceAfter(dott, 34, 307, kWorldVerbUse, 0) && !worldSentenceAfter(dott, 34, 307, kWorldVerbUse, 364));
		int pairCarried = 0, after = 0, late = 0;
		for (const WorldPairCarried &p : kWorldPairCarrieds) pairCarried += p.game == dott;
		for (const WorldSentenceAfter &a : kWorldSentenceAfters) after += a.game == dott;
		for (const WorldLateCarried &l : kWorldLateCarried) { late += l.game == dott && l.thing == 308; assert(!(l.game == dott && l.thing == 307)); }
		assert(pairCarried == 1 && after == 1 && late == 1);
		int arrivals = 0, firstOf58 = -1;
		for (const WorldValueArrival &w : kWorldValueArrivals) {
			if (w.game != dott) continue;
			if (w.room == 58 && firstOf58 < 0) firstOf58 = w.var;
			arrivals += (w.room == 33 && w.var == running && w.first == 1 && w.last == 1 && !w.also) + (w.room == 58 && w.var == stopping && w.first == 1 && w.last == 1 && w.also == 220 && w.alsoValue == 2);
		}
		assert(arrivals == 2 && firstOf58 == stopping && worldLongArrival(dott, 58, stopping) && !worldLongArrival(dott, 58, 220) && !worldLongArrival(dott, 33, running));
		int cleared = 0;
		for (const WorldEntryValue &e : kWorldEntryValues) cleared += e.game == dott && e.room == 58 && e.var == stopping && !e.value;
		assert(cleared == 1);
	}
	std::puts("PASS: from 0457 Day of the Tentacle's gum chewed (room 34's 307 carried by its own answer of two, its sentence after the frame's scripts, 308 carried late) and dryers (room 33's 289 and arrival by bit 20, room 58's arrival by bit 21, played on, its entry clearing it) in the catalog");
	// (From 0477) Day of the Tentacle's tentacle flag and Laverne's disguise
	// in the catalog: the tentacle chart (512) used on Betsy Ross's patterns
	// (room 20's 135) by bit 15; the roof's crank (room 56's 584) used by
	// bit 192, its box (587) used with the present's crank (401) by bit 16; its flag (586) picked up by bit 15, and used alone carried (a row of
	// kWorldCarriedNeed) by it; the lobby's stairs (room 47's 476) walked by
	// bit 16, its door to the yard (472) by bit 16 with its `also` bit 19.
	// Bits 15, 16, 19 and 192 kept, none at the start; the crank and the flag
	// revealed; the flag carried late; global scripts 25 (back to room 20)
	// and 83 coming back; export version 59.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int dott = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "tentacle")) dott = g;
		assert(dott >= 0 && worldExportVersion("tentacle") >= 60);
		const int sewn = 0x8000 + 15, disguised = 0x8000 + 16, loose = 0x8000 + 19, taken = 0x8000 + 192;
		for (int b : {sewn, disguised, loose, taken}) assert(worldKeptValue(dott, b) && worldKeptValueAs(dott, b, 1) == 1 && !worldKeptStart(dott, b));
		int chart = 0, crank = 0, flag = 0, worn = 0, stairs = 0, yard = 0, rows = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != dott || v.later) continue;
			const int also = worldValueAlso(v);
			chart += v.room == 20 && v.object == 135 && v.kind == kWorldVerbUse && v.with == 512 && !v.need && v.reads == sewn && !also;
			crank += v.room == 56 && ((v.object == 584 && !v.with && v.reads == taken) || (v.object == 587 && v.with == 401 && v.reads == disguised)) && v.kind == kWorldVerbUse && !v.need && !also;
			flag += v.room == 56 && v.object == 586 && v.kind == kWorldVerbPickUp && !v.with && !v.need && v.reads == sewn && !also;
			worn += v.room == 56 && v.object == 586 && v.kind == kWorldVerbUse && !v.with && v.need == kWorldCarriedNeed && v.reads == sewn && !also;
			stairs += v.room == 47 && v.object == 476 && v.kind == kWorldVerbWalk && !v.with && !v.need && v.reads == disguised && !also;
			yard += v.room == 47 && v.object == 472 && v.kind == kWorldVerbWalk && !v.with && !v.need && v.reads == disguised && also == loose;
			rows += v.reads == sewn || v.reads == disguised || v.reads == loose || v.reads == taken || also == loose;
		}
		assert(chart == 1 && crank == 2 && flag == 1 && worn == 1 && stairs == 1 && yard == 1 && rows == 9); // (from 0517 8: the registrar's talk, room 52's 534, by bit 16 too; from 0535 9: the yard's fence, room 49's 506)
		assert(worldValueRevealed(dott, 56, 584) && worldValueRevealed(dott, 56, 586) && !worldValueRevealed(dott, 56, 583));
		int late = 0;
		for (const WorldLateCarried &l : kWorldLateCarried) late += l.game == dott && l.thing == 586;
		const WorldComesBack *chartBack = worldComesBack(dott, 25), *flagBack = worldComesBack(dott, 83);
		assert(late == 1 && chartBack && chartBack->var == sewn && chartBack->value == 1 && chartBack->to == 20 && flagBack && flagBack->var == disguised && flagBack->value == 1 && !flagBack->to);
	}
	std::puts("PASS: from 0477 Day of the Tentacle's tentacle flag (room 20's 135 used with the chart by bit 15, the roof's crank by bit 16, its flag by bit 15) and the lobby's guards (room 47's stairs and door to the yard by bits 16 and 19) in the catalog");
	// (From 0480) Day of the Tentacle's finale's bowling ball in the catalog:
	// room 41's 423 picked up by bit 186, its `also` bit 185, and used with the
	// lab's 240 by bit 186 too; carried late;
	// bits 185, 186, 357 and 204 kept, none at the start; no other row reads
	// 357 or 204; 240 used with it (global script 35, through room 76 back to
	// the lab) played on (kWorldPlaysOn), read by bit 186 (touchable only in
	// the finale); export version 61.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int dott = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "tentacle")) dott = g;
		assert(dott >= 0 && worldExportVersion("tentacle") >= 61);
		const int small = 0x8000 + 185, finaleOn = 0x8000 + 186, taken = 0x8000 + 357, filmed = 0x8000 + 204;
		for (int b : {small, finaleOn, taken, filmed}) assert(worldKeptValue(dott, b) && worldKeptValueAs(dott, b, 1) == 1 && !worldKeptStart(dott, b));
		int ball = 0, others = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != dott) continue;
			const int also = worldValueAlso(v);
			ball += v.room == 41 && v.object == 423 && v.kind == kWorldVerbPickUp && !v.with && !v.need && v.reads == finaleOn && also == small;
			ball += v.room == 29 && v.object == 240 && v.kind == kWorldVerbUse && v.with == 423 && !v.need && v.reads == finaleOn && !also;
			others += v.reads == taken || v.reads == filmed || also == taken || also == filmed;
		}
		assert(ball == 2 && !others);
		int late = 0;
		for (const WorldLateCarried &l : kWorldLateCarried) late += l.game == dott && l.thing == 423;
		assert(late == 1);
		assert(worldPlaysOn(dott, 29, 240, 423) && worldPlaysOnWith(dott, 423) && !worldComesBack(dott, 35) && !worldPairPicture(dott, 29, 240, 0));
	}
	std::puts("PASS: from 0480 Day of the Tentacle's finale's bowling ball (room 41's 423 by bits 186 and 185, carried late; used with the lab's 240 played on, global script 35) in the catalog");
	// (From 0488) Day of the Tentacle's finale's mouse holes and Bernard's
	// growing back in the catalog: room 30's 258 and room 41's 425 walked by
	// bit 185, no `also`, and no other row walks them; kWorldValueClocks'
	// rows for bit 185 (kept, none at the start): rooms 30 and 32 (local 207)
	// and 41 (local 204) ten seconds, the lobby (room 31, local 203) three,
	// the lab none of its own but the bowling ball's answer's (240 used with
	// 423, played on and read by bit 186: global 34, ten seconds); five rows
	// of its; every row's value kept; export version 62.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int dott = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "tentacle")) dott = g;
		assert(dott >= 0 && worldExportVersion("tentacle") >= 62);
		const int small = 0x8000 + 185;
		assert(worldKeptValue(dott, small) && !worldKeptStart(dott, small));
		int holes = 0, walked = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != dott) continue;
			const bool hole = (v.room == 30 && v.object == 258) || (v.room == 41 && v.object == 425);
			holes += hole && v.kind == kWorldVerbWalk && !v.with && !v.need && v.reads == small && !worldValueAlso(v);
			walked += hole;
		}
		assert(holes == 2 && walked == 2);
		int rows = 0;
		for (const WorldValueClock &c : kWorldValueClocks) {
			assert(c.game >= 0 && c.game < games && worldKeptValue(c.game, c.var) && c.ticks > 0 && c.script > 0 && (!c.object || c.with || worldValueClockLocal(c))); // (from 0610 a door's answer's, its room's local script, with no second thing)
			rows += c.game == dott && c.var == small;
		}
		assert(rows >= 5); // (from 0610 more: the lobby's guard's)
		const WorldValueClock *places[] = {worldValueClockIn(dott, 30), worldValueClockIn(dott, 32), worldValueClockIn(dott, 41), worldValueClockIn(dott, 31)};
		const short scripts[] = {207, 207, 204, 203};
		const int ticks[] = {600, 600, 600, 180};
		for (int k = 0; k < 4; ++k) assert(places[k] && !places[k]->object && !places[k]->with && places[k]->script == scripts[k] && places[k]->ticks == ticks[k] && places[k]->also == (k ? 0 : 0x8000 + 41));
		assert(!worldValueClockIn(dott, 29));
		const WorldValueClock *lab = worldValueClockAfter(dott, 29, 240, 423);
		assert(lab && lab->script == 34 && lab->ticks == 600 && !worldValueClockAfter(dott, 29, 240, 0) && !worldValueClockAfter(dott, 30, 240, 423));
		assert(worldPlaysOn(dott, 29, 240, 423));
		int read = 0;
		for (const WorldValueReader &v : kWorldValueReaders) read += v.game == dott && v.room == 29 && v.object == 240 && v.kind == kWorldVerbUse && v.with == 423 && v.reads == 0x8000 + 186;
		assert(read == 1);
		// (Not gone through unless small: kWorldWalkNones, the two holes only.)
		int nones = 0;
		for (const WorldWalkNone &w : kWorldWalkNones) {
			if (w.game != dott) continue;
			assert(((w.room == 30 && w.door == 258) || (w.room == 41 && w.door == 425)) && w.var == 0x8000 + 185 && w.value == 1 && worldWalkNone(dott, w.room, w.door) == &w);
			++nones;
		}
		assert(nones == 2 && !worldWalkNone(dott, 30, 247) && !worldWalkNone(dott, 41, 415) && !worldWalkNone(dott, 31, 258));
	}
	std::puts("PASS: from 0488 Day of the Tentacle's finale's mouse holes (rooms 30's 258 and 41's 425 walked by bit 185, not gone through unless so: kWorldWalkNones) and Bernard's growing back (kWorldValueClocks: rooms 30, 32, 41 and 31, and the bowling ball's answer) in the catalog");
	// (From 0516) Day of the Tentacle's squeaky toy in the past (room 23) in
	// the catalog: 160 used with 159, two things of a place, held 160 (it
	// asks "with"), read by bit 49, global script 27 back in room 23 by its
	// row of kWorldComesBacks; 161 and 159 used alone read by bit 51 with
	// `also` bit 49; the toy (163) picked up read by bit 51, carried late;
	// 160 and 161 played touchable; bits 49 and 51 kept, none at the start,
	// read by no other row; export version 63.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int dott = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "tentacle")) dott = g;
		assert(dott >= 0 && worldExportVersion("tentacle") >= 63);
		const int shownToy = 0x8000 + 49, catOff = 0x8000 + 51;
		assert(worldKeptValue(dott, shownToy) && !worldKeptStart(dott, shownToy) && worldKeptValue(dott, catOff) && !worldKeptStart(dott, catOff));
		const WorldThingPair *pair = worldThingPair(dott, 23, 159, 160);
		assert(pair && worldThingPair(dott, 23, 160, 0) == pair && !worldThingPair(dott, 23, 160, 159) && !worldThingPair(dott, 23, 159, 0));
		int rows = 0, others = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != dott || (v.reads != shownToy && v.reads != catOff)) continue;
			const bool mine = v.room == 23 && !v.need && ((v.object == 159 && v.kind == kWorldVerbUse && v.with == 160 && v.reads == shownToy && !worldValueAlso(v)) ||
				((v.object == 161 || v.object == 159) && v.kind == kWorldVerbUse && !v.with && v.reads == catOff && worldValueAlso(v) == shownToy) ||
				(v.object == 163 && v.kind == kWorldVerbPickUp && !v.with && v.reads == catOff && !worldValueAlso(v)));
			rows += mine;
			others += !mine;
		}
		assert(rows == 4 && others == 0);
		for (const WorldValueAlso &a : kWorldValueAlsos) assert(a.game != dott || (a.also != shownToy && a.also != catOff) || (a.room == 23 && (a.object == 161 || a.object == 159)));
		bool late = false;
		for (const WorldLateCarried &l : kWorldLateCarried) late = late || (l.game == dott && l.thing == 163);
		assert(late && worldValueRevealed(dott, 23, 160) && worldValueRevealed(dott, 23, 161) && !worldValueRevealed(dott, 23, 163));
		const WorldComesBack *back = worldComesBack(dott, 27);
		assert(back && back->var == shownToy && back->value == 1 && !back->to && !back->keeps && !back->plays);
		assert(worldHeldStart(dott, 23, 161, kWorldVerbUse) == 205 && worldHeldStart(dott, 23, 159, kWorldVerbUse) == 205 && !worldHeldStart(dott, 23, 163, kWorldVerbPickUp)); // (the cat's return held: kWorldHeldStarts)
	}
	std::puts("PASS: from 0516 Day of the Tentacle's squeaky toy (room 23's 160 used with 159 by bit 49, global script 27 back in room 23; 161 and 159 used by bit 51 and 49; the toy picked up by bit 51, carried late) in the catalog");
	// (From 0517) Day of the Tentacle's mummy to the human show in the
	// catalog: the skates (451) with the mummy (room 45's 452) read by bit
	// 25; the mummy on skates (457) pushed read by bit 25, played touchable;
	// the registrar (room 52's 534) talked to read by bit 16 with `also` bit
	// 80; the name tag (533, carried late) with 452 and 457 read by bit 24,
	// with the lobby's mummy (room 47's 478) by 222; global scripts 67 (to
	// room 47, 222 at 47, its things kept) and 70 (to room 54, bit 103) by
	// kWorldComesBacks; rooms 47 (bit 103 first, then 222 at 47), 52 (bit
	// 103) and 54 (222 at 54) by kWorldValueArrivals; the registrar and the
	// host gone by bit 103; bits 24, 25, 80 and 103 and 222 (47 and 54)
	// kept, none at the start; export version 64.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int dott = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "tentacle")) dott = g;
		assert(dott >= 0 && worldExportVersion("tentacle") >= 64);
		const int skated = 0x8000 + 24, tagged = 0x8000 + 25, tagGiven = 0x8000 + 80, begun = 0x8000 + 103, mummyAt = 222;
		for (int var : {skated, tagged, tagGiven, begun, mummyAt}) assert(worldKeptValue(dott, var) && !worldKeptStart(dott, var));
		bool at47 = false, at54 = false;
		for (const WorldKeptValue &k : kWorldKeptValues)
			if (k.game == dott && k.var == mummyAt) for (short x : k.values) { at47 = at47 || x == 47; at54 = at54 || x == 54; assert(!x || x == 47 || x == 54); }
		assert(at47 && at54);
		struct Want { short room; int object; short kind, with; int reads, also; };
		const Want want[] = {{45, 452, kWorldVerbUse, 451, tagged, 0}, {45, 457, kWorldVerbPush, 0, tagged, 0x8000 + 196}, // (from 0536 the push by bit 196 too, the show judged)
			 {52, 534, kWorldVerbTalk, 0, 0x8000 + 16, tagGiven},
			{45, 452, kWorldVerbUse, 533, skated, 0}, {45, 457, kWorldVerbUse, 533, skated, 0}, {47, 478, kWorldVerbUse, 533, mummyAt, 0}};
		int found = 0;
		for (const Want &w : want)
			for (const WorldValueReader &v : kWorldValueReaders)
				found += v.game == dott && v.room == w.room && v.object == w.object && v.kind == w.kind && v.with == w.with && !v.need && v.reads == w.reads && worldValueAlso(v) == w.also;
		assert(found == 6);
		int readers = 0;
		for (const WorldValueReader &v : kWorldValueReaders) readers += v.game == dott && (v.reads == skated || v.reads == tagged || v.reads == tagGiven || v.reads == begun);
		assert(readers == 4);
		assert(worldValueRevealed(dott, 45, 457) && !worldValueRevealed(dott, 47, 478));
		bool late = false;
		for (const WorldLateCarried &l : kWorldLateCarried) late = late || (l.game == dott && l.thing == 533);
		assert(late);
		const WorldComesBack *pushed = worldComesBack(dott, 67), *shown = worldComesBack(dott, 70);
		assert(pushed && pushed->var == mummyAt && pushed->value == 47 && !pushed->to && !pushed->keeps && !pushed->plays);
		assert(shown && shown->var == begun && shown->value == 1 && !shown->to && !shown->keeps && !shown->plays);
		const WorldValueArrival *lobby = worldValueArrival(dott, 47);
		assert(lobby && lobby->var == begun && lobby->first == 1 && lobby[1].game == dott && lobby[1].room == 47 && lobby[1].var == mummyAt && lobby[1].first == 47 && lobby[1].last == 47);
		const WorldValueArrival *desk = worldValueArrival(dott, 52), *show = worldValueArrival(dott, 54);
		assert(desk && desk->var == begun && show && show->var == 0x8000 + 26 && show[1].var == mummyAt && show[1].first == 54 && show[1].last == 54); // (from 0518 after the row of the host gone, bit 26)
		int gone = 0;
		for (const WorldCastGone &c : kWorldCastGones) gone += c.game == dott && c.var == begun && ((c.costume == 263 && c.room == 52) || (c.costume == 275 && c.room == 47));
		assert(gone == 2);
	}
	std::puts("PASS: from 0517 Day of the Tentacle's mummy to the human show (the skates and the name tag on the mummy by bits 25 and 24, rooms 47 and 54 shown and back by global scripts 67 and 70; the registrar's tag by bits 16 and 80; rooms 47, 52 and 54 by bit 103 and 222) in the catalog");
	// (From 0518) Day of the Tentacle's human show's preparation backstage
	// (room 54) in the catalog: 100, 147 and 185 used with 561, and 147 and
	// 185 with 563, read by 222; the fork (199) with 563 read by 224; 305
	// given to or used with the host (562) read by 222, played on
	// (kWorldPlaysOn); 563 played touchable; 147, 185 and 305 carried late (kWorldLateCarried); room 54's arrival by bit 26 too; 224 (1 and 2) and bits 26, 27
	// and 84 kept, none at the start, read by no other row; export version 65.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int dott = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "tentacle")) dott = g;
		assert(dott >= 0 && worldExportVersion("tentacle") >= 65);
		const int prep = 224, hostGone = 0x8000 + 26, wigged = 0x8000 + 27, laughed = 0x8000 + 84;
		for (int var : {prep, hostGone, wigged, laughed}) assert(worldKeptValue(dott, var) && !worldKeptStart(dott, var));
		struct Want { int object; short kind, with; int reads; };
		const Want want[] = {{561, kWorldVerbUse, 100, 222}, {563, kWorldVerbUse, 199, prep}, {561, kWorldVerbUse, 147, 222}, {563, kWorldVerbUse, 147, 222},
			{561, kWorldVerbUse, 185, 222}, {563, kWorldVerbUse, 185, 222}, {562, kWorldVerbGive, 305, 222}, {562, kWorldVerbUse, 305, 222}};
		int found = 0, here = 0;
		for (const Want &w : want)
			for (const WorldValueReader &v : kWorldValueReaders)
				found += v.game == dott && v.room == 54 && v.object == w.object && v.kind == w.kind && v.with == w.with && !v.need && v.reads == w.reads && !worldValueAlso(v);
		for (const WorldValueReader &v : kWorldValueReaders) here += v.game == dott && (v.room == 54 || v.reads == prep || v.reads == hostGone || v.reads == wigged || v.reads == laughed);
		assert(found == 8 && here == 8);
		assert(worldValueRevealed(dott, 54, 563) && !worldValueRevealed(dott, 54, 561) && !worldValueRevealed(dott, 54, 562));
		assert(worldPlaysOn(dott, 54, 562, 305) && !worldPlaysOn(dott, 54, 561, 100));
		int lateTaken = 0;
		for (const WorldLateCarried &l : kWorldLateCarried) lateTaken += l.game == dott && (l.thing == 147 || l.thing == 185 || l.thing == 305);
		assert(lateTaken == 3);
		const WorldValueArrival *gone = worldValueArrival(dott, 54);
		assert(gone && gone->var == hostGone && gone->first == 1 && gone->also == 222 && gone->alsoValue == 54 && gone[1].game == dott && gone[1].room == 54 && gone[1].var == 222 && !gone[1].also && !worldArrivalNeed(gone[1]));
	}
	std::puts("PASS: from 0518 Day of the Tentacle's human show's preparation backstage (room 54's 561 and 563 used with 100, 147, 185 and the fork, the host given 305, played on, by 222 and 224) in the catalog");
	// (From 0535) Day of the Tentacle's yard, the fence and the cat (room 49)
	// in the catalog: 350 used with 506 read by bit 16, with 217 also; the
	// squeaky toy (163) used with 507 read by 218; 507 played touchable; 508
	// carried late; room 49's arrivals by 218 (2 and 3, with bit 16) and by
	// bit 16 after; 217 (2) and 218 (2 and 3) kept, none at the start, read
	// by no other row; export version 66.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int dott = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "tentacle")) dott = g;
		assert(dott >= 0 && worldExportVersion("tentacle") >= 66);
		const int fence = 217, cat = 218, disguised = 0x8000 + 16;
		for (int var : {fence, cat}) assert(worldKeptValue(dott, var) && !worldKeptStart(dott, var));
		int found = 0, here = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			found += v.game == dott && v.room == 49 && v.object == 506 && v.kind == kWorldVerbUse && v.with == 350 && !v.need && v.reads == disguised && worldValueAlso(v) == fence;
			found += v.game == dott && v.room == 49 && v.object == 507 && v.kind == kWorldVerbUse && v.with == 163 && !v.need && v.reads == cat && !worldValueAlso(v);
			here += v.game == dott && (v.room == 49 || v.reads == fence || v.reads == cat || worldValueAlso(v) == fence || worldValueAlso(v) == cat);
		}
		assert(found == 2 && here == 2);
		assert(worldValueRevealed(dott, 49, 507) && !worldValueRevealed(dott, 49, 505) && !worldValueRevealed(dott, 49, 506));
		int late = 0;
		for (const WorldLateCarried &l : kWorldLateCarried) late += l.game == dott && l.thing == 508;
		assert(late == 1);
		const WorldValueArrival *yard = worldValueArrival(dott, 49);
		assert(yard && yard->var == cat && yard->first == 2 && yard->last == 2 && yard->also == disguised && yard->alsoValue == 1 &&
			yard[1].game == dott && yard[1].room == 49 && yard[1].var == disguised && yard[1].first == 1 && yard[1].last == 1 && yard[1].also == cat && !yard[1].alsoValue);
		assert(worldLiveEntry(dott, 49) && !worldLiveEntry(dott, 48)); // (its entry's scripts run again in its runs: the cat touchable, local 201)
	}
	std::puts("PASS: from 0535 Day of the Tentacle's yard's fence and cat (room 49's 506 used with 350 by bits 16 and 217, 507 with the squeaky toy by 218, 508 carried) in the catalog");
	// (From 0536) Day of the Tentacle's human show's judging (room 55) in the
	// catalog and its map: room 55 a place, by room 54's 565 and back by its
	// 581; arrived at by 222 at 54; the judges' talk (579's Talk) by
	// kWorldBitsValue + 44 (bits 26, 27, 84, 81, 82 and 83) and 224, begun
	// with 222 at 54, giving 577; global script 82 a cut-away; 577 and 576
	// carried late; 457 pushed by bit 196 too; bits 81 to 83, 143 to 145, 154
	// and 196 kept, none at the start; export version 67.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int dott = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "tentacle")) dott = g;
		assert(dott >= 0 && worldExportVersion("tentacle") >= 67);
		for (int var : {0x8000 + 81, 0x8000 + 82, 0x8000 + 83, 0x8000 + 143, 0x8000 + 144, 0x8000 + 145, 0x8000 + 154, 0x8000 + 196})
			assert(worldKeptValue(dott, var) && !worldKeptStart(dott, var));
		assert(worldRoomKind(dott, 55) == kWorldScene);
		const WorldLink *in = worldLinkFrom(dott, 54, 565), *out = worldLinkFrom(dott, 55, 581);
		assert(in && in->target == 55 && !in->arrival && out && out->target == 54 && !out->arrival);
		const int judged = kWorldBitsValue + 44;
		const WorldValueBits *b = worldValueBits(dott, judged);
		assert(b && b->vars[0] == 0x8000 + 26 && b->vars[1] == 0x8000 + 27 && b->vars[2] == 0x8000 + 84 && b->vars[3] == 0x8000 + 81 && b->vars[4] == 0x8000 + 82 && b->vars[5] == 0x8000 + 83);
		int values = 0;
		for (short v : b->values) values += v == 6 || v == 7 || v == 15 || v == 23 || v == 31 || v == 39 || v == 47 || v == 55;
		assert(values == 8);
		for (int n = 16; n < 44; ++n) assert(!worldValueBits(dott, kWorldBitsValue + n)); // (rows other patches of this round fill)
		int talks = 0;
		for (const WorldTalk &t : kWorldTalks)
			if (t.game == dott && t.room == 55) {
				assert(t.object == 579 && t.kind == kWorldVerbTalk && t.reads == judged && t.gives == 577 && t.also[0] == 224 && !t.also[1]);
				++talks;
			}
		assert(talks == 1);
		const WorldTalkBegin *begin = worldTalkBegin(dott, 55, 579);
		assert(begin && begin->var == 222 && begin->value == 54);
		assert(worldTalkCutAway(dott, 82) && worldTalkCutAway(dott, 19));
		int late = 0;
		for (const WorldLateCarried &l : kWorldLateCarried) late += l.game == dott && (l.thing == 577 || l.thing == 576);
		assert(late == 2);
		const WorldValueArrival *judges = worldValueArrival(dott, 55);
		assert(judges && judges->var == 222 && judges->first == 54 && judges->last == 54 && !judges->also);
		int arrivals = 0;
		for (const WorldValueArrival &w : kWorldValueArrivals) arrivals += w.game == dott && w.room == 55;
		assert(arrivals == 1 && worldArrivalLetGo(dott, 55) && !worldArrivalLetGo(dott, 56)); // (from 0610 its table's count by the lobby's check)
		int pushed = 0;
		for (const WorldValueReader &v : kWorldValueReaders) pushed += v.game == dott && v.room == 45 && v.object == 457 && v.kind == kWorldVerbPush && v.reads == 0x8000 + 25 && worldValueAlso(v) == 0x8000 + 196;
		assert(pushed == 1);
		for (const WorldValueReader &v : kWorldValueReaders) assert(v.game != dott || v.room != 55);
	}
	std::puts("PASS: from 0536 Day of the Tentacle's human show's judging (room 55 by room 54's 565, the judges by 222 at 54, their talk by bits 26, 27, 84 and 81 to 83 and 224, global script 82 won: room 45, 577 and 576) in the catalog");
	// (From 0610) Day of the Tentacle's lobby's guard in the finale (room 31)
	// in the catalog: kWorldLobbyBits (kWorldBitsValue + 64, provisional)
	// a row of its by bits 186, 357 and 185 at 1, 3, 5 and 7, and no other
	// row of its game at that index; 262 Walk, Open and Close, 261 Walk and
	// 264 Open and Close read by it, no `also`, and nothing else reads it;
	// room 31's entry live; its arrival by 186 while 357 is clear (its `also`
	// at 0), at 260, its place's only row, none by 357; the 15 s answer clocks
	// of local script 203 by 262, 261 and 264, local, alone of their kind;
	// the place clock's three seconds kept; the guard (costume 301) shown
	// by 186 unless 357; bit 357 a thing's owner (the ball, 423, from 15) in
	// the export (kWorldValueOwners); export version 68 (provisional).
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int dott = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "tentacle")) dott = g;
		assert(dott >= 0 && worldExportVersion("tentacle") >= 68);
		const int finale = 0x8000 + 186, taken = 0x8000 + 357, small = 0x8000 + 185;
		assert(kWorldLobbyBits == kWorldBitsValue + 64 && kWorldLobbyBits + 1 <= kWorldAlsoCarried);
		const WorldValueBits *lobby = worldValueBits(dott, kWorldLobbyBits);
		assert(lobby && lobby->vars[0] == finale && lobby->vars[1] == taken && lobby->vars[2] == small && !lobby->vars[3] && !worldKeptValue(dott, kWorldLobbyBits));
		const short want[] = {1, 3, 5, 7};
		for (int k = 0; k < kWorldBitsValues; ++k) assert(lobby->values[k] == (k < 4 ? want[k] : 0));
		for (int v : {finale, taken, small}) assert(worldKeptValue(dott, v) && !worldKeptStart(dott, v));
		int reads = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.reads != kWorldLobbyBits) continue;
			assert(v.game == dott && v.room == 31 && !v.with && !v.need && !worldValueAlso(v) && !v.bare && !v.powered && !v.later && !v.kids && !v.marks);
			assert((v.object == 262 && (v.kind == kWorldVerbWalk || v.kind == kWorldVerbOpen || v.kind == kWorldVerbClose)) || (v.object == 261 && v.kind == kWorldVerbWalk) ||
				(v.object == 264 && (v.kind == kWorldVerbOpen || v.kind == kWorldVerbClose)));
			++reads;
		}
		assert(reads == 6);
		assert(worldLiveEntry(dott, 31) && worldLiveEntry(dott, 29) && !worldLiveEntry(dott, 30) && !worldLiveEntry(dott, 41));
		const WorldValueArrival *there = nullptr;
		int at31 = 0;
		for (const WorldValueArrival &w : kWorldValueArrivals) {
			if (w.game != dott || w.room != 31) continue;
			++at31;
			assert(w.var != taken && w.var != kWorldLobbyBits);
			if (w.var == finale) there = &w;
		}
		assert(there && at31 >= 1 && worldValueArrival(dott, 31) == there);
		assert(there->first == 1 && there->last == 1 && there->also == taken && !there->alsoValue && there->at == 260 && !there->need && !there->wade && !there->drawn && !worldArrivalNeed(*there));
		const WorldValueClock *place = worldValueClockIn(dott, 31);
		assert(place && place->script == 203 && place->ticks == 3 * 60 && !worldValueClockLocal(*place));
		for (int door : {262, 261, 264}) {
			const WorldValueClock *after = worldValueClockAfter(dott, 31, door, 0);
			assert(after && after->var == small && after->script == 203 && after->ticks == 15 * 60 && !after->also && worldValueClockLocal(*after));
		}
		assert(!worldValueClockAfter(dott, 31, 263, 0) && !worldValueClockAfter(dott, 31, 260, 0) && !worldValueClockLocal(*worldValueClockAfter(dott, 29, 240, 423)));
		for (const WorldValueClock &c : kWorldValueClocks) assert(!worldValueClockLocal(c) || (c.game == dott && c.room == 31 && c.object && !c.with));
		// (Its rows by their index, worldValueClockIndex (0680's), as the new engine
		// keeps them: the same row as by worldValueClockAfter.)
		for (int door : {262, 261, 264}) {
			const int row = worldValueClockIndex(worldValueClockAfter(dott, 31, door, 0));
			assert(row >= 0 && row < (int)(sizeof(kWorldValueClocks) / sizeof(kWorldValueClocks[0])) && kWorldValueClocks[row].object == door && kWorldValueClocks[row].ticks == 15 * 60);
		}
		const int labRow = worldValueClockIndex(worldValueClockAfter(dott, 29, 240, 423));
		assert(labRow >= 0 && kWorldValueClocks[labRow].script == 34 && worldValueClockIndex(worldValueClockAfter(dott, 31, 263, 0)) == -1 && worldValueClockIndex(nullptr) == -1);
		int guards = 0;
		for (const WorldCastWhile &w : kWorldCastWhiles) if (w.game == dott && w.room == 31) { assert(w.costume == 301 && w.var == finale && w.unless == taken); ++guards; }
		assert(guards == 1);
		// (Room 31 left as without an arrival once none applies: what the guard's
		// arrival made touchable, 271, not kept so: a place of 0536's
		// kWorldArrivalLetGos, with the judging's room.)
		assert(worldArrivalLetGo(dott, 31) && !worldArrivalLetGo(dott, 30) && !worldArrivalLetGo(dott + 1, 31));
		assert(sizeof(kWorldArrivalLetGos) / sizeof(kWorldArrivalLetGos[0]) >= 2 && worldArrivalLetGo(dott, 55)); // (from 0613 room 54 too: see below)
		for (const WorldArrivalLetGo &w : kWorldArrivalLetGos) { bool arrived = false; for (const WorldValueArrival &a2 : kWorldValueArrivals) arrived = arrived || (a2.game == w.game && a2.room == w.room); assert(arrived); }
		const WorldValueOwner *ball = worldValueOwner(dott, taken);
		assert(ball && ball->object == 423 && ball->owner == 15 && !worldValueOwner(dott, finale) && !worldValueOwner(dott + 1, taken));
		for (const WorldValueOwner &o : kWorldValueOwners) assert(o.game >= 0 && o.game < games && worldKeptValue(o.game, o.var) && o.object > 0);
	}
	std::puts("PASS: from 0610 Day of the Tentacle's lobby's guard in the finale (room 31: kWorldLobbyBits by bits 186, 357 and 185; its doors read by it, its entry live, its arrivals, the 15 s clocks of local script 203, the guard's cast, the ball's owner by bit 357, the lobby left plain without them) in the catalog");
	// (From 0611 Day of the Tentacle's finale doors and stairs, refused while
	// Bernard is small: seven readers by bit 185 alone (31's 263 Open and
	// Close and 260 Walk, 41's 415 and 32's 273 Open and Close),
	// no `with`, no `also`; none on room 30's 247 (out of reach in each run); the lobby's own (262, 261, 264) still by
	// kWorldLobbyBits, not by 185; the stairs not read by 186; export
	// version 69 (provisional).)
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int dott = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "tentacle")) dott = g;
		assert(dott >= 0 && worldExportVersion("tentacle") >= 69);
		const int small = 0x8000 + 185;
		struct Want { int room, object, kind; bool seen; } want[] = {
			{31, 263, kWorldVerbOpen, false}, {31, 263, kWorldVerbClose, false}, {31, 260, kWorldVerbWalk, false},
			{41, 415, kWorldVerbOpen, false},
			{41, 415, kWorldVerbClose, false}, {32, 273, kWorldVerbOpen, false}, {32, 273, kWorldVerbClose, false}};
		int reads = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != dott) continue;
			const bool door = (v.room == 31 && (v.object == 263 || v.object == 260)) || (v.room == 30 && v.object == 247) || (v.room == 41 && v.object == 415) || (v.room == 32 && v.object == 273);
			if (!door) continue;
			if (v.object == 260) assert(v.reads != 0x8000 + 186);
			if (v.reads != small) continue;
			assert(!v.with && !v.need && !worldValueAlso(v) && !v.bare && !v.powered && !v.later && !v.kids && !v.marks);
			bool found = false;
			for (Want &w : want) if (w.room == v.room && w.object == v.object && w.kind == v.kind) { assert(!w.seen); w.seen = found = true; }
			assert(found);
			++reads;
		}
		assert(reads == 7);
		for (const Want &w : want) assert(w.seen);
		for (const WorldValueReader &v : kWorldValueReaders)
			if (v.game == dott && v.room == 31 && (v.object == 262 || v.object == 261 || v.object == 264)) assert(v.reads == kWorldLobbyBits);
	}
	std::puts("PASS: from 0611 Day of the Tentacle's finale doors and stairs refused while Bernard is small (seven readers by bit 185: rooms 31, 41 and 32) in the catalog");
	// (From 0612 Day of the Tentacle's finale talk and its end: the Purple
	// Tentacle's talk (room 29, 241) by bit 204, its `also` bits 209, 210 and
	// 211, each kept at 1 with bit 260, none at the start; 241 revealed; the
	// lab's game end (global 38) beside the Last Crusade's Berlin; one final
	// row, keyed by its talk's thing (not Dr. Fred's, 222, in the same room),
	// its script its room's game end, its `sets` and `clears` kept values,
	// its end value kWorldEndTapValue + its game, past every other pseudo
	// value's range; export version 70 (provisional).)
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int dott = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "tentacle")) dott = g;
		assert(dott >= 0 && worldExportVersion("tentacle") >= 70);
		int talks = 0;
		for (const WorldTalk &t : kWorldTalks) {
			if (t.game != dott || t.room != 29 || t.object != 241) continue;
			assert(t.kind == kWorldVerbTalk && !t.costume && t.reads == 0x8000 + 204 && !t.gives && t.also[0] == 0x8000 + 209 && t.also[1] == 0x8000 + 210 && t.also[2] == 0x8000 + 211 && !t.also[3]);
			++talks;
		}
		assert(talks == 1);
		for (int v : {0x8000 + 209, 0x8000 + 210, 0x8000 + 211, 0x8000 + 260}) assert(worldKeptValue(dott, v) && !worldKeptStart(dott, v) && worldKeptValueAs(dott, v, 1) == 1);
		bool revealed = false;
		for (const WorldValueRevealed &r : kWorldValueRevealeds) revealed = revealed || (r.game == dott && r.room == 29 && r.object == 241);
		assert(revealed);
		const WorldTalkGameEnd *lab = worldTalkGameEnd(dott, 29);
		assert(lab && lab->script == 38);
		assert((int)(sizeof(kWorldTalkFinals) / sizeof(kWorldTalkFinals[0])) == 1);
		for (const WorldTalkFinal &f : kWorldTalkFinals) {
			const WorldTalkGameEnd *e = worldTalkGameEnd(f.game, f.room);
			assert(f.game >= 0 && f.game < games && e && e->script == f.script && f.object > 0 && worldKeptValue(f.game, f.sets) && worldKeptValue(f.game, f.clears) && f.sets != f.clears && f.to > 0);
			assert(f.ends == kWorldEndTapValue + f.game && !worldKeptValue(f.game, f.ends));
			int rows = 0;
			for (const WorldTalk &t : kWorldTalks) rows += t.game == f.game && t.room == f.room && t.object == f.object;
			assert(rows == 1);
		}
		const WorldTalkFinal *fin = worldTalkFinal(dott, 29, 241);
		assert(fin && fin->script == 38 && fin->sets == 0x8000 + 260 && fin->clears == 0x8000 + 185 && fin->to == 34 && worldTalkFinalRow(dott, 29, 241) == 0);
		assert(!worldTalkFinal(dott, 29, 222) && worldTalkFinalRow(dott, 29, 222) == -1 && !worldTalkFinal(dott + 1, 29, 241));
		assert(kWorldEndTapValue > kWorldBitsValue + (int)(sizeof(kWorldValueBits) / sizeof(kWorldValueBits[0])) && kWorldEndTapValue > kWorldSessionValue + 0x100 && kWorldEndTapValue + 0xFF < kWorldAlsoCarried && kWorldEndTapValue + 0xFF < kWorldCarriedValue); // (0x5C00 to 0x5CFF: no other value's)
	}
	std::puts("PASS: from 0612 Day of the Tentacle's finale talk with the Purple Tentacle and the end (room 29, 241: bits 209, 210, 211 and 260 kept, global 38 the lab's game end, kWorldTalkFinals by its thing, the end value) in the catalog");
	// (From 0613) Day of the Tentacle's backstage (room 54) a place of
	// kWorldArrivalLetGos: its arrivals (by 222 at 54, and with bit 26) let go
	// once none is so, the judging won (222 at 0); the table's three rows.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int dott = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "tentacle")) dott = g;
		assert(dott >= 0 && worldArrivalLetGo(dott, 54) && worldArrivalLetGo(dott, 55) && worldArrivalLetGo(dott, 31) && !worldArrivalLetGo(dott, 53));
		assert(sizeof(kWorldArrivalLetGos) / sizeof(kWorldArrivalLetGos[0]) == 3);
		int at54 = 0;
		for (const WorldValueArrival &w : kWorldValueArrivals) if (w.game == dott && w.room == 54) { assert(w.var == 222 || w.also == 222); ++at54; }
		assert(at54 == 2);
	}
	std::puts("PASS: from 0613 Day of the Tentacle's backstage (room 54) letting go its arrivals once the judging is won, kWorldArrivalLetGos");
	// (From 0359) The antique dealer's talk by the figurehead carried (a row
	// of kWorldCarriedValues) and bit 178 (kept, left by 519 looked at or
	// picked up), giving his piece; the dog used on room 62's maps by bit 43;
	// the dealer's piece and the dog's given to Wally as the skeleton's; the
	// dog and its piece carried late.
	{
		using namespace WorldCatalog;
		const WorldCarriedValue *figurehead = worldCarriedValue(1, kWorldCarriedValue + 5);
		assert(figurehead && figurehead->things[0] == 704 && figurehead->rooms[0] == 66 && !figurehead->things[1]);
		const WorldTalk *dealer = nullptr;
		for (const WorldTalk &t : kWorldTalks) if (t.game == 1 && t.room == 48 && t.object == 545 && t.kind == kWorldVerbTalk) dealer = &t;
		assert(dealer && dealer->gives == 519 && dealer->reads == 0x8000 + 178 && dealer->also[0] == kWorldCarriedValue + 5 && worldKeptValue(1, 0x8000 + 178));
		int wally = 0, dog = 0, looked = 0, late = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			wally += v.game == 1 && v.room == 8 && v.object == 65 && v.kind == kWorldVerbGive && v.reads == kWorldCarriedValue + 4;
			dog += v.game == 1 && v.room == 62 && v.object == 698 && v.kind == kWorldVerbUse && v.with == 600 && v.reads == 0x8000 + 43;
			looked += v.game == 1 && v.room == 48 && v.object == 519 && !v.with && v.reads == 0x8000 + 178;
		}
		for (const WorldLateCarried &l : kWorldLateCarried) late += l.game == 1 && (l.thing == 700 || l.thing == 600);
		assert(wally == 4 && dog == 1 && looked == 2 && late == 2 && worldKeptValue(1, 0x8000 + 43) && worldKeptValue(1, 0x8000 + 55) && worldExportVersion("monkey2") >= 45); // (from 0383 4: Rapp Scallion's too)
	}
	std::puts("PASS: from 0359 the antique dealer's and the dog's pieces of the map in the catalog");
	// (From 0363) The gate's arrival talk (room 53) by room 55's 613 carried,
	// its spot past y 112; bit 210 kept, the gardener (costume 18) gone by
	// it, the dog picked up by it.
	{
		using namespace WorldCatalog;
		const WorldCarriedValue *decoy = worldCarriedValue(1, kWorldCarriedValue + 6);
		const WorldTalk *gate = worldArrivalTalkRow(1, 53);
		assert(decoy && decoy->things[0] == 613 && decoy->rooms[0] == 55 && gate && gate->reads == kWorldCarriedValue + 6 && !gate->also[0]);
		assert(worldArrivalSpot(1, 53) && worldArrivalSpot(1, 53)->y > 112 && worldKeptValue(1, 0x8000 + 210) && worldExportVersion("monkey2") >= 46);
		int gone = 0, dog = 0;
		for (const WorldCastGone &c : kWorldCastGones) gone += c.game == 1 && c.costume == 18 && c.var == 0x8000 + 210;
		for (const WorldValueReader &v : kWorldValueReaders) dog += v.game == 1 && v.room == 53 && v.object == 600 && v.kind == kWorldVerbPickUp && !v.with && v.reads == 0x8000 + 210;
		assert(gone == 1 && dog == 1);
	}
	std::puts("PASS: from 0363 the gate's talk by 613 carried, the gardener gone, the dog picked up, in the catalog");
	// (From 0380) Elaine's piece of the map blown out of the mansion's garden
	// (room 53): a chase that ends by leaving its place (kWorldChases'
	// `goes`), by bit 40 kept, caught by 41, through its way out (598) into
	// room 52; the view down from the tree (room 59) by 42 while 43 is clear
	// (kWorldValueArrivals' `also` at 0); 663's verb 20 there
	// (kWorldVerbOwn, kWorldOwnVerbs) by 42, global script 46's cut-scene on
	// to room 58 (kWorldComesBacks), leaving 43.
	{
		using namespace WorldCatalog;
		const WorldChase *blown = nullptr;
		for (const WorldChase &w : kWorldChases) if (w.game == 1 && w.goes) { assert(!blown); blown = &w; }
		assert(blown && blown->room == 53 && blown->thing == 598 && blown->goes == 52 && blown->costume == 11 && blown->reads == 0x8000 + 40 && blown->caught == 0x8000 + 41 && blown->gone == 0x8000 + 43);
		assert(blown->x < 70 && worldKeptValue(1, 0x8000 + 42) && worldExportVersion("monkey2") >= 47);
		const WorldValueArrival *view = worldValueArrival(1, 59);
		assert(view && view->var == 0x8000 + 42 && view->first == 1 && view->also == 0x8000 + 43 && !view->alsoValue);
		// (An `also` at 0 is only this way: no other row's, but from 0424 Day of
		// the Tentacle's lab's second, by its own need: see 0424's below. From 0452 The Dig's
		// crystal cave too, by bit 118 while Maggie is not taken. From 0465 Fate of
		// Atlantis's ice cave too, by its beads while bit 186 is clear. From 0535
		// Day of the Tentacle's yard too, by bit 16 while 218 is 0. From 0610 Day of the
		// Tentacle's lobby by bit 186 while bit 357 is clear.)
		const WorldValueArrival *cave = worldValueArrival(8, 105);
		assert(cave && cave->also == kWorldClassValue + 53);
		for (const WorldValueArrival &a : kWorldValueArrivals) assert(!a.also || a.alsoValue || &a == view || (a.room == 29 && sameId(kWorldGames[a.game].gameid, "tentacle") && worldArrivalNeed(a) == a.also) || (a.room == 47 && sameId(kWorldGames[a.game].gameid, "loom") && worldArrivalNeed(a) == a.also) || &a == cave || &a == worldValueArrival(4, 26) || (a.room == 49 && sameId(kWorldGames[a.game].gameid, "tentacle") && a.var == 0x8000 + 16 && a.also == 218) ||
			(a.room == 31 && sameId(kWorldGames[a.game].gameid, "tentacle") && a.var == 0x8000 + 186 && a.also == 0x8000 + 357)); // (from 0610 the lobby's guard while the ball lies in room 41)
		assert(worldVerbAnswerKind(kWorldVerbOwn) == 0 && kWorldVerbOwn > kWorldVerbNote && kWorldVerbOwn < kWorldVerbDraft);
		int own = 0, ownVerbs = 0, bird = 0;
		for (const WorldOwnVerb &o : kWorldOwnVerbs) ownVerbs += o.kind == kWorldVerbOwn ? (o.game == 1 && o.verb == 20 ? 1 : 100) : 0;
		for (const WorldVerb &v : kWorldVerbs) assert(v.kind != kWorldVerbOwn);
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.kind != kWorldVerbOwn) continue;
			bool listed = false;
			for (const WorldOwnVerb &o : kWorldOwnVerbs) listed = listed || (o.game == v.game && o.kind == kWorldVerbOwn);
			assert(listed && !v.with);
			own += v.game == 1 && v.room == 59 && v.object == 663 && v.reads == 0x8000 + 42;
		}
		for (const WorldComesBack &c : kWorldComesBacks) bird += c.game == 1 && c.script == 46 && c.var == 0x8000 + 43 && c.value == 1 && c.to == 58;
		assert(own == 1 && ownVerbs == 1 && bird == 1);
	}
	std::puts("PASS: from 0380 Elaine's piece blown out of the garden, a chase that leaves, and taken by the bird by verb 20, in the catalog");
	// (From 0381) Elaine's talk (room 56): an arrival talk by bit 210 begun
	// only while 40 is clear (kWorldTalkBegins), its choices drawn at random
	// (kWorldTalkDrawsTable: told apart by its score, variable 311; its music,
	// local script 208, not the talk's). A row of that table is a talk's, its
	// score a variable (not a bit), its loop a script.
	{
		using namespace WorldCatalog;
		int drawn = 0;
		for (const WorldTalkDraws &d : kWorldTalkDrawsTable) {
			bool talked = false;
			for (const WorldTalk &t : kWorldTalks) talked = talked || (t.game == d.game && t.room == d.room && t.object == d.object);
			assert(talked && d.score > 0 && d.score < 0x8000 && d.loop > 0 && worldTalkDraws(d.game, d.room, d.object) == &d);
			++drawn;
		}
		const WorldTalk *elaine = worldArrivalTalkRow(1, 56);
		const WorldTalkBegin *begins = worldTalkBegin(1, 56, kWorldArrivalAnswer);
		assert(drawn == 1 && elaine && elaine->reads == 0x8000 + 210 && !elaine->gives && worldKeptValue(1, 0x8000 + 210) && worldKeptValue(1, 0x8000 + 40));
		assert(begins && begins->var == 0x8000 + 40 && begins->value == 0 && !begins->x && !begins->y);
		const WorldTalkDraws *d = worldTalkDraws(1, 56, kWorldArrivalAnswer);
		assert(d && d->score == 311 && d->loop == 208 && !worldTalkDraws(1, 53, kWorldArrivalAnswer) && worldExportVersion("monkey2") >= 48);
	}
	std::puts("PASS: from 0381 Elaine's talk, an arrival talk of choices drawn at random, in the catalog");
	// (From 0382) The scenes no place shows (kWorldAnswerScenes): each a scene
	// of its game no room or door of its map has, entered by an answer's way
	// alone; Monkey Island 2's fishing contest (room 28, the one played in
	// costume 105 there) and Rapp Scallion's coffin (room 19, in costume 0).
	// The contest's ways (Walk on room 27's 260 and 261, on its 270: rows of
	// kWorldValueReaders reading nothing), the fisherman's talk by bit 38
	// (kWorldTalks), his class 5 with it (kWorldValueClasses, checked by the
	// talks export: worldTalkSets) and the fish given to him by 38.
	{
		using namespace WorldCatalog;
		int scenes = 0;
		for (const WorldAnswerScene &a : kWorldAnswerScenes) {
			const WorldMap *map = worldMap(a.game);
			assert(map && worldAnswerScene(a.game, a.room) == &a && worldRoomKind(a.game, a.room) == kWorldScene && a.costume >= kWorldSceneUnseen); // (from 0540 kWorldSceneUnseen)
			for (int i = 0; i < map->roomCount; ++i) assert(map->rooms[i].room != a.room);
			for (int i = 0; i < map->linkCount; ++i) assert(map->links[i].room != a.room && map->links[i].target != a.room);
			++scenes;
		}
		assert(scenes == 3 /* (from 0540 Sam & Max's room 50) */ && worldAnswerScene(1, 28)->costume == 105 && worldAnswerScene(1, 19)->costume == 0 && !worldAnswerScene(1, 27) && worldRoomKind(1, 27) == kWorldScene);
		int ways = 0, given = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != 1 || (v.room != 27 && v.room != 28)) continue;
			if (v.kind == kWorldVerbWalk && v.room == 27 && (v.object == 257 || v.object == 262 || v.object == 264)) { assert(v.reads == 0x8000 + 372); continue; } // (from 0456 the postman's: see its case)
			if (v.kind == kWorldVerbWalk) { assert(!v.with && !v.need && !v.reads && ((v.room == 27 && (v.object == 260 || v.object == 261)) || (v.room == 28 && v.object == 270))); ++ways; }
			if (v.kind == kWorldVerbGive) { assert(v.room == 28 && v.object == 266 && v.with == 657 && v.reads == 0x8000 + 38); ++given; }
		}
		assert(ways == 3 && given == 1);
		int talked = 0, classed = 0;
		for (const WorldTalk &t : kWorldTalks) talked += t.game == 1 && t.room == 28 && t.object == 266 && t.kind == kWorldVerbTalk && t.reads == 0x8000 + 38 && !t.gives;
		for (const WorldValueClass &c : kWorldValueClasses) classed += c.game == 1 && c.var == 0x8000 + 38 && c.value == 1 && c.room == 28 && c.object == 266 && c.cls == 5 && c.set;
		assert(talked == 1 && classed == 1 && worldKeptValue(1, 0x8000 + 38) && worldTalkSets(1, 0x8000 + 38) && !worldTalkSets(1, 0x8000 + 37) && !worldTalkSets(1, 0));
		for (const WorldValueClass &c : kWorldValueClasses) assert(c.game != 0 || !worldTalkSets(c.game, c.var)); // (Monkey Island's jail's, its things export's to check)
		// (The pole won (269, carried late) used on 663 in the view down from
		// the tree by bit 42, beside 0380's row of its verb 20.)
		int poles = 0, owns = 0, late = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			poles += v.game == 1 && v.room == 59 && v.object == 663 && v.kind == kWorldVerbUse && v.with == 269 && v.reads == 0x8000 + 42 && !v.need;
			owns += v.game == 1 && v.room == 59 && v.object == 663 && v.kind == kWorldVerbOwn && !v.with && v.reads == 0x8000 + 42;
		}
		for (const WorldLateCarried &l : kWorldLateCarried) late += l.game == 1 && l.thing == 269;
		assert(poles == 1 && owns == 1 && late == 1 && worldComesBack(1, 46));
		assert(worldExportVersion("monkey2") >= 49);
	}
	std::puts("PASS: from 0382 the scenes no place shows, the fishing contest and its pole on Elaine's piece in the tree, in the catalog");
	// (From 0383) Rapp Scallion's coffin (room 19): its ways out through
	// global script 98 (kWorldGoesOn, of one thing: the ashes and the lid),
	// its tap on nothing out (kWorldTapOuts, a scene no place shows only);
	// his talk begun by a script (kWorldScriptTalks' row, 99 with 555 set:
	// kWorldTalkBegins), by the Ashes-2-Go used on his ashes (kWorldTalkUses,
	// its row of kWorldValueReaders by 366, global 99 a comes-back row to 19),
	// reading his key carried, his stove and his shack (kWorldEntryValues),
	// its count 534 (kWorldTalkCounts); his stove's row; his piece given to
	// Wally as the other three.
	{
		using namespace WorldCatalog;
		for (int id : {191, 192, 193, 195, 196}) assert(worldGoesOn(1, 19, id, 0) && worldGoesOnAny(1, 19, id));
		assert(!worldGoesOnAny(1, 19, 194) && !worldGoesOnAny(1, 19, 197) && !worldGoesOn(1, 19, 191, 229) && worldGoesOn(8, 15, 121, 137));
		for (const WorldTapOut &t : kWorldTapOuts) assert(worldAnswerScene(t.game, t.room) && worldTapOut(t.game, t.room));
		assert(worldTapOut(1, 19) && !worldTapOut(1, 18) && !worldTapOut(1, 28));
		const WorldTalkUse *use = worldTalkUse(1, 19, 191, kWorldVerbUse, 229);
		assert(use && !worldTalkUse(1, 19, 191, kWorldVerbUse, 190) && !worldTalkUse(1, 18, 191, kWorldVerbUse, 229));
		const WorldScriptTalk *s = worldScriptTalk(1, use->talk);
		assert(s && s->who == 7 && s->scripts[0] == 99 && s->at[0] == 0 && worldScriptTalkScript(*s, 0) == 99 && s->ends == 0x8000 + 366 && !worldScriptTalk(3, use->talk) && worldScriptTalk(3, kWorldScriptTalk + 0));
		const WorldTalk *row = worldScriptTalkRow(1, use->talk);
		assert(row && row->room == 19 && row->kind == kWorldVerbWalk && !row->reads && row->gives == 200 && row->also[1] == 0x8000 + 518 && row->also[2] == 0x8000 + 560);
		const WorldCarriedValue *key = worldCarriedValue(1, row->also[0]);
		assert(key && key->things[0] == 198 && key->rooms[0] == 19 && !key->things[1] && worldCarriedRoom(1, 198) == 19);
		const WorldTalkBegin *begins = worldTalkBegin(1, 19, use->talk);
		assert(begins && begins->var == 0x8000 + 555 && begins->value == 1);
		const WorldComesBack *back = worldComesBack(1, 99);
		assert(back && back->var == 0x8000 + 555 && back->value == 1 && back->to == 19);
		for (int v : {0x8000 + 555, 0x8000 + 366, 0x8000 + 518, 0x8000 + 560}) assert(worldKeptValue(1, v));
		assert(worldKeptStart(1, 0x8000 + 518) == 1 && !worldKeptStart(1, 0x8000 + 560));
		assert(worldTalkCounted(1, 534, 3) == 3 && worldTalkCounted(1, 534, 6) == worldTalkCounted(1, 534, 40) && worldTalkCounted(1, 533, 40) == 40);
		int ashes = 0, stove = 0, wally = 0, entered = 0, late = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			ashes += v.game == 1 && v.room == 19 && v.object == 191 && v.kind == kWorldVerbUse && v.with == 229 && v.reads == 0x8000 + 366;
			stove += v.game == 1 && v.room == 6 && v.object == 31 && v.kind == kWorldVerbPush && !v.with && v.reads == 0x8000 + 518;
			wally += v.game == 1 && v.room == 8 && v.object == 65 && v.kind == kWorldVerbGive && v.reads == kWorldCarriedValue + 4 && (v.with == 424 || v.with == 519 || v.with == 700 || v.with == 200);
		}
		for (const WorldEntryValue &e : kWorldEntryValues) entered += e.game == 1 && e.room == 6 && e.var == 0x8000 + 560 && e.value == 1;
		for (const WorldLateCarried &l : kWorldLateCarried) late += l.game == 1 && (l.thing == 229 || l.thing == 198 || l.thing == 200);
		const WorldCarriedValue *four = worldCarriedValue(1, kWorldCarriedValue + 4);
		assert(ashes == 1 && stove == 1 && wally == 4 && entered == 1 && late == 3 && four && four->things[3] == 200);
		assert(worldExportVersion("monkey2") >= 50);
	}
	std::puts("PASS: from 0383 the ways out of Rapp Scallion's coffin, his talk and his piece, in the catalog");
	// (From 0384) The voodoo lady's talk by her jar picked up (room 21, 219):
	// by bit 550 (its first pick up only), his ashes (190, filed in room 18 as
	// global script 98 hands them over) and a book of the library (302, room
	// 30) carried, kWorldCarriedValues, and her arrival's 509, 341 and 259;
	// begun with 62 set and the book numbered as her recipes' (334 at 150),
	// kWorldTalkBegins; giving the Ashes-2-Go (229, carried late); the values
	// it leaves kept; her shop's talks given back to its game's verb script
	// (4, kWorldPlaceVerbs).
	{
		using namespace WorldCatalog;
		const WorldTalk *jar = nullptr;
		int jars = 0;
		for (const WorldTalk &t : kWorldTalks) if (t.game == 1 && t.room == 21 && t.object == 219) { jar = &t; ++jars; }
		assert(jars == 1 && jar->kind == kWorldVerbPickUp && !jar->costume && jar->reads == 0x8000 + 550 && jar->gives == 229 && worldKeptValue(1, jar->reads));
		const WorldCarriedValue *ashes = worldCarriedValue(1, jar->also[0]), *book = worldCarriedValue(1, jar->also[1]);
		assert(ashes && ashes->things[0] == 190 && ashes->rooms[0] == 18 && !ashes->things[1] && worldCarriedRoom(1, 190) == 18);
		assert(book && book->things[0] == 302 && book->rooms[0] == 30 && !book->things[1] && worldCarriedRoom(1, 302) == 30);
		assert(jar->also[0] == kWorldCarriedValue + 8 && jar->also[1] == kWorldCarriedValue + 9 && jar->also[2] == 0x8000 + 509 && jar->also[3] == 0x8000 + 341 && jar->also[4] == 0x8000 + 259 && !jar->also[5]);
		const WorldTalk *arrival = worldArrivalTalkRow(1, 21);
		for (int k = 2; k < 5; ++k) {
			bool hers = false;
			for (int a = 0; a < kWorldTalkAlso; ++a) hers = hers || arrival->also[a] == jar->also[k];
			assert(hers && worldKeptValue(1, jar->also[k]));
		}
		int met = 0, numbered = 0;
		for (const WorldTalkBegin &b : kWorldTalkBegins) {
			met += b.game == 1 && b.room == 21 && b.object == 219 && b.var == 0x8000 + 62 && b.value == 1;
			numbered += b.game == 1 && b.room == 21 && b.object == 219 && b.var == 334 && b.value == 150;
		}
		assert(met == 1 && numbered == 1 && worldKeptValue(1, 0x8000 + 62) && worldKeptValue(1, 334) && !worldTalkBegin(1, 21, kWorldArrivalAnswer)); // (from 0406 334 kept: the librarian's talk leaves it)
		for (int v : {0x8000 + 550, 0x8000 + 549, 0x8000 + 554, 0x8000 + 551}) assert(worldKeptValue(1, v) && !worldKeptStart(1, v));
		int late = 0;
		for (const WorldLateCarried &l : kWorldLateCarried) late += l.game == 1 && l.thing == 229;
		assert(late == 1 && worldPlaceVerbs(1, 21) == 4 && worldPlaceVerbs(5, 29) == 207 && worldPlaceVerbs(1, 19) < 0);
		assert(worldExportVersion("monkey2") >= 51);
	}
	std::puts("PASS: from 0384 the voodoo lady's talk by her jar, giving the Ashes-2-Go, in the catalog");
	// (From 0406) The librarian's talk (room 30, 296: Talk, her costume 8):
	// read by the newest card written down at the card catalog (333, kept at
	// her recipes' number, 150), giving book 302 (the book the voodoo lady's
	// talk by her jar reads, as of room 30), leaving 334 (kept at 150, the
	// value that talk is begun by); no other talk of room 30 (from 0407 but
	// the card catalog's, 301: see below); Monkey Island 2 at version 52.
	{
		using namespace WorldCatalog;
		const WorldTalk *her = nullptr;
		int rows = 0;
		for (const WorldTalk &t : kWorldTalks) if (t.game == 1 && t.room == 30 && t.object != 301) { her = &t; ++rows; }
		assert(rows == 1 && her->object == 296 && her->kind == kWorldVerbTalk && her->costume == 8 && her->reads == 333 && her->gives == 302);
		for (int a = 0; a < kWorldTalkAlso; ++a) assert(!her->also[a]);
		const WorldKeptValue *card = nullptr, *out = nullptr;
		for (const WorldKeptValue &k : kWorldKeptValues) { if (k.game == 1 && k.var == 333) card = &k; if (k.game == 1 && k.var == 334) out = &k; }
		assert(card && card->values[0] == 150 && !card->values[1] && out && out->values[0] == 150 && out->values[1] == 192 && out->values[2] == 147 && !out->values[3]); // (from 0420 334 at 192 too: Big Whoop's book; from 0436 at 147, Governor Phatt's)
		assert(!worldKeptStart(1, 333) && !worldKeptStart(1, 334) && !worldKeptValue(1, 330) && worldCarriedRoom(1, 302) == 30);
		bool cast = false;
		for (const WorldCastGuest &c : kWorldCast) cast = cast || (c.game == 1 && c.room == 30 && c.guest.costume == her->costume);
		// (The card named by the book's number as the catalog names it,
		// kWorldTalkNames: one row, the value her talk reads, its card 324 of
		// room 32 held by 14, global script 63; no other game's.)
		assert(sizeof(kWorldTalkNames) / sizeof(kWorldTalkNames[0]) == 1);
		const WorldTalkName &named = kWorldTalkNames[0];
		assert(named.game == 1 && named.var == her->reads && named.object == 324 && named.from == 32 && named.owner == 14 && named.script == 63);
		assert(worldTalkNames(1) && !worldTalkNames(0) && !worldTalkNames(3) && !worldTalkNames(4));
		assert(cast && worldExportVersion("monkey2") >= 52);
	}
	std::puts("PASS: from 0406 the librarian's talk, checking out the book by a card written down, in the catalog");
	// (From 0407) The card catalog (room 30's 301, Use): a talk of its own,
	// reading nothing, giving nothing (its card's thing is held by 14, none
	// of the one played's), its game's last talk (its export's other talks
	// as before); played in rooms 31 and 32 too (kWorldTalksElsewhere); its
	// close-up (kWorldTalkTaps): room 31's drawers 307 to 318 and a spot of
	// none, room 32's twenty cards found by its local script 204 into 106,
	// told apart by 329 and 160, its spots numbered past every thing of its
	// game's (kWorldTalkTapSpot) and its leave none of its things; found by
	// its row alone; a menu holds its drawer's cards and verbs (kMostChoices
	// 32); Monkey Island 2 at version 53.
	{
		using namespace WorldCatalog;
		const WorldTalk *cat = nullptr;
		int rows = 0, last = -1, at = 0;
		for (const WorldTalk &t : kWorldTalks) { if (t.game == 1 && t.room == 30 && t.object == 301) { cat = &t; ++rows; } if (t.game == 1) last = at; ++at; }
		assert(rows == 1 && cat->kind == kWorldVerbUse && !cat->costume && !cat->reads && !cat->gives && &kWorldTalks[last] == cat);
		for (int a = 0; a < kWorldTalkAlso; ++a) assert(!cat->also[a]);
		const WorldTalkElsewhere *e = worldTalkElsewhere(1, 30, 301, kWorldVerbUse);
		assert(e && e->rooms[0] == 31 && e->rooms[1] == 32 && !e->least);
		assert(sizeof(kWorldTalkTapsTable) / sizeof(kWorldTalkTapsTable[0]) == 1);
		const WorldTalkTaps *taps = worldTalkTaps(1, 30, 301, kWorldVerbUse);
		assert(taps == &kWorldTalkTapsTable[0] && !worldTalkTaps(1, 30, 301, kWorldVerbLook) && !worldTalkTaps(1, 30, 296, kWorldVerbUse) && !worldTalkTaps(0, 30, 301, kWorldVerbUse));
		assert(taps->rooms[0] == e->rooms[0] && taps->rooms[1] == e->rooms[1] && taps->verbScript == 200 && taps->first == 307 && taps->last == 318);
		assert(taps->spotScript == 204 && taps->spotVar == 106 && taps->spots == 20 && taps->state[0] == 329 && taps->state[1] == 160);
		assert(taps->leave > taps->last && taps->leave < kWorldTalkTapSpot && kWorldTalkTapSpot > 999 && taps->thingLabel[0] && taps->leaveLabel[0] && taps->spotLabel[0]);
		const WorldTalkChoices *how = worldTalkChoices(1);
		assert(how && how->first == 120 && how->last >= 122 && taps->spots + (how->last - how->first + 1) <= Scummverse::Talks::kMostChoices);
		assert(Scummverse::Talks::kMostChoices == 32 && worldExportVersion("monkey2") >= 53);
	}
	std::puts("PASS: from 0407 the card catalog's close-up, a card written down, in the catalog");
	// (From 0419) Rapp Scallion's ghost shown by the Ashes-2-Go on his ashes
	// (kWorldAnswerShows): one row, the Ashes-2-Go's talk's own (kWorldTalkUses,
	// an answer scene), by bit 555 (kept, as its record sets it), in room 18
	// (the coffins' room, its way back), costume 136 (no cast's: its own
	// file), 17 frames of 6 ticks, by variable 522's coffins 182 to 186 each
	// once with global script 99's offsets (elevation 44 by the first two);
	// none for another thing, verb or carried thing; Monkey Island 2 at 54.
	{
		using namespace WorldCatalog;
		assert(sizeof(kWorldAnswerShows) / sizeof(kWorldAnswerShows[0]) == 1);
		const WorldAnswerShow *s = worldAnswerShow(1, 19, 191, kWorldVerbUse, 229);
		assert(s == &kWorldAnswerShows[0] && !worldAnswerShow(1, 19, 191, kWorldVerbUse, 190) && !worldAnswerShow(1, 19, 191, kWorldVerbGive, 229) && !worldAnswerShow(1, 18, 191, kWorldVerbUse, 229) && !worldAnswerShow(0, 19, 191, kWorldVerbUse, 229));
		assert(worldTalkUse(1, s->room, s->object, s->kind, s->with) && worldAnswerScene(1, s->room) && worldKeptValue(1, s->var) && s->var == 0x8000 + 555);
		assert(s->shown == 18 && s->costume == 136 && s->frames == 17 && s->tick == 6 && s->byVar == 522);
		bool cast = false;
		for (const WorldCastGuest &g : kWorldCast) cast = cast || (g.game == 1 && g.guest.costume == s->costume);
		assert(!cast);
		static const int dx[5] = {-20, 14, 11, -11, -11}, dy[5] = {-42, -42, -43, -43, -43};
		for (int k = 0; k < kWorldAnswerShowBys; ++k) {
			assert(s->by[k] == 182 + k && worldAnswerShowBy(*s, 182 + k) == k && s->dx[k] == dx[k] && s->dy[k] == dy[k]);
		}
		assert(worldAnswerShowBy(*s, 0) < 0 && worldAnswerShowBy(*s, 187) < 0 && worldAnswerShowBy(*s, 181) < 0);
		assert(worldExportVersion("monkey2") >= 54);
	}
	std::puts("PASS: from 0419 Rapp Scallion's ghost shown beside his coffin, in the catalog");
	// (From 0420) where the one played stands by each of his coffins as its
	// game's walk up to it leaves them (kWorldAnswerShows' `atX`, `atY`, the
	// export's own run checking them): 182's and 186's at their walk-to
	// spots, 183's five pixels up, 184's and 185's one down, each within the
	// place; book 302 kept numbered as Big Whoop's (334 at 192, as the voodoo
	// lady's talk after the pins leaves it) as at her recipes' (150), not at
	// another; Monkey Island 2 at 55.
	{
		using namespace WorldCatalog;
		const WorldAnswerShow *s = worldAnswerShow(1, 19, 191, kWorldVerbUse, 229);
		static const int atX[5] = {94, 141, 190, 240, 293}, atY[5] = {108, 115, 105, 129, 133};
		for (int k = 0; k < kWorldAnswerShowBys; ++k) assert(s && s->atX[k] == atX[k] && s->atY[k] == atY[k] && s->atX[k] > 0 && s->atY[k] > 0);
		assert(worldKeptValue(1, 334) && worldKeptValueAs(1, 334, 192) == 192 && worldKeptValueAs(1, 334, 150) == 150 && worldKeptValueAs(1, 334, 147) == 147 && worldKeptValueAs(1, 334, 54) == -1); // (from 0436 at 147 too)
		assert(worldKeptValueAs(1, 333, 192) == -1); // (a card written down: her recipes' only, as before)
		assert(worldExportVersion("monkey2") >= 55);
	}
	std::puts("PASS: from 0420 the one played where its game's walk leaves them by each coffin, Big Whoop's book kept, in the catalog");
	// (From 0436) Governor Phatt's book swapped by both numbers (444 used
	// with 302: by 334 and 493, 493 started at 147, kept xor it), the book
	// read carried by 334; Rapp Scallion's coffin drawn (522, 182 to 186,
	// numbering 499 on, its draw's bit 524) in room 18, each coffin opened by
	// 558 and its epitaph read (kWorldBitsValue + 5 + k: 558, its class 19)
	// and 522, looked into by 522; the statue by the shutters' and mirror
	// frame's pictures (kWorldBitsValue + 4) and the brick drawn (251, 392
	// on, five), each brick pushed by 755 and 251; the bar by bit 33; 302
	// carried late; Monkey Island 2 at 56.
	{
		using namespace WorldCatalog;
		const WorldValueReader *swap = nullptr, *read = nullptr, *statue = nullptr;
		const WorldValueReader *open[5] = {}, *look[5] = {}, *push[6] = {};
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != 1) continue;
			if (v.room == 43 && v.object == 444 && v.kind == kWorldVerbUse && v.with == 302) swap = &v;
			if (v.room == 30 && v.object == 302 && v.kind == kWorldVerbLook && !v.with) read = &v;
			if (v.room == 38 && v.object == 372 && v.kind == kWorldVerbUse && v.with == 696) statue = &v;
			if (v.room == 18 && v.object >= 182 && v.object <= 186 && v.kind == kWorldVerbOpen) open[v.object - 182] = &v;
			if (v.room == 18 && v.object >= 182 && v.object <= 186 && v.kind == kWorldVerbLook) look[v.object - 182] = &v;
			if (v.room == 39 && v.object >= 392 && v.object <= 397 && v.kind == kWorldVerbPush) push[v.object - 392] = &v;
		}
		assert(swap && swap->reads == 334 && worldValueAlso(*swap) == 493 && !swap->need && worldKeptStart(1, 493) == 147);
		assert(worldKeptValueAs(1, 493, 150 ^ 147) == (150 ^ 147) && worldKeptValueAs(1, 493, 192 ^ 147) == (192 ^ 147) && worldKeptValueAs(1, 493, 147) == -1);
		assert(read && read->reads == 334 && read->need == kWorldCarriedNeed && !worldValueAlso(*read) && worldKeptValueAs(1, 0x8000 + 558, 1) == 1);
		bool late = false;
		for (const WorldLateCarried &l : kWorldLateCarried) late = late || (l.game == 1 && l.thing == 302);
		assert(late);
		const WorldKeptDraw *coffin = worldKeptDraw(1, 522), *brick = worldKeptDraw(1, 251);
		assert(coffin && coffin->first == 182 && coffin->count == 5 && coffin->room == 18 && coffin->slots == 499 && coffin->done == 0x8000 + 524 && !coffin->actor);
		assert(brick && brick->first == 392 && brick->count == 5 && brick->room == 38 && !brick->slots && !brick->done);
		assert(worldKeptDraw(3, 181) && !worldKeptDraw(3, 181)->slots && !worldKeptDraw(3, 181)->done);
		for (int k = 0; k < 5; ++k) {
			assert(worldKeptValueAs(1, 522, 182 + k) == 182 + k && worldKeptValueAs(1, 251, 392 + k) == 392 + k);
			assert(open[k] && open[k]->reads == kWorldBitsValue + 5 + k && worldValueAlso(*open[k]) == 522);
			const WorldValueBits *b = worldValueBits(1, open[k]->reads);
			const WorldKeptClass *c = worldKeptClass(1, kWorldClassValue + 43 + k);
			assert(b && b->vars[0] == 0x8000 + 558 && b->vars[1] == kWorldClassValue + 43 + k && (!b->vars[2] || b->vars[2] == 0x8000 + 366) && c && c->object == 182 + k && c->cls == 19); // (from 0437 366 third)
			assert(worldKeptValueAs(1, kWorldClassValue + 43 + k, 1) == 1);
			assert(look[k] && look[k]->reads == 522 && !worldValueAlso(*look[k]));
		}
		assert(worldKeptValueAs(1, 522, 187) == -1 && worldKeptValueAs(1, 251, 397) == -1);
		const WorldValueBits *lit = statue ? worldValueBits(1, statue->reads) : nullptr;
		assert(lit && statue->reads == kWorldBitsValue + 4 && worldValueAlso(*statue) == 251 && lit->vars[0] == kWorldThingPicture + 386 && lit->vars[1] == kWorldThingPicture + 389 && !lit->vars[2]);
		assert(worldPictureValue(1, kWorldThingPicture + 386) && worldPictureValue(1, kWorldThingPicture + 386)->room == 39 && worldPictureValue(1, kWorldThingPicture + 389)->room == 39);
		for (int k = 0; k < 6; ++k) assert(push[k] && push[k]->reads == 0x8000 + 755 && worldValueAlso(*push[k]) == 251);
		bool back = false, bar = false;
		for (const WorldComesBack &w : kWorldComesBacks) back = back || (w.game == 1 && w.script == 159 && !w.var && !w.to);
		for (const WorldValueArrival &a : kWorldValueArrivals) bar = bar || (a.game == 1 && a.room == 39 && a.var == 0x8000 + 33 && a.first == 1 && a.last == 1);
		assert(back && bar && worldKeptValueAs(1, 0x8000 + 33, 1) == 1 && worldKeptValueAs(1, 0x8000 + 755, 1) == 1);
		assert(worldExportVersion("monkey2") >= 56);
	}
	std::puts("PASS: from 0436 Governor Phatt's book swapped and read, Rapp Scallion's coffin drawn and opened, the skeleton's brick lit and pushed, in the catalog");
	// (From 0437) Monkey Island 2's bar scene (room 39): its arrival talk
	// by bit 33 and 34, its own scene (local 205, its wait 207) by 458 unless
	// 33, whose rows are the mug picked up and poured on the tree by 458 and
	// the near-grog on it by 458 and 33, both carried late; the mirror's sale
	// by 68 (the chow on the hook), the shop's arrival by 68; each brick
	// pulled as pushed; each coffin's bits with 366 third, at 7 a refusal;
	// Monkey Island 2 at 57.
	{
		using namespace WorldCatalog;
		const WorldValueReader *mug = nullptr, *pour = nullptr, *nearGrog = nullptr, *hook = nullptr, *pull[6] = {};
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != 1) continue;
			if (v.room == 39 && v.object == 391 && v.kind == kWorldVerbPickUp && !v.with) mug = &v;
			if (v.room == 39 && v.object == 390 && v.kind == kWorldVerbUse && v.with == 391) pour = &v;
			if (v.room == 39 && v.object == 391 && v.kind == kWorldVerbUse && v.with == 282) nearGrog = &v;
			if (v.room == 48 && v.object == 516 && v.kind == kWorldVerbUse && v.with == 245) hook = &v;
			if (v.room == 39 && v.object >= 392 && v.object <= 397 && v.kind == kWorldVerbPull) pull[v.object - 392] = &v;
		}
		assert(mug && mug->reads == 458 && !worldValueAlso(*mug) && pour && pour->reads == 458 && !worldValueAlso(*pour));
		assert(nearGrog && nearGrog->reads == 458 && nearGrog->need == kWorldCarriedNeed && worldValueAlso(*nearGrog) == 0x8000 + 33);
		assert(hook && hook->reads == 0x8000 + 68 && !worldValueAlso(*hook));
		for (int k = 0; k < 6; ++k) assert(pull[k] && pull[k]->reads == 0x8000 + 755 && worldValueAlso(*pull[k]) == 251);
		for (int v = 0; v <= 3; ++v) assert(worldKeptValueAs(1, 458, v) == v);
		assert(worldKeptValueAs(1, 458, 4) == -1 && worldKeptValueAs(1, 0x8000 + 34, 1) == 1 && worldKeptValueAs(1, 0x8000 + 68, 1) == 1);
		bool lateMug = false, lateNear = false, shop = false;
		for (const WorldLateCarried &l : kWorldLateCarried) { lateMug = lateMug || (l.game == 1 && l.thing == 391); lateNear = lateNear || (l.game == 1 && l.thing == 282); }
		for (const WorldValueArrival &a : kWorldValueArrivals) shop = shop || (a.game == 1 && a.room == 48 && a.var == 0x8000 + 68 && a.first == 1 && a.last == 1);
		assert(lateMug && lateNear && shop);
		const WorldRowScene *scene = worldRowScene(1, 39, 458);
		assert(scene && scene->unless == 0x8000 + 33 && scene->begins == 205 && scene->waits == 207 && worldRowSceneIn(1, 39) == scene);
		assert(!worldRowScene(1, 39, 0x8000 + 33) && !worldRowScene(1, 39, 0) && !worldRowScene(1, 38, 458) && !worldRowSceneIn(0, 39) && !worldRowSceneIn(1, 48));
		// (From 0527 Full Throttle's pen's, room 54: played until bit 241 is set,
		// by 2013, for rows with 241 their `also` at 1 only; no arrival's.)
		const WorldRowScene *pen = worldRowSceneAlso(7, 54, 0x8000 + 241, 1);
		assert(pen && pen->begins == 2013 && pen->waits == 2013 && pen->until == 1 && !pen->unless && !scene->until);
		assert(!worldRowSceneAlso(7, 54, 0x8000 + 241, 0) && !worldRowSceneAlso(7, 54, 0x8000 + 118, 1) && !worldRowScene(7, 54, 0x8000 + 241) && !worldRowSceneIn(7, 54) && !worldRowSceneAlso(1, 39, 458, 1));
		// (From 0527 its idle lines: the guard's 2019, no record's.)
		assert(worldIdleLines(7, 54, 2019) && !worldIdleLines(7, 54, 2013) && !worldIdleLines(7, 55, 2019) && !worldIdleLines(1, 54, 2019));
		int bar = 0, sale = 0;
		for (const WorldTalk &t : kWorldTalks) {
			if (t.game == 1 && t.room == 39 && t.object == kWorldArrivalAnswer && t.kind == kWorldVerbWalk && t.reads == 0x8000 + 33 && t.also[0] == 0x8000 + 34 && !t.gives) ++bar;
			if (t.game == 1 && t.room == 48 && t.object == 514 && t.kind == kWorldVerbPickUp && t.reads == 0x8000 + 68 && t.gives == 514) ++sale;
		}
		assert(bar == 1 && sale == 1);
		for (int k = 0; k < 5; ++k) {
			const WorldValueBits *b = worldValueBits(1, kWorldBitsValue + 5 + k);
			assert(b && b->vars[2] == 0x8000 + 366 && !b->vars[3] && b->values[0] == 1 && b->values[1] == 2 && b->values[2] == 3 && b->values[3] == 7 && !b->values[4]);
		}
		assert(worldExportVersion("monkey2") >= 57);
	}
	std::puts("PASS: from 0437 Monkey Island 2's bar scene, the mirror's sale, the bricks pulled and the coffin refused after Rapp Scallion's talk, in the catalog");
	// (From 0456) Monkey Island 2's near-grog: room 27's three ways out by
	// bit 372, `also` the poster's picture (263, kept 1 and 2, a picture
	// value of room 27); the poster picked up from its picture 2 too; the
	// leaflet carried late; the jail (room 29) arrived at by 372, `also` 373
	// at 1, the vanilla envelope (289) touchable and in its picture 1 with
	// 372 set; Monkey Island 2 at 58.
	{
		using namespace WorldCatalog;
		const WorldValueReader *ways[3] = {}, *poster = nullptr;
		const int doors[3] = {257, 262, 264};
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != 1 || v.room != 27) continue;
			for (int k = 0; k < 3; ++k) if (v.object == doors[k] && v.kind == kWorldVerbWalk && !v.with) ways[k] = &v;
			if (v.object == 263 && v.kind == kWorldVerbPickUp && !v.with) poster = &v;
		}
		for (int k = 0; k < 3; ++k) assert(ways[k] && ways[k]->reads == 0x8000 + 372 && !ways[k]->need && worldValueAlso(*ways[k]) == 0x7000 + 263);
		assert(poster && !poster->reads && worldPastPicture(1, 27, 263) == 2 && !worldPastPicture(1, 27, 264));
		const WorldPictureValue *picture = worldPictureValue(1, 0x7000 + 263);
		assert(picture && picture->room == 27 && picture->object == 263 && !worldPictureValue(0, 0x7000 + 263));
		assert(worldKeptValueAs(1, 0x7000 + 263, 1) == 1 && worldKeptValueAs(1, 0x7000 + 263, 2) == 2 && worldKeptValueAs(1, 0x7000 + 263, 3) == -1);
		assert(worldKeptValueAs(1, 0x8000 + 372, 1) == 1 && worldKeptValueAs(1, 0x8000 + 373, 1) == 1);
		bool late = false;
		for (const WorldLateCarried &l : kWorldLateCarried) late = late || (l.game == 1 && l.thing == 481);
		const WorldValueArrival *jail = worldValueArrival(1, 29);
		assert(late && jail && jail->var == 0x8000 + 372 && jail->first == 1 && jail->last == 1 && jail->also == 0x8000 + 373 && jail->alsoValue == 1 && !jail->need);
		int touchable = 0, shownIn = 0;
		for (const WorldValueClass &c : kWorldValueClasses) touchable += c.game == 1 && c.var == 0x8000 + 372 && c.value == 1 && c.room == 29 && c.object == 289 && c.cls == 32 && !c.set;
		for (const WorldValueWith &w : kWorldValuesWith) shownIn += w.game == 1 && w.var == 0x8000 + 372 && w.from == 0 && w.value == 1 && w.also == kWorldThingPicture + 289 && w.alsoValue == 1;
		assert(touchable == 1 && shownIn == 1);
		assert(worldExportVersion("monkey2") >= 58);
	}
	std::puts("PASS: from 0456 Monkey Island 2's near-grog by the leaflet on the poster, the postman and the envelope in the jail, in the catalog");
	// (From 0388) A game's road fights (kWorldRoads): one row a game, Full
	// Throttle's alone, its road global 82 with array 233, the five general
	// handlers (enemy0handler to enemy4handler) checked headless over seeds
	// and frames; Full Throttle at version 40.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int ft = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "ft")) ft = g;
		int rows = 0;
		for (const WorldRoad &r : kWorldRoads) {
			int same = 0;
			for (const WorldRoad &o : kWorldRoads) same += o.game == r.game;
			assert(r.game >= 0 && r.game < games && same == 1 && worldRoad(r.game) == &r);
			++rows;
		}
		const WorldRoad *road = worldRoad(ft);
		assert(rows == 1 && road && road->script == 82 && road->array == 233 && road->handlers == 5 && road->seeds >= 4 && road->frames >= 100);
		for (int g = 0; g < games; ++g) assert(g == ft || !worldRoad(g));
		assert(worldExportVersion("ft") >= kWorldExportVersion + 15); // (from 0389 a later version)
	}
	std::puts("PASS: from 0388 Full Throttle's road fights in the catalog, at version 40");
	// (From 0389) The road ridden (kWorldRoadRides, kWorldRoadEnds,
	// kWorldRoadResults): Full Throttle's alone, each row a game's with a
	// road, its thing once, its arguments 82's callers' (room 43's two ways
	// out and 45's [43,45] and [45,43]; room 130's two; room 12's bike by its
	// mouth, the highway); ten ends, each pair as INSANE writes it, Father
	// Torque's alone `met` (room 12), the gates within [4] to [6] and never
	// both set and clear; the results' slots each once, the four weapons and
	// three gone ones both ways, the wrench, the dust and Torque gone read
	// only; the meetings kept apart from every value kept; Full Throttle at
	// version 41.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int ft = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "ft")) ft = g;
		int rows = 0, highway = 0;
		for (const WorldRoadRide &r : kWorldRoadRides) {
			int same = 0;
			for (const WorldRoadRide &o : kWorldRoadRides) same += o.game == r.game && o.room == r.room && o.object == r.object;
			assert(r.game == ft && worldRoad(r.game) && same == 1 && r.object > 0 && worldRoadRideAt(r.game, r.room, r.object, r.kind ? (int)r.kind : (int)kWorldVerbWalk) == &r);
			assert(r.first == r.room || (r.room == 12 && r.first == 12));
			assert(r.second == 43 || r.second == 45 || (r.first == 12 && r.second == 12) || (r.first == 48 && r.second == 48)); // (from 0451 the mine road)
			highway += r.room == 12 && r.object == 96 && r.kind == kWorldVerbTalk;
			++rows;
		}
		assert(rows == 7 && highway == 1 && !worldRoadRideAt(ft, 12, 96, kWorldVerbLook) && worldRoadRideAt(ft, 43, 215, kWorldVerbLook));
		const int pairs[10][2] = {{130, 43}, {144, 43}, {130, 45}, {144, 45}, {45, -1}, {43, -1}, {130, 43}, {130, 45}, {144, 130}, {12, -1}};
		assert(worldRoadEndCount(ft) == 11); // (from 0451 the cave's too)
		for (int g = 0; g < games; ++g) assert(g == ft || (!worldRoadEndCount(g) && !worldRoadEnd(g, 0)));
		for (int n = 0; n < 10; ++n) {
			const WorldRoadEnd *e = worldRoadEnd(ft, n);
			assert(e && e->first == pairs[n][0] && e->third == pairs[n][1] && e->met == (n == 9) && !(e->set & e->clear) && !(e->set & ~7) && !(e->clear & ~7));
		}
		assert(!worldRoadEnd(ft, 11) && worldRoadEnd(ft, 6)->set == 5 && worldRoadEnd(ft, 0)->clear == 1 && worldRoadEnd(ft, 1)->set == 2);
		int results = 0, both = 0;
		for (const WorldRoadResult &x : kWorldRoadResults) {
			int same = 0;
			for (const WorldRoadResult &o : kWorldRoadResults) same += o.game == x.game && o.slot == x.slot;
			assert(x.game == ft && same == 1 && x.in && worldRoadResult(ft, x.slot) == &x && worldRoadThing(ft, x.thing) == x.out);
			both += x.out;
			++results;
		}
		assert(results == 12 && both == 9 && worldRoadResult(ft, 50)->thing == 98 && worldRoadResult(ft, 53)->thing == 101 && worldRoadResult(ft, 339)->thing == 0x8000 + 184 &&
			worldRoadResult(ft, 340)->thing == 0x8000 + 183 && worldRoadResult(ft, 56)->thing == 0x8000 + 182 && !worldRoadResult(ft, 58)->out && !worldRoadResult(ft, 54)->out);
		assert(worldRoadWeaponSlot(0) == 50 && worldRoadWeaponSlot(3) == 53 && worldRoadWeaponSlot(4) == 54 && worldRoadWeaponSlot(7) == 55 && worldRoadWeaponSlot(5) == -1 && worldRoadWeaponSlot(6) == -1);
		for (const WorldKeptValue &k : kWorldKeptValues) assert(k.var < kWorldRoadMet || k.var > kWorldRoadMet + 8);
		assert(worldExportVersion("ft") >= kWorldExportVersion + 16); // (from 0450 a later version)
	}
	std::puts("PASS: from 0389 Full Throttle's road ridden in the catalog: its rows, ends and results, at version 41");
	// (From 0450) Full Throttle's forks brought third and the ride's [7] and
	// [8]: the parts pile's `also` kWorldValueBits' fourteenth row (bits 280, 71
	// and 73 in that order, so its old records at 1 are 280's, each of its
	// seven ways), the gas and the torch kept; the nitro Vulture's [7] read
	// and given back as bit 180 (not 185, [9]), the cavefish's goggles [8] as
	// 181; what 82 does by them (kWorldRoadAfters): 141 by 180, a bit a ride
	// keeps, and the goggles (249) picked up by 181, a thing a ride gives,
	// each by a result given back; no other game's; Full Throttle at
	// version 42.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int ft = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "ft")) ft = g;
		const WorldValueBits *b = worldValueBits(ft, kWorldBitsValue + 13);
		assert(b && b->vars[0] == 0x8000 + 280 && b->vars[1] == 0x8000 + 71 && b->vars[2] == 0x8000 + 73 && !b->vars[3]);
		for (int k = 0; k < 7; ++k) assert(b->values[k] == k + 1);
		for (int k = 0; k < 3; ++k) assert(worldKeptValue(ft, b->vars[k]) && worldKeptValueAs(ft, b->vars[k], 1) == 1);
		assert(worldKeptValue(ft, 0x8000 + 72) && worldKeptValue(ft, 0x8000 + 85));
		assert(worldRoadResult(ft, 7) && worldRoadResult(ft, 7)->thing == 0x8000 + 180 && worldRoadResult(ft, 7)->in && worldRoadResult(ft, 7)->out);
		assert(worldRoadResult(ft, 8) && worldRoadResult(ft, 8)->thing == 0x8000 + 181 && worldRoadResult(ft, 8)->in && worldRoadResult(ft, 8)->out);
		assert(!worldRoadResult(ft, 9));
		for (const WorldRoadResult &x : kWorldRoadResults) assert(x.thing != 0x8000 + 185);
		int afters = 0;
		for (const WorldRoadAfter &x : kWorldRoadAfters) {
			assert(x.game == ft);
			bool given = false;
			for (const WorldRoadResult &r : kWorldRoadResults) given = given || (r.game == x.game && r.out && r.thing == x.var);
			assert(given);
			++afters;
		}
		assert(afters == 2 && kWorldRoadAfters[0].var == 0x8000 + 180 && kWorldRoadAfters[0].thing == 0x8000 + 141 && kWorldRoadAfters[1].var == 0x8000 + 181 && kWorldRoadAfters[1].thing == 249);
		assert(worldRoadValue(ft, 0x8000 + 141) && worldRoadValue(ft, 0x8000 + 180) && worldRoadValue(ft, 0x8000 + 181) && !worldRoadValue(ft, 0x8000 + 185));
		assert(worldRoadThing(ft, 249) && !worldRoadThing(ft, 248));
		for (int g = 0; g < games; ++g) assert(g == ft || (!worldRoadValue(g, 0x8000 + 141) && !worldRoadThing(g, 249)));
		assert(worldExportVersion("ft") >= kWorldExportVersion + 17); // (from 0451 a later version)
	}
	std::puts("PASS: from 0450 Full Throttle's forks brought third and the ride's [7] and [8] (bits 180 and 181, 141 and the goggles by them) in the catalog, at version 42");
	// (From 0451) Full Throttle's ride's later ends: its gates (kWorldRoadGates)
	// bits 179, 187 and 186 for [4] to [6], each a value kept, no other
	// game's; the mine road's row (room 48's 251, 82 [48,48]) and the cave's
	// end ([1] 47, by [8]); the limo's crash (8) clearing [4] and setting
	// [5]; worldRoadEndReached as INSANE's film reaches them (from nothing
	// kept the highway's and the ranch road's stops, the vista, Father Torque
	// and the cave; the chase, [4], only while [5] is clear; the crash from
	// [6] kept, never from [5]); worldRoadEndGates; version 43.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int ft = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "ft")) ft = g;
		const WorldRoadGates *gv = worldRoadGates(ft);
		assert(gv && gv->vars[0] == 0x8000 + 179 && gv->vars[1] == 0x8000 + 187 && gv->vars[2] == 0x8000 + 186);
		for (int k = 0; k < 3; ++k) assert(worldKeptValue(ft, gv->vars[k]) && worldKeptValueAs(ft, gv->vars[k], 1) == 1 && worldKeptValueAs(ft, gv->vars[k], 0) == 0);
		for (int g = 0; g < games; ++g) assert(g == ft || !worldRoadGates(g));
		const WorldRoadRide *mine = worldRoadRideAt(ft, 48, 251, kWorldVerbWalk);
		assert(mine && mine->first == 48 && mine->second == 48 && !worldRoadRideAt(ft, 48, 250, kWorldVerbWalk));
		const WorldRoadEnd *cave = worldRoadEnd(ft, 10), *crash = worldRoadEnd(ft, 8);
		assert(cave && cave->first == 47 && cave->third == -1 && cave->set == 16 && !cave->clear && !cave->met && !cave->gives && !cave->takes);
		assert(crash->gives == 2 && crash->takes == 1 && crash->set == 5 && crash->clear == 2);
		for (int n = 0; n < 10; ++n) assert(n == 8 || (!worldRoadEnd(ft, n)->gives && !worldRoadEnd(ft, n)->takes));
		auto reached = [&](int gates) { int m = 0; for (int n = 0; n < worldRoadEndCount(ft); ++n) if (worldRoadEndReached(*worldRoadEnd(ft, n), gates)) m |= 1 << n; return m; };
		assert(reached(0) == (1 << 0 | 1 << 2 | 1 << 4 | 1 << 9 | 1 << 10));
		assert(reached(4) == (1 << 0 | 1 << 2 | 1 << 4 | 1 << 6 | 1 << 7 | 1 << 8 | 1 << 9 | 1 << 10)); // ([6]: the chase on to the crash)
		const int stops = 1 << 0 | 1 << 2 | 1 << 4, broken = 1 << 1 | 1 << 3 | 1 << 5;
		assert(reached(2) == (stops | broken | 1 << 9 | 1 << 10)); // ([5]: no chase, the broken car)
		assert(reached(6) == (stops | broken | 1 << 9 | 1 << 10)); // ([5] and [6]: the crash had)
		assert(reached(7) == (stops | broken | 1 << 6 | 1 << 7 | 1 << 9 | 1 << 10)); // ([4] kept: on from it; the limo crashed once)
		assert(worldRoadEndGates(*crash, 4) == 6 && worldRoadEndGates(*crash, 5) == 6 && worldRoadEndGates(*worldRoadEnd(ft, 6), 4) == 5);
		assert(worldRoadEndGates(*cave, 0) == 16 && worldRoadEndGates(*cave, 5) == 21 && worldRoadEndGates(*worldRoadEnd(ft, 0), 1) == 0 && worldRoadEndGates(*worldRoadEnd(ft, 9), 3) == 3);
		const WorldLink *ramp = worldLinkFrom(ft, 48, 250);
		assert(ramp && ramp->target == 49 && !ramp->arrival && !worldLinkFrom(ft, 48, 251) && worldMap(ft)->linkCount >= 97); // (room 48's way to 49; 251 the ride; from 0478 the gorge's 236 no door)
		assert(worldExportVersion("ft") >= kWorldExportVersion + 18); // (from 0478 a later version)
	}
	std::puts("PASS: from 0451 Full Throttle's ride's later ends by its gates kept (179, 187, 186), the mine road and its cave in the catalog, at version 43");
	// (From 0478) Full Throttle's trailer, cave ramp and gorge: the pillow's
	// rows on the three wheels by bit 154, each wheel's class 21 cleared with
	// it; the semitrailer's hand and boot by the fifteenth bits row (154 to
	// 156, at 7 alone), each kept; the cave ramp a door gone through by its
	// hand's row (no value), played touchable; the gorge's path a door by its
	// walk's row of the sixteenth (276, 141 and 142, each way), its walk
	// Full Throttle's own verb 11, played on the bike (bit 54); 276 with 235's
	// picture; the goggles' owner none and the bike's and the ramp's touch
	// kept; the gorge (236) no door; the pillow's hand by 573's picture, the
	// pillow carried late; the ramp's hand played with bit 181 set; version
	// 44.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int ft = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "ft")) ft = g;
		assert(ft >= 0);
		int wheels = 0, hands = 0, trailer = 0, ramp = 0, path = 0, classes = 0, pillow = 0, late = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != ft) continue;
			wheels += v.room == 130 && v.object >= 546 && v.object <= 548 && v.kind == kWorldVerbUse && v.with == 571 && v.reads == 0x8000 + 154 && !v.need;
			hands += v.room == 130 && v.object >= 546 && v.object <= 548 && v.kind == kWorldVerbHand && !v.with && v.reads == 0x8000 + 154;
			trailer += v.room == 130 && v.object == 550 && (v.kind == kWorldVerbHand || v.kind == kWorldVerbPush) && !v.with && v.reads == kWorldBitsValue + 14;
			ramp += v.room == 49 && v.object == 258 && v.kind == kWorldVerbHand && !v.with && v.reads == kWorldClassValue + 61 && !v.need; // (from 0489 by the cave ramp kept touchable; before, no value)
			path += v.room == 45 && v.object == 237 && v.kind == kWorldVerbWalk && !v.with && v.reads == kWorldBitsValue + 15;
			pillow += v.room == 131 && v.object == 571 && v.kind == kWorldVerbHand && !v.with && v.reads == kWorldThingPicture + 573 && !v.need;
			assert(v.with != 108 || v.room != 130); // (the pillow's verb 35, not the gas can's 40)
		}
		assert(wheels == 3 && hands == 3 && trailer == 2 && ramp == 1 && path == 1 && pillow == 1);
		const WorldPictureValue *aside = worldPictureValue(ft, kWorldThingPicture + 573);
		for (const WorldLateCarried &l : kWorldLateCarried) late += l.game == ft && l.thing == 571;
		assert(aside && aside->room == 131 && aside->object == 573 && worldKeptValue(ft, kWorldThingPicture + 573) && late == 1); // (the pillow taken by its second hand)
		for (const WorldValueClass &c : kWorldValueClasses) classes += c.game == ft && c.var == 0x8000 + 154 && c.value == 1 && c.room == 130 && c.object >= 546 && c.object <= 548 && c.cls == 21 && !c.set;
		assert(classes == 3);
		const WorldValueBits *wheel = worldValueBits(ft, kWorldBitsValue + 14), *gorge = worldValueBits(ft, kWorldBitsValue + 15);
		assert(wheel && wheel->vars[0] == 0x8000 + 154 && wheel->vars[1] == 0x8000 + 155 && wheel->vars[2] == 0x8000 + 156 && !wheel->vars[3] && wheel->values[0] == 7 && !wheel->values[1]);
		assert(gorge && gorge->vars[0] == 0x8000 + 276 && gorge->vars[1] == 0x8000 + 141 && gorge->vars[2] == 0x8000 + 142 && !gorge->vars[3]);
		for (int k = 0; k < 7; ++k) assert(gorge->values[k] == k + 1);
		for (int k = 0; k < 3; ++k) assert(worldKeptValue(ft, wheel->vars[k]) && worldKeptValue(ft, gorge->vars[k]));
		assert(worldKeptValue(ft, 0x8000 + 186) && worldKeptValue(ft, 0x8000 + 181) && worldKeptValue(ft, kWorldThingOwned + 249));
		const WorldThingOwner *goggles = worldThingOwner(ft, kWorldThingOwned + 249);
		assert(goggles && goggles->object == 249 && !goggles->owner);
		const WorldKeptClass *bike = worldKeptClass(ft, kWorldClassValue + 58), *rampThere = worldKeptClass(ft, kWorldClassValue + 59);
		assert(bike && bike->object == 234 && bike->cls == -32 && rampThere && rampThere->object == 235 && rampThere->cls == -32);
		assert(worldKeptValue(ft, kWorldClassValue + 58) && worldKeptValue(ft, kWorldClassValue + 59) && worldKeptClassHas(*bike, 0) && !worldKeptClassHas(*bike, 1));
		int with = 0;
		for (const WorldValueWith &w : kWorldValuesWith) with += w.game == ft && w.var == 0x8000 + 276 && !w.from && w.value == 1 && w.also == kWorldThingPicture + 235 && w.alsoValue == 1;
		assert(with == 1);
		int rowVar = 0, own = 0;
		for (const WorldRowVar &r : kWorldRowVars) rowVar += r.game == ft && r.room == 45 && r.object == 237 && r.kind == kWorldVerbWalk && r.var == 0x8000 + 54 && r.value == 1;
		for (const WorldRowVar &r : kWorldRowVars) rowVar += r.game == ft && r.room == 49 && r.object == 258 && r.kind == kWorldVerbHand && r.var == 0x8000 + 181 && r.value == 1;
		for (const WorldOwnVerb &o : kWorldOwnVerbs) own += o.game == ft && o.kind == kWorldVerbWalk && o.verb == 11;
		assert(rowVar == 2 && own == 1);
		for (const WorldVerb &v : kWorldVerbs) assert(v.game != ft || v.kind != kWorldVerbWalk); // (its coin has no walk: its own verb's alone)
		assert(worldDoorVerb(ft, 49, 258) == kWorldVerbHand && worldDoorVerb(ft, 45, 237) == kWorldVerbWalk && !worldValueRevealed(ft, 49, 258)); // (from 0489 no longer played touchable: kWorldClassValue + 61)
		const WorldLink *rampDoor = worldLinkFrom(ft, 49, 258), *pathDoor = worldLinkFrom(ft, 45, 237);
		assert(rampDoor && pathDoor && pathDoor->target == 51 && !worldLinkFrom(ft, 45, 236) && worldMap(ft)->linkCount >= 97); // (from 0489 100)
		assert(worldExportVersion("ft") >= kWorldExportVersion + 19); // (from 0489 a later version)
	}
	std::puts("PASS: from 0478 Full Throttle's trailer let loose by the pillow on its wheels, the cave ramp to the gorge and the gorge jumped in the catalog, at version 44");
	// (From 0489) Full Throttle's ramp brought, its fender and its gorge: room
	// 49's 255 and 261 and the cave's 264 doors of its map (to room 50 and
	// back), each by its walk's row by var439, played on the bike (its
	// sentence script 2000); 267's hand a row, var439 kept; the cave ramp's
	// class kept as kWorldClassValue + 61 (row 61, + 60 kept for 0487),
	// no longer played touchable; the fender got by 571 on 647 by 648's
	// picture, carried late, put on the bike at the gorge by bit 142 and
	// given up; the gorge's jump giving up three weapons and the fertilizer,
	// bit 307 kept; 100 links; version 45.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int ft = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "ft")) ft = g;
		assert(ft >= 0);
		int ways = 0, out = 0, ramp = 0, got = 0, fitted = 0, rowVar = 0, late = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != ft) continue;
			ways += v.room == 49 && (v.object == 255 || v.object == 261) && v.kind == kWorldVerbWalk && !v.with && v.reads == 439 && !v.need;
			out += v.room == 50 && v.object == 264 && v.kind == kWorldVerbWalk && !v.with && v.reads == 439 && !v.need;
			ramp += v.room == 50 && v.object == 267 && v.kind == kWorldVerbHand && !v.with && !v.reads && !v.need;
			ramp += v.room == 49 && v.object == 258 && v.kind == kWorldVerbHand && !v.with && v.reads == kWorldClassValue + 61 && !v.need;
			got += v.room == 144 && v.object == 647 && v.kind == kWorldVerbUse && v.with == 571 && v.reads == kWorldThingPicture + 648 && !v.need;
			fitted += v.room == 45 && v.object == 234 && v.kind == kWorldVerbUse && v.with == 648 && v.reads == 0x8000 + 142 && !v.need;
		}
		assert(ways == 2 && out == 1 && ramp == 2 && got == 1 && fitted == 1);
		for (const WorldRowVar &r : kWorldRowVars)
			rowVar += r.game == ft && ((r.room == 49 && (r.object == 255 || r.object == 261)) || (r.room == 50 && r.object == 264)) && r.kind == kWorldVerbWalk && r.var == 56 && r.value == 2000;
		assert(rowVar == 3);
		for (int door : {255, 261}) { const WorldLink *l = worldLinkFrom(ft, 49, door); assert(l && l->target == 50 && !l->arrival && worldDoorVerb(ft, 49, door) == kWorldVerbWalk); }
		const WorldLink *back = worldLinkFrom(ft, 50, 264);
		assert(back && back->target == 49 && !back->arrival && worldMap(ft)->linkCount >= 99); // (from 0490 99)
		const int classes = (int)(sizeof(kWorldKeptClasses) / sizeof(kWorldKeptClasses[0]));
		const WorldKeptClass *caveRamp = worldKeptClass(ft, kWorldClassValue + 61), *held = worldKeptClass(ft, kWorldClassValue + 60);
		assert(classes == 324 /* (from 0633 324: room 61's 321 an exit, + 323; from 0631 323: the minefield, + 320 to + 322, + 281 to + 319 held; from 0590 281: + 238 to + 279 held, + 280 the lockup's crystal; from 0556 238: + 222 to + 236 held, + 237 its 863; from 0542 222: the desert dig's hatch, + 220 and + 221, after + 216 to + 219, rows of no game; from 0540 216: the patrol halted, + 215; from 0539 215: the hand, + 214) */ && caveRamp->game == kWorldKeptClasses[61].game && caveRamp->object == kWorldKeptClasses[61].object && caveRamp->cls == kWorldKeptClasses[61].cls /* (from 0638 by its fields) */ && caveRamp->object == 258 && caveRamp->cls == -32 && !worldKeptClassHas(*caveRamp, 1) && worldKeptClassHas(*caveRamp, 0));
		assert(!held && !worldKeptValue(ft, kWorldClassValue + 60) && worldKeptValue(ft, kWorldClassValue + 61) && !worldValueRevealed(ft, 49, 258)); // (+ 60 The Dig's Brink as stacked, not Full Throttle's)
		assert(worldKeptValue(ft, 439) && worldKeptValueAs(ft, 439, 1) == 1 && !worldKeptStart(ft, 439) && worldKeptValue(ft, 0x8000 + 307));
		const WorldPictureValue *fender = worldPictureValue(ft, kWorldThingPicture + 648);
		for (const WorldLateCarried &l : kWorldLateCarried) late += l.game == ft && l.thing == 648;
		assert(fender && fender->room == 144 && fender->object == 648 && worldKeptValue(ft, kWorldThingPicture + 648) && worldKeptValueAs(ft, kWorldThingPicture + 648, 2) == 2 && late == 1);
		for (int thing : {648, 99, 100, 101, 553}) {
			const WorldThingOwner *o = worldThingOwner(ft, kWorldThingOwned + thing);
			assert(o && o->object == thing && !o->owner && worldKeptValue(ft, kWorldThingOwned + thing));
		}
		assert(!worldThingOwner(ft, kWorldThingOwned + 98) && worldExportVersion("ft") >= kWorldExportVersion + 20); // (from 0490 a later version)
	}
	std::puts("PASS: from 0489 Full Throttle's ramp brought from the cave, the fender got and put on the bike and the gorge's jump in the catalog, at version 45");
	// (From 0490) Full Throttle's Mink Ranch and room 49's 254: the chest
	// (569) and the lock (572) no doors, 571 used on each by bit 111, kept,
	// each played on (kWorldGoesOn); the road stop (room 130) a place where
	// the one played is shown as the bike (actor 5), no other; 254 a door
	// to room 48 by its walk's row by var439 and the cave ramp, ridden (its
	// sentence script 2000); 99 links; version 46.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int ft = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "ft")) ft = g;
		assert(ft >= 0);
		int chest = 0, way = 0, rowVar = 0, also = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != ft) continue;
			chest += v.room == 131 && (v.object == 569 || v.object == 572) && v.kind == kWorldVerbUse && v.with == 571 && v.reads == 0x8000 + 111 && !v.need;
			way += v.room == 49 && v.object == 254 && v.kind == kWorldVerbWalk && !v.with && v.reads == 439 && !v.need;
		}
		assert(chest == 2 && way == 1 && worldKeptValue(ft, 0x8000 + 111) && !worldKeptStart(ft, 0x8000 + 111));
		assert(worldGoesOn(ft, 131, 572, 571) && worldGoesOn(ft, 131, 569, 571) && !worldGoesOn(ft, 131, 572, 0));
		const WorldRiderPlace *stop = worldRiderPlace(ft, 130);
		assert(stop && stop->actor == 5 && !worldRiderPlace(ft, 131) && sizeof(kWorldRiderPlaces) / sizeof(kWorldRiderPlaces[0]) == 1);
		for (const WorldRowVar &r : kWorldRowVars) rowVar += r.game == ft && r.room == 49 && r.object == 254 && r.kind == kWorldVerbWalk && r.var == 56 && r.value == 2000;
		for (const WorldValueAlso &a : kWorldValueAlsos) also += a.game == ft && a.room == 49 && a.object == 254 && a.kind == kWorldVerbWalk && !a.with && a.reads == 439 && a.also == kWorldClassValue + 61;
		assert(rowVar == 1 && also == 1);
		const WorldLink *mine = worldLinkFrom(ft, 49, 254);
		assert(mine && mine->target == 48 && !mine->arrival && !worldLinkFrom(ft, 131, 569) && !worldLinkFrom(ft, 131, 572) && worldLinkFrom(ft, 131, 561));
		assert(worldMap(ft)->linkCount >= 99 && worldExportVersion("ft") >= kWorldExportVersion + 21); // (from 0501 102, 22)
	}
	std::puts("PASS: from 0490 Full Throttle's Mink Ranch's chest by bit 111 (its alarm to the road stop, kWorldRiderPlaces) and room 49's way to the mine road in the catalog, at version 46");
	// (From 0501) Full Throttle's room 46: a place of its map with its three
	// doors (45:232 in onto 239, 239 and 240 out onto 232); its plaque's look
	// and the gorge's look and walk by the three bits with bit 193 (kept) as
	// their also, each settled (kWorldGoesSettled); the fender fitted first
	// by five rows of kWorldScriptUses; no way back into room 46; version 47.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int ft = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "ft")) ft = g;
		assert(ft >= 0);
		const WorldMap *map = worldMap(ft);
		bool room46 = false;
		for (int i = 0; i < map->roomCount; ++i) room46 = room46 || map->rooms[i].room == 46;
		const WorldLink *in = worldLinkFrom(ft, 45, 232), *out = worldLinkFrom(ft, 46, 239), *out2 = worldLinkFrom(ft, 46, 240);
		assert(room46 && map->roomCount >= 51 && map->linkCount >= 102); // (from 0526 51 rooms, 103 links)
		assert(in && in->target == 46 && in->arrival == 239 && out && out->target == 45 && out->arrival == 232 && out2 && out2->target == 45 && out2->arrival == 232);
		int rows = 0, alsos = 0, uses = 0;
		for (const WorldValueReader &v : kWorldValueReaders)
			rows += v.game == ft && ((v.room == 46 && v.object == 245 && v.kind == kWorldVerbLook) || (v.room == 45 && v.object == 236 && (v.kind == kWorldVerbLook || v.kind == kWorldVerbWalk))) &&
				!v.with && v.reads == kWorldBitsValue + 15 && !v.need;
		for (const WorldValueAlso &a : kWorldValueAlsos) alsos += a.game == ft && (a.object == 245 || a.object == 236) && a.reads == kWorldBitsValue + 15 && a.also == 0x8000 + 193;
		for (const WorldScriptUse &u : kWorldScriptUses) uses += u.game == ft && u.thing == 648 && u.onRoom == 45 && u.on == 234;
		assert(rows == 3 && alsos == 3 && uses == 5 && sizeof(kWorldScriptUses) / sizeof(kWorldScriptUses[0]) == 5);
		assert(worldKeptValue(ft, 0x8000 + 193) && worldGoesSettled(ft, 46, 245, kWorldVerbLook) && worldGoesSettled(ft, 45, 236, kWorldVerbWalk) && !worldGoesSettled(ft, 45, 237, kWorldVerbWalk));
		assert(worldNoWayBackInto(ft, 46) && !worldNoWayBackInto(ft, 45) && sizeof(kWorldLeftForGoods) / sizeof(kWorldLeftForGoods[0]) == 1);
		const WorldValueBits *three = worldValueBits(ft, kWorldBitsValue + 15);
		assert(three && three->vars[0] == 0x8000 + 276 && three->vars[1] == 0x8000 + 141 && three->vars[2] == 0x8000 + 142);
		assert(worldExportVersion("ft") >= kWorldExportVersion + 22); // (from 0525 a later version)
	}
	std::puts("PASS: from 0501 Full Throttle's room 46, its plaque and bit 193, the fender fitted as its script fits it, in the catalog, at version 47");
	// (From 0525) Full Throttle's cave's lever: room 50's 265 by the hand
	// read by bit 239, kept, not at the start; room 49's 255 and 261 by
	// var439 with 239 as their `also`; 254 by var439 and the cave ramp,
	// ridden with 239 set (a second row variable beside 56 = 2000); the
	// cave's way out (264) read by var439 alone; version 48.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int ft = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "ft")) ft = g;
		assert(ft >= 0);
		const int lever = 0x8000 + 239;
		assert(worldKeptValue(ft, lever) && worldKeptValueAs(ft, lever, 1) == 1 && worldKeptValueAs(ft, lever, 2) < 0 && !worldKeptStart(ft, lever));
		int pulled = 0, into = 0, out = 0, alsos = 0, set = 0, sentence = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != ft) continue;
			pulled += v.room == 50 && v.object == 265 && v.kind == kWorldVerbHand && !v.with && v.reads == lever && !v.need && !worldValueAlso(v);
			into += v.room == 49 && (v.object == 255 || v.object == 261) && v.kind == kWorldVerbWalk && !v.with && v.reads == 439 && worldValueAlso(v) == lever && !v.need;
			out += v.room == 50 && v.object == 264 && v.kind == kWorldVerbWalk && v.reads == 439 && !worldValueAlso(v);
			assert(!(v.reads == lever || worldValueAlso(v) == lever) || (v.room == 50 && v.object == 265) || (v.room == 49 && (v.object == 255 || v.object == 261)));
		}
		for (const WorldValueAlso &a : kWorldValueAlsos) alsos += a.game == ft && a.also == lever;
		for (const WorldRowVar &r : kWorldRowVars) {
			if (r.game != ft || r.room != 49 || r.object != 254 || r.kind != kWorldVerbWalk) continue;
			set += r.var == lever && r.value == 1;
			sentence += r.var == 56 && r.value == 2000;
		}
		int other = 0;
		for (const WorldRowVar &r : kWorldRowVars) other += r.game == ft && r.var == lever && !(r.room == 49 && r.object == 254);
		assert(pulled == 1 && into == 2 && out == 1 && alsos == 2 && set == 1 && sentence == 1 && !other);
		assert(worldLinkFrom(ft, 49, 255) && worldLinkFrom(ft, 49, 255)->target == 50 && worldLinkFrom(ft, 49, 261) && worldLinkFrom(ft, 49, 254)->target == 48);
		assert(worldExportVersion("ft") >= kWorldExportVersion + 23); // (from 0526 a later version)
	}
	std::puts("PASS: from 0525 Full Throttle's cave's lever (bit 239) read by room 49's ways into the cave and cleared by its way to the mine road, in the catalog, at version 48");
	// (From 0526) Full Throttle's room 51: the bike (278) kept touchable as
	// kWorldClassValue + 90 (its negative of class 32, shut as the game
	// starts it), the slots below it rows of no game (not asserted: other
	// patches fill them); its hand read by
	// + 90; 271 a door to room 95 at 467 read by bit 54 with 65 its `also`,
	// ridden through sentence script 2000; the ways back 467 (by 302 with
	// 303), 281 and 452 (358 given, of room 65) doors to room 51 at 278, each
	// played with bit 54 set; 54, 65, 302, 303 and 118 kept; 51 rooms (room 52
	// no place), 103 links;
	// version 49.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int ft = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "ft")) ft = g;
		assert(ft >= 0);
		const int classes = (int)(sizeof(kWorldKeptClasses) / sizeof(kWorldKeptClasses[0]));
		const int parked = kWorldClassValue + 90, mounted = 0x8000 + 54;
		const WorldKeptClass *bike = worldKeptClass(ft, parked);
		assert(classes >= 91 && bike->game == kWorldKeptClasses[90].game && bike->object == kWorldKeptClasses[90].object && bike->cls == kWorldKeptClasses[90].cls && bike->object == 278 && bike->cls == -32 && worldKeptClassNumber(*bike) == 32);
		assert(worldKeptClassValue(*bike, false) == 1 && worldKeptClassValue(*bike, true) == 0);
		for (int var : {parked, mounted, 0x8000 + 65, 0x8000 + 302, 0x8000 + 303, 0x8000 + 118}) assert(worldKeptValue(ft, var) && worldKeptValueAs(ft, var, 1) == 1 && worldKeptValueAs(ft, var, 2) < 0 && !worldKeptStart(ft, var));
		assert(!worldKeptValue(ft, 0x8000 + 309));
		int hand = 0, road = 0, field = 0, rock = 0, hideout = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != ft || v.with) continue;
			hand += v.room == 51 && v.object == 278 && v.kind == kWorldVerbHand && v.reads == parked && !v.need && !worldValueAlso(v);
			road += v.room == 51 && v.object == 271 && v.kind == kWorldVerbWalk && v.reads == mounted && worldValueAlso(v) == 0x8000 + 65 && !v.need;
			field += v.room == 95 && v.object == 467 && v.kind == kWorldVerbWalk && v.reads == 0x8000 + 302 && worldValueAlso(v) == 0x8000 + 303 && !v.need;
			rock += v.room == 53 && v.object == 281 && v.kind == kWorldVerbWalk && !v.reads && !v.need && !worldValueAlso(v);
			hideout += v.room == 90 && v.object == 452 && v.kind == kWorldVerbWalk && !v.reads && !v.need && !worldValueAlso(v);
		}
		assert(hand == 1 && road == 1 && field == 1 && rock == 1 && hideout == 1);
		int sentence = 0, onBike = 0;
		for (const WorldRowVar &r : kWorldRowVars) {
			if (r.game != ft) continue;
			sentence += r.room == 51 && r.object == 271 && r.kind == kWorldVerbWalk && r.var == 56 && r.value == 2000;
			onBike += r.kind == kWorldVerbWalk && r.var == mounted && r.value == 1 && ((r.room == 95 && r.object == 467) || (r.room == 53 && r.object == 281) || (r.room == 90 && r.object == 452));
			assert(!(r.room == 51 && r.object == 271 && r.var == mounted));
		}
		assert(sentence == 1 && onBike == 3);
		const WorldLink *out = worldLinkFrom(ft, 51, 271);
		assert(out && out->target == 95 && out->arrival == 467 && worldDoorVerb(ft, 51, 271) == kWorldVerbWalk);
		const int ways[3][2] = {{95, 467}, {53, 281}, {90, 452}};
		for (const auto &b : ways) {
			const WorldLink *back = worldLinkFrom(ft, b[0], b[1]);
			assert(back && back->target == 51 && back->arrival == 278);
		}
		assert(!worldLinkTo(ft, 53, 52) && !worldLinkTo(ft, 90, 52) && !worldLinkTo(ft, 95, 54) && worldMap(ft)->roomCount >= 51 && worldMap(ft)->linkCount >= 103 && [&]() { for (int i = 0; i < worldMap(ft)->roomCount; ++i) if (worldMap(ft)->rooms[i].room == 52) return false; return true; }());
		assert(worldExportVersion("ft") >= kWorldExportVersion + 24); // (a later version after)
	}
	std::puts("PASS: from 0526 Full Throttle's room 51: its bike parked (+ 90) and got on (bit 54), the road out (271) to the minefield or the hideout (bit 65), and the ways back (467 by 302 and 303, 281, 452, 358 given) to the bike, in the catalog, at version 49");
	// (From 0527) Full Throttle's room 54: 294's look, 286's hand (with bit
	// 241 its `also`) and 288's hand (with 119) by bit 118; 241, 242, 119,
	// 120 to 129 and 206 kept, none at the start; 241 cleared by the room's
	// entry, its entry's scripts run again; the guard's talk (292) a row of
	// kWorldTalks with its eleven questions asked once; the bunny and 288
	// carried late; kept classes still 91; version 50.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int ft = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "ft")) ft = g;
		assert(ft >= 0);
		const int sent = 0x8000 + 118, away = 0x8000 + 241;
		int look = 0, bunny = 0, pick = 0, rows = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != ft || v.room != 54) continue;
			++rows;
			look += v.object == 294 && v.kind == kWorldVerbLook && !v.with && v.reads == sent && !worldValueAlso(v) && !v.need;
			bunny += v.object == 286 && v.kind == kWorldVerbHand && !v.with && v.reads == sent && worldValueAlso(v) == away && !v.need;
			pick += v.object == 288 && v.kind == kWorldVerbHand && !v.with && v.reads == sent && worldValueAlso(v) == 0x8000 + 119 && !v.need;
		}
		assert(rows >= 3 && look == 1 && bunny == 1 && pick == 1); // (a shared table: later rows of room 54 too)
		for (int var : {away, 0x8000 + 242, 0x8000 + 119, 0x8000 + 206}) assert(worldKeptValue(ft, var) && worldKeptValueAs(ft, var, 1) == 1 && !worldKeptStart(ft, var));
		int onces = 0;
		for (const WorldTalkOnce &o : kWorldTalkOnces) onces += o.game == ft && ((o.var >= 0x8000 + 120 && o.var <= 0x8000 + 129) || o.var == 0x8000 + 206);
		assert(!onces); // (its questions no own values: each talk his first, as Mo's; see kWorldTalks)
		for (int bit = 120; bit <= 129; ++bit) assert(worldKeptValue(ft, 0x8000 + bit));
		int talks = 0, entries = 0, live = 0, late = 0;
		for (const WorldTalk &t : kWorldTalks) if (t.game == ft && t.room == 54) { ++talks; assert(t.object == 292 && t.kind == kWorldVerbTalk && !t.costume && !t.reads && !t.gives); }
		for (const WorldEntryValue &e : kWorldEntryValues) if (e.game == ft && e.room == 54 && e.var == away) { ++entries; assert(!e.value && !e.unless); }
		for (const WorldLiveEntry &l : kWorldLiveEntries) live += l.game == ft && l.room == 54;
		for (const WorldLateCarried &l : kWorldLateCarried) late += l.game == ft && (l.thing == 471 || l.thing == 288);
		assert(talks == 1 && entries == 1 && live == 1 && late == 2);
		assert((int)(sizeof(kWorldKeptClasses) / sizeof(kWorldKeptClasses[0])) >= 91 && worldExportVersion("ft") >= kWorldExportVersion + 25); // (later rows and versions after)
	}
	std::puts("PASS: from 0527 Full Throttle's room 54: the guard looking away (bit 241), the bunny and 288 by bit 118, the guard's talk, in the catalog, at version 50");
	// (From 0630) Full Throttle's RC car (kWorldRcDrives): one row, room
	// 54's 293 by verb 39 with 482, or 287's hand; bits 116, 197, 194 and
	// 118 kept (only 1), var461 1 to 4; 482 given up (owner 0); 284's walk
	// read by 116; its box sets those of 2006 and room 55's entry; version
	// 51 (provisional).
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int ft = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "ft")) ft = g;
		assert(ft >= 0);
		int rows = 0;
		for (const WorldRcDrive &d : kWorldRcDrives) rows += d.game == ft;
		assert(rows == 1 && worldRcDrive(ft, 54) && worldRcDrive(ft, 55) && worldRcDrive(ft, 55)->room == worldRcDrive(ft, 54)->room && worldRcDrive(ft, 55)->toRoom == worldRcDrive(ft, 54)->toRoom && worldRcDrive(ft, 55)->door == worldRcDrive(ft, 54)->door && !worldRcDrive(ft, 53) && !worldRcDrive(ft + 1, 54));
		const WorldRcDrive &d = *worldRcDrive(ft, 54);
		assert(d.room == 54 && d.starter == 293 && d.starterVerb == 39 && d.hand == 287 && d.item == 482 && d.door == 285 && d.toRoom == 55 && d.costume == 199);
		assert(d.keep == 0x8000 + 116 && d.battery == 0x8000 + 197 && d.ended == 0x8000 + 194 && d.goal == 0x8000 + 118 && d.off == 0x8000 + 115);
		assert(d.goalBox == 15 && d.offBox == 8 && d.deepBox == 9 && d.limitVar == 461 && d.limit == 4 && d.limitBoxes[0] == 21 && d.limitBoxes[1] == 22);
		assert(d.boxes[0].room == 54 && d.boxes[0].onFirst == 13 && d.boxes[0].onLast == 23 && d.boxes[0].offFirst == 1 && d.boxes[0].offLast == 12 && d.boxes[0].offToo == 24 && d.boxes[0].offAfter == 12);
		assert(d.boxes[1].room == 55 && d.boxes[1].onFirst == 8 && d.boxes[1].onLast == 15 && d.boxes[1].offFirst == 1 && d.boxes[1].offLast == 7 && !d.boxes[1].offToo);
		assert(d.untouched[0] == 287 && d.untouched[1] == 284);
		for (int bit : {d.keep, d.battery, d.ended, d.goal, (int)kWorldThingOwned + d.item})
			assert(worldKeptValue(ft, bit) && worldKeptValueAs(ft, bit, 1) == 1 && worldKeptValueAs(ft, bit, 2) < 0 && !worldKeptStart(ft, bit));
		assert(worldKeptValue(ft, d.limitVar) && worldKeptValueAs(ft, d.limitVar, 4) == 4 && worldKeptValueAs(ft, d.limitVar, 5) < 0);
		assert(worldThingOwner(ft, kWorldThingOwned + d.item) && worldThingOwner(ft, kWorldThingOwned + d.item)->owner == 0);
		int refused = 0, other = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != ft) continue;
			refused += v.room == 54 && v.object == 284 && v.kind == kWorldVerbWalk && !v.with && v.reads == d.keep && !v.need && !worldValueAlso(v);
			other += (v.reads == d.keep || worldValueAlso(v) == d.keep) && !(v.room == 54 && v.object == 284);
		}
		assert(refused == 1 && !other);
		assert(worldExportVersion("ft") >= kWorldExportVersion + 26);
	}
	std::puts("PASS: from 0630 Full Throttle's RC car (kWorldRcDrives: 293 with 482 or 287's hand; bits 116, 197, 194 and 118, var461 to 4 kept; 284 refused while driven), in the catalog, at version 51");
	// (From 0631) Full Throttle's minefield (kWorldMines): one row, room 95's
	// 468, 467, 482, 469, 288, 471 and nine more, costume 323, goal box 11,
	// box 10 off on release; its bits kept (only 1), 195 kept as cleared
	// (kWorldKeptStarts 1, its export preset so: kWorldPresetVars); the entry's
	// 290 and 300 kept; kWorldKeptClasses + 320 to + 322 (482 and 469 by their
	// class 32 taken, 468 by it given), each kept; its version 52
	// (provisional). Shared tables: at least.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int ft = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "ft")) ft = g;
		assert(ft >= 0);
		int rows = 0;
		for (const WorldMines &m : kWorldMines) rows += m.game == ft;
		assert(rows == 1 && worldMines(ft, 95) && worldMinesOf(ft) && worldMinesOf(ft)->room == 95 && worldMinesOf(ft)->field == worldMines(ft, 95)->field && !worldMines(ft, 54) && !worldMines(ft + 1, 95));
		const WorldMines &m = *worldMines(ft, 95);
		assert(m.field == 468 && m.wayBack == 467 && m.battery == 482 && m.shown == 469 && m.releaser == 288 && m.firstCarried == 471 && m.carriedCount == 10);
		assert(m.costume == 323 && m.goalBox == 11 && m.boxOff == 10 && m.firstVisit == 0x8000 + 290 && m.secondVisit == 0x8000 + 300);
		const int bits[5] = {195, 196, 200, 302, 110};
		for (int k = 0; k < 5; ++k) assert(m.bits[k] == 0x8000 + bits[k]);
		for (int var : {m.bits[0], m.bits[1], m.bits[2], m.bits[3], m.bits[4], m.firstVisit, m.secondVisit, m.batteryTouch, m.shownTouch, m.fieldUntouched})
			assert(worldKeptValue(ft, var) && worldKeptValueAs(ft, var, 1) == 1 && worldKeptValueAs(ft, var, 0) == 0 && worldKeptValueAs(ft, var, 2) < 0);
		assert(worldKeptStart(ft, m.bits[0]) == 1 && !worldKeptStart(ft, m.bits[1]) && !worldKeptStart(ft, m.bits[3]));
		int preset = 0;
		for (const WorldPresetVar &p : kWorldPresetVars) preset += p.game == ft && p.var == m.bits[0] && p.value == 1;
		assert(preset == 1);
		const int classes = (int)(sizeof(kWorldKeptClasses) / sizeof(kWorldKeptClasses[0]));
		assert(classes >= 323 && m.batteryTouch == kWorldClassValue + 320 && m.shownTouch == kWorldClassValue + 321 && m.fieldUntouched == kWorldClassValue + 322);
		const WorldKeptClass *battery = worldKeptClass(ft, m.batteryTouch), *shown = worldKeptClass(ft, m.shownTouch), *field = worldKeptClass(ft, m.fieldUntouched);
		assert(battery && battery->object == 482 && battery->cls == -32 && shown && shown->object == 469 && shown->cls == -32 && field && field->object == 468 && field->cls == 32);
		assert(worldKeptClassHas(*field, 1) && !worldKeptClassHas(*battery, 1) && worldKeptClassValue(*battery, false) == 1);
		assert(worldKeptClass(ft, kWorldClassValue + 90) && worldKeptClass(ft, kWorldClassValue + 90)->object == 278); // (0526's bike where it was)
		assert(worldExportVersion("ft") >= kWorldExportVersion + 27);
	}
	std::puts("PASS: from 0631 Full Throttle's minefield (kWorldMines: room 95, its bits and kept classes + 320 to + 322, 195 kept as cleared), in the catalog, at version 52");
	// (From 0633) Full Throttle's Corley Motors lobby (kWorldBlinkWindows):
	// one row, room 61's counter (local script 2000: vars 499 to 502 at 1,
	// 3, 5 on 330 to 333) blinking bit 192 on 34 frames of every 115 from
	// frame 40; the kick (verb 5, push) on 322 to 327 sampled 7 frames after
	// the walk from the press, at x 52 to 61; bit 17 and 321's class 28 (its
	// kept class at kWorldClassValue + 323) kept, 192 never; 321's walk by
	// that class and bit 304: room 62 at 337, or global script 191's scene
	// and back; version 53 (provisional). Shared tables at least; rows found
	// by their fields.
	{
		using namespace WorldCatalog;
		const int games = (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0]));
		int ft = -1;
		for (int g = 0; g < games; ++g) if (sameId(kWorldGames[g].gameid, "ft")) ft = g;
		assert(ft >= 0);
		int rows = 0;
		for (const WorldBlinkWindow &b : kWorldBlinkWindows) rows += b.game == ft;
		assert(rows == 1 && worldBlinkWindow(ft, 61) && !worldBlinkWindow(ft, 62) && !worldBlinkWindow(ft + 1, 61));
		const WorldBlinkWindow &b = *worldBlinkWindow(ft, 61);
		assert(b.room == 61 && b.script == 2000 && b.vars[0] == 499 && b.vars[3] == 502 && b.values[0] == 1 && b.values[1] == 3 && b.values[2] == 5);
		assert(b.objects[0] == 330 && b.objects[1] == 331 && b.objects[2] == 332 && b.objects[3] == 333 && b.bit == 0x8000 + 192);
		assert(b.on == 34 && b.cycle == 115 && b.first == 40 && b.frameTicks == 6 && b.delayFrames == 2 && b.delaySeconds == 3);
		assert(b.on == b.delayFrames + b.delaySeconds * 60 / b.frameTicks + 2 && b.cycle == 3 * 3 * 3 * 3 + b.on && b.first == 27 + 9 + 3 + 1);
		assert(b.kickScript == 2001 && b.kickFirst == 322 && b.kickLast == 327 && b.kind == kWorldVerbPush && b.pressVars[0] == 234 && b.pressVars[1] == 235);
		assert(b.dx == -23 && b.dy == 17 && b.xMin == 52 && b.xMax == 61 && b.sample == 7 && b.done == 0x8000 + 17);
		assert(b.opened[0][0] == 328 && b.opened[0][1] == 1 && b.opened[1][0] == 329 && b.opened[1][1] == 11);
		assert(b.door == 321 && b.doorClass == kWorldClassValue + 323 && b.doorBit == 0x8000 + 304 && b.away == 191 && b.ahead == 62 && b.aheadAt == 337);
		// (The kick's things, its verb only.)
		for (int t = 321; t <= 328; ++t) assert(!worldBlinkKick(ft, 61, t, kWorldVerbPush) == (t < 322 || t > 327));
		assert(!worldBlinkKick(ft, 61, 323, kWorldVerbLook) && !worldBlinkKick(ft, 62, 323, kWorldVerbPush) && worldBlinkBit(ft, b.bit) && !worldBlinkBit(ft, b.done) && !worldBlinkBit(ft + 1, b.bit));
		// (The count by frames: all-first at 0, a step a frame, held on
		// through the window, wrapping at 115; its digits by the step.)
		bool on = true;
		assert(worldBlinkStep(b, 0, on) == 1 && !on);
		assert(worldBlinkStep(b, 39, on) == 40 && !on);
		assert(worldBlinkStep(b, 40, on) == 40 && on && worldBlinkStep(b, 73, on) == 40 && on);
		assert(worldBlinkStep(b, 74, on) == 41 && !on && worldBlinkStep(b, 114, on) == 81 % 81 && !on);
		assert(worldBlinkStep(b, 115, on) == 1 && !on && worldBlinkStep(b, 115 + 40, on) == 40 && on);
		for (int k = 0; k < 4; ++k) assert(worldBlinkDigit(b, 40, k) == 3 && worldBlinkDigit(b, 0, k) == 1);
		assert(worldBlinkDigit(b, 80, 0) == 5 && worldBlinkDigit(b, 1, 3) == 3 && worldBlinkDigit(b, 1, 2) == 1);
		// (Its kept class: the row at + 323, 321 class 28; the rows of other
		// patches between not asserted.)
		const int classes = (int)(sizeof(kWorldKeptClasses) / sizeof(kWorldKeptClasses[0]));
		assert(classes >= 324 && kWorldKeptClasses[323].game == 7 && kWorldKeptClasses[323].object == 321 && kWorldKeptClasses[323].cls == 28);
		const WorldKeptClass *exit = worldKeptClass(ft, b.doorClass);
		assert(exit && exit->object == 321 && exit->cls == 28 && worldKeptClassNumber(*exit) == 28);
		for (int bit : {b.done, b.doorClass, b.doorBit, b.bit})
			assert(worldKeptValue(ft, bit) && worldKeptValueAs(ft, bit, 1) == 1 && worldKeptValueAs(ft, bit, 2) < 0 && !worldKeptStart(ft, bit));
		// (The readers: each kick by 192 with 17, 321's walk by the class
		// with 304; the press its rows' vars, (80, 103).)
		int kicks = 0, walks = 0, also = 0, pressed = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != ft || v.room != 61) continue;
			kicks += v.object >= 322 && v.object <= 327 && v.kind == kWorldVerbPush && !v.with && v.reads == b.bit && worldValueAlso(v) == b.done;
			walks += v.object == 321 && v.kind == kWorldVerbWalk && !v.with && v.reads == b.doorClass && worldValueAlso(v) == b.doorBit;
		}
		for (const WorldValueReader &v : kWorldValueReaders) also += v.game == ft && (v.reads == b.bit || worldValueAlso(v) == b.bit) && !(v.room == 61 && v.object >= 322 && v.object <= 327);
		for (const WorldRowVar &r : kWorldRowVars)
			pressed += r.game == ft && r.room == 61 && r.object >= 322 && r.object <= 327 && r.kind == kWorldVerbPush && ((r.var == 234 && r.value == 80) || (r.var == 235 && r.value == 103));
		assert(kicks == 6 && walks == 1 && !also && pressed == 12);
		int back = 0;
		for (const WorldComesBack &c : kWorldComesBacks) back += c.game == ft && c.script == 191;
		assert(back == 1);
		assert(worldExportVersion("ft") >= kWorldExportVersion + 28);
	}
	std::puts("PASS: from 0633 Full Throttle's Corley Motors lobby (kWorldBlinkWindows: bit 192 on 34 frames of 115 from 40; the kick on 322 to 327 at x 52 to 61; bit 17 and 321's class 28 kept; 321 into room 62 by bit 304 or script 191's scene and back), in the catalog, at version 53");
	// (From 0397) Fate of Atlantis's Tikal past the lamp: its talks' choices
	// (165, verbs 120 to 128) and a Talk to one of its cast its place's talk
	// script (kWorldTalkPeople: 176, by 164); its rows, each one of its cast
	// in room 76 or there by kWorldCastWhiles: Sternhart by 165 (begun with
	// 149), the parrot by 212 (begun with 149 and 150, 212 cleared by room 76's
	// entry, kWorldEntryValues), Sophia in the temple by 184 and 174; Sophia
	// there always at Tikal, Sternhart in the temple by 184 unless 174, gone
	// from room 76 by 167 and for good by 174; Sophia's actor 2 the cast's 12
	// in its talks (worldTalkSpeakerCostume), not in its things'
	// (worldSpeakerCostume: 28 as before); the elephant's nose pulled by 174 (its
	// tomb opened, Sternhart taking the disk); every value kept, 212 at its eight; its export's version 36
	// on. No other game has a row of kWorldTalkPeople.
	{
		using namespace WorldCatalog;
		const int atlantis = 4;
		assert(sameId(kWorldGames[atlantis].gameid, "atlantis") && worldExportVersion("atlantis") >= 36);
		const WorldTalkChoices *how = worldTalkChoices(atlantis);
		const WorldTalkPerson *people = worldTalkPerson(atlantis);
		assert(how && how->choice == 165 && how->first == 120 && how->last == 128 && people && people->with == 176 && people->script == 164 && !worldTalkIcons(atlantis));
		assert(sizeof(kWorldTalkPeople) / sizeof(kWorldTalkPeople[0]) == 1);
		for (int g = 0; g < (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0])); ++g) assert(g == atlantis || !worldTalkPerson(g));
		auto talkOf = [&](int room, int costume) {
			const WorldTalk *found = nullptr;
			for (const WorldTalk &t : kWorldTalks) if (t.game == atlantis && t.room == room && t.object == kWorldPersonThing + costume && t.kind == kWorldVerbTalk && t.costume == costume) found = &t;
			return found;
		};
		const WorldTalk *sternhart = talkOf(76, 62), *parrot = talkOf(76, 72), *sophia = talkOf(77, 12);
		assert(sternhart && sternhart->reads == 0x8000 + 165 && !sternhart->also[0] && !sternhart->gives);
		assert(parrot && parrot->reads == 212 && !parrot->also[0] && sophia && sophia->reads == 0x8000 + 184 && sophia->also[0] == 0x8000 + 174 && !sophia->also[1]);
		int rows = 0;
		for (const WorldTalk &t : kWorldTalks) rows += t.game == atlantis && t.room != 27 && t.room != 29; // (from 0550 Monte Carlo's: its own case; from 0556 the market's likewise)
		assert(rows == 6); // (from 0399 the office's arrival too; from 0400 Costa's door; from 0448 Sophia on the Azores: see the end)
		int begins = 0;
		for (const WorldTalkBegin &b : kWorldTalkBegins) {
			if (b.game != atlantis || b.room == 1 || b.room == 27 || b.room == 29) continue; // (from 0399 the office's: see the end; from 0550 Monte Carlo's: its own case; from 0556 the market's)
			++begins;
			assert(b.room == 76 && b.value == 1 && !b.x && !b.y && (b.var == 0x8000 + 149 || (b.var == 0x8000 + 150 && b.object == kWorldPersonThing + 72)));
		}
		assert(begins == 3);
		int entries = 0;
		for (const WorldEntryValue &e : kWorldEntryValues) if (e.game == atlantis) { ++entries; assert(((e.room == 76 && e.var == 212) || (e.room == 77 && e.var == 0x8000 + 167)) && e.value == 0); } // (from 0398 two: the temple's 167)
		assert(entries == 2);
		const short title[8] = {1, 2, 3, 4, 5, 6, 7, 8};
		for (short v : title) assert(worldKeptValueAs(atlantis, 212, v) == v);
		assert(worldKeptValueAs(atlantis, 212, 9) == -1);
		for (int bit : {165, 167, 174, 184}) assert(worldKeptValue(atlantis, 0x8000 + bit) && worldKeptValueAs(atlantis, 0x8000 + bit, 1) == 1 && worldKeptValueAs(atlantis, 0x8000 + bit, 2) == -1);
		int along = 0, inside = 0;
		for (const WorldCastWhile &w : kWorldCastWhiles) {
			if (w.game != atlantis) continue;
			along += w.costume == 12 && !w.var && !w.unless && (w.room == 76 || w.room == 77);
			inside += w.costume == 62 && w.room == 77 && w.var == 0x8000 + 184 && w.unless == 0x8000 + 174;
		}
		assert(along == 2 && inside == 1);
		int busy = 0, gone = 0;
		for (const WorldCastGone &c : kWorldCastGones) {
			busy += c.game == atlantis && c.costume == 62 && c.var == 0x8000 + 167 && c.room == 76;
			gone += c.game == atlantis && c.costume == 62 && c.var == 0x8000 + 174 && !c.room;
		}
		assert(busy == 1 && gone == 1);
		const WorldCastActor *her = worldCastActor(atlantis, 12);
		assert(her && her->actor == 2 && her->color == 13 && worldTalkSpeakerCostume(atlantis, 2, 28) == 12 && worldSpeakerCostume(atlantis, 2, 28) == 28);
		assert(worldTalkSpeakerCostume(atlantis, 11, 62) == 62 && worldTalkSpeakerCostume(atlantis, 2, 0) == 0 && worldTalkSpeakerCostume(1, 6, 16) == 16);
		int nose = 0;
		for (const WorldValueReader &v : kWorldValueReaders)
			nose += v.game == atlantis && v.room == 77 && v.object == 1054 && v.kind == kWorldVerbPull && !v.with && !v.need && v.reads == 0x8000 + 174;
		assert(nose == 1);
	}
	std::puts("PASS: from 0397 Fate of Atlantis's Tikal past the lamp in the catalog (Sternhart's, the parrot's and Sophia's talks, Sophia along, Sternhart busy and gone with the tomb opened)");
	// (From 0398) Fate of Atlantis's Sternhart kept busy (bit 167) no longer
	// as its game ends it: the temple (room 77) come back into, its entry
	// clearing 167 (kWorldEntryValues), and a talk begun there, room 77's
	// local 205 ending then (kWorldTalkClears, its talks' `with` 176 by
	// kWorldTalkPeople); 167 still a value kept, and the temple's row still
	// Sophia's; no other game has a row of kWorldTalkClears; its export's
	// version 37 on.
	{
		using namespace WorldCatalog;
		const int atlantis = 4;
		assert(sameId(kWorldGames[atlantis].gameid, "atlantis") && worldExportVersion("atlantis") >= 37);
		int temple = 0;
		for (const WorldEntryValue &e : kWorldEntryValues) temple += e.game == atlantis && e.room == 77 && e.var == 0x8000 + 167 && e.value == 0;
		assert(temple == 1);
		int clears = 0;
		for (const WorldTalkClear &w : kWorldTalkClears) {
			assert(w.game == atlantis && worldTalkPerson(w.game) && worldKeptValue(w.game, w.var));
			clears += w.room == 77 && w.var == 0x8000 + 167 && w.script == 205;
		}
		assert(clears == 1 && sizeof(kWorldTalkClears) / sizeof(kWorldTalkClears[0]) == 1);
		int sophia = 0;
		for (const WorldTalk &t : kWorldTalks) sophia += t.game == atlantis && t.room == 77 && t.object == kWorldPersonThing + 12 && worldCastActor(atlantis, t.costume) && worldCastActor(atlantis, t.costume)->actor == 2;
		assert(sophia == 1);
	}
	std::puts("PASS: from 0398 Fate of Atlantis's Sternhart kept busy no longer, the temple come back into or Sophia talked to there, in the catalog");
	// (From 0399) Fate of Atlantis's path chosen in Indy's office: room 1's
	// arrival a talk by the Lost Dialogue carried (937, kWorldCarriedValues'
	// row of room 68), its least 1, also by bit 210 (kept), begun with New
	// York done (bit 211), Marcus met (77) and come in from the hall (224 at
	// 2), none of them kept (the export's only); its place's talk over only
	// with the cursor shown (kWorldTalkCursors) and its card loaded back at
	// once (kWorldTalkReloads); Sophia there while it is carried but on a path
	// not the team's; 238 kept as its start's opening leaves it (3: kept 0),
	// the fists' 2 and the wits' 1; its beads its money (229, 933, verb 250),
	// never a value kept too; the jar's row by 238; its export's version 38
	// on. No other game has a row of kWorldTalkCursors.
	{
		using namespace WorldCatalog;
		const int atlantis = 4;
		assert(sameId(kWorldGames[atlantis].gameid, "atlantis") && worldExportVersion("atlantis") >= 38);
		const WorldTalk *office = worldArrivalTalkRow(atlantis, 1);
		const WorldCarriedValue *dialogue = office ? worldCarriedValue(atlantis, office->reads) : nullptr;
		assert(office && office->kind == kWorldVerbWalk && !office->costume && !office->gives && office->also[0] == 0x8000 + 210 && !office->also[1]);
		assert(dialogue && dialogue->things[0] == 937 && dialogue->rooms[0] == 68 && !dialogue->things[1] && worldCarriedRoom(atlantis, 937) == 68);
		const WorldTalkElsewhere *e = worldTalkElsewhere(atlantis, 1, kWorldArrivalAnswer, kWorldVerbWalk);
		assert(e && e->least == 1 && !e->rooms[0] && worldKeptValue(atlantis, 0x8000 + 210) && worldKeptValueAs(atlantis, 0x8000 + 210, 1) == 1);
		int begins = 0;
		for (const WorldTalkBegin &b : kWorldTalkBegins) {
			if (b.game != atlantis || b.room != 1) continue;
			++begins;
			assert(b.object == kWorldArrivalAnswer && !worldKeptValue(atlantis, b.var) && !b.x && !b.y &&
				((b.var == 0x8000 + 211 && b.value == 1) || (b.var == 0x8000 + 77 && b.value == 1) || (b.var == 224 && b.value == 2)));
		}
		assert(begins == 3 && worldTalkCursor(atlantis, 1) && !worldTalkCursor(atlantis, 77) && worldTalkReloads(atlantis) && worldTalkReloads(5));
		for (int g = 0; g < (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0])); ++g) for (int room = 0; room < 256; ++room) assert(g == atlantis || !worldTalkCursor(g, room));
		int office12 = 0;
		for (const WorldCastWhile &w : kWorldCastWhiles) office12 += w.game == atlantis && w.room == 1 && w.costume == 12 && w.var == office->reads && w.unless == 238;
		assert(office12 == 1);
		assert(worldKeptValue(atlantis, 238) && worldKeptStart(atlantis, 238) == 3 && worldKeptValueAs(atlantis, 238, 1) == 1 && worldKeptValueAs(atlantis, 238, 2) == 2 && worldKeptValueAs(atlantis, 238, 3) == -1);
		const WorldMoney *beads = worldMoney(atlantis);
		assert(beads && beads->var == 229 && beads->room == 68 && beads->object == 933 && beads->names == 250 && worldMoneyValue(atlantis, 229) && !worldKeptValue(atlantis, 229));
		const WorldMoney *eight = worldMoney(1);
		assert(eight && eight->var == 305 && !worldKeptValue(1, 305) && sizeof(kWorldMoneys) / sizeof(kWorldMoneys[0]) == 5); // (from 0491 3: Monkey Island's pieces of eight; from 0570 4: the Last Crusade's marks; from 0590 5: The Dig's life crystals)
		int jar = 0, box = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			jar += v.game == atlantis && v.room == 73 && v.object == 999 && v.kind == kWorldVerbPickUp && !v.with && !v.need && v.reads == 238 && !worldValueAlso(v);
			box += v.game == atlantis && v.object == 830;
		}
		assert(jar == 1 && box == 0);
	}
	std::puts("PASS: from 0399 Fate of Atlantis's path chosen in Indy's office (the Lost Dialogue carried, Sophia's talk, 238 kept) and its beads, a money the jar adds to, in the catalog");
	// (From 0400) Where Fate of Atlantis's Lost Dialogue lies: Costa's talk
	// (room 19) by his door's Open (209), read by Sophia's word of a trade
	// (bit 137, kept) and also by the figurine carried (277, the next row of
	// kWorldCarriedValues, room 26) and 233 (kept 1 to 5); bits 217 to 219
	// kept, the one group of kWorldTalkChances (no other game has one, no
	// value in two); Barnett College's rows: the case of room 4 (65, its
	// class 6 kept as cleared, the next kWorldKeptClasses row, + 37), its
	// Open and Close and the urn's (68) by it, the urn's Pick up by it, the
	// urn on the dusty chest (room 5, 83) by 217, played the chest's way
	// (kWorldHandsOns, its only row), the chest revealed for it; the urn
	// carried late; the Lost Dialogue given from room 68 (kWorldGivenFroms,
	// its only row); its export's version 39 on.
	{
		using namespace WorldCatalog;
		const int atlantis = 4;
		assert(sameId(kWorldGames[atlantis].gameid, "atlantis") && worldExportVersion("atlantis") >= 39);
		const WorldTalk *costa = nullptr;
		for (const WorldTalk &t : kWorldTalks) if (t.game == atlantis && t.room == 19 && t.object < kWorldPersonThing) { assert(!costa); costa = &t; } // (from 0448 Sophia's there too: see below)
		assert(costa && costa->object == 209 && costa->kind == kWorldVerbOpen && !costa->costume && !costa->gives && costa->reads == 0x8000 + 137);
		assert(costa->also[0] == kWorldCarriedValue + 11 && costa->also[1] == 233 && !costa->also[2]);
		const WorldCarriedValue *figurine = worldCarriedValue(atlantis, costa->also[0]);
		assert(figurine && figurine == &kWorldCarriedValues[11] && figurine->things[0] == 277 && figurine->rooms[0] == 26 && !figurine->things[1]);
		assert(worldKeptValue(atlantis, 0x8000 + 137) && worldKeptValue(atlantis, 233) && worldKeptValueAs(atlantis, 233, 5) == 5 && worldKeptValueAs(atlantis, 233, 6) == -1);
		const WorldTalkChance *lies = worldTalkChance(atlantis, 0x8000 + 218);
		assert(lies && sizeof(kWorldTalkChances) / sizeof(kWorldTalkChances[0]) == 1 && worldTalkChance(atlantis, 0x8000 + 217) == lies && worldTalkChance(atlantis, 0x8000 + 219) == lies);
		assert(!worldTalkChance(atlantis, 233) && !worldTalkChance(atlantis, 0) && !worldTalkChance(1, 0x8000 + 217));
		for (int k = 0; k < kWorldTalkChanceMost; ++k) {
			assert(!lies->vars[k] == (k == 3));
			if (lies->vars[k]) assert(worldKeptValue(atlantis, lies->vars[k]) && worldKeptValueAs(atlantis, lies->vars[k], 1) == 1);
		}
		const WorldKeptClass *kase = worldKeptClass(atlantis, kWorldClassValue + 37);
		assert(kase && kase->object == 65 && kase->cls == -6 && worldKeptValue(atlantis, kWorldClassValue + 37) && !worldKeptClass(atlantis, kWorldClassValue + 38));
		int caseRows = 0, chest = 0, others = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != atlantis || (v.room != 4 && v.room != 5)) continue;
			if (v.room == 4) {
				++caseRows;
				assert(v.reads == kWorldClassValue + 37 && !v.with && !v.need && ((v.object == 65 && (v.kind == kWorldVerbOpen || v.kind == kWorldVerbClose)) ||
					(v.object == 68 && (v.kind == kWorldVerbOpen || v.kind == kWorldVerbClose || v.kind == kWorldVerbPickUp))));
			} else {
				++chest;
				assert(v.object == 83 && v.kind == kWorldVerbUse && v.with == 68 && v.reads == 0x8000 + 217 && !v.need && !worldValueAlso(v));
			}
		}
		for (const WorldValueReader &v : kWorldValueReaders) others += v.game == atlantis && v.room == 6; // (from 0485 room 7's, from 0486 room 3's: see their cases)
		assert(caseRows == 5 && chest == 1 && !others);
		assert(worldValueRevealed(atlantis, 5, 83) && worldHandsOn(atlantis, 5, 83, 68) && !worldHandsOn(atlantis, 5, 68, 83) && sizeof(kWorldHandsOns) / sizeof(kWorldHandsOns[0]) == 3); // (from 0512 three: the figurine with a bead; from 0486 the furnace's too)
		int late = 0;
		for (const WorldLateCarried &l : kWorldLateCarried) late += l.game == atlantis && l.thing == 68;
		assert(late == 1 && sizeof(kWorldGivenFroms) / sizeof(kWorldGivenFroms[0]) == 6 /* (from 0499 the stones: see its case; from 0642 Zak's 46; from 0643 the yellow crystal) */ && kWorldGivenFroms[0].game == atlantis && kWorldGivenFroms[0].room == 68 && kWorldGivenFroms[0].thing == 937);
	}
	std::puts("PASS: from 0400 where Fate of Atlantis's Lost Dialogue lies (Costa's talk, picked by chance, 217 to 219 kept) and Barnett College's urn on the dusty chest giving it, in the catalog");
	// (From 0448) Fate of Atlantis's Sophia on the Azores: there always in
	// room 19 (kWorldCastWhiles' last row); Indy's talk with her there (her
	// cast's costume 12, Talk) read by bit 137 and also by the figurine
	// carried and 233, as Costa's; its switch to her (kWorldTalkSwitches, its
	// only row): actor 2, Costa's door's Open (209), global 80 with 1 back;
	// no other talk switches; its export's version 40 on.
	{
		using namespace WorldCatalog;
		const int atlantis = 4;
		assert(sameId(kWorldGames[atlantis].gameid, "atlantis") && worldExportVersion("atlantis") >= 40);
		const WorldTalk *her = nullptr;
		for (const WorldTalk &t : kWorldTalks) if (t.game == atlantis && t.room == 19 && t.object >= kWorldPersonThing) { assert(!her); her = &t; }
		assert(her && her->object == kWorldPersonThing + 12 && her->costume == 12 && her->kind == kWorldVerbTalk && !her->gives && her->reads == 0x8000 + 137);
		assert(her->also[0] == kWorldCarriedValue + 11 && her->also[1] == 233 && !her->also[2]);
		const WorldCastWhile &last = kWorldCastWhiles[sizeof(kWorldCastWhiles) / sizeof(kWorldCastWhiles[0]) - 1];
		assert(last.game == atlantis && last.room == 19 && last.costume == 12 && !last.var && !last.unless);
		const WorldTalkSwitch *sw = worldTalkSwitch(atlantis, 19, kWorldPersonThing + 12);
		assert(sw && sizeof(kWorldTalkSwitches) / sizeof(kWorldTalkSwitches[0]) == 1 && sw->actor == 2 && sw->kind == kWorldVerbOpen && sw->on == 209 && sw->script == 80 && sw->back == 1);
		assert(worldCastActor(atlantis, 12) && worldCastActor(atlantis, 12)->actor == sw->actor);
		assert(!worldTalkSwitch(atlantis, 19, 209) && !worldTalkSwitch(atlantis, 77, kWorldPersonThing + 12) && !worldTalkSwitch(5, 19, kWorldPersonThing + 12));
	}
	std::puts("PASS: from 0448 Fate of Atlantis's Sophia on the Azores (there always, Indy's talk with her, played a while by its switch to her, kWorldTalkSwitches) in the catalog");
	// (From 0461) The mansion's Edsel launched with no meteor in its trunk
	// (kWorldCloseUps): the sky's film (16, 340, 46) a second time, after the
	// meteor's, shown with the key while 162 is not at 2 (`value` -2), 152 at 1
	// kept at its end, the one played put in room 52 (`goes`, a place of the
	// map); each of the Edsel's films shown by a verb shutting the trunk (151)
	// first, and no other row with `goes` or `shuts`, nor a negative `value`.
	// The ways into the garage (kWorldValueWays) from the pool deck and the lab
	// into room 52 at its door with 152 at 1, doors of the map. The quarter (221) used up by both of
	// Meteor Mess's films (`takes`). Version 52 on.
	{
		using namespace WorldCatalog;
		const int maniac = 10;
		assert(sameId(kWorldGames[maniac].gameid, "maniac") && worldExportVersion("maniac") >= 52);
		const WorldMap *map = worldMap(maniac);
		auto placed = [&](int room) { bool in = false; for (int r = 0; map && r < map->roomCount; ++r) in = in || map->rooms[r].room == room; return in; };
		auto linked = [&](int room, int door, int to) { bool in = false; for (int i = 0; map && i < map->linkCount; ++i) in = in || (map->links[i].room == room && map->links[i].object == door && map->links[i].target == to); return in; };
		int sky = 0, empty = 0, shut = 0, quarter = 0;
		for (const WorldCloseUp &c : kWorldCloseUps) {
			if (c.game == maniac && c.room == 16 && c.object == 340 && c.closeUp == 46 && c.value == 2) { assert(!empty && c.var == 162 && c.with == 215 && !c.goes); ++sky; }
			if (c.game == maniac && c.room == 16 && c.object == 340 && c.closeUp == 46 && c.value < 0) {
				assert(sky == 1 && c.var == 162 && c.value == -2 && c.with == 215 && c.sets == 152 && c.setsValue == 1 && !c.then && !c.script && !c.once && !c.takes && c.goes == 52 && placed(c.goes));
				++empty;
			}
			if (c.shuts) { assert(c.game == maniac && c.room == 16 && c.object == 340 && c.closeUp == 46 && c.shuts == 151); ++shut; }
			if (c.goes || c.value < 0) assert(c.game == maniac && c.room == 16 && c.object == 340 && c.closeUp == 46 && c.value == -2);
			if (c.game == maniac && c.room == 18 && c.object == 442 && c.with == 221) { assert(c.takes == 1); ++quarter; }
		}
		assert(sky == 1 && empty == 1 && shut == 2 && quarter == 2 && worldKeptValue(maniac, 152));
		int ways = 0;
		for (const WorldValueWay &w : kWorldValueWays) {
			if (w.game != maniac) continue;
			assert(w.to == 52 && w.arrival == 108 && w.var == 152 && w.value == 1 && w.needs[0] == 152 && w.at[0] == 1 && !w.needs[1] && linked(w.room, w.door, 16) && linked(52, 108, 6));
			ways += (w.room == 6 && w.door == 138) || (w.room == 51 && w.door == 177);
		}
		assert(ways == 2);
	}
	std::puts("PASS: the mansion's Edsel launched empty or with its trunk open, the ways into the garage after it and the quarter used up, in the catalog");
	// (From 0465) Fate of Atlantis's first bead: Tikal's shiny bead (room 77,
	// 1063) picked up by 174; Iceland's ice cave (room 26) arrived at by the
	// beads (229, its money) from 1 while bit 186 (kept) is clear; a bead used
	// on its 278 and 277 picked up or pulled, each by 186; 277 played
	// from its pictures 2 and 3 (kWorldPastPictures, in turn), 278 touchable
	// (kWorldValueRevealeds); the money no value kept; version 41 on.
	{
		using namespace WorldCatalog;
		const int atlantis = 4, melted = 0x8000 + 186;
		assert(sameId(kWorldGames[atlantis].gameid, "atlantis") && worldExportVersion("atlantis") >= 41);
		auto row = [&](int room, int object, int kind, int with, int reads) {
			int n = 0;
			for (const WorldValueReader &v : kWorldValueReaders)
				n += v.game == atlantis && v.room == room && v.object == object && v.kind == kind && v.with == with && !v.need && v.reads == reads && !v.bare && !v.later && !v.kids && !v.marks;
			return n;
		};
		assert(row(77, 1063, kWorldVerbPickUp, 0, 0x8000 + 174) == 1 && worldKeptValue(atlantis, 0x8000 + 174));
		assert(!row(26, 277, kWorldVerbUse, 933, melted) && row(26, 278, kWorldVerbUse, 933, melted) == 1);
		assert(row(26, 277, kWorldVerbPickUp, 0, melted) == 1 && row(26, 277, kWorldVerbPull, 0, melted) == 1 && worldKeptValue(atlantis, melted) && worldKeptValueAs(atlantis, melted, 1) == 1 && worldKeptValueAs(atlantis, melted, 2) == -1);
		const WorldValueArrival *cave = worldValueArrival(atlantis, 26);
		assert(cave && cave->var == 229 && worldMoneyValue(atlantis, cave->var) && !worldKeptValue(atlantis, cave->var) && cave->first == 1 && cave->last == 32767 && cave->also == melted && !cave->alsoValue && !cave->need && !cave->wade && !cave->drawn);
		assert(worldPastPicture(atlantis, 26, 277) == 2 && worldPastPictureAt(atlantis, 26, 277, 0) == 2 && worldPastPictureAt(atlantis, 26, 277, 1) == 3 && !worldPastPictureAt(atlantis, 26, 277, 2));
		assert(worldPastPictureAt(1, 14, 131, 0) == 2 && !worldPastPictureAt(1, 14, 131, 1) && !worldPastPictureAt(atlantis, 26, 278, 0));
		assert(worldValueRevealed(atlantis, 26, 278) && !worldValueRevealed(atlantis, 26, 277) && !worldValueRevealed(atlantis, 77, 1063));
		assert(!worldValueArrival(atlantis, 77) && !worldValueArrival(atlantis, 13));
	}
	std::puts("PASS: from 0465 Fate of Atlantis's first bead (Tikal's shiny bead, Iceland's ice cave by the beads, the ice melted, the figurine) in the catalog");
	// (From 0466) Fate of Atlantis's fist fights: fifteen rows of
	// kWorldFistFights, the desert chaser's two first (room 32's local 212,
	// drawn by its local 200, both branches, Indy at 154 and him at 195),
	// room 65's with global 72's own foe; one catch (kWorldFistCatches): room
	// 32 from room 20 on the fists path (238 at 1), not with the Sunstone
	// (934), its row a row of the file's, its end (367: 1 to 3) and the
	// chaser beaten (bit 52 = 37 + 138 - 123, room 20 being cell 138) kept;
	// its export's version 42 on.
	{
		using namespace WorldCatalog;
		const int atlantis = 4;
		assert(worldExportVersion("atlantis") >= 42 && worldFistFights(atlantis) && !worldFistFights(3));
		assert(sizeof(kWorldFistFights) / sizeof(kWorldFistFights[0]) == 15);
		const WorldFistFight &a = kWorldFistFights[0], &b = kWorldFistFights[1], &h = kWorldFistFights[2];
		assert(a.room == 32 && a.script == 212 && a.stats == kWorldFistsDrawn && !a.set && b.set == 1 && a.actor == 5 && a.playedX == 154 && a.opponentX == 195);
		assert(h.room == 65 && h.script == 203 && h.stats == kWorldFistsDefaults && h.actor == 7);
		for (const WorldFistFight &f : kWorldFistFights) assert(f.game == atlantis && f.script > 0 && (f.stats == kWorldFistsDrawn) == (f.room == 32));
		assert(sizeof(kWorldFistCatches) / sizeof(kWorldFistCatches[0]) == 2); // (from 0485 Omar's house's too: see its case)
		const WorldFistCatch *c = worldFistCatch(atlantis, 32);
		assert(c && c->from == 20 && c->path == 238 && c->pathAt == 1 && c->unless == 934 && c->beaten == 0x8000 + 37 + 138 - 123 && c->result == 367 && !worldFistCatch(atlantis, 20));
		assert(c == &kWorldFistCatches[0] && c->won == 20); // (from 0485 won, back to room 20)
		bool row = false;
		for (const WorldFistFight &f : kWorldFistFights) row = row || (f.room == c->room && f.script == c->script && f.set == c->set);
		assert(row && worldPresetInstance(atlantis, 20) == 138);
		assert(worldKeptValue(atlantis, c->result) && worldKeptValue(atlantis, c->beaten) && worldKeptValue(atlantis, c->path));
		assert(worldKeptValueAs(atlantis, c->result, 3) == 3 && worldKeptValueAs(atlantis, c->result, 4) < 0);
	}
	std::puts("PASS: from 0466 Fate of Atlantis's fist fights (kWorldFistFights, the file's rows; the desert chaser's catch, kWorldFistCatches, its end and bit 52 kept) in the catalog");
	// (From 0485) Fate of Atlantis's Lost Dialogue by 218, by the coal and the
	// book: room 7's book in its shelves (132) used with the lump of coal
	// (room 3's 53) and the fallen book (133) picked up, each by bit 218 (kept
	// at 1, one of kWorldTalkChances' three), the fallen book touchable for
	// its rows (kWorldValueRevealeds), not 132; no Use the other way round
	// (kWorldHandsOns' only row still the urn's). Omar's house (room 65) a
	// fist fight's catch: from the market (room 78), on the fists path (238
	// at 1), no thing carried keeping it off, its row of kWorldFistFights
	// (local 203, global 72's own foe, filed walked: Indy at 250, the foe at
	// 220), its end 367 and bit 319 kept, won staying there; version 43 on.
	{
		using namespace WorldCatalog;
		const int atlantis = 4, book = 0x8000 + 218;
		assert(sameId(kWorldGames[atlantis].gameid, "atlantis") && worldExportVersion("atlantis") >= 43);
		int high = 0, fallen = 0, seven = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != atlantis || v.room != 7) continue;
			++seven;
			high += v.object == 132 && v.kind == kWorldVerbUse && v.with == 53 && !v.need && v.reads == book && !worldValueAlso(v) && !v.bare && !v.later;
			fallen += v.object == 133 && v.kind == kWorldVerbPickUp && !v.with && !v.need && v.reads == book && !worldValueAlso(v) && !v.bare && !v.later;
		}
		assert(high == 1 && fallen == 1 && seven == 2 + 8 /* (from 0541 the figurines' Look and Pick up by the cat's: see its case) */ && worldKeptValue(atlantis, book) && worldKeptValueAs(atlantis, book, 1) == 1 && worldTalkChance(atlantis, book));
		assert(worldValueRevealed(atlantis, 7, 133) && !worldValueRevealed(atlantis, 7, 132) && !worldHandsOn(atlantis, 7, 132, 53) && !worldHandsOn(atlantis, 7, 53, 132));
		const WorldFistCatch *h = worldFistCatch(atlantis, 65);
		assert(h && h == &kWorldFistCatches[1] && h->from == 78 && h->script == 203 && !h->set && h->path == 238 && h->pathAt == 1 && !h->unless && h->beaten == 0x8000 + 319 && h->result == 367 && !h->won);
		assert(worldKeptValue(atlantis, h->beaten) && worldKeptValueAs(atlantis, h->beaten, 1) == 1 && worldKeptValueAs(atlantis, h->beaten, 2) == -1 && !worldFistCatch(atlantis, 78));
		int rows = 0;
		for (const WorldFistFight &f : kWorldFistFights)
			if (f.game == atlantis && f.room == h->room && f.script == h->script && f.set == h->set) { ++rows; assert(f.stats == kWorldFistsDefaults && f.actor == 7 && f.playedX == 250 && f.opponentX == 220 && !f.nth); }
		assert(rows == 1);
		for (const WorldFistFight &f : kWorldFistFights) if (f.room != 32 && f.room != 65) assert(!f.playedX && !f.opponentX);
	}
	std::puts("PASS: from 0485 Fate of Atlantis's Lost Dialogue by the coal and the book (bit 218), and Omar's house's fist fight (kWorldFistCatches' second row, bit 319 kept), in the catalog");
	// (From 0486) Fate of Atlantis's Lost Dialogue by 219, by the wax cat:
	// room 3's furnace (52) used with the wax cat (112) by bit 219, its one
	// row in room 3, played the furnace's way (kWorldHandsOns' second row,
	// not the other way round); room 7's cat figurines (116 to 119) no ways
	// of its map (its coal chute, 113, still one to room 3), so 260 of them;
	// version 44 on.
	{
		using namespace WorldCatalog;
		const int atlantis = 4, cat = 0x8000 + 219;
		assert(sameId(kWorldGames[atlantis].gameid, "atlantis") && worldExportVersion("atlantis") >= 44);
		int furnace = 0, three = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != atlantis || v.room != 3) continue;
			++three;
			furnace += v.object == 52 && v.kind == kWorldVerbUse && v.with == 112 && !v.need && v.reads == cat && !worldValueAlso(v) && !v.bare && !v.later;
		}
		assert(furnace == 1 && three == 1 && worldKeptValue(atlantis, cat) && worldTalkChance(atlantis, cat));
		assert(worldHandsOn(atlantis, 3, 52, 112) && !worldHandsOn(atlantis, 3, 112, 52) && kWorldHandsOns[1].game == atlantis && kWorldHandsOns[1].object == 52);
		const WorldMap *map = worldMap(atlantis);
		int statues = 0, chute = 0;
		for (int i = 0; map && i < map->linkCount; ++i) {
			const WorldLink &l = map->links[i];
			statues += l.room == 7 && l.object >= 116 && l.object <= 119;
			chute += l.room == 7 && l.object == 113 && l.target == 3;
		}
		assert(map && map->linkCount == 260 - 16 + 81 + 8 /* (from 0562 the cells' and room 72's instances' doors: see its case) */ && !statues && chute == 1);
	}
	std::puts("PASS: from 0486 Fate of Atlantis's Lost Dialogue by the wax cat (room 7's cat figurines no ways down, room 3's furnace by bit 219, kWorldHandsOns) in the catalog");
	// (From 0499) Fate of Atlantis's stones: 934 to 936 owned by none as the
	// export starts (kWorldUnownedStarts) and given from room 68
	// (kWorldGivenFroms); the Thera dig's generator, 1002's class 12 kept at
	// kWorldClassValue + 72 (its pre-assigned row; + 60 to + 71 held), 1 while
	// it has the class (running); 1010 and 1004 pushed, each reading the path
	// (238) and the generator (kWorldValueAlsos), 1005 picked up reading
	// nothing, played touchable (kWorldValueRevealeds); room 52 arrived at on
	// the fists path (238 kept 2); version 45 on.
	{
		using namespace WorldCatalog;
		const int atlantis = 4, running = kWorldClassValue + 72;
		assert(sameId(kWorldGames[atlantis].gameid, "atlantis") && worldExportVersion("atlantis") >= 45);
		const WorldKeptClass *k = worldKeptClass(atlantis, running);
		assert(k == &kWorldKeptClasses[72] && k->object == 1002 && k->cls == 12 && worldKeptClassHas(*k, 1) && !worldKeptClassHas(*k, 0) && worldKeptValue(atlantis, running) && worldKeptValueAs(atlantis, running, 1) == 1);
		assert(sizeof(kWorldUnownedStarts) / sizeof(kWorldUnownedStarts[0]) == 3);
		for (int s = 0; s < 3; ++s) {
			assert(kWorldUnownedStarts[s].game == atlantis && kWorldUnownedStarts[s].thing == 934 + s);
			int given = 0;
			for (const WorldGivenFrom &f : kWorldGivenFroms) given += f.game == atlantis && f.room == 68 && f.thing == 934 + s;
			assert(given == 1);
		}
		int push = 0, pick = 0, dig = 0, alsos = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != atlantis || v.room != 73) continue;
			++dig;
			push += (v.object == 1010 || v.object == 1004) && v.kind == kWorldVerbPush && !v.with && !v.need && v.reads == 238 && worldValueAlso(v) == (v.object == 1010 ? kWorldBitsValue + 21 : running) /* (from 0512 1010 by its fuel and bit 352 too) */ && !v.bare && !v.later;
			pick += v.object == 1005 && v.kind == kWorldVerbPickUp && !v.with && !v.need && !v.reads && !worldValueAlso(v);
		}
		for (const WorldValueAlso &a : kWorldValueAlsos) alsos += a.game == atlantis && a.room != 29; // (from 0556 the market's: see its case)
		assert(push == 2 && pick == 1 && dig == 15 /* (from 0512 nine; from 0531 fifteen: see their cases) */ && alsos == 6 /* (from 0512 the tank's too; from 0531 1006's; from 0542 the desert dig's hatch, two) */ && worldValueRevealed(atlantis, 73, 1005) && !worldValueRevealed(atlantis, 73, 1004));
		const WorldValueArrival *w = worldValueArrival(atlantis, 52);
		assert(w && w->var == 238 && w->first == 2 && w->last == 2 && !w->need && !w->also && worldKeptStart(atlantis, 238) == 3 && (1 ^ worldKeptStart(atlantis, 238)) == w->first);
		int arrivals = 0;
		for (const WorldValueArrival &a : kWorldValueArrivals) arrivals += a.game == atlantis && !(a.room == 29 && a.at == 324); // (from 0556 the market's at its 324: see its case)
		assert(arrivals == 2 + 4 /* (from 0541 room 7's four by 209: see its case) */);
	}
	std::puts("PASS: from 0499 Fate of Atlantis's stones (owned by none as the export starts, given from room 68), the Thera dig's generator (+ 72) and Sunstone, room 52 on the fists path, in the catalog");
	// (From 0510) Fate of Atlantis's room 7's cat figurines drawn as its entry
	// draws them (kWorldActorThings): 116, 117 and 119 in costume 128, turned
	// to the front, each at its actor's feet less its lift of 20; the trap's,
	// 118, never; version 46 on.
	{
		using namespace WorldCatalog;
		const int atlantis = 4;
		assert(sameId(kWorldGames[atlantis].gameid, "atlantis") && worldExportVersion("atlantis") >= 46);
		const int figurines[3] = {116, 117, 119}, x[3] = {70, 88, 127}, y[3] = {158, 153, 146};
		for (int k = 0; k < 3; ++k) {
			const WorldActorThing *t = worldActorThing(atlantis, 7, figurines[k]);
			assert(t && t->costume == 128 && t->x == x[k] && t->y == y[k] - 20 && t->facing == 180 && !t->anim && !t->openAnim && !t->openClass);
		}
		int rows = 0;
		for (const WorldActorThing &t : kWorldActorThings) rows += t.game == atlantis;
		const bool drawnNow = worldKeptDraw(atlantis, 209) != nullptr; // (from 0541 the trap's and the cat's drawn: 118 drawn too, see its case)
		assert(rows == (drawnNow ? 4 : 3) && !worldActorThing(atlantis, 7, 118) == !drawnNow && !worldActorThing(atlantis, 7, 112));
		// (The trap's, 118, untouchable on every arrival: kWorldArrivalClasses' row of `var` 0.)
		int trap = 0;
		for (const WorldArrivalClass &c : kWorldArrivalClasses) if (c.game == atlantis && c.room != 29 /* (from 0556: see the market's case) */ && !drawnNow) { assert(c.room == 7 && !c.var && !c.value && c.object == 118 && c.cls == 32); ++trap; }
		assert(trap == (drawnNow ? 0 : 1));
		// (Room 7's entry's scratch values on every arrival: the cat's figurine
		// 210 at 119, its actor 213 at 8, 119 less 116 plus 5.)
		int entry = 0;
		for (const WorldArrivalVar &a : kWorldArrivalVars) if (a.game == atlantis && a.var != 412 /* (from 0562 the trapdoor's: see its case) */) { assert(a.room == 7 && a.always && ((a.var == 210 && a.value == 119) || (a.var == 213 && a.value == 119 - 116 + 5))); ++entry; }
		assert(entry == 2);
	}
	std::puts("PASS: from 0510 Fate of Atlantis's room 7's cat figurines drawn as actors (116, 117 and 119; the trap's, 118, never), in the catalog");
	// (From 0511) Fate of Atlantis's Thera dig dimmed by its generator
	// (kWorldLitPlaces): room 73 at 25 on 16 to 116, 144 to 148 and 192 to
	// 255 while 1002's class 12 (kWorldKeptClasses' +72) reads 0, a value
	// kept; no other place; version 47 on.
	{
		using namespace WorldCatalog;
		const int atlantis = 4, running = kWorldClassValue + 72;
		assert(worldExportVersion("atlantis") >= 47);
		const WorldLitPlace *lit = worldLitPlace(atlantis, 73);
		assert(lit && lit->var == running && lit->scale == 25 && lit->count == 3);
		const short ranges[3][2] = {{16, 116}, {144, 148}, {192, 255}};
		for (int k = 0; k < 3; ++k) assert(lit->ranges[k][0] == ranges[k][0] && lit->ranges[k][1] == ranges[k][1]);
		const WorldKeptClass *generator = worldKeptClass(atlantis, running);
		assert(generator && generator->object == 1002 && generator->cls == 12 && worldKeptValueAs(atlantis, running, 1) == 1);
		int places = 0;
		for (const WorldLitPlace &l : kWorldLitPlaces) {
			assert(l.game >= 0 && l.game < (int)(sizeof(kWorldGames) / sizeof(kWorldGames[0])) && l.scale >= 0 && l.scale < 255 && l.count > 0 && l.count <= 4 && worldLitPlace(l.game, l.room) == &l);
			for (int k = 0; k < l.count; ++k) assert(l.ranges[k][0] >= 0 && l.ranges[k][0] <= l.ranges[k][1] && l.ranges[k][1] <= 255);
			++places;
		}
		assert(places == 1 && !worldLitPlace(atlantis, 72) && !worldLitPlace(atlantis + 1, 73));
	}
	std::puts("PASS: from 0511 Fate of Atlantis's Thera dig dimmed while its generator is stopped (room 73, kWorldLitPlaces), in the catalog");
	// (From 0512) Fate of Atlantis's Thera dig off the fists path: + 80 to
	// + 82 (1002's and 999's class 18, 1013's class 12) at kWorldKeptClasses'
	// own slots after + 73 to + 79 held, each started without it; bit 352
	// kept; 1010's Push by kWorldValueBits' + 21 row (+ 72 bit 0, the
	// old `also`; + 80; bit 352) at 1, 2, 3, 4 and 6; the readers of rooms 67
	// and 73 (the jar on 916, on the tank by + 80 too; 1007 by + 72; 1002's
	// Open and its Use with 1011 by bit 352; 1013 with a bead, carried, by +
	// 82); 916 and 1007 played touchable; the beads' Use handed on (not the
	// jar's, played its own way); 1013
	// carried late (kWorldLateCarried), its row's thing; version 48.
	{
		using namespace WorldCatalog;
		const int atlantis = 4, running = kWorldClassValue + 72, fuelled = kWorldClassValue + 80, jarFull = kWorldClassValue + 81, powered = kWorldClassValue + 82, taken = 0x8000 + 352;
		assert(worldExportVersion("atlantis") >= 48);
		const int objects[3] = {1002, 999, 1013}, classesOf[3] = {18, 18, 12};
		for (int k = 0; k < 3; ++k) {
			const WorldKeptClass *c = worldKeptClass(atlantis, kWorldClassValue + 80 + k);
			assert(c == &kWorldKeptClasses[80 + k] && c->object == objects[k] && c->cls == classesOf[k] && worldKeptClassHas(*c, 1) && !worldKeptClassHas(*c, 0));
			assert(worldKeptValue(atlantis, kWorldClassValue + 80 + k) && worldKeptValueAs(atlantis, kWorldClassValue + 80 + k, 1) == 1 && worldKeptValueAs(atlantis, kWorldClassValue + 80 + k, 2) == -1);
		}
		for (int k = 73; k < 80; ++k) assert(kWorldKeptClasses[k].game != atlantis && !worldKeptClass(atlantis, kWorldClassValue + k));
		assert(worldKeptValue(atlantis, taken) && worldKeptValueAs(atlantis, taken, 1) == 1);
		const WorldValueBits *generator = worldValueBits(atlantis, kWorldBitsValue + 21);
		assert(generator && generator == &kWorldValueBits[21] && (int)(sizeof(kWorldValueBits) / sizeof(kWorldValueBits[0])) >= 22);
		assert(generator->vars[0] == running && generator->vars[1] == fuelled && generator->vars[2] == taken && !generator->vars[3]);
		const short values[8] = {1, 2, 3, 4, 6, 0, 0, 0};
		for (int k = 0; k < 8; ++k) assert(generator->values[k] == values[k]);
		int found = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != atlantis || (v.room != 73 && v.room != 67)) continue;
			const int also = worldValueAlso(v);
			if (v.room == 67 && (v.object == 929 || v.object == 917 || v.object == 924)) continue; // (from 0542 the desert dig's hatch: see its case)
			if (v.room == 67) { assert(v.object == 916 && v.kind == kWorldVerbUse && v.with == 999 && !v.need && v.reads == jarFull && !also); ++found; }
			else if (v.object == 1009) { assert(v.kind == kWorldVerbUse && v.with == 999 && !v.need && v.reads == jarFull && also == fuelled); ++found; }
			else if (v.object == 1007) { assert(v.kind == kWorldVerbPickUp && !v.with && !v.need && v.reads == running && !also); ++found; }
			else if (v.object == 1002) { assert(((v.kind == kWorldVerbOpen && !v.with) || (v.kind == kWorldVerbUse && v.with == 1011)) && !v.need && v.reads == taken && !also); ++found; }
			else if (v.object == 1013) { assert(v.kind == kWorldVerbUse && v.with == 933 && v.need == kWorldCarriedNeed && v.reads == powered && !also); ++found; }
			else if (v.object == 1010) assert(also == kWorldBitsValue + 21 && v.reads == 238);
		}
		assert(found == 6);
		assert(worldValueRevealed(atlantis, 67, 916) && worldValueRevealed(atlantis, 73, 1007) && !worldValueRevealed(atlantis, 73, 1013) && !worldValueRevealed(atlantis, 73, 1002));
		assert(!worldHandsOn(atlantis, 67, 916, 999) && !worldHandsOn(atlantis, 73, 1009, 999) && !worldHandsOn(atlantis, 73, 999, 1009) && worldHandsOn(atlantis, 73, 1013, 933) && !worldHandsOn(atlantis, 73, 933, 1013));
		int late = 0;
		for (const WorldLateCarried &l : kWorldLateCarried) late += l.game == atlantis && l.thing == 1013;
		assert(late == 1);
	}
	std::puts("PASS: from 0512 Fate of Atlantis's Thera dig off the fists path (the jar's fuel, the generator fuelled, 1007 and 1011, 1013 powered by a bead: + 80 to + 82, bit 352) in the catalog");
	// (From 0530) Fate of Atlantis's book read (kWorldReadings): 937, its
	// screen room 83, its picks by global 98 into 239 to 243, its taps by
	// local 200, its pages locals 201 to 205, refused in room 73 while 1002's
	// class 12 (kWorldKeptClasses' +72) reads 0; 98's draws as its script
	// makes them, each pick's values, the fifth by the fourth; the keys one
	// for each pick; version 49 on.
	{
		using namespace WorldCatalog;
		const int atlantis = 4;
		assert(worldExportVersion("atlantis") >= 49);
		const WorldReading *rd = worldReadingOf(atlantis, 937);
		assert(rd && rd == worldReadingScreen(atlantis, 83) && rd->game == atlantis && rd->book == 937 && rd->screen == 83 && rd->picks == 98 && rd->taps == 200 && rd->first == 201 && rd->pages == 5 &&
			rd->darkRoom == 73 && rd->dark == kWorldClassValue + 72);
		const int vars[kWorldReadingPicks] = {239, 240, 241, 242, 243};
		for (int k = 0; k < kWorldReadingPicks; ++k) assert(rd->vars[k] == vars[k]);
		const WorldKeptClass *generator = worldKeptClass(atlantis, rd->dark);
		assert(generator && generator->object == 1002 && generator->cls == 12);
		assert(!worldReadingOf(atlantis, 936) && !worldReadingOf(atlantis + 1, 937) && !worldReadingScreen(atlantis, 81) && sizeof(kWorldReadings) / sizeof(kWorldReadings[0]) == 1);
		const int counts[kWorldReadingPicks] = {12, 3, 4, 4, 8};
		for (int k = 0; k < kWorldReadingPicks; ++k) {
			assert(worldReadingCount(k) == counts[k] && worldReadingIndex(k, 0) < 0);
			for (int i = 0; i < counts[k]; ++i) assert(worldReadingIndex(k, worldReadingValueAt(k, i)) == i && worldReadingValue(atlantis, vars[k], worldReadingValueAt(k, i)) && !worldReadingValue(atlantis + 1, vars[k], worldReadingValueAt(k, i)));
			assert(!worldReadingValue(atlantis, vars[k], 0));
		}
		assert(worldReadingCount(5) == 0 && !worldReadingValue(atlantis, 238, 1) && !worldReadingValue(atlantis, 244, 1));
		const int firsts[12] = {150, 160, 170, 180, 240, 250, 260, 270, 330, 340, 350, 360};
		for (int i = 0; i < 12; ++i) assert(worldReadingValueAt(0, i) == firsts[i]);
		assert(worldReadingIndex(0, 190) < 0 && worldReadingIndex(0, 230) < 0 && worldReadingIndex(1, 4) < 0 && worldReadingIndex(2, 5) < 0 && worldReadingIndex(4, 9) < 0);
		// (Every way 98 draws: its six draws each 0 to n.)
		const int most[6] = {2, 3, 2, 3, 3, 1};
		std::vector<bool> made(12 * 3 * 4 * 4 * 8, false);
		int ways = 0;
		for (int w = 0; w < 3 * 4 * 3 * 4 * 4 * 2; ++w) {
			int left = w, at = 0, d[6];
			for (int j = 0; j < 6; ++j) { d[j] = left % (most[j] + 1); left /= most[j] + 1; }
			int v[kWorldReadingPicks];
			worldReadingPick([&](int n) { assert(at < 6 && n == most[at]); return d[at++]; }, v);
			assert(at == 6 && worldReadingPicked(v));
			const int key = worldReadingKey(31, v);
			assert(key >= 0 && key < 12 * 3 * 4 * 4 * 8 && !made[key]);
			made[key] = true;
			++ways;
			int u[kWorldReadingPicks];
			for (int k = 0; k < kWorldReadingPicks; ++k) u[k] = v[k];
			u[4] = v[3] == 4 ? 1 : 2 * v[3] + 1;
			assert(!worldReadingPicked(u));
			u[4] = v[4]; u[0] = 190;
			assert(!worldReadingPicked(u) && worldReadingKey(1, u) < 0 && worldReadingKey(30, u) == worldReadingKey(30, v));
		}
		assert(ways == 1152 && std::count(made.begin(), made.end(), true) == 1152);
		const int one[kWorldReadingPicks] = {150, 1, 1, 1, 1}, last[kWorldReadingPicks] = {360, 3, 4, 4, 8}, mid[kWorldReadingPicks] = {250, 2, 3, 1, 2};
		assert(worldReadingKey(31, one) == 0 && worldReadingKey(0, last) == 0 && worldReadingKey(1, last) == 11 && worldReadingKey(2, last) == 2 && worldReadingKey(31, last) == 12 * 3 * 4 * 4 * 8 - 1);
		assert(worldReadingKey(1 | 4, mid) == 5 + 12 * 2 && worldReadingKey(8 | 16, mid) == 0 + 4 * 1 && worldReadingPicked(mid) && worldReadingPicked(one) && worldReadingPicked(last));
	}
	std::puts("PASS: from 0530 Fate of Atlantis's book read on its own screen (937, room 83, its picks by 98 into 239 to 243, kWorldReadings), in the catalog");
	// (From 0531) Fate of Atlantis's stone lock (kWorldStoneLocks): room 73's
	// pedestal 1003 and stone 1006, its screen room 81, the Sunstone (934)
	// setting bit 650 and 244 at 2; the pieces' spots and poses as 202 puts
	// them (actors 5 to 8, costumes 119 to 122); the turns as 205 and 206
	// make them; the regions as 204 remaps them; the targets as 201 sets them
	// by 241 to 243 for each room it names, room 73's by 241 alone; the check
	// as 207 makes it (room 73's the sun alone, room 23's none of these); the
	// rows of kWorldValueReaders, kWorldValueAways, kWorldValueAlsos,
	// kWorldValueRevealeds, kWorldKeptValues and kWorldDoorBoxes it needs; no
	// second lock; version 50 on.
	{
		using namespace WorldCatalog;
		const int atlantis = 4;
		assert(worldExportVersion("atlantis") >= 50);
		const WorldStoneLock *l = worldStoneLock(atlantis, 73);
		assert(l && worldStoneScreen(atlantis, 81) && worldStoneScreen(atlantis, 81)->room == l->room && worldStoneScreen(atlantis, 81)->pedestal == l->pedestal && !worldStoneLock(atlantis, 72) && !worldStoneScreen(atlantis, 83) && !worldStoneLock(atlantis + 1, 73) && sizeof(kWorldStoneLocks) / sizeof(kWorldStoneLocks[0]) == 1);
		assert(l->pedestal == 1003 && l->stone == 1006 && l->screen == 81 && l->stones[0] == 934 && l->stones[1] == 935 && l->stones[2] == 936);
		assert(l->bits[0] == 0x8000 + 650 && l->bits[1] == 0x8000 + 651 && l->bits[2] == 0x8000 + 652 && l->dials[0] == 244 && l->dials[1] == 245 && l->dials[2] == 246 && l->starts[0] == 2);
		assert(l->targets[0] == 218 && l->targets[1] == 219 && l->targets[2] == 220 && l->opened == 0x8000 + 653 && l->firstSun == 5 && l->costumes[0] == 119 && l->hole == 1093 && l->back == 1094 && l->holeState == 1 && l->backState == 2);
		assert(l->code == 35 && l->gridLeft == 53 && l->gridTop == 21 && l->cellW == 16 && l->cellH == 10 && l->gridWide == 13 && l->gridLeft + l->gridWide * l->cellW == 261);
		assert(l->lit == kWorldClassValue + 72 && l->left == 224 && l->draw == 200 && l->aim == 201 && l->seat == 202 && l->pointer == 204 && l->taps == 205 && l->check == 207 && l->arrival == 211 && l->path == 238 && l->door == 997);
		const WorldKeptClass *generator = worldKeptClass(atlantis, l->lit);
		assert(generator && generator->object == 1002 && generator->cls == 12);
		// (202's spots: at 1 the pieces at spots 1, 3, 5 and 7, each one on.)
		const int at1[4][3] = {{161, 172, 1}, {247, 103, 3}, {158, 35, 5}, {68, 100, 7}}, at2[4][3] = {{225, 151, 2}, {222, 57, 4}, {103, 51, 6}, {92, 150, 8}};
		for (int k = 0; k < kWorldStonePieces; ++k) {
			int x, y, pose;
			worldStoneSeat(k, 1, x, y, pose);
			assert(x == at1[k][0] && y == at1[k][1] && pose == at1[k][2]);
			worldStoneSeat(k, 2, x, y, pose);
			assert(x == at2[k][0] && y == at2[k][1] && pose == at2[k][2]);
			worldStoneSeat(k, 8, x, y, pose);
			assert(pose == (7 + 2 * k) % 8 + 1);
			worldStoneSeat(k, 9, x, y, pose);
			int x1, y1, p1;
			worldStoneSeat(k, 1, x1, y1, p1);
			assert(x == x1 && y == y1 && pose == p1);
		}
		for (int v = 1; v <= 8; ++v) assert(worldStoneTurn(0, v) == (v == 1 ? 8 : v - 1) && worldStoneTurn(1, v) == worldStoneTurn(0, v) && worldStoneTurn(2, v) == (v <= 2 ? v + 6 : v - 2));
		assert(worldStoneRegion('1', false, false) == '1' && worldStoneRegion('2', false, false) == '1' && worldStoneRegion('2', true, false) == '2' && worldStoneRegion('3', false, false) == '1' && worldStoneRegion('3', true, false) == '2' && worldStoneRegion('3', true, true) == '3');
		for (int c = '5'; c <= '8'; ++c) assert(worldStoneRegion(c, false, false) == '1' && worldStoneRegion(c, true, false) == '2' && worldStoneRegion(c, false, true) == '3');
		assert(worldStoneRegion('4', false, false) == '4' && worldStoneRegion('0', true, true) == '0');
		// (201: 241 3, 4, 1, 2 the sun's 1, 3, 5, 7, room 73's nothing more.)
		const int sun[5] = {0, 5, 7, 1, 3};
		for (int a = 1; a <= 4; ++a)
			for (int b = 1; b <= 4; ++b)
				for (int e = 1; e <= 8; ++e) {
					int t[kWorldStoneDials];
					worldStoneTargets(73, a, b, e, t);
					assert(t[0] == sun[a] && !t[1] && !t[2]);
					worldStoneTargets(178, a, b, e, t);
					assert(t[0] == sun[a] && !t[1] && !t[2]);
					worldStoneTargets(33, a, b, e, t);
					assert(t[0] == sun[a] && t[1] >= 1 && t[1] <= 8 && t[2] == sun[a] - 1);
					worldStoneTargets(48, a, b, e, t);
					assert(t[0] == (sun[a] + 4 - 1) % 8 + 1);
				}
		int t[kWorldStoneDials];
		worldStoneTargets(59, 3, 1, 4, t);
		assert(t[0] == 1 && t[1] == 5 && t[2] == 7);
		worldStoneTargets(59, 2, 1, 8, t);
		assert(t[0] == 7 && t[1] == 1 && t[2] == 7);
		worldStoneTargets(33, 1, 3, 1, t);
		assert(t[0] == 5 && t[1] == 3 && t[2] == 4);
		const int d[3] = {5, 1, 1}, a[3] = {5, 2, 3}, b[3] = {4, 1, 1};
		assert(worldStoneOpens(73, d, a) && !worldStoneOpens(73, b, a) && !worldStoneOpens(33, d, a) && worldStoneOpens(59, d, d) && !worldStoneOpens(23, d, d) && worldStoneChecks(73) == 1 && worldStoneChecks(33) == 2 && worldStoneChecks(48) == 3);
		// (Its rows elsewhere.)
		int readers = 0, aways = 0, alsos = 0, kept650 = 0, kept244 = 0, boxes = 0;
		for (const WorldValueReader &v : kWorldValueReaders)
			if (v.game == atlantis && v.room == 73 && (v.object == 1003 || v.object == 1006)) {
				++readers;
				assert(!v.need && !v.bare && !v.later && !v.kids && !v.marks);
				if (v.object == 1003) assert(v.kind == kWorldVerbUse && v.with == 934 && !v.reads);
				else if (v.kind == kWorldVerbPickUp) assert(!v.with && v.reads == l->bits[0] && worldValueAlso(v) == 244);
				else assert((v.kind == kWorldVerbPush || v.kind == kWorldVerbPull || v.kind == kWorldVerbUse || v.kind == kWorldVerbLook) && !v.with && v.reads == l->lit);
			}
		for (const WorldValueAway &w : kWorldValueAways) if (w.game == atlantis) { ++aways; assert(w.room == 73 && w.object == 1006 && w.to == 81); }
		for (const WorldValueAlso &w : kWorldValueAlsos) alsos += w.game == atlantis && w.object == 1006;
		for (const WorldKeptValue &k : kWorldKeptValues) {
			if (k.game == atlantis && k.var == l->bits[0]) { ++kept650; assert(k.values[0] == 1 && !k.values[1]); }
			if (k.game == atlantis && k.var == 244) { ++kept244; for (int v = 0; v < 8; ++v) assert(k.values[v] == v + 1); }
			assert(k.game != atlantis || k.var != l->opened);
		}
		for (const WorldDoorBox &w : kWorldDoorBoxes) if (w.game == atlantis) { ++boxes; assert(w.room == 73 && (w.box == 10 || w.box == 11) && w.door == 997); }
		assert(readers == 6 && aways == 4 && alsos == 1 && kept650 == 1 && kept244 == 1 && boxes == 2 && worldDoorBoxes(atlantis, 73) && !worldDoorBoxes(atlantis, 72));
		assert(worldValueRevealed(atlantis, 73, 1003) && worldValueRevealed(atlantis, 73, 1006) && !worldValueRevealed(atlantis, 73, 997));
	}
	std::puts("PASS: from 0531 Fate of Atlantis's stone lock (room 73's 1003 and 1006, its screen room 81: its pieces, turns, regions, targets and check as its scripts make them, kWorldStoneLocks), in the catalog");
	// (From 0541) Fate of Atlantis's room 7's trap's and cat's figurines drawn
	// by the new engine (kWorldKeptDraws): 209 (the trap's, class 17) and 210
	// (the cat's, class 18, apart from 209), 116 to 119, drawn in room 7,
	// kept with those values; the four drawn as actors; the trap's
	// untouchable on each arrival by 209 (kWorldValueArrivals and
	// kWorldArrivalClasses, no row of `var` 0 left); Look and Pick up on each
	// read 210. Every draw of 216's port (worldKeptDrawn) apart, each of the
	// 12 picks made; none before 209 is drawn. Version 51 on.
	{
		using namespace WorldCatalog;
		const int atlantis = 4;
		assert(sameId(kWorldGames[atlantis].gameid, "atlantis") && worldExportVersion("atlantis") >= 51);
		const WorldKeptDraw *trap = worldKeptDraw(atlantis, 209), *cat = worldKeptDraw(atlantis, 210);
		assert(trap && cat && trap < cat && trap->first == 116 && trap->count == 4 && trap->room == 7 && !trap->actor && !trap->slots && !trap->done && !trap->apart && trap->cls == 17);
		assert(cat->first == 116 && cat->count == 4 && cat->room == 7 && !cat->actor && !cat->slots && !cat->done && cat->apart == 209 && cat->cls == 18);
		for (const WorldKeptDraw &d : kWorldKeptDraws) if (d.game != atlantis) assert(!d.apart && !d.cls);
		for (int var : {209, 210}) {
			assert(worldKeptValue(atlantis, var) && !worldKeptStart(atlantis, var) && !worldKeptCount(atlantis, var));
			for (int v = 116; v <= 119; ++v) assert(worldKeptValueAs(atlantis, var, v) == v);
			assert(worldKeptValueAs(atlantis, var, 115) == -1 && worldKeptValueAs(atlantis, var, 120) == -1);
		}
		const int x[4] = {70, 88, 111, 127}, y[4] = {158, 153, 149, 146};
		for (int k = 0; k < 4; ++k) {
			const WorldActorThing *t = worldActorThing(atlantis, 7, 116 + k);
			assert(t && t->costume == 128 && t->x == x[k] && t->y == y[k] - 20 && t->facing == 180 && !t->anim && !t->openAnim && !t->openClass);
		}
		int arrivals = 0, classes = 0, looks = 0, picks = 0;
		for (const WorldValueArrival &a : kWorldValueArrivals) if (a.game == atlantis && a.room == 7) { assert(a.var == 209 && a.first == a.last && a.first >= 116 && a.first <= 119 && !a.need && !a.also && !a.at && !worldArrivalNeed(a)); arrivals |= 1 << (a.first - 116); }
		for (const WorldArrivalClass &c : kWorldArrivalClasses) if (c.game == atlantis && c.room != 29 /* (from 0556 its market's: see its case) */) { assert(c.room == 7 && c.var == 209 && c.object == c.value && c.cls == 32); classes |= 1 << (c.value - 116); }
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != atlantis || v.room != 7 || v.object < 116 || v.object > 119) continue;
			assert(v.reads == 210 && !v.with && !v.need && !v.bare && !v.powered && !v.later && !v.kids && !v.marks && (v.kind == kWorldVerbLook || v.kind == kWorldVerbPickUp));
			(v.kind == kWorldVerbLook ? looks : picks) |= 1 << (v.object - 116);
		}
		assert(arrivals == 15 && classes == 15 && looks == 15 && picks == 15);
		// (216's port: every way of four draws (0 to 3 each) apart from each
		// trap's, at most four tries; each pick made, none alike.)
		bool made[4][4] = {};
		for (int t = 116; t <= 119; ++t)
			for (int ways = 0; ways < 4 * 4 * 4 * 4; ++ways) {
				int n = 0, w = ways;
				const int got = worldKeptDrawn(*cat, [&](int most) { assert(most == 3); const int d = n < 4 ? w % 4 : t - 116; ++n; w /= 4; return d; }, t);
				if (!got) continue;
				assert(got >= 116 && got <= 119 && got != t);
				made[t - 116][got - 116] = true;
			}
		for (int t = 0; t < 4; ++t) for (int k = 0; k < 4; ++k) assert(made[t][k] == (t != k));
		int calls = 0;
		assert(worldKeptDrawn(*cat, [&](int) { ++calls; return 0; }, 0) == 0 && calls == 0); // (none before the trap's is drawn)
		assert(worldKeptDrawn(*trap, [&](int most) { assert(most == 3); return 2; }, 0) == 118);
		assert(worldKeptDrawn(*cat, [&](int) { return 1; }, 117) == 0); // (always the trap's: given up)
	}
	std::puts("PASS: from 0541 Fate of Atlantis's room 7's trap's and cat's figurines drawn by the new engine (209 and 210 apart, kWorldKeptDraws), in the catalog");
	// (From 0542) Fate of Atlantis's desert dig's hatch (room 67's 929, 917
	// and 924): + 220 924's class 12 (fixed), + 221 929 without its class 6
	// (1011 in), + 83 to + 219 held; both kept at 1, 929's pictures 1 to 4
	// read (kWorldPictureValues, in room 67) and its rows played from 2 to 4
	// too (kWorldPastPictures); 929's Open and Close by + 221; 917's and 924's Use with 1011 and 924's Pick up by 929's
	// picture, the Pick up with + 221 too; 924's Use with 1013 by + 82 and
	// 929's picture. Version 52 on.
	{
		using namespace WorldCatalog;
		const int atlantis = 4, fixedVar = kWorldClassValue + 220, inVar = kWorldClassValue + 221, hatch = kWorldThingPicture + 929, powered = kWorldClassValue + 82;
		assert(sameId(kWorldGames[atlantis].gameid, "atlantis") && worldExportVersion("atlantis") >= 52);
		const WorldKeptClass *fx = worldKeptClass(atlantis, fixedVar), *in = worldKeptClass(atlantis, inVar);
		assert(fx && fx->object == 924 && fx->cls == 12 && in && in->object == 929 && in->cls == -6);
		assert(worldKeptClassValue(*fx, true) == 1 && worldKeptClassValue(*fx, false) == 0 && worldKeptClassValue(*in, false) == 1 && worldKeptClassValue(*in, true) == 0);
		for (int k = 83; k < 220; ++k) assert(kWorldKeptClasses[k].game != atlantis && !worldKeptClass(atlantis, kWorldClassValue + k)); // (as stacked: not Atlantis's, others' rows among them)
		assert((int)(sizeof(kWorldKeptClasses) / sizeof(kWorldKeptClasses[0])) == 324 /* (from 0633 324: room 61's 321 an exit, + 323; from 0631 323: the minefield, + 320 to + 322, + 281 to + 319 held; from 0590 281: + 238 to + 279 held, + 280 the lockup's crystal; from 0556 238) */);
		for (int var : {fixedVar, inVar}) assert(worldKeptValue(atlantis, var) && worldKeptValueAs(atlantis, var, 1) == 1 && worldKeptValueAs(atlantis, var, 2) == -1);
		const WorldPictureValue *p = worldPictureValue(atlantis, hatch);
		assert(p && p->room == 67 && worldKeptValue(atlantis, hatch));
		for (int v = 1; v <= 4; ++v) assert(worldKeptValueAs(atlantis, hatch, v) == v);
		assert(worldKeptValueAs(atlantis, hatch, 5) == -1 && worldPastPicture(atlantis, 67, 929) == 2);
		for (int n = 0; n < 3; ++n) assert(worldPastPictureAt(atlantis, 67, 929, n) == 2 + n);
		assert(worldPastPictureAt(atlantis, 67, 929, 3) == 0);
		int found = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != atlantis || v.room != 67 || (v.object != 929 && v.object != 917 && v.object != 924)) continue;
			assert(!v.need && !v.bare && !v.powered && !v.later && !v.kids && !v.marks);
			if (v.object == 929) { assert(!v.with && v.reads == inVar && !worldValueAlso(v) && (v.kind == kWorldVerbOpen || v.kind == kWorldVerbClose)); found |= v.kind == kWorldVerbOpen ? 1 : 2; }
			else if (v.kind == kWorldVerbUse && v.with == 1011) { assert(v.reads == hatch && !worldValueAlso(v)); found |= v.object == 917 ? 4 : 8; }
			else if (v.kind == kWorldVerbPickUp) { assert(v.object == 924 && !v.with && v.reads == hatch && worldValueAlso(v) == inVar); found |= 16; }
			else { assert(v.object == 924 && v.kind == kWorldVerbUse && v.with == 1013 && v.reads == powered && worldValueAlso(v) == hatch); found |= 32; }
		}
		assert(found == 63);
		int alsos = 0;
		for (const WorldValueAlso &a : kWorldValueAlsos) alsos += a.game == atlantis && a.room == 67 && (a.object == 929 || a.object == 924);
		assert(alsos == 2 && worldValueRevealed(atlantis, 67, 917) && worldValueRevealed(atlantis, 67, 924) && !worldValueRevealed(atlantis, 67, 929));
	}
	std::puts("PASS: from 0542 Fate of Atlantis's desert dig's hatch by 1011 in (+ 221), its pictures, 924 fixed (+ 220) by 1013 powered, in the catalog");
	// (From 0550) Fate of Atlantis's Monte Carlo (room 27): Trottier's talk
	// (costume 46) by the path, 286 given, by 926 carried (a provisional
	// row of kWorldCarriedValues, room 67's), bits 228, 226, 264 and 227; he
	// gone by 225 unless 926 is carried without the Sunstone; the export
	// waiting for him to come in (kWorldTalkComings) and beginning his talk
	// with the Sunstone carried; the chase to room 70 set aside
	// (kWorldTalkVoyages); room 28's way back clearing 228 on the team's
	// path; the bits and the seance's answers kept; version 53 on.
	{
		using namespace WorldCatalog;
		const int atlantis = 4, person = kWorldPersonThing + 46;
		assert(worldExportVersion("atlantis") >= 53);
		const WorldTalk *talk = nullptr;
		for (const WorldTalk &t : kWorldTalks) if (t.game == atlantis && t.room == 27) { assert(!talk); talk = &t; }
		assert(talk && talk->object == person && talk->kind == kWorldVerbTalk && talk->costume == 46 && talk->reads == 238 && talk->gives == 286);
		const int also[kWorldTalkAlso] = {kWorldAtlantisCarried926, 0x8000 + 228, 0x8000 + 226, 0x8000 + 264, 0x8000 + 227, 0};
		for (int k = 0; k < kWorldTalkAlso; ++k) assert(talk->also[k] == also[k]);
		const WorldCarriedValue *cloth = worldCarriedValue(atlantis, kWorldAtlantisCarried926), *stone = worldCarriedValue(atlantis, kWorldAtlantisCarried934);
		assert(cloth && cloth->rooms[0] == 67 && cloth->things[0] == 926 && !cloth->things[1] && stone && stone->rooms[0] == 68 && stone->things[0] == 934 && !stone->things[1]);
		int gone = 0;
		for (const WorldCastGone &g : kWorldCastGones)
			if (g.game == atlantis && g.costume == 46) { assert(g.room == 27 && g.var == 0x8000 + 225); ++gone; }
		assert(sizeof(kWorldCastGoneBacks) / sizeof(kWorldCastGoneBacks[0]) == 2 /* (from 0556 actor 11's: see the market's case) */ && kWorldCastGoneBacks[0].game == atlantis && kWorldCastGoneBacks[0].costume == 46 && kWorldCastGoneBacks[0].room == 27 &&
			kWorldCastGoneBacks[0].when == kWorldAtlantisCarried926 && kWorldCastGoneBacks[0].butNot == kWorldAtlantisCarried934 && worldCarriedValue(atlantis, kWorldAtlantisCarried926));
		for (const WorldCastWhile &w : kWorldCastWhiles) assert(!(w.game == atlantis && w.room == 27));
		assert(gone == 1);
		const WorldTalkComing *coming = worldTalkComing(atlantis, 27, 46);
		assert(coming && coming->frames == 600 && !worldTalkComing(atlantis, 28, 46) && sizeof(kWorldTalkComings) / sizeof(kWorldTalkComings[0]) == 1);
		int begins = 0;
		for (const WorldTalkBegin &b : kWorldTalkBegins) if (b.game == atlantis && b.room == 27) { assert(b.object == person && b.var == kWorldAtlantisCarried934 && b.value == 1 && !b.x && !b.y); ++begins; }
		assert(begins == 1 && worldTalkVoyage(atlantis, 27, person, 70) && !worldTalkVoyage(atlantis, 27, person, 28));
		int doors = 0;
		for (const WorldDoorValue &d : kWorldDoorValues) if (d.game == atlantis) { assert(d.room == 28 && d.door == 292 && d.var == 0x8000 + 228 && d.value == 1 && d.sets == 238 && d.to == 0); ++doors; }
		assert(doors == 1);
		const int bits[] = {225, 226, 227, 228, 231, 233, 234, 235, 236, 237, 238, 239, 240, 241, 242, 254, 255, 263, 264};
		for (int b : bits) assert(worldKeptValue(atlantis, 0x8000 + b) && worldKeptValueAs(atlantis, 0x8000 + b, 1) == 1 && worldKeptValueAs(atlantis, 0x8000 + b, 2) == -1);
		for (int v = 381; v <= 383; ++v) for (int x = 1; x <= 5; ++x) assert(worldKeptValueAs(atlantis, v, x) == (x <= 4 ? x : -1));
		assert(!worldKeptValue(atlantis, 0x8000 + 232) && !worldKeptValue(atlantis, 214));
	}
	std::puts("PASS: from 0550 Fate of Atlantis's Monte Carlo (Trottier's talk by the path, 286 given, 926 asked of, the seance set up, room 28's way back), in the catalog");
	// (From 0556) Fate of Atlantis's Algiers market (room 29) by the path:
	// five talks (the trader 305, costume 67, by 863 carried and his wish,
	// 372 and 373 drawn 0 to 3 as his talk begins while bit 295 is clear,
	// kWorldTalkNumbers, 309 given; 306's performer 306, 68; 307's man
	// 307, 69, on every path; Sophia, 12, there on the team's only; actor 11,
	// 97, there while bit 320 is set and 318 is not, 865 given); the trader
	// and 306's performer gone off the team's path; the knife trick's
	// session (local 207, its verbs the game's own, 4: `late` 0, 308 shown
	// only while it is on, its clock 61 frames of 6 ticks); 307's man's Give
	// of 309 by the path; the curtain's Push by the session; the wits' path's
	// arrival at its 324; their arrival classes; 863's class 6 kept; their
	// carried rows (provisional constants); global 136 and local 211 waited
	// for (kWorldTalkWalkUps); version 59 on.
	{
		using namespace WorldCatalog;
		const int atlantis = 4;
		assert(sameId(kWorldGames[atlantis].gameid, "atlantis") && worldExportVersion("atlantis") >= 54); // (v54 as stacked: v59 as written)
		struct Want { int object, costume, reads, gives; int also[kWorldTalkAlso]; };
		const Want wants[] = {{305, 67, kWorldAtlantisCarried863, 309, {372, 373, 0x8000 + 295, kWorldAtlantisClass863, 0, 0}},
			{306, 68, 0x8000 + 289, 0, {kWorldAtlantisCarried311, 0x8000 + 291, 0x8000 + 336, 0, 0, 0}},
			{307, 69, 238, 0, {kWorldAtlantisCarried865, 0x8000 + 335, 0x8000 + 298, 0x8000 + 299, 0x8000 + 300, 0}},
			{kWorldPersonThing + 12, 12, 378, 0, {0x8000 + 289, kWorldAtlantisCarried311, kWorldAtlantisCarried309, 0x8000 + 296, 0, 0}},
			{kWorldPersonThing + 97, 97, 0x8000 + 318, 865, {0x8000 + 730, 0, 0, 0, 0, 0}}};
		int talks = 0;
		for (const WorldTalk &t : kWorldTalks) {
			if (t.game != atlantis || t.room != 29) continue;
			++talks;
			const Want *w = nullptr;
			for (const Want &x : wants) if (x.object == t.object) w = &x;
			assert(w && t.kind == kWorldVerbTalk && t.costume == w->costume && t.reads == w->reads && t.gives == w->gives);
			for (int k = 0; k < kWorldTalkAlso; ++k) assert(t.also[k] == w->also[k]);
			// (Its ways of beginning: the product of each value's own, 128 at most.)
			long ways = 1;
			const int values[1 + kWorldTalkAlso] = {t.reads, t.also[0], t.also[1], t.also[2], t.also[3], t.also[4], t.also[5]};
			for (int v : values) {
				if (!v) continue;
				int n = 1;
				if (worldCarriedValue(atlantis, v)) n = 2; // (carried or not)
				else while (n < 8 && worldKeptValueAs(atlantis, v, n) == n) ++n;
				ways *= n;
			}
			assert(ways >= 1 && ways <= 128);
			if (t.object == 305) assert(ways == 128);
		}
		assert(talks == 5);
		// (Its wish: 372 and 373 kept 0 to 3, drawn while 295 is clear.)
		for (int v = 372; v <= 373; ++v) {
			for (int x = 1; x <= 4; ++x) assert(worldKeptValueAs(atlantis, v, x) == (x <= 3 ? x : -1));
			const WorldTalkNumber *n = worldTalkNumber(atlantis, v);
			assert(n && n->lo == 0 && n->hi == 3 && n->unless == 0x8000 + 295 && !worldTalkNumber(atlantis + 1, v));
		}
		assert(!worldTalkNumber(atlantis, 374) && sizeof(kWorldTalkNumbers) / sizeof(kWorldTalkNumbers[0]) == 2);
		for (int x = 1; x <= 4; ++x) assert(worldKeptValueAs(atlantis, 378, x) == (x <= 3 ? x : -1) && worldKeptValueAs(atlantis, 377, x) == (x <= 2 ? x : -1));
		const int bits[] = {285, 286, 289, 290, 291, 292, 293, 294, 295, 296, 297, 298, 299, 300, 318, 320, 325, 326, 327, 328, 329, 330, 331, 332, 333, 334, 335, 336, 340, 347, 348, 349, 350, 351, 730};
		for (int b : bits) assert(worldKeptValue(atlantis, 0x8000 + b) && worldKeptValueAs(atlantis, 0x8000 + b, 1) == 1 && worldKeptValueAs(atlantis, 0x8000 + b, 2) == -1);
		// (The knife trick's session.)
		const WorldSession *trick = worldSession(atlantis, kWorldAtlantisSession29);
		assert(trick && kWorldSessions[4].game == atlantis && kWorldSessions[4].room == 29 && kWorldSessions[4].script == 207 && trick->room == 29 && trick->script == 207 && trick->verbs == 4 && !trick->late && trick->shows == 308 && worldSessionIn(atlantis, 29) == kWorldAtlantisSession29);
		for (int k = 2; k <= 3; ++k) assert(kWorldSessions[k].game == -1 && !worldSession(atlantis, kWorldSessionValue + k)); // (as stacked + 1 is 0519's)
		assert(worldKeptValue(atlantis, kWorldAtlantisSession29) && worldKeptValueAs(atlantis, kWorldAtlantisSession29, 1) == 1);
		const WorldSessionClock *clock = worldSessionClock(atlantis, kWorldAtlantisSession29);
		assert(clock && !clock->late && clock->over == 61 * 6 && !clock->waited && !clock->overVar);
		// (307's man's Give of 309 by the path, the curtain's Push by the session.)
		int give = 0, push = 0, also = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != atlantis || v.room != 29) continue;
			give += v.object == 307 && v.kind == kWorldVerbGive && v.with == 309 && v.reads == 238 && !v.need;
			push += v.object == 308 && v.kind == kWorldVerbPush && !v.with && v.reads == kWorldAtlantisSession29 && worldValueAlso(v) == 238;
		}
		for (const WorldValueAlso &a : kWorldValueAlsos) also += a.game == atlantis && a.room == 29 && a.object == 308 && a.kind == kWorldVerbPush && a.reads == kWorldAtlantisSession29 && a.also == 238;
		assert(give == 1 && push == 1 && also == 1);
		// (The wits' and the fists' paths' arrival, at its 324.)
		int arrivals = 0;
		for (const WorldValueArrival &a : kWorldValueArrivals)
			if (a.game == atlantis && a.room == 29 && a.at == 324) { assert(a.var == 238 && a.first == 1 && a.last == 2 && !a.need && !a.also); ++arrivals; }
		assert(arrivals == 1);
		// (Its arrival classes: the three made touchable, 306's performer's
		// made untouchable again off the team's path; 863's class 6 kept.)
		int touchable = 0, untouchable = 0;
		for (const WorldArrivalClass &c : kWorldArrivalClasses) {
			if (c.game != atlantis || c.room != 29) continue;
			if (c.cls == -32) { assert(!c.var && !c.value && (c.object == 305 || c.object == 306 || c.object == 307)); ++touchable; }
			else { assert(c.var == 238 && c.value == 1 && c.object == 306 && c.cls == 32); ++untouchable; }
		}
		assert(touchable == 3 && untouchable == 1);
		const WorldKeptClass *mask = worldKeptClass(atlantis, kWorldAtlantisClass863);
		assert(mask && kWorldKeptClasses[237].game == atlantis && kWorldKeptClasses[237].object == 863 && kWorldKeptClasses[237].cls == -6 && mask->object == 863 && mask->cls == -6 && worldKeptValue(atlantis, kWorldAtlantisClass863));
		for (int k = 222; k < 237; ++k) assert(kWorldKeptClasses[k].game == -1 && !kWorldKeptClasses[k].object); // (as stacked + 222 to + 236 held: + 83 to + 221 are other patches' own rows)
		// (Its cast.)
		int gone = 0, back = 0, whiles = 0;
		for (const WorldCastGone &g : kWorldCastGones) if (g.game == atlantis && g.room == 29) { assert(((g.costume == 67 || g.costume == 68) && g.var == 238) || (g.costume == 97 && !g.var)); ++gone; }
		for (const WorldCastGoneBack &b : kWorldCastGoneBacks) if (b.game == atlantis && b.room == 29) { assert(b.costume == 97 && b.when == 0x8000 + 320 && b.butNot == 0x8000 + 318); ++back; }
		for (const WorldCastWhile &w : kWorldCastWhiles) if (w.game == atlantis && w.room == 29) { assert(w.costume == 12 && !w.var && w.unless == 238); ++whiles; }
		assert(gone == 3 && back == 1 && whiles == 1);
		// (Its talks begun: each by its place's arrival (224) and the path.)
		int begins = 0;
		for (const WorldTalkBegin &b : kWorldTalkBegins) if (b.game == atlantis && b.room == 29) ++begins;
		const WorldTalkBegin *follower = nullptr;
		for (const WorldTalkBegin &b : kWorldTalkBegins) if (b.game == atlantis && b.room == 29 && b.object == kWorldPersonThing + 97 && b.var == 224) follower = &b;
		assert(begins == 12 && follower && follower->value == 78 && follower->x == 191 && follower->y == 131);
		// (Its carried rows, provisional: + 14 to + 19 held for others' rows.)
		struct Carry { int var, room, thing; };
		const Carry carries[] = {{kWorldAtlantisCarried863, 64, 863}, {kWorldAtlantisCarried309, 29, 309}, {kWorldAtlantisCarried310, 29, 310}, {kWorldAtlantisCarried311, 29, 311}, {kWorldAtlantisCarried865, 64, 865}};
		for (const Carry &c : carries) {
			const WorldCarriedValue *w = worldCarriedValue(atlantis, c.var);
			assert(w && w->rooms[0] == c.room && w->things[0] == c.thing && !w->things[1] && worldCarriedRoom(atlantis, c.thing) == c.room);
		}
		assert(kWorldAtlantisCarried863 == kWorldCarriedValue + 20 && kWorldAtlantisCarried865 == kWorldCarriedValue + 24);
		for (int k = 14; k < 20; ++k) assert(kWorldCarriedValues[k].game >= 0); // (as stacked + 14 to + 19 are other patches' rows, none held: + 18 and + 19 0550's)
		// (Its walks up: global 136 and local 211 waited for.)
		const WorldTalkWalkUp *walk = worldTalkWalkUp(atlantis, 29);
		assert(walk && walk->script == 136 && walk->talk == 211 && !worldTalkWalkUp(atlantis, 27) && sizeof(kWorldTalkWalkUps) / sizeof(kWorldTalkWalkUps[0]) == 1);
	}
	std::puts("PASS: from 0556 Fate of Atlantis's Algiers market (its five talks by the path, the trader's wish drawn and his trade, 307's man's Give, Sophia's distraction and the knife trick's session, actor 11's 865), in the catalog");
	// (From 0562) Fate of Atlantis's template rooms' instances as places of
	// their own (worldMapPseudo): the labyrinth's cells (resource 50: 140 to
	// 144, 146, 148 to 158, 160, 161), the catacombs' (51: 162 to 167, 169 to
	// 172, 174 to 177) and room 72's 178 to 181; no 50, 51, 72, nor 145, 168
	// (no place in their entries), 147, 159, 173, 182 (no door in); only the
	// Sahara an instance still; 169's shelf by itself, 178 arrived at as from
	// 179; Var 412 at 1 (the trapdoor in 157) preset and on every arrival in
	// the cells that read it; 50, 51 and 72 moved (kWorldPlaceMoves); no
	// other game's map row a later pseudo room; version 65 on.
	{
		using namespace WorldCatalog;
		const int atlantis = 4;
		assert(sameId(kWorldGames[atlantis].gameid, "atlantis") && worldExportVersion("atlantis") >= 55); // (v55 as stacked: v65 as written)
		assert(!worldPresetInstance(atlantis, 50) && !worldPresetInstance(atlantis, 51) && worldPresetInstance(atlantis, 20) == 138);
		assert(sizeof(kWorldPresetInstances) / sizeof(kWorldPresetInstances[0]) == 1);
		assert(sizeof(kWorldPresetInstanceClassesOn) / sizeof(kWorldPresetInstanceClassesOn[0]) == 1 && kWorldPresetInstanceClassesOn[0].game == atlantis &&
			kWorldPresetInstanceClassesOn[0].room == 169 && kWorldPresetInstanceClassesOn[0].object == 641 && kWorldPresetInstanceClassesOn[0].cls == 19);
		int instanceVars = 0;
		for (const WorldPresetInstanceVar &v : kWorldPresetInstanceVars) if (v.room == 178) { assert(v.game == atlantis && v.var == 224 && v.value == 179); ++instanceVars; }
		assert(instanceVars == 1);
		int presets = 0, arrivals = 0;
		for (const WorldPresetVar &v : kWorldPresetVars) if (v.game == atlantis) { assert(v.var == 412 && v.value == 1); ++presets; }
		for (const WorldArrivalVar &a : kWorldArrivalVars)
			if (a.game == atlantis && a.var == 412) { assert(a.value == 1 && a.always && (a.room == 146 || a.room == 157 || a.room == 171 || a.room == 174 || a.room == 177)); ++arrivals; }
		assert(presets == 1 && arrivals == 5);
		assert(sizeof(kWorldPlaceMoves) / sizeof(kWorldPlaceMoves[0]) == 3);
		for (const WorldPlaceMove &m : kWorldPlaceMoves) assert(m.game == atlantis);
		assert(worldPlaceMoved(atlantis, 50) == 161 && worldPlaceMoved(atlantis, 51) == 169 && worldPlaceMoved(atlantis, 72) == 178 && worldPlaceMoved(atlantis, 49) == 49 && worldPlaceMoved(0, 50) == 50);
		const WorldMap *map = worldMap(atlantis);
		assert(map && map->roomCount == 73 - 3 + 33 + 4 && map->linkCount == 333);
		const int cells50[] = {140, 141, 142, 143, 144, 146, 148, 149, 150, 151, 152, 153, 154, 155, 156, 157, 158, 160, 161};
		const int cells51[] = {162, 163, 164, 165, 166, 167, 169, 170, 171, 172, 174, 175, 176, 177};
		for (int r : cells50) assert(worldMapResource(atlantis, r) == 50 && worldMapPseudo(atlantis, r));
		for (int r : cells51) assert(worldMapResource(atlantis, r) == 51 && worldMapPseudo(atlantis, r));
		for (int r = 178; r <= 181; ++r) assert(worldMapResource(atlantis, r) == 72 && worldMapPseudo(atlantis, r));
		for (int r : {50, 51, 72, 145, 147, 159, 168, 173, 182}) assert(!worldMapResource(atlantis, r) && !worldMapPseudo(atlantis, r));
		assert(!worldMapPseudo(atlantis, 49) && !worldMapPseudo(atlantis, 20));
		int pseudo = 0;
		for (int i = 0; i < map->roomCount; ++i) pseudo += map->rooms[i].room >= 0x80;
		assert(pseudo == 33 + 4);
		// (Every link's room and target a listed room; none into or out of
		// the old rooms nor the cells no door leads into; 142's 610 and 613
		// drawn on the fists' path only, switched; room 72's instances'.)
		auto listed = [&](int room) { for (int i = 0; i < map->roomCount; ++i) if (map->rooms[i].room == room) return true; return false; };
		int cellDoors = 0, doors72 = 0, into = 0;
		for (int i = 0; i < map->linkCount; ++i) {
			const WorldLink &l = map->links[i];
			assert(listed(l.room) && listed(l.target));
			for (int r : {50, 51, 72, 145, 147, 159, 168, 173, 182}) assert(l.room != r && l.target != r);
			cellDoors += l.room >= 140 && l.room <= 177;
			doors72 += l.room >= 178 && l.room <= 181;
			into += l.room < 128 && l.target >= 140 && l.target <= 181;
			if (l.room == 142 && (l.object == 610 || l.object == 613)) assert(l.switched);
			if (l.room == 142 && l.object == 612) assert(!l.switched);
		}
		assert(cellDoors == 81 && doors72 == 8 && into == 22);
		const WorldLink *l = worldLinkFrom(atlantis, 149, 613);
		assert(l && l->target == 169 && l->arrival == 679);
		assert((l = worldLinkFrom(atlantis, 52, 704)) && l->target == 141 && l->arrival == 610);
		assert((l = worldLinkFrom(atlantis, 179, 982)) && l->target == 178 && l->arrival == 974 && l->switched);
		assert((l = worldLinkFrom(atlantis, 69, 942)) && l->target == 179 && l->arrival == 981 && l->switched);
		assert((l = worldLinkFrom(atlantis, 59, 812)) && l->target == 180 && l->arrival == 982 && !l->switched);
		assert((l = worldLinkFrom(atlantis, 33, 381)) && l->target == 181 && l->arrival == 983);
		assert(!worldLinkFrom(atlantis, 180, 971) && !worldLinkFrom(atlantis, 181, 974) && !worldLinkFrom(atlantis, 181, 982)); // (no Walk there: walls)
		assert(!worldLinkFrom(atlantis, 154, 652) && !worldLinkFrom(atlantis, 157, 648) && !worldLinkFrom(atlantis, 171, 696) && !worldLinkFrom(atlantis, 174, 696)); // (the hatch's and the trapdoor's, later)
		// (No other game's map row a later game's pseudo room; Monkey Island's
		// still its version's: 130 to 132 resource 1, 201 to 220 resource 58.)
		for (int g = 0; g < worldGameCount(); ++g) {
			const WorldMap *m = worldMap(g);
			for (int i = 0; m && g != atlantis && i < m->roomCount; ++i) assert(!worldMapPseudo(g, m->rooms[i].room));
		}
		int monkey = 0;
		const WorldMap *mi = worldMap(0);
		for (int i = 0; mi && i < mi->roomCount; ++i)
			if (mi->rooms[i].room >= 0x80) { assert(mi->rooms[i].resource == (mi->rooms[i].room <= 132 ? 1 : 58)); ++monkey; }
		assert(monkey == 23 && kWorldGames[0].version == 4);
	}
	std::puts("PASS: from 0562 Fate of Atlantis's template rooms' instances as places (the labyrinth's and the catacombs' cells, room 72's 178 to 181; kWorldPlaceMoves; Var 412 at 1), in the catalog");
	// (From 0467) The Green Tentacle fed (kWorldValueReaders, kWorldKeptValues):
	// his ten rows in his room (20), Give, the food and the drink read by 98,
	// the wax fruit by nothing; 98 kept from 1 to 7, 99 at 1. Version 53 on.
	{
		using namespace WorldCatalog;
		const int maniac = 10;
		assert(sameId(kWorldGames[maniac].gameid, "maniac") && worldExportVersion("maniac") >= 53);
		int food = 0, fruit = 0, drink = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != maniac || v.object != kWorldPersonThing + 14 || v.kind != kWorldVerbGive) continue;
			assert(v.room == 20 && !v.need && !v.kids && (!v.marks || v.with == 132)); // (from 0492 the jar by its water)
			if (v.with == 87 || v.with == 90 || v.with == 91 || v.with == 92 || v.with == 128 || v.with == 129 || v.with == 96 || v.with == 97) { assert(v.reads == 98); ++food; }
			if (v.with == 198) { assert(v.reads == 0); ++fruit; }
			if (v.with == 130) { assert(v.reads == 98); ++drink; }
		}
		assert(food == 8 && fruit == 1 && drink == 1);
		for (int n = 1; n <= 7; ++n) assert(worldKeptValueAs(maniac, 98, n) == n);
		assert(worldKeptValueAs(maniac, 98, 8) == -1 && worldKeptValueAs(maniac, 99, 1) == 1 && worldKeptValueAs(maniac, 99, 2) == -1);
		// (The arcade's other machines by its wires fixed, a thing's picture.)
		const WorldPictureValue *wires = worldPictureValue(maniac, kWorldThingPicture + 225);
		assert(kWorldThingPicture == 0x7000 && wires && wires->room == 15 && worldKeptValueAs(maniac, kWorldThingPicture + 225, 1) == 1);
		int machines = 0;
		for (const WorldValueReader &v : kWorldValueReaders)
			if (v.game == maniac && v.room == 18 && v.reads == kWorldThingPicture + 225) { assert(v.kind == kWorldVerbUse && v.with == 221 && v.object != 442 && v.object >= 438 && v.object <= 443); ++machines; }
		assert(machines == 5);
	}
	std::puts("PASS: the mansion's Green Tentacle fed and given a drink, and the arcade's other machines by its wires, in the catalog");
	// (From 0492) The glass jar given to the Green Tentacle (kWorldValueReaders:
	// in his room, by 98 and the jar's water, kWorldMarks' 166 at 1) and his
	// lines at his post (kWorldPostLines: room 12's script 51 at door 457, his
	// by 98 within 3, Bernard's own within 10, filed under his costume and
	// under Bernard's kids' need). Version 54 on.
	{
		using namespace WorldCatalog;
		const int maniac = 10;
		assert(sameId(kWorldGames[maniac].gameid, "maniac") && worldExportVersion("maniac") >= 54);
		int jar = 0;
		for (const WorldValueReader &v : kWorldValueReaders)
			if (v.game == maniac && v.with == 132 && v.object == kWorldPersonThing + 14) { assert(v.room == 20 && v.kind == kWorldVerbGive && v.reads == 98 && !v.marks && worldValueAlso(v) == 166); ++jar; } // (from 0532 by 166 kept, its second value)
		assert(jar == 1 && worldVarMark(maniac, 166, 1) < 0); // (from 0532 no longer a mark)
		int his = 0, own = 0;
		for (const WorldPostLine &p : kWorldPostLines) {
			assert(p.game == maniac && p.room == 12 && p.door == 457 && p.costume == 14 && p.script == 51 && p.also == 161);
			if (!p.kid) { assert(p.reads == 98 && p.near == 3 && worldPostLineNeed(p) == kWorldPersonThing + 14); ++his; }
			else { assert(p.kid == 5 && !p.reads && p.near == 5 && p.near < 10 && worldPostLineNeed(p) == kWorldKidsNeed + (1 << 5)); ++own; }
		}
		assert(his == 1 && own == 1);
	}
	std::puts("PASS: from 0492 the glass jar given to the Green Tentacle by its water, and his lines at his post, in the catalog");
	// (From 0532) The jar's, the sponge's and the darkroom tray's contents
	// kept (166, 168 and 171 at 1 to 4), the jar no longer a mark (seven, its
	// old index kManiacOldWaterMark); the rows that fill, soak, swap and heat
	// them (the tray's by its own and theirs, kWorldValueAlsos; the
	// microwave's Turn on with the jar in alone, its count at 4,
	// kWorldRowVars), the old marks' readers of the jar gone; the version.
	{
		using namespace WorldCatalog;
		const int maniac = 10;
		assert(worldExportVersion("maniac") >= 55);
		int marks = 0;
		for (const WorldMark &m : kWorldMarks) if (m.game == maniac) { assert(m.bit || m.var != 166); ++marks; }
		assert(marks == 7 && kManiacOldWaterMark == 7);
		const int vars[] = {166, 168, 171};
		for (int var : vars) {
			assert(worldKeptValue(maniac, var));
			for (int n = 1; n <= 4; ++n) assert(worldKeptValueAs(maniac, var, n) == n);
			assert(worldKeptValueAs(maniac, var, 5) == -1);
		}
		for (const WorldMarkReader &r : kWorldMarkReaders) assert(r.game != maniac || r.with != 132 || r.object != 85 || r.kind != kWorldVerbUse);
		assert(!worldMarkReader(maniac, 7, 88, kWorldVerbUse, 132) && !worldMarkReader(maniac, 7, 85, kWorldVerbUse, 132) && worldMarkReader(maniac, 7, 85, kWorldVerbTurnOn, 0));
		// (room, object, kind, with, need, bare, powered, reads, second)
		static const int rows[][9] = {{7, 88, kWorldVerbUse, 132, 0, 0, 0, 0, 0}, {7, 88, kWorldVerbUse, 123, 0, 0, 0, 0, 0},
			{24, 253, kWorldVerbUse, 132, 0, 0, 0, 0, 0}, {24, 253, kWorldVerbUse, 123, 0, 0, 0, 0, 0}, {24, 233, kWorldVerbUse, 132, 0, 0, 0, 0, 0}, {24, 233, kWorldVerbUse, 123, 0, 0, 0, 0, 0},
			{6, 139, kWorldVerbUse, 132, 0, 0, 0, 0, 0}, {6, 139, kWorldVerbUse, 123, 0, 0, 0, 0, 0}, {29, 65, kWorldVerbUse, 123, 0, 0, 0, 0, 0},
			{24, 123, kWorldVerbUse, 132, 0, 0, 0, 166, 0}, {23, 391, kWorldVerbUse, 132, 0, 0, 0, 171, 166}, {23, 391, kWorldVerbUse, 123, 0, 0, 0, 171, 168},
			{7, 85, kWorldVerbUse, 132, 0, 0, 0, 166, 0}, {7, 85, kWorldVerbTurnOn, 0, 83, 31, 1, 166, 0}};
		for (const int (&w)[9] : rows) {
			int found = 0;
			for (const WorldValueReader &v : kWorldValueReaders)
				if (v.game == maniac && v.room == w[0] && v.object == w[1] && v.kind == w[2] && v.with == w[3]) {
					assert(v.need == w[4] && v.bare == w[5] && v.powered == w[6] && v.reads == w[7] && worldValueAlso(v) == w[8] && !v.marks && !v.kids && !v.later);
					++found;
				}
			assert(found == 1);
		}
		int alsos = 0, rowVars = 0;
		for (const WorldValueAlso &a : kWorldValueAlsos) alsos += a.game == maniac && a.also != 174 && a.also != 155; // (from 0533 the plant's its own; from 0534 the film's)
		for (const WorldRowVar &r : kWorldRowVars) if (r.game == maniac) { assert(r.room == 7 && r.object == 85 && r.kind == kWorldVerbTurnOn && r.var == 85 && r.value == 4); ++rowVars; }
		assert(alsos == 3 && rowVars == 1);
	}
	std::puts("PASS: from 0532 the glass jar's, the sponge's and the darkroom tray's contents kept, filled, soaked up, swapped and heated, in the catalog");
	// (From 0533) The man-eating plant: 174 (1, 2, 255) and 193 (1) kept; its
	// Use and its Give with the jar and the sponge by what they hold and by
	// 174 (kWorldValueAlsos), with the Pepsi by 174; the version.
	{
		using namespace WorldCatalog;
		const int maniac = 10;
		assert(worldExportVersion("maniac") >= 56);
		assert(worldKeptValueAs(maniac, 174, 1) == 1 && worldKeptValueAs(maniac, 174, 2) == 2 && worldKeptValueAs(maniac, 174, 255) == 255 && worldKeptValueAs(maniac, 174, 3) == -1);
		assert(worldKeptValueAs(maniac, 193, 1) == 1 && worldKeptValueAs(maniac, 193, 2) == -1);
		static const int rows[][6] = {{27, 304, kWorldVerbUse, 132, 166, 174}, {27, 304, kWorldVerbUse, 123, 168, 174}, {27, 304, kWorldVerbUse, 93, 174, 0},
			{27, kWorldPersonThing + 19, kWorldVerbGive, 132, 166, 174}, {27, kWorldPersonThing + 19, kWorldVerbGive, 123, 168, 174}, {27, kWorldPersonThing + 19, kWorldVerbGive, 93, 174, 0}};
		for (const int (&w)[6] : rows) {
			int found = 0;
			for (const WorldValueReader &v : kWorldValueReaders)
				if (v.game == maniac && v.room == w[0] && v.object == w[1] && v.kind == w[2] && v.with == w[3]) {
					assert(!v.need && !v.bare && !v.powered && v.reads == w[4] && worldValueAlso(v) == w[5] && !v.marks && !v.kids && !v.later);
					++found;
				}
			assert(found == 1);
		}
		int alsos = 0;
		for (const WorldValueAlso &a : kWorldValueAlsos) alsos += a.game == maniac && a.also == 174;
		assert(alsos == 4);
	}
	std::puts("PASS: from 0533 the man-eating plant grown by what the jar and the sponge hold and given the Pepsi, in the catalog");
	// (From 0534) The film: 155 (1 to 3) and 93 (1) kept; opened and read by
	// 155; the darkroom's tray used with it by Michael alone, powered, by 171
	// and 155 (kWorldValueAlsos); given to Weird Ed by 155; the version.
	{
		using namespace WorldCatalog;
		const int maniac = 10;
		assert(worldExportVersion("maniac") >= 57);
		assert(worldKeptValueAs(maniac, 155, 3) == 3 && worldKeptValueAs(maniac, 155, 4) == -1 && worldKeptValueAs(maniac, 93, 1) == 1 && worldKeptValueAs(maniac, 93, 2) == -1);
		static const int rows[][8] = {{1, 56, kWorldVerbOpen, 0, 155, 0, 0, 0}, {1, 56, kWorldVerbRead, 0, 155, 0, 0, 0},
			{23, 391, kWorldVerbUse, 56, 171, 155, 1, 1 << 4}, {26, kWorldPersonThing + 11, kWorldVerbGive, 56, 155, 0, 0, 0}};
		for (const int (&w)[8] : rows) {
			int found = 0;
			for (const WorldValueReader &v : kWorldValueReaders)
				if (v.game == maniac && v.room == w[0] && v.object == w[1] && v.kind == w[2] && v.with == w[3]) {
					assert(!v.need && !v.bare && v.reads == w[4] && worldValueAlso(v) == w[5] && v.powered == w[6] && v.kids == w[7] && !v.marks && !v.later);
					++found;
				}
			assert(found == 1);
		}
		int alsos = 0;
		for (const WorldValueAlso &a : kWorldValueAlsos) alsos += a.game == maniac && a.also == 155;
		assert(alsos == 1);
	}
	std::puts("PASS: from 0534 the film opened, read, developed by Michael in the darkroom's tray and given to Weird Ed by what it is, in the catalog");
	// (From 0473) Monkey Island's poodles and high street: the meat's class
	// 6 kept as kWorldClassValue + 56 (the last of kWorldKeptClasses), set by
	// the petal either way and read by the poodles' Give and Use (with bit
	// 15, asleep, too), their own verbs by bit 15; the ad panel their script
	// draws a passing picture; the high street's doors each into its own
	// room, its other archway no door; the version.
	{
		using namespace WorldCatalog;
		int mi = -1;
		for (int g = 0; g < worldGameCount(); ++g) if (sameId(kWorldGames[g].gameid, "monkey")) mi = g;
		assert(mi == 0 && worldExportVersion("monkey") >= 43); // (from 0474 44)
		const int drugged = kWorldClassValue + 56;
		const WorldKeptClass *meat = worldKeptClass(mi, drugged);
		assert(meat && meat->object == 331 && meat->cls == 6 && worldKeptClassHas(*meat, 1) && !worldKeptClassHas(*meat, 0) && worldKeptClass(mi, drugged + 1) != meat); // (from 0474 + 57 its foyer's door after it)
		assert(worldKeptValue(mi, drugged) && worldKeptValueAs(mi, drugged, 1) == 1 && worldKeptValue(mi, 0x8000 + 15) && worldKeptValueAs(mi, 0x8000 + 15, 1) == 1 && worldKeptValueAs(mi, 0x8000 + 15, 2) == -1);
		int petal = 0, poodles = 0, asleep = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != mi) continue;
			if (v.reads == drugged) {
				if ((v.room == 41 && v.object == 331 && v.with == 670) || (v.room == 201 && v.object == 670 && v.with == 331)) { assert(v.kind == kWorldVerbUse && v.need == kWorldCarriedNeed); ++petal; }
				else { assert(v.room == 36 && v.object == 475 && v.with == 331 && (v.kind == kWorldVerbGive || v.kind == kWorldVerbUse) && worldValueAlso(v) == 0x8000 + 15); ++poodles; }
			} else if (v.reads == 0x8000 + 15) {
				assert(v.room == 36 && v.object == 475 && !v.with && (v.kind == kWorldVerbLook || v.kind == kWorldVerbWalk || v.kind == kWorldVerbTalk));
				++asleep;
			}
		}
		assert(petal == 2 && poodles == 2 && asleep == 3);
		assert(worldPassingPicture(mi, 36, 476) && !worldPassingPicture(mi, 36, 475) && !worldPassingPicture(1, 36, 476) && sizeof(kWorldPassingPictures) / sizeof(kWorldPassingPictures[0]) == 1);
		static const int ways[][3] = {{441, 32, 433}, {442, 35, 459}, {443, 31, 413}, {446, 30, 401}, {447, 78, 819}};
		for (const auto &w : ways) {
			const WorldLink *l = worldLinkFrom(mi, 34, w[0]);
			assert(l && l->target == w[1] && l->arrival == w[2] && (l->switched != 0) == (w[0] >= 446));
			const WorldLink *back = worldLinkFrom(mi, w[1], w[2]);
			assert(back && back->target == 34);
		}
		assert(!worldLinkFrom(mi, 34, 445) && worldMap(mi)->linkCount == 229);
	}
	std::puts("PASS: from 0473 Monkey Island's poodles put to sleep by the meat drugged with the yellow petal (class 6 kept, bit 15) and its high street's doors each into its own room, in the catalog");
	// (From 0474) Monkey Island's foyer's first visit: its door's class 6
	// kept as kWorldClassValue + 57 (row 57 of kWorldKeptClasses; from 0478
	// Full Throttle's + 58 and + 59 after it, 60 rows), and bit
	// 481; the door's Open and Walk to read + 57, its walk answered in its
	// place from its picture 1 alone (kWorldWalkedTos); the foyer no door of
	// its own but the mansion's (633); the version.
	{
		using namespace WorldCatalog;
		const int mi = 0, shut = kWorldClassValue + 57;
		assert(sameId(kWorldGames[mi].gameid, "monkey") && worldExportVersion("monkey") >= 44); // (from 0491 45)
		const int classes = (int)(sizeof(kWorldKeptClasses) / sizeof(kWorldKeptClasses[0]));
		const WorldKeptClass *door = worldKeptClass(mi, shut);
		assert(classes == 324 /* (from 0633 324: room 61's 321 an exit, + 323; from 0631 323: the minefield, + 320 to + 322, + 281 to + 319 held; from 0590 281: + 238 to + 279 held, + 280 the lockup's crystal; from 0556 238: + 222 to + 236 held, + 237 its 863) */ /* (from 0542 222: the desert dig's hatch, + 220 and + 221, after + 216 to + 219, rows of no game; from 0540 216: the patrol halted, + 215; from 0539 215: the hand, + 214, after + 209 to + 213, rows of no game; from 0537 209: the string tied, + 208; from 0505 203: the dunk booth's hatch, + 202, after rows of no game; from 0499) */ && door->game == kWorldKeptClasses[57].game && door->object == kWorldKeptClasses[57].object && door->cls == kWorldKeptClasses[57].cls /* (from 0638 by its fields) */ && door->object == 632 && door->cls == 6 && worldKeptClassHas(*door, 1) && !worldKeptClassHas(*door, 0) &&
			worldKeptClassValue(*door, true) == 1 && !worldKeptTouch(*door, false) && !worldKeptClass(mi, shut + 1) && !worldKeptClass(1, shut));
		assert(worldKeptValue(mi, shut) && worldKeptValueAs(mi, shut, 1) == 1 && worldKeptValueAs(mi, shut, 2) == -1 && !worldKeptStart(mi, shut));
		assert(worldKeptValue(mi, 0x8000 + 481) && worldKeptValueAs(mi, 0x8000 + 481, 1) == 1 && !worldKeptStart(mi, 0x8000 + 481));
		int open = 0, walk = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != mi || (v.reads != shut && !(v.room == 53 && v.object == 632))) continue;
			assert(v.room == 53 && v.object == 632 && v.reads == shut && !v.with && !v.need && !v.bare && !v.later && !worldValueAlso(v));
			if (v.kind == kWorldVerbOpen) ++open;
			else { assert(v.kind == kWorldVerbWalk); ++walk; }
		}
		assert(open == 1 && walk == 1);
		assert(worldWalkedTo(mi, 53, 632, 1) && !worldWalkedTo(mi, 53, 632, 0) && !worldWalkedTo(mi, 53, 633, 1) && !worldWalkedTo(1, 53, 632, 1) &&
			sizeof(kWorldWalkedTos) / sizeof(kWorldWalkedTos[0]) == 1);
		assert(!worldLinkFrom(mi, 53, 632) && worldLinkFrom(mi, 53, 633) && worldLinkFrom(mi, 53, 633)->target == 36);
	}
	std::puts("PASS: from 0474 Monkey Island's foyer's first visit (its door walked to once open, its class 6 and bit 481 kept, kWorldWalkedTos) in the catalog");
	// (From 0491) Monkey Island's thievery trial to its end: Otis's class 6
	// (his breath) and his cake's kept as kWorldClassValue + 62 and + 63, at
	// those rows of kWorldKeptClasses, each 1 once taken; Otis given to
	// through 418; given the mints or the repellent, read by + 62, the cake
	// opened read by + 63 carried; the pieces of eight; the talks of the
	// storekeeper (by bit 420), Otis (by + 62), the hole (by + 63, the cake
	// carried, giving the idol) and the foyer's door (by the idol carried,
	// begun only so); Otis's talk after the mints; the version.
	{
		using namespace WorldCatalog;
		const int mi = 0, mints = kWorldClassValue + 62, opened = kWorldClassValue + 63;
		assert(sameId(kWorldGames[mi].gameid, "monkey") && worldExportVersion("monkey") >= 45); // (from 0507 46)
		const int classes = (int)(sizeof(kWorldKeptClasses) / sizeof(kWorldKeptClasses[0]));
		const WorldKeptClass &otis = kWorldKeptClasses[62], &cake = kWorldKeptClasses[63];
		assert(classes == 324 /* (from 0633 324: room 61's 321 an exit, + 323; from 0631 323: the minefield, + 320 to + 322, + 281 to + 319 held; from 0590 281: + 238 to + 279 held, + 280 the lockup's crystal; from 0556 238: + 222 to + 236 held, + 237 its 863; from 0542 222: the desert dig's hatch, + 220 and + 221, after + 216 to + 219, rows of no game; from 0540 216: the patrol halted, + 215; from 0539 215: the hand, + 214) */ && worldKeptClass(mi, mints) == &otis && worldKeptClass(mi, opened) == &cake);
		assert(otis.game == mi && otis.object == 418 && otis.cls == -6 && worldKeptClassValue(otis, true) == 0 && worldKeptClassValue(otis, false) == 1);
		assert(cake.game == mi && cake.object == 893 && cake.cls == -6 && worldKeptClassValue(cake, true) == 0 && worldKeptClassValue(cake, false) == 1);
		for (int k = 60; k < 62; ++k) assert(kWorldKeptClasses[k].game != mi && !worldKeptClass(mi, kWorldClassValue + k));
		assert(worldKeptValue(mi, mints) && worldKeptValueAs(mi, mints, 1) == 1 && !worldKeptStart(mi, mints));
		assert(worldKeptValue(mi, opened) && worldKeptValueAs(mi, opened, 1) == 1 && !worldKeptStart(mi, opened));
		assert(worldKeptValue(mi, 0x8000 + 420) && worldKeptValueAs(mi, 0x8000 + 420, 1) == 1);
		bool given = false;
		for (const WorldGivenAs &a : kWorldGivenAs) given = given || (a.game == mi && a.room == 31 && a.costume == 13 && a.object == 418);
		assert(given);
		int gives = 0, opens = 0;
		for (const WorldValueReader &v : kWorldValueReaders) {
			if (v.game != mi || (v.reads != mints && v.reads != opened)) continue;
			if (v.reads == mints) { assert(v.room == 31 && v.object == kWorldPersonThing + 13 && v.kind == kWorldVerbGive && (v.with == 409 || v.with == 889) && !v.need); ++gives; }
			else { assert(v.room == 31 && v.object == 893 && (v.kind == kWorldVerbOpen || v.kind == kWorldVerbUse) && v.need == kWorldCarriedNeed && !v.with); ++opens; }
		}
		assert(gives == 2 && opens == 2);
		const WorldMoney *money = worldMoney(mi);
		assert(money && money->var == 194 && money->room == 38 && money->object == 497 && money->names == 250);
		const WorldDuelPurse *purse = worldDuelPurse(mi);
		assert(purse && purse->purse == money->var && purse->aside == 0x8000 + 420 && purse->option == 6 && purse->below == 2 && purse->reply == 8 && !worldDuelPurse(1) && sizeof(kWorldDuelPurses) / sizeof(kWorldDuelPurses[0]) == 1);
		int talks = 0;
		for (const WorldTalk &t : kWorldTalks) {
			if (t.game != mi || (t.room != 30 && t.room != 31 && t.room != 53)) continue;
			if (t.room == 30 && t.object == 401) continue; // (from 0507 the shop's door's: see its own case)
			if (t.room == 30) { assert(t.object == 408 && t.kind == kWorldVerbTalk && t.costume == 28 && t.reads == 0x8000 + 420 && t.gives == 409); ++talks; }
			else if (t.room == 31) { assert(t.object == 418 && t.kind == kWorldVerbTalk && t.costume == 13 && t.reads == mints && t.also[0] == 0x8000 + 420); ++talks; }
			else if (t.object == 886) { assert(t.kind == kWorldVerbWalk && t.reads == opened && t.gives == 884 && t.also[0] == kWorldCarriedValue + 13); ++talks; }
			else if (t.object == 633) { assert(t.kind == kWorldVerbOpen && t.reads == kWorldCarriedValue + 12); ++talks; }
		}
		assert(talks == 4);
		const WorldCarriedValue &idol = kWorldCarriedValues[12], &file = kWorldCarriedValues[13];
		assert(idol.game == mi && idol.rooms[0] == 53 && idol.things[0] == 884 && file.game == mi && file.rooms[0] == 31 && file.things[0] == 893);
		assert(worldTapTalk(mi, 53, 633) == kWorldVerbOpen && worldTapTalk(mi, 53, 886) == kWorldVerbWalk && !worldTapTalk(mi, 53, 632) && !worldTapTalk(1, 53, 633) && worldLinkFrom(mi, 53, 633) && !worldLinkFrom(mi, 53, 886));
		assert(sizeof(kWorldTapTalks) / sizeof(kWorldTapTalks[0]) >= 2); // (from 0507 3: the shop's door)
		assert(worldGiveTalk(mi, 31, 13, 409) && !worldGiveTalk(mi, 31, 13, 889) && !worldGiveTalk(1, 31, 13, 409));
		bool door = false, hole = false;
		for (const WorldTalkElsewhere &e : kWorldTalksElsewhere) {
			if (e.game != mi || e.room != 53) continue;
			if (e.object == 633) { assert(e.kind == kWorldVerbOpen && e.least == 1); door = true; }
			if (e.object == 886) { assert(e.kind == kWorldVerbWalk && e.least == 1 && e.rooms[0] == 23); hole = true; }
		}
		assert(door && hole);
	}
	std::puts("PASS: from 0491 Monkey Island's thievery trial to its end (Otis's class 6 and his cake's kept at + 62 and + 63, the mints sold, Otis given them and the repellent, the hole and the sheriff's talks) in the catalog");
	// (From 0507) Monkey Island's shop's sale paid at its door and Captain
	// Smirk's fee: the sword and the shovel carried as kWorldCarriedValue +
	// 14 and + 15 (room 30, 402 and 410); bits 98, 99, 106 and 107 kept, 1
	// each; the storekeeper's talk by them too; the shop's door's (401:
	// Walk, a door of the map, a thing's own talk) by them and bit 420,
	// begun only with it shown open (kWorldTalkBegins on its picture,
	// kWorldPictureValues), its Walk a tap's (kWorldTapTalks); Smirk's (43,
	// 592: Open) by bit 106, begun only with 107 clear, room 76 a while
	// (kWorldTalksElsewhere), handed off at 107 (kWorldTalkHandOffs, his
	// one row); the money's bands (75, 76, 100, 101, 175 and 176 for both
	// of the shop's, six counts a row from 0507; 31 for Smirk's); the
	// version.
	{
		using namespace WorldCatalog;
		const int mi = 0;
		assert(sameId(kWorldGames[mi].gameid, "monkey") && worldExportVersion("monkey") >= 46); // (from 0508 47)
		const int carried = (int)(sizeof(kWorldCarriedValues) / sizeof(kWorldCarriedValues[0]));
		const WorldCarriedValue &sword = kWorldCarriedValues[14], &shovel = kWorldCarriedValues[15];
		assert(carried >= 16 && sword.game == mi && sword.rooms[0] == 30 && sword.things[0] == 402 && !sword.things[1] && shovel.game == mi && shovel.rooms[0] == 30 && shovel.things[0] == 410 && !shovel.things[1]);
		assert(worldCarriedValue(mi, kWorldCarriedValue + 14) == &sword && worldCarriedValue(mi, kWorldCarriedValue + 15) == &shovel && !worldCarriedValue(1, kWorldCarriedValue + 14));
		for (int bit : {98, 99, 106, 107}) assert(worldKeptValue(mi, 0x8000 + bit) && worldKeptValueAs(mi, 0x8000 + bit, 1) == 1 && worldKeptValueAs(mi, 0x8000 + bit, 2) == -1 && !worldKeptStart(mi, 0x8000 + bit));
		const WorldTalk *store = nullptr, *door = nullptr, *smirk = nullptr;
		for (const WorldTalk &t : kWorldTalks) {
			if (t.game != mi) continue;
			if (t.room == 30 && t.object == 408) store = &t;
			if (t.room == 30 && t.object == 401) { assert(!door); door = &t; }
			if (t.room == 43 && t.object == 592) { assert(!smirk); smirk = &t; }
		}
		assert(store && store->kind == kWorldVerbTalk && store->reads == 0x8000 + 420 && store->also[0] == kWorldCarriedValue + 14 && store->also[1] == kWorldCarriedValue + 15 && store->also[2] == 0x8000 + 98 && store->also[3] == 0x8000 + 99 && !store->also[4]);
		assert(door && door->kind == kWorldVerbWalk && !door->costume && !door->gives && door->reads == kWorldCarriedValue + 14 && door->also[0] == kWorldCarriedValue + 15 && door->also[1] == 0x8000 + 98 && door->also[2] == 0x8000 + 99 && door->also[3] == 0x8000 + 420 && !door->also[4]);
		assert(smirk && smirk->kind == kWorldVerbOpen && !smirk->costume && !smirk->gives && smirk->reads == 0x8000 + 106 && !smirk->also[0]);
		assert(worldTapTalk(mi, 30, 401) == kWorldVerbWalk && worldLinkFrom(mi, 30, 401) && !worldTapTalk(mi, 30, 408) && !worldTapTalk(mi, 43, 592) && sizeof(kWorldTapTalks) / sizeof(kWorldTapTalks[0]) >= 3); // (at least: later rows of other games' too)
		const WorldTalkBegin *open = worldTalkBegin(mi, 30, 401), *unpaid = worldTalkBegin(mi, 43, 592);
		assert(open && open->var == kWorldThingPicture + 401 && open->value == 1 && !open->x && !open->y);
		const WorldPictureValue *picture = worldPictureValue(mi, kWorldThingPicture + 401);
		assert(picture && picture->room == 30 && picture->object == 401 && !worldPictureValue(1, kWorldThingPicture + 401));
		assert(unpaid && unpaid->var == 0x8000 + 107 && unpaid->value == 0 && !unpaid->x && !unpaid->y);
		const WorldTalkElsewhere *away = worldTalkElsewhere(mi, 43, 592, kWorldVerbOpen);
		assert(away && !away->least && away->rooms[0] == 76 && !away->rooms[1] && !worldTalkElsewhere(mi, 30, 401, kWorldVerbWalk));
		const WorldTalkHandOff *fee = worldTalkHandOff(mi, 43, 592, kWorldVerbOpen);
		assert(fee && fee->var == 0x8000 + 107 && worldKeptValue(mi, fee->var) && !worldTalkHandOff(mi, 43, 592, kWorldVerbWalk) && !worldTalkHandOff(1, 43, 592, kWorldVerbOpen) && sizeof(kWorldTalkHandOffs) / sizeof(kWorldTalkHandOffs[0]) >= 1); // (at least)
		const WorldDuel *duel = worldDuel(mi);
		assert(duel && duel->trainRoom == fee->room && duel->trainObject == fee->object && duel->sword == 402 && duel->swordRoom == 30);
		const WorldTalkMoneyCount *sale = worldTalkMoneyCount(mi, 30, 408, kWorldVerbTalk), *atDoor = worldTalkMoneyCount(mi, 30, 401, kWorldVerbWalk), *asked = worldTalkMoneyCount(mi, 43, 592, kWorldVerbOpen);
		assert(kWorldTalkMoneyCuts >= 6 && sale && atDoor); // (at least: its first six counts checked)
		const int bought[] = {75, 76, 100, 101, 175, 176}; // (the shovel, the sword, both; each and one more, the mints for 1 bought first)
		for (int k = 0; k < 6; ++k) assert(sale->counts[k] == bought[k] && atDoor->counts[k] == bought[k]);
		assert(asked && asked->counts[0] == 31 && !asked->counts[1] && sizeof(kWorldTalkMoneyCounts) / sizeof(kWorldTalkMoneyCounts[0]) >= 4); // (at least)
	}
	std::puts("PASS: from 0507 Monkey Island's shop's sale paid at its door (the sword and the shovel carried, + 14 and + 15, bits 98 and 99, its door's talk begun open) and Captain Smirk's fee (bits 106 and 107, handed off to his training) in the catalog");
	// (From 0508) Monkey Island's circus: the pot (room 41, 333) carried as
	// kWorldCarriedValue + 16; bits 71, 72, 103 and 118 kept, 1 each; room
	// 51's arrival talk by bits 71 and 72 and the pot carried; its wait
	// (kWorldTalkWaits, its one row): Give in variable 107 (its game's verb
	// 3), the pot in 108, through verb script 200, on either brother
	// (costume 27), setting bit 103, the pot one its talk reads carried; the
	// tent's Walk (52, 621, a door of the map into 51) read by bit 103; the
	// version.
	{
		using namespace WorldCatalog;
		const int mi = 0;
		assert(sameId(kWorldGames[mi].gameid, "monkey") && worldExportVersion("monkey") >= 47); // (from 0509 48)
		const int carried = (int)(sizeof(kWorldCarriedValues) / sizeof(kWorldCarriedValues[0]));
		const WorldCarriedValue &pot = kWorldCarriedValues[16];
		assert(carried >= 17 && pot.game == mi && pot.rooms[0] == 41 && pot.things[0] == 333 && !pot.things[1] && worldCarriedValue(mi, kWorldCarriedValue + 16) == &pot);
		for (int bit : {71, 72, 103, 118}) assert(worldKeptValue(mi, 0x8000 + bit) && worldKeptValueAs(mi, 0x8000 + bit, 1) == 1 && worldKeptValueAs(mi, 0x8000 + bit, 2) == -1 && !worldKeptStart(mi, 0x8000 + bit));
		const WorldTalk *circus = worldArrivalTalkRow(mi, 51);
		assert(circus && circus->kind == kWorldVerbWalk && !circus->costume && !circus->gives && circus->reads == 0x8000 + 71 && circus->also[0] == 0x8000 + 72 && circus->also[1] == kWorldCarriedValue + 16 && !circus->also[2]);
		assert(!worldTalkElsewhere(mi, 51, kWorldArrivalAnswer, kWorldVerbWalk) && !worldTalkBegin(mi, 51, kWorldArrivalAnswer));
		const WorldTalkWait *w = worldTalkWait(mi, 51, kWorldArrivalAnswer, kWorldVerbWalk);
		assert(w && w->verbs == 200 && w->verbVar == 107 && w->objectVar == 108 && w->withVar == 110 && w->thing == pot.things[0] && w->costume == 27 && w->bit == 0x8000 + 103 && worldKeptValue(mi, w->bit));
		assert(!worldTalkWait(mi, 51, kWorldArrivalAnswer, kWorldVerbTalk) && !worldTalkWait(1, 51, kWorldArrivalAnswer, kWorldVerbWalk) && sizeof(kWorldTalkWaits) / sizeof(kWorldTalkWaits[0]) >= 1); // (at least)
		int give = 0;
		for (const WorldVerb &v : kWorldVerbs) give += v.game == mi && v.kind == kWorldVerbGive && v.verb == 3;
		assert(give == 1);
		const WorldLink *tent = worldLinkFrom(mi, 52, 621);
		assert(tent && tent->target == 51);
		int tents = 0;
		for (const WorldValueReader &v : kWorldValueReaders)
			if (v.game == mi && v.room == 52 && v.object == 621) { assert(v.kind == kWorldVerbWalk && !v.with && !v.need && v.reads == w->bit); ++tents; }
		assert(tents == 1);
		const WorldDoorLock *shut = worldDoorLock(mi, 52, 621);
		assert(shut && shut->var == w->bit && !shut->key && shut->locked == 1);
	}
	std::puts("PASS: from 0508 Monkey Island's circus (the pot carried, + 16, bits 71, 72, 103 and 118, its arrival's talk, its wait for the pot given to a brother, kWorldTalkWaits, the tent shut after) in the catalog");
	// (From 0509) Monkey Island's safe: the storekeeper (actor 11, room 30)
	// one of the cast away (kWorldCastAway + 11: no fight, his talk's 408, to
	// no room), back as the shop is left (kWorldCastBacks: costume 28, 412
	// and 932 shown, 408 untouchable while away); the safe's handle (404 to
	// 407) a turn lock (kWorldTurnLocks, its one row: Pull and Push, its code
	// 3, 1, 4, 2 as drawn 1 to 4 by local script 205, vars 220 to 227, bit
	// 73, 203 its reset, 202 its step, the note of credit 411 once, bit
	// 320); its value kWorldTurnLockValue (0x7DC0) read by 404's Pull and
	// Push, kept as 1, 2 and 3; its rules (worldTurnStep): the code opens it
	// on its last push, a count wrong or more than four one way never; the
	// version.
	{
		using namespace WorldCatalog;
		const int mi = 0;
		assert(sameId(kWorldGames[mi].gameid, "monkey") && worldExportVersion("monkey") >= 48); // (from 0660 49)
		const int away = kWorldCastAway + 11;
		const WorldCastAway *a = worldCastAway(mi, away);
		assert(a && a->actor == 11 && a->room == 30 && !a->away && a->talk == 408 && !a->unless && !a->door && !a->after && !a->raises && !a->to && worldCastAwayIn(mi, 30) == a);
		assert(worldKeptValue(mi, away) && worldKeptValueAs(mi, away, 1) == 1 && worldKeptValueAs(mi, away, 2) == -1 && !worldKeptStart(mi, away));
		const WorldCastBack *b = worldCastBack(mi, 11);
		assert(b && b->costume == 28 && b->shown[0] == 412 && b->shown[1] == 932 && b->untouched == 408 && !worldCastBack(mi, 7) && !worldCastBack(1, 11) && sizeof(kWorldCastBacks) / sizeof(kWorldCastBacks[0]) >= 1); // (at least)
		const WorldTurnLock *l = worldTurnLock(mi, 30, 404);
		assert(l && worldTurnLockOf(mi, kWorldTurnLockValue + (int)(l - kWorldTurnLocks)) == l && sizeof(kWorldTurnLocks) / sizeof(kWorldTurnLocks[0]) >= 1 && worldTurnLock(mi, 30, 407) == l && !worldTurnLock(mi, 30, 408) && !worldTurnLock(mi, 30, 403) && !worldTurnLock(mi, 31, 404) && !worldTurnLock(1, 30, 404));
		assert(l->pull == kWorldVerbPull && l->push == kWorldVerbPush && l->code[0] == 3 && l->code[1] == 1 && l->code[2] == 4 && l->code[3] == 2 && l->draws == 4);
		assert(l->codeVar == 220 && l->turnVar == 225 && l->countVar == 226 && l->lastVar == 227 && l->right == 0x8000 + 73 && l->shownVar == 224 && l->reset == 203 && l->draw == 205 && l->step == 202);
		assert(l->away == away && l->thing == 411 && l->once == 0x8000 + 320 && worldKeptValue(mi, l->once) && worldKeptValueAs(mi, l->once, 1) == 1);
		const int tl = kWorldTurnLockValue + 0;
		assert(tl == 0x7DC0 && tl > kWorldTrialWord && tl < kWorldRoadMet && worldTurnLockOf(mi, tl) == l && !worldTurnLockOf(mi, tl + 1) && !worldTurnLockOf(1, tl) && !worldTurnLockOf(mi, away));
		assert(worldKeptValue(mi, tl) && worldKeptValueAs(mi, tl, 1) == 1 && worldKeptValueAs(mi, tl, 2) == 2 && worldKeptValueAs(mi, tl, 3) == 3 && worldKeptValueAs(mi, tl, 4) == -1 && !worldKeptStart(mi, tl));
		int reads = 0;
		for (const WorldValueReader &v : kWorldValueReaders)
			if (v.game == mi && v.room == 30 && v.object >= 404 && v.object <= 408) { assert(v.object == 404 && (v.kind == kWorldVerbPull || v.kind == kWorldVerbPush) && !v.with && !v.need && v.reads == tl); ++reads; }
		assert(reads == 2);
		// (Its rules: the code, step by step; its last push opens it.)
		WorldTurnState s;
		int opened = 0, resets = 0;
		for (int t = 0; t < 4; ++t) for (int n = 0; n < l->code[t]; ++n) {
			const bool last = t == 3 && n == l->code[3] - 1;
			assert(worldTurnOpensNext(*l, s) == last);
			const int r = worldTurnStep(*l, s, t & 1);
			opened += r == 2; resets += r == 1;
		}
		assert(opened == 1 && !resets && !s.turn && !s.count && !s.last && !s.shown && s.right);
		const WorldTurnState before = worldTurnBeforeLast(*l);
		assert(before.turn == 3 && before.count == 1 && before.last == 1 && before.right && before.shown == (3 * 3 + 1 + 3 * 4 + 1) % 4 && worldTurnOpensNext(*l, before));
		// (A wrong count: never opened; five one way: reset.)
		s = WorldTurnState();
		const short wrong[4] = {2, 1, 4, 2};
		opened = 0;
		for (int t = 0; t < 4; ++t) for (int n = 0; n < wrong[t]; ++n) opened += worldTurnStep(*l, s, t & 1) == 2;
		assert(!opened && !s.right && s.turn == 3);
		s = WorldTurnState();
		for (int n = 0; n < 4; ++n) assert(worldTurnStep(*l, s, 0) == 0);
		assert(s.count == 4 && s.turn == 0 && worldTurnStep(*l, s, 0) == 1 && !s.count && !s.turn && !s.shown);
		s = WorldTurnState();
		assert(worldTurnStep(*l, s, 1) == 0 && s.turn == 1 && s.count == 1 && !s.right && s.shown == 1);
	}
	std::puts("PASS: from 0509 Monkey Island's safe (the storekeeper away, kWorldCastAways, back once the shop is left, kWorldCastBacks; its handle a turn lock, kWorldTurnLocks, read by its value; the note of credit once, bit 320) in the catalog");
	// (From 0660) Monkey Island's Stan's tour (room 59's arrival, Walk; global
	// script 56, read with descumm, nothing copied): read by bit 17 (met),
	// giving the compass (800); begun with the three trials done (195 at 3)
	// and his ship not sold (bit 51 clear); bits 17, 22 to 28, 31, 32, 35 and
	// 36 kept, 1 each; his two questions (27, 28) shown once; 244 counted to
	// 4; his price question's money by none or any (1); the lot's lights (693
	// to 710) drawn by its entry, not what tells menus apart; his draws seeded
	// anew at each choice; its menus explored 4 times kMostRuns
	// (kWorldTalkRuns); his leave to the map (room 85, by 870's way in to
	// 59); the version.
	{
		using namespace WorldCatalog;
		const int mi = 0;
		assert(sameId(kWorldGames[mi].gameid, "monkey") && worldExportVersion("monkey") == 49); // (provisional: the stacker's)
		const WorldTalk *tour = worldArrivalTalkRow(mi, 59);
		assert(tour && tour->kind == kWorldVerbWalk && !tour->costume && tour->reads == 0x8000 + 17 && tour->gives == 800 && !tour->also[0]);
		for (int bit : {17, 22, 23, 24, 25, 26, 27, 28, 31, 32, 35, 36}) assert(worldKeptValue(mi, 0x8000 + bit) && worldKeptValueAs(mi, 0x8000 + bit, 1) == 1 && worldKeptValueAs(mi, 0x8000 + bit, 2) == -1 && !worldKeptStart(mi, 0x8000 + bit));
		for (int bit : {27, 28}) assert(worldTalkOnce(mi, 0x8000 + bit) && !worldTalkOnce(1, 0x8000 + bit));
		for (int bit : {17, 22, 23, 24, 25, 26, 31, 32, 35, 36}) assert(!worldTalkOnce(mi, 0x8000 + bit));
		assert(worldTalkCounted(mi, 244, 9) == 4 && worldTalkCounted(mi, 244, 4) == 4 && worldTalkCounted(mi, 244, 3) == 3 && worldTalkCounted(1, 244, 9) == 9);
		const WorldTalkMoneyCount *price = worldTalkMoneyCount(mi, 59, kWorldArrivalAnswer, kWorldVerbWalk);
		assert(price && price->counts[0] == 1 && !price->counts[1]);
		int begins = 0;
		for (const WorldTalkBegin &b : kWorldTalkBegins)
			if (b.game == mi && b.room == 59) {
				assert(b.object == kWorldArrivalAnswer && !b.x && !b.y && worldKeptValue(mi, b.var) && ((b.var == 195 && b.value == 3) || (b.var == 0x8000 + 51 && b.value == 0)));
				++begins;
			}
		assert(begins == 2 && !worldTalkElsewhere(mi, 59, kWorldArrivalAnswer, kWorldVerbWalk));
		assert(worldTalkAnimated(mi, 59, 693) && worldTalkAnimated(mi, 59, 710) && !worldTalkAnimated(mi, 59, 692) && !worldTalkAnimated(mi, 59, 711) && !worldTalkAnimated(1, 59, 700));
		assert(worldTalkReseeds(mi, 59, kWorldArrivalAnswer) && !worldTalkReseeds(mi, 51, kWorldArrivalAnswer) && !worldTalkReseeds(1, 59, kWorldArrivalAnswer));
		assert(worldTalkMapEnd(mi, 59, kWorldArrivalAnswer, 85) && !worldTalkMapEnd(mi, 59, kWorldArrivalAnswer, 59) && !worldTalkMapEnd(1, 59, kWorldArrivalAnswer, 85) && worldRoomKind(mi, 85) == kWorldMapRoom);
		const WorldLink *lot = worldLinkFrom(mi, 85, 870);
		assert(lot && lot->target == 59);
		assert(!worldTalkVoyage(mi, 59, kWorldArrivalAnswer, 85));
		assert(worldTalkRunTimes(mi, 59, kWorldArrivalAnswer) == 4 && worldTalkRunTimes(mi, 51, kWorldArrivalAnswer) == 1 && worldTalkRunTimes(1, 59, kWorldArrivalAnswer) == 1);
	}
	std::puts("PASS: from 0660 Monkey Island's Stan's tour (room 59's arrival by bit 17, begun with the trials done and his ship not sold; his bits kept, his two questions once, 244 counted, his price by any money; the lot's lights, his draws seeded anew, his menus explored 4 times as far, his leave to the map with the compass) in the catalog");
	{
		using namespace Scummverse::WorldCatalog;
		// From 0680 every door's tap index (the sandbox's _door: a door's index
		// in its map's links, by worldLinkIndex, never by address) in range,
		// the door it names the one tapped; none for a door no map has.
		int doors = 0;
		for (int game = 0; game < worldGameCount(); ++game) {
			const WorldMap *map = worldMap(game);
			if (!map) continue;
			for (int i = 0; i < map->linkCount; ++i) {
				const WorldLink &l = map->links[i];
				const WorldLink *link = worldLinkFrom(game, l.room, l.object);
				const int door = worldLinkIndex(map, link);
				assert(door >= 0 && door < map->linkCount && door <= i && map->links[door].room == l.room && map->links[door].object == l.object);
				++doors;
			}
			const WorldLink none = {-1, -1, -1, -1, 0};
			assert(worldLinkIndex(map, &none) == -1 && worldLinkIndex(map, nullptr) == -1);
		}
		assert(doors > 0 && worldGameIndex(worldGame("maniac")) >= 0 && sameId(kWorldGames[worldGameIndex(worldGame("maniac"))].gameid, "maniac") && worldGameIndex(nullptr) == -1);
		std::printf("PASS: from 0680 every door's tap index in range (%d doors), by index not address\n", doors);
	}
	return 0;
}
