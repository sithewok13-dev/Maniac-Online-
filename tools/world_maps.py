#!/usr/bin/env python3
"""Generate engine/common/scummverse_world_maps.inc: the visitable rooms of
each other-world game, the doors between them, and named entrances to the
areas a game reaches only through its story.

The games the original engine plays itself (HOME: the mansion) come
after them, their rooms and doors read from that engine's own tables
(engines/scumm/scummverse_tour.inc's rooms and scummverse_roaming.inc's
passages: room and object numbers only).

Input is private analysis of the user's own copies (build/foreign/links/
<game>.json: rooms with a kind, door links found in object scripts, and the
reachable set; <game>-vars.json: template instances' door variables). The output holds only room and object numbers for the
audited editions and the newly written area names below; no game data. Run
after updating the analysis, then rebuild.
"""
import json
import re
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
# Same order as kWorldGames in engine/common/scummverse_world_catalog.h.
GAMES = ['monkey', 'monkey2', 'loom', 'indy3', 'atlantis', 'tentacle', 'samnmax', 'ft', 'dig', 'comi']
# Then the original engine's own games (catalog worldHome), in order.
HOME = ['maniac', 'zak']
ALL = GAMES + HOME
KINDS = {'scene': 0, 'map': 1, 'floor plan': 2}
# Floor plans: overhead maps a small figure walks around (unlike map rooms,
# whose hotspots travel at once). The exporter reveals all of their sections.
FLOOR_PLANS = {('indy3', 20), ('indy3', 28), ('indy3', 32)}  # Castle Brunwald's three floors
# Overhead plans whose walk paths are thin lines (Fate of Atlantis's four
# ring plans, 85-88, a tiny figure walked between their doorways): maps here,
# their doorways travelled to at a tap.
MAP_ROOMS = {('atlantis', 85), ('atlantis', 86), ('atlantis', 87), ('atlantis', 88)}
# Doors of v3 template rooms (instanced as pseudo rooms 128+) call
# loadRoomWithEgo(arrival object, room) with variables each instance's entry
# script sets. Per game and template resource: door object -> (arrival,
# room), each a variable name or a number, read from the door scripts of the
# audited edition. Values per instance come from the private analysis
# (build/foreign/links/<game>-vars.json: the variables after the entry script).
# These replace the analysis's links for those objects; a room of 0 means the
# instance has no such door. Windows ('paired') count only where the room
# outside has a window leading back in (the template has two, one is real).
TEMPLATE_DOORS = {
    'indy3': {
        17: {224: ('V99', 'V100'), 225: ('V101', 'V102')},                                    # Venice library stacks
        18: {246: (225, 'V99'), 247: (225, 'V100'), 248: (224, 'V101'), 249: (224, 'V102')},  # library reading rooms
        21: {311: ('V101', 'V102'), 312: ('V99', 'V100'), 313: ('V99', 'V100')},              # castle corridors
        23: {323: ('V100', 'V103'), 326: ('V99', 'V102'), 328: ('V101', 'V104'),              # castle rooms (type A)
             334: ('V105', 13, 'paired'), 336: ('V105', 13, 'paired')},
        24: {343: ('V103', 'V107'), 346: ('V102', 'V106'), 347: ('V100', 'V104'), 354: ('V101', 'V105')},  # type B
        33: {500: (311, 'V99'), 501: ('V100', 13, 'paired')},                                 # castle tower rooms
    },
}
# From 0297 close-ups that a place's answer takes the one played to (0283's
# answers that go elsewhere) and that are walked in and left as places:
# kept as scenes, reached (for the story areas below) from that place, with
# their own doors as their scripts take them with the story as that answer
# leaves it, the analysis's other doors out of and into them left out (the
# ways in are story routes, cut-scenes or actions on things, not doors).
# Monkey Island's dock (room 83): the idol picked up under the harbour (42)
# and the ladder climbed; its two ends lead back to the harbour street (33)
# while its last part is not begun (bit 453 clear).
# From 0335 The Dig's asteroid as its charges' detonation leaves it (global
# script 153 ends in room 8, whose entry's cut-scene, global script 155,
# takes the one played into the tunnel, room 10, taller than the screen,
# exported from 0335): the surface's crack into the tunnel (77), the
# tunnel's way back up (82) and its dark tunnel on into the core (83, room
# 9), the core's way back (80); read with descumm, nothing copied.
# engine/common/scummverse_world_maps.inc was edited by hand to match
# (build/foreign is gone).
STORY_PLACES = {('monkey', 83): (42, {862: 33, 863: 33}),
                ('dig', 8): (2, {77: 10}), ('dig', 10): (8, {82: 8, 83: 9}), ('dig', 9): (10, {80: 10, 79: 12}),
                # (From 0336 the core's pedestal (room 12) and its square indentations
                # (room 14, its exits back), Cocytus's canyon (room 15, which the
                # squares' last plate takes the one played to: a script, not a door)
                # and its clearings into the first chamber (16, whose dais leads back:
                # its door edited in by hand too); read with descumm, nothing copied.)
                ('dig', 12): (9, {101: 9, 102: 9, 103: 9, 104: 9, 105: 14}), ('dig', 14): (12, {111: 12, 112: 12, 113: 12, 114: 12}),
                ('dig', 15): (14, {119: 16, 120: 16})}
# From 0339 Loom's beach (12; also ANSWER_PLACES', to be kept with no
# door), reached from its waterspout (13), none of its own (its boat back an
# answer).
STORY_PLACES |= {('loom', 12): (13, {})}
# From 0481 Loom's room 45, reached from room 44 by the Bishop's ritual (its
# 653 tapped twice: NOT_DOORS), its own way out (655) back to room 43.
STORY_PLACES |= {('loom', 45): (44, {655: 43})}
# From 0493 Loom's room 26, reached from room 46 by its 683 tapped twice (a
# value kept's answer: NOT_DOORS), its own way out (449) back to room 46.
STORY_PLACES |= {('loom', 26): (46, {449: 46})}
# From 0522 Loom's room 49, reached from room 46 by its 682 tapped twice
# (global script 110: a value kept's answer, NOT_DOORS), its own way out
# (704) back to room 46 (at 682).
STORY_PLACES |= {('loom', 49): (46, {704: 46})}
# From 0622 Loom's room 51, reached from the sanctuary (room 9) by Unmaking
# on its 272 (global script 104: a value kept's answer), with no way out
# (741 starts a script, not a door).
STORY_PLACES |= {('loom', 51): (9, {})}
# From 0623 Loom's room 66, reached from room 51 by its 741 (global script
# 102: no value, kWorldComesBacks' `to`), with no way out.
STORY_PLACES |= {('loom', 66): (51, {})}
# From 0298 people's objects whose verbs play their talk where they stand,
# not doors: the analysis's link out of them is the place their game's
# script plays the talk in, and the one played is back where they were after
# it. Monkey Island's Sword Master (room 61, 720: global script 113 takes
# the one played to room 44 for her talk and fight and back to 61; the new
# engine plays them where she stands, kWorldDuels; room 44 a story area of
# its own now, AREA_NAMES).
TALKS = {('monkey', 61, 720)}
# From 0316 things whose answer, played as such, takes the one played
# elsewhere at its end, not doors: Monkey Island's Meathook's beast's door
# (room 37, 486: opened, the beast let out, global script 49; touched once out,
# his local script 205, Meathook joins the crew and the one played is back on
# his island, 48: the catalog's kWorldValueReaders and kWorldAwayAnswers).
# From 0334 Loom's sanctuary as the Elders hold it (room 8, 255: its tap
# plays their meeting, global script 46, and ends in the sanctuary, 9, with
# the egg there: the catalog's kWorldValueReaders); its own door (254, which
# that meeting makes touchable) leads there as before.
NOT_DOORS = {('monkey', 37, 486), ('loom', 8, 255)}
# From 0339 Loom's waterspout's way on (room 13, 323): its tap, while the
# waterspout twists, carries Bobbin off to the beach (12, global script 53),
# and once Twisting is spun backwards on it leads to room 15 (global script
# 54): two answers of a value kept (the catalog's kWorldValueReaders), no
# door.
NOT_DOORS |= {('loom', 13, 323)}
# From 0348 Loom's room 18's ways on (367 to room 16, 368 to 22): while
# Bishop Mandible and Master Crucible talk there, their tap plays the talk
# overheard (local script 205); only once they are gone do they lead on (the
# catalog's kWorldValueReaders, by 372's class kept).
NOT_DOORS |= {('loom', 18, 367), ('loom', 18, 368)}
# From 0378 Loom's glassmakers in room 20 (390, 391): their tap says a line;
# Invisibility spun backwards on them (local scripts 206 and 207) undoes
# Bobbin's disguise, and they see him and send him down to room 18 (global
# scripts 58 and 59): an answer of a value kept (the catalog's
# kWorldValueReaders, by bit 216.15), no door.
NOT_DOORS |= {('loom', 20, 390), ('loom', 20, 391)}
# From 0481 Loom's room 44's 653: tapped twice, it plays the Bishop's ritual
# (global script 95, through rooms 42 and 44) and ends in room 45 (the
# catalog's kWorldValueReaders and kWorldComesBacks); its tap only chooses
# it. No door.
NOT_DOORS |= {('loom', 44, 653)}
# From 0493 Loom's room 46's 683 and 684: tapped twice, each gives itself
# class 3 and takes Bobbin through (683 to room 26, 684 by global script 97
# to the Forge, room 34): answers by that class kept (the catalog's
# kWorldValueReaders and kWorldComesBacks), so that its seal (Closing or
# Healing) is refused until then, as its game has it. No doors.
NOT_DOORS |= {('loom', 46, 683), ('loom', 46, 684)}
# From 0522 its 682 likewise: tapped twice, global script 110 gives it
# class 3 and takes Bobbin to room 49 (a story place above). No door.
NOT_DOORS |= {('loom', 46, 682)}
# From 0524 room 50's way on (721): tapped, global script 89 the first time
# (bit 220.3, a value kept's answer), then room 7 at 251. No door.
NOT_DOORS |= {('loom', 50, 721)}
# From 0333 the Last Crusade's library slabs (rooms 179 to 183, the reading
# rooms' instances of room 18, 253 to 261; read with descumm, nothing
# copied): each used with the metal post (272) while the diary (68) is
# carried breaks it open (local scripts 204 and 201), into the catacombs (50)
# under the one slab its start chose (variables 121 and 122), else into the
# pit under it (19): an answer of two the new engine plays as such (its
# things file's "goes", the catalog's kWorldValueReaders), not a door. Before,
# each was a door into the pit, which no door leaves, and none into the
# catacombs.
NOT_DOORS |= {('indy3', room, obj) for room in range(179, 184) for obj in range(253, 262)}
# From 0355 Full Throttle's parts pile (room 91, 456; read with descumm,
# nothing copied): its hand plays the dog (global script 267, back in room
# 91), then once the crane holds the dog's car up (bit 101) the forks found
# and brought to Mo (global script 86, which ends at her garage's door,
# room 18's 115): answers of a value kept (the catalog's kWorldValueReaders),
# not a door. engine/common/scummverse_world_maps.inc was edited by hand to
# match (build/foreign is gone).
# So too its torch in Todd's basement (room 25, 167): taken by the hand,
# brought to Mo the same way (global script 86 with 167: bit 73), a plain
# answer that goes there, not a door.
NOT_DOORS |= {('ft', 91, 456), ('ft', 25, 167)}
# From 0360 doors the analysis has not (their scripts' rooms read at run
# time, or a walk box's tap, not a thing's verb): Full Throttle's crane in
# the parts pile's yard (room 91, 460: its sentence script 2004 climbs it
# and loads room 28 by the cab's 192, bit 95 clear: the cab, not the yard
# on foot, which its door 462 leads to). Read with descumm, nothing copied.
# engine/common/scummverse_world_maps.inc was edited by hand to match
# (build/foreign is gone).
HAND_DOORS = {('ft', 91, 460): (28, 192)}
# From 0365 so too its gas tower's gate (room 26, 175: its verb 11 loads room
# 76 by 396 once its lock is picked) and 396's way back to it (its verb 11,
# while the cops are not after the one played: bits 33 and 29), room 76
# exported from 0365 (taller than the screen: from 0335).
HAND_DOORS |= {('ft', 26, 175): (76, 396), ('ft', 76, 396): (26, 175)}
# From 0451 the mine road's way on to the cave ramp (room 48, 250: on the
# bike its sentence script 2000 runs 2002 or 2007, either way global script
# 136, which loads room 49 and puts the one played there, at no thing of
# it). Its other way, 251, is the mine road ridden (82 [48,48]: the
# catalog's kWorldRoadRides), not a door. Read with descumm, nothing copied.
# engine/common/scummverse_world_maps.inc was edited by hand to match
# (build/foreign is gone).
HAND_DOORS |= {('ft', 48, 250): (49, 0)}
# From 0478 its gorge (room 45, 236; read with descumm, nothing copied):
# its look and its walk run local script 2004 (the jump) only once the
# plaque in room 46, which no place exports, has been read (bit 193), else
# its line: not a door. Its path (237) stays one, gone through as its walk's
# answer takes it (the catalog's kWorldValueReaders: by the ramp there, the
# nitro and the fender), and so does the cave ramp (room 49, 258) by its
# hand (kWorldDoorVerbs), which leads to the gorge, not room 50.
# engine/common/scummverse_world_maps.inc was edited by hand to match
# (build/foreign is gone).
NOT_DOORS |= {('ft', 45, 236)}
# From 0489 the cave (room 50) ridden into and out of (read with descumm,
# nothing copied): room 49's 255 and 261, on the bike its sentence script
# 2000 (local 2010 or 2014, then global script 142, room 50) while the ramp
# is not on the bike (var439), and the cave's way out, 264 (its 2000: local
# 2001 or 2002, then global 137 or 138, room 49, at no thing of it), as the
# catalog's kWorldValueReaders' rows of Walk on them answer.
# engine/common/scummverse_world_maps.inc was edited by hand to match
# (build/foreign is gone).
HAND_DOORS |= {('ft', 49, 255): (50, 0), ('ft', 49, 261): (50, 0), ('ft', 50, 264): (49, 0)}
# From 0490 room 49's 254 ridden to the mine road (room 48: its sentence
# script 2000, local 2009 or 2013, global 132; with the ramp on the bike
# 2008 and global 140, which end there too), and the Mink Ranch's chest
# (room 131, 569) and lock (572) no doors: 571 used on either sets off the
# alarm or opens the chest (bit 111), the catalog's kWorldValueReaders.
# Read with descumm, nothing copied. engine/common/scummverse_world_maps.inc
# was edited by hand to match (build/foreign is gone).
HAND_DOORS |= {('ft', 49, 254): (48, 0)}
NOT_DOORS |= {('ft', 131, 569), ('ft', 131, 572)}
# From 0501 the gorge's lookout (room 46), which the analysis has not: a
# scene, in from the gorge's 232 (its look and walk: loadRoomWithEgo onto
# 239), back out by 239 and by 240 (each loadRoomWithEgo onto 232). Its
# plaque (245) is read by the catalog's kWorldValueReaders. Read with
# descumm, nothing copied. engine/common/scummverse_world_maps.inc was
# edited by hand to match (build/foreign is gone). (From 0573 the set is
# made here, its first use, and added to below: 0501 used it before it was made.)
HAND_ROOMS = {('ft', 46)}
HAND_DOORS |= {('ft', 45, 232): (46, 239), ('ft', 46, 239): (45, 232), ('ft', 46, 240): (45, 232)}
# From 0526 room 51's road out and the ways back (read with descumm, nothing
# copied): 271 ridden on the bike (its sentence script 2000, local 2001,
# then global script 147, which shows the road, room 52, and ends at the
# minefield's 467, room 95, or with bit 65 at the hideout's 452, room 90:
# the catalog's kWorldValueReaders), and the minefield's 467, Vulture Rock's
# 281 (room 53) and the hideout's 452, each through global scripts 148 (the
# road, room 52, shown again; with 467 after bit 302 first 150, room 54)
# and 144, which loads room 51 and puts the one played at the bike, 278.
# Before, 271 was no door and those three led to rooms 54, 52 and 52.
# Room 52, the road's cut-scene room, is no place then: no door leads there.
# engine/common/scummverse_world_maps.inc was edited by hand to match
# (build/foreign is gone).
HAND_DOORS |= {('ft', 51, 271): (95, 467), ('ft', 53, 281): (51, 278), ('ft', 90, 452): (51, 278)}
# (From 0637 the minefield's 467 is RETARGETS, below: the analysis has it
# into room 54, and HAND_DOORS only adds a door the analysis lacks.)
# From 0634 Corley Motors' safe (room 62, 339; its look and hand, room 63's
# entry and verb script, local 2003, read with descumm, nothing copied):
# 339 shows the safe's screen, room 63, as a close-up of the new engine's
# (the catalog's kWorldDialPads), the one played nowhere in it, and its
# leaves (346 to 348) put the camera back on them in room 62: not a door,
# and room 63 no place (no door leads there then). Before, the one played
# was put into room 63 and walked on its buttons.
# engine/common/scummverse_world_maps.inc was edited by hand to match
# (build/foreign is gone).
NOT_DOORS |= {('ft', 62, 339)}
# From 0635 the rest of Corley Motors' offices (rooms 64 and 65; their
# things' verbs, local scripts 2000 and 2003 of room 64, global script 201,
# read with descumm, nothing copied): room 64's 350 leads to room 66 by 363
# (RETARGETS, below: the analysis has it into room 65, and HAND_DOORS only
# adds a door the analysis lacks)
# (its walk: local script 2000, once bit 308 is set, the catalog's
# kWorldValueReaders), not to room 65; its 353 is no door (344 used on it,
# local script 2003, sets 308 and goes on through 350); room 65's 357, 359
# and 360 are no doors (their verbs start global script 201, the throw-out
# to room 62 by 337, or 2001 and 2002 to the meeting; 360 untouchable once
# bit 58 is set, the only way room 65 is had). engine/common/
# scummverse_world_maps.inc was edited by hand to match (build/foreign is
# gone).
NOT_DOORS |= {('ft', 64, 353), ('ft', 65, 357), ('ft', 65, 359), ('ft', 65, 360)}
# From 0636 the cargo plane's hold and the trailer (rooms 70 and 99; their
# things' verbs, local scripts 2006 to 2009 of room 70, global scripts 277
# and 278, read with descumm, nothing copied): room 70's 373 and 374 are no
# doors (378 used on them, local script 2009, goes on to room 99 by global
# script 277, the catalog's kWorldGoesOn; their walks do nothing); room
# 99's 488 and 493 are no doors (571 used on them, global script 278, goes
# on to room 123 through 279 and 287; their walks do nothing). Room 70's 372
# stays a door into room 99, its walk the catalog's kWorldValueReaders (by
# 372's class 28 and bit 243, local script 2007), and room 99's 487 one back
# into room 70 (local script 2003, global script 237).
# engine/common/scummverse_world_maps.inc was edited by hand to match
# (build/foreign is gone).
NOT_DOORS |= {('ft', 70, 373), ('ft', 70, 374), ('ft', 99, 488), ('ft', 99, 493)}
# From 0370 The Curse of Monkey Island's gunport on LeChuck's ship (room 9,
# 278: its verb 9 starts global script 133, which puts the one played into
# room 11, outside the hull) and room 11's way back (333: global script 134,
# back in room 9 by 278). Read with descumm, nothing copied. Room 11 joins
# the map by them. engine/common/scummverse_world_maps.inc was edited by hand
# to match (build/foreign is gone).
HAND_DOORS |= {('comi', 9, 278): (11, 333), ('comi', 11, 333): (9, 278)}
# From 0333 places only an answer takes the one played to, kept with no door
# of their own (the new engine offers the way back it came by): the Last
# Crusade's pit under the library's slabs (19; its hole overhead plays the
# guard's capture, global script 53, back into the library and out onto the
# piazza).
ANSWER_PLACES = {('indy3', 19)}
# From 0338 the one door out of such a place, which its own script answers
# (catalog kWorldValueReaders' rows of Walk on it): the Last Crusade's pit's
# hole (278), the guard's capture (global script 53) out onto the piazza
# (15, at the library's door, 178). The analysis has none (its script's
# rooms are a value's).
ANSWER_DOORS = {('indy3', 19, 278): (15, 178)}
# From 0339 Loom's beach (12), where the waterspout leaves Bobbin while it
# twists (its boat back to the waterspout an answer too).
ANSWER_PLACES |= {('loom', 12)}
# From 0316 doors whose script takes the one played elsewhere by values kept
# (catalog kWorldValueWays): the analysis's link from them to that place is
# that way, played by the new engine from the catalog, not a door; their
# plain link (to where they lead otherwise) stays. Monkey Island's ways onto
# the dock (83): under the archway's (35, 458), the lookout's (38, 494) and
# the map's town (85, 872), with the trials done, the crew and the ship or
# the ghost ship not yet seen sailing (their own link the harbour street, 33).
VALUED_WAYS = {('monkey', 35, 458, 83), ('monkey', 38, 494, 83), ('monkey', 85, 872, 83)}
# From 0356 Loom's castle's way in (room 43, 639) to room 45 once bit 215.11
# is set (its link to 44 stays).
VALUED_WAYS |= {('loom', 43, 639, 45)}
# From 0481 to room 46 too, with bit 218.3 set (the Bishop's ritual seen).
VALUED_WAYS |= {('loom', 43, 639, 46)}
# From 0524 room 7's 251 to room 50 and 252 to room 9 once bit 215.11 is set
# (their links to rooms 5 and 8 stay).
VALUED_WAYS |= {('loom', 7, 251, 50), ('loom', 7, 252, 9)}
# From 0300 no door out of the thing a game's sentence gives to by its own
# entry (catalog kWorldGivesThrough: 80, its people's objects among them):
# the analysis's link from that entry is where giving one thing takes the
# one played, an answer the new engine plays as such (its things file's
# "goes"), not a way a tap or a walk goes through. Monkey Island's troll
# (room 57, 637: given the red herring, across the bridge; walked to, his
# challenge, global script 55, and nobody across) and Monkey Island 2's
# cartographer (room 8, 65: given 200, room 7; walked to, nothing).
GIVES_THROUGH = {'monkey': 80, 'monkey2': 80, 'atlantis': 80, 'tentacle': 80}
# From 0310 things whose verbs, once carried, play their use: not doors (the
# analysis followed the scripts that use plays to the room they end in). The
# Dig's wreck's device (room 19, 155: its verb 3 picks it up; carried, its
# global script 162 plays its use, by 168, which ends in room 21). It is
# taken by its own answer now (its things file), as any thing carried.
CARRIED_USES = {('dig', 19, 155)}
# From 0371 The Dig's water (room 32, 255; read with descumm, nothing
# copied): its tap, local script 2003, has Low ride the creature to room 33's
# 259 only once it is alive (the water's class 24, which the full revival
# gives it); before, his lines and he stays at the pool. An answer the new
# engine plays as such (the catalog's kWorldValueReaders, its things file's
# "goes"), not a door. Room 33 and the cavern's view (24) behind it, reached
# by no other door, are a story area of their own (AREA_NAMES).
NOT_DOORS |= {('dig', 32, 255)}
# From 0372 The Dig's tomb (room 88; read with descumm, nothing copied),
# which the analysis left out (taller than a screen, or no scene of it yet:
# build/foreign is gone): a scene, with the doors its scripts take, written
# by hand. In from the pyramid's room's 589 (room 89; loadRoomWithEgo onto
# the tomb's door, 579); on through 580 (its local script 2016 ends in room
# 58, the tomb's inner room, which no other door reaches: no story area of
# its own now). The tomb's door 579 back to 589 only once bit 95 is set and
# it is open (its picture 1, the wreck's rod in the slot 588): an answer the
# new engine plays as such (the catalog's kWorldValueReaders, its things
# file's "goes"), not a door.
HAND_ROOMS |= {('dig', 88)}
# From 0411 the Last Crusade's road to Berlin's first checkpoint (room 185,
# an instance of the template room 72: global script 118's PseudoRoom,
# 185 to 192; read with descumm, nothing copied), which the analysis left
# out: a scene of its own, drawn from its template, with no door into or
# out of it (room 77's motorcycle rides there, an answer by values kept:
# the catalog's kWorldValueReaders and kWorldValueAways; past its guard the
# way on to room 35, kWorldCatchOnwards). Reached by that answer, so no
# story area of its own. engine/common/scummverse_world_maps.inc was edited
# by hand to match (build/foreign is gone).
# From 0425 Berlin's rally (room 46, its own resource) likewise: global
# script 117, chained past that guard, plays there and leads on to room 35
# (the catalog's kWorldCatchOnwards and the talk of its kWorldCatches); no
# door of its own.
# From 0440 the road's other checkpoints (rooms 186 to 192, instances of
# room 72 as 185), each reached from room 71's car or the one before by
# global 110's map (kWorldRoadCars, kWorldCatchOnwards); no door of their
# own. The .inc edited by hand to match.
HAND_PSEUDO_ROOMS = {('indy3', 185): 72, ('indy3', 46): 46, **{('indy3', r): 72 for r in range(186, 193)}}
# From 0471 the Grail temple's trials (rooms 83 to 85, their own resources):
# each reached by the one before, room 83 by room 82's door, 861, which
# plays on into it (the catalog's kWorldTrials), each played by its own verb
# script; no door of their own. The .inc edited by hand to match.
HAND_PSEUDO_ROOMS.update({('indy3', r): r for r in (83, 84, 85)})
# From 0494 the Grail temple's crack (room 93, its own resource; read with
# descumm, nothing copied): reached only by room 82's crack (864) looked
# into once Elsa has fallen with the Grail (the catalog's kWorldEndings'
# `down`), left by its 944's walk or the whip on the Grail (945), each back
# to room 82 by 864, as the new engine plays them; no door of its own. The
# .inc edited by hand to match.
HAND_PSEUDO_ROOMS.update({('indy3', 93): 93})
HAND_DOORS |= {('dig', 89, 589): (88, 579), ('dig', 88, 580): (58, 0)}  # (from 0415 added to, not put in place of, 0360's to 0370's)
NOT_DOORS |= {('dig', 88, 579)}
# From 0414 Loom's dark path (room 65; read with descumm, nothing copied),
# which the analysis left out (drawn dark all over: catalog kWorldDarkPlaces):
# the dragon's lair's way out (room 28, 465: its walk, global script 72,
# puts Bobbin there at 827 while 828 lacks class 24) and 827's way back (its
# tap, global script 77, back in the lair by 465). 465 to the woods (30)
# once Night Vision is spun on 828 (global script 78) is catalog
# kWorldValueWays'. engine/common/scummverse_world_maps.inc was edited by
# hand to match (build/foreign is gone).
HAND_ROOMS |= {('loom', 65)}
# From 0522 Loom's room 49 (read with descumm, nothing copied), which the
# analysis left out (no door of it leads in: room 46's 682 tapped twice is
# global script 110, which puts Bobbin there): a scene, with its own way out
# (704, back to room 46 at 682) as a story place's (STORY_PLACES above).
# engine/common/scummverse_world_maps.inc was edited by hand to match.
HAND_ROOMS |= {('loom', 49)}
# From 0622 Loom's room 51 (read with descumm, nothing copied), which the
# analysis left out (no door of it leads in: global script 104 puts Bobbin
# there): a scene with no door (STORY_PLACES above).
# engine/common/scummverse_world_maps.inc was edited by hand to match.
HAND_ROOMS |= {('loom', 51)}
# From 0623 Loom's room 66 (read with descumm, nothing copied), which the
# analysis left out (global script 102 puts Bobbin there): a scene with no
# door (STORY_PLACES above).
# engine/common/scummverse_world_maps.inc was edited by hand to match.
HAND_ROOMS |= {('loom', 66)}
HAND_DOORS |= {('loom', 28, 465): (65, 827), ('loom', 65, 827): (28, 465)}
VALUED_WAYS |= {('loom', 28, 465, 30)}
# From 0415 The Curse of Monkey Island's porthole in LeChuck's hold (room
# 12, 342; read with descumm, nothing copied): its hand says it does not
# open; the ring used on it (its verb 25, local script 2005, then global
# script 141) leaves for Part II, room 14 by 376. An answer the new engine
# plays as such (the catalog's kWorldValueReaders, its things file's
# "goes"), not a door. Room 12 is reached only by the cannon's answer (and
# its story area), so a place an answer takes the one played to.
NOT_DOORS |= {('comi', 12, 342)}
ANSWER_PLACES |= {('comi', 12)}
# From 0636 Full Throttle's room 123, reached only by 571 used on room 99's
# 488 or 493 (global scripts 278, 279 and 287; NOT_DOORS above): kept with
# no door of its own, as Loom's beach (ANSWER_PLACES and STORY_PLACES,
# reached from room 99).
ANSWER_PLACES |= {('ft', 123)}
STORY_PLACES |= {('ft', 123): (99, {})}
# From 0417 The Dig's power room (room 27; read with descumm, nothing
# copied), which the analysis left out (taller than a screen: build/foreign
# is gone): a scene, in by the nexus's ramp (room 23, 185: its verb 3 with
# nothing held, loadRoomWithEgo onto 229) and back by 229 (its verb 3,
# loadRoomWithEgo onto 185). engine/common/scummverse_world_maps.inc was
# edited by hand to match.
HAND_ROOMS |= {('dig', 27)}
HAND_DOORS |= {('dig', 23, 185): (27, 229), ('dig', 27, 229): (23, 185)}
# From 0536 Day of the Tentacle's judging room (room 55; read with descumm,
# nothing copied), which the analysis left out (no loadRoomWithEgo into it:
# build/foreign is gone): in by room 54's 565 (its walk puts the one played
# there, at 23,129, and moves the camera; bit 126) and back by 581 (at
# 286,129 in room 54). Arrival 0: the script's own spot.
# engine/common/scummverse_world_maps.inc was edited by hand to match.
HAND_ROOMS |= {('tentacle', 55)}
HAND_DOORS |= {('tentacle', 54, 565): (55, 0), ('tentacle', 55, 581): (54, 0)}
# From 0418 The Dig's Brink trapped in the crevice (room 64, 445; read with
# descumm, nothing copied): the jaw bone used on him plays global script 220,
# his rescue, which ends in the alcove (room 90); its tap otherwise his
# lines. An answer the new engine plays as such (the catalog's
# kWorldValueReaders, by his class 25, and kWorldGatherings; its things
# file's "goes"), not a door. engine/common/scummverse_world_maps.inc was
# edited by hand to match: 157 links for The Dig. The alcove is still
# reached from the nexus (room 23, 180).
NOT_DOORS |= {('dig', 64, 445)}
# From 0430 the barbershop's barber and dapper pirate (room 21, 551 and 556;
# read with descumm, nothing copied): each one's verb 8 starts its talk
# (local scripts 2024 and 2020, 2021), which the new engine plays from its
# talks file (the catalog's kWorldTalks). The barber's challenge has global
# script 197 show the caber toss's field (room 22) a while and bring them
# back; no talk leaves for room 22, which is reached from the town (15's
# 415). Talks, not doors.
NOT_DOORS |= {('comi', 21, 551), ('comi', 21, 556)}
# From 0434 The Dig's crystal cave (room 105; read with descumm, nothing
# copied), where the plates' script (global 262) puts Brink, which the
# analysis left out (taller than a screen: build/foreign is gone): a scene,
# in by the bat creature's cave's platform (room 57, 397: its verb 3,
# loadRoomWithEgo onto 788) and back by 788 (loadRoomWithEgo onto 397). And
# the nexus's second door (room 23, 196), which 262 opens with 176: its verb
# 3 walks to 176 and plays 176's, loadRoomWithEgo onto room 81's 555, so a
# door there as 176 is. engine/common/scummverse_world_maps.inc was edited
# by hand to match: 69 rooms, 160 links for The Dig.
HAND_ROOMS |= {('dig', 105)}
HAND_DOORS |= {('dig', 57, 397): (105, 788), ('dig', 105, 788): (57, 397), ('dig', 23, 196): (81, 555)}
# From 0487 The Dig's lab (room 73; read with descumm, nothing copied),
# which the analysis left out: a scene, in from room 70 (493: its verb 3,
# loadRoomWithEgo onto 495) and the cathedral (room 75, 509, onto 496), and
# back by 495 and 496 likewise; its panel (911) loads its close-up, room 74
# (the catalog's kWorldInsides), not a door. engine/common/
# scummverse_world_maps.inc was edited by hand to match: 70 rooms, 164 links
# for The Dig.
HAND_ROOMS |= {('dig', 73)}
HAND_DOORS |= {('dig', 70, 493): (73, 495), ('dig', 73, 495): (70, 493), ('dig', 75, 509): (73, 496), ('dig', 73, 496): (75, 509)}
NOT_DOORS |= {('dig', 73, 911)}
# From 0441 the Last Crusade's zeppelin's bowl (room 38, 582; read with
# descumm, nothing copied): its Use (with the coins, 843: room 38's local
# 202, the musician's questions), Look and Pick up are lines or a
# cut-scene, none of them a way to room 36. Before, it was a door there.
# The .inc edited by hand to match.
NOT_DOORS |= {('indy3', 38, 582)}
# (From 0445 the Voodoo Lady's alligator's tongue, room 30's 711: its hand begins
# her talk (local scripts 2004, 2013), one of whose later choices (global 226)
# shows room 14 a while; no way there.)
NOT_DOORS |= {('comi', 30, 711)}
# From 0449 Sam & Max's freezer of room 56 (529; read with descumm,
# nothing copied): its Use, while it lacks class 18, plays local script 204,
# a long cut-scene that loads room 53 with bit 94 set, whose entry plays its
# own on to room 55, where its person comes (local 201); with class 18, its
# lines. An answer the new engine plays as such (the catalog's
# kWorldValueReaders, its things file's "goes"), not a door into room 53.
# engine/common/scummverse_world_maps.inc was edited by hand to match
# (build/foreign is gone).
NOT_DOORS |= {('samnmax', 56, 529)}
# From 0470 Sam & Max's Mystery Vortex: its hall's mirror (room 37, 349: its
# Use starts local 218, which loads room 38, the magnets, by 355) a way there,
# as the hall's doors (345 to 348) are to room 39 (see the catalog's
# kWorldVortexRows). engine/common/scummverse_world_maps.inc was edited by
# hand to match (build/foreign is gone).
# From 0504 the mirror no door again: its pick up (verb 3, the hand) plays
# local 218, a cut-scene (Max's call and answer, bits 2 and 3) that ends by
# loading room 38 at 355, an answer the new engine plays as such: the things
# file's "goes" (the catalog's kWorldGoesOn). As a door its answers were
# dropped. Room 38's 355 back to the hall stays a door.
# engine/common/scummverse_world_maps.inc was edited by hand to match
# (build/foreign is gone).
NOT_DOORS |= {('samnmax', 37, 349)}
# From 0473 doors the analysis sent the wrong way: Monkey Island's high
# street (room 34). Its alley (441), archway (442), jail doorway (443) and
# store door (446, Walk to once open) each load their own room (32, 35, 31,
# 30, at their doors back: 433, 459, 413, 401) while its last part is not
# begun (bit 453 clear), and only then walk on to the church's door (447,
# room 78); the analysis kept the church for all of them, so the store, the
# jail, the alley and the way back to the archway's street led into the
# church. Each its game's own room, by the door back (an arch always, the
# store's door while open). Its other archway (445) loads no room (a walk
# along the street, a talk once the trials are done): no door. Read with
# descumm, nothing copied. engine/common/scummverse_world_maps.inc was edited
# by hand to match (build/foreign is gone).
RETARGETS = {('monkey', 34, 441): (32, 433, 0), ('monkey', 34, 442): (35, 459, 0), ('monkey', 34, 443): (31, 413, 0),
             ('monkey', 34, 446): (30, 401, 1)}
RETARGETS[('ft', 64, 350)] = (66, 363, 0)  # (from 0635 room 64's 350: see above)
# From 0637 Full Throttle's map as the committed one has it (0526's and 0501's
# rooms; read with descumm, nothing copied): the minefield's 467 (room 95)
# into room 51 at the bike, 278 (global scripts 148 and 144: see 0526
# above), and the lookout's plaque (room 46, 245) no door: its verbs say
# lines and hand on to 238's, which says lines too; none loads a room (the
# catalog's kWorldValueReaders read it).
RETARGETS[('ft', 95, 467)] = (51, 278, 0)
NOT_DOORS |= {('ft', 46, 245)}
NOT_DOORS |= {('monkey', 34, 445)}
# From 0483 The Curse of Monkey Island's banjo player in the clearing (room
# 22, 590; read with descumm, nothing copied): his verb 11 with the pistol
# (649) starts global script 196, the banjo duel won, which ends in the
# barbershop (room 21) by the dapper pirate (556). An answer (by bit 59,
# not yet played by the new engine: see the catalog's kWorldTouchRuns), not
# a door. engine/common/scummverse_world_maps.inc was
# edited by hand to match (build/foreign is gone): 140 links for The Curse.
# (The duelling field, room 24, which the clearing's 588 loads, is a screen
# shown from there, the catalog's kWorldInsides, not a place of the map.)
NOT_DOORS |= {('comi', 22, 590)}
# From 0486 Fate of Atlantis's cat figurines on room 7's shelf (116 to 119):
# trodden on, its game drops Indy into room 3 (local 201) once a second is,
# the cat or the trap picked by chance (local 207); here things, the one its
# start gives the cat (119) giving the wax cat as it is picked up (the
# catalog's kWorldValueReaders).
NOT_DOORS |= {('atlantis', 7, obj) for obj in range(116, 120)}
# From 0562 Fate of Atlantis's labyrinth and catacombs (rooms 50 and 51,
# the templates its boot script maps cells 140 to 161 and 162 to 177 onto)
# and room 72 (178 to 182): each cell its game's entry furnishes, and each
# of 178 to 181, a place of its own, its resource the template (not 145
# and 168, whose entries leave for room 2, nor 147, 159, 173 and 182, which
# no door leads into); their doors each door's Walk by VAR_ROOM, read with
# descumm (the trapdoor's and the hatch's left for a later patch, 171's and
# 174's 696 shut with Var 412 at 1, 180's 971 and 181's 974 and 982 no
# way); the doors into them retargeted. 50, 51 and 72 are no places.
# engine/common/scummverse_world_maps.inc was edited by hand to match
# (build/foreign is gone): 107 rooms, 333 links for Fate of Atlantis.
# Travel the player starts with a tap: doors, exits, map hotspots, vehicles
# and actions on objects (story, cutscene and debug transitions are left out).
TRAVEL = {'door', 'exit', 'walk', 'map', 'action', 'car', 'chron-o-john'}
VERSIONS = {'monkey': 4, 'monkey2': 5, 'loom': 3, 'indy3': 3, 'atlantis': 5, 'tentacle': 6, 'samnmax': 6, 'ft': 7, 'dig': 7, 'comi': 8,
            'maniac': 1, 'zak': 1}
SCUMM = ROOT/'engine/engines/scumm'
WORLDS = ROOT/'build/worlds'


def shown(game, room):
    """Whether the export has a scene of a room (build/worlds; an emptied
    scene, a room whose export failed, is none). Without a cache, any."""
    scene = WORLDS/f'{game}-{room}.svw'
    return not WORLDS.exists() or (scene.exists() and scene.stat().st_size > 0)


def exportable(game, info):
    """The exporter takes rooms at least a screen wide and at most a screen tall."""
    width, height = int((info or {}).get('width') or 0), int((info or {}).get('height') or 0)
    screen = (640, 480) if VERSIONS[game] == 8 else (320, 200)
    return not width or (width >= screen[0] and height <= screen[1])


def template_doors(game, rooms, travel):
    """The doors of each template instance, resolved with its variables, and
    the (room, object) pairs they replace."""
    doors = TEMPLATE_DOORS.get(game)
    path = ROOT/'build/foreign/links'/f'{game}-vars.json'
    if not doors or not path.exists():
        return [], set()
    values = {int(k): v for k, v in json.loads(path.read_text()).items()}
    value = lambda room, x: values[room].get(x, 0) if isinstance(x, str) else x
    inward = {(int(l['target']), int(l.get('arrivalObject') or 0)) for l in travel}
    out, replaced = [], set()
    for room, info in sorted(values.items()):
        for obj, rule in doors.get(int(info['resource']), {}).items():
            replaced.add((room, obj))
            target, arrival = int(value(room, rule[1])), int(value(room, rule[0]))
            if 'paired' in rule[2:] and (room, obj) not in inward:
                continue
            if 0 < target < 256 and str(target) in rooms and target != room:
                out.append({'room': room, 'object': obj, 'target': target, 'arrivalObject': arrival, 'kind': 'door'})
    return out, replaced


def fixed_doors(game, travel):
    """Doors the game decides only at run time (a random jungle, a corridor of
    pseudo rooms, a shuffled ring), fixed for exploration: the checked tables
    in build/foreign/dynamic/<game>-final.json (each door's target and arrival
    from the game's own scripts in one of its states, or chosen to pair exits
    by side where the original rolls a room; see the progress notes, 0190).
    They replace the analysis's links for those objects; listed removals
    drop links that are not doors. A door into a room with no exported scene
    yet (build/worlds) is left out."""
    path = ROOT/'build/foreign/dynamic'/f'{game}-final.json'
    if not path.exists():
        return travel
    table = json.loads(path.read_text())
    drop = {(d['room'], d['object']) for d in table['doors']} | {(r['room'], r['object']) for r in table.get('remove', [])}
    # (A template room exported as one of its instances has that instance's
    # doors only.)
    replaced = set(table.get('replaceRooms', []))
    fixed = [{'room': d['room'], 'object': d['object'], 'target': d['target'], 'arrivalObject': d['arrival'],
              'needsObjectState': bool(d.get('switched')), 'kind': 'door'}
             for d in table['doors'] if shown(game, d['target']) and shown(game, d['room'])]
    return fixed + [l for l in travel if (int(l['room']), int(l['object'])) not in drop and int(l['room']) not in replaced]


def load_home(game):
    """The mansion's rooms (the tour's stops) and doors (its passages, but the
    rides out of it), as the original engine has them."""
    tour = (SCUMM/'scummverse_tour.inc').read_text()
    body = tour[tour.index('kTourManiacRooms[] = {'):]
    stops = [int(r) for r in re.findall(r'\{\s*(\d+),\s*-?\d+,\s*-?\d+,\s*"', body[:body.index('};')])]
    roaming = (SCUMM/'scummverse_roaming.inc').read_text()
    body = roaming[roaming.index('mansionPassages[] = {'):]
    passages = re.findall(r'\{\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*(?:true|false),\s*-?\d+,\s*-?\d+,\s*-?\d+,\s*-?\d+,\s*(true|false)\s*\}',
                          body[:body.index('};')])
    if not stops or not passages:
        raise SystemExit('mansion tables not found; update the patterns in load_home()')
    passages = [tuple(map(int, p[:4])) for p in passages if p[4] == 'false']
    visit = set(stops) | {p[0] for p in passages} | {p[2] for p in passages}
    links, seen = [], set()
    for room, obj, target, arrival in passages:
        if obj <= 0 or room == target or (room, obj) in seen:
            continue
        seen.add((room, obj))
        links.append((room, obj, target, arrival, 0))
    return sorted((r, (0, r)) for r in visit), links


def scene_objects(path):
    """The object numbers an exported scene shows (an SVW5 file)."""
    import gzip
    import struct
    data = path.read_bytes()
    if data[:2] == b'\x1f\x8b':
        data = gzip.decompress(data)
    if data[:4] != b'SVW5':
        return None
    _room, width, height = struct.unpack_from('<HHH', data, 4)
    p = 12 + 768 + width * height + data[10] * 18
    count = struct.unpack_from('<H', data, p)[0]
    return {struct.unpack_from('<H', data, p + 2 + i * 16)[0] for i in range(count)}


# Zak's doors its scripts open only while they show (From 0447, read with
# descumm, nothing copied): Seattle's tree's loose bark (room 12, 267), whose
# Walk goes up into the tree only once it is in its picture 1 (global script
# 33: pried loose with a thing of class 2 once the squirrel is fed). From
# 0459 the door inside the tree into the crystal's chamber (room 13, 281),
# whose Walk goes in only once it is in its picture 1 (the drawing, 282,
# used with 25 while the fire burns). From 0495 the markings' matches'
# ways (global script 28): the Sphinx's leg's secret entry (room 140, 400),
# shown by its match, and Mars's chamber's doorways (room 193, 300, 302 and
# 304), shown by its match opening its doors (their Open). Hand-edited into
# common/scummverse_world_maps.inc too (build/foreign is not in every tree).
ZAK_SWITCHED = {(12, 267), (13, 281), (140, 400), (193, 300), (193, 302), (193, 304)}


def load_zak():
    """Zak's places and doors, from the original engine's Zak tables
    (scummverse_places.inc), which number Zak's rooms and objects as that
    engine imports them into the mansion, back in Zak's own numbers: its
    rooms (or the logical rooms 128+ its scripts make of one resource), and
    each room's objects in their order there (private analysis of the
    user's copy, build/foreign/links/zak-objects.json, from zak_objects.py).
    The rides (the plane, the van's cockpit) are left out, and, where Zak's
    places are exported (build/worlds), a door whose object its place does
    not show (cut out of its window) or an arrival at one."""
    path = ROOT/'build/foreign/links/zak-objects.json'
    if not path.exists():
        return [], []
    objects = {int(k): v for k, v in json.loads(path.read_text()).items()}
    text = (SCUMM/'scummverse_places.inc').read_text()
    def table(name):
        body = text[text.index(name + '[] = {'):]
        return body[:body.index('\n};')]
    places = re.findall(r'\{\s*(\d+),\s*"[0-9a-f]{32}",\s*"([^"]*)"', table('zakPlaces'))
    files = [int(f) for f, _name in places]
    retired = {56 + i for i, (_f, name) in enumerate(places) if 'retired' in name}
    logical = {int(r): int(p) for r, p in re.findall(r'\{\s*(\d+),\s*(\d+),\s*"', table('zakLogicalScenes'))}
    setups = {int(r): int(l) for r, l in re.findall(r'^\s*\{(\d+),(\d+),\d+,\d+,\d+,\d+,\{', table('zakSceneSetups'), re.M)}
    views = {int(r): int(l) for r, l in re.findall(r'\{(\d+),(\d+),\d+,\d+,\d+,\d+\}', table('zakSceneViews'))}
    links = re.findall(r'\{\s*(\d+),\s*(\d+),\s*(\d+)(?:,\s*(\d+))?(?:,\s*-?\d+,\s*-?\d+)?\s*\}', table('zakLinks'))
    rides = {56, 81, 221}  # (the plane, the van's cockpit, the van in flight)
    # The import's own rooms: 53 the San Francisco airport (resource 8, its
    # logical 145), 54 the apartment (1), 55 the street (3); 56.. a slot each.
    first = {54: 650, 53: 683, 55: 712}
    def resource(room):
        if room in (53, 54, 55):
            return {53: 8, 54: 1, 55: 3}[room]
        if room in logical:
            return resource(logical[room])
        return files[room - 56] if 56 <= room < 56 + len(files) else None
    def native(room):
        if room in rides or resource(room) is None:
            return None
        if room in logical or room >= 128:
            return room
        if room == 53:
            return 145
        return setups.get(room) or views.get(room) or resource(room)
    def native_object(room, obj):
        file = resource(room)
        index = obj - first.get(room if room < 56 else 0, 732)
        table_ = objects.get(file, [])
        return table_[index] if 0 <= index < len(table_) else None
    # Every place of the import's (but the rides and the retired), whether or
    # not a door leads there (the airports: by plane).
    exported = {}
    def shows(room, obj):
        if room not in exported:
            path = WORLDS/f'zak-{room}.svw'
            exported[room] = scene_objects(path) if path.exists() else None
        return exported[room] is None or obj in exported[room]
    visit, out, seen = {}, [], set()
    for room in [53, 54, 55] + list(range(56, 56 + len(files))) + list(logical):
        if room not in retired and native(room) is not None:
            visit[native(room)] = resource(room)
    for room, obj, target, arrival in links:
        room, obj, target, arrival = int(room), int(obj), int(target), int(arrival or 0)
        a, b = native(room), native(target)
        if a is None or b is None or a == b:
            continue
        o = native_object(room, obj)
        if not o or (a, o) in seen or not shows(a, o):
            continue
        seen.add((a, o))
        visit[a] = resource(room); visit[b] = resource(target)
        out.append((a, o, b, arrival if shows(b, arrival) else 0, 1 if (a, o) in ZAK_SWITCHED else 0))
    return sorted((r, (0, res)) for r, res in visit.items()), out


def load(game):
    if game == 'zak':
        return load_zak()
    if game in HOME:
        return load_home(game)
    path = ROOT/'build/foreign/links'/f'{game}.json'
    if not path.exists():
        return [], []
    data = json.loads(path.read_text())
    rooms = data.get('rooms', {})
    if isinstance(rooms, list):  # [{"room": N, "kind": ...}, ...]
        rooms = {str(r.get('room')): r for r in rooms}
    # Locations that reuse one physical room fold into it, except v3/v4
    # pseudo rooms (128+): the exporter furnishes each such instance of a
    # template room with the room's entry script, so they stay places.
    instances = VERSIONS[game] <= 4
    physical = {int(k): int(k) if instances and int(k) >= 128 else int((v or {}).get('physicalRoom') or k) for k, v in rooms.items()}
    kinds = {}
    for k, v in rooms.items():
        room, kind = physical[int(k)], (v or {}).get('kind', 'scene')
        if (game, room) in FLOOR_PLANS:
            kind = 'floor plan'
        if (game, room) in MAP_ROOMS:
            kind = 'map'
        if (game, room) in STORY_PLACES:
            kind = 'scene'
        if kinds.get(room) not in KINDS:
            kinds[room] = kind
    travel = []
    for l in data.get('links', []):
        kind = l.get('kind') or l.get('class') or 'door'
        if kind not in TRAVEL or int(l.get('object') or 0) <= 0 or l.get('room') is None or l.get('target') is None:
            continue
        travel.append(dict(l, room=physical.get(int(l['room']), int(l['room'])), target=physical.get(int(l['target']), int(l['target']))))
    have = {(int(l['room']), int(l['object'])) for l in travel}
    travel += [{'room': room, 'object': obj, 'target': target, 'arrivalObject': arrival, 'kind': 'door'}
               for (g, room, obj), (target, arrival) in sorted(HAND_DOORS.items()) if g == game and (room, obj) not in have]  # (from 0372)
    travel = [l for l in travel if (game, int(l['room']), int(l['object'])) not in TALKS]  # (from 0298)
    travel = [l for l in travel if (game, int(l['room']), int(l['object'])) not in CARRIED_USES]  # (from 0310)
    travel = [l for l in travel if (game, int(l['room']), int(l['object'])) not in NOT_DOORS]  # (from 0316)
    travel = [dict(l, target=RETARGETS[key][0], arrivalObject=RETARGETS[key][1], needsObjectState=RETARGETS[key][2])
              if (key := (game, int(l['room']), int(l['object']))) in RETARGETS else l for l in travel]  # (from 0473)
    travel = [l for l in travel if (game, int(l['room']), int(l['object']), int(l['target'])) not in VALUED_WAYS]  # (from 0316)
    travel = [l for l in travel if l.get('source') != 'object' or int(l.get('verb') or 0) != GIVES_THROUGH.get(game, -1)]  # (from 0300)
    resolved, replaced = template_doors(game, rooms, travel)
    travel = resolved + [l for l in travel if (int(l['room']), int(l['object'])) not in replaced]
    travel = fixed_doors(game, travel)
    travel += [{'room': room, 'object': obj, 'target': target, 'arrivalObject': arrival, 'kind': 'door'}
               for (g, room, obj), (target, arrival) in sorted(ANSWER_DOORS.items()) if g == game]  # (from 0338)
    travel += [{'room': room, 'object': obj, 'target': target, 'arrivalObject': arrival, 'kind': 'door'}
               for (g, room, obj), (target, arrival) in sorted(HAND_DOORS.items()) if g == game and (room, obj) in have]  # (from 0360; from 0415 not those added above again)
    # Every scene or map joined to another by such travel, whichever
    # island or period it belongs to, plus everything reachable from the start.
    joined = set(physical.get(int(r), int(r)) for r in data.get('reachable', []))
    joined |= {room for g, room in ANSWER_PLACES if g == game}  # (from 0333)
    joined |= {room for g, room in HAND_ROOMS if g == game}  # (from 0372)
    joined |= {room for g, room in HAND_PSEUDO_ROOMS if g == game}  # (from 0411)
    for l in travel:
        joined |= {int(l['room']), int(l['target'])}
    # (From 0297 a story place's own doors only: STORY_PLACES.)
    story = {room: doors for (g, room), (_from, doors) in STORY_PLACES.items() if g == game}
    travel = [l for l in travel if int(l['room']) not in story and int(l['target']) not in story] + \
        [{'room': room, 'object': obj, 'target': target, 'kind': 'door'} for room, doors in sorted(story.items()) for obj, target in sorted(doors.items())]
    # (Only rooms the export has a scene of (Full Throttle's 13 comes out
    # blank; Loom's 65, dark all over, a hand room from 0414), and doors their scenes show (those with no rectangle
    # are not exported), as for Zak's below.)
    visit = {}
    for room in joined:
        info = rooms.get(str(room)) or {}
        kind = kinds.get(room)
        resource = int(info.get('physicalRoom') or room) if room >= 128 else room
        if (game, room) in HAND_ROOMS and shown(game, room):  # (from 0372)
            visit[room] = (KINDS['scene'], room)
        elif (game, room) in HAND_PSEUDO_ROOMS:  # (from 0411)
            visit[room] = (KINDS['scene'], HAND_PSEUDO_ROOMS[(game, room)])
        elif kind in KINDS and 0 < room < 1000 and exportable(game, info) and shown(game, room):
            visit[room] = (KINDS[kind], resource)
    exported = {}
    def shows(room, obj):
        if room not in exported:
            path = WORLDS/f'{game}-{room}.svw'
            exported[room] = scene_objects(path) if path.exists() and path.stat().st_size > 0 else None
        return exported[room] is None or obj in exported[room]
    links, seen = [], set()
    for link in travel:
        room, obj, target = int(link['room']), int(link['object']), int(link['target'])
        if room not in visit or target not in visit or room == target or (room, obj) in seen or not shows(room, obj):
            continue
        seen.add((room, obj))
        arrival = int(link.get('arrivalObject') or 0)
        switched = 1 if link.get('needsObjectState') else 0
        links.append((room, obj, target, arrival if 0 < arrival < 32768 else 0, switched))
    return sorted(visit.items()), links


# Areas the game reaches only through its story (voyages, cutscenes, rides):
# the scene menu offers one entrance per such area, named here (newly written
# descriptions, not game text). Every entrance must be named.
# From 0637 KEPT_AREAS: entrances kept although a door now reaches them, so
# their rooms keep their names in the place menu (the new engine's
# placeName): Full Throttle's cave ramp (room 49, which 48's 250 and 50's
# 264 reach) and minefield (room 95, which 51's 271 reaches, from 0526).
KEPT_AREAS = {('ft', 49), ('ft', 95)}
AREA_NAMES = {
    ('maniac', 52): 'Gate approach',
    ('zak', 20): 'Egypt: the Sphinx and pyramids', ('zak', 39): 'Mexico: the temple', ('zak', 136): 'Peru: inside the giant carving',
    ('zak', 183): 'Mars: the pyramid', ('zak', 12): 'Seattle: the forest', ('zak', 17): 'Nepal: Kathmandu', ('zak', 143): 'Miami airport',
    ('monkey', 70): 'Catacombs and the ghost ship', ('monkey', 21): 'Monkey Island jungle', ('monkey', 1): 'Monkey Island beach',
    ('monkey', 30): 'Melee Island shop', ('monkey', 31): 'Melee Island jail',
    ('monkey', 32): 'Melee Island back alley', ('monkey', 42): 'Under the harbor',
    ('monkey', 60): 'Gym', ('monkey', 80): 'Fort', ('monkey', 44): "Sword Master's clearing",
    ('monkey2', 73): "LeChuck's fortress", ('monkey2', 24): "Captain Dread's deck",
    ('monkey2', 40): 'Basement', ('monkey2', 66): 'Galleon', ('monkey2', 75): "LeChuck's dungeon",
    ('monkey2', 90): 'Storage room', ('monkey2', 96): 'Jungle', ('monkey2', 61): 'Up the great tree', ('monkey2', 82): 'Sea map',
    ('loom', 43): 'The castle', ('loom', 13): 'Waterspout', ('loom', 65): 'Cave',
    ('indy3', 12): 'Castle Brunwald', ('indy3', 81): 'Grail temple', ('indy3', 3): 'Lecture hall',
    ('indy3', 7): "Henry's house", ('indy3', 86): 'Grail chamber', ('indy3', 132): 'Castle Brunwald corridor',
    ('atlantis', 32): 'Desert by balloon', ('atlantis', 36): 'Atlantis', ('atlantis', 37): 'Pool',
    ('atlantis', 42): 'Submarine, surfaced', ('atlantis', 56): 'Labyrinth elevator',
    ('atlantis', 71): 'Machine room', ('atlantis', 82): 'Submarine, submerged', ('atlantis', 95): 'Balloon over the sea',
    ('samnmax', 22): 'Swan ride', ('samnmax', 38): 'Magnet room', ('samnmax', 49): 'Virtual reality',
    ('ft', 47): 'Highway vista and mine road', ('ft', 53): 'Vulture Rock', ('ft', 70): 'Cargo plane',
    ('ft', 107): 'Trailer bar', ('ft', 49): 'Cave ramp', ('ft', 56): 'Derby arena', ('ft', 174): 'Tunnel and finale',
    ('ft', 12): 'Road', ('ft', 25): "Todd's basement", ('ft', 45): 'Gorge', ('ft', 95): 'Minefield',
    ('dig', 46): 'Sarcophagus chamber', ('dig', 8): 'Asteroid', ('dig', 58): 'Tomb', ('dig', 24): 'Cavern beyond the pool',  # (from 0371)
    ('comi', 39): 'Sea map and ship deck', ('comi', 9): 'Cannon', ('comi', 80): "Smugglers' cave",
    ('comi', 12): 'Buried treasure', ('comi', 31): 'Snake', ('comi', 81): 'Gondola',
}


def landmarks(game_index):
    """The catalog's named places of a game, in order (scummverse_world_catalog.h)."""
    text = (ROOT/'engine/common/scummverse_world_catalog.h').read_text()
    arrays = re.findall(r'static const WorldScene (kWorld\w+)\[\] = \{(.*?)\};', text, re.S)
    names = re.search(r'kWorldGames\[\] = \{(.*?)\n\};', text, re.S).group(1)
    order = re.findall(r'(kWorld\w+), ARRAYSIZE', names) or re.findall(r'\b(kWorld(?!Games)\w+)\b', names)
    body = dict(arrays)[order[game_index]]
    return [int(r) for r in re.findall(r'\{(\d+), "', body)]


def areas(game, rooms, links, named):
    """Entrances so every room is reachable: by doors from a named place or
    an entrance, or by walking between neighboring named places."""
    doors = defaultdict(set)
    for room, _obj, target, _arrival, _switched in links:
        doors[room].add(target)
    for a, b in zip(named, named[1:]):
        doors[a].add(b); doors[b].add(a)

    def reach(starts):
        seen, todo = set(starts), list(starts)
        while todo:
            for t in doors[todo.pop()] - seen:
                seen.add(t); todo.append(t)
        return seen
    seen, entrances = reach(named), []
    seen |= {room for (g, room) in STORY_PLACES if g == game}  # (reached by their place's answer)
    seen |= {room for (g, room) in HAND_PSEUDO_ROOMS if g == game}  # (from 0411 likewise)
    while True:
        left = [r for r, _kind in rooms if r not in seen]
        if not left:
            for g, room in sorted(KEPT_AREAS):
                if g == game and room not in {r for r, _name in entrances}:
                    if room not in {r for r, _kind in rooms} or (g, room) not in AREA_NAMES:
                        raise SystemExit(f'kept area {game} room {room}: not a room of its map, or not in AREA_NAMES')
                    entrances.append((room, AREA_NAMES[(g, room)]))
            return entrances
        best = max(left, key=lambda r: (len(reach([r]) & set(left)), -r))
        if (game, best) not in AREA_NAMES:
            raise SystemExit(f'name the area entrance {game} room {best} in AREA_NAMES')
        entrances.append((best, AREA_NAMES[(game, best)]))
        seen |= reach([best])


def main():
    out = ['// Generated by tools/world_maps.py; one map per kWorldGames entry, in order.',
           '// Room and object numbers of the audited editions only.']
    entries = []
    for index, game in enumerate(ALL):
        rooms, links = load(game)
        entrances = areas(game, rooms, links, landmarks(index)) if rooms else []
        name = 'kWorldMap_' + game
        if rooms:
            out.append(f'static const WorldRoom {name}Rooms[] = {{')
            for i in range(0, len(rooms), 10):
                out.append('\t' + ' '.join(f'{{{r}, {k}, {res}}},' for r, (k, res) in rooms[i:i+10]))
            out.append('};')
        if links:
            out.append(f'static const WorldLink {name}Links[] = {{')
            for i in range(0, len(links), 6):
                out.append('\t' + ' '.join(f'{{{r}, {o}, {t}, {a}, {w}}},' for r, o, t, a, w in links[i:i+6]))
            out.append('};')
        if entrances:
            out.append(f'static const WorldArea {name}Areas[] = {{')
            out += [f'\t{{{room}, "{label}"}},' for room, label in entrances]
            out.append('};')
        entries.append(f'{{{name + "Rooms" if rooms else "nullptr"}, {len(rooms)}, {name + "Links" if links else "nullptr"}, {len(links)}, '
                       f'{name + "Areas" if entrances else "nullptr"}, {len(entrances)}}}')
        print(f'{game}: {len(rooms)} rooms, {len(links)} doors, {len(entrances)} story areas')
    out.append('static const WorldMap kWorldMaps[] = {')
    out += ['\t' + e + ',' for e in entries]
    out.append('};')
    (ROOT/'engine/common/scummverse_world_maps.inc').write_text('\n'.join(out) + '\n')


if __name__ == '__main__':
    main()
