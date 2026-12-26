# Scummverse / Purple Meteor Initiative

Read docs/SCUMMVERSE_PROGRESS.md first, then docs/SCUMMVERSE_ARCHITECTURE.md.
The user authorizes incremental implementation, tests and focused commits. Fix
existing gameplay before advancing creator, multiplayer or ownership milestones.
Preserve the ScummVM foundation, original artwork and working sideload workflow.

## Repository mechanics

The project root is a patch distribution, not a Git checkout. `engine/` is the
pinned upstream checkout; its working changes materialize patches/0001 onward.
Never commit the engine working tree as though it were the distribution repository.
Run `python3 tools/bootstrap.py` to prepare source. Do not reset user changes.
Capture an alternate Git index of the current engine before editing; generate a
new incremental patch against it. New files must appear in that patch. Verify
`python3 tools/test_bootstrap.py` before publishing. Root changes and patches must
be committed together to the project repository on a non-main branch.

## Validation

Build: `make -C build/null -j3`. Startup: `python3 tools/test_startup.py build/null/scummvm`.
CI's build.yml (null backend) runs every portable unit test below as its own step, with the flags given here
(from 0684); a new unit test gets its build.yml step too.
Portable contracts: compile tools/test_{portrait,mobile_layout,seats,conversation}.cpp
with -Iengine and sanitizers, then run. CAMERA: tools/test_camera.cpp with
engine/common/scummverse_camera.cpp (sanitizers); through the engine,
`python3 tools/test_camera_engine.py game-data/mm-dos` (in the data suite). TOUR: tools/test_tour.cpp
with engine/common/scummverse_tour.cpp (ASan, TSan); through the engine,
`python3 tools/test_tour_engine.py game-data/mm-dos` (in the data suite; enters every stop).
SANDBOX ENGINE (engines/scummverse): tools/test_stage.cpp with
engine/common/scummverse_{stage,world}.cpp (-std=c++11, ASan/UBSan); through the engine,
`python3 tools/test_sandbox_engine.py game-data/mm-dos` (in the data suite: every
exported place, every door, everyone out, every game's verb panel, and Maniac -> sandbox
-> Maniac); test_startup covers a made-up place. VERB PANEL: tools/test_panel.cpp with
engine/common/scummverse_{panel,world}.cpp (-std=c++11, ASan/UBSan).
CATALOG ACROSS UNITS (from 0680): tools/test_catalog_units.cpp with tools/test_catalog_units_b.cpp
(-std=c++11, ASan/UBSan; once -O0 -fno-inline, once -O2). The catalog's helpers are static inline:
a row from a helper is indexed by the index helpers (worldGameIndex, worldLinkIndex, worldValueClockIndex);
a row's address is subtracted only from the same unit's own table, never across units.
In CI's build.yml (from 0681), with `python3 tools/regen_0680.py --check engine` (no plain inline
helper left). A stack whose patches come before 0680: `python3 tools/regen_0680.py engine` makes
0680's header half, then 0680's site fixes apply with `git apply -3`; read the address-math lines it lists.
CUSTOM CHARACTERS: `python3 tools/test_custom_characters.py` (the generated
include is what tools/custom_characters.py writes).
WANDERERS: tools/test_wander.cpp with engine/common/scummverse_wander.cpp (ASan, TSan);
through the engine, `python3 tools/test_wander_engine.py game-data/mm-dos` (in the data suite). LIGHTS
and DOORS: `python3 tools/test_lights_doors.py game-data/mm-dos` (in the data suite). WiFi sessions: compile tools/test_net.cpp with engine/common/scummverse_net.cpp
(ASan, TSan). Dialogue runtime without weights (ASan/TSan):
`python3 tools/test_talk_runtime.py`. Apple CI (macos-15) builds the IPA on pushes
to main, codex/** and claude/**; it is not blocked. Each IPA is stamped
`<patch>.<run>` (tools/package_ipa.py, `python3 tools/test_package_ipa.py`). Hugging Face may be blocked in
cloud sessions, so real-model probes may only be compile-checked there.
With privately supplied assets: `python3 tools/test_expansion.py game-data/mm-dos`.
PLAYTHROUGH: `python3 tools/test_playthrough_engine.py game-data/mm-dos` (in the data
suite; Maniac Mansion played to an ending in Story mode, and what Explore mode keeps
of its puzzles, with visitors about); Zak McKracken the same:
`python3 tools/test_playthrough_zak.py game-data/mm-dos game-data/zak-dos` (in the data suite).
DAMAGED FILES AND SETTINGS: `python3 tools/test_damaged_engine.py game-data/mm-dos` (in the
data suite); the new engine's side is in test_startup.
STORY vs STOCK: `python3 tools/test_story_differential.py game-data/mm-dos` (every game folder
in Story mode frame by frame against stock 2.9.1 in build/stock-2.9.1; `--make-stock` once;
in the data suite; about 2 minutes). Without that build the data suite (tools/test_all_data.py) prints
"SKIP: story differential ..." and a SKIPPED summary: that run has NOT checked Story mode against stock,
so do not report it as such. `--require-stock` makes a missing stock build a failure (from 0683;
`python3 tools/test_all_data_stock.py` checks both without game data).
It needs a full export of THIS tree in --worlds (default build/worlds: each compared game's
"<game>-v<N>.svx" at the version the build's catalog gives it), or our build exports at launch, a
spurious difference; from 0685 it stops at once without one (exit 2, nothing compared; checked without
data by `python3 tools/test_story_differential_worlds.py`).
A full export of every game now takes over an hour: tools/export_worlds.py's --timeout defaults to
14400 s (from 0687), and an export it stops is an ERROR with exit 1, not missing files found later
(checked without data by `python3 tools/test_export_worlds_timeout.py`).
RESTORE POINT: tools/test_restore.cpp with engine/common/scummverse_restore.cpp (-std=c++11,
ASan/UBSan); the mansion's use of it is in test_startup and the sandbox suite's switch.
SWORD FIGHTING: tools/test_duel.cpp with engine/common/scummverse_duel.cpp (-lpthread; ASan/UBSan, TSan).
FIST FIGHTS (Fate of Atlantis, from 0466): tools/test_fists.cpp with engine/common/scummverse_duel_fists.cpp (-lpthread; ASan/UBSan, TSan).
BANJO CHALLENGE (The Curse of Monkey Island, from 0503): tools/test_echo.cpp with engine/common/scummverse_duel_echo.cpp (-lpthread; ASan/UBSan, TSan).
END SCENES (from 0628a): tools/test_endscene.cpp with engine/common/scummverse_{endscene,world}.cpp (-std=c++11; ASan/UBSan).
CONVERSATIONS: tools/test_talks.cpp with engine/common/scummverse_talks.cpp (-std=c++11, -lpthread;
ASan/UBSan, TSan).
STORY PLAY (Story mode, kept apart from Explore mode): `python3 tools/test_story_engine.py
game-data/mm-dos` (in the data suite; Maniac's own story and every game folder under game-data/,
copy protection answered: opened, saved, back, reopened from its save exactly, game to game,
quit-saved, the app stopped and gone on, Story mode's list and Explore; tens of minutes).
Other worlds: `python3 tools/export_worlds.py game-data/mm-dos monkey2=game-data/<dir> ...`
(folders: monkey monkey2 loom indy3 atlantis tentacle samnmax ft dig comi zak;
the mansion comes from the Maniac data itself)
then `python3 tools/test_world_visit.py game-data/mm-dos` (cache in build/worlds;
scenes .svw, characters .svc; walks every door, a few minutes). Launch-time
setup: `python3 tools/test_world_setup.py game-data/mm-dos loom=game-data/loom-ega samnmax=game-data/samnmax-floppy`
(from 0323 Sam & Max's export in the opposite order too, its things file byte for byte).
Door maps and casts are generated: `python3 tools/world_maps.py` and
`python3 tools/world_cast.py` read private analysis in build/foreign/ and
rewrite engine/common/scummverse_world_{maps,cast}.inc (commit those, never
build/foreign/).
Probe runner temporarily instruments scumm.cpp; do not run probes concurrently
with builds or other probes. It restores source and binaries. Native compilation
is not iOS device acceptance. Local NPC tests are not multiplayer tests.

## Boundaries and safety

Prefer portable, narrow modules and edition-specific adapters to scattered room
exceptions. AI proposes; deterministic systems validate. No public proprietary
assets, extracted scripts, model weights, private paths, keys or credentials.
Keep private reference images and supplied game data in ignored directories.
No paid services, mainnet activity, real minting, token issuance, irreversible
transfers or destructive user-data changes without explicit authorization.
Do not create a replacement app or abandon ScummVM. Keep continuity records
honest: proposed, implemented, compiled, tested and device-tested are distinct.
