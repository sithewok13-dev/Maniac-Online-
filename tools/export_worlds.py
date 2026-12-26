#!/usr/bin/env python3
"""Export other-world scenes and characters from privately supplied games, like the iOS app.

Builds a temporary Documents folder with maniac/ and one folder per game
(named as in common/scummverse_world_catalog.h), runs the real binary, which
exports each new game once before starting Maniac, and copies the resulting
worlds/ cache to build/worlds. Game data and the cache stay in ignored folders.

Usage: tools/export_worlds.py game-data/mm-dos monkey2=game-data/monkey2-vga ...
"""
import argparse
import shutil
import subprocess
import sys
import tempfile
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('maniac', type=Path)
    p.add_argument('games', nargs='+', help='folder=path pairs, e.g. monkey2=game-data/monkey2-vga')
    p.add_argument('--binary', type=Path, default=ROOT/'build/null/scummvm')
    p.add_argument('--out', type=Path, default=ROOT/'build/worlds')
    p.add_argument('--timeout', type=int, default=14400, help='seconds before giving up (from 0687: 4 h; a full export passed 1 h)')
    a = p.parse_args()
    with tempfile.TemporaryDirectory(prefix='scummverse-documents-', dir=ROOT/'build') as tmp:
        docs = Path(tmp)
        (docs/'maniac').symlink_to(a.maniac.resolve())
        for pair in a.games:
            folder, path = pair.split('=', 1)
            (docs/folder).symlink_to(Path(path).resolve())
        (docs/'scummvm.ini').write_text('[scummvm]\n')
        # No console: an engine error ends the run instead of waiting for input.
        proc = subprocess.Popen([str(a.binary.resolve()), '--config=scummvm.ini'], cwd=docs,
                                stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        # Exports finish, then Maniac starts and runs until stopped.
        lines = []
        started = time.time()
        deadline = started + a.timeout
        timed_out = False
        for line in proc.stdout:
            lines.append(line)
            if "target 'maniac'" in line:
                break
            if time.time() > deadline:
                timed_out = True
                break
        proc.terminate()
        try:
            proc.wait(timeout=10)
        except subprocess.TimeoutExpired:
            proc.kill()
        log = ''.join(lines)
        if timed_out:
            # (From 0687: said, not only seen later as missing files.)
            print(f'ERROR: the export was stopped after --timeout {a.timeout} s before it finished; '
                  'the games after the last one written are missing. Give a larger --timeout.', file=sys.stderr)
            return 1
        (ROOT/'build/export-worlds.log').write_text(log)
        cache = docs/'worlds'
        exported = sorted(f.name for f in cache.glob('*.svw')) if cache.exists() else []
        guests = sorted(f.name for f in cache.glob('*.svc')) if cache.exists() else []
        markers = sorted(f.name for f in cache.glob('*.svx')) if cache.exists() else []
        panels = sorted(f.name for f in cache.glob('*.svi')) if cache.exists() else []
        things = sorted(f.name for f in cache.glob('*.svo')) if cache.exists() else []
        fights = sorted(f.name for f in cache.glob('*.svd')) if cache.exists() else []  # (from 0298: kWorldDuels)
        talks = sorted(f.name for f in cache.glob('*.svq')) if cache.exists() else []  # (from 0302: kWorldTalks)
        marks = sorted(f.name for f in cache.glob('*.svk')) if cache.exists() else []  # (from 0475: kWorldMarkings)
        mines = sorted(f.name for f in cache.glob('*.svm')) if cache.exists() else []  # (from 0631: kWorldMines)
        a.out.mkdir(parents=True, exist_ok=True)
        for name in exported + guests + markers + panels + things + fights + talks + marks + mines:
            shutil.copy2(docs/'worlds'/name, a.out/name)
        for line in log.splitlines():
            if 'SCUMMVERSE_WORLD_EXPORT ' in line or 'SCUMMVERSE_WORLD_GUEST' in line or 'SCUMMVERSE_WORLD_PRESET' in line or 'SCUMMVERSE_WORLD_PANEL' in line or 'SCUMMVERSE_WORLD_THINGS' in line or 'SCUMMVERSE_WORLD_DUEL' in line or 'SCUMMVERSE_WORLD_BOXING' in line or 'SCUMMVERSE_WORLD_FISTS' in line or 'SCUMMVERSE_WORLD_ROAD' in line or 'SCUMMVERSE_WORLD_RIDE' in line or 'SCUMMVERSE_WORLD_TALKS' in line or 'SCUMMVERSE_WORLD_END ' in line or 'SCUMMVERSE_WORLD_MINES' in line or 'world export' in line:
                print(line.strip())
        print(f'{len(exported)} scenes, {len(guests)} characters, {len(panels)} verb panels exported to {a.out} in {time.time() - started:.0f}s')
        # (From 0250: a timed event's first wait (kWorldTimed) not as the
        # script that waits it counts, or not checked, told by the export.)
        timed = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'world things' in line and 'timed event' in line]
        if timed:
            print('\n'.join(timed) + '\nFAIL: a timed event not as its script waits it (common/scummverse_world_catalog.h, kWorldTimed)')
            return 1
        # (From 0298: a fight's numbers (kWorldDuels) not as its scripts have
        # them, told by the export.)
        duels = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'world duel' in line and 'not as its script' in line]
        if duels:
            print('\n'.join(duels) + '\nFAIL: insult sword fighting not as its scripts have it (common/scummverse_world_catalog.h, kWorldDuels)')
            return 1
        # (From 0364: a game's boxing (kWorldBoxings) not as its scripts set
        # it, told by the export.)
        boxing = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'world boxing' in line and 'not as its script' in line]
        if boxing:
            print('\n'.join(boxing) + '\nFAIL: boxing not as its scripts set it (common/scummverse_world_catalog.h, kWorldBoxings)')
            return 1
        # (From 0471: a game's trials (kWorldTrials) not as its scripts play
        # them, told by the export.)
        trials = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'world trials' in line and 'not as its script' in line]
        if trials:
            print('\n'.join(trials) + '\nFAIL: a trial not as its scripts play it (common/scummverse_world_catalog.h, kWorldTrials)')
            return 1
        # (From 0426: a game's flight (kWorldFlights) not as its scripts have
        # it, told by the export.)
        flight = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'world flight' in line and 'not as its script' in line]
        if flight:
            print('\n'.join(flight) + '\nFAIL: a flight not as its scripts have it (common/scummverse_world_catalog.h, kWorldFlights)')
            return 1
        # (From 0574: a game's cockpit (kWorldCockpits) not as its scripts
        # have it, told by the export; an edition without its scripts only
        # without the cockpit, as a flight.)
        cockpit = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and ('world cockpit' in line or 'cockpit skipped' in line) and 'not as its script' in line]
        if cockpit:
            print('\n'.join(cockpit) + '\nFAIL: a cockpit not as its scripts have it (common/scummverse_world_catalog.h, kWorldCockpits)')
            return 1
        # (From 0466: a game's fist fights (kWorldFistFights) not as its
        # scripts set them, told by the export.)
        fists = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'world fists' in line and 'not as its script' in line]
        if fists:
            print('\n'.join(fists) + '\nFAIL: fist fights not as their scripts set them (common/scummverse_world_catalog.h, kWorldFistFights)')
            return 1
        # (From 0502: a things file's limits reached, told by the export: a
        # mark past the most a file holds, answers with a value kept past the
        # most or cut short (values left, later steps, their ticks, lines), a
        # row of marks and a second value in a file not wide, two values kept
        # filed alike by their low byte. Before, each was left out without a
        # word.)
        limits = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'world things' in line and 'things file limits' in line]
        if limits:
            print('\n'.join(limits) + '\nFAIL: a things file\'s limits reached (common/scummverse_panel_engine.h, kMostMarks, kMostValued, kMostLeaves, kMostLaterSteps, kMostLaterTicks, kMostLines, valueKey)')
            return 1
        # (From 0590: a money its thing counts (kWorldMoneys) given by an
        # answer no row files, told by the export.)
        moneys = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and '(kWorldMoneys)' in line and 'not as its script' in line]
        if moneys:
            print('\n'.join(moneys) + '\nFAIL: a money counted by its thing given by an answer not filed so (common/scummverse_world_catalog.h, kWorldMoneys)')
            return 1
        # (From 0624: an answer that ends its game (kWorldGameEnds) not as its
        # script has it, told by the export.)
        ends = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'kWorldGameEnds' in line and 'not as its script' in line]
        if ends:
            print('\n'.join(ends) + '\nFAIL: an end not as its script has it (common/scummverse_world_catalog.h, kWorldGameEnds)')
            return 1
        # (From 0628a: an end's closing scenes (kWorldEndScenes) not as its
        # script plays them, told by the export.)
        endScenes = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'kWorldEndScenes' in line and 'not as its script' in line]
        if endScenes:
            print('\n'.join(endScenes) + '\nFAIL: an end\'s closing scenes not as its script plays them (common/scummverse_world_catalog.h, kWorldEndScenes)')
            return 1
        # (From 0374: a door's lock (kWorldDoorLocks) not as its script has
        # it, told by the export.)
        locks = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'kWorldDoorLocks' in line and 'not as its script' in line]
        if locks:
            print('\n'.join(locks) + '\nFAIL: a door\'s lock not as its script has it (common/scummverse_world_catalog.h, kWorldDoorLocks)')
            return 1
        # (From 0376: a capture (kWorldCaptures) not as its script has it, or
        # not checked at all where its game's export is 0376's, told by the
        # export.)
        captures = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'kWorldCaptures' in line and 'not as its script' in line]
        if captures:
            print('\n'.join(captures) + '\nFAIL: a capture not as its script has it (common/scummverse_world_catalog.h, kWorldCaptures)')
            return 1
        # (From 0377: a place tied up in (kWorldTieds) not as its scripts have
        # it, told by the export.)
        tieds = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'kWorldTieds' in line and 'not as its script' in line]
        if tieds:
            print('\n'.join(tieds) + '\nFAIL: a place tied up in not as its scripts have it (common/scummverse_world_catalog.h, kWorldTieds)')
            return 1
        # (From 0630: a remote-controlled car (kWorldRcDrives) not as its
        # scripts drive it, told by the export.)
        rcs = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'world rc:' in line and 'not as its script' in line]
        if rcs:
            print('\n'.join(rcs) + '\nFAIL: a remote-controlled car not as its scripts drive it (common/scummverse_world_catalog.h, kWorldRcDrives)')
            return 1
        # (From 0633: a counter's blink and the kick it times
        # (kWorldBlinkWindows) not as its scripts have them, told by the export.)
        blinks = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'world blink:' in line and 'not as its script' in line]
        if blinks:
            print('\n'.join(blinks) + '\nFAIL: a counter\'s blink or its kick not as its scripts have them (common/scummverse_world_catalog.h, kWorldBlinkWindows)')
            return 1
        # (From 0636: a grab window (kWorldGrabWindows) or a deadline
        # (kWorldDeadlines) not as its scripts have them, told by the export.)
        timed636 = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and ('world grab:' in line or 'world deadline:' in line) and 'not as its script' in line]
        if timed636:
            print('\n'.join(timed636) + '\nFAIL: a grab window or a deadline not as its scripts have them (common/scummverse_world_catalog.h, kWorldGrabWindows, kWorldDeadlines)')
            return 1
        # (From 0634: a safe of dials (kWorldDialPads) not as its scripts have
        # it, its codes, its boxes or its enter box's presses, told by the
        # export, which never tells the codes.)
        pads = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'world dial pad:' in line and 'not as its script' in line]
        if pads:
            print('\n'.join(pads) + '\nFAIL: a safe of dials not as its scripts have it (common/scummverse_world_catalog.h, kWorldDialPads)')
            return 1
        # (From 0634 too: two switches checked by a clock (kWorldTimedChecks)
        # not as their scripts have them.)
        timed = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'world timed check:' in line and 'not as its script' in line]
        if timed:
            print('\n'.join(timed) + '\nFAIL: switches checked by a clock not as their scripts have them (common/scummverse_world_catalog.h, kWorldTimedChecks)')
            return 1
        # (From 0479: a climb (kWorldClimbs) not as its scripts play it.)
        climbs = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'kWorldClimbs' in line and 'not as its scripts' in line]
        if climbs:
            print('\n'.join(climbs) + '\nFAIL: a climb not as its scripts play it (common/scummverse_world_catalog.h, kWorldClimbs)')
            return 1
        # (From 0529: a place's passes (kWorldRoomSequences) not as its scripts
        # play them.)
        sequences = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'kWorldRoomSequences' in line and 'not as its scripts' in line]
        if sequences:
            print('\n'.join(sequences) + '\nFAIL: a place\'s passes not as its scripts play them (common/scummverse_world_catalog.h, kWorldRoomSequences)')
            return 1
        # (From 0388: a road's handler (kWorldRoads) not as INSANE's, run
        # headless by the export.)
        road = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'world road' in line and "not as INSANE's" in line]
        if road:
            print('\n'.join(road) + "\nFAIL: the road's fights not as INSANE's (common/scummverse_duel.cpp, Duel::roadFrame)")
            return 1
        # (From 0389: a ride (kWorldRoadRides) with no end that settles, or
        # its results (kWorldRoadResults) not as global 82's own code reads
        # and writes them, or a thing it gives unnamed.)
        ride = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'world ride' in line and 'not as its scripts have it' in line]
        if ride:
            print('\n'.join(ride) + '\nFAIL: the road ridden not as its scripts play it (common/scummverse_world_catalog.h, kWorldRoadRides, kWorldRoadResults)')
            return 1
        # (From 0631: a minefield (kWorldMines) not as its scripts lay and
        # play it, told by the export.)
        minefield = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'world mines' in line and 'not as its scripts have it' in line]
        if minefield:
            print('\n'.join(minefield) + '\nFAIL: the minefield not as its scripts lay and play it (common/scummverse_mines.cpp, kWorldMines)')
            return 1
        # (From 0302: a conversation (kWorldTalks), its money (kWorldMoneys) or
        # a door's or an entry's value (kWorldDoorValues, kWorldEntryValues)
        # not as its scripts play it, told by the export: an unbounded talk, a
        # choice a tap does not take, money not told apart at one count.)
        # (From 0320 also a talk's own values not setting its choices aside as
        # its scripts do, kWorldTalkOnces, and an entry not turning its value,
        # kWorldEntryTurns; from 0487 an entry not setting its value by a
        # thing carried, kWorldEntryCarrieds.)
        talked = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'world talks' in line and 'not as its scripts' in line]
        # (From 0316 also a door's way by values kept, kWorldValueWays, not as
        # its script takes the one played, told so.)
        # (From 0304 also a game's talks file not written at all: its ways of
        # beginning by several values, as its export files them, not a whole
        # file.)
        talked += [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'world export' in line and 'talks skipped' in line and '(stopped)' not in line]
        if talked:
            print('\n'.join(talked) + '\nFAIL: a conversation not as its scripts play it (common/scummverse_world_catalog.h, kWorldTalks, kWorldMoneys, '
                  'kWorldDoorValues, kWorldEntryValues, kWorldValueWays, kWorldTalkOnces, kWorldEntryTurns, kWorldEntryCarrieds)')
            return 1
        # (From 0300: a thing a place's entry draws each time, or a class a
        # value kept comes with, not as its scripts have them, told by the
        # export.)
        # (From 0303 also a thing its start gives in a room no place exports
        # not as its start gives it, kWorldStartThings; from 0308
        # a thing its game draws as an actor not drawn so, kWorldActorThings;
        # from 0312 a place a value's arrival wades into not reached so,
        # kWorldValueArrivals' `wade`; from 0316 a
        # place's doors by the side its entry reads, kWorldEntriesFrom; from
        # 0319 what the script setting a value kept sets with it,
        # kWorldValuesWith; a cut-scene that comes back not back,
        # kWorldComesBacks; a chase not as its scripts catch, kWorldChases;
        # from 0320 a wait played on not as its script waits, or none played on
        # past it, kWorldWaitedOns; from 0338 a value not turned as its place is
        # left, kWorldLeftValues, and a way by values kept of a game no talks
        # file checks, kWorldValueWays; from 0339 a Loom draft used not as its
        # scripts use it, kWorldDraftUses. From 0344 a cut-scene that comes back
        # told as the export tells it, its frames before the name: "(room N after
        # N frames, kWorldComesBacks)"; before, that line was not caught; from 0348
        # notes taught not as its scripts teach them, kWorldNotesLearned; from 0379
        # a walk box's own answer not played so, kWorldBoxAnswers; from 0400 a
        # thing given from a room no place exports not named there,
        # kWorldGivenFroms; from 0401 what a talk of Sam & Max's gives not
        # carried as its game's pick up takes it, kWorldTalks; from 0419 one
        # of its people an answer shows a while elsewhere not shown so, or
        # their costume not written, kWorldAnswerShows; from 0433 a class
        # kept that its game's start has kept at 1, a row the wrong way
        # round, kWorldKeptClasses; from 0437 a row not played in its
        # place's scene, kWorldRowScenes; from 0571 where one of the cast
        # stands by a value, kWorldCastSpots, and a place's bar on its taps,
        # kWorldWalkClamps; from 0635 a row of kWorldGoesOn played
        # by values kept never filed going on, Full Throttle's.)
        rows = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'world things' in line and
                ('(kWorldEntryPictures)' in line or '(kWorldValueClasses)' in line or '(kWorldPutBacks)' in line or '(kWorldStartThings' in line or
                 '(kWorldActorThings)' in line or ('wading in' in line and '(kWorldValueArrivals)' in line) or '(kWorldEntriesFrom)' in line or
                 '(kWorldValuesWith)' in line or 'kWorldComesBacks)' in line or 'kWorldAnswerShows)' in line or '(kWorldChases)' in line or '(kWorldWaitedOns)' in line or
                 '(kWorldLeftValues' in line or '(kWorldLeftSets' in line or '(kWorldSessionHolds)' in line or '(kWorldMachines)' in line or '(kWorldPatrolPanels)' in line or '(kWorldEndGathers)' in line or '(kWorldSessionEnds)' in line or '(kWorldGoesOn)' in line or '(kWorldSessions)' in line or '(kWorldValueWays)' in line or '(kWorldDraftUses)' in line or '(kWorldGoesWith)' in line or '(kWorldCarriedTakes)' in line or '(kWorldNotesLearned)' in line or '(kWorldBoxAnswers)' in line or '(kWorldGivenFroms)' in line or '(kWorldTalks:' in line or '(kWorldKeptClasses:' in line or '(kWorldRowScenes)' in line or
                 '(kWorldPresetInstanceVars)' in line or '(kWorldCastSpots)' in line or '(kWorldWalkClamps)' in line or ('(kWorldGoesOn)' in line and 'not as its scripts have it' in line))]  # (from 0571 where one of the cast stands, a place's bar; from 0563 a pseudo room's own rows not as its arrival leaves them)
        if rows:
            print('\n'.join(rows) + '\nFAIL: a place\'s entry, a freeing, a thing put back, one its start gives, one drawn as an actor, a place waded into, what a value comes with, '
                  'a cut-scene that comes back, a chase, a wait played on, a value turned as a place is left, a way by values kept, a draft used, a walk into a box, a thing given from no place, a class kept, a row in its place\'s scene, a pseudo room\'s own rows, where one of the cast stands, a place\'s bar or a row going on not as its scripts have it (common/scummverse_world_catalog.h, '
                  'kWorldEntryPictures, kWorldValueClasses, kWorldPutBacks, kWorldStartThings, kWorldActorThings, kWorldValueArrivals, kWorldEntriesFrom, kWorldValuesWith, kWorldComesBacks, '
                  'kWorldChases, kWorldWaitedOns, kWorldLeftValues, kWorldValueWays, kWorldDraftUses, kWorldNotesLearned, kWorldBoxAnswers, kWorldGivenFroms, kWorldAnswerShows, kWorldKeptClasses, kWorldRowScenes, kWorldPresetInstanceVars, kWorldCastSpots, kWorldWalkClamps, kWorldGoesOn)')
            return 1
        # (From 0317 a thing's own tap that does not show its screen
        # (kWorldOwnTaps), or a call of it not played or not recorded
        # (kWorldCalls), told by the export; so too a screen not exported.)
        # (From 0321 also an inside not shown, kWorldInsides, or a door's tap
        # not played or recorded, kWorldDoorTaps.)
        taps = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and (('world things' in line and ('(kWorldOwnTaps)' in line or '(kWorldInsides)' in line or
                ('door ' in line and "'s tap" in line and ('not played' in line or 'not recorded' in line)) or
                ('call ' in line and ' of screen ' in line and ('not played' in line or 'not recorded' in line)))) or ('world export' in line and 'screen' in line and 'skipped' in line))]
        if taps:
            print('\n'.join(taps) + '\nFAIL: a thing\'s own tap, its screen or a call of it not as its scripts have it (common/scummverse_world_catalog.h, kWorldOwnTaps, kWorldCalls, kWorldInsides, kWorldDoorTaps)')
            return 1
        # (From 0361 a light bridge not as its scripts open it, kWorldLightBridges.)
        bridges = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'world things' in line and '(kWorldLightBridges)' in line]
        if bridges:
            print('\n'.join(bridges) + '\nFAIL: a light bridge not as its scripts open it (common/scummverse_world_catalog.h, kWorldLightBridges)')
            return 1
        # (From 0367 a puzzle not as its check lays it, or its revival not as
        # named, kWorldLaidPuzzles; from 0368 its full revival too, with the
        # canister's class; from 0405 its drag, its rules played against its
        # scripts.)
        laid = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'world things' in line and '(kWorldLaidPuzzles)' in line]
        if laid:
            print('\n'.join(laid) + '\nFAIL: a puzzle not as its check lays it, its revivals not as named, or its drag not as its rules play it (common/scummverse_world_catalog.h, kWorldLaidPuzzles)')
            return 1
        # (From 0416 a lock of dials not as its scripts play it: its code's
        # draws, its dials' taps, its engravings, kWorldDialLocks; from 0591
        # any screen of dials, its codes' effects, every code's engravings,
        # kWorldDialScreens and kWorldDialCodes.)
        dialled = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'world things' in line and ('(kWorldDialLocks)' in line or '(kWorldDialScreens)' in line)]
        if dialled:
            print('\n'.join(dialled) + '\nFAIL: a screen of dials not as its scripts play it (common/scummverse_world_catalog.h, kWorldDialScreens, kWorldDialCodes)')
            return 1
        # (From 0509 a turn lock not as its scripts play it: its code's draws,
        # its handle's pulls and pushes, its thing once, kWorldTurnLocks.)
        turned = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'world things' in line and '(kWorldTurnLocks)' in line]
        if turned:
            print('\n'.join(turned) + '\nFAIL: a turn lock not as its scripts play it (common/scummverse_world_catalog.h, kWorldTurnLocks)')
            return 1
        # (From 0604 a sum of two values kept not read or written as named,
        # kWorldValueSums.)
        summed = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'world things' in line and ('(kWorldValueSums)' in line or '(kWorldAnswerChoices)' in line)]
        if summed:
            print('\n'.join(summed) + '\nFAIL: a sum of two values kept not read or written as named, or a menu choice of an answer not taken (common/scummverse_world_catalog.h, kWorldValueSums, kWorldAnswerChoices)')
            return 1
        # (From 0417 a probe its game moves by a program not as its scripts
        # play it: its hits, its buttons, its runs, kWorldProbes.)
        probed = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'world things' in line and '(kWorldProbes)' in line]
        if probed:
            print('\n'.join(probed) + '\nFAIL: a probe\'s program not as its scripts play it (common/scummverse_world_catalog.h, kWorldProbes)')
            return 1
        # (From 0418 things gathered not as their scripts play it: the taps,
        # the tremor, the rescue, the set, kWorldGatherings.)
        gathered = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'world things' in line and '(kWorldGatherings)' in line]
        if gathered:
            print('\n'.join(gathered) + '\nFAIL: things gathered not as their scripts play it (common/scummverse_world_catalog.h, kWorldGatherings)')
            return 1
        # (From 0452 a taking not as its scripts play it: the revival, the talk's
        # end, kWorldTakings.)
        taken = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'world things' in line and '(kWorldTakings)' in line]
        if taken:
            print('\n'.join(taken) + '\nFAIL: a taking not as its scripts play it (common/scummverse_world_catalog.h, kWorldTakings)')
            return 1
        # (From 0453 a while not as its scripts play it: the bat creatures'
        # film, its timer, the stash's two taps, kWorldWindows.)
        windows = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'world things' in line and '(kWorldWindows)' in line]
        if windows:
            print('\n'.join(windows) + '\nFAIL: a while not as its scripts play it (common/scummverse_world_catalog.h, kWorldWindows)')
            return 1
        # (From 0513 a guardian not as its scripts play him: his coming, his
        # while, the switch that sends him away, his door, kWorldGuardians.)
        guardians = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'world things' in line and '(kWorldGuardians)' in line]
        if guardians:
            print('\n'.join(guardians) + '\nFAIL: a guardian not as its scripts play him (common/scummverse_world_catalog.h, kWorldGuardians)')
            return 1
        # (From 0594 a machine's rounds not as its script plays them: the
        # eye part not starting it, its rounds, their frames, its stop,
        # kWorldMachineRounds.)
        rounds = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'world things' in line and '(kWorldMachineRounds)' in line]
        if rounds:
            print('\n'.join(rounds) + '\nFAIL: a machine\'s rounds not as its script plays them (common/scummverse_world_catalog.h, kWorldMachineRounds)')
            return 1
        # (From 0514 an ending a tap begins not as its scripts play it: its
        # thing's verb not starting its script, its script not reading its
        # value, kWorldEndTaps.)
        endings = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'world things' in line and '(kWorldEndTaps)' in line]
        if endings:
            print('\n'.join(endings) + '\nFAIL: an ending not as its scripts play it (common/scummverse_world_catalog.h, kWorldEndTaps)')
            return 1
        # (From 0483 a thing's untouchable runs not as its place's script plays
        # them: the script not running there, a run or a while between not a
        # sum of its turns, its frame's ticks, kWorldTouchRuns.)
        runs = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'world things' in line and '(kWorldTouchRuns)' in line]
        if runs:
            print('\n'.join(runs) + '\nFAIL: a thing\'s untouchable runs not as its script plays them (common/scummverse_world_catalog.h, kWorldTouchRuns)')
            return 1
        # (From 0488 a value's clock not as its script keeps it: a place's not
        # begun by its entry, not waiting its ticks, or not clearing the value;
        # an answer's script not left waiting its ticks, kWorldValueClocks.)
        clocks = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'world things' in line and '(kWorldValueClocks)' in line]
        if clocks:
            print('\n'.join(clocks) + '\nFAIL: a value\'s clock not as its scripts keep it (common/scummverse_world_catalog.h, kWorldValueClocks)')
            return 1
        # (From 0488 too: a door's walk by a value (kWorldWalkNones) not as its
        # script has it: not filed at its value, or filed at 0.)
        walks = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'kWorldWalkNones' in line and 'not as its script' in line]
        if walks:
            print('\n'.join(walks) + '\nFAIL: a door\'s walk by a value not as its script has it (common/scummverse_world_catalog.h, kWorldWalkNones)')
            return 1
        # (From 0600 a thing touchable now and then not as its script plays
        # it: its open spans, the closed ones between, its passes, its frame's
        # ticks, kWorldBlinks; and a value a place's exit turns not so turned,
        # kWorldLeftSets.)
        blinks = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'world things' in line and ('(kWorldBlinks)' in line or '(kWorldLeftSets' in line or '(kWorldCounts)' in line)] # (from 0601 a count not as its script counts, kWorldCounts)
        if blinks:
            print('\n'.join(blinks) + '\nFAIL: a thing touchable now and then, a value a place\'s exit turns, or a count, not as its scripts play it (common/scummverse_world_catalog.h, kWorldBlinks, kWorldLeftSets, kWorldCounts)')
            return 1
        # (From 0434 an own tap where it is tapped not played or not recorded:
        # The Dig's device at the ramp's clearing, the Pen Ultimate and the
        # device in the alcove by bit 206, kWorldOwnTapPlaces.)
        tapped = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'world things' in line and 'kWorldOwnTapPlaces' in line]
        if tapped:
            print('\n'.join(tapped) + '\nFAIL: an own tap where it is tapped not played as its scripts play it (common/scummverse_world_catalog.h, kWorldOwnTapPlaces)')
            return 1
        # (From 0469 a pond's gators not as its game starts them, kWorldGatorsRows.)
        ponds = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'world things' in line and '(kWorldGatorsRows)' in line]
        if ponds:
            print('\n'.join(ponds) + '\nFAIL: a pond of gators not as its scripts start it (common/scummverse_world_catalog.h, kWorldGatorsRows)')
            return 1
        # (From 0511 a place's colours not dimmed or lit as its entry leaves
        # them by a value kept, kWorldLitPlaces.)
        dims = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'world things' in line and '(kWorldLitPlaces)' in line]
        if dims:
            print('\n'.join(dims) + '\nFAIL: a place\'s colours not dimmed or lit as its entry leaves them (common/scummverse_world_catalog.h, kWorldLitPlaces)')
            return 1
        # (From 0530 a book read on a screen of its own not as its scripts
        # read it, kWorldReadings.)
        readings = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'world things' in line and '(kWorldReadings)' in line]
        if readings:
            print('\n'.join(readings) + '\nFAIL: a book\'s pages not as its scripts show them (common/scummverse_world_catalog.h, kWorldReadings)')
            return 1
        # (From 0531 a lock of stone dials not as its scripts turn and check
        # it, or its pieces not exported, kWorldStoneLocks.)
        stones = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'world things' in line and '(kWorldStoneLocks)' in line]
        if stones:
            print('\n'.join(stones) + '\nFAIL: a lock of stone dials not as its scripts play it (common/scummverse_world_catalog.h, kWorldStoneLocks)')
            return 1
        # (From 0470 a vortex's doors or levers not as its game starts them, kWorldVortexRows.)
        vortices = [line.strip() for line in log.splitlines() if line.startswith('WARNING') and 'world things' in line and '(kWorldVortexRows)' in line]
        if vortices:
            print('\n'.join(vortices) + '\nFAIL: a vortex not as its game starts it (common/scummverse_world_catalog.h, kWorldVortexRows)')
            return 1
        return 0 if exported else 1


if __name__ == '__main__':
    raise SystemExit(main())
