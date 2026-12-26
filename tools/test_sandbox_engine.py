#!/usr/bin/env python3
"""The sandbox engine (engines/scummverse) through the real executable.

Needs an export cache (build/worlds, see tools/export_worlds.py) and, for the
switch, privately supplied Maniac Mansion data. The first place is shown at
1280x720 in true colour and its lead walks across by taps; every place
installed is shown with its people, each lead walking as far as the walk
boxes go; every door of every place is tapped, walked to and gone through
(at least 95 in 100 reach their place: the rest need the games' own box
connections, not exported yet); everyone is out for half an hour, those
coming in are shown, and where everyone is is kept; each game's own verb
panel (Monkey Island 1 and 2, Indiana Jones 3 and 4, Day of the Tentacle,
the mansion, Zak McKracken; Sam & Max's box over the scene, opened from its
button, its pointer brought round by right clicks; The Dig's grid from its
button, its one tap doing what fits; Full Throttle's coin, held over a thing
and let go on a part, and its skull of things from a right click; Loom's
distaff, its notes lit, its Opening draft spun forwards and backwards, or,
with its things file's own answers, every record played through it: a tap
on a thing, a second, each draft spun on it both ways)
is shown under its first place, every verb chosen and used on the things
there (and on their other places' for pushing and picking up, by what each
thing's own script answers), what was taken kept; the things are where
their games put them; the mansion's and Zak's people are in their colours;
the iPhone's chat (a stand-in for it) is told who is there, those in a
conversation stand facing the one played, each line is said over its
speaker's head, and a tap picks someone when the chat asks whom; someone
asked along by it follows the one played, through doors too, until asked
to stay or someone else is played (the same person of another game where
they arrive steps aside); its character screen (a stand-in) gets a box per game with its lead's face and
people, and each game's lead and another are played where they live (the
same person as the one played chosen there: the one before goes home), and a
last box of custom characters (Crispy first, played where the player is); its
camera takes a photo of the scene and of the screen and a selfie of three
(everyone posed, nobody moving), and holds still while asked; its tour
visits every place installed, most on foot through doors, its controls
working, and ends back where it began; The Dig's tram is called from
each ledge, comes, and is ridden to the other end, where it waits; Zak's
bus and Mars tram are boarded and ridden both ways, a plane flies to every
airport chosen from the list it asks with, and a ride walked off is missed;
launched as the phone launches it (its own target, its settings on disk),
left past a door with no way back, someone asked along, the tour paused,
put away and stopped as iOS stops the app, it starts again there with all
of it; with the one played's file damaged, there as someone else; with that
place gone from the cache, or it and the one played damaged, elsewhere (no
way back from there); then from Maniac the
Worlds menu's New engine (preview) opens the sandbox and its Back to Maniac
Mansion returns to the same room, from the saved game (and with the app
stopped in the sandbox instead, the next start finds Maniac there); put
away as the phone puts it away and stopped, Maniac starts again from the
phone's restore point, where it was (one naming a story's target, or older
than the save for the sandbox, not taken; stopped again during its own
export at the next start, the point taken: from it all the same at the
start after); put away and stopped in a story it opened, Maniac starts
again where it was when it opened it. In every check each frame drawn in
parts (only where it changed) is the frame drawn whole, and the screen as
sent the frame converted whole.
Pictures go to build/sandbox-shots. Not an iPhone test.
"""
import argparse
import gzip
from pathlib import Path
import re
import resource
import shutil
import struct
import subprocess
import sys
import tempfile
from test_exploration import ROOT, command_for

# Test-only: at the top of Maniac's main loop. Once the game has run a while,
# the menu's New engine (preview), or with scummverse_switch_probe_story its
# story (Maniac Mansion's own, as the Worlds menu opens one); back from the
# sandbox (loaded from the temporary save), where Maniac is, then stop.
SWITCH = r'''
		if (ConfMan.hasKey("scummverse_switch_probe")) {
			static int scummverseSwitchFrames = 0, scummverseStoryFrames = 0;
			if (_scummverseStory) {
				// (Maniac's own story, opened from the sandbox: a while, then
				// ScummVM's menu's way out, home to the mansion. Opened from
				// the mansion: left to the restore probe, which stops the app.)
				if (!ConfMan.hasKey("scummverse_switch_probe_story") && ++scummverseStoryFrames == 120) {
					warning("SCUMMVERSE_SWITCH_STORY %s additions=%d room=%d", _targetName.c_str(),
						_scummverseRoaming + _scummverseExplorationDoors + _scummverseExplorationSafety + _scummverseAuditedManiac, _currentRoom);
					Common::Event event;
					event.type = Common::EVENT_RETURN_TO_LAUNCHER;
					_system->getEventManager()->pushEvent(event);
				}
			} else if (ConfMan.hasKey("save_slot") && ConfMan.getInt("save_slot") == 100) {
				warning("SCUMMVERSE_SWITCH_BACK room=%d ego=%d", _currentRoom, VAR(VAR_EGO));
				quitGame();
			} else if (++scummverseSwitchFrames == ConfMan.getInt("scummverse_switch_probe")) {
				warning("SCUMMVERSE_SWITCH_OPEN room=%d ego=%d", _currentRoom, VAR(VAR_EGO));
				if (!ConfMan.hasKey("scummverse_switch_probe_story")) scummverseOpenSandbox();
				else for (int g = 0; g < ::Scummverse::WorldCatalog::worldGameCount(); ++g)
					if (::Scummverse::WorldCatalog::sameId(::Scummverse::WorldCatalog::kWorldGames[g].gameid, "maniac")) scummverseOpenStory(g);
			}
		}
'''
# Test-only, beside it: the phone's restore point (common/scummverse_restore.h).
# Once the mansion has run a while, put away as the iPhone's backend puts the
# app away (ios7_osys_main.cpp, saveState: the game held still, its autosave
# unless a player's save is in that slot, then the restore point naming the
# target and slot, written to scummverse_restore_point; the target named may
# be set instead, a story's), then stopped (or played on); with
# scummverse_restore_probe_story, the story playing put away instead (the
# mansion's own frames not counted) and the app stopped at once, as iOS
# stops it (a story's own quitting goes home to the mansion); started with
# 0, where it is at its first frame (the time played: a save's own once
# loaded, about none afresh), then stop.
RESTORE = r'''
		if (ConfMan.hasKey("scummverse_restore_probe") && _scummverseStory == ConfMan.hasKey("scummverse_restore_probe_story")) {
			static int scummverseRestoreFrames = 0;
			const int at = ConfMan.getInt("scummverse_restore_probe");
			if (at == 0 && scummverseRestoreFrames++ == 0) {
				warning("SCUMMVERSE_RESTORE_START slot=%d room=%d ego=%d played=%u", ConfMan.hasKey("save_slot") ? ConfMan.getInt("save_slot") : -1,
					_currentRoom, VAR(VAR_EGO), getTotalPlayTime() / 1000);
				quitGame();
			} else if (at > 0 && ++scummverseRestoreFrames == at) {
				PauseToken held = pauseEngine();
				const Common::String target = ConfMan.getActiveDomainName();
				const int slot = getAutosaveSlot();
				bool written = false;
				if (hasFeature(kSupportsSavingDuringRuntime) && canSaveAutosaveCurrently() &&
						getMetaEngine()->hasFeature(MetaEngine::kSupportsLoadingDuringStartup) && slot != -1) {
					const SaveStateDescriptor desc = getMetaEngine()->querySaveMetaInfos(target.c_str(), slot);
					if ((desc.getSaveSlot() == -1 || desc.isAutosave()) && saveGameState(slot, "Autosave", true).getCode() == Common::kNoError) {
						Common::DumpFile point;
						if (point.open(ConfMan.getPath("scummverse_restore_point"))) {
							point.writeString("[state]\nrestore_target=" + (ConfMan.hasKey("scummverse_restore_probe_names") ? ConfMan.get("scummverse_restore_probe_names") : target) +
								Common::String::format("\nrestore_slot=%d\n", slot));
							written = point.flush() && !point.err();
							point.close();
						}
					}
				}
				held.clear();
				warning("SCUMMVERSE_RESTORE_AWAY room=%d ego=%d played=%u written=%d", _currentRoom, VAR(VAR_EGO), getTotalPlayTime() / 1000, written);
				if (ConfMan.getBool("scummverse_restore_probe_stop")) {
					if (_scummverseStory) _system->quit(); // (the null backend's: the process ends here)
					quitGame();
				}
			}
		}
'''
LOOP = '\twhile (!shouldQuit()) {\n\t\t// Determine how long to wait before the next loop iteration should start\n'


def frames_drawn_whole(output, what):
    # (From 0243 the screen is drawn in parts; scummverse_check_frames draws
    # each frame whole too: every one the same, and the screen as sent.)
    m = re.search(r'sandbox frames: (\d+) checked, (\d+) drawn in parts not as drawn whole', output)
    if not m or int(m.group(2)):
        raise SystemExit(f'FAIL: sandbox {what}: frames drawn in parts not as drawn whole\n' + output[-4000:])
    return int(m.group(1))


def sandbox(exe, worlds, mode, shots, cwd, timeout=900, wanderers=False, extra='', seed=4242):
    # (Wanderers off: each place's own people, the same every run. From 0267
    # a fixed random_seed: where they stroll the same every run too.)
    config = Path(cwd)/f'sandbox-{mode}.ini'
    config.write_text(f'[scummvm]\nscummverse_selftest={mode}\nscummverse_shots={shots}\nscummverse_screen=1280x720\n'
                      f'scummverse_wanderers={str(wanderers).lower()}\nscummverse_check_frames=true\nrandom_seed={seed}\n{extra}')
    result = subprocess.run([str(exe), f'--config={config}', f'--path={worlds}', f'--savepath={cwd}', 'scummverse:sandbox'], cwd=cwd,
                            stdin=subprocess.DEVNULL, capture_output=True, text=True, timeout=timeout)
    output = result.stdout + result.stderr
    (ROOT/f'build/sandbox-{mode}.log').write_text(output)
    summary = [line for line in output.splitlines() if 'sandbox selftest' in line or 'sandbox walk' in line or 'sandbox verbs' in line or 'sandbox frames' in line]
    if result.returncode or 'SCUMMVERSE sandbox selftest PASS' not in output:
        raise SystemExit(f'FAIL: sandbox {mode}\n' + output[-4000:])
    frames_drawn_whole(output, mode)
    for line in summary:
        print('  ' + line.replace('WARNING: ', '').rstrip('!'))
    return output


def relaunch(exe, worlds, tmp):
    """The app stopped and started again: the sandbox's own target as Maniac
    makes it (scummverse-sandbox, its settings written to disk as on the
    phone). "keep" leaves it as in play, then put away as iOS puts the app
    away and gone without the run's own save at its end, as iOS stops it;
    "resume" starts as a launch starts and finds it all so. Then again with
    that place gone from the cache, with the one played's file damaged (as
    an export stopped partway leaves one): there as someone else, and with
    both damaged: started elsewhere."""
    work = Path(tmp)/'relaunch'
    work.mkdir()
    config, state = work/'sandbox.ini', work/'scummverse-sandbox.state'
    config.write_text('[scummvm]\nscummverse_selftest=keep\nscummverse_screen=1280x720\nscummverse_wanderers=false\n'
                      f'[scummverse-sandbox]\nengineid=scummverse\ngameid=sandbox\ndescription=Scummverse sandbox\npath={worlds}\n')

    def launch(mode, path, cache=''):
        # (The settings as the run before left them, the check and the cache changed.)
        text = re.sub(r'(?m)^scummverse_selftest=.*$', f'scummverse_selftest={mode}', config.read_text())
        text = re.sub(r'(?m)^scummverse_selftest_cache=.*\n', '', re.sub(r'(?m)^path=.*$', f'path={path}', text))
        config.write_text(text.replace('[scummvm]\n', f'[scummvm]\nscummverse_selftest_cache={cache}\n' if cache else '[scummvm]\n', 1))
        result = subprocess.run([str(exe), f'--config={config}', f'--savepath={work}', 'scummverse-sandbox'], cwd=work,
                                stdin=subprocess.DEVNULL, capture_output=True, text=True, timeout=900)
        output = result.stdout + result.stderr
        (ROOT/f'build/sandbox-{mode}{"-" + cache if cache else ""}.log').write_text(output)
        if result.returncode or 'SCUMMVERSE sandbox selftest PASS' not in output:
            raise SystemExit(f'FAIL: sandbox {mode} {cache}\n' + output[-4000:])
        for line in output.splitlines():
            if 'sandbox selftest' in line and 'PASS' not in line:
                print('  ' + line.replace('WARNING: ', '').rstrip('!'))

    def cache(name, damage):
        folder = work/name
        folder.mkdir()
        for f in worlds.iterdir():
            (folder/f.name).symlink_to(f)
        for f, size in damage:
            (folder/f).unlink()
            if size:
                # (A compressed one cut where its last four bytes, the size
                # it is read at, say gigabytes, as one cut short may say.)
                data = (worlds/f).read_bytes()
                while data[:2] == b'\x1f\x8b' and size < len(data) - 4 and struct.unpack('<I', data[size - 4:size])[0] < 7 << 29:
                    size += 1
                (folder/f).write_bytes(data[:size])
        return folder

    launch('keep', worlds)
    launch('resume', worlds)
    print('PASS: stopped as iOS stops the app and started again: where it was left, the one played, those asked along, the way back, the tour\'s stop')
    kept = config.read_text(), state.read_bytes()
    scene, look = (work/'scummverse-selftest.expect').read_text().splitlines()[1].split()
    for name, damage in (('gone', [(scene, 0)]), ('look', [(look, 40)]), ('damaged', [(scene, 3000), (look, 40)])):
        config.write_text(kept[0])
        state.write_bytes(kept[1])
        launch('resume', cache(name, damage), name)
    # (Never read at the size a damaged one says: on the phone, the app gone.
    # ru_maxrss is in kilobytes on Linux, bytes on macOS.)
    if resource.getrusage(resource.RUSAGE_CHILDREN).ru_maxrss > (3 << 30 if sys.platform == 'darwin' else 3 << 20):
        raise SystemExit('FAIL: a damaged scene file read at the size it says (gigabytes)')
    print('PASS: started again with that place gone, or it and the one played damaged: elsewhere (no way back from there); the one played damaged: '
          'there as someone else; what was changed kept')


def cycles_of(path):
    """A scene file's colour cycles (delay, first, last, mode); None before SVW5."""
    data = path.read_bytes()
    if data[:2] == b'\x1f\x8b':  # (the cache keeps them compressed)
        data = gzip.decompress(data)
    if data[:4] != b'SVW5':
        return None
    width, height, boxes = struct.unpack_from('<HH', data, 6) + (data[10],)
    p = 12 + 768 + width * height + boxes * 18
    objects = struct.unpack_from('<H', data, p)[0]
    p += 2 + objects * 16 + boxes * 2 + boxes * boxes
    return [struct.unpack_from('<HBBB', data, p + 1 + i * 5) for i in range(data[p])]


def object_pictures(path):
    """(From 0308) A scene file's objects' pictures: {id: (x, y,
    width, height, shown, [pictures])}, each picture its rectangle's palette
    indices (picture 0 the place without it); {} before SVW5."""
    data = path.read_bytes()
    if data[:2] == b'\x1f\x8b':
        data = gzip.decompress(data)
    if data[:4] != b'SVW5':
        return {}
    width, height, boxes = struct.unpack_from('<HH', data, 6) + (data[10],)
    p = 12 + 768 + width * height + boxes * 18
    objects = struct.unpack_from('<H', data, p)[0]
    ids = [struct.unpack_from('<H', data, p + 2 + i * 16)[0] for i in range(objects)]
    p += 2 + objects * 16 + boxes * 2 + boxes * boxes
    p += 1 + data[p] * 5
    found = {}
    for obj in ids:
        p += 1 + data[p]
        pictures = data[p]
        p += 1
        if not pictures:
            continue
        shown, x, y, w, h = struct.unpack_from('<BhhHH', data, p)
        p += 9
        found[obj] = (x, y, w, h, shown, [data[p + k * w * h:p + (k + 1) * w * h] for k in range(pictures)])
        p += pictures * w * h
    return found


def things_of(path):
    """A things file: {room: {object: (picture, answers)}} ("SVO1"; from
    export version 23 "SVO3" with no effects, then what each is inside;
    from 0254 a game's own answers after the same table, "SVO7" and on,
    read by test_panel: only the table here; from 0267 "SVOA" too; from
    0296 "SVOB" and "SVOC", whose kept values follow the same table; from
    0502 "SVOD", SVOC wide)."""
    data = path.read_bytes()
    if data[:2] == b'\x1f\x8b':
        data = gzip.decompress(data)
    if data[:3] != b'SVO' or data[3:4] not in b'13456789ABCD':
        raise SystemExit(f'FAIL: {path.name}: not a things file')
    rooms, p, found = struct.unpack_from('<H', data, 4)[0], 6, {}
    for _ in range(rooms):
        room, count = struct.unpack_from('<HH', data, p)
        p += 4
        found[room] = {}
        for _ in range(count):
            obj, picture, answers = struct.unpack_from('<HBH', data, p)
            found[room][obj] = (picture, answers)
            p += 5
    if data[:4] not in (b'SVO1', b'SVO3'):
        return found
    if data[:4] == b'SVO3':
        effects, parents = struct.unpack_from('<HH', data, p)
        if effects:
            raise SystemExit(f'FAIL: {path.name}: what its things do, outside the mansion')
        p += 4 + parents * 7
    if p != len(data):
        raise SystemExit(f'FAIL: {path.name}: {len(data) - p} bytes left over')
    return found


# What a verb is in a things file's answers (WorldVerbKind), and its two
# other bits: a catch-all entry, untouchable or carried there.
LOOK, PICK_UP, OPEN, CLOSE, TALK = 2, 3, 4, 5, 10
ANY, AWAY = 1 << 14, 1 << 15


def check_things(worlds):
    # As the SCUMM Bar's own scripts answer (Monkey Island, room 28): a
    # pirate is talked to, not taken; the kitchen door opens; a mug is taken
    # once its game puts one out (at its start none is: untouchable, unseen).
    path = worlds/'monkey-things.svo'
    if not path.exists():
        return None
    bar = things_of(path).get(28, {})
    expect = {341: ([LOOK, TALK], [PICK_UP], False), 322: ([OPEN, CLOSE], [PICK_UP], False), 373: ([PICK_UP], [], True)}
    for obj, (has, lacks, away) in expect.items():
        if obj not in bar:
            raise SystemExit(f'FAIL: monkey room 28: object {obj} not listed')
        answers = bar[obj][1]
        if any(not answers & 1 << k for k in has) or any(answers & 1 << k for k in lacks) or bool(answers & AWAY) != away:
            raise SystemExit(f'FAIL: monkey room 28: object {obj} answers {answers:#06x}')
    return len(bar)


def answer_keys(path):
    """From 0285, a things file's answers ("SVO9" and on, see
    common/scummverse_panel.h) as a set of (room, object, verb kind, the
    picture played from, the thing with it), read as
    tools/test_world_setup.py reads them; none from an older file."""
    data = path.read_bytes() if path.exists() else b''
    if data[:2] == b'\x1f\x8b':
        data = gzip.decompress(data)
    # (From 0286 "SVOC" too: its answers as SVOB's, its later steps lines
    # too, after them; from 0502 "SVOD", the same answers.)
    if data[:4] not in (b'SVO9', b'SVOA', b'SVOB', b'SVOC', b'SVOD'):
        return set()
    p = 6
    for _ in range(struct.unpack_from('<H', data, 4)[0]):
        p += 4 + 5 * struct.unpack_from('<H', data, p + 2)[0]
    count, p, keys = struct.unpack_from('<H', data, p)[0], p + 2, set()
    for _ in range(count):
        keys.add(struct.unpack_from('<HHBBH', data, p))
        p += 10  # (room, object, kind, from, with, its picture after, flags)
        p += 1 + 6 * data[p]  # (its others)
        lines, p = data[p], p + 1
        for _ in range(lines):
            speaker, p = data[p], p + 1
            p += (2 if speaker not in (0, 255) else 0) + (1 if speaker else 0)
            p += 1 + data[p]
    return keys


PUSH = 6
WALK, USE = 1, 8  # (from 0531)


def check_dig_revival(output):
    """(From 0498) The Dig's Maggie dead and revived as its scripts play it, by the verbs self-test's summary."""
    found = re.search(r"selftest The Dig's things: .*?(\d+) of them on to the lab's machine set from its panel's close-up and started by Maggie, (\d+) of them on to her death and her revival", output)
    if not found or found.group(1) != '1' or found.group(2) != '1':
        raise SystemExit('FAIL: The Dig\'s Maggie dead (kWorldCastGones) or her revival with the life crystals (501, global script 229) not as its scripts play them\n' + output[-2000:])
    return int(found.group(2))


def check_dig_guardian(output):
    """(From 0513) The Dig's Eye's guardian sent away inside his while and its door gone through, as its scripts play them, by the verbs self-test's summary."""
    found = re.search(r"selftest The Dig's things: .*?(\d+) of them on to her death and her revival with the life crystals, (\d+) of them on to the Eye's guardian sent away inside his while and its door gone through", output)
    if not found or found.group(1) != '1' or found.group(2) != '1':
        raise SystemExit('FAIL: The Dig\'s Eye\'s guardian (room 91, bit 121, global scripts 233 and 235) or its door (611) not as its scripts play them (kWorldGuardians, kWorldDoorLocks)\n' + output[-2000:])
    return int(found.group(2))


def check_dig_ending(output):
    """(From 0514) The Dig's ending, room 78's 535 tapped, its end by the body's picture, Brink and Maggie there by it, by the verbs self-test's summary."""
    found = re.search(r"selftest The Dig's things: .*?(\d+) of them on to the Eye's guardian sent away inside his while and its door gone through, (\d+) of them on to the ending by the body's picture", output)
    if not found or found.group(1) != '1' or found.group(2) != '1':
        raise SystemExit('FAIL: The Dig\'s ending (room 78\'s 535, global script 237) not as its scripts play it (kWorldEndTaps, kWorldCastWhiles)\n' + output[-2000:])
    return int(found.group(2))


def check_dig_brink(output):
    """(From 0515) The Dig's Brink sent to the crystal cave by the pool creature's revival with bit 170 (the lockup's first entry), by the verbs self-test's summary."""
    found = re.search(r"selftest The Dig's things: .*?(\d+) of them on to the ending by the body's picture, (\d+) of them with Brink sent to the crystal cave by the pool creature's revival", output)
    if not found or found.group(2) != '1':
        raise SystemExit('FAIL: The Dig\'s Brink not placed as its scripts place him (bits 57, 170, 131, 163; global scripts 181 and 256: kWorldEntryValues, kWorldValueAlsos, kWorldCastWhiles)\n' + output[-2000:])
    return int(found.group(2))


def check_dig_crystals(output):
    """(From 0590) The Dig's life crystals counted (var 280): set at the museum, added at the lockup, taken at the lab by global script 232, used up by the machine and the revival, by the verbs self-test's summary."""
    found = re.search(r"selftest The Dig's things: .*?(\d+) of them with Brink sent to the crystal cave by the pool creature's revival, (\d+) of them with the life crystals counted", output)
    if not found or found.group(2) != '1':
        raise SystemExit('FAIL: The Dig\'s life crystals not counted as its scripts count them (var 280, global scripts 18, 19, 20 and 232: kWorldMoneys, kWorldEntryCarrieds)\n' + output[-2000:])
    return int(found.group(2))


def check_dig_spire(output):
    """(From 0591) The Dig's map spire's control (room 48's 364, its dials' screen, room 40): 360's code dialled from rod 264's engravings (bits 78 and 80, topic 365 offered), 344's while (bit 55), the dials kept, by the verbs self-test's summary."""
    found = re.search(r"selftest The Dig's things: .*?, spire codes (\d+)", output)
    if not found or found.group(1) != '5':
        raise SystemExit('FAIL: The Dig\'s map spire\'s control not as its scripts play it (room 40\'s dials, global script 277\'s five codes: bits 55, 78 and 80, topic 365; kWorldDialScreens, kWorldDialCodes, kWorldTopics)\n' + output[-2000:])
    return int(found.group(1))


def check_dig_nexus(output):
    """(From 0593) The Dig's nexus screens 98 and 99 (room 23's 184 and 181): each code dialled from its rod's engravings opening its door (183, 177; locked till then, kWorldDoorLocks) and the door gone through, by the verbs self-test's summary."""
    found = re.search(r"selftest The Dig's things: .*?, nexus screens (\d+)", output)
    if not found or found.group(1) != '2':
        raise SystemExit('FAIL: The Dig\'s nexus screens 98 and 99 not as their scripts play them (global scripts 286 and 289: doors 183 and 177 by codes 349 and 360; kWorldDialScreens, kWorldDoorLocks)\n' + output[-2000:])
    return int(found.group(1))


def check_dig_cycle(output):
    """(From 0594) The Dig's crystal cave's machine's rounds (room 105's 792, local script 2006, kWorldMachineRounds): shown again a round on and tapped, no third, held over after a load; bit 109 kept, by the verbs self-test's summary."""
    found = re.search(r"selftest The Dig's things: .*?, cave cycle (\d+)", output)
    if not found or found.group(1) != '1':
        raise SystemExit('FAIL: The Dig\'s crystal cave\'s machine\'s rounds not as local script 2006 plays them (room 105\'s 792 shown twice, 84 frames apart; bit 109; kWorldMachineRounds, kWorldValueAlsos)\n' + output[-2000:])
    return int(found.group(1))


def exported_since(worlds, game, version):
    """(From 0293) A game's export of that version or a later one (its
    marker): one exported afresh has only its own."""
    return any(int(m.group(1)) >= version for m in (re.match(rf'{game}-v(\d+)\.svx$', p.name) for p in worlds.glob(f'{game}-v*.svx')) if m)


def check_whole_vars(root=ROOT):
    """(From 0432) The exports' game variables read whole: ScummVM's VAR
    takes a byte (VAR(290) is variable 34), so in the SCUMMVERSE engine
    files it names only a VAR_ slot or a number under 256; a catalog row's
    variable goes through scummverseVar, which reads it whole, in range.
    The count of uses checked."""
    header = (root/'engine/engines/scumm/scumm.h').read_text(errors='replace')
    if not re.search(r'int32\s*&\s*scummverseVar\(int var\)\s*\{\s*return var >= 0 && var < _numVariables \? _scummVars\[var\] : \(_scummverseNoVar = 0\);\s*\}', header):
        raise SystemExit('FAIL: scumm.h: scummverseVar does not read a variable whole, in range')
    count = 0
    for path in sorted((root/'engine/engines/scumm').glob('scummverse_*')):
        for n, line in enumerate(path.read_text(errors='replace').splitlines(), 1):
            if line.lstrip().startswith('//'):
                continue
            for m in re.finditer(r'\bVAR\s*\(', line):
                depth, end = 1, m.end()
                while end < len(line) and depth:
                    depth += {'(': 1, ')': -1}.get(line[end], 0)
                    end += 1
                arg = line[m.end():end - 1].strip()
                if not re.fullmatch(r'(_vm->)?VAR_[A-Z0-9_]+', arg) and not (arg.isdigit() and int(arg) < 256):
                    raise SystemExit(f'FAIL: {path.name}:{n}: VAR({arg}) reads its variable as a byte (use scummverseVar)')
                count += 1
    return count


def check_arrivals(worlds):
    # (From 0285) Where a place's own scripts read the one played as it
    # starts, its export has them there, standing at the thing used, as a
    # player stands: Monkey Island 2's room 60 (a walk box read each frame:
    # at the foot of its tree, a plank pushed answers as its game answers,
    # not as a climb), places whose scripts have the camera follow them
    # (Monkey Island 2's 50, the Last Crusade's 7, Day of the Tentacle's 30:
    # before, no answers at all), the SCUMM Bar's important-looking pirates
    # talked to (their pan done) and, where their scripts take them away
    # standing there, a thing still answered as before (Zak's room 4, 152;
    # Monkey Island's room 3, 44). Each wherever its game's export is of
    # 0285's version (its marker). (From 0290) A place whose entry starts a
    # cut-scene that shows another room first, the first time, answered
    # past it, as a player skips it (Zak's living room, room 2: its cabinet
    # opened, the box of crayons in it picked up; before, no answers at all).
    # (From 0293) Places no run arrived at, arrived at as a player arrives
    # (before, no answers at all): Monkey Island's ship's deck (room 19, the
    # crew met: 260 by the cannon picked up) and catacombs (39, a cell
    # with no way on blanked and drawn again: a wall looked at); Fate of
    # Atlantis's room 35 (the one played there first, the camera on them) and
    # its labyrinth (50, as its cell 161; from 0562, atlantis-v57 as stacked (v65 as written), the cell
    # 161 a place of its own, 50 none: an empty scene); Full Throttle's room 27 (its camera
    # on Ben), 65 (both its cut-scenes seen), and 70, 129 and 174 (each a
    # minute's wait before a death, not waited). And none of Fate of
    # Atlantis's sub (room 66, played as the sub with its own controls):
    # none of its things' answers is a player's.
    cases = (('monkey2', 35, (60, 670, PUSH, 0, 0)), ('monkey2', 35, (50, 574, LOOK, 0, 0)), ('indy3', 30, (7, 148, LOOK, 0, 0)),
             ('tentacle', 34, (30, 248, LOOK, 0, 0)), ('monkey', 34, (28, 332, TALK, 0, 0)), ('monkey', 34, (3, 44, LOOK, 0, 0)),
             ('zak', 32, (4, 152, OPEN, 0, 0)), ('zak', 33, (2, 121, OPEN, 0, 0)), ('zak', 33, (2, 25, PICK_UP, 0, 0)),
             ('monkey', 36, (19, 260, PICK_UP, 0, 0)), ('monkey', 36, (39, 526, LOOK, 0, 0)), ('atlantis', 32, (35, 383, LOOK, 0, 0)),
             ('atlantis', 32, (50, 602, LOOK, 0, 0)), ('atlantis', 57, (161, 602, LOOK, 0, 0)), ('ft', 33, (27, 183, LOOK, 0, 0)), ('ft', 33, (65, 361, LOOK, 0, 0)),
             ('ft', 33, (70, 379, LOOK, 0, 0)), ('ft', 33, (129, 542, LOOK, 0, 0)), ('ft', 33, (174, 666, LOOK, 0, 0)))
    checked = 0
    for game, version, key in cases:
        scene = worlds/f'{game}-{key[0]}.svw'
        if not exported_since(worlds, game, version) or not scene.exists() or not scene.stat().st_size:
            continue
        if key not in answer_keys(worlds/f'{game}-things.svo'):
            raise SystemExit(f'FAIL: {game} room {key[0]}: object {key[1]} not answered (verb {key[2]} from {key[3]}) with the one played there as it starts '
                             f'(export {game} again: tools/export_worlds.py)')
        checked += 1
    if exported_since(worlds, 'atlantis', 32) and (worlds/'atlantis-66.svw').exists():
        if any(key[0] == 66 for key in answer_keys(worlds/'atlantis-things.svo')):
            raise SystemExit("FAIL: atlantis room 66 (the sub, played as it with its own controls): its things answered as the one played's")
        checked += 1
    return checked


GIVE = 9
USE, TURN_ON = 8, 11  # (from 0532: kWorldVerbUse, kWorldVerbTurnOn)


def check_given_through(worlds):
    # (From 0294) People given to as their games give to them, through a
    # thing (kWorldGivesThrough): Monkey Island's poodles (room 36, 475, a
    # thing of the place) given the kitchen's meat (331), Monkey Island 2's
    # cartographer (room 8, costume 22, by his thing 65) given his monocle
    # (66), Day of the Tentacle's Red Edison (room 16, costume 83, by his
    # thing 113) given the help-wanted sign (300), each its own answer,
    # wherever its game's export is of 0294's version or later (monkey-v37,
    # monkey2-v36, tentacle-v35). Before, the usual answer, or none.
    wanted = [(game, key) for game, version, room, key in (
        ('monkey', 37, 36, (36, 475, GIVE, 0, 331)), ('monkey2', 36, 8, (8, 0x8000 + 22, GIVE, 0, 66)), ('tentacle', 35, 16, (16, 0x8000 + 83, GIVE, 0, 300)))
        if exported_since(worlds, game, version) and (worlds/f'{game}-{room}.svw').exists()]
    for game, key in wanted:
        if key not in answer_keys(worlds/f'{game}-things.svo'):
            raise SystemExit(f'FAIL: {game} room {key[0]}: {key[1]} not answered (verb {key[2]} from {key[3]} with {key[4]}) as its game gives to its people through a thing '
                             f'(export {game} again: tools/export_worlds.py)')
    return len(wanted)


def check_road(worlds):
    # (From 0388) Full Throttle's road file (kWorldRoads, "ft-road.svd",
    # "SVR1"), wherever its export is 0388's (ft-v40): Ben's damage limit,
    # the handlers' probability and where each stands as a fight begins,
    # each weapon's damage and reach (INV_CHAIN to INV_DUST, then -1) and
    # each enemy's limit and weapon, as INSANE's initvars and tables have
    # them.
    path = worlds/'ft-road.svd'
    if not exported_since(worlds, 'ft', 40):
        return 0
    if not path.exists():
        raise SystemExit('FAIL: Full Throttle exported at version 40 or later without its road file (tools/export_worlds.py)')
    data = path.read_bytes()
    if data[:2] == b'\x1f\x8b':
        data = gzip.decompress(data)
    weapons = ((20, 80, 135), (300, 40, 125), (25, 80, 130), (40, 40, 125), (15, 80, 120), (10, 80, 104), (10, 40, 104), (5, 50, 104), (10, 40, 104))
    enemies = ((160, 2), (250, 3), (120, 6), (60, 6), (100, 0), (250, 1), (900, 5), (60, 7), (900, 6))
    wanted = b'SVR1' + struct.pack('<4H', 80, 5, 100, 250) + b''.join(struct.pack('<3H', *w) for w in weapons) + \
        b''.join(struct.pack('<HB', limit, weapon + 1) for limit, weapon in enemies)
    if data != wanted:
        raise SystemExit("FAIL: Full Throttle's road not as INSANE has it (initvars' enemies, weaponDamage, weaponMinRange, weaponMaxRange) "
                         '(export ft again: tools/export_worlds.py)')
    return len(enemies)


def check_ride(worlds):
    # (From 0389) Full Throttle's ride file (kWorldRoadRides, "ft-ride.svd",
    # "SVRR"), wherever its export is 0389's (ft-v41): its six ways onto the
    # road, each with 82's two arguments, each ended as global 82's own code
    # plays it on from its film: from the game's start (bits 179 to 181
    # clear) only the highway's and the ranch road's stops (ends 0 and 2,
    # room 130), the vista's ride's end (4, room 45) and Father Torque's
    # meeting (9, room 12), each at a place exported, the ranch road's
    # stop (its [3] 45) with bit 288 set by 82's branch, the highway's not;
    # the four weapons it gives named.
    path = worlds/'ft-ride.svd'
    if not exported_since(worlds, 'ft', 41):
        return 0
    if not path.exists():
        raise SystemExit('FAIL: Full Throttle exported at version 41 or later without its ride file (tools/export_worlds.py)')
    data = path.read_bytes()
    if data[:2] == b'\x1f\x8b':
        data = gzip.decompress(data)
    # (From 0451, where its export is 0451's (ft-v43), "SVR2": each end by
    # the gates kept as the ride began (bits 179, 187 and 186 for [4] to
    # [6]) and the things it made touchable.)
    gated = exported_since(worlds, 'ft', 43)
    if data[:4] != (b'SVR2' if gated else b'SVRR'):
        raise SystemExit("FAIL: Full Throttle's ride file not a ride file")
    p, rows, read = 5, [], data[4]
    for _ in range(read):
        room, obj, first, second, count = struct.unpack_from('<HHBBB', data, p)
        p += 7
        ends = []
        for _ in range(count):
            end, eroom, x, y, facing, chained = struct.unpack_from('<BHHHBB', data, p)
            p += 9
            gates = 0
            if gated:
                gates = data[p]
                p += 1
            leaves = data[p]
            marks = {struct.unpack_from('<Hh', data, p + 1 + 4 * k) for k in range(leaves)}
            p += 1 + 4 * leaves
            touches = set()
            if gated:
                touches = {struct.unpack_from('<HHB', data, p + 1 + 5 * k) for k in range(data[p])}
                p += 1 + 5 * data[p]
            ends.append((end, eroom, marks, gates, touches))
        rows.append(((room, obj, first, second), ends))
    names = {}
    for _ in range(data[p]):
        thing, length = struct.unpack_from('<HB', data, p + 1)
        names[thing] = data[p + 4:p + 4 + length]
        p += 3 + length
    if p + 1 != len(data):
        raise SystemExit("FAIL: Full Throttle's ride file: bytes left over")
    wanted = [(43, 215, 43, 45), (43, 216, 43, 45), (130, 544, 130, 43), (130, 556, 130, 45), (45, 233, 45, 43), (12, 96, 12, 12)] + ([(48, 251, 48, 48)] if gated else [])
    if [r for r, _ in rows] != wanted:
        raise SystemExit(f"FAIL: Full Throttle's ride file's rows {[r for r, _ in rows]}, not its ways onto the road")
    if gated:
        # (Each row from each way its gates can be kept, the ends its film
        # reaches: [4] set on the way while [5] is clear, cleared always; the
        # limo's crash (8) only from [6] kept with [5] clear, to the gorge
        # (45), 187 kept after, the road map's way to room 144 (117's 528)
        # touchable; the cave (10) from each; the highway's stop as before.)
        def reached(g):
            r = {0, 2, 4, 9, 10} | ({1, 3, 5} if g & 2 else set())
            if g & 4 and (g & 1 or not g & 2):
                r |= {6, 7} | (set() if g & 2 else {8})
            return r
        for row, ends in rows:
            by = {}
            for e in ends:
                by.setdefault(e[3], []).append(e)
            for g in range(8):
                got = by.get(g, [])
                if [e[0] for e in got] != sorted(reached(g)) or any(not (worlds/f'ft-{e[1]}.svw').exists() for e in got):
                    raise SystemExit(f"FAIL: Full Throttle's ride from room {row[0]} ({row[1]}) with gates {g} ends {[e[:2] for e in got]}, not as global 82 plays them on "
                                     '(export ft again: tools/export_worlds.py)')
                crash = [e for e in got if e[0] == 8]
                if crash and (crash[0][1] != 45 or (0x8000 + 187, 1) not in crash[0][2] or (117, 528, 1) not in crash[0][4]):
                    raise SystemExit(f"FAIL: Full Throttle's ride from room {row[0]} with gates {g}: the limo's crash {crash[0]}, not as global 307 leaves it")
                if any(e[4] for e in got if e[0] != 8):
                    raise SystemExit(f"FAIL: Full Throttle's ride from room {row[0]} with gates {g}: an end other than the limo's crash touching things")
        rows = [(row, [e for e in ends if e[3] == 0 and e[0] != 10]) for row, ends in rows]
    for row, ends in rows:
        if [e[0] for e in ends] != [0, 2, 4, 9] or [e[1] for e in ends] != [130, 130, 45, 12] or \
                any(not (worlds/f'ft-{e[1]}.svw').exists() for e in ends) or (0x8000 + 288, 1) in ends[0][2] or (0x8000 + 288, 1) not in ends[1][2]:
            raise SystemExit(f"FAIL: Full Throttle's ride from room {row[0]} ({row[1]}) ends {ends}, not as global 82 plays them on "
                             '(export ft again: tools/export_worlds.py)')
    # (From 0450, where its export is 0450's (ft-v42), the goggles too
    # (249), which 82 picks up by bit 181, the cavefish's [8].)
    given = [98, 99, 100, 101] + ([249] if exported_since(worlds, 'ft', 42) else [])
    if sorted(names) != given or any(not n for n in names.values()):
        raise SystemExit("FAIL: Full Throttle's ride file: the weapons (and from 0450 the goggles) it gives not named")
    return sum(len(ends) for _, ends in rows)


def check_boxing(worlds):
    # (From 0364) The Last Crusade's boxing file (kWorldBoxings,
    # "indy3-box.svd", "SVB1"), wherever its export is 0364's (indy3-v39):
    # the one played's numbers as global 54 and script 35 set them, each
    # kind's as global 62 sets it (1 to 6), the officer's as global 107 sets
    # them inline (7), their rings (60's, 107's), where each stands and the
    # opening punch (the guards' but kind 6's), as read with descumm.
    # (From 0411, its export 0411's (indy3-v47), the road's first
    # checkpoint's guard (8) too: global 94's numbers inline in the branch
    # room 185 takes (191's), its ring, Indy walked to 293 and him to 325, no
    # opening punch.)
    # (From 0426, its export 0426's (indy3-v49), the zeppelin's ticket taker
    # (9) too: global 92's numbers inline (no branch by its place), its ring,
    # him walked to 155 and Indy at 123 where room 36's 538 brings him, no
    # opening punch.)
    # (From 0427, its export 0427's (indy3-v50), the road's guards (8 and 9)
    # timed: flag 4 and the ticks a frame after it, 6, as global 1 sets
    # VAR_TIMER_NEXT.)
    # (From 0440, its export 0440's (indy3-v51), the checkpoints 186 to 192's
    # guards (10 to 16), timed too: global 94's numbers inline in the branch
    # each room takes (186 and 189 189's, 187 and 192 192's, 188 and 191
    # 191's, 190 its own), the ring and the spots as 185's.)
    # (From 0455, its export 0455's (indy3-v55), the zeppelin's radioman (17),
    # timed too: global 67's numbers at its head, its room-40 ring (124 to
    # 190), Indy walked to 177 and him to 145 by global 68, no opening punch.)
    path = worlds/'indy3-box.svd'
    if not exported_since(worlds, 'indy3', 39) or not path.exists():
        return 0
    data = path.read_bytes()
    if data[:2] == b'\x1f\x8b':
        data = gzip.decompress(data)
    # (health 193, light and heavy 211 and 212, punch and block costs 215
    # and 216, regen 217; a kind's 195, 197, 198, 199, 200, 203 to 210, the
    # ring 222 and 223, where Indy and he stand, its flags.)
    played = (1000, 20, 140, 30, 10, 10)
    ring, spots, officer = (80, 240), (140, 172), ((130, 311), (198, 174))
    kinds = {1: (800, 40, 10, 5, 50, 10, 30, 10, 8, 20, 10, 2, 40), 2: (1000, 40, 10, 20, 90, 75, 30, 10, 10, 50, 20, 3, 70),
             3: (1000, 10, 10, 10, 100, 75, 20, 15, 7, 90, 30, 4, 20), 4: (1000, 40, 80, 20, 140, 5, 40, 10, 20, 20, 90, 4, 100),
             5: (1000, 60, 10, 200, 600, 1, 30, 10, 100, 50, 60, 100, 100), 6: (0, 120, 1, 20, 500, 1, 30, 10, 10, 50, 1, 1, 50),
             7: (400, 60, 10, 10, 30, 10, 60, 50, 2, 50, 10, 0, 90)}
    road = exported_since(worlds, 'indy3', 47)
    if road:
        kinds[8] = (1000, 30, 10, 20, 70, 50, 30, 10, 10, 50, 10, 3, 100)
    if exported_since(worlds, 'indy3', 49):
        kinds[9] = (1000, 12, 90, 20, 70, 25, 30, 10, 30, 50, 30, 10, 100)
    timed = exported_since(worlds, 'indy3', 50)
    checkpoints = exported_since(worlds, 'indy3', 51)
    if checkpoints:
        n189, n190, n192 = (1000, 15, 80, 20, 70, 20, 30, 10, 30, 50, 30, 10, 100), (1000, 40, 10, 10, 50, 10, 30, 10, 8, 50, 10, 2, 90), (1000, 23, 50, 20, 100, 35, 30, 10, 20, 50, 15, 5, 100)
        kinds.update({10: n189, 11: n192, 12: kinds[8], 13: n189, 14: n190, 15: kinds[8], 16: n192})
    radioman = exported_since(worlds, 'indy3', 55)
    if radioman:
        kinds[17] = (1000, 30, 10, 20, 70, 50, 30, 10, 10, 50, 10, 3, 100)
    road_kinds = (8, 9) + ((10, 11, 12, 13, 14, 15, 16) if checkpoints else ()) + ((17,) if radioman else ())
    wanted = [b'SVB1' + struct.pack('<6HB', *played, len(kinds))]
    for kind, numbers in kinds.items():
        (lo, hi), (at, them) = officer if kind == 7 else ((34, 220), (123, 155)) if kind == 9 else ((124, 190), (177, 145)) if kind == 17 else ((261, 355), (293, 325)) if kind in road_kinds else (ring, spots)
        wanted.append(struct.pack('<B17HB', kind, *numbers, lo, hi, at, them, (0 if kind in (6, 7) + road_kinds else 1) | (4 if timed and kind in road_kinds else 0)))
        if timed and kind in road_kinds:
            wanted.append(struct.pack('<B', 6))
    if data != b''.join(wanted):
        raise SystemExit('FAIL: the Last Crusade\'s boxing not as its scripts set it (global 62\'s kinds, 107\'s officer, 35\'s and 54\'s Indy, 60\'s ring; from 0411 94\'s road guard; from 0426 92\'s ticket taker; from 0440 94\'s checkpoints; from 0455 67\'s radioman) '
                         '(export indy3 again: tools/export_worlds.py)')
    return len(kinds)


def check_echo(worlds):
    # (From 0503) The Curse of Monkey Island's banjo challenge (kWorldEchoes,
    # "comi-echo.svd", "SVE1"), wherever its export is 0503's (comi-v45): the
    # frame's ticks (5), five strings, the first round 3, the last 5 and the
    # clock 60, easy (bit 65) the last 4 and the clock 75, as global 216 sets
    # them (read with descumm); then global 215's two choices' lines, the
    # user's data (only their being there is checked here).
    path = worlds/'comi-echo.svd'
    if not exported_since(worlds, 'comi', 45) or not path.exists():
        return 0
    data = path.read_bytes()
    if data[:2] == b'\x1f\x8b':
        data = gzip.decompress(data)
    head = b'SVE1' + struct.pack('<3BBHBH', 5, 5, 3, 5, 60, 4, 75)
    ok = data.startswith(head)
    at, lines = len(head), 0
    while ok and at < len(data) and lines < 2:
        n = data[at]
        ok = n > 0 and at + 1 + n <= len(data)
        at += 1 + n
        lines += 1
    if not ok or lines != 2 or at != len(data):
        raise SystemExit('FAIL: The Curse of Monkey Island\'s banjo challenge not as its scripts set it (global 216\'s rounds 3 to 5, clock 60; easy 3 to 4, 75; 215\'s two choices) '
                         '(export comi again: tools/export_worlds.py)')
    return 3


def check_fists(worlds):
    # (From 0466) Fate of Atlantis's fist fights (kWorldFistFights,
    # "atlantis-fists.svd", "SVK1"), wherever its export is 0466's
    # (atlantis-v42): the frame's ticks (global 72's VAR_TIMER_NEXT), Indy's
    # numbers (global 1's 321, 323 to 325), the opening 72 begins 46 with,
    # 72's own foe, and each fight's call of 72 with its foe's numbers, as
    # read with descumm: room 32's desert chaser drawn by its local 200 (in
    # the cell its 250 names, his health within 10 of Indy's most and 330
    # four times 329; elsewhere its other ranges), room 65's house with 72's
    # own, the inline runs of rooms 10, 33, 41 and 97 and of the labyrinth's
    # guards (globals 186 to 191), room 67's two with 72's own; room 97's
    # without the 0 key's knock-out. (From 0485, atlantis-v43, room 65's two
    # where its local 203 walks them: Indy to 250, his foe to 220.)
    path = worlds/'atlantis-fists.svd'
    if not exported_since(worlds, 'atlantis', 42) or not path.exists():
        return 0
    data = path.read_bytes()
    if data[:2] == b'\x1f\x8b':
        data = gzip.decompress(data)
    foe = (326, 327, 328, 329, 330, 333, 334, 335, 337, 336)

    def sets(*values):
        return [(v, 0, x, 0, 0) for v, x in zip(foe, values)]

    def drawn(*ranges):
        return [(v, 2, 4, 329, 0) if r == 'x4' else (v, 1, r[0], r[1], 1 if len(r) > 2 else 0) for v, r in zip(foe, ranges)]
    rows = [((32, 212, 0, 0, 5, -1, 252, 28, 0, 154, 195), 3, drawn((-10, 20, 1), (20, 10), (35, 15), (7, 13), 'x4', (35, 15), (7, 6), (40, 50), (50, 40), (5, 15))),
            ((32, 212, 0, 1, 5, -1, 252, 28, 0, 154, 195), 3, drawn((150, 150), (20, 20), (20, 30), (5, 10), (20, 80), (30, 20), (5, 5), (30, 60), (30, 70), (1, 19))),
            ((65, 203, 0, 0, 7, 30, 275, 213, 205) + ((250, 220) if exported_since(worlds, 'atlantis', 43) else (0, 0)), 1, []),
            ((10, 200, 0, 0, 5, 7, 350, 270, 0, 0, 0), 3, sets(400, 30, 30, 10, 40, 20, 8, 50, 25, 3)),
            ((33, 202, 0, 0, 12, 30, 730, 585, 0, 0, 0), 3, sets(231, 40, 20, 30, 50, 20, 8, 20, 25, 20)),
            ((41, 224, 0, 0, 5, 159, 143, 260, 0, 0, 0), 3, sets(50, 60, 10, 2, 10, 20, 5, 40, 10, 20)),
            ((67, 213, 0, 0, 5, 161, 300, 212, 0, 0, 0), 1, []),
            ((67, 213, 1, 0, 5, 161, 410, 240, 0, 0, 0), 1, []),
            ((97, 202, 0, 0, 11, 30, 100, 310, 0, 0, 0), 2, sets(600, 20, 80, 15, 50, 10, 40, 80, 90, 4)),
            ((0, 186, 0, 0, 6, 4, 160, 272, 0, 0, 0), 3, sets(300, 40, 50, 15, 100, 30, 15, 60, 80, 3)),
            ((0, 187, 0, 0, 7, 5, 130, 220, 0, 0, 0), 3, sets(200, 30, 20, 8, 100, 30, 7, 38, 90, 5)),
            ((0, 188, 0, 0, 8, 4, 35, 106, 0, 0, 0), 3, sets(200, 16, 50, 10, 20, 50, 10, 40, 30, 2)),
            ((0, 189, 0, 0, 9, 30, 197, 63, 0, 0, 0), 3, sets(300, 50, 15, 6, 60, 50, 8, 40, 80, 1)),
            ((0, 190, 0, 0, 10, 161, 290, 145, 0, 0, 0), 3, sets(500, 40, 50, 10, 100, 20, 15, 25, 30, 3)),
            ((0, 191, 0, 0, 11, 162, 35, 118, 0, 0, 0), 3, sets(650, 50, 80, 50, 200, 20, 15, 30, 90, 15))]
    wanted = [b'SVK1' + struct.pack('<6h', 6, 300, 5, 100, 10, 0)]
    wanted += [struct.pack('<hBhhh', *n) for n in sets(300, 40, 10, 10, 50, 10, 8, 50, 90, 1)]
    wanted.append(struct.pack('<B', len(rows)))
    for row, flags, numbers in rows:
        wanted.append(struct.pack('<11hB', *row, flags))
        wanted += [struct.pack('<hBhhh', *n) for n in numbers]
    if data != b''.join(wanted):
        raise SystemExit('FAIL: Fate of Atlantis\'s fist fights not as their scripts set them (global 72\'s, 1\'s, each caller\'s call of 72 and its foe; '
                         'room 32\'s local 200\'s draws) (export atlantis again: tools/export_worlds.py)')
    return len(rows)


def check_lost2(worlds):
    # (From 0485) Fate of Atlantis's Lost Dialogue by bit 218, wherever its
    # export is 0485's (atlantis-v43): the lump of coal (room 3's 53) used on
    # room 7's book (132) answered at 218 clear and set from its pictures 0
    # and 1 (the coal used up in each, room 7's local 204 or 205: played by
    # the verbs check); the fallen book (133) picked up answered at both too
    # (its rows played touchable).
    path = worlds/'atlantis-things.svo'
    if not exported_since(worlds, 'atlantis', 43) or not path.exists():
        return 0
    rows = [a for a in valued_answers(path, takes=True) if a[0] == 7 and ((a[1], a[2], a[4]) in ((132, 8, 53), (133, PICK_UP, 0)))]
    coal = [a for a in rows if a[1] == 132]
    book = [a for a in rows if a[1] == 133]
    if sorted((a[3], a[5]) for a in coal) != [(0, 0), (0, 1), (1, 0), (1, 1)] or \
            not {(a[3], a[5]) for a in book} >= {(1, 0), (1, 1)}:
        raise SystemExit(f'FAIL: Fate of Atlantis\'s coal on room 7\'s book, and the fallen book, not answered by bit 218 as room 7\'s scripts have them: {rows} '
                         '(export atlantis again: tools/export_worlds.py)')
    return len(rows)


def check_lost3(worlds):
    # (From 0486) Fate of Atlantis's Lost Dialogue by bit 219, wherever its
    # export is 0486's (atlantis-v44): the wax cat (112) used on room 3's
    # furnace (52) answered at 219 clear and set from its pictures 0 (shut:
    # a line) and 1 (open: melted, or the Lost Dialogue's cut-scene, local
    # 205; the cat used up is played by the verbs check).
    path = worlds/'atlantis-things.svo'
    if not exported_since(worlds, 'atlantis', 44) or not path.exists():
        return 0
    rows = [a for a in valued_answers(path, takes=True) if a[:3] == (3, 52, 8) and a[4] == 112]
    if sorted((a[3], a[5]) for a in rows) != [(0, 0), (0, 1), (1, 0), (1, 1)]:
        raise SystemExit(f'FAIL: Fate of Atlantis\'s wax cat on room 3\'s furnace not answered by bit 219 as its scripts have it: {rows} '
                         '(export atlantis again: tools/export_worlds.py)')
    return len(rows)


def check_stones(worlds):
    # (From 0499) Fate of Atlantis's stones, wherever its export is 0499's
    # (atlantis-v45): the Thera dig's 1010 pushed (room 73) answered at each
    # path (238 kept 0 to 2) and generator (kWorldClassValue + 72 at 0 and 1),
    # leaving it 1 from 0 and 0 from 1 on the fists path (kept 2) only;
    # 1004 pushed answered at each of them; 1005 picked up answered, taking
    # nothing; room 52's 703 picked up answered.
    path = worlds/'atlantis-things.svo'
    if not exported_since(worlds, 'atlantis', 45) or not path.exists():
        return 0
    running = 0x5000 + 72
    rows = [a for a in valued_answers(path, takes=True) if (a[0], a[1], a[2]) in ((73, 1010, PUSH), (73, 1004, PUSH), (73, 1005, PICK_UP))]
    gen = {(a[5] & 0xFF, a[5] >> 8): a[7].get(running) for a in rows if a[1] == 1010 and a[3] == 0}
    mound = {(a[5] & 0xFF, a[5] >> 8) for a in rows if a[1] == 1004}
    stone = [a for a in rows if a[1] == 1005]
    want = {(p, r) for p in (0, 1, 2) for r in (0, 1)}
    # (From 0512, atlantis-v48, 1010 by kWorldValueBits' + 21 row:
    # bit 0 running (the old `also`), bit 1 fuelled, bit 2 bit 352 (1007
    # taken), at 0, 1, 2, 3, 4 and 6: on the fists path started unless 1007
    # is taken, stopped if running; off it so only while fuelled.)
    bits = exported_since(worlds, 'atlantis', 48)
    leave = {(p, r): (0 if r & 1 else None if r & 4 else 1) if p == 2 or r & 2 else None for p in (0, 1, 2) for r in ((0, 1, 2, 3, 4, 6) if bits else (0, 1))}
    if set(gen) != set(leave) or any(gen[k] != leave[k] for k in leave) or \
            mound != want or not stone or any(a[8] for a in stone):
        raise SystemExit(f'FAIL: Fate of Atlantis\'s Thera dig not answered by its path and generator as room 73\'s scripts have them: {rows} '
                         '(export atlantis again: tools/export_worlds.py)')
    if (52, 703, PICK_UP, 0, 0) not in answer_keys(path):
        raise SystemExit('FAIL: Fate of Atlantis\'s room 52\'s 703 not answered (export atlantis again: tools/export_worlds.py)')
    return len(rows) + 1


def check_lit73(worlds):
    # (From 0511) Fate of Atlantis's Thera dig (room 73), wherever its export
    # is 0511's (atlantis-v47): its scene's palette as lit (its colour 20 not
    # near black: drawn as the generator running leaves it), which the new
    # engine dims while the generator is stopped (kWorldLitPlaces).
    scene = worlds/'atlantis-73.svw'
    if not exported_since(worlds, 'atlantis', 47) or not scene.exists():
        return 0
    data = scene.read_bytes()
    if data[:2] == b'\x1f\x8b':
        data = gzip.decompress(data)
    if data[:4] != b'SVW5' or max(data[12 + 20 * 3:12 + 21 * 3]) < 40:
        raise SystemExit(f'FAIL: Fate of Atlantis\'s Thera dig\'s scene not drawn lit: colour 20 {tuple(data[12 + 60:12 + 63])} '
                         '(export atlantis again: tools/export_worlds.py)')
    return 1


def check_dig_wits(worlds):
    # (From 0512) Fate of Atlantis's Thera dig off the fists path, wherever
    # its export is 0512's (atlantis-v48): the clay jar used on 916 (room 67)
    # leaves it full (kWorldClassValue + 81 at 1) at either; on the tank
    # (1009) full with the generator not fuelled (+ 80 at 0) it leaves the
    # jar empty and the generator fuelled, else neither; 1007 picked up with
    # the generator stopped gives 1011 and sets bit 352, running gives
    # nothing; 1002 opened shows 1007 (touchable) only with bit 352 clear,
    # used with 1011 clears it; 1013 used with a bead, unpowered (+ 82 at 0),
    # leaves it powered and a bead less (229), powered nothing; 1004 pushed
    # lit on the wits path (238 kept 1) shows 1013 (picture 1, touchable), on
    # the team's (kept 0) leaves 994 at picture 1.
    path = worlds/'atlantis-things.svo'
    if not exported_since(worlds, 'atlantis', 48) or not path.exists():
        return 0
    fuelled, full, powered, taken, beads = 0x5000 + 80, 0x5000 + 81, 0x5000 + 82, 0x8000 + 352, 229
    rows = [a for a in valued_answers(path, takes=True, others=True) if a[0] in (67, 73)]
    def of(room, obj, kind, with_=0):
        return {(a[5] & 0xFF, a[5] >> 8): a for a in rows if (a[0], a[1], a[2], a[4]) == (room, obj, kind, with_) and a[3] == 0}
    wrong = []
    jar = of(67, 916, 8, 999)
    if set(jar) != {(0, 0), (1, 0)} or any(a[7].get(full) not in (1, None) for a in jar.values()) or jar[(0, 0)][7].get(full) != 1:
        wrong.append(('916', {k: a[7] for k, a in jar.items()}))
    tank = of(73, 1009, 8, 999)
    if set(tank) != {(f, g) for f in (0, 1) for g in (0, 1)} or tank[(1, 0)][7].get(fuelled) != 1 or tank[(1, 0)][7].get(full) != 0 or \
            any(tank[k][7].get(fuelled) is not None for k in ((0, 0), (0, 1), (1, 1))):
        wrong.append(('1009', {k: a[7] for k, a in tank.items()}))
    part = of(73, 1007, 3)
    gives = lambda a: [o[1] for o in a[11] if o[3] == 1]
    if set(part) != {(0, 0), (1, 0)} or gives(part[(0, 0)]) != [1011] or part[(0, 0)][7].get(taken) != 1 or gives(part[(1, 0)]) or part[(1, 0)][7].get(taken) is not None:
        wrong.append(('1007', {k: (a[7], gives(a)) for k, a in part.items()}))
    opened = of(73, 1002, 4)
    shows = lambda a: [(o[1], o[2], o[3]) for o in a[11] if o[1] == 1007]
    if set(opened) != {(0, 0), (1, 0)} or not any(o[1] == 1 and o[2] & 2 for o in shows(opened[(0, 0)])) or any(o[1] == 1 for o in shows(opened[(1, 0)])):
        wrong.append(('1002 open', {k: shows(a) for k, a in opened.items()}))
    back = of(73, 1002, 8, 1011)
    if (1, 0) not in back or back[(1, 0)][7].get(taken) != 0:
        wrong.append(('1002 1011', {k: a[7] for k, a in back.items()}))
    bead = {(a[5] & 0xFF): a for a in rows if (a[0], a[1], a[2], a[4]) == (73, 1013, 8, 933)}
    if set(bead) != {0, 1} or bead[0][7].get(powered) != 1 or beads not in bead[0][7] or powered in bead[1][7] or beads in bead[1][7]:
        wrong.append(('1013', {k: a[7] for k, a in bead.items()}))
    mound = of(73, 1004, 6)
    shown = lambda a, o: [(x[2], x[3]) for x in a[11] if x[1] == o]
    wits, team = mound.get((1, 1)), mound.get((0, 1))
    if not wits or not any(p == 1 and b & 2 for p, b in shown(wits, 1013)) or not team or not any(p == 1 for p, _ in shown(team, 994)):
        wrong.append(('1004', wits and shown(wits, 1013), team and shown(team, 994)))
    if wrong:
        raise SystemExit(f'FAIL: Fate of Atlantis\'s Thera dig off the fists path not answered as rooms 67 and 73\'s scripts have it: {wrong} '
                         '(export atlantis again: tools/export_worlds.py)')
    return len(jar) + len(tank) + len(part) + len(opened) + len(back) + len(bead) + len(mound)


def check_desert_dig(worlds):
    """(From 0542) Fate of Atlantis's desert dig's hatch (room 67's 929, 917
    and 924), wherever its export is 0542's (atlantis-v52), as their object
    scripts and room 67's local 218 have them (read with descumm): 929
    opened from 0 makes 917 and 924 touchable and leaves 929 at 1, 3 with
    1011 in (kWorldClassValue + 221; the wits path's 2 and 4 not filed);
    shut from 2 to 4, at 0; 917 used with 1011 (924 too, handed on) takes it,
    leaves + 221 at 1 and 929 from 1 at 3, from 2 at 4; 924 picked up with
    929 at 3 or 4 gives 1011 (from room 73) and leaves + 221 at 0 (from 1) and 929 at
    1 or 2, at 1 or 2 nothing; 924 used with 1013 powered (+ 82 at 1) with
    929 at 3 or 4 leaves + 82 at 0 and 924 fixed (+ 220 at 1), else neither.
    The number of rows."""
    path = worlds/'atlantis-things.svo'
    if not exported_since(worlds, 'atlantis', 52) or not path.exists():
        return 0
    fixed, plugged, powered = 0x5000 + 220, 0x5000 + 221, 0x5000 + 82
    hatch = 0x7000 + 929
    rows = [a for a in valued_answers(path, takes=True, others=True) if a[0] == 67]
    def of(obj, kind, with_=0, frm=0):
        return {(a[5] & 0xFF, a[5] >> 8): a for a in rows if (a[1], a[2], a[4], a[3]) == (obj, kind, with_, frm)}
    touch = lambda a, o: [x[3] for x in a[11] if x[1] == o and x[3] & 8]
    gives = lambda a: [x[1] for x in a[11] if x[3] == 1]
    wrong = []
    opened = of(929, OPEN)
    for put in (0, 1):
        a = opened.get((put, 0))
        if not a or a[7].get(hatch) != 1 + 2 * put or not all(any(b & 2 for b in touch(a, o)) for o in (917, 924)):
            wrong.append(('929 open', put, a and (a[7], touch(a, 917), touch(a, 924))))
    for frm in (2, 3, 4):
        shut = of(929, 5, 0, frm)
        if not shut or any(a[7].get(hatch) != 0 or not all(any(b & 4 for b in touch(a, o)) for o in (917, 924)) for a in shut.values()):
            wrong.append(('929 shut', frm, {k: (a[7], touch(a, 917)) for k, a in shut.items()}))
    for obj in (917, 924):
        put = of(obj, 8, 1011)
        for frm, to in ((1, 3), (2, 4)):
            a = put.get((frm, 0))
            if not a or a[7].get(hatch) != to or a[7].get(plugged) != 1:
                wrong.append(('1011 on', obj, frm, a and a[7]))
    back = of(924, 3)
    for frm in (1, 2, 3, 4):
        for put in (0, 1):
            a = back.get((frm, put))
            if frm < 3 and (not a or gives(a) or a[7]):
                wrong.append(('924 up', frm, put, a and (gives(a), a[7])))
            if frm >= 3 and (not a or gives(a) != [1011] or a[7].get(hatch) != frm - 2 or a[7].get(plugged) != (0 if put else None)):
                wrong.append(('924 up', frm, put, a and (gives(a), a[7])))
    fix = of(924, 8, 1013)
    for on in (0, 1):
        for frm in (1, 2, 3, 4):
            a = fix.get((on, frm))
            ok = a and ((a[7].get(fixed) == 1 and a[7].get(powered) == 0) if on and frm >= 3 else (fixed not in a[7] and powered not in a[7]))
            if not ok:
                wrong.append(('924 1013', on, frm, a and a[7]))
    # (From 0565, atlantis-v60 as stacked (v68 as written): 931 on the team's path, as 917's Use with it
    # and 929's Open have it (read with descumm): opened from 0 with 931
    # placed (+ 257 at 1, its `also`) at 2, 4 with 1011 in; 917 used with 931
    # leaves + 257 at 1, 931 used up, 929 from 1 at 2, from 3 at 4; the Thera
    # dig's arrival from the stone lock's screen on the team's path, opened,
    # gives 931, its place room 67, and no other arrival does.)
    placedRows = 0
    if exported_since(worlds, 'atlantis', 60):
        placed = 0x5000 + 257
        for put in (0, 1):
            a = opened.get((put, 1))
            if not a or a[7].get(hatch) != 2 + 2 * put:
                wrong.append(('929 open placed', put, a and a[7]))
        cap = of(917, 8, 931)
        for frm, to in ((1, 2), (3, 4)):
            a = cap.get((frm, 0))
            if not a or a[7].get(hatch) != to or a[7].get(placed) != 1:
                wrong.append(('931 on 917', frm, a and a[7]))
        arrivals = [a for a in valued_answers(path, takes=True, others=True) if a[0] == 73 and a[1] == 211 and a[4] == 81]
        givers = [a[5] for a in arrivals if (67, 931, 0, 1) in a[11]]
        if givers != [1 << 8]:
            wrong.append(('931 given by the arrival', givers))
        placedRows = len(cap) + len(givers)
    if wrong:
        raise SystemExit(f'FAIL: Fate of Atlantis\'s desert dig\'s hatch not answered as room 67\'s scripts have it: {wrong} (export atlantis again: tools/export_worlds.py)')
    return len(opened) + len(back) + len(fix) + placedRows


def check_reading(worlds):
    """(From 0530) Fate of Atlantis's book read on its own screen, wherever
    its export is 0530's (atlantis-v49): room 83 exported; its taps (local
    200, Look, filed with nothing) each of the five pages turned to by some
    thing, back by some; each page (201 to 205) its things' pictures; each
    print a line or none, filed once for each pick its `need` turns on (12,
    3, 4, 4 and 8 values: 239 to 243), all prints of pages 1, 2, 4 and 5 by
    none, page 3's by all five between them. The number of rows."""
    path = worlds/'atlantis-things.svo'
    if not exported_since(worlds, 'atlantis', 49) or not path.exists():
        return 0
    if not (worlds/'atlantis-83.svw').exists():
        raise SystemExit('FAIL: Fate of Atlantis\'s book\'s screen (room 83) not exported (export atlantis again: tools/export_worlds.py)')
    rows = [a for a in valued_answers(path, takes=True, others=True) if a[0] == 83 and a[2] == LOOK and a[3] == 0]
    counts = (12, 3, 4, 4, 8)
    wrong = []
    taps = [a for a in rows if a[1] == 200 and a[4] == 0]
    turned = {o[1]: o[2] for a in taps for o in a[11] if o[0] == 83}
    # (Room 83's local 200: 1103 and 1104 back; then three a page, 1105 to
    # 1114 two by two and 1115 to 1119 one by one; 1120 nothing.)
    want = {1103: 0, 1104: 0, 1115: 1, 1116: 2, 1117: 3, 1118: 4, 1119: 5}
    want.update({1105 + k: 1 + k // 2 for k in range(10)})
    if len(taps) != 1 or turned != want:
        wrong.append(('taps', len(taps), sorted(turned.items())))
    total = len(taps)
    for page in range(1, 6):
        script = 200 + page
        base = [a for a in rows if a[1] == script and a[4] == 0]
        if len(base) != 1 or not base[0][11] or base[0][9] or base[0][5]:
            wrong.append(('page', page, len(base)))
        prints = {}
        for a in rows:
            if a[1] == script and a[4]:
                prints.setdefault(a[4], []).append(a)
        if not prints or sorted(prints) != list(range(1, len(prints) + 1)):
            wrong.append(('prints', page, sorted(prints)))
        needs = 0
        for slot, filed in prints.items():
            need = {a[9] for a in filed}
            values = sorted(a[5] for a in filed)
            many = 1
            for k in range(5):
                if next(iter(need)) >> k & 1:
                    many *= counts[k]
            if len(need) != 1 or values != list(range(many)) or any(a[10] > 1 for a in filed):
                wrong.append(('print', page, slot, sorted(need), len(values)))
            needs |= next(iter(need))
        if needs != (31 if page == 3 else 0):
            wrong.append(('picks', page, needs))
        total += len(base) + sum(len(f) for f in prints.values())
    if wrong:
        raise SystemExit(f'FAIL: Fate of Atlantis\'s book\'s pages not filed as room 83\'s scripts show them: {wrong} (export atlantis again: tools/export_worlds.py)')
    return total


def check_stone_lock(worlds):
    """(From 0531) Fate of Atlantis's stone lock (kWorldStoneLocks), wherever
    its export is 0531's (atlantis-v50): room 81 exported, each piece of the
    sun (costumes 119 to 122) in its eight poses; its grid (room 81's local
    204, Look, from 0, `with` each row 1 to 17) thirteen cells a row, each
    (81, its column + 1, a code 0 to 8), some of the middle (4); its targets
    (local 201, `with` 73) for each of the 32 picks of 241 to 243 the book
    draws, each leaving 218 to 220, the sun's by 241 alone (3, 4, 1, 2 to 1,
    3, 5, 7) and the others 0; room 73's arrival from it (local 211, Walk,
    `with` 81) on each path, opened and not, the opened one setting 997 at
    picture 1, touchable, the other not; the pedestal (1003) used with the
    Sunstone (934) leaving bit 650 and 244 at 2; 1006 pushed lit going to 81.
    The number of rows."""
    path = worlds/'atlantis-things.svo'
    if not exported_since(worlds, 'atlantis', 50) or not path.exists():
        return 0
    if not (worlds/'atlantis-81.svw').exists():
        raise SystemExit('FAIL: Fate of Atlantis\'s stone lock\'s screen (room 81) not exported (export atlantis again: tools/export_worlds.py)')
    missing = [f'c{c}-p{p}' for c in range(119, 123) for p in range(1, 9) if not (worlds/f'atlantis-c{c}-p{p}.svc').exists()]
    rows = valued_answers(path, takes=True, others=True)
    wrong = [('poses', missing)] if missing else []
    grid = sorted((a for a in rows if a[0] == 81 and a[1] == 204 and a[2] == LOOK and a[3] == 0), key=lambda a: a[4])
    cells = [o for a in grid for o in a[11]]
    if [a[4] for a in grid] != list(range(1, 18)) or any(sorted(o[1] for o in a[11]) != list(range(1, 14)) or any(o[0] != 81 or o[2] > 8 for o in a[11]) for a in grid) or not any(o[2] == 4 for o in cells):
        wrong.append(('grid', [a[4] for a in grid], len(cells)))
    aims = [a for a in rows if a[0] == 81 and a[1] == 201 and a[2] == LOOK and a[3] == 0 and a[4] == 73]
    sun = {3: 1, 4: 3, 1: 5, 2: 7}
    # (worldReadingKey of 241 to 243 (mask 0x1C): 241's index, then 242's
    # by 4, 243's by 16.)
    want = {(a - 1) + 4 * (b - 1) + 16 * (2 * b - 2 + e): {218: sun[a], 219: 0, 220: 0} for a in range(1, 5) for b in range(1, 5) for e in range(2)}
    got = {a[5]: a[7] for a in aims}
    if len(aims) != 32 or got != want:
        wrong.append(('targets', len(aims), sorted(k for k in want if got.get(k) != want[k])[:8]))
    arrivals = {a[5]: a for a in rows if a[0] == 73 and a[1] == 211 and a[2] == WALK and a[3] == 0 and a[4] == 81}
    for kept in (0, 1, 2):
        opened, shut = arrivals.get(kept | 1 << 8), arrivals.get(kept)
        if not opened or not shut:
            wrong.append(('arrival', kept, bool(opened), bool(shut)))
            continue
        door = [o for o in opened[11] if o[0] == 73 and o[1] == 997]
        if len(door) != 1 or door[0][2] != 1 or not door[0][3] & 2 or any(o[1] == 997 for o in shut[11]):
            wrong.append(('door', kept, door))
    used = [a for a in rows if a[0] == 73 and a[1] == 1003 and a[2] == USE and a[4] == 934]
    if not used or any(a[7].get(0x8000 + 650) != 1 or a[7].get(244) != 2 for a in used):
        wrong.append(('pedestal', [(a[5], a[7]) for a in used]))
    pushed = [a for a in rows if a[0] == 73 and a[1] == 1006 and a[2] == PUSH]
    if sorted({(a[5], a[6]) for a in pushed}) != [(0, 0), (1, 81)]:
        wrong.append(('pushed', sorted((a[3], a[5], a[6]) for a in pushed)))
    if wrong:
        raise SystemExit(f'FAIL: Fate of Atlantis\'s stone lock not filed as room 81\'s scripts play it: {wrong} (export atlantis again: tools/export_worlds.py)')
    return len(grid) + len(aims) + len(arrivals) + len(used) + len(pushed)
def check_template_places(worlds):
    """(From 0562) Fate of Atlantis's template rooms' instances as places of
    their own, wherever its export is 0562's (atlantis-v57 as stacked; v65 as written):
    the labyrinth's cells (room 50's) and the catacombs' (51's) and room
    72's 178 to 181 each its scene and its things; 50, 51 and 72 none
    (absent or empty), nor 145, 168 (no place in their entries), 147, 159,
    173 or 182 (no door in); 178's 985 and 988, 179's 981 and 181's 978
    touchable; 985's Pick up in 178 answered. The number of places."""
    path = worlds/'atlantis-things.svo'
    if not exported_since(worlds, 'atlantis', 57):
        return 0
    if not path.exists() or not path.stat().st_size:
        raise SystemExit('FAIL: Fate of Atlantis\'s things not exported (export atlantis again: tools/export_worlds.py)')
    places = [140, 141, 142, 143, 144, 146] + list(range(148, 159)) + [160, 161, 162, 163, 164, 165, 166, 167, 169, 170, 171, 172] + list(range(174, 182))
    found = things_of(path)
    wrong = [r for r in places if r not in found or not (worlds/f'atlantis-{r}.svw').exists() or not (worlds/f'atlantis-{r}.svw').stat().st_size]
    wrong += [('no place', r) for r in (50, 51, 72, 145, 147, 159, 168, 173, 182)
              if r in found or ((worlds/f'atlantis-{r}.svw').exists() and (worlds/f'atlantis-{r}.svw').stat().st_size)]
    touchable = {(178, 985), (178, 988), (179, 981), (181, 978)}
    wrong += [('untouchable', r, o) for r, o in sorted(touchable) if o not in found.get(r, {}) or found[r][o][1] & AWAY]
    if not any(k[:3] == (178, 985, PICK_UP) for k in answer_keys(path)):
        wrong.append(('no Pick up', 178, 985))
    if wrong:
        raise SystemExit(f'FAIL: Fate of Atlantis\'s template rooms\' instances not places of their own: {wrong} (export atlantis again: tools/export_worlds.py)')
    return len(places)


def check_room72(worlds):
    """(From 0563) Fate of Atlantis's room 72 as 178 (atl16 T2), wherever its
    export is 0563's (atlantis-v58 as stacked; v66 as written): the room's arrival from the
    stone lock's screen (local 200, Walk, `with` 81) on each path, opened and
    not, by 990 taken (+ 252) at 0 and 1: opened with 990 not taken leaving
    the lock solved (+ 253) at 1, else at 0 (with 990 taken its run plays as
    not opened); 988 opened shut with the lock solved and 990 not
    out (kWorldValueBits + 54 at 9) showing 990 (picture 0, touchable), not
    unsolved (at 1); 992 used with the Sunstone empty (+ 55 at 1, its
    picture 3, kWorldPastPictures)
    leaving + 254 at 1, bit 650 at 1 and 244 at 2, pushed with the stone in
    (+ 55 at 7, picture 4) going to 81, not empty (picture 3); 985 opened folded leaving + 249
    at 1, closed unfolded at 0; 990 picked up leaving + 251 and + 252 at 1;
    992 picked up with the stone in it, solved (+ 55 at 15): the Sunstone
    given, + 253, + 254 and bit 650 left 0.
    The number of rows."""
    path = worlds/'atlantis-things.svo'
    if not exported_since(worlds, 'atlantis', 58) or not path.exists():
        return 0
    C = 0x5000
    rows = valued_answers(path, takes=True, others=True)
    wrong = []
    arrivals = {a[5]: a for a in rows if a[0] == 178 and a[1] == 200 and a[2] == WALK and a[3] == 0 and a[4] == 81}
    for kept in (0, 1, 2):
        for o, u in ((0, 0), (1, 0), (0, 1), (1, 1)):
            a = arrivals.get(kept | (o | u << 1) << 8)
            want = {C + 253: 1} if o and not u else {C + 253: 0}  # (990 taken: played as not opened)
            if not a or {k: v for k, v in a[7].items() if k == C + 253} != want:
                wrong.append(('arrival', kept, o, u, a and a[7]))
    def of(obj, kind, value, with_=0):
        return [a for a in rows if a[0] == 178 and a[1] == obj and a[2] == kind and a[4] == with_ and a[5] == value]
    shows = lambda a: any(x[0] == 178 and x[1] == 990 and x[2] == 0 and x[3] & 2 for x in a[11])
    if not of(988, OPEN, 9) or not all(shows(a) for a in of(988, OPEN, 9) if a[3] == 0) or any(shows(a) for a in of(988, OPEN, 1)) or not of(988, OPEN, 1):
        wrong.append(('988 opened', [(a[3], a[11]) for a in of(988, OPEN, 9) + of(988, OPEN, 1)]))
    used = [a for a in of(992, USE, 1, 934) if a[3] == 3]  # (from picture 3: kWorldPastPictures)
    if not used or any(a[7].get(C + 254) != 1 or a[7].get(0x8000 + 650) != 1 or a[7].get(244) != 2 for a in used):
        wrong.append(('992 used with 934', [a[7] for a in used]))
    pushed, empty = [a for a in of(992, PUSH, 7) if a[3] == 4], [a for a in of(992, PUSH, 1) if a[3] == 3]
    if not pushed or any(a[6] != 81 for a in pushed) or not empty or any(a[6] == 81 for a in empty):
        wrong.append(('992 pushed', [(a[5], a[6]) for a in pushed + empty]))
    opened, closed = of(985, OPEN, 0), of(985, CLOSE, 1)
    if not opened or any(a[7].get(C + 249) != 1 for a in opened) or not closed or any(a[7].get(C + 249) != 0 for a in closed):
        wrong.append(('985', [a[7] for a in opened + closed]))
    back = [a for a in rows if a[0] == 178 and a[1] == 992 and a[2] == PICK_UP and a[3] == 4 and a[5] & 0xFF == 15]
    if not back or any(a[7].get(C + 253) != 0 or a[7].get(C + 254) != 0 or a[7].get(0x8000 + 650) != 0 or (68, 934, 0, 1) not in a[11] for a in back):
        wrong.append(('992 picked up', [a[7] for a in back]))
    taken = of(990, PICK_UP, 0)
    if not taken or any(a[7].get(C + 251) != 1 or a[7].get(C + 252) != 1 for a in taken):
        wrong.append(('990 taken', [a[7] for a in taken]))
    if wrong:
        raise SystemExit(f'FAIL: Fate of Atlantis\'s room 72 (178) not filed as its scripts play it: {wrong} (export atlantis again: tools/export_worlds.py)')
    return len(arrivals) + len(used) + len(pushed) + len(opened) + len(closed) + len(taken) + len(back)


def check_dock(worlds):
    """(From 0564) Fate of Atlantis's Thera dock (room 49, atl16 T3), wherever
    its export is 0564's (atlantis-v59 as stacked; v67 as written): the port official's
    talk (kWorldPersonThing + 45, Talk) begun 96 ways (128 by the values it
    reads, but none with 594 and 591 both free: he gone then); every step
    that hands 944 over (taken) leaves 594 free (+ 256 at 1) and every one
    that leaves it so takes 944, the same for 990 and 591 (+ 255); his 120
    handing 944 over in some ways and taking nothing in others (944 not
    carried), his 125 handing 990 over; neither ever left 0. 591 picked up
    not free (+ 255 at 0): refused, bits 402 and 409 left 1; free: nothing
    left; 594 opened not free: its line; 944 looked at (room 69) and 594
    (room 49): bit 400 left 1. The number of steps and rows."""
    talks, things = worlds/'atlantis-talks.svq', worlds/'atlantis-things.svo'
    if not exported_since(worlds, 'atlantis', 59) or not talks.exists() or not things.exists():
        return 0
    C = 0x5000
    wrong = []
    tree = talk_tree(talks, 49, 0x8000 + 45, TALK)
    if not tree:
        raise SystemExit('FAIL: Fate of Atlantis\'s Thera dock: no talk of the port official (export atlantis again: tools/export_worlds.py)')
    _reads, opened, menus = tree
    steps = [(0, st) for st in opened] + [(n, st) for menu in menus for n, st in menu]
    if len(opened) != 96:
        wrong.append(('openings', len(opened)))
    for n, st in steps:
        leaves = dict(st['leaves'])
        for thing, var in ((944, C + 256), (990, C + 255)):
            if (thing in st['took']) != (leaves.get(var) == 1) or leaves.get(var) == 0:
                wrong.append(('step', n, thing, st['took'], st['leaves']))
    handed = [st for n, st in steps if n == 120 and 944 in st['took']]
    kept = [st for n, st in steps if n == 120 and not st['took']]
    signs = [st for n, st in steps if n == 125 and 990 in st['took']]
    if not handed or not kept or not signs:
        wrong.append(('120 and 125', len(handed), len(kept), len(signs)))
    rows = valued_answers(things, takes=True, others=True)
    def of(room, obj, kind, value):
        return [a for a in rows if a[0] == room and a[1] == obj and a[2] == kind and a[4] == 0 and a[5] == value]
    refused, free = of(49, 591, PICK_UP, 0), of(49, 591, PICK_UP, 1)
    if not refused or any(a[7].get(0x8000 + 402) != 1 or a[7].get(0x8000 + 409) != 1 for a in refused) or not free or any(a[7] for a in free):
        wrong.append(('591 picked up', [a[7] for a in refused + free]))
    if not of(49, 594, OPEN, 0) or any(a[10] < 1 for a in of(49, 594, OPEN, 0)):
        wrong.append(('594 opened not free', [a[10] for a in of(49, 594, OPEN, 0)]))
    looks = of(69, 944, LOOK, 0) + of(49, 594, LOOK, 0)
    if len(looks) < 2 or any(a[7].get(0x8000 + 400) != 1 for a in looks):
        wrong.append(('looked at', [a[7] for a in looks]))
    if wrong:
        raise SystemExit(f'FAIL: Fate of Atlantis\'s Thera dock (room 49) not filed as its scripts play it: {wrong} (export atlantis again: tools/export_worlds.py)')
    return len(steps) + len(refused) + len(free) + len(looks)


def answer_effects(path):
    """(From 0510) A things file's answers ("SVO9" and on) as
    {(room, object, verb kind, the picture played from, the thing with it):
    (its picture after, its flags, [(place, object, picture, byte) of each
    of its others])}, read as answer_others reads them; none from an older
    file."""
    data = path.read_bytes() if path.exists() else b''
    if data[:2] == b'\x1f\x8b':
        data = gzip.decompress(data)
    if data[:4] not in (b'SVO9', b'SVOA', b'SVOB', b'SVOC'):
        return {}
    p = 6
    for _ in range(struct.unpack_from('<H', data, 4)[0]):
        p += 4 + 5 * struct.unpack_from('<H', data, p + 2)[0]
    count, p, found = struct.unpack_from('<H', data, p)[0], p + 2, {}
    for _ in range(count):
        key = struct.unpack_from('<HHBBH', data, p)
        after, flags = data[p + 8], data[p + 9]
        p += 10
        found[key] = (after, flags, [struct.unpack_from('<HHBB', data, p + 1 + 6 * k) for k in range(data[p])])
        p += 1 + 6 * data[p]
        lines, p = data[p], p + 1
        for _ in range(lines):
            speaker, p = data[p], p + 1
            p += (2 if speaker not in (0, 255) else 0) + (1 if speaker else 0)
            p += 1 + data[p]
    return found


def check_statues(worlds):
    # (From 0510) Fate of Atlantis's room 7's cat figurines, wherever its
    # export is 0510's (atlantis-v46): 116, 117 and 119 drawn as their
    # game's entry draws them (kWorldActorThings, costume 128): listed in
    # their picture 1, touchable, each scene picture 1 drawn over its picture
    # 0; the trap's, 118, never (listed at 0, untouchable, no picture of it); 119 picked up
    # from its picture 1 gives the wax cat (112) and makes it untouchable (its
    # flags' bit 3), after in its picture 0.
    path, scene = worlds/'atlantis-things.svo', worlds/'atlantis-7.svw'
    if not exported_since(worlds, 'atlantis', 46) or not path.exists() or not scene.exists():
        return 0
    room = things_of(path).get(7, {})
    pictures = object_pictures(scene)
    # (From 0541, atlantis-v51, the trap's and the cat's drawn by the new
    # engine: 118 listed so too; the trap's untouchable by its arrival, see
    # check_cat_picks.)
    drawn = (116, 117, 118, 119) if exported_since(worlds, 'atlantis', 51) else (116, 117, 119)
    wrong = [o for o in drawn if o not in room or room[o][0] != 1 or room[o][1] & AWAY or o not in pictures or len(pictures[o][5]) < 2 or pictures[o][5][1] == pictures[o][5][0]]
    if 118 not in drawn and (118 not in room or room[118][0] != 0 or not room[118][1] & AWAY or (118 in pictures and len(pictures[118][5]) > 1)):
        wrong.append(118)
    picked = answer_effects(path).get((7, 119, PICK_UP, 1, 0))
    if wrong or not picked or picked[0] != 0 or not picked[1] & 8 or not any(o[1] == 112 and o[3] == 1 for o in picked[2]):
        raise SystemExit(f'FAIL: Fate of Atlantis\'s room 7\'s cat figurines not drawn as its entry draws them, or 119 not gone once picked up: {wrong} {picked} '
                         '(export atlantis again: tools/export_worlds.py)')
    return 4


def check_cat_picks(worlds):
    # (From 0541) Fate of Atlantis's room 7's trap's and cat's figurines,
    # drawn by the new engine (209 and 210, kWorldKeptDraws), wherever its
    # export is 0541's (atlantis-v51), as room 7's entry and local scripts
    # 216 and 206 have them (read with descumm): each figurine's Look and Pick
    # up (from its picture 1) answered at each value of 210, 116 to 119; Pick
    # up the wax cat (112) given only on the one 210 names, Look there its
    # own line more than on the others; the place arrived at with each value
    # of 209 filing that figurine (and no other) changed: untouchable.
    path = worlds/'atlantis-things.svo'
    if not exported_since(worlds, 'atlantis', 51) or not path.exists() or not (worlds/'atlantis-7.svw').exists():
        return 0
    rows = [a for a in valued_answers(path, takes=True, others=True) if a[0] == 7 and (116 <= a[1] <= 119 or a[1] == 0xFFFE)]
    by = {(a[1], a[2], a[3], a[5]): a for a in rows if a[4] == 0}
    wrong = []
    for s in range(116, 120):
        own = by.get((s, LOOK, 1, s))
        for v in range(116, 120):
            pick, look = by.get((s, PICK_UP, 1, v)), by.get((s, LOOK, 1, v))
            if not pick or any(o[1] == 112 and o[3] == 1 for o in pick[11]) != (s == v):
                wrong.append((s, v, 'pick'))
            if not look or not own or (v != s and look[10] >= own[10]):
                wrong.append((s, v, 'look'))
        arrived = by.get((0xFFFE, 1, 0, s))
        if not arrived or sorted(o[1] for o in arrived[11] if 116 <= o[1] <= 119) != [s]:
            wrong.append((s, 'arrival', arrived and arrived[11]))
    if wrong:
        raise SystemExit(f'FAIL: Fate of Atlantis\'s room 7\'s trap\'s and cat\'s figurines not answered by the ones drawn as its scripts have them: {wrong} '
                         '(export atlantis again: tools/export_worlds.py)')
    return len(rows)


# (From 0570 the talks file's versions, as common/scummverse_talks_engine.h
# has them (Talks::kSharesVersion, kNewestVersion): a step's share after its
# money from SVQ_SHARES; none newer than SVQ_NEWEST read. "SVQ8", stacked
# after 0508's "SVQ7" (its waits).)
SVQ_SHARES = 8
SVQ_NEWEST = SVQ_SHARES


def talk_steps(path, room, obj, kind, taken=False, ways=None, moneys=None, goes=None):
    """(From 0373) A talks file's ("SVQ2" to "SVQ4", see
    common/scummverse_talks.h; from 0462 "SVQ5" and "SVQ6" too; from 0508 "SVQ7"; from 0570
    "SVQ8", a step's share after its money) talk of that place, thing and verb kind: the
    value it reads and its steps (openings' and choices'), each its leaves
    (variable, value) and the things it gives (room, object); None, none.
    (From 0375 with `taken`, each step the things it takes too, third.)
    (From 0468 with `ways` a list: its ways of beginning's money, (from, to),
    then each choice's text (bytes), appended to it. From 0507 with `moneys` a
    list: each step's money, appended to it, as its steps are. From 0660 with
    `goes` a list: each step's room it goes to (0 none), likewise.)"""
    data = path.read_bytes() if path.exists() else b''
    if data[:2] == b'\x1f\x8b':
        data = gzip.decompress(data)
    if data[:3] != b'SVQ' or not data[3:4].isdigit() or not 2 <= int(data[3:4]) <= SVQ_NEWEST:  # (from 0462 0421's and 0462's too; from 0508 its waits'; from 0570 up to the newest known)
        return None
    version, p = int(data[3:4]), 10
    moneyed, gone = [], []

    def text(p):
        return p + 1 + data[p]
    for _ in range(3):
        p = text(p)

    def step(p):
        count, p = data[p], p + 1
        for _ in range(count):
            p = text(p + 5)  # (speaker, costume, colour; its text)
        count, p = data[p], p + 1
        leaves = [struct.unpack_from('<Hi', data, p + 6 * k) for k in range(count)]
        money = struct.unpack_from('<i', data, p + 6 * count)[0]
        p += 6 * count + 4 + (1 if version >= SVQ_SHARES else 0)  # (and its money; from 0570 its share)
        count, p, given = data[p], p + 1, []
        for _ in range(count):
            given.append(struct.unpack_from('<HH', data, p))
            p = text(p + 4)
        took = list(struct.unpack_from(f'<{data[p]}H', data, p + 1))
        p += 1 + 2 * data[p]  # (taken)
        p += 1 + 3 * data[p]  # (pictures)
        gone.append(struct.unpack_from('<H', data, p + 2)[0])
        p += 2 + 7  # (its next menu, its way: from 0660 its room, first)
        if version >= 4:
            p += 1 + 3 * data[p]  # (touches)
        if version >= 5:
            p += 1 + 6 * data[p]  # (from 0462 0421's things of other places)
        moneyed.append(money)
        return p, ((leaves, given, took) if taken else (leaves, given))
    talks, p = data[p], p + 1
    for _ in range(talks):
        troom, tobj, tkind, _costume, reads = struct.unpack_from('<HHBHH', data, p)
        p += 9
        also, p = data[p], p + 1
        p += 2 * also
        menus, openings = struct.unpack_from('<HB', data, p)
        p += 3
        steps, found = [], []
        moneyed.clear()
        gone.clear()
        for _ in range(openings):
            found.append(struct.unpack_from('<ii', data, p + 2 + 2 * also))
            p, st = step(p + 2 + 2 * also + 8)
            steps.append(st)
        for _ in range(menus):
            p += 2 if version >= 7 else 0  # (from 0508 the costume a wait waits on)
            choices, p = data[p], p + 1
            for _ in range(choices):
                found.append(data[p + 3:text(p + 2)])
                p, st = step(text(p + 2) + (1 if version >= 6 else 0))  # (from 0462 a choice's page)
                steps.append(st)
        if (troom, tobj, tkind) == (room, obj, kind):
            if ways is not None:
                ways.extend(found)
            if moneys is not None:
                moneys.extend(moneyed)
            if goes is not None:
                goes.extend(gone)
            return reads, steps
    return None


def check_shop_paid(worlds):
    # (From 0507) Monkey Island's shop's door (room 30, 401: Walk), wherever
    # its export is 0507's (monkey-v46): its talk filed, read by the sword
    # carried (kWorldCarriedValue + 14) and the shovel too (+ 15); a step
    # paying 100 that leaves bit 98 set, one paying 75 that leaves 99; and
    # Captain Smirk's (room 43, 592: Open), read by bit 106, a step paying
    # 30 that leaves bit 107 set, as room 30's local scripts 204 and 211 and
    # global script 57 have them, read with descumm. Before, neither was.
    talks = worlds/'monkey-talks.svq'
    if not exported_since(worlds, 'monkey', 46) or not talks.exists() or not (worlds/'monkey-30.svw').exists():
        return 0
    ways, moneys = [], []
    found = talk_steps(talks, 30, 401, 1, ways=ways, moneys=moneys)
    if not found:
        raise SystemExit('FAIL: Monkey Island\'s shop\'s door\'s talk (room 30) not filed (export monkey again: tools/export_worlds.py)')
    reads, steps = found
    swords = [m for (leaves, _), m in zip(steps, moneys) if dict(leaves).get(0x8000 + 98) == 1]
    shovels = [m for (leaves, _), m in zip(steps, moneys) if dict(leaves).get(0x8000 + 99) == 1]
    if reads != 0x6800 + 14 or not swords or set(swords) != {-100} or not shovels or set(shovels) != {-75}:
        raise SystemExit(f'FAIL: Monkey Island\'s shop\'s door\'s talk not as room 30\'s local scripts 204 and 211 play it (reads {reads}, sword paid {sorted(set(swords))}, '
                         f'shovel paid {sorted(set(shovels))}) (export monkey again: tools/export_worlds.py)')
    count = len(steps)
    if (worlds/'monkey-43.svw').exists():
        moneys = []
        found = talk_steps(talks, 43, 592, 4, moneys=moneys)
        fees = [m for (leaves, _), m in zip(found[1], moneys) if dict(leaves).get(0x8000 + 107) == 1] if found else []
        if not found or found[0] != 0x8000 + 106 or not fees or set(fees) != {-30}:
            raise SystemExit(f'FAIL: Monkey Island\'s Captain Smirk\'s talk not as global 57 plays it (filed {bool(found)}, fee paid {sorted(set(fees))}) '
                             '(export monkey again: tools/export_worlds.py)')
        count += len(found[1])
    return count


def check_circus(worlds):
    # (From 0508) Monkey Island's circus (room 51's arrival, Walk), wherever
    # its export is 0508's (monkey-v47): read by bit 71; a step leaving bit
    # 103 set (the pot given, kWorldTalkWaits' wait) and one paying 478 that
    # leaves 118 set, as room 51's local scripts 207 and 200 have them, read
    # with descumm. Before, its talk was not filed.
    talks = worlds/'monkey-talks.svq'
    if not exported_since(worlds, 'monkey', 47) or not talks.exists() or not (worlds/'monkey-51.svw').exists():
        return 0
    moneys = []
    found = talk_steps(talks, 51, 0xFFFE, 1, moneys=moneys)
    if not found:
        raise SystemExit('FAIL: Monkey Island\'s circus\'s talk (room 51) not filed (export monkey again: tools/export_worlds.py)')
    reads, steps = found
    given = [m for (leaves, _), m in zip(steps, moneys) if dict(leaves).get(0x8000 + 103) == 1]
    paid = [m for (leaves, _), m in zip(steps, moneys) if m and dict(leaves).get(0x8000 + 118) == 1] + [m for (leaves, _), m in zip(steps, moneys) if m > 0]
    if reads != 0x8000 + 71 or not given or set(m for m in paid if m) != {478}:
        raise SystemExit(f'FAIL: Monkey Island\'s circus\'s talk not as room 51\'s local scripts 207 and 200 play it (reads {reads}, the pot given {len(given)} times, paid {sorted(set(paid))}) '
                         '(export monkey again: tools/export_worlds.py)')
    return len(steps)


def check_stan_tour(worlds):
    # (From 0660) Monkey Island's Stan's tour (room 59's arrival, Walk),
    # wherever its export is 0660's (monkey-v49, provisional): read by bit 17;
    # a step leaving bit 28 set (a ship's second question); a step giving
    # the compass (800) and his card (683) that goes to the map (room 85),
    # as global script 56 has them, read with descumm. Before, room 59 had
    # no talk.
    talks = worlds/'monkey-talks.svq'
    if not exported_since(worlds, 'monkey', STAN_TOUR_VERSION) or not talks.exists() or not (worlds/'monkey-59.svw').exists():
        return 0
    goes = []
    found = talk_steps(talks, 59, 0xFFFE, 1, goes=goes)
    if not found:
        raise SystemExit('FAIL: Monkey Island\'s Stan\'s tour (room 59) not filed (export monkey again: tools/export_worlds.py)')
    reads, steps = found
    asked = [1 for leaves, _ in steps if dict(leaves).get(0x8000 + 28) == 1]
    left = [room for (_, given), room in zip(steps, goes) if {800, 683} <= {o for _, o in given}]
    if reads != 0x8000 + 17 or not asked or not left or set(left) != {85} or len(goes) != len(steps):
        raise SystemExit(f'FAIL: Monkey Island\'s Stan\'s tour not as global script 56 plays it (reads {reads}, bit 28 left by {len(asked)} steps, '
                         f'the compass and his card given by {len(left)}, going to {sorted(set(left))}) (export monkey again: tools/export_worlds.py)')
    return len(steps)


STAN_TOUR_VERSION = 49  # (from 0660; as stacked, monkey 49)


def check_officer(worlds):
    # (From 0373) The Last Crusade's officer's talk (room 140,
    # kWorldScriptTalks' seventh: kWorldScriptTalk + 6, Walk), wherever its
    # export is 0373's (indy3-v40): read by bit 1527; its fights' ends
    # filed with who opens them (115 at 1 with 107 at 1, Indy first; with
    # 108 at 1, the officer first), and pass 337 given of the template room
    # 23 by its choice 121 (1527 set), as global 108 has them, read with
    # descumm. Before, his talk was not filed.
    talks = worlds/'indy3-talks.svq'
    if not exported_since(worlds, 'indy3', 40) or not talks.exists() or not (worlds/'indy3-140.svw').exists():
        return 0
    found = talk_steps(talks, 140, 0x6C00 + 6, 1)
    if not found:
        raise SystemExit('FAIL: the Last Crusade\'s officer\'s talk (room 140) not filed (export indy3 again: tools/export_worlds.py)')
    reads, steps = found
    ends = {tuple(sorted(dict(leaves).items())) for leaves, _ in steps if dict(leaves).get(115) == 1}
    handed = [given for leaves, given in steps if (23, 337) in given and dict(leaves).get(0x8000 + 1527) == 1 and dict(leaves).get(115) == 2]
    if reads != 0x8000 + 1527 or ends != {((107, 1), (115, 1)), ((108, 1), (115, 1))} or not handed or any((r, o) == (140, 337) for _, given in steps for r, o in given):
        raise SystemExit(f'FAIL: the Last Crusade\'s officer\'s talk not as global 108 plays it (reads {reads}, fights {sorted(ends)}, pass given {len(handed)} times) '
                         '(export indy3 again: tools/export_worlds.py)')
    return len(steps)


def check_big_hat(worlds):
    # (From 0468) Monkey Island 2's woman in the big hat (room 46, 480:
    # Talk), wherever its export is 0468's (monkey2-v59): read by bit 374,
    # her leaflet (481) given of room 46 with its class kept as given
    # (kWorldClassValue + 55, 0x5000 + 55), her voyage paid for (379 set),
    # her ways of beginning by the money told apart at none, some (to 5999)
    # and 6000 on, and a choice naming the money carried by the mark (1) in
    # place of its count, as room 46's local script 209 has them, read with
    # descumm. Before, her talk was not filed.
    talks = worlds/'monkey2-talks.svq'
    if not exported_since(worlds, 'monkey2', 59) or not talks.exists():
        return 0
    ways = []
    found = talk_steps(talks, 46, 480, 10, ways=ways)
    if not found:
        raise SystemExit('FAIL: Monkey Island 2\'s woman in the big hat\'s talk (room 46) not filed (export monkey2 again: tools/export_worlds.py)')
    reads, steps = found
    money = {w for w in ways if isinstance(w, tuple)}
    named = [w for w in ways if isinstance(w, bytes) and w.count(b'\x01') == 1]
    leaflet = [given for leaves, given in steps if (46, 481) in given and dict(leaves).get(0x5000 + 55) == 1]
    paid = [leaves for leaves, _ in steps if dict(leaves).get(0x8000 + 379) == 1]
    if reads != 0x8000 + 374 or not {(0, 0), (1, 5999), (6000, -1)} <= money or not named or not leaflet or not paid:
        raise SystemExit(f'FAIL: Monkey Island 2\'s woman in the big hat\'s talk not as room 46\'s local 209 plays it (reads {reads}, money {sorted(money)}, '
                         f'choices naming it {len(named)}, leaflet given {len(leaflet)} times, voyage paid {len(paid)} times) (export monkey2 again: tools/export_worlds.py)')
    return len(steps)


def answer_others(path):
    """(From 0479) A things file's answers ("SVO9" and on) as
    {(room, object, verb kind, the picture played from, the thing with it):
    [(place, object, value) of each of its others]}, read as answer_keys
    reads them; none from an older file."""
    data = path.read_bytes() if path.exists() else b''
    if data[:2] == b'\x1f\x8b':
        data = gzip.decompress(data)
    if data[:4] not in (b'SVO9', b'SVOA', b'SVOB', b'SVOC', b'SVOD'):
        return {}
    p = 6
    for _ in range(struct.unpack_from('<H', data, 4)[0]):
        p += 4 + 5 * struct.unpack_from('<H', data, p + 2)[0]
    count, p, found = struct.unpack_from('<H', data, p)[0], p + 2, {}
    for _ in range(count):
        key = struct.unpack_from('<HHBBH', data, p)
        p += 10
        found[key] = [struct.unpack_from('<HHH', data, p + 1 + 6 * k) for k in range(data[p])]
        p += 1 + 6 * data[p]
        lines, p = data[p], p + 1
        for _ in range(lines):
            speaker, p = data[p], p + 1
            p += (2 if speaker not in (0, 255) else 0) + (1 if speaker else 0)
            p += 1 + data[p]
    return found


def check_great_tree(worlds):
    # (From 0479) Monkey Island 2's great tree (room 60; kWorldClimbs),
    # wherever its export is 0479's (monkey2-v60): the broken oar (690),
    # carried late (kWorldLateCarried), given to the woodsmith (room 15, his
    # costume 25) gives the reinforced oar (692), as room 15's local script
    # 201 has it, read with descumm; the climb itself the export checks
    # against room 60's scripts (tools/export_worlds.py fails otherwise).
    # Before, neither oar was ever carried, and room 61 was reached by no way.
    things = worlds/'monkey2-things.svo'
    if not exported_since(worlds, 'monkey2', 60) or not things.exists():
        return 0
    answers = answer_others(things)
    smith = [others for (room, obj, kind, _, with_), others in answers.items() if room == 15 and obj == 0x8000 + 25 and kind == 9 and with_ == 690]
    given = [others for others in smith if any(o[1] == 692 and o[2] == 256 for o in others)]
    if not smith or not given:
        raise SystemExit(f'FAIL: Monkey Island 2\'s broken oar given to the woodsmith not as room 15\'s local 201 answers it ({len(smith)} answers, {len(given)} giving the reinforced oar) (export monkey2 again: tools/export_worlds.py)')
    return len(given)


def check_bar_stool(worlds):
    # (From 0484) Monkey Island 2's bar (room 39) and pieces of the map,
    # wherever its export is 0484's (monkey2-v61), as its scripts have them
    # (read with descumm): the stool (422) used while the bartender waits,
    # by what the mug holds (458): grog (2), the contest lost, the one played
    # on the beach (room 37), 458 at 2 still; nothing (0) or a coloured drink
    # (3), his grog poured again, the bar still, 458 at 2; near-grog (1), won,
    # bit 33; with the mug carried the same, and every way the mug is taken
    # from the one played, put back on the bar (kWorldRowCarries). The
    # skeleton's piece (room 40, 424) picked up adds one to 532 at each
    # count (kWorldKeptCounts: global script 109), and its Use carried
    # says a line at each count of 1 to 4 (global 157). Before, the stool said
    # its one line, and each piece's first line whatever was had.
    things = worlds/'monkey2-things.svo'
    if not exported_since(worlds, 'monkey2', 61) or not things.exists():
        return 0
    answers = valued_answers(things, takes=True)
    stool = {a[5]: a for a in answers if a[:5] == (39, 422, 8, 0, 0) and not a[9]}
    # (With the mug carried, 0x6000 + 391 its `need`: the same, the mug
    # taken and put back on the bar, at each.)
    held = {a[5]: a for a in answers if a[:5] == (39, 422, 8, 0, 0) and a[9] == 0x6000 + 391}
    want = {2: 37, 0: 0, 3: 0, 1: 0}
    if any(x not in stool or stool[x][6] != goes for x, goes in want.items()):
        raise SystemExit(f'FAIL: Monkey Island 2\'s bar stool not by what the mug holds as room 39\'s local 206 plays it ({sorted((x, a[6], a[7]) for x, a in stool.items())}) (export monkey2 again: tools/export_worlds.py)')
    if stool[0][7].get(458) != 2 or stool[3][7].get(458) != 2 or stool[1][7].get(0x8000 + 33) != 1 or 458 in stool[2][7]:
        raise SystemExit(f'FAIL: Monkey Island 2\'s bar stool not leaving the mug as room 39\'s local 206 leaves it ({sorted((x, a[7]) for x, a in stool.items())}) (export monkey2 again: tools/export_worlds.py)')
    if any(x not in held or held[x][6] != goes or held[x][7] != stool[x][7] or 391 not in held[x][8] or 391 not in stool[x][8] for x, goes in want.items()):
        raise SystemExit(f'FAIL: Monkey Island 2\'s bar stool with the mug carried not as room 39\'s local 206 plays it ({sorted((x, a[6], a[7], a[8]) for x, a in held.items())}) (export monkey2 again: tools/export_worlds.py)')
    picked = [a for a in answers if a[:5] == (40, 424, 3, 0, 0) and a[5] < 4]
    used = [a for a in answers if a[:5] == (40, 424, 8, 1, 0) and 1 <= a[5] <= 4 and a[10] >= 1]
    if len(picked) != 4 or any(a[7].get(532) != 1 for a in picked) or len(used) != 4:
        raise SystemExit(f'FAIL: Monkey Island 2\'s skeleton\'s piece not counted as global 109 counts it ({len(picked)} picked up, {len(used)} used by the count) (export monkey2 again: tools/export_worlds.py)')
    return len(stool) + len(held) + len(picked) + len(used)


def check_crate(worlds):
    # (From 0528) Monkey Island 2's swamp (room 20), wherever its export is
    # 0528's (monkey2-v62), as its scripts have it: the crate's (210) Use,
    # with bit 259 (Wally taken: the crate shown) as without it, the voyage
    # to LeChuck's fortress (room 70), from its picture 1 (shut) and 0; its
    # Open from 1 and its Close from 2 (opened) filed with the value too
    # (going nowhere).
    things = worlds/'monkey2-things.svo'
    if not exported_since(worlds, 'monkey2', 62) or not things.exists():
        return 0
    crate = [a for a in valued_answers(things) if a[:2] == (20, 210) and not a[4]]
    used = {(a[3], a[5]): a[6] for a in crate if a[2] == 8}
    opened = [a for a in crate if a[2] == 4 and a[3] == 1]
    closed = [a for a in crate if a[2] == 5 and a[3] == 2]
    if used.get((1, 1)) != 70 or any(goes != 70 for goes in used.values()) or not opened or any(a[6] for a in opened) or not closed or any(a[6] for a in closed):
        raise SystemExit(f'FAIL: Monkey Island 2\'s swamp\'s crate not used as room 20\'s scripts play it ({sorted(used.items())}, {len(opened)} opened, {len(closed)} closed) (export monkey2 again: tools/export_worlds.py)')
    return len(crate)


def check_fortress(worlds):
    # (From 0529) Monkey Island 2's LeChuck's fortress (room 73), wherever its
    # export is 0529's (monkey2-v63), as its scripts have it: the huge door's
    # (750) and the doggie door's (752) walks read by the doggie door's
    # picture (0x7000 + 752), open (1) the way to room 74, shut nowhere. (The
    # doggie door's own walk reads its own picture: only from that picture.)
    things = worlds/'monkey2-things.svo'
    if not exported_since(worlds, 'monkey2', 63) or not things.exists():
        return 0
    walks = [a for a in valued_answers(things) if a[0] == 73 and a[1] in (750, 752) and a[2] == 1 and not a[4] and (a[1] != 752 or a[3] == a[5])]
    open_ = [a for a in walks if a[5] == 1]
    if {a[1] for a in open_} != {750, 752} or any(a[6] != 74 for a in open_) or any(a[6] == 74 for a in walks if a[5] == 0):
        raise SystemExit(f'FAIL: Monkey Island 2\'s fortress doors not walked through as room 73\'s scripts play them ({sorted((a[1], a[3], a[5], a[6]) for a in walks)}) (export monkey2 again: tools/export_worlds.py)')
    return len(walks)


def valued_answers(path, takes=False, marks=None, others=False):
    """(From 0374) A things file's answers played with a value kept ("SVOB"
    and "SVOC", see common/scummverse_panel.h, read past all before them as
    Panel::parseThings reads them): a list of (room, object, verb kind, the
    picture played from, the thing with it, the value read, the place it
    goes to (0: none), {variable: value it leaves}); none from an older
    file. Their lines are counted, not read. (From 0377 `takes`: each with
    the things it takes from the one played too, a list in the order filed:
    an other's byte 128 alone; from 0386 then its `need` and how many lines
    it says. From 0502 "SVOD" too, SVOC wide: an answer's marks and sets by
    the marks a u16 each, the value read a u32 key, its marks from bit 16;
    see PanelBridge::valueKey; `marks`, a list: its count of marks appended.
    From 0512 `others`: each with every other it files last, a
    list of (place, object, picture, byte).)"""
    data = path.read_bytes() if path.exists() else b''
    if data[:2] == b'\x1f\x8b':
        data = gzip.decompress(data)
    if data[:4] not in (b'SVOB', b'SVOC', b'SVOD'):
        return []
    wide = data[:4] == b'SVOD'
    twelfth = data[:4] in (b'SVOC', b'SVOD')
    at = [4]
    taken = []
    seen = []

    def take(fmt):
        v = struct.unpack_from(fmt, data, at[0])
        at[0] += struct.calcsize(fmt)
        return v if len(v) > 1 else v[0]

    def skip(n):
        at[0] += n

    def text():
        skip(1 + data[at[0]])

    def effect():
        take('<BB')  # (its picture after, flags)
        goes = 0
        taken.clear()
        seen.clear()
        for _ in range(take('<B')):
            room, _obj, _picture = take('<HHB')
            seen.append((room, _obj, _picture, data[at[0]]))
            if data[at[0]] == 128:
                take('<B')
                taken.append(_obj)
                continue
            if data[at[0]] in (32, 64):
                goes = room if take('<B') == 32 else goes
                continue
            take('<B')
        lines = take('<B')
        for _ in range(lines):
            speaker = take('<B')
            if speaker not in (0, 255):
                take('<H')
            if speaker:
                take('<B')
            text()
        return goes, lines
    for _ in range(take('<H')):
        take('<H')
        skip(5 * take('<H'))
    for _ in range(take('<H')):
        take('<HHBBH')
        effect()
    skip(7 * take('<H'))  # (the parents)
    take('<HHB')
    skip(2 * take('<H'))  # (the main power and the places dark)
    for _ in range(take('<B')):  # (the close-ups)
        take('<HHHHH')
        for _ in range(take('<B')):
            take('<HB')
            text()
        skip(take('<B'))
        take('<B'); text(); take('<B'); text()
        take('<B')
        turns = take('<B')
        skip(turns * 13)
        take('<HH')
        for _ in range(take('<B')):
            take('<HB')
            text()
            skip(turns)
        skip(4 * take('<B'))
        if take('<H'):
            take('<HBHHHBB')
            for _ in range(take('<B')):
                take('<HHB')
                text()
            take('<BBB')
            text()
    count = take('<B')  # (the marks)
    skip(count)
    if marks is not None:
        marks.append(count)
    for _ in range(take('<H')):
        take('<HHBBHHH' if wide else '<HHBBHHB')
        take('<B')
        skip(5 * take('<B'))
        take('<H' if wide else '<B')
        text()
    for _ in range(take('<H')):  # (the icons)
        take('<H')
        text()
        w, h = take('<HH')
        skip(4 * w * h)
    found = []
    for _ in range(take('<H')):
        room, obj, kind, frm, with_, need, value = take('<HHBBHHI' if wide else '<HHBBHHH')
        goes, lines = effect()
        leaves = dict(take('<HH') for _ in range(take('<B')))
        for _ in range(take('<B')):
            _lo, _hi, _room, step, _picture, _touch = take('<HHHHBB')
            if twelfth and not step:
                take('<HH')
                text()
        found.append((room, obj, kind, frm, with_, value, goes, leaves) + ((list(taken), need, lines) if takes else ()) + ((list(seen),) if others else ()))
    if at[0] != len(data):
        raise SystemExit(f'FAIL: {path.name}: {len(data) - at[0]} bytes left over past its answers with a value kept')
    return found


def check_formats(worlds):
    """(From 0502) Each things file's layout as its marks need it: "SVOD"
    (wide, see PanelBridge::valueKey) only where it has more marks than
    kMostMarksNarrow (8), at most kMostMarks (16); else as before, at most 8,
    each value key in a u16. Each read whole (valued_answers: no byte left
    over) and each wide key's marks only of its file's. The count of files
    so read."""
    checked = 0
    for path in sorted(worlds.glob('*-things.svo')):
        data = path.read_bytes()
        if data[:2] == b'\x1f\x8b':
            data = gzip.decompress(data)
        if data[:4] not in (b'SVOB', b'SVOC', b'SVOD'):
            continue
        marks = []
        answers = valued_answers(path, marks=marks)
        wide = data[:4] == b'SVOD'
        if wide != (marks[0] > 8) or marks[0] > 16:
            raise SystemExit(f'FAIL: {path.name}: {data[:4].decode()} with {marks[0]} marks (SVOD only past 8, at most 16; common/scummverse_panel.h)')
        bad = [a for a in answers if (a[5] >> 16 >> marks[0] if wide else a[5] >> 16)]
        if bad:
            raise SystemExit(f'FAIL: {path.name}: {len(bad)} keys of an answer with a value kept past its marks (PanelBridge::valueKey)')
        checked += 1
    return checked


def check_henry(worlds):
    # (From 0374) The Last Crusade's cells (rooms 164 to 166, of the template
    # room 33; their corridors 131 to 129), wherever its export is 0374's
    # (indy3-v41), as rooms 33's and 21's scripts and global 116 have them
    # (read with descumm): each cell's door locked by bit 1437 + its number,
    # the key (359) used with either side setting it at 0 and clearing it at
    # 1, Open refused with a line at 0; each cell's door walked out of from
    # its picture 1 into its corridor, in Henry's cell (181, the cell's own
    # room) leaving Henry found (bit 1487), the guards' passes let go (1451
    # to 1455 and 1457 cleared) and the knock-outs at 4 (182, as global 74
    # adds 183), in another's none of that; Henry's cell never left by an
    # answer (the new engine draws it). Before, none of them was filed.
    things = worlds/'indy3-things.svo'
    if not exported_since(worlds, 'indy3', 41) or not things.exists() or not all((worlds/f'indy3-{room}.svw').exists() for room in (164, 165, 166)):
        return 0
    answers = valued_answers(things)
    by = {(room, obj, kind, frm, with_, value): (goes, leaves) for room, obj, kind, frm, with_, value, goes, leaves in answers}
    found = 0x8000 + 1487
    passes = {0x8000 + b: 0 for b in (1451, 1452, 1453, 1454, 1455, 1457)}
    for n, (cell, corridor) in enumerate(((164, 131), (165, 130), (166, 129))):
        bit = 0x8000 + 1437 + n
        for room, door in ((cell, 500), (corridor, 311)):
            turned = [by.get((room, door, 8, frm, 359, value), (0, {}))[1].get(bit) for frm in (0, 1) for value in (0, 1)]
            refused = [k for k in by if k[:3] == (room, door, OPEN) and k[5] == 0 and not k[4]]
            if turned != [1, 0, 1, 0] or not refused or any(bit in by[k][1] for k in refused):
                raise SystemExit(f'FAIL: the Last Crusade\'s cell {cell}: door {door} of room {room} not locked as its script locks it (the key leaves {turned}) '
                                 '(export indy3 again: tools/export_worlds.py)')
        for value in (0, 164, 165, 166):
            goes, leaves = by.get((cell, 500, 1, 1, 0, value), (None, {}))
            want = {**passes, found: 1, 182: 4} if value == cell else {}
            if goes != corridor or leaves != want:
                raise SystemExit(f'FAIL: the Last Crusade\'s cell {cell} left with Henry\'s at {value}: to {goes}, leaving {leaves} '
                                 '(export indy3 again: tools/export_worlds.py)')
    butler = talk_steps(worlds/'indy3-talks.svq', 22, 0xFFFE, 1)
    if any(181 in leaves for *_, leaves in answers) or (butler and any(var == 181 for leaves, _ in butler[1] for var, _ in leaves)):
        raise SystemExit('FAIL: the Last Crusade\'s Henry\'s cell (181) left by an answer or the butler\'s talk, not drawn by the new engine (export indy3 again: tools/export_worlds.py)')
    return len(answers)


def check_alarm(worlds):
    # (From 0375) The Last Crusade's alarm by Henry's cell (room 31's 467,
    # its class 10 kept as kWorldClassValue + 34: 0 armed, as its game starts
    # it), wherever its export is 0375's (indy3-v42), as room 31's 466 has it
    # (read with descumm): a pass (337, 520) used with 466 while it is
    # stamped or signed (its class 10: kWorldClassValue + 26, + 23, the
    # row's second value) and the alarm armed lets it go (467 given class 10)
    # and takes the pass's class 10; otherwise it leaves neither; 466's and
    # 467's Look filed at both. Before, none of them was filed by it.
    things = worlds/'indy3-things.svo'
    if not exported_since(worlds, 'indy3', 42) or not things.exists() or not (worlds/'indy3-31.svw').exists():
        return 0
    alarm = 0x5000 + 34
    by = {}
    for room, obj, kind, frm, with_, value, goes, leaves in valued_answers(things):
        if room == 31:
            by.setdefault((obj, kind, with_, value), []).append(leaves)
    for obj in (466, 467):
        if not by.get((obj, 2, 0, 0)) or not by.get((obj, 2, 0, 1)):
            raise SystemExit(f'FAIL: the Last Crusade\'s room 31\'s {obj} looked at not filed by its alarm (export indy3 again: tools/export_worlds.py)')
    played = 0
    for pass_, own in ((337, 0x5000 + 26), (520, 0x5000 + 27)):
        for value, want in ((0, {}), (1, {}), (256, {own: 0, alarm: 1}), (257, {})):
            found = by.get((466, 8, pass_, value))
            if not found or any(leaves != want for leaves in found):
                raise SystemExit(f'FAIL: the Last Crusade\'s alarm\'s 466 used with {pass_} at {value:#x}: leaves {found}, not {want} as room 31\'s 466 has it '
                                 '(export indy3 again: tools/export_worlds.py)')
            played += len(found)
    return played


def check_cockpit(worlds, controls=False):
    """(From 0574) The Last Crusade's cockpit's clock file ("SVK1", see
    WorldCatalog::worldCockpitParse): six waits of 180, 600, 480, 420, 300
    and 240 ticks, late from the fourth, each with a line or more (a speaker
    of 0 or 1, printable), boarding at its end; room 36's 537 walked to at
    + 129 nought filed to room 37 (+ 129 left at one), at one going nowhere.
    Its lines are counted, not printed. From 0575 (`controls`: an export of
    indy3-v63 or later) "SVK2": then its start's two lines (its engine dead
    for good, its flight), each the one played's."""
    path = worlds / 'indy3-cockpit.svd'
    if not path.exists():
        raise SystemExit('FAIL: the Last Crusade\'s cockpit\'s clock not exported (indy3-cockpit.svd)')
    data = path.read_bytes()
    if data[:2] == b'\x1f\x8b':
        data = gzip.decompress(data)
    if data[:4] != (b'SVK2' if controls else b'SVK1') or data[4] != 6:
        raise SystemExit('FAIL: indy3-cockpit.svd: not a cockpit\'s clock of six waits')
    at, waits = 5, []
    for k in range(6):
        ticks, late, lines = struct.unpack_from('<HBB', data, at)
        at += 4
        if not 1 <= lines <= 4:
            raise SystemExit(f'FAIL: indy3-cockpit.svd: wait {k} with {lines} lines')
        for _ in range(lines):
            speaker, _color, length = data[at], data[at + 1], data[at + 2]
            text = data[at + 3:at + 3 + length]
            if speaker not in (0, 1) or not length or any(c < 32 or c > 126 for c in text):
                raise SystemExit(f'FAIL: indy3-cockpit.svd: a line of wait {k} not one said')
            at += 3 + length
        waits.append((ticks, late))
    if waits != [(180, 0), (600, 0), (480, 0), (420, 1), (300, 1), (240, 1)] or at >= len(data) or data[at] != 1:
        raise SystemExit(f'FAIL: indy3-cockpit.svd: its waits {waits} not as its scripts have them, or not boarding')
    at += 1
    if controls:
        if at >= len(data) or data[at] != 2:
            raise SystemExit('FAIL: indy3-cockpit.svd: not its start\'s two lines')
        at += 1
        for k in range(2):
            speaker, length = data[at], data[at + 2]
            text = data[at + 3:at + 3 + length]
            if speaker != 0 or not length or len(text) != length or any(c < 32 or c > 126 for c in text):
                raise SystemExit(f'FAIL: indy3-cockpit.svd: its start\'s line {k} not one the one played says')
            at += 3 + length
    if at != len(data):
        raise SystemExit('FAIL: indy3-cockpit.svd: not whole')
    walks = [a for a in valued_answers(worlds / 'indy3-things.svo') if a[:3] == (36, 537, 1)]
    once = 0x5000 + 129
    toCockpit = [a for a in walks if a[5] == 0 and a[6] == 37 and a[7] == {once: 1}]
    after = [a for a in walks if a[5] == 1 and a[6] == 0 and not a[7]]
    if len(walks) != 4 or len(toCockpit) != 2 or len(after) != 2:
        raise SystemExit(f'FAIL: room 36\'s 537 walked to not filed to the cockpit once: {walks}')
    print('PASS: the Last Crusade\'s cockpit (its clock\'s six waits, late from the fourth, the boarding; 537 to room 37 once' +
          ('; its start\'s two lines' if controls else '') + ')')


def check_marks(worlds):
    # (From 0570) The Last Crusade's marks a money (246, kWorldMoneys),
    # wherever its export is 0570's (indy3-v60), as its scripts give them
    # (read with descumm): room 142's 350 looked at from its picture 0 with
    # bit 1492 clear files 50 marks and 1492 set, at 1492 set nothing; room
    # 164's 513 opened while its class 6 (kWorldClassValue + 133) is clear
    # files 75 marks and the class, at it set nothing; room 147's 350 gives
    # no marks (its key, 357). Before, none of them was filed with marks.
    things = worlds/'indy3-things.svo'
    if not exported_since(worlds, 'indy3', 60) or not things.exists():
        return 0
    drawer, lid = 0x8000 + 1492, 0x5000 + 133
    by = {}
    for room, obj, kind, frm, with_, value, goes, leaves in valued_answers(things):
        if (room, obj) in ((142, 350), (164, 513), (147, 350)):
            by.setdefault((room, obj, kind, frm, value), []).append(leaves)
    want = {(142, 350, 2, 0, 0): {drawer: 1, 246: 50}, (142, 350, 2, 0, 1): {}, (164, 513, 4, 0, 0): {lid: 1, 246: 75}, (164, 513, 4, 0, 1): {}}
    played = 0
    for key, leaves in want.items():
        found = by.get(key)
        if not found or any(f != leaves for f in found):
            raise SystemExit(f'FAIL: the Last Crusade\'s marks: room {key[0]}\'s {key[1]} (verb {key[2]}, picture {key[3]}, at {key[4]}) leaves {found}, not {leaves} as its script has it '
                             '(export indy3 again: tools/export_worlds.py)')
        played += len(found)
    if any(246 in leaves for (room, *_), found in by.items() if room == 147 for leaves in found):
        raise SystemExit('FAIL: the Last Crusade\'s marks: room 147\'s 350 files marks (only room 142\'s does)')
    return played


def check_captor(worlds):
    # (From 0375) The Last Crusade's talk of the one who catches Indy and
    # Henry (global 104, over room 31: kWorldScriptTalks' eighth,
    # kWorldScriptTalk + 7, Walk), wherever its export is 0375's
    # (indy3-v42), as global 104 plays it (read with descumm): reading
    # nothing; its ends 115 at 1 (the fight, taking nothing) and 2 (talked
    # past: each step so takes the diary, 68, but the old book shown, 136,
    # which takes that alone). Before, it was not filed.
    talks = worlds/'indy3-talks.svq'
    if not exported_since(worlds, 'indy3', 42) or not talks.exists() or not (worlds/'indy3-31.svw').exists():
        return 0
    ways = []
    found = talk_steps(talks, 31, 0x6C00 + 7, 1, taken=True, ways=ways)
    if not found:
        raise SystemExit('FAIL: the Last Crusade\'s captor\'s talk (room 31) not filed (export indy3 again: tools/export_worlds.py)')
    reads, steps = found
    # (From 0570, v60, its ways of beginning one by each band of the marks
    # carried (none, some): each band's ends as before.)
    bands = max(1, sum(1 for w in ways if isinstance(w, tuple)))
    ends = [(dict(leaves).get(115), sorted(took)) for leaves, _, took in steps if dict(leaves).get(115)]
    fights = [took for end, took in ends if end == 1]
    past = [took for end, took in ends if end == 2]
    if reads or fights != [[]] * bands or not past or any(took not in ([68], [136]) for took in past) or past.count([136]) != bands or len(past) < 5 * bands:
        raise SystemExit(f'FAIL: the Last Crusade\'s captor\'s talk not as global 104 plays it (reads {reads}, ends {ends}) (export indy3 again: tools/export_worlds.py)')
    return len(steps)


def check_capture(worlds):
    # (From 0376) The Last Crusade's capture (kWorldDoorCatches,
    # kWorldCaptures), wherever its export is 0376's (indy3-v43): its
    # captor's talk (global 104 over room 31) filed with its ends as global
    # 85 reads them, 115 at 2 (talked past: the capture, which its export
    # checks against 85, failing tools/export_worlds.py otherwise) and at 1
    # (the fight: a catch lost here, back in the cell); the capture's place
    # (room 25) and Henry's cells with their corridors exported. Before, his
    # cell's door left with the alarm armed began nothing.
    talks = worlds/'indy3-talks.svq'
    if not exported_since(worlds, 'indy3', 43) or not talks.exists() or not all((worlds/f'indy3-{room}.svw').exists() for room in (31, 25, 164, 131)):
        return 0
    found = talk_steps(talks, 31, 0x6C00 + 7, 1, taken=True)
    if not found:
        raise SystemExit('FAIL: the Last Crusade\'s captor\'s talk (room 31) not filed (export indy3 again: tools/export_worlds.py)')
    reads, steps = found
    ends = sorted(set(dict(leaves).get(115) for leaves, _, _ in steps if dict(leaves).get(115)))
    if reads or ends != [1, 2]:
        raise SystemExit(f'FAIL: the Last Crusade\'s captor\'s talk without the capture\'s end (115 at 2) and the fight\'s (1) (reads {reads}, ends {ends}) (export indy3 again: tools/export_worlds.py)')
    return sum(1 for leaves, _, _ in steps if dict(leaves).get(115) == 2)


def check_tied(worlds):
    # (From 0377) The Last Crusade's room 25 after the capture (kWorldTieds,
    # kWorldDoorLocks, kWorldRowCarries), wherever its export is 0377's
    # (indy3-v44), as room 25's scripts have them (read with descumm): its
    # door (361) opened by Open while it is without class 6 (its lock,
    # kWorldClassValue + 35, at 0), refused with a line while it has it (at
    # 1, as the capture leaves it), leaving the lock alone either way; its
    # fireplace (363) walked into while its back (364) is open, at bit 1487
    # (Henry found) and from either picture, out to room 77, at 1 taking
    # each of the eight things the capture takes (403, 405, 406, 337, 520,
    # 402, 359, 357, in that order) and leaving the outfit (180) at Indy's
    # own (kept 0), at 0 taking and leaving nothing. Room 25 tied up itself is
    # checked by its export against its scripts (failing
    # tools/export_worlds.py otherwise). Before, none of them was filed, and
    # an answer took nothing from the one played.
    things = worlds/'indy3-things.svo'
    if not exported_since(worlds, 'indy3', 44) or not things.exists() or not all((worlds/f'indy3-{room}.svw').exists() for room in (25, 77)):
        return 0
    lock, found = 0x5000 + 35, 0x8000 + 1487
    stripped = [403, 405, 406, 337, 520, 402, 359, 357]
    by = {}
    tied, said = {}, 0
    for room, obj, kind, frm, with_, value, goes, leaves, took, need, lines in valued_answers(things, takes=True):
        if room == 25 and need == 0x7FE0:
            tied[(obj, kind, frm, with_, value)] = (goes, leaves, took, lines)
        elif room == 25:
            by[(obj, kind, frm, with_, value)] = (goes, leaves, took)
    # (From 0386, its export of 0386's (indy3-v45): the lines said while tied
    # up its game's own, recorded from its scripts (kWorldTiedNeed): the suit
    # of armor (365) used, too far (0), freeing them (1), refused on Henry (2)
    # and on another thing (3), each saying a line, going nowhere and leaving
    # nothing.)
    if exported_since(worlds, 'indy3', 45):
        lines = {value: tied.get((365, 8, 0, 0, value)) for value in range(4)}
        if any(not got or got[0] or got[1] or got[2] or got[3] < 1 for got in lines.values()) or len(tied) != 4:
            raise SystemExit(f'FAIL: the Last Crusade\'s room 25 tied up: its lines not recorded from its scripts ({lines}) (export indy3 again: tools/export_worlds.py)')
        said = len(tied)
    door = {value: by.get((361, OPEN, 0, 0, value)) for value in (0, 1)}
    if any(d is None or d[0] or lock in d[1] or d[2] for d in door.values()):
        raise SystemExit(f'FAIL: the Last Crusade\'s room 25\'s door not opened by its lock as its script has it ({door}) (export indy3 again: tools/export_worlds.py)')
    played = 2
    for frm in (0, 1):
        for value, want in ((0, (77, {}, [])), (1, (77, {180: 0}, stripped))):
            got = by.get((363, 1, frm, 0, value))
            if got != want:
                raise SystemExit(f'FAIL: the Last Crusade\'s room 25\'s fireplace walked into from {frm} at {value}: {got}, not {want} as its 363 has it '
                                 '(export indy3 again: tools/export_worlds.py)')
            played += 1
    if any(took for key, (_, _, took) in by.items() if key[0] != 363):
        raise SystemExit('FAIL: the Last Crusade\'s room 25: something taken by an answer but the fireplace\'s (export indy3 again: tools/export_worlds.py)')
    return played + said


def check_room77(worlds):
    # (From 0410) The Last Crusade's room 77, out of room 25's fireplace,
    # wherever its export is 0410's (indy3-v46), as its scripts have it
    # (read with descumm): its gate's two ways (845, 846) walked, at bit 1487
    # (Henry found) 0 on to room 12, at 1 a line, going nowhere (its local
    # 201); the motorcycle (847) used and turned on, by 1487 and the diary's
    # owner (kWorldThingOwned + 68, 1 while Henry's captor has it: the value
    # read times 256), at 1487 0 a line, going nowhere, at 1 to room 35 with
    # the diary not taken and to room 185 (the road's template room 72) with
    # it taken; none of them taking or leaving anything. And Henry's
    # captor's talk (global 104) leaving the diary's owner at 1 at each step
    # taking the diary, at none taking the old book (136) alone. Before,
    # all three ways went through whatever, and nothing read who had the
    # diary.
    things, talks = worlds/'indy3-things.svo', worlds/'indy3-talks.svq'
    if not exported_since(worlds, 'indy3', 46) or not things.exists() or not talks.exists() or not all((worlds/f'indy3-{room}.svw').exists() for room in (77, 12, 35, 31)):
        return 0
    owned = 0x6400 + 68
    by = {}
    for room, obj, kind, frm, with_, value, goes, leaves, took, need, lines in valued_answers(things, takes=True):
        if room == 77:
            by[(obj, kind, frm, with_, value)] = (goes, sorted(leaves), took, lines > 0)
    want = {}
    for frm in (0, 1):
        for gate in (845, 846):
            want[(gate, 1, frm, 0, 0)] = (12, [], [], False)
            want[(gate, 1, frm, 0, 1)] = (0, [], [], True)
        for kind in (8, 11):  # (Use, Turn on)
            for also in (0, 1):
                want[(847, kind, frm, 0, also << 8)] = (0, [], [], True)
            # (Into room 35 its entry clears the castle's values, 116 to 189,
            # the first time (bit 1494): the pit's count, 132, kept as a count,
            # filed as it leaves it. From 0427 the zeppelin's alarm, 116, is
            # kept as well, so its clearing there is filed too.)
            want[(847, kind, frm, 0, 1)] = (35, [116, 132], [], True)
            want[(847, kind, frm, 0, 1 | 1 << 8)] = (185, [], [], True)
    if {key: (goes, sorted(leaves), took, said) for key, (goes, leaves, took, said) in by.items()} != want:
        raise SystemExit(f'FAIL: the Last Crusade\'s room 77 not as its scripts have it: {sorted(by.items())}, not {sorted(want.items())} (export indy3 again: tools/export_worlds.py)')
    steps = talk_steps(talks, 31, 0x6C00 + 7, 1, taken=True)
    if not steps:
        raise SystemExit('FAIL: the Last Crusade\'s captor\'s talk (room 31) not filed (export indy3 again: tools/export_worlds.py)')
    owners = [(sorted(took), dict(leaves).get(owned)) for leaves, _, took in steps[1] if took or owned in dict(leaves)]
    if not owners or any((took == [68]) != (left == 1) or left not in (None, 1) for took, left in owners):
        raise SystemExit(f'FAIL: the Last Crusade\'s captor\'s talk not leaving the diary\'s owner as global 104 gives it ({owners}) (export indy3 again: tools/export_worlds.py)')
    return len(by) + len(owners)


def road_shown_taken(worlds):
    """(From 0570, indy3 v60) A road guard's step's things taken as global 95
    takes them once things carried are shown to him (the show menu filled,
    842 the marks among them): none; or 519 (of class 6), taken, and his
    fight (99 and 115 at 1). Before, nothing taken."""
    shows = exported_since(worlds, 'indy3', 60)
    return lambda took, left: not took or (shows and list(took) == [519] and left.get(99) == 1 and left.get(115) == 1)


def check_checkpoint(worlds):
    # (From 0411) The Last Crusade's road to Berlin's first checkpoint (room
    # 185, an instance of the template room 72), wherever its export is
    # 0411's (indy3-v47), as its scripts have it (read with descumm): a
    # place (its scene), the motorcycle's ride with Henry along and the diary
    # taken (room 77, 847 at 1487 1 and the owner 1) going there; its
    # guard's talk (global 95, filed under kWorldScriptTalk + 9 in room 185)
    # ending only at 115 2 (talked past) or 1 (a fight), each fight's step
    # leaving at most one of 99 and 100 (who opens it), both ends there, no
    # other value left and nothing taken (from 0570, v60: but 519 shown, taken
    # in a fight: road_shown_taken). Before, no place of room 185 and
    # no talk there.
    talks, things = worlds/'indy3-talks.svq', worlds/'indy3-things.svo'
    if not exported_since(worlds, 'indy3', 47) or not talks.exists() or not things.exists() or not (worlds/'indy3-77.svw').exists():
        return 0
    if not (worlds/'indy3-185.svw').exists() or (worlds/'indy3-185.svw').stat().st_size == 0:
        raise SystemExit('FAIL: the Last Crusade\'s room 185 (the road\'s first checkpoint) not exported (export indy3 again: tools/export_worlds.py)')
    rides = {(kind, frm) for room, obj, kind, frm, with_, value, goes, *_ in valued_answers(things, takes=True) if room == 77 and obj == 847 and value == 1 | 1 << 8 and goes == 185}
    if rides != {(k, f) for k in (8, 11) for f in (0, 1)}:
        raise SystemExit(f'FAIL: the Last Crusade\'s motorcycle not ridden into room 185 with the diary taken ({sorted(rides)}) (export indy3 again: tools/export_worlds.py)')
    shown_taken = road_shown_taken(worlds)
    steps = talk_steps(talks, 185, 0x6C00 + 9, 1, taken=True)
    if not steps or steps[0]:
        raise SystemExit('FAIL: the Last Crusade\'s road guard\'s talk (room 185) not filed, or reading a value (export indy3 again: tools/export_worlds.py)')
    ends = set()
    for leaves, _gives, took in steps[1]:
        left = dict(leaves)
        bad = not shown_taken(took, left) or set(left) - {115, 99, 100} or left.get(115, 1) not in (1, 2) or (99 in left and 100 in left) or ((99 in left or 100 in left) and left.get(115) != 1) or any(left[v] != 1 for v in (99, 100) if v in left)
        if bad:
            raise SystemExit(f'FAIL: the Last Crusade\'s road guard\'s talk: a step not as global 95 ends it ({sorted(left.items())}, taking {took}) (export indy3 again: tools/export_worlds.py)')
        if 115 in left:
            ends.add(left[115])
    if ends != {1, 2}:
        raise SystemExit(f'FAIL: the Last Crusade\'s road guard\'s talk not ending both talked past and in a fight ({sorted(ends)}) (export indy3 again: tools/export_worlds.py)')
    return len(rides) + len(steps[1])


def check_checkpoints(worlds):
    # (From 0440) The Last Crusade's other checkpoints (rooms 186 to 192,
    # instances of room 72 as 185), wherever its export is 0440's
    # (indy3-v51), as its scripts have it (read with descumm): each a place
    # (its scene); its guard's talk (global 95, filed under kWorldScriptTalk
    # + 12 to 18 in its room) reading nothing, each step leaving only 115 at
    # 1 or 2 and at most one of 99 and 100 with a fight, taking nothing, each
    # ending in a fight and all but 187's and 191's talked past too; room 81,
    # where the last leads, a place. Before, none of them.
    talks = worlds/'indy3-talks.svq'
    if not exported_since(worlds, 'indy3', 51) or not talks.exists():
        return 0
    total, shown_taken = 0, road_shown_taken(worlds)
    for k, room in enumerate(range(186, 193)):
        scene = worlds/f'indy3-{room}.svw'
        if not scene.exists() or scene.stat().st_size == 0:
            raise SystemExit(f'FAIL: the Last Crusade\'s room {room} (a road checkpoint) not exported (export indy3 again: tools/export_worlds.py)')
        steps = talk_steps(talks, room, 0x6C00 + 12 + k, 1, taken=True)
        if not steps or steps[0]:
            raise SystemExit(f'FAIL: the Last Crusade\'s road guard\'s talk (room {room}) not filed, or reading a value (export indy3 again: tools/export_worlds.py)')
        ends = set()
        for leaves, _gives, took in steps[1]:
            left = dict(leaves)
            if not shown_taken(took, left) or set(left) - {115, 99, 100} or left.get(115, 1) not in (1, 2) or (99 in left and 100 in left) or ((99 in left or 100 in left) and left.get(115) != 1):
                raise SystemExit(f'FAIL: the Last Crusade\'s road guard\'s talk (room {room}): a step not as global 95 ends it ({sorted(left.items())}) (export indy3 again: tools/export_worlds.py)')
            if 115 in left:
                ends.add(left[115])
        # (From 0570, v60, 187 and 191 talked past too: by his bribe, paid
        # with the marks shown.)
        if ends != ({1} if room in (187, 191) and not exported_since(worlds, 'indy3', 60) else {1, 2}):
            raise SystemExit(f'FAIL: the Last Crusade\'s road guard\'s talk (room {room}) not ending as global 95 ends it there ({sorted(ends)}) (export indy3 again: tools/export_worlds.py)')
        total += len(steps[1])
    if not (worlds/'indy3-81.svw').exists():
        raise SystemExit('FAIL: the Last Crusade\'s room 81 not exported (export indy3 again: tools/export_worlds.py)')
    # (The zeppelin's radio, room 40's 594: its Open, Push and Pull (4, 6
    # and 7) in its picture 0 leave the alarm, 116, at 3, as its local 201
    # sets it; in its picture 1 nothing.)
    radio = {(kind, frm): dict(leaves) for room, obj, kind, frm, with_, value, goes, leaves, *_ in valued_answers(worlds/'indy3-things.svo', takes=True) if room == 40 and obj == 594}
    if radio != {(k, f): ({116: 3} if f == 0 else {}) for k in (4, 6, 7) for f in (0, 1)}:
        raise SystemExit(f'FAIL: the Last Crusade\'s radio (room 40, 594) not leaving the alarm at 3 as its local 201 does ({sorted(radio.items())}) (export indy3 again: tools/export_worlds.py)')
    return total + len(radio)


def check_bowl(worlds):
    # (From 0441) The Last Crusade's zeppelin's bowl (room 38, 582), wherever
    # its export is 0441's (indy3-v52), as its scripts have it (read with
    # descumm): a thing whose answers are filed (its Look and Pick up, lines;
    # its Use with things carried), not a door to room 36 (which its answers
    # left out); room 81, its first entry taking what is carried (checked by
    # the export itself: kWorldEntryTakes), still a place.
    things = worlds/'indy3-things.svo'
    if not exported_since(worlds, 'indy3', 52) or not things.exists():
        return 0
    bowl = {key for key in answer_keys(things) if key[:2] == (38, 582)}
    if not {(38, 582, LOOK, 0, 0), (38, 582, PICK_UP, 0, 0)} <= bowl or not any(key[2] == 8 and key[4] for key in bowl):
        raise SystemExit(f'FAIL: the Last Crusade\'s bowl (room 38, 582) not filed as a thing ({len(bowl)} answers) (export indy3 again: tools/export_worlds.py)')
    if not (worlds/'indy3-81.svw').exists():
        raise SystemExit('FAIL: the Last Crusade\'s room 81 not exported (export indy3 again: tools/export_worlds.py)')
    return len(bowl)


def check_switch(worlds):
    # (From 0442) The Last Crusade's switch between Indy and Henry (its verbs
    # 33 and 34, kWorldSwitches), wherever its export is 0442's (indy3-v53):
    # both on its panel as "New kid" verbs (kind 17), each with its rectangle
    # and its lit drawing, neither drawn in its picture (its game turns them
    # on only where it offers them; the new engine draws the one offered), at
    # one spot (256,168 of its screen, as its global 96 puts both); every
    # other verb as before (one of each kind).
    panel = worlds/'indy3-ui.svi'
    if not exported_since(worlds, 'indy3', 53) or not panel.exists():
        return 0
    data = panel.read_bytes()
    if data[:2] == b'\x1f\x8b':
        data = gzip.decompress(data)
    if data[:4] != b'SVI1':
        raise SystemExit('FAIL: the Last Crusade\'s panel not "SVI1" (export indy3 again: tools/export_worlds.py)')
    width, height, top, rows = struct.unpack_from('<4H', data, 4)
    p = 12 + 768
    picture = data[p:p + width * rows]
    p += width * rows
    verbs = {}
    kinds = []
    for _ in range(data[p] if p < len(data) else 0):
        p += 1
        kind, vid, x, y, w, h = struct.unpack_from('<BHhhHH', data, p)
        p += 11
        name_length = data[p]
        p += 1 + name_length
        lit = data[p:p + w * h]
        p += w * h - 1
        verbs[vid] = (kind, x, y, w, h, lit)
        kinds.append(kind)
    switches = [verbs.get(33), verbs.get(34)]
    if not all(v and v[0] == 17 and v[3] and v[4] for v in switches):
        raise SystemExit(f'FAIL: the Last Crusade\'s verbs 33 and 34 not on its panel as its switch (export indy3 again: tools/export_worlds.py)')
    for kind, x, y, w, h, lit in switches:
        drawn = bytes(picture[(y + r) * width + x + c] for r in range(h) for c in range(w))
        if (x, y + top) != (256, 168) or drawn == lit:
            raise SystemExit(f'FAIL: the Last Crusade\'s switch verb at {x},{y + top}, or drawn in its panel\'s picture (export indy3 again: tools/export_worlds.py)')
    if len(kinds) - 2 != len(set(kinds) - {17}) or kinds.count(17) != 2:
        raise SystemExit(f'FAIL: the Last Crusade\'s panel\'s verbs not one of each kind but its two switches ({len(kinds)} verbs)')
    return len(kinds)


def check_bowl_talk(worlds):
    # (From 0454) The Last Crusade's zeppelin's bowl's talk (room 38, its
    # local 202, kWorldScriptTalks' twentieth row, begun by Henry's coins
    # used on the bowl), wherever its export is 0454's (indy3-v54), as its
    # script has it (read with descumm): reading nothing, by its four bits
    # (1477 to 1480) an opening each (sixteen); with all four set its opening
    # alone (its end); else a menu of the questions whose bit is clear (120 to
    # 123), each asked setting its own bit (1477 + its number less 120) and
    # ending the talk; nothing given, taken or gone to.
    talks = worlds/'indy3-talks.svq'
    if not exported_since(worlds, 'indy3', 54):
        return 0
    tree = talk_tree(talks, 38, 0x6C00 + 19, 1)
    if not tree:
        raise SystemExit('FAIL: the Last Crusade\'s bowl\'s talk (room 38) not in its talks file (export indy3 again: tools/export_worlds.py)')
    reads, openings, menus = tree
    # (From 0455, its export 0455's (indy3-v55), each question asked leaving
    # the radioman away too (kWorldCastAway + 7): global 66, which it starts,
    # has him out of room 40 as the step ends.)
    away = [(0x7D00 + 7, 1)] if exported_since(worlds, 'indy3', 55) else []
    ends = [o for o in openings if o['next'] < 0]
    if reads or len(openings) != 16 or len(ends) != 1 or len(menus) != 15:
        raise SystemExit(f'FAIL: the Last Crusade\'s bowl\'s talk: reads {reads}, {len(openings)} openings ({len(ends)} its end), {len(menus)} menus, not 0, 16 (1) and 15')
    asked = set()
    for menu in menus:
        numbers = [n for n, _ in menu]
        if not menu or len(numbers) != len(set(numbers)) or not set(numbers) <= {120, 121, 122, 123}:
            raise SystemExit(f'FAIL: the Last Crusade\'s bowl\'s talk: a menu of {numbers}, not of its four questions')
        asked.add(tuple(sorted(numbers)))
        for number, step in menu:
            if sorted(step['leaves']) != sorted([(0x8000 + 1477 + number - 120, 1)] + away) or step['next'] >= 0 or step['given'] or step['took'] or step['goes'][0]:
                raise SystemExit(f'FAIL: the Last Crusade\'s bowl\'s question {number}: leaves {step["leaves"]}, next {step["next"]}, not its bit set and the talk\'s end')
    if len(asked) != 15:
        raise SystemExit(f'FAIL: the Last Crusade\'s bowl\'s talk: {len(asked)} menus told apart, not 15')
    return sum(len(m) for m in menus) + len(openings)


def check_radioman(worlds):
    # (From 0455) The Last Crusade's zeppelin's radioman (actor 7, room 40),
    # wherever its export is 0455's (indy3-v55), as globals 67 and 78 and
    # room 39's 584 have him (read with descumm): his talk (kWorldScriptTalks'
    # twenty-first row) filed over room 40, reading nothing, begun once: his
    # line, then his first menu (120, 121, 125); 120 and 121 a line each and
    # 115 at 2 (talked past), 125 at 1 (a fight); nothing given, taken or gone
    # to. Room 39's 584 opened by the radioman away (kWorldCastAway + 7): at
    # 0 a line and nothing left, at 1 no line of refusal (opened).
    talks, things = worlds/'indy3-talks.svq', worlds/'indy3-things.svo'
    if not exported_since(worlds, 'indy3', 55):
        return 0
    tree = talk_tree(talks, 40, 0x6C00 + 20, 1)
    if not tree or tree[0] or len(tree[1]) != 1:
        raise SystemExit('FAIL: the Last Crusade\'s radioman\'s talk (room 40) not filed, begun otherwise than once, or reading a value (export indy3 again: tools/export_worlds.py)')
    _reads, (opening,), menus = tree
    if not opening['lines'] or opening['given'] or opening['took'] or opening['goes'][0] or not 0 <= opening['next'] < len(menus):
        raise SystemExit(f'FAIL: the Last Crusade\'s radioman\'s talk: its opening ({opening}) not as global 78 has it')
    first = dict(menus[opening['next']])
    if sorted(first) != [120, 121, 125]:
        raise SystemExit(f'FAIL: the Last Crusade\'s radioman\'s talk: its first menu {sorted(first)}, not 120, 121 and 125')
    count = 1
    for number, want in ((120, 2), (121, 2), (125, 1)):
        st = first[number]
        if st['next'] != -1 or dict(st['leaves']).get(115) != want or st['given'] or st['took'] or st['goes'][0] or (number != 125 and not st['lines']):
            raise SystemExit(f'FAIL: the Last Crusade\'s radioman\'s {number}: {st}, not 115 at {want} and the talk\'s end as global 78 has it')
        count += 1
    away = 0x7D00 + 7
    opens = {value: (lines, dict(leaves)) for room, obj, kind, frm, with_, value, goes, leaves, *rest in valued_answers(things, takes=True)
             for lines in [rest[-1] if rest else 0] if room == 39 and obj == 584 and kind == 4 and not with_}
    if sorted(opens) != [0, 1] or any(away in leaves for _, leaves in opens.values()):
        raise SystemExit(f'FAIL: the Last Crusade\'s room 39\'s 584 opened not filed by the radioman away at 0 and 1 ({opens}) (export indy3 again: tools/export_worlds.py)')
    return count + len(opens)


def check_trials(worlds):
    # (From 0471) The Last Crusade's Grail temple's trials (kWorldTrials),
    # wherever its export is 0471's (indy3-v56): rooms 83 to 85 places (their
    # scenes), and its trial file ("indy3-trial.svd", "SVT1") with room 84's
    # grid as its scripts lay it out (read with descumm): 22 columns, 7 rows,
    # six words (string 32 by 116, room 84's entry), each a word of letters
    # and each row's safe cells for it; for each word the start (column 0,
    # row 4) safe and a way of safe cells, a step at a time (any of the eight
    # neighbours, local 202's), from it to the last column (local 203's 21),
    # and some cell not safe.
    # (From 0472) Wherever its export is 0472's (indy3-v57), its file "SVT2":
    # after the grid its one choice, room 86's cups (kWorldTrialChoices), and
    # the value its export drew (253, global 119's: 1 to 10).
    path = worlds/'indy3-trial.svd'
    if not exported_since(worlds, 'indy3', 56):
        return 0
    chosen = exported_since(worlds, 'indy3', 57)
    for room in (83, 84, 85):
        if not (worlds/f'indy3-{room}.svw').exists():
            raise SystemExit(f'FAIL: the Last Crusade\'s trial room {room} not exported as a place (export indy3 again: tools/export_worlds.py)')
    data = path.read_bytes() if path.exists() else b''
    if data[:2] == b'\x1f\x8b':
        data = gzip.decompress(data)
    ending = exported_since(worlds, 'indy3', 59)  # (from 0494 "SVT3": its endings' lines too)
    magic = b'SVT3' if ending else b'SVT2' if chosen else b'SVT1'
    if data[:4] != magic or len(data) < 8 or data[4] != 1:
        raise SystemExit(f'FAIL: the Last Crusade\'s trial file not "{magic.decode()}" with one grid (export indy3 again: tools/export_worlds.py)')
    cols, rows, words = data[5], data[6], data[7]
    if (cols, rows, words) != (22, 7, 6):
        raise SystemExit(f'FAIL: the Last Crusade\'s grid {cols} by {rows}, {words} words, not 22 by 7 and 6 as room 84\'s scripts have it')
    p, steps = 8, 0
    for w in range(words):
        length = data[p]
        word = data[p + 1:p + 1 + length]
        p += 1 + length
        masks = struct.unpack_from(f'<{rows}I', data, p)
        p += 4 * rows
        if not 0 < length < 32 or not all(65 <= c <= 90 or 97 <= c <= 122 for c in word):
            raise SystemExit(f'FAIL: the Last Crusade\'s grid\'s word {w}: not letters')
        safe = {(c, r) for r in range(rows) for c in range(cols) if masks[r] >> c & 1}
        if (0, 3) not in safe or len(safe) == cols * rows:
            raise SystemExit(f'FAIL: the Last Crusade\'s grid\'s word {w}: its start not safe, or every cell safe')
        seen, todo = {(0, 3)}, [(0, 3)]
        while todo:
            c, r = todo.pop()
            for dc in (-1, 0, 1):
                for dr in (-1, 0, 1):
                    n = (c + dc, r + dr)
                    if n in safe and n not in seen:
                        seen.add(n)
                        todo.append(n)
        if not any(c == cols - 1 for c, _ in seen):
            raise SystemExit(f'FAIL: the Last Crusade\'s grid\'s word {w}: no way of safe cells to its last column')
        steps += len(seen)
    if chosen:
        if (len(data) != p + 3 and not ending) or len(data) < p + 3 or data[p] != 1 or data[p + 1] != 86 or not 1 <= data[p + 2] <= 10:
            raise SystemExit('FAIL: the Last Crusade\'s trial file: not its one choice, room 86\'s, with a value of 1 to 10 after its grid')
        p += 3
    # (From 0494) Wherever its export is 0494's (indy3-v59), its file "SVT3":
    # after the choice its one ending, room 82's (kWorldEndings), with global
    # 65's lines as its export played them: for each end (1 to 4) with Elsa
    # there and then gone, one or two ways (getRandomNr(1)), each of lines
    # of text by the one played (0), one of its cast (1, by costume: Henry 7,
    # Elsa 12, Marcus 6) or no one (255); lines filed wherever an end has her
    # so (1 either way, 2 gone, 3 there, 4 either way), two ways at 3 and 4.
    # And room 93 a place (its scene), its things file with the Grail on its
    # ledge (945) answering Look.
    if ending:
        if p >= len(data) or data[p] != 1 or data[p + 1] != 82:
            raise SystemExit('FAIL: the Last Crusade\'s trial file: not its one ending, room 82\'s, after its choice')
        p += 2
        ways = {}
        for end in range(1, 5):
            for there in (1, 0):
                count, p = data[p], p + 1
                if count > 2:
                    raise SystemExit(f'FAIL: the Last Crusade\'s ending\'s lines at {end}: {count} ways')
                for _ in range(count):
                    lines, p = data[p], p + 1
                    for _ in range(lines):
                        speaker, costume, _color, length = struct.unpack_from('<BHBB', data, p)
                        text = data[p + 5:p + 5 + length]
                        p += 5 + length
                        if speaker not in (0, 1, 255) or (speaker == 1) != (costume in (7, 12, 6)) or not text or not all(32 <= c < 127 for c in text):
                            raise SystemExit(f'FAIL: the Last Crusade\'s ending\'s line at {end}: speaker {speaker}, costume {costume}, not a line of text by one of them')
                    steps += lines
                ways[(end, there)] = count
        want = {(1, 1), (1, 0), (2, 0), (3, 1), (4, 1), (4, 0)}
        if any(not ways.get(k) for k in want) or ways.get((3, 1)) != 2 or ways.get((4, 1)) != 2:
            raise SystemExit(f'FAIL: the Last Crusade\'s ending\'s lines not filed as its ends have them: {ways}')
        down = things_of(worlds/'indy3-things.svo').get(93, {})
        if not (worlds/'indy3-93.svw').exists() or not down.get(945) or not down[945][1] & 1 << LOOK:
            raise SystemExit('FAIL: the Last Crusade\'s room 93 not a place, or its Grail on the ledge (945) without Look (export indy3 again: tools/export_worlds.py)')
    if p != len(data):
        raise SystemExit(f'FAIL: the Last Crusade\'s trial file: {len(data) - p} bytes past its grid')
    # (From 0482) Wherever its export is 0482's (indy3-v58): room 82 a place
    # and its things file with the Grail (873) answering Pick up and Give
    # (9), and the crack (864) Look, as room 82's ending plays them
    # (kWorldEndings; their scripts checked by the export, which writes the
    # trial file only so).
    if exported_since(worlds, 'indy3', 58):
        ending = things_of(worlds/'indy3-things.svo').get(82, {})
        grail, crack = ending.get(873), ending.get(864)
        if not (worlds/'indy3-82.svw').exists() or not grail or not crack or not grail[1] & 1 << PICK_UP or not grail[1] & 1 << 9 or not crack[1] & 1 << LOOK:
            raise SystemExit('FAIL: the Last Crusade\'s room 82: not a place, or its Grail (873) without Pick up and Give, or its crack (864) without Look (export indy3 again: tools/export_worlds.py)')
    return steps


def talk_tree(path, room, obj, kind):
    """(From 0425) A talks file's talk of that place, thing and verb kind as
    a graph: the value it reads, its openings and its menus, each opening a
    step and each menu its choices (number, step), each step a dict of its
    lines' count, leaves, gives, takes, next menu (-1 its end) and the place
    it goes to (room, x, y; room 0 none); from 0570 its money and share (0
    none, 1 all, 2 half). None, none."""
    data = path.read_bytes() if path.exists() else b''
    if data[:2] == b'\x1f\x8b':
        data = gzip.decompress(data)
    if data[:3] != b'SVQ' or not data[3:4].isdigit() or not 2 <= int(data[3:4]) <= SVQ_NEWEST:  # (from 0462 0421's and 0462's too; from 0508 its waits'; from 0570 up to the newest known)
        return None
    version, p = int(data[3:4]), 10

    def text(p):
        return p + 1 + data[p]
    for _ in range(3):
        p = text(p)

    def step(p):
        lines, p = data[p], p + 1
        for _ in range(lines):
            p = text(p + 5)
        count, p = data[p], p + 1
        leaves = [struct.unpack_from('<Hi', data, p + 6 * k) for k in range(count)]
        money, share = struct.unpack_from('<i', data, p + 6 * count)[0], (data[p + 6 * count + 4] if version >= SVQ_SHARES else 0)
        p += 6 * count + 4 + (1 if version >= SVQ_SHARES else 0)  # (from 0570 its share)
        count, p, given = data[p], p + 1, []
        for _ in range(count):
            given.append(struct.unpack_from('<HH', data, p))
            p = text(p + 4)
        took = list(struct.unpack_from(f'<{data[p]}H', data, p + 1))
        p += 1 + 2 * data[p]
        p += 1 + 3 * data[p]
        nxt, goes, x, y, _facing = struct.unpack_from('<hHhhB', data, p)
        p += 9
        if version >= 4:
            p += 1 + 3 * data[p]
        if version >= 5:
            p += 1 + 6 * data[p]  # (from 0462 0421's things of other places)
        return p, {'lines': lines, 'leaves': leaves, 'given': given, 'took': took, 'next': nxt, 'goes': (goes, x, y), 'money': money, 'share': share}
    talks, p = data[p], p + 1
    for _ in range(talks):
        troom, tobj, tkind, _costume, reads = struct.unpack_from('<HHBHH', data, p)
        p += 9
        also, p = data[p], p + 1
        p += 2 * also
        count, openings = struct.unpack_from('<HB', data, p)
        p += 3
        opened, menus = [], []
        for _ in range(openings):
            p, st = step(p + 2 + 2 * also + 8)
            opened.append(st)
        for _ in range(count):
            p += 2 if version >= 7 else 0  # (from 0508 the costume a wait waits on)
            choices, p, menu = data[p], p + 1, []
            for _ in range(choices):
                number = struct.unpack_from('<H', data, p)[0]
                p, st = step(text(p + 2) + (1 if version >= 6 else 0))  # (from 0462 a choice's page)
                menu.append((number, st))
            menus.append(menu)
        if (troom, tobj, tkind) == (room, obj, kind):
            return reads, opened, menus
    return None


def talk_band(tree, at):
    """(From 0570) A talk_tree's menus reached from its opening `at` (one
    of its ways of beginning, from indy3 v60 one by each band of the marks
    carried): their indexes, in the order reached."""
    seen, todo = [], [tree[1][at]['next']]
    while todo:
        n = todo.pop(0)
        if n < 0 or n in seen:
            continue
        seen.append(n)
        todo.extend(st['next'] for _, st in tree[2][n])
    return seen


def check_berlin(worlds):
    # (From 0425) The Last Crusade's Berlin, wherever its export is 0425's
    # (indy3-v48), as its scripts play it (read with descumm): its rally a
    # place (room 46's scene); global 117's talk filed over it (kWorldScript
    # Talk + 10, Walk), reading nothing, begun once: its cut-scenes' lines,
    # the diary (68, of room 2) given back (its owner's row, Henry's
    # captor's, left at 0), then its choice of 124 and 125;
    # 125 the original's game end (global 83): lines, then its end there,
    # nothing given or taken; 124 the things carried shown, with no cancel
    # (14): those carried, the diary, 519 and 241 (each of class 145), each
    # on to room 35 at 36,112 with its lines (a thing of no class 145 its
    # line and the things again: none carried in its run). Before, no place
    # of Berlin: the first checkpoint led to room 35.
    talks = worlds/'indy3-talks.svq'
    if not exported_since(worlds, 'indy3', 48):
        return 0
    if not talks.exists():
        raise SystemExit('FAIL: the Last Crusade exported at version 48 or later without its talks file (export indy3 again: tools/export_worlds.py)')
    if not (worlds/'indy3-46.svw').exists() or (worlds/'indy3-46.svw').stat().st_size == 0:
        raise SystemExit('FAIL: the Last Crusade\'s Berlin rally (room 46) not exported (export indy3 again: tools/export_worlds.py)')
    # (From 0570, indy3 v60, begun once by each band of the marks carried,
    # none and some, each as before; but 842, the marks, among the things
    # shown in the second: its line, paying nothing, and the things shown
    # again.)
    marks = exported_since(worlds, 'indy3', 60)
    tree = talk_tree(talks, 46, 0x6C00 + 10, 1)
    if not tree or tree[0] or len(tree[1]) != (2 if marks else 1):
        raise SystemExit('FAIL: the Last Crusade\'s Berlin talk (room 46) not filed, begun otherwise than once (from 0570 once by each band of the marks), or reading a value (export indy3 again: tools/export_worlds.py)')
    _reads, openings, menus = tree
    def fail(what):
        raise SystemExit(f'FAIL: the Last Crusade\'s Berlin talk: {what}, not as global 117 plays it (export indy3 again: tools/export_worlds.py)')
    count, reached = 0, set()
    for band, opening in enumerate(openings):
        reached.update(talk_band(tree, band))
        if not opening['lines'] or opening['given'] != [(2, 68)] or opening['leaves'] != [(0x6400 + 68, 0)] or opening['took'] or opening['goes'][0] or opening['money'] or not 0 <= opening['next'] < len(menus):
            fail(f'its opening ({opening})')
        choice = dict(menus[opening['next']])
        if sorted(choice) != [124, 125]:
            fail(f'its choice ({sorted(choice)})')
        punch, show = choice[125], choice[124]
        if not punch['lines'] or punch['next'] != -1 or punch['goes'][0] or punch['given'] or punch['took'] or punch['leaves'] or punch['money']:
            fail(f'125, the game\'s end ({punch})')
        if not 0 <= show['next'] < len(menus) or show['goes'][0] or show['given'] or show['took'] or show['money']:
            fail(f'124 ({show})')
        want, todo, seen = [68, 241, 519] + ([842] if band else []), [show['next']], set()
        count += 4
        while todo:
            at = todo.pop()
            if at in seen:
                continue
            seen.add(at)
            shown = dict(menus[at])
            if sorted(shown) != want:
                fail(f'the things shown in its band {band} ({sorted(shown)})')
            for thing, st in shown.items():
                if thing == 842:
                    if not 0 <= st['next'] < len(menus) or not st['lines'] or st['goes'][0] or st['given'] or st['took'] or st['leaves'] or st['money'] or st['share']:
                        fail(f'842, the marks, shown ({st})')
                    todo.append(st['next'])
                elif st['goes'] != (35, 36, 112) or st['next'] != -1 or not st['lines'] or st['given'] or st['took'] or st['money']:
                    fail(f'{thing} shown ({st})')
                count += 1
    if reached != set(range(len(menus))):
        fail(f'menus begun by none of its openings ({sorted(set(range(len(menus))) - reached)})')
    return count


def check_zeppelin(worlds):
    # (From 0426) The Last Crusade's zeppelin's ticket taker, wherever its
    # export is 0426's (indy3-v49), as global 92 and 93 play him (read with
    # descumm): his talk filed over room 39 (kWorldScriptTalk + 11, Walk),
    # reading nothing, begun once: his line, then his first questions (120,
    # 121, 122) and 124 (the things carried shown, its cancel 14) and 125;
    # each end leaving 115 at -1 or 1 (a fight, as 92 reads them) or, a
    # ticket shown (534 or 535: taken), at 2 or 3 (talked past), nothing
    # given and no way out. Before, no talk of his.
    talks = worlds/'indy3-talks.svq'
    if not exported_since(worlds, 'indy3', 49):
        return 0
    if not talks.exists():
        raise SystemExit('FAIL: the Last Crusade exported at version 49 or later without its talks file (export indy3 again: tools/export_worlds.py)')
    # (From 0570, indy3 v60, begun once by each band of the marks carried:
    # none, 1 to 224 and 225 or more, each as before; but 842, the marks,
    # among the things shown from the second: refused at its end (115 at -1,
    # paying nothing) in the second, and in the third paying 225 and talked
    # past (2 or 3), nothing taken.)
    marks = exported_since(worlds, 'indy3', 60)
    tree = talk_tree(talks, 39, 0x6C00 + 11, 1)
    if not tree or tree[0] or len(tree[1]) != (3 if marks else 1):
        raise SystemExit('FAIL: the Last Crusade\'s ticket taker\'s talk (room 39) not filed, begun otherwise than once (from 0570 once by each band of the marks), or reading a value (export indy3 again: tools/export_worlds.py)')
    _reads, openings, menus = tree
    def fail(what):
        raise SystemExit(f'FAIL: the Last Crusade\'s ticket taker\'s talk: {what}, not as global 93 plays it (export indy3 again: tools/export_worlds.py)')
    count, reached = 0, set()
    for band, opening in enumerate(openings):
        if not opening['lines'] or opening['given'] or opening['took'] or opening['leaves'] or opening['goes'][0] or opening['money'] or not 0 <= opening['next'] < len(menus):
            fail(f'its opening ({opening})')
        if sorted(dict(menus[opening['next']])) != [120, 121, 122, 124, 125]:
            fail(f'its first menu ({sorted(dict(menus[opening["next"]]))})')
        ends, shown, paid, count = set(), set(), set(), count + 1
        for n in talk_band(tree, band):
            reached.add(n)
            for choice, st in menus[n]:
                if st['given'] or st['goes'][0] or st['share'] or (st['money'] and choice != 842):
                    fail(f'{choice} ({st})')
                if st['next'] != -1:
                    continue
                end = dict(st['leaves']).get(115)
                if choice == 842:
                    if not band or st['took'] or st['money'] != (-225 if band == 2 else 0) or end not in ((2, 3) if band == 2 else (-1,)):
                        fail(f'842, the marks, shown in its band {band} ({st})')
                    paid.add(end)
                    count += 1
                    continue
                if end not in (-1, 1, 2, 3) or (end >= 2) != (choice in (534, 535)) or st['took'] != ([choice] if end >= 2 else []):
                    fail(f'{choice}\'s end ({st})')
                ends.add(end)
                if end >= 2:
                    shown.add(choice)
                count += 1
        if ends != {-1, 1, 2, 3} or shown != {534, 535} or bool(paid) != (band > 0):
            fail(f'its ends in its band {band} ({sorted(ends)}, the tickets shown {sorted(shown)}, the marks {sorted(paid)})')
    if reached != set(range(len(menus))):
        fail(f'menus begun by none of its openings ({sorted(set(range(len(menus))) - reached)})')
    return count


def check_flight(worlds):
    # (From 0426) The Last Crusade's biplane's flight file (kWorldFlights,
    # "indy3-flight.svd", "SVF1"), wherever its export is 0426's
    # (indy3-v49): its numbers as room 70's local scripts hold them (read
    # with descumm): 201's speeds, start, dive, wait and planes when none are
    # given; 202's bounds, level draw and bank; 205's sight; 207's fall and
    # waits; 204's edges, hit box and hits.
    path = worlds/'indy3-flight.svd'
    if not exported_since(worlds, 'indy3', 49):
        return 0
    if not path.exists() or path.stat().st_size == 0:
        raise SystemExit('FAIL: the Last Crusade exported at version 49 or later without its flight file (export indy3 again: tools/export_worlds.py)')
    data = path.read_bytes()
    if data[:2] == b'\x1f\x8b':
        data = gzip.decompress(data)
    numbers = (0, -1100, -800, -400, -200, 0, 200, 400, 800, 1100, 160, 0, 9, 70, 900, 100, 30, 30, 290, 154, 4, 100, 200, 100,
               6, -60, 60, -60, 40, 1, 200, 600, 180, 160, 100, 2, 200, 320, 20, 12)
    if data != b'SVF1' + struct.pack('<B40h', len(numbers), *numbers):
        raise SystemExit('FAIL: the Last Crusade\'s flight not as room 70\'s scripts fly it (export indy3 again: tools/export_worlds.py)')
    return len(numbers)


def check_herring(worlds):
    # (From 0292) Monkey Island's red herring (room 41, 378): its Pick up as
    # its game answers while the seagull is away, sent off by a step on the
    # dock's loose plank (filed as an answer of two, the plank 902 its
    # second: kWorldStepAways), and the bridge's troll (room 57, costume 20)
    # given it as its game gives to him (kWorldPersonThing + 20,
    # kWorldGivenAs), wherever its game's export is of this version
    # (monkey-v35). Before, nothing gave the herring.
    if not exported_since(worlds, 'monkey', 35) or not (worlds/'monkey-41.svw').exists():
        return 0
    keys = answer_keys(worlds/'monkey-things.svo')
    wanted = [(41, 378, PICK_UP, 0, 902)] + ([(57, 0x8000 + 20, GIVE, 0, 378)] if (worlds/'monkey-57.svw').exists() else [])
    for key in wanted:
        if key not in keys:
            raise SystemExit(f'FAIL: monkey room {key[0]}: object {key[1]} not answered (verb {key[2]} from {key[3]} with {key[4]}): the red herring\'s way '
                             f'(export monkey again: tools/export_worlds.py)')
    return len(wanted)


def colours_of(path):
    """A character file's colours drawn (palette indices), over all its frames."""
    data = path.read_bytes()
    if data[:4] != b'SVC1':
        raise SystemExit(f'FAIL: {path.name}: not a character file')
    frames, p, used = struct.unpack_from('<H', data, 6)[0], 8 + 768, set()
    for _ in range(frames):
        width, height = struct.unpack_from('<HH', data, p + 8)
        p += 12
        pixels, mask = data[p:p + width * height], data[p + width * height:p + 2 * width * height]
        used.update(c for c, m in zip(pixels, mask) if m)
        p += 2 * width * height
    return used


def check_lit_people(worlds):
    # The oldest games draw everyone in one grey (8, and black) while the
    # lights say not to colour them: none of their people exported so.
    people = 0
    for game in ('maniac', 'zak'):
        for path in sorted(worlds.glob(f'{game}-c*.svc')):
            people += 1
            if colours_of(path) <= {0, 8}:
                raise SystemExit(f'FAIL: {path.name}: in grey only (as with the lights off)')
    return people


def check_cycles(worlds):
    # As exported: at least a frame (4 ticks) a step, in range, a known mode.
    places = cycling = 0
    for path in sorted(worlds.glob('*.svw')):
        found = cycles_of(path)
        if found is None:
            continue
        places += 1
        cycling += bool(found)
        for delay, first, last, mode in found:
            if delay < 4 or first >= last or mode > 2:
                raise SystemExit(f'FAIL: {path.name}: colour cycle delay {delay}, {first}..{last}, mode {mode}')
    return places, cycling


def stopped_switch(exe, data, worlds, work, frames, log):
    """Maniac -> the new engine, the app stopped there: the new engine's run
    ends without Back to Maniac Mansion (as iOS stops the app, which leaves
    the mansion no restore point of its own); started again, the mansion is
    where it was saved for the new engine (its slot 100), not afresh, and the
    mark that says so is let go once it plays."""
    config = work/'stopped.ini'
    config.write_text('[scummvm]\nscummverse_roaming=false\nscummverse_wanderers=false\n'
                      f'scummverse_switch_probe={frames}\nscummverse_worlds_path={worlds}\nscummverse_selftest=walk\n')
    outputs, marks = [], []
    for _ in range(2):
        result = subprocess.run([str(exe), f'--config={config}', f'--path={data}', f'--savepath={work}', '--debuglevel=1'],
                                cwd=work, stdin=subprocess.DEVNULL, capture_output=True, text=True, timeout=600)
        outputs.append(result.stdout + result.stderr)
        marks.append('scummverse_sandbox_open' in config.read_text())
        if result.returncode:
            break
    Path(log).write_text('\n'.join(outputs))
    def said(output, text):
        return [l.split(text + ' ')[1].rstrip('!') for l in output.splitlines() if text in l]
    if len(outputs) != 2 or len(said(outputs[0], 'SCUMMVERSE_SWITCH_OPEN')) != 1 or said(outputs[0], 'SCUMMVERSE_SWITCH_BACK') or \
            'SCUMMVERSE sandbox selftest PASS' not in outputs[0] or not marks[0]:
        raise SystemExit('FAIL: switch, the app stopped in the new engine: the first run\n' + outputs[-1][-6000:])
    where, again = said(outputs[0], 'SCUMMVERSE_SWITCH_OPEN')[0], said(outputs[1], 'SCUMMVERSE_SWITCH_BACK')
    loaded = [l for l in outputs[1].splitlines() if 'State loaded from' in l and ".c100'" in l]
    if again != [where] or len(loaded) != 1 or 'the mansion where it was when the new engine was opened' not in outputs[1]:
        raise SystemExit(f'FAIL: switch, the app stopped in the new engine: left Maniac at {where}, started again at {again or "its start"}\n' + outputs[1][-6000:])
    if marks[1]:
        raise SystemExit('FAIL: switch, the app stopped in the new engine: the mark kept once the mansion played')
    print(f'PASS: Maniac -> new engine, the app stopped there; started again, Maniac where it was ({where}), the mark let go')


def restored_switch(exe, data, worlds, work, frames, log):
    """The phone's restore point (the mansion has no launcher to take it):
    put away while the mansion plays (its autosave, the point naming it) and
    stopped there, started again from it, where it was, the point let go (a
    third start afresh); a point naming a story's target leaves the mansion
    to start as it would; the mansion's own story opened from it (its Worlds
    menu's way), put away and stopped there: started again (Explore mode, no
    story gone on in), the mansion from its save for the story (the mark the
    opening left), the story's point set aside; put away and played on, then
    the new engine opened and the app stopped there, the mansion's save for
    the new engine wins (0239's mark), the point (older) set aside; put away
    and stopped, then stopped again during the mansion's own export at the
    next start (as after an update that changes it), the point taken: the
    start after that, the export done, from the autosave all the same."""
    point = work/'scummvm.state'
    config = work/'restored.ini'
    base = ('[scummvm]\nscummverse_roaming=false\nscummverse_wanderers=false\n'
            f'scummverse_restore_point={point}\nscummverse_worlds_path={worlds}\n')
    logs = []

    def run(name, extra, fresh=False, stop_at=None):
        # (The settings as the run before left them, the probe's own changed.)
        kept = base if fresh else re.sub(r'(?m)^scummverse_(restore_probe\w*|switch_probe\w*|selftest)=.*\n', '', config.read_text())
        config.write_text(kept.replace('[scummvm]\n', '[scummvm]\n' + extra, 1))
        command = [str(exe), f'--config={config}', f'--path={data}', f'--savepath={saves}', '--debuglevel=1']
        if stop_at:
            # (Stopped as iOS stops the app once stop_at is said: nothing more
            # saved or written.)
            with subprocess.Popen(command, cwd=work, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True) as proc:
                lines = []
                for line in proc.stdout:
                    lines.append(line)
                    if stop_at in line:
                        proc.kill()
                        break
                proc.wait(timeout=600)
            output = ''.join(lines)
            logs.append(f'==== {name}\n' + output)
            Path(log).write_text('\n'.join(logs))
            if stop_at not in output:
                raise SystemExit(f'FAIL: restore point, {name}: never said {stop_at!r}\n' + output[-6000:])
            return output
        result = subprocess.run(command, cwd=work, stdin=subprocess.DEVNULL, capture_output=True, text=True, timeout=600)
        output = result.stdout + result.stderr
        logs.append(f'==== {name}\n' + output)
        Path(log).write_text('\n'.join(logs))
        if result.returncode:
            raise SystemExit(f'FAIL: restore point, {name}: exit {result.returncode}\n' + output[-6000:])
        return output

    def said(output, text):
        return [l.split(text + ' ')[1].rstrip('!') for l in output.splitlines() if text in l]

    def loaded(output):
        return [l.split("'")[1].rsplit('/', 1)[-1] for l in output.splitlines() if 'State loaded from' in l]

    def fields(line):
        return dict(f.split('=') for f in line.split())

    def started(output):
        start = said(output, 'SCUMMVERSE_RESTORE_START')
        return fields(start[0]) if len(start) == 1 else {}

    def put_away(output):
        away = said(output, 'SCUMMVERSE_RESTORE_AWAY')
        return fields(away[0]) if len(away) == 1 and away[0].endswith(' written=1') else {}

    # Put away and stopped in the mansion; started again, from its autosave
    # (where it was, its time played the save's own); once more, afresh.
    saves = work/'restored'
    saves.mkdir()
    away = run('put away', f'scummverse_restore_probe={frames}\nscummverse_restore_probe_stop=true\n', fresh=True)
    gone = put_away(away)
    if not gone or int(gone['played']) < 2 or point.read_text() != '[state]\nrestore_target=maniac\nrestore_slot=0\n' or \
            not (saves/'maniac.s00').is_file():
        raise SystemExit('FAIL: restore point: not put away as the phone puts it away\n' + away[-6000:])
    where = f"room={gone['room']} ego={gone['ego']}"
    back = run('started again', 'scummverse_restore_probe=0\n')
    again = started(back)
    if not again or again['slot'] != '0' or f"room={again['room']} ego={again['ego']}" != where or \
            not int(gone['played']) <= int(again['played']) <= int(gone['played']) + 2 or loaded(back) != ['maniac.s00'] or \
            'the mansion where it was when the app was put away (its slot 0)' not in back or point.read_bytes():
        raise SystemExit(f'FAIL: restore point: put away at {gone}, started again at {again} (loaded {loaded(back)})\n' + back[-6000:])
    fresh = run('started once more', 'scummverse_restore_probe=0\n')
    once = started(fresh)
    if not once or once['slot'] != '-1' or int(once['played']) >= int(gone['played']) or loaded(fresh):
        raise SystemExit(f'FAIL: restore point: taken twice ({once})\n' + fresh[-6000:])
    print(f"PASS: Maniac put away as the phone puts it away and stopped; started again, where it was ({where}, {gone['played']} s played, "
          'its autosave), the restore point taken once')

    # The point naming a story's target (the app put away in a story): the
    # mansion starts as it would (here afresh), its own autosave not taken.
    saves = work/'restored-story'
    saves.mkdir()
    away = run('put away in a story', f'scummverse_restore_probe={frames}\nscummverse_restore_probe_stop=true\n'
                                      'scummverse_restore_probe_names=scummverse-story-maniac\n', fresh=True)
    gone = put_away(away)
    if not gone or 'restore_target=scummverse-story-maniac\n' not in point.read_text() or not (saves/'maniac.s00').is_file():
        raise SystemExit('FAIL: restore point: a story\'s not written\n' + away[-6000:])
    back = run('started again after a story', 'scummverse_restore_probe=0\n')
    again = started(back)
    if not again or again['slot'] != '-1' or int(again['played']) >= int(gone['played']) or loaded(back) or \
            "the phone's restore point is scummverse-story-maniac's, not the mansion's" not in back or point.read_bytes():
        raise SystemExit(f'FAIL: restore point: a story\'s taken by the mansion ({again})\n' + back[-6000:])
    print('PASS: a restore point naming a story leaves the mansion to start as it would (its own autosave not taken)')

    # A story the mansion opened (Maniac Mansion's own, as its Worlds menu
    # opens one: the mansion saved in its slot 100), put away there (its own
    # autosave, the point naming it) and stopped: started again in Explore
    # mode, where a story is not gone on in, the mansion from its save for
    # the story (the mark the opening left, let go), the point set aside.
    saves = work/'restored-opened'
    saves.mkdir()
    story = 'scummverse-story-maniac'
    away = run('put away in a story the mansion opened', f'scummverse_restore_probe={frames}\nscummverse_restore_probe_stop=true\n'
                                                         f'scummverse_restore_probe_story=true\nscummverse_switch_probe={frames}\n'
                                                         'scummverse_switch_probe_story=true\n', fresh=True)
    gone, opened = put_away(away), said(away, 'SCUMMVERSE_SWITCH_OPEN')
    marked = f'scummverse_sandbox_open={story}\n' in config.read_text()
    if not gone or len(opened) != 1 or point.read_text() != f'[state]\nrestore_target={story}\nrestore_slot=0\n' or \
            not (saves/'maniac.c100').is_file() or not (saves/f'{story}.s00').is_file():
        raise SystemExit('FAIL: restore point: put away in a story the mansion opened\n' + away[-6000:])
    back = run('started again after a story the mansion opened', 'scummverse_restore_probe=0\n')
    again = started(back)
    # (Afresh it is in the same room at its first frame: the slot, the save
    # loaded and the time played tell them apart.)
    if not again or again['slot'] != '100' or f"room={again['room']} ego={again['ego']}" != opened[0] or loaded(back) != ['maniac.c100'] or \
            int(again['played']) < 2 or not marked or f'the mansion where it was when {story} was opened' not in back or "the phone's restore point set aside" not in back or \
            point.read_bytes() or 'scummverse_sandbox_open' in config.read_text():
        raise SystemExit(f'FAIL: restore point: the mansion left for its own story at {opened[0]} (marked so: {marked}), put away and '
                         f'stopped there, started again at {again} (loaded {loaded(back)})\n' + back[-6000:])
    print(f"PASS: the mansion's own story opened from it ({opened[0]}), put away and stopped there: started again, the mansion "
          'where it was (its save for the story), the story\'s restore point set aside, the mark let go')

    # Put away and played on (the point left, as on the phone until the next
    # start), then the new engine opened and the app stopped there: the
    # mansion from its save for the new engine (later than the autosave),
    # the point set aside.
    saves = work/'restored-sandbox'
    saves.mkdir()
    away = run('put away, played on, the new engine', f'scummverse_restore_probe={max(frames // 2, 1)}\nscummverse_restore_probe_stop=false\n'
                                                       f'scummverse_switch_probe={frames}\nscummverse_selftest=walk\n', fresh=True)
    gone, opened = put_away(away), said(away, 'SCUMMVERSE_SWITCH_OPEN')
    if not gone or len(opened) != 1 or 'SCUMMVERSE sandbox selftest PASS' not in away or \
            'scummverse_sandbox_open' not in config.read_text() or not point.read_bytes():
        raise SystemExit('FAIL: restore point: put away, played on, the new engine opened\n' + away[-6000:])
    back = run('started again after the new engine', 'scummverse_restore_probe=0\n')
    again = started(back)
    if not again or again['slot'] != '100' or f"room={again['room']} ego={again['ego']}" != opened[0] or \
            int(again['played']) <= int(gone['played']) or loaded(back) != ['maniac.c100'] or \
            'the mansion where it was when the new engine was opened' not in back or \
            "the phone's restore point set aside" not in back or point.read_bytes():
        raise SystemExit(f'FAIL: restore point: put away at {gone}, the new engine opened at {opened[0]}, started again at {again} (loaded {loaded(back)})\n' + back[-6000:])
    print(f"PASS: put away, played on, the new engine opened and the app stopped there: Maniac from its save for the new engine "
          f"({opened[0]}, {again['played']} s played), the older restore point ({gone['played']} s) set aside")

    # Put away and stopped in the mansion; at the next start the mansion's
    # own export runs first (as after an update that changes it: here its
    # marker removed) and the app is stopped during it, the point taken (the
    # file let go); the start after that, the export done, the mansion from
    # its autosave all the same: the point kept on disk until the mansion's
    # start decides on it, then let go.
    saves = work/'restored-export'
    saves.mkdir()
    away = run('put away before an export', f'scummverse_restore_probe={frames}\nscummverse_restore_probe_stop=true\n', fresh=True)
    gone = put_away(away)
    if not gone or point.read_text() != '[state]\nrestore_target=maniac\nrestore_slot=0\n':
        raise SystemExit('FAIL: restore point: not put away before an export\n' + away[-6000:])
    where = f"room={gone['room']} ego={gone['ego']}"
    for marker in list((work/'worlds').glob('maniac-v*.svx')) + list((work/'worlds').glob('maniac-v*.try')):
        marker.unlink()
    stopped = run('stopped during the export', 'scummverse_restore_probe=0\n', stop_at="User picked target 'scummverse-export-maniac'")
    kept = 'scummverse_restore_taken=maniac\n' in config.read_text()
    if point.read_bytes() or any((work/'worlds').glob('maniac-v*.svx')):
        raise SystemExit('FAIL: restore point: the point not taken, or the export not stopped\n' + stopped[-6000:])
    back = run('started again after the export stopped', 'scummverse_restore_probe=0\n')
    again = started(back)
    if not again or again['slot'] != '0' or f"room={again['room']} ego={again['ego']}" != where or \
            not int(gone['played']) <= int(again['played']) <= int(gone['played']) + 2 or loaded(back) != ['maniac.s00'] or \
            'SCUMMVERSE_WORLD_EXPORT maniac ' not in back or 'the mansion where it was when the app was put away (its slot 0)' not in back or \
            not kept or 'scummverse_restore_taken' in config.read_text():
        raise SystemExit(f'FAIL: restore point: put away at {gone}, stopped during the export (kept on disk: {kept}), started again at {again} '
                         f'(loaded {loaded(back)})\n' + back[-6000:])
    print(f"PASS: put away and stopped, then stopped again during the mansion's own export (the point taken): the next start, "
          f"the export done, where it was ({where}, its autosave), the kept point let go")


def switch(data, worlds, frames, broken=False, story=False, stopped=False, restored=False):
    build = ROOT/'build/null'
    source = ROOT/'engine/engines/scumm/scumm.cpp'
    with tempfile.TemporaryDirectory(prefix='scummverse-switch-', dir=ROOT/'build') as tmp:
        work = Path(tmp)
        code = source.read_text()
        if code.count(LOOP) != 1:
            raise RuntimeError('Pinned main loop boundary changed')
        probe = work/'scumm.cpp'
        probe.write_text(code.replace(LOOP, LOOP.split('\n')[0] + '\n' + RESTORE + SWITCH + '\n'.join(LOOP.split('\n')[1:])))
        cmd = command_for(build, source, 'engines/scumm/scumm.o')
        cmd[cmd.index(str(source))] = str(probe)
        cmd[cmd.index('-o')+1] = str(work/'scumm.o')
        cmd[cmd.index('-MF')+1] = str(work/'scumm.d')
        subprocess.run(cmd, cwd=build, check=True)
        archive = work/'libscumm.a'
        shutil.copy2(build/'engines/scumm/libscumm.a', archive)
        subprocess.run(['ar', 'r', str(archive), str(work/'scumm.o')], check=True)
        cmd = command_for(build, 'engines/scumm/libscumm.a', 'scummvm')
        cmd[cmd.index('engines/scumm/libscumm.a')] = str(archive)
        exe = work/'scummvm-probe'
        cmd[cmd.index('-o')+1] = str(exe)
        subprocess.run(cmd, cwd=build, check=True)
        if stopped:
            stopped_switch(exe, data, worlds, work, frames, ROOT/'build/sandbox-stopped.log')
            return
        if restored:
            restored_switch(exe, data, worlds, work, frames, ROOT/'build/sandbox-restored.log')
            return
        config = work/'switch.ini'
        # (Roaming off: no character offer waiting for a tap at the start.)
        config.write_text('[scummvm]\nscummverse_roaming=false\nscummverse_wanderers=false\n'
                          f'scummverse_switch_probe={frames}\nscummverse_worlds_path={worlds}\nscummverse_selftest={"story" if story else "back"}\n'
                          # (Story mode's list: Maniac's own story, then nothing chosen: Explore.)
                          + ('scummverse_story_choices=maniac\n' if story else ''))
        result = subprocess.run([str(exe), f'--config={config}', f'--path={data}', f'--savepath={work}', '--debuglevel=1'],
                                cwd=work, stdin=subprocess.DEVNULL, capture_output=True, text=True, timeout=600)
        output = result.stdout + result.stderr
        (ROOT/'build/sandbox-switch.log').write_text(output)
        lines = output.splitlines()
        opened = [l for l in lines if 'SCUMMVERSE_SWITCH_OPEN' in l]
        back = [l for l in lines if 'SCUMMVERSE_SWITCH_BACK' in l]
        # A sandbox that works leaves by the menu's way back; one that cannot
        # start goes back to Maniac on its own.
        sandbox_line = 'SCUMMVERSE: could not start the sandbox' if broken else 'SCUMMVERSE sandbox story: leaving' if story else 'SCUMMVERSE sandbox back: leaving'
        ran = [l for l in lines if sandbox_line in l]
        if result.returncode or len(opened) != 1 or len(back) != 1 or len(ran) != 1:
            raise SystemExit('FAIL: switch\n' + output[-6000:])
        if story:
            # The sandbox's Story mode: its list (Maniac's own story chosen;
            # none of the mansion's additions), left by ScummVM's menu, saved
            # on the way out; the list again (nothing chosen: Explore mode),
            # the mansion where it was.
            told = [l for l in lines if 'SCUMMVERSE_SWITCH_STORY' in l]
            if len(told) != 1 or 'scummverse-story-maniac additions=0 ' not in told[0] or \
                    not any('scummverse-story-maniac saved on quitting' in l for l in lines) or \
                    not any('SCUMMVERSE: Story mode: scummverse-story-maniac' in l for l in lines) or \
                    not any('SCUMMVERSE: Explore mode' in l for l in lines):
                raise SystemExit('FAIL: switch: the sandbox did not open Maniac\'s own story\n' + output[-6000:])
            where = opened[0].split('SCUMMVERSE_SWITCH_OPEN ')[1].rstrip('!')
            again = back[0].split('SCUMMVERSE_SWITCH_BACK ')[1].rstrip('!')
            if where != again:
                raise SystemExit(f'FAIL: switch: left Maniac at {where}, came back at {again}')
            print(f'PASS: Maniac -> new engine -> Story mode (its list: Maniac\'s own story) -> Explore mode: Maniac, back where it was ({where})')
            return
        # In order (the log's two streams each in order: ScummVM's own lines,
        # then the warnings): opened, the sandbox ran and left, back in
        # Maniac; Maniac saved, the sandbox started, the same save loaded.
        def first(text):
            return next((i for i, l in enumerate(lines) if text in l), -1)
        said = [first('SCUMMVERSE_SWITCH_OPEN'), first(sandbox_line), first('SCUMMVERSE_SWITCH_BACK')]
        logged = [first('State saved as'), first('Running Scummverse sandbox'), first('State loaded from')]
        saved = lines[logged[0]].split("'")[1] if logged[0] >= 0 else None
        loaded = lines[logged[2]].split("'")[1] if logged[2] >= 0 else None
        if -1 in said + logged or said != sorted(said) or logged != sorted(logged) or saved != loaded:
            raise SystemExit(f'FAIL: switch out of order {said} {logged} (saved {saved}, loaded {loaded})\n' + output[-6000:])
        where = opened[0].split('SCUMMVERSE_SWITCH_OPEN ')[1].rstrip('!')
        again = back[0].split('SCUMMVERSE_SWITCH_BACK ')[1].rstrip('!')
        if where != again:
            raise SystemExit(f'FAIL: switch: left Maniac at {where}, came back at {again}')
        print(f'PASS: Maniac -> new engine{" (broken)" if broken else ""} -> Maniac, back where it was ({where}, from {saved})')


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('data', type=Path)
    p.add_argument('--worlds', type=Path, default=ROOT/'build/worlds')
    p.add_argument('--frames', type=int, default=600, help="Maniac's frames before the switch")
    a = p.parse_args()
    print(f'PASS: the exports\' {check_whole_vars()} uses of VAR name a byte\'s variable; a catalog row\'s is read whole (from 0432)')
    worlds = a.worlds.resolve()
    if not list(worlds.glob('*.svw')):
        print(f'SKIP: no exported places in {worlds} (run tools/export_worlds.py)')
        raise SystemExit(0)
    print(f'PASS: {check_formats(worlds)} things files with answers by values kept read whole, wide ("SVOD") only past 8 marks (from 0502)')
    exe = ROOT/'build/null/scummvm'
    shots = ROOT/'build/sandbox-shots'
    # (Two games with people of one name in both, as Monkey Island's and
    # Monkey Island 2's Guybrush, the mansion's and Day of the Tentacle's
    # tentacles: the checks that nobody is shown twice have someone to try.)
    monkeys = any(worlds.glob('monkey-*.svw')) and any(worlds.glob('monkey2-*.svw'))
    twins = monkeys or (any(worlds.glob('maniac-*.svw')) and any(worlds.glob('tentacle-*.svw')))
    shots.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='scummverse-sandbox-', dir=ROOT/'build') as tmp:
        sandbox(exe, worlds, 'walk', shots, tmp)
        print('PASS: the first place at 1280x720 in true colour; its lead walks across')
        output = sandbox(exe, worlds, 'all', shots, tmp)
        print('PASS: every place installed, its people shown, each lead walking')
        # Objects named and pictured, colours moving where the files have them.
        objects, named, pictured, moving = map(int, re.search(
            r'all objects: (\d+), (\d+) named, (\d+) with pictures; (\d+) places with colours moving', output).groups())
        places, cycling = check_cycles(worlds)
        if places and (not named or not pictured or (cycling and not moving) or moving > cycling):
            raise SystemExit(f'FAIL: objects {objects}, {named} named, {pictured} pictured; {moving} places moving of {cycling} with cycles')
        print(f'PASS: {named} of {objects} objects named, {pictured} with pictures; colours moving in {moving} of {cycling} places with cycles')
        # Things where their games put them (from each game's own start and
        # each room's entry script), where those were exported.
        placed, placedPlaces = map(int, re.search(r'all things: (\d+) where their games put them, in (\d+) places', output).groups())
        if [f for f in worlds.glob('*-things.svo') if f.stat().st_size] and not placed:
            raise SystemExit('FAIL: no things where their games put them')
        print(f'PASS: {placed} things where their games put them, in {placedPlaces} places')
        bar = check_things(worlds)
        if bar is not None:
            print(f'PASS: the SCUMM Bar as its scripts answer ({bar} objects: a pirate talked to, not taken; a door opened; no mug out yet)')
        arrived = check_arrivals(worlds)
        if arrived:
            print(f'PASS: {arrived} answers of places whose scripts read the one played as they start, recorded with them there (from 0285), '
                  f'and of places arrived at as a player arrives (from 0293)')
        herring = check_herring(worlds)
        if herring:
            print(f'PASS: {herring} answers of the red herring\'s way recorded: picked up while the seagull is away, given to the troll (from 0292)')
        boxers = check_boxing(worlds)
        if boxers:
            print(f'PASS: the Last Crusade\'s boxing as its scripts set it: {boxers} kinds and the officer\'s, Indy\'s numbers (from 0364)')
        echo = check_echo(worlds)
        if echo:
            print(f'PASS: The Curse of Monkey Island\'s banjo challenge as its scripts set it: rounds from {echo}, its clock, easy and not, 215\'s two choices (from 0503)')
        fists = check_fists(worlds)
        stones = check_stones(worlds)
        if stones:
            print(f'PASS: Fate of Atlantis\'s Thera dig answered by its path and generator, the Sunstone under 1005, room 52\'s Worldstone: {stones} answers (from 0499)')
        lit73 = check_lit73(worlds)
        if lit73:
            print('PASS: Fate of Atlantis\'s Thera dig\'s scene drawn lit, dimmed by the new engine while its generator is stopped (from 0511)')
        wits = check_dig_wits(worlds)
        if wits:
            print(f'PASS: Fate of Atlantis\'s Thera dig off the fists path: the jar\'s fuel, the generator fuelled, 1007 and 1011, 1013 powered by a bead, 1004 on the wits and team paths: {wits} answers (from 0512)')
        reading = check_reading(worlds)
        if reading:
            print(f'PASS: Fate of Atlantis\'s book read on its own screen: its taps, five pages, their prints by the picks 98 draws: {reading} rows (from 0530)')
        lock = check_stone_lock(worlds)
        if lock:
            print(f'PASS: Fate of Atlantis\'s stone lock: room 81\'s grid, its targets by the picks, room 73\'s arrival from it on each path, the pedestal and the stone: {lock} rows (from 0531)')
        hatch = check_desert_dig(worlds)
        if hatch:
            print(f'PASS: Fate of Atlantis\'s desert dig\'s hatch answered by 1011 in, its pictures and 1013 powered: {hatch} rows (from 0542)')
        catPicks = check_cat_picks(worlds)
        if catPicks:
            print(f'PASS: Fate of Atlantis\'s room 7\'s trap\'s and cat\'s figurines answered by the ones the new engine draws (209 and 210): {catPicks} rows (from 0541)')
        dock = check_dock(worlds)
        if dock:
            print(f'PASS: Fate of Atlantis\'s Thera dock: the port official\'s talk by 594 and 591 free, 944 and 990 handed over by 120 and 125, none with both free; 591, 594 and 944 by their values kept: {dock} steps and rows (from 0564)')
        room72 = check_room72(worlds)
        if room72:
            print(f'PASS: Fate of Atlantis\'s room 72 as 178: its arrival from the stone lock\'s screen by the path, opened and not, by 990 taken; 988, 990, 992 and 985 by their values kept: {room72} rows (from 0563)')
        templates = check_template_places(worlds)
        if templates:
            print(f'PASS: Fate of Atlantis\'s labyrinth\'s and catacombs\' cells and room 72\'s 178 to 181 places of their own, 50, 51 and 72 none: {templates} places (from 0562)')
        statues = check_statues(worlds)
        if statues:
            print(f'PASS: Fate of Atlantis\'s room 7\'s cat figurines drawn as its entry draws them, the trap\'s never, 119 gone once the wax cat is taken: {statues} things (from 0510)')
        lost2 = check_lost2(worlds)
        lost3 = check_lost3(worlds)
        if lost3:
            print(f'PASS: Fate of Atlantis\'s wax cat on room 3\'s furnace answered by bit 219: {lost3} answers (from 0486)')
        if lost2:
            print(f'PASS: Fate of Atlantis\'s lump of coal on room 7\'s book and the fallen book answered by bit 218: {lost2} answers (from 0485)')
        if fists:
            print(f'PASS: Fate of Atlantis\'s fist fights as their scripts set them: {fists} fights, Indy\'s numbers, global 72\'s own foe (from 0466)')
        tour = check_stan_tour(worlds)
        if tour:
            print(f'PASS: Monkey Island\'s Stan\'s tour as global script 56 plays it: {tour} steps, bit 28 asked, the compass and his card on his leave to the map (from 0660)')
        circus = check_circus(worlds)
        if circus:
            print(f'PASS: Monkey Island\'s circus\'s talk as its local scripts 207 and 200 play it: {circus} steps, its wait for the pot, 478 paid (from 0508)')
        shop = check_shop_paid(worlds)
        if shop:
            print(f'PASS: Monkey Island\'s shop\'s door\'s and Captain Smirk\'s talks as their scripts play them: {shop} steps, the sword paid 100, the shovel 75, his fee 30 (from 0507)')
        officer = check_officer(worlds)
        if officer:
            print(f'PASS: the Last Crusade\'s officer\'s talk as global 108 plays it: {officer} steps, his fights\' openings, pass 337 handed over (from 0373)')
        hat = check_big_hat(worlds)
        if hat:
            print(f'PASS: Monkey Island 2\'s woman in the big hat\'s talk as its local 209 plays it: {hat} steps, her leaflet given, her ways by the money, its count named, her voyage paid (from 0468)')
        tree = check_great_tree(worlds)
        if tree:
            print(f'PASS: Monkey Island 2\'s woodsmith\'s reinforced oar for the broken oar as his local 201 gives it: {tree} answers (from 0479)')
        stools = check_bar_stool(worlds)
        if stools:
            print(f'PASS: Monkey Island 2\'s bar stool by what the mug holds and its pieces of the map counted, as rooms 39 and 40 and global 109 have them: {stools} answers (from 0484)')
        crates = check_crate(worlds)
        if crates:
            print(f'PASS: Monkey Island 2\'s swamp\'s crate used by Wally taken, the voyage to LeChuck\'s fortress, as room 20 has it: {crates} answers (from 0528)')
        doors = check_fortress(worlds)
        if doors:
            print(f'PASS: Monkey Island 2\'s fortress\'s huge door and doggie door walked through by the doggie door open, as room 73 has them: {doors} answers (from 0529)')
        henry = check_henry(worlds)
        if henry:
            print(f'PASS: the Last Crusade\'s cells as their scripts lock and leave them, of {henry} answers with a value kept: the key, Henry found, the guards\' passes let go (from 0374)')
        alarm = check_alarm(worlds)
        captor = check_captor(worlds)
        if captor:
            print(f'PASS: the Last Crusade\'s captor\'s talk as global 104 plays it: {captor} steps, the fight, the diary or the old book taken (from 0375)')
        if alarm:
            print(f'PASS: the Last Crusade\'s alarm by Henry\'s cell as room 31\'s 466 lets it go: {alarm} answers of a pass used with it (from 0375)')
        capture = check_capture(worlds)
        if capture:
            print(f'PASS: the Last Crusade\'s capture as Henry\'s cell is left with the alarm armed: his captor\'s talk, {capture} steps ending in the capture (from 0376)')
        tied = check_tied(worlds)
        if tied:
            print(f'PASS: the Last Crusade\'s room 25 after the capture: its door by its lock, its fireplace by Henry found taking everything, {tied} answers (from 0377)')
        room77 = check_room77(worlds)
        if room77:
            print(f'PASS: the Last Crusade\'s room 77 by Henry found and the diary\'s owner: its gate and motorcycle, the diary given to Henry\'s captor, {room77} answers and steps (from 0410)')
        checkpoint = check_checkpoint(worlds)
        if checkpoint:
            print(f'PASS: the Last Crusade\'s road\'s first checkpoint (room 185): the ride there with the diary taken, its guard\'s talk ending talked past or in a fight, {checkpoint} answers and steps (from 0411)')
        checkpoints = check_checkpoints(worlds)
        if checkpoints:
            print(f'PASS: the Last Crusade\'s road\'s checkpoints 186 to 192: each a place, its guard\'s talk ending in a fight or talked past, {checkpoints} steps (from 0440)')
        bowl = check_bowl(worlds)
        if bowl:
            print(f'PASS: the Last Crusade\'s zeppelin\'s bowl (room 38, 582) a thing, not a door, {bowl} answers (from 0441)')
        henry = check_switch(worlds)
        if henry:
            print(f'PASS: the Last Crusade\'s switch to Henry and back (its verbs 34 and 33) on its panel, drawn only where offered, {henry} verbs (from 0442)')
        bowl_talk = check_bowl_talk(worlds)
        radioman = check_radioman(worlds)
        trials = check_trials(worlds)
        marks = check_marks(worlds)
        if marks:
            print(f'PASS: the Last Crusade\'s marks (246, 842) by room 142\'s 350 and room 164\'s 513 once each, {marks} answers (from 0570)')
        if trials:
            print(f'PASS: the Last Crusade\'s Grail temple\'s trials (rooms 83 to 85) and its grid by its six words, {trials} safe cells reached (from 0471)')
        if radioman:
            print(f'PASS: the Last Crusade\'s zeppelin\'s radioman (room 40, global 78) by his talk\'s ends and room 39\'s 584 by him away, {radioman} steps and answers (from 0455)')
        if bowl_talk:
            print(f'PASS: the Last Crusade\'s zeppelin\'s bowl\'s talk (room 38, local 202) by its four questions, each kept, {bowl_talk} steps (from 0454)')
        berlin = check_berlin(worlds)
        if berlin:
            print(f'PASS: the Last Crusade\'s Berlin (room 46): global 117\'s cut-scenes, the diary given back, its choice, the things shown with no cancel, the game\'s end and the way on to room 35, {berlin} steps (from 0425)')
        zeppelin = check_zeppelin(worlds)
        if zeppelin:
            print(f'PASS: the Last Crusade\'s zeppelin\'s ticket taker (room 39): global 93\'s talk, its ends a fight or a ticket shown, {zeppelin} steps (from 0426)')
        flight = check_flight(worlds)
        if flight:
            print(f'PASS: the Last Crusade\'s biplane: its flight\'s {flight} numbers as room 70\'s scripts hold them (from 0426)')
        roads = check_road(worlds)
        if roads:
            print(f"PASS: Full Throttle's road as INSANE has it: {roads} enemies, 8 weapons and the bare hand, Ben's limit (from 0388)")
        rides = check_ride(worlds)
        if rides:
            print(f"PASS: Full Throttle's road ridden as global 82 plays it on: {7 if exported_since(worlds, 'ft', 43) else 6} ways onto it, {rides} ends, the weapons named (from 0389; from 0451 by the gates kept, the mine road)")
        through = check_given_through(worlds)
        if through:
            print(f'PASS: {through} answers of people given to as their games give to them, through a thing, recorded (from 0294)')
        lit = check_lit_people(worlds)
        if lit:
            print(f"PASS: the mansion's and Zak's {lit} people in their colours (not the lights-off grey)")
        # (A door in a part of the place the game joins by a script is gone
        # through from as near as the walk boxes allow; The Dig's tram cars are
        # called, not gone through: the rides check.)
        output = sandbox(exe, worlds, 'doors', shots, tmp)
        d = re.search(r'selftest doors: (\d+) tried, (\d+) through .*?(\d+) elsewhere, (\d+) short.*?(\d+) with no spot a tap finds them, (\d+) from as near', output)
        # (Some doors only from as near as the walk allows, not most; from 0194
        # every door a tap finds walked to: one in a hundred short at most.)
        # (From 0204 none elsewhere: each door to its own place. From 0356 but
        # Loom's castle's way in, room 43's 639, a way by a value kept: to room
        # 45, not its map's 44, once the doors before it have come into rooms
        # 45 to 47, as in the game.)
        castle = 1 if exported_since(worlds, 'loom', 33) and (worlds/'loom-43.svw').exists() else 0
        # (From 0471 the Last Crusade's room 81's 858: on through room 82's
        # cut-scene into room 83, as its game goes on.)
        castle += 1 if exported_since(worlds, 'indy3', 56) and (worlds/'indy3-83.svw').exists() else 0
        # (From 0477 Day of the Tentacle's lobby door to the yard, room 47's
        # 472, walked undisguised: its guard's local script 208 takes him to
        # the zoo, room 51.)
        castle += 1 if exported_since(worlds, 'tentacle', 60) else 0
        # (From 0478 Full Throttle's cave ramp, room 49's 258, with the goggles
        # had: global script 139, then 129 into the gorge, room 45.)
        castle += 1 if exported_since(worlds, 'ft', 44) else 0
        # (From 0635 Full Throttle's room 64's 351 walked without bit 58: room
        # 65's local script 2007 and global script 201 throw the one played
        # out to room 62.)
        castle += 1 if exported_since(worlds, 'ft', 55) else 0
        # (From 0633 doors held as their games hold them then, on their own
        # line: Corley Motors' 321 before the kick, the minefield's way back
        # where a mine stops the walk; two at most, none before ft v53.)
        # (From 0634 per game, so that another game's held door cannot use
        # Full Throttle's allowance: each held door's own warning counted by
        # its game; Full Throttle's at most its cap (2 from ft v53: 61's 321
        # and 95's 467; 0634's map changes add none), every other game's none,
        # and the count the same as the line's total, which the 99% rule
        # keeps using.)
        dh = re.search(r'selftest doors held: (\d+) of them held', output)
        held = int(dh.group(1)) if dh else 0
        heldBy = {}
        for gid in re.findall(r'SCUMMVERSE sandbox door ([a-z0-9]+)-\d+ object \d+: held as its game holds it then', output):
            heldBy[gid] = heldBy.get(gid, 0) + 1
        # (From 0635 Full Throttle's walks its things file refuses then, by
        # values kept: 45's 237 off the bike, 64's 350 without bit 308, 66's 362
        # without 58; 5 from ft v55.)
        # (From 0636 70's 372 without its class 28 too: 6 from ft v56.)
        heldCaps = {'ft': 6 if exported_since(worlds, 'ft', 56) else 5 if exported_since(worlds, 'ft', 55) else 2 if exported_since(worlds, 'ft', 53) else 0}
        overHeld = sorted(gid for gid, n in heldBy.items() if n > heldCaps.get(gid, 0))
        if overHeld or sum(heldBy.values()) != held:
            raise SystemExit(f'FAIL: doors held as their games hold them: {heldBy} (caps {heldCaps}, every other game none), '
                             f'{sum(heldBy.values())} warned of, {held} on its line' + (f'; over its cap: {", ".join(overHeld)}' if overHeld else '') + '\n' + output[-2000:])
        if not d or (int(d.group(2)) + int(d.group(3)) + held) * 100 < int(d.group(1)) * 99 or not 0 < int(d.group(6)) * 10 < int(d.group(1)) \
                or int(d.group(4)) * 100 > int(d.group(1)) or int(d.group(3)) > castle:
            raise SystemExit('FAIL: doors\n' + output[-2000:])
        # (The mansion's doors open as one goes through, where its game opens
        # them; the door back stands open.)
        o = re.search(r'selftest doors opening: (\d+) of (\d+) seen opening, (\d+) of (\d+) left open behind, (\d+) of (\d+) doors back open on arrival, (\d+) of (\d+) the game', output)
        if (worlds/'maniac-1.svw').exists() and (not o or int(o.group(2)) == 0 or int(o.group(6)) == 0 or o.group(1) != o.group(2) or o.group(3) != o.group(4)
                                                 or o.group(5) != o.group(6) or o.group(7) != o.group(8)):
            raise SystemExit('FAIL: doors opening\n' + output[-2000:])
        if o:
            print(f'PASS: the mansion\'s doors, each from as the game leaves it: {o.group(1)} seen opening as gone through and left open, '
                  f'{o.group(5)} doors back open on arrival, {o.group(7)} the game does not open left as they were')
        print(f'PASS: through the doors of every place (tapped where a tap finds them, walked to, gone through): {d.group(2)} of {d.group(1)} through, '
              f'{d.group(3)} elsewhere, {d.group(4)} short ({d.group(6)} from as near as the walk boxes allow); {d.group(5)} with no spot of their own')
        # (From 0202) A place with no way on (its game leaves it by a script):
        # a tap at its edge back the way they came, every time. (From 0204 any
        # place with no way back to where they came from, however far in: from
        # a place further in too, back to the door first come through.)
        b = re.search(r'doors with no way on: (\d+) arrived at, (\d+) back by a tap on the arrow at the left \((\d+) of (\d+) from a place further in\)', output)
        if not b or b.group(1) != b.group(2) or b.group(3) != b.group(4) or (int(b.group(1)) > 8 and b.group(4) == '0'):
            raise SystemExit('FAIL: no way back from a place with no way on\n' + output[-2000:])
        print(f'PASS: {b.group(1)} arrivals at places with no way back, each back the way they came by a tap on the arrow drawn at the left (a tap at the other edge walks); {b.group(3)} of them from a place further in')
        # (From 0202) The other games' switched doors (Monkey Island's, Indy 3's):
        # gone through open, the door back open too.
        sw = re.search(r'doors switched: (\d+) gone through open, (\d+) with the door back open', output)
        if not sw or sw.group(1) != sw.group(2) or ((worlds/'monkey-25.svw').exists() and sw.group(1) == '0'):
            raise SystemExit('FAIL: switched doors back\n' + output[-2000:])
        print(f'PASS: {sw.group(1)} switched doors gone through open, the door back open too')
        # (From 0272) Each door an answer makes untouchable or touchable, before
        # and after it: made untouchable no door (a tap there no tap on it, no
        # way through it), kept so; a door again once another answer makes it
        # touchable; those whose games make them so only in a state the new
        # engine does not play, doors all the same.
        td = re.search(r'selftest doors touched: (\d+) records of (\d+) doors .*?; (\d+) made untouchable no door then .*?(\d+) of them kept so .*?, (\d+) made touchable again .*?; '
                       r'(\d+) made touchable a door then; (\d+) whose games .*?; (\d+) failed', output)
        if not td or td.group(8) != '0' or ((worlds/'zak-25.svw').exists() and (td.group(3) == '0' or td.group(4) == '0' or td.group(5) == '0')):
            raise SystemExit('FAIL: doors answers make untouchable or touchable\n' + output[-2000:])
        print(f'PASS: {td.group(1)} records of {td.group(2)} doors answers make untouchable or touchable: {td.group(3)} made untouchable no door then (no tap on it, '
              f'no way through it; {td.group(4)} kept so through a save and a load), {td.group(5)} a door again once another answer made it touchable; {td.group(6)} made touchable '
              f'a door then; {td.group(7)} a door all the same (their games make them so only in a state the new engine does not play)')
        # (From 0280) Each door its game starts untouchable until an answer
        # there opens it: no door at the start (a tap there no tap on it, no
        # way through it), a door once that answer is given, kept so; those
        # whose games open them otherwise (by the way one arrives, or on their
        # own), those only answers elsewhere open and those their games start
        # touchable, doors from the start.
        ts = re.search(r'selftest doors start shut: (\d+) doors .*?; (\d+) a door once that answer is given \((\d+) kept so .*?\); (\d+) set aside .*? and (\d+) opened only by answers '
                       r'elsewhere, doors from the start, as are (\d+) an answer makes touchable', output)
        if not ts or ts.group(1) != ts.group(2) or ts.group(2) != ts.group(3) or ((worlds/'zak-25.svw').exists() and ts.group(1) == '0'):
            raise SystemExit('FAIL: doors their games start untouchable\n' + output[-2000:])
        print(f'PASS: {ts.group(1)} doors their games start untouchable until an answer there: no door at the start (no tap on it, no way through it), a door once it is '
              f'given ({ts.group(3)} kept so through a save and a load); {ts.group(4)} set aside (their games open them otherwise), {ts.group(5)} opened only from elsewhere '
              f'and {ts.group(6)} started touchable, doors from the start')
        output = sandbox(exe, worlds, 'wander', shots, tmp, wanderers=True)
        print('PASS: everyone out; those coming in shown; where everyone is kept')
        # (From 0230) Never two of anyone (by name: another game's of the
        # same name), in no place nor on the stage; with two games of the
        # same people here, two of one person sent here shown once (and not
        # beside one of them played); Monkey Island's lead played, the others
        # of his name kept out.
        t = re.search(r"never two of anyone: (\d+) places checked with nobody twice \((\d+) twice\), (\d+) on the stage twice, (\d+) of the one played's name came in "
                      r"\((\d+) of (\d+) kept out\); (.+?) of games (-?\d+) and (-?\d+) sent here: (\d+) of 2 stepped aside", output)
        if not t or int(t.group(1)) == 0 or any(t.group(i) != '0' for i in (2, 3, 4)) or t.group(5) != t.group(6) \
                or (twins and (t.group(7) == 'nobody' or t.group(10) != '2')) or (monkeys and t.group(6) == '0'):
            raise SystemExit('FAIL: wanderers: two of one person\n' + output[-2000:])
        print(f'PASS: never two of anyone: {t.group(1)} places with nobody twice, nobody twice on the stage; {t.group(7)} of two games sent here, '
              f'{t.group(10)} of 2 stepped aside; {t.group(6)} of the one played\'s name kept out')
        # Each game's own verb panel (exported from its start): every verb
        # chosen, used on the things there, kept.
        output = sandbox(exe, worlds, 'verbs', shots, tmp)
        panels = int(re.search(r'selftest verbs: (\d+) panels', output).group(1))
        exported = len([f for f in worlds.glob('*-ui.svi') if f.stat().st_size])  # (an emptied one is none)
        if panels != exported:
            raise SystemExit(f'FAIL: {panels} verb panels shown of {exported} exported')
        print(f'PASS: {panels} games\' own verb panels: each verb chosen; look, open, close, push, pick up; kept')
        # (From 0639) Each game's records played from its own seeds (every
        # random source and the clocks that draw from them, from its id;
        # nothing carried as it begins): the verbs selftest again with another
        # random_seed, in a folder of its own, every game's counts of its
        # records the same. Before 0639 where one game's guests stood followed
        # the draws of the games before it (The Curse's two things 838 or 834
        # of 910 by the seed asked for).
        apart = Path(tmp)/'seed-4243'
        (apart/'shots').mkdir(parents=True, exist_ok=True)
        other = sandbox(exe, worlds, 'verbs', apart/'shots', apart, seed=4243)
        counted = r"selftest ([^:!\n]+?): (\d+) of (\d+) records of"
        first, second = re.findall(counted, output), re.findall(counted, other)
        if not first or first != second or 'SCUMMVERSE sandbox selftest PASS' not in other:
            raise SystemExit('FAIL: a game\'s records counted by the seed asked for: ' +
                             '; '.join(f'{x[0]} {x[1]}/{x[2]} vs {y[0]} {y[1]}/{y[2]}' for x, y in zip(first, second) if x != y))
        print(f'PASS: from 0639 {len(first)} games\' and their two things\' counts of their records the same at random_seed 4242 and 4243 (each from its own seeds)')
        # (From 0272) With a verb chosen, a door an answer made untouchable is
        # no tap on it either: the verb not used on it, not gone through.
        tv = re.search(r'selftest doors touched: .*?; (\d+) made untouchable no door then \(a tap there not on its way through it, (\d+) with a verb chosen not used on it either.*?(\d+) failed', output)
        if not tv or tv.group(3) != '0' or ((worlds/'zak-25.svw').exists() and tv.group(2) == '0'):
            raise SystemExit('FAIL: a verb on a door an answer made untouchable\n' + output[-2000:])
        print(f'PASS: {tv.group(2)} taps with a verb chosen on doors answers made untouchable: the verb not used on them, not gone through, as their games leave them')
        # (From 0280) So too a door its game starts untouchable until an answer there.
        tz = re.search(r'selftest doors start shut: (\d+) doors .*?, (\d+) with a verb chosen not used on it either', output)
        if not tz or ((worlds/'zak-25.svw').exists() and tz.group(2) == '0'):
            raise SystemExit('FAIL: a verb on a door its game starts untouchable\n' + output[-2000:])
        print(f'PASS: {tz.group(2)} taps with a verb chosen on doors their games start untouchable: the verb not used on them, not gone through')
        # (From 0276) A thing given back that an answer of two there uses up
        # (Fate of Atlantis's ladder: on room 48's broken stairway, in room
        # 18's hole): taken, used up (no thing where it lay: not taken
        # twice), given back, used up again, each kept through a save and a
        # load. Room 18's once its things file has the hole's ladder's
        # answers (atlantis-v30).
        gb = re.search(r'selftest given back: (\d+) of (\d+) answers .*?; (\d+) not tried .*?, (\d+) no loop .*?; (\d+) failed', output)
        if not gb or gb.group(5) != '0' or int(gb.group(1)) + int(gb.group(3)) + int(gb.group(4)) != int(gb.group(2)) or ((worlds/'atlantis-48.svw').exists() and gb.group(1) == '0') or \
                ((worlds/'atlantis-v30.svx').exists() and int(gb.group(1)) < 3):
            raise SystemExit('FAIL: a thing given back that an answer uses up\n' + output[-2000:])
        print(f'PASS: {gb.group(1)} of {gb.group(2)} answers giving back a thing an answer of two uses up, played in turn: given back, used up again, '
              f'never a second one where it lay; kept through a save and a load')
        # (From 0290) A thing a later game's answer takes or gives that its
        # place has no picture of (Day of the Tentacle's hamster, room 42;
        # Monkey Island's bananas, room 25): carried by its name, drawn in its
        # slot, kept through a save and a load (before, refused). Zak's
        # CashCard (room 1), given by an answer of two that leaves it a
        # picture of its own where it lay: so once given, entered again and
        # read back (before, drawn there again, carried); and its living room
        # (room 2) answered past its first cut-scene, where its export is
        # 0290's (zak-v33 or later). (From 0393, zak-v34) Lou's Loans (room 7):
        # its six things sold by Pick up only with the CashCard carried, the
        # tool kit opened carried handing over its four things, its wire
        # cutters taking the bobby pin sign (room 5), all kept through a save
        # and a load: 7 of 7 where rooms 1, 5 and 7 are exported. (From 0394,
        # zak-v35) Give, as its sentence script gives: the CashCard given to
        # the bus driver (room 3, a thing of class 4, its entry 19) and to
        # Annie (room 6): 2 of 2 where rooms 3 and 6 are exported. (From 0395,
        # zak-v36) the plane's cabin (room 11) played aboard: the toilet paper
        # taken there as a player takes it, the flight not landing with them
        # up from their seat, the seat used sitting them again, then landing:
        # 1 of 1 where the cabin and an airport are exported. (From 0396,
        # zak-v37) the cabin's stewardess as its scripts play her (the
        # peanuts given boarding, the bathroom's box by its door, the sink
        # clogged and overflowing, the call button, the galley cooking, the
        # cushion, the lighter, the bins and the oxygen tank, her rounds' ends,
        # landing) where Zak's home (room 2) is exported too, and the peanuts
        # given to Seattle's squirrel where Seattle (room 12) is: 1 of 1 each.
        # (From 0447, zak-v38) Seattle's tree (room 12, 267) shut until its
        # bark is pried loose with a thing of class 2 once the squirrel is fed
        # (147 kept), then up into it (room 13) by a tap, where rooms 12 and 13
        # are exported; the blue crystal (room 129, 55) refused in the dark and
        # taken once 21 is used there, where room 129 is: 1 of 1 each.
        # (From 0459, zak-v39) the fire inside the tree (room 13): its door into
        # the crystal's chamber (281) shut until the drawing (282) is used
        # with 25 while the fire burns (153 at 4: a log, the branch, the
        # lighter), then into it by a tap, where rooms 13 and 129 are: 1 of 1.
        # (From 0292) Monkey Island's red herring as a player gets it: the
        # dock's door shut, a step on the plank sends nothing off; opened,
        # the herring refused while the seagull sits on it; each step sends
        # the gull away (out of sight) for its game's while (72, 102, then 246
        # ticks), refused again once it is back, nothing more until stepped
        # off and on again; the third time taken while the gull is away,
        # walked to from the plank: carried, the gull gone for good; kept
        # through a save and a load. Then given to the bridge's troll: his
        # line, the herring gone for good, the path across touchable, the one
        # played across the bridge on the map; kept. Wherever Monkey Island's
        # export is of 0292's version (monkey-v35); before, nothing gave it.
        hr = re.search(r'selftest herring: (\d+) of (\d+) red herrings .*?\((\d+) times sent off .*?; taken while the gull is away (\d+), kept (\d+); '
                       r'given to the troll (\d+)\); (\d+) failed', output)
        monkey35 = exported_since(worlds, 'monkey', 35) and (worlds/'monkey-41.svw').exists()
        if not hr or hr.group(7) != '0' or (monkey35 and (hr.group(1) != '1' or hr.group(2) != '1' or hr.group(3) != '3' or hr.group(5) != '1' or
                                                          ((worlds/'monkey-57.svw').exists() and (worlds/'monkey-85.svw').exists() and hr.group(6) != '1'))):
            raise SystemExit('FAIL: Monkey Island\'s red herring as a player gets it (export Monkey Island again: tools/export_worlds.py)\n' + output[-2000:])
        if hr.group(2) != '0':
            print(f'PASS: Monkey Island\'s red herring: refused while the seagull sits on it, the gull sent off by {hr.group(3)} steps on the dock\'s plank, each its '
                  f'game\'s while, taken while it is away, kept; given to the troll {hr.group(6)}: across his bridge')
        nm = re.search(r'selftest named: (\d+) of (\d+) things .*?, (\d+) kept through a save and a load; (\d+) failed', output)
        if not nm or nm.group(4) != '0' or nm.group(1) != nm.group(2) or nm.group(3) != nm.group(1) or ((worlds/'tentacle-42.svw').exists() and nm.group(1) == '0'):
            raise SystemExit('FAIL: things with no picture of their own carried by their names\n' + output[-2000:])
        print(f'PASS: {nm.group(1)} things later games\' answers take or give with no picture of their own carried by their names, drawn in their slots, kept')
        # (From 0294) Things later games' answers give that their places'
        # scenes list not (no box: their things files' icons drawn nowhere),
        # as a player gets them: carried by their names, drawn in their slots,
        # kept (Monkey Island's gunpowder, room 8, 105, its kegs picked up,
        # among them where its export is 0294's or later: monkey-v37); and
        # people given to through a thing as a player gives (Monkey Island's
        # poodles, Monkey Island 2's cartographer, Day of the Tentacle's Red
        # Edison, where their exports are 0294's: before, their usual answers).
        ul = re.search(r'selftest unlisted: (\d+) of (\d+) things .*?, (\d+) kept through a save and a load; (\d+) failed', output)
        if not ul or ul.group(4) != '0' or ul.group(1) != ul.group(2) or ul.group(3) != ul.group(1) or \
                (exported_since(worlds, 'monkey', 37) and (worlds/'monkey-8.svw').exists() and ul.group(1) == '0'):
            raise SystemExit('FAIL: things given that their places\' scenes list not carried by their names (export again: tools/export_worlds.py)\n' + output[-2000:])
        print(f'PASS: {ul.group(1)} things later games\' answers give that their places\' scenes list not carried by their names, drawn in their slots, kept')
        gt = re.search(r'selftest given through: (\d+) own answers .*?, (\d+) to one of the cast, .*?; (\d+) of (\d+) played as a player gives .*?, (\d+) kept through a save and a load; (\d+) failed', output)
        throughCases = sum(exported_since(worlds, game, version) and (worlds/f'{game}-{room}.svw').exists() and (worlds/f'{game}-{lies}.svw').exists()
                           for game, version, room, lies in (('monkey', 37, 36, 41), ('monkey2', 36, 8, 8), ('tentacle', 35, 16, 34)))
        if not gt or gt.group(6) != '0' or gt.group(3) != gt.group(4) or gt.group(5) != gt.group(3) or int(gt.group(4)) < throughCases:
            raise SystemExit('FAIL: people given to as their games give to them, through a thing (export again: tools/export_worlds.py)\n' + output[-2000:])
        print(f'PASS: {gt.group(1)} own answers of Give to a thing of a place and {gt.group(2)} to one of the cast as their games give to their people; {gt.group(3)} played as a player gives, kept')
        # (From 0296) A later game's values kept, as a player plays them
        # (kWorldValueReaders, kWorldValueArrivals), where Monkey Island's
        # export is 0296's (monkey-v38): its ghost crew (room 73) tickled with
        # the ghost feather (room 75) twice, the jug of grog shown the second
        # time and picked up; its captain's chest (room 7) opened with the
        # small key (room 14) through its cabinet, looked in: the piece of
        # paper and the cinnamon sticks given only with its lid open; its
        # SCUMM Bar's mugs (room 28) there only with the trials done, one
        # picked up; each kept through a save and a load. Before, none of
        # these was ever given or shown.
        kv = re.search(r'selftest kept values: (\d+) of (\d+) later games\' answers .*?, (\d+) kept through a save and a load; (\d+) failed', output)
        keptCases = sum(exported_since(worlds, 'monkey', 38) and all((worlds/f'monkey-{room}.svw').exists() for room in rooms) for rooms in ((73, 75), (7, 14), (28,)))
        if not kv or kv.group(4) != '0' or kv.group(1) != kv.group(2) or kv.group(3) != kv.group(1) or int(kv.group(2)) < keptCases:
            raise SystemExit('FAIL: a later game\'s values kept as a player plays them (export Monkey Island again: tools/export_worlds.py)\n' + output[-2000:])
        print(f'PASS: {kv.group(1)} of a later game\'s answers and places by a value kept played as a player plays them (Monkey Island\'s ghost crew\'s jug, '
              f'captain\'s chest, SCUMM Bar\'s mugs with the trials done), kept')
        # (From 0297) Monkey Island's trials as a player plays them, where its
        # export is 0297's (monkey-v39): the treasure dug with the shovel (the
        # T-shirt given, the trial counted once), the idol picked up under the
        # harbour (carried up the ladder onto the dock, room 83, its way to the
        # harbour street), in either order and as the last of three, each
        # through a save and a load; then the SCUMM Bar's mugs, one filled at the
        # kitchen's barrel, melting as its script melts it where the one played
        # is, poured into another, drunk at Otis's lock (Otis freed and gone
        # from the jail), and one left to melt back onto the bar's table.
        # Before, the dig gave nothing, the idol could not be taken and no mug
        # ever held grog.
        tr = re.search(r"selftest Monkey Island's trials: (\d+) of (\d+) orders played as a player plays them .*?, (\d+) kept through saves and loads; (\d+) failed", output)
        trialCases = 3 if exported_since(worlds, 'monkey', 39) and all((worlds/f'monkey-{room}.svw').exists() for room in (64, 42, 83, 33, 28, 41, 31, 34)) else 0
        if not tr or tr.group(4) != '0' or tr.group(1) != tr.group(2) or tr.group(3) != tr.group(1) or int(tr.group(2)) < trialCases:
            raise SystemExit('FAIL: Monkey Island\'s trials and its grog as a player plays them (export Monkey Island again: tools/export_worlds.py)\n' + output[-2000:])
        print(f'PASS: {tr.group(1)} orders of Monkey Island\'s trials played as a player plays them (the treasure dug, the idol brought up onto the dock, each counted once; '
              f'the SCUMM Bar\'s mugs, the grog filled, melting, poured and drunk at Otis\'s lock), kept')
        # (From 0298) Monkey Island's insult sword fighting as a player plays
        # it, where its export is 0298's (monkey-v40, its fight file): the
        # trainer's training, the Sword Master's talk and her refusals,
        # pirates met on the map and fought, by its rules, until every
        # comeback is known and three are won, her fight lost and won (the
        # T-shirt, the first trial counted), with the other two all three
        # trials and the SCUMM Bar's mugs; through saves and loads. Before,
        # she was a door to room 44 and no fight could be played.
        sf = re.search(r"selftest Monkey Island's sword fighting: (\d+) of (\d+) steps played as a player plays them .*?, (\d+) kept through saves and loads; (\d+) fights \((\d+) won\), (\d+) comebacks learned; (\d+) failed", output)
        fightCases = 5 if exported_since(worlds, 'monkey', 40) and (worlds/'monkey-duel.svd').exists() and all((worlds/f'monkey-{room}.svw').exists() for room in (43, 61, 85, 44, 64, 42, 83, 28)) else 0
        if not sf or sf.group(7) != '0' or sf.group(1) != sf.group(2) or sf.group(3) != sf.group(1) or int(sf.group(2)) < fightCases or (fightCases and sf.group(6) != '16'):
            raise SystemExit('FAIL: Monkey Island\'s insult sword fighting as a player plays it (export Monkey Island again: tools/export_worlds.py)\n' + output[-2000:])
        print(f'PASS: {sf.group(1)} steps of Monkey Island\'s insult sword fighting played as a player plays them ({sf.group(4)} fights, {sf.group(5)} won, '
              f'{sf.group(6)} comebacks learned from pirates; the Sword Master beaten, the three trials counted), kept')
        # (From 0300) Leftovers as a player meets them, where Monkey Island's
        # export is 0300's (monkey-v41): the poodles' meat put back in the
        # kitchen (taken again there), the troll no door (walked to, nobody
        # across), no arrow back into the water from the dock nor onto it, the
        # jail's cells and locks answered by Otis and the rat freed (grog on
        # Otis himself frees him; a second mug at his lock does not free him
        # again; a mug put back mid-sentence lets the sentence go; a damaged
        # holder let go); Monkey Island 2's Captain Dread asleep again each
        # time his place is entered. Before: the meat lost, the troll a door
        # across the bridge, the arrow into the water, the cells locked.
        lo = re.search(r"selftest put back and answered so: (\d+) of (\d+) played as their games play them .*?, (\d+) kept through saves and loads; (\d+) failed", output)
        leftCases = (4 if exported_since(worlds, 'monkey', 41) and all((worlds/f'monkey-{room}.svw').exists() for room in (36, 41, 57, 42, 83, 33, 31, 28)) else 0) + \
            (1 if all((worlds/f'monkey2-{room}.svw').exists() for room in (22, 23)) else 0)
        if not lo or lo.group(4) != '0' or lo.group(1) != lo.group(2) or int(lo.group(2)) < leftCases:
            raise SystemExit('FAIL: Monkey Island\'s meat, troll, dock or jail, or Monkey Island 2\'s Captain Dread, not as their games play them (export Monkey Island again: tools/export_worlds.py)\n' + output[-2000:])
        print(f'PASS: {lo.group(1)} leftovers played as their games play them (Monkey Island\'s meat put back in the kitchen, its troll no door, no way back into the water, '
              f'its jail\'s cells by their prisoners freed; Monkey Island 2\'s Captain Dread asleep again), {lo.group(3)} kept')
        # (From 0316) What comes after Monkey Island's three trials as a
        # player plays it, where its export is 0316's (monkey-v42, its talks
        # file and the places of its ways there): the dock by each way there
        # (the idol brought up as the last trial and before it; the ways onto
        # it from under the archway, the lookout and the map's town, by the
        # trials, the ghost ship and the crew; Stan's, to the ship's deck), the
        # Sword Master given the note and talked to once beaten, Meathook's
        # island crossed on its cable and his talk, test and beast; choices
        # tapped as a player taps them, through saves and loads. Before, the
        # dock showed nothing of it and its ways led to the harbour street
        # whatever was done.
        at = re.search(r"selftest Monkey Island after its trials: (\d+) of (\d+) played as a player plays them .*?, (\d+) choices tapped, (\d+) kept through saves and loads; (\d+) failed", output)
        after42 = exported_since(worlds, 'monkey', 42) and (worlds/'monkey-talks.svq').exists() and \
            all((worlds/f'monkey-{room}.svw').exists() for room in (42, 83, 33, 35, 38, 85, 19, 61, 48, 37, 29))
        if not at or at.group(5) != '0' or at.group(1) != at.group(2) or \
                (after42 and (int(at.group(2)) < 8 or int(at.group(3)) < 12 or int(at.group(4)) < 8)):
            raise SystemExit('FAIL: Monkey Island after its trials not as its game plays it (export Monkey Island again: tools/export_worlds.py)\n' + output[-2000:])
        print(f'PASS: {at.group(1)} of what comes after Monkey Island\'s trials played as a player plays it (the dock by each way there, the Sword Master\'s note '
              f'and her talk once beaten, Meathook\'s cable, talk, test and beast), {at.group(3)} choices tapped, {at.group(4)} kept')
        # (From 0473) Monkey Island's town and its Governor's mansion as a
        # player comes to them, where its export is 0473's (monkey-v43): the
        # high street's doors each into its own room (the alley, the archway's
        # street, the jail, the store once opened, the church) and back, its
        # other archway no door; the poodles given the meat plain (put back,
        # awake), then drugged with the yellow petal either way (class 6 kept):
        # asleep (bit 15), the meat back in the kitchen, the mansion's door a
        # way into its foyer, through a save and a load. Before, every door of
        # the high street led into the church, and the poodles never slept.
        mn = re.search(r"selftest Monkey Island's town and mansion: (\d+) of (\d+) played as a player plays them .*?, (\d+) walked through; .*?\), (\d+) kept through saves and loads; (\d+) failed", output)
        town43 = exported_since(worlds, 'monkey', 43) and all((worlds/f'monkey-{room}.svw').exists() for room in (34, 30, 31, 32, 35, 78))
        mansion43 = exported_since(worlds, 'monkey', 43) and all((worlds/f'monkey-{room}.svw').exists() for room in (36, 41, 53, 201))
        if not mn or mn.group(5) != '0' or mn.group(1) != mn.group(2) or int(mn.group(2)) < town43 + mansion43 or \
                (town43 and int(mn.group(3)) < 5) or (mansion43 and int(mn.group(4)) < 1):
            raise SystemExit('FAIL: Monkey Island\'s town and mansion not as its game plays them (export Monkey Island again: tools/export_worlds.py)\n' + output[-2000:])
        print(f'PASS: {mn.group(1)} of Monkey Island\'s town and mansion played as a player plays them (the high street\'s doors, {mn.group(3)} walked through; '
              f'the poodles put to sleep by the drugged meat, the mansion entered), {mn.group(4)} kept')
        # (From 0474) Monkey Island's foyer's first visit as a player comes to
        # it, where its export is 0474's (monkey-v44): its door (632) opened
        # and walked to, the cut-scene of room 53's local script 210: four
        # things given (889 to 892), the hole (886) touchable, bit 481 and the
        # door's class 6 kept (shut, opening no more), through a save and a
        # load. Before, the walk to it did nothing, and the hole was never
        # touchable.
        fy = re.search(r"selftest Monkey Island's foyer: (\d+) of (\d+) played as a player plays them .*?, (\d+) things given, .*?\), (\d+) kept through saves and loads; (\d+) failed", output)
        foyer44 = exported_since(worlds, 'monkey', 44) and (worlds/'monkey-53.svw').exists()
        if not fy or fy.group(5) != '0' or fy.group(1) != fy.group(2) or int(fy.group(2)) < foyer44 or \
                (foyer44 and (int(fy.group(3)) < 4 or int(fy.group(4)) < 1)):
            raise SystemExit('FAIL: Monkey Island\'s foyer not as its game plays it (export Monkey Island again: tools/export_worlds.py)\n' + output[-2000:])
        print(f'PASS: {fy.group(1)} of Monkey Island\'s foyer played as a player first comes to it (its door walked to once open, '
              f'{fy.group(3)} things given, the hole touchable, the door shut for good), {fy.group(4)} kept')
        # (From 0491) Monkey Island's thievery trial to its end, where its
        # export is 0491's (monkey-v45): the storekeeper's mints by Otis met
        # and a piece of eight; Otis given the mints, his class 6 gone and his
        # talk begun, then the repellent for his cake; the cake opened; the
        # hole walked into with the file, the idol carried; the sheriff at the
        # foyer's door, the one played under the harbour; through a save and a
        # load. Before, the mints were never sold, Otis never took them, the
        # cake never came, and the idol walked out of the foyer.
        th = re.search(r"selftest Monkey Island's thievery trial: (\d+) of (\d+) played as a player plays them .*?; (\d+) things given, (\d+) choices\), (\d+) kept through saves and loads; (\d+) failed", output)
        thievery45 = 3 if exported_since(worlds, 'monkey', 45) and (worlds/'monkey-31.svw').exists() and (worlds/'monkey-53.svw').exists() else 0
        if not th or th.group(6) != '0' or th.group(1) != th.group(2) or int(th.group(2)) < thievery45 or \
                (thievery45 and (int(th.group(3)) < 3 or int(th.group(5)) < 2)):
            raise SystemExit('FAIL: Monkey Island\'s thievery trial not as its game plays it (export Monkey Island again: tools/export_worlds.py)\n' + output[-2000:])
        print(f'PASS: {th.group(1)} of Monkey Island\'s thievery trial played as a player plays it (the mints, Otis, the cake, the hole, the sheriff; '
              f'{th.group(3)} things given, {th.group(4)} choices), {th.group(5)} kept')
        # (From 0507) Monkey Island's shop's sale paid at its door, where its
        # export is 0507's (monkey-v46): the sword not paid for, taken back;
        # paid with 100, out; the shovel with 74 and 75; both; through a save
        # and a load. Before, the sword and the shovel walked out unpaid.
        sp = re.search(r"selftest Monkey Island's shop paid: (\d+) of (\d+) played as a player plays them .*?; (\d+) paid, (\d+) choices\), (\d+) kept through saves and loads; (\d+) failed", output)
        shop46 = 5 if exported_since(worlds, 'monkey', 46) and (worlds/'monkey-30.svw').exists() and (worlds/'monkey-34.svw').exists() else 0
        if not sp or sp.group(6) != '0' or sp.group(1) != sp.group(2) or int(sp.group(2)) < shop46 or (shop46 and (int(sp.group(3)) < 2 or int(sp.group(5)) < 1)):
            raise SystemExit('FAIL: Monkey Island\'s shop\'s sale not paid as its game has it (export Monkey Island again: tools/export_worlds.py)\n' + output[-2000:])
        print(f'PASS: {sp.group(1)} of Monkey Island\'s shop\'s sale played as a player pays it (its door, the sword and the shovel; '
              f'{sp.group(3)} paid, {sp.group(4)} choices), {sp.group(5)} kept')
        # (From 0660) Monkey Island's Stan's tour, where its export is 0660's
        # (monkey-v49, provisional): no tour before the trials; the lot gone
        # into from the map, a ship's second question (bit 28), his leave to
        # the map with the compass and his card; again through a save and a
        # load. Before, room 59 had no talk.
        st = re.search(r"selftest Monkey Island's ship tour: (\d+) of (\d+) played as a player plays them .*?, (\d+) choices, (\d+) kept, (\d+) failed", output)
        tourNew = 4 if exported_since(worlds, 'monkey', STAN_TOUR_VERSION) and (worlds/'monkey-59.svw').exists() and (worlds/'monkey-85.svw').exists() else 0
        if not st or st.group(5) != '0' or st.group(1) != st.group(2) or int(st.group(2)) < tourNew or (tourNew and (int(st.group(3)) < 3 or int(st.group(4)) < 1)):
            raise SystemExit('FAIL: Monkey Island\'s Stan\'s tour not as its game plays it (export Monkey Island again: tools/export_worlds.py)\n' + output[-2000:])
        print(f'PASS: {st.group(1)} of Monkey Island\'s Stan\'s tour played as a player plays it (no tour before the trials; bit 28 asked; his leave to the map, '
              f'the compass and his card; {st.group(3)} choices), {st.group(4)} kept')
        # (From 0508) Monkey Island's circus, where its export is 0508's
        # (monkey-v47): without the pot over at the offer; with it waiting,
        # the pot given, 478; the tent after; through a save and a load.
        # Before, the circus had no talk.
        ci = re.search(r"selftest Monkey Island's circus: (\d+) of (\d+) played as a player plays them .*?, (\d+) pieces of eight; the tent after; (\d+) choices\), (\d+) kept through saves and loads; (\d+) failed", output)
        circus47 = 3 if exported_since(worlds, 'monkey', 47) and (worlds/'monkey-51.svw').exists() and (worlds/'monkey-52.svw').exists() else 0
        if not ci or ci.group(6) != '0' or ci.group(1) != ci.group(2) or int(ci.group(2)) < circus47 or (circus47 and (int(ci.group(3)) != 478 or int(ci.group(5)) < 1)):
            raise SystemExit('FAIL: Monkey Island\'s circus not as its game plays it (export Monkey Island again: tools/export_worlds.py)\n' + output[-2000:])
        print(f'PASS: {ci.group(1)} of Monkey Island\'s circus played as a player plays it (its wait, the pot given, {ci.group(3)} pieces of eight; '
              f'{ci.group(4)} choices), {ci.group(5)} kept')
        # (From 0509) Monkey Island's safe, as a player plays it, where its
        # export is 0509's (monkey-v48): the handle with the storekeeper in,
        # his line; his errand (122), him away; the handle by its code, the
        # note of credit (411) once; a wrong code; him back once the shop is
        # left; through a save and a load. Before, the safe never opened.
        sa = re.search(r"selftest Monkey Island's safe: (\d+) of (\d+) played as a player plays them .*?; (\d+) steps, (\d+) choices\), (\d+) kept through saves and loads; (\d+) failed", output)
        safe48 = 4 if exported_since(worlds, 'monkey', 48) and (worlds/'monkey-30.svw').exists() and (worlds/'monkey-34.svw').exists() else 0
        if not sa or sa.group(6) != '0' or sa.group(1) != sa.group(2) or int(sa.group(2)) < safe48 or (safe48 and int(sa.group(5)) < 1):
            raise SystemExit('FAIL: Monkey Island\'s safe not as its game plays it (export Monkey Island again: tools/export_worlds.py)\n' + output[-2000:])
        print(f'PASS: {sa.group(1)} of Monkey Island\'s safe played as a player plays it ({sa.group(3)} steps, {sa.group(4)} choices), {sa.group(5)} kept')
        # (From 0301) Monkey Island 2's things shown by a value its game keeps,
        # as a player plays them, where its export is 0301's (monkey2-v38):
        # the skull of room 92 (Pick up on 864 gives 864 its class, then
        # Pick up on 865 the skull, once), the woodsmith's hammer and nails
        # of room 15 refused with him in and taken with him away (bit 361;
        # his shop as its entry leaves it then); through saves and loads.
        # Before, none of the three was ever taken.
        mt = re.search(r"selftest Monkey Island 2's things: (\d+) of (\d+) played as a player plays them .*?, (\d+) kept through saves and loads; (\d+) failed", output)
        mi2Cases = sum(exported_since(worlds, 'monkey2', 38) and (worlds/f'monkey2-{room}.svw').exists() for room in (92, 15))
        if not mt or mt.group(4) != '0' or mt.group(1) != mt.group(2) or mt.group(3) != mt.group(1) or int(mt.group(2)) < mi2Cases:
            raise SystemExit('FAIL: Monkey Island 2\'s things shown by a value its game keeps, as a player plays them (export Monkey Island 2 again: tools/export_worlds.py)\n' + output[-2000:])
        print(f'PASS: {mt.group(1)} of Monkey Island 2\'s things shown by a value its game keeps played as a player plays them (the skull of room 92 by its 864\'s class, '
              f'the woodsmith\'s hammer and nails with him away), kept')
        # (From 0302) Monkey Island 2's conversations as a player plays them,
        # where its export is 0302's (monkey2-v39, its talks file): the antique
        # dealer's sale of the saw by the money carried (none: his lines;
        # enough: his two choices, the first the saw for 25), the peg leg sawn
        # with it and the way out calling the woodsmith away (his hammer then
        # taken), the dealer talked to, the laundry's bucket asked for (given
        # the fifteenth time, or at once the other way) and filled with mud;
        # choices tapped as a player taps them, through saves and loads.
        # Before, each was its talk's first line and nothing more.
        # (From 0304) where its export is 0304's (monkey2-v40, its talks file
        # "SVQ2"), the money for the saw earned as a player earns it, none
        # given: the cheese, the stick and the string got, the laundry's box
        # opened and the trap laid, the string pulled, the rat trapped and
        # taken, put in the Bloody Lip's soup, its bartender talked to, the
        # cook fired, the job taken, 420 pieces of eight paid, the one played
        # in the kitchen; through saves and loads. Before, the wages were
        # given directly: in play the saw was never afforded.
        mc = re.search(r"selftest Monkey Island 2's conversations: (\d+) of (\d+) played as a player plays them .*?, (\d+) choices tapped, (\d+) kept through saves and loads, (\d+) pieces of eight earned in play; (\d+) failed", output)
        talks39 = exported_since(worlds, 'monkey2', 39) and (worlds/'monkey2-talks.svq').exists()
        talks40 = exported_since(worlds, 'monkey2', 40) and all((worlds/f'monkey2-{room}.svw').exists() for room in (48, 11, 12, 4, 21, 14, 9))  # (its talks file wanted)
        mi2Talks = sum(talks39 and (worlds/f'monkey2-{room}.svw').exists() for room in (48, 14)) + (1 if talks40 else 0)
        if not mc or mc.group(6) != '0' or mc.group(1) != mc.group(2) or int(mc.group(2)) < mi2Talks or (talks39 and int(mc.group(3)) < 20) or \
                (talks40 and (int(mc.group(2)) < 5 or int(mc.group(3)) < 26 or int(mc.group(4)) < 4 or mc.group(5) != '420')):
            raise SystemExit('FAIL: Monkey Island 2\'s conversations not as its game plays them (export Monkey Island 2 again: tools/export_worlds.py)\n' + output[-2000:])
        print(f'PASS: {mc.group(1)} of Monkey Island 2\'s conversations played as a player plays them (the antique dealer\'s sale of the saw by the money carried, '
              f'{mc.group(5)} pieces of eight earned for it in play: the rat trapped and put in the Bloody Lip\'s soup, its bartender\'s job taken; '
              f'the woodsmith called away, the dealer talked to, the laundry\'s bucket), {mc.group(3)} choices tapped, {mc.group(4)} kept')
        # (From 0320) Monkey Island 2's things of Largo's as a player gets
        # them, where its export is 0320's (monkey2-v41, its talks file
        # "SVQ4"): his bra (the bucket of mud over his door, Largo under it,
        # his wait not waited; the laundry arrived at by its door, his laundry
        # left; his claim ticket behind his door shut, given to Mad Marty), Mad
        # Marty talked to (each question asked once, set aside from then on),
        # his spit (shown by his business asked about at the Bloody Lip, taken
        # on the cartographer's paper), his grandfather's bone (his grave dug
        # with the shovel of Woodtick's sign); through saves and loads. Before,
        # the bucket stayed over the door, Mad Marty had no talk, the spit was
        # never touchable and the grave never dug: none of the four was got.
        ml = re.search(r"selftest Monkey Island 2's Largo's things: (\d+) of (\d+) played as a player plays them .*?, (\d+) choices tapped, (\d+) kept through saves and loads; (\d+) failed", output)
        largo41 = exported_since(worlds, 'monkey2', 41) and (worlds/'monkey2-talks.svq').exists()
        # (From 0330) where its export is 0330's (monkey2-v42): Largo's
        # business kept (bit 72, not asked again), the bra by Mad Marty's talk
        # with the ticket carried, and the voodoo doll: her talk begun as the
        # one played walks in, Largo's four things carried given in turn, the
        # doll carried; through saves and loads. Before, her talk was none and
        # the doll never made.
        largo42 = exported_since(worlds, 'monkey2', 42) and (worlds/'monkey2-talks.svq').exists()
        largoCases = sum(largo41 and all((worlds/f'monkey2-{room}.svw').exists() for room in rooms) for rooms in ((14, 13, 20, 7), (14,), (8, 9), (7, 17)))
        largoCases += sum(largo42 and all((worlds/f'monkey2-{room}.svw').exists() for room in rooms) for rooms in ((14, 13), (20, 21)))
        # (From 0342) where its export is 0342's (monkey2-v43): Part I's end,
        # the pins on the doll in Largo's room with him there, the one played
        # taken to the voodoo lady, her talk by 535; Largo gone after.
        largo43 = exported_since(worlds, 'monkey2', 43) and (worlds/'monkey2-talks.svq').exists()
        largoCases += sum(largo43 and all((worlds/f'monkey2-{room}.svw').exists() for room in rooms) for rooms in ((13, 21, 7),))
        # (From 0347) where its export is 0347's (monkey2-v44): Part II's end,
        # the skeleton's piece picked up, the four given to Wally, the voodoo
        # lady's love potion, the juju bag, her talk by 259 after.
        largo44 = exported_since(worlds, 'monkey2', 44) and (worlds/'monkey2-talks.svq').exists()
        largoCases += sum(largo44 and all((worlds/f'monkey2-{room}.svw').exists() for room in rooms) for rooms in ((8, 7, 20, 21, 40),))
        # (From 0359) where its export is 0359's (monkey2-v45): that case's
        # other pieces got as a player gets them (the antique dealer's by the
        # figurehead and his talk, five choices more; the dog's by room 62's
        # maps), not by their names.
        largo45 = largo44 and exported_since(worlds, 'monkey2', 45) and all((worlds/f'monkey2-{room}.svw').exists() for room in (8, 7, 20, 21, 40, 48, 62, 66))
        # (From 0363) where it is 0363's (monkey2-v46): the dog got past the
        # gardener (room 55's 613, the gate's talk, two choices more), not by
        # its name.
        largo46 = largo45 and exported_since(worlds, 'monkey2', 46) and all((worlds/f'monkey2-{room}.svw').exists() for room in (53, 54, 55, 56))
        # (From 0380) where it is 0380's (monkey2-v47): Elaine's piece blown
        # out of the garden as the one played chases it (into room 52) and
        # taken by the bird from the view down from the tree (room 59: bit
        # 43), not set by hand: at least once.
        largo47 = largo46 and exported_since(worlds, 'monkey2', 47) and all((worlds/f'monkey2-{room}.svw').exists() for room in (52, 53, 58, 59))
        blown = re.search(r"selftest Monkey Island 2's Largo's things: .*?taken by the bird, (\d+) times[;)]", output)
        if largo47 and (not blown or int(blown.group(1)) < 1):
            raise SystemExit('FAIL: Monkey Island 2\'s Elaine\'s piece of the map not blown away and taken by the bird as its game plays it (export Monkey Island 2 again: tools/export_worlds.py)\n' + output[-2000:])
        # (From 0381) where it is 0381's (monkey2-v48): Elaine's talk (room
        # 56, begun on arriving there by bit 210; its choices drawn at random)
        # left by its last choice, then played again to bit 40 by a way
        # through its menus, not set by hand: at least once, a choice more at
        # least.
        largo48 = largo47 and exported_since(worlds, 'monkey2', 48)
        elaine = re.search(r"selftest Monkey Island 2's Largo's things: .*?her talk played to it, (\d+) times[;)]", output)
        if largo48 and (not elaine or int(elaine.group(1)) < 1 or not ml or int(ml.group(3)) < 34):
            raise SystemExit('FAIL: Monkey Island 2\'s Elaine\'s talk not played to bit 40 as its game plays it (export Monkey Island 2 again: tools/export_worlds.py)\n' + output[-2000:])
        # (From 0382) where it is 0382's (monkey2-v49): the fishing contest
        # (room 28, a scene no place shows) entered and left by room 27's and
        # its own things tapped, the fisherman's talk played to bit 38 by a
        # way through its menus, the fish given: the pole carried, room 27;
        # the pole then used on Elaine's piece in the tree (room 59, 663), not
        # its verb 20; a coffin of room 18 looked into: room 19 (a scene no
        # place shows too). Each at least once, choices more at least.
        largo49 = largo48 and exported_since(worlds, 'monkey2', 49) and all((worlds/f'monkey2-{room}.svw').exists() for room in (18, 19, 27, 28, 57))
        contest = re.search(r"selftest Monkey Island 2's Largo's things: .*?the fishing contest won, (\d+) times; the pole used on Elaine's piece in the tree, (\d+) times; a coffin looked into, (\d+) times[;)]", output)
        if largo49 and (not contest or min(int(n) for n in contest.groups()) < 1 or not ml or int(ml.group(3)) < 41):
            raise SystemExit('FAIL: Monkey Island 2\'s fishing contest, its pole or the way into a coffin not as its game plays them (export Monkey Island 2 again: tools/export_worlds.py)\n' + output[-2000:])
        # (From 0383) where it is 0383's (monkey2-v50): out of Rapp Scallion's
        # coffin (room 19) by its lid, a tap on nothing and his ashes picked up
        # (global script 98), his talk begun by the Ashes-2-Go on his ashes
        # (global script 99 through room 18 and back), played to his key, his
        # stove (room 6) turned off, played again to his piece of the map
        # (200), which is then got as a player gets it, not by its name: at
        # least once, choices more at least.
        largo50 = largo49 and exported_since(worlds, 'monkey2', 50) and (worlds/'monkey2-6.svw').exists()
        rapp = re.search(r"selftest Monkey Island 2's Largo's things: .*?out of Rapp Scallion's coffin, his talk played to his piece, (\d+) times[;)]", output)
        if largo50 and (not rapp or int(rapp.group(1)) < 1 or not ml or int(ml.group(3)) < 51):
            raise SystemExit('FAIL: Monkey Island 2\'s ways out of Rapp Scallion\'s coffin, his talk or his piece not as its game plays them (export Monkey Island 2 again: tools/export_worlds.py)\n' + output[-2000:])
        # (From 0384) where it is 0384's (monkey2-v51): the Ashes-2-Go got as
        # a player gets it (not by a name of the test's own): the voodoo lady's
        # jar (room 21) picked up with his ashes and a book of the library
        # carried, a way through her talk to it: at least once, choices more
        # at least.
        largo51 = largo50 and exported_since(worlds, 'monkey2', 51) and (worlds/'monkey2-30.svw').exists()
        jar = re.search(r"selftest Monkey Island 2's Largo's things: .*?the Ashes-2-Go got by the voodoo lady's talk by her jar, (\d+) times[;)]", output)
        if largo51 and (not jar or int(jar.group(1)) < 1 or not ml or int(ml.group(3)) < 56):
            raise SystemExit('FAIL: Monkey Island 2\'s Ashes-2-Go not got by the voodoo lady\'s talk as its game gives it (export Monkey Island 2 again: tools/export_worlds.py)\n' + output[-2000:])
        # (From 0406) where it is 0406's (monkey2-v52): the book of the library
        # the voodoo lady's talk by her jar reads checked out as a player
        # checks it out (not carried by a name of the test's own): a card
        # written down (by hand: the card catalog not played), the librarian
        # talked to, a way through her talk to book 302: at least once,
        # choices more at least.
        largo52 = largo51 and exported_since(worlds, 'monkey2', 52)
        book = re.search(r"selftest Monkey Island 2's Largo's things: .*?a book checked out by the librarian's talk, (\d+) times[;)]", output)
        if largo52 and (not book or int(book.group(1)) < 1 or not ml or int(ml.group(3)) < 65):
            raise SystemExit('FAIL: Monkey Island 2\'s library book not checked out by the librarian\'s talk as its game checks it out (export Monkey Island 2 again: tools/export_worlds.py)\n' + output[-2000:])
        # (From 0407) where it is 0407's (monkey2-v53): that card written down
        # as a player writes it, at the card catalog (room 30's 301): its
        # close-up (rooms 31 and 32) played by a way through its talk to her
        # recipes' number in 333 (not by hand): at least once, choices more
        # at least.
        largo53 = largo52 and exported_since(worlds, 'monkey2', 53)
        card = re.search(r"selftest Monkey Island 2's Largo's things: .*?a card written down at the card catalog, (\d+) times[;)]", output)
        if largo53 and (not card or int(card.group(1)) < 1 or not ml or int(ml.group(3)) < 68):
            raise SystemExit('FAIL: Monkey Island 2\'s card catalog not played as its game plays it, no card written down there (export Monkey Island 2 again: tools/export_worlds.py)\n' + output[-2000:])
        # (From 0419) where it is 0419's (monkey2-v54): Rapp Scallion's ghost
        # (costume 136, its own file) shown beside the coffin looked into, back
        # in room 18, as global script 99 stands him there, for its frames and
        # taking no tap, then his ghost in the coffin (room 19's 199) and his
        # talk: at least once.
        largo54 = largo53 and exported_since(worlds, 'monkey2', 54)
        ghost = re.search(r"selftest Monkey Island 2's Largo's things: .*?Rapp Scallion's ghost shown beside his coffin, his talk after it, (\d+) times[;)]", output)
        if largo54 and (not ghost or int(ghost.group(1)) < 1 or not (worlds/'monkey2-c136.svc').exists()):
            raise SystemExit('FAIL: Monkey Island 2\'s Rapp Scallion\'s ghost not shown beside his coffin as its game shows him (export Monkey Island 2 again: tools/export_worlds.py)\n' + output[-2000:])
        # (From 0420) where it is 0420's (monkey2-v55): the ghost's case run by
        # coffin 183 (the one played where its game's walk leaves them, five
        # pixels off its walk-to spot, him at its offset, each exactly), and
        # book 302 kept numbered as Big Whoop's (334 at 192) from the voodoo
        # lady's talk after the pins: each at least once, choices 69 at least.
        largo55 = largo54 and exported_since(worlds, 'monkey2', 55)
        whoop = re.search(r"selftest Monkey Island 2's Largo's things: .*?the book her talk after the pins gives kept as Big Whoop's, (\d+) times[;)]", output)
        if largo55 and (not ghost or int(ghost.group(1)) < 1 or not whoop or int(whoop.group(1)) < 1 or not ml or int(ml.group(3)) < 69):
            raise SystemExit('FAIL: Monkey Island 2\'s Rapp Scallion\'s ghost not where its game stands him, or Big Whoop\'s book not kept from the voodoo lady\'s talk (export Monkey Island 2 again: tools/export_worlds.py)\n' + output[-2000:])
        # (From 0436) where it is 0436's (monkey2-v56): Governor Phatt's book
        # swapped by the library's book and read (bit 558), Rapp Scallion's
        # coffin drawn and opened as a player opens it (its epitaph read
        # first), the ghost's case by it; the skeleton's brick lit by the
        # statue and pushed, down to room 40: each at least once.
        largo56 = largo55 and exported_since(worlds, 'monkey2', 56)
        phatt = re.search(r"selftest Monkey Island 2's Largo's things: .*?Governor Phatt's book swapped and read, Rapp Scallion's coffin opened by it, (\d+) times; the skeleton's brick lit by the statue and pushed, (\d+) times[;)]", output)
        if largo56 and (not phatt or int(phatt.group(1)) < 1 or int(phatt.group(2)) < 1 or not ghost or int(ghost.group(1)) < 1):
            raise SystemExit('FAIL: Monkey Island 2\'s Rapp Scallion\'s coffin not opened as a player opens it, or the skeleton\'s brick not pushed (export Monkey Island 2 again: tools/export_worlds.py)\n' + output[-2000:])
        # (From 0437) where it is 0437's (monkey2-v57): the mirror bought (the
        # parrot fed first), the bar's drinking contest won (the bartender's
        # talk to his grog served, the mug poured out, the near-grog in it),
        # bit 33 so; the bricks pulled too, the skeleton's piece picked up in
        # room 40: each at least once, the coffin's case with its refusal
        # after his talk (Rapp Scallion's) at least once too.
        largo57 = largo56 and exported_since(worlds, 'monkey2', 57)
        bar = re.search(r"selftest Monkey Island 2's Largo's things: .*?the mirror bought, the bar's drinking contest won, (\d+) times; the bricks pulled, the skeleton's piece picked up, (\d+) times[;)]", output)
        if largo57 and (not bar or int(bar.group(1)) < 1 or int(bar.group(2)) < 1 or not phatt or int(phatt.group(2)) < 1 or not rapp or int(rapp.group(1)) < 1):
            raise SystemExit('FAIL: Monkey Island 2\'s bar contest not won as a player wins it, or the bricks not pulled to the skeleton\'s piece (export Monkey Island 2 again: tools/export_worlds.py)\n' + output[-2000:])
        # (From 0456) where it is 0456's (monkey2-v58): the near-grog got as a
        # player gets it (the leaflet on the poster in room 27, the postman's
        # cut-scene by its way out, the vanilla envelope in the jail opened),
        # at least once, the bar's contest won with it.
        largo58 = largo57 and exported_since(worlds, 'monkey2', 58)
        postman = re.search(r"selftest Monkey Island 2's Largo's things: .*?the near-grog got by the leaflet on the poster, the postman and the vanilla envelope in the jail, (\d+) times[;)]", output)
        if largo58 and (not postman or int(postman.group(1)) < 1 or int(bar.group(1)) < 1):
            raise SystemExit('FAIL: Monkey Island 2\'s near-grog not got by the leaflet, the postman and the envelope in the jail (export Monkey Island 2 again: tools/export_worlds.py)\n' + output[-2000:])
        # (From 0468) where it is 0468's (monkey2-v59): the leaflet got by the
        # woman in the big hat's talk (room 46), her menu naming the money
        # carried, her voyage paid for, at least once.
        largo59 = largo58 and exported_since(worlds, 'monkey2', 59)
        hat = re.search(r"selftest Monkey Island 2's Largo's things: .*?the leaflet got by the woman in the big hat's talk, her menu naming the money carried, her voyage paid for, (\d+) times[;)]", output)
        if largo59 and (not hat or int(hat.group(1)) < 1):
            raise SystemExit('FAIL: Monkey Island 2\'s leaflet not got by the woman in the big hat\'s talk (export Monkey Island 2 again: tools/export_worlds.py)\n' + output[-2000:])
        # (From 0479) where it is 0479's (monkey2-v60): the oar given way in the
        # great tree, the woodsmith's reinforced oar, the tree climbed to the
        # telescope and climbed again, at least once.
        largo60 = largo59 and exported_since(worlds, 'monkey2', 60)
        climbed = re.search(r"selftest Monkey Island 2's Largo's things: .*?the oar given way in the great tree, the woodsmith's reinforced oar, the tree climbed to the telescope and climbed again, (\d+) times[;)]", output)
        if largo60 and (not climbed or int(climbed.group(1)) < 1):
            raise SystemExit('FAIL: Monkey Island 2\'s great tree not climbed as a player climbs it (export Monkey Island 2 again: tools/export_worlds.py)\n' + output[-2000:])
        # (From 0484) where it is 0484's (monkey2-v61): the bar's stool used
        # while its bartender waits (the contest lost to the beach, his grog
        # poured again) and the pieces of the map counted, at least once each.
        largo61 = largo60 and exported_since(worlds, 'monkey2', 61)
        stool = re.search(r"selftest Monkey Island 2's Largo's things: .*?the bar's stool used while its bartender waits, the contest lost to the beach and his grog poured again, (\d+) times; the pieces of the map counted, their Use carried by the count, (\d+) times[;)]", output)
        if largo61 and (not stool or int(stool.group(1)) < 1 or int(stool.group(2)) < 1):
            raise SystemExit('FAIL: Monkey Island 2\'s bar stool not used as a player uses it, or its pieces of the map not counted (export Monkey Island 2 again: tools/export_worlds.py)\n' + output[-2000:])
        # (From 0528) where it is 0528's (monkey2-v62): the swamp's crate
        # shown, opened, closed and used to LeChuck's fortress, at least once.
        largo62 = largo61 and exported_since(worlds, 'monkey2', 62)
        crate = re.search(r"selftest Monkey Island 2's Largo's things: .*?the voyage to LeChuck's fortress, (\d+) times[;)]", output)
        if largo62 and (not crate or int(crate.group(1)) < 1):
            raise SystemExit('FAIL: Monkey Island 2\'s swamp\'s crate not used as a player uses it (export Monkey Island 2 again: tools/export_worlds.py)\n' + output[-2000:])
        # (From 0529) where it is 0529's (monkey2-v63): the bones' room's
        # passes and the song's order into LeChuck's fortress, its doggie
        # door opened by the huge door, at least once.
        largo63 = largo62 and exported_since(worlds, 'monkey2', 63)
        bones = re.search(r"selftest Monkey Island 2's Largo's things: .*?its doggie door opened by the huge door, (\d+) times[;)]", output)
        if largo63 and (not bones or int(bones.group(1)) < 1):
            raise SystemExit('FAIL: Monkey Island 2\'s bones\' room or fortress not played as a player plays them (export Monkey Island 2 again: tools/export_worlds.py)\n' + output[-2000:])
        # (From 0670) where it is 0670's (monkey2-v64): the bar's straw (85)
        # given by a drink with the library card carried (306), one straw
        # after a second drink, at least once.
        largo64 = largo63 and exported_since(worlds, 'monkey2', 64)
        straw = re.search(r"selftest Monkey Island 2's Largo's things: .*?the bar's straw by a drink with the library card carried, (\d+) times[;)]", output)
        if largo64 and (not straw or int(straw.group(1)) < 1):
            raise SystemExit('FAIL: Monkey Island 2\'s bar\'s straw not given as its bartender gives it (export Monkey Island 2 again: tools/export_worlds.py)\n' + output[-2000:])
        if straw:
            print(f'PASS: Monkey Island 2\'s bar\'s straw given by a drink with the library card carried, one straw after a second drink, {straw.group(1)} times (from 0670)')
        # (From 0529, mibuild) its song drawn as global script 88 draws it, one
        # of 8: draw 5 played through a save and a load, a first arrival's draw
        # one of 1 to 8, kept.
        song = re.search(r"selftest Monkey Island 2's song: draw (\d+) of (\d+) played through a save and a load \((\d+) steps, its first bone after a pass\), a first arrival drawn (\d+) and kept(; FAILED)?!", output)
        if largo63 and (not song or song.group(5) or song.group(1) != '5' or song.group(2) != '8' or not 1 <= int(song.group(4)) <= 8):
            raise SystemExit('FAIL: Monkey Island 2\'s song not drawn as global script 88 draws it, or draw 5 not played (export Monkey Island 2 again: tools/export_worlds.py)\n' + output[-2000:])
        if song:
            print(f'PASS: Monkey Island 2\'s song drawn as global script 88 draws it, one of {song.group(2)}: draw {song.group(1)} played through a save and a load, a first arrival drawn {song.group(4)} and kept (from 0529)')
        if largo41 and (not ml or ml.group(5) != '0' or ml.group(1) != ml.group(2) or ml.group(4) != ml.group(1) or int(ml.group(2)) < largoCases or
                        (largoCases == 4 and int(ml.group(3)) < 15) or (largoCases >= 6 and int(ml.group(3)) < 25) or (largo45 and int(ml.group(3)) < 31) or (largo46 and int(ml.group(3)) < 33)):
            raise SystemExit('FAIL: Monkey Island 2\'s things of Largo\'s not as its game plays them (export Monkey Island 2 again: tools/export_worlds.py)\n' + output[-2000:])
        if ml and ml.group(5) != '0':
            raise SystemExit('FAIL: Monkey Island 2\'s things of Largo\'s not as its game plays them\n' + output[-2000:])
        if ml:
            print(f'PASS: {ml.group(1)} of Monkey Island 2\'s things of Largo\'s got as a player gets them (his bra by the bucket of mud over his door and his claim ticket, '
                  f'Mad Marty talked to, each question asked once, his spit, his grandfather\'s bone), {ml.group(3)} choices tapped, {ml.group(4)} kept')
        # (From 0303) Day of the Tentacle's things as a player plays them,
        # where its export is 0303's (tentacle-v36): the kids' own things its
        # start gives them in a room no place exports (the scalpel, the
        # textbook, the can-opener) carried by their names once, the first
        # time one of its places is shown (none while the other checks run);
        # the textbook read to the horse, its dentures taken; the scalpel on
        # Oozo, his box taken; the wine put in the past's time capsule (or
        # given to Thomas Jefferson) and the future's capsule opened with the
        # can-opener, in either order, its vinegar shown and taken (picked up
        # or pulled), not shown again; through saves and loads. Before, none
        # of the kids' own things was ever carried, and the vinegar, the
        # dentures and Oozo's box never had. (From 0308 each of
        # the kids' own given once, a state of 0303 read as all three given;
        # where its export is 0308's (tentacle-v37) a fifth: the
        # horse asleep kept, read to again only a line, the dentures not back
        # in the glass; Oozo gone once popped, at once and on entering again,
        # his box drawn in its picture 1 and carried from it. From 0313, where
        # its export is 0313's (tentacle-v38), two more: the lab coat refused
        # until Red Edison is given the help-wanted sign, then taken, its class
        # kept through a save and a load; the horse drawn asleep once read to,
        # at once and on entering again, standing still, awake with the bit
        # let go. From 0319, where its export is 0319's (tentacle-v39) with
        # the places of the founding fathers' story, an eighth: Dwayne's
        # letter, the lighters swapped, the salesman's cigar by his talk, the
        # chattering teeth caught in the open grate, both given to George
        # Washington, the blanket on the chimney, the quill pen, 216 kept at
        # each step through saves and loads. From 0322, where its export is
        # 0322's (tentacle-v40) with Red Edison's place and the oil's and
        # the paper's, a ninth: his battery by the paper, the oil, the vinegar
        # and the quill pen given to him, counted by two values at once.
        # From 0325, where its export is 0325's (tentacle-v41) with rooms 15
        # and 19 too, a tenth: the bucket filled at the well, the rain by it
        # soapy with 106 carried, Ben Franklin indoors then; from 0328, its
        # export of 0328's (tentacle-v42) with rooms 17 and 18 too, the soap
        # had as its game lets it be, not its value set. From 0331, its
        # export of 0331's (tentacle-v43) with room 9 too, an eleventh: the
        # lab coat given to Ben Franklin, his kite's session, the battery on
        # its key, the string pushed, the battery charged. From 0332, its
        # export of 0332's (tentacle-v44) with its talks file, that session's
        # clock and talks in the eleventh: Franklin's talk as a verb its
        # scripts do not take ends it, then as its clock runs out, his offer
        # on entering room 9 again, his talk as the string is pushed before his
        # call, and its key pushed so: five played. From 0341, its export of
        # 0341's (tentacle-v45) with rooms 37 and 43 too, a twelfth: Dr.
        # Fred's contract put in room 7's 24 with his word (bit 38), the
        # diamond ordered by room 37's telephone with the credit card. From
        # 0346, its export of 0346's (tentacle-v46) with rooms 42 and 43 too,
        # a thirteenth: the stamp inked to room 43, the contract used on it,
        # Dr. Fred's talk to his word, the mailbox, the television's
        # advertisement and the diamond ordered and delivered. From 0351, its
        # export of 0351's (tentacle-v47) with rooms 27 and 33 too, a
        # fourteenth: Dr. Fred asleep in his lab woken by the coffee (bit 198
        # no longer set by the test), then tapped. From 0385, its export of
        # 0385's (tentacle-v49) with rooms 31, 42, 45, 46, 48, 53 and 57 too,
        # a fifteenth: Laverne's hamster by 219 through the ice machines, the
        # microwave and the generator, the shop vac used with the mouse hole
        # and the lab's cord with the generator (two things of a place), the
        # Chron-o-John's cord's end with its plug: bit 10. From 0391, its
        # export of 0391's (tentacle-v50) with rooms 13, 34 and 58 too, a
        # sixteenth: that chain with the sweater picked up from the future's
        # dryer by 220 and used with the hamster, both carried (global script
        # 84, 219 no longer set at 4 by the test), and the flier used with the
        # suggestion box (global script 22, the vac no longer shown by it).
        # From 0408, its export of 0408's (tentacle-v51) with room 32 too, a
        # seventeenth: the plug again with bits 9 and 40 set (the battery and
        # the diamond), the ending begun (global script 30) to room 32, bit
        # 354 set, kept through a save and a load.
        # From 0409, its export of 0409's (tentacle-v52), an eighteenth and a
        # nineteenth: the battery last (room 11's 64 with 114, bits 40 and 10
        # set) and the diamond last (room 37's telephone, bits 9 and 10 set,
        # bit 40 left clear), each the ending to room 32; in each, and the
        # seventeenth, 219 cleared and the kids as one (costume 145) there.
        # From 0421, its export of 0421's (tentacle-v53) with rooms 23 and
        # its talks file too, a twentieth: the kumquat tree painted red (room
        # 23's paint on room 11's tree, bit 12), George Washington's talk in
        # room 13 to the cherry tree (global script 19), the one played taken
        # to room 11, bit 12 cleared, bit 188 set, the Chron-o-John's plug
        # (room 57, 600) in its picture 1 and touchable, no longer set by the
        # test. From 0422, its export of 0422's (tentacle-v54) with rooms 39
        # and 40 too, a twenty-first: Dr. Fred tied to the chimney's rope in
        # his bed (room 39's 379 used on 378, bit 35) and hauled into his lab
        # by room 40's rope (402 pulled: global script 64 to room 29, 223 at
        # 29, kept as it differs from its boot's 999), the kids as one not
        # there, before he is woken. From 0423, its export of 0423's
        # (tentacle-v55) with room 36 too, a twenty-second: the steps before
        # played, the decaf on him (global script 42, by the television, not
        # shown in his lab), the rope by his bed taken (bit 329), Dead Cousin
        # Ted dressed and tied (bits 106, 34) and hauled up the chimney
        # (global script 63, room 36), put in the bed (room 39's local script
        # 210), only the tape's set by the test. From 0424, its export of
        # 0424's (tentacle-v56) with rooms 28 and 35 (the VCR's close-up) too,
        # a twenty-third and a twenty-fourth: his tape played (the tape put in
        # the VCR, bit 32; its record button in room 35, 223 at 39 and bit
        # 329), and the opening's end (room 29's 218 picked up, global script
        # 44 on to room 11, 223 at 29, Dr. Fred awake in his lab), no longer
        # set by the test.)
        dt = re.search(r"selftest Day of the Tentacle's things: (\d+) of (\d+) played as a player plays them .*?, (\d+) kept through saves and loads; (\d+) failed", output)
        dottRooms = all((worlds/f'tentacle-{room}.svw').exists() for room in (13, 19, 21, 26, 44))
        dottCases = 0 if not dottRooms else \
            41 if exported_since(worlds, 'tentacle', 71) and (worlds/'tentacle-talks.svq').exists() and all((worlds/f'tentacle-{room}.svw').exists() for room in (7, 9, 11, 13, 14, 15, 16, 17, 18, 19, 20, 23, 24, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 39, 40, 41, 42, 43, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58)) else \
            40 if exported_since(worlds, 'tentacle', 70) and (worlds/'tentacle-talks.svq').exists() and all((worlds/f'tentacle-{room}.svw').exists() for room in (7, 9, 11, 13, 14, 15, 16, 17, 18, 19, 20, 23, 24, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 39, 40, 41, 42, 43, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58)) else \
            39 if exported_since(worlds, 'tentacle', 69) and (worlds/'tentacle-talks.svq').exists() and all((worlds/f'tentacle-{room}.svw').exists() for room in (7, 9, 11, 13, 14, 15, 16, 17, 18, 19, 20, 23, 24, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 39, 40, 41, 42, 43, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58)) else \
            38 if exported_since(worlds, 'tentacle', 68) and (worlds/'tentacle-talks.svq').exists() and all((worlds/f'tentacle-{room}.svw').exists() for room in (7, 9, 11, 13, 14, 15, 16, 17, 18, 19, 20, 23, 24, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 39, 40, 41, 42, 43, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58)) else \
            37 if exported_since(worlds, 'tentacle', 67) and (worlds/'tentacle-talks.svq').exists() and all((worlds/f'tentacle-{room}.svw').exists() for room in (7, 9, 11, 13, 14, 15, 16, 17, 18, 19, 20, 23, 24, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 39, 40, 41, 42, 43, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58)) else \
            36 if exported_since(worlds, 'tentacle', 66) and (worlds/'tentacle-talks.svq').exists() and all((worlds/f'tentacle-{room}.svw').exists() for room in (7, 9, 11, 13, 14, 15, 16, 17, 18, 19, 20, 23, 24, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 39, 40, 41, 42, 43, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 56, 57, 58)) else \
            35 if exported_since(worlds, 'tentacle', 65) and (worlds/'tentacle-talks.svq').exists() and all((worlds/f'tentacle-{room}.svw').exists() for room in (7, 9, 11, 13, 14, 15, 16, 17, 18, 19, 20, 23, 24, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 39, 40, 41, 42, 43, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 56, 57, 58)) else \
            34 if exported_since(worlds, 'tentacle', 64) and (worlds/'tentacle-talks.svq').exists() and all((worlds/f'tentacle-{room}.svw').exists() for room in (7, 9, 11, 13, 14, 15, 16, 17, 18, 19, 20, 23, 24, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 39, 40, 41, 42, 43, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 56, 57, 58)) else \
            33 if exported_since(worlds, 'tentacle', 63) and (worlds/'tentacle-talks.svq').exists() and all((worlds/f'tentacle-{room}.svw').exists() for room in (7, 9, 11, 13, 14, 15, 16, 17, 18, 19, 20, 23, 24, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 39, 40, 41, 42, 43, 45, 46, 47, 48, 49, 50, 51, 53, 56, 57, 58)) else \
            32 if exported_since(worlds, 'tentacle', 62) and (worlds/'tentacle-talks.svq').exists() and all((worlds/f'tentacle-{room}.svw').exists() for room in (7, 9, 11, 13, 14, 15, 16, 17, 18, 19, 20, 23, 24, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 39, 40, 41, 42, 43, 45, 46, 47, 48, 49, 50, 51, 53, 56, 57, 58)) else \
            31 if exported_since(worlds, 'tentacle', 61) and (worlds/'tentacle-talks.svq').exists() and all((worlds/f'tentacle-{room}.svw').exists() for room in (7, 9, 11, 13, 14, 15, 16, 17, 18, 19, 20, 23, 24, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 39, 40, 41, 42, 43, 45, 46, 47, 48, 49, 50, 51, 53, 56, 57, 58)) else \
            30 if exported_since(worlds, 'tentacle', 60) and (worlds/'tentacle-talks.svq').exists() and all((worlds/f'tentacle-{room}.svw').exists() for room in (7, 9, 11, 13, 14, 15, 16, 17, 18, 19, 20, 23, 24, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 39, 40, 42, 43, 45, 46, 47, 48, 49, 50, 51, 53, 56, 57, 58)) else \
            29 if exported_since(worlds, 'tentacle', 59) and (worlds/'tentacle-talks.svq').exists() and all((worlds/f'tentacle-{room}.svw').exists() for room in (7, 9, 11, 13, 14, 15, 16, 17, 18, 19, 23, 24, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 39, 40, 42, 43, 45, 46, 48, 53, 57, 58)) else \
            27 if exported_since(worlds, 'tentacle', 58) and (worlds/'tentacle-talks.svq').exists() and all((worlds/f'tentacle-{room}.svw').exists() for room in (7, 9, 11, 13, 14, 15, 16, 17, 18, 19, 23, 24, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 39, 40, 42, 43, 45, 46, 48, 53, 57, 58)) else \
            26 if exported_since(worlds, 'tentacle', 57) and (worlds/'tentacle-talks.svq').exists() and all((worlds/f'tentacle-{room}.svw').exists() for room in (7, 9, 11, 13, 14, 15, 16, 17, 18, 19, 23, 24, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 39, 40, 42, 43, 45, 46, 48, 53, 57, 58)) else \
            24 if exported_since(worlds, 'tentacle', 56) and (worlds/'tentacle-talks.svq').exists() and all((worlds/f'tentacle-{room}.svw').exists() for room in (7, 9, 11, 13, 14, 15, 16, 17, 18, 19, 23, 24, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 39, 40, 42, 43, 45, 46, 48, 53, 57, 58)) else \
            22 if exported_since(worlds, 'tentacle', 55) and (worlds/'tentacle-talks.svq').exists() and all((worlds/f'tentacle-{room}.svw').exists() for room in (7, 9, 11, 13, 14, 15, 16, 17, 18, 19, 23, 24, 27, 29, 30, 31, 32, 33, 34, 36, 37, 39, 40, 42, 43, 45, 46, 48, 53, 57, 58)) else \
            21 if exported_since(worlds, 'tentacle', 54) and (worlds/'tentacle-talks.svq').exists() and all((worlds/f'tentacle-{room}.svw').exists() for room in (7, 9, 11, 13, 14, 15, 16, 17, 18, 19, 23, 24, 27, 29, 30, 31, 32, 33, 34, 37, 39, 40, 42, 43, 45, 46, 48, 53, 57, 58)) else \
            20 if exported_since(worlds, 'tentacle', 53) and (worlds/'tentacle-talks.svq').exists() and all((worlds/f'tentacle-{room}.svw').exists() for room in (7, 9, 11, 13, 14, 15, 16, 17, 18, 19, 23, 24, 27, 29, 30, 31, 32, 33, 34, 37, 42, 43, 45, 46, 48, 53, 57, 58)) else \
            19 if exported_since(worlds, 'tentacle', 52) and all((worlds/f'tentacle-{room}.svw').exists() for room in (7, 9, 11, 13, 14, 15, 16, 17, 18, 19, 24, 27, 29, 30, 31, 32, 33, 34, 37, 42, 43, 45, 46, 48, 53, 57, 58)) else \
            17 if exported_since(worlds, 'tentacle', 51) and all((worlds/f'tentacle-{room}.svw').exists() for room in (7, 9, 11, 13, 14, 15, 16, 17, 18, 19, 24, 27, 29, 30, 31, 32, 33, 34, 37, 42, 43, 45, 46, 48, 53, 57, 58)) else \
            16 if exported_since(worlds, 'tentacle', 50) and all((worlds/f'tentacle-{room}.svw').exists() for room in (7, 9, 11, 13, 14, 15, 16, 17, 18, 19, 24, 27, 29, 30, 31, 33, 34, 37, 42, 43, 45, 46, 48, 53, 57, 58)) else \
            15 if exported_since(worlds, 'tentacle', 49) and all((worlds/f'tentacle-{room}.svw').exists() for room in (7, 9, 11, 14, 15, 16, 17, 18, 19, 24, 27, 29, 30, 31, 33, 34, 37, 42, 43, 45, 46, 48, 53, 57)) else \
            14 if exported_since(worlds, 'tentacle', 47) and all((worlds/f'tentacle-{room}.svw').exists() for room in (7, 9, 11, 14, 15, 16, 17, 18, 19, 24, 27, 29, 30, 33, 34, 37, 42, 43)) else \
            13 if exported_since(worlds, 'tentacle', 46) and all((worlds/f'tentacle-{room}.svw').exists() for room in (7, 9, 11, 14, 15, 16, 17, 18, 19, 24, 29, 30, 34, 37, 42, 43)) else \
            12 if exported_since(worlds, 'tentacle', 45) and all((worlds/f'tentacle-{room}.svw').exists() for room in (7, 9, 11, 14, 15, 16, 17, 18, 19, 24, 29, 30, 34, 37, 43)) else \
            11 if exported_since(worlds, 'tentacle', 43) and all((worlds/f'tentacle-{room}.svw').exists() for room in (7, 9, 11, 14, 15, 16, 17, 18, 19, 24, 29, 30, 34)) else \
            10 if exported_since(worlds, 'tentacle', 42) and all((worlds/f'tentacle-{room}.svw').exists() for room in (7, 11, 14, 15, 16, 17, 18, 19, 24, 29, 30, 34)) else \
            9 if exported_since(worlds, 'tentacle', 40) and all((worlds/f'tentacle-{room}.svw').exists() for room in (7, 11, 14, 16, 24, 29, 30, 34)) else \
            8 if exported_since(worlds, 'tentacle', 39) and all((worlds/f'tentacle-{room}.svw').exists() for room in (7, 11, 16, 24, 30, 34)) else \
            7 if exported_since(worlds, 'tentacle', 38) and all((worlds/f'tentacle-{room}.svw').exists() for room in (16, 34)) else \
            5 if exported_since(worlds, 'tentacle', 37) else 4 if exported_since(worlds, 'tentacle', 36) else 0
        # (From 0438, its export of 0438's (tentacle-v57): 26, Dr. Fred pushed
        # out of his office (room 28's 204 with its door open, local script
        # 203: bit 30) as a player plays it, no longer set by the test, and
        # his tape played back (rewound, slow, played: bit 46) and the safe
        # opened by it (room 37's 356). From 0439, its export of 0439's
        # (tentacle-v58): 27, the present day's sweater and quarters: the
        # dimes taken (room 32's 276 used with 304 and 309, bits 57 and 58),
        # the sweater picked up and put in the dryer (room 33's 289, 220 at
        # 1), the quarters got (room 31's 266 used with 364, bit 110) and put
        # in the dryer (global script 54: 220 at 2, bit 190), saved and
        # loaded. From 0457, its export of 0457's (tentacle-v59): 29, the gum
        # (room 34's 307) carried by 364 used with it and chewed (global
        # script 56: the dime 309 and the chewed gum 308 carried), and the two
        # dryers once the quarters are in (bit 20: room 33's 289 opened, its
        # line, its drum 291 drawn; bit 21: room 58's 609 in its picture 2,
        # bit 21 cleared), each saved and loaded.. From 0477, its export of 0477's
        # (tentacle-v60): 30, the
        # tentacle chart put on Betsy Ross's patterns (room 20's 135: global
        # script 25, bit 15), the roof's flag lowered by its crank (room 56's
        # 584), picked up and used carried (global script 83: bit 16, the
        # disguise), and the lobby's guards by it: its stairs (room 47's 476)
        # refused, then gone up; its door to the yard (472) to the zoo (room
        # 51), then to the yard (room 49). From 0480, its export of
        # 0480's (tentacle-v61): 31, the finale's bowling ball (room 41's 423
        # by bit 186, bit 185 clear: bit 357; used with the lab's 240, global
        # script 35: bit 204, 241 touchable, Bernard shrunk, bit 185), saved
        # and loaded. From 0488, its export of 0488's (tentacle-v62): 32,
        # Bernard growing back (bit 185 cleared on its clocks: the lab's
        # global script 34 ten seconds from the shrink and from a load; rooms
        # 30, 32 and 41 ten seconds from their entry, the lobby, room 31,
        # three) and the mouse holes (room 30's 258 and room 41's 425 walked
        # through only small). From 0516, its export of 0516's (tentacle-v63):
        # 33, the past's squeaky toy (room 23: 160 used with 159, bit 49; 161
        # used, bit 51, the cat off; the toy picked up, carried), saved and
        # loaded. From 0517, its export of 0517's (tentacle-v64): 34, the
        # mummy to the human show (rooms 52, 45, 47 and 54: the registrar's
        # name tag, the skates, the push to the lobby and on to room 54, and
        # the other order), saved and loaded. From 0518, its export of
        # 0518's (tentacle-v65): 35, the show's preparation backstage (room
        # 54: 224 at 1 and 2, bits 27, 84 and 26, the things used up, the
        # host gone), saved and loaded. From 0535, its export of 0535's
        # (tentacle-v66): 36, the yard's fence and cat (room 49: 350 used
        # with 506, 217 and 218 at 2; the squeaky toy with 507, 218 at 3,
        # 508 carried; nothing without the disguise), saved and loaded. From
        # 0536, its export of 0536's (tentacle-v67): 37, the human show's
        # judging (room 55 by room 54's 565: the judges' three choices won,
        # global script 82, bit 154, room 45, 577 and 576 carried, bit 196;
        # unprepared, one asked, none won), saved and loaded. From
        # 0610, its export of 0610's
        # (tentacle-v68, provisional): 38, the lobby's guard in the finale
        # (room 31: 262 walked, shrunk and walked back; small, walked back;
        # grown back 15 s on; 264 opened, shrunk; through room 30's mouse hole
        # to the ball; with the ball taken the guard gone), saved and loaded.
        # From 0611, its export of 0611's (tentacle-v69, provisional): 39,
        # the finale's doors and stairs refused while small (rooms 31, 41 and
        # 32: 263, 415 and 273 opened and shut, small and big; 260 to room
        # 34 big only), saved and loaded. From 0612, its export of 0612's
        # (tentacle-v70, provisional): 40, the Purple Tentacle's talk in the
        # lab (room 29, 241: 123 ends it, 121 and its 122, 120 and its 120,
        # 124 offered with bits 209 and 211) and the end (124: bit 260, Bernard
        # grown back, room 34, the end value), saved and loaded. From 0614, its
        # export of 0614's (tentacle-v71, provisional): 41, the zoo (room 51:
        # 577 given to the guard, bit 17; the cat used there, bit 19, the
        # humans gone; neither in room 49 nor before the guard has gone),
        # saved and loaded.)
        if not dt or dt.group(4) != '0' or dt.group(1) != dt.group(2) or dt.group(3) != dt.group(1) or int(dt.group(2)) < dottCases:
            raise SystemExit('FAIL: Day of the Tentacle\'s things as a player plays them (export Day of the Tentacle again: tools/export_worlds.py)\n' + output[-2000:])
        dts = re.search(r"selftest Day of the Tentacle's things: .*?, (\d+) talks of a session played,", output)
        if dottCases >= 11 and exported_since(worlds, 'tentacle', 44) and (worlds/'tentacle-talks.svq').exists() and (not dts or int(dts.group(1)) < 5):
            raise SystemExit('FAIL: Day of the Tentacle\'s kite\'s session\'s clock and talks not as its game plays them (export Day of the Tentacle again: tools/export_worlds.py)\n' + output[-2000:])
        # (From 0357, its export of 0357's (tentacle-v48): Oozo's shreds' (room
        # 26, 191) eight answers from its picture 0, filed now that the
        # pictures asked for between its answers of one and of two are played,
        # and each kind played from its picture 1 once he is popped.)
        dsh = re.search(r"selftest Day of the Tentacle's things: .*?; (\d+) answers of Oozo's shreds played", output)
        if dottCases >= 5 and exported_since(worlds, 'tentacle', 48) and (not dsh or int(dsh.group(1)) != 8):
            raise SystemExit('FAIL: Day of the Tentacle\'s Oozo\'s shreds\' answers not filed or not played (export Day of the Tentacle again: tools/export_worlds.py)\n' + output[-2000:])
        # (And its replays carry the kids' own things into the records that use
        # them: its records of two tried but one in fifty at most, and the
        # three things they make touchable, the dentures, Oozo's box and his
        # 191, among those revealed: 18 at least.)
        dtwo = re.search(r"selftest Day of the Tentacle two things: (\d+) of (\d+) records of two things as its own sentences answer \((\d+) not tried", output)
        drev = re.search(r"selftest revealed Day of the Tentacle: (\d+) things made touchable, (\d+) with answers of their own", output)
        if dottCases and (not dtwo or 50 * int(dtwo.group(3)) > int(dtwo.group(2)) or not drev or int(drev.group(1)) < 18):
            raise SystemExit('FAIL: Day of the Tentacle\'s records with the kids\' own things not replayed\n' + output[-2000:])
        # (From 0308, its export of 0308's: Oozo's box,
        # room 26's 185, drawn in its picture 1 as its game draws it, in
        # costume 116: there that picture shows more than what 191, popped
        # Oozo, shows over the place in its own picture 1, as 185's own image
        # did: nothing.)
        if dottCases >= 5:
            scene = object_pictures(worlds/'tentacle-26.svw')
            box, oozo = scene.get(185), scene.get(191)
            drawn = 0
            if box and oozo and len(box[5]) > 1 and len(oozo[5]) > 1:
                x, y, w, h = box[:4]
                ox, oy, ow, oh = oozo[:4]
                for i in range(w * h):
                    if box[5][1][i] == box[5][0][i]:
                        continue
                    sx, sy = x + i % w - ox, y + i // w - oy
                    drawn += not (0 <= sx < ow and 0 <= sy < oh) or oozo[5][1][sy * ow + sx] != box[5][1][i]
            if drawn < 32:
                raise SystemExit(f'FAIL: Day of the Tentacle\'s Oozo\'s box not drawn as its game draws it (room 26, 185\'s picture 1: {drawn} pixels of its own; '
                                 'export Day of the Tentacle again: tools/export_worlds.py)')
        # (From 0313, its export of 0313's: its horse asleep, costume 89 in
        # its animation 9 (kWorldCastPoses), written beside its costume, its
        # stand not the costume's own; standing and its animation's frames as
        # a walk, no talk of its own.)
        if dottCases >= 7:
            asleep, awake = worlds/'tentacle-c89-p9.svc', worlds/'tentacle-c89.svc'
            def kinds(path):
                data, p, found = path.read_bytes(), 8 + 768, set()
                for _ in range(struct.unpack_from('<H', data, 6)[0] if data[:4] == b'SVC1' else 0):
                    found.add(data[p + 1])
                    width, height = struct.unpack_from('<HH', data, p + 8)
                    p += 12 + 2 * width * height
                return found
            if not asleep.exists() or not awake.exists() or asleep.read_bytes() == awake.read_bytes() or kinds(asleep) != {0, 1}:
                raise SystemExit('FAIL: Day of the Tentacle\'s horse asleep not written as its game draws it (tentacle-c89-p9.svc; export Day of the Tentacle again: tools/export_worlds.py)')
        # (From 0319, its export of 0319's: the salesman's talk written
        # (tentacle-talks.svq), and the chattering teeth caught drawn in the
        # grate in their costume 115 (room 26, 182's picture 1, kWorldActorThings):
        # 32 of its pixels at least not the place's.)
        if dottCases >= 8:
            talks = worlds/'tentacle-talks.svq'
            data = talks.read_bytes() if talks.exists() else b''
            if data[:2] == b'\x1f\x8b':
                data = gzip.decompress(data)
            teeth = object_pictures(worlds/'tentacle-26.svw').get(182)
            drawn = sum(teeth[5][1][i] != teeth[5][0][i] for i in range(teeth[2] * teeth[3])) if teeth and len(teeth[5]) > 1 else 0
            if data[:3] != b'SVQ' or drawn < 32:
                raise SystemExit(f'FAIL: Day of the Tentacle\'s founding fathers\' story not written as its game plays it (its talks file {"there" if data[:3] == b"SVQ" else "missing"}, '
                                 f'the teeth caught drawn in {drawn} pixels; export Day of the Tentacle again: tools/export_worlds.py)')
        print(f'PASS: {dt.group(1)} of Day of the Tentacle\'s things played as a player plays them (the kids\' own things from its start carried, each once, the dentures by '
              f'the textbook, the horse asleep after, Oozo\'s box by the scalpel, Oozo gone and his box drawn, the time capsule\'s vinegar by the wine put in, either order, the lab coat by the sign given to Red Edison, '
              f'the horse drawn asleep, the founding fathers\' story to the quill pen, Red Edison\'s battery, the rain, the kite\'s session), {dt.group(3)} kept')
        # (From 0305) The Last Crusade's things shown by what its game keeps,
        # as a player plays them, where its export is 0305's (indy3-v32):
        # Henry's house's table cloth pulled (or picked up) off once its plant
        # is moved, the chest under it found; the sticky tape from behind the
        # bookcase made the small key at Indy's office's jar, the chest
        # unlocked with it and opened, shut and opened again, its old book
        # taken; Venice's wine bottle refused until looked at, then given and
        # used with the fountain; through saves and loads. Before, the cloth
        # never came off, the chest was never unlocked, the old book never
        # taken and the bottle refused for good.
        ih = re.search(r"selftest the Last Crusade's things: (\d+) of (\d+) played as a player plays them .*?, (\d+) kept through saves and loads; (\d+) failed", output)
        indyCases = (1 if exported_since(worlds, 'indy3', 32) and all((worlds/f'indy3-{room}.svw').exists() for room in (7, 2)) else 0) + \
            (1 if exported_since(worlds, 'indy3', 32) and (worlds/'indy3-15.svw').exists() else 0)
        # (From 0333, its export of 0333's (indy3-v33): the Venice library's
        # metal post taken with its cordon (room 182), a slab no door, used
        # with it without the diary refused, with it a wrong slab into the pit
        # (19) and the arrow back, the one over the catacombs into them (50);
        # the whip given by the piazza's entry once, the catacombs' wooden
        # plug (room 61) hooked (52's hook) and pulled out with it; through
        # saves and loads. Before, the post was never touched, every slab was
        # a door into the pit, nothing led into the catacombs and the whip was
        # never carried.)
        venice = exported_since(worlds, 'indy3', 33)
        # (From 0338, its export of 0338's (indy3-v34): the pit left by its
        # hole, the piazza too.)
        catacombs = exported_since(worlds, 'indy3', 34)
        indyCases += (1 if venice and all((worlds/f'indy3-{room}.svw').exists() for room in (182, 180, 2, 19, 50) + ((15,) if catacombs else ())) else 0) + \
            (1 if venice and all((worlds/f'indy3-{room}.svw').exists() for room in (15, 16, 52, 61)) else 0)
        # (From 0338, its export of 0338's (indy3-v34): the catacombs' water
        # let out with the plug, the gap refused then, room 47's way down into
        # room 56 once room 61 is left; the guard's capture out of the pit by
        # its hole, his line by the times, the post put back, the third time
        # nothing said; the bottle filled at a fountain, the torch's mud washed
        # away, the torch pulled into room 60; the castle's brick pushed out
        # from room 155, the whip's swing up onto the ledge above; through
        # saves and loads. Before, none was played.)
        indyCases += sum(1 for rooms in ((15, 52, 61, 60, 91, 47, 55, 56), (182, 180, 2, 19, 15), (15, 51, 60), (15, 155, 13))
                         if catacombs and all((worlds/f'indy3-{room}.svw').exists() for room in rooms))
        # (From 0340, its export of 0340's (indy3-v35): the diary opened in a
        # reading room, its page (room 75) shown as a screen, its note told
        # over it, the window then read by it; the knight's tomb opened and its
        # shield seen, the catacombs' manhole on to Castle Brunwald's gate
        # (room 12), the boat chase and the flight played on; through saves and
        # loads. Before, neither was played.)
        page = exported_since(worlds, 'indy3', 35)
        indyCases += sum(1 for rooms in ((2, 180, 182, 75), (58, 53, 15, 12))
                         if page and all((worlds/f'indy3-{room}.svw').exists() for room in rooms))
        # (From 0349, its export of 0349's (indy3-v36), with its talks: the
        # butler at Castle Brunwald's door (rooms 12 and 22), his talk the
        # first time, Indy let in, none again; through a save and a load.)
        butler = exported_since(worlds, 'indy3', 36)
        indyCases += 1 if butler and (worlds/'indy3-talks.svq').exists() and all((worlds/f'indy3-{room}.svw').exists() for room in (12, 22)) else 0
        # (From 0352, its export of 0352's (indy3-v37), with its talks: the
        # castle's first floor (room 20) arrived at from its hall (22), a
        # guard's catch, the corridor's close-up (132) a screen, his talk;
        # a fight let go back where the catch began, the guard there still,
        # caught again and talked past, kept, the next guard's catch then;
        # with the pass of room 34 carried, it shown (unsigned a fight;
        # signed, back to his questions), and the outfit read (the uniform 406
        # waving Indy past); through saves and loads. Before, the castle's
        # floors had no guards.)
        guards = exported_since(worlds, 'indy3', 37) and (worlds/'indy3-talks.svq').exists() and all((worlds/f'indy3-{room}.svw').exists() for room in (22, 20, 132))
        indyCases += (1 if guards else 0) + (1 if guards and (worlds/'indy3-34.svw').exists() else 0)
        # (From 0358, its export of 0358's (indy3-v38): the uniform of room 27
        # picked up and put on (the outfit kept, Indy's own clothes carried),
        # a guard's talk begun in it; the pass of room 34 signed at the
        # stamping machine (room 26); through saves and loads. Before, neither
        # was filed.)
        worn = guards and exported_since(worlds, 'indy3', 38) and all((worlds/f'indy3-{room}.svw').exists() for room in (27, 26, 34))
        indyCases += 1 if worn else 0
        # (From 0364, its export of 0364's (indy3-v39), with its boxing file:
        # the first guard's talk ended in a fight, its bout over his talk's
        # place, let go as another place is entered; won, the guard beaten and
        # a knock-out kept, caught no more; the second guard's lost, back where
        # the catch began, not beaten; through a save and a load. Before, a
        # fight was let go unplayed.)
        boxed = guards and exported_since(worlds, 'indy3', 39) and (worlds/'indy3-box.svd').exists()
        indyCases += 1 if boxed else 0
        # (From 0373, its export of 0373's (indy3-v40): the officer of room
        # 140 reached from the first floor, his talk in place, his fight
        # lost (Indy first) and won (he first), beaten by bit 1496, pass 337
        # given by his search; the pass handed over by his talk, stamped at
        # room 26's machine and shown to the second guard, who waves Indy
        # past; Indy's own clothes put on again, the hook's key found in room
        # 147's chest and used, the uniform 406 off its hook and put on;
        # through saves and loads. Before, none of them was played.)
        officer = boxed and exported_since(worlds, 'indy3', 40) and (worlds/'indy3-140.svw').exists()
        indyCases += (1 if officer else 0) + (1 if officer and (worlds/'indy3-26.svw').exists() else 0) + \
            (1 if exported_since(worlds, 'indy3', 40) and all((worlds/f'indy3-{room}.svw').exists() for room in (27, 147)) and guards else 0)
        # (From 0374, its export of 0374's (indy3-v41): Henry's cell drawn as
        # it is arrived at, its door refused while locked and unlocked with
        # the key, another's cell left with nothing found, Henry's left with
        # him found, the guards' passes let go and the knock-outs at 4; through
        # a save and a load; locked again. Before, none of them was played.
        # From 0375 its key picked up in room 162, where its game shows it.)
        indyCases += 1 if guards and exported_since(worlds, 'indy3', 41) and all((worlds/f'indy3-{room}.svw').exists() for room in (162, 131, 164)) else 0
        # (From 0375, its export of 0375's (indy3-v42): the alarm by Henry's
        # cell let go with the pass (520) signed, not unsigned; through a save
        # and a load.)
        indyCases += 1 if exported_since(worlds, 'indy3', 42) and all((worlds/f'indy3-{room}.svw').exists() for room in (31, 34)) else 0
        # (And Henry's captor's talk over room 31, begun itself: the old book
        # shown taken, the fight, the diary taken once talked past.)
        indyCases += 1 if exported_since(worlds, 'indy3', 42) and all((worlds/f'indy3-{room}.svw').exists() for room in (31, 2, 7)) else 0
        # (From 0376, its export of 0376's (indy3-v43): Henry's capture, his
        # cell left with the alarm let go (nothing) and armed (his captor's
        # talk), the fight (back in the cell), talked past (the things taken,
        # room 25); through a save and a load.)
        indyCases += 1 if exported_since(worlds, 'indy3', 43) and all((worlds/f'indy3-{room}.svw').exists() for room in (2, 162, 34, 164, 131, 31, 25)) else 0
        # (From 0377, its export of 0377's (indy3-v44): room 25 tied up after
        # the capture, Henry beside, its door locked; rocked, the suit of armor
        # too far, the end (back), freed; out by the fireplace with Henry found
        # (the pass taken) and not (kept); through a save and a load.)
        indyCases += 1 if exported_since(worlds, 'indy3', 44) and all((worlds/f'indy3-{room}.svw').exists() for room in (34, 25, 77)) else 0
        # (From 0570, its export of 0570's (indy3-v60): the marks, room 142's
        # 350 and room 164's 513 adding to them once, a type-1 guard's fight
        # won adding his search's 15, none with bit 1507 set; through saves
        # and loads.)
        indyCases += 1 if boxed and exported_since(worlds, 'indy3', 60) and all((worlds/f'indy3-{room}.svw').exists() for room in (142, 164, 22, 20, 132)) else 0
        # (From 0571, its export of 0571's (indy3-v61, after 0570's v60): the kitchen's 401 used
        # with pass 337 unstamped and stamped, 402 ready 1200 ticks later and
        # picked up, the dog of room 34 barring the pass until 402 is given
        # him, asleep after; through saves and loads. Before, 402 was never
        # picked up, so the pass by the dog was taken with him awake.)
        kitchen = exported_since(worlds, 'indy3', 61) and all((worlds/f'indy3-{room}.svw').exists() for room in (26, 34)) and (worlds/'indy3-c77-p14.svc').exists()
        indyCases += 1 if kitchen else 0
        if kitchen and "the kitchen's 401 and 402 and the dog" in output:
            raise SystemExit('FAIL: the Last Crusade\'s kitchen and its dog not played as a player plays them\n' + output[-2000:])
        # (From 0574, its export of 0574's (indy3-v62, after 0571's v61): the
        # biplane's cockpit, room 36's 537 walked to once (+ 129), room 37
        # its clock's file played as its scripts have it: six waits, late
        # from the fourth, ending in the boarding; 537's walk at + 129 nought
        # filed to room 37, and at one none; its exits back before late and
        # boarding after, the clock run out boarding too; through a save and a
        # load made there. Before, 537 walked to went to room 39 at once.)
        cockpit = exported_since(worlds, 'indy3', 62) and all((worlds/f'indy3-{room}.svw').exists() for room in (36, 37, 39))
        indyCases += 1 if cockpit else 0
        # (From 0575 its controls: its switches, gauge, lamps, primer and
        # throttle as its scripts play them; its start's five ways (global
        # 49); the flight from it with 18 planes and room 41's 1499 not set,
        # flown until over, and let go; its file with its start's two lines.)
        controls = cockpit and exported_since(worlds, 'indy3', 63)
        indyCases += 1 if controls else 0
        if cockpit:
            check_cockpit(worlds, controls)
            if "the cockpit (rooms 36 and 37" in output:
                raise SystemExit('FAIL: the Last Crusade\'s cockpit not played as a player plays it\n' + output[-2000:])
            if controls and "the cockpit's controls (room 37" in output:
                raise SystemExit('FAIL: the Last Crusade\'s cockpit\'s controls not played as a player plays them\n' + output[-2000:])
        if not ih or ih.group(4) != '0' or ih.group(1) != ih.group(2) or ih.group(3) != ih.group(1) or int(ih.group(2)) < indyCases:
            raise SystemExit('FAIL: the Last Crusade\'s things shown by what its game keeps, as a player plays them (export the Last Crusade again: tools/export_worlds.py)\n' + output[-2000:])
        # (And its replays carry the bottle into the records that use it: its
        # records of two tried but one in fifty at most.)
        itwo = re.search(r"selftest Indiana Jones and the Last Crusade two things: (\d+) of (\d+) records of two things as its own sentences answer \((\d+) not tried", output)
        if indyCases and (not itwo or 50 * int(itwo.group(3)) > int(itwo.group(2))):
            raise SystemExit('FAIL: the Last Crusade\'s records with its wine bottle not replayed\n' + output[-2000:])
        veniceSaid = '; the library\'s post and slabs into the pit or the catacombs, the whip and the catacombs\' plug' if venice else ''
        veniceSaid += '; the catacombs\' water and its ways, the guard\'s capture, the torch washed with the bottle\'s water, the castle\'s brick and the whip' if catacombs else ''
        veniceSaid += '; the diary\'s page and the window by it, the knight\'s shield and the way to Brunwald' if page else ''
        veniceSaid += '; the butler at Brunwald\'s door' if butler else ''
        veniceSaid += '; the castle\'s guards caught, talked past or a fight let go, a pass shown and the outfit read' if guards else ''
        veniceSaid += '; the uniform put on and the pass signed' if worn else ''
        veniceSaid += '; a guard\'s fight won and lost' if boxed else ''
        veniceSaid += '; the officer\'s talk and fight, pass 337 handed over, stamped and shown, the uniforms off and on, the hook\'s key' if officer else ''
        veniceSaid += '; the kitchen\'s 402 ready in time and given to the dog, the pass by him then taken' if kitchen else ''
        veniceSaid += '; the biplane\'s cockpit, Henry\'s clock, its exits and the boarding' if cockpit else ''
        print(f'PASS: {ih.group(1)} of the Last Crusade\'s things shown by what its game keeps played as a player plays them (Henry\'s house\'s table cloth by its plant, '
              f'the small key made at the office\'s jar, the chest unlocked and opened, its old book taken; Venice\'s wine bottle given once looked at{veniceSaid}), {ih.group(3)} kept')
        # (From 0306) Sam & Max's Max as a player plays him, where its export
        # is 0306's (samnmax-v32): Max, whom its start gives Sam in room 1,
        # which no place exports, carried by his name once, the first time one
        # of its places is shown (none while the other checks run), his
        # picture in its box drawn as the pointer when held; held from the box
        # through its own controls and used on the dead guy of its street
        # (room 9), his answer's lines said in turn, the carnival tickets
        # carried, Max kept, not twice; through saves and loads. Before, Max
        # was never carried, and none of his uses could be played.
        sm = re.search(r"selftest Sam & Max's things: (\d+) of (\d+) played as a player plays them .*?, (\d+) lines said in turn, (\d+) kept through saves and loads; (\d+) failed", output)
        snmCases = 2 if exported_since(worlds, 'samnmax', 32) and all((worlds/f'samnmax-{room}.svw').exists() for room in (7, 9, 15)) else 0
        if not sm or sm.group(5) != '0' or sm.group(1) != sm.group(2) or sm.group(4) != sm.group(1) or int(sm.group(2)) < snmCases or (snmCases and int(sm.group(3)) < 2):
            raise SystemExit('FAIL: Sam & Max\'s Max as a player plays him (export Sam & Max again: tools/export_worlds.py)\n' + output[-2000:])
        # (And its replay of two things carries Max into the records that use
        # him, each through its own controls as recorded: 15 at least.)
        snmHeld = re.search(r"selftest Sam & Max Hit the Road two things held from its start: (\d+) records of two things with one its start gives held, (\d+) of them through its own controls", output)
        if snmCases and (not snmHeld or int(snmHeld.group(1)) < 15 or snmHeld.group(2) != snmHeld.group(1)):
            raise SystemExit('FAIL: Sam & Max\'s records with Max held not replayed through its own controls\n' + output[-2000:])
        print(f'PASS: {sm.group(1)} of Sam & Max\'s things played as a player plays them (Max from its start carried, his picture in its box, held from it and used on the '
              f'dead guy of the street, the carnival tickets carried), {sm.group(3)} lines said in turn, {sm.group(4)} kept')
        # (From 0314) Sam & Max's free ride pass and the Cone of Tragedy's ride,
        # where its export is 0314's (samnmax-v33): the pass, which the freak
        # show's entry (room 16) gives the first time, carried on entering it,
        # once (not on showing another place, not again), held from its box
        # and given to the Cone of Tragedy's operator (room 17): the ride's
        # lines in turn, the pass used up, the magnet carried; the carnival
        # tickets given to its doorman (room 15): his lines, then into the
        # freak show where its record leaves them, the pass carried there;
        # through saves and loads. Before, the pass was never carried, the
        # ride never played, and the tickets' every use was the usual answer.
        # Its replay of two things carries the pass into the records that use
        # it, through its own controls as recorded (16 at least with Max's).
        sr = re.search(r"selftest Sam & Max's ride: (\d+) of (\d+) played as a player plays them .*?, (\d+) lines said in turn, (\d+) kept through saves and loads", output)
        rideCases = 3 if exported_since(worlds, 'samnmax', 33) and all((worlds/f'samnmax-{room}.svw').exists() for room in (7, 9, 15, 16, 17)) else 0
        if rideCases and (not sr or sr.group(1) != sr.group(2) or sr.group(4) != sr.group(1) or int(sr.group(2)) < rideCases or int(sr.group(3)) < 7 or sm.group(5) != '0'):
            raise SystemExit('FAIL: Sam & Max\'s free ride pass and the Cone of Tragedy\'s ride as a player plays them (export Sam & Max again: tools/export_worlds.py)\n' + output[-2000:])
        if rideCases and (not snmHeld or int(snmHeld.group(1)) < 16 or snmHeld.group(2) != snmHeld.group(1)):
            raise SystemExit('FAIL: Sam & Max\'s records with the free ride pass held not replayed through its own controls\n' + output[-2000:])
        if rideCases:
            print(f'PASS: {sr.group(1)} of Sam & Max\'s ride played as a player plays it (the free ride pass carried on entering the freak show, given to the Cone of Tragedy\'s '
                  f'operator, the magnet carried; the carnival tickets given to its doorman, into the freak show), {sr.group(3)} lines said in turn, {sr.group(4)} kept')
        # (From 0318) Sam & Max's talks, menus of icons (its talks file's
        # first, "SVQ3": each choice's picture), as a player plays them, where
        # its export is 0318's (samnmax-v34): the Cone of Tragedy's operator
        # (room 17) talked to through its own controls, each menu drawn by its
        # icons in the choice list and tapped, each step's lines said in turn,
        # his questions come back to as one menu whichever is asked, the ride
        # asked about, the magnet carried, through a save and a load;
        # Doug (room 23) asked about the vortex, back at his menu, left; a freak
        # of the freak show (room 16) by his own thing. Before, each was its
        # first line or its thing's usual answer.
        stalk = re.search(r"selftest Sam & Max's conversations: (\d+) of (\d+) played as a player plays them .*?, (\d+) choices tapped, (\d+) icons drawn, (\d+) lines said in turn, (\d+) kept through saves and loads; (\d+) failed", output)
        talkCases = 3 if exported_since(worlds, 'samnmax', 34) and (worlds/'samnmax-talks.svq').exists() and all((worlds/f'samnmax-{room}.svw').exists() for room in (16, 17, 23)) else 0
        if not stalk or stalk.group(7) != '0' or stalk.group(1) != stalk.group(2) or int(stalk.group(2)) < talkCases or \
                (talkCases and (int(stalk.group(3)) < 9 or int(stalk.group(4)) < 19 or int(stalk.group(5)) < 40 or stalk.group(6) == '0')):
            raise SystemExit('FAIL: Sam & Max\'s talks, menus of icons, as a player plays them (export Sam & Max again: tools/export_worlds.py)\n' + output[-2000:])
        if talkCases:
            print(f'PASS: {stalk.group(1)} of Sam & Max\'s talks played as a player plays them (the Cone of Tragedy\'s operator, Doug, a freak: their menus drawn by their '
                  f'icons and tapped), {stalk.group(3)} choices tapped, {stalk.group(4)} icons drawn, {stalk.group(5)} lines said in turn, {stalk.group(6)} kept')
        # (From 0324) Sam & Max's things carried used on each other in its box,
        # as a player plays them, where its export is 0324's (samnmax-v35):
        # one held from the box, the box opened again with it still held,
        # another's cell tapped: the magnet on the ball retriever, the black
        # light on the toy flashlight either way, the one each uses up gone,
        # its lines in turn, through a save and a load; and as recorded the golf
        # card picked up (its travel map's save) and Doug given the treat (the
        # trailer key, room 76 shown). Before, opening the box let the thing
        # held go, and none was recorded.
        sbox = re.search(r"selftest Sam & Max's box: (\d+) of (\d+) played as a player plays them .*?, (\d+) lines said in turn, (\d+) kept through saves and loads; (\d+) failed", output)
        # (From 0326, samnmax-v36: also the flashlight's class the black light
        # gives kept, and the box's usual answer, the tickets on the flashlight.)
        boxCases = (5 if exported_since(worlds, 'samnmax', 36) else 4) if exported_since(worlds, 'samnmax', 35) and (worlds/'samnmax-7.svw').exists() else 0
        if not sbox or sbox.group(5) != '0' or sbox.group(1) != sbox.group(2) or int(sbox.group(2)) < boxCases or (boxCases and (int(sbox.group(3)) < 3 or sbox.group(4) == '0')):
            raise SystemExit('FAIL: Sam & Max\'s things carried used on each other in its box (export Sam & Max again: tools/export_worlds.py)\n' + output[-2000:])
        if boxCases:
            print(f'PASS: {sbox.group(1)} of Sam & Max\'s things carried used on each other in its box as a player plays them, {sbox.group(3)} lines said in turn, {sbox.group(4)} kept')
        # (From 0401) Sam & Max's later things, as a player plays them, where
        # its export is 0401's (samnmax-v37): the psychic repairman (room 30)
        # talked to through its own controls, 997 and 1056 asked, left, his
        # tool carried and used on the World of Fish's bolt (room 35); Max on
        # the dinosaur park's mammoth (room 59), its hair carried; Max on the
        # World of Fish's loose end (room 32), on to the ball of twine (room
        # 27), the loose end carried; each answer's lines in turn, through
        # saves and loads. Before, none of them was recorded.
        slater = re.search(r"selftest Sam & Max's later things: (\d+) of (\d+) played as a player plays them .*?, (\d+) choices tapped, (\d+) lines said in turn, (\d+) kept through saves and loads; (\d+) failed", output)
        laterCases = 3 if exported_since(worlds, 'samnmax', 37) and (worlds/'samnmax-talks.svq').exists() and all((worlds/f'samnmax-{room}.svw').exists() for room in (27, 30, 32, 35, 59)) else 0
        if (laterCases and not slater) or (slater and (slater.group(6) != '0' or slater.group(1) != slater.group(2) or int(slater.group(2)) < laterCases or
                (laterCases and (int(slater.group(3)) < 3 or int(slater.group(4)) < 12 or int(slater.group(5)) < 2)))):
            raise SystemExit('FAIL: Sam & Max\'s later things as a player plays them (export Sam & Max again: tools/export_worlds.py)\n' + output[-2000:])
        # (And its records of two each tried with what they hold carried, as
        # its export carries it (the tool a talk gives, the loose end an
        # answer of two takes among them), else not tried for a reason given:
        # away there, no tap finding it, nobody there, no picture to carry.)
        sheld = re.search(r"selftest Sam & Max Hit the Road two things: (\d+) of (\d+) records of two things through its own controls as its own sentences answer \((\d+) not tried: (\d+) with one carried that has no picture to carry, (\d+) away there, (\d+) where no tap finds it, (\d+) nobody there", output)
        if laterCases and (not sheld or int(sheld.group(3)) != sum(int(sheld.group(k)) for k in range(4, 8))):
            raise SystemExit('FAIL: Sam & Max\'s records of two things not each tried with what they hold carried as its export carries it\n' + output[-2000:])
        if laterCases:
            print(f'PASS: {slater.group(1)} of Sam & Max\'s later things played as a player plays them (the psychic repairman\'s tool, the mammoth\'s hair, the loose end), '
                  f'{slater.group(3)} choices tapped, {slater.group(4)} lines said in turn, {slater.group(5)} kept; {sheld.group(1)} of {sheld.group(2)} of its records of two tried, {sheld.group(3)} not, each for its reason')
        # (From 0402) Sam & Max's World of Fish, as a player plays it, where its
        # export is 0402's (samnmax-v38): the repairman's tool got through his
        # talk; Max on the big fish (room 35), Sam not on it, its lines as
        # recorded; the tool on its bolt, the bolt's class kept as taken; the
        # fish used alone, Sam on it, kept through a save and a load; Max on
        # the fish again, its lines in turn, the fish dropped and the one played
        # taken on to the deck (room 32) where its record leaves them; and the
        # vortex and the tar slide (rooms 36 and 60) shown, a thing of each
        # looked at, its lines as recorded. Before, the bolt's class and Sam on
        # the fish were not kept, the fish was played from a picture it is
        # never in, and the two places answered nothing.
        sfish = re.search(r"selftest Sam & Max's World of Fish: (\d+) of (\d+) played as a player plays them .*?, (\d+) lines said in turn, (\d+) kept through saves and loads; (\d+) failed", output)
        fishCases = 3 if exported_since(worlds, 'samnmax', 38) and (worlds/'samnmax-talks.svq').exists() and all((worlds/f'samnmax-{room}.svw').exists() for room in (30, 32, 35, 36, 60)) else 0
        # (From 0403, where its export is 0403's (samnmax-v39): also the
        # jungle inn's volcano and sign (room 51, 478 and 479), each looked
        # at, its lines as recorded. Before, room 51 was arrived at but
        # neither answered (each used from a walk-to spot it has not), and
        # the place was left out.)
        innCases = 2 if fishCases and exported_since(worlds, 'samnmax', 39) and (worlds/'samnmax-51.svw').exists() else 0
        fishCases += innCases
        # (From 0449, where its export is 0449's (samnmax-v40): also Sam taken
        # off the big fish by a tap on its bolt (not by one on the fish), the
        # freezer of room 56 (529, no door now) used alone, its lines in turn,
        # on to room 55 where its person (costume 228) is there then and not
        # before, its values kept through a save and a load; room 53's person
        # of costume 267 talked to, a choice tapped. Before, the freezer was a
        # door to room 53, room 55's person never came, Sam stayed on the fish
        # whatever was tapped, and room 53's person was no talk.)
        fishLater = 3 if innCases and exported_since(worlds, 'samnmax', 40) and all((worlds/f'samnmax-{room}.svw').exists() for room in (53, 55, 56)) else 0
        fishCases += fishLater
        # (From 0462, where its export is 0462's (samnmax-v41): also the four
        # talks whose strips page (room 53's of costumes 265 and 266, room
        # 54's, room 55's once come), each talked to, each page's icons a row
        # of their own, a choice past the first page tapped, its lines in
        # turn; and Sam taken off the big fish by the back sign. Before, those
        # four were no talks, and Sam stayed on the fish out of room 35.)
        fishPaged = 4 if fishLater and exported_since(worlds, 'samnmax', 41) and (worlds/'samnmax-54.svw').exists() else 0
        fishCases += fishPaged
        if (fishCases and not sfish) or (sfish and (sfish.group(5) != '0' or sfish.group(1) != sfish.group(2) or int(sfish.group(2)) < fishCases or
                (fishCases and (int(sfish.group(3)) < (28 if fishLater else 18 if innCases else 15) or int(sfish.group(4)) < (3 if fishLater else 1))))):
            raise SystemExit('FAIL: Sam & Max\'s World of Fish as a player plays it (export Sam & Max again: tools/export_worlds.py)\n' + output[-2000:])
        if fishCases:
            inn = ", the jungle inn's volcano and sign" if innCases else ''
            inn += "; Sam off the fish by another tap, the freezer used on to room 55, room 53's person talked to" if fishLater else ''
            inn += "; the four talks whose strips page, a later page's choice tapped; Sam off the fish by the back sign" if fishPaged else ''
            print(f'PASS: {sfish.group(1)} of Sam & Max\'s World of Fish played as a player plays it (Max on the big fish, the tool on its bolt, Sam on it, on to the deck; '
                  f'the vortex{inn} and the tar slide looked at), {sfish.group(3)} lines said in turn, {sfish.group(4)} kept')
        # (From 0469, where its export is 0469's (samnmax-v42): Gator Golf (room
        # 25) as a player plays it: the walk across (252) barred as the gators
        # start; a lane tapped with no fish on the tee moving none; the fish
        # bucket held and used on the tee, fish on it kept; the gators laid lane
        # by lane by 79's rule (one past spot 2 and back), through a save and a
        # load; laid, the walk across taken at once into room 26, and again
        # from room 25. Before, 252 was a plain door and the lanes answered
        # nothing.)
        sgator = re.search(r"selftest Sam & Max's Gator Golf: (\d+) of (\d+) played as a player plays them .*?, (\d+) kept through saves and loads; (\d+) failed", output)
        gatorCases = 1 if fishCases and exported_since(worlds, 'samnmax', 42) and all((worlds/f'samnmax-{room}.svw').exists() for room in (25, 26)) else 0
        if (gatorCases and not sgator) or (sgator and (sgator.group(4) != '0' or sgator.group(1) != sgator.group(2) or int(sgator.group(2)) < gatorCases or
                (gatorCases and int(sgator.group(3)) < 1))):
            raise SystemExit('FAIL: Sam & Max\'s Gator Golf as a player plays it (export Sam & Max again: tools/export_worlds.py)\n' + output[-2000:])
        if gatorCases:
            print(f'PASS: {sgator.group(1)} of Sam & Max\'s Gator Golf played as a player plays it (the walk across barred, the gators laid lane by lane, on into room 26), {sgator.group(3)} kept')
        # (From 0470, where its export is 0470's (samnmax-v43): the Mystery
        # Vortex's magnets (rooms 37 and 38) as a player plays them: a hall door
        # shut as the game starts them, told so; the mirror to the magnets'
        # room; its levers set by their Use to a wrong door's code, each telling
        # its colour; out: the doors open by their codes, the wrong one turning
        # them round, the drawn one still shut; through a save and a load; its
        # code set, the drawn door on into room 39. Before, each door went to
        # room 39 as the hall began and the mirror went nowhere. From 0504
        # where its export is 0504's (samnmax-v45): the mirror no door, tapped
        # with the hand, its answer going on to the magnets' room.)
        svortex = re.search(r"selftest Sam & Max's Mystery Vortex: (\d+) of (\d+) played as a player plays them .*?, (\d+) kept through saves and loads; (\d+) failed", output)
        vortexCases = 1 if fishCases and exported_since(worlds, 'samnmax', 45) and all((worlds/f'samnmax-{room}.svw').exists() for room in (37, 38, 39)) else 0
        if (vortexCases and not svortex) or (svortex and (svortex.group(4) != '0' or svortex.group(1) != svortex.group(2) or int(svortex.group(2)) < vortexCases or
                (vortexCases and int(svortex.group(3)) < 1))):
            raise SystemExit('FAIL: Sam & Max\'s Mystery Vortex as a player plays it (export Sam & Max again: tools/export_worlds.py)\n' + output[-2000:])
        if vortexCases:
            print(f'PASS: {svortex.group(1)} of Sam & Max\'s Mystery Vortex played as a player plays it (its magnets\' levers set, a wrong door turned round, the drawn one on into room 39), {svortex.group(3)} kept')
        # (From 0496, where its export is 0496's (samnmax-v44): the mood ring as
        # a player plays it: the ball retriever with the magnet on it used on
        # the ball of twine (room 28), the ring carried, through a save and a
        # load; given to Shuv-Oohl (room 39), the potion carried, back in the
        # vortex's hall (room 37) by the door drawn. Before, the ring had no
        # picture to carry it by, and given to her it answered nothing.)
        sring = re.search(r"selftest Sam & Max's mood ring: (\d+) of (\d+) played as a player plays it .*?, (\d+) lines said in turn, (\d+) kept through saves and loads; (\d+) failed", output)
        ringCases = 1 if vortexCases and exported_since(worlds, 'samnmax', 44) and all((worlds/f'samnmax-{room}.svw').exists() for room in (24, 28)) else 0
        if (ringCases and not sring) or (sring and (sring.group(5) != '0' or sring.group(1) != sring.group(2) or int(sring.group(2)) < ringCases or
                (ringCases and (int(sring.group(3)) < 2 or int(sring.group(4)) < 1)))):
            raise SystemExit('FAIL: Sam & Max\'s mood ring as a player plays it (export Sam & Max again: tools/export_worlds.py)\n' + output[-2000:])
        if ringCases:
            print(f'PASS: {sring.group(1)} of Sam & Max\'s mood ring played as a player plays it (the ring given by the ball of twine, given to Shuv-Oohl, back in the hall by the door drawn), {sring.group(3)} lines said, {sring.group(4)} kept')
        # (From 0505, where its export is 0505's (samnmax-v46): the dunk booth
        # as a player plays it: room 25 come into the first time (Max in the
        # booth), the booth's door used (room 26): the golf mange carried, the
        # hatch touchable; the hatch used: the snow globe touchable; through a
        # save and a load; the globe looked at: carried; the door again: only
        # its lines. Before, Max was never in the booth, the hatch never
        # touchable and the globe never carried.)
        sbooth = re.search(r"selftest Sam & Max's dunk booth: (\d+) of (\d+) played as a player plays it .*?, (\d+) lines said in turn, (\d+) kept through saves and loads; (\d+) failed", output)
        boothCases = 1 if gatorCases and exported_since(worlds, 'samnmax', 46) and all((worlds/f'samnmax-{room}.svw').exists() for room in (24, 25, 26)) else 0
        if (boothCases and not sbooth) or (sbooth and (sbooth.group(5) != '0' or sbooth.group(1) != sbooth.group(2) or int(sbooth.group(2)) < boothCases or
                (boothCases and (int(sbooth.group(3)) < 1 or int(sbooth.group(4)) < 1)))):
            raise SystemExit('FAIL: Sam & Max\'s dunk booth as a player plays it (export Sam & Max again: tools/export_worlds.py)\n' + output[-2000:])
        if boothCases:
            print(f'PASS: {sbooth.group(1)} of Sam & Max\'s dunk booth played as a player plays it (Max in the booth, the mange, the hatch, the snow globe carried), {sbooth.group(3)} lines said, {sbooth.group(4)} kept')
        # (From 0506, where its export is 0506's (samnmax-v47): the ice pick
        # given to the psychic repairman (room 30), used on the cork in the
        # box, the cork on the snow globe, each refused before its step,
        # through saves and loads. Before, none of the three classes was kept.)
        scork = re.search(r"selftest Sam & Max's cork: (\d+) of (\d+) played as a player plays it .*?, (\d+) lines said in turn, (\d+) kept through saves and loads; (\d+) failed", output)
        corkCases = 1 if boothCases and exported_since(worlds, 'samnmax', 47) and all((worlds/f'samnmax-{room}.svw').exists() for room in (30, 53, 56)) else 0
        if (corkCases and not scork) or (scork and (scork.group(5) != '0' or scork.group(1) != scork.group(2) or int(scork.group(2)) < corkCases or
                (corkCases and (int(scork.group(3)) < 2 or int(scork.group(4)) < 1)))):
            raise SystemExit('FAIL: Sam & Max\'s cork as a player plays it (export Sam & Max again: tools/export_worlds.py)\n' + output[-2000:])
        if corkCases:
            print(f'PASS: {scork.group(1)} of Sam & Max\'s cork played as a player plays it (the pick read by the repairman, the cork cut free, the globe corked), {scork.group(3)} lines said, {scork.group(4)} kept')
        # (From 0519, where its export is 0519's (samnmax-v48): the snow globe
        # charged in the mini-vortex booth (room 40), its session on and run
        # out, the charge lost leaving uncorked, kept corked, the globe looked
        # at carried, through a save and a load.)
        smini = re.search(r"selftest Sam & Max's mini vortex: (\d+) of (\d+) played as a player plays it .*?, (\d+) lines said in turn, (\d+) kept through saves and loads; (\d+) failed", output)
        miniCases = 1 if exported_since(worlds, 'samnmax', 48) and all((worlds/f'samnmax-{room}.svw').exists() for room in (26, 37, 40)) else 0
        if (miniCases and not smini) or (smini and (smini.group(5) != '0' or smini.group(1) != smini.group(2) or int(smini.group(2)) < miniCases or
                (miniCases and (int(smini.group(3)) < 2 or int(smini.group(4)) < 1)))):
            raise SystemExit('FAIL: Sam & Max\'s mini vortex as a player plays it (export Sam & Max again: tools/export_worlds.py)\n' + output[-2000:])
        if miniCases:
            print(f'PASS: {smini.group(1)} of Sam & Max\'s mini vortex played as a player plays it (the session, the globe charged, lost uncorked, kept corked, looked at), {smini.group(3)} lines said, {smini.group(4)} kept')
        # (From 0520, where its export is 0520's (samnmax-v49): the hot tub
        # given the charged snow globe and the pillow, their bits kept and
        # totems drawn, room 55's totems looked at by them.)
        stub = re.search(r"selftest Sam & Max's hot tub: (\d+) of (\d+) played as a player plays it .*?, (\d+) lines said in turn, (\d+) kept through saves and loads; (\d+) failed", output)
        tubCases = 1 if exported_since(worlds, 'samnmax', 49) and all((worlds/f'samnmax-{room}.svw').exists() for room in (26, 45, 54, 55)) else 0
        if (tubCases and not stub) or (stub and (stub.group(5) != '0' or stub.group(1) != stub.group(2) or int(stub.group(2)) < tubCases or
                (tubCases and (int(stub.group(3)) < 2 or int(stub.group(4)) < 1)))):
            raise SystemExit('FAIL: Sam & Max\'s hot tub as a player plays it (export Sam & Max again: tools/export_worlds.py)\n' + output[-2000:])
        if tubCases:
            print(f'PASS: {stub.group(1)} of Sam & Max\'s hot tub played as a player plays it (the globe and the pillow given, the totems), {stub.group(3)} lines said, {stub.group(4)} kept')
        # (From 0540, where its export is 0540's (samnmax-v53): the patrol's
        # panel.)
        spatrol = re.search(r"selftest Sam & Max's patrol's panel: (\d+) of (\d+) played as a player plays it .*?, (\d+) lines said in turn, (\d+) kept through saves and loads; (\d+) failed", output)
        patrolCases = 1 if exported_since(worlds, 'samnmax', 53) and all((worlds/f'samnmax-{room}.svw').exists() for room in (43, 45, 50)) else 0
        if (patrolCases and not spatrol) or (spatrol and (spatrol.group(5) != '0' or spatrol.group(1) != spatrol.group(2) or int(spatrol.group(2)) < patrolCases or
                (patrolCases and int(spatrol.group(4)) < 1))):
            raise SystemExit('FAIL: Sam & Max\'s patrol\'s panel as a player plays it (export Sam & Max again: tools/export_worlds.py)\n' + output[-2000:])
        if patrolCases:
            print(f'PASS: {spatrol.group(1)} of Sam & Max\'s patrol\'s panel played as a player plays it (the ball given to the droid, jack 0 pulled out, its alarm), {spatrol.group(3)} lines said, {spatrol.group(4)} kept')
        # (From 0539, where its export is 0539's (samnmax-v52): the hand freed
        # and the bowling ball.)
        sball = re.search(r"selftest Sam & Max's bowling ball: (\d+) of (\d+) played as a player plays it .*?, (\d+) lines said in turn, (\d+) kept through saves and loads; (\d+) failed", output)
        ballCases = 1 if exported_since(worlds, 'samnmax', 52) and all((worlds/f'samnmax-{room}.svw').exists() for room in (11, 16, 24, 45)) else 0
        if (ballCases and not sball) or (sball and (sball.group(5) != '0' or sball.group(1) != sball.group(2) or int(sball.group(2)) < ballCases or
                (ballCases and (int(sball.group(3)) < 1 or int(sball.group(4)) < 1)))):
            raise SystemExit('FAIL: Sam & Max\'s bowling ball as a player plays it (export Sam & Max again: tools/export_worlds.py)\n' + output[-2000:])
        if ballCases:
            print(f'PASS: {sball.group(1)} of Sam & Max\'s bowling ball played as a player plays it (the hand freed, on the retriever, the ball got), {sball.group(3)} lines said, {sball.group(4)} kept')
        # (From 0652, where its export is 0652's (samnmax-v55, provisional): the
        # ritual, the game's end.)
        send = re.search(r"selftest Sam & Max's end: (\d+) of (\d+) played as a player plays it .*?, (\d+) lines said in turn, (\d+) kept through saves and loads; (\d+) failed", output)
        endCases = 1 if exported_since(worlds, 'samnmax', 55) and all((worlds/f'samnmax-{room}.svw').exists() for room in (54, 55)) else 0
        if (endCases and not send) or (send and (send.group(5) != '0' or send.group(1) != send.group(2) or int(send.group(2)) < endCases or
                (endCases and (int(send.group(3)) < 1 or int(send.group(4)) < 1)))):
            raise SystemExit('FAIL: Sam & Max\'s end as a player plays it (export Sam & Max again: tools/export_worlds.py)\n' + output[-2000:])
        if endCases:
            print(f'PASS: {send.group(1)} of Sam & Max\'s end played as a player plays it (four gifts, the ritual\'s lines, the end kept), {send.group(3)} lines said, {send.group(4)} kept')
        # (From 0655, where its export is 0655's (samnmax-v57, provisional):
        # the menagerie.)
        smen = re.search(r"selftest Sam & Max's menagerie: (\d+) of (\d+) played as a player plays it .*?, (\d+) lines said in turn, (\d+) kept through saves and loads; (\d+) failed", output)
        menCases = 1 if exported_since(worlds, 'samnmax', 57) and all((worlds/f'samnmax-{room}.svw').exists() for room in (44, 47)) else 0
        if (menCases and not smen) or (smen and (smen.group(5) != '0' or smen.group(1) != smen.group(2) or int(smen.group(2)) < menCases or
                (menCases and (int(smen.group(3)) < 1 or int(smen.group(4)) < 1)))):
            raise SystemExit('FAIL: Sam & Max\'s menagerie as a player plays it (export Sam & Max again: tools/export_worlds.py)\n' + output[-2000:])
        if menCases:
            print(f'PASS: {smen.group(1)} of Sam & Max\'s menagerie played as a player plays it (the way in refused during the alarm, the key on the slot, the two freed), {smen.group(3)} lines said, {smen.group(4)} kept')
        # (From 0654, where its export is 0654's (samnmax-v56, provisional):
        # virtual reality.)
        svr = re.search(r"selftest Sam & Max's virtual reality: (\d+) of (\d+) played as a player plays it .*?, (\d+) lines said in turn, (\d+) kept through saves and loads; (\d+) failed", output)
        vrCases = 1 if exported_since(worlds, 'samnmax', 56) and all((worlds/f'samnmax-{room}.svw').exists() for room in (43, 48, 49)) else 0
        if (vrCases and not svr) or (svr and (svr.group(5) != '0' or svr.group(1) != svr.group(2) or int(svr.group(2)) < vrCases or
                (vrCases and (int(svr.group(3)) < 1 or int(svr.group(4)) < 1)))):
            raise SystemExit('FAIL: Sam & Max\'s virtual reality as a player plays it (export Sam & Max again: tools/export_worlds.py)\n' + output[-2000:])
        # (From 0657, where its export is 0657's (samnmax-v58, provisional):
        # its attendant of room 48's cast, there only while bit 77 is clear.)
        vrAttendant = re.search(r"selftest Sam & Max's virtual reality: .*; its attendant there only while bit 77 is clear: (\d+)", output)
        if vrCases and exported_since(worlds, 'samnmax', 58) and (not vrAttendant or vrAttendant.group(1) != '1' or not (worlds/'samnmax-c245.svc').exists()):
            raise SystemExit('FAIL: Sam & Max\'s VR attendant not in room 48 while bit 77 is clear, or not away while it is set (export Sam & Max again: tools/export_worlds.py)\n' + output[-2000:])
        if vrCases:
            print(f'PASS: {svr.group(1)} of Sam & Max\'s virtual reality played as a player plays it (the attendant\'s catch, the dragon\'s fight won and lost), {svr.group(3)} lines said, {svr.group(4)} kept')
        # (From 0651, where its export is 0651's (samnmax-v54, provisional): the
        # head piece.)
        shead = re.search(r"selftest Sam & Max's head piece: (\d+) of (\d+) played as a player plays it .*?, (\d+) lines said in turn, (\d+) kept through saves and loads; (\d+) failed", output)
        headCases = 1 if exported_since(worlds, 'samnmax', 54) and all((worlds/f'samnmax-{room}.svw').exists() for room in (42, 45, 57)) else 0
        if (headCases and not shead) or (shead and (shead.group(5) != '0' or shead.group(1) != shead.group(2) or int(shead.group(2)) < headCases or
                (headCases and (int(shead.group(3)) < 1 or int(shead.group(4)) < 1)))):
            raise SystemExit('FAIL: Sam & Max\'s head piece as a player plays it (export Sam & Max again: tools/export_worlds.py)\n' + output[-2000:])
        if headCases:
            print(f'PASS: {shead.group(1)} of Sam & Max\'s head piece played as a player plays it (the head given once, the head piece into room 42, the swap), {shead.group(3)} lines said, {shead.group(4)} kept')
        # (From 0521, where its export is 0521's (samnmax-v50): the gourd.)
        sgourd = re.search(r"selftest Sam & Max's gourd: (\d+) of (\d+) played as a player plays it .*?, (\d+) lines said in turn, (\d+) kept through saves and loads; (\d+) failed", output)
        gourdCases = 1 if exported_since(worlds, 'samnmax', 50) and all((worlds/f'samnmax-{room}.svw').exists() for room in (44, 57)) else 0
        if (gourdCases and not sgourd) or (sgourd and (sgourd.group(5) != '0' or sgourd.group(1) != sgourd.group(2) or int(sgourd.group(2)) < gourdCases or
                (gourdCases and (int(sgourd.group(3)) < 1 or int(sgourd.group(4)) < 1)))):
            raise SystemExit('FAIL: Sam & Max\'s gourd as a player plays it (export Sam & Max again: tools/export_worlds.py)\n' + output[-2000:])
        if gourdCases:
            print(f'PASS: {sgourd.group(1)} of Sam & Max\'s gourd played as a player plays it (the portrait given, out and back, the gourd taken), {sgourd.group(3)} lines said, {sgourd.group(4)} kept')
        # (From 0537, where its export is 0537's (samnmax-v51): the tooth.)
        stooth = re.search(r"selftest Sam & Max's tooth: (\d+) of (\d+) played as a player plays it .*?, (\d+) lines said in turn, (\d+) kept through saves and loads; (\d+) failed", output)
        toothCases = 1 if exported_since(worlds, 'samnmax', 51) and all((worlds/f'samnmax-{room}.svw').exists() for room in (32, 54, 55, 58, 59)) else 0
        if (toothCases and not stooth) or (stooth and (stooth.group(5) != '0' or stooth.group(1) != stooth.group(2) or int(stooth.group(2)) < toothCases or
                (toothCases and (int(stooth.group(3)) < 1 or int(stooth.group(4)) < 1)))):
            raise SystemExit('FAIL: Sam & Max\'s tooth as a player plays it (export Sam & Max again: tools/export_worlds.py)\n' + output[-2000:])
        if toothCases:
            print(f'PASS: {stooth.group(1)} of Sam & Max\'s tooth played as a player plays it (Rex\'s mouth stopped on its clock, the string tied, Max on it, the tooth carried and given), {stooth.group(3)} lines said, {stooth.group(4)} kept')
        # (From 0310) The Dig's things as a player plays them, where its
        # export is 0310's (dig-v34): its start's three (the Pen Ultimate, the
        # arming key, the flashlight, which Boston's boot script gives him in
        # rooms no place lists them in) carried by their names once, the first
        # time one of its places is shown, each held from its grid and drawn as
        # the pointer; the arming key used on the tool chest of room 2, its
        # lines said in turn; the wreck's device (room 19), no door, shown by
        # its chest and taken by its own answer, not twice; through saves and
        # loads. Before, none of the three was ever carried, and the device
        # took the one played to room 21.
        # (From 0317, where its export is 0317's (dig-v35): the Pen
        # Ultimate's own tap in the grid shows its screen (room 79), not held;
        # Miles called from it in the cockpit: back there, her lines in turn,
        # the tool chest opened and the Flying Pig released, a door to room 4,
        # flown there; kept through a save and a load, not played again; from
        # the wreck, nothing. Before, the Pen was held as any thing, its
        # screen never shown, the pig never released.)
        dg = re.search(r"selftest The Dig's things: (\d+) of (\d+) played as a player plays them .*?, (\d+) lines said in turn, (\d+) kept through saves and loads; (\d+) failed", output)
        digCases = 3 if exported_since(worlds, 'dig', 34) and all((worlds/f'dig-{room}.svw').exists() for room in (2, 19)) else 0
        penCase = digCases and exported_since(worlds, 'dig', 35) and all((worlds/f'dig-{room}.svw').exists() for room in (4, 79))
        digCases += 1 if penCase else 0
        # (From 0321, where its export is 0321's (dig-v36): the pig flown from
        # the cockpit, its flight's lines in room 4, the pig there a thing,
        # the cockpit's no door; the pig's inside (room 17) shown by its tap,
        # its shovel, digger and two explosive units taken there; the digger
        # digging room 5's surface, Alpha set there, the shovel moving room
        # 6's boulder, Beta set there; through saves and loads. Before, the
        # pig stayed in the cockpit, room 4's never touchable, and none of
        # the pig's things was ever carried.)
        insideCase = penCase and exported_since(worlds, 'dig', 36) and all((worlds/f'dig-{room}.svw').exists() for room in (5, 6, 17))
        digCases += 1 if insideCase else 0
        # (From 0327, where its export is 0327's (dig-v37): in that case too
        # the pig's hatch opened by its own tap first, its inside at the next;
        # each charge armed with the arming key (its bit from its setting, its
        # class kept); Borden called from the cockpit: his go-ahead's lines in
        # turn, kept played, not again. Before, the charges could never be
        # armed nor the go-ahead given.)
        armCase = insideCase and exported_since(worlds, 'dig', 37)
        # (From 0335, where its export is 0335's (dig-v39): its tunnel (room
        # 10, taller than the screen) and core (room 9) exported, and that
        # case going on into the tunnel, scrolled to the one played, through
        # its doors to the core, the surface and back.)
        # (From 0336, dig-v40: also the core's pedestal and squares (rooms 12
        # and 14) and Cocytus's canyon (room 15, 528 rows), that case going on
        # through the plates, the squares and the canyon into the first chamber.)
        # (From 0337, dig-v41: the zero-G digger taken by the squares'
        # script, and on beyond the first chamber: the derelict ship and its
        # wreck (rooms 18 and 19), the grave's and the ramp's clearings (20
        # and 21) exported, that case taking the wreck's things and the jaw
        # bone there.)
        # (From 0361, dig-v45: the MU spire's controls (room 35, an inside)
        # exported, that case opening its light bridge as its game does.)
        if armCase and exported_since(worlds, 'dig', 45) and not (worlds/'dig-35.svw').exists():
            raise SystemExit('FAIL: The Dig\'s light bridge\'s controls not exported (export The Dig again: tools/export_worlds.py)')
        # (From 0367, dig-v46: the other spires' controls (rooms 51, 59, 69
        # and 76, insides) and the pool (room 32) and the museum (34)
        # exported, that case opening each of their light bridges as its game
        # does, and laying the pool creature's bones and reviving it.)
        if armCase and exported_since(worlds, 'dig', 46) and not all((worlds/f'dig-{room}.svw').exists() for room in (51, 59, 69, 76, 32, 34)):
            raise SystemExit('FAIL: The Dig\'s other spires\' controls, its pool or its museum not exported (export The Dig again: tools/export_worlds.py)')
        if armCase and exported_since(worlds, 'dig', 46):
            dr = re.search(r"selftest The Dig's things: .*?; (\d+) failed; (\d+) other spires' light bridges opened at their controls, (\d+) revivals of the pool creature played", output)
            if not dr or dr.group(2) != '4' or dr.group(3) != '1':
                raise SystemExit('FAIL: The Dig\'s other spires\' light bridges not opened at their controls, or its pool creature not revived as its game does\n' + output[-2000:])
        # (From 0368, dig-v47: the canyon (room 15) and the lockup (82) exported
        # too, that case finding each bridge's beam over the canyon touchable
        # once it has opened, and playing the pool creature's full revival with
        # the lockup's canister: the bones gone, the water's class kept.)
        if armCase and exported_since(worlds, 'dig', 47) and not all((worlds/f'dig-{room}.svw').exists() for room in (15, 82)):
            raise SystemExit('FAIL: The Dig\'s canyon or lockup not exported (export The Dig again: tools/export_worlds.py)')
        if armCase and exported_since(worlds, 'dig', 47):
            dz = re.search(r"selftest The Dig's things: .*?, (\d+) beams over the canyon touchable, (\d+) full revivals with the canister played", output)
            if not dz or dz.group(1) != '5' or dz.group(2) != '1':
                raise SystemExit('FAIL: The Dig\'s beams over the canyon not touchable once their bridges open, or its pool creature\'s full revival not played as its game does\n' + output[-2000:])
        # (From 0371, dig-v48: the cave beyond the pool (room 33), the
        # sarcophagus chamber (46) and the pyramid's room (89) exported too,
        # that case riding the living creature to the cave by the water's tap
        # (no door before), and using the wreck's engraved rod on the
        # chamber's panel: the pyramid shut, the dead creature the way in.)
        if armCase and exported_since(worlds, 'dig', 48) and not all((worlds/f'dig-{room}.svw').exists() for room in (33, 46, 89)):
            raise SystemExit('FAIL: The Dig\'s cave beyond the pool, sarcophagus chamber or pyramid\'s room not exported (export The Dig again: tools/export_worlds.py)')
        if armCase and exported_since(worlds, 'dig', 48):
            dw = re.search(r"selftest The Dig's things: .*?, (\d+) rides on the creature to the cave, (\d+) wreck rod locks used", output)
            if not dw or dw.group(1) != '1' or dw.group(2) != '1':
                raise SystemExit('FAIL: The Dig\'s water not ridden to the cave with the creature alive, or the wreck\'s rod not used on the sarcophagus chamber\'s panel as its game does\n' + output[-2000:])
        # (From 0372, dig-v49: the tomb (room 88) exported too, that case
        # going in by the pyramid's room, opening its door with the wreck's
        # rod in its slot, back out by it once bit 95 is set, and on into its
        # inner room, 58.)
        if armCase and exported_since(worlds, 'dig', 49) and not all((worlds/f'dig-{room}.svw').exists() for room in (58, 88)):
            raise SystemExit('FAIL: The Dig\'s tomb or its inner room not exported (export The Dig again: tools/export_worlds.py)')
        if armCase and exported_since(worlds, 'dig', 49):
            dt = re.search(r"selftest The Dig's things: .*?, (\d+) tombs opened with the rod", output)
            if not dt or dt.group(1) != '1':
                raise SystemExit('FAIL: The Dig\'s tomb not opened with the wreck\'s rod in its slot, or its door not leading back once bit 95 is set\n' + output[-2000:])
        # (From 0404, dig-v50: bit 95 set by play, as its game sets it, the
        # life crystals used on the tomb's guardian's bones (585), before its
        # door leads back.)
        if armCase and exported_since(worlds, 'dig', 50):
            dgd = re.search(r"selftest The Dig's things: .*?, (\d+) tomb guardians dealt with by the life crystals", output)
            if not dgd or dgd.group(1) != '1':
                raise SystemExit('FAIL: The Dig\'s tomb\'s guardian not dealt with by the life crystals on his bones (bit 95 not set as its game sets it)\n' + output[-2000:])
        # (From 0405, dig-v51: the bones' screen (room 36) exported with its
        # bones, their drag played as its game plays it: taken up, turned,
        # let go, put on their spots, the screen left by its exit, kept.)
        if armCase and exported_since(worlds, 'dig', 51) and not all((worlds/f).exists() for f in ['dig-36.svw'] + [f'dig-c121-p{n}.svc' for n in range(6, 19)]):
            raise SystemExit('FAIL: The Dig\'s bones\' screen or its bones not exported (export The Dig again: tools/export_worlds.py)')
        if armCase and exported_since(worlds, 'dig', 51):
            dbs = re.search(r"selftest The Dig's things: .*?, (\d+) bones' screens played", output)
            if not dbs or dbs.group(1) != '1':
                raise SystemExit('FAIL: The Dig\'s bones\' screen not played as its game plays it (the bones taken up, turned and laid on their spots)\n' + output[-2000:])
        # (From 0416, dig-v52: the nexus door's lock, its dials' screen (room
        # 96) exported with each dial's 15 poses, its rod's engravings (room
        # 50) with the code's 15 glyphs; played as its game plays it: the
        # code drawn as the engravings are shown, the dials turned to it, the
        # panel lit, the door opened with the power on, kept.)
        if armCase and exported_since(worlds, 'dig', 52) and not all((worlds/f).exists() for f in ['dig-96.svw', 'dig-50.svw'] + [f'dig-c{c}-p{2 * v + 4}.svc' for c in range(282, 286) for v in range(1, 16)] + [f'dig-c319-p{v + 5}.svc' for v in range(1, 16)]):
            raise SystemExit('FAIL: The Dig\'s nexus door\'s lock (its dials\' screen, its engravings) or their poses not exported (export The Dig again: tools/export_worlds.py)')
        if armCase and exported_since(worlds, 'dig', 52):
            ddl = re.search(r"selftest The Dig's things: .*?, (\d+) nexus door locks dialled", output)
            if not ddl or ddl.group(1) != '1':
                raise SystemExit('FAIL: The Dig\'s nexus door\'s lock not played as its game plays it (its code drawn and engraved, its dials turned to it, the door opened)\n' + output[-2000:])
        # (From 0418, dig-v54: the alcove's plates (room 90) set as its game
        # sets them: the four gathered (bits 189 and 20), a holder refusing its
        # plate, the tremor by room 61's entry, Brink trapped in the crevice
        # (room 64) and freed with the jaw bone, then the plates set, 262's
        # bits 206 and 118 kept.)
        if armCase and exported_since(worlds, 'dig', 54) and not all((worlds/f'dig-{room}.svw').exists() for room in (64, 61, 90)):
            raise SystemExit('FAIL: The Dig\'s crevice, room 61 or the alcove not exported (export The Dig again: tools/export_worlds.py)')
        if armCase and exported_since(worlds, 'dig', 54):
            dpg = re.search(r"selftest The Dig's things: .*?, (\d+) alcoves' plates set, (\d+) of them with the plates gathered, the tremor and Brink freed first", output)
            if not dpg or dpg.group(1) != '1' or dpg.group(2) != '1':
                raise SystemExit('FAIL: The Dig\'s plates not gathered, Brink not freed, or the alcove\'s plates not set as its game plays them (bits 189, 20, 207, 206 and 118)\n' + output[-2000:])
        # (From 0434, dig-v55: the crystal cave (room 105) exported, a place
        # from room 57's platform; in the alcove with bit 206 set its ways back,
        # the Pen Ultimate and the device answered by it; the rescue's tram car
        # parked in room 94 and ridden from there; the nexus's second door.)
        if armCase and exported_since(worlds, 'dig', 55) and not all((worlds/f'dig-{room}.svw').exists() for room in (105, 57, 81, 94, 60)):
            raise SystemExit('FAIL: The Dig\'s crystal cave, room 57, 81, 94 or 60 not exported (export The Dig again: tools/export_worlds.py)')
        if armCase and exported_since(worlds, 'dig', 55):
            dcv = re.search(r"selftest The Dig's things: .*?, (\d+) of them with the plates gathered, the tremor and Brink freed first, (\d+) of them on to the nexus's second door, the tram ridden from room 94 and the crystal cave", output)
            if not dcv or dcv.group(1) != '1' or dcv.group(2) != '1':
                raise SystemExit('FAIL: The Dig\'s answers by bit 206, the nexus\'s second door, the tram from room 94 or the crystal cave not played as its game plays them\n' + output[-2000:])
        # (From 0435, dig-v56: the crystal cave arrived at once the plates are
        # set (bit 118) as its entry leaves it then, 790 in its picture 3,
        # each time it is entered.)
        if armCase and exported_since(worlds, 'dig', 56):
            dca = re.search(r"selftest The Dig's things: .*?the tram ridden from room 94 and the crystal cave, (\d+) of them arriving there as the plates leave it", output)
            if not dca or dca.group(1) != '1':
                raise SystemExit('FAIL: The Dig\'s crystal cave not arrived at as the plates leave it (its entry\'s 790 in its picture 3)\n' + output[-2000:])
        # (From 0452, dig-v57: Maggie taken as the talk with the creature revived
        # in the sarcophagus chamber (room 46) ends, the life crystals used on
        # its corpse with the pyramid open: her class 25 kept, the stash and
        # the rock as its scripts leave them, the crystal cave then arrived at
        # as its entry leaves it with her taken.)
        if armCase and exported_since(worlds, 'dig', 57) and not all((worlds/f'dig-{room}.svw').exists() for room in (46, 89, 34)):
            raise SystemExit('FAIL: The Dig\'s sarcophagus chamber, room 89 or the museum not exported (export The Dig again: tools/export_worlds.py)')
        if armCase and exported_since(worlds, 'dig', 57):
            dmt = re.search(r"selftest The Dig's things: .*?(\d+) of them arriving there as the plates leave it, (\d+) of them on to Maggie taken", output)
            if not dmt or dmt.group(1) != '1' or dmt.group(2) != '1':
                raise SystemExit('FAIL: Maggie not taken as The Dig\'s scripts take her (the life crystals on the corpse in room 46 with the pyramid open)\n' + output[-2000:])
        # (From 0453, dig-v58: the nest (room 44) arrived at with Maggie taken;
        # the flashlight used on the bat creatures (room 57) opening their
        # while, the stash in the crystal cave (room 105) tapped after it
        # (Brink's confrontation) and within it (the crystals taken), kept.)
        if armCase and exported_since(worlds, 'dig', 58) and not all((worlds/f'dig-{room}.svw').exists() for room in (44, 57, 105)):
            raise SystemExit('FAIL: The Dig\'s nest, the bat creatures\' place or the crystal cave not exported (export The Dig again: tools/export_worlds.py)')
        if armCase and exported_since(worlds, 'dig', 58):
            dbs = re.search(r"selftest The Dig's things: .*?(\d+) of them on to Maggie taken, (\d+) of them on to the crystals taken from the stash in the bat creatures' while", output)
            if not dbs or dbs.group(1) != '1' or dbs.group(2) != '1':
                raise SystemExit('FAIL: the bat creatures\' while or the stash not as The Dig\'s scripts play them (the flashlight on 398 in room 57, the stash 789 in room 105)\n' + output[-2000:])
        # (From 0463, dig-v59: The Dig's talks as topics, its talks file
        # (dig-talks.svq): in the nest (room 44) Brink asked 353, then 348,
        # Maggie freed as global scripts 190, 192 and 202 leave it.)
        if armCase and exported_since(worlds, 'dig', 59) and not (worlds/'dig-talks.svq').exists():
            raise SystemExit('FAIL: The Dig\'s talks not exported (export The Dig again: tools/export_worlds.py)')
        if armCase and exported_since(worlds, 'dig', 59):
            dtp = re.search(r"selftest The Dig's things: .*?(\d+) of them on to Maggie taken, .*?(\d+) of them on to her freed by the nest's topics asked of Brink", output)
            if not dtp or dtp.group(1) != '1' or dtp.group(2) != '1':
                raise SystemExit('FAIL: The Dig\'s nest topics (353, 348) not asked of Brink as its scripts play them\n' + output[-2000:])
        # (From 0487, dig-v60: the lab (room 73) a place and its panel's
        # close-up (room 74) exported; the eye part (room 22, 171) taken, the
        # lab entered with it (bit 117), Brink dead at the crystal cave's
        # slot (room 105, 791), the panel's three parts set by things held
        # over its close-up's things, the machine started by Maggie's 499.)
        if armCase and exported_since(worlds, 'dig', 60) and not all((worlds/f'dig-{room}.svw').exists() for room in (73, 74)):
            raise SystemExit('FAIL: The Dig\'s lab or its panel\'s close-up not exported (export The Dig again: tools/export_worlds.py)')
        if armCase and exported_since(worlds, 'dig', 60):
            dsl = re.search(r"selftest The Dig's things: .*?(\d+) of them on to the eye part taken, the lab entered with it and Brink dead at the crystal cave's slot, (\d+) of them on to the lab's machine set", output)
            if not dsl or dsl.group(1) != '1' or dsl.group(2) != '1':
                raise SystemExit('FAIL: The Dig\'s eye part, lab, crystal cave\'s slot or machine not played as its scripts play them (bit 117, Brink dead, the panel\'s parts, bit 120)\n' + output[-2000:])
        # (From 0498, dig-v61: the machine's step keeping Maggie dead and the
        # sixth light; Maggie and Brink gone once dead; her body played with
        # the life crystals, global script 229's revival.)
        if armCase and exported_since(worlds, 'dig', 61):
            check_dig_revival(output)
        # (From 0513, dig-v62: the Eye's guardian, sent away by the cathedral's
        # switch inside his while, and its door, kWorldGuardians.)
        if armCase and exported_since(worlds, 'dig', 62):
            check_dig_guardian(output)
        # (From 0514, dig-v63: the ending, room 78's 535 by the body's
        # picture, kWorldEndTaps.)
        if armCase and exported_since(worlds, 'dig', 63):
            check_dig_ending(output)
        # (From 0515, dig-v64: Brink sent to the crystal cave by the
        # revival, bit 170 from the lockup's first entry.)
        if armCase and exported_since(worlds, 'dig', 64):
            check_dig_brink(output)
        # (From 0590, dig-v65: the life crystals counted, var 280 as The
        # Dig's money, its sets filed by kWorldCountSetValue; the lab's
        # arrival with the eye part, global script 232.)
        if armCase and exported_since(worlds, 'dig', 65):
            check_dig_crystals(output)
        # (From 0591, dig-v66: the map spire's control (room 40) exported with
        # each dial's 15 poses; played as its game plays it: rod 264's code
        # dialled, bits 78 and 80, topic 365 offered in the nest, 344's while.)
        if armCase and exported_since(worlds, 'dig', 66) and not all((worlds/f).exists() for f in ['dig-40.svw'] + [f'dig-c{c}-p{2 * v + 4}.svc' for c in range(278, 282) for v in range(1, 16)]):
            raise SystemExit('FAIL: The Dig\'s map spire\'s control (its dials\' screen, room 40) or its dials\' poses not exported (export The Dig again: tools/export_worlds.py)')
        if armCase and exported_since(worlds, 'dig', 66):
            check_dig_spire(output)
        # (From 0593, dig-v67: the nexus's screens 98 and 99 exported with each
        # dial's 15 poses; played as its game plays them: each door locked till
        # its code is dialled, then gone through.)
        if armCase and exported_since(worlds, 'dig', 67) and not all((worlds/f).exists() for f in ['dig-98.svw', 'dig-99.svw'] + [f'dig-c{c}-p{2 * v + 4}.svc' for c in range(290, 298) for v in range(1, 16)]):
            raise SystemExit('FAIL: The Dig\'s nexus screens (rooms 98 and 99) or their dials\' poses not exported (export The Dig again: tools/export_worlds.py)')
        if armCase and exported_since(worlds, 'dig', 67):
            check_dig_nexus(output)
        # (From 0594, dig-v68: the crystal cave's machine's rounds played as
        # local script 2006 plays them: the crystals shown again a round on,
        # two rounds, held over after a load.)
        if armCase and exported_since(worlds, 'dig', 68):
            check_dig_cycle(output)
        # (From 0417, dig-v53: the power room (room 27), a place up the
        # nexus's ramp, and its program's screen (room 107) exported; played
        # as its game plays it: the program put on by its buttons, run to the
        # lens, then to its slot, the power on, the nexus door opened with
        # its lock's dials right, kept; the alcove's plates (room 90) set,
        # the nexus's square things shown by their script's record.)
        if armCase and exported_since(worlds, 'dig', 53) and not all((worlds/f'dig-{room}.svw').exists() for room in (27, 107, 90)):
            raise SystemExit('FAIL: The Dig\'s power room, its program\'s screen or the alcove not exported (export The Dig again: tools/export_worlds.py)')
        if armCase and exported_since(worlds, 'dig', 53):
            dpr = re.search(r"selftest The Dig's things: .*?, (\d+) power rooms' programs run with the power found, (\d+) alcoves' plates set", output)
            if not dpr or dpr.group(1) != '1' or dpr.group(2) != '1':
                raise SystemExit('FAIL: The Dig\'s power room or the alcove\'s plates not played as its game plays them (the program run, the power on, the nexus door opened; the plates set)\n' + output[-2000:])
        # (From 0357, dig-v44: the nexus (room 23) and the map (room 77) with
        # its spires' places exported, that case coming back up to the canyon,
        # the hole kept dug, and out of the map by each spire.)
        if armCase and exported_since(worlds, 'dig', 44) and not all((worlds/f'dig-{room}.svw').exists() for room in (23, 77, 31, 49, 56, 61, 75)):
            raise SystemExit('FAIL: The Dig\'s nexus, map or its spires\' places not exported (export The Dig again: tools/export_worlds.py)')
        # (From 0354, dig-v43: the canyon (room 15) and the nexus (room 23)
        # exported, that case going down the canyon's small hole into it.)
        if armCase and exported_since(worlds, 'dig', 43) and not all((worlds/f'dig-{room}.svw').exists() for room in (15, 23)):
            raise SystemExit('FAIL: The Dig\'s canyon or nexus not exported (export The Dig again: tools/export_worlds.py)')
        # (From 0345, dig-v42: the device's own tap at the ramp's clearing,
        # the mound dug up and the bracelet taken, the grave's tusk taken, and
        # the first engraved rods (rooms 24 and 34) exported and taken.)
        if armCase and exported_since(worlds, 'dig', 42) and not all((worlds/f'dig-{room}.svw').exists() for room in (24, 34)):
            raise SystemExit('FAIL: The Dig\'s cavern view or museum not exported (export The Dig again: tools/export_worlds.py)')
        if armCase and exported_since(worlds, 'dig', 41) and not all((worlds/f'dig-{room}.svw').exists() for room in (16, 18, 19, 20, 21)):
            raise SystemExit('FAIL: The Dig\'s first chamber or the clearings beyond it not exported (export The Dig again: tools/export_worlds.py)')
        if armCase and exported_since(worlds, 'dig', 40) and not all((worlds/f'dig-{room}.svw').exists() for room in (12, 14, 15)):
            raise SystemExit('FAIL: The Dig\'s pedestal, squares or canyon not exported (export The Dig again: tools/export_worlds.py)')
        if armCase and exported_since(worlds, 'dig', 39) and not all((worlds/f'dig-{room}.svw').exists() for room in (8, 9, 10)):
            raise SystemExit('FAIL: The Dig\'s tunnel, core or surface not exported (export The Dig again: tools/export_worlds.py)')
        # (From 0329, where its export is 0329's (dig-v38), that case also
        # wants the pig's hatch drawn open, the arming key taken by the
        # go-ahead and the one played on the asteroid's surface (room 8) where
        # its record leaves them, through a save and a load: lines as 0324's.)
        if not dg or dg.group(5) != '0' or dg.group(1) != dg.group(2) or dg.group(4) != dg.group(1) or int(dg.group(2)) < digCases or (digCases and int(dg.group(3)) < (28 if armCase else 12 if insideCase else 5 if penCase else 2)):
            raise SystemExit('FAIL: The Dig\'s things as a player plays them (export The Dig again: tools/export_worlds.py)\n' + output[-2000:])
        # (And its replay of two things carries them into the records that use
        # them, each through its own controls as recorded.)
        # (From 0335 less those not tried, away there: the tunnel's things its
        # game keeps untouchable until another's answer shows them.)
        digHeld = re.search(r"selftest The Dig two things held from its start: (\d+) records of two things with one its start gives held, (\d+) of them through its own controls(?:.*?; (\d+) not tried)?", output)
        if digCases and (not digHeld or digHeld.group(1) == '0' or int(digHeld.group(2)) + int(digHeld.group(3) or 0) != int(digHeld.group(1))):
            raise SystemExit('FAIL: The Dig\'s records with its start\'s things held not replayed through its own controls\n' + output[-2000:])
        print(f'PASS: {dg.group(1)} of The Dig\'s things played as a player plays them (its start\'s three carried, held from its grid, the arming key used on the tool chest, '
              f'the wreck\'s device taken' + (', the Pen Ultimate\'s screen shown from its grid, Miles called, the Flying Pig released and flown' if penCase else '') +
              (', the pig\'s inside\'s things taken, the charges set in rooms 5 and 6' if insideCase else '') +
              (', the charges armed, Borden\'s go-ahead given' if armCase else '') +
              (', the digger taken on to Cocytus, the wreck\'s and the grave\'s things taken' if armCase and exported_since(worlds, 'dig', 41) else '') +
              (', the device pointing at the mound, the bracelet, the tusk and the first engraved rods taken' if armCase and exported_since(worlds, 'dig', 42) else '') +
              (', the canyon\'s small hole dug, down into the nexus' if armCase and exported_since(worlds, 'dig', 43) else '') +
              (', back up to the canyon, the hole kept dug, the map\'s spires' if armCase and exported_since(worlds, 'dig', 44) else '') +
              (', the MU spire\'s light bridge opened at its controls' if armCase and exported_since(worlds, 'dig', 45) else '') +
              (', the other four spires\' light bridges opened at their controls, the pool creature\'s bones laid and its revival played' if armCase and exported_since(worlds, 'dig', 46) else '') +
              (', the beams over the canyon touchable, the full revival with the canister played' if armCase and exported_since(worlds, 'dig', 47) else '') +
              (', the ride to the cave, the wreck rod\'s lock' if armCase and exported_since(worlds, 'dig', 48) else '') +
              (', the tomb opened with the rod' if armCase and exported_since(worlds, 'dig', 49) else '') +
              (', the tomb\'s guardian dealt with by the life crystals' if armCase and exported_since(worlds, 'dig', 50) else '') +
              (', the bones\' screen played' if armCase and exported_since(worlds, 'dig', 51) else '') +
              (', the nexus door\'s lock dialled' if armCase and exported_since(worlds, 'dig', 52) else '') +
              (', the power room\'s program run and the alcove\'s plates set' if armCase and exported_since(worlds, 'dig', 53) else '') +
              f'), {dg.group(3)} lines said in turn, {dg.group(4)} kept' + (f'; {digHeld.group(1)} records with one of them held' if digHeld else ''))
        # (From 0343) Full Throttle's opening as a player plays it, where its
        # export is 0343's (ft-v35) and its bar, the Kickstand and Mo's garage
        # (rooms 7, 6 and 17) are exported: the bartender taken by the hand
        # through its coin, his scene's lines said in turn, the keys carried by
        # their name, him untouchable then, nothing given twice; the bike taken
        # by the hand without them, here still; the keys held from the skull
        # and tapped on it, ridden out to Mo's garage, used up; the hand on it
        # with them, the same ride; through saves and loads. And the records
        # of two with the keys held each played through its own controls (the
        # two-things line: every record tried). Before, his lines stopped at
        # Ben's first, no keys were given, and the bike was never ridden.
        # (From 0350, where its export is 0350's (ft-v36), a third, its talks
        # file read: Mo talked to by the coin's teeth, the bike asked about
        # (bit 44, kept through a save and a load), her menu of parts, her
        # talk again from its first menu, each choice said by the one played
        # as tapped. Before, her Talk was its first two lines only.)
        ftCases = 2 if exported_since(worlds, 'ft', 35) and all((worlds/f'ft-{room}.svw').exists() for room in (6, 7, 17)) else 0
        if ftCases and exported_since(worlds, 'ft', 36):
            ftCases = 3
        # (From 0355, where its export is 0355's (ft-v37) and the cab's yard,
        # the parts pile's and Mo's garage's door are exported (rooms 28, 91
        # and 18), a fourth: the cab not played with the dog in no car; with
        # it in car 11 (as the meat leaves it), the magnet moved over it,
        # lowered, switched on, lowered onto it (bit 277), raised (bit 101),
        # the cab left for the yard, kept through a save and a load; the
        # parts pile by the hand: the forks brought to Mo (bits 280 and 72, at
        # her garage's door), again: his line; the torch likewise (bit 73);
        # the pile before the crane: the dog (bit 100). Before, the cab was
        # never played, and the pile and the torch were doors.)
        if ftCases and exported_since(worlds, 'ft', 37) and all((worlds/f'ft-{room}.svw').exists() for room in (28, 91, 18)):
            ftCases = 4
        # (From 0365, where its export is 0365's (ft-v39) and Todd's place is
        # exported too (room 23), the fourth puts the dog in car 11 as a player
        # does: the meat taken from his fridge, held and tapped on the car,
        # a thing of the yard now (392 at 11, bit 99), as the cab then reads
        # it; and its things' line counts the cars among its things.)
        ftCars = ftCases == 4 and exported_since(worlds, 'ft', 39) and (worlds/'ft-23.svw').exists()
        # (From 0365, where room 76 is exported too (and rooms 26 and 20), a
        # fifth: the gas tower's siphon, the gas brought to Mo (bit 71), the
        # torch brought third, the bike fixed (bit 85). Before, room 76 was no
        # place and the bike was never fixed.)
        if ftCars and all((worlds/f'ft-{room}.svw').exists() for room in (76, 26, 20)):
            ftCases = 5
        # (From 0450, where its export is 0450's (ft-v42), a sixth: the forks
        # brought third (the gas and the torch brought, the dog's car held
        # up), the parts pile by the hand: the bike fixed (bit 85), on the
        # street (room 20), kept; with the gas alone, the forks brought and no
        # bike. Before, the pile read 101 and 280 alone (0365).)
        if ftCases == 5 and exported_since(worlds, 'ft', 42):
            ftCases = 6
        # (From 0478, where its export is 0478's (ft-v44) and rooms 130 and 131
        # are exported, a seventh: room 130's trailer let loose (the pillow
        # taken in room 131, held and tapped on a wheel: bits 154 to 156; the
        # semitrailer by the hand: bit 186, kept). And where rooms 49, 45 and
        # 51 are too, an eighth: the cave ramp gone through by its hand to the
        # gorge (bit 276, the goggles given up, the bike and the ramp
        # touchable), its path with no fender here still, with it the gorge
        # jumped (room 51). Before, the trailer was never let loose, the ramp
        # led to room 50 and the path to room 51 whatever was had.)
        if ftCases == 6 and exported_since(worlds, 'ft', 44) and all((worlds/f'ft-{room}.svw').exists() for room in (130, 131)):
            ftCases = 7
            if all((worlds/f'ft-{room}.svw').exists() for room in (49, 45, 51)):
                ftCases = 8
        # (From 0489, where its export is 0489's (ft-v45) and rooms 50 and 144
        # are exported too, a ninth: the ramp brought from the cave (room 49's
        # cave ramp shut as the game starts; its 255 ridden into the cave, room
        # 50; 265 and 267 by the hand, var439; its way out ridden, the cave
        # ramp touchable, kept; by its hand to the gorge, shut behind); and a
        # tenth: the fender got in room 144 (571 used with 647), put on the
        # bike at the gorge (bit 142, given up), the gorge jumped (room 51,
        # bit 307, the weapons and the fertilizer given up). Before, the ramp
        # was played touchable from the start and the fender was never got.)
        if ftCases == 8 and exported_since(worlds, 'ft', 45) and all((worlds/f'ft-{room}.svw').exists() for room in (50, 144)):
            ftCases = 10
        # (From 0490, where its export is 0490's (ft-v46), an eleventh: the
        # Mink Ranch's chest (room 131): 571 on its lock at bit 111 0, the
        # alarm played to the road stop (room 130), 111 kept, the chest shown
        # open; at 1 opened there; and a twelfth: room 49's 254 ridden to the
        # mine road (room 48), with the ramp on the bike the ramp lost. Before,
        # the chest and the lock were doors to the cafe and 254 no way.)
        if ftCases == 10 and exported_since(worlds, 'ft', 46) and (worlds/'ft-48.svw').exists():
            ftCases = 12
        # (From 0501, where its export is 0501's (ft-v47) and has room 46, a
        # thirteenth: room 46 in and out, its plaque's look keeping bit 193,
        # and with the three the fender fitted first, the gorge jumped.)
        if ftCases == 12 and exported_since(worlds, 'ft', 47) and (worlds/'ft-46.svw').exists():
            ftCases = 13
        # (From 0525, where its export is 0525's (ft-v48), a fourteenth: the
        # cave's lever (room 50's 265) pulled, bit 239 kept, and the cave left
        # without the ramp: room 49's 255 and 261 refused, 254 putting it back.)
        if ftCases == 13 and exported_since(worlds, 'ft', 48):
            ftCases = 14
        # (From 0526, where its export is 0526's (ft-v49) and has rooms 51,
        # 53, 90 and 95, a fifteenth: room 51's bike got on and the road out
        # (271) ridden to the minefield, or with bit 65 the hideout, and each
        # way back (467, 452, 281) to room 51, the bike parked again.)
        if ftCases == 14 and exported_since(worlds, 'ft', 49) and all((worlds/f'ft-{room}.svw').exists() for room in (51, 53, 90, 95)):
            ftCases = 15
        # (From 0527, where its export is 0527's (ft-v50) and has rooms 54 and
        # 55, a sixteenth: room 54's bunny taken only while the guard looks
        # away (294's look, bit 241) or once he is sent off (118), 288 only
        # then, 241 cleared as the room is come into again.)
        if ftCases == 15 and exported_since(worlds, 'ft', 50) and all((worlds/f'ft-{room}.svw').exists() for room in (54, 55)):
            ftCases = 16
        # (From 0630, where its export is 0630's (ft-v51, provisional), a
        # seventeenth and eighteenth: the RC car (482 on room 54's 293) driven
        # to room 55's goal, bit 118 kept; and 287's hand's short drive,
        # ended by its limit (bit 194), a drive saved ended as loaded.)
        if ftCases == 16 and exported_since(worlds, 'ft', 51):
            ftCases = 18
        # (From 0634 the RC car's costume, ft-c199.svc, in its own place's
        # colours: room 54's palette, as its scene has it, not those of the room
        # exported last.)
        car, lot = worlds/'ft-c199.svc', worlds/'ft-54.svw'
        if exported_since(worlds, 'ft', 54) and car.exists() and lot.exists():
            scene = lot.read_bytes()
            try:
                scene = gzip.decompress(scene)
            except OSError:
                pass
            if car.read_bytes()[8:8 + 768] != scene[12:12 + 768]:
                raise SystemExit("FAIL: the RC car's costume (ft-c199.svc) not in room 54's colours")
            print("PASS: the RC car's costume in room 54's colours (from 0634)")
        # (From 0633, where its export is 0633's (ft-v53, provisional) and has
        # rooms 61 and 62, a nineteenth: Corley Motors' lobby's counter's blink
        # and the kick timed by it (bit 17, 321 an exit), 321 into room 62 by
        # bit 304 or global script 191's scene and back.)
        if ftCases == 18 and exported_since(worlds, 'ft', 53) and all((worlds/f'ft-{room}.svw').exists() for room in (61, 62)):
            ftCases = 19
        fo = re.search(r"selftest Full Throttle's opening: (\d+) of (\d+) played as a player plays them .*?, (\d+) lines said in turn, (\d+) kept through saves and loads; (\d+) failed", output)
        if not fo or fo.group(5) != '0' or fo.group(1) != fo.group(2) or fo.group(4) != fo.group(1) or int(fo.group(2)) < ftCases or (ftCases and int(fo.group(3)) < (20 if ftCases > 2 else 10)):
            raise SystemExit('FAIL: Full Throttle\'s opening as a player plays it (export Full Throttle again: tools/export_worlds.py)\n' + output[-2000:])
        # (From 0631 Full Throttle's minefield played by its file, seeded and
        # run by ticks: every case played, none failed, a skipped one only
        # with its reason printed.)
        if exported_since(worlds, 'ft', 52):
            fm = re.search(r"selftest Full Throttle's minefield: (\d+) of (\d+) played by its file, seeded and run by ticks .*?, (\d+) skipped; (\d+) failed", output)
            if not fm or fm.group(4) != '0' or int(fm.group(2)) < 7 or int(fm.group(1)) + int(fm.group(3)) != int(fm.group(2)) or int(fm.group(1)) < 6:
                raise SystemExit('FAIL: Full Throttle\'s minefield not played by its file (export Full Throttle again: tools/export_worlds.py)\n' + output[-2000:])
            print(f'PASS: from 0631 {fm.group(1)} of {fm.group(2)} cases of Full Throttle\'s minefield played by its file ({fm.group(3)} skipped)')
        # (From 0634 Full Throttle's Corley Motors offices, as a player plays
        # them, run by sandbox steps: the safe's screen (room 63) and its dials,
        # its codes as the export read them, the safe opened; the switches of
        # room 66 by their clock of 81 frames, wrong, right, ended by room 65,
        # both at 2; every case played, none failed, none skipped where rooms
        # 62 to 66 are exported, at least four kept through saves and loads;
        # what the other selftests leave to it counted and summed.)
        if exported_since(worlds, 'ft', 54) and all((worlds/f'ft-{r}.svw').exists() for r in (62, 63, 64, 65, 66)):
            fc = re.search(r"selftest Full Throttle's Corley Motors: (\d+) of (\d+) played as a player plays them, run by sandbox steps .*?\), (\d+) kept through saves and loads, (\d+) skipped; (\d+) failed", output)
            fl = re.search(r"selftest Full Throttle's Corley Motors left to its own cases: (\d+) records of its switches' hands, (\d+) of its safe's front and (\d+) of its switches unanswered by the plain rules, (\d+) of its switches' ends going on; (\d+) in all", output)
            if not fc or fc.group(5) != '0' or fc.group(4) != '0' or fc.group(1) != fc.group(2) or int(fc.group(2)) < 9 or int(fc.group(3)) < 4 \
                    or not fl or sum(int(fl.group(k)) for k in range(1, 5)) != int(fl.group(5)):
                raise SystemExit('FAIL: Full Throttle\'s Corley Motors (the safe and the switches) not played as a player plays them (export Full Throttle again: tools/export_worlds.py)\n' + output[-2000:])
            print(f'PASS: from 0634 {fc.group(1)} of {fc.group(2)} cases of Full Throttle\'s Corley Motors played (the safe\'s dials and codes, the switches\' clock), {fc.group(3)} kept through saves and loads; {fl.group(5)} left to them by the other checks, each counted')
            # (From 0635 the rest of its offices too, rooms 64 and 65, where
            # room 70 is exported as well: 344 used on 353, 350's, 351's, 362's
            # and 356's walks by bits 308 and 58, the meeting by 359's hand and by
            # 340 and 358 used: six cases more, at least three more kept.)
            if exported_since(worlds, 'ft', 55) and (worlds/'ft-70.svw').exists():
                if int(fc.group(2)) < 15 or int(fc.group(3)) < 7 or "from 0635 344 used on 353" not in output:
                    raise SystemExit('FAIL: Full Throttle\'s Corley Motors\' offices (rooms 64 and 65) not played as a player plays them (export Full Throttle again: tools/export_worlds.py)\n' + output[-2000:])
                print(f'PASS: from 0635 the offices of Full Throttle\'s Corley Motors played among them (344 on 353, the walks by bits 308 and 58, the meeting), {fc.group(1)} of {fc.group(2)} in all')
        # (From 0636 Full Throttle's cargo plane's hold and trailer (rooms 70
        # and 99, from ft v56 with room 123 exported too), as a player plays
        # them, run by sandbox steps: the grab window, 378 on 373 by 372's
        # class, 372's and 487's walks, 571 on 488 and 493, the minute run out
        # in rooms 70 and 99, its time left through a save and a load in its
        # middle (the same after the load, by its numbers); every case played,
        # none skipped, none failed, at least three kept.)
        if exported_since(worlds, 'ft', 56) and all((worlds/f'ft-{r}.svw').exists() for r in (70, 99, 123)):
            ft8 = re.search(r"selftest Full Throttle's trailer: (\d+) of (\d+) played as a player plays them, run by sandbox steps .*?\), (\d+) kept through saves and loads, (\d+) skipped; (\d+) failed", output)
            ft8left = re.search(r"Full Throttle's trailer: the minute's time left (\d+) of (\d+) ticks before the save, (\d+) after the load", output)
            if not ft8 or ft8.group(5) != '0' or ft8.group(4) != '0' or ft8.group(1) != ft8.group(2) or int(ft8.group(2)) < 9 or int(ft8.group(3)) < 3 \
                    or not ft8left or ft8left.group(1) != ft8left.group(3) or not 0 < int(ft8left.group(1)) < int(ft8left.group(2)):
                raise SystemExit('FAIL: Full Throttle\'s cargo plane (rooms 70 and 99: its grab window and its minute) not played as a player plays it (export Full Throttle again: tools/export_worlds.py)\n' + output[-2000:])
            print(f'PASS: from 0636 {ft8.group(1)} of {ft8.group(2)} cases of Full Throttle\'s cargo plane played (the grab window, 372\'s class 28, 571 on 488 and 493, the minute run out in rooms 70 and 99), {ft8.group(3)} kept through saves and loads; '
                  f'its time left {ft8left.group(1)} of {ft8left.group(2)} ticks before a save, {ft8left.group(3)} after the load')
        ft_things = re.search(r"selftest Full Throttle: (\d+) of (\d+) records of (\d+) things", output)
        if ftCars and (not ft_things or int(ft_things.group(3)) < 155 or 'the dog put in car 11 by the meat' not in output):
            raise SystemExit('FAIL: Full Throttle\'s cars not things of the yard, or the dog not put in a car by the meat (export Full Throttle again: tools/export_worlds.py)\n' + output[-2000:])
        fp = re.search(r"selftest Full Throttle two things: (\d+) of (\d+) records of two things through its own controls", output)
        if ftCases and (not fp or fp.group(1) != fp.group(2) or int(fp.group(2)) < 27):
            raise SystemExit('FAIL: Full Throttle\'s records of two things with its keys held not all played through its own controls\n' + output[-2000:])
        print(f'PASS: {fo.group(1)} of Full Throttle\'s opening played as a player plays it (the bartender\'s keys, the bike ridden to Mo\'s garage' + (', Mo\'s talk' if ftCases > 2 else '') + (', the crane cab, the forks and the torch brought to Mo' if ftCases > 3 else '') + f'), {fo.group(3)} lines said in turn, {fo.group(4)} kept' +
              (f'; {fp.group(1)} of {fp.group(2)} records of two things through its own controls' if ftCases else ''))
        # (From 0388) Full Throttle's road fights by its road file, where its
        # export is 0388's (ft-v40): the five general enemies fought to an
        # end by their rules and the chainsaw's swing, none failed. An older
        # export has no road file: the line with 0 of 0 and 0 failed.
        fr = re.search(r"selftest Full Throttle's road fights: (\d+) of (\d+) played by its road file .*?, (\d+) won, (\d+) lost, (\d+) weapons taken; (\d+) failed", output)
        roadCases = 6 if exported_since(worlds, 'ft', 40) and (worlds/'ft-road.svd').exists() else 0
        if not fr or fr.group(6) != '0' or fr.group(1) != fr.group(2) or int(fr.group(2)) != roadCases or (roadCases and int(fr.group(3)) + int(fr.group(4)) != 5):
            raise SystemExit("FAIL: Full Throttle's road fights not played by its road file (export Full Throttle again: tools/export_worlds.py)\n" + output[-2000:])
        if roadCases:
            print(f"PASS: {fr.group(1)} of Full Throttle's road fights played by its road file: {fr.group(3)} won, {fr.group(4)} lost, {fr.group(5)} weapons taken (from 0388)")
        # (From 0389) Full Throttle's road ridden by its ride file, where its
        # export is 0389's (ft-v41): from the cafe Father Torque met first,
        # the highway's fights ridden on, one lost, one won with its weapon,
        # a turn-off, all kept; none failed. An older export: 0 of 0.
        fv = re.search(r"selftest Full Throttle's ride: (\d+) of (\d+) played by its ride file .*?, (\d+) met, (\d+) won, (\d+) lost, (\d+) kept; (\d+) failed", output)
        # (From 0450, where its export is 0450's (ft-v42), a fifth: the
        # cavefish and the nitro Vulture beaten, at a turn-off bits 181 and 180
        # ([8] and [7]) kept, 141 as 180 and the goggles carried, through a
        # save and a load; a ride with neither beaten gives none: 2 kept.)
        rideCases = 4 if exported_since(worlds, 'ft', 41) and (worlds/'ft-ride.svd').exists() else 0
        if rideCases and exported_since(worlds, 'ft', 42):
            rideCases = 5
        # (From 0451, where its export is 0451's (ft-v43), a sixth: by the
        # gates kept, the limo's crash only with 186 kept, taken (187 kept,
        # room 144's fender touchable, through a save and a load), not again;
        # the cave only with the goggles, into room 47; the mine road ridden
        # from room 48: 3 kept.)
        if rideCases and exported_since(worlds, 'ft', 43):
            rideCases = 6
        if not fv or fv.group(7) != '0' or fv.group(1) != fv.group(2) or int(fv.group(2)) != rideCases or (rideCases and (fv.group(3) != '1' or fv.group(6) != str(rideCases - 3) or not int(fv.group(4)) or not int(fv.group(5)))):
            raise SystemExit("FAIL: Full Throttle's road not ridden by its ride file (export Full Throttle again: tools/export_worlds.py)\n" + output[-2000:])
        if rideCases:
            print(f"PASS: {fv.group(1)} of Full Throttle's ride played by its ride file: Father Torque met first, {fv.group(4)} won, {fv.group(5)} lost, a turn-off, kept (from 0389)")
        # (From 0344) The Curse of Monkey Island's things as a player plays
        # them, where its export is 0344's (comi-v33): the Voodoo Lady's pin
        # (room 30, 707) taken with its coin's hand through the cut-scene its
        # answer shows (global script 223: room 72 a while, the shop again),
        # its lines said in turn as recorded, carried in its chest, not in the
        # shop any more, through a save and a load, not taken twice. Before,
        # the export dropped that answer and the pin was never carried.
        cm = re.search(r"selftest The Curse of Monkey Island's things: (\d+) of (\d+) played as a player plays them .*?, (\d+) lines said in turn, (\d+) kept through saves and loads; (\d+) failed", output)
        comiCases = 1 if exported_since(worlds, 'comi', 33) and (worlds/'comi-30.svw').exists() else 0
        # (From 0369, where its export is 0369's (comi-v34) with its talks file:
        # the small pirate's talk on LeChuck's ship (room 9, 277) talked to with
        # its coin's parrot, his choices tapped to its end; Wally, his hook and
        # the cannon he leaves shown, the small pirate gone, kept so through a
        # save and a load; the hook taken, used on the ramrod lying there: the
        # gaff carried. Before, his talk was one line and nothing of the ship
        # could be played past it.)
        comiTalk = exported_since(worlds, 'comi', 34) and (worlds/'comi-9.svw').exists() and (worlds/'comi-talks.svq').exists() and (worlds/'comi-talks.svq').stat().st_size > 0
        comiCases += 1 if comiTalk else 0
        # (From 0370, where its export is 0370's (comi-v35) with room 10: the
        # cannon Wally leaves (289) by its hand, its aiming (room 10, its talks
        # file's arrival): its four ships' boxes fired at, one twice (missed),
        # the fourth hit back on the deck with bit 159 set, kept through a save
        # and a load, no aiming after. Before, room 10 was a place of nothing
        # but its way back.)
        comiCannon = comiTalk and exported_since(worlds, 'comi', 35) and (worlds/'comi-10.svw').exists()
        comiCases += 1 if comiCannon else 0
        # (With room 11 too, outside the hull by the gunport (278): the debris
        # untouchable before, touchable after; the gaff on it, the cutlass and
        # the skeleton's arm carried, kept; its way back. With room 12 too,
        # Part I's end: the cutlass on the cannon's rope, cut (282's class 6,
        # kept), the cannon's hand then into room 12.)
        comiHull = comiCannon and (worlds/'comi-11.svw').exists()
        comiEnd = comiHull and (worlds/'comi-12.svw').exists()
        comiCases += (1 if comiHull else 0) + (1 if comiEnd else 0)
        # (From 0415, where its export is 0415's (comi-v36) with room 14 too:
        # Part I's end takes the cutlass and the gaff (global script 131), and
        # LeChuck's hold (room 12): the porthole's hand no door, the bag and
        # the ring under it taken, the ring used on the porthole into Part II
        # (room 14), the ring no longer carried, kept so. Before, the porthole
        # was a door into room 14 and the ring, the cutlass and the gaff were
        # kept.)
        comiHold = comiEnd and exported_since(worlds, 'comi', 36) and (worlds/'comi-14.svw').exists()
        comiCases += 1 if comiHold else 0
        # (From 0430, where its export is 0430's (comi-v37) with its talks file
        # and rooms 16 and 21: Plunder Island's talks, the barbershop's four
        # and Captain Blondebeard's, each talked to and
        # left, its bit kept through a save and a load, talked to again.
        # Before, no talk of Part II was exported.)
        comiPlunder = comiTalk and exported_since(worlds, 'comi', 37) and all((worlds/f'comi-{r}.svw').exists() for r in (16, 21))
        comiCases += 5 if comiPlunder else 0
        # (From 0431, where its export is 0431's (comi-v38) with rooms 19, 26 and
        # 28: more of Plunder Island's talks, the theater's actor's, the cabana
        # boy's and the sunbather's, each talked to and
        # left, talked to again after a save and a load. Before, none was
        # exported.)
        comiPlunderRest = comiPlunder and exported_since(worlds, 'comi', 38) and all((worlds/f'comi-{r}.svw').exists() for r in (19, 26, 28))
        comiCases += 3 if comiPlunderRest else 0
        # (From 0445, where its export is 0445's (comi-v39) with rooms 13, 29 and
        # 30: Murray's talk begun on coming into the swamp, left, he touchable
        # then, not begun on coming in again, his Talk to after a save and a
        # load; the Voodoo Lady's first talk by the alligator's tongue, left,
        # begun again after a save and a load. Before, Murray was untouchable
        # and the tongue a door.)
        comiSwamp = comiPlunderRest and exported_since(worlds, 'comi', 39) and all((worlds/f'comi-{r}.svw').exists() for r in (13, 29, 30))
        comiCases += 2 if comiSwamp else 0
        # (From 0446, where its export is 0446's (comi-v40) with rooms 15, 21
        # and 23: the caber toss. The breadknife on the sawhorse rolls the keg
        # off it, the trail of rum touchable then; the ember on the trail
        # blows the rubber tree up and throws the one played into town; kept
        # through a save and a load; the barber's talk to the toss then won,
        # the barber won over and kept so; without the tree, lost. Before,
        # neither use did anything and the toss was always lost.)
        comiCaber = comiSwamp and exported_since(worlds, 'comi', 40) and all((worlds/f'comi-{r}.svw').exists() for r in (15, 21, 23))
        comiCases += 1 if comiCaber else 0
        # (From 0458, where its export is 0458's (comi-v41): the toss lost,
        # bit 521 kept; the jungle after the blow as global script 208 leaves
        # it (the trail, the keg by the tree and the tree untouchable, the
        # crater touchable), kept; the toss won, then not offered again.
        # Before, 521 was not kept, the jungle stayed as before the blow and
        # the toss was offered and won again.)
        comiTried = comiCaber and exported_since(worlds, 'comi', 41)
        comiCases += 1 if comiTried else 0
        # (From 0476, where its export is 0476's (comi-v42) with its sword
        # fights' file: a pirate beaten (its loot the one played's, counted),
        # one given up to (the loot back), the rival beaten (bit 130), each
        # insult asked again said again; arrays 443, 444 and 402 kept through
        # a save and a load, a damaged loot value let go.)
        comiSwords = comiCaber and exported_since(worlds, 'comi', 42) and (worlds/'comi-swords.svd').exists()
        comiCases += 1 if comiSwords else 0
        # (From 0483, where its export is 0483's (comi-v43) with room 22 and
        # the duelling field's screen (24): in the clearing with bit 59 the
        # banjo's runs on their clock; the field shown from the way to it, its
        # pistol carried, kept; the banjo player refused inside a run, looked
        # at outside one. Before, the banjo player was a door to the
        # barbershop and the pistol was never carried.)
        comiBanjo = comiTried and exported_since(worlds, 'comi', 43) and all((worlds/f'comi-{r}.svw').exists() for r in (22, 24))
        comiCases += 1 if comiBanjo else 0
        # (From 0497, where its export is 0497's (comi-v44), the same case
        # goes on: the duel won with the pistol outside a run, into the
        # barbershop, bit 59 cleared, the dapper pirate's class 6 taken.)
        comiWon = comiBanjo and exported_since(worlds, 'comi', 44)
        # (From 0503, where its export is 0503's (comi-v45) with its echo file:
        # the banjo challenge begun by the test in the barbershop, a wrong
        # note and its clock lost, again and not now; every tune echoed, won,
        # bit 59 kept, into the clearing; easy, two rounds.)
        comiEcho = exported_since(worlds, 'comi', 45) and (worlds/'comi-echo.svd').exists() and (worlds/'comi-echo.svd').stat().st_size > 0 and all((worlds/f'comi-{r}.svw').exists() for r in (21, 22))
        comiCases += 1 if comiEcho else 0
        # (From 0538, where its export is 0538's (comi-v46): the challenge's
        # way in, 474 used on the dapper pirate in the barbershop.)
        comiEchoWay = comiEcho and exported_since(worlds, 'comi', 46)
        comiCases += 1 if comiEchoWay else 0
        # (From 0600, where its export is 0600's (comi-v47, provisional) with
        # rooms 16, 21 and 30: the salty pirate's chain: the cook's pot by 555
        # and 717, bit 629 cleared leaving room 16, his clock (447 open only as
        # named), 707 on 447 open, 448 by the hand, 398 on the salty pirate,
        # each kept through a save and a load.)
        comiSalty = exported_since(worlds, 'comi', 47) and all((worlds/f'comi-{r}.svw').exists() for r in (16, 21, 30))
        comiCases += 1 if comiSalty else 0
        # (From 0601, where its export is 0601's (comi-v48, provisional) with
        # rooms 21 and 22: the crew count, global script 180: the salty pirate,
        # the barber and the dapper pirate recruited in each of six orders,
        # bits 45 and 157 kept only after the third, through saves and loads.)
        comiCrew = exported_since(worlds, 'comi', 48) and all((worlds/f'comi-{r}.svw').exists() for r in (21, 22))
        comiCases += 1 if comiCrew else 0
        # (From 0602, where its export is 0602's (comi-v49, provisional) with
        # room 30 and its talks: the Voodoo Lady's later talk (local 2006) by
        # bit 27 kept from her first, its first menu's 500 and 502 and its
        # main menu's 501 leaving bit 285, kept through a save and a load,
        # 501 not; the cabana boy's talk begun by 285 otherwise.)
        comiLady = exported_since(worlds, 'comi', 49) and (worlds/'comi-30.svw').exists() and (worlds/'comi-talks.svq').exists()
        comiCases += 1 if comiLady else 0
        # (From 0604, where its export is 0604's (comi-v51, provisional) with
        # rooms 16 and 26: the cabana: 442 on 670, 675 by the hand by 340 +
        # 341, 666 on 668, 667 on 670, 669 by the hand, kept out of room 26
        # and back and through a save and a load.)
        comiCabana = exported_since(worlds, 'comi', 51) and all((worlds/f'comi-{r}.svw').exists() for r in (16, 26)) and any((worlds/f'comi-{r}.svw').exists() for r in (27, 15))
        comiCases += 1 if comiCabana else 0
        # (From 0603, where its export is 0603's (comi-v50, provisional) with
        # rooms 15 and 28 and its talks: the town's 412, 413, 410 and 411: 688
        # on 412, 413's talk's 501 by bit 285, 410 by the hand, 410 on 409,
        # 411 carried, kept out of room 15 and back and through saves and
        # loads; the talk before 688 giving no 410.)
        comiTown = exported_since(worlds, 'comi', 50) and all((worlds/f'comi-{r}.svw').exists() for r in (15, 28)) and (worlds/'comi-talks.svq').exists()
        comiCases += 1 if comiTown else 0
        if not cm or cm.group(5) != '0' or cm.group(1) != cm.group(2) or cm.group(4) != cm.group(1) or int(cm.group(2)) < comiCases or (comiCases and int(cm.group(3)) < 1):
            raise SystemExit('FAIL: The Curse of Monkey Island\'s things as a player plays them (export The Curse of Monkey Island again: tools/export_worlds.py)\n' + output[-2000:])
        print(f'PASS: {cm.group(1)} of The Curse of Monkey Island\'s things played as a player plays them' + (' (the Voodoo Lady\'s pin taken through the cut-scene its hand shows' + ('; the small pirate\'s talk to its end, Wally\'s hook taken, the gaff made' if comiTalk else '') + ('; the cannon\'s four ships hit, bit 159 kept' if comiCannon else '') + ('; the gaff on the debris outside the hull' if comiHull else '') + ('; the rope cut, the cannon into room 12' if comiEnd else '') + ('; the cutlass and the gaff taken as the ship sinks, the ring on the porthole into Part II' if comiHold else '') + ('; Plunder Island\'s five talks begun, left, kept and begun again' if comiPlunder else '') + ('; its three more talks begun, left and begun again' if comiPlunderRest else '') + ('; Murray\'s talks in the swamp and the Voodoo Lady\'s first' if comiSwamp else '') + ('; the keg rolled and the rubber tree blown up, the caber toss won by it and lost without' if comiCaber else '') + ('; the toss tried kept, the jungle after the blow, the toss not offered once won' if comiTried else '') + ('; the sword fights against Part III\'s captains, arrays 443, 444 and 402 kept' if comiSwords else '') + ('; the banjo\'s runs, the field\'s pistol carried, the banjo player refused inside a run' if comiBanjo else '') + ('; the banjo duel won, into the barbershop' if comiWon else '') + ('; the banjo challenge echoed, lost and won, into the clearing' if comiEcho else '') + ('; its way in, the duelling field walked away from and taken up' if comiEchoWay else '') + ('; the salty pirate\'s chain: the cook\'s pot, his clock, 448 and 398' if comiSalty else '') + ('; the cabana: 442 on 670, 675 by the hand by 340 + 341, 666 on 668, 667 on 670, 669 carried' if comiCabana else '') + ('; the Voodoo Lady\'s later talk to bit 285' if comiLady else '') + ('; the town\'s 412, 413\'s talk, 410 and 411' if comiTown else '') + ('; the crew count in each of six orders, bits 45 and 157 after the third' if comiCrew else '') + ')' if comiCases else '') +
              f', {cm.group(3)} lines said in turn, {cm.group(4)} kept')
        # (From 0307) Fate of Atlantis's Tikal temple as a player plays it,
        # where its export is 0307's (atlantis-v34): the kerosene lamp lit
        # carried (opened, closed, opened again), the spiral design stuck
        # until the lamp lit is used on it, then taken (picked up, or pulled),
        # set in the animal head, the elephant's nose pulled, the tomb opened;
        # through saves and loads. Before, the lamp could never be lit nor the
        # spiral taken: the tomb never opened.
        at = re.search(r"selftest Fate of Atlantis's temple: (\d+) of (\d+) played as a player plays them .*?, (\d+) kept through saves and loads; (\d+) failed", output)
        templeCases = 2 if exported_since(worlds, 'atlantis', 34) and all((worlds/f'atlantis-{room}.svw').exists() for room in (76, 77)) else 0
        if not at or at.group(4) != '0' or at.group(1) != at.group(2) or at.group(3) != at.group(1) or int(at.group(2)) < templeCases:
            raise SystemExit('FAIL: Fate of Atlantis\'s temple as a player plays it (export Fate of Atlantis again: tools/export_worlds.py)\n' + output[-2000:])
        print(f'PASS: {at.group(1)} of Fate of Atlantis\'s temple played as a player plays it (the kerosene lamp lit carried, the spiral design loosened and taken, '
              f'set in the animal head, the nose pulled, the tomb opened), {at.group(3)} kept')
        # (From 0311) Its kerosene lamp picked up in front of its keeper,
        # where its export is 0311's (atlantis-v35): with Sternhart on the
        # stage of room 76, refused, his line said over him, the lamp still
        # there; once he is off it (as the wanderers have him elsewhere),
        # taken, kept, lit carried; his presence read anew after a save and a
        # load and a way to the temple and back. Before, the lamp was taken in
        # front of him.
        kp = re.search(r"selftest Fate of Atlantis's lamp in front of its keeper: (\d+) of (\d+) played as a player plays them .*?, (\d+) refused in front of him, (\d+) kept through saves and loads; (\d+) failed", output)
        keeperCases = (1 if exported_since(worlds, 'atlantis', 35) and (worlds/'atlantis-76.svw').exists() and (worlds/'atlantis-c62.svc').exists() else 0) + \
            (1 if exported_since(worlds, 'atlantis', 35) and all((worlds/f'atlantis-{room}.svw').exists() for room in (76, 77)) and (worlds/'atlantis-c62.svc').exists() else 0)
        if not kp or kp.group(5) != '0' or kp.group(1) != kp.group(2) or kp.group(3) != kp.group(1) or kp.group(4) != kp.group(1) or int(kp.group(2)) < keeperCases:
            raise SystemExit('FAIL: Fate of Atlantis\'s lamp in front of its keeper (export Fate of Atlantis again: tools/export_worlds.py)\n' + output[-2000:])
        print(f'PASS: {kp.group(1)} of Fate of Atlantis\'s lamp picked up in front of its keeper played as a player plays it (refused in front of Sternhart, his line '
              f'over him; taken with him away, carried, lit), {kp.group(3)} refused, {kp.group(4)} kept')
        # (From 0397) Fate of Atlantis's Tikal past the lamp, where its export
        # is 0397's (atlantis-v36) with its talks: Sternhart's title not known
        # (212 at 1), the parrot asked of it (bit 165), the right title then
        # taking everyone into the temple (bit 184, room 77); Sophia there
        # asked to keep him busy (bit 167), he off room 76's stage, the lamp
        # taken; the tomb opened, its nose pulled (bit 174: he takes the disk),
        # gone for good; the temple before he lets them in, the parrot before a title is
        # guessed; through saves and loads. Before, Sophia was never at Tikal
        # and none of its talks was played. (From 0398, its export 0398's
        # (atlantis-v37): kept busy no longer, Sophia talked to again in the
        # temple (167 cleared as her talk begins) or the temple come back into
        # by its way (its entry clearing it), he back before it; through saves
        # and loads: four cases.)
        kb = re.search(r"selftest Fate of Atlantis's keeper kept busy: (\d+) of (\d+) played as a player plays them .*?, (\d+) lines said in its talks, (\d+) kept through saves and loads; (\d+) failed", output)
        busyCases = (4 if exported_since(worlds, 'atlantis', 37) else 3) if exported_since(worlds, 'atlantis', 36) and all((worlds/f'atlantis-{room}.svw').exists() for room in (76, 77)) and \
            all((worlds/f'atlantis-c{costume}.svc').exists() for costume in (12, 62, 72)) and (worlds/'atlantis-talks.svq').exists() else 0
        if not kb or kb.group(5) != '0' or kb.group(1) != kb.group(2) or int(kb.group(2)) < busyCases or (busyCases and (int(kb.group(3)) < 20 or int(kb.group(4)) < busyCases - 1)):
            raise SystemExit('FAIL: Fate of Atlantis\'s keeper kept busy (export Fate of Atlantis again: tools/export_worlds.py)\n' + output[-2000:])
        print(f'PASS: {kb.group(1)} of Fate of Atlantis\'s Tikal past the lamp played as a player plays it (Sternhart\'s title by the parrot, the temple let in; '
              f'Sophia keeping him busy, the lamp; kept busy no longer, talked to again or the temple come back into; the tomb opened, he gone), {kb.group(3)} lines said in its talks, {kb.group(4)} kept')
        # (From 0399) Fate of Atlantis's path chosen in Indy's office, where
        # its export is 0399's (atlantis-v38): without the Lost Dialogue (937)
        # no talk; with it carried Sophia there and the talk begun on arriving
        # (room 1's local 208, global 119, 209's menus), the fists' path (238
        # kept 2) or the team's (kept 0, its opening's) chosen, bit 210 set,
        # out in the hall (room 2); the office again: no menu, Sophia there on
        # the team's path only. The Thera dig's jar (room 73, 999) picked up:
        # a bead (229, kWorldMoneys) on the fists' and the wits' paths, none on
        # the team's. Through saves and loads: six cases.
        ap = re.search(r"selftest Fate of Atlantis's path: (\d+) of (\d+) played as a player plays them .*?, (\d+) lines said in its talk, (\d+) beads had, (\d+) kept through saves and loads; (\d+) failed", output)
        pathCases = 6 if exported_since(worlds, 'atlantis', 38) and all((worlds/f'atlantis-{room}.svw').exists() for room in (1, 2, 73)) and \
            (worlds/'atlantis-c12.svc').exists() and (worlds/'atlantis-talks.svq').exists() else 0
        if not ap or ap.group(6) != '0' or ap.group(1) != ap.group(2) or int(ap.group(2)) < pathCases or \
                (pathCases and (int(ap.group(3)) < 40 or int(ap.group(4)) != 2 or int(ap.group(5)) < pathCases - 1)):
            raise SystemExit('FAIL: Fate of Atlantis\'s path (export Fate of Atlantis again: tools/export_worlds.py)\n' + output[-2000:])
        print(f'PASS: {ap.group(1)} of Fate of Atlantis\'s path chosen as a player chooses it (the Lost Dialogue carried into Indy\'s office, Sophia\'s talk; '
              f'the Thera dig\'s jar\'s bead by the path), {ap.group(3)} lines said in its talk, {ap.group(4)} beads had, {ap.group(5)} kept')
        # (From 0400) Where Fate of Atlantis's Lost Dialogue lies, where its
        # export is 0400's (atlantis-v39): Costa's door (room 19, 209) opened
        # with the figurine (277) but without Sophia's word of a trade (bit
        # 137): no trade offered; with her word the trade, the figurine given:
        # one of bits 217 to 219 kept, picked by chance (each picked in some
        # try), 233 kept, out in Barnett College's hall (room 2); his door
        # again: no menu. Then by 217 the urn (room 4, 68) taken once its case
        # is open, used on the dusty chest (room 5, 83): the Lost Dialogue
        # (937) given, Indy's office's talk begun with it; by 219 nothing
        # given. Through saves and loads: four cases. (From 0485, atlantis-v43,
        # by 218 the lump of coal (room 3, 53) used on room 7's book (132), the
        # fallen book (133) picked up: the Lost Dialogue given, the office's
        # talk begun; by 217 the coal used up, nothing given: six cases. From
        # 0486, atlantis-v44, by 219 the wax cat from room 7's cat figurine 119
        # used on room 3's furnace open: given; by 217 the cat used up: eight.)
        ld = re.search(r"selftest Fate of Atlantis's Lost Dialogue: (\d+) of (\d+) played as a player plays them .*?, (\d+) lines said in its talks, picked (\d+), (\d+) and (\d+) times \(217 to 219\), (\d+) kept through saves and loads; (\d+) failed", output)
        lostCases = 4 if exported_since(worlds, 'atlantis', 39) and all((worlds/f'atlantis-{room}.svw').exists() for room in (1, 2, 4, 5, 19)) and \
            (worlds/'atlantis-talks.svq').exists() else 0
        if lostCases and exported_since(worlds, 'atlantis', 43) and all((worlds/f'atlantis-{room}.svw').exists() for room in (3, 7)):
            lostCases = 8 if exported_since(worlds, 'atlantis', 44) else 6
        if not ld or ld.group(8) != '0' or ld.group(1) != ld.group(2) or int(ld.group(2)) < lostCases or \
                (lostCases and (int(ld.group(3)) < 40 or min(int(ld.group(k)) for k in (4, 5, 6)) < 1 or int(ld.group(7)) < 2)):
            raise SystemExit('FAIL: Fate of Atlantis\'s Lost Dialogue (export Fate of Atlantis again: tools/export_worlds.py)\n' + output[-2000:])
        print(f'PASS: {ld.group(1)} of where Fate of Atlantis\'s Lost Dialogue lies played as a player plays it (Costa\'s talk, the figurine given, a place picked by chance; '
              f'the urn on the dusty chest giving it there only), {ld.group(3)} lines said in its talks, picked {ld.group(4)}, {ld.group(5)} and {ld.group(6)} times, {ld.group(7)} kept')
        # (From 0448) Fate of Atlantis's Sophia on the Azores, where its export
        # is 0448's (atlantis-v40): room 19 entered, Sophia there; Indy's talk
        # with her, her choice 121 playing her a while as its game does (global
        # 80): her lines by her cast's costume, Costa's door opened by her and
        # her own talk with him, his word of a trade (bit 137) had by its
        # choice 126, then Indy's trade with Costa offered; with 137 one menu
        # of his and the end; with 233 kept no menu and no word. Through a save
        # and a load: three cases.
        az = re.search(r"selftest Fate of Atlantis's Sophia on the Azores: (\d+) of (\d+) played as a player plays them .*?, (\d+) lines said in its talk, (\d+) of them hers, (\d+) kept through saves and loads; (\d+) failed", output)
        azCases = 3 if exported_since(worlds, 'atlantis', 40) and (worlds/'atlantis-19.svw').exists() and (worlds/'atlantis-talks.svq').exists() else 0
        if not az or az.group(6) != '0' or az.group(1) != az.group(2) or int(az.group(2)) < azCases or \
                (azCases and (int(az.group(3)) < 30 or int(az.group(4)) < 10 or int(az.group(5)) < 1)):
            raise SystemExit('FAIL: Fate of Atlantis\'s Sophia on the Azores (export Fate of Atlantis again: tools/export_worlds.py)\n' + output[-2000:])
        print(f'PASS: {az.group(1)} of Fate of Atlantis\'s Sophia on the Azores played as a player plays her (Indy\'s talk with her, her own with Costa, his word of a trade), '
              f'{az.group(3)} lines said in its talk, {az.group(4)} of them hers, {az.group(5)} kept')
        # (From 0465) Fate of Atlantis's first bead, where its export is
        # 0465's (atlantis-v41): the tomb at Tikal open (room 77), its shiny
        # bead picked up once: one bead; Iceland's ice cave (room 26) with it:
        # the ice-obscured object in its picture 2, the bead used on it (or on
        # the eel head): no bead, bit 186, the figurine picked up or pulled
        # out, then Costa's trade offered with Sophia's word; without beads
        # the cave as before. Through saves and loads: three cases.
        fb = re.search(r"selftest Fate of Atlantis's first bead: (\d+) of (\d+) played as a player plays them .*?, (\d+) beads had, (\d+) kept through saves and loads; (\d+) failed", output)
        fbCases = 3 if exported_since(worlds, 'atlantis', 41) and all((worlds/f'atlantis-{room}.svw').exists() for room in (19, 26, 77)) and (worlds/'atlantis-talks.svq').exists() else 0
        if not fb or fb.group(5) != '0' or fb.group(1) != fb.group(2) or int(fb.group(2)) < fbCases or \
                (fbCases and (int(fb.group(3)) < 2 or int(fb.group(4)) < 2)):
            raise SystemExit('FAIL: Fate of Atlantis\'s first bead (export Fate of Atlantis again: tools/export_worlds.py)\n' + output[-2000:])
        print(f'PASS: {fb.group(1)} of Fate of Atlantis\'s first bead played as a player has it (Tikal\'s shiny bead, Iceland\'s ice melted with it, the figurine, Costa\'s trade), '
              f'{fb.group(3)} beads had, {fb.group(4)} kept')
        # (From 0485) Fate of Atlantis's fist fights, where its export is
        # 0485's (atlantis-v43): the desert's chaser's five (0466's), and Omar's
        # house (room 65) come into from the market (room 78) on the fists
        # path: caught, backed off out to the market, won there, bit 319 kept,
        # no catch after; on the other paths none. Seven cases, each played.
        ff = re.search(r"selftest Fate of Atlantis's fist fight: (\d+) of (\d+) played as a player plays them .*?, (\d+) turns, (\d+) won, (\d+) lost, (\d+) backed off, (\d+) kept through saves and loads; (\d+) failed", output)
        ffCases = 7 if exported_since(worlds, 'atlantis', 43) and all((worlds/f'atlantis-{room}.svw').exists() for room in (20, 32, 65, 78)) and (worlds/'atlantis-fists.svd').exists() else 0
        if ffCases and (not ff or ff.group(8) != '0' or ff.group(1) != ff.group(2) or int(ff.group(2)) < ffCases or int(ff.group(4)) < 2 or int(ff.group(6)) < 2 or int(ff.group(7)) < 2):
            raise SystemExit('FAIL: Fate of Atlantis\'s fist fights (export Fate of Atlantis again: tools/export_worlds.py)\n' + output[-2000:])
        if ff:
            print(f'PASS: {ff.group(1)} of Fate of Atlantis\'s fist fights played as a player plays them (the desert\'s chaser; Omar\'s house from the market, backed off, won there), '
                  f'{ff.group(3)} turns, {ff.group(4)} won, {ff.group(6)} backed off, {ff.group(7)} kept')
        # (From 0499) Fate of Atlantis's stones, where its export is 0499's
        # (atlantis-v45): the Thera dig on the fists path (the generator, 1004,
        # the Sunstone), on the team's path none; room 52's Worldstone off the
        # fists path, not there on it; none at the start in rooms 23 and 48.
        sn = re.search(r"selftest Fate of Atlantis's stones: (\d+) of (\d+) played as a player plays them .*?, (\d+) stones had, (\d+) kept through saves and loads; (\d+) failed", output)
        snCases = 5 if exported_since(worlds, 'atlantis', 45) and all((worlds/f'atlantis-{room}.svw').exists() for room in (23, 48, 52, 73)) else 0
        if snCases and (not sn or sn.group(5) != '0' or sn.group(1) != sn.group(2) or int(sn.group(2)) < snCases or int(sn.group(3)) < 2 or int(sn.group(4)) < 2):
            raise SystemExit('FAIL: Fate of Atlantis\'s stones (export Fate of Atlantis again: tools/export_worlds.py)\n' + output[-2000:])
        if sn:
            print(f'PASS: {sn.group(1)} of Fate of Atlantis\'s stones played as a player plays them (the Thera dig\'s Sunstone by the generator, the labyrinth\'s Worldstone), '
                  f'{sn.group(3)} stones had, {sn.group(4)} kept')
        # (From 0510) Fate of Atlantis's statues, where its export is 0510's
        # (atlantis-v46): room 7's figurines drawn, the trap's never; 119
        # picked up, the wax cat carried, 119 gone, through a save and a load.
        su = re.search(r"selftest Fate of Atlantis's statues: (\d+) of (\d+) played as a player plays them .*?, (\d+) drawn, (\d+) kept through saves and loads; (\d+) failed", output)
        suCases = 3 if exported_since(worlds, 'atlantis', 46) and (worlds/'atlantis-7.svw').exists() else 0
        if suCases and (not su or su.group(5) != '0' or su.group(1) != su.group(2) or int(su.group(2)) < suCases or int(su.group(3)) < 3 or int(su.group(4)) < 1):
            raise SystemExit('FAIL: Fate of Atlantis\'s statues (export Fate of Atlantis again: tools/export_worlds.py)\n' + output[-2000:])
        # (From 0541) Fate of Atlantis's cat and trap, where its export is
        # 0541's (atlantis-v51): room 7's trap's and cat's figurines drawn
        # apart by the new engine, each of the 12 picks played, kept through a
        # save and a load.
        ct = re.search(r"selftest Fate of Atlantis's cat and trap: (\d+) of (\d+) played as a player plays them .*?, (\d+) picks drawn, (\d+) figurines played, (\d+) kept through saves and loads; (\d+) failed", output)
        ctCases = 3 if exported_since(worlds, 'atlantis', 51) and (worlds/'atlantis-7.svw').exists() else 0
        if ctCases and (not ct or ct.group(6) != '0' or ct.group(1) != ct.group(2) or int(ct.group(2)) < ctCases or int(ct.group(3)) < 6 or int(ct.group(4)) < 24 or int(ct.group(5)) < 1):
            raise SystemExit('FAIL: Fate of Atlantis\'s cat and trap (export Fate of Atlantis again: tools/export_worlds.py)\n' + output[-2000:])
        if ct:
            print(f'PASS: {ct.group(1)} of Fate of Atlantis\'s cat and trap played as a player plays them (room 7\'s trap\'s and cat\'s figurines drawn apart, the trap\'s never drawn, the cat\'s Pick up the wax cat), '
                  f'{ct.group(3)} picks drawn, {ct.group(4)} figurines played, {ct.group(5)} kept')
        # (From 0511) Fate of Atlantis's Thera dig's lights, where its export
        # is 0511's (atlantis-v47): dimmed with the generator stopped, lit
        # with it running, through a save and a load, off the fists path
        # dimmed still, another place not.
        li = re.search(r"selftest Fate of Atlantis's lights: (\d+) of (\d+) played as a player plays them .*?, (\d+) dimmed, (\d+) lit, (\d+) kept through saves and loads; (\d+) failed", output)
        liCases = 4 if exported_since(worlds, 'atlantis', 47) and (worlds/'atlantis-73.svw').exists() else 0
        if liCases and (not li or li.group(6) != '0' or li.group(1) != li.group(2) or int(li.group(2)) < liCases or int(li.group(3)) < 1 or int(li.group(4)) < 1 or int(li.group(5)) < 1):
            raise SystemExit('FAIL: Fate of Atlantis\'s lights (export Fate of Atlantis again: tools/export_worlds.py)\n' + output[-2000:])
        # (From 0512) Fate of Atlantis's Thera dig off the fists path, where its
        # export is 0512's (atlantis-v48).
        dw = re.search(r"selftest Fate of Atlantis's dig off the fists path: (\d+) of (\d+) played as a player plays them .*?, (\d+) fuelled, (\d+) powered, (\d+) parts, (\d+) kept through saves and loads; (\d+) failed", output)
        dwCases = 4 if exported_since(worlds, 'atlantis', 48) and (worlds/'atlantis-67.svw').exists() else 0
        if dwCases and (not dw or dw.group(7) != '0' or dw.group(1) != dw.group(2) or int(dw.group(2)) < dwCases or any(int(dw.group(k)) < 1 for k in (3, 4, 5, 6))):
            raise SystemExit('FAIL: Fate of Atlantis\'s dig off the fists path (export Fate of Atlantis again: tools/export_worlds.py)\n' + output[-2000:])
        # (From 0542) Fate of Atlantis's desert dig's hatch, where its export
        # is 0542's (atlantis-v52).
        hd = re.search(r"selftest Fate of Atlantis's desert dig's hatch: (\d+) of (\d+) played as a player plays them .*?, (\d+) put in, (\d+) fixed, (\d+) kept through saves and loads; (\d+) failed", output)
        hdCases = 2 if exported_since(worlds, 'atlantis', 52) and (worlds/'atlantis-67.svw').exists() else 0
        if hdCases and (not hd or hd.group(6) != '0' or hd.group(1) != hd.group(2) or int(hd.group(2)) < hdCases or int(hd.group(3)) < 2 or int(hd.group(4)) < 1 or int(hd.group(5)) < 1):
            raise SystemExit('FAIL: Fate of Atlantis\'s desert dig\'s hatch (export Fate of Atlantis again: tools/export_worlds.py)\n' + output[-2000:])
        if hd:
            print(f'PASS: {hd.group(1)} of Fate of Atlantis\'s desert dig\'s hatch played as a player plays them (929 by 1011 in, 1011 put in and taken back, 924 fixed by 1013 powered), '
                  f'{hd.group(3)} put in, {hd.group(4)} fixed, {hd.group(5)} kept')
        # (From 0565) Fate of Atlantis's desert dig's 931 on the team's path,
        # where its export is 0565's (atlantis-v60 as stacked; v68 as written).
        dp = re.search(r"selftest Fate of Atlantis's desert dig's 931: (\d+) of (\d+) played as a player plays them .*?, (\d+) given, (\d+) placed, (\d+) kept through saves and loads; (\d+) failed", output)
        dpCases = 3 if exported_since(worlds, 'atlantis', 60) and (worlds/'atlantis-67.svw').exists() and (worlds/'atlantis-81.svw').exists() else 0
        if dpCases and (not dp or dp.group(6) != '0' or dp.group(1) != dp.group(2) or int(dp.group(2)) < dpCases or int(dp.group(3)) < 1 or int(dp.group(4)) < 2 or int(dp.group(5)) < 1):
            raise SystemExit('FAIL: Fate of Atlantis\'s desert dig\'s 931 (export Fate of Atlantis again: tools/export_worlds.py)\n' + output[-2000:])
        if dp:
            print(f'PASS: {dp.group(1)} of Fate of Atlantis\'s desert dig\'s 931 played as a player plays them (given in the Thera dig on the team\'s path, used on 917, 929 opened by it), '
                  f'{dp.group(3)} given, {dp.group(4)} placed, {dp.group(5)} kept')
        # (From 0530) Fate of Atlantis's book read, where its export is 0530's
        # (atlantis-v49).
        rb = re.search(r"selftest Fate of Atlantis's reading: (\d+) of (\d+) played as a player plays them .*?, (\d+) pages, (\d+) kept through saves and loads, (\d+) dark; (\d+) failed", output)
        rbCases = 4 if exported_since(worlds, 'atlantis', 49) and (worlds/'atlantis-83.svw').exists() else 0
        if rbCases and (not rb or rb.group(6) != '0' or rb.group(1) != rb.group(2) or int(rb.group(2)) < rbCases or int(rb.group(3)) < 2 or int(rb.group(4)) < 1 or int(rb.group(5)) < 1):
            raise SystemExit('FAIL: Fate of Atlantis\'s reading (export Fate of Atlantis again: tools/export_worlds.py)\n' + output[-2000:])
        # (From 0531) Fate of Atlantis's stone lock, where its export is
        # 0531's (atlantis-v50).
        sl = re.search(r"selftest Fate of Atlantis's stone lock: (\d+) of (\d+) played as a player plays them .*?, (\d+) shown, (\d+) opened, (\d+) kept through saves and loads; (\d+) failed", output)
        slCases = 4 if exported_since(worlds, 'atlantis', 50) and (worlds/'atlantis-81.svw').exists() else 0
        if slCases and (not sl or sl.group(6) != '0' or sl.group(1) != sl.group(2) or int(sl.group(2)) < slCases or any(int(sl.group(k)) < 1 for k in (3, 4, 5))):
            raise SystemExit('FAIL: Fate of Atlantis\'s stone lock (export Fate of Atlantis again: tools/export_worlds.py)\n' + output[-2000:])
        if sl:
            print(f'PASS: {sl.group(1)} of Fate of Atlantis\'s stone lock played as a player plays them (the Sunstone on the pedestal, room 81 shown lit, a piece turned, 997 opened on the target only), '
                  f'{sl.group(3)} shown, {sl.group(4)} opened, {sl.group(5)} kept')
        # (From 0550) Fate of Atlantis's Monte Carlo, where its export is
        # 0550's (atlantis-v53, provisional): Trottier's talk by the path.
        mc = re.search(r"selftest Fate of Atlantis's Monte Carlo: (\d+) of (\d+) played as a player plays them .*?, (\d+) given, (\d+) asked, (\d+) set up, (\d+) kept through saves and loads; (\d+) failed", output)
        mcCases = 4 if exported_since(worlds, 'atlantis', 53) and (worlds/'atlantis-27.svw').exists() else 0
        if mcCases and (not mc or mc.group(7) != '0' or mc.group(1) != mc.group(2) or int(mc.group(2)) < mcCases or int(mc.group(3)) < 2 or int(mc.group(4)) < 1 or int(mc.group(5)) < 1 or int(mc.group(6)) < 4):
            raise SystemExit('FAIL: Fate of Atlantis\'s Monte Carlo (export Fate of Atlantis again: tools/export_worlds.py)\n' + output[-2000:])
        # (From 0551) Fate of Atlantis's seance room, where its export is
        # 0551's (atlantis-v54, provisional): its arrival's talk, Sophia's
        # questions, Indy's seance a session, the ghost, lost by its clock
        # and by Trottier come near.
        se = re.search(r"selftest Fate of Atlantis's seance: (\d+) of (\d+) played as a player plays them .*?, (\d+) quizzes, (\d+) seances, (\d+) ghosts, (\d+) lost, (\d+) near, (\d+) kept through saves and loads; (\d+) failed", output)
        seCases = 5 if exported_since(worlds, 'atlantis', 54) and (worlds/'atlantis-28.svw').exists() else 0
        if seCases and (not se or se.group(9) != '0' or se.group(1) != se.group(2) or int(se.group(2)) < seCases or int(se.group(3)) < 2 or int(se.group(4)) < 2 or int(se.group(5)) < 1 or int(se.group(6)) < 2 or int(se.group(7)) < 1 or int(se.group(8)) < 2):
            raise SystemExit('FAIL: Fate of Atlantis\'s seance (export Fate of Atlantis again: tools/export_worlds.py)\n' + output[-2000:])
        if se:
            print(f'PASS: {se.group(1)} of Fate of Atlantis\'s seance played as a player plays them (room 28\'s talk: Sophia\'s questions right and wrong; Indy\'s seance: the ghost, lost by its clock and by Trottier near), '
                  f'{se.group(3)} quizzes, {se.group(4)} seances, {se.group(5)} ghosts, {se.group(6)} lost, {se.group(7)} near, {se.group(8)} kept')
        # (From 0556) Fate of Atlantis's Algiers market, where its export is
        # 0556's (atlantis-v55 as stacked; v59 as written): its people by the path, the
        # trader's wish and trade, 307's man's Give, the knife trick, actor 11.
        am = re.search(r"selftest Fate of Atlantis's market: (\d+) of (\d+) played as a player plays them .*?, (\d+) touched by path, (\d+) traded, (\d+) given, (\d+) tricks, (\d+) kept through saves and loads; (\d+) failed", output)
        amCases = 13 if exported_since(worlds, 'atlantis', 55) and (worlds/'atlantis-29.svw').exists() else 0
        if amCases and (not am or am.group(8) != '0' or am.group(1) != am.group(2) or int(am.group(2)) < amCases or int(am.group(3)) < 3 or int(am.group(4)) < 1 or int(am.group(5)) < 2 or int(am.group(6)) < 1 or int(am.group(7)) < 7):
            raise SystemExit('FAIL: Fate of Atlantis\'s market (export Fate of Atlantis again: tools/export_worlds.py)\n' + output[-2000:])
        if am:
            print(f'PASS: {am.group(1)} of Fate of Atlantis\'s market played as a player plays them (Algiers by the path: its people, the trader\'s wish drawn and his trade, 309 to 307\'s man, the knife trick, actor 11\'s 865), '
                  f'{am.group(3)} touched by path, {am.group(4)} traded, {am.group(5)} given, {am.group(6)} tricks, {am.group(7)} kept')
        # (From 0557) Fate of Atlantis's Algiers shop and room 78's ways, where
        # its export is 0557's (atlantis-v60, provisional): the keeper's talk
        # (863 named, bought, 868 given, the door's catch), the servant's (286
        # and 865 given him), bit 320 by the way into the market, and the
        # trader's trade at his wish 0 and 0 only (Var 374 unmodelled).
        ash = re.search(r"selftest Fate of Atlantis's shop: (\d+) of (\d+) played as a player plays them .*?, (\d+) named, (\d+) bought, (\d+) given, (\d+) caught, (\d+) followed, (\d+) kept through saves and loads, (\d+) wishes untraded; (\d+) failed", output)
        ashCases = 16 if exported_since(worlds, 'atlantis', 56) and (worlds/'atlantis-64.svw').exists() and (worlds/'atlantis-78.svw').exists() else 0
        if ashCases and (not ash or ash.group(10) != '0' or ash.group(1) != ash.group(2) or int(ash.group(2)) < ashCases or int(ash.group(3)) < 1 or int(ash.group(4)) < 1 or int(ash.group(5)) < 3 or int(ash.group(6)) < 2 or int(ash.group(7)) < 2 or int(ash.group(8)) < 7 or int(ash.group(9)) < 1):
            raise SystemExit('FAIL: Fate of Atlantis\'s shop (export Fate of Atlantis again: tools/export_worlds.py)\n' + output[-2000:])
        if ash:
            print(f'PASS: {ash.group(1)} of Fate of Atlantis\'s shop played as a player plays them (its keeper\'s talk, 863 named and bought, 868 given, his catch; his servant\'s, 286 and 865 given; room 78\'s ways, bit 320; the trade at the wish 0 and 0 only), '
                  f'{ash.group(3)} named, {ash.group(4)} bought, {ash.group(5)} given, {ash.group(6)} caught, {ash.group(7)} followed, {ash.group(8)} kept, {ash.group(9)} untraded')
        # (From 0562) Fate of Atlantis's template rooms' instances as places,
        # where its export is 0562's (atlantis-v57 as stacked; v65 as written).
        tp = re.search(r"selftest Fate of Atlantis's template places: (\d+) of (\d+) played as a player plays them .*?, (\d+) doors, (\d+) moved, (\d+) kept through saves and loads; (\d+) failed", output)
        tpCases = 6 if exported_since(worlds, 'atlantis', 57) and (worlds/'atlantis-178.svw').exists() else 0
        if tpCases and (not tp or tp.group(6) != '0' or tp.group(1) != tp.group(2) or int(tp.group(2)) < tpCases or int(tp.group(3)) < 7 or int(tp.group(4)) < 2 or int(tp.group(5)) < 2):
            raise SystemExit('FAIL: Fate of Atlantis\'s template places (export Fate of Atlantis again: tools/export_worlds.py)\n' + output[-2000:])
        # (From 0563) Fate of Atlantis's room 72 as 178, where its export is
        # 0563's (atlantis-v58 as stacked; v66 as written).
        r72 = re.search(r"selftest Fate of Atlantis's room 72: (\d+) of (\d+) played as a player plays them .*?, (\d+) shown, (\d+) solved, (\d+) taken, (\d+) kept through saves and loads; (\d+) failed", output)
        r72Cases = 5 if exported_since(worlds, 'atlantis', 58) and (worlds/'atlantis-178.svw').exists() and (worlds/'atlantis-81.svw').exists() else 0
        if r72Cases and (not r72 or r72.group(7) != '0' or r72.group(1) != r72.group(2) or int(r72.group(2)) < r72Cases or any(int(r72.group(k)) < 1 for k in (3, 4, 5, 6))):
            raise SystemExit('FAIL: Fate of Atlantis\'s room 72 (export Fate of Atlantis again: tools/export_worlds.py)\n' + output[-2000:])
        # (From 0564) Fate of Atlantis's Thera dock, where its export is 0564's
        # (atlantis-v59 as stacked; v67 as written).
        dk = re.search(r"selftest Fate of Atlantis's dock talk: (\d+) of (\d+) played as a player plays them .*?, (\d+) handed over, (\d+) freed, (\d+) gone, (\d+) kept through saves and loads; (\d+) failed", output)
        dkCases = 4 if exported_since(worlds, 'atlantis', 59) and (worlds/'atlantis-49.svw').exists() and (worlds/'atlantis-69.svw').exists() and (worlds/'atlantis-178.svw').exists() else 0
        if dkCases and (not dk or dk.group(7) != '0' or dk.group(1) != dk.group(2) or int(dk.group(2)) < dkCases or int(dk.group(3)) < 2 or int(dk.group(4)) < 2 or int(dk.group(5)) < 1 or int(dk.group(6)) < 2):
            raise SystemExit('FAIL: Fate of Atlantis\'s dock talk (export Fate of Atlantis again: tools/export_worlds.py)\n' + output[-2000:])
        if dk:
            print(f'PASS: {dk.group(1)} of Fate of Atlantis\'s dock talk played as a player plays them (room 49: 944 looked at, the first menu then the second, 944 and 990 handed over by 120 and 125, 594 opened and 591 picked up free, the port official gone, again on arriving; 944 given and 120 without it: nothing kept), '
                  f'{dk.group(3)} handed over, {dk.group(4)} freed, {dk.group(5)} gone, {dk.group(6)} kept')
        if r72:
            print(f'PASS: {r72.group(1)} of Fate of Atlantis\'s room 72 played as a player plays them (178: 985 unfolded there and taken, folded and unfolded carried, the Sunstone in 992, 990 not shown unsolved, the stone lock solved from 992, 990 shown and taken, the Sunstone back), '
                  f'{r72.group(3)} shown, {r72.group(4)} solved, {r72.group(5)} taken, {r72.group(6)} kept')
        if tp:
            print(f'PASS: {tp.group(1)} of Fate of Atlantis\'s template places played as a player plays them (cells and room 72\'s instances through their doors; saves in the old 72 and 50 loaded at 178 and 161), '
                  f'{tp.group(3)} doors, {tp.group(4)} moved, {tp.group(5)} kept')
        if mc:
            print(f'PASS: {mc.group(1)} of Fate of Atlantis\'s Monte Carlo played as a player plays them (Trottier\'s talk: 286 given on the fists\' and the wits\' paths, 926 asked of, the seance set up into room 28 and back), '
                  f'{mc.group(3)} given, {mc.group(4)} asked, {mc.group(5)} set up, {mc.group(6)} kept')
        if rb:
            print(f'PASS: {rb.group(1)} of Fate of Atlantis\'s reading played as a player plays them (937 looked at: room 83, its picks drawn, pages 1 and 3 as filed, back; refused in the dig unlit), '
                  f'{rb.group(3)} pages, {rb.group(4)} kept, {rb.group(5)} dark')
        if dw:
            print(f'PASS: {dw.group(1)} of Fate of Atlantis\'s dig off the fists path played as a player plays them (the jar\'s fuel, the generator, 1013 powered, 1007 and 1011, 994 on the team\'s path), '
                  f'{dw.group(3)} fuelled, {dw.group(4)} powered, {dw.group(5)} parts, {dw.group(6)} kept')
        if li:
            print(f'PASS: {li.group(1)} of Fate of Atlantis\'s lights played as a player plays them (the Thera dig dimmed by its generator stopped, lit running), '
                  f'{li.group(3)} dimmed, {li.group(4)} lit, {li.group(5)} kept')
        if su:
            print(f'PASS: {su.group(1)} of Fate of Atlantis\'s statues played as a player plays them (room 7\'s figurines drawn, the trap\'s never, 119 gone once the wax cat is taken), '
                  f'{su.group(3)} drawn, {su.group(4)} kept')
        # (From 0312) Leaving Loom Island as a player leaves it, where its
        # export is 0312's (loom-v28): Opening spun on the sky over the cliff
        # (room 2) calls the boat (bits 3493 and 3530 kept, no line); at the
        # shore (room 10) the boat drawn and touchable, tapped where it is
        # drawn: sailed to the waterspout (room 13); Night Vision first, its
        # line; the boat tapped twice at once, boarded; a tap off it in its
        # rectangle a walk, then the boat again, boarded; through saves and
        # loads. Before, the boat never came and Loom Island could not be left.
        li = re.search(r"selftest Loom Island: (\d+) of (\d+) played as a player plays them .*?, (\d+) kept through saves and loads; (\d+) failed", output)
        islandCases = 4 if exported_since(worlds, 'loom', 28) and all((worlds/f'loom-{room}.svw').exists() for room in (2, 10, 13)) else 0
        if not li or li.group(4) != '0' or li.group(1) != li.group(2) or int(li.group(2)) < islandCases or (islandCases and int(li.group(3)) < 2):
            raise SystemExit('FAIL: leaving Loom Island as a player leaves it (export Loom again: tools/export_worlds.py)\n' + output[-2000:])
        print(f'PASS: {li.group(1)} of Loom Island\'s ways off played as a player plays them (Opening spun on the sky, the boat drawn at the shore and boarded, '
              f'sailed to the waterspout; a tap off it a walk), {li.group(3)} kept')
        # (From 0334) Loom's sanctuary and its drafts heard, where its export
        # is 0334's (loom-v29): the Elders' sanctuary (room 8, 255) tapped over
        # its door, their meeting ending in the sanctuary (room 9) with the egg
        # there, drawn, kept; the egg tapped twice (its line) and hatched by
        # Opening (gone, kept so); Dyeing spun before it is heard at the dye
        # pot (room 6) as its game spins it (not yet in the book),
        # heard there (in the book, kept, its notes told), spun after; through
        # saves and loads. Before, the sanctuary was a door, no egg was ever
        # there, and no draft was ever heard.
        sm = re.search(r"selftest Loom's sanctuary: (\d+) of (\d+) played as a player plays them .*?, (\d+) kept through saves and loads; (\d+) failed", output)
        sanctuaryCases = 3 if exported_since(worlds, 'loom', 29) and all((worlds/f'loom-{room}.svw').exists() for room in (6, 8, 9)) else 0
        if not sm or sm.group(4) != '0' or sm.group(1) != sm.group(2) or int(sm.group(2)) < sanctuaryCases or (sanctuaryCases and int(sm.group(3)) < 3):
            raise SystemExit('FAIL: Loom\'s sanctuary or its drafts heard (export Loom again: tools/export_worlds.py)\n' + output[-2000:])
        print(f'PASS: {sm.group(1)} of Loom\'s sanctuary and its drafts heard played as a player plays them (the Elders\' meeting tapped over its door, the egg after, '
              f'heard and hatched; Dyeing spun before and after it is heard), {sm.group(3)} kept')
        # (From 0339) Loom's waterspout and its notes known, where its export
        # is 0339's (loom-v30): the way on (room 13, 323) tapped while the
        # waterspout twists, carried off to the beach (12) with the boat there,
        # drawn, kept, and sailed back; Twisting spun backwards on it, calm,
        # the way on to room 15, a fifth note known and told; at the start
        # three notes, the fourth refused, then learned by Opening, Straw into
        # Gold and Dyeing used (rooms 10, 62 and 6); through saves and loads.
        # Before, the way on was a door from the start and every note known.
        wm = re.search(r"selftest Loom's waterspout: (\d+) of (\d+) played as a player plays them .*?, (\d+) kept through saves and loads; (\d+) failed", output)
        spoutCases = 3 if exported_since(worlds, 'loom', 30) and all((worlds/f'loom-{room}.svw').exists() for room in (6, 10, 12, 13, 15, 62)) else 0
        if not wm or wm.group(4) != '0' or wm.group(1) != wm.group(2) or int(wm.group(2)) < spoutCases or (spoutCases and int(wm.group(3)) < 3):
            raise SystemExit('FAIL: Loom\'s waterspout or its notes known (export Loom again: tools/export_worlds.py)\n' + output[-2000:])
        print(f'PASS: {wm.group(1)} of Loom\'s waterspout and its notes known played as a player plays them (carried off to the beach and back, calmed by Twisting backwards, '
              f'on to room 15 and a fifth note; the fourth refused, then learned by three drafts used), {wm.group(3)} kept')
        # (From 0348) Loom past the waterspout, where its export is 0348's
        # (loom-v31): a sixth note by Straw into Gold backwards on room 28's
        # straw; a walk into the waterspout's box 2 while it twists carrying
        # Bobbin off, while calm not; room 18's ways on (367, 368) playing
        # Bishop Mandible's and Master Crucible's talk overheard while they are
        # there, leading on after, the furnace's door (371) shown then; through
        # saves and loads.
        gm = re.search(r"selftest Loom past the waterspout: (\d+) of (\d+) played as a player plays them .*?, (\d+) kept through saves and loads; (\d+) failed", output)
        glassCases = 3 if exported_since(worlds, 'loom', 31) and all((worlds/f'loom-{room}.svw').exists() for room in (12, 13, 16, 18, 22, 28)) else 0
        if not gm or gm.group(4) != '0' or gm.group(1) != gm.group(2) or int(gm.group(2)) < glassCases or (glassCases and int(gm.group(3)) < 2):
            raise SystemExit('FAIL: Loom past the waterspout (export Loom again: tools/export_worlds.py)\n' + output[-2000:])
        # (From 0353) Loom's Crystalgard, where its export is 0353's (loom-v32):
        # a draft on room 18's 372 playing the talk to its end, the two gone
        # from its cast there (not the glassmakers of room 17), 367 leading on;
        # its upper hall by room 20's bell, the sphere's vision, Terror heard,
        # its bell down; its lower hall from room 16; through saves and loads.
        cm = re.search(r"selftest Loom's Crystalgard: (\d+) of (\d+) played as a player plays them .*?, (\d+) kept through saves and loads; (\d+) failed", output)
        crystalCases = 2 if exported_since(worlds, 'loom', 32) and all((worlds/f'loom-{room}.svw').exists() for room in (16, 17, 18, 20)) else 0
        if not cm or cm.group(4) != '0' or cm.group(1) != cm.group(2) or int(cm.group(2)) < crystalCases or (crystalCases and int(cm.group(3)) < 2):
            raise SystemExit('FAIL: Loom\'s Crystalgard (export Loom again: tools/export_worlds.py)\n' + output[-2000:])
        # (From 0356) Loom's sphere's visions and glass tower, where its export
        # is 0356's (loom-v33): the sphere's visions in turn by their count;
        # room 22's top from room 17, its chalice told of, filled and emptied;
        # its middle from room 16; the castle's way in (room 43) to room 44,
        # then to 45 once room 47 is come into; through saves and loads.
        tm = re.search(r"selftest Loom's glass tower: (\d+) of (\d+) played as a player plays them .*?, (\d+) kept through saves and loads; (\d+) failed", output)
        towerCases = 3 if exported_since(worlds, 'loom', 33) and all((worlds/f'loom-{room}.svw').exists() for room in (16, 17, 18, 20, 22, 43, 44, 45, 46, 47)) else 0
        if towerCases and exported_since(worlds, 'loom', 56) and (worlds/'loom-31.svw').exists():  # (from 0625 room 31's way across and 525's visions)
            towerCases = 4
        if not tm or tm.group(4) != '0' or tm.group(1) != tm.group(2) or int(tm.group(2)) < towerCases or (towerCases and int(tm.group(3)) < 3):
            raise SystemExit('FAIL: Loom\'s sphere\'s visions or its glass tower (export Loom again: tools/export_worlds.py)\n' + output[-2000:])
        print(f'PASS: {tm.group(1)} of Loom\'s sphere\'s visions and glass tower played as a player plays them, {tm.group(3)} kept')
        # (From 0362) Loom's tower's doors by its level and its workers, where
        # its export is 0362's (loom-v34): room 22 come into directly at its
        # top with its way back, from room 17 its top, from room 16 its middle,
        # each level's doors only; Invisibility on room 16's workers kept,
        # refused again, undone backwards; through saves and loads. From 0366,
        # where its export is 0366's (loom-v35), room 23's shepherds too: out
        # walked left past x 125, back walked right past x 242, Terror on one
        # opening the way to the meadow (room 24) for good; through saves and
        # loads. From 0378, where its export is 0378's (loom-v36), room 20's
        # glassmakers too: no doors, Bobbin dressed as one there while room
        # 16's spell holds, Invisibility backwards on them undoing it and
        # sending him down to room 18; through saves and loads. From 0379,
        # where its export is 0379's (loom-v37), Fleece's cottage (room 25)
        # too: her greeting, story and talk by walks into its boxes, the lamb
        # tapped in turn by six bits at once, room 24's ledge touchable after
        # her story, the door to room 24 ending the visit; through saves and
        # loads. From 0412, where its export is 0412's (loom-v38), the
        # meadow's flock (433) too: Dyeing spun on it once touchable, the
        # dragon taking Bobbin to her lair (room 28); through a save and a
        # load. From 0413, where its export is 0413's (loom-v39), the lair
        # too: its gold turned to straw and back, Terror and Sleep on the
        # dragon with the straw there burning it, she gone, its way out (465)
        # open only then; through saves and loads. From 0414, where its export
        # is 0414's (loom-v40), the dragon asleep kept (come into
        # so, the straw turned then burnt as she snores) and the dark path
        # (465 to room 65, Night Vision there to the woods, room 30, then 465
        # to the woods); through saves and loads. From 0428, where its export
        # is 0428's (loom-v41), the Forge (room 34) and its gate (room 35):
        # Rusty woken by a draft and back in the Forge, met, his talk, Bobbin
        # in his look by Reflection (dressed so), his second tap's vision; the
        # gate's way in to room 36 only so; through saves and loads. From
        # 0429, where its export is 0429's (loom-v42), the halls (room 37):
        # their way back to the gate only in Rusty's look; room 38's straw
        # tapped twice, Rusty killed (global script 87) and back there; the
        # Forge so, his corpse healed; through saves and loads. From 0443,
        # where its export is 0443's (loom-v43), the halls' first walk-in
        # (room 37's box 8, from room 36, on to room 38; their ways on shut
        # until then), the straw spun to gold and back, room 37's 605 by
        # Emptying, the corpse's other drafts; through saves and loads. From
        # 0444, where its export is 0444's (loom-v44), the straw room's door
        # (bit 3459): shut by the walk-in, its way back a line until Opening
        # opens it, Closing shutting it, the pile drawn by it and the gold;
        # Healing spun on the corpse on the way to it before the vision: the
        # vision (global script 98) first, then the healing; through saves
        # and loads.
        # From 0464, where its export is 0464's (loom-v45), the sword on the
        # anvil (room 41, its scene at its end): Twisting and Dulling spun on
        # it, the Bishop's catching Bobbin (global script 90), on to his
        # cathedral (room 43), caged; through saves and loads.
        # From 0481, where its export is 0481's (loom-v46), the cathedral
        # freed: the cage opened, its way on shut until Cob's scene (650's
        # tap, global script 93, bit 3510), then to room 44; there 653 tapped
        # twice, the Bishop's ritual (global script 95), on to room 45; back
        # to room 43 and its way on to room 46; through saves and loads.
        # From 0493, where its export is 0493's (loom-v47), room 46's holes:
        # Closing on 683 refused until it is gone through (tapped twice, to
        # room 26, and back), then sealed; 682 and 685 sealed; 684 tapped
        # twice to the Forge (global script 97) and back, sealed last: bit
        # 220.5 and the seventh note; through saves and loads.
        # From 0522, where its export is 0522's (loom-v48), room 49 through
        # 682: Closing on 682 refused until it is gone through (tapped twice,
        # global script 110, to room 49), 707's scene there (global script
        # 99, bit 220.2), back by 704 and sealed; through a save and a load.
        # From 0523, where its export is 0523's (loom-v49), room 47: 697's
        # vision (global script 100), 703's lines by the holes sealed, its
        # way on (695) shut until bit 220.5; through saves and loads.
        # From 0524, where its export is 0524's (loom-v50), room 50 and the
        # way home: 721 (global script 89, bit 220.3) on to room 7, room 7's
        # 251 back by bit 215.11.
        # From 0620, where its export is 0620's (loom-v51), the sanctuary at
        # the end: room 9 by bit 215.11, 272 tapped twice (global script 101),
        # Silence heard, 273's first stage; through a save and a load.
        lm = re.search(r"selftest Loom's tower and workers: (\d+) of (\d+) played as a player plays them .*?, (\d+) kept through saves and loads; (\d+) failed", output)
        levelCases = 2 if exported_since(worlds, 'loom', 34) and all((worlds/f'loom-{room}.svw').exists() for room in (16, 17, 22)) else 0
        if levelCases and exported_since(worlds, 'loom', 35) and all((worlds/f'loom-{room}.svw').exists() for room in (23, 24)):
            levelCases = 3
        if levelCases == 3 and exported_since(worlds, 'loom', 36) and all((worlds/f'loom-{room}.svw').exists() for room in (18, 20)) and (worlds/'loom-c88.svc').exists():
            levelCases = 4
        if levelCases == 4 and exported_since(worlds, 'loom', 37) and all((worlds/f'loom-{room}.svw').exists() for room in (24, 25)):
            levelCases = 5
        if levelCases == 5 and exported_since(worlds, 'loom', 38) and all((worlds/f'loom-{room}.svw').exists() for room in (24, 28)):
            levelCases = 6
        if levelCases == 6 and exported_since(worlds, 'loom', 39) and all((worlds/f'loom-{room}.svw').exists() for room in (28, 30)):
            levelCases = 7
        if levelCases == 7 and exported_since(worlds, 'loom', 40) and all((worlds/f'loom-{room}.svw').exists() for room in (28, 30)):
            levelCases = 9
        if levelCases == 9 and exported_since(worlds, 'loom', 41) and all((worlds/f'loom-{room}.svw').exists() for room in (34, 35, 36)) and (worlds/'loom-c103.svc').exists():
            levelCases = 10
        if levelCases == 10 and exported_since(worlds, 'loom', 42) and all((worlds/f'loom-{room}.svw').exists() for room in (37, 38)):
            levelCases = 11
        if levelCases == 11 and exported_since(worlds, 'loom', 43) and all((worlds/f'loom-{room}.svw').exists() for room in (36, 37, 38, 41)):
            levelCases = 12
        if levelCases == 12 and exported_since(worlds, 'loom', 44) and all((worlds/f'loom-{room}.svw').exists() for room in (34, 36, 37, 38)):
            levelCases = 14
        if levelCases == 14 and exported_since(worlds, 'loom', 45) and all((worlds/f'loom-{room}.svw').exists() for room in (41, 43)):
            levelCases = 15
        if levelCases == 15 and exported_since(worlds, 'loom', 46) and all((worlds/f'loom-{room}.svw').exists() for room in (43, 44, 45, 46)):
            levelCases = 16
        if levelCases == 16 and exported_since(worlds, 'loom', 47) and all((worlds/f'loom-{room}.svw').exists() for room in (26, 34, 46)):
            levelCases = 17
        if levelCases == 17 and exported_since(worlds, 'loom', 48) and all((worlds/f'loom-{room}.svw').exists() for room in (46, 49)):
            levelCases = 18
        if levelCases == 18 and exported_since(worlds, 'loom', 49) and all((worlds/f'loom-{room}.svw').exists() for room in (47, 50)):
            levelCases = 19
        if levelCases == 19 and exported_since(worlds, 'loom', 50) and all((worlds/f'loom-{room}.svw').exists() for room in (5, 7, 50)):
            levelCases = 20
        if levelCases == 20 and exported_since(worlds, 'loom', 51) and all((worlds/f'loom-{room}.svw').exists() for room in (7, 9)):
            levelCases = 21
        if levelCases == 21 and exported_since(worlds, 'loom', 52) and (worlds/'loom-9.svw').exists():  # (from 0621 the sanctuary's stages)
            levelCases = 22
        if levelCases == 22 and exported_since(worlds, 'loom', 53) and (worlds/'loom-51.svw').exists():  # (from 0622 the eighth note, room 51)
            levelCases = 23
        if levelCases == 23 and exported_since(worlds, 'loom', 54) and (worlds/'loom-66.svw').exists():  # (from 0623 room 51, on to room 66)
            levelCases = 24
        if levelCases == 24 and exported_since(worlds, 'loom', 55):  # (from 0624 the end, Transcendence on 833)
            levelCases = 25
        if levelCases == 25 and exported_since(worlds, 'loom', 57) and all((worlds/f'loom-{room}.svw').exists() for room in (4, 64)):  # (from 0626 the view from room 4)
            levelCases = 26
        if levelCases == 26 and exported_since(worlds, 'loom', 58) and (worlds/'loom-talks.svq').exists() and all((worlds/f'loom-{room}.svw').exists() for room in (46, 47)):  # (from 0627 room 47's first walk-in)
            levelCases = 27
        if levelCases == 27 and exported_since(worlds, 'loom', 59):  # (from 0628a the end's closing scenes recorded; from that export on its file wanted, so one not written fails)
            levelCases = 28
        if not lm or lm.group(4) != '0' or lm.group(1) != lm.group(2) or int(lm.group(2)) < levelCases or (levelCases and int(lm.group(3)) < levelCases):
            raise SystemExit('FAIL: Loom\'s tower\'s doors by its level or its workers (export Loom again: tools/export_worlds.py)\n' + output[-2000:])
        print(f'PASS: {lm.group(1)} of Loom\'s tower\'s doors by its level and its workers played as a player plays them, {lm.group(3)} kept')
        print(f'PASS: {cm.group(1)} of Loom\'s Crystalgard played as a player plays them (a draft on the talk, the two gone; the upper hall, its sphere, Terror heard), {cm.group(3)} kept')
        print(f'PASS: {gm.group(1)} of Loom past the waterspout played as a player plays them (a sixth note; the waterspout\'s walk box; room 18\'s ways on after its talk), {gm.group(3)} kept')
        zp = re.search(r'selftest Zak McKracken given and placed: (\d+) of (\d+) answers .*?; (\d+) living room answered past its first cut-scene; (\d+) of (\d+) of Lou'
                       r'.*?; (\d+) of (\d+) given as its sentence gives(?:; (\d+) of (\d+) of the plane\'s cabin played aboard)?'
                       r'(?:; (\d+) of (\d+) of its stewardess played as its scripts play her; (\d+) of (\d+) of the peanuts given to Seattle\'s squirrel)?'
                       r'(?:; (\d+) of (\d+) of Seattle\'s tree climbed once the squirrel is fed; (\d+) of (\d+) of the blue crystal taken once lit)?'
                       r'(?:; (\d+) of (\d+) of the fire in the tree lighting the way into the crystal\'s chamber)?'
                       r'(?:; (\d+) of (\d+) of the crystals\' map drawn once seen; (\d+) of (\d+) of the yellow crystal travelled by \((\d+) refused\))?'
                       r'(?:; (\d+) of (\d+) of the markings read and drawn)?'
                       r'(?:; (\d+) of (\d+) of the markings\' matches opening their ways)?'
                       r'(?:; (\d+) of (\d+) of its four players switched between)?(?:; (\d+) of (\d+) of Annie joining)?(?:; (\d+) of (\d+) of Stonehenge)?(?:; (\d+) of (\d+) of the shaman charging the crystal)?(?:; (\d+) of (\d+) of the shaman.s other things)?(?:; (\d+) of (\d+) of Stonehenge.s altar)?(?:; (\d+) of (\d+) of the scroll read at the altar)?(?:; (\d+) of (\d+) of the airports. bum and seller)?(?:; (\d+) of (\d+) of Kathmandu.s crystal past its guard)?', output)
        zakv = max([int(m.stem.split('-v', 1)[1]) for m in worlds.glob('zak-v*.svx') if m.stem.split('-v', 1)[1].isdigit()] or [0])
        zak33 = zakv >= 33  # (from 0393 any later export too: 0290's answers stay)
        shop = zakv >= 34 and all((worlds/f'zak-{r}.svw').exists() for r in (1, 5, 7))
        gives = zakv >= 35 and all((worlds/f'zak-{r}.svw').exists() for r in (3, 6))  # (from 0394)
        cabin = zakv >= 36 and (worlds/'zak-11.svw').exists() and any((worlds/f'zak-{r}.svw').exists() for r in range(141, 150))  # (from 0395)
        crew = zakv >= 37 and cabin and (worlds/'zak-2.svw').exists()  # (from 0396)
        fed = zakv >= 37 and (worlds/'zak-12.svw').exists()
        tree = zakv >= 38 and all((worlds/f'zak-{r}.svw').exists() for r in (12, 13))  # (from 0447)
        crystal = zakv >= 38 and (worlds/'zak-129.svw').exists()
        fire = zakv >= 39 and all((worlds/f'zak-{r}.svw').exists() for r in (13, 129))  # (from 0459)
        drawn = zakv >= 40 and all((worlds/f'zak-{r}.svw').exists() for r in (1, 2))  # (from 0460)
        trips = zakv >= 40 and all((worlds/f'zak-{r}.svw').exists() for r in (129, 130, 137, 25, 193, 144, 19, 182))
        if not zp or zp.group(1) != zp.group(2) or (zak33 and (worlds/'zak-1.svw').exists() and zp.group(1) == '0') or \
                (zak33 and (worlds/'zak-2.svw').exists() and zp.group(3) != '1'):
            raise SystemExit('FAIL: Zak\'s CashCard\'s place once given, or its living room\'s answers (export Zak again: tools/export_worlds.py)\n' + output[-2000:])
        if zp.group(4) != zp.group(5) or (shop and zp.group(4) != '7'):
            raise SystemExit('FAIL: Lou\'s Loans (Zak\'s room 7) not sold from as its game sells, with the CashCard only (export Zak again: tools/export_worlds.py)\n' + output[-2000:])
        if zp.group(6) != zp.group(7) or (gives and zp.group(6) != '2'):
            raise SystemExit('FAIL: Zak\'s Give not as its sentence script gives (the bus driver, Annie; export Zak again: tools/export_worlds.py)\n' + output[-2000:])
        if zakv >= 36 and (zp.group(8) is None or zp.group(8) != zp.group(9) or (cabin and zp.group(8) != '1')):  # (from 0395)
            raise SystemExit('FAIL: the plane\'s cabin (Zak\'s room 11) not played aboard as a player plays it (the toilet paper, the flight held, the seat; export Zak again: tools/export_worlds.py)\n' + output[-2000:])
        if zakv >= 37 and (zp.group(10) is None or zp.group(10) != zp.group(11) or zp.group(12) != zp.group(13) or (crew and zp.group(10) != '1') or (fed and zp.group(12) != '1')):  # (from 0396)
            raise SystemExit('FAIL: the plane\'s cabin\'s stewardess (Zak\'s room 11) not played as its scripts play her (the sink, the call, the galley, the cushion, the bins, the tank, the bathroom\'s door, the peanuts), '
                             'or the peanuts not given to Seattle\'s squirrel (export Zak again: tools/export_worlds.py)\n' + output[-2000:])
        if zakv >= 38 and (zp.group(14) is None or zp.group(14) != zp.group(15) or zp.group(16) != zp.group(17) or (tree and zp.group(14) != '1') or (crystal and zp.group(16) != '1')):  # (from 0447)
            raise SystemExit('FAIL: Seattle\'s tree (Zak\'s room 12) not climbed as its game climbs it (the squirrel fed, the bark pried loose), '
                             'or the blue crystal (room 129) not taken as its game takes it (21 used there first; export Zak again: tools/export_worlds.py)\n' + output[-2000:])
        if zakv >= 39 and (zp.group(18) is None or zp.group(18) != zp.group(19) or (fire and zp.group(18) != '1')):  # (from 0459)
            raise SystemExit('FAIL: the fire inside Seattle\'s tree (Zak\'s room 13) not laid and lit as its game lays it, or the way into the crystal\'s chamber '
                             'not shown by its light only (export Zak again: tools/export_worlds.py)\n' + output[-2000:])
        if zakv >= 40 and (zp.group(20) is None or zp.group(20) != zp.group(21) or zp.group(22) != zp.group(23) or (drawn and zp.group(20) != '1') or (trips and (zp.group(22) != '1' or zp.group(24) != '7'))):  # (from 0460, on 0459's)
            raise SystemExit('FAIL: the crystals\' map (Zak\'s global script 61) not drawn as its game draws it (1, 2 once seen), or the yellow crystal (81, global script 60) not travelled by as its game '
                             'travels (charged, a map drawn and carried, Zak only, not from room 19; each place at its thing; export Zak again: tools/export_worlds.py)\n' + output[-2000:])
        marks = zakv >= 41 and all((worlds/f'zak-{r}.svw').exists() for r in (48, 34, 32, 139, 140, 130))  # (from 0475)
        if zakv >= 41:
            svk = worlds/'zak-marks.svk'
            data = svk.read_bytes() if svk.exists() else b''
            if not (worlds/'zak-48.svw').exists():
                raise SystemExit('FAIL: Zak\'s room 48, the markings\' grid, not exported (export Zak again: tools/export_worlds.py)')
            if data[:4] != b'SVK1' or int.from_bytes(data[4:6], 'little') != 33 or len(data) != 6 + 4 * 33 or len({data[6 + 4 * k:10 + 4 * k] for k in range(33)}) < 3:
                raise SystemExit('FAIL: Zak\'s markings\' patterns (zak-marks.svk, global script 48\'s 33) not exported (export Zak again: tools/export_worlds.py)')
            if zp.group(25) is None or zp.group(25) != zp.group(26) or (marks and zp.group(25) != '1'):
                raise SystemExit('FAIL: Zak\'s markings (global scripts 28 and 68, room 48) not read and drawn as its game plays them (export Zak again: tools/export_worlds.py)\n' + output[-2000:])
        matches = zakv >= 42 and all((worlds/f'zak-{r}.svw').exists() for r in (48, 140, 207, 193, 199, 130))  # (from 0495)
        if zakv >= 42 and (zp.group(27) is None or zp.group(27) != zp.group(28) or (matches and zp.group(27) != '1')):
            raise SystemExit('FAIL: Zak\'s markings\' matches (global script 28) not opening their ways as its game opens them (the Sphinx\'s leg\'s entry and walk box, Mars\'s doorways, '
                             'Mexico\'s shard; export Zak again: tools/export_worlds.py)\n' + output[-2000:])
        players = zakv >= 43 and all((worlds/f'zak-{r}.svw').exists() for r in (1, 6, 19, 185))  # (from 0640, provisional number)
        if zakv >= 43 and (zp.group(29) is None or zp.group(29) != zp.group(30) or (players and zp.group(29) != '1')):
            raise SystemExit('FAIL: Zak\'s four players (global scripts 2, 19 and 59) not switched between as its game switches them (offered once Annie has joined, not in room 19; '
                             'each where they were left and with their own box; Give between them; room 6 answering Annie apart; export Zak again: tools/export_worlds.py)\n' + output[-2000:])
        joins = zakv >= 44 and all((worlds/f'zak-{r}.svw').exists() for r in (5, 6))  # (from 0641, provisional number)
        if zakv >= 44 and (zp.group(31) is None or zp.group(31) != zp.group(32) or (joins and zp.group(31) != '1')):
            raise SystemExit('FAIL: Annie not joining as Zak\'s game has her join (room 5\'s door 162 locked till then, its box 14; the mail box 169 used with the blue crystal, '
                             'global script 62 played to its end in room 6; export Zak again: tools/export_worlds.py)\n' + output[-2000:])
        henge = zakv >= 45 and all((worlds/f'zak-{r}.svw').exists() for r in (133, 134))  # (from 0642, provisional number)
        if zakv >= 45 and (zp.group(33) is None or zp.group(33) != zp.group(34) or (henge and zp.group(33) != '1')):
            raise SystemExit('FAIL: Stonehenge not played as Zak\'s game plays it (the sentry given the bottle by Zak and by Annie, the switch 642 touchable after hers; '
                             'the fence 643 cut with the wire cutters only with the power off, its boxes 2 and 3; into room 134 by 644; export Zak again: tools/export_worlds.py)\n' + output[-2000:])
        shaman = zakv >= 46 and all((worlds/f'zak-{r}.svw').exists() for r in (150, 151))  # (from 0643, provisional number)
        if zakv >= 46 and (zp.group(35) is None or zp.group(35) != zp.group(36) or (shaman and zp.group(35) != '1')):
            raise SystemExit('FAIL: the shaman not charging the crystal as Zak\'s game has him (the yellow crystal given before the golf club a line only; the club given, '
                             'global script 70 into room 150 and the club his; the crystal given then, global script 45 charging it; Annie\'s not; export Zak again: tools/export_worlds.py)\n' + output[-2000:])
        # (From 0644 kWorldGivenFroms' things of Zak's, given to people only
        # (the export's `givenOnes`): every answer with one of them a Give to
        # someone; none filed plain where a row of kWorldValueReaders gives it
        # (46 to the sentry, room 133; 81 to the shaman, room 151).)
        if zakv >= 47:
            givenFrom = {45, 46, 55, 56, 81}
            keys = answer_keys(worlds/'zak-things.svo')
            used = sorted(k for k in keys if k[4] in givenFrom and (k[2] != 9 or k[1] < 0x8000))
            plain = sorted(k for k in keys if (k[0], k[1], k[2], k[4]) in ((133, 0x8018, 9, 46), (151, 0x8015, 9, 81)))
            if used or plain:
                raise SystemExit(f'FAIL: Zak\'s things given from their rooms (kWorldGivenFroms) used otherwise than given to someone {used[:6]}, or filed plain where read by a value {plain} '
                                 '(export Zak again: tools/export_worlds.py)')
        if zakv >= 47 and (zp.group(37) is None or zp.group(37) != zp.group(38) or (shaman and zp.group(37) != '1')):  # (from 0644, provisional number)
            raise SystemExit('FAIL: the shaman\'s other things not answered as Zak\'s game answers them (33, 56, 55, 45 and 79 a line each, still carried; the CashCard a line, '
                             'then once the club is his global script 70 again into room 150; export Zak again: tools/export_worlds.py)\n' + output[-2000:])
        # (From 0645 Stonehenge's altar (room 134): each shard put on it
        # filed at both pictures of the other's (kWorldThingPicture + 646 for
        # 33, + 645 for 56); 59 put on it; 646 and 653 picked up, revealed.)
        if zakv >= 48:
            keys = answer_keys(worlds/'zak-things.svo')
            valued = {(r[0], r[1], r[2], r[4], r[5]) for r in valued_answers(worlds/'zak-things.svo', takes=True)}
            want = [(134, 648, 8, 33, 0), (134, 648, 8, 33, 1), (134, 648, 8, 56, 0), (134, 648, 8, 56, 1)]
            short = [w for w in want if w not in valued]
            plainWant = [(134, 648, 8, 59), (134, 646, 3, 0), (134, 653, 3, 0), (134, 645, 3, 0)]
            unfiled = [w for w in plainWant if not any((k[0], k[1], k[2], k[4]) == w for k in keys)]
            if short or unfiled:
                raise SystemExit(f'FAIL: Stonehenge\'s altar\'s answers not filed: valued {short}, plain {unfiled} (export Zak again: tools/export_worlds.py)')
        if zakv >= 48 and (zp.group(39) is None or zp.group(39) != zp.group(40) or (henge and zp.group(39) != '1')):  # (from 0645, provisional number)
            raise SystemExit('FAIL: Stonehenge\'s altar not played as Zak\'s game plays it (each shard shown put on it, picked up back, both shown together; '
                             'the crystal 59 on it, 647 hidden; another thing a line; kept through a save and a load; export Zak again: tools/export_worlds.py)\n' + output[-2000:])
        # (From 0646 the scroll (79) read at Stonehenge's altar (room 134):
        # its row filed carried (from its picture 1) at each of 647's and
        # 653's pictures (worldValueKey: 647 | 653 << 8), and the yellow
        # crystal (81), shown by it, picked up there.)
        if zakv >= 49:
            keys = answer_keys(worlds/'zak-things.svo')
            valued = {(r[0], r[1], r[2], r[3], r[5]) for r in valued_answers(worlds/'zak-things.svo', takes=True)}
            short = [x for x in (0, 1, 256, 257) if (134, 79, 14, 1, x) not in valued]
            if short or (134, 81, 3, 1, 0) not in keys:
                raise SystemExit(f'FAIL: the scroll read at Stonehenge\'s altar not filed at each of 647\'s and 653\'s pictures {short}, or 81 not picked up there (export Zak again: tools/export_worlds.py)')
        if zakv >= 49 and (zp.group(41) is None or zp.group(41) != zp.group(42) or (henge and zp.group(41) != '1')):  # (from 0646, provisional number)
            raise SystemExit('FAIL: the scroll at Stonehenge\'s altar not read as Zak\'s game reads it (by Annie before the crystal 59 a line only; with it, 81 shown and touchable, '
                             '653 hidden, 79 no longer hers; 81 picked up, kept through a save and a load; by Zak a line; export Zak again: tools/export_worlds.py)\n' + output[-2000:])
        # (From 0647 the airports (LFL 8), their Gives watched: the seller
        # (Person+25, room 145) given the cash card (18) giving 45, the bum
        # (Person+23, room 143) given 45 giving 46, each from room 143's list,
        # as the answers of two give to them.)
        if zakv >= 50:
            others = answer_others(worlds/'zak-things.svo')
            short = [k for k, g in (((145, 0x8000 + 25, 9, 0, 18), 45), ((143, 0x8000 + 23, 9, 0, 45), 46)) if (143, g, 256) not in others.get(k, [])]
            if short:
                raise SystemExit(f'FAIL: Zak\'s airports\' seller and bum not given to as its game has them: {short} not giving 45 or 46 (export Zak again: tools/export_worlds.py)')
        if zakv >= 50 and (zp.group(43) is None or zp.group(43) != zp.group(44) or (henge and zp.group(43) != '1')):  # (from 0647, provisional number)
            raise SystemExit('FAIL: Zak\'s airports\' bum and seller not given to as its game has them (the card given to the seller in room 145: 45 carried, the card still; '
                             '45 given to the bum in room 143: 46 carried; kept through a save and a load; export Zak again: tools/export_worlds.py)\n' + output[-2000:])
        # (From 0648, provisional number: Kathmandu (room 17). 49 used with
        # 359 leaves 359's state bit 4 (0x7400 + 359) at 1; 59's Pick up at 0
        # files the guard's lines only, its catch cut (not gone to room 18, no
        # value left), and at 1 is played past the guard.)
        if zakv >= 51:
            past = 0x7400 + 359
            rows = [r for r in valued_answers(worlds/'zak-things.svo', takes=True) if r[0] == 17]
            sets = [r for r in rows if r[1] == 359 and r[2] == 8 and r[4] == 49 and r[5] == 0]
            caught = [r for r in rows if r[1] == 59 and r[2] == 3 and r[5] == 0]
            past59 = [r for r in rows if r[1] == 59 and r[2] == 3 and r[5] == 1]
            short = ([] if sets and all(r[7].get(past) == 1 for r in sets) else ['359 used with 49: its state bit 4 not left at 1']) + \
                    ([] if caught and all(not r[6] and not r[7] and r[10] >= 1 for r in caught) else ['59 picked up at 0: not its lines only (gone, a value left, or no line)']) + \
                    ([] if past59 and all(not r[10] for r in past59) else ['59 picked up at 1: not played past the guard'])
            if short:
                raise SystemExit(f'FAIL: Zak\'s Kathmandu not as its game has it: {short} (export Zak again: tools/export_worlds.py)')
        if zakv >= 51 and (zp.group(45) is None or zp.group(45) != zp.group(46) or (henge and zp.group(45) != '1')):  # (from 0648, provisional number)
            raise SystemExit('FAIL: Zak\'s Kathmandu not had past its guard as its game has it (59 picked up as the guard watches: a line, not carried; '
                             '49 used with 359: the way past kept; 59 picked up then: carried; kept through a save and a load; export Zak again: tools/export_worlds.py)\n' + output[-2000:])
        print(f'PASS: {zp.group(1)} of Zak\'s answers of two giving a thing they leave a picture of its own where it lay, so when entered again and read back; '
              f'{zp.group(3)} living room answered past its first cut-scene; {zp.group(4)} of Lou\'s Loans played as a player buys (six things with the CashCard only, '
              f'the tool kit opened, the bobby pin sign cut); {zp.group(6)} of Zak\'s Give as its sentence gives (the bus driver, Annie)' +
              (f'; {zp.group(8)} of the plane\'s cabin played aboard (the toilet paper, the flight held, the seat)' if zp.group(8) is not None else '') +
              (f'; {zp.group(10)} of its stewardess played as its scripts play her (the sink, the call, the galley, the cushion and the lighter, the bins and the tank, '
               f'the bathroom\'s door, the peanuts); {zp.group(12)} of the peanuts given to Seattle\'s squirrel' if zp.group(10) is not None else '') +
              (f'; {zp.group(14)} of Seattle\'s tree climbed once the squirrel is fed; {zp.group(16)} of the blue crystal taken once lit' if zp.group(14) is not None else '') +
              (f'; {zp.group(18)} of the fire in the tree lighting the way into the crystal\'s chamber' if zp.group(18) is not None else '') +
              (f'; {zp.group(20)} of the crystals\' map drawn (1, 2 once seen); {zp.group(22)} of the yellow crystal travelled by, {zp.group(24)} refused' if zp.group(20) is not None else '') +
              (f'; {zp.group(25)} of the markings read and drawn (33 patterns exported)' if zp.group(25) is not None else '') +
              (f'; {zp.group(27)} of the markings\' matches opening their ways' if zp.group(27) is not None else '') +
              (f'; {zp.group(29)} of its four players switched between' if zp.group(29) is not None else '') +
              (f'; {zp.group(31)} of Annie joining' if zp.group(31) is not None else '') +
              (f'; {zp.group(33)} of Stonehenge' if zp.group(33) is not None else '') +
              (f'; {zp.group(35)} of the shaman charging the crystal' if zp.group(35) is not None else '') +
              (f'; {zp.group(37)} of the shaman\'s other things' if zp.group(37) is not None else '') +
              (f'; {zp.group(39)} of Stonehenge\'s altar' if zp.group(39) is not None else '') +
              (f'; {zp.group(41)} of the scroll read at the altar' if zp.group(41) is not None else '') +
              (f'; {zp.group(43)} of the airports\' bum and seller' if zp.group(43) is not None else '') +
              (f'; {zp.group(45)} of Kathmandu\'s crystal past its guard' if zp.group(45) is not None else ''))
        # (From 0281) A thing its game starts untouchable that an answer makes
        # touchable (one thing, or a thing carried used on one): the answer
        # played as a player plays it, then each answer of the thing from the
        # picture it is left in, as recorded; those its export plays from 0281
        # (Monkey Island's room 41, 378; Monkey Island 2's room 12, 106; The
        # Curse of Monkey Island's room 69, 1164; ...) with answers wherever
        # their game's export is of this version. And a thing an answer
        # gives: carried, its place as its game leaves it (the answer's own
        # picture for it, else as its own pick up leaves it), not drawn where
        # it lay (Monkey Island 2's map piece, room 48; Fate of Atlantis's
        # tube, room 73).
        rv = re.search(r'selftest revealed: (\d+) things .*?\((\d+) with answers .*?, (\d+) with none.*?then (\d+) of (\d+) of their answers as recorded '
                       r'\((\d+) not playable here, (\d+) inside another shut\); (\d+) of (\d+) its exports play from 0281 so; (\d+) failed', output)
        ga = re.search(r'selftest given away: (\d+) answers .*?\((\d+) setting its picture.*?played so: (\d+) carried.*?; (\d+) not playable.*?; (\d+) failed', output)
        if not rv or rv.group(10) != '0' or rv.group(4) != rv.group(5) or rv.group(8) != rv.group(9) or \
                ((worlds/'monkey-v32.svx').exists() and (worlds/'monkey-41.svw').exists() and int(rv.group(8)) == 0):
            raise SystemExit('FAIL: things an answer reveals\n' + output[-2000:])
        if not ga or ga.group(5) != '0' or int(ga.group(3)) + int(ga.group(4)) != int(ga.group(1)) or \
                ((worlds/'monkey2-48.svw').exists() and (worlds/'monkey2-v33.svx').exists() and int(ga.group(3)) == 0):
            raise SystemExit('FAIL: things an answer gives, drawn where they lay\n' + output[-2000:])
        print(f'PASS: {rv.group(1)} things their games start untouchable made touchable by an answer, the answer played: {rv.group(4)} of {rv.group(5)} of their '
              f'answers as recorded ({rv.group(3)} with none of their own); {rv.group(8)} of {rv.group(9)} its exports play from 0281 so; '
              f'{ga.group(3)} of {ga.group(1)} answers giving a thing: carried, its place as its game leaves it ({ga.group(4)} not playable here)')
        # (From 0283) An answer that takes the one played to another place of
        # its game, as its export records it (Day of the Tentacle's room 23,
        # its open door 164 used: room 21), played as a player plays it: its
        # first line said where it began, then there once its lines are said,
        # standing where its game leaves them, the one following brought
        # along, the arrow back where no door leads back; kept through a save
        # and a load; let go by another way taken first. Each one whose places
        # are installed; Day of the Tentacle's once its export is of this
        # version (tentacle-v32).
        gs = re.search(r'selftest goes: (\d+) of (\d+) answers .*?, (\d+) let go by another way taken first; (\d+) of (\d+) its export records from 0283 so; '
                       r'(\d+) not playable here; (\d+) failed', re.sub(r"; \d+ a clock's end, played by its own selftest \(from 0634\)", '', output))
        # (From 0634 a timed check's starter's answers, a clock's end, are told
        # apart and left to Full Throttle's Corley Motors' own cases, where
        # they are summed with what else is left to it, above.)
        if not gs or gs.group(7) != '0' or int(gs.group(1)) + int(gs.group(6)) != int(gs.group(2)) or gs.group(3) != gs.group(1) or gs.group(4) != gs.group(5) or \
                ((worlds/'tentacle-v32.svx').exists() and (worlds/'tentacle-23.svw').exists() and (worlds/'tentacle-21.svw').exists() and (gs.group(1) == '0' or gs.group(5) == '0')):
            raise SystemExit('FAIL: an answer taking the one played to another place\n' + output[-2000:])
        print(f'PASS: {gs.group(1)} of {gs.group(2)} answers taking the one played to another place of their game: there once said, where their game leaves them, '
              f'those following along, kept through a save and a load, let go by another way taken first ({gs.group(6)} not playable here)')
        # (From 0202) The mansion's: a verb chosen on the way to a door, the walk goes on through it.
        w = re.search(r'(\d+) doors gone through with a verb chosen on the way', output)
        if (worlds/'maniac-ui.svi').exists() and (not w or w.group(1) != '1'):
            raise SystemExit('FAIL: a verb chosen on the way to a door\n' + output[-2000:])
        # (From 0203) The mansion's padlocked door: both padlocks unlocked with
        # the key from the pit, opened, gone through (tools/test_mansion_locks.py
        # checks the original does so).
        pl = re.search(r'(\d+) padlocked doors opened', output)
        if (worlds/'maniac-4.svw').exists() and (worlds/'maniac-31.svw').exists() and (not pl or pl.group(1) != '1'):
            raise SystemExit('FAIL: the padlocked door\n' + output[-2000:])
        # (Full Throttle's coin: each a file of its own kind, each held, lit and let go.)
        coins = len([f for f in worlds.glob('*-ui.svi') if f.stat().st_size and gzip.decompress(f.read_bytes())[:4] == b'SVI3'])
        held = int(re.search(r'(\d+) coins', output).group(1))
        if held != coins:
            raise SystemExit(f'FAIL: {held} coins held of {coins} exported')
        if coins:
            print(f'PASS: {coins} coin held over a thing, each part lit, let go off them; its box from a right click')
        # (Loom's distaff: each its own kind of file, its drafts spun.)
        distaffs = len([f for f in worlds.glob('*-ui.svi') if f.stat().st_size and gzip.decompress(f.read_bytes())[:4] == b'SVI4'])
        spun = int(re.search(r'(\d+) distaffs', output).group(1))
        if spun != distaffs:
            raise SystemExit(f'FAIL: {spun} distaffs played of {distaffs} exported')
        if distaffs:
            print(f'PASS: {distaffs} distaff: each note lit; its drafts spun (Opening forwards and backwards); notes that are no draft do nothing')
        # (From 0271 Loom's things as its game's scripts answer its controls:
        # every record through the distaff, the self-test's own checks.)
        lr = re.search(r'selftest Loom: (\d+) of (\d+) records of (\d+) things .*?(\d+) taps, (\d+) second taps, (\d+) drafts \((\d+) backwards\) through its distaff', output)
        if lr and int(lr.group(2)):
            print(f'PASS: Loom: {lr.group(1)} of {lr.group(2)} records of {lr.group(3)} things through its own controls ({lr.group(4)} taps, {lr.group(5)} second taps, '
                  f'{lr.group(6)} drafts, {lr.group(7)} of them backwards)')
        # (From 0271 a draft spun on the way to a thing just tapped spins
        # nothing there; its tap's answer is given on arriving, not lost.)
        kept = re.search(r'selftest Loom: .*?; (\d+) drafts spun on the way to a thing tapped', output)
        if kept and int(kept.group(1)):
            print(f'PASS: Loom: {kept.group(1)} draft spun on the way to a thing tapped, its tap\'s answer kept')
        # (The mansion's lights: each off, the place dark, kept; on again.)
        lights = re.search(r'(\d+) lights off and (\d+) on again \((\d+) flashlight, (\d+) pool, (\d+) links\)', output)
        if (worlds/'maniac-1.svw').exists() and (not lights or int(lights.group(1)) < 5 or lights.group(1) != lights.group(2) or lights.group(3) != '1' or lights.group(4) != '1' or lights.group(5) != '4'):
            raise SystemExit('FAIL: the mansion\'s lights\n' + output[-2000:])
        # (From 0195: the circuit breakers off, where the mansion's own room
        # scripts leave it dark then, dark; on again, lit.)
        power = re.search(r'the main power off in (\d+) places and on again', output)
        if (worlds/'maniac-1.svw').exists() and (not power or int(power.group(1)) < 25):
            raise SystemExit('FAIL: the mansion\'s main power\n' + output[-2000:])
        if power and int(power.group(1)):
            print(f'PASS: the mansion\'s main power: the fuse box opened, the circuit breakers off, {power.group(1)} places dark as its own scripts leave them (a lamp turned on there dark still), the rest lit; on again, all lit')
        if lights and int(lights.group(1)):
            print(f'PASS: the mansion\'s lights: {lights.group(1)} turned off (the place dark, everyone in grey; again so on coming back, only there; kept) and on again; the flashlight lighting a window where the tap was; the water valve draining and filling the pool, its ladder down only when drained; the gargoyle opening the hall\'s secret door (no handle; shut, going nowhere, nor with a tour paused; shut behind on the stairs down); the mailbox and the desk opened and closed; the shower curtain drawn aside and back as one (pushed, it won\'t budge), the sink and the tap as the game; the garden gate moving as one')
        # (From 0170: Use, a thing carried, a thing here: two things, in each
        # game with the panel under the scene.)
        pairs = re.search(r'selftest pairs: (\d+) games used a thing carried with a thing here; (\d+) of the mansion\'s own as its scripts answer \((\d+) not tried; (\d+) as found\); (\d+) gave one to someone', output)
        if not pairs or int(pairs.group(1)) < 5 or ((worlds/'maniac-1.svw').exists() and (int(pairs.group(2)) < 95 or pairs.group(4) != '3')) or int(pairs.group(5)) < 1:
            raise SystemExit('FAIL: two things (Use, a thing carried, a thing here; the mansion\'s own)\n' + output[-2000:])
        # (From 0207) Someone in front of what is behind them: looked at, them;
        # a coin let go where it opened, unmoved, nothing done; Loom's draft
        # after a stray note spun still.
        lp = re.search(r'gave one to someone \((\d+) looked at them, not what is behind\)', output)
        ui = re.search(r'selftest interface: (\d+) coins let go unmoved where they opened, nothing done; (\d+) drafts spun after a stray note', output)
        if not lp or lp.group(1) != pairs.group(5) or not ui or ui.group(1) != str(coins) or ui.group(2) != str(distaffs):
            raise SystemExit('FAIL: someone in front, a coin let go unmoved, a draft after a stray note\n' + output[-2000:])
        print(f'PASS: someone in front looked at, them ({lp.group(1)}); {ui.group(1)} coins let go unmoved where they opened, nothing done (a part lit only once the finger moves); {ui.group(2)} Loom drafts spun after a stray note')
        print(f'PASS: two things: in {pairs.group(1)} games Use, a thing carried ("Use it with", the verb still lit), then a thing here (walked to, the plain answer); a tap on the floor lets go; {pairs.group(2)} of the mansion\'s own answers (Use, Unlock, Fix with a thing carried) as its scripts give them ({pairs.group(3)} not tried); as found, from the picture the place shows: the paint remover on the blotch, the trunk\'s key, the coin box\'s key ({pairs.group(4)}); given to someone here, walked up to, they answer ({pairs.group(5)} games)')
        # (From 0155: the mansion's things as their own scripts answer, from
        # its things file: every use replayed as a player does it; from 0161
        # read, picked up and fixed too, some taken.)
        effects = re.search(r"selftest effects: (\d+) as the mansion's own scripts answer \((\d+) away, (\d+) taken, (\d+) read carried, (\d+) left to the plain rules; (\d+) inside others; (\d+) taken whose pictures are the same\)", output)
        # (From 0203 the garage's two (room 16, their export's pictures the
        # same) are taken as their game gives them; from export version 23
        # their pictures leave out the garage door over them: none the same.)
        # (From 0204 nearer what the mansion gives: 849 answered, 74 away, 63
        # to the plain rules when pinned. From 0274, its export version 42,
        # 16 of those silent picked up give a thing: away now, as their things
        # start hidden (the quarters of room 18, the demo tape, the hamster);
        # each played by the given check below. From 0278, its export version
        # 43, those that hand a verb on to another thing (a thing lying there
        # picked up first among them) are the hand-off check's, below: counted
        # with these.)
        handed = re.search(r"selftest handed: (\d+) of (\d+) records of one thing of the mansion's handing a verb on to another as its sentence script runs it next, as those verbs "
                           r"used there by a player \((\d+) away, (\d+) doing nothing there either; (\d+) of the effects' records\); the tape in (\d+) of 3 decks turning it on and off, "
                           r"its line the deck's with the tape in \((\d+) from across the place\), (\d+) of 2 refused taken out while on; the Victrola (\d+) played and stopped by its record, refused taken off while it plays; "
                           r"the radio (\d+) picked up and its batteries given opened where it lies, not again; the package (\d+) picked up and its stamps given pulled at the front door, "
                           r"refused pulled or opened again carried, (\d+) its stamps picked off first; (\d+) of 2 carried answered as their scripts", output)
        handedEffects = int(handed.group(5)) if handed else 0
        if (worlds/'maniac-1.svw').exists() and (not effects or int(effects.group(1)) + handedEffects < 840 or int(effects.group(2)) > 96 or int(effects.group(3)) < 35 or int(effects.group(4)) < 3
                                                 or int(effects.group(5)) > 70 or effects.group(6) != '4'
                                                 or ((worlds/'maniac-16.svw').exists() and effects.group(7) != '0')):
            raise SystemExit('FAIL: the mansion\'s things as their own scripts answer (export the mansion again: tools/export_worlds.py)\n' + output[-2000:])
        # (From 0240) The wall safe behind the painting (room 9): Open on it
        # shows its keypad (room 43, a close-up, exported with the mansion's
        # places, no place itself); the code its own start chose, tapped key by
        # key, opens it, the envelope inside taken; a wrong code closes the
        # keypad with its line, the safe shut (its records not tried as plain
        # answers: shown as the close-up).
        safe = re.search(r'selftest close-ups: (\d+) records shown as close-ups; the wall safe: (\d+) opened with its code key by key on its keypad, '
                         r'the envelope inside taken, shut again; (\d+) not opened with a wrong code, the keypad closed, its line said; '
                         r"(\d+) left by a menu's choice, unanswered", output)
        # (From 0248 the TV's Turn on (room 17) shows its film: a record too.)
        film = (worlds/'maniac-40.svw').exists() and (worlds/'maniac-40.svw').stat().st_size > 0
        # (From 0263 the lab's switch too, from the mansion's export version
        # 39: three more records shown as its films.)
        mansion = max([int(f.stem.split('-v')[1]) for f in worlds.glob('maniac-v*.svx')] or [0])
        closeups = (2 if film else 1) + (3 if mansion >= 39 else 0)
        if (worlds/'maniac-9.svw').exists() and (worlds/'maniac-43.svw').exists() and (worlds/'maniac-43.svw').stat().st_size and \
                (not safe or safe.group(1) != str(closeups) or safe.group(2) != '1' or safe.group(3) != '1' or safe.group(4) != '1'):
            raise SystemExit('FAIL: the wall safe and its keypad (export the mansion again: tools/export_worlds.py)\n' + output[-2000:])
        if safe and safe.group(2) == '1':
            print('PASS: the wall safe behind the painting: Open shows its keypad (the close-up, nobody there, kept as the room it was opened from); '
                  'the code its own start chose, tapped key by key, opens it back where they stood, the envelope inside taken; Use and a wrong code: '
                  'the keypad closes, its line said, the safe still shut; a menu\'s choice there leaves it unanswered')
        # (From 0252) The safe's room not shown again as the code's last key
        # is pressed (the one played's file not read then): over once all the
        # same, the safe open, somewhere else as a launch starts (not tried
        # again at each key tapped).
        safe_fell = re.search(r"left by a menu's choice, unanswered; (\d+) over once where the place it was shown from could not be shown again \(elsewhere, open\)", output)
        if safe and safe.group(2) == '1' and (not safe_fell or safe_fell.group(1) != '1'):
            raise SystemExit('FAIL: the wall safe\'s keypad not over once where its room could not be shown again\n' + output[-2000:])
        if safe_fell and safe_fell.group(1) == '1':
            print('PASS: the wall safe\'s keypad over once where its room cannot be shown again as the last key is pressed: elsewhere, the safe open')
        # (From 0242) The telescope (room 28): Use shows its view (room 34, or
        # 35 at its left end; a close-up, no place), what it is turned to as
        # the export recorded each turn both ways the painting can be, for the
        # game's own time; its buttons turn it a coin at a time (none paid:
        # its own line), and turned to where the painting moved shows the
        # code's part, its things as the start that chose the safe's code
        # marked them; a tap leaves it, everyone back where they stood. A
        # custom character chosen, or the Shuttle Bug boarded from the Worlds
        # menu, while it is shown: left first.
        scope = re.search(r'selftest telescope: (\d+) of (\d+) views shown as recorded \(nobody there, kept as where it was used from, gone after their time, everyone back\); '
                          r'(\d+) pressed unpaid as its own script answers, (\d+) turned towards the code\'s view a coin at a time \((\d+) coins used up\), (\d+) at its end; '
                          r"(\d+) showed the code's part with its things as recorded \((\d+) marked\), left by a tap, everyone back \((\d+) following\); "
                          r'left for (\d+) custom character chosen there, (\d+) Shuttle Bug boarded from the Worlds menu', output)
        if (worlds/'maniac-28.svw').exists() and (worlds/'maniac-34.svw').exists() and (worlds/'maniac-34.svw').stat().st_size and \
                (not scope or scope.group(1) != scope.group(2) or int(scope.group(2)) < 6 or scope.group(3) != '1' or int(scope.group(4)) < 1
                 or int(scope.group(5)) < int(scope.group(4)) or scope.group(7) != '1' or scope.group(9) != '1' or scope.group(10) != '1' or scope.group(11) != '1'):
            raise SystemExit('FAIL: the telescope and its view (export the mansion again: tools/export_worlds.py)\n' + output[-2000:])
        if scope and scope.group(7) == '1':
            print(f'PASS: the telescope: Use shows its view (a close-up, nobody there, kept as the room it was used from), {scope.group(1)} turns and paintings '
                  f'as the export recorded them, for the game\'s own time, everyone back; its buttons turned it {scope.group(4)} steps a coin at a time '
                  f'(unpaid, its own line), to the code\'s part with the painting moved, its things as that start marked them ({scope.group(8)} drawn); '
                  'a tap leaves it; a custom character chosen and the Shuttle Bug boarded from the Worlds menu there leave it first')
        # (From 0252) Its room not shown again as a tap or its time ends the
        # view (the one played's file not read then): over once all the same,
        # somewhere else as a launch starts.
        scope_fell = re.search(r'Shuttle Bug boarded from the Worlds menu; (\d+) over once where the place it was shown from could not be shown again \(elsewhere\)', output)
        if scope and scope.group(7) == '1' and (not scope_fell or scope_fell.group(1) != '2'):
            raise SystemExit('FAIL: the telescope\'s view not over once where its room could not be shown again\n' + output[-2000:])
        if scope_fell and scope_fell.group(1) == '2':
            print('PASS: the telescope\'s view over once where its room cannot be shown again, by a tap and by its time: elsewhere')
        # (From 0248) The TV (room 17) and the typewriter (room 27): with the
        # main power off, Turn on says its line, no film; Turn off as its
        # script answers; with it on, its film (room 40, a close-up: the TV on
        # in the place first, then the one there in their place and colour,
        # nobody else in view, every line and picture on its tick as the
        # export recorded them), back where they stood, the TV off, the mark
        # left for the one played only; a menu's choice leaves it unwatched, a
        # tap skips to its end, marked. The typewriter with the envelope:
        # refused unwatched, typed once watched (then already so), refused
        # for another unwatched; the mailbox shut as before, open and the
        # envelope read as they answer without and with the address; the
        # marks kept through a save and reload, an older state (none) read.
        tv = re.search(r"selftest TV: (\d+) said its line with the main power off \(no film\), (\d+) turned off as its own script answers; (\d+) played its film as recorded "
                       r"\((\d+) of (\d+) events on their ticks, (\d+) lines said, the one there in their place and colour, nobody else in view, kept as where it was turned on from, back where they stood\), "
                       r"(\d+) marked for the one played only; (\d+) left unwatched by a menu's choice, (\d+) skipped by a tap and marked; the typewriter: (\d+) refused unwatched, (\d+) typed the address "
                       r"once watched \((\d+) already addressed, (\d+) for another who watched\); the mailbox: (\d+) shut as before, open (\d+) without the address, (\d+) with it; the envelope read: (\d+) blank, (\d+) addressed; "
                       r"(\d+) marks kept through a save and reload \((\d+) older states read with none\)", output)
        if film and all((worlds/f'maniac-{r}.svw').exists() for r in (1, 9, 17, 27)) and \
                (not tv or tv.group(1, 2, 3) != ('1', '1', '1') or int(tv.group(5)) < 4 or tv.group(4) != tv.group(5) or int(tv.group(6)) < 2 or tv.group(7) != '1'
                 or tv.group(8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18) != ('1',) * 11 or tv.group(19) != '3' or tv.group(20) != '1'):
            raise SystemExit('FAIL: the TV, its film and the typewriter (export the mansion again: tools/export_worlds.py)\n' + output[-2000:])
        if tv and tv.group(3) == '1':
            print(f'PASS: the TV: with the main power off its line, no film; Turn off as its script answers; with it on, its film (a close-up: the TV on first, '
                  f'then the one there in their place and colour, {tv.group(4)} lines and pictures each on its tick as recorded, {tv.group(6)} lines), back where they stood, the mark '
                  'left for the one who watched only; a menu\'s choice leaves it unwatched, a tap skips it, marked; the typewriter with the envelope refuses '
                  'until the kid watched, then types the address once; the mailbox and the envelope answer without and with it; the marks kept through a '
                  'save and reload, an older state read')
        # (From 0250) The rest of the envelope's way to the mailbox, from
        # afresh: each answer refusing before what its script wants, as
        # recorded (the empty jar in the microwave, the tap off, the contents
        # unopened, the stamps unsteamed, the mailbox with nothing in the
        # envelope); the jar filled at the running tap, it and the envelope in
        # the microwave (touchable only open), steamed open turned on (not
        # with the envelope alone), both taken out again; opened carried (the
        # quarter given, not torn), the manuscript put in, addressed after the
        # TV; the package at the front door its time after the stairs (not a
        # tick before, never twice), its stamps given opened, stamped; posted
        # (read addressed; taken back before its time: nothing then), not due
        # with the flag down, the mailbox open or a mark missing, due on
        # leaving it shut with the flag up, kept through a save and reload,
        # collected its time after leaving (waiting while at the front door),
        # nothing after it; torn open, refused by the contents, the stamps and
        # the microwave; an older state (marks, no timed events) read, damaged
        # timed events let go; a film whose place cannot be shown again as it
        # ends over once, elsewhere, marked (from a review of 0248).
        mail = re.search(r"selftest mail: (\d+) refused before what their scripts want, as recorded \(the empty jar, the tap off, the contents unopened, the stamps unsteamed, "
                         r"the mailbox with nothing in the envelope\); the kitchen: (\d+) jar filled at the running tap, (\d+) put in the microwave with the envelope, (\d+) steamed open \((\d+) not with "
                         r"the envelope alone\), (\d+) taken out again; (\d+) opened carried \(the quarter given, not torn\), (\d+) manuscript put in, (\d+) addressed after the TV; (\d+) package at the front "
                         r"door (\d+) ticks after the stairs \(not before; (\d+) stamps given by it\), (\d+) stamped; (\d+) posted \((\d+) read addressed, (\d+) taken back with no pickup\), (\d+) not due with the "
                         r"flag down, the mailbox open or a mark missing, (\d+) due on leaving the mailbox shut with its flag up; (\d+) kept through a save and reload, (\d+) collected (\d+) ticks after leaving \((\d+) "
                         r"waited while at the front door\), (\d+) nothing after it; (\d+) torn open \(the contents, the stamps and the microwave refusing it\); (\d+) older states read \(marks, no "
                         r"timed events\), (\d+) with damaged timed events read without them; (\d+) film over once where its place could not be shown again \(elsewhere, marked\)", output)
        if film and all((worlds/f'maniac-{r}.svw').exists() for r in (1, 2, 7, 9, 12, 17, 22, 27, 36, 38)) and \
                (not mail or mail.group(1) != '5' or mail.group(3) != '2' or mail.group(11) != '18300' or mail.group(21) != '7200'
                 or any(mail.group(k) != '1' for k in (2, 4, 5, 6, 7, 8, 9, 10, 12, 13, 14, 15, 16, 17, 18, 19, 20, 22, 23, 24, 25, 26, 27))):
            raise SystemExit('FAIL: the envelope\'s way to the mailbox and its pickup (export the mansion again: tools/export_worlds.py)\n' + output[-2000:])
        if mail and mail.group(14) == '1':
            print('PASS: the envelope\'s way to the mailbox: each answer refusing before what its script wants, then as recorded: the jar filled at the running tap, '
                  'it and the envelope put in the microwave and steamed open (not with the envelope alone), taken out again; opened carried (the quarter given, not '
                  'torn), the manuscript put in, addressed after the TV; the package at the front door its time after the stairs, its stamps, stamped; posted (read '
                  'addressed; taken back, no pickup; not due with the flag down, the mailbox open or a mark missing), due on leaving, kept through a save and reload, collected '
                  f'{mail.group(21)} ticks after leaving (waiting while at the front door), nothing after it; torn open, refused; older and damaged states read; '
                  'a film whose place cannot be shown again over once, elsewhere')
        # (From 0257) The radio in the hidden room and the Meteor Police, from
        # afresh: the old radio opened, its tube refused to another kid (as
        # recorded) and taken by Bernard; the socket refusing another kid and
        # taking the tube from Bernard (in its place, touchable); the radio
        # refusing to turn on without the tube (as recorded), nothing with the
        # main power off, on, off (its lines off and used off); the wanted
        # poster read with the number its keypad wants; on, Use: the keypad, a
        # wrong number calling nothing, the right one calling the Meteor
        # Police: their film (room 32) as recorded, back where they stood; at
        # their time (as the export measured it) with the dungeon shut nothing,
        # called again (the film skipped by a tap), kept through a save and
        # reload; with its doors open the badge left there (taken), never
        # called again after (from 0263 used on, its line, no keypad, as its
        # script answers once they took the meteor); the tube taken out again
        # (the radio off). As the wall safe's keypad (0252): where it was used
        # from not shown again as the last key is pressed, over once, someone
        # else played, called.
        radio = re.search(r"selftest radio: the tube (\d+) refused to another kid, (\d+) taken by Bernard; the socket (\d+) refused to another kid, (\d+) the tube put in by Bernard; "
                          r"the radio (\d+) refused on without the tube, (\d+) nothing with the main power off, (\d+) on, (\d+) off \(its lines off and used off\); (\d+) poster read with the "
                          r"keypad's number; (\d+) keypad shown on, (\d+) wrong number calling nothing, (\d+) right number calling the Meteor Police \((\d+) film played as recorded, (\d+) "
                          r"events, back where they stood\); their time (\d+) ticks: (\d+) with the dungeon shut \(nothing, called again\), (\d+) kept through a save and reload, (\d+) with its "
                          r"doors open \(the badge left, taken\), (\d+) not called again after \(its line, no keypad\); (\d+) tube taken out again \(the radio off\); (\d+) keypad over once where its place "
                          r"could not be shown again \(someone else played, called\)", output)
        if all((worlds/f'maniac-{r}.svw').exists() and (worlds/f'maniac-{r}.svw').stat().st_size > 0 for r in (3, 4, 21, 32, 43)) and \
                (not radio or any(radio.group(k) != '1' for k in list(range(1, 14)) + list(range(16, 22))) or int(radio.group(14)) < 1 or int(radio.group(15)) < 18000):
            raise SystemExit('FAIL: the radio and the Meteor Police (export the mansion again: tools/export_worlds.py)\n' + output[-2000:])
        if radio and radio.group(12) == '1':
            print('PASS: the radio: its tube taken from the old radio and put in its socket only by Bernard (refused to another kid as recorded); on only with the tube in '
                  'and the main power on, off, its lines; the wanted poster\'s number the keypad\'s; on, its keypad: a wrong number calls nothing, the right one the Meteor '
                  f'Police: their film as recorded ({radio.group(14)} events), back where they stood; {radio.group(15)} ticks later with the dungeon shut nothing, called again, '
                  'kept through a save and reload; with its doors open the badge left there, taken; not called again after (its line, no keypad); the tube taken out again, the radio off; '
                  'where it was used from not shown again, the keypad over once, called all the same')
        # (From 0263) The Meteor Police taking the meteor and the ending it
        # opens, from afresh: before (no call, or their time with the dungeon
        # shut) the Purple Meteor in the lab (room 51) and its thing there, the
        # radio's keypad its answer used on, the lab's switch turned off as its
        # own script answers; at their time with both doors open the meteor
        # taken (kept through a save and reload): the lab without the Purple
        # Meteor (nobody bringing it in, but played), its thing untouchable,
        # the radio's line instead of its keypad, Dr Fred's lab (room 30) and
        # the front door (room 1) places still; then the switch turned off:
        # Dr Fred's film (his lab), then the ending's (the front door) at once,
        # each as recorded, back where they stood, not again; each skipped by a
        # tap; Dr Fred's film's place not shown again as it ends, over once.
        # (From 0264) The ending's film left before its end (another played,
        # the app stopped meanwhile): the switch still on, both films again.
        # (From 0266) Before, the switch Dr Fred's other film (the meteor still
        # there), nothing following; turned off first (kept through a save and
        # reload); the ending seen once for good, kept (the state's "SVS7"):
        # never again, from off or on; an older state (SVS6) read with none
        # seen. (From 0268) The switch's script runs only from on, as the
        # original's: from off nothing, before they took the meteor or after
        # (turned off first, the ending's way through it gone); on again, its
        # film again.
        ending = re.search(r"selftest ending: (\d+) before the Meteor Police took the meteor \(the Purple Meteor in the lab, its thing there, the radio's keypad its answer, the switch "
                           r"Dr Fred's other film \((\d+) events\), back where they stood, nothing following, nothing from off, again from on\); (\d+) turned off first, kept through a "
                           r"save and reload, then once they took the meteor nothing from off, on again Dr Fred's film and the ending's, seen kept through a save and reload, never again; "
                           r"(\d+) taken at their time with the "
                           r"dungeon's doors open \(not with them shut\), kept through a save and reload; (\d+) lab without the Purple Meteor after \(its thing untouchable, the radio's line "
                           r"instead of its keypad, Dr Fred's lab and the front door places still\); the switch: (\d+) played Dr Fred's film \((\d+) events\) then the ending's at once "
                           r"\((\d+) events\), back where they stood, not again \(from off or on, through a save and reload\); (\d+) an older state \(SVS6\) read with none seen, damaged "
                           r"ones let go; (\d+) skipped by a tap, the ending following; (\d+) over once where the place it was shown from could not be shown again; (\d+) the ending's left "
                           r"before its end, the switch still on \(Dr Fred's film again\)", output)
        if all((worlds/f'maniac-{r}.svw').exists() and (worlds/f'maniac-{r}.svw').stat().st_size > 0 for r in (1, 4, 21, 30, 51)) and \
                (not ending or any(ending.group(k) != '1' for k in (1, 3, 4, 5, 6, 9, 10, 11, 12)) or any(int(ending.group(k)) < 1 for k in (2, 7, 8))):
            raise SystemExit('FAIL: the Meteor Police taking the meteor, and the ending through the lab\'s switch (export the mansion again: tools/export_worlds.py)\n' + output[-2000:])
        if ending and ending.group(6) == '1':
            print('PASS: the Meteor Police take the meteor only with both dungeon doors open at their time, kept through a save and reload: the lab without the Purple Meteor '
                  '(nobody bringing it in), its thing untouchable, the radio\'s line instead of its keypad; then the lab\'s switch plays Dr Fred\'s film '
                  f'({ending.group(7)} events) and the ending\'s at once ({ending.group(8)} events), back where they stood, never again (seen once, kept); each skipped by a tap; '
                  'Dr Fred\'s film over once where the place it was shown from could not be shown again; the ending\'s left before its end, the switch still on, '
                  f'both films again; before, the switch Dr Fred\'s other film ({ending.group(2)} events), nothing from off (as the original\'s script); turned off first, '
                  'nothing from off once they took the meteor; an older state read with none seen')
        # (From 0274) What one thing's answer gives the kid, as the mansion's
        # own scripts give it (its export version 42 records it): each such
        # record played, the thing given carried; the cassette taken back out
        # of each of the three decks (not lost), the record taken off the
        # Victrola the one put on, the package's stamps pulled off, the radio's
        # batteries given once it is picked up and opened carried. Each verb
        # of a pair a thing does not answer while it answers the other
        # (open and close, on and off, push and pull): nothing changed, as its
        # game; the lab's switch turned on, from on and off: nothing.
        given = re.search(r"selftest given: (\d+) of (\d+) records of one thing of the mansion's giving another as its own scripts give it, each carried \((\d+) in a picture its game "
                          r"never has it touchable in\); the cassette taken back out of (\d+) of 3 decks, not lost; the record taken off the Victrola (\d+) of 2 as the one put on; "
                          r"the package's stamps (\d+) pulled off; the radio's batteries (\d+) given opened carried; (\d+) of (\d+) verbs a thing does not answer of its pair "
                          r"\((\d+) things away\) as its game, nothing changed; "
                          r"the lab's switch turned on (\d+), from on and off, nothing", output)
        if mansion >= 42 and (worlds/'maniac-1.svw').exists():
            exported = lambda *rooms: all((worlds/f'maniac-{r}.svw').exists() and (worlds/f'maniac-{r}.svw').stat().st_size > 0 for r in rooms)
            if not given or int(given.group(2)) < 20 or int(given.group(1)) + int(given.group(3)) != int(given.group(2)) or \
                    (exported(3, 5, 17, 20) and given.group(4) != '3') or (exported(17, 20) and given.group(5) != '2') or (exported(1) and given.group(6) != '1') or \
                    (exported(2) and given.group(7) != '1') or int(given.group(9)) < 20 or int(given.group(8)) + int(given.group(10)) != int(given.group(9)) or \
                    (exported(30, 51) and given.group(11) != '1'):
                raise SystemExit('FAIL: what one thing\'s answer gives as the mansion\'s own scripts give it, or a verb a thing does not answer (export the mansion again: tools/export_worlds.py)\n' + output[-2000:])
            print(f"PASS: {given.group(1)} of {given.group(2)} answers of one mansion thing giving another, each carried ({given.group(3)} in a picture never touchable); the cassette back out of "
                  f"{given.group(4)} decks, not lost; the record off the Victrola the one put on ({given.group(5)} of 2); the package's stamps pulled off; the radio's batteries opened "
                  f"carried; {given.group(8)} of {given.group(9)} verbs a thing does not answer of its pair nothing changed ({given.group(10)} away); the lab's switch turned on: nothing")
        # (From 0278) What an answer hands on to another thing, as the
        # mansion's sentence script runs it next (its export version 43
        # records it): every such record played as those verbs used there by
        # a player; the tape in each deck turning it on and off (its line the
        # deck's with the tape in), taken out refused while on (but room
        # 20's); the record on the Victrola playing and stopped, refused taken
        # off while it plays; the radio opened where it lies picked up, its
        # batteries given, not again; the package pulled at the front door
        # picked up, its stamps given, refused again, and with them picked off
        # first; the film and the chainsaw carried answered as their scripts.
        if mansion >= 43 and (worlds/'maniac-1.svw').exists():
            there = lambda *rooms: all((worlds/f'maniac-{r}.svw').exists() and (worlds/f'maniac-{r}.svw').stat().st_size > 0 for r in rooms)
            if not handed or int(handed.group(2)) < 40 or int(handed.group(1)) + int(handed.group(3)) != int(handed.group(2)) or int(handed.group(4)) > 4 or \
                    int(handed.group(5)) < int(handed.group(1)) or (there(3, 5, 17, 20) and (handed.group(6) != '3' or handed.group(7) != '1' or handed.group(8) != '2')) or \
                    (there(17, 20) and handed.group(9) != '1') or (there(1, 2) and (handed.group(10) != '1' or handed.group(11) != '1' or handed.group(12) != '1')) or \
                    (there(1, 2, 7) and handed.group(13) != '2'):
                raise SystemExit('FAIL: what an answer hands on to another thing, or what the mansion\'s scripts read of what was done (export the mansion again: tools/export_worlds.py)\n' + output[-2000:])
            print(f"PASS: {handed.group(1)} of {handed.group(2)} answers of the mansion's handing a verb on to another as its sentence script runs it, as those verbs used there ({handed.group(3)} away, "
                  f"{handed.group(4)} doing nothing there either); the tape in {handed.group(6)} decks turning it on and off (from across the place too), {handed.group(8)} refused taken out while on; the Victrola played and "
                  f"stopped by its record, its record refused while it plays; the radio picked up opened where it lies, its batteries not given again; the package picked up pulled, its stamps "
                  f"not given again ({handed.group(12)} picked off first); {handed.group(13)} carried answered as their scripts")
            # (From 0278) What the package and the radio keep inside them:
            # opened again where they gave it, not given again; a state kept
            # before 0278 (the stamps and the batteries shown taken out by
            # the pick-up then, neither given) read back: given once; with
            # the envelope stamped, the package refusing still.
            inside = re.search(r"selftest inside: (\d+) of 2 opened again where they gave what they keep inside \(the radio nothing, the package its refusal\); a state kept before 0278: "
                               r"(\d+) the package's stamps and the radio's batteries given once, (\d+) the package refusing with the envelope stamped", output)
            if there(1, 2) and (not inside or inside.group(1) != '2' or inside.group(2) != '1' or inside.group(3) != '1'):
                raise SystemExit('FAIL: what the package or the radio keeps inside it given again, or not given from a state kept before 0278\n' + output[-2000:])
            if inside:
                print(f"PASS: the radio and the package opened again where they gave what they keep inside, nothing given again ({inside.group(1)} of 2); a state kept before 0278 "
                      f"read back: the stamps and the batteries given once ({inside.group(2)}), the package refusing with the envelope stamped ({inside.group(3)})")
        # (From 0282) What the mansion's cassette records and which record is
        # on the Victrola, kept (its export version 44's things file, "SVOB",
        # records the answers that read or leave them and what the scripts
        # they start do later): record 32 recorded in either order and played
        # in the living room, the vase, the windows and the chandelier broken
        # in their time, the key in it picked up and unlocking the dungeon's
        # door, the deck and the Victrola stopping on their own; the old record
        # breaking nothing and never stopping itself; a blank cassette's line;
        # turned off in time, nothing broken; on again, from the start; the
        # main power off; room 9's light pulled as its place's lights are; a
        # state kept before 0282 with its record on read so. Saved and loaded
        # between steps.
        if mansion >= 44 and (worlds/'maniac-1.svw').exists():
            there = lambda *rooms: all((worlds/f'maniac-{r}.svw').exists() and (worlds/f'maniac-{r}.svw').stat().st_size > 0 for r in rooms)
            recorded = re.search(r"selftest recorded: (\d+) of 2 chains of record 32 recorded .*?\((\d+) of 2 unlocking the dungeon's door\).*?; (\d+) the old record recorded and played.*?; "
                                 r"(\d+) a blank cassette's line in two decks; (\d+) turned off in time, nothing broken, (\d+) turned on again from the start; (\d+) the main power off.*?; "
                                 r"(\d+) of 2 room 9's light pulled off and on as it is; (\d+) a state kept before 0282 read with its record on", output)
            if there(3, 4, 5, 8, 9, 17, 20) and (not recorded or recorded.groups() != ('2', '2', '1', '1', '1', '1', '1', '2', '1')):
                raise SystemExit('FAIL: what the mansion\'s cassette recorded, the record on the Victrola, or what playing them breaks, not as its scripts (export the mansion again: tools/export_worlds.py)\n' + output[-2000:])
            if recorded:
                print(f"PASS: record 32 recorded on the cassette ({recorded.group(1)} of 2 orders) and played: the vase, the living room's windows and chandelier broken in their time, the key "
                      f"in it picked up unlocking the dungeon's door ({recorded.group(2)}), the deck and the Victrola stopping on their own; the old record breaking nothing, never stopping; "
                      f"a blank cassette's line; turned off in time, nothing broken; on again from the start; the main power off; room 9's light pulled as its lights are "
                      f"({recorded.group(8)} of 2); a state kept before 0282 read with its record on; saved and loaded between steps")
        # (From 0282) The tape played again once the old rusty key is
        # carried: the key not drawn under the chandelier again; a record put
        # on the Victrola while one is on refused, as its script refuses it
        # (the mansion's export version 45 records the refusal), the first
        # given back taken off.
        if mansion >= 44 and (worlds/'maniac-1.svw').exists():
            there = lambda *rooms: all((worlds/f'maniac-{r}.svw').exists() and (worlds/f'maniac-{r}.svw').stat().st_size > 0 for r in rooms)
            again = re.search(r"selftest recorded again: (\d+) the tape played again once the old rusty key is carried, the key not drawn where it lay; (\d+) of (\d+) a record put on "
                              r"the Victrola while one is on refused, the first given back taken off", output)
            if there(3, 4, 5, 8, 9, 17, 20) and (not again or again.group(1) != '1' or again.group(2) != again.group(3) or (mansion >= 45 and again.group(3) != '1')):
                raise SystemExit('FAIL: the key drawn again once carried, or a second record put on the Victrola not refused (export the mansion again: tools/export_worlds.py)\n' + output[-2000:])
            if again:
                print(f"PASS: the tape played again once the key is carried, the key not drawn where it lay ({again.group(1)}); a second record put on the Victrola refused, "
                      f"the first given back ({again.group(2)} of {again.group(3)})")
        # (From 0286) The mansion's music, as a player has it (its export
        # version 47's things file, "SVOC"): the piano answering anyone but Syd
        # or Razor with their line, recorded by each of them with the recorder
        # on, with the Victrola on turning it off first; the Green Tentacle
        # hearing its tape on his stereo (his lines, his demo tape shown, the
        # cassette kept), the demo tape given back as the cassette, refused by
        # the recorder and by him; three tapes given to him; the stereo with
        # him away only playing; a tape put in the stereo while on played; the
        # demo tape mailed, its reply due, waiting at the front door, a contract
        # for him read and given to him; the piano's tape's reply read and given
        # to the Purple Meteor (no ending); a blank tape's reply nothing; the
        # chandelier falling with the one played under it and away. Saved and
        # loaded between steps.
        if mansion >= 47 and (worlds/'maniac-1.svw').exists():
            there = lambda *rooms: all((worlds/f'maniac-{r}.svw').exists() and (worlds/f'maniac-{r}.svw').stat().st_size > 0 for r in rooms)
            music = re.search(r"selftest music: the piano (\d+) answered with their line for someone not Syd or Razor, (\d+) of 2 recorded by Syd and Razor \(157 at 50\) and kept, (\d+) with "
                              r"the Victrola on turned off first; the Green Tentacle (\d+) hearing its tape on his stereo .*?, (\d+) refused by the recorder and by him; (\d+) of 3 tapes given "
                              r"to him .*?; (\d+) the stereo with him away only playing; (\d+) a tape put in the stereo while on played .*?; the demo tape (\d+) put in the envelope, .*?, (\d+) a "
                              r"contract for him read and given to him; (\d+) the piano's tape's reply .*?; (\d+) a blank tape's reply nothing; (\d+) of 2 the chandelier falling", output)
            if there(1, 2, 3, 4, 5, 8, 9, 17, 20, 51) and (not music or music.groups() != ('1', '2', '1', '1', '1', '3', '1', '1', '1', '1', '1', '1', '2')):
                raise SystemExit('FAIL: the mansion\'s music not as its scripts (the piano, the Green Tentacle, his demo tape, the cassette mailed and its reply, the chandelier\'s line; '
                                 'export the mansion again: tools/export_worlds.py)\n' + output[-2000:])
            if music:
                print("PASS: the mansion's music as its scripts: the piano (anyone else's line; recorded by Syd and by Razor; the Victrola turned off first), the Green Tentacle hearing "
                      "its tape (his lines, his demo tape, the cassette kept), three tapes given to him, the stereo with him away, a tape put in the stereo while on played, "
                      "the demo tape mailed (its reply, a contract for him read and given), the piano's tape's reply given to the Purple Meteor (no ending), a blank tape's "
                      "reply nothing, the chandelier's line under it and not away; saved and loaded between steps")
        # (From 0286) The original's endings (its script 63), each its main way
        # as a player has it from afresh, as far as this engine plays it: the
        # Meteor Police's reached (the radio's tube by Bernard, the radio on, its
        # call, the key down the drained pool and the dungeon's outer door; from
        # 0287 the arcade's wires fixed in the dark, Dr Fred's high score seen,
        # the inner door's code; the meteor taken; from 0287 the badge given to
        # the Purple Tentacle and the lab's door by its card key, walked through;
        # the switch's films, the ending seen); the book contract's as far as
        # its reply (the manuscript retyped by Wendy not kept: none posted
        # back); the Edsel's as far as the meteor in the lab (from 0287 walked
        # up: the Green Tentacle's friend saved from the Purple Tentacle, the
        # code, the card key; refused: Dr Fred's cut-scene's value not kept).
        # From 0288 (the mansion's export version 50) the other two end to end
        # too, saved and loaded between steps: the book contract's (the
        # manuscript retyped by Bernard then Wendy and read, posted, the
        # publisher's reply a book contract read and taken, the way up with the
        # contract sending the Purple Tentacle away, given to the Purple Meteor:
        # cut short and kept, then his film and the ending's seen, the contract
        # used up, not again) and the Edsel's (the way up as from 0287, the
        # meteor refused, Dr Fred's other film, the meteor picked up, the yellow
        # key and the trunk, the launch's films and the ending seen, not again).
        if mansion >= 50 and (worlds/'maniac-1.svw').exists():
            there = lambda *rooms: all((worlds/f'maniac-{r}.svw').exists() and (worlds/f'maniac-{r}.svw').stat().st_size > 0 for r in rooms)
            endings = re.search(r"selftest endings: the Meteor Police's (\d+) reached \((\d+) of 11 steps.*?; the book contract's (\d+) reached \((\d+) of 7 steps.*?; "
                                r"the Edsel's (\d+) reached \((\d+) of 11 steps", output)
            if there(1, 2, 3, 4, 6, 7, 8, 9, 15, 16, 18, 20, 21, 22, 26, 27, 29, 30, 31, 39, 42, 46, 48, 51) and (not endings or endings.groups() != ('1', '11', '1', '7', '1', '11')):
                raise SystemExit('FAIL: the endings not reached as a player plays them (the Meteor Police\'s, the book contract\'s and the Edsel\'s, each up through the inner '
                                 'door\'s code, past the Purple Tentacle and the lab\'s door; export the mansion again: tools/export_worlds.py)\n' + output[-2000:])
            if endings and endings.groups() == ('1', '11', '1', '7', '1', '11'):
                print("PASS: the endings as a player plays them from afresh, saved and loaded between steps: the Meteor Police's (the radio's tube, its call, the pool's key, the "
                      "dungeon's doors, the wires, the high score, the inner door's code, the meteor taken, the badge to the Purple Tentacle, the card key, the switch's films, "
                      "the ending seen); the book contract's (the manuscript retyped by Wendy, posted, the publisher's reply read and taken, the Purple Tentacle sent away by it, "
                      "given to the Purple Meteor: his film and the ending's, the contract used up); the Edsel's (the way up, Dr Fred's other film, the meteor picked up, the key "
                      "and the trunk, the launch's films and the ending); none again once seen")
        # (From 0291, a review of 0288) With everyone out the Purple Meteor in
        # the lab while the meteor lies there (sent elsewhere by the wanderers,
        # met nowhere else; the book contract's film given there), neither there
        # nor elsewhere once it is taken; the Green Tentacle given the book
        # contract or the kid's own refusing it, kept (his own taken); a state
        # of before 0288 with the lab's switch off letting the meteor be taken.
        if mansion >= 50 and (worlds/'maniac-1.svw').exists():
            there = lambda *rooms: all((worlds/f'maniac-{r}.svw').exists() and (worlds/f'maniac-{r}.svw').stat().st_size > 0 for r in rooms)
            more = re.search(r"selftest endings more: (\d+) the Purple Meteor in the lab .*?; (\d+) the Green Tentacle given the book contract .*?; (\d+) a state of before 0288", output)
            if there(1, 2, 3, 4, 6, 7, 8, 9, 15, 16, 18, 20, 21, 22, 26, 27, 29, 30, 31, 39, 42, 46, 48, 51) and (not more or more.groups() != ('1',) * 3):
                raise SystemExit('FAIL: the endings\' ways not kept open (the Purple Meteor in the lab with everyone out, the book contract kept from the Green Tentacle, '
                                 'the meteor let be taken in a state of before 0288 with the lab\'s switch off)\n' + output[-2000:])
            if more and more.groups() == ('1',) * 3:
                print("PASS: the endings' ways kept open: with everyone out the Purple Meteor in the lab while the meteor lies there (met nowhere else; the book contract's film "
                      "given there; gone once it is taken); the Green Tentacle refusing the book contract and the kid's own, kept; a state of before 0288 with the lab's switch "
                      "off letting the meteor be taken")
        # (From 0392) Each of the three endings walked as a player walks it,
        # from the front yard: no place come to but through the mansion's
        # doors, no thing carried but picked up where it lies or given by what
        # it is used on, every code tapped on its keypad, the package, the mail,
        # Dr Fred and the Meteor Police waited for (the paint blotch's door to
        # the arcade's wires, the dungeon's outer door before its inner one);
        # twice, the second with everyone out, as a launch has them: the Green
        # Tentacle at home (kWorldCastHomes) for the piano's tape on his stereo
        # (before, hardly ever there: the Edsel's way lost). A step stuck is
        # named.
        if mansion >= 51 and (worlds/'maniac-1.svw').exists():
            there = lambda *rooms: all((worlds/f'maniac-{r}.svw').exists() and (worlds/f'maniac-{r}.svw').stat().st_size > 0 for r in rooms)
            walked = re.findall(r"selftest endings walked( with everyone out)?: the Meteor Police's (\d+) \((\d+) of 9 steps[^)]*\), the book contract's (\d+) \((\d+) of 5 "
                                r"steps[^)]*\), the Edsel's (\d+) \((\d+) of 8 steps", output)
            want = [(out, '1', '9', '1', '5', '1', '8') for out in ('', ' with everyone out')]
            if there(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 26, 27, 29, 30, 31, 36, 38, 42, 46, 48, 51) and walked != want:
                stuck = re.findall(r"selftest endings walked[^:]*:.*", output)
                raise SystemExit('FAIL: the endings not reached walked as a player walks them (through the mansion\'s doors, things picked up where they lie; with '
                                 'everyone out the Green Tentacle at home)\n' + '\n'.join(stuck) + '\n' + output[-2000:])
            if walked == want:
                print("PASS: the three endings walked as a player walks them from the front yard, through the mansion's doors, things picked up where they lie, codes "
                      "tapped, the mail and the Meteor Police waited for; with everyone out too, the Green Tentacle at home for the piano's tape")
        # (From 0461) The Edsel as the original launches it (its export version
        # 52): with its trunk open, the trunk shut first, then the launch; with
        # no meteor in the trunk, the sky's film alone, the one played put in
        # room 52 (152 kept), no ending, and the ways into the garage from the
        # pool deck and the lab there from then on. The quarter in Meteor Mess
        # used up is in the lab line's checks.
        if mansion >= 52 and (worlds/'maniac-1.svw').exists():
            there = lambda *rooms: all((worlds/f'maniac-{r}.svw').exists() and (worlds/f'maniac-{r}.svw').stat().st_size > 0 for r in rooms)
            edsel = re.search(r"selftest edsel: launched with its trunk open (\d+) \(.*?\); launched empty (\d+) \((\d+) of 5 steps", output)
            if there(2, 6, 16, 20, 46, 51, 52) and (not edsel or edsel.groups() != ('1', '1', '5')):
                raise SystemExit('FAIL: the Edsel not launched as the original launches it (its trunk shut first; empty: the sky alone, room 52, the ways into '
                                 'the garage there)\n' + '\n'.join(re.findall(r"selftest edsel:.*", output)) + '\n' + output[-2000:])
            if edsel and edsel.groups() == ('1', '1', '5'):
                print("PASS: the Edsel launched as the original launches it: its open trunk shut first; with no meteor in it the sky's film alone, the one played in "
                      "room 52 with 152 kept and no ending, the ways into the garage from the pool deck and the lab there")
        # (From 0467) The Green Tentacle barring room 12's way up (its export
        # version 53) till he is fed (the food one at a time, or the wax fruit
        # at once) and then given a drink, as his scripts 51, 103, 104 and 161
        # have it; at home after; the walked endings feed him first.
        if mansion >= 53 and (worlds/'maniac-1.svw').exists():
            there = lambda *rooms: all((worlds/f'maniac-{r}.svw').exists() and (worlds/f'maniac-{r}.svw').stat().st_size > 0 for r in rooms)
            green = re.search(r"selftest green tentacle: room 12's way up barred till he is fed (\d+) \((\d+) of 6 steps", output)
            if there(7, 12, 14, 20, 36, 38) and (not green or green.groups() != ('1', '6')):
                raise SystemExit('FAIL: the Green Tentacle not barring room 12\'s way up till fed and given a drink\n' +
                                 '\n'.join(re.findall(r"selftest green tentacle:.*|sandbox verbs: maniac:.*", output)) + '\n' + output[-2000:])
            if green and green.groups() == ('1', '6'):
                print("PASS: the Green Tentacle barring room 12's way up till fed (the food counted, the wax fruit at once) and given a drink, then at home")
            # (From 0467 too) The arcade's other machines taking the quarter
            # once its wires are fixed (script 28), else script 64's line.
            arcade = re.search(r"selftest arcade: (\d+) of 5 other machines", output)
            if there(9, 15, 18) and (not arcade or arcade.group(1) != '5'):
                raise SystemExit('FAIL: the arcade\'s other machines not taking the quarter once its wires are fixed\n' + '\n'.join(re.findall(r"selftest arcade:.*", output)))
            if arcade and arcade.group(1) == '5':
                print("PASS: the arcade's other machines taking the quarter once its wires are fixed, before it their line and the quarter kept")
        # (From 0492) The glass jar given to the Green Tentacle as a drink (its
        # export version 54), as its own Give and his script 104 have it (an
        # empty one not given; one of water drunk, the jar kept), and his
        # lines at his post in room 12 as its script 51 has them (by 98, and
        # Bernard's own), recorded: the things file's answers of the jar by 98
        # and its water, and of door 457 walked to (need his costume, by 98;
        # Bernard's kids' need), each one line.
        if mansion >= 54 and (worlds/'maniac-1.svw').exists():
            there = lambda *rooms: all((worlds/f'maniac-{r}.svw').exists() and (worlds/f'maniac-{r}.svw').stat().st_size > 0 for r in rooms)
            if there(12, 20, 36):
                answers = valued_answers(worlds/'maniac-things.svo', takes=True)
                posts = {(need, value): lines for room, obj, kind, frm, with_, value, goes, leaves, taken, need, lines in answers if room == 12 and obj == 457 and kind == 1}
                jar = {value: leaves for room, obj, kind, frm, with_, value, goes, leaves, taken, need, lines in answers if room == 20 and obj == 0x8000 + 14 and kind == GIVE and with_ == 132}
                want = {(0x8000 + 14, v): 1 for v in range(8)}
                want[(0x4000 + (1 << 5), 0)] = 1
                fed = jar.get(7 | 0x80 << 8, {})
                wrong = len(jar) != 16 or fed.get(99) != 1 or fed.get(166) != 0 or jar.get(0x80 << 8, {}).get(166) != 0 or 99 in jar.get(0x80 << 8, {}) or \
                    any(jar[v] for v in jar if not v & 0x8000)
                if mansion >= 55:
                    # (From 0532 by 98 and by what the jar holds, 166 kept, its
                    # second value in the key's high byte: 8 by 5 answers; any
                    # of 1 to 4 drunk (166 left at 0), 99 at 1 too at 98 = 7;
                    # an empty one given nothing.)
                    held = [v for v in jar if v >> 8]
                    wrong = len(jar) != 40 or len(held) != 32 or any(v >> 8 > 4 for v in jar) or any(jar[v].get(166) != 0 for v in held) or \
                        any((jar[v].get(99) == 1) != (v & 0xFF == 7) for v in held) or any(jar[v] for v in jar if not v >> 8)
                if posts != want or wrong:
                    raise SystemExit(f'FAIL: the Green Tentacle\'s lines at his post or the glass jar given to him not recorded as room 12\'s script 51 and his script 104 have them '
                                     f'(posts {sorted(posts.items())}, jar {sorted(jar.items())})')
            jars = re.search(r"selftest green jar: the glass jar given as a drink (\d+) \((\d+) of 5 steps", output)
            lines = re.search(r"selftest green lines: his own lines at his post (\d+) ", output)
            if there(7, 12, 14, 20, 36, 38) and (not jars or jars.groups() != ('1', '5') or not lines or lines.group(1) != '1'):
                raise SystemExit('FAIL: the glass jar not given to the Green Tentacle as a drink, or his lines at his post not his script\'s\n' +
                                 '\n'.join(re.findall(r"selftest green (?:jar|lines):.*|sandbox verbs: maniac:.*", output)) + '\n' + output[-2000:])
            if jars and jars.groups() == ('1', '5') and lines and lines.group(1) == '1':
                print("PASS: the glass jar given to the Green Tentacle as a drink (empty, not given; of water, drunk and kept), and his lines at his post as room 12's script 51 has them")
            # (From 0532) The jar's, the sponge's and the darkroom tray's
            # contents (166, 168 and 171 kept; the mansion's export version
            # 55), as their scripts keep them, recorded: filled at the
            # kitchen's running tap (1), at the pool (2), the sponge with
            # developer (3); the sponge soaking up the jar; the tray with the
            # jar and with the sponge, every pair of what each holds (5 by 5),
            # swapped as room 23's 391 has it (empty, it takes theirs; else
            # the jar, empty, takes its, and both full, its line, nothing
            # moved; the sponge soaks it up whatever it holds); the
            # microwave turned on with the jar alone heating developer (4);
            # and the self-test's line.
            if mansion >= 55 and there(6, 7, 23, 24, 29):
                answers = valued_answers(worlds/'maniac-things.svo', takes=True)
                by = lambda room, obj, kind, with_: {(frm, value): (leaves, lines) for r, o, k, frm, w, value, goes, leaves, taken, need, lines in answers if (r, o, k, w) == (room, obj, kind, with_)}
                problems = []
                for (room, obj, with_, var, fill) in ((7, 88, 132, 166, 1), (7, 88, 123, 168, 1), (24, 253, 132, 166, 1), (24, 253, 123, 168, 1), (6, 139, 132, 166, 2), (6, 139, 123, 168, 2), (29, 65, 123, 168, 3)):
                    got = by(room, obj, USE, with_)
                    if not any(leaves.get(var) == fill for leaves, lines in got.values()):
                        problems.append(f'{room}/{obj} with {with_}: no {var} at {fill} ({sorted(got.items())})')
                for with_, var in ((132, 166), (123, 168)):
                    got = by(23, 391, USE, with_)
                    for tray in range(5):
                        for held in range(5):
                            want = {171: held, var: 0} if not tray and held else {var: tray, 171: 0} if tray and (not held or with_ == 123) else {}
                            if tray and held == tray:
                                want.pop(var, None)
                            rows = [got.get((frm, tray | held << 8)) for frm in (0, 1)]
                            if not any(rows) or any(r and (r[0] != want or (tray and held and with_ == 132 and not r[1])) for r in rows):
                                problems.append(f'tray {tray} with {with_} at {held}: {rows}, want {want}')
                soak = by(24, 123, USE, 132)
                if sorted(soak) != [(0, v) for v in range(5)] or any(soak[(0, v)][0] != ({168: v, 166: 0} if v else {}) for v in range(5)):
                    problems.append(f'the sponge with the jar: {sorted(soak.items())}')
                heat = by(7, 85, TURN_ON, 0)
                heated = {value: leaves for (frm, value), (leaves, lines) in heat.items()}
                if heated.get(3, {}).get(166) != 4 or any(heated[v].get(166) for v in heated if v != 3):
                    problems.append(f'the microwave turned on with the jar: {sorted(heat.items())}')
                if problems:
                    raise SystemExit('FAIL: the jar\'s, the sponge\'s or the darkroom tray\'s contents not recorded as their scripts keep them:\n' + '\n'.join(problems))
                contents = re.search(r"selftest jar contents: (\d+) \((\d+) of 8 steps", output)
                if not contents or contents.groups() != ('1', '8'):
                    raise SystemExit('FAIL: the jar\'s, the sponge\'s or the tray\'s contents not kept as their scripts keep them in the new engine\n' +
                                     '\n'.join(re.findall(r"selftest jar contents:.*|sandbox verbs: maniac:.*", output)) + '\n' + output[-2000:])
                print('PASS: the jar\'s, the sponge\'s and the darkroom tray\'s contents as their scripts keep them (filled, soaked up, the tray\'s 25 pairs each swapped, heated), kept in the new engine')
            # (From 0533) The man-eating plant (export version 56): its Use
            # and its Give with the jar and the sponge, every pair of what they
            # hold and how grown it is (174: 0, 1, 2, 255), as room 27's 304
            # has it (the pool's water grows it 2 or 1, past 2 at 2;
            # developer kills it, 255; what they hold emptied either way);
            # the Pepsi drunk (193 at 1); and the self-test's line.
            if mansion >= 56 and there(6, 7, 27, 28):
                answers = valued_answers(worlds/'maniac-things.svo', takes=True)
                by = lambda room, obj, kind, with_: {(frm, value): (leaves, goes, lines) for r, o, k, frm, w, value, goes, leaves, taken, need, lines in answers if (r, o, k, w) == (room, obj, kind, with_)}
                problems = []
                for obj, kind in ((304, USE), (0x8000 + 19, GIVE)):
                    for with_, var, step in ((132, 166, 2), (123, 168, 1)):
                        got = by(27, obj, kind, with_)
                        for grown in (0, 1, 2, 255):
                            for held in range(5):
                                after = 255 if held == 3 else min(2, (grown + step) % 65536) if held == 2 and grown != 255 else 2 if held == 2 else grown
                                want = ({var: 0} if held in (2, 3) else {}) | ({174: after} if after != grown else {})
                                rows = [got.get((frm, held | grown << 8)) for frm in (0, 1)]
                                if not any(rows) or any(r and r[0] != want for r in rows):
                                    problems.append(f'plant {obj} {kind} with {with_}: 174 {grown}, {var} {held}: {rows}, want {want}')
                    pepsi = by(27, obj, kind, 93)
                    if sorted(v for f, v in pepsi) != sorted([0, 1, 2, 255] * len({f for f, v in pepsi})) or any(r[0].get(193) != 1 for r in pepsi.values()):
                        problems.append(f'the Pepsi {obj} {kind}: {sorted(pepsi.items())}')
                if problems:
                    raise SystemExit('FAIL: the man-eating plant not recorded as room 27\'s 304 and its script 54 have it:\n' + '\n'.join(problems))
                plant = re.search(r"selftest plant: (\d+) \((\d+) of 6 steps", output)
                if not plant or plant.groups() != ('1', '6'):
                    raise SystemExit('FAIL: the man-eating plant not grown, given the Pepsi or climbed in the new engine as its scripts keep it\n' +
                                     '\n'.join(re.findall(r"selftest plant:.*|sandbox verbs: maniac:.*", output)) + '\n' + output[-2000:])
                print('PASS: the man-eating plant grown by what the jar and the sponge hold (every pair), given the Pepsi, climbed and back down as its scripts keep it')
            # (From 0534) The film (export version 57): the darkroom's tray
            # used with it, every pair of what the tray holds (171: 0 to 4)
            # and what the film is (155: 0 to 3), as script 77 has it (171 at
            # 3 or 4: ruined, 2, if exposed or the developer heated, else
            # developed, 3; less, the kid's line, nothing); given to Weird Ed:
            # below 2 refused, his line; else his, 93 at 1; and the
            # self-test's line.
            if mansion >= 57 and there(1, 23, 26, 31):
                answers = valued_answers(worlds/'maniac-things.svo', takes=True)
                by = lambda room, obj, kind, with_: {(frm, value): (leaves, goes, lines) for r, o, k, frm, w, value, goes, leaves, taken, need, lines in answers if (r, o, k, w) == (room, obj, kind, with_)}
                problems = []
                got = by(23, 391, USE, 56)
                for tray in range(5):
                    for was in range(4):
                        after = was if tray < 3 else 2 if was == 1 or tray == 4 else 3
                        want = {155: after} if after != was else {}
                        rows = [got.get((frm, tray | was << 8)) for frm in (0, 1)]
                        if not any(rows) or any(r and (r[0] != want or not r[2]) for r in rows):
                            problems.append(f'the tray at {tray} with the film at {was}: {rows}, want {want}')
                ed = by(26, 0x8000 + 11, GIVE, 56)
                if sorted(v for f, v in ed) != [0, 1, 2, 3] or any(ed[(f, v)][0] != ({93: 1} if v >= 2 else {}) or not ed[(f, v)][2] for f, v in ed):
                    problems.append(f'the film given to Weird Ed: {sorted(ed.items())}')
                if problems:
                    raise SystemExit('FAIL: the film not recorded as script 77 and its own Give have it:\n' + '\n'.join(problems))
                developed = re.search(r"selftest film: (\d+) \((\d+) of 7 steps", output)
                if not developed or developed.groups() != ('1', '7'):
                    raise SystemExit('FAIL: the film not developed, given to Weird Ed, or the Purple Tentacle not led away by him in the new engine as their scripts keep them\n' +
                                     '\n'.join(re.findall(r"selftest film:.*|sandbox verbs: maniac:.*", output)) + '\n' + output[-2000:])
                print('PASS: the film developed in the darkroom\'s tray (every pair), given to Weird Ed, and the Purple Tentacle led away by him, as their scripts keep them')
            # (From 0682) The film opened carried (script 76, kWorldLitWaits):
            # its things file plays it lit, at 0 exposed (155 at 1) with two
            # lines, the second the one the new engine holds until its holder
            # is in a lit place with the main power on; at 1 its one line,
            # at 2 and 3 none (developed or ruined: nothing), nothing left;
            # and the self-test's line.
            if mansion >= 57 and there(1, 23, 26):
                answers = valued_answers(worlds/'maniac-things.svo', takes=True)
                opened = {value: (leaves, lines) for r, o, k, frm, w, value, goes, leaves, taken, need, lines in answers if (r, o, k, w) == (1, 56, OPEN, 0)}
                if sorted(opened) != [0, 1, 2, 3] or opened[0] != ({155: 1}, 2) or opened[1] != ({}, 1) or any(opened[v] != ({}, 0) for v in (2, 3)):
                    raise SystemExit(f'FAIL: the film opened not recorded as script 76 has it: {sorted(opened.items())}')
                dark = re.search(r"selftest film in the dark: (\d+) \((\d+) of 7 steps", output)
                if not dark or dark.groups() != ('1', '7'):
                    raise SystemExit('FAIL: the film opened in the dark exposed, or not once its holder is in a lit place, in the new engine as script 76 keeps it\n' +
                                     '\n'.join(re.findall(r"selftest film in the dark:.*|sandbox verbs: maniac:.*", output)) + '\n' + output[-2000:])
                print('PASS: the film opened in the dark (the darkroom\'s light off, or the main power) not exposed until its holder is in a lit place, as script 76 keeps it')
            # (From 0500) Room 12 as his scripts 51 and 161 keep it: Bernard near
            # him says his own line and is walked out by 456 to room 13, nothing
            # given; the way down to the darkroom (458) barred till he is fed
            # and given a drink.
            room12 = re.search(r"selftest green room 12: (\d+) \((\d+) of 5 steps", output)
            if there(12, 13, 23, 38) and (not room12 or room12.groups() != ('1', '5')):
                raise SystemExit('FAIL: room 12 not as the Green Tentacle\'s scripts 51 and 161 keep it (Bernard sent out by 456, the darkroom barred till he is fed and given a drink)\n' +
                                 '\n'.join(re.findall(r"selftest green room 12:.*|sandbox verbs: maniac:.*", output)) + '\n' + output[-2000:])
            if room12 and room12.groups() == ('1', '5'):
                print("PASS: room 12 as the Green Tentacle's scripts keep it (Bernard sent out by 456 with his own line, the darkroom barred till he is fed and given a drink)")
        # (From 0287) The way up to the lab, as the original's scripts keep it
        # (its export version 48): the dungeon's inner door locked (its keypad,
        # its code none before Dr Fred has played Meteor Mess), the arcade's
        # wires fixed only in the dark with the flashlight on, Dr Fred's time
        # (waiting with the power off or the one played in the arcade), his
        # high score seen with the quarter, the keypad right and wrong (both
        # sides, shut again, opened from room 31), the Purple Tentacle guarding
        # his door (barred; the badge or a book contract sending him off for
        # good; the Green Tentacle's friend saved), the lab's door by its card
        # key only, the garage's slab only from the lab. Saved and loaded
        # between steps.
        if mansion >= 48 and (worlds/'maniac-1.svw').exists():
            there = lambda *rooms: all((worlds/f'maniac-{r}.svw').exists() and (worlds/f'maniac-{r}.svw').stat().st_size > 0 for r in rooms)
            lab = re.search(r"selftest lab: (\d+) the dungeon's inner door .*?; (\d+) the arcade's wires .*?; (\d+) his time .*?; (\d+) his high score .*?; (\d+) the inner door's keypad "
                            r".*?; (\d+) the Purple Tentacle guarding .*?; (\d+) the badge .*?; (\d+) a book contract likewise; (\d+) the Green Tentacle's friend .*?; (\d+) the lab's door "
                            r".*?; (\d+) the garage's cement slab", output)
            if there(4, 7, 8, 9, 15, 16, 18, 20, 26, 30, 31, 39, 51) and (not lab or lab.groups() != ('1',) * 11):
                raise SystemExit('FAIL: the way up to the lab not as its scripts keep it (the inner door\'s keypad and code, the wires, Dr Fred\'s time and high score, the Purple '
                                 'Tentacle, the lab\'s door, the slab; export the mansion again: tools/export_worlds.py)\n' + output[-2000:])
            if lab:
                print("PASS: the way up to the lab as its scripts keep it: the inner door locked (its keypad, no code before Dr Fred has played), the wires fixed in the dark, "
                      "his time and his high score, the keypad right and wrong (both sides, shut again, opened from room 31), the Purple Tentacle guarding (the badge, a book "
                      "contract, the Green Tentacle's friend), the lab's door by its card key, the garage's slab from the lab only; saved and loaded between steps")
        # (From 0287) The same with everyone out (its export version 49): the
        # Purple Tentacle at his post though the wanderers sent him away, one of
        # his name they have there (Day of the Tentacle's, where installed)
        # stepping aside for him, the badge given there, no guard for that one
        # played; no guard where he cannot be shown (his door not barred for
        # good); the Green Tentacle met away from his room given his contract
        # (his friend made, then saved); the arcade's wires fixed with the tools
        # used on them in the dark, as with Fix.
        if mansion >= 49 and (worlds/'maniac-1.svw').exists():
            there = lambda *rooms: all((worlds/f'maniac-{r}.svw').exists() and (worlds/f'maniac-{r}.svw').stat().st_size > 0 for r in rooms)
            more = re.search(r"selftest lab more: (\d+) the Purple Tentacle at his post .*?; (\d+) no guard where he cannot be shown .*?; (\d+) the Green Tentacle given his contract "
                             r".*?; (\d+) the arcade's wires fixed with the tools", output)
            if there(4, 7, 8, 9, 12, 13, 15, 16, 18, 20, 26, 30, 31, 39, 51) and (not more or more.groups() != ('1',) * 4):
                raise SystemExit('FAIL: the way up to the lab not as its scripts keep it with everyone out (the Purple Tentacle at his post, one of his name standing aside; no guard '
                                 'not to be shown; the Green Tentacle away from his room; the wires by Use; export the mansion again: tools/export_worlds.py)\n' + output[-2000:])
            if more:
                print("PASS: the way up to the lab with everyone out: the Purple Tentacle at his post (one of his name the wanderers had there stepping aside), the badge given "
                      "there; no guard where he cannot be shown; the Green Tentacle given his contract away from his room, his friend saved; the wires fixed by Use as by Fix")
        # (From 0289) The dungeon's inner door's Unlock shows its keypad as its
        # Open does, with any thing, shut (its export version 51: before, "That
        # doesn't seem to work."), and the quarter in Meteor Mess before Dr Fred
        # has played shows its score screen with none of its high scores (before,
        # nothing), only with the arcade's wires fixed, its line with the power
        # off, as their scripts.
        if mansion >= 51 and (worlds/'maniac-1.svw').exists():
            there = lambda *rooms: all((worlds/f'maniac-{r}.svw').exists() and (worlds/f'maniac-{r}.svw').stat().st_size > 0 for r in rooms)
            score = re.search(r"selftest lab keypad and score: (\d+) Unlock on the dungeon's inner door .*?; (\d+) the quarter in Meteor Mess before he has played", output)
            if there(4, 7, 8, 9, 15, 16, 18, 20, 26, 30, 31, 39, 51) and (not score or score.groups() != ('1', '1')):
                raise SystemExit('FAIL: the inner door\'s Unlock not showing its keypad as its Open does, or Meteor Mess before Dr Fred has played not showing its score screen '
                                 'with no high score (export the mansion again: tools/export_worlds.py)\n' + output[-2000:])
            if score:
                print("PASS: Unlock on the dungeon's inner door shows its keypad as Open does (with any thing, shut; wrong before Dr Fred has played, right after); the quarter "
                      "in Meteor Mess before he has played shows its score screen with no high score, only with the arcade's wires fixed, its line with the power off")
        # (From 0277) A verb Zak's or a later game's thing does not answer, as
        # a player chooses it: from a picture its export played it from (a
        # record of another verb from there), each verb with no record from
        # there whose plain rules would change it (its game said nothing and
        # changed nothing then, or took the one played elsewhere): nothing
        # changed, a line said; where they change nothing, their own line. From
        # the picture its place shows it in or one an answer leaves it in, one
        # never played there (Zak's room 2; Fate of Atlantis's room 17, 183 to
        # 185 past their second picture): the plain rules, but a verb of a pair
        # its script has no entry for while it answers the other in a game
        # whose own sentence changes nothing so (as 0274's mansion; its records
        # counted again: none changing it), nothing changed; not Day of the
        # Tentacle's, whose own sentence opens, closes and pulls so (recorded),
        # by the plain rules. Full Throttle's door in room 56, answered with
        # nothing at all, kicked: nothing.
        unanswered = {m.group(1): [int(x) for x in m.groups()[1:]] for m in re.finditer(
            r"selftest unanswered (.+?): (\d+) of (\d+) verbs a thing has no answer to from a picture it was played from \((\d+) away\) as its game, nothing changed, a line said; "
            r"(\d+) of (\d+) of them whose plain rules change nothing, their line; from the picture its place shows it in or an answer leaves it in, never played there: (\d+) of (\d+) by the plain rules "
            r"\((\d+) a verb of a pair its script has no entry for\), (\d+) of (\d+) a verb of a pair its script has no entry for, nothing changed; (\d+) of (\d+) records of a verb "
            r"of a pair its script has no entry for changing it", output)}
        nothing = re.search(r"selftest unanswered: (\d+) of (\d+) things answered with nothing at all kicked from their pictures 0 and 1, nothing changed", output)
        # (Each game: its title; at least so many verbs it has no answer to from
        # a picture played (with this export); whether its own sentence changes
        # nothing for a verb of a pair its script has no entry for; at least so
        # many such never played from where its place shows them, so many by
        # the plain rules never played there, and so many whose plain rules
        # change nothing. From 0285 fewer of those never played: the export
        # has the one played in the place as it starts, and answers there
        # what it did not (Zak's, Monkey Island 2's, the Last Crusade's, Day of
        # the Tentacle's); a verb of a pair Day of the Tentacle's script has
        # no entry for, by the plain rules, only in an export before 0285's.
        # From 0290 none of Zak's: its room 2, the last never played, is
        # arrived at past its cut-scene and answered; from 0293 none of Full
        # Throttle's, its places arrived at as a player arrives. From 0314
        # Sam & Max's 6 at least where its export is 0314's: Max answering
        # when called over, its runs answer four of them. From 0551 Fate of
        # Atlantis's 2 where its export is 0551's: room 28's seance things
        # answered by their readers. From 0654 5 where its
        # export is 0654's (samnmax-v56): the VR helmet's pick up (room 48, 457)
        # answered from its pictures 0 and 1, the attendant's catch or on to
        # room 49.)
        later = (('zak', 'Zak McKracken', 16, True, 0, 0, 1), ('monkey', 'The Secret of Monkey Island', 15, True, 0, 0, 1), ('monkey2', 'Monkey Island 2', 5, True, 0, 0, 1),
                 ('indy3', 'Indiana Jones and the Last Crusade', 30, True, 0, 0, 1), ('atlantis', 'Indiana Jones and the Fate of Atlantis', 2 if exported_since(worlds, 'atlantis', 54) else 3, True, 0, 1, 1),
                 ('tentacle', 'Day of the Tentacle', 5, False, 0, 0, 1), ('samnmax', 'Sam & Max Hit the Road', 5 if exported_since(worlds, 'samnmax', 56) else 6 if exported_since(worlds, 'samnmax', 33) else 8, False, 0, 0, 1), ('ft', 'Full Throttle', 2, False, 0, 0, 1),
                 ('dig', 'The Dig', 0, False, 0, 0, 0), ('comi', 'The Curse of Monkey Island', 0, False, 0, 0, 1), ('loom', 'Loom', 0, False, 0, 0, 0))
        for gameid, title, least, quiet, least_quiet, least_plain, least_lines in later:
            answers = worlds/f'{gameid}-things.svo'
            if not answers.exists() or not answers.stat().st_size:
                continue
            u = unanswered.get(title)
            if not u or u[0] + u[2] != u[1] or u[3] != u[4] or u[5] != u[6] or u[8] != u[9] or u[1] < least or u[9] < least_quiet or u[6] < least_plain or u[4] < least_lines or \
                    (quiet and u[10]) or (not quiet and u[9]) or (gameid == 'tentacle' and not u[10]):
                raise SystemExit(f'FAIL: {title}: a verb its thing does not answer, as its game (export {title} again: tools/export_worlds.py)\n' + output[-2000:])
            if u[1] or u[4] or u[6] or u[9]:
                print(f"PASS: {title}: {u[0]} of {u[1]} verbs a thing has no answer to from a picture it was played from nothing changed, a line said ({u[2]} away); {u[3]} whose plain "
                      f"rules change nothing their line; never played from where its place or an answer shows it: {u[5]} by the plain rules ({u[7]} a verb of a pair it has no entry "
                      f"for), {u[8]} a verb of a pair it has no entry for nothing changed; {u[10]} of {u[11]} records of such a verb changing it")
        if (worlds/'ft-56.svw').exists() and (worlds/'ft-things.svo').exists() and (not nothing or nothing.group(1) != '2' or nothing.group(2) != '2'):
            raise SystemExit('FAIL: Full Throttle\'s door in room 56, answered with nothing at all, changed when kicked\n' + output[-2000:])
        if nothing and int(nothing.group(2)):
            print(f"PASS: Full Throttle's door in room 56, answered with nothing at all: kicked from its pictures 0 and 1 ({nothing.group(1)} of {nothing.group(2)}), nothing changed")
        if effects:
            print(f"PASS: {effects.group(1)} uses of the mansion's things as their own scripts answer them (the line, the picture after, the others it sets; {effects.group(3)} of them taken, {effects.group(4)} of those read as carried; {effects.group(2)} out of reach or in a picture the game never has, {effects.group(5)} left to the plain rules: silent, or taken where not there or with no picture of its own; {effects.group(7)} taken whose pictures are the same); the fridge's food and the key under the mat inside them: untouched while shut, taken once open, gone when opened again")
        # (From 0247) Sam & Max's things as its own sentences answer (its
        # things file, from its own start): every record replayed as a player
        # uses that verb there (the line, the picture after, taken, the others
        # it sets and gives); one taken with its pointer chosen in its box.
        # From 0258 (its things file "SVO9"): taken, gone as a thing, the place
        # as its game leaves it, its box picture its own; its answers whole:
        # pictures past the second, every line in turn by who says it in their
        # colour (Max's by Max following), the things given carried by their
        # own inventory pictures (one kept through a save and a load). (From
        # 0270 a line of someone not here, Max where he is not, told over the
        # place in their colour, not said by the one played.)
        # (From 0505, stacked) the records of things away left untried: each
        # tallied with its reason, all of them the snow globe's, none of others.
        away = re.search(r"selftest Sam & Max: (\d+) records of things away not tried, their lines, pictures and icons not wanted: (\d+) of the snow globe's \(room 26, 272, untouchable until the hatch is open\), (\d+) of others", output)
        if not away or int(away.group(3)) or int(away.group(2)) != int(away.group(1)):
            raise SystemExit('FAIL: sandbox Sam & Max: records of things away left untried not all the snow globe\'s (from 0505)\n' + output[-4000:])
        print(f'PASS: Sam & Max: {away.group(1)} records of things away not tried, tallied: {away.group(2)} of the snow globe\'s, none of others (from 0505, stacked)')
        own = re.search(r"selftest Sam & Max: (\d+) of (\d+) records of (\d+) things as its own sentences answer \((\d+) away; (\d+) lines, (\d+) pictures changed, "
                        r"(\d+) taken, (\d+) given, (\d+) of them with no picture to carry\), (\d+) taken with its pointer from the box", output)
        whole = re.search(r"selftest Sam & Max whole: (\d+) taken gone as things, the place as its game leaves it, their box pictures their own; (\d+) of (\d+) answers from or to a picture past the second \((\d+) in a picture their places have not\), (\d+) of (\d+) of several lines said in turn, "
                          r"(\d+) of (\d+) lines by someone else \((\d+) by the one here its cast knows so, (\d+) told over the place, (\d+) told over the place in their colour as they are not here\), "
                          r"(\d+) of (\d+) things given carried by their own inventory pictures \((\d+) kept through a save and a load; (\d+) with none, not carried\); (\d+) lines drawn in their speakers' colours; "
                          r"(\d+) of Max's lines said by him as he follows, over him in his colour, (\d+) answer of several lines played through as time passes "
                          r"\((\d+) let go by a line said meanwhile and by another place\)", output)
        snm = worlds/'samnmax-things.svo'
        snmBytes = snm.read_bytes() if snm.exists() else b''
        snmNinth = (gzip.decompress(snmBytes) if snmBytes[:2] == b'\x1f\x8b' else snmBytes)[:4] in (b'SVO9', b'SVOA', b'SVOB', b'SVOC', b'SVOD')  # (from 0267 "SVOA", from 0296 "SVOB" and "SVOC": SVO9 and more)
        # (Its export from 0258, version 27, writes "SVO9": one exported so
        # that is not, is not whole.)
        if any((worlds/f'samnmax-v{v}.svx').exists() for v in (27, 28, 29)) and snm.exists() and not snmNinth:
            raise SystemExit('FAIL: Sam & Max\'s things file not "SVO9" though exported as version 27 (export Sam & Max again: tools/export_worlds.py)')
        if snm.exists() and snm.stat().st_size and (not own or int(own.group(2)) < 1000 or int(own.group(1)) + int(own.group(4)) != int(own.group(2))
                                                    or int(own.group(7)) < 20 or own.group(10) != '1'):
            raise SystemExit('FAIL: Sam & Max\'s things as its own sentences answer (export Sam & Max again: tools/export_worlds.py)\n' + output[-2000:])
        if snmNinth and (not whole or not own or whole.group(1) != own.group(7) or int(whole.group(3)) < 10 or int(whole.group(2)) + int(whole.group(4)) != int(whole.group(3))
                         or int(whole.group(6)) < 50 or whole.group(5) != whole.group(6) or int(whole.group(8)) < 100 or whole.group(7) != whole.group(8) or whole.group(9) == '0'
                         or whole.group(10) == '0' or whole.group(11) == '0' or int(whole.group(13)) < 2 or whole.group(12) != whole.group(13) or whole.group(14) != '1' or whole.group(15) != '0'
                         or int(whole.group(16)) < 1000 or whole.group(17) != '1' or whole.group(18) != '1' or whole.group(19) != '1'):
            raise SystemExit('FAIL: Sam & Max\'s answers whole: pictures past the second, its lines by who says them, things given by their own pictures (export Sam & Max again: tools/export_worlds.py)\n' + output[-2000:])
        # (From 0656 the records of a thing its place reveals later (the snow
        # globe under the dunk booth's hatch, kWorldValueRevealeds) tried
        # revealed, not skipped as away: at least one, said whole as the rest.)
        revealedTried = re.search(r"selftest Sam & Max whole: .*; (\d+) records of things their places reveal later tried revealed", output)
        if snmNinth and whole and (not revealedTried or int(revealedTried.group(1)) < 1):
            raise SystemExit('FAIL: Sam & Max\'s answers whole: the snow globe\'s records not tried revealed (kWorldValueRevealeds)\n' + output[-2000:])
        if own and int(own.group(2)):
            print(f"PASS: {own.group(1)} of {own.group(2)} answers of Sam & Max's {own.group(3)} things as its own sentences give them ({own.group(5)} lines, {own.group(6)} pictures changed, "
                  f"{own.group(7)} taken, {own.group(8)} giving another, {own.group(9)} of those with no picture to carry; {own.group(4)} away); one taken with its pointer from its box")
        if whole and snmNinth:
            print(f"PASS: Sam & Max's answers whole: {whole.group(1)} taken gone as things, the place as its game leaves it, their box pictures their own; {whole.group(2)} from or to a picture "
                  f"past the second; {whole.group(5)} of several lines said in turn; {whole.group(7)} lines by someone else ({whole.group(9)} by the one here its cast knows so, {whole.group(10)} told "
                  f"over the place, {whole.group(11)} told over the place in their colour as they are not here), {whole.group(16)} drawn in their speakers' colours; {whole.group(12)} things given carried by their "
                  "own inventory pictures, kept through a save and a load; Max's line said by Max following, over him in his colour; an answer of several lines played through as time passes, "
                  "the rest let go by a line said meanwhile or another place")
        # (From 0256) Zak's likewise (its things file): every record of one
        # thing replayed as a player uses that verb there (its panel's verbs
        # but What is and Give), its place entered again after each one
        # taken; one taken with its panel's verb, seen in its slots; each of
        # two (Use: a thing carried first, then one here or carried too) as
        # its own sentence answers, used up as it uses up.
        zak = re.search(r"selftest Zak McKracken: (\d+) of (\d+) records of one thing of (\d+) things as its own sentences answer \((\d+) away; (\d+) lines, (\d+) pictures changed, "
                        r"(\d+) taken \((\d+) places entered again as left\), (\d+) given, (\d+) of them with no picture to carry\), (\d+) taken with its panel, in its slots; "
                        r"(\d+) of (\d+) of two things \(Use\) as its own sentence answers \((\d+) not tried(?:: [^;]*)?; (\d+) a usual answer, (\d+) using up, (\d+) with both carried\)", output)
        # (From 0644 those not tried tallied by why, every one: by who is
        # played (its own case's), nothing carryable to use it with, already
        # carried, no answer filed for it, not shown here, not carried.)
        zakWhy = re.search(r"of two things \(Use\) as its own sentence answers \((\d+) not tried: (\d+) by who is played, (\d+) with nothing carryable to use it with, "
                           r"(\d+) already carried, (\d+) with no answer filed for it, (\d+) not shown here, (\d+) not carried;", output)
        if zak and int(zak.group(2)) and (not zakWhy or zakWhy.group(1) != zak.group(14) or sum(int(zakWhy.group(i)) for i in range(2, 8)) != int(zakWhy.group(1))):
            raise SystemExit('FAIL: Zak\'s two things not tried, not each tallied by why\n' + output[-2000:])
        answers = worlds/'zak-things.svo'
        if answers.exists() and answers.stat().st_size and gzip.decompress(answers.read_bytes())[:4] != b'SVO3' and \
                (not zak or int(zak.group(2)) < 4000 or int(zak.group(1)) + int(zak.group(4)) != int(zak.group(2)) or int(zak.group(7)) < 20
                 or zak.group(8) != zak.group(7) or zak.group(11) != '1' or int(zak.group(13)) < 1000 or int(zak.group(12)) + int(zak.group(14)) != int(zak.group(13))
                 or int(zak.group(16)) < 1 or int(zak.group(17)) < 1):
            raise SystemExit('FAIL: Zak\'s things as its own sentences answer (export Zak again: tools/export_worlds.py)\n' + output[-2000:])
        if zak and int(zak.group(2)):
            print(f"PASS: {zak.group(1)} of {zak.group(2)} answers of Zak's {zak.group(3)} things as its own sentences give them ({zak.group(5)} lines, {zak.group(6)} pictures changed, "
                  f"{zak.group(7)} taken, each place entered again as left; {zak.group(4)} away); one taken with its panel's verb, in its slots; "
                  f"{zak.group(12)} of {zak.group(13)} Use of two as its sentences give them ({zak.group(15)} usual answers, {zak.group(16)} using up, {zak.group(17)} both carried; {zak.group(14)} not tried: "
                  f"{zakWhy.group(2)} by who is played, {zakWhy.group(3)} with nothing carryable to use it with, {zakWhy.group(4)} already carried, "
                  f"{zakWhy.group(5)} with no answer filed for it, {zakWhy.group(6)} not shown here, {zakWhy.group(7)} not carried)")
        # (From 0270) Who says a line, whatever the things files hold, in a
        # place of a later game with someone of its own there: the one played
        # their own, someone here over them, someone hidden, of a costume nobody
        # here wears or of none told over the place in their colour, never by
        # the one played; each drawn so.
        ruled = re.search(r"selftest speakers: (\d+) places where who says a line is as its record has it", output)
        later = any(not f.name.startswith(('maniac-', 'zak-')) for f in worlds.glob('*.svw'))
        if later and (not ruled or ruled.group(1) == '0'):
            raise SystemExit('FAIL: who says a line here (the one played, someone here, else told over the place in their colour)\n' + output[-2000:])
        if ruled:
            print(f"PASS: who says a line in {ruled.group(1)} place: someone not here, hidden or unknown told over the place in their colour, not by the one played")
        # (From 0251) The Dig's and Full Throttle's likewise (their things
        # files): every record replayed as a player uses that verb there (The
        # Dig's tap; Full Throttle's coin: eyes, teeth, hand, boot); one taken
        # through the game's own controls (the tap; the coin's hand) and seen
        # in its box; The Dig's way down kept untouchable under its hatch until
        # the hatch's answer shows it, then gone through with a tap. (From
        # 0253) Day of the Tentacle's likewise, each of its verb panel's verbs
        # but giving, each answer as the kid of that place's time gives it;
        # one taken with its verb chosen on the panel, seen among its things.
        # (From 0254) Monkey Island's and Monkey Island 2's so too, each of
        # their panels' verbs but giving (Monkey Island 2's drinks at its bar,
        # taken by its game with no picture of their own, refused).
        # (From 0255) What another's answer shows that the game keeps
        # untouchable all the same is no thing then: Full Throttle's room 131,
        # 573.
        # (From 0310 none of The Dig's doors so, where its export is 0310's
        # (dig-v34): the one there was, the wreck's device of room 19, is no
        # door but a thing taken, its carried use followed as an exit before.)
        # (From 0261) Fate of Atlantis's and the Last Crusade's so too, each of
        # their panels' verbs on a thing alone (not giving, using one their
        # games want a second thing for, the Last Crusade's talking or what
        # is), their answers whole. (From 0262) The Curse of Monkey Island's
        # likewise, its coin's hand, skull and parrot; one taken with its coin's
        # hand, seen in its chest; four things its answers show kept
        # untouchable, as its game keeps them.
        for title, gameid, most, least_taken in (('The Dig', 'dig', 150, 10), ('Full Throttle', 'ft', 800, 2), ('Day of the Tentacle', 'tentacle', 3000, 40),
                                                 ('The Secret of Monkey Island', 'monkey', 6000, 40), ('Monkey Island 2', 'monkey2', 5000, 40),
                                                 ('Indiana Jones and the Fate of Atlantis', 'atlantis', 3000, 40), ('Indiana Jones and the Last Crusade', 'indy3', 3500, 30),
                                                 ('The Curse of Monkey Island', 'comi', 2000, 20)):
            own = re.search(re.escape(f"selftest {title}: ") + r"(\d+) of (\d+) records of (\d+) things as its own sentences answer \((\d+) away; (\d+) lines, (\d+) pictures changed, "
                            r"(\d+) taken, (\d+) given, (\d+) of them with no picture to carry; ([^)]*)\), (\d+) taken with its own controls, in its box; "
                            r"(\d+) of (\d+) doors its game keeps untouchable shown by another's answer, then gone through; (\d+) of (\d+) things it keeps untouchable all the same shown so, not things; "
                            r"whole: (\d+) of several lines said in turn, (\d+) lines by someone else, (\d+) from or to a picture past the second \((\d+) in a picture their places have not\)", output)
            # (From 0258, its things file "SVO9" where its answers need it: its
            # lines in turn by who says them, pictures past the second (The
            # Dig's and Day of the Tentacle's, each also from the picture it
            # is found in and those answers leave it in).)
            least_past = {'dig': 8, 'tentacle': 40}
            # (The Monkey Islands' one line, with who says it: not the place's
            # own talk after it.)
            least_several = most_several = {'monkey': 0, 'monkey2': 0}
            answers = worlds/f'{gameid}-things.svo'
            answerBytes = answers.read_bytes() if answers.exists() else b''
            ninth = (gzip.decompress(answerBytes) if answerBytes[:2] == b'\x1f\x8b' else answerBytes)[:4] in (b'SVO9', b'SVOA', b'SVOB', b'SVOC', b'SVOD')  # (from 0267 "SVOA", from 0296 "SVOB" and "SVOC": SVO9 and more)
            ninthVersion = {'monkey2': 28, 'indy3': 26}.get(gameid, 27)
            if (worlds/f'{gameid}-v{ninthVersion}.svx').exists() and answers.exists() and not ninth:
                raise SystemExit(f'FAIL: {title}\'s things file not "SVO9" though exported as version {ninthVersion} (export {title} again: tools/export_worlds.py)')
            if answers.exists() and answers.stat().st_size and (not own or int(own.group(2)) < most or int(own.group(1)) + int(own.group(4)) + int(own.group(19)) != int(own.group(2))
                                                              or int(own.group(7)) < least_taken or own.group(11) != '1' or own.group(12) != own.group(13)
                                                              or (gameid == 'dig' and own.group(13) != '0' and exported_since(worlds, 'dig', 34)) or own.group(14) != own.group(15)
                                                              or (gameid == 'ft' and (worlds/'ft-131.svw').exists() and own.group(15) == '0')
                                                              or (gameid == 'comi' and (worlds/'comi-65.svw').exists() and own.group(15) == '0')
                                                              or (ninth and (int(own.group(16)) < least_several.get(gameid, 1) or int(own.group(16)) > most_several.get(gameid, int(own.group(16))) or own.group(17) == '0' or int(own.group(18)) < least_past.get(gameid, 0)))):
                raise SystemExit(f'FAIL: {title}\'s things as its own sentences answer (export {title} again: tools/export_worlds.py)\n' + output[-2000:])
            # (From 0661 the records played in their place's scene instead,
            # kWorldRowScenes: left out of the sum above, but counted, listed
            # and the same as those skipped. Monkey Island 2's bar's stool among
            # them since 0484; its answers are check_bar_stool's.)
            scened = re.search(re.escape(f"selftest {title}: ") + r"(\d+) records of one thing played in their place's scene instead, not among them \(kWorldRowScenes; room/thing/verb:([ \d/]*)\), (\d+) skipped so", output)
            if gameid == 'monkey2' and answers.exists() and exported_since(worlds, 'monkey2', 61) and (not scened or scened.group(1) != scened.group(3)
                                                                                          or not any(t.split('/')[:2] == ['39', '422'] for t in scened.group(2).split())):
                raise SystemExit(f'FAIL: {title}\'s records played in their bar\'s scene not counted and skipped as one (kWorldRowScenes; from 0661)\n' + output[-2000:])
            if scened:
                print(f'PASS: {title}\'s {scened.group(1)} records played in their place\'s scene instead, left out of its sum and skipped as one (from 0661)')
            # (From 0267, its things file "SVOA" (its export from 0267's
            # version on writes it): what its answers make touchable or
            # untouchable, as its game's scripts set or clear their classes,
            # kept so, each a thing then or not (the thing itself too).)
            touches = re.search(re.escape(f"selftest {title} touches: ") + r"(\d+) of (\d+) made touchable or untouchable by its answers kept so; (\d+) of (\d+) made touchable things then, "
                                r"(\d+) of (\d+) made untouchable not things then; (\d+) records of things it starts untouchable answered once made touchable", output)
            tenth = (gzip.decompress(answerBytes) if answerBytes[:2] == b'\x1f\x8b' else answerBytes)[:4] in (b'SVOA', b'SVOB', b'SVOC', b'SVOD')
            tenthVersion = {'monkey': 30, 'monkey2': 31, 'tentacle': 29, 'indy3': 27}.get(gameid, 28)
            if (worlds/f'{gameid}-v{tenthVersion}.svx').exists() and answers.exists() and not tenth:
                raise SystemExit(f'FAIL: {title}\'s things file not "SVOA" though exported as version {tenthVersion} (export {title} again: tools/export_worlds.py)')
            if tenth and (not touches or touches.group(1) != touches.group(2) or touches.group(2) == '0' or touches.group(3) != touches.group(4) or touches.group(5) != touches.group(6)):
                raise SystemExit(f'FAIL: what {title}\'s answers make touchable or untouchable (export {title} again: tools/export_worlds.py)\n' + output[-2000:])
            if touches:
                print(f"PASS: what {title}'s answers make touchable or untouchable as its scripts leave it: {touches.group(1)} kept so; {touches.group(3)} made touchable things then, "
                      f"{touches.group(5)} made untouchable not things then; {touches.group(7)} answers of things it starts untouchable once made touchable")
            # (From 0270 who says them: someone else's over them where they are
            # here, else told over the place in their colour, never by the one
            # played (Full Throttle's bartender in room 54, Day of the Tentacle's,
            # The Dig's and The Curse's people its cast knows by another costume
            # or places elsewhere); its two things' first lines likewise, by who
            # says them as recorded (Day of the Tentacle's told over the place,
            # Monkey Island 2's people given to answering over them, where its
            # export is 0270's or later).)
            speakers = re.search(re.escape(f"selftest {title} speakers: ") + r"(\d+) lines of one thing by someone else said over them here, (\d+) by someone not here told over the place in their colour, "
                                 r"not by the one played; two things: (\d+) first lines by someone else as recorded \((\d+) over them here, (\d+) told over the place in their colour\)", output)
            least_off = {'ft': 100, 'tentacle': 50, 'dig': 10, 'comi': 50}
            spokenSince = {'tentacle': 30, 'monkey2': 32, 'atlantis': 29}
            exported = [int(m.group(1)) for m in (re.fullmatch(re.escape(gameid) + r'-v(\d+)\.svx', f.name) for f in worlds.glob(f'{gameid}-v*.svx')) if m]
            if own and int(own.group(2)) and (not speakers or (ninth and int(speakers.group(2)) < least_off.get(gameid, 0)) or int(speakers.group(3)) != int(speakers.group(4)) + int(speakers.group(5))
                                              or (gameid in spokenSince and exported and max(exported) >= spokenSince[gameid] and speakers.group(3) == '0')):
                raise SystemExit(f'FAIL: who says {title}\'s lines: someone not here told over the place in their colour, not by the one played; its two things\' by who says them '
                                 f'(export {title} again: tools/export_worlds.py)\n' + output[-2000:])
            if speakers:
                print(f"PASS: who says {title}'s lines: {speakers.group(1)} of someone else over them, {speakers.group(2)} of someone not here told over the place in their colour, not by the one played; "
                      f"two things: {speakers.group(3)} first lines by someone else as recorded ({speakers.group(4)} over them, {speakers.group(5)} over the place)")
            if own and int(own.group(2)):
                print(f"PASS: {own.group(1)} of {own.group(2)} answers of {title}'s {own.group(3)} things as its own sentences give them ({own.group(5)} lines, {own.group(6)} pictures changed, "
                      f"{own.group(7)} taken, {own.group(8)} giving another; {own.group(10)}; {own.group(4)} away); one taken with its own controls, in its box; "
                      f"{own.group(12)} door kept untouchable until another's answer shows it, then gone through; {own.group(14)} shown by another's answer, kept untouchable; "
                      f"whole: {own.group(16)} answers of several lines said in turn, {own.group(17)} lines by someone else, {own.group(18)} from or to a picture past the second ({own.group(19)} in a picture their places have not)")
        # (From 0267) Sam & Max's, Zak's and the mansion's answers that make
        # things touchable or untouchable (their things files "SVOA"), each
        # as the new engine plays it, kept so, each a thing then or not; and
        # the cases the reviews of 0251 to 0262 found, each played as a player
        # uses that verb there, its thing a thing (or not) then as the
        # original's scripts leave it: The Dig's ten made untouchable, Full
        # Throttle's four and its 573 kept untouchable though shown, Fate of
        # Atlantis's 22 and Sam & Max's 267 and 268 made touchable with no or
        # a picture change.
        t = re.search(r"selftest touches: (\d+) of (\d+) records of one thing of Sam & Max, Zak and the mansion making things touchable or untouchable as the new engine plays them "
                      r"\((\d+) away, (\d+) left to the plain rules\); (\d+) of (\d+) cases the reviews found as the original's scripts leave them", output)
        def svoa(gameid):
            f = worlds/f'{gameid}-things.svo'
            data = f.read_bytes() if f.exists() else b''
            # (From 0282 "SVOB" too: SVOA and more, the mansion's from 0282; from
            # 0286 "SVOC", the mansion's from then.)
            return (gzip.decompress(data) if data[:2] == b'\x1f\x8b' else data)[:4] in (b'SVOA', b'SVOB', b'SVOC', b'SVOD')
        known = [g for g, room in (('dig', 19), ('dig', 20), ('dig', 31), ('dig', 34), ('dig', 49), ('dig', 56), ('dig', 61), ('dig', 65), ('dig', 68), ('dig', 75),
                                   ('ft', 50), ('ft', 54), ('ft', 54), ('ft', 115), ('ft', 131), ('atlantis', 1), ('samnmax', 25), ('samnmax', 25))
                 if svoa(g) and (worlds/f'{g}-{room}.svw').exists()]
        if not t or int(t.group(1)) + int(t.group(3)) + int(t.group(4)) != int(t.group(2)) or t.group(5) != t.group(6) or int(t.group(6)) != len(known) or \
                any(svoa(g) and t.group(2) == '0' for g in ('samnmax', 'zak', 'maniac')):
            raise SystemExit(f'FAIL: what answers make touchable or untouchable ({len(known)} cases the reviews found here)\n' + output[-2000:])
        print(f"PASS: {t.group(1)} of {t.group(2)} answers of Sam & Max, Zak and the mansion making things touchable or untouchable as the new engine plays them ({t.group(3)} away, "
              f"{t.group(4)} left to the plain rules); {t.group(5)} of {t.group(6)} cases the reviews found as the original's scripts leave them")
        # (From 0260) Day of the Tentacle's and both Monkey Islands' two
        # things as their own sentences answer: each record of a thing carried
        # used with what it is used on (here, or carried too) and of one given
        # to someone here, as a player has it (most tried: not one whose first
        # has no picture to carry, one away there or someone not there), where
        # its export is 0260's or later (its marker's version from then). (From
        # 0261) Fate of Atlantis's and the Last Crusade's too (the Last
        # Crusade's fewer: fewer firsts its verb script asks "with" for).
        for title, gameid, since, least in (('Day of the Tentacle', 'tentacle', 28, 1000), ('The Secret of Monkey Island', 'monkey', 29, 1000), ('Monkey Island 2', 'monkey2', 30, 1000),
                                            ('Indiana Jones and the Fate of Atlantis', 'atlantis', 27, 1000), ('Indiana Jones and the Last Crusade', 'indy3', 26, 400)):
            exported = [int(m.group(1)) for m in (re.fullmatch(re.escape(gameid) + r'-v(\d+)\.svx', f.name) for f in worlds.glob(f'{gameid}-v*.svx')) if m]
            two = re.search(re.escape(f"selftest {title} two things: ") + r"(\d+) of (\d+) records of two things as its own sentences answer \((\d+) not tried: (\d+) with one carried that has no picture to carry, "
                            r"(\d+) away there, (\d+) nobody there; (\d+) a usual answer, (\d+) given to someone, (\d+) using up, (\d+) with both carried, (\d+) giving one with no picture to carry\)", output)
            if exported and max(exported) >= since and (worlds/f'{gameid}-things.svo').exists() and (
                    not two or int(two.group(2)) < least or int(two.group(1)) + int(two.group(3)) != int(two.group(2)) or 4 * int(two.group(1)) < 3 * int(two.group(2))
                    or two.group(7) == '0' or two.group(8) == '0'):
                raise SystemExit(f'FAIL: {title}\'s two things as its own sentences answer (export {title} again: tools/export_worlds.py)\n' + output[-2000:])
            # (From 0265: of them, given to someone where the cast puts them
            # though filed where their game has them, and setting another to a
            # picture past the second, as the new engine now reads them.)
            more = re.search(re.escape(f"selftest {title} two things: ") + r".*?\); (\d+) given to someone where the cast puts them, filed where their game has them; (\d+) setting another to a picture past the second", output)
            if two and int(two.group(2)):
                print(f"PASS: {two.group(1)} of {two.group(2)} answers of {title}'s two things as its own sentences give them (Use with what it is used on, Give to someone: "
                      f"{two.group(7)} usual answers, {two.group(8)} given to someone, {two.group(9)} using up, {two.group(10)} with both carried; not tried: {two.group(4)} with a thing carried that has no picture to carry, "
                      f"{two.group(5)} away there, {two.group(6)} with nobody there)" + (f"; {more.group(1)} given where the cast puts them, {more.group(2)} setting another past its second picture" if more else ""))
        # (From 0387) of Monkey Island 2's, those whose first only a step of
        # its talks gives (its voodoo doll, pins and Ashes-2-Go, Rapp
        # Scallion's key and his piece of the map), wherever its export is
        # 0383's or later (monkey2-v50, his key's records): each carried as
        # that step names it, as a player carries it once the talk gives it,
        # and three in four of them played. Before, the verbs self-test asked
        # for them by no name and could not carry them: his key's 767 records
        # (and the doll's, the pins' and the Ashes-2-Go's) never tried.
        talkFirsts = re.search(r"selftest Monkey Island 2 two things by what its talks give: (\d+) records of two things whose first a step of its talks gives \(of (\d+) things\), (\d+) of them played, (\d+) not carried by the name its step gives it", output)
        if exported_since(worlds, 'monkey2', 50) and (worlds/'monkey2-things.svo').exists() and (worlds/'monkey2-talks.svq').exists():
            if not talkFirsts or talkFirsts.group(4) != '0' or int(talkFirsts.group(2)) < 5 or int(talkFirsts.group(1)) < 1000 or 4 * int(talkFirsts.group(3)) < 3 * int(talkFirsts.group(1)):
                raise SystemExit('FAIL: Monkey Island 2\'s two things whose first only its talks give not carried as their steps name them (export Monkey Island 2 again: tools/export_worlds.py)\n' + output[-2000:])
            print(f"PASS: {talkFirsts.group(3)} of {talkFirsts.group(1)} answers of Monkey Island 2's two things whose first a step of its talks gives ({talkFirsts.group(2)} things) as its own sentences give them, "
                  f"each carried as that step names it (from 0387)")
        # (From 0269) the two things of the games whose box's things are held
        # as the pointer (Sam & Max's box, The Dig's grid, Full Throttle's
        # skull, The Curse of Monkey Island's chest): each record of a thing
        # held used on a thing here or given to someone, through its own
        # controls as a player makes it (held from its box, the pointer its
        # picture, then a tap on what it is used on, walked to), where its
        # export is 0269's or later; the thing held let go by a right click,
        # the floor, the box and another place. (Full Throttle's few: its
        # things held answer alike whatever they are used on, each its usual
        # answer once; none given to someone says anything.)
        for title, gameid, since, least, given in (('Sam & Max Hit the Road', 'samnmax', 29, 400, True), ('The Dig', 'dig', 29, 400, True), ('Full Throttle', 'ft', 29, 10, False),
                                                   ('The Curse of Monkey Island', 'comi', 29, 400, True)):
            exported = [int(m.group(1)) for m in (re.fullmatch(re.escape(gameid) + r'-v(\d+)\.svx', f.name) for f in worlds.glob(f'{gameid}-v*.svx')) if m]
            held = re.search(re.escape(f"selftest {title} two things: ") + r"(\d+) of (\d+) records of two things through its own controls as its own sentences answer \((\d+) not tried: "
                             r"(\d+) with one carried that has no picture to carry, (\d+) away there, (\d+) where no tap finds it, (\d+) nobody there; (\d+) a usual answer, (\d+) given to someone, "
                             r"(\d+) using up, (\d+) of several lines, (\d+) lines by someone else, (\d+) giving one, (\d+) of them with no picture to carry\); (\d+) held drawn as the pointer, "
                             r"(\d+) let go by a right click, the floor, the box and another place", output)
            if exported and max(exported) >= since and (worlds/f'{gameid}-things.svo').exists() and (
                    not held or int(held.group(2)) < least or int(held.group(1)) + int(held.group(3)) != int(held.group(2)) or 10 * int(held.group(1)) < 9 * int(held.group(2))
                    or held.group(8) == '0' or (given and held.group(9) == '0') or int(held.group(15)) != int(held.group(1)) + int(held.group(6)) or held.group(16) != '1'):
                raise SystemExit(f'FAIL: {title}\'s two things through its own controls (export {title} again: tools/export_worlds.py)\n' + output[-2000:])
            # (From 0270 who says their lines: someone else's over them where
            # they are here, else told over the place in their colour, not by
            # the one played.)
            heldSpeakers = re.search(re.escape(f"selftest {title} two things held speakers: ") + r"(\d+) lines by someone else said over them here, (\d+) by someone not here told over the place in their colour, "
                                     r"not by the one played", output)
            if held and int(held.group(2)) and (not heldSpeakers or int(heldSpeakers.group(1)) + int(heldSpeakers.group(2)) > int(held.group(12))
                                                or (given and exported and max(exported) >= since and heldSpeakers.group(1) == '0')):
                raise SystemExit(f'FAIL: who says {title}\'s two things\' lines through its own controls\n' + output[-2000:])
            if heldSpeakers and held and int(held.group(2)):
                print(f"PASS: who says {title}'s two things' lines: {heldSpeakers.group(1)} of someone else over them, {heldSpeakers.group(2)} of someone not here told over the place in their colour")
            if held and int(held.group(2)):
                print(f"PASS: {held.group(1)} of {held.group(2)} answers of {title}'s two things through its own controls as its own sentences give them (a thing from its box held as "
                      f"the pointer, drawn as it, then a tap on a thing or someone: {held.group(8)} usual answers, {held.group(9)} given to someone, {held.group(10)} using up, {held.group(11)} "
                      f"of several lines; not tried: {held.group(5)} away there, {held.group(6)} where no tap finds it, {held.group(7)} with nobody there); let go by a right click, the floor, "
                      "the box and another place")
        # The iPhone's chat (a stand-in for it: the desktop has none), in a
        # place of each game with someone there.
        output = sandbox(exe, worlds, 'talk', shots, tmp)
        places = int(re.search(r'selftest talk: (\d+) places', output).group(1))
        games = {f.name.split('-')[0] for f in worlds.glob('*.svw')}
        if places < 2 or places < len(games):
            raise SystemExit(f'FAIL: chat tried in {places} places ({len(games)} games)')
        # (The mansion's rooms go to the chat by their own numbers.)
        if any(worlds.glob('maniac-*.svw')) and "Maniac's rooms seen" not in output:
            raise SystemExit('FAIL: chat not tried in the mansion')
        # (The mansion's and Zak's people speak in their own colours.)
        c = re.search(r'(\d+) in their speakers\' own colours', output)
        if any(worlds.glob('maniac-*.svw')) and (not c or int(c.group(1)) == 0):
            raise SystemExit('FAIL: lines not in their speakers\' own colours\n' + output[-2000:])
        print(f'PASS: chat in {places} places: told who is here; those talking stand and face; lines over their speakers; a tap picks someone')
        # Followers (the chat's Follow, a stand-in): asked along, walking after
        # the one played, through a door beside them, the chat told, kept,
        # staying when asked, let go when someone else is played; with the
        # wanderers off and on.
        output = sandbox(exe, worlds, 'follow', shots, tmp)
        m = re.search(r'selftest follow: (\d+) asked along, (\d+) walked after \((\d+) while talking\), (\d+) through a door, (\d+) told the chat, (\d+) kept, (\d+) stayed, (\d+) let go, '
                      r'(\d+) of (\d+) following where the same person lives or wanders shown once \(the other stepping aside\), (\d+) failed', output)
        if not m or m.group(11) != '0' or any(m.group(i) != '2' for i in (1, 4, 5, 6, 7, 8)) or m.group(2) == '0' or m.group(3) == '0' \
                or m.group(9) != m.group(10) or (twins and m.group(10) != '2'):
            raise SystemExit('FAIL: followers\n' + output[-2000:])
        print(f'PASS: followers (the chat\'s Follow): asked along, walking after the one played (talking too), through a door beside them, the chat told, kept, staying when asked, let go when someone else is played; wanderers off and on; '
              f'{m.group(9)} of {m.group(10)} into where the same person (another game\'s) lives or wanders, shown once, the other stepping aside')
        # The character screen (a stand-in for the iPhone's): a box per game,
        # its people; each game's lead and another played where they live.
        output = sandbox(exe, worlds, 'cast', shots, tmp)
        m = re.search(r'selftest cast: (\d+) boxes \((\d+) faces\), (\d+) people listed, (\d+) of (\d+) played', output)
        if not m:
            raise SystemExit('FAIL: character screen: no summary\n' + output[-2000:])
        # (The mansion's New kid: the next played where they are, the one
        # played before left where they stood.)
        k = re.search(r'(\d+) new kids where they are \((\d+) here already\)', output)
        if (worlds/'maniac-1.svw').exists() and (not k or int(k.group(1)) != 1 or int(k.group(2)) != 1):
            raise SystemExit('FAIL: New kid\n' + output[-2000:])
        if k and int(k.group(1)):
            print('PASS: the mansion\'s New kid: the next played where they are (here already: where they stood), the one before left where they stood')
        boxes, faces, people, played, expected = (int(m.group(i)) for i in range(1, 6))
        if faces < 2 or played != expected or played < 2 * faces - 2:
            raise SystemExit(f'FAIL: character screen: {faces} faces, {played} of {expected} played')
        print(f'PASS: character screen: {boxes} games, {faces} faces, {people} people; {played} played where they live')
        # (The custom characters' box last, Crispy first: played where the
        # player is, about a third of a person tall; Sith Ewok 2 lights his
        # saber at L.)
        c = re.search(r'(\d+) custom played where the player is \(([\d.]+) of a person tall; (\d+) among the wanderers; (\d+) lit what they carry\)', output)
        if not c or int(c.group(1)) < 1 or not 0.2 <= float(c.group(2)) <= 0.45 or c.group(3) != '1' or int(c.group(4)) < 1:
            raise SystemExit('FAIL: custom characters\n' + output[-2000:])
        print(f'PASS: custom characters: {c.group(1)} in their own box (Crispy first), played where the player is, {c.group(2)} of a person tall; among the wanderers, the one before left beside them; {c.group(4)} lit what they carry at L (the others nothing)')
        # (From 0202) Among the wanderers: one left here who does not roam
        # stays through the next switch here; someone of the game's own who
        # lives here played, the one before stays where they stood.
        h = re.search(r'(\d+) left here kept\), (\d+) of the game\'s own here played', output)
        if not h or h.group(1) != '1' or h.group(2) != '1':
            raise SystemExit('FAIL: those left here at a switch\n' + output[-2000:])
        print('PASS: switching here: a custom one left who does not roam stays; someone of the game\'s own played, the one before stays where they stood')
        # Choosing on the screen: the one played chosen again where they live
        # changes nothing; someone here played, everyone else stays where they
        # stood; a custom one left here chosen again plays from where he
        # stood; someone chosen aboard the plane leaves the one before at the
        # airport it was boarded at (where the cabin is exported).
        chosen = re.search(r'(\d+) chosen again where they live as they were, (\d+) played here with everyone else where they stood, (\d+) custom chosen again where he stood, (\d+) of (\d+) chosen aboard left at the stop', output)
        if not chosen or chosen.group(1) != '1' or chosen.group(2) != '1' or chosen.group(3) != '1' or chosen.group(4) != chosen.group(5):
            raise SystemExit('FAIL: choosing on the character screen\n' + output[-2000:])
        print(f'PASS: choosing on the character screen: the one played chosen again where they live, as they were; someone here played, everyone else where they stood; a custom one left here chosen again, from where he stood; {chosen.group(4)} chosen aboard, the one before left at the stop')
        # (The same person as the one played, another game's of the same
        # name, chosen where they live with the one played there: the one
        # before not left beside them, but gone home among the wanderers.)
        twin = re.search(r'(\d+) of (\d+) the same person as the one played chosen there \(the one before gone home, not beside them\)', output)
        if not twin or twin.group(1) != twin.group(2) or (twins and twin.group(2) != '1'):
            raise SystemExit('FAIL: the same person as the one played chosen\n' + output[-2000:])
        print(f'PASS: {twin.group(1)} of {twin.group(2)} the same person as the one played (another game\'s) chosen there: played, the one before gone home, not beside them')
        # Sith Ewok 3's moves (0200): L once a force grab (after the wait for
        # a second), L twice a swing, F force lightning, L once put away (a
        # walk stopped first); heckled and answered (written lines, a stand-in
        # model's, written when it is slow); not played, a show near the one
        # played now and then, none far away or walking. Crispy 2's pee: P
        # (a walk stopped), a puddle behind him either way he faces, dried to
        # a stain, kept (back again, saved and read back, 12 a place at most);
        # not played, on his own.
        output = sandbox(exe, worlds, 'moves', shots, tmp)
        m = re.search(r"selftest moves: (\d+) keys, (\d+) walks stopped, (\d+) heckled in written lines \((\d+) answered, (\d+) in Ewokese\), "
                      r"(\d+) with the model's lines, (\d+) written when it is slow, 1 waiting for others, (\d+) shows \((\d+) saber, (\d+) lightning\), (\d+) held far away or walking; "
                      r"Crispy 2: (\d+) pees .*?, (\d+) stains kept .*?, (\d+) on his own, 6 cut short.*?, 0 failed", output)
        if not m or int(m.group(1)) != 6 or int(m.group(3)) < 1 or int(m.group(4)) < 1 or int(m.group(6)) < 1 or int(m.group(7)) < 1 or int(m.group(9)) < 1 or int(m.group(10)) < 1 \
                or int(m.group(12)) != 2 or int(m.group(13)) != 3 or int(m.group(14)) != 1:
            raise SystemExit('FAIL: moves\n' + output[-2000:])
        print(f'PASS: Sith Ewok 3: {m.group(1)} keys (force grab, swing, lightning lit and not, put away by hand; {m.group(2)} walks stopped first); '
              f'heckled and answered (written, the model\'s, written when it is slow); {m.group(8)} shows not played ({m.group(9)} saber, {m.group(10)} lightning), held far away or walking; '
              f'Crispy 2: P (a walk stopped, a puddle behind him either way, dried to a stain), stains kept (back again, saved and read back, 12 at most), on his own; '
              f'cut short (as big as it got; none before his leg was up), drying on when entered again, his while begun again when played')
        # On a map or a floor plan (no floor there) no pee, no moves and
        # nothing lit (Sith Ewok 2's either; lit already, put away there by
        # him and Sith Ewok 3), the one played told so, none by those left
        # there; at a place's limit a pee let go before the leg is up lets no
        # stain go; a save during a pee (the app put away, then closed) holds
        # none of it, its stain saved as it ends; a walk asked for after L once goes on; Sith Ewok 2 and 3
        # switched from lit put it away beside the one played (the mansion's
        # New kid too); a show heckled by someone else, never the one played.
        left = re.search(r"(\d+) of (\d+) maps and floor plans \(no pee, no moves, nothing lit, said so; put away there; none by those left there\), (\d+) at a place's limit .*?, "
                         r"(\d+) saved during a pee \(none of it\) and as it ended, (\d+) walks asked for after L once gone on, (\d+) of 2 put away beside when switched from lit, "
                         r"(\d+) of (\d+) at the mansion's New kid, (\d+) shows heckled by someone else only, 0 failed", output)
        if not left or left.group(1) != left.group(2) or any(left.group(i) != '1' for i in (3, 4, 5, 9)) or left.group(6) != '2' \
                or left.group(7) != left.group(8) or ((worlds/'maniac-1.svw').exists() and left.group(7) != '2'):
            raise SystemExit('FAIL: moves (maps, the stains\' limit, a save during a pee, a walk after L once, switched from lit, the heckler)\n' + output[-2000:])
        print(f'PASS: on {left.group(1)} maps and floor plans no pee, no moves and nothing lit (said so; put away there; none by those left there); no stain let go at a place\'s limit for a pee let go before the leg is up; '
              f'a save during a pee holds none of it, its stain saved as it ends; a walk asked for after L once goes on; Sith Ewok 2 and 3 switched from lit put it away beside ({left.group(7)} at New kid); '
              f'a show heckled by someone else, never the one played')
        # The camera (a stand-in for the iPhone's Photos): photos of the scene
        # and of the screen, a selfie of three, held still while asked.
        output = sandbox(exe, worlds, 'camera', shots, tmp)
        m = re.search(r'selftest camera: clean (\d+)x(\d+), full (\d+)x(\d+), selfie (\d+) shots (\d+)x(\d+)', output)
        if not m or int(m.group(5)) != 3:
            raise SystemExit('FAIL: camera\n' + output[-2000:])
        print(f'PASS: camera: a photo of the scene ({m.group(1)}x{m.group(2)}), of the screen ({m.group(3)}x{m.group(4)}), a selfie of three ({m.group(6)}x{m.group(7)}), held still')
        # (Aboard the plane, the camera panned away from the one played: a
        # selfie all the same, they seated again after.)
        aboard = re.search(r'(\d+) of (\d+) aboard with the camera panned away', output)
        if not aboard or aboard.group(1) != aboard.group(2):
            raise SystemExit('FAIL: camera aboard\n' + output[-2000:])
        if aboard.group(2) != '0':
            print('PASS: camera aboard the plane, panned away from the one played: a selfie all the same, seated again after')
        # The tour: every place installed a stop, the whole of it at 16x.
        output = sandbox(exe, worlds, 'tour', shots, tmp)
        m = re.search(r'selftest tour: (\d+) stops \((\d+) on foot, (\d+) warped, (\d+) not shown\)', output)
        if not m:
            raise SystemExit('FAIL: tour\n' + output[-2000:])
        stops, foot, warped, refused = (int(m.group(i)) for i in range(1, 5))
        # (Not The Dig's subway cars, nor the insides of rides, from 0198:
        # kWorldRideScenes, Zak's plane cabin and van cockpit; nor, from 0240,
        # the close-ups, kWorldCloseUps: the mansion's wall safe's keypad, from
        # 0242 its telescope's views, from 0248 its TV's film, from 0257 the
        # police headquarters' film after the radio's call, from 0287 Dr
        # Fred's high score on Meteor Mess, from 0288 the talk show's and the
        # Edsel's flight and space films; from 0317 The Dig's Pen Ultimate's
        # screen, room 79, a close-up its tap shows, no place; from 0321 the
        # Flying Pig's inside, room 17, a close-up its tap shows; from 0340 the
        # Last Crusade's Grail diary's page, room 75, the screen its Open shows
        # in a reading room, no place; from 0361 The Dig's MU spire's light
        # bridge's controls, room 35, the close-up its tap shows; from 0367 the
        # other four spires' controls, rooms 51, 59, 69 and 76, likewise; from
        # 0405 The Dig's pool creature's bones' screen, room 36, the close-up
        # the loose bones' tap shows, no place; from
        # 0416 the nexus door's lock, room 96, the close-up its panel's tap
        # shows, and the purple rod's engravings, room 50, the screen its verb
        # shows carried, no places; from
        # 0417 the power room's probe's program, room 107, the screen its
        # control panel's tap shows, no place; from
        # 0424 Day of the Tentacle's VCR, room 35, the close-up shown from Dr.
        # Fred's office, no place; from 0475 Zak's markings' grid, room 48, the
        # close-up its markings show, no place; from 0483 The Curse's duelling
        # field, room 24, the screen shown from the clearing's way to it, 588,
        # no place; from 0487 The Dig's lab's panel's close-up, room 74, the
        # close-up its tap shows (counted here from 0515); from 0530 Fate of
        # Atlantis's book's pages, room 83, the screen its Look shows carried,
        # no place; from 0531 its stone lock, room 81, the screen the Thera
        # dig's stone shows lit, no place; from 0634 Full Throttle's safe's screen,
        # room 63, the close-up its panel's tap shows (kWorldDialPads), no place.)
        insides = {'atlantis-81.svw', 'atlantis-83.svw', 'dig-17.svw', 'dig-35.svw', 'dig-36.svw', 'dig-51.svw', 'dig-59.svw', 'dig-69.svw', 'dig-76.svw', 'dig-79.svw', 'indy3-75.svw', 'zak-11.svw', 'zak-30.svw', 'maniac-43.svw', 'maniac-34.svw', 'maniac-35.svw', 'maniac-40.svw', 'maniac-32.svw', 'maniac-39.svw',
                   'maniac-42.svw', 'maniac-46.svw', 'maniac-48.svw', 'dig-50.svw', 'dig-96.svw', 'dig-107.svw', 'tentacle-35.svw', 'zak-48.svw', 'comi-24.svw', 'dig-74.svw', 'dig-40.svw', 'dig-98.svw', 'dig-99.svw'} | ({'ft-63.svw'} if exported_since(worlds, 'ft', 54) else set())
        svw = len([f for f in worlds.glob('*.svw') if f.stat().st_size and re.fullmatch(r'[a-z0-9]+-\d+\.svw', f.name) and f.name not in insides])
        if stops != svw or foot * 2 < stops:
            raise SystemExit(f'FAIL: tour: {stops} stops of {svw} places, {foot} on foot')
        unreached = int(re.search(r'(\d+) doors not reached', output).group(1))
        across = int(re.search(r'(\d+) gone through from as near as the walk boxes allow', output).group(1))
        if unreached * 100 > foot or not 0 < across * 10 < foot:
            raise SystemExit(f'FAIL: tour: {unreached} doors not reached, {across} from as near as the walk allows, for {foot} on foot')
        print(f'PASS: tour: {stops} stops ({foot} on foot, {warped} warped, {refused} not shown, {unreached} doors not reached, '
              f'{across} through from as near as the walk boxes allow); its controls; back where it began')
        # (From 0252) Begun upstairs in the mansion (room 38) and stopped at
        # its hall (room 12): the way home starts no timed event (the package).
        if all((worlds/f'maniac-{r}.svw').exists() for r in (12, 38)):
            if "stopped at the mansion's hall, begun upstairs: home, no timed event started" not in output:
                raise SystemExit('FAIL: tour: a timed event started by the way home\n' + output[-2000:])
            print('PASS: tour stopped at the mansion\'s hall, begun upstairs: home, no timed event started')
        # (From 0204) Begun past a door with no way back: the arrow back again
        # once it ends; a sentence half made while paused let go on Play; the
        # van asked for where it isn't, the tour on.
        wk = re.search(r'tour way back: (\d+) kept through a tour \((\d+) a half sentence let go on Play, (\d+) the van asked for elsewhere and the tour on\)', output)
        if not wk or (int(b.group(1)) and wk.group(1) != '1') or (wk.group(1) == '1' and (wk.group(2) != '1' or wk.group(3) != '1')):
            raise SystemExit('FAIL: tour: the way back, Play, the van\n' + output[-2000:])
        if wk.group(1) == '1':
            print('PASS: tour begun past a door with no way back: the arrow back there again once it ends; a half sentence let go on Play; the van asked for where it isn\'t, the tour going on')
        # The rides: The Dig's tram, every line both ways (when The Dig is
        # there); Zak's (when Zak is), each part on its own.
        cars = len(list(worlds.glob('dig-*-car.svw')))
        if cars or (worlds/'zak-3.svw').exists():
            # (The first line's car left at its second station last time: read
            # back so at launch.)
            output = sandbox(exe, worlds, 'rides', shots, tmp, extra='scummverse_sandbox_tram_parked=2\n')
            m = re.search(r'selftest rides: (\d+) tram stations, (\d+) rides, (\d+) waited', output)
            if not m or 'selftest PASS' not in output:
                raise SystemExit('FAIL: rides\n' + output[-2000:])
            if 'tram cars kept as left: 2' not in output:
                raise SystemExit('FAIL: where the tram cars stood not read back\n' + output[-2000:])
            if cars:
                if int(m.group(1)) != cars or int(m.group(2)) * 2 != cars or int(m.group(3)) * 2 != cars:
                    raise SystemExit('FAIL: The Dig\'s tram\n' + output[-2000:])
                print(f'PASS: The Dig\'s tram: {m.group(1)} stations, called from the ledge, ridden {m.group(2)} times, waiting {m.group(3)} times')
                # (Someone following rides along, out of sight with the one played.)
                t = re.search(r'(\d+) trams with someone following', output)
                if not t or t.group(1) != m.group(2):
                    raise SystemExit('FAIL: someone following not along on The Dig\'s tram\n' + output[-2000:])
                print('PASS: someone following rides The Dig\'s tram along, out of sight with the one played')
            # Zak's rides: the bus and the Mars tram both ways, a plane to every
            # airport, one missed by walking off (a tap away), a door over the
            # bus's stop tapped (the door), a plane's list closed, left
            # unanswered, walked off from and gone elsewhere from.
            z = re.search(r'(\d+) bus and tram rides, (\d+) flights, (\d+) missed, (\d+) door taps beside rides, (\d+) lists closed', output)
            airports = len([r for r in range(141, 150) if (worlds/f'zak-{r}.svw').exists()])
            if (worlds/'zak-3.svw').exists():
                if not z or int(z.group(1)) != 4 or int(z.group(2)) != airports or int(z.group(3)) != 1 or int(z.group(4)) < 1 or int(z.group(5)) != 4:
                    raise SystemExit('FAIL: Zak\'s rides\n' + output[-2000:])
                print(f'PASS: Zak\'s rides: the bus and the Mars tram both ways, {z.group(2)} flights (each airport, chosen from the list), one missed, '
                      f'{z.group(4)} doors over where rides are boarded, 4 lists closed or withdrawn')
                # (Someone following rides the bus along, off beside the one played.)
                f = re.search(r'(\d+) ridden with someone following', output)
                if not f or f.group(1) != '1':
                    raise SystemExit('FAIL: someone following not along on the bus\n' + output[-2000:])
                print('PASS: someone following rides the bus along (out of sight with the one played, not walking about the stop) and gets off beside the one played')
                # (From 0198) Each flight seen from Zak's plane cabin where it is
                # exported: the one played seated, on the first those following
                # (up to five) seated too, each seen with their head where the
                # painted passengers' are, Fate of Atlantis' camel (where
                # exported) in its seated pose, a selfie aboard keeping them
                # seated, nobody getting up; a tour begun aboard going home to
                # the stop.
                c = re.search(r'(\d+) flights seen from the cabin \((\d+) following seated, (\d+) in their seated pose, (\d+) crammed in\), (\d+) tours begun aboard home at the stop', output)
                if (worlds/'zak-11.svw').exists():
                    camel = (worlds/'atlantis-c93.svc').exists()
                    if not c or c.group(1) != z.group(2) or int(c.group(2)) < 2 or (camel and (c.group(3) != '1' or c.group(4) != '1')) or c.group(5) != '1':
                        raise SystemExit('FAIL: flights seen from the cabin\n' + output[-2000:])
                    print(f'PASS: {c.group(1)} flights seen from the cabin, the one played seated; {c.group(2)} following seated on the first as Maniac\'s own engine seats them, seen'
                          + (', the camel in its seated pose, crammed in too big for the seat' if camel else '') + '; a selfie aboard; a tour begun aboard home at the stop')
            # The Shuttle Bug: Mars to Melee Island and back, and there again
            # (when both are there); drawn there and boarded by a tap on it
            # when Maniac has taken its picture (zak-van.svv).
            v = re.search(r'(\d+) van flights, (\d+) by a tap on it', output)
            if (worlds/'zak-185.svw').exists() and (worlds/'monkey-33.svw').exists():
                drawn = (worlds/'zak-van.svv').exists()
                if not v or int(v.group(1)) != 3 or int(v.group(2)) != int(drawn):
                    raise SystemExit('FAIL: the Shuttle Bug\n' + output[-2000:])
                print('PASS: the Shuttle Bug: from its door on Mars to Melee Island, ' + ('drawn there beside the one played, boarded by a tap on it' if drawn else 'from the menu there (no picture of it taken yet)')
                      + ', back to Mars (not drawn over its own picture), to Melee again (drawn where it landed); not where it is not')
                k = re.search(r'(\d+) van flights from the cockpit', output)
                if (worlds/'zak-30.svw').exists():
                    if not k or k.group(1) != '3':
                        raise SystemExit('FAIL: van flights from the cockpit\n' + output[-2000:])
                    print('PASS: every van flight seen from its cockpit, the one played at the controls unseen')
                # (Asked for on the way on the Mars tram: not now; parked where
                # is no longer installed: back at its own site.)
                r = re.search(r'(\d+) van checks', output)
                if not r or r.group(1) != '2':
                    raise SystemExit('FAIL: the Shuttle Bug asked for on the way, or parked where is not installed\n' + output[-2000:])
                print('PASS: the Shuttle Bug not boarded on the way on the Mars tram; called home from a place no longer installed')
                # (From 0212) Parked at each of its sites, no door's middle under
                # it; in the plane's cabin everyone seated seen whole in the flight.
                # Standing on the floor too: the walk to its door ends at it (not,
                # as at Atlantis's Azores before, 126 pixels away).
                sv = re.search(r'rides seen: (\d+) flights with everyone seated seen whole, (\d+) of (\d+) van sites with no door\'s middle under the van, (\d+) with it on the floor', output)
                if not sv or sv.group(2) != sv.group(3) or sv.group(4) != sv.group(3) or ((worlds/'zak-11.svw').exists() and sv.group(1) == '0'):
                    raise SystemExit('FAIL: the van over doors or off the floor, or someone seated aboard never seen\n' + output[-2000:])
                print(f'PASS: the Shuttle Bug at each of its {sv.group(3)} sites off the doors\' middles (smaller where it must be), on the floor; {sv.group(1)} flights with everyone seated seen whole (the camera across them)')
        relaunch(exe, worlds, tmp)
    switch(a.data.resolve(), worlds, a.frames)
    # A cache whose place cannot be read: back to Maniac all the same.
    with tempfile.TemporaryDirectory(prefix='scummverse-broken-', dir=ROOT/'build') as broken:
        (Path(broken)/'monkey-33.svw').write_bytes(b'SVW3 not a scene')
        switch(a.data.resolve(), Path(broken), a.frames, broken=True)
    switch(a.data.resolve(), worlds, a.frames, story=True)
    switch(a.data.resolve(), worlds, a.frames, stopped=True)
    switch(a.data.resolve(), worlds, a.frames, restored=True)
    print('PASS: sandbox engine')
