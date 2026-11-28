# Current development handoff — Purple Meteor

## Scope and baseline

Active milestone: Phase 1; latest patch 0196 (local WiFi play in the other worlds; 0195 the mansion's main power in the new engine: the circuit breakers off, the house dark as its own scripts leave it; 0194 the new engine's last doors: Loom's dragon's lair left by its door, the tour through every door; 0193 every other-world door walkable in Maniac's engine; 0192 the mansion's and Zak's own people among the wanderers; 0191 Fate of Atlantis's labyrinth, rings and travel screens walkable; 0190 Monkey Island 2's jungle and tunnels; 0189 Loom's dark rooms' holes filled; 0187 and 0188: Sam & Max's copy protection answered, its early saves reloading; 0186 Story mode and Explore mode kept apart, Monkey Island 2's copy protection answered; 0185 imported Zak's story; 0184 Maniac's own story, going on at the next start, Save now).
Working branch: claude/gameplay-fixes (from codex/scummverse-c64-baseline fde0674);
PRs target codex/scummverse-c64-baseline. Do not modify main or the Codex branch.
claude/scummverse-dev holds the same commits and is superseded.
Apple CI works since the repository became public: iOS run 38789360948 built the
0039 IPA. Earlier "blocked before steps" notes below are historical.
Delivered for the 2026-10-16/17 requests: NPC transport, chat overhaul and split
screen, local WiFi first increment, bus/tram boarding waits, other-world scenes
(0057) and their characters (0058), ten games (0060), empty rider chairs (0061)
and whole-game worlds with doors and 263 characters (0062). iPhone acceptance
remains open for all.
Previous delivered baseline: patch 0022, project commit
25197b5190fc441d68a503726faacb12de9693ba. User reports gameplay defects against
this lineage. Existing original-data tests validate the sandbox's own mappings;
they do not establish source-game authenticity or real multiplayer correctness.

## Audited defects / next queue

1. Portrait cropping: extraction chose a top square based on body width. Replaced
   with full visible sprite bounds fitted into a padded square. This deliberately
   shows whole character portraits until explicit source face metadata exists.
2. Navigation: Peru carving and Seattle forest now preserve audited box restrictions.
   Other imported rooms still clear box flags. Original
   entry scripts are suppressed. Restore audited scene restrictions through an
   edition adapter, with safe spawn/exit tests; do not merely remove the loop and
   assume rooms whose setup never ran will work. Peru walking actors are now excluded from aerial boxes; bird traversal still
   needs an explicit capability interaction.
3. Room identity: physical Zak resources are reused by different logical rooms.
   Catalog entries map resource files, omitting script-controlled object states,
   scroll regions and costume variants. Audit Mexico, Mars, Peru and Egypt from
   original logical scene setup before correcting room connections or scale.
4. Scaling: patch 0027 uses original 10:46 distant reference proportions in
   pyramid/temple exteriors while preserving visitor identities. Other imported
   costumes still use 6:5 normalization; depth-dependent perspective remains open. Investigate V1 costume variants, not assumptions
   about later SCUMM depth scaling. No arbitrary room-scale constants.
5. Portrait phone UI: current half-window rendering and native panel positioning
   need real rotation, safe-area, keyboard and input-coordinate validation.
6. Transport: patches 0035/0036 enforce companion presence and six local aircraft
   seats. Reservations survive switching and saves; late boarding respects capacity.
   Single active flight remains; no authoritative server or network multiplayer.
   Physical iPhone verification and multiple simultaneous flights remain open.
7. Chat/AI: platform-owned runtime, limited context, no durable messaging contract.
   Preserve the prior Metal buffer ownership crash fix and model integrity checks.
8. Missing NPCs: The King (0045), Guru and Nepal guard (0050) restored from
   original costumes and entry scripts. Sentry/devotee and Guru script remain.

## Roadmap and limits

Phase 1 existing bugs → portable module contracts → game-pack acceptance test →
real authoritative multiplayer/persistence → bounded AI memory/providers →
protected expansions → crafting and validated adventures → external Curator →
atomic discovery history → secure optional testnet ownership → economy prototype
and desktop adapters. Complete vertical slices; do not start all systems together.
Canonical assets remain protected. Player content uses approved physical entrances.
Most objects are ordinary inventory items. No pay-to-win or speculative token work.

## Latest scene repair

Patch 0025 replaces the Mt. Rainier scenery route with original loose-dirt object
267 (sandbox 737), enables its original open artwork, and removes duplicated
Seattle object handlers. Shared connection metadata governs the route. See
SCUMMVERSE_SCENE_AUDIT.md for verified source evidence and remaining limitations.

Patch 0026 adds audited navigation policies for Peru and Seattle, including old
save-state recovery. The full original scene/scale pipeline is not yet restored.

Patch 0028 makes actor picking in distant scenes use renderer top/bottom bounds
instead of the original fixed 80-pixel vertical column. Other scenes retain
legacy picking; current player remains excluded. Horizontal picking still uses
upstream eight-pixel graphics strips, not per-pixel silhouette tests.

## Resolved intermittent regression (patch 0029)

The walkbox failure was in gallery rendering, not navigation: an offscreen
actor's walkbox was looked up in the currently displayed room by
Actor::prepareDrawActorCostume. A cave actor in box 7 and a three-box jungle
reproduce it directly. Expansion seed 15 reproduces it in the London gallery.
Portrait preparation now skips room-mask lookup; real scene rendering retains it.

Expansion probes now accept --seed (default 0) for repeatability. Seed 4 also
exposed a test assumption: switching to an NPC already aboard a bus correctly
blocks immediate airport travel. The test now completes that bus ride first;
separate boarding/takeover checks remain intact.

## Continuation

Read AGENTS.md and SCUMMVERSE_ARCHITECTURE.md. Patch 0024 resolves the renderer
strip assertion; full expansion tests now pass in null and ASan. The next
substantive content slice is a logical
Zak scene identity/setup audit with private reference comparisons and one faithful
scene proving geometry, scale and transitions. Existing private descumm output
under build/zak-analysis can inform analysis; never publish those scripts/assets.
Record verification evidence in SCUMMVERSE_TEST_STATUS.md. No automatic claim of
complete Mars, multiplayer support, device acceptance or future background work.

## Active mobile layout repair (patch 0030)

Portrait chat previously moved upward for the keyboard while the renderer and
buttons stayed at half height. A portable point-based layout now reserves a
44-point toolbar between the game and chat, shrinking the game when typing needs
space. Rendering retains original aspect fitting and uses the resulting rectangle
for mouse conversion. UIKit sends bottom occlusion through the existing event
queue; no cross-thread UIKit reads or AI-runtime layout dependency. Safe-area
layout now assigns the new host frame before placing controls. Portrait toolbar
and chat gestures do not become scene clicks.

Portable layout cases pass with sanitizers. Apple CI compilation and actual
rotation/keyboard/device acceptance remain separate verification stages. Next:
verify Apple build, then audit plane seating/manifest visibility using original
costume data. No claim of networked transportation or complete portrait acceptance.

## Bus visibility repair (patch 0031)

A deterministic takeover test reproduced a passenger briefly appearing outside
an already-moving bus: scene entry/putActor showed the selected actor again,
while transport only hid them on the next tick. Manifest-owned visibility is now
restored immediately after actor switching and save loading, using the same rule
as normal bus updates. Two-passenger takeover/save/load/arrival checks pass under
ASan: both hidden in transit and both visible in the airport. This addresses a
local rendering/state path, not authoritative network synchronization.

Apple build blocker: commit 04f50136 triggered run 38651455882; its IPA job failed
before any steps ran and no log exists (log endpoint returns BlobNotFound).
Native GitHub jobs also failed before steps. Cause is not established from the
available connector data. Local native/ASan testing remains available; no new
installable Apple artifact or device acceptance is claimed. Resume Apple CI once
runner execution is available; do not spend money to unblock it without approval.

## Independent traveller records (patch 0032)

Flight auditing exposed that all actors beyond the original seven shared slot
zero for bookings, mansion return points, arrival origin and party history.
A regression reproduced Annie overwriting Zak's Seattle booking with Miami.
Expanded actors now own six separate saved fields (399 schema marker; 400..501
records), with legacy original-seven indices preserved. Existing save container
size is unchanged. Migration assigns the ambiguous old shared record only to the
active expanded actor; its historical owner cannot be recovered. Other expanded
actors start with empty records. Migration is idempotent.

Plane seating audit: original DOS V1 resource 11, seat object 255 uses position
(63,52), elevation byte 252 (signed -4) and facing command 249; it does not select
a bespoke sitting animation. Only one interactive seat is defined. Do not assign
that same spot to the whole cast or claim group seating finished. Next: inspect
original chair foreground/occlusion and empty-chair options, then implement and
visually verify a seat-capacity policy using original art. Private extraction
stays in build/zak-analysis, never in the repository.

Latest Apple run checked: 38651860666 also failed before any job steps. Apple
compilation remains blocked; no new IPA or device validation is claimed.

The return-trip test also reproduced scene-switch contamination: selecting an
actor already at the airport while viewing another actor in the mansion recorded
the old viewport room as the new actor's departure. Return records now update
only when the departing actor actually occupies the current room. Behavioural
tests exercise separate rooms for Annie and Zak, not just distinct key indices.

## Joining an existing local flight (patch 0033)

Characters boarding from the same origin for the active destination can now join
that flight, including their companions. Route, original owner and prior manifest
are retained. Wrong origins/destinations leave the existing flight and rejected
booking unchanged. Save/load and Arrive preserve the joined party. Arrival history
excludes the currently controlled character from its own companion mask. Existing
single-flight storage remains; this is local character travel, not networking.

Next: NPC booking/boarding consistency and original-art seating/occlusion preview.

## NPC flight bookings (patch 0034)

NPC roaming now respects a valid saved computer booking after control switches
away. A matching active flight receives the NPC in its manifest/cabin rather than
having them teleport directly to the destination. Boarding consumes the booking;
random travel remains the fallback for unbooked NPCs. Initial party selection also
prefers saved bookings over stale autonomous choices. A stale-choice regression
reproduced "NPC ignored selected booking" before the fix.

Original-seat preview remains research only: actor placement/facing/elevation
alone has not yet established correct seated rendering. Do not ship standing
actors through chairs as a completed seating feature. Group seating, native iOS
acceptance and real network multiplayer remain outstanding.

## Latest continuation checkpoint

Patches 0033 and 0034 are published as separate commits. Local native/ASan flight
join checks, full expansion seed 15, patch-prefix checks through 0034 and startup
checks pass. Apple run 38664283970 for 0034 failed before steps (no log available),
so there is still no newly verified IPA.

Private seat preview now checks successful scene/actor setup and renders three
frames. Zak is actor 24, costume 34, facing 90, elevation -4, original seat position
63,52 and walkbox 4. It still appears standing through the chair. Original room
11 has box 4 mask 3 and initial flag 128; original seat script sets flag 160.
Next concrete investigation: compare original-interpreter seat rendering and
foreground object 263/state/mask initialization, then normalize costume rendering
only if that comparison proves a mismatch. Do not replace original chair graphics
or stack the whole party in the one defined interactive seat. The preview code
and screenshots are private build artifacts, not shipped functionality.

## Companion presence and vehicle ownership (patch 0035)

Reproduced companions being recalled from another room during an ordinary update,
including a hidden bus passenger. Following now carries an actor only when they
shared the leader's actual departure scene. Bus manifests own their passengers
until arrival; aircraft and bus boarding require presence at the departure room.
Absent companions keep their relationship but are not teleported or added to the
arrival party. Reuniting in the same scene resumes following.

The focused regression covers a present companion, an absent companion and a
hidden bus rider, including save/load, plane arrival, normal transitions and bus
boarding. The older companion probe used retired airport command 20; it now uses
the current command 40 rather than silently testing a removed interface.

Seating research: a private test-only launcher now permits a Zak source-interpreter
reference without changing the shipped Maniac-only startup. Both reference and
sandbox previews are available under build/seat-*. Original script 5 also applies
costume frames 11 and 13; the earlier position-only preview omitted these. A visual
match and multi-seat capacity policy have NOT been established. Private extracted
scripts/images are not published. Continue this comparison before claiming seating.

## Reproducible original-interpreter reference fixture

`python3 tools/test_source_reference.py game-data/zak-dos` now builds an isolated
reference launcher and executes Zak's own engine path with the audited DOS V1
index. It checks plane room 11, its seven walkboxes, original costume 1 and the
seat's position/elevation/facing after rendering. It runs with the sandbox setting
both off and on and verifies that Zak never enables the Maniac sandbox. A private
launcher is no longer needed for this fixture. No source art or scripts are shipped.

This is an audit tool, not a game-pack implementation or proof that sandbox seating
matches the original. The fixture stops original cinematics and arranges seat state;
it does not test the entire original boarding puzzle. The application still starts
only its supported Maniac sandbox. Reference launcher changes are compiled solely
into temporary copies of the archives.

Current head before this tooling commit: dc427cc3efca5a720323245b50d00cc7c95c3b8e
(companion presence). Full expansion seed 15 also passed for that fix. Next: compare
original/sandbox costume and chair-mask rendering with this reproducible baseline;
retain original-art and capacity requirements. Native iOS build infrastructure is
still unverified since the previous pre-step Actions failures; no new IPA claimed.

Reference-tool validation: native/ASan pass; normal companion probe and 11 startup
cases also pass after the runner change. Apple run 38724181478 for 0035 failed
before any job steps (job 116385857974). Cause remains undiagnosed; do not mistake
this for a compiler failure or spend money/reconfigure billing without approval.

## Patch 0036 — reserved airplane chairs (2026-10-15)

Implemented a portable, atomic seat allocator and a separate DOS V1 cabin adapter.
New flights use six original chairs. Joining retains reservations; rejected parties
keep their booking and location. NPCs wait when that flight is full. Passengers start
seated, can walk into the aisle, and Use the original seat hotspot to return to their
reserved chair. Arrive remains immediate and flights have no timer or takeoff scene.
Reservations and seated/standing state survive save/load and actor selection.
Legacy flights with more than six actors remain intact in the aisle and can arrive.

Original source rendering showed two distinct causes: visitors were enlarged 6:5,
and only the original player's chair had a foreground mask. Imported seated sprites
now render at source size; the adapter extends that original mask to the matching
chairs without shipping artwork. Native Maniac bodies use a two-pixel chair-anchor
alignment. Walking still uses original geometry; transport poses do not unlock boxes.
All 21 available costumes were rendered in isolation and visually inspected in the
native build. This is native visual review, not iPhone or multiplayer acceptance.

Validation: portable allocator/mask contracts under ASan/UBSan; native and ASan
engine builds; seating and joined-flight probes; native companion-presence, flights,
full expansion seed 15 and 11 startup cases. Expanded seating tests cover standing
save/load and pre-seating-save migration, including seven-person legacy flights.
See TEST_STATUS for reconstruction and final publication verification.

Parent commit: 3a93ac9e698e773ac5db80b27a21280bb106c7ee. Patch distribution remains
on codex/scummverse-c64-baseline / draft PR 1. No proprietary images, game data or
extracted scripts are committed. No new IPA or successful Apple build claimed.

Publication verified: fd6082aa130be8a87f390a3e4b007441004e2352 on the existing
branch/PR. Native Actions runs 38750078945 and 38750070288 failed before steps;
iOS run 38750070011 job 116473836890 also failed with an empty steps list. Local
native/ASan results above remain valid. CI cause is undiagnosed, not a demonstrated
compiler error; do not claim an IPA or alter paid infrastructure. Resume from the
Mexico/Mars logical-scene audit, or investigate the pre-step CI failure read-only.

## Patch 0037 — Mexico chamber and logical temple audit

Parent: 57734176df617255ef5eab24949a808427fb60ac. Added room-scoped source object
state rules for chamber 89 / original 130, navigation restrictions and old-save
repair. Separated imported background/object color mapping from native actor colors
using ScummVM's existing Zak tables. The reference-driven chamber test compares all
21 object states and the actor-free background pixel-for-pixel, plus load repair,
exit behavior and isolation from another chamber using the same source resource.

Original-interpreter audit now covers all twelve temple scenes 156–167. Their
source resource is 53; current sandbox corridor 88 incorrectly uses Mars resource
36. Tools produce private snapshots and validate the reachable doorway graph.
The corridor replacement and Mars reconstruction are NOT complete. Next vertical
slice: stable logical scene registry/IDs, entry placements, source object layout,
links, and old room-88 save migration; avoid a shared mutable pseudo-room solution.
No proprietary assets, extracted scripts, generated reference images or runtime
snapshots are committed. Apple/device and multiplayer acceptance remain separate.

0037 validation: native/ASan chamber and temple-reference tests pass; full expansion
seed 15, seating and eleven startup cases pass. All 37 patch prefixes reconstruct
cleanly. See TEST_STATUS for precise coverage and remaining device/CI limits.


## Patch 0038 — distinct Mexico temple rooms

Parent: b8ed04c38aad4f611f1a0f1cdbd2189383e2e874. Room 88 now represents original
logical 156/resource 53. Appended stable rooms 99–109 represent logical 157–167;
other room IDs remain unchanged. Restored original object layouts, signed walking
anchors, camera limits, box flags, 52 internal doorway routes, three exterior
entrances and the crystal-chamber return to logical 166. NPC arrivals use source
anchors without changing the displayed room. Internal room travel does not reuse
UI teleporter command numbers. Shared room-capacity predicates replace stale bounds.

Saved variable 527 marks migration inside the existing 800-variable container.
Actual patch-0037 room-88 save (99-room engine) loads into the new 110-room engine;
two occupants are retained and old geometry is rebuilt. New variants save/load and
actor switching retain distinct locations. No proprietary fixture is committed.

Native/ASan temple comparisons pass for all 12 layouts, states, walking anchors,
box flags and leftmost actor-free viewport; all 52 doorway routes pass. Native
expansion seed 15 exercises all 54 imported rooms and selectable walking exits.
Visual fixture review exposed missing object-state/camera refresh in direct drawing
helpers; chamber and temple reference helpers now perform both before capture.
See TEST_STATUS for remaining validation. Original temple lighting/torch puzzles
remain bypassed in this exploration adapter; full Zak puzzle support is not claimed.

Continuation: build/temple-base.index is the pre-0038 alternate index;
patches/0038-mexico-logical-temple.patch is the distribution change. Private
build/legacy-temple.s12 was captured using the 0037 ASan build before rebuilding it.
The capture recipe is tools/test_temple_legacy.py: use a matching 0037 engine AND
compiled build, then test the resulting private save with the new test_temple.py
--legacy-save option. Never publish saves, original data, snapshots or descumm output.


## Mars interior graph — patch 0039

Twenty interior scenes now use independently audited original logical setup.
Seventeen rooms are appended (110–126); existing corridor 82, Great Chamber 83
and machine room 93 keep their IDs. Sixty interior exits follow original handlers,
with arrival-object anchors or explicit original arrival coordinates. Exterior 79's
Great Chamber entrance now reaches 83 rather than the three-door corridor 82.

The shared `ZakSceneSetup` descriptor replaces the temple-only descriptor and owns
object counts/layout/state, box flags, camera minimum/maximum and source palette.
Mars uses the same import, navigation and restoration code as Mexico. The machine
platform uses the right half of resource 35; the projection room uses the left.
Older saves with a machine-room actor in the unused half are projected into the
correct visible scene during restoration. Existing room capacity grows to 127.
Before adding IDs 128 or higher, account for upstream V1 pseudo-room mapping;
do not blindly append beyond that boundary.

Reference tests execute original entries with an explicit exploration preset:
massive doors and rock tunnels open, source machine defaults, lighting enabled.
They do not reproduce the original puzzle sequence. Full Mars support remains
unfinished: hostel/airlock variants, tram, pyramid branches, NPC behavior and
original special interactions still need source-based repair. No new iPhone build
or real multiplayer acceptance is claimed. Private source evidence stays in build/.


## Patch 0040 — reliable shared conversation

Root causes found by reading the runtime, not by device reproduction:
1. `sendTalk` refused every message without a loaded model, while Classic is
   the default, so Talk never sent on a fresh install.
2. It also refused while an ambient encounter line generated (up to 5 s) and
   while earlier replies were pending (up to 30 s per speaker).
3. A room/player change during an active talk bumped the epoch unconditionally;
   if a model was loading, the finished load was discarded and never retried.
4. iOS smart quotes produced UTF-8 that V1 speech bubbles cannot render.

`common/scummverse_conversation.h` (contract v1) owns the ordered transcript,
stable line IDs, a three-message outbox, rotating two-speaker scheduling,
departure cancellation and model-context selection. No threads, model or UI.
The llama runtime is one reply provider; classic authored lines are the
fallback for no model, filtered output and timeouts, labelled in the UI.
Messages wait in the outbox and join the transcript only after earlier replies,
so answers stay causal. A departing speaker's reply is cancelled; the other
scheduled speaker still answers. Talk pre-empts an ambient line immediately.
The talk bar renders one attributed, colour-coded transcript, keeps Send enabled
while replies are pending, follows new lines only when scrolled to the end,
disables smart quotes and uses a single header row in portrait while typing.

Not done here: conversation persistence across rooms/saves, durable memory,
network delivery, and device keyboard/rotation acceptance.

## Patch 0041 — aspect-fit portrait layout (contract v2)

Portrait reserved the upper half for the game but the picture is width-limited:
on a 390x797-point host the 320x200 scene needs 243.75 points of a 354.5-point
region, leaving letterbox bands between scene and toolbar. Layout v2 accepts the
host width and the renderer's displayed aspect (published as an integer x1000 so
UIKit and the renderer compute identical rectangles) and caps the game region at
the aspect-fit height. Freed space goes to chat (366 -> 475 points there).
Height-limited cases (keyboard visible) are unchanged. "Upper half" cannot be
reached at full width without cropping; the scene stays at maximum width.
Not device-verified: real safe areas, rotation and touch conversion.

## Patch 0042 — airport VoiceOver labels; code audit notes

Row buttons on the destination/teleport panel always announced the first page
(Maniac Mansion..Miami). Names now come from one list shared with drawing,
are relabelled per page, and rows past the end are hidden.

Code audit (2026-10-16, from source, not device): only one flight can exist
(vars 724-727); NPCs without a matching flight are moved to their destination
directly, no plane (roaming.inc ~338). The airport is reached by an edge test
needing exactly x==0 in room 1. The destination panel imitates the Zak screen
with drawn pixel text, not original art. No Elvis-related character, Guru or
Nepal guards exist in code. Peru boxes 6-8 are invisible to walkers; no bird
traversal. Zaire, Mexico and Peru "temple" rooms all use resource 39 (the
Mexico exterior per audit) with no logical setup: verify with original data.
Edge case: residents 8/17-19 are set up under var 764 but gated by var 763.

## Original data needed for scene work (not in the repository)

Place privately in ignored folders; never commit or upload publicly:
- `game-data/mm-dos/`: every `.LFL` from English Maniac Mansion DOS **V1**
  (including `00.LFL`; not the enhanced V2, C64, NES or demo releases).
- `game-data/zak-dos/`: every `.LFL` from English Zak McKracken DOS **V1**
  (index MD5 7020931d5a2be0a49d68e7a1882363e4). Each imported room is
  checked against a pinned per-file MD5; mismatches are rejected.
Needed for: scene/logical-room audits (shared resource 39), walkboxes, scale,
NPC costumes (Guru, Nepal guards, Elvis-related character), Mars rooms, and
tools/test_expansion.py and the reference probes. Optional: device saves that
reproduce bugs, kept in ignored build/ folders.

## Patch 0043 — original airports and scene views (data-verified)

Original data was supplied for this session (English DOS V1 Maniac and Zak;
kept in ignored game-data/). The new scene authenticity audit compares every
imported room against the original interpreter. Seattle, Miami, London and
Mexico City now use the original big-airport resource with each city's
logical setup; regional airports, jungles, crystal chamber 129, village 150,
hostel 180 and Stonehenge 133 use generated original setups
(tools/gen_zak_scene_setup.py). A ZakSceneView table replaces the hard-coded
color switch. Airport gate/terminal handling resolves original object roles,
not import indices. Saves made inside a converted airport are rebuilt on load
(var 528 = scene schema). See SCUMMVERSE_SCENE_AUDIT.md for evidence.

Test runner: `python3 tools/test_all_data.py game-data/mm-dos game-data/zak-dos`
runs every data test in order. It exposed three stale probes (bus/companions
room count, roaming missing the shared prelude, Seattle exit index); all fixed.
Probe captures previously used a private absolute path and silently skipped.

## Patch 0044 — retire invented scenes; original teleport sites

Rooms 64/65 (Zaire temple/crystal chamber) and 97/98 (Peru temple/crystal
chamber) have no original counterpart. Their IDs stay allocated; no link,
pad or travel request reaches them; saved occupants move to the village (63)
or carving (96) on load (var 528 = schema 2). Jungle exits follow the first
original jungle scene. Crystal pads are the five original map sites with
original platform arrivals: Seattle 92, Mexico 89, Peru 98 (0046), Egypt 76 (newly
added) and Mars 125 (was the non-original pad in room 84). The iOS panel lists
five sites. Next scene work: Cairo (71 is a pyramid passage, not Cairo), Mars
pyramid 84, split scenes 151/181/134, Nepal guard station (resource 18).

## Patch 0045 — The King; NPC source findings

Actor 17 wears Zak costume 27, which the original names "The King" (room 10
object 240 script, Bermuda alien craft); the sandbox called it "Alien pilot".
Name, dialogue personality and docs corrected; saved names migrate on load
(var 528 = scene schema 3). The original pilot is costume 10.

Original NPC sources (private descumm, for the next NPC slice):
- Guru: costume 22, room 19 at (60,56), anim 251, script 42 approaches the
  player. The original costume draws him seated cross-legged above his dais;
  restoring that costume yields levitation with original art.
- Nepal guard: costume 26, Kathmandu street 17 at (80,11); policeman name in 17.
- Stonehenge sentry: costume 24 (logical 133); airport devotee: costume 25.
- Zaire villagers: actors 10-12 all costume 21 color 9 (identical to the shaman
  in the original too); actor 10 named "Shaman".
Adding Guru/guard needs new actor slots. Maniac scripts reference 12/15/16 and
also 8/17-19 (already repurposed); audit each reference (likely blocked
cutscenes) before allocating. Not done in this session.

## Patch 0046 — Peru carving interior; bird traversal (navigation item)

Original data shows resource 43 is Peru's carving interior (ledge 138, eye
chambers 136/137), not a Nepal sanctuary. Walkers still cannot cross the
valley: the carving gives the original refusal lines. The bird feeder is an
explicit traversal (ZakTraversal table) to the ledge at the original arrival
point; eyes, windows and valley follow the original graph. Rooms 97/98 reuse
retired IDs for the eye chambers; the Peru pad lands at 137's platform.
Not done: a playable/animated bird (original actor 6 / costume 15; actor slot
6 is Wendy in Maniac), Nepal guard station (resource 18).

## Patches 0047–0049 — device report fixes (portraits, bus ghost, speech)

From the user's device screenshots (2026-10-16):
- 0047: character-gallery portraits drew Zak-side cast headless. V1 frames only
  update masked limbs, so the boot portrait decodes init, stand and talk-stop
  frames. Expansion probe compares boot portraits to later ones.
- 0048: the bus left a frozen image of the boarded player. Root cause: a full
  redraw drew hidden actors (drawActorCostume ignores `_visible`); hidden actors
  are skipped in the sandbox and riders are boarded once. Bus probe checks the
  frame after pickup.
- 0049: NPC speech split words at 28 columns and was dark text on busy scenes.
  `common/scummverse_text.h` wraps on word boundaries (tools/test_text.cpp, CI);
  sandbox speech has a solid backdrop, outline and brightened EGA colors.
Compiled and data-tested on Linux; not device-tested.

## Patch 0050 — logical scenes, original routes, Guru and Nepal guard

Logical scenes ≥128 (`zakLogicalScenes`): Stonehenge 134, Egypt pyramid
passage 135, Zaire shaman's hut 151, Mars hostel bunks 181 mount through the
saved resource mapper on their physical resource. Retired 64/65 now hold
original scenes: 64 = Kathmandu guard station (resource 18), 65 = San Francisco
phone company (resource 4); 71 is the Mars pyramid entrance (183).
Routes follow original object scripts (private descumm): Nepal street door 350
→ guard station, temple door 351 → Guru (arrival 375), yak 352 → airport
(the original $100 ride; free here); SF street → phone company → Caponian HQ;
HQ rope → Zak's apartment (link destination 54 now maps to travel 1);
Cairo → Sphinx → pyramid passage 135 / legs / Sphinx; Mars landing ↔ pyramid
entrance; hostel ↔ bunks; Zaire village ↔ hut; Stonehenge 133 ↔ 134.
Scene audit 64/75 exact, no failures (rest tolerated/unaudited).

Residents: Maniac actors 12 (Dead Cousin Ted), 15 (Meteor Police, scripts
42/43/124) and 16 (Meteor) are all referenced. Actor 15 is borrowed only while
the player views a resident scene and only when the mansion is not using it
(room 0); var 768 = borrowing scene, 769 = Maniac costume to restore.
Costumes 42/43 = Zak 26/22 (`_numCostumes` 44, static, not saved). Nepal guard
at the temple door (80,11 anim 250), Guru seated before the statue (60,56 anim
251), both with original colors; chat addresses them (authored personalities
and offline lines in `zakResidents`). Expansion probe: each resident present,
survives save/load, actor returned on leaving, never taken from the mansion.
Not done: Guru's original approach script 42, Stonehenge sentry (costume 24),
airport devotee (25), SF shops 5/6/7, apartment room 2, pyramid mazes
(resource 23), Mars pyramid 84/188.

## Patch 0051 — NPCs fly on their own

NPC travellers no longer teleport when their boarding timer ends. They board
the shared cabin: join the flight on their route at their gate, or start one
when the cabin is free (var 796 marks an NPC-started flight). A flight whose
riders do not include the controlled actor lands on its own after
kNpcFlightTime (1800 timer units, about 30 s; var 795 is the saved clock);
riders appear at the destination airport. The player is never blocked: boarding
a different route lands an NPC-started flight first. While the player flies,
NPCs on other routes wait at their gate, and the player's flight lands only on
Arrive. NPCs already called and rode the bus on their own (street stop
passage); the bus probe now proves it without the player.
Still a single cabin: concurrent flights remain future work.

## Patch 0052 — streamlined chat

User report: chat was hard to use (Talk → tap a character in the scene → "+"
→ tap again; composer disabled until someone was picked). Now:
- People row: a chip for every character here plus "Everyone"; tap to add or
  remove (runtime `toggleTalk`; removing the last person ends the chat).
- Composer always ready: with nobody chosen, a message goes to everyone nearby
  (runtime `sendNearby`: one person directly, several as a group that follows
  arrivals/departures). Contextual placeholder names the recipients.
- Header is chips + Follow (single person) + close; landscape adds Log/Hide.
  Tapping a character in the scene still works (armPick path unchanged).
Runtime behavior tested (tools/test_scene_talk.cpp, ASan/UBSan, TSan suite).
The UIKit layer is compiled only by Apple CI; not device-tested.

## Patch 0053 — local WiFi play (first increment)

Worlds → "Play together on WiFi": one device hosts (TCP port 47913, shows its
IPv4 addresses), others join by address. Same build and own game files on
each device; each person plays a different cast member. The host validates
protocol/content version, capacity (4 joiners) and character uniqueness, and
relays avatars (room/x/y, ~10/s) and speech. On each device a remote player's
character is an ordinary actor driven by their updates: no NPC roaming,
companion, passenger or AI-chat role while controlled; switching to it is
refused; leaving or disconnecting gives it back. Player chat: lines the
player says are broadcast; with no NPCs nearby the composer still speaks to
players. Info.plist has NSLocalNetworkUsageDescription.
Verified: codec/session tests over loopback (ASan/UBSan, TSan, CI) and an
engine probe where the real engine hosts and a second in-process session
joins. NOT verified: two devices, two engine processes, iPhone networking or
the local-network permission prompt. Not shared: world/NPC state, flights,
bus, inventory, saves — each device still simulates its own world.
Next for multiplayer: two-process test, discovery (Bonjour), shared flights
and an authoritative world model.

## Patch 0054 — bounded text outline (memory-safety fix for 0049)

ASan found heap overflows in `CharsetRendererPC::drawBits1`: 0049 forced the
outline shadow on all sandbox V1 text, and the outline's one-pixel offset
wrote past small surfaces (the 16-row message line, during Maniac script
prints). Upstream never outlined V1 text, so it had no bounds there. The
outline now applies only to sandbox speech on the text surface, and every
outline/glyph write is checked against the destination surface. Found by
running the probes under the ASan build; 22 probes plus the scene audit are
now ASan-clean. Speech capture unchanged. Device builds before 0054 could
corrupt heap memory when such a message printed.

## Patch 0055 — bus boarding wait; operational Mars tram

User request (2026-10-17): the bus waits several seconds for others; the Mars
tram works and waits the same way.
- Bus: boards for kBusBoarding (300 timer units, ~5 s; was 60). Riders walk
  to the door and step in; idle street characters may decide to ride; anyone
  who reaches the stop during the wait rides. Requesting a bus that just left
  says so. Scene schema 4 migrates saves made while the old bus drove.
- Tram (original object 445, button 450, script 51): runs between the landing
  site (185, sandbox 79) and the new logical scene 184 "Mars tram station"
  (same resource 27, original setup). Countdown "Tram leaving in 5 seconds."
  / "All aboard!", riders walk aboard, then a ride (kTramArrival) with riders
  hidden and travel locked; arrival at the original (13,63). The button calls
  it over empty. Mars NPCs ride and call it. Vars 797 phase, 798 riders,
  799 station/empty-call. The ride scene (resource 26, costume 20) is not
  imported: no free physical slot until the dynamic-slot work.
- Original wiring corrected: landing-site door 449 → 181 (Mars door 463);
  181 → landing site; Shuttle Bug door 452 → ship interior (81); pyramid door
  456 is at 184 (was wired from 79). 181 is the hostel entrance, 180 the bunks.
Probes: tools/test_tram.py (new), bus boarding wait + late rider, schema-4
migration. 28/28 data tests pass.

## Patch 0056 — split-screen chat (layout contract v3)

User request: while chat is open, split the screen in half. Portrait: game
on top, chat below. Landscape: chat left, game right, swappable.
`common/scummverse_layout.h` v3 `splitLayout()` (tested: 2,304 cases in
tools/test_mobile_layout.cpp) is shared by UIKit and the renderer. The talk
bar publishes inset and flags (bit 0 open, bit 1 chat on the right) through
kInputChatLayoutChanged; iOSGraphicsManager fits the picture into the game
half and shifts the draw/active rects (touches map to the moved picture).
Landscape gets a ⇄ swap button (remembered in NSUserDefaults); the button
column moves to the game half's edge. Closing chat restores full-screen
landscape; portrait closed keeps v2. Compiled only by Apple CI; not
device-tested (rotation, keyboard and touch mapping need iPhone checks).

## Patch 0057 — other worlds: scenes from the player's other SCUMM games

User request (2026-10-17): add locations and characters from Monkey Island
1/2, Loom, Indiana Jones 3/4, Day of the Tentacle and Sam & Max (user supplied
their own copies; they stay in ignored game-data/). This patch adds locations;
characters are the next slice.
- Design: the original game's own engine renders its scenes. At app start,
  `base/main.cpp` finds catalog folders in Documents (monkey, monkey2, loom,
  indy3, atlantis, tentacle, samnmax), chains each new game once in export
  mode (`scummverse_world_export`, engines/scumm/scummverse_world_export.inc)
  and then starts Maniac with its own settings restored. Export failures only
  log. The cache (Documents/worlds/*.svw: pixels, palette, walk boxes) is
  private, derived from the player's files, never committed.
- `common/scummverse_world_catalog.h`: 41 curated scenes (room numbers for
  the audited editions + descriptive names). `common/scummverse_world.*`:
  portable loader — scales to the 128-line sandbox view (area average snapped
  to the scene's own colors; point sampling for 16-color EGA art), packs
  colors into palette slots 16..255 (unused by V1 art), pads narrow scenes,
  converts walk boxes to V2 trapezoids with a routing table, builds a V1 room
  resource. Unit test tools/test_world.cpp (synthetic, CI).
- Sandbox: logical rooms 200+ (catalog order) backed by one new physical
  room 127 (`kForeignRoom`, `_numRooms` 128; static resources only, saves
  unaffected). GdiV1 draws foreign strips from the scene pixels. Walking off
  a side reaches the neighboring scene of that game when its boxes allow.
  Worlds → "Visit other worlds" (iOS) lists games (disabled until installed)
  and scenes. Saves inside a scene reload it; without the cache the player is
  moved to the airport. Chat context knows the scene names.
- Verified: 41/41 scenes export via the real binary (tools/export_worlds.py)
  and via probes; tools/test_world_visit.py visits all 41 (walks in 38, side
  exits, save/load, missing cache, home palette intact), ASan clean.
- Not done: foreground masks (actors draw in front of everything), original
  doors/objects/scripts in those scenes, characters from those games,
  device testing. Editions other than the audited ones are not exported.

## Patch 0058 — other worlds: characters from those games

Second slice of the 2026-10-17 request. 16 characters, one per scene that has
one: Stan, Guybrush and LeChuck (MI1); Guybrush (MI2); Bobbin (Loom); Indy and
Elsa (Indy3); Sophia and Indy (Indy4); Purple Tentacle, Bernard, Hoagie,
Laverne and Green Tentacle (DOTT); Sam and Max. Costume numbers for the
audited editions were picked from private contact sheets of every costume
(build/foreign, never committed).
- Export: right after a guest's scene, the original engine renders its
  costume (stand, up to 12 walk and 6 talk frames, four facings; two fills
  give exact transparency) into Documents/worlds/<gameid>-c<costume>.svc.
  `<gameid>.svx` marks a finished game; caches from 0057 lack it, so each
  installed game re-exports once to gain its characters.
- `common/scummverse_world.*`: parseSprite/fitSprite scale frames with the
  scene's own factor (nearest pixel, feet anchored) and pack colors into
  slots 224..255 (scenes now use 16..223). Lookup falls back to standing and
  to the nearest facing. Unit tests in tools/test_world.cpp.
- Sandbox: the guest borrows the resident actor 15 (same mechanism and saved
  vars 768/769 as the Guru), so walking, speech, talk chips and AI chat work
  unchanged; `Actor::drawActorCostume` hands that actor to
  `scummverseDrawGuest`, which blits the frame for its facing/state and marks
  it dirty under its own actor bit (normal background restore and depth
  order). Guests greet the player once per visit (newly written lines),
  stroll within the boxes and stop while chatting. The runtime gives them
  their names, personalities and classic lines (test_scene_talk). The iOS
  scene list names who lives where.
- Verified: real export of all 7 games (16/16 characters);
  tools/test_world_visit.py checks every guest is mounted, named, palette
  applied and drawn, plus greeting, talking and walking frames, save/load and
  returning the borrowed actor; ASan clean. Screens inspected by eye.
- Not done: foreground masks, guests' original voices/scripts, more than one
  guest per scene, device testing.

## Patch 0059 — other worlds: a fuller cast (64 characters)

User request (2026-10-17): more characters from the seven games, not just
the leads. A private scanner (build/foreign, never committed) decrypted each
game's scripts and paired actor names with costumes (105 entries, 64 high
confidence); Loom and Sam & Max have no script names, so those were matched
by eye. It also corrected 0058: Day of the Tentacle's Bernard, Laverne and
Hoagie are costumes 302, 303 and 304 (0058 used look-alike variants).
- Up to five characters per scene, 64 in all (catalog `guests[5]`), e.g. the
  SCUMM Bar's important-looking pirates and cook, the Sea Monkey crew,
  Herman, Largo, the Spitmaster, the weaver elders, the shepherd and dragon,
  Henry and Marcus, the Algiers market, Ben Franklin, George Washington, Dr.
  Fred, Sam and Max together, the carnival. Uniformed Nazi characters and the
  Hitler costume are deliberately left out.
- Engine: Maniac now allocates 30 actors; 25..29 are transient guest slots
  (Maniac's own objects start at 30, so object/actor numbering is unchanged).
  Saves still hold only the original 25 actors (loading clears the guests),
  V1 per-actor color tables are bounds-checked, and the boot-time costume
  assignment skips the guest slots. Actor 15 goes back to Zak's residents; a
  0058 save made inside a world returns it.
- Colors: scenes use slots 16..191, all characters of a scene share 192..255
  through `fitSprites` (joint RGB budget; unit-tested). Characters are
  exported right after their own scene, so they use that room's palette.
- Export marker is now versioned (`<gameid>-v2.svx`, kWorldExportVersion),
  so installed games export once more to gain the new cast.
- Chat: the roster and runtime cover actors up to 29; the runtime names guest
  slots from the catalog (test_scene_talk).
- Verified: real export 41 scenes / 64 characters; tools/test_world_visit.py
  checks every character placed, named, in the roster and drawn, plus
  greeting, talking, chatting holds still, walking frames, save/load,
  leaving, and the 0058 migration; ASan clean. Scenes inspected by eye.
- Not done: foreground masks; at most five per scene; characters do not
  interact with each other or with their scenes' objects; device testing.

## Patch 0060 — other worlds: Full Throttle, The Dig, The Curse of Monkey Island

User request (2026-10-17): add The Dig and Full Throttle (files supplied by
the user, split for upload and rejoined; FT.LA0 "Version B", DIG.LA0 and
COMI.LA0 match ScummVM's detection table), then The Curse of Monkey Island.
- Builds now enable ScummVM's `scumm_7_8` sub-engine (tools/build.py,
  tools/generate_ios.py; CI uses both). These editions are only ever run in
  export mode; Full Throttle's bike-fight (INSANE) setup is skipped there,
  so its DATA/*.rip files are not needed.
- Exporter: v7+ cameras need vertical limits (VAR_CAMERA_MIN/MAX_Y) and a
  vertical center; v7+ shadow pixels (AKOS color 13, shadow mode 1) are
  shaded background, so the two-fill capture leaves them out.
- 15 scenes (FT 5, Dig 4, Curse 6) and 16 characters: Ben, Father Torque,
  Maureen, Malcolm Corley, Adrian Ripburger and a biker; Boston Low, Maggie
  Robbins and Ludger Brink (in spacesuits on the asteroid, and on the alien
  world); Guybrush, Haggis McMutton, Lemonhead and the ghost bride. The Dig's
  names come from its scripts; Full Throttle and Curse name few actors, so
  those were matched by eye and by the costumes each scene's scripts set
  (Corley, Ripburger, Maureen and Father Torque are likely, not certain).
- The catalog is limited to 56 scenes (logical rooms 200..255; actor rooms
  are one byte). Existing scenes keep their order; tools/test_world.cpp
  checks the limit. Scenes without characters were trimmed to fit.
- Characters whose game has no walking frames for them no longer stroll.
- Verified: real export (15 scenes, 16 characters, also under ASan);
  test_world_visit visits all 56 scenes with 80 characters (ASan clean);
  Maniac startup tests pass with the larger build. Not device-tested; the
  iOS build with v7/v8 is compiled only by Apple CI.

## Patch 0061 — no painted passenger in a rider's chair

Device report: after standing up from a plane seat, a static character sat
in it. Zak's cabin art paints passengers into chairs 19, 30, 41 and 52 (only
63 and 74 are empty), so a rider assigned one of those chairs overlapped a
painted person, who showed again once the rider stood. Now every chair held
by a rider (seated, or stood up and keeping the seat) or occupied by a seated
player from another device takes chair 74's tiles in the picture, color and
mask maps (`ScummverseZakPlane::emptyChair`, applied from pristine copies on
cabin entry and whenever the held chairs change). Unheld chairs keep their
painted passengers. tools/probes/seating.inc compares the background buffer
of each chair against the empty chair, before and after standing.

## Patch 0062 — other worlds: whole games, doors and every character

User request (2026-10-17): all the characters (e.g. Sam & Max's Conroy
Bumpus, Lee-Harvey, Bruno and Trixie), and every travel-able location, so a
player can walk all over Scabb or Blood Island. Seven research agents worked
on private analysis (build/foreign, never committed): each game's door links
from its object scripts and each character's costume, room and name.
- Places are (game, room) pairs held in eight slot rooms 192..199 (saved
  variables 600..607, layout 608). Saves from 0057..0061 (rooms 200..255)
  migrate through the frozen kWorldLegacyPlaces. Any exported room can be
  visited; the 56 named places stay in the menu.
- Doors: tools/world_maps.py generates scummverse_world_maps.inc (563 rooms,
  1483 doors: door, exit, walk, map, vehicle and time-travel links; pseudo
  rooms folded into their physical room; only rooms the exporter can draw).
  A tap on a door object walks there; on arrival the player goes to the
  room the game's door leads to (map rooms travel at once). A walk that is
  stuck for 60 frames stops. A tap still pending when the player travels
  never opens a door at the new place (the probe caught one in Full
  Throttle).
- Story areas: 54 parts that the games reach only through voyages, rides
  or cutscenes (e.g. the ghost ship, Castle Brunwald, Vulture Rock) get a
  "More:" entry in the game's place menu (newly written names), so every
  exported room is reachable on foot from a menu entry (unit-tested). Menu
  place requests use kWorldPlaceRequest (above scene-bound requests); chat
  context names a story area by its entry name.
- Cast: tools/world_cast.py generates scummverse_world_cast.inc: 263
  characters (Monkey Island 32, Monkey Island 2 39, Loom 24, Last Crusade 15,
  Fate of Atlantis 28, Day of the Tentacle 36, Sam & Max 32, Full Throttle
  12, The Dig 9, Curse 36), up to five per room, with newly written
  personalities and lines. The Dig's bat creature is left out (it draws a
  few pixels). Agents corrected earlier picks (e.g. Monkey
  Island 2's Elaine is costume 10; 79 is Kate Capsize).
- Exporter: every map room and each character's costume (once, right after
  its first room); scenes are gzip "SVW2" with room objects. Full Throttle
  no longer stops in room 45 (animation steps queued sound commands that
  nothing ran; the queue is dropped while capturing). Costumes with no stand
  animation, one facing, or pictures drawn far from the actor (room
  coordinates) are searched for and centered; captures cut by the screen
  edge are re-centered; pictures not standing on the actor's feet stand on
  their own bottom center; Curse's shadow pixels (colors 0..7) are left out
  instead of drawn red; the capture no longer inherits a walk box's depth
  scale (Monkey Island's Carla was tiny). Every distinct costume of the
  cast now exports (ten were blank before, e.g. Curse's Wally, Wharf Rat,
  Elaine, King Andre and Cruff).
- kWorldExportVersion is 3, so installed games export once more.
- Verified (Linux, the user's private copies): export of all ten games, 564
  scenes and 257 character sprites in 34 s (also under ASan: clean, same
  files); tools/test_world.cpp (door maps, reachability, story areas,
  catalog, cast); tools/test_world_visit.py (also under ASan) visits all 56
  named places, mounts every story area, places every one of the 263
  characters in its own room (named, in the talk roster, drawn) and walks
  every door: 1396 lead where the map says, 71 do not (4.8%; the probe fails
  above 5%), 16 are skipped; test_talk_runtime (ASan/TSan) and the startup
  tests pass. Sprites compared by eye before and after the exporter changes.
- Known gaps: Fate of Atlantis rooms with line-segment walk paths (e.g. the
  labyrinth, rooms 50/51 and 85..88) and some doors outside the fitted walk
  boxes fail to walk through; story transitions themselves (voyages, the
  bike ride, cutscenes) are not played; scenes have no foreground masks and
  no room scripts; characters stand where placed and do not use their
  scenes' objects; seated characters have no chair; the iOS menu change is
  compiled only by Apple CI; nothing here is device-tested.

## Patch 0063 — which build is running

Device report (2026-10-17): after installing the 0062 IPA the app seemed to
be the old version. Every IPA had carried ScummVM's own version (2.9.1), so
neither the player nor a sideloading tool could tell builds apart, and a
tool may treat an equal version as already installed. CI's 0062 IPA was
built from commit 650f944 (build-info.json), so the cause on the device is
not established.
- tools/package_ipa.py stamps each IPA `<latest patch>.<CI run>` as
  CFBundleShortVersionString and CFBundleVersion, plus SCUMMVERSEBuild
  ("patch 0063, build N (commit)"), before the sideloading tool signs it;
  build-info.json records both. tools/test_package_ipa.py checks the stamp.
- The in-game menu's Connected worlds message ends with that build line and
  how many supplied games have other worlds exported for this build.
- docs/ios.md (the IPA's INSTALL.md) says how to check the build and what to
  do when an older one still opens. Compiled only by Apple CI; not
  device-tested.

## Patch 0064 — portrait play

User request (2026-10-17): play in portrait with the graphics on top and the
chat on the bottom half. The portrait layouts (contract v2, and v3's split
from 0056) existed but never showed on a phone: patch 0001 set
`orientation_games` and `orientation_menus` to landscape for every session,
so the app never rotated. Both are now `auto` (the app follows the phone).
Starting a game in portrait no longer opens ScummVM's game keyboard (rotation
already skipped it under SCUMMVERSE): the bottom of the screen is the
conversation with its own message field. In portrait the picture is
aspect-fit at the top, the button row below it, and the conversation fills
the rest (exactly half while a conversation is open, above the keyboard
while typing). tools/test_mobile_layout.cpp covers the layout contract;
rotation, the keyboard, safe areas and touch mapping in portrait are
compiled only by Apple CI and not device-tested.

## Patch 0065 — one scale for everyone in other worlds

Device report (2026-10-17, screenshots of The Dig, Monkey Island's map,
jail, Melee town and the ghost ship): Maniac characters were about twice
the size of the scenes' own characters. Scenes are shrunk to the 128-row
V1 room and their characters with them, but V1 costumes were drawn at
their own size, and nobody followed the source games' depth scaling.
- Rule: everyone is as tall as a person standing at that spot of the scene:
  the game's lead character at full scale (WorldGame::heroHeight, measured
  from the audited editions: Monkey Island 1/2 47, Loom and Last Crusade
  45, Atlantis 50, Tentacle 74, Sam & Max 70, Full Throttle 94, The Dig 63,
  Curse 268 source pixels), fitted like the scene, times the scale the game
  gives the walk box there. A Maniac teenager (72 V1 pixels: Dave, Michael,
  Jeff) maps to that height; other Maniac and Zak characters keep their
  proportions.
- Exporter: scenes are "SVW3": per box, the game's own character scale at
  its top and bottom edges (box scale or scale slot from the room's SCAL
  data; slots only scripts would set count as full size, and are reset
  between rooms). Readers keep "SVW1"/"SVW2" (full size). kWorldExportVersion
  is 4 so installed games export again. 331 of 564 rooms scale by depth
  (none in Loom and Last Crusade, whose games never scale).
- Drawing: V1 characters in other worlds are drawn by their own renderer,
  unmasked, into a screen-wide canvas with 64 rows of headroom, then scaled
  around their feet (nearest pixel); within 3% of their size they are drawn
  as before. Guests' frames are scaled by the depth scale the same way.
  Depth never goes below 10% (some far boxes scale to almost nothing).
- Verified: tools/test_world.cpp (SVW3 parse, truncation, kept boxes,
  interpolation, older files, hero heights); tools/test_world_visit.py checks
  the visitor's drawn height at all 56 named places (within 20%; all but one
  within 2 pixels) and all 263 characters drawn (depth-aware minimum), plus
  doors and story areas as before; the probe's screenshots compared by eye.
  Not device-tested.
- Not done: characters do not walk slower when smaller; seated or scripted
  poses keep their own anchors; Maniac rooms are unchanged.

## Patch 0066 — script-built rooms, map figures, guest chat crash

Device report (2026-10-17, screenshot of Last Crusade's catacomb tunnels):
Castle Brunwald is incomplete; the visitor looks wrong on the Venice
catacomb maps; talking to some characters shows "thinking" and a second
message crashes. Also asked: is local multiplayer available (yes, since
0053: Worlds menu, Connected worlds, Play together on WiFi).
- Crash: the dialogue worker remembered each speaker's last line in a
  25-entry table, but other-world characters are actors 25..29, so a model
  reply from one of them wrote past it and the next message crashed. The
  table now covers every talk actor and the line is remembered in the
  worker's shared path, so the scripted test provider exercises it.
  test_talk_provider adds two messages to guest 27 (fails with the old
  table under UBSan, now fatal in test_talk_runtime; passes under ASan/UBSan
  and TSan). Model-backed replies themselves are not tested here (no weights).
- Script-built rooms: Last Crusade (v3) reuses template rooms as "pseudo
  rooms" 128+ (55 instances of 6 templates: Castle Brunwald's corridors,
  rooms and towers, the Venice library's stacks and reading rooms). The game's boot
  script maps them, which the exporter skips, so they failed or drew the
  bare template. Door maps now keep each instance as its own room with its
  template's resource; the exporter maps it and runs the room's entry
  script for a few cycles (sounds stopped, scripts killed, actors hidden,
  the room must not change), which furnishes that instance. v3/v4 rooms
  that render to one color are retried the same way. The "show every
  object" fallback is gone (it crashed Loom 65 and Last Crusade 20 with a
  screen-strip error). Scenes are "SVW4": each object's state after those
  scripts; doors an instance does not show (`switched` links, 118 in Last
  Crusade) are not offered. kWorldExportVersion is 5. Two more story areas
  are named (Monkey Island beach, Castle Brunwald corridor).
- Map figures: on map rooms (e.g. Melee Island's map, the Venice catacomb
  tunnels) the visitor and guests are drawn at 0.3 of a standing
  person (`scummverseWorldDepth`), like the games' own map figures.
- Folder names: a later report (screenshot of the Other worlds menu) showed
  Loom and Sam & Max as "add Documents/loom" although the user had copied
  them: the folders were "loom " and "samnmax " (trailing space, as zipped
  on a Mac; the files match the audited copies). A game's folder is now
  found ignoring case and surrounding spaces, at launch and in the menu.
  The menu tells a missing folder from one that will be set up at the next
  start ("restart the app to set up") and from one whose setup stopped.
- Export robustness: the engine runs with no console input (an engine error
  ends the export instead of waiting). `<game>-v5.try` counts started
  exports; a game that stopped twice without its `.svx` (a crash, or the app
  closed during setup twice) is skipped at later starts (logged) instead of
  crashing every launch, and the Connected worlds message names it.
- Verified (Linux, the user's private copies): export of all ten games, 635
  scenes and 257 character sprites, no problems (also under ASan: clean,
  byte-identical files); tools/test_world.cpp (634 rooms, 1708 doors, 56
  story areas, every room reachable; SVW4 parse, truncation, sandbox, older
  files); tools/test_world_visit.py (also under ASan) visits all 56 named
  places and every story area, checks the visitor's map-figure height on
  25 map rooms, draws all 263 characters, and walks every door: 1550 lead
  where the map says, 66 do not (4.1%), 16 are skipped and 76 are hidden in
  their instance; test_talk_runtime (ASan/UBSan/TSan), test_startup and the
  original-data suite pass; tools/test_world_setup.py (also with the ASan
  binary) finds "loom " and "LOOM" folders and sets them up, skips a game
  whose marker counts two unfinished setups and retries one with one. The
  iOS menu changes are compiled only by Apple CI.
  Screenshots of a castle instance, the Venice library and the catacomb
  maps compared by eye.
- Known gaps: Last Crusade's castle halls 20, 28 and 32 stay dark (their
  doors' scripts build them, which the export does not run); Loom's cave 65
  is dark; Atlantis 20 and Full Throttle 13 (the ride map) are blank;
  nothing here is device-tested.

## Patch 0067 — all of Castle Brunwald on foot

User request (2026-10-17): walk around Castle Brunwald in its entirety, as
in the original. Two things were missing.
- The three floors (rooms 20, 28, 32) are floor plans: overhead maps a small
  Indy walks around. Each section is an untouchable object switched off under
  a dark cover and drawn only while its cover is off (presumably revealed as
  he explores; inferred from the objects, the reveal script was not traced),
  so the scenes exported black. Door maps now
  have a third room kind, the floor plan (tools/world_maps.py FLOOR_PLANS):
  the exporter switches every section on and its cover off (then refreshes
  the room's object states), and everyone there is a small figure who walks
  to the doors (map rooms still travel at once).
- The rooms off the halls are instances of four templates (corridors, two
  kinds of room, tower rooms) whose doors call
  loadRoomWithEgo(object, room) with variables the instance's entry script
  sets (V99..V107; read from the door scripts with descumm). The analysis had
  left them unresolved, so most rooms had no way back and some doors were
  hidden. world_maps.py's TEMPLATE_DOORS now names each template's door
  variables (numbers only) and resolves them per instance from private
  values captured after each entry script (build/foreign/links/
  indy3-vars.json); they replace the analysis's links for those objects. A
  room of 0 means no door, and the tower and guard-room windows count only
  where the outer wall has a window leading back. The same rules join the
  Venice library's stacks and reading rooms.
- 48 castle rooms (floors, entrance and great hall, kitchen, laundry,
  office, guard rooms, bedrooms, corridors, towers) are now reached from the
  entrance hall through doors and lead back to it (unit-tested). The guards'
  corridor (132, a story encounter) keeps its menu entry.
  kWorldExportVersion is 6.
- Verified (Linux, the user's private copies): export of all ten games
  (also ASan: clean, identical files); tools/test_world.cpp (door maps 634
  rooms, 1683 doors, 55 story areas, every room reachable; Castle Brunwald
  both ways); tools/test_world_visit.py (also ASan) walks every door: 1601
  lead where the map says (was 1550), 66 do not (none in the castle), none
  hidden (was 76); the three floor plans draw and their visitor is a small
  figure; screenshots of the floors and several rooms compared by eye;
  original-data suite. Not device-tested.
- Not done: the guards and Vogel are not in the rooms; doors are not
  opened or closed (a tap walks through); the floor plans show everything at
  once instead of revealing as you explore.

## Patch 0068 — Zak: the Sphinx maze and the pyramid corridors

User request (2026-10-17): walk Zak McKracken's mazes, like the one in
Cairo. A research agent read the original data and scripts (private notes
in build/foreign/zak-mazes/): the maze inside the Sphinx is fourteen cells,
logical rooms 207..220, all on the one corridor resource 23 with Egypt's
pyramid corridor 206 and Mars's 187. The resource-23 entry script draws
each cell's doorways and stores, per doorway, the next cell and the doorway
to arrive at. The sandbox had collapsed resource 23 into one bare corridor
(room 74) whose edges led to the wrong rooms; the maze, the second Sphinx
leg, the Mars sarcophagus chamber and the Egypt map room did not exist, and
the Mars pyramid door skipped straight to an invented crystal-room link.
- Scenes (original logical numbers, newly written names): 207..220 and 187
  on slot 74 (now Egypt's 206), 139 on 73 (now 140, the leg with the secret
  entryway), 186 on 75 (155), 152 on 84 (188). Setups are generated from the
  original-interpreter captures (tools/gen_zak_scene_setup.py; cell 207 from
  its entry script, its capture was taken from the wrong resource). The
  views for 74/75/84 are replaced by those setups.
- Doorways follow the original variables 44..55 per cell (42 links in
  resource 23), plus the Sphinx's secret entryway and both legs, the
  pyramid passage, both sarcophagus chambers with their stairs and the map
  room. Exploration presets open what the original opens by puzzle: the
  leg's secret entryway, the Sphinx's entryway (shown), both sets of stairs,
  the Mars sarcophagus; the dark corridors and the dead end are lit. The
  guardian at the dead end (220) runs no script here.
- Saves: rooms 200..255 were other-world places in saves from patches
  0057..0061; those saves (variable 608 unset) are now migrated before the
  Zak restore steps, and every new game sets 608 at boot, so a save made
  in the maze is never mistaken for one. The WiFi content stamp is 68.
- tools/test_scene_authenticity.py read stray byte runs in 05/03/40/54.LFL
  as pseudo-room table entries (207 -> 12, 204 and 252 -> 51); it now takes
  only the boot script's chained table.
- Verified (Linux, the user's private data): scene audit 82 of 94 exact,
  every maze cell, both corridors, the second leg and the map room among
  them; the four preset rooms differ only by the opened passage (tolerances
  with reasons, compared by eye). New tools/test_maze.py (also ASan) taps
  through all fourteen cells and back out, both pyramids and the Mars
  stairs, checking each arrival's camera, walk boxes and doorway states,
  saves and loads in the maze, and loads a legacy-layout save in 207 (it
  leaves for the airport). test_expansion (also ASan) clicks every link and
  save/loads every logical scene. Original-data suite 30/30. Not
  device-tested.
- Not done: the cells are lit (the original needs a flashlight or lighter);
  the Sphinx's other secret entryway variant (when the other leg is locked)
  and the jungle's random walk are not modelled; passages are shown open
  rather than opened by their puzzles, and the Mars pyramid door leads in
  while still drawn closed.

## Patch 0069 — play as anyone from the other worlds

User request (2026-10-17): more playable characters, especially the main
ones: Indy, the Grail Knight, Biff, Guybrush, Meathook, LeChuck, Stan,
Bobbin, Sam and Max, the Bigfoots, Conroy Bumpus and his henchman, the
Voodoo Lady, "and more than those".
- The character you control can play any cast member of the installed
  games (Worlds menu, "Play as someone from another world", then a game,
  then who; "Be yourself again" undoes it). Switch characters to play
  several at once. The choice is saved per character (variables 641..664:
  appearance key game * 1024 + costume + 1, stable across cast
  regeneration).
- They are drawn from that game's exported frames in every room, as tall
  as a person there: a Maniac teenager (72 V1 pixels) in the mansion and
  Zak's places, the scene's lead character in other worlds (times depth).
  Their name replaces the character's (Actor::getActorName), the roster
  shows their portrait (front standing frame), and chat names and plays
  them (scummverseTalkAppearance). A scene's own copy of that character
  steps aside while someone plays them.
- Portable: fitSprites takes one scale per character; the bridge keeps
  mounted characters independently of scenes (mountCharacters; guests are
  that with the scene's scale) and renders sprite portraits.
- Cast: Henry Jones joins (264 characters). The cast generator had read
  "lying down" in the description of one of his variant costumes as his
  own pose; only the main sprite's description is checked now.
  kWorldExportVersion is 7 so installed games export once more.
- Not included: Last Crusade's Biff is a castle guard in a Nazi uniform,
  which this project leaves out; Fate of Atlantis's Biff (the Barnett
  student) is in. The Grail Knight, Guybrush, Meathook, LeChuck, Stan,
  Bobbin, Sam, Max, three Bigfoots, Conroy Bumpus, Lee-Harvey and the
  Voodoo Lady are all playable, among 264.
- Verified (Linux, the user's private copies): tools/test_world.cpp (own
  scales, characters without a scene, portraits); new
  tools/test_appearance.py (also ASan): Dave plays Indiana Jones and
  Bernard Guybrush through the menu request: name, chat identity, saved
  key, roster portrait, frames beside a scene's characters, drawn height in the mansion
  (72), in Last Crusade (45 of 45 expected) and at the SCUMM Bar (35 of
  34), Barnett's own Indy stepping aside and back, save/load, refusal of
  an unknown character, and Dave again; test_talk_runtime (names and
  personalities in chat); test_world_visit draws all 264 characters;
  original-data suite 31/31; screenshots compared by eye. The iOS
  menu is compiled only by Apple CI; nothing is device-tested.
- Not done: a played character keeps the sandbox character's inventory,
  verbs and travel; WiFi partners see the original character; the
  character has no voice of their own in classic (offline) lines.

## Patch 0070 — crystal teleport pads reach other worlds

User request (2026-10-17): Zak's teleport pads should also go to The Dig,
Loom and other otherworldly places. The pad computer (the pixel destination
computer, opened from a pad or the Worlds menu) lists, after Zak's five
crystal-map sites, every named place and story-area entrance of The Dig,
Loom and Fate of Atlantis whose scene is exported here (up to 7, 8 and 14),
paged four at a time. Choosing one sends the existing place request
(scummverseTravelPlace), the same path as the Visit other worlds menu; Zak
sites keep their scene-bound commands 50..54. Compiled only by Apple CI
(iOS UI); the engine path is covered by the existing other-world probes.
Not device-tested. Patch 0071: the 0070 IPA failed to compile (the pad
type was declared after the view interface that used it); fixed.

## Patch 0072 — Sharptooth, Red Skull and a floating Murray

User request (2026-10-17): play as Murray (the talking skull, who should
levitate), Wally, the Monkey Island monkey, the three-headed monkey and all
three headhunters, among others (Doug the Mole Man too).
- Already playable since 0069: Murray, both Wallys (Monkey Island 2 and
  Curse), the monkey and the three-headed monkey (Monkey Island 1), Doug
  the Mole Man (Sam & Max; the game has only his seated pose), Lemonhead.
  "Timmy" is the monkey's name in Escape from Monkey Island, not a SCUMM
  game; the Monkey Island 1 monkey is in the list as "Monkey".
- The other two headhunters share Lemonhead's costume with their own
  animation sets (masks). The catalog's kWorldCostumeVariants names such a
  character by a virtual costume number (906, 911) with the real costume and
  its init/walk/stand/talk frames; the exporter applies them before
  capturing. Named by their masks (newly written personalities and lines):
  Sharptooth (grey, pointed teeth) and Red Skull. They replace the research
  entry that rendered the shared costume as Lemonhead again. 265 characters;
  kWorldExportVersion is 8.
- Floating: kWorldHoverers (Murray) are drawn a quarter of their height
  above their feet with a gentle bob and keep their standing pose while they
  move, as guests or when played.
- Verified (Linux, the user's private copies): MI1 export of the three masks
  compared by eye; tools/test_world.cpp (variants, floating); test_appearance
  plays Murray (floats 4..8 px, bobbing) besides the 0069 checks;
  test_world_visit draws all 265 characters; original-data suite 31/31.
  Not device-tested.

## Patch 0073 — Zak's San Francisco on foot (14th Avenue)

User request (2026-10-17): Zak must reach 14th Avenue, where the pawn shop
and Annie's place are; it could not be reached on foot.
- Original geography (Zak DOS V1 scripts, private research): the 13th
  Avenue street corner object 141 "14th Avenue" leads up the hill to room 5
  (14th Avenue: Lou's Loans, the Society for Ancient Wisdom door and stairs,
  the hair salon); Lou's Loans is room 7; the Society office upstairs is
  room 6, where Annie starts the game (the data has no separate "Annie's
  apartment"); Zak's bedroom and the street stairs both open into his living
  room (room 2), which the sandbox used to skip.
- No free physical room ID existed (56..126 all used, 127 is other worlds).
  The eleven Mexico temple passages that patch 0038 gave their own slots
  (99..109) are folded back into original logical scenes 157..167 on room
  88's resource, like the Sphinx maze (0068); each keeps its own audited
  setup. Slots 99..102 now hold 14th Avenue, Lou's Loans, the Society
  office and Zak's living room; 103..109 are retired IDs.
- Links follow the original exits and arrival points; the Society door is
  shown open (its stairs walkable); original walk boxes kept in 14th Avenue
  (sidewalk facing hints), Lou's (nobody behind the counter) and the living
  room (not inside the television). NPCs walk the same routes (the bedroom
  and stairs passages go through the living room; a new corner passage).
- Leaving the Shuttle Bug now arrives at its door (original 452), not at
  the tram end of the landing site.
- Saves: scene schema 5 (var 528). Anyone saved in old rooms 99..109 stands
  at the same spot in passage room+58; new games start at schema 5. WiFi
  content stamp 73 (room content changed).
- Not done: Lou himself (would need an extra costume slot); the salon and
  the bakery have no interiors in the original.
- New games start Annie in the Society office (original boot script), not
  in Zak's bedroom; Melissa and Leslie still start at Zak's.
- Verified (Linux, the user's private copies): tools/test_san_francisco.py
  taps every door like a player (bedroom, living room, street, corner,
  Lou's, Society office and back), checks the door, stairs and walk boxes,
  saves and loads in the office, sends an NPC up the corner offscreen,
  refuses retired IDs, leaves the Shuttle Bug at its door and loads a
  schema-4 save standing in old rooms 100/101; scene authenticity: rooms
  99..102, 88 and 157..167 match the original pixel for pixel; test_temple
  (twelve passages, 52 routes), chamber, expansion, airport, bus and cast
  probes updated (the bus probe now parks bystanders in their own rooms);
  original-data suite 32/32; startup test. Not device-tested.

## Patch 0074 — The Dig's light bridges all switched on

User request (2026-10-17): every light bridge on, so players reach every
spire.
- Original logic (The Dig's scripts, private research): a bridge is on when
  its beam object (252, 367, 394, 427, 511) lacks class 32; var 430 counts
  them. Each spire (31, 49, 56, 61, 75), the island map (77) and the hub
  (91) runs its own room script that draws its bridges as actors (light
  streams) and opens their walk boxes. The door map already had every
  bridge door; nothing drew them, and the tomb spire's bridge boxes were
  closed (the exporter never ran v7 room scripts).
- The catalog's exploration presets: classes switched off and variables set
  before a game's rooms are exported, room scripts run for the named rooms
  (whose actors stay for the capture), and the tints the two sunset spires'
  entry scripts give the bridges' colors. A light bridge is a stream of
  pulses, so the still keeps every pixel of one animation cycle. Walk boxes
  are written as the scripts leave them (tomb spire 56 boxes 8/9 open; the
  lab cliff's "off" stub 17 closed). Other games' exports are unchanged;
  kWorldExportVersion is 9 (every game exports again once).
- Doors: a door under a tap now beats one only within the 4-pixel slack
  (the island map's tap on the map spire went to the hub).
- Verified (Linux, the user's private copies): tools/test_dig_bridges.py
  exports The Dig with the real binary and checks bridge pixels in all seven
  rooms, the walk boxes and door-map reachability between every spire and
  the hub; renders of 31/49/56/61/75/77/91 compared by eye; all ten games
  re-exported (635 scenes); test_world_visit (1608 doors; the island map's
  door to the map spire now works; Dig's remaining failures are five
  on-foot doors in rooms 30/34/38/41, unrelated to the bridges);
  tools/test_world.cpp preset checks; original-data suite 33/33.
  Not device-tested.

## Patch 0075 — Fishbowls and oxygen tanks on Mars

User request (2026-10-17): humans on Mars where the original would kill them
wear a goldfish bowl and a scuba mask and tank, as in the original; not the
tentacle; Murray (the talking skull), the monkeys, the three-headed monkey
and the headhunters too.
- Original (Zak's global script 9, private research): kids without gear
  suffocate in about 15 seconds on Mars outdoors (landing site, tram
  station, pyramid entrance, outside the Face) and inside the pyramid
  always; in the Face's halls, antechambers and passages while the air
  machine is off, and in the hostel airlock while its light is on (both as
  the game starts). Zak wears a black fishbowl outline and a mask; Melissa
  and Leslie their helmets; there is no tank picture.
- The sandbox draws newly made gear over anyone who breathes in those
  rooms (zakAirlessRooms): a black bowl with a white glint around the head,
  a mask on the face and a yellow tank on the back with its hose, fitted to
  the pixels the character just drew (only its own screen strips), so it
  fits Maniac and Zak costumes and every other-world character alike; a
  figure about as wide as tall (a skull, a monkey) is all head. Not worn:
  the tentacles, the Caponian and The King, and other-world tentacles,
  ghosts and skeletons, the maintenance droid and the Cocytus aliens
  (kWorldAirless). Nobody suffocates; the gear comes off where there is air.
- Verified (Linux, the user's private copies): tools/test_mars_air.py lines
  up Dave, Zak, Melissa, the Green Tentacle, the Caponian and Bernard
  playing Murray in the hostel bunks (air: no gear) and on the landing site
  (gear on the breathers only, by drawn height and the air rule), and back;
  screenshot compared by eye; tools/test_world.cpp air checks; original-data
  suite 34/34; startup test. Not device-tested.

## Patch 0076 — The Dig's tram, called at the ledge

User request (2026-10-17): the Dig's subway should come by itself when you
near the platform's ledge, let you board, wait a few seconds for others to
board, and go.
- Original (The Dig's scripts, private research): five lines, each from a
  station off the Nexus to one at a spire (80-37, 95-29, 81-70, 83-53,
  94-60); a call switch brings the car (an animated costume), its pictures
  show it parked, the ride is a video the user's copy does not have. Today
  the sandbox moved players at once when they tapped the empty track.
- Catalog kWorldTramLines: per station its car (a door to the other end),
  the car's picture objects, the ledge (inside the platform, where it meets
  the boarding boxes), where riders step off, and the tunnel side.
- Export: each station again with its car parked ("<game>-<room>-car.svw";
  the pictures' own and the game's state switched on). The scene bridge
  fits the station in colors chosen from that picture and keeps only what
  differs (World::fitPicture, WorldBridge::mountPicture/showPicture); the
  engine draws the car into the station's background: sliding out of its
  tunnel, or a dissolve where it comes toward the viewer.
- Play (saved vars 609 phase, 610 riders, 611 trip, 612 where each car is
  parked): walking to a ledge (or tapping the car, which walks there) calls
  the car once per approach; it comes in (1.5 s), opens for 5 s ("Doors
  closing!" near the end), then leaves with everyone standing on the ledge
  and the player's companions, but never without the player (it stays
  parked, open); travel is locked during the ride; after 2 s the riders
  arrive with the car at the other end and step off; that car stays parked
  there and opens at once next time. One trip at a time ("The tram is on
  another run"). Lines are newly written. Export version 10.
- Not done: WiFi players cannot be in other worlds yet (relaying places is
  a later milestone); the original ride video is not shown.
- Verified (Linux, the user's private copies): tools/test_dig_tram.py rides
  the map-spire line: the ledge calls the car, it is drawn at the station,
  Dave, his companion and Wendy on the ledge ride (Razor standing back does
  not), travel is refused mid-ride, a save and load mid-ride keeps riders
  hidden, everyone steps off at the spire station, the parked car opens at
  once and does not leave without the player; test_world_visit takes all
  ten tram doors through the ledge (1608 doors; Dig's remaining failures
  are the five on-foot doors in rooms 30/34/38/41); tools/test_world.cpp
  scene pictures and the line table; screenshots of stations 80 and 37
  compared by eye; original-data suite 35/35; startup test. Not
  device-tested.

## Patch 0077 — Melissa and Leslie's van flies

User request (2026-10-17): the modified van should fly anywhere within reason
(outdoor places, not catacombs or castle interiors); one per game, starting at
its own spot and remembered where parked; passengers (NPCs, networked players)
along; the classic takeoff; flying like the plane, looking out through the
windshield endlessly, with Arrive.
- Original (Zak's scripts, private research): the van, the "Shuttle Bug",
  stands painted into the Mars landing site (object 454 is the empty sand
  drawn once it has gone); its door opens into the cockpit (room 30); the
  controls launch it with a countdown, the windshield's stars (494) and the
  flight colors. It never lands anywhere in the original.
- Here: the controls start a countdown (meters blinking, newly written
  lines), then everyone in the cockpit lifts off into the cockpit in flight
  (logical room 221 on the cockpit's resource: stars, flight colors; the
  riders unseen, first person); travel is locked until Arrive, which shows
  the destination computer listing kWorldVanSites (outdoor Zak, mansion and
  other-world places; other worlds only when exported). Landing parks the
  van beside the player (on the roomier side, as tall as people there) and
  the riders step out; the cockpit door leads back to wherever it stands;
  at Mars the original art shows it or the sand. NPCs only take the
  cockpit door where the van is.
- Away from Mars the van is drawn from the original's art: the landing
  site's background with the van less the same with the sand, taken once
  in the landing site and kept as "zak-van.svv" beside the other worlds'
  cache (the user's own derived data), drawn into redrawn strips of the
  background so people walk in front of it.
- Saved vars 613..618 (site, position, phase, riders, scale); WiFi content
  stamp 77.
- Not done: networked players cannot ride yet (their devices move them;
  passengers are this device's characters); no landing animation outside
  (the original has none).
- Verified (Linux, the user's private copies): tools/test_van.py boards at
  Mars with a companion, launches from the controls, checks the countdown
  lock, liftoff into the flight view, the travel lock, a save and load in
  flight, the landing request in San Francisco (van drawn: 90% of its pixels
  on the background, riders out), boarding by tapping it, the cockpit door
  back to San Francisco, the sand at Mars, a flight to Monkey Island's beach
  (drawn, scaled) and home to Mars; screenshots compared by eye;
  tools/test_world.cpp van sites; original-data suite 36/36; startup test. iOS
  destination computer and Arrive button compiled by Apple CI only. Not
  device-tested.

## Patch 0078 — Curse of Monkey Island in proportion; play the Purple Meteor

User report (2026-10-17, four iPhone screenshots): scaling problems in Curse
of Monkey Island and Fate of Atlantis; a Curse jungle scene looked cut off or
in the wrong aspect; requests to play as The Creator (The Dig) and as the
Purple Meteor, levitating like Murray or Zak's Guru.
- Curse's aspect: the phone shows Maniac's 320x200 screen 1.2 times taller
  (aspect correction), as the 320x200 games were drawn for; Curse draws
  square pixels at 640x480, so its scenes came out squeezed (a 4:3 room
  171 px wide). Scenes and Curse characters are now widened 1.2 when fitted
  (`SourceScene::widen`, `SourceSprite::widen`, catalog `worldWiden`;
  pictures, boxes, objects and door points follow); a 4:3 room is 205 px
  wide. It still sits between dark bands: a 4:3 picture cannot fill the wide
  V1 strip without cropping, which this patch does not do.
- Curse's depth: eight rooms (Puerto Pollo, Blood Island's village, the
  Carnival and others) give their walk boxes a scale only through their entry
  script (box scale slots set at run time), so visitors stood at full size
  (Dave 72 px in Puerto Pollo, about twice Guybrush). The exporter now runs
  such a room's entry script for a few cycles (Curse only: some v7 entry
  scripts need data export mode leaves out), keeps the per-box scales it
  leaves, puts back the game state it changed and sets the room up again;
  pixels are unchanged. Dave in Puerto Pollo is now 57 px, beside Guybrush.
  Export version 11.
- Fate of Atlantis: not reproduced. With the same data the Linux build draws
  Dave 40 px tall on the Seaside village dock (the guest beside him 43 px),
  while the screenshots show him at the unscaled 72 px; every scaled path
  checks out in code, so the phone may be running a build from before patch
  0065 (scale). Asked the user for the build number (Connected worlds).
- Narrow scenes: guests are placed on the scene's own picture, clear of the
  dark side bands (the hotel-lobby screenshot had one half outside it).
- The Creator: already in The Dig's cast and exported (costume 321, one
  pose for every direction; 218 is the same pose and 320/322 are cutscene
  effects, checked by a trial export). Playable from Worlds → Play as
  someone else → The Dig; verified through the engine (103 px in the mansion,
  as much taller than a teenager as beside a person in his game).
- The Purple Meteor: Maniac's own actor 16 (costume 16), offered first in
  Play as someone else. A Maniac look (pseudo game kWorldManiacLooks, key
  saved like other looks) dresses the character in that costume, in the
  Meteor's own V1 colors (Maniac colors costumes by actor:
  `scummverseColorActor`), named and chatting as the Purple Meteor (newly
  written personality and lines), hovering with a slow bob (its costume
  already floats), with no fishbowl on Mars; the character's own costume is
  kept in saved vars 666..689 and comes back with "Be yourself again".
- WiFi content stamp 78 (scene geometry changed).
- Verified (Linux, the user's private copies): test_world (widened fit,
  sprites, catalog looks); ten-game export (645 scenes, 260 characters, no
  errors; only Curse's scales differ from 0077, pixels identical);
  tools/test_appearance.py (The Creator's height; the Meteor's costume,
  colors, name, chat identity, hover 2..6 px, save/load, Melee Island, back
  to Dave); world visit: 1607 doors work, 60 fail (0077: 1608/59; two Curse
  doors in rooms whose boxes convert to slivers now fail, one works);
  screenshots of Puerto Pollo, the village, the Carnival and the beach
  checked by eye; original-data suite 36/36; bootstrap; startup test. iOS
  menu entry compiled by Apple CI only. Not device-tested.

## Patch 0079 — Zak's last two pads, the King's quiff, green Murray, the van to scale

User requests (2026-10-17): make Zak's Atlantis and Mars pyramid teleport
platforms work; the King playable in his Elvis look from the Caponians'
ship; Curse of Monkey Island's green Murray (on the plank) playable besides
the other; the van was out of scale with the characters (an Amiga
screenshot of the landing site for comparison).
- Pads: the crystal map (objects 480-486, script 60) also shows "Atlantis"
  (483) and "Mars pyramid" (485), whose scripts are empty in the original
  (Zak has no Atlantis room). Pad commands 55 and 56 now lead to Fate of
  Atlantis's lost city (area 36, when that game is exported; otherwise "isn't
  installed") and to the platform in the Mars pyramid's crystal room
  (sandbox 84, original 327), whose own platform now opens the pad computer.
  Appended, so commands 50..54 keep their meaning; the iOS pad list names
  seven Zak sites before the other worlds.
- The King (sandbox character 17, costume 27 imported as 39): as on the
  ship (original room 10's object script: Color(1), TalkColor(1),
  animateActor 24), in his white suit with the quiff frame (6) drawn over
  his standing and closed-mouth frames (`scummverseOverlayFrame`, decoded in
  startAnimActor; roster portrait too). Saves with the older grey King get
  the look on load.
- Green Murray: costume variants carry a palette room; Curse's Murray
  (costume 49) is exported a second time in room 11's palette (the ship's
  hold, green; the theater's is orange) as costume 949, "Murray (green)",
  with a newly written personality and lines; he floats like the other.
  Export version 12.
- The van: in the original's landing-site panorama (resource 27: landing
  site 79, tram station 184) Melissa and Leslie wear long-shot spacesuit
  costume 7, 27 px tall (costume 3 is 62 px), beside the painted van; the
  sandbox scaled the van against 62 px and drew everyone there full size.
  Now everyone at the landing site and the tram station is drawn at 27/62
  (the long-shot ratio table also holds the 10 px distant rooms' 5/23), and
  a parked van is scaled against those 27 px people: 2.7 times a person's
  height, as far as the room has room above and across.
- WiFi content stamp unchanged (78): no scene geometry changed.
- Verified (Linux, the user's private copies): test_world; ten-game export
  (645 scenes, 261 characters, no errors); tools/test_expansion.py (pad
  computer from the Mars pyramid platform, all seven commands land, Atlantis
  reaches Fate of Atlantis room 36, out-of-range command 57 ignored);
  tools/test_zak_cast.py (the King's costume, white suit, name, quiff frames
  only on him, an older grey King restored); tools/test_appearance.py (green
  Murray's key, name, float); tools/test_mars_air.py (Dave 34 px at the
  landing site, 72 normally); tools/test_van.py; world visit 1607 doors
  work, 60 fail (as 0078); original-data suite 36/36; Curse re-exported
  after the palette is put back (scenes and characters byte-identical);
  bootstrap; startup test. iOS pad list not compiled yet (Apple CI runs on
  push). Not device-tested.

## Patch 0080 — Play the Meteor Police and the man-eating plant

User requests (2026-10-17, with a Maniac Mansion screenshot of the plant and
a picture of the Meteor Police officer in a glass dome): play as the
"Martian police"; play as the man-eating plant, with wheels under its pot so
it just rolls around.
- Both are Maniac's own (private research of the boot and phone scripts):
  the Meteor Police officer is actor/costume 15 (the phone call's "Meteor
  Police"), the plant actor/costume 19 ("Plant"). Offered under Play as
  someone else after the Purple Meteor, as Maniac looks (kWorldManiacCast:
  newly written personalities and lines; talk color 5, as the originals),
  each in its own V1 colors (the officer green, his uniform red).
- The officer wears a glass dome everywhere, as in the user's picture
  (`worldDomed`): the air gear's bowl alone, in light gray, set on his head
  below the beacon on its stalk (the first rows at least half his width).
  Where there is no air (Mars) he breathes like a person: black bowl, tank
  and mask.
- The plant: its costume's directions are growth stages (left and right a
  sprout, away the grown plant), so it is always shown in its direction
  toward the viewer, its everyday size (`worldRoller`,
  `scummverseCostumeFacing` in the classic costume decoder), mirrored as it
  turns. The original paints its pot into the room; here a newly drawn pot
  on two wheels (17 rows under the stem, in the costume's own colors, two-
  pixel cells, scaled with long shots, masked like the costume) is drawn
  after its limbs (`ClassicCostumeRenderer::drawExtra`); the wheels' spokes
  swap at every step it rolls. It needs no air.
- A Maniac look is now recorded before its costume is set, so the costume's
  first animations already follow it.
- Not done: no rolling sound.
- Verified (Linux, the user's private copies): test_world (catalog: keys,
  names, dome, rolling stage, air); tools/test_appearance.py (the officer's
  costume, colors, name, the dome's glint; the plant's costume, colors,
  name, its everyday stage in all four directions, drawn 52..64 px with the
  pot, pot unchanged and wheels turned one step on, save/load, back to
  Dave); screenshots in the mansion, the airport, the hostel, Mars (gear),
  the landing site and Melee Island checked by eye; tools/test_mars_air.py;
  world visit 1607 doors work, 60 fail (as 0079); original-data suite
  36/36; bootstrap; startup test. iOS menu text compiled by Apple CI only (after a push). Not
  device-tested.

## Patch 0081 — CAMERA: photos and selfies

User request (2026-10-17): a CAMERA button beside AI and Talk, photos and
selfies only (no burst, no Action Freeze, no cinematic burst): tap for a
photo (CLEAN, the room alone, the default; or FULL, the whole screen), with
a white flash, the shutter and "1 photo saved"; hold half a second with a
filling ring for a selfie (the game holds still, everyone turns to the
viewer and poses from their own animations, now and then a surprise,
framed on the player and whoever is near, 1/3/5 photos posed afresh, 3 by
default, everything put back exactly afterwards); options (CLEAN/FULL,
SELFIES 1/3/5) on a panel opened by sliding CAMERA down, remembered; Photos
with add-only access (asked once, the game holding still meanwhile), or
Files › SCUMMVERSE › Screenshots when it is off; names like "SCUMMVERSE
2026-10-17 14.05.09 clean.png". The Serious Sam port's iOS photo saving was
the reference (read only); the OpenJKDF2 one was not needed.
- Portable (common/scummverse_camera.{h,cpp}, plain-types face
  scummverse_camera_engine.h): the request slot, the hold flag, notes for
  the player, whole-pixel enlarging (columns 5x, rows 6x: the 1.2 aspect;
  the longer side at least 1600, at most 4096), selfie framing (the player
  and those within three quarters of their height side to side, head room,
  4:5 to 4:3 as shown, inside the view), pose plans (standing 40%,
  mid-step 30%, talking 30%; in about one shot in four someone hasn't
  noticed or everyone stares at the player), names (a second photo within
  the same second gets -2 after the time), and a sink the saver registers.
- Game side (engines/scumm/scummverse_camera.inc, at the top of
  scummLoop): a photo copies the last drawn frame: CLEAN the main virtual
  screen; FULL the room, the line above it and the verbs at their lines
  (not the hidden banner screen), the text overlay (speech) and the V1 DOS
  line colors. A selfie (the sandbox's V1 edition only) keeps everyone's
  pose state (`Actor::PoseState`: facing, frame, animation, costume
  state, extent), the gfx usage bits and the other worlds' animation
  clocks; each shot is posed from that and drawn without scripts or
  walking (guests and characters from other games pose from their own
  frames); the frame is set by the first shot; the last stays 0.9 s; then
  everything is put back and the next step draws it (a photo waits that
  step). No scripts, timers or network polling run meanwhile (up to about
  2.5 s for five). "No selfie here" without the player in the room;
  a selfie nobody can save says so. Requests and notes are cleared when a
  game starts or ends.
- iOS (scummverse_camera_ui.inc, manual reference counting): the button
  (camera symbol, below Worlds in the landscape column, after Worlds in the
  portrait toolbar), its ring, the slide-down options, the flash, the
  shutter (system sound 1108), PNG encoding off the main thread, saving to
  Photos (iOS 14 on; on iOS 13 to Files, since adding there needs full
  library access), the "N photos saved" line once per photo or selfie, the
  game's notes. NSPhotoLibraryAddUsageDescription in Info.plist; Photos
  and ImageIO linked by the IPA workflow.
- Reviews: two independent reviews (iOS side; game and portable side).
  Fixed from them: FULL had the hidden banner screen over the room (a black
  band) and lacked speech; the test's expectations were built the same way,
  so they are now independent (each photo against the screen as drawn);
  iOS 13 would have tried Photos without the right permission; selfies
  restricted to the sandbox's V1 edition; stale requests cleared per game;
  selfie failures reported; the step after a selfie draws before any photo;
  a stuck "saved" line, double asking, the options panel's taps and
  rotation, sliding off the button, VoiceOver actions.
- Verified (Linux, the user's private copies): tools/test_camera.cpp
  (ASan/UBSan: requests, factors, enlarging, framing, poses, names,
  delivery); tools/test_camera_engine.py (new, in the data suite): CLEAN
  is the room as drawn at 1600 by 816, FULL 1600 by 1200 with the room as
  drawn and the verbs, speech on FULL; selfies of three in the mansion (a
  crowd), with Dave alone and on Melee Island (Bernard as Guybrush): no
  variable changes while held, whole pixels, 4:5 to 4:3, the saved state
  byte for byte the same afterwards and, alone, the room pixel for pixel the
  same one step later; the hold; a selfie with nobody to save it; no selfie
  without the player; three runs in a row; screenshots checked by eye;
  test_world; world visit 1607 doors work, 60 fail (as 0080); original-data
  suite 37/37; bootstrap; startup. The iOS
  button, ring, panel, flash, shutter, Photos permission and saving are
  not compiled yet (Apple CI on push) and not device-tested.

## Patch 0082 — Chaos, both Teds, the grown plant; Mars air; game folders one level down

User requests (2026-10-17, with pictures of Loom's Chaos, Day of the
Tentacle's beauty contest (Remastered) and Maniac's upstairs bathroom):
play as Chaos, levitating; play as Day of the Tentacle's Ted dressed for the
beauty contest (spaghetti for hair, the fake lips, roller skates), rolling
on his skates and otherwise still; play as Maniac's Ted with roller skates,
otherwise still; the plant fully grown; no fishbowl for the Meteor Police
on Mars (his dome is his helmet), a fishbowl for the plant there. Also:
Loom and Sam & Max shown greyed out although their files were installed.
- Chaos (Loom costume 130) hovers (`kWorldHoverers`) and needs no air. The
  hover lift is now at most 12 pixels plus the bob, so a tall character
  stays on the screen; his robe hangs below his feet line, so the gap
  under it is smaller than the lift.
- Day of the Tentacle's Ted (costume 235: white suit, sunglasses, roller
  skates, bald; the floppy data has no contest head, which is in the
  Remastered art only) is a glider (`kWorldGliders`): he keeps his standing
  pose while he moves, so he rolls on his own skates. Played, he wears a
  newly drawn dress-up (`scummverseDrawDressUp`): wavy yellow strands over
  his scalp, short over the brow and long at the back, and big red lips
  with white teeth over his mouth, fitted to his frames (they all look
  right). His frames all look right, so facing left he is drawn mirrored,
  dress-up included (`oneWay`), here and as a guest in his own world, where
  he glides without the dress-up. He wears a fishbowl on Mars (the user:
  "Ted should get a fishbowl when he's on mars"; he is dead, so the
  fishbowl is deliberate dark humor).
- Dead Cousin Ted (Maniac costume 12) is a new Maniac look (newly written
  personality and lines). He rolls (`worldRoller` with gear skates, his own
  direction): lifted two V1 rows (four pixels, `kWorldSkateLift`), with
  newly drawn skates filling them: red plates on yellow wheels whose
  spokes turn as he rolls (fixed colors so they show on any floor). He
  wears a fishbowl and tank on Mars, over his own head.
- The plant's direction is now away from the viewer: the grown plant
  (about 70 px, 86 with the pot), still on its pot with wheels. It breathes,
  so Mars gives it a fishbowl and tank; the Meteor Police officer no longer
  does (his dome stays everywhere).
- Where Mars has air (the user: fishbowls only outdoors and in the Great
  Pyramid; "inside the great chamber on mars there's breathable air"):
  `zakAirlessRooms` is now the landing site, the tram station, the Great
  Pyramid's entrance and its corridor, sarcophagus chamber and crystal
  room. The Face from its Great Chamber in (the three massive doors, the
  antechambers, passages and chambers) and the hostel's airlock have air,
  as if the original's air machine and airlock were running.
- Loom and Sam & Max greyed out: the user's files were fine (byte-for-byte
  the tested copies) but sat inside an unzipped archive's folder. The app
  now looks one folder further down too, skipping `__MACOSX` and hidden
  folders (base/main.cpp for setup, the iOS status for the menu), and
  Connected worlds names top-level folders it does not recognize.
- Verified (Linux, the user's private copies): test_world (catalog: the
  officer airless and domed, the plant breathing and grown, Ted's skates,
  the glider and its dress-up, Chaos hovering); tools/test_appearance.py
  (the plant's grown stage in all four directions, 80..96 px with the pot,
  pot unchanged and wheels turned; Maniac Ted lifted, skate plates
  unchanged and wheels turned one step on, back to Dave; Day of the
  Tentacle's Ted in his dress-up and gliding; Chaos 10..14 px over the
  floor and on the screen; DOTT Ted's lips at the front of his face either
  way he faces); tools/test_mars_air.py (air in the hostel's airlock, the
  Great Chamber, the three massive doors and the machine chamber; none
  outside and inside the Great Pyramid and at the landing site; playing
  the officer: no gear, the dome kept; the plant and both Teds: gear;
  Chaos: none); original-data suite 37/37; bootstrap; startup; tools/test_world_setup.py (game folders inside an archive's
  folder, beside a `__MACOSX` decoy); screenshots checked by eye (on the
  dark brick wall outside the Face the bowls' black rims are faint, as
  everyone's are there).
- The user's Loom and Sam & Max showed once they renamed the folders
  without the trailing spaces, on the build before this patch (which
  already ignored spaces at the ends of names here on Linux, so the cause
  on the iPhone is not certain; the nested folder is the likelier one). The iOS folder search and the new status line are not compiled yet
  (Apple CI on push) and not device-tested.

## Patch 0083 — Murray bounces and talks; selfies put every actor back

User requests (2026-10-17): "Murray should bounce to move around. And his
mouth should move when he's talking." (Both of Curse's Murrays, the skull
and the green one of the ship's hold.)
- Murray no longer floats (`kWorldHoverers` keeps the Purple Meteor and
  Chaos). He is a bouncer (`kWorldBouncers`): at rest on the ground; while
  he moves, hops like a ball half his height high (at most 16 pixels, one
  hop every 24 ticks), a hop under way finished when he stops
  (`worldHop`, per character and per scene guest); posing for a selfie, on
  the ground. As a guest in his own world he now hops about too (he did not
  move before, having no walking frames).
- His mouth: the exported talking frames (two, the jaw about a pixel apart
  at this size) barely showed. Talking now draws his standing frame with
  the head above his jaw (54 rows in 100 from the top) lifted two rows
  every other talking step, the gap his frame's darkest color: a mouth
  opening and closing.
- Sprite drawing options are one `ScummverseSpriteStyle` (hover, glide,
  dress-up, one-way, hop, jaw).
- CAMERA fix (patch 0081's selfie): its full redraw marks every actor for
  drawing, those in other rooms too, and clears every actor's background
  reset; only the people in the room were put back, so a character sent
  elsewhere could come out of a selfie marked (the data suite caught it
  once in 37 tests: "The selfie changed the game (alone)"). A selfie now
  keeps both flags for every actor and puts them back.
  tools/probes/camera.inc clears the flag on those it sends away before
  the lone selfie, so the case is tested every run (it failed every run
  without the fix, and passes with it).
- Verified (Linux, the user's private copies): test_world (bouncers, the
  jaw, no longer hovering); tools/test_appearance.py (Murray on the ground
  at rest, 13 px hops with two landings while walking, landed after, his
  mouth open 22 and closed 18 of 40 talking steps; green Murray on the
  ground; the other looks as before); tools/test_camera_engine.py three
  runs in a row; original-data suite 37/37; bootstrap; startup;
  screenshots (closed, open, mid-hop) checked by eye. Not device-tested.

## Patch 0084 — the CAMERA's iOS code compiles

Apple CI run 84 (0081–0083 pushed, the CAMERA's iOS code compiled for the
first time) failed with one error: scummverse_camera_ui.inc used
`scummverseCameraNoPhotos` before defining it. It is now defined above its
first use; nothing else changes. Compiled by Apple CI only after this push;
not device-tested.

## Patch 0085 — TOUR: every location, numbered

User requests (2026-10-18): "an NPC I can spectate who systematically walks
through every single room/location, which I can just sit back and watch
looking for bugs. Each room/location it enters should have a label/
identification number I can make note of to report bugs"; "If there's no
way to traverse a location it should just warp to it. But I want it to get
to every location"; all twelve games.
- The guide is the character the player controls, on autopilot (the camera
  follows it); Stop brings it back to where the tour began. (A separate
  NPC would need the sandbox's travel, which moves the controlled
  character, to move someone else: offered to the user, not built.)
- 773 stops with every game installed: Maniac Mansion's 37 rooms a kid can
  stand in (private research of the original scripts: each is a
  loadRoomWithEgo target; close-ups, title, cutscene and ending rooms
  excluded; the same rooms as mansionPassages), Zak's 102 (apartment,
  airport, street, imported rooms, logical scenes), then the 634 rooms of
  the ten other games' door maps. Stop numbers come from static tables only,
  so they are the same on every device; stops of games not installed are
  passed over.
- Route: per game, from its first room, the nearest room not yet visited by
  doors (breadth-first over mansionPassages, zakLinks or the door map,
  passing back through visited rooms: "on the way through …"), else a warp
  to the next unvisited room; 109 warps (the 12 game starts, rooms no door
  reaches: by plane, bus, tram or cutscene). Doors are used the way a
  player's are (scummversePassage, the zakLinks travel,
  scummverseFollowLink); a door that will not take the guide falls back to
  a warp. All of it as though landing, so no ride (a plane mid-flight, a
  tram) holds the guide; other-world travel now honors that too.
- In each stop: settle, walk across (to 12% and 88% of the room's width
  and back to the middle, each at most 10 s), a last look, then on.
- Label (top left, over the game): "Stop 137 of 773 · Zak 84 · Mars pyramid
  crystal room", "· warped" when warped there; tap it for the controls.
  Controls (Worlds menu › Tour every location): Start / Start at stop N
  (remembered in the configuration, scummverse_tour_stop), Start over,
  Go to stop… (a number), Next, Previous, Stop the tour.
- Verified (Linux, the user's private copies): tools/test_tour.cpp (ASan/
  UBSan and TSan: requests, label, whole-character truncation, two
  threads); tools/test_tour_engine.py (new, in the data suite): stop 1 walked
  across, stop 2 reached through its door by itself; Stop returns home;
  Resume at the remembered stop, Next, Previous; stops 2..12 on their own
  all through doors; every one of the 773 stops entered by number, in the
  room it names; every door of the route taken from the stop before: 1073
  doors, 6 fail (door objects absent from the exported scenes: Monkey
  Island 2 rooms 61 and 82, Atlantis 48, Day of the Tentacle 21; the tour
  warps there); screenshots checked by eye. The iOS label and menu are
  compiled by Apple CI only after a push; not device-tested.

## Patch 0086 — TOUR: one clean pass, continuous walking

User requests (2026-10-18): "There should be no stopping just continuous
walking"; then "I don't like the way he doubles back and goes back and
forth. It should be one clean pass through and only revisit locations to
get to ones he hasn't been to yet".
- One pass through each stop: from where the guide comes in straight on to
  the door out (the next stop's first door). Only where that door's walk
  spot lies within a quarter of the room's width of where it came in (a
  dead end entered and left by the same door, or doors side by side), or
  there is no door out (a warp follows), does it first walk to the
  walkable spot farthest from where it came in (a walk box corner as the
  boxes take it: a room's far end, a winding path's other end), the one
  turn. Rooms are still revisited only on the way to rooms not yet
  visited (the 0085 route, unchanged).
- No pauses: a step that starts no walk (already there, a warp, a door
  taken) is followed by the next in the same update (scummverseTourAdvance,
  at most 8 steps), so the guide stands at most the one frame between two
  walks. Every stop is still shown at least a second for its label to be
  read: where the walk is shorter the guide waits at the door out.
- The label's stop is now kept apart from the stop being walked to
  (_scummverseTourShown): Next, Previous, the remembered stop and the
  menu's "Start at stop N" follow the stop on the label, since the guide
  heads for the next stop's door as soon as it arrives.
- Fixed on the way: in other games' rooms the tour's walks counted as taps,
  so a walk ending near a door (or the side exit of a game without a door
  map, or the mansion's road and airport edges) took the guide off its
  route into another room under the old label. Taps and edge exits are
  ignored while touring (the tour takes its doors itself); a tap pending
  from before the tour is dropped.
- Other worlds (players too): a walk that comes back to a spot it has
  already passed ends there (scummverseWorldDoors). Converted walk boxes
  could send the V1 walker round a loop (Monkey Island room 141: about
  10 s circling) or back and forth; the existing check caught only a
  walker standing still.
- Found, not fixed: in some rooms of the other games the guide cannot walk
  from the spot a door puts it on (the walk ends at once: the box there
  does not lead on); it waits its second and goes on. Part of task #25
  (converted walk boxes).
- Independent review of the first version (read-only) found no blocker;
  applied: the road and airport edge exits are disarmed when the tour ends
  (home may lie at an edge), and walks go nowhere in a room without walk
  boxes (no stop has none today). Left as is: the one frame of standing
  pose where one walk ends and the next begins.
- iOS: the screen stays awake while the tour runs (idleTimerDisabled), so
  it can be watched or screen-recorded without the phone locking; docs/
  ios.md gives each game's first stop for recording a game at a time.
- Verified (Linux, the user's private copies): tools/test_tour_engine.py
  now also walks the mansion's stops 2..12 and the first seven stops of
  Zak's world and of each of the ten other games on their own, requiring
  every stop in turn (none skipped), the guide in the stop's room until
  the next, never more than one step without walking apart from the wait
  at a door (all twelve: 1), at most one turn back in a stop (32 pixels
  or more; the mansion and Zak strictly, other worlds listed: none turned
  more than once), and each stop shown at least 14 steps; the rest as in
  0085 (773 stops entered, 1073 doors, the same 6 failing). The iOS change
  is compiled by Apple CI only after a push. Not device-tested.

## Patch 0087 — TOUR: 2x, 4x and 8x speed

User requests (2026-10-18): "Can you make options to make him walk in 2x
and 4x speed?"; "Can you make an 8X also".
- The tour's controls have Speed: 1x, 2x, 4x, 8x in turn. While touring
  the whole game plays that much faster (waitForTimer waits a half, a
  quarter or an eighth as long between game steps), like a video played
  fast: the
  guide's steps and legs, other characters and animations alike, rather
  than the guide alone sliding faster. Normal speed again whenever the
  tour is not running. The choice is remembered (scummverse_tour_speed).
  Every stop still lasts at least a second of game time, so an eighth of
  a second at 8x; the iOS label now refreshes five times a second (was
  twice) so a quick stop still shows. Played fast, the screen is shown at
  most about 60 times a second (every 16 ms; the steps between are drawn
  but not shown), so a display that waits for the screen's refresh does
  not hold the game back (8x of Maniac Mansion's 9 to 18 steps a second
  would be more than 60).
- Portable: common/scummverse_tour Tour::setSpeed/speed (1, 2, 4 or 8,
  else 1; under the mutex; reset to 1).
- Verified (Linux, the user's private copies): tools/test_tour.cpp (ASan/
  UBSan and TSan: speed values, clamping, reset, two threads);
  tools/test_tour_engine.py: 4x and 8x taken up and remembered, a 500 ms
  wait 549 ms at 1x, 137 ms at 4x, 68 ms at 8x touring, 550 ms at 8x not
  touring; back to 1x; the rest as in 0086. The 60-a-second showing is
  not measured (the test's null screen does not wait). The iOS menu and
  the faster label refresh are compiled by Apple CI only after a push.
  Not device-tested (how fast and smoothly an iPhone plays 8x is not
  known yet).

## Patch 0088 — TOUR: control bar, pause, 16x

User requests (2026-10-18): "It needs 16x"; "Changing the speed requires
going in and out of the menu because it closes every time I change it";
"When in tour mode make a button that I can pause and rewind if possible
in the main interface so I don't have to go into that menu. If I see a bug
I want to be able to quickly pause and hit like a left arrow button which
goes back to each numbered location while it's paused. So I can take
screenshots of bugs to send you"; "I want this on the main screen
somewhere when tour is enabled. Not hidden in options".
- iOS: while touring, a bar on the game's screen under the label:
  previous stop, pause/play, next stop, speed (1x, 2x, 4x, 8x, 16x in
  turn), go to a stop by number (asks the number), stop the tour. Tapping
  changes only that; the tour's menu is not needed (the label still opens
  it). Narrower buttons on a narrow screen, clear of the buttons on the
  right. The pause icon follows what was asked
  until the game says so (scummverseTourAsked).
- Pause: the guide stops where it is (the player may walk it about); the
  label stays. Paused, Previous and Next warp from stop to stop and stay
  paused (only a warp is made while paused: scummverseTourAdvance); Play
  walks again to the walk that was under way (the far end, or the door
  out: _scummverseTourTarget, the door point) from where the guide is. The
  game plays at normal speed while paused.
- 16x: the speed's last step (Tour::setSpeed 16; the screen still shown
  at most every 16 ms). How close an iPhone comes to 16x is not known.
- Requests now wait in order (at most 16; the oldest go), one taken a game
  step, so quick taps all count: two taps on Next go two stops on.
- Verified (Linux, the user's private copies): tools/test_tour.cpp (ASan/
  UBSan, TSan: requests in order and capped, paused, 16x, two threads);
  tools/test_tour_engine.py: a 500 ms wait 34 ms at 16x, 549 ms paused;
  paused 60 steps the guide and label unchanged; Previous then Next twice
  while paused land on the stops before and after, still paused; Play
  walks on; the rest as in 0087. The iOS bar is compiled by Apple CI only
  after a push. Not device-tested.

## Patch 0089 — Lights on in dark rooms; doors opened before going through

User requests (2026-10-18): "if doors were closed, characters would walk
through them without opening ... if they come upon a closed door to open
it automatically"; "I also want the lights to be turned on in dark rooms
by default if there's an in game light available. Like the maniac mansion
basement by the reactor".
- Lights: the original starts six rooms dark (global script 1 sets their
  "light is off" bit, 2816 + room; script 55 lights a room from it): the
  phone hall (5), the basement by the reactor (8), the wall-safe closet
  (9), the crawlspace (15), the medical office (22) and the darkroom (23).
  Each has its own light (switch, lamps, desk lamp, red light) whose Turn on
  clears that bit and nothing else (private research of the scripts,
  confirmed by running each Turn on). The sandbox clears the six bits once
  per game (var 619, kScummverseLightsVar): at its start, and on loading a
  save made before. The switches work as before; a light switched off stays
  off. Zak's rooms and the other games' are already shown lit.
- Doors: Maniac Mansion's walking characters already opened a door as they
  set off to it; the tour guide's opened only as it left the room, unseen.
  The tour now opens the door as the guide sets off to it (both sides).
  Zak: the player, Zak's walking characters and the tour went through
  closed doors; now a door opens as someone goes through it, and the door
  back on arrival, but only Zak's closed doors whose open picture was
  checked by eye (14 of 30) and that are not in a scene set up as the
  original's own (zakSceneSetups, held to the original's states by
  tools/test_maze.py: the Sphinx maze, the pyramids, the jail, the
  hostel...): 8 doors (zakOpenDoors). In the imported rooms other doors'
  open pictures draw garbled (the hut, the hostel corridor), reversed (two),
  or with someone painted in the doorway (the guru's). Opened Zak doors close again when
  the room is entered anew (its states are restored then).
- Not done: the other ten games' rooms are exported pictures with their
  doors drawn in as the room starts; opening them needs each door's open
  picture in the export (a new export version and re-export), proposed.
- Verified (Linux, the user's private copies): tools/test_lights_doors.py
  (new, in the data suite): the six rooms lit in a new sandbox; the
  basement's switch off (dark, and dark again after leaving and coming
  back) and on; an old save lit once; the tour walked through Maniac's
  stops 2..37 and Zak's 38..139: 49 Maniac doors open as the guide set off,
  5 of Zak's clean doors and 8 doors back on arrival, 122 other Zak door
  objects left as drawn; tools/test_maze.py passes; the player's walk through Zak's
  jail door opens the door back (in room 67). Not device-tested.

## Patch 0090 — Picture-pass fixes

User requests (2026-10-18): "When you do the picture pass I want to know all
the errors you find"; "Can we keep making corrections without building yet?"
The picture pass (a private probe: the tour paused, every stop gone to and
its screen saved under build/tour-shots/, then looked over) found broken,
blank and badly placed stops. Fixed here:
- Arrival spot in other worlds (`fitScene`): the middle of the lowest walk
  box at least a quarter the size of the biggest, instead of the biggest
  box's center (that put the guide in the sky, in lava or water, or with
  the head cut off on stops such as 239, 611, 666, 711).
- Characters there (`scummversePlaceGuest`): of the floor spots across the
  scene, a step behind the arrival point, the one with the most room (up to
  48 pixels) from the player, the arrival spot and the others, nearest its
  own side; with no room left (a narrow scene, wide characters) a step
  further back. Whoever arrives is drawn in front of them. They used to pile
  up on and in front of the guide (Curse rooms 21 and 36, the Edison
  grounds).
- Tour spots: Maniac's art studio stop stands clear of the easel; Zak's
  Mars landing site (79) stands at a picked spot, clear of the tram.
- Export (version 13, every game exports again): a v3..v6 room that comes out
  one color is retried with its entry script (was v3/v4 only); one color
  even then is no place and is not exported (Loom 65, Atlantis 20, Full
  Throttle 13: a black or beige backdrop). On the phone an older export's
  scene of such a room is emptied; the tour and the menus (story areas,
  crystal pads, van sites) pass over empty scenes, and doors into them do
  nothing (7 doors: two in Atlantis to its room 20, five in Full
  Throttle to its room 13).
  Loom's pictures have holes (solid black) where animation frames go; where
  a frame's rectangle is a hole in a lit picture, the first of the frames
  there that fills it is drawn (the waterspout, the beach, the glass city,
  the sky, the tents...). Day of the Tentacle's room 11 is cut to its 144
  picture rows (a pink block below them).
- Not fixed (reported): holes in Loom's dark rooms (26, 28, 31, 50: their
  frames cover little of the hole, or the room around is dark too); stops
  whose walk boxes are all near the top (the guide is cut off by the top
  edge: 240, 476, 576, 696); the scale in two Curse rooms (728, 729); a
  light effect drawn as stripes (693); a few stops that are not real
  places (cutscene or map screens: 230, 514, 614, 616, 662, 697); the map
  guide standing in the sea (153, 155, 164); stop 166's label.
- Verified (Linux, the user's private copies): the picture pass again over
  all 773 stops (the blank stops gone, the guide visible at the crowded
  ones, the Loom holes above filled), compared stop by stop with the first
  pass by an independent review (no stop worse; a few unsure ones checked
  at full size); tools/test_world (ASan, UBSan); the data suite, 39 tests
  (world visit with the 0089 build as baseline: the same doors work but
  the 9 into or out of the three dropped rooms, 1589 work, 68 fail; 54
  story areas, the Loom cave dropped). The iPhone menus' changes are not
  compiled here (Apple CI builds them). Not device-tested.

## Patch 0091 — The van's destination chosen aboard; the Mars tram comes by itself; Ted from the side; the TOUR bar off the picture

User requests (2026-10-18): "Make the tram work from the pyramid back to
the great face on mars. It comes after a few seconds."; "Take the controls
off the screen in tour mode. I want to see the tour unobstructed. Put the
controls somewhere else, if possible"; "Give Ted a sideview. He's always
looking forward."
- Tram: its call button stands at the landing site only, so at the tram
  station by the pyramid nobody could call it back. Now whoever waits at a
  station where it is not (and it is idle at the other) brings it over
  after two seconds ("The tram is on its way."), empty, three seconds'
  ride; then boarding and the ride back as before (kTramCallWait); not
  while touring (the tour's pictures keep the tram put).
- Ted: Maniac's costume for him shows him only from the front. Facing left
  or right he is newly drawn from the side (a narrower wrapped figure with
  a nose, in his own colors; the skates seen side-on), the costume's own
  frames left out then (ClassicCostumeRenderer::drawsFigure, catalog
  kWorldProfiles).
- TOUR: the stop's label and the bar move off the game's picture: in
  landscape into the band left of it, where the renderer drew the picture
  (published by the iOS graphics manager, scummverseGameRect; the label up
  to six lines, the buttons in rows of three, or two in a band 88 to 132
  points wide, which is the iPhones'), in portrait to the top of the chat
  area under the toolbar; over the picture's top left only where neither
  has room (a split screen, the smallest phones).
- Van (user, with a picture of the destinations: "This screen should
  appear as soon as you get in the van. You choose a destination and then
  it shows the animation take off. And you can chill in the van until you
  hit arrive"): aboard on the ground the destinations show at once (on the
  iPhone; once a visit to the cockpit, not for the tour; the controls show
  them again); the one chosen is kept (variable 620, kVanDestinationVar)
  and the countdown and liftoff follow; Arrive lands there. Chosen in
  flight (no destination kept, as in a save from before), it lands at
  once, as before. The user's van that always came down at the Shepherds
  Meadow: on the desktop every landing goes where asked (the meadow first,
  then San Francisco, Monkey Island, Barnett College, the mansion and the
  asteroid, each with a save and load in flight); not reproduced.
- Verified (Linux, the user's private copies): tools/test_tram.py (the
  tram coming to whoever waits, both ways, and the ride back from the
  pyramid's station), tools/test_appearance.py (over a plain color: Ted 14
  pixels wide across his middle from the side, 20 from the front, his
  nose ahead of him both ways, facing away his own costume), tools/test_van.py
  (destinations shown aboard, the choice starting the countdown and kept
  through a save and load in flight, Arrive landing there; a choice made
  in flight landing at once); the data suite, 39 tests: 38 passed, the
  camera test once failed (three selfie shots alike on Melee Island) and
  passed on three reruns (intermittent, cause not found). An independent
  review then found the landscape band rule unreachable on iPhones (the
  layout's band is 90 to 120 points there), the side figure tied to the
  skates, the tram sending itself during the tour, the cut-off redraw flag
  lost and a weak test; all fixed, and the van, tram, tour, appearance,
  camera, portrait and Mars air tests passed again. The iPhone code (the
  TOUR bar's place, the published picture rectangle, the destinations
  shown on boarding) is not compiled here (Apple CI builds it). Not
  device-tested.

## Patch 0092 — The tram's platform swept of its sand

User request (2026-10-18, a picture of the Mars landing site): "Clean the
sand off for continuity that the tram works lol".
- The sand drifted over the tram's platform is the original's object 451
  ("sand"); with its state 8 the original draws the platform swept (its
  own picture: grey slabs on legs). At both tram stations (the landing
  site and the tram station, one resource) it is set so from the first
  look (scummverseApplyTramState, every update there; kZakTramSand).
- Verified (Linux, the user's private copies): tools/test_tram.py (the sand
  object swept at the landing site; the rides as before), test_mars,
  test_mars_air, test_van, test_tour_engine, test_scene_authenticity (86
  of 99 rooms match an original scene, as before); a screenshot of the
  landing site shows the platform. Not device-tested.

## Patch 0093 — Ted from the side, redrawn with his glasses

User (2026-10-18): "The ted side view is terrible. What about his glasses?"
- The side view (0091) is drawn again after his front: his skull as wide,
  his glasses' round lens (dark rim, white glass) in front of his face
  with its arm back toward his ear and his nose under it, his arms folded
  at his chest and the dark band at his waist as from the front, the
  wrappings in short bands like his own.
- The appearance test now checks what matters for a side view: his
  glasses and nose ahead of his hips the way he faces (4 pixels, both
  ways), left and right differing from the front and from each other,
  facing away his own costume.
- Verified (Linux): tools/test_appearance.py; a screenshot of him facing
  front, left and right was sent to the user for a look. Not
  device-tested.

## Patch 0094 — The character screen, without the opening

User (2026-10-18): skip Maniac Mansion's opening and go straight to a
character screen of 12 boxes, one per game, each showing its main
character; a tap plays them, a long press lists everyone in that game;
"Play as someone else" in the game comes back to it. "Don't put 'all' in
each box. Just make a note on the screen somewhere which says long press
for all".
- A new sandbox game no longer plays the opening: at the end of the boot
  the boot scripts run on at once (waits and messages cut short, sound
  stopped) until the sandbox is ready, and the character screen opens.
  Loading a saved game is unchanged (it never runs the boot).
- The screen (iPhone, scummverse_cast_ui.inc): "Who do you want to play?",
  the note "Long press a game for everyone in it", Done, and 12 boxes
  (3 across in portrait, 6 in landscape, scrolling when they don't fit):
  Maniac Mansion (Dave), Zak McKracken (Zak), then the ten other games
  with their leads (catalog kWorldLeads: Guybrush in both Monkey Islands
  and in COMI, Bobbin, Indy twice, Bernard, Sam, Ben, Boston Low). The faces are
  drawn from the player's own files, as the roster's are. A game not set
  up is dimmed with "Add Documents/<folder>" and a tap says how.
- A tap plays the lead: Dave or Zak as themselves; someone from another
  game takes their look and goes where they live (Guybrush to Melee
  Island). The long-press list has everyone with frames: Maniac's people
  and its four looks (Purple Meteor, Meteor Police, the man-eating
  plant, Dead Cousin Ted), Zak's people, each game's cast once by name.
- "Play as someone else" in the Worlds menu (command 61) and the game's
  own New Kid button open the screen; the separate "Choose character"
  entry and the old play-as menus are gone. Off the iPhone the roster
  stays.
- Long press opens a scrolling list (some games have over thirty people),
  Cancel closes it; a game not set up says how to add it.
- Tests: two probes that needed Zak missing at the start (worlds,
  airport) now start the game without him, since the boot reaches the
  sandbox before a probe runs. tools/test_cast.py (in the data suite):
  the sandbox ready at the end of the boot, the screen shown once, 12
  boxes, the leads (Dave, Zak, each game's), a face for each game set up,
  Guybrush played on Melee Island, Bernard as himself, "Play as someone
  else" and New Kid showing it again.
- Independent review of the iPhone code (it cannot be compiled here): no
  compile errors found; fixed from it: names that may be missing, frames
  checked for without reading them (73 MB of files read on each opening),
  the long list, the Done button's size, light status bar, pressed tiles,
  labels shrinking to fit, and a retry when an alert is up at the start.
- Verified (Linux, the user's private copies): data suite 40/40 before
  the review fixes (two failed on the first run before their setup fix;
  re-run, passed); after them cast, worlds, airport and appearance again;
  bootstrap, startup. Not compiled for iOS yet (the screen is iOS only);
  not device-tested.

## Patch 0095 — Everyone sits on the plane

User (2026-10-18, playing Dr Fred, a screenshot of a woman standing in the
aisle): "Why is she not sitting when I got on the plane? ... Everyone
should sit on the plane and replace the painting. Even the man eating
plant, Ted, the rat, the parrot, the creator, etc"
- Someone boarding with the player was already seated (reproduced:
  Dr Fred with Annie and Melissa following, all three seated). A rider in
  the cabin without a chair was not: one in by another way, or one the
  player had stood up and then switched away from. They stood and
  wandered the aisle.
- Now anyone in the cabin other than the player walks to their chair (or
  a free one) and sits; the painted passenger in that chair goes, as for
  everyone seated. Only the player stands up, by walking, and sits again
  with the seat as before; no other walk takes a rider out of a chair.
  Six chairs: a seventh still stands.
- Looks: the plant, Ted and the Meteor sat on wheels, skates or in the
  air; now down in the chair. Characters from other games were drawn
  standing in front of the chair; now they sit as Maniac's own do,
  behind the seat's front, in the chair's middle, facing the front of
  the plane. The rat, the parrot and Murray sit up on the cushion, whole;
  the Creator and Chaos shrink to a seat's height.
- Tests: the seating probe (a late rider walks to a free chair and sits;
  another walk does not stand her; played, stood up and left, she sits
  again in her chair; as the plant she stays down in it); the appearance
  probe (the plant, Ted, the Meteor, the rat, Guybrush, the Creator and
  Chaos seated: in the chair, facing front, nothing below the seat's front,
  centred, no taller than a seat). Screenshots of thirteen looks seated
  were checked by eye.
- Independent review: nothing serious; fixed from it: a rider whose way
  to the chair is blocked sits after a while instead of trying forever;
  flights saved over six before seating are left as they were; a chair
  another device's player sits in, or held by someone no longer aboard,
  is not given out; a seated Maniac look shown again stays in the chair;
  no wheels or skates in a seat.
- Verified (Linux, the user's private copies): data suite 40/40 before
  the review fixes and again after them; startup. Not device-tested.

## Patch 0096 — Zak McKracken's missing people

User (2026-10-19): "There's a lot of characters missing from Zak
McCracken. Find and add them please"
- Found from the player's own Zak files (the original scripts' actor
  setups, names and costumes, read in the private analysis; every costume
  drawn to a sheet to identify it). Zak's game names about twenty people;
  the sandbox had Zak, Annie, Melissa, Leslie, a Caponian, The King, the
  Zaire shaman and villager, and (in their rooms only) the Nepal guard and
  the Guru.
- Added where the original scripts put them, in their costumes and
  colours (eight more Zak costumes imported, sandbox costumes 44..51): Lou
  in Lou's Loans, the stewardess on the plane, the bum at the Miami
  airport, the devotee at the San Francisco airport, the policeman at the
  Kathmandu guard station, the sentry at Stonehenge, the Skolarian (the
  projection deep inside Mars) in the projection chamber, and the pilot,
  who waits at the Seattle airport (his own scene, original room 131, is
  not imported). They stand there and can be talked to; personalities and
  lines are newly written.
- The baker, as in the original: the bakery has no inside; push or use
  its doorbell on Zak's street (13th Avenue, original room 3) and he
  comes to the upstairs window (drawn in front of its glass), says the
  bakery is closed, and goes again after about ten seconds; ring again
  and he stays and grumbles. (User: "he's always going to be at the
  window? That doesn't make sense".)
- They can be played: Zak's box on the character screen now lists them
  (with the Nepal guard and the Guru) after Zak's people. The character
  wears their costume in their colour; back as themselves, their own
  costume and colour return (the saved home look now keeps the colour;
  older saves keep working).
- Not added: the bird (seen when Zak flies as it), the Mars and Egypt
  variants of the four friends, and the TV newsreader. The baker (only
  ever seen at his window) is not offered to play.
- Tests: tools/test_zak_cast.py (every resident in their room, drawn; the
  baker away until the doorbell rings, then at his window speaking, kept
  by a second ring, gone after a while;
  every look played in its costume and colour; saved and loaded; Annie
  herself again; without Zak's files a look cannot be chosen and one worn
  is dropped); tools/test_cast.py (the Zak box lists them);
  tools/test_expansion.py (all ten residents, saved and loaded, and the
  actor returned); tools/test_appearance.py (home look encoding).
- Independent review: nothing crashing or corrupting saves on normal
  paths; fixed from it: a saved Zak look without Zak's files (a crash on
  drawing) is dropped, and refused when chosen; a home look captured
  before its tint; an older save's home look gains its colour; Zak's
  costumes failing to mount now say why; rollers, profiles and floating
  looked up by the look's own game; and an older slip: a guest whose
  appearance number began another's (Lemonhead) stepped aside whenever
  someone in the room played Maniac's own. The unused bird costume is
  not imported. (The baker and his doorbell were added after the review.)
- A save made while playing one of Maniac's or Zak's own cannot be loaded
  by builds before 0096 (the saved home look now carries the colour).
- Verified (Linux, the user's private copies): data suite 39/40 before the
  review fixes (the expansion probe expected nobody at the San Francisco
  airport; updated, passed); after them the full suite again; bootstrap,
  startup. Screenshots of each resident in their room and each look
  walking were checked by eye. Not device-tested.

## Patch 0097 — Maniac Mansion and Zak McKracken in Other worlds

User (2026-10-19, a screenshot of the Other worlds menu): "Why are maniac
and Zak still not listed on other worlds?"
- Other worlds listed only the ten games exported from the player's other
  copies; Maniac's rooms and Zak's places were reached through other
  entries (Return to Maniac Mansion, Zak's apartment, the airport, the
  pads, the tour).
- Now the menu starts with Maniac Mansion and Zak McKracken. Each opens a
  scrolling list of that game's places, named as the tour names them
  (Maniac's 37 rooms; Zak's 66 places, a run of numbered places such as a
  maze's cells by its first; not the plane or the van in flight, which are
  rides), and a choice takes the player there (the tour's own way in;
  rides, flights and the van are finished first, as elsewhere; not during
  the tour). Without Zak's files, Zak McKracken says so.
- Tests: tools/test_cast.py (both lists, each name once, the kitchen and
  Lou's Loans reached).
- Independent review of the iPhone part (it cannot be compiled here): no
  compile errors found; fixed from it: not during the tour, a spoken
  reason without Zak's files, the list closes before the trip (so what
  the arrival shows is not hidden; no double taps), no ride cabins in
  the list, Maniac arrivals named.
- Verified (Linux, the user's private copies): data suite 40/40 before the
  review fixes and again after; bootstrap, startup. The iPhone menu is not
  compiled yet; not device-tested.

## Patch 0098 — walks, seats, the plant and ladder, the van, the character screen

User (2026-10-19, thirteen screenshots), in their words:
- "The van likes to go here now when I tell it other places" (a Loom
  forest). Fixed: a reused world slot room kept showing the place mounted
  there before (the mount was skipped when the slot's room number
  matched); the slot now remembers which place it holds
  (_scummverseWorldKey) and is remounted for another.
- "Some characters don't occupy the plane seat right" (the VR dragon, a
  brown quadruped, the camel, the three-headed monkey), "There's a gap i
  circled where you can see the wall of the plane through the seat. Make
  that area black like it is for the painted characters." Seated
  characters from other games are now no wider than a seat (as well as no
  taller than someone seated) and kept against the seat's back; a chair
  someone sits in shows the painted chairs' black under its seat, not the
  wall.
- "Doug the mole man needs a walking character model. And he shouldn't
  be holding that bowl. His other mole friend from the game also needs a
  walking model." Sam & Max only ever draws Doug sitting, holding the bowl
  (the bowl is part of his body picture; no costume shows him standing).
  He now walks in his uncle Shuv-Oohl's stance and walk (the same kind of
  mole man; the game's own frames), with his own head and his own browns
  for the purple robe; no bowl. Shuv-Oohl (his friend in the cast) has a
  real side walk, which the game keeps under one facing; the export now
  walks him in it in every direction (it used his talking gestures before).
- "The camel's legs need to move when it walks." The game has the camel as
  one still picture; walking, its legs now swing from the hips (the near
  pair against the far pair, as a camel paces), eight frames made from
  that picture.
- "The nest monster isn't animated at all when it moves. Research how it
  moves in the dig cutscenes for inspiration." The Dig's own costume for
  it has a twelve-step crawl (its animation 15), which the export had
  missed (it found another picture first); it now crawls in it, turned
  either way, and stands in its first step. The cutscenes themselves
  (video) were not used.
- "The scale is not right here on mars with the balloon man". The landing
  site's long shot (the tram station) draws people at 27/62; characters
  from other games were drawn full size there. Now at the long shot's size.
- "There's supposed to be a ladder in Edna's room": its picture (object
  235) is now on; the way up it already worked.
- "Put the plant back in this room to be able to climb or the room above
  isn't accessible." Zak's Zaire villager had been put in actor 19, which
  is Maniac's man-eating plant, so with Zak's files the plant room's pot
  was empty. The plant has its actor back (older saves too); the villager
  is now a resident of the Zaire village (through the borrowed actor, as
  the other residents) and can be played from Zak's box. The climb is the
  hatch above the plant, as before.
- "In the games character menu, list the game's name, but not the
  character. ... Put "long press to play as another character. Make a
  progress bar for long press. ... Make Dr Fred the icon for maniac
  mansion instead of Dave. Make the purple tentacle the icon for DOTT
  instead of Bernard." Done: each box names its game, the note reads
  "Long press to play as another character", a bar fills while pressing,
  and the leads are Dr Fred and Purple Tentacle.
- The export version is 14: installed games export once more on launch.
- Tests: tools/test_van.py (every landing site, twice: the place shown is
  the one asked for); tools/test_cast.py (Dr Fred leads Maniac);
  tools/test_seating.py (held chairs black under the seat);
  tools/test_world_visit.py (Doug, Shuv-Oohl, the camel and the nest
  monster walk left and right in frames that change); tools/test_mars_air.py
  (someone from another game is drawn at the long shot's size);
  tools/test_zak_cast.py (actor 19 stays the plant with Zak's cast; an
  older save's villager becomes the plant again); tools/test_lights_doors.py
  (Edna's ladder drawn); tools/test_expansion.py (the villager among the
  residents); tools/test_world.cpp (the new catalog lists).
- Seats, second and third rounds (the user, seat sheets): "Guybrush doesn't
  sit in the plane seat right", "Ben from full throttle doesn't look right
  sitting in the plane seat": people from other games now sink to their
  waist in the seat (the seat's front hides their legs) as Maniac's own do.
  "The plant and 3 headed monkey should be facing the front of the plane.
  Create the views if you need to": the plant has a newly drawn side view
  (head, jaws and teeth, stem and leaves); the three-headed monkey a side
  view made from the island's monkey (its stance and walk, repainted) with
  three newly drawn heads ("The side view of the 3 headed monkey is a
  mess. Use the pic I attached for inspiration"), joined by necks; seated
  it is one solid black furry body under them ("Why can you see through
  the three headed monkey? Fix that": the window showed between its heads,
  back and tail). "The creator, nest
  monster, camel and virtual dragon need to be hilariously oversized ...
  conform [to the] general shape of the seats and look like they're
  crammed in them. The camel needs to be in a seated, not standing
  position": crammed between the seat's back and past its armrest, from
  the overhead bins down (kWorldSeatFits); the camel sits back in the seat
  ("a more relaxed pose with its leg on the armrest", "his head in a
  neutral position facing the right of the plane like everyone else"),
  forelegs folded, a hind leg slung over the armrest and drawn in front of
  the seat's front; the dragon's tail curls up the seat's back ("isn't sitting in the seat
  right"), and the nest monster ("reimagined sitting in the seat") lies
  sprawled, legs over the seat's back and armrest: seated frames made from
  their own stance at export (kWorldSeatPoses), as previewed to and
  approved by the user. "Murray from COMI needs to be completely
  redesigned": his white skull (costume 12) in Plunder Island's colours.
  "Doug the moleman is facing the wrong direction": his head is turned to
  face the way his body walks.
- Review fixes: an older save's plant is restored as soon as it loads (it
  waited for the character screen or a trip before), never while the
  player plays the villager, and leaves any ride; the character screen's
  hold bar is full when the list opens and survives a layout pass; its
  labels no longer overlap.
- Tests added: tools/test_world_visit.py (each seated pose: a picture
  facing right, and one the same size over the seat's front if it has
  one); tools/test_appearance.py (the camel, dragon, nest monster and
  three-headed monkey seated inside their chair, nothing below its front
  but the camel's leg over the armrest); tools/test_seating.py (every held chair, not only the reference
  one, black under its seat); tools/test_world.cpp (seated frames parsed,
  found from any facing, standing when not drawn; seat fits, poses and the
  drawn heads in the catalog).
- "Is Timmy the monkey added as a playable character?": Timmy is not in
  any of the twelve games' data (searched every file, plain and in the
  games' XOR encodings); Monkey Island's monkey and Monkey Island 2's Jojo
  are playable.
- Verified (Linux, the user's private copies): all ten games exported
  again (642 scenes, 261 characters); the seat picture matches the poses
  the user approved; data suite 40/40 before the review fixes and again
  after them and the monkey's fill; after the relaxed camel,
  test_appearance, test_world_visit and test_seating again; portable
  tests (world, portrait, mobile layout, seats, conversation, camera,
  tour, net) with sanitizers; bootstrap, startup. Independent review: no
  memory or crash finding; its save, test and iPhone findings fixed (a
  seated, mirrored one-way character pushed out of the seat's back, which
  no character does today, left as is). The iPhone screen is not compiled
  here; not device-tested.

## Patch 0099 — the camel sitting back in its seat

User (2026-10-19, after the 0098 camel picture and two more), in their
words: "that looks terrible. There's a section of him cut out. And he's
not sitting all the way back against the back of the seat"; then "He
should come further forward and make him bigger to fill up the seat. Why
is his leg sticking out like that ... His leg is still up unexplainably
and his back looks cut off against the seat".
- The camel's seated pose is designed against the cabin picture itself
  (with a copy of the exporter's pose code): upright, leaning back a
  little so its hump follows the seat's back from the top of the seat to
  the cushion (no gap, nothing cut off), head level facing the front near
  the overhead bins, filling the seat from its back to its front (the
  user, on a version that left the wall showing in front of its belly:
  "that gap in the seat again where you can see through the character to
  the wall of the plane"), its forelegs down in its lap and its hind legs
  in the seat, behind the seat's front. The gap between
  neck and legs that showed the window ("a section of him cut out") and
  the leg over the armrest (its hoof pointed up) are gone.
- A seat fit says where the picture starts (`back`, pixels right of the
  seat's place), and like everyone seated the big ones show nothing left
  of the seat's back line behind the seat's front. Pictures over the
  seat's front (0098) stay available; no pose uses one now.
- The export version is 15: installed games export once more on launch
  (a phone that ran 0098 would keep its camel otherwise).
- Verified (Linux, the user's private copies): all ten games exported
  again at version 15; the camel in the seat checked row by row against
  the seat's back and front (no wall showing in the seat but a pixel at
  its edge); test_appearance, test_world_visit, test_seating and
  test_world_setup; tools/test_world.cpp with sanitizers; bootstrap,
  startup. The full data suite was last run on 0098 (40/40). Not
  device-tested.

## Patch 0100 — the Creator walks and talks; the hold ring; riders jump into the van

User (2026-10-20, a screen recording and notes), in their words:
- "Creator isn't animated. Just moves around lifelessly and still." The
  Dig never walks its Creator: its costume's walk, stand and talk are one
  still picture (its other animations only gesture, on the spot). It now
  walks on swinging legs made from its own stride (kWorldLegSwings), talks
  with its own head and mouth (animation 13, a costume variant), and turns:
  the game drew it facing right only, so facing left is its mirror
  (kWorldOneFacings). A variant's own animations each start from its
  set-up at export (its talk had left its arm tucked in every later
  picture). In a seat, the big ones without a seated pose keep their
  standing picture's size and place, so talking does not resize them.
- "Please make the long press green and goes around the main characters in
  the first menu. It should take .5 sec." A green ring runs round the box
  while it is held, half a second.
- "Can other characters ride in the van? None of the other npcs jump in
  with me": only those already in its cockpit flew along (a companion who
  followed the player in). Now whoever stands where the van is parked jumps
  in when the player picks a destination (not anyone on the bus, a flight
  or the tram), flies along unseen and steps out beside the player at the
  landing. tools/test_van.py checks someone standing by the van rides
  along and steps out.
- "How big of a deal is it to make the characters in the long press menus
  visual like the first menu?" Answered (a face for each of the about 260
  characters, drawn when a list opens, and a grid like the first screen:
  a patch of its own); not started.
- The export version is 16: installed games export once more on launch
  (the Creator's frames are made at export).
- Verified (Linux, the user's private copies): all ten games exported
  again at version 16; the Creator's walk, talk and turn checked frame by frame
  (a moving preview made for the user); test_world_visit (the Creator now
  among the walkers), test_appearance, test_seating, test_van, test_bus,
  test_flights, test_companions; tools/test_world.cpp with sanitizers;
  bootstrap, startup. The hold ring is iPhone code, not compiled here.
  Not device-tested.

## Patch 0101 — wanderers from the other games; chat for 64; fairer colours

User (2026-10-20), in their words: "I just want more actors roaming outside
their home games. It'll be more interesting to find them in odd places";
"Only 3 per room? I'd like that to be more dynamic"; "No save some slots,
enough to be safe"; "Is it always the same 40 wanderers or do the characters
change"; "I don't need them all on the plans or in the van, following me".
- Wanderers (common/scummverse_wander.*, engines/scumm/scummverse_wander.inc):
  forty of the other games' characters are out at once, over every place
  there is (the mansion's rooms, Zak's, the other games' exported rooms but
  maps and floor plans: 743 places with all ten games here). Off-screen each
  is a saved note, who and where (variables 256..335); now and then one
  moves on through a door of its place, sometimes anywhere at all, sometimes
  to where another is (so a few gather). Every two and a half minutes one
  goes home and someone not out yet sets out from home, so everyone gets a
  turn. A wanderer is not at home meanwhile (never two of anyone). While the
  player watches a place nothing there changes but arrivals.
- In the viewed place they are drawn as visitors, as many as its floor has
  room for (one per 40 pixels, fewer for those already there; 26 slots at
  most): actors of their own outside the game's actor table, since Maniac
  numbers its objects from where the actors end. They stroll a little,
  greet the player once in their own colour, walk in from a side when they
  arrive, wear air gear on Mars, and step aside while someone plays them.
  They do not follow, ride or sit on the plane.
- Chat: anyone visiting can be chatted with (the people row, a tap while
  picking, group talk). Participant lists are 64 bits wide (talk IDs: 1..24
  the sandbox's people, 25..29 a scene's own, 30..55 wanderers). Follow is
  offered only for the mansion's and Zak's people.
- Colours: other games' characters take every palette slot the room leaves:
  240 in the mansion and Zak's rooms (64 before), after the scene's own in
  other worlds, where a scene that expects many characters on arrival keeps
  fewer colours (down to 128). They share them fairly: each in turn keeps
  its own most used colours, passing over near-duplicates (in a test of ten
  characters in 64 colours the worst one's average error fell from 10.2 to
  3.9).
- Tests: tools/test_wander.cpp (ASan/UBSan, TSan); tools/test_wander_engine.py
  (data suite); test_conversation and test_scene_talk past 32 IDs;
  test_world.cpp fair shares; test_appearance and test_world_visit send a
  checked place's residents home first; colour checks use
  WorldBridge::guestFirstSlot. Engine tests keep wanderers home
  (scummverse_wanderers=false in run_probe's config) except test_wander_engine
  and test_world_visit, so their rooms stay as each expects.
- Independent review, fixed: strips the engine draws again (an object's
  state, speech gone) now take visitors there with them (defensive: in this
  build visitors are drawn every frame anyway, so the new check passed
  without it too); a scene's own characters stand clear of visitors; a
  damaged character file is passed over rather than blanking everyone
  there; chat drops visitors once when they are cleared (a load), so a slot
  is never taken for whoever had it; more of the cast set out when games are
  exported later; a crowd is named up to ten in the chat prompt; talk masks
  past the last wanderer are ignored; colour counting by palette index.
  Left as is: a visitor's frames are read and all characters refitted when
  someone arrives (rare; a few frames).
- Verified (Linux, the user's private copies): the full data suite (41/41,
  with test_wander_engine new); tools/test_wander.cpp (ASan/UBSan, TSan);
  test_world.cpp, test_conversation.cpp (sanitizers); test_talk_runtime.py
  (ASan/UBSan, TSan, no weights); bootstrap, startup, package_ipa. The chat
  screen changes (scummverse_talk_ui.inc) are iPhone code, compiled only by
  Apple CI. Not device-tested.

## Patch 0102 — every game an equal share of the wanderers; they come by

User (2026-10-20, on the 0101 IPA): "I'm in maniac mansion and i don't see
wandering characters from other games aside from the ones from Zak". Spread
evenly over 743 places, the mansion's 37 rooms held about two of the forty
between them (a room about one chance in twenty). A first answer weighed
the mansion's and Zak's rooms four times; the user: "I kind of like that
they're random and could be anywhere instead of steering them to maniac
mansion" and "is there a better way to do this to give every game equal
weight?" Now:
- Every game has an equal share (kWanderGameShare): a place weighs one game's
  worth over its game's places, so each of the twelve (the mansion, Zak's
  world, the other ten) holds about three of the forty whatever its size;
  who sets out is chosen the same way (a game's characters share one game's
  worth, Wander::Cast weights), so a big cast does not crowd out a small one.
- One move in twenty heads for a room next to the player's (Rules::toward),
  so they are met wherever the player goes; from there a door may bring
  them in. Those in the player's room stay while watched, so nobody moves
  in once four are there (Rules::crowd; the user: "Should we try 4?").
  Engine probe: set out in all twelve games; ten minutes by the kitchen,
  eight in the mansion and one or two in the kitchen at a time.
- Asked for next (not in this patch): the mansion's and Zak's own characters
  in the wanderer pool too.
- Tests: test_wander.cpp (toward the player, the crowd, weighted places and
  characters; ASan/UBSan, TSan); test_wander_engine.py logs where they set
  out (at least six games) and checks they come by.
- Verified (Linux, the user's private copies): the full data suite (41/41);
  test_wander.cpp (ASan/UBSan, TSan); bootstrap, startup, package_ipa. Not
  device-tested.

## Patch 0103 — everyone out, all over the place; small ones; Zak's broom

User (2026-10-20): "Lets do 2 everyone is out", first leaning toward their
own game, then "I take it back. Make it completely random. I want to see
them all over the place"; "If one of the wandering characters is small, like a parrot or a
rat or a crab, can we make that not count toward the 4?"; "Can we make the
broom from Zak a playable character?"
- Everyone out: every other-game character whose frames are exported (261
  with all ten games) is always somewhere; there is no limit of forty and no
  taking turns. Setting out and going anywhere pick any game, every game an
  equal share (Rules::lean, the chance to stay in the character's own game,
  is 0; one number to change); moves through doors, gatherings and the pull
  toward the player as
  before (with everyone out, about one in a hundred and twenty-five moves
  heads for a room next to the player's). A scene's own characters are out
  too, so its residents are seen as visitors wherever they are (engine probe
  at the start: 30 of 261 in their own game, 25 in the mansion, 27 in Zak's
  places, all twelve games visited; standing ten minutes by the kitchen it is
  at its four most of the time).
- Saved: the cast's signature in variable 256, everyone's place two to a
  variable in 257..398 and 529..599 (room for 426); a save from before 0103,
  a new game or a different cast (games added since) sets everyone out
  afresh.
- Small ones: animals and critters (kWorldSmall: parrots, rats, the crab,
  seagulls, cats, the rabbit, owl, sheep, chicken, ghost pig, critters, both
  Murrays, the monkeys, Jojo; measured at half a person or less against each
  game's lead, people exported sitting left out) never count toward the four
  in the player's room or toward how many a room shows.
- Zak's broom (his costume 33, read from the player's Zak files like the
  0096 cast; sandbox costume 52): playable from Zak's box on the character
  screen, brown, hopping along on its handle (a bouncer like Murray; on the
  ground at rest), needs no air on Mars; newly written personality and lines.
- Asked: the alien with the fake nose and glasses is Zak's Caponian (actor 8,
  costume 38), already playable from Zak's box.
- Tests: test_wander.cpp rewritten (everyone out anywhere, a lean, weights, the
  crowd and small ones, saving two to a value; ASan/UBSan, TSan);
  test_wander_engine.py (everyone out and saved, Monkey Island's residents
  out, four in the living room, half an hour passing, save and load, ten
  minutes by the kitchen); test_zak_cast.py (the broom hops and lands);
  engine tests keep wanderers off (residents at home), so test_world_visit and
  test_appearance are as in 0100.
- Verified (Linux, the user's private copies): the full data suite (41/41,
  run with the lean at three in four; the switch to completely random then
  re-ran test_wander.cpp and test_wander_engine.py, the only tests with
  wanderers on); test_zak_cast five times (the broom); bootstrap, startup,
  package_ipa. Not device-tested.

## Patch 0104 — the new engine (preview): a place at full resolution in full colour

User (2026-10-20): "Let's start this: New engine module (recommended): a new
'game' inside ScummVM, written just for the sandbox. It uses ScummVM's code
to read all twelve games' files but sets its own rules: no character limit,
the iPhone's full resolution, full color. Everyone is equal." and "Can we
make it modular? so if I want to use DOS V1 or V2 maniac mansion, or DOS or
FM towns, fate of Atlantis, they're interchangeable?"
- Step 1 of 5 (see ARCHITECTURE, Sandbox engine): a new ScummVM engine,
  `engines/scummverse` (game id `sandbox`), alongside Maniac. It shows a
  place exported from the player's own games (the worlds cache) on the
  device's own pixels held sideways, in true colour (each scene and each
  character in its own colours, no shared palette), the place's people and
  the game's lead, who walks where the player taps, through the walk boxes,
  at a person's size for where they stand, the camera following in wide
  rooms. No limit on characters.
- iPhone: Worlds > New engine (preview) saves Maniac and opens it; its
  Worlds button has Back to Maniac Mansion, which loads that save. Maniac
  says why when it won't open it (no other game installed yet, a WiFi game,
  the tour, the save failed); a new engine that cannot start goes back to
  Maniac on its own. Tapped during a cutscene, it opens when the cutscene
  ends (as other Worlds requests do). The other buttons (Talk, Camera and so
  on) do nothing useful there yet; if iOS closes the app while it is in the
  new engine, the way back to that Maniac save is not kept yet.
- Not yet: doors between places, everyone out, Maniac Mansion and Zak in
  it, chat, the character screen, camera and tour, rides; editions as
  interchangeable adapters is designed (ARCHITECTURE), not built. Areas a
  game joins only through its own box connections (not exported yet) are
  walked as near as the boxes allow.
- Review fixes: flat walk boxes (lines and points, 42% of the exported
  boxes) no longer join boxes along their whole line (in 128 places
  characters could have walked through walls); a scene is moved, not copied,
  into place (up to 44 MB scaled); the screen is drawn again only while
  someone walks; the iPhone menu asks a flag, not the settings, whether the
  new engine runs.
- Tests: test_stage.cpp (view, boxes, flat boxes, paths, colours, drawing,
  walking, spots; C++11, ASan/UBSan); test_startup (a made-up place shown and walked;
  the sandbox without places refused); test_sandbox_engine.py (the first
  place, every exported place (642) with its people and each lead walking,
  Maniac -> sandbox -> Maniac back in the same room from the same save, and
  the same with a place that cannot be read).

## Patch 0105 — the new engine: walking as the games do, doors, everyone out

User (2026-10-20), on 0104: "New engine feels off is it the walking speed?",
then "Just keep building in the order you think is right."
- Walking as the original games do: a step every six ticks, at most 8
  pixels across and 2 up or down the scene (the SCUMM default walk speed;
  doubled for Curse of Monkey Island's finer pixels), one walk frame a step
  (no more sliding feet), smaller steps far away. The camera stays still
  until the one played comes within a quarter of the screen of an edge, then
  scrolls to centre them.
- Doors in all ten games: tap a door, the one played walks to it and goes
  through to the room beyond, arriving at its door back (the generated door
  maps of 0062 onward; maps go at once). Neighbouring walk boxes the older
  games draw two pixels apart now meet (Loom, Indy 3), and with no door to
  arrive at the player starts where the most doors are in reach. Engine
  test through every door of every place: 1657 tried, 1570 through to their
  room (1461 of the 1475 with a door back standing at it), 23 to a door
  under the tap, 64 stopped short (areas a game joins only through its own
  box connections, which the export does not save yet: Indy 3, Loom, Curse
  of Monkey Island mostly).
- Everyone out, no limit: every installed character from every game is
  somewhere among 606 places (as Maniac's wanderers: equal share per game,
  the pull toward the player, four at most drifting into the player's room,
  small ones aside); a place shows everyone there; those arriving while the
  player watches come in through a door and walk on; those there stroll.
  Where the player is and where everyone is is kept between visits
  (scummverse-sandbox.state in the saves: at each room, every half minute
  and on leaving).
- Review fixes: doors without a walk-to point (all of Day of the Tentacle's,
  Sam & Max's, Full Throttle's, The Dig's and Curse of Monkey Island's) are
  reached and arrived at the bottom middle of the door, as in Maniac's other
  worlds (they put everyone in a corner); the place and the one played are
  checked before the stage changes, and a place that cannot be shown leaves
  the player where they were; a character whose file is damaged is not
  tried again; floor plans are walked; of doors only near a tap the nearest
  wins; the camera keeps up in Curse of Monkey Island; scummverse_place wins
  over the kept state; the iPhone menu lists a game when any named place of
  it is installed.
- iPhone: the new engine's Worlds menu adds "Go to <game>" for each
  installed game (its first named place); Back to Maniac Mansion as before.
- Tests: test_stage.cpp (steps of 8 and 2, legs in step, the edge camera
  both ways and never losing the walker, lookAt, gaps of up to 3 pixels meet
  and 4 do not, groups of boxes, doors under before near and the nearest of
  those near); test_sandbox_engine.py adds every door of every place (at
  least 95 in 100 through, 99 in 100 of those with a door back standing at
  it) and half an hour with everyone out (someone arrives, everyone shown is
  on stage, the state written and read back).

## Patch 0106 — the bigger export: box connections, colour cycles, objects' names and pictures

User (2026-10-20): "Will the original objects eventually be implemented which
you can pick up and interact with or will it remain empty? New engine is
supposed to retain the look and feel of the originals." Step 2b of the plan
(objects and verbs are 2c).
- Export version 17 ("SVW5"): every installed game exports once more on the
  next launch. Each scene adds the game's own box connections, the room's
  colour cycles, and every object's name and pictures (without it, and in
  each of its states). On the desktop all ten games re-exported in 73
  seconds: 642 places (641 pixel for pixel as before, one pixel apart in one
  room drawn by an older build), 8562 objects, 5529 named, 4798 with
  pictures (33 MB of pictures; the cache grows from 95 to 103 MB), colour
  cycles in 143 places, box connections in all.
- The new engine: water, fire and lights move where the room cycles its
  colours (the scene kept as palette indices, a quarter of the memory); the
  games' own box connections join areas they keep apart: doors gone through
  rise to 1608 of 1657 (97 in 100; the 49 left are joined only by the games'
  scripts: stairs, ladders); objects can be shown in any of their pictures
  (used by 2c).
- The old engine reads the new scenes and ignores what it has no use for.
- Tests: test_world.cpp (SVW5: connections, cycles, names, pictures and the
  one shown, truncation, nothing left over, older files); test_stage.cpp
  (connections join boxes apart, touching still meet, a matrix naming the
  file's own box numbers; colour cycles against a port of the games' own
  palette code: up, down, overlapping, to 255, the older sweep, one step a
  update; showing a picture renders as the scene with it, in the middle and
  at the edge, on screens larger and smaller than the scene); the engine's
  all-places test shows every object picture, then the one the scene shows,
  and test_sandbox_engine.py checks names, pictures and moving colours, and
  every exported cycle (at least 4 ticks a step, in range); the door test
  asks 96 in 100.
- Two independent reviews (the stage, the export), fixed before packaging:
  the older games' sweep was exported a step a tick (the frame timer is not
  running at export): now a frame (4 ticks); the others' cycles at least a
  frame, the older games' only those started, none with EGA dithering, none
  left from the last room; overlapping rotations add up (a step an update);
  in rooms their scripts set up (Monkey Island's maps, Indy 3's, the Dig's
  presets) objects' pictures did not match the room as shown: each picture
  is now the scene with what its state changes, and the file says which one
  the scene shows (always exactly the scene; checked in every place); a room
  without a box matrix no longer reaches the engine's assert; heights the
  drawing rounds are put back; objects outside the room's rows, older
  objects without an image and rows under 8 are not drawn; up to 16 states;
  name escapes skip their arguments; an empty picture is refused.
- Measured after the fixes (desktop, Linux): 642 places, pixel for pixel as
  in export 16 but one pixel in one Monkey Island 2 room (the same in every
  run now: drawn by an older build); 4798 objects with pictures, 4280 of
  them changing between pictures (the rest look the same in every state, as
  the game draws them here); colour cycles in 143 places, all at least 4
  ticks a step, moving in 142 within the test's walk.

## Patch 0107 — the games' own verb panels in the new engine (step 2c, first part)

User (2026-10-20): "New engine is supposed to retain the look and feel of
the originals." and "Just keep building in the order you think is right".
- Export version 18: each game with a verb panel (The Secret of Monkey
  Island, Monkey Island 2, Indiana Jones and the Last Crusade, Indiana Jones
  and the Fate of Atlantis, Day of the Tentacle) also exports
  "<game>-ui.svi": its own start (boot script) is run on at once, without
  waits, speech or cutscenes (the music's clock moving with the frames,
  Monkey Island 2's copy protection answered: the engine takes any
  answer), until its verbs are up; then the panel is taken as the game
  draws it, with nothing carried and the sentence line empty, each verb
  also drawn highlighted, the inventory's slots and arrows, the player's
  talk colour, and two letterings (the sentence line's and the talk's)
  drawn letter by letter by the game itself. Under a second for each game
  on the desktop. Loom, Sam & Max and the three later games have other
  interfaces (later). The catalog says which verb is which (by the games'
  own verb numbers) and where the inventory is.
- The new engine shows the panel under the scene, both at one scale, as
  the original's screen has them. A tap on a verb chooses it (lit as the
  game lights it; the sentence line names it; a tap near its letters counts),
  a tap on it again lets it go. A verb then a tap on a thing (named and
  shown here) walks there and does it, by plain rules (the games' scripts do
  not run): look and "what is" name it (said over the head in the game's
  talk lettering), open and turn on show its picture 1 when it shows none,
  close and turn off picture 0, push and pull its next picture, pick up
  takes something small that is shown (not a door) into the inventory (names
  or pictures, as the game has it; arrows when there is more) and the place
  is without it; the rest is said not to work. What was changed and taken
  stays (state file "SVS2"; "SVS1" still read). Without a verb, taps walk and
  go through doors as before. scummverse_verbs=false hides the panel.
- Export fixes on the way: an object state past the one shown that the game
  draws as mostly (80 in 100) one block of a colour found nowhere around it
  (a fill it never shows: Monkey Island 2's doors in magenta, Loom's in its
  primary colours) ends its pictures (40 objects in the ten games, none of
  them showing it; dark doorways keep theirs, their black is around them);
  verb names keep the games' joined letters (Day of the Tentacle's "oo").
- Known: most small things are not in the scenes, as their games' scripts
  put them there at run time (the SCUMM Bar's mugs, Day of the Tentacle's
  battery): little to pick up yet. Next: the export with the games' own
  object states (each room as its entry script leaves it).
- Tests: tools/test_panel.cpp (the file whole or not at all, half-empty
  rectangles refused; layout and taps, a verb's place on screen holding
  exactly its taps at any scale, rows kept on screen; drawing; names cut at
  their slot, pictures fitted, a missing slot left alone; scrolling and
  arrows; on screen at the scene's scale; lettering, wrapping and speech;
  the rules; things carried from a scene); test_sandbox_engine.py "verbs":
  5 panels, 52 verbs each chosen and let go by a tap; in each game's first
  place look (the line said, then gone and the screen drawn again), open,
  close, push, a door refused, and (in 4) out of reach nothing done; pick-ups
  (2 things small and shown among the five first places), not to be used
  again, each looked at by a tap on its slot (a thing carried shows in each
  game's own way: a name, or its picture); all kept through the state file
  and shown gone after a reload. With the panel the scene is drawn
  smaller: the door test's taps land differently (1600 of 1657 through
  against 1608).
- Two independent reviews (the export; the panel and the sandbox), fixed
  before packaging. Export: the start now begins clean (no script slot,
  cutscene or override left from the places' export, no exit script of the
  last room: the engine would stop on a cutscene left open); letters only
  as many as each charset has (Indiana Jones 3's has 226: garbage past it),
  none for two-byte lettering, each drawn after a space (its own offset as
  within a line), "nothing" chosen after the charset's colours are loaded;
  slots and arrows kept on the panel (else none), names ending at an arrow
  (Indiana Jones 3's); Mac Indiana Jones and FM Towns refused (their verbs
  are drawn elsewhere); Monkey Island 2 Mac's boot checked as the engine
  does; the verbs counted again at the end. Panel and sandbox: a slot of
  no size skipped (it crashed in a fuzzed file); a thing taken is no longer
  a thing there (it could be opened back into view and taken twice); a line
  said or gone and a picture shown draw the screen again; what takes a hand
  needs the one played near it ("I can't reach that."); shut doors and other
  things in a game's state 0 are things too; the panel's rows kept on
  screen; push and pull switch two-picture things, else step through those
  showing them; a verb's place on screen matches its taps exactly; a verb
  chosen cancels a door walked to; a door not reached clears the sentence
  line; a thing is carried as it was shown when taken; a panel that cannot
  be read is reported.
- Tested on the desktop build only (Linux). Not tested on an iPhone.

## Patch 0108 — things where the games put them, and what each answers (step 2d)

User (2026-10-20): "Will the original objects eventually be implemented which
you can pick up and interact with or will it remain empty? New engine is
supposed to retain the look and feel of the originals."
- Export version 19: after its verb panel, each of the five verb-panel
  games also exports "<game>-things.svo": from the game's own start, each
  of its places is set up again and its entry script run as on arriving
  (cutscenes skipped as a player skips them, lines not waited for; the
  game's variables and object states put back after each room), and each
  object's picture then is kept, with the verbs its own script answers
  (its own entries in the object's verb table, not the catch-all one;
  also whether it has a catch-all entry, and whether its game has it
  untouchable or carried there). The things pass runs only after its
  panel was captured. The scenes themselves are unchanged, byte for byte
  (all 903 scene and character files against the 0107 export). On the
  desktop: Monkey Island 78 of 81 places set up, Monkey Island 2 69 of 71,
  Indiana Jones 3 99 of 111, Fate of Atlantis 68 of 72, Day of the
  Tentacle 49 of 50 (the rest are left by their own scripts); objects that
  can be touched there and answer some verb: 530, 414, 471, 406, 348;
  answering pick up: 73, 196, 150, 90, 125 (untouchable or carried: 887,
  224, 1035, 546, 258).
- The new engine shows each object as its game has it there (what the
  player opened, closed or took still wins): 412 things in 140 places,
  the SCUMM Bar's pirates at their tables among them. Each verb now also
  needs the thing to answer it in its game (open or close, on or off, push
  or pull, pick up): a mug can be taken, a pirate not. One with only its
  catch-all entry is not known (every verb does as before); one its game
  has untouchable or carried there is not a thing in the sandbox. A door
  its game switches by an object's picture is a door only while shown.
  Without a things file (Loom, Sam & Max, the later games) the plain rules
  are as before. The things file is read whole or not at all (any order,
  a room only once, at most 1024 rooms and 4096 objects a room); one that
  cannot be read is told once and kept as none.
- Running every room's entry script out of its story's order reaches the
  engine's own checks (a script stopped or ending inside a cutscene, the
  cutscene stack, nesting too deep, a script of another room): while
  exporting only, those are told and passed over instead of stopping the
  app (scummverseScriptError; normal play stops as the originals did). The
  scene export now starts each room with no script, cutscene or override
  left (one left made the engine stop at the script's end), the things pass
  keeps the screens the game set itself (the places' layout made a script
  that restores the verbs draw past the room's screen: memory damage), and
  the panel capture starts from the engine's own start screens. Review
  fixes: a script slot taken while exporting keeps no cutscene or override
  of the script stopped there (one skipped later would have run the slot's
  new script from the old one's place, or a dead slot: a crash); a
  cutscene is skipped only where the script that set it still runs; the
  sentence and object-drawing queues and the game's inventory list are put
  back each room; Day of the Tentacle's arrays an earlier room freed read
  as 0; restart, pause and quit from a room's script are passed over; a
  quit or a failed pass writes no things file, and an older export's panel
  or things file the new one lacks is emptied. Mac and FM Towns Indiana
  Jones (no panel captured) get no things file.
- Tests: tools/test_panel.cpp (the things file read whole or not at all,
  in any order, a room once, at most so many, kept per game, one that
  cannot be read kept as none; the rules with what a thing answers, its
  catch-all entry alone not known); test_sandbox_engine.py: the things
  placed (412 in 140 places), the SCUMM Bar's file as its scripts answer
  (a pirate looked at and talked to, not taken; the kitchen door opened
  and closed; no mug out at the start), doors picked as the sandbox has
  them (1602 tried, 1537 through, 13 elsewhere, 52 short, 71 not there or
  shut by their game), and the verbs test picks things by what they
  answer, passes over one out of reach for another, and looks through each
  game's places until that game has pushed, taken and declined one: 5
  pushed, 5 taken (each looked at in its slot), 5 refused because their
  games do not take them, 5 doors refused, 1 out of reach.
- Known: Loom, Sam & Max, Full Throttle, The Dig and Curse of Monkey Island
  have no things file yet (their starts are not run). Not every entry
  script leaves its room as a player finds it (cutscenes skipped). Actors,
  verbs and renamed objects are not put back between rooms (only object
  states are kept, so these do not reach the file). A verb its script
  answers may still be a refusal there (a sign that answers pick up with
  a line): the sandbox then takes what the game would not. At its start
  Monkey Island puts no mug out in the SCUMM Bar (untouchable, unseen), so
  none can be taken there yet.
- Tested on the desktop build only (Linux). Not tested on an iPhone.

## Patch 0109 — the mansion in the new engine (step 2e, first part)

User (2026-10-20): "Only 10 games? There's 12."
- Maniac Mansion's own places now come into the new engine like the other
  ten games': 37 rooms of the mansion (the tour's stops), 73 doors from the
  original engine's own passage table (the rides out left out), and 17
  people (the seven kids, Dr Fred, Sandy, Nurse Edna, Weird Ed, Dead Cousin
  Ted, both tentacles, the Purple Meteor, the Meteor Police, the plant),
  with newly written personalities and lines. Dave is its lead. The menu
  in the new engine lists the mansion with the other games; "Back to the
  original engine" returns to the game itself.
- The export handles the oldest games' differences (SCUMM v1): rooms lit,
  walk boxes and positions in their 8 by 2 pixel units, object pictures by
  the "on" bit (doors, the fridge, the lab's vault open and closed), no
  made-up picture for objects without an image, each person in their own
  colours, and each room drawn from the game's own starting states (the
  garage shut, the shower curtain drawn, no parcel yet at the mailbox).
  Only the edition the original engine's tables are checked against (DOS
  V1 English) is exported, from the folder the game itself starts from. On the desktop: 37 of 37 rooms, 17 of 17 people, 217 of 391
  objects with a second picture. The other ten games' scenes, characters
  and panels are byte-identical to 0108.
- The original engine leaves the mansion out wherever it lists other
  worlds (menus, visits, tour, wanderers, character screen, status), so
  nothing changes there.
- The things pass and the panel capture now give the same result every
  time: what a room's or a start's scripts pick at random is picked the
  same (a seed per room). Two exports compared: every things and panel
  file identical (before, a pirate's pose or an animation frame differed
  run to run: 412 or 418 things placed).
- On the iPhone, the mansion is exported from the game's own folder at the
  next launch (one more game set up).
- Review fixes: the world-visit, character-screen and wanderer tests leave
  the mansion out where the original engine does; a visit to a mansion
  place as "another world" is refused; the mansion's folder is taken from
  the game's own start (command line included), never searched for.
- Known: the new engine's wanderers' saved places reset once (its cast
  grew). In the oldest games an item's "on" picture is the place without
  it (taken): for the mansion's coming verb panel, pick up will need that
  way round. Zak McKracken is not in yet (its doors in the original engine are
  numbered for its rooms as imported into the mansion; next). No verb panel
  for the mansion yet (tap to walk, doors as elsewhere). The plant's
  standing frames show its growth stages by facing.

## Patch 0110 — Zak McKracken in the new engine (step 2e, second part)

- Zak McKracken's own places come into the new engine in Zak's own
  numbers, exported from its own files (the folder named zak, as the
  original engine finds it): 99 places (Zak's apartment and street, the
  airports, Seattle, Zaire, Nepal, Egypt and the Sphinx's maze, Stonehenge,
  Mexico's temple, Peru's carving, the Bermuda craft, Mars and its mazes)
  and 240 doors, translated from the original engine's own Zak tables
  (tools/world_maps.py; the import's object numbers turned back into
  Zak's with the order of each room's objects, private analysis of the
  user's copy in build/foreign/links/zak-objects.json). Sixteen people
  (Zak, Annie, Melissa, Leslie, the Caponian, the King, the shaman, the
  Guru and the residents) in their own colours (kWorldOwnTints), with the
  personalities the original engine's residents already have.
- The places Zak's scripts make of one wide room (its logical rooms: the
  jungle paths, Kinshasa and the hut, the Mars hostel, the mazes' cells)
  are each cut to the part their entry script lets the camera show, the
  walk boxes outside switched off (a room of its own is shown whole). Every
  Zak room is exported with its entry script, so it keeps the colours and
  walk boxes the script sets (the phone company's cyan, the Guru's brown);
  what the script changes in the game is put back after its room. A room
  whose script takes the player on at once (the Seattle airport, the
  Sphinx maze's dead end) is shown as drawn, without it. Four doors whose
  object their place's window leaves out are left out (Mars passages 202
  and 204 back to 193, the shaman's hut, Stonehenge's), counted where
  Zak's places are exported. An edition other than the checked one is
  tried once, not at every launch.
- On the desktop: 99 of 99 places, 16 of 16 people; the sandbox's door test
  walks all 240 of Zak's doors through. The other games' and the
  mansion's files are byte-identical to 0109.
- Known: the airports look alike apart from their signs (as in the game);
  travel between them is by plane, which the new engine does not ride yet
  (each airport is reached from its city's places, or from the menu). The rides (plane, bus,
  tram, the van) come with step 5. The baker, drawn only at his window, is
  left out. The original engine's own fixes to some Zak places (the
  Society's stairs, the Sphinx's secret entry, Seattle's loose dirt) are
  not applied (the game's own states are). On the desktop the export finds
  Zak in a folder named zak where the app starts (on the iPhone,
  Documents/zak, as the original engine does), not scummverse_zak_path.
- Tested on the desktop build only (Linux). Not tested on an iPhone.

## Patch 0111 — the mansion's and Zak's verb panels in the new engine (step 2e, third part)

- The mansion and Zak McKracken now play in the new engine with their own
  verb panel, as the other five games with one do: the mansion's 15 verbs
  (Push, Pull, Give, Open, Close, Read, Walk to, Pick up, What is, Unlock,
  New kid, Use, Turn on, Turn off, Fix) and Zak's 14 (with Put on and Take
  off), in green under the place, the sentence line, the four inventory
  slots with their arrows, and the game's own lettering. Each is captured
  by the game's own SCUMM engine from its start (the mansion's verbs from
  the script that sets them up, Zak's from its boot script; then drawn on
  a cleared verb screen, each verb also lit, the slots, arrows and
  sentence line where the engine itself puts them, each letter drawn by
  the game).
- What the verbs do there: Read names a thing as Look does; Unlock opens
  what opens ("It isn't locked." otherwise); Fix, Put on and Take off
  answer with a plain line ("It doesn't need fixing."); New kid plays the next of the game's people
  (its cast's order, all of them, not only the kids) where the one played
  stands. Pick up follows the oldest games' way round: a thing is there in
  its first picture and gone once taken (its "on" picture), and is carried
  as it looked. Where things are, and what each answers, comes from the
  mansion's and Zak's own scripts, as for the other games (0108).
- On the desktop: the sandbox's verb test goes through 7 panels (the
  mansion's and Zak's included): 81 verbs chosen, things looked at, opened,
  closed, pushed, 7 taken and looked at in their slot, doors and what
  their games do not let be taken refused, out of reach refused, New kid
  played and back. The other ten games' files and the mansion's are
  byte-identical to 0110; of Zak's, its people change (in colour) and two
  places (12 and 19, scripted) change once with a fixed seed for what
  their scripts pick at random.
- Fixed from 0110: Zak's sixteen people came into the new engine all in one
  grey (after a scripted room the export put the game's variables back,
  the lights with them, before drawing its people; the oldest games draw
  everyone grey with the lights off). They are now drawn lit, in the
  colours Zak's scripts give them through its own colour table (Zak in
  green, Annie in magenta). The sandbox test now fails on any of the
  mansion's or Zak's people in that grey alone.
- Review fixes: the panel capture no longer runs the exit script of the
  last place exported when Zak's start changes rooms (no effect on today's
  files, which stay byte-identical); it also needs four verbs up at the
  end, not only at some point, and only verbs shown in full; New kid passes
  over someone who cannot be shown, and says so when no one can. The export
  version stays 19: no phone has had a 19 export yet (0106 to 0110 are not
  pushed), so the first build with 0111 exports every game afresh.
- Known: the arrows are drawn as arrows, not the game's own glyphs. The one
  played before New kid is not left standing there. The mansion's lines are
  shown in white, not each kid's own colour (its panel is captured from the
  script that sets up the verbs, before any kid is chosen). The games' own replies
  are not used (their scripts do not run in the new engine): the lines are
  the new engine's plain ones.
- Tested on the desktop build only (Linux). Not tested on an iPhone.

## Patch 0112 — Sam & Max's own controls in the new engine (step 2f, first part)

User (2026-10-21): "Keep going". Step 2f: the games without a verb panel
(Loom, Sam & Max, Full Throttle, The Dig, The Curse of Monkey Island) each
have controls of their own, drawn by their scripts when the player taps or
holds, not set up at their start. Sam & Max first; The Dig, the verb coin
(Full Throttle, Curse of Monkey Island) and Loom's distaff follow.
- Sam & Max plays in the new engine with its own controls: its box button
  in the corner of the scene; the pointer as the verb (walking, look, use,
  talk, pick up, its own five pointers), a right click (two fingers on the
  iPhone) bringing the next round as the game does; a tap on the button
  opens the box over the scene (the game's own cardboard box, its verb
  icons along the top, what is carried in its cells), an icon there is the
  pointer from then on and shuts it, as do its own box icon, a tap off it
  and a right click (its box icon also gives the walking pointer back); a
  carried thing tapped there is looked at (named) or
  has the pointer's verb used on it. Speech is in the game's lettering, in
  Sam's colour. The verbs do what the other games' do (the plain rules);
  Sam & Max's own replies are not used.
- Captured by the game's own engine from its start ("samnmax-ui.svi",
  "SVI2"): the start run until the button stands in the scene and the
  player has the pointer; each pointer as a right click brings it round
  (checked to come back to the first); the button drawn alone; the box as a
  tap on the button opens it, its objects drawn alone over two fills (its
  picture and icons, what it leaves clear kept, not what the start put in
  it); its cells (6 by 5 of 40 by 24, as the game lays its things out); the
  talk lettering. The verb numbers (walk 7, look 4, use 5, talk 6, pick up
  3) and the icons' objects are in the catalog (kWorldOverlays), read off
  the user's copy.
- On the desktop: the other games' files are byte-identical to 0111 (the
  panels' lettering capture is now one function for both); the new engine's
  verb test goes through 8 panels: Sam & Max's box opened from its button
  and shut by its icon, a tap off it and a right click, its pointer brought
  round all five verbs back to walking, each icon chosen, looking, doors
  refused, out of reach refused, a carried thing looked at in its cell.
- On a phone without a two-finger right click: the box's own box icon
  shuts it and gives the walking pointer back, and the use pointer on a
  door goes through it, as the game's does (look names a door, as before).
- Review fixes: a damaged controls file is refused without writing past
  the pointers it lists (each cut tested); opening the box or a right click
  drops what was being walked to; the box's capture puts the whole screen
  back (each icon was drawn whole over the others).
- Known: Sam & Max's things are not placed where its game puts them yet
  (its rooms' scripts, run out of their story's order, do not end: the
  things pass is left out for it; the plain rules apply, so nothing there
  was taken in the test). The pointer is drawn where the last tap was
  (there is no hovering on a phone). A thing carried cannot yet be used on
  another (the box's way: as the pointer). The box keeps the verb chosen
  only within a place.
- Tested on the desktop build only (Linux). Not tested on an iPhone.

## Patch 0113 — The Dig's own controls in the new engine (step 2f, second part)

- The Dig plays in the new engine with its own controls: its "i" button
  in the corner; one tap does what fits, as its game's single click does
  (a thing that can be taken is picked up, one that is shut opens, else it
  is looked at and named; a door or the ground walks, as before); the
  button opens its grid of things over the scene, the scene showing
  darkened through it as the game's shadow colours darken it, what is
  carried in its cells (a tap there names it); a tap off it shuts it, as
  does a right click. Its pointer, the crosshair, is drawn where the last
  tap was. Speech is in its own lettering, in Boston's colour.
- Captured by its own engine from its start like Sam & Max's: the button,
  the grid as the game draws it (a blast object: drawn alone over three
  fills, what it darkens told from what it leaves clear and what it draws;
  how much it darkens measured on the shadow table it draws through), its
  40 cells (8 by 5 of 32 by 24, as its inventory lays its things out), its
  pointer, the talk lettering (the later games' own glyph renderer, letter
  by letter, as many as the charset has).
- Export version 20: every game exports once more at the next launch (the
  controls file gained what a shaded pixel keeps; The Dig's is new).
- On the desktop: the other games' files are byte-identical to 0112 but
  Sam & Max's controls (one byte more); the verb test goes through 9 panels
  (The Dig's: its button and grid, a tap doing what fits, a door gone to
  with a tap).
- Review fixes: its lettering is taken in its charset's own colours (as
  the game loads them for each line); the grid is drawn over three fills,
  not two, so a darkening that makes two fills one colour is still told
  from what it draws; with no shadow table that does what it shows, half
  the brightness; a tap that only looks needs no reach (one out of reach
  is named, not refused); the verb test asks Sam & Max's icons again.
- Known: The Dig's things are not placed where its game puts them yet (as
  Sam & Max's); its magnifying glass and the way it uses one thing on
  another are not there yet; the grid's darkening is one measure for all
  its colours (the game's table per colour).
- Tested on the desktop build only (Linux). Not tested on an iPhone.

## Patch 0114 — Full Throttle's own controls in the new engine (step 2f, third part)

- Full Throttle plays in the new engine with its own controls: a tap
  walks (a door goes through, as before); a press held on a thing opens
  its verb coin there, the game's own (the skull's eyes, its teeth, the
  hand, the boot), the thing's name in its banner in the game's lettering;
  moving onto a part lights it as the game does (the eyes glow, the tongue
  comes out, the hand grabs, the boot kicks); let go on a part, Ben walks
  over and does it (the eyes name it; the teeth talk; the hand takes what
  can be taken, opens what is shut, shuts what is open, else "That doesn't
  seem to work."; the boot moves what a push would); let go off the parts,
  nothing. A right click (two fingers on the iPhone) opens its skull of
  things carried in the middle of the screen, four in its mouth; its eyes'
  arrows show when there are more that way, and a tap on an eye goes one
  thing along; a tap on a thing names it, a press held on one opens the
  coin over it; a tap off the skull or another right click shuts it. Its
  pointer, the red crosshair, is drawn where the last tap was.
- On the iPhone a long press is the held press: the coin opens a quarter
  of a second after the phone reports the long press (itself half a
  second), about three quarters of a second in all.
- Captured by its own engine ("ft-ui.svi", "SVI3") without playing the
  story: its start run until the player has the pointer (that pointer, and
  the palette then); the coin and the skull drawn alone from their
  costumes by an actor of the engine's own, in their exact colours as the
  game sets them each time it shows them (its kernel function 14: each
  costume colour remapped into the palette, a free entry taken where none
  matches); each part lit (the coin's animation for it, where it differs
  from the coin's own); the skull's arrows (its animations with the back
  and forward arrows); the name's lettering (charset 1, colour 7, centred
  18 pixels below where the coin is held, as its script prints it) and the
  talk's. The costume and animation numbers, the verb numbers (eyes 8,
  teeth 10, hand 9, boot 5), where the skull opens, its cells and its eyes
  are in the catalog (kWorldCoins), read off the user's copy with the
  engine's own probes (not kept).
- Export version 21: every game exports once more at the next launch
  (Full Throttle's controls are new; the other games' files are
  byte-identical to 0113).
- On the desktop: the verb test goes through 10 panels (Full Throttle's:
  its skull opened by a right click and shut by a tap off it and by a right
  click; the coin not open before the press is held, then open over a
  thing, each of its four parts lit under the pointer, let go off them
  nothing done; a press let go at once walks; looking with the coin's eyes,
  the boot's push and the hand on a thing). Its pictures: verbs-ft.png
  (the pointer), verbs-ft-coin.png (the coin over the bike, its eyes lit),
  verbs-ft-box.png (the skull with things carried, its forward arrow).
- Data suite: 41 of 42 in the full run; test_camera_engine (the old
  engine's camera, a Melee selfie's three shots alike) failed there and
  passed run again on its own: a check that poses may make flaky, not
  touched here. Unit tests with ASan/UBSan pass.
- Review fixes: the coin and the skull are drawn as the game shows them
  (set up, then the coin, then a part lit over it), their colours remapped
  and drawn the same way, on the screen's own rows; the skull's arrows are
  its wherever they are; the name is drawn on the screen (a long one past
  the coin's edges); the coin's size on screen is as its pixels map; a coin
  left open by a lost let-go is shut at the next press, and is lit where
  the pointer is; the verb test taps the skull's arrows, names a carried
  thing with the coin and tries the hand until it takes something. Full
  Throttle's file is byte-identical after them.
- Known: the coin and the skull do not flicker as the game's do (one
  picture each, the first of their animations); Full Throttle's things are
  not placed where its game puts them yet (as Sam & Max's and The Dig's); a
  carried thing cannot yet be used on another (the game's way: as the
  pointer); the coin is for the place's things and the things carried, not
  yet for people.
- Tested on the desktop build only (Linux). Not tested on an iPhone.

## Patch 0115 — Loom's distaff in the new engine (step 2f, fourth part)

User (2026-10-21): "Keep working". The Curse of Monkey Island's coin is
held back: the copy here has only its COMI.LA0 to LA2, not its RESOURCE
folder's fonts (FONT0.NUT to FONT4.NUT), and its start stops on the first
it opens; Loom's distaff, the next, comes first.
- Loom plays in the new engine with its own controls: its distaff under
  the scene as the game draws it once every note is known, the staff below
  it with the notes' letters and coloured notes (the Practice level's). A
  tap on a note lights it in its glow, as the game's does; four notes spin a
  draft: Opening spins open the thing chosen (Bobbin walks over), and the
  same notes backwards (Closing) shut it, as in Loom; another of its drafts
  says "Nothing happens." (not taken up by the plain rules yet); notes that
  spin no draft do nothing. A tap on a thing chooses it: its picture in the
  box at the bottom right, where the game shows its icon, and Bobbin walks
  over; a second tap on it examines it (names it). Doors and the ground walk
  as before.
- Captured by its own engine ("loom-ui.svi", "SVI4"): its start run until
  its choice of how hard, Practice tapped as a player does, then on until
  the first place; every note known and every draft learned (as the
  debugger's "drafts learn" does) and the game's own script draws the
  distaff; the panel as it draws it; each note's verb lit in the fourth
  frame of its glow (its colour bright); the sixteen drafts as that start
  chose their notes (Loom chooses them when a game starts; variables 50 to
  81, read as the debugger's "drafts" reads them); the talk lettering.
- Export version 22: every game exports once more at the next launch
  (Loom's controls are new; the other games' files are byte-identical to
  0114).
- On the desktop: the verb test goes through 11 panels (Loom's: each note
  lit and let go, its sixteen drafts, notes that are no draft doing
  nothing, Sleep saying it does nothing yet; its first place, the tents,
  has nothing named, so a thing in another of its places is chosen, then
  examined by a second tap, opened by Opening and shut by it backwards).
  Its picture: verbs-loom.png (a note lit).
- Data suite 42/42; unit tests with ASan/UBSan pass.
- Review fixes: a thing chosen is examined by a second tap even where it
  has no picture for the box; a note just played no longer takes a tap on a
  door for itself (taps walk); the export refuses a note whose glow drew
  nothing; a thing shown in its first picture (a shut one) is drawn whole
  in the box, and the box follows it when a draft opens or shuts it; the
  verb test waits for the line looked at to go and checks it gets back to
  the first place. Loom's file is byte-identical after them.
- Known: the game's own icons for the things chosen are not used (the
  thing's own picture is shown in their box); only Opening and Closing do
  something; the notes are not heard; a note does not animate through its
  glow; only Loom's floppy edition (EGA) is taken (its CD and Mac editions
  keep their drafts and verbs elsewhere: not exported).
- Tested on the desktop build only (Linux). Not tested on an iPhone.

## Patch 0116 — chat in the new engine (step 4, first part)

User (2026-10-21): "Push and keep going", "Don't ask me for permission just
keep going". Step 4 brings the iPhone's own features to the new engine;
chat comes first.
- The Talk button works in the new engine as in Maniac: the chat is told
  who is in the place every moment (the one played as the character they
  are, everyone else there by name, up to 26), and the place itself (the
  mansion's rooms by their own names, the other games' by their places').
  Replies are said over the speaker's head in the game's own talk
  lettering, kept within the scene's picture, while their mouth moves (their
  talk frames); the next line waits until the last is gone. Those in the
  conversation stop where they are and face the one played, and do not
  wander off; the one played turns to them as it begins and to whoever
  speaks. When the chat asks whom to talk to, a tap on someone picks them
  (a tap on no one keeps it asking; it is never a walk); a coin game's press
  is then a plain tap. (Corrected in 0117: nothing in the iPhone's chat asks
  whom yet; its people are chosen by their name buttons. The tap is tested
  only against the stand-in, as Maniac's own tap for it is unused too.) Leaving the new engine tells the chat no one is
  there.
- The stage (common/scummverse_stage): standing people turn towards a point
  (as walking there would turn them), play their talk frames in turn, and
  stop where they are.
- Speech over anyone's head (verbs' lines too) now stays within the
  scene's picture instead of running into the black border.
- The Worlds menu in the new engine says Talk chats with anyone there.
- On the desktop (no chat there): a "talk" check puts a stand-in for the
  chat in, in a place of each game with someone besides the one played (12
  places): told who is there, the place, and Maniac's rooms by number;
  someone talked with stops and stays fifteen seconds; their line over them,
  talking; the next only after it; the one played's own; a tap picking
  someone while the chat asks, a tap on no one kept for picking, then a tap
  walking again; the chat cleared on leaving. Its picture: talk.png.
- Stage unit test (ASan/UBSan): facing, talk frames in turn (standing where
  a way has none), stopping.
- Known: everyone's lines are in the one lettering colour (the games give
  each person their own); with the panel turned off (scummverse_verbs) no
  lettering is loaded and lines show only in the chat; people beyond the
  26th in a place cannot be talked with.
- Tested on the desktop build only (Linux). Not tested on an iPhone.

## Patch 0117 — chat in the new engine: review fixes

An independent review of 0116 (pushed before it came back).
- The new engine now tells the iPhone's chat window which place it is in,
  as Maniac does every moment: going through a door clears the old
  conversation from the window (it stayed under "Nobody nearby"), the chat
  no longer reads Maniac's last journey into a new place, and Maniac's
  Arrive button cannot show there.
- Whenever everyone in a place is put on the stage again (playing someone
  else there, a door that could not be shown, a game chosen from the menu),
  the conversation ends, as Maniac's does when the one played changes; it
  could go on with people's places among the chat's names shifted.
- People turning to a conversation are drawn at once, not with the first
  line.
- A line from someone out of view, or in a game whose lettering is not
  loaded (the Curse of Monkey Island's), goes after half a second (the
  chat shows it) instead of holding the next line back for up to fifteen.
- The "talk" check now: someone set walking stops when talked with; asked
  to stroll three hundred times, they never do; the conversation's start is
  drawn; a line from out of view goes at once; the place is checked by its
  numbers as the chat reads them; the chat's window is told the place; the
  same place entered again ends the conversation and tells the chat who is
  there again; the mansion's rooms are required when its files are there.
  Taking out either the conversation's end or the strolling guard makes it
  fail (checked).
- Not taken: nothing in the iPhone's chat asks whom to talk to yet (its
  pick mode is never armed), so the tap that picks someone is tested only
  against the stand-in (0116 corrected).
- Tested on the desktop build only (Linux). Not tested on an iPhone.

## Patch 0118 — the character screen in the new engine (step 4, second part)

- The new engine's Worlds menu has Play as someone else: the same
  character screen as Maniac's, a box for every game (the mansion first,
  Zak second, then the others) with its lead's face, drawn from the
  player's own exported files (a game not exported shows where to add it).
  A tap on a box plays its lead; a long press lists everyone of that game
  who is installed (the lead first, each once by name). A choice plays that
  character in the new engine, in the place where they live (their place
  in the game's cast, else the game's first place), saved as the one played
  from then on; "You are playing ..." shows briefly. The mansion's box leads
  with Dave here (the new engine's lead for it), where Maniac's own screen
  leads with Dr Fred.
- The chat's own requests (a place's token and a command) can fall within
  the character screen's numbers in the new engine; they are no one's key
  and do nothing.
- On the desktop (no character screen there): a "cast" check puts a
  stand-in in: 12 boxes, every lead's face drawn, 299 people listed (294
  from 0119: those sharing a look once), each
  installed, none twice, the lead first; in every game the lead and the last
  listed are chosen as the screen sends them and are played where they live
  (once on the stage); a chat request in its range does nothing; the one
  played is kept in the state. Its picture: cast.png (the twelve faces).
- Known: the wanderers carry on as they were (whoever is played is passed
  by when people come on the stage; the one played before is not among
  them); where everyone is is not carried over to the next launch when the
  one played changes. (Both changed in 0119.)
- Tested on the desktop build only (Linux). Not tested on an iPhone.

## Patch 0119 — the character screen in the new engine: review fixes

An independent review of 0118 (pushed before it came back).
- The screen offers only those a choice can play: installed, shown before
  without trouble, and with a place to be; a game's face is the first of
  them (whom a tap on its box plays), so no box shows a face that plays no
  one or someone else. A choice that cannot be played says so ("... can't
  be played here yet.") instead of nothing; a request in the screen's range
  that is no one's (the chat's) stays silent.
- People of a game who share one look (Loom's Flute and Stopper and the
  glassmakers, Day of the Tentacle's) are listed once, under the first
  name, so the name chosen is the one shown and talked to.
- Everyone wanders, the one played among them (passed by wherever people
  come on the stage): the one played before is out again after a choice,
  and where everyone is now stays from one launch to the next whoever is
  played (it was dropped when the one played changed).
- A choice not shown puts the one played before back where they stood.
- The "cast" check now: a face exactly where someone can be played, never
  a face of a few pixels, every face different; nobody listed twice by
  name or by look; the lead first wherever the lead can be played; the lead
  checked in their own room from the leads' table (not the rule the engine
  uses), the last listed in their cast place; a one-person game counted
  once; and with everyone out, someone wandering chosen, sent to the place
  as a wanderer, is shown once over a minute of people coming and on
  entering again, and the one played before is out among them. Taking out
  the pass-by on entering fails it (checked). The sandbox engine test now
  requires every choice played.
- Tested on the desktop build only (Linux). Not tested on an iPhone.

## Patch 0120 — the camera in the new engine (step 4, third part)

- The camera button works in the new engine as in Maniac. A photo is the
  scene alone (clean) or the whole screen with the game's panel (full), at
  the new engine's own full resolution in full colour, enlarged by whole
  pixels only when smaller than 1600 across. A selfie of 1, 3 or 5 shots
  holds the place still (nobody walks, taps wait), poses everyone afresh for
  each shot from their own frames (facing the camera, mid-step or talking;
  now and then someone hasn't noticed, or everyone stares at the one
  played), frames the one played and whoever stands near (4:5 to 4:3), and
  leaves everyone as they were. While iOS asks for access to Photos the
  place holds still. The pictures go to the same saving (the Photos album)
  as Maniac's.
- The camera module (common/scummverse_camera): a true-colour picture
  already shown square is enlarged by one whole factor both ways; a
  selfie's frame can be worked out for square pixels; a plain-types sink
  lets an engine's own check take the pictures.
- The stage: someone can be posed (a way and a frame held, whatever they
  were doing) and let go.
- On the desktop (no Photos there): a "camera" check with a stand-in sink,
  in Monkey Island's first place with someone there: a clean photo the
  scene's size (1918x1036 from a 1280x720 screen: each pixel 2 by 2), its
  corners and middle as drawn; a full one the screen's (2560x1440); a
  selfie of three: everyone posed, three shots of one frame in turn, 4:5 to
  4:3, nobody moving meanwhile, nobody left posed, taking as long as its
  shots are shown; held, the one played does not walk, let go, walks on.
  Pictures: camera-full.png, camera-selfie.png. Camera unit test
  (ASan/UBSan): square factors, enlarging and cutting, the plain sink,
  square framing. Stage unit test: posing.
- Known: the selfie's people are framed from where they are drawn (as
  Maniac's); a photo taken while a line is said keeps the line only in a
  full one.
- Tested on the desktop build only (Linux). Not tested on an iPhone.

## Patch 0121 — the camera in the new engine: review fixes

An independent review of 0120 (pushed before it came back).
- In a place wider than the screen a selfie was framed over the whole
  scene, not the part shown: near the screen's edge its frame ran off it
  and the picture came out cut, narrower than 4:5, the one played at its
  edge. Photos and selfies now take the part of the scene on the screen.
- A check that stands in for the Photos saving puts the iPhone's own back
  when it is done (it ended the saving for the rest of the run).
- Held for a selfie or the Photos question, Full Throttle's coin is shut if
  it was open, and the chat goes on while iOS asks (its replies wait).
- The "camera" check now also: someone is walking when the selfie starts;
  each shot is the posed scene as drawn on its own; the shots are 4:5 to
  4:3 by their own measure; it goes through the run loop's own holding;
  and in a wide place scrolled to its far side (one where a frame over the
  whole scene would run off the screen), a selfie stays within the part
  shown. With the old framing it fails (checked). The camera unit test
  frames a wide group with both near ones in, and the iPhone's saving
  taken back after a check.
- Tested on the desktop build only (Linux). Not tested on an iPhone.

## Patch 0122 — the tour in the new engine (step 4, fourth part)

- The new engine's Worlds menu has Tour every location (watch for bugs),
  with the same controls as Maniac's: the label at the top naming each stop
  ("Stop 12/768 · loom 21 · ...", the mansion's and Zak's as "Maniac 12",
  "Zak 84"), the bar under it (previous, pause or play, next, speed 1x to
  16x), go to a stop by number, stop. The one played goes on autopilot
  through every place installed: the mansion's, Zak's, then every other
  game's, in one pass across each and on through a door where one leads to
  the next stop (through places seen before if need be), warping only where
  none does; a stop that cannot be shown says so and the tour goes on.
  Paused, the one played stands (and can be walked about); Next and
  Previous go from stop to stop and stay paused. Stopped, or at the end, back
  where it began, at the same spot; it resumes at the stop it was at (kept
  between launches). Taps wait while it tours; going to a game, back to
  Maniac or playing someone else ends it there. While touring, where the
  one played was before the tour stays saved.
- On the desktop: a "tour" check through the tour's own requests: 768
  stops, every place installed once (The Dig's subway cars are rides, not
  places), each game begun at its first place, every way on foot a chain of
  doors from the stop before; Go to stop 3 and its label, paused standing,
  Next and Previous staying paused, played walking on, stopped back where it
  began to resume at its stop; then the whole tour at 16 times the speed:
  every stop in turn (628 on foot, 140 warped, none not shown; 422,912 game
  ticks, about two hours at 1x) and back where it began. (Corrected in
  0123: "on foot" counted doors gone through without checking they were
  reached; with that checked, 532, then 604 once walks to a door may last
  longer.)
- Known: the mansion's rooms are named by its map where they have names
  (Maniac's own tour names all 37); rides (the bus, the plane, the van,
  the Dig's subway) are not stops in the new engine yet (step 5).
- Tested on the desktop build only (Linux). Not tested on an iPhone.

## Patch 0123 — the tour in the new engine: review fixes

An independent review of 0122 (pushed before it came back).
- The iPhone's tour menu is told the stops as the new engine starts: it
  offered "Start the tour" while resuming a saved stop, hid "Start over at
  stop 1", and Go to stop stopped at 1.
- The tour goes through a door only when the one played reached it (as a
  player's tap on a door needs); otherwise it says so in the log and warps
  on, counted apart. A walk to a door may last up to 40 seconds (at 1x;
  the longest places took longer than the 10 a walk across gets, and the
  tour went through from afar).
- Paused on the way through a place between two stops, then played, it
  goes on along the same way (it warped); through only a door of the
  place it is in; a walk of the player's own does not go on into the tour.
- A place passed through between two stops is labelled so ("Stop 12/768 ·
  on the way, through loom 21 · ...") for a bug report to name it.
- Back to the original engine while touring brings the one played home
  first, so where it began is what is saved.
- Where it resumes is kept at each stop (iOS may close the app without a
  word), as the place, not its number (another game installed does not
  move it).
- A tour into another game's room of the same number is drawn at once.
- The "tour" check now also: the start tells the menu where it resumes (a
  place kept as the fifth stop's); a way passed through is labelled so,
  paused there and played it reaches the next stop on foot; every way's
  places are installed; the label's whole stop count; too few places
  skip rather than fail. Whole tour: 768 stops, 604 on foot, 164 warped,
  25 doors not reached (as the doors check's walks that stop short), none
  not shown.
- Tested on the desktop build only (Linux). Not tested on an iPhone.

## Patch 0124 — The Dig's tram in the new engine (step 5, first part)

User (2026-10-21): "Keep going?" Step 5 brings the rides to the new
engine; The Dig's tram comes first (its stations' cars were already
exported).
- In the new engine The Dig's five tram lines run as in Maniac's other
  worlds: walking onto a station's platform ledge calls its car (a tap on
  the car's door walks there instead of going through it); the car comes
  out of its tunnel (or toward the viewer, fading in), "Here comes the
  tram."; its doors open ("The doors open. All aboard!") for five seconds
  ("Doors closing!"), and with the one played on the ledge as they close it
  leaves, the one played out of sight while riding, to the other end, where
  its doors open and they step off; the car stays there. Called where it
  stands, it is waiting, open ("The tram is here. All aboard!"); left
  without the one played, it stays, open. Announcements are drawn at the
  top of the place in the game's lettering.
- The stage: a place can hold a second picture of itself (the same place
  in another state, the car parked: only where it differs, in the place's
  own colours), shown slid by any amount within its own rectangle or as a
  dissolve; someone can be hidden (not drawn).
- On the desktop: a "rides" check takes every line both ways as a player
  does (10 stations): a tap on the car's door walks to the ledge (not
  through), the car is called and drawn, ridden to the other end unseen,
  stepped off there, and there, called again, waiting open and left
  without the one played. Picture: tram.png. Stage unit test (ASan/UBSan):
  the second picture shown, slid, dissolved, its nearest colours, refused
  when not the same size or no different; someone hidden. The doors check
  now counts the 10 car doors as stopped short (they walk to the ledge):
  1829 of 1915 through (1839 before), 73 short.
- Known: where the car is is not kept between launches; the wanderers
  and the tour do not ride it (the tour goes on through its door as
  before); only the one played rides (as the new engine has no
  companions yet).
- Tested on the desktop build only (Linux). Not tested on an iPhone.

## Patch 0125 — Zak's bus, Mars tram and planes in the new engine (step 5, second part)

- Zak McKracken's rides run in the new engine. A tap on the bus in Zak's
  street walks there; "The bus leaves in 5 seconds."; on board, out of
  sight, to the San Francisco airport, off at its door; that door out is the
  bus back to the street. The Mars tram likewise between the landing site
  and the pyramid ("Tram leaving in 5 seconds."; it stands at both in their
  pictures, so it is not called). A tap on an airport's gate to the planes
  walks there and asks where to (the iPhone's list of places: every other
  airport installed, by city); "Flight to Seattle boarding. Departing in 5
  seconds."; a flight of ten seconds out of sight, then "Welcome to
  Seattle.", off at that airport's gate. Walked off before it leaves, it
  goes without the one played ("The bus left without you."). The rides are
  a table (kWorldRides, kWorldAirports in the catalog) the new engine
  reads; Maniac's own rides are unchanged.
- On the desktop: the "rides" check also boards every Zak ride by a tap as
  a player does (the bus and the tram both ways), misses one by walking off,
  and flies from San Francisco to every other airport in turn and back to
  it (9 flights, each chosen from the list it asks with; one to a place no
  plane goes, or to where it is, does nothing).
- Known: no plane's cabin, bus or tram is shown while riding (their scenes
  are not exported for the new engine: Maniac's plane cabin is its own
  room); no tickets (the CashCard and the reservations terminal are left
  out); only the one played rides; the van and the mansion's scripted
  moments are next.
- Tested on the desktop build only (Linux). Not tested on an iPhone.

## Patch 0126 — The Dig's tram in the new engine: review fixes

An independent review of 0124 (pushed before it came back).
- Put somewhere else while riding (the Worlds menu, the tour, playing
  someone else), the one played is no longer taken back to The Dig's
  station when the car arrives, and taps work again at once. The tour's
  guide is never taken aboard. Once aboard, nothing of the one played's own
  goes on (a door or a verb walked to).
- Put on a ledge (the tour ending there, a launch resuming there) is no
  call: the ledge calls once the one played has been off it (a tap on the
  car's door still calls it, even from on the ledge).
- A tram whose other end is not installed is not called ("This tram's
  other end isn't installed yet.").
- An object shown in another picture where the car stands (its doors) is
  kept under the car and shows as it is when the car goes (the car's slide
  put the place's old look back over it).
- The dissolve (a car coming toward the viewer) is a scatter: it was a
  wipe in vertical stripes, in Maniac's own Dig tram too (common
  scummverse_world).
- Zak's rides (0125) likewise leave nothing of the one played's own going
  once aboard.
- The "rides" check compares the place with and without the car at the
  same moment (the colours cycle; it passed with the car never drawn,
  checked), and checks the car gone from where it left and staying where it
  went. The stage unit test checks a scatter both ways (stripes fail it,
  checked), a car colour that is another of the place's, and an object
  under the car.
- Maniac's Dig tram test passes.
- Tested on the desktop build only (Linux). Not tested on an iPhone.

## Patch 0127 — the Shuttle Bug in the new engine (step 5, third part)

- Melissa and Leslie's Shuttle Bug flies in the new engine. A tap on its
  door at the Mars landing site walks there and asks where to (the
  iPhone's list of places: the van's sites in every game installed, by
  their names, as Maniac's van offers them); "Liftoff in 5 seconds."; a
  flight of ten seconds out of sight, then "The Shuttle Bug touches down."
  where the place puts someone arriving. It stays parked there (kept
  between launches); the Worlds menu's Board the Shuttle Bug takes off
  again from where it stands (elsewhere it says where it is parked). The
  mansion's and Zak's sites are those sure to be the place named (the
  landing site, the Mars pyramid, the mansion's entry road, Zak's street,
  the Seattle forest, the Zaire village, Kathmandu, the Sphinx,
  Stonehenge); the jungles, the Face and Fourteenth Avenue are left out of
  the new engine's list for now.
- On the desktop: the "rides" check boards it at its door on Mars, flies it
  to Melee Island (chosen from the list, which does not offer where it is),
  boards it there from the menu and flies home, and asked for elsewhere it
  names where it is.
- Known: the van is not drawn where it lands (Maniac draws it from the
  picture its own engine takes at the landing site; the new engine does
  not have it yet), and at the landing site it is drawn even when away (it
  is part of that place's picture); no cockpit or starfield while flying.
- Tested on the desktop build only (Linux). Not tested on an iPhone.

## Patch 0128 — the new engine's rides: review fixes

An independent review of 0125 (Zak's rides).
- A tap on a door that overlaps where a ride is boarded goes through the
  door when the door is the smaller (the 14th Avenue door over Zak's bus
  boarded the bus). Doors and rides are now one choice: the one tapped most
  nearly, the smaller where both are.
- Walking off while a ride counts down, by a tap, now says it left without
  you (it was silent, and the countdown's line stayed); a tap near where it
  is boarded keeps it, and a tap on it again walks back to it rather than
  starting the countdown over.
- A plane's or the van's list of where to can be closed: its Cancel (and
  the list not shown at all, something else being over the game) now says
  "No flight booked." or "The Shuttle Bug stays put." and the ride is not
  taken; a choice made after that does nothing. Left unanswered for a
  minute, walked off from, or somewhere else chosen meanwhile (the tour,
  the menu, playing someone else), the list is taken away. On the iPhone it
  can no longer be swiped away unheard (its Cancel closes it).
- The bus and the Mars tram do not count down when their other end is not
  installed ("The bus isn't running: its other stop isn't installed yet.").
  A ride whose arrival cannot be shown puts the one played back where they
  boarded ("That ride couldn't get there.") instead of leaving the game with
  no one to play.
- No ride is boarded while touring (paused too); the menu's Board the
  Shuttle Bug ends the tour first.
- The "rides" check runs Zak's part without The Dig (and The Dig's without
  Zak). It now walks off by a tap, taps a door over the bus's stop, and
  closes a plane's list four ways (Cancel with a late choice after it,
  unanswered, walked off from, another place chosen).
- Not checked: a bus or tram whose other end is missing, and an arrival
  that cannot be shown (every place of Zak is exported here); the iPhone's
  list (its Cancel, being taken away, not swiping) is compiled for the
  desktop only as a stand-in, not built for iOS here.
- Tested on the desktop build only (Linux). Not tested on an iPhone.

## Patch 0129 — the Shuttle Bug drawn where it lands (new engine)

- Where the Shuttle Bug lands in the new engine (Melee Island, the
  mansion's road and the other sites), it now stands there: beside where
  the one played stepped out, on the side with more room, as much taller
  than the people there as in Zak's long shot of it (as Maniac parks it),
  people nearer than it in front of it and those further behind. It is
  there again each time (where it stands is kept between launches). A tap
  on it walks to its door and asks where to, as at its door on Mars; the
  Worlds menu still works too.
- Its picture is the one Maniac takes at the Mars landing site (kept beside
  the other worlds as zak-van.svv once Maniac has been there with the van
  in place). Until then the new engine does not draw it and the menu is the
  way aboard.
- The stage has "props" for this: still pictures in their own colours,
  standing among the people by the row they stand on (unit-tested: colours,
  size and perspective, order with people, rectangle, gone with the place).
- On the desktop: the "rides" check flies it to Melee Island, finds it drawn
  beside the one played and taller than them, boards it by a tap on it and
  flies home (not drawn over the landing site's own picture of it), flies
  back by the menu and finds it drawn where it landed again. Without its
  drawing on landing the check fails (checked).
- Known: at the Mars landing site the van is still part of the picture when
  it is away (the export has no picture of the sand without it); no cockpit
  or starfield while flying; only the one played rides.
- Tested on the desktop build only (Linux). Not tested on an iPhone.

## Patch 0130 — the parked van and the places list: review fixes

An independent review of 0129 and of 0128's iPhone list.
- A tap boards the parked van only where the van is drawn: the sky and
  ground its picture leaves showing around it are the place's again (a door
  behind them works; it took the whole rectangle).
- Its size and room above are worked out in the place's own pixels (Curse
  of Monkey Island's are half the size), it is small on a map as people
  are, and a picture larger than Maniac takes is not read. Where it stands
  is kept together with where it is (it was kept in two writes).
- The iPhone's list of places: taken away while it is still coming up, it
  now closes once up (it stayed, its rows doing nothing); a list asked for
  earlier and still waiting to come up no longer closes or answers for a
  newer one; once a row is chosen its Cancel no longer answers (and after
  Cancel no row), so a choice is not lost to a Cancel just after it.
- Checked against the data: the van's picture uses the landing site's own
  colour numbers (all 6,184 of its pixels are the landing site's there).
- The "rides" check now taps beside the van's picture (a walk) and on it
  (aboard), and checks its size against the people there and its shape
  (each fails with the old behaviour, checked); the stage unit test checks
  where a prop is hit.
- The iPhone list changes are built by the IPA job only; not tested on an
  iPhone. Everything else tested on the desktop build only (Linux).

## Patch 0131 — doors across parts a game joins by script (new engine)

Fixing existing gameplay first: in the new engine some doors could not be
used at all from where the player arrives.
- Many places are in parts the original joins only by a script (stairs
  climbed, a ledge let down from, a cliff path): the walk boxes do not
  meet, and the game's own box table agrees (for example Monkey Island's
  room 48: its ledge and its ground). The new engine runs no scripts, so a
  door in the other part was walked toward and nothing happened. A tapped
  door is now gone through once the player has walked as near to it as the
  walk boxes allow.
- The tour reaches 626 of 768 stops on foot (was 604): 2 doors not reached
  (both in one Atlantis room, a walk longer than the tour waits), 23 gone
  through from as near as the walk allows (was 25 not reached).
- The doors check: 1,868 of 1,905 doors gone through (was 1,829 of 1,915),
  14 to another place, 23 short. The Dig's ten tram car doors are counted
  apart (a tap there calls the tram; the rides check rides them). It now
  taps the part of a door the scene shows (a door reaching past the scene's
  edge was tapped off it) and fails below 98% (was 96%). Without the new
  rule it fails (checked).
- Still short (23): Monkey Island's forest exits placed off the picture (13;
  the forest's own edge exits work), two exits below the picture (Monkey
  Island 2 room 45, Indiana Jones 3 room 47), five Loom doors under a thing
  of the same shape (the tap picks the thing), and three in The Dig (an
  alcove under another object; rooms 61 and 64).
- Tested on the desktop build only (Linux). Not tested on an iPhone.

## Patch 0132 — the doors check taps where a player's tap finds a door

- The new engine's doors check tapped each door's middle. Where a smaller
  thing sits there (Loom's gate and Cob, a door panel), the tap chose the
  thing and the door counted as unreachable, though a tap beside the thing
  goes through. It now taps the spot of the door nearest its middle that a
  player's tap finds: one no other door takes and, where a walking tap
  takes things first (Loom's distaff, a pointer over the scene), no thing
  over it. Doors with no such spot are counted (41, Monkey Island's forest
  exits outside the picture among them).
- Result: 1,887 of 1,905 doors gone through (was 1,868), 3 to another
  place, 15 short: Monkey Island's 13 forest exits placed outside the
  picture (each a twin of one of the forest's own edge exits, to the same
  place and arrival, which work) and two Loom doors under a thing of the
  same place (the Glassmakers' crystal, the dragon's cave).
  It now fails below 99% (was 98%).
- No change to how the game plays; the check measures what a player can do.
- Tested on the desktop build only (Linux).

## Patch 0133 — doors across parts joined by script: review fixes

An independent review of 0131.
- Where a walk toward a door ends now belongs to that door: a door tapped
  while the tour was paused, then Play, no longer sends the one played
  through that door when the tour's own walk ends (the tour now drops a
  door walk of the player's own when it picks up again).
- Boarding the van from the Worlds menu stops any walk to a door or thing
  the player had started.
- A walk with no way worked out leaves no end to go through from (it could
  not happen today, but it no longer fails open), and a new place starts
  with none.
- The checks: the doors check counts doors gone through only from as near
  as the walk allows (38) and fails if there are none or too many (a tenth
  of all); the tour's count (23) is held to the same.
- Tested on the desktop build only (Linux). Not tested on an iPhone.

## Patch 0134 — the mansion's doors open as you go through (new engine; step 5, the mansion's moments)

User (2026-10-21): "Don't wait for me keep going". The first of the
mansion's scripted moments in the new engine, as Maniac's own engine does
them:
- A shut door of the mansion is seen opening as the one played reaches
  it, for a moment, before they go through; the door they come in by stands
  open. Doors stay as left (kept between launches, as when opened by hand).
  It follows the game's own Open: only where the game's script opens and
  shuts that door and its open picture differs. The tour's way through
  opens them too.
- Zak's doors are left as drawn (as Maniac's own engine leaves most of
  them): some of their open pictures have someone painted in the doorway
  (the guru's), checked by eye against the mansion's, which are all clean.
- On the desktop: the doors check sees 25 mansion doors opening as they are
  gone through, 49 left open, 52 open on arrival; a picture of the front
  door opening was looked at.
- Tested on the desktop build only (Linux). Not tested on an iPhone.

## Patch 0135 — The Dig's tram cars kept where they stand (new engine)

- Where each of The Dig's five tram cars stands is now kept between
  launches (it was forgotten: every car came again when called). A car
  called away is kept where it stood until it stands somewhere again.
- On the desktop: the "rides" check starts with the first line's car left
  at its second station last time and finds it read back so; the rides
  themselves pass as before. The writing of it (only when not testing) was
  not run by a check.
- Tested on the desktop build only (Linux). Not tested on an iPhone.

## Patch 0136 — the mansion's doors: review fixes

An independent review of 0134.
- The doors check could pass without the doors opening (state carried over
  from door to door). It now takes each mansion door from as the game
  leaves it and checks it alone: 49 of 49 doors the game opens are seen
  opening and left open, 50 of 50 doors back are open on arrival, and 24
  of 24 the game does not open (stairs, a ladder, a hole) are left as they
  were. Without the door back opening it fails (checked).
- The tour no longer opens doors on its way (it saved every mansion door
  open); it leaves every place as it finds it, and the tour check says so.
- A second tap on a door as it opens no longer stops the one played going
  through; a door to a place not installed is not opened; only the door
  they came in by stands open (a named arrival that is another door, the
  hall's way into room 6, is left as it was); the door back is kept at
  once (it was opened after the place was saved).
- Tested on the desktop build only (Linux). Not tested on an iPhone.

## Patch 0137 — the mansion's New kid goes to the kid (new engine; step 5)

- New kid on the mansion's panel now goes to the next of its people where
  they are (among the wanderers; with wanderers off, where they live), as
  the original's New kid goes to the kid chosen, and the one played before
  stays standing where they were (out among the wanderers there, so they
  are there again later). It used to bring the next one to where you stood
  and the one before vanished.
- On the desktop: the "cast" check plays the mansion's first, takes New kid
  among the wanderers, and finds the next played where they were and the
  one before left where they stood (with the old behaviour it fails,
  checked); the verbs check's New kid (wanderers off) passes as before.
- Tested on the desktop build only (Linux). Not tested on an iPhone.

## Patch 0138 — the mansion's and Zak's people speak in their own colours (new engine)

- In the mansion and in Zak's places, each person's lines are now shown in
  their own talk colour (the cast's, in the panel's colours, as the games
  show them: Dave white, Syd and Sandy yellow, Weird Ed and Michael light
  cyan...). They were all in the panel's one colour. Visitors from the
  other games keep the panel's colour, and the other games' places are as
  before (their own colours are not known to the new engine yet).
- On the desktop: the chat check finds a line said in the mansion and one
  in Zak's place in the speaker's own colour (more of the line's pixels in
  it than the place has without the line); in the panel's one colour it
  fails (checked). The panel unit test passes.
- Tested on the desktop build only (Linux). Not tested on an iPhone.

## Patch 0139 — custom characters: Crispy (new engine)

- A new last box on the new engine's character screen, "Custom
  characters", with Crispy first: the user's 8 lb terrier in his red devil
  Halloween costume (hood with two horns, capelet with black trim). Picked,
  he is played right where the player is, standing where the one before
  stood, about a third of a person tall, and he is kept when the app
  restarts. He has walking and talking frames in four directions, and his
  own description and lines for the chat ("Woof! Trick or treat!" and so
  on; the chat with him is not tried on an iPhone).
- His drawing is made by tools/custom_characters.py (pixel art drawn in
  code, from looking at the user's photos; no photo is stored or read by
  the tool) into engine/common/scummverse_custom_cast.inc, so he needs no
  game files and is carried in the app.
- On the desktop: the character check finds the custom box last, titled,
  with a face, Crispy first; plays him from the start place's lead and
  finds him there, where the lead stood, 0.30 of the lead's height, and
  kept in the saved state. A picture of him beside Guybrush outside the
  SCUMM Bar was checked by eye. Unit tests and the startup test pass.
- Not yet: he is not among the wanderers and not in Maniac's own engine's
  character screen (only the new engine's). Tested on the desktop build
  only (Linux). Not tested on an iPhone.

## Patch 0140 — New kid and talk colours: review fixes (new engine)

- An independent review of 0137 and 0138 found the New kid's next kid,
  when already in the same place, stood on the spot the one before was put
  on (both stacked). Now the next kid stays where they stood and the one
  before stays where they were; one coming from elsewhere does not land on
  the one before. New kid also ends a paused tour first, keeps the count
  of people on the stage right, and keeps the wanderers' record of where
  the kid is when they were found nowhere.
- Tests: the character check now also plays New kid with the next kid
  already in the same place and checks both spots, each person on the
  stage once, and the stage in step with the actors (fails without the fix:
  checked). The chat check now fails if no line in the mansion is in its
  speaker's colour. The panel unit test now covers the talk colour bridge
  (a line in a given colour, else the panel's).
- Not fixed (noted): with the wanderers on, most New kid presses move to
  another game (they wander everywhere), and the cast's colours assume the
  DOS editions' palette.
- On the desktop: the cast, chat and verb checks, the panel unit test and
  the startup test pass. Full suite not yet rerun. Tested on the desktop
  build only (Linux). Not tested on an iPhone.

## Patch 0141 — the mansion's lights turn off and on (new engine; step 5)

- In the mansion, Turn off on one of its lights (the lamps, lights, wall
  and desk lamps, the darkroom's red light, the basement's light switch:
  what its own script turns on and off; not a flashlight) makes the place
  dark as the original shows it: black, with everyone in grey. Turn on
  lights it again. A place left dark stays dark when you come back and
  after the app restarts; other places are not affected. As in Maniac's
  own engine, every place starts lit.
- On the desktop: the verbs check turns each of the mansion's 10 lights
  off and on as a player does (the verb, then a tap on it): off, nothing
  of the place drawn but people in grey; another place lit; dark again on
  coming back; kept as written and read back; on, lit. Without the dark
  kept on coming back it fails (checked). A picture of the dark basement
  was looked at. The stage unit test covers the dark drawing. Startup
  test passes. Full suite not yet rerun.
- Also: the custom characters' check now measures each against the height
  it is drawn to have (ready for a second custom character).
- Not yet: a flashlight lighting a dark place; the original's fuse box and
  breakers. Tested on the desktop build only (Linux). Not tested on an
  iPhone.

## Patch 0142 — Suzy, the second custom character (new engine)

User (2026-10-21): "Make another custom character called Suzy." Suzy joins
Crispy in the character screen's "Custom characters" box: long dark hair
streaked with silver in a ponytail, a big smile, a green T-shirt with a
small white bat emblem, light jeans, white sneakers and a black sling bag
(drawn from the user's photos by a helper; the photos are not stored).
She walks and talks in four directions, stands about as tall as the
place's lead, and has her own description and lines for the chat.
- Custom characters are now drawn with square pixels, as drawn (they were
  shown 1.2 times taller than drawn).
- On the desktop: the character check lists both (Crispy first), plays
  each where the player is, and checks each against the height it is drawn
  to have; a picture of Suzy beside Guybrush outside the SCUMM Bar was
  looked at. Full suite not yet rerun. Not tested on an iPhone.

## Patch 0143 — Crispy's face, Suzy as she is (new engine)

User (2026-10-21): "Can you give him more facial features than that? Give
him distinct facial features like the photos" (Crispy), and of Suzy: "her
hair ... is more black than gray, with some gray streaks. Also her butt and
thighs are bigger and she's a little shorter. She's also Asian."
- Crispy's head is redrawn pixel by pixel so his face reads at game size:
  big dark eyes clouded with age, bushy white eyebrows, a big black nose, a
  grey moustache and a scraggly grey-white beard breaking the outline, tan
  folded ears under the hood; his mouth opens in the beard as he talks.
  His body, costume and walk are as before.
- Suzy: mostly black hair with a few grey streaks (strongest at the
  hairline), fuller hips, butt and thighs, three rows shorter (about 0.88
  of a person now), and her face redrawn from the photos (rounder face,
  gently almond eyes that narrow as she smiles, her big smile, her skin
  tone). Drawn by helpers from the user's photos; the photos are not
  stored.
- The full suite passed at 0142 (all 24 checks, including the lights and
  both custom characters).
- On the desktop: the character check plays both, each as tall as drawn;
  pictures of both beside Guybrush were looked at; startup test passes.
  Not tested on an iPhone.

## Patch 0144 — custom characters and lights: review fixes

An independent review of 0139-0142 found no serious bugs; the small ones:
- Maniac's own engine refuses a custom character (new engine only) with a
  line instead of reading past its list of games for its folder.
- Picking a custom character with everyone out: the one played before
  stays beside them, once, out among the wanderers here (they used to be
  left wherever the wanderers last had them).
- The lights are saved only when they change; the check now saves them to
  the settings and reads them back from there, as at launch.
- The chat check needs a line in the mansion itself in its speaker's
  colour (Zak's alone no longer passes it).
- iPhone: the custom characters' box never asks for a game folder to be
  added; the character screen's comment counts its boxes rightly.
- On the desktop: the cast check (with the new wanderers part, which fails
  without the fix: checked), the verbs (lights) and chat checks and the
  startup test pass. The iPhone change is compiled only by the Apple CI.
  Not tested on an iPhone.

## Patch 0145 — the iPhone build fixed after 0144

- 0144's character screen change used property syntax on an untyped
  dictionary value, which Objective-C rejects ("property 'length' not
  found on object of type 'id'"): the Apple CI's IPA build failed in
  ios7_video.mm. It now sends the message instead. Reproduced and checked
  with a small Objective-C++ mock (clang -fsyntax-only, iOS runtime): the
  old line fails, the new one compiles. The IPA build itself is the Apple
  CI's. Not tested on an iPhone.

## Patch 0146 — the mansion's flashlight in the dark (new engine; step 5)

User (2026-10-21): "Keep working". After the lights (0141), the mansion's
flashlight: carried and turned on (Turn on, then a tap on it in the
things carried; Turn off likewise), in a dark place it shows a small
window of the place, as the original does: 48 x 32 of the place's pixels
with rounded corners where the pointer last was (the original's follows
the cursor: on the iPhone, where you last tapped; on the desktop, the
mouse), the rest still dark and everyone in grey. Before any tap in a
place it is round the one played. On or off is kept.
- On the desktop: the verbs check takes the flashlight (or uses it when
  already carried), makes a place dark, turns it on as a player does,
  taps the place and finds the window there and no bigger, then turns it
  off and finds it all dark again; a picture of the beam in the dark
  basement was looked at. The stage unit test covers the window (its
  rectangle, rounding, kept inside the place, off, gone with the place).
  Startup test passes. Full suite not yet rerun.
- Not as the original: the corners are rounded by a simple rule, not the
  original's exact curve; the flashlight needs no batteries here.
  Tested on the desktop build only (Linux). Not tested on an iPhone.

## Patch 0147 — followers in the new engine (the chat's Follow)

User (2026-10-21): "Keep working" (and earlier, option 3: visitors follow
you). In the new engine anyone there can now be asked along from the chat
(its Follow button, shown for the new engine's visitors too; Unfollow to
let them stay). Someone asked along says "I'll come with you.", walks
after the one played (to beside them, not while talking with you), and
comes along wherever the one played arrives (through doors, on the rides,
to places chosen from the menus: every arrival brings them; only the doors
are checked), beside them (among the wanderers too). Asked to stay they say "See you around!" and stay. They
follow the one played: playing someone else lets them go. Kept when the
app restarts.
- On the desktop: a new "follow" check (the chat a stand-in), with the
  wanderers off and on: asked along (said, followed), walking after the
  one played from across the place, through a door and there once beside
  them (and among the wanderers there), the chat told who follows (by
  slot), kept as written and read back from the settings, staying when
  asked (not coming after), and let go when someone else is played. It
  fails without the walking after and without the coming along (both
  checked). The chat's own side (who follows, who can be asked) has a
  unit test in the dialogue runtime tests, which pass. Startup passes.
- The iPhone chat change (the Follow button for the new engine's
  visitors) is compiled by the Apple CI only. Not tested on an iPhone.
- Not yet: followers do not sit in the plane's seats or appear inside the
  van's cockpit view as Maniac's own engine shows them.

## Patch 0148 — the follow check made steady

- The full suite's run of 0147's "follow" check failed once with the
  wanderers on ("came after though asked to stay"): with only two people
  in the place, the one asked to stay strolled at random to a spot near
  the one played. Not a following fault; strolling is now held off while
  the check measures walking after and staying (only following moves
  them then). Five runs in a row pass; the full suite is rerun with it.
- The Apple CI built 0147's IPA (the chat's Follow change compiles).

## Patch 0149 — followers checked on a ride

- The rides check now has someone following when the one played takes
  Zak's bus: they come along and are off beside the one played at the
  other end, there once. (Followers already came along on every arrival;
  this checks it on a ride.) The full suite passed at 0148 (26 checks).
- Not yet: on the plane they do not take seats as Maniac's own engine's
  passengers do. Tested on the desktop build only. Not tested on an
  iPhone.

## Patch 0150 — followers and the flashlight: review fixes

An independent review of 0146-0149 found no serious bugs; fixed:
- Someone following who is in the chat with you (the chat open, as when
  you tap Follow) was held standing where they were; now, left far
  behind, they come after you while talking, and stand to talk once near.
- Followers stand at their own spot beside the one played (left and right
  in turn) and only walk when farther than it; those further out no
  longer set off again and again where they stood.
- On launch, followers are put beside where the one played was saved
  (they were put by the place's starting spot).
- The flashlight is found off when picked up (an old "on" no longer
  carries over), and its beam keeps where it was pointed even at the
  picture's left edge.
- On the desktop: the follow check now also has the follower in the chat
  while the one played walks off (fails with the old behaviour: checked);
  three runs in a row pass. The full suite is rerun with it. Not tested
  on an iPhone.

## Patch 0151 — the water valve drains the pool (new engine; step 5)

User (2026-10-21): "Keep going". The next of the mansion's moments, taken
from the original's own scripts: the basement's water valve. Opening it or
turning it on (in the basement) drains the swimming pool on the pool deck:
the pool shows its empty picture, and its ladder now goes down to the pit
under the pool. Closing it or turning it off fills the pool again, and the
ladder goes nowhere (as in the original, where it cannot be used while the
pool is full). Kept like every picture. The tour still visits the pit.
- How it was found: a probe ran the original DOS V1 valve script through
  Maniac's own engine and listed every object it changed: the valve
  (66) and the pool (139) to their second pictures, the ladder (172) from
  untouchable to usable; closing undoes all three. tools/test_pool_valve.py
  (with tools/probes/pool_valve.inc, in the data suite) checks this against
  the game's scripts (needs the private data): it passes with the
  protection on and off (the probe goes back to the basement before each
  turn: unprotected, a script takes the kid elsewhere after). The full
  suite passed with this patch (27 checks).
- On the desktop: the verbs check opens the valve as a player does, finds
  the pool drained (a picture of it was looked at) and goes down its
  ladder to the pit, then closes it, finds the pool full and the ladder
  going nowhere; without the ladder's rule it fails (checked). The doors
  check drains the pool before trying that ladder, as the game would.
- Not done: the reactor's meltdown timer and the glowing key's script (the
  pit is a place to visit, as the rest of the new engine).
  Tested on the desktop build only. Not tested on an iPhone.

## Patch 0152 — the gargoyle's secret door and other mansion links (new engine)

User (2026-10-21): "Keep going". The pool's probe, run over every thing of
the mansion and every verb its script answers (open, close, turn on and
off, push, pull), listed which other things each changes in the original.
Most are a door and its other side (the new engine already opens the door
back); the rest are now in the new engine:
- The front hall's secret door has no handle: opening or closing it says
  "There's no handle here!" (the original's line), and shut it goes
  nowhere. Pushing or pulling the gargoyle opens it (it stays open), and
  through it is the basement. It is not opened on the way through as the
  other doors are.
- Opening and closing the mailbox and the desk show them open and shut.
- The garden gate opened or pulled shows open from the garage and from the
  other side too; closed, shut from all three.
- Not done: the shower curtains (Dead Cousin Ted's), the TV's picture.
- tools/test_mansion_links.py (tools/probes/mansion_links.inc, in the data
  suite) checks these against the original scripts: passes with the
  protection on and off.
- On the desktop: the verbs check finds the secret door shut, its line,
  going nowhere; the gargoyle pushed opening it and the way through to the
  basement; the mailbox and the desk opened and closed. The doors check
  opens the secret door (as the gargoyle would) before trying it. Tested
  on the desktop build only. Not tested on an iPhone.
- The full suite passed with 0152 (27 checks).

## Patch 0153 — the shower curtain, the gate as one (new engine)

User (2026-10-21): "Keep going". The next of the mansion's
moments, taken again from the original's own scripts by a probe that runs
each verb through Maniac's own engine:
- The bathroom's shower curtain moves as one: opening or pulling any of its
  three parts (or its gathered end) draws it all aside, and the wall behind
  reads "FOR A GOOD TIME CALL EDNA" with her number; closing any part
  draws it all back. Pushed, it won't budge (the original has no script
  for that). The sink there runs without its second picture (it was the
  wrong way round); the shower's tap turned on says "The handle's
  missing." and turned off does nothing, as in the original.
- The garden gate moves as one, as in the original: opened or pulled on
  the pool deck, all three of its sides open; closed or pushed, all shut;
  from the garage or the other side, that side and the deck's. Walking
  through it shut opens it the same way. (Before, push and pull could leave
  its sides disagreeing.)
- The hall's secret door shuts behind whoever goes down its stairs (the
  original closes it); coming back up, it is shut, and the gargoyle opens
  it again. A paused tour no longer lets the player through a door the
  game keeps shut (a review finding on 0151/0152).
- Not done: the TV (turning it on changes only a close-up room that is not
  a place); the circuit breakers (they start a cut-scene).
- Checks: tools/test_mansion_links.py now also runs the curtain, the gate
  from all three sides, the gargoyle pulled, the secret door closed and
  gone through, the sink and the tap through the original scripts (37
  steps; passes with the protection on and off). The verbs check opens the
  curtain by a part and closes it from its end, pushes it, pulls it, runs
  the sink and the tap, opens and pushes the gate from the deck and pulls
  and closes it from the garage, tries the shut secret door with a tour
  paused, sees it kept open, then shut behind on the stairs down; each new
  rule broken on purpose fails it (checked). The kept check now compares
  every kept picture, not only how many. Tested on the desktop build only.
  Not tested on an iPhone.

## Patch 0154 — Extra, the third custom character (new engine)

User (2026-10-21): "Make a new character named "Extra". He's an 8 pound
Chihuahua." (nine photos). Drawn in tools/custom_characters.py from the
photos (the photos are not kept): a glossy black coat with a blue-grey
sheen, big tall pointed ears with pink insides, huge round brown eyes with
a catch-light and a tan rim, a black button nose, the white goatee on his
chin and a white wisp on his chest, a thin tail curled over his back with a
pale tip, and a thin orange collar (from one photo; it also keeps him seen
in dark rooms); the costume's wings in one photo are not drawn. Side,
front and back, walking and talking (his jaw drops, a pink tongue), a
dog's height (0.3 of a person, as Crispy). In the Custom characters box
after Crispy and Suzy, played where the player is; the chat has his own
description and lines.
- Drawing done by a helper from the photos; looked at here enlarged and in
  the engine (beside Guybrush at the Scumm Bar, at his height).
- On the desktop: the cast check plays all three custom characters where
  the player is (3; shot of each). Tested on the desktop build only. Not
  tested on an iPhone.
- The full suite passed with 0154 (27 checks).

## Patch 0155 — every thing of the mansion as its own script answers (new engine)

User (2026-10-21): "Keep going". A probe ran every thing of the mansion
through Maniac's own engine with each verb that changes a picture (open,
close, turn on and off, push, pull), from both of its pictures, and
compared that with the new engine: about two in three answered otherwise
(the original's own lines, "I can't reach it." and the like, and pictures
the wrong way round, such as the kitchen's tap and the circuit breakers).
Rather than copy the game's lines into the project, the export now
records them from the player's own copy:
- When the mansion is set up (on the iPhone at the next launch, once: only
  Maniac is exported again, "maniac-v23"), its things file also records,
  for each thing that is not a door, what its own script does to each of
  those verbs from each picture: the line it says, its picture after, and
  the pictures of the things it sets elsewhere (even as they were: closing
  the valve fills the pool however it was found). 654 of them; the 617 the
  probe also saw are the same.
- The new engine answers so for every thing of the mansion's that is not a
  door (doors still open as you go): the line, the picture, the others.
  A light its script will not let you reach is no longer turned off.
  The handwritten tap line of 0153 is gone (the record has it, and only
  where the original says it).
- On the desktop: every recorded use is done again as a player does it
  (485; 169 are things out of reach, or pictures the game never has them
  in), each with the original's line, picture and others; with the records
  ignored, 289 differ (checked). The verbs check expects the original's
  answer where one is known. tools/test_panel.cpp reads the new things file
  (any order, whole or not at all). Exported with tools/export_worlds.py
  through the app's own launch path. Tested on the desktop build only. Not
  tested on an iPhone (the first launch there exports the mansion again).
- The full suite passed with 0155 (28 checks).

## Patch 0156 — Extra drawn again (new engine)

User (2026-10-22): "Extra looks nothing like the pictures". The first
drawing (made by a helper) had a small head, small ears, long thin legs and
an orange collar from the costume photo. Drawn again here by hand, his head
pixel by pixel from the photos (not kept), side and front at one scale:
- Big, tall, pointed ears set high on an apple dome, dusky pinkish brown
  inside (the far one in shadow from the side); big round dark-brown eyes
  set wide, with a shine and the tan skin under them; a short muzzle with
  grey hairs, a black button nose with its shine; the white goatee under the
  mouth; a few white hairs on his chest; a compact, deep-chested body on
  short legs, the neck rising to the back of his head; the tail curled up
  over his back to a pale tip. No collar.
- From behind: the round back of his head and his ears, his neck, his hips,
  the tail curled on his back.
- On the desktop: the cast check plays all three custom characters (3);
  looked at enlarged on dark, grey and light backgrounds and in the engine
  beside Guybrush at the Scumm Bar. Tested on the desktop build only. Not
  tested on an iPhone.

## Patch 0157 — Extra with his own build (new engine)

User (2026-10-22): "Nope it still sucks. His head is way too big. Make it
look more like the real dog". Looked again at the photo of him standing:
he is a stocky little dog, not a leggy one. Drawn again, row by row:
- A long, round, deep body (a little barrel) on short sturdy legs; a round
  head about a third of his body's length, held at about the height of his
  back on a short thick neck; a short snout; tall, wide-based ears; the tail
  carried up in a curl to its pale tip. His face as before at this size: the
  big dark eye with its shine and the tan under it, the black nose, grey
  about the mouth, the white goatee; white hairs on his chest; his belly a
  little shaggy. Front and back at the same build (broad chest and hips).
- On the desktop: the cast check plays all three custom characters (3);
  looked at enlarged and in the engine beside Guybrush. Tested on the
  desktop build only. Not tested on an iPhone.

## Patch 0158 — Extra slender (new engine)

User (2026-10-22): "He's not chunky at all". 0157 read his build wrongly
from a photo taken from above. From the photo of him held up: slender and
fine-boned, a slim body on thin legs, a round head about as wide as his
body, huge ears angled up and out (about as tall as his head), big eyes, a
short snout. Drawn again row by row so: side, front and back at that build,
his face, ears, white goatee and curled tail as before.
- On the desktop: the cast check plays all three custom characters (3);
  looked at enlarged and in the engine beside Guybrush. Tested on the
  desktop build only. Not tested on an iPhone.

## Patch 0159 — review fixes for 0153-0155 (new engine)

An independent review of 0153-0155 (read only). Fixed:
- The garden gate walked up to shut now opens as one (all its sides), as
  opened with the verb: the door is opened on reaching it, before the way
  through, so 0153's rule in travel() was never reached that way.
- A thing of the mansion's with no second picture keeps the picture its game
  counts it in (its own, and as another's), so its next verb starts from
  there (not exercised by the mansion's records: none of those things
  changes its own).
- What a thing's script sets elsewhere leaves a thing carried as it is.
- The secret door shuts behind also with a tour paused.
- The export: one look per room for what answers which verb (then a run
  only for those), the verb and its objects set as the engine sets them
  for a sentence (no record changed), a line's break kept as a space.
- The verbs check's replay now fails on a record not found again or a
  thing not reached, expects silence where the record says nothing, and
  replays things with no second picture from each picture too: 646 replayed
  (8 out of reach), 0 failed. A check walks up to the shut gate on the
  pool deck: all its sides open (without the fix it fails, checked).
- Left as they are: the mansion's marker is written before its things file
  (an interrupted export keeps the old file: the new engine's own rules
  then); the handwritten tables answer before the records (they agree).
- Tested on the desktop build only. Not tested on an iPhone.
- The full suite passed with 0159 (28 checks).

## Patch 0160 — Extra by an artists' panel, a smaller head (new engine)

User (2026-10-22): "Can you add more agents to work on this. His head is
still oversized" (and ultracode on). Two multi-agent rounds, each drawing
from the user's photos (read only, never copied):
- Round 1: four artists (the current drawing with a smaller head; measured
  from the photo held up; a classic small-dog sprite; a deer-type build),
  three judges (likeness; proportions; reading at game size and pixel
  quality), the winner refined, then a skeptical check. Small heads now, but
  read as a deer or a rabbit (likeness 5.5 of 10); one artist's face, ears
  and tail were the best, its head still big.
- Round 2: three artists put that face, those broad flaring ears, the
  rounded chest and the curled tail on the small head and slim build; four
  judges (one as his owner: "is that Extra?") chose the same one three
  times of four; polished; the check passed it on head size, slenderness,
  ears and legs (likeness 6.5 of 10), better than the drawing in the game and
  than round 1.
- Now: from the side, head and snout 11 px on a 27 px body (about 41%; the
  last drawing about 60%); from the front, the skull 10 px wide over a 12 px
  rounded chest (the last 14 over 12); ears broad triangles flaring out more
  than up; thin legs about as long as his chest is deep, fur in every leg in
  every frame; the neck sloping forward. Drawn 31 rows tall in his 40, made
  as tall in the game as before (0.3 of a person, as Crispy).
- In tools/custom_characters.py with every name of his prefixed (Suzy's
  drawing has a SIDE_HEAD of its own); the generator's frames are the
  panel's pixel for pixel (checked).
- On the desktop: the cast check plays all three custom characters (3);
  looked at in the engine beside Guybrush. Tested on the desktop build only.
  Not tested on an iPhone.
- The full suite passed with 0160 (28 checks).

## Patch 0161 — read, pick up and fix as the mansion's scripts answer (new engine)

Step 5 goes on (the mansion's scripted moments). A survey of the mansion's
own scripts for fix, unlock, use, read and pick up (private analysis, in
build/ only) found 340 answers: every read says something; 37 picks take the
thing, 40 refuse with a line ("It's too heavy!"); fix mostly says why not.
Use and unlock want a second thing; left for later.
- The export (on the device, from the player's own data, as 0155) now also
  records read, pick up and fix: 1040 records (was 654), 90 of them taken.
  The mansion is exported again once (marker maniac-v24); the other games
  are not.
- The new engine: a thing read says the line its script says; picked up,
  it is taken as its script takes it (its line too: "Hmm, they're
  uncanceled.") or refused with its script's line, and what the script
  sets elsewhere is set (the doormat lifted); fixed, its script's line. A
  thing carried, read, says its script's line. One whose script says
  nothing and changes nothing keeps the new engine's own answer.
- Checked: the verbs check replays every record as a player does it: 962
  as the scripts answer (5 out of reach; 44 taken, then put back; 10 of
  those read while carried; 73 left to the plain rules), 0 failed. The
  panel's parser test reads the taken bit and refuses values past 3.
- Tested on the desktop build only. Not tested on an iPhone. An independent
  review is running; its fixes come in a later patch.
- The full suite passed with 0161.

## Patch 0162 — review fixes for 0161 (new engine)

An independent review of 0161 (three reviewers, each finding checked by
another; read only). Fixed:
- Things inside something shut when exported (the fridge's food, the key
  under the mat, the dimes in the piggy bank, the envelope in the safe, the
  tape behind the panel and others) could be picked up with it shut, and
  stayed drawn after: the stage has no picture of the place without them.
  Now refused as before 0161 (the plain rules). Taking them once their
  container is open needs the export to know what each is inside; not done.
- Reading a thing carried from the mansion gave its plain name after a start
  elsewhere (the mansion's things file not read yet): now read when needed.
- Fix is left out: the mansion's fix wants a second thing ("fix ... with"),
  so its one-thing answers were the wrong ones. The mansion exports once
  more (maniac-v25).
- Rejected after checking: the marker written before the things file (as
  0159 left it), old builds and the after byte (each build exports again),
  the replay's checks and the suite's floors.
- Checked: the verbs check replays 901 as the scripts answer (5 out of
  reach; 26 taken then put back, 5 of those read while carried with the
  things file cleared first; 82 left to the plain rules: those taken with no
  picture without them are tried and must not be taken), 0 failed. Without
  the shut-container rule the check fails (four things taken); without the
  load on reading it fails (five lines); both checked.
- Tested on the desktop build only. Not tested on an iPhone.
- The full suite passed with 0162.

## Patch 0163 — Crispy redrawn from the user's model (new engine)

User (2026-10-22): a pixel-art model of Crispy, "Use this model for Crispy"
(ultracode on). The model was read only, never copied into the project.
- An artists' panel: four artists (the side view sampled from the model and
  cleaned up by hand; drawn by hand; sampled at twice the size and reduced by
  hand; the old drawing changed to match), three judges (likeness to the
  model; reading at game size and pixel quality; as his owner). All three
  chose the sampled one; refined with their notes, then a skeptical check:
  likeness 7 of 10, reads in the game, consistent, clean, better than the
  old drawing; the model not read at run time.
- Now: a scruffy tan terrier in a three-quarter side view as the model, the
  red hood with two crescent horns framing his face in a dark rim, dark eyes
  with glints, a big black nose, a cream beard, black ties under his chin
  with the red flap hanging at his chest, the red cape over his back with
  its black edge, the tan rump and the tail up; front and back to match.
  Left as the check found it: the fur cleaner than the model's wiry coat,
  the horns thin at 1x.
- In tools/custom_characters.py (every name of his prefixed; the frames are
  the panel's pixel for pixel, checked). As tall as before (0.3 of a person).
- On the desktop: the cast check plays all three custom characters, 0
  failed; looked at in the engine beside Guybrush. Tested on the desktop
  build only. Not tested on an iPhone.

## Patch 0164 — the Sith Ewok, a fourth custom character (new engine)

User (2026-10-22): a front, side and back model sheet, "Make a new Sith Ewok
character" (ultracode on). The sheet was read only, never copied.
- An artists' panel: four artists (sampled from each view and cleaned up by
  hand; drawn by hand; sampled at twice the size and reduced by hand;
  readability first), three judges (likeness; reading at game size; as the
  user). Scores were close (one judge chose B, two A; B's total was highest);
  B refined with all the notes, then a skeptical check: likeness 7 of 10,
  reads in the game, consistent, clean; the sheet not read at run time.
- Drawn: a short, stout Ewok in a charcoal-purple hooded robe with two round
  ears on the hood, a thick cowl, wide sleeves and furry hands, glowing amber
  eyes under a stern brow, a black nose and a frown; a brown belt with a
  silver buckle and the crossguard hilt at the left hip (the viewer's right
  from the front, the near side from the side, the left from the back); the
  robe lit at its rims so it reads on dark places. 40x48, drawn 46 rows tall,
  about 0.6 of a person. Talking opens the mouth; walking bobs and sways the
  hem. Left as the check found it: the face window squarer and brighter than
  the sheet's, the hood's crown flatter, the robe wider at the hem.
- In the catalog as costume 4 (its description and lines for the chat, the
  talk colour light magenta); in tools/custom_characters.py with every name
  prefixed (the panel's frames pixel for pixel, checked).
- On the desktop: the cast check plays all four custom characters, 0
  failed; looked at in the engine beside Guybrush. Tested on the desktop
  build only. Not tested on an iPhone.

## Patch 0165 — Extra redrawn from the user's model (new engine)

User (2026-10-22): a pixel-art picture of Extra, "Redesign Extra using this
art as closely as possible". The picture was read only, never copied.
- An artists' panel: four artists (sampled from the picture with the head
  turned to the viewer as in it; sampled with the head in profile; sampled at
  twice the size and reduced by hand; readability first), three judges
  (likeness; reading at game size; as his owner). Two chose the sampled
  three-quarter one (A), one the reduced one (C); A refined with all the
  notes, then a skeptical check: likeness 8 of 10, reads in the game,
  consistent, clean, better than the drawing before; the picture not read
  at run time.
- Now as the picture: a glossy black Chihuahua with blue-grey sheen and
  maroon shading, his head turned to the viewer, very big ears with salmon
  insides, big brown eyes with glints, a white chin and a white blaze down
  his chest, a slim deep chest and tucked belly, long thin legs with white
  toe tips, the tail raised and hooking forward. Drawn 38 rows tall in his
  40, kept 0.3 of a person in the game. Left as the check found it: from
  behind his haunches are wider than the picture's slim dog and the tail
  reads faintly; from the front only the front legs show.
- In tools/custom_characters.py (his section replaced; every name prefixed;
  the panel's frames pixel for pixel, checked).
- On the desktop: the cast check plays all four custom characters, 0
  failed; looked at in the engine beside Guybrush. Tested on the desktop
  build only. Not tested on an iPhone.

## Patch 0166 — Suzy 2, a fifth custom character (new engine)

User (2026-10-22): a pixel-art picture, "Make a Suzy 2 as close as possible
to this pic". A new character beside Suzy (hers is unchanged). The picture
was read only, never copied.
- An artists' panel: four artists (sampled from the picture and cleaned up
  by hand; drawn by hand; sampled at twice the size and reduced by hand;
  readability first), three judges (likeness; reading at game size; as the
  user). Two chose the reduced one (C), one the sampled one; C refined with
  all the notes, then a skeptical check: likeness 7 of 10, reads in the
  game, consistent, clean; the picture not read at run time.
- Drawn as the picture: very long dark hair with grey and silver streaks,
  most of it over her left shoulder down to her wrist, a broad white grin,
  a green crew-neck T-shirt with a white oval emblem and a dark green bat,
  a black watch on her left wrist, blue jeans with faded thighs, light grey
  sneakers; her back covered by the hair past the waist; a real stride from
  the side. 32x56, 52 rows tall, 0.95 of a person as Suzy.
- In the catalog as costume 5 (her description and lines for the chat, the
  talk colour light cyan so she is told from Suzy); in
  tools/custom_characters.py with every name prefixed (the panel's frames
  pixel for pixel, checked).
- On the desktop: the cast check plays all five custom characters, 0
  failed; looked at in the engine beside Guybrush. Tested on the desktop
  build only. Not tested on an iPhone.

## Patch 0167 — Suzy's own drawing put back after 0166 (new engine)

Found on reading 0166's diff: Suzy 2's section defined the canvas size
names W and H again (32x56), and Suzy's own frames, built from them, were
drawn 32 wide: shifted, her pictures changed. Suzy 2's are now SUZY2_W and
SUZY2_H; Crispy's, Suzy's, Extra's and the Sith Ewok's data are byte for
byte as 0165 built them (checked), Suzy 2's as the panel's.
- tools/custom_characters.py now refuses a top-level name defined twice
  (with the old line back it stops, naming W; checked).
- On the desktop: the cast check plays all five custom characters, 0 failed.
  Tested on the desktop build only. Not tested on an iPhone; 0166's IPA has
  Suzy drawn wrong.
- The full suite passed with 0167 (five custom characters).

## Patch 0168 — things inside others, shown and taken only when open (new engine)

Step 5 goes on, from 0162's review: the mansion's things inside another
(the fridge's food, the key under the door mat, the dimes in the piggy
bank, the envelope in the safe behind the painting, the tape behind the
loose panel, the tools in the trunk: 49 of them) were drawn as the shut
container, so they could not be taken once it was open, and a tap there
found them before the container.
- The export (the mansion's, on the device): what each thing is inside and
  the picture that one shows it in ("SVO3"); each such thing drawn with what
  it is in opened, so its pictures are the open container with it and
  without it. The mansion exports once more (maniac-v26).
- The new engine: one inside a shut thing is not touched (a tap finds the
  container); opened, it is drawn and can be taken; shut again, the
  container covers it; opened again, what was taken stays gone.
- Checked: the verbs check opens the fridge, takes the cheese, shuts it,
  leaves and comes back, opens it again (the cheese still gone, the lettuce
  there), and lifts the mat and takes the key; the replay opens each
  thing's container before using it: 917 as the scripts answer (5 out of
  reach, 42 taken), 0 failed. Without drawing again after a picture
  changes the fridge check fails (checked). The stage and panel parser
  tests cover the new reading (looksAs; "SVO3": its order, cut short, one
  inside itself, listed twice).
- Tested on the desktop build only. Not tested on an iPhone.
- The full suite passed with 0168.

## Patch 0169 — review fixes for 0168 (new engine)

An independent review of 0168 (three reviewers, each finding checked by
another; read only). Fixed:
- Drawn again in the original's order (from its last object to its first)
  with what overlaps them: 0168's order left a strip of the shower curtain
  shut after it was drawn aside (its rod's picture painted over it), and a
  corner of the envelope in the safe after it was taken.
- A door inside something shut is no way through until it is open: the
  grating behind the bushes, the hole behind the blotch of paint, the door
  behind its padlock (walked through before, and kept open).
- The letters in the mailbox are not there until the mail comes, as the
  original has them (their state says so): opening the mailbox no longer
  shows them to be taken. The mansion exports once more (maniac-v27).
- The mansion's old things file is emptied before its export's marker, so
  an export that stops after its places never pairs them with an older
  file (it has none then: the new engine's own rules).
- Checked: the shower curtain now looks so (pixel for pixel), the envelope
  taken from the safe behind the painting, the grating behind the bushes,
  the mailbox's letters; drawn in 0168's order four checks fail (checked).
  The verbs check: 848 as the scripts answer (74 away: the letters and
  others not yet there), 0 failed.
- Tested on the desktop build only. Not tested on an iPhone.
- The full suite passed with 0169.

## Patch 0170 — two things: Use with, Give to, Unlock with (new engine)

Step 5 goes on. The new engine had no sentence of two things: Use, Give,
Unlock and Fix worked on one thing only.
- With a game's verb panel under the scene (the mansion, Zak, both Monkey
  Islands, both Indys, Day of the Tentacle): Use or Give and a thing
  carried reads "Use the key with" / "Give the key to", the verb staying
  lit; then a thing here (walked to) or another carried completes it:
  "Use the key with the door". Unlock and Fix start from the thing here
  ("Unlock the door with"), then the thing carried. Another verb or a tap
  on the floor lets go. (Sam & Max, The Dig, Full Throttle and Loom keep
  their own controls as before.)
- What two things do: the plain answer for now ("That doesn't seem to
  work."; given: "I don't think they want it."). The mansion's own answers
  come next, recorded from its scripts as the others.
- Checked: in each of seven games the verbs check takes a thing, chooses
  Use, taps it (the sentence ends "with", the verb lit), taps another
  thing here (walked to, the plain answer, the sentence cleared), then
  again and the floor (let go, walking). 0 failed.
- Tested on the desktop build only. Not tested on an iPhone.
- The full suite passed with 0170.

## Patch 0171 — two things as the mansion's own scripts answer (new engine)

0170's two-thing sentences now answer as the mansion's own scripts do.
- The export (on the device, from the player's own data) runs each thing's
  script with each other thing as its second (the ones that can be carried
  owned by the kid), from its place as the kid arrives, and records the
  answer: its line, its picture after, the others it sets, what the kid has
  then, and what is used up. Each thing's usual answer is kept once; only
  the seconds answered otherwise are listed: 234 records, 48 of them a
  thing's own answer to one second (for example the cassette tape put in
  the recorder, dimes in the arcade game, the faucet handle on the shower,
  the paint remover on the blotch, the key in the front door, the lockers'
  key). Use answers by what it is used on, as the mansion's sentences run.
  The mansion exports once more (maniac-v28).
- Checked: the verbs check replays each own answer as a player has it (the
  second carried, then Use, or Unlock and Fix on the one here): 47 as the
  scripts answer (1 not tried: its second has no place), 0 failed; looked
  up the other way round, 21 fail (checked). The panel parser test reads
  the seconds, the used-up bits and the usual answer.
- Tested on the desktop build only. Not tested on an iPhone.
- The full suite passed with 0171.

## Patch 0172 — review fixes for 0170-0171 (new engine)

An independent review of the two-thing sentences (three reviewers, each
finding checked by another; read only). Fixed:
- A sentence half made ("Use the key with") was kept through a change of
  place (the Worlds menu, the character screen, the tour, a ride) and took
  the next tap there, in any game: now let go on entering a place.
- The export filed each answer under the picture its thing was in after
  its script began, not before: 18 of the mansion's own answers could not
  be reached in play (the paint remover on the blotch, the trunk's and the
  coin boxes' keys, the padlocks, the faucet handle). Each run now sets the
  thing's picture first, from each of its pictures; 101 own answers.
- A carried first's own script never ran (it was not in the kid's
  inventory): it is now, as taken. A usual answer that says and changes
  nothing gives the plain line, as for one thing.
- The usual answer never uses anything up (the lab suit's used up whatever
  was used with it); runs that start a cut-scene or take the kid away are
  not recorded, nor the suit's ending (as play refuses it).
- Checked: 97 own answers replayed as the scripts give them (4 not tried:
  no place for their second); the blotch, the trunk and the coin box
  answered from the picture the place shows them in (with the old picture
  reading those three fail, checked); a half made sentence let go on
  entering a place; the mansion exports once more (maniac-v29). 0 failed.
- Tested on the desktop build only. Not tested on an iPhone.
- The full suite passed with 0172 (after a fix to its own script: 0172's
  message line had an unescaped apostrophe, a syntax error; fixed and
  pushed as a tools-only commit).

## Patch 0173 — Give to someone (new engine)

0170's "Give the key to" could only be completed on a thing: tapping a
person let go. Now someone tapped is given it: the one played walks up
beside them and they answer ("No, thanks.", in their own voice: no game's
records say what people take). Checked in the verbs check (Give, the thing
carried, someone on screen: walked up to, their answer, the sentence let
go), where a place has someone on screen. Tested on the desktop build
only. Not tested on an iPhone.
- The full suite passed with 0173.

## Patch 0174 — custom characters kept compressed (new engine)

Ahead of Crispy 2 (drawn at Curse of Monkey Island's detail, 96 rows and up
to 250 colours, several times the data of the 40-row characters): each
custom character in engine/common/scummverse_custom_cast.inc is now its
character file gzip-compressed (mtime 0, the same bytes each time), read
whole by the new engine (as the export's own files are). The generated
file goes from 1.4 MB to 68 KB. On the desktop the cast check plays all
five custom characters as before, as tall, 0 failed. Tested on the desktop
build only. Not tested on an iPhone.

## Patch 0175 — something lit: the L key, its frames and its glow (new engine)

User (2026-10-22), with three sheets of a Sith Ewok 2 (the saber off,
igniting, lit): "The lightsaber should be switched off by default, but there
should be an unused key that ignites it. He grabs the hilt with both hands
while it ignites, but switches to only holding it in his right hand while
he walks around with it ignited." This patch is the engine's part; Sith
Ewok 2 himself (drawn by an artist panel from the sheets) follows.

- Character files ("SVC1") may carry four more poses: lighting up (its
  frames played forwards; backwards, putting it out) and standing, walking
  and talking with it lit (World::GuestKind 4..7). A missing facing of
  those takes the nearest facing's, else the unlit pose.
- A frame's mask may now say 2: its colour is light added to what is
  behind (a blade's red haze over any place), or 3: drawn even in the dark
  (the blade itself where the lights are off); 1 as before.
- The stage: light(actor, on, played): standing, its lighting-up frames in
  turn, 8 ticks each (six: about four fifths of a second), then its lit
  poses; walking ends the frames. Posed for a photo, lit, its lit poses.
- The new engine: the L key (on the iPhone, pinch to bring up the keyboard)
  lights what the one played carries or puts it out; nothing for those
  carrying none. It stays lit through doors and places while the same one
  is played, and starts off (not kept when the app closes).
- tools/custom_characters.py: lit poses' numbers, glow and shine letters per
  character, its height against a person from its first (standing) frame.
- Tests: test_stage (the frames in turn, lit standing and walking, put out
  backwards, at once, walking ends them, nobody else lights; a glow added
  to the place and to the dark, a lit blade in the dark) passes with
  ASan/UBSan. The cast check gains: for one carrying something lit, L
  lights it (its frames, then lit, walking lit, lit in the next place, put
  out, standing as before), for the others L does nothing; with a stand-in
  (the Sith Ewok given lighting frames, not committed) it passed with 1 lit,
  and with the real cast (none carry one yet) 0 failed. Startup test passes.
  Tested on the desktop build only. Not tested on an iPhone.

## Patch 0176 — something lit: review fixes (new engine)

An independent review of 0175 (two reviewers, each finding verified) found:
- The lighting-up frames were not drawn: the new engine draws again only
  while someone walks or talks (StageBridge::busy), and lighting up was not
  counted, so the screen stayed on the first frame (or, putting it out, on
  the last, the blade looking lit). busy() now counts it.
- L pressed again halfway restarted from the other end (the blade jumping
  out full, or gone): it now turns back from the frame shown.
- Talking lit with no frames of its own dropped to the unlit pose (the
  blade gone): now lit standing, as the old engine's frame fallback has it.
- The iPhone's keyboard may send a capital L (keycode 'L'): L is now taken
  in either case (by keycode or by its letter).
- The cast check could not fail for a lighter not lighting: it now counts
  those that can light and fails unless each did, presses the key as the
  iPhone sends it (capital, then small), checks the place is redrawn while
  lighting (busy), and fails when the one played does not walk (it tries
  both ways).
- The bridge's pose numbers' compile-time check no longer warns
  (-Wenum-compare).
Tests: test_stage (-Wall -Werror, ASan/UBSan) adds turning back halfway both
ways, lit talking as lit standing, and the bridge busy while lighting up and
not after; passes. The cast check passes with a stand-in lighter (not
committed: 1 lit) and with the real cast (0 lit, 0 failed); startup test
passes. Tested on the desktop build only. Not tested on an iPhone.

## Patch 0177 — Crispy 2, drawn at Curse of Monkey Island's detail (new engine)

User (2026-10-22), with the picture of Crispy in his devil costume: "make a
Crispy, Crispy 2 or 3, whatever we're up to and use the newest generation of
SCUMM, SCUMM version 8 (v8). Make him look as close to the attached image as
possible". Drawn by an artist panel (four artists, three judges, the winner
refined, a skeptical check; then a second refinement for the check's
findings: see-through cracks, a weak back view, a plain front body, a stiff
walk; checked again: 0 holes, cleaner, likeness 7.5 of 10, v8 quality 7):
104 x 96 from the side, 72 x 96 from the front and back, 240 colours, the
side sampled from the picture, the front's face from it, the back painted
to match. The picture is not kept or read: every frame is baked into
tools/custom_characters.py as palette indices (zlib + base64), the section's
names prefixed crispy2_ (its frames checked equal to the panel's, pixel for
pixel). Costume 6, 0.3 of a person tall (as Crispy), talk colour 8 (orange);
the other five characters' data unchanged. On the desktop the cast check
plays all six where the player is, as tall as drawn, 0 failed; a shot shows
him on Monkey Island's dock beside Guybrush. Tested on the desktop build
only. Not tested on an iPhone.

## Patch 0178 — Extra 2, drawn at Curse of Monkey Island's detail (new engine)

User (2026-10-22), with the picture of Extra: "make a new Extra, Extra 2, and
use the newest generation of SCUMM, SCUMM version 8 (v8). Make him look as
close to the attached image as possible", then with a sheet of his side and
back: "Add these side and back views to Extra 2" (the panel was restarted
with it; the artists kept their front work). Drawn by an artist panel (four
artists, three judges, the winner refined, checked: likeness 8 of 10, v8
quality 7): 104 x 96 from the side, 72 x 96 from the front and back, 236
colours; the side and back from the user's sheet, the front's face from the
first picture. A second refinement for the check's findings (a stiff front
body, a pale talking tongue, a short muzzle, speckle, step 2 of the front and
back walks the same as standing) came out worse (the front a narrow
"penguin", the muzzle a beak: likeness 6) and was set aside; a merge of the
two was stopped when the user, shown the first ("Extra is almost perfect!
But he has too much white"), circled the white on his neck and asked: "take
away the white on the neck between the chin and the chest ... The chin looks
perfect. Also make the white on the chest less. He's only a tiny bit white
there." So the first version, with its front frames (all eight: standing,
walking, talking) edited: the neck's white patch and its warm brown edge
taken away, filled from the coat round it (each pixel the mean of its coat
neighbours, from the edge in, snapped to the coat's own blue-blacks); the
chest's white cut to a tiny patch (about ten pixels round its brightest
point) with a soft edge; the chin kept. The side view keeps the white blaze
from the user's side sheet. The pictures are not kept or read: every frame
is baked into tools/custom_characters.py (the section's names prefixed
extra2_, its frames checked equal to the edited module's). Costume 7, 0.3 of
a person tall (as Extra), talk colour 3 (cyan); the other six characters'
data unchanged. On the desktop the cast check plays all seven where the
player is, as tall as drawn, 0 failed; a shot shows him on Monkey Island's
dock. Known: the front and back walks' step 2 is the standing pose (three
poses in turn). Tested on the desktop build only. Not tested on an iPhone.

## Patch 0179 — Suzy 3, drawn at Curse of Monkey Island's detail (new engine)

User (2026-10-22), with a picture of Suzy with a black sling bag: "make a
Suzy 3, and use the newest generation of SCUMM, SCUMM version 8 (v8). Make
her look as close to the attached image as possible. You can't tell from the
pic but she has wider hips and a bigger butt than that. She's about 5'3" in
height." Drawn by an artist panel (four artists, three judges, the winner
refined, checked: likeness 8, v8 quality 6, the hips as asked): 104 x 200 in
every facing, 236 colours; the front sampled from the picture (the hips,
thighs and seat about a quarter wider), the side and back painted. The check
found the side's arms flat sticks, its face generic, the side and back flatter
than the front, the side seat a bubble pinched behind the knee, thin back
legs; a second refinement (the front's tones on the side and back, shaped
arms, fuller legs) was stopped when the user, shown the first sheet, said:
"Suzy 3's butt sags too much. It's perkier than that. For her eyes, keep in
mind she's Asian." A third pass from the second's work: the seat full and
round but lifted, fullest just under the waistband, tucking into the thigh at
a short fold (the back's two cheeks high and round with the pockets on them);
in profile a narrow almond eye in a smiling squint, a soft low nose bridge, a
round cheek, her tan; a clearer front walk. Checked: likeness 8, v8 quality
7.5, the seat perky, the side's eyes as asked; it noted a dark strip between
her legs on one front walk frame, which, opened to a gap, looked worse (a
ragged slit) and was kept as a shadow. The front's face is the picture's (its
eyes unchanged). The picture is not kept or read: every frame is baked into
tools/custom_characters.py (the section's names prefixed suzy3_, its frames
checked equal to the panel's). Costume 8, 5'3" (0.9 of a person), talk colour
5 (green); the other seven characters' data unchanged. The generated file
grows to 1.2 MB (her painted textures compress less). On the desktop the cast
check plays all eight where the player is, as tall as drawn, 0 failed; a shot
shows her on Monkey Island's dock between two Guybrushes, about nine tenths
of his height. Known: from the back her hips read wider than from the front.
Tested on the desktop build only. Not tested on an iPhone.

## Patch 0180 — Sith Ewok 2 and his lightsaber (new engine)

User (2026-10-22), with three sheets (the saber off; igniting with both
paws; lit, walking): "make a Sith Ewok 2, and use the newest generation of
SCUMM, SCUMM version 8 (v8). Make it look as close to the attached image as
possible. The lightsaber should be switched off by default, but there should
be an unused key that ignites it. He grabs the hilt with both hands while it
ignites, but switches to only holding it in his right hand while he walks
around with it ignited." The engine's part came first (0175, 0176: the L key,
the lighting-up frames, lit poses, a glow's added light). Drawn by an artist
panel (four artists, three judges, the winner refined, checked: likeness 8,
v8 quality 7, both paws on the hilt while it lights, the right paw only lit,
clean): 80 frames, 241 colours. Saber off (121 x 132, as the first sheet:
the deep hood with its ear bumps, the stern face and amber eyes, the cowl,
the belt and buckle, the hilt hanging at it, bare paws): standing, walking,
talking. Lighting up (181 x 240, the body where it stands off): the paws on
the hilt, raised, then the blade at a quarter, half, three quarters, full,
the cross-guard blades growing, a burst of sparks. Lit (as the third sheet):
standing (two crackles, alternating), walking and talking with it in his
right paw, red light on his robe. The blade's core and edges, its sparks and
his amber eyes show in the dark (mask 3); its red haze is added light
(mask 2). Lit frames are trimmed to what is drawn (tools/custom_characters.py
svc(trim=...), for a lit one only: the others' bytes are unchanged). The
sheets are not kept or read: every frame is baked into the generator (lzma
+ base85 in its section; the section's names prefixed sewok2_, its frames
checked equal to the panel's). Costume 9, about 0.6 of a person (as the Sith
Ewok), talk colour 2 (red). The generated file grows to 3.3 MB.
- Tests: the cast check now plays a real lighter: L (as the iPhone sends it,
  capital) lights it (the lighting-up frames while he stands, the place drawn
  meanwhile), then lit; walking lit; lit in the next place; l puts it out;
  standing as before; the others light nothing; 9 custom played, 1 lit, 0
  failed; shots of him off, lighting and lit on Monkey Island's dock beside
  Guybrush. tools/test_sandbox_engine.py now requires at least one lighter.
  Startup test passes. Known (the check's notes): from behind his lit feet
  are flattened; a soft band at the lit robe's hem; a few stray orange pixels
  on two back lighting-up frames; the stance changes from standing to the
  sheet's wide combat stance as it lights and back as he walks (as the
  sheets have it); the hilt moves from his belt to his paws between frames;
  the blade is cleaner than the sheets' crackling one. Tested on the desktop
  build only. Not tested on an iPhone (the L key there: pinch to bring up the
  keyboard).


## Patch 0181 — Story play: the original games, opened from Maniac (first step)

User (2026-10-22): "is it possible to make a story mode where all 12 games
are playable from start to finish, at the same time? Meaning you can
teleport to monkey island and play a some, then go to Indiana jones and play
some. Save, and it saves all your progress?" and later "You don't have to
hold story mode or anything to else. I want you to keep working on
everything." A read-only design pass (four agents: the start-up and chained
targets, the save slots, the iOS menus, then a design) found ScummVM runs one
engine at a time, so "at the same time" is: each game keeps its own place,
saved when it is left and loaded when it is opened again. This is its first
step.
- Maniac's Worlds menu has "Play the original games": each game with a folder
  in Documents, "Start <game>" or "Continue <game>" (it has a story save);
  one without reads "<game> (add Documents/<folder>)". A game opens in its
  own engine as ScummVM runs it (none of the mansion's additions): its own
  start, menus, controls, films and music. Maniac is saved first (slot 100,
  as for the new engine) and comes back exactly there.
- In a game, the Worlds button offers "Go to <another game>" and "Back to
  Maniac Mansion". Leaving saves the game's place to its story save (slot 99,
  "Story", an ordinary save: its own save and load menus list it, and its
  music state is kept), and it starts there next time. Leaving any other way
  (the game's own Quit, ScummVM's menu) saves it on the way out too. It is
  not saved while the game has the controls (its opening, a cutscene, a
  film) or its own menus are up: the leaving waits up to 8 seconds of the
  game's time, then asks: Leave (it starts again where it was last saved)
  or Stay. A game opened again goes on from the newer of its story save and
  its autosave (ScummVM's own, every 5 minutes and when the phone puts the
  app away), so a place left where it could not be saved is not lost.
- Each game has its own target, kept from one launch to the next
  ("scummverse-story-monkey" and so on, its saves "scummverse-story-
  monkey.s99"...), its folder looked up again at each launch (and when it is
  opened, for a folder added while the app runs), its edition found as it
  starts (common/scummverse_story.h, shared by base/main.cpp and the
  engine). The start-up rule is unchanged (the app starts only
  Maniac, or the new engine). A game that quits, or cannot start, comes back
  to Maniac.
- A game is refused, in words, when a file its story cannot go on without is
  missing (the engine would stop, and the app with it): Full Throttle's bike
  fights (its DATA folder: ROADRASH.RIP and the rest), The Curse of Monkey
  Island's lettering (its RESOURCE folder: FONT0.NUT to FONT4.NUT). Their
  places in the new engine need neither.
- Another game's own rooms 192 to 199 are its own: only the mansion reads
  them as other worlds' slots.
- Copy protection: Monkey Island 2's opening asks for the recipe from its
  code wheel (ScummVM takes any number; type one with the keyboard, a pinch
  on the iPhone), and Sam & Max's asks you to dress them as the manual
  shows; both are the games' own, as ScummVM runs them.
- Tests (desktop, null backend): tools/test_story_engine.py (new, in the data
  suite) runs the real engine with a Documents folder of the supplied games;
  the Worlds menu's requests go through the poll the story code reads. Each
  of Monkey Island, Loom, Indiana Jones and the Last Crusade, Fate of
  Atlantis, Day of the Tentacle, The Dig, The Curse of Monkey Island (with
  the fonts the user sent) and Zak McKracken: opened from Maniac (a request
  left from before dropped), started fresh, played past its opening, saved
  by Back to Maniac Mansion and left; Maniac back in the same room with the
  same kid each time. Then each opened again from its story save with every
  variable as saved (bar the two the engine itself sets on loading), going
  on to the next game directly (Go to); the last left as ScummVM's own menu
  does (Return to Launcher), saved on the way out, and opened again from
  there. Full Throttle here (only FT.LA0 and FT.LA1) is refused for its
  missing ROADRASH.RIP, as it must be. Monkey Island 2 and Sam & Max are not
  in the default run: their copy protection waits for the player.
  tools/test_startup.py (14): a saved story target cannot be started from
  the command line.
- Reviewed by two reviewers, each finding checked: fixed, a game left by its
  own Quit or ScummVM's menu was not saved (now saved on quitting, and the
  newer autosave taken when it could not be); a folder added while the app
  runs is set up when opened (it was refused as missing); the story save
  could disturb a save the game itself had waiting (now it waits for it,
  and puts the game's save settings back); the 8 seconds were wall-clock
  time (now the game's own); the test now goes through the requests'
  handling, checks the save as written, a request left from before, and a
  quit's save. Rejected: none of substance.
- Not yet (the design's next steps): Maniac Mansion's own original story
  apart from the hub; saving all the games together as one snapshot; the
  app starting in the game last played; the Talk, AI and camera buttons
  hidden in a game (they do nothing there).

## Patch 0182 — Sith Ewok 2 polished (new engine)

A second pass on the 0180 drawing, of my own initiative (the user had said
most things looked OK), each change checked against the user's sheets by a
separate checker as better with nothing worse:
- From behind, lit: his feet as tall as when the saber is off (they were
  flat slivers), the lit walk with a real stride (the raised foot's sole as
  sheet 3 shows it, the hem swinging); a stray outline under a raised foot
  gone (lit and off).
- Lit, standing: the robe's folds crisp down to the hem (a blurred band
  there before).
- Lighting up: the first frame takes the hilt from his belt with both paws
  (front, side and back), the next raises it; the belt shows no hilt after;
  his stance widens from standing into the sheet's over the first frames;
  stray orange specks on the robe from behind gone; the sleeve across his
  belly shaded with folds.
- The blade crackles more: a ragged red edge with flickering points, more
  sparks near the cross-guard; its two crackles still differ only in sparks
  and haze.
- The saber-off walk is as before (a proposed change to its third step made
  it limp, so it was left out).
- tools/custom_characters.py: his section's frames only (the colours, glow,
  shine and every other frame byte for byte the same; the frames equal the
  checked drawing's); engine/common/scummverse_custom_cast.inc regenerated.
- Tested on the desktop build only (the cast check: he lights, walks lit,
  puts it out). Not tested on an iPhone.

## Patch 0183 — The Curse of Monkey Island's verb coin (new engine)

The user sent FONT0.NUT to FONT4.NUT (kept in the ignored game-data folder,
never committed); with them The Curse starts and its controls can be taken
from the user's own copy, as Full Throttle's were (0114):
- Its coin: hand, skull and parrot over a thing, opened by a held press;
  the part under the finger lit, its verb done when let go. The thing's name
  goes on the line at the bottom of the screen, centred, as the game shows
  it (without the verb before it).
- Its chest: a right click (the two-finger tap) opens it as the game draws
  it; the things carried in a grid of cells (6 across, 4 down, laid out from
  the one thing seen at its start). No arrows: it has none.
- The export taps the plain game on its first menu, skips its films, and
  waits until the player has the pointer. Its lettering is the fonts' plain
  letters. Full Throttle's export is byte for byte the same as before.
- The new engine's panel: a coin's name on a fixed line, and a box with no
  arrows (the verb test no longer asks a coin game for arrows it has none
  of).
- The Curse's places are re-exported once at the next launch (comi-v23).
  On the phone it needs its RESOURCE folder (with FONT0..4.NUT) in
  Documents/comi.
- Tested on the desktop build only: the panel unit test (ASan/UBSan) with a
  new case for the Curse's layout; the sandbox suite; the export from the
  user's copy, its verb test (12 panels, 2 coins) and screenshots of the
  coin and the chest. Not tested on an iPhone.

## Patch 0184 — Maniac Mansion's own story; the app goes on in the story it was in

Story play's next steps (the user's "all 12 games playable start to finish",
"save, and it saves all your progress"):
- Maniac Mansion's original story is one of the games in "Play the original
  games" ("Maniac Mansion (original story)"): the same data the mansion plays
  from, with none of the mansion's additions (no roaming, doors, safety,
  other worlds, visitors, custom characters or camera). Its saves are its own
  ("Story", slot 99), apart from the mansion's; leaving it brings the mansion
  back where it was, and Go to takes it to another game's story and back.
- The app goes on where it was left: put away or stopped in a game's story
  (after it has played a few seconds), the next start opens that game again
  from its newest save (its story save or the autosave); Back to Maniac
  Mansion then brings the mansion back where it was. A game whose folder or
  needed files are gone is not opened; a game that cannot start goes back to
  the mansion. Once the mansion is playing, the next start is the mansion.
- The story menu (Worlds, in a game) has Save now: it saves where you are
  (its "Story" save) and the game goes on.
- In any story game the Talk, AI and Camera buttons, the conversation bar
  and Arrive are hidden (a chat left open shuts; the Worlds button stays, to
  leave); the camera also refuses in the engine.
- A story's target named on the command line is refused, the mansion's own
  story included, however it is spelled (only the mansion and the sandbox
  start the app).
- Fixed after an independent review: the guard's spelling (a target named in
  capitals got past it); a "Go to" refused for missing files left later
  quits unsaved; a save and an autosave in the same minute are now told
  apart by time played; the conversation bar and Arrive stayed over a story.
- Tested on the desktop build only: the startup tests (20; new: the
  mansion's story target set up from the mansion's folder without its
  additions and refused on the command line in any spelling or by its key;
  a stopped story gone on with, then the mansion; one whose folder is gone
  dropped; the mark taken even when the sandbox starts) and the story probe
  with the mansion's own story first (opened, saved, back, reopened exactly,
  game to game; every story started without the additions; then the app
  started again in the last game, where it was, Save now there, and the
  mansion after it): 9 games passed (the mansion's own story, Monkey Island,
  Loom, Indiana Jones and the Last Crusade, Fate of Atlantis, Day of the
  Tentacle, The Dig, The Curse of Monkey Island, Zak McKracken), Full
  Throttle refused here (its DATA files are missing from this copy). After
  the review's fixes, the mansion's own story, Monkey Island and Loom again,
  with the stopped-app test made stricter: the app started in Loom's story,
  Save now, the engine's own mark found on disk, an autosave, the app
  stopped at once; started again with nothing put in, it went on from that
  newer autosave (same minute: told apart by time played), Save now, then
  ScummVM's menu saved it again on the way out (passed).
  The iPhone menus and the hidden buttons are compiled for iOS only by Apple
  CI; not tested on an iPhone.

## Patch 0185 — the original games from the new engine; an imported Zak's story

- The new engine's Worlds menu has "Play the original games" too (the same
  list as the mansion's). Opening one keeps the new engine's place, plays the
  game from its newest save, and leaving it brings the mansion back where it
  was when the new engine was opened.
- On the phone, a Zak brought in with "Import Zak from this app" (kept in the
  app's own storage, not in Documents) can now be played as a story; before,
  only a Documents/zak folder counted. The app adds a drive for its own
  copies of game files, as ScummVM does for the app bundle.
- Tested on the desktop build only: the new engine's suite (all of it, with a
  new switch: the mansion -> the new engine -> Maniac's own story, left by
  ScummVM's menu and saved on the way out -> the mansion where it was), the
  startup tests (20). The imported-Zak path is iPhone-only: syntax-checked
  here with the iPhone setting on; compiled for iOS only by Apple CI; not
  tested on an iPhone.

## Patch 0186 — Story mode and Explore mode kept apart; copy protection answered

The user agreed story play should be separate from exploration ("Story mode
should be separate from exploration/open world mode") and asked to fix the
open issues:
- Two modes. Explore mode is the mansion, the other worlds and the new
  engine; Story mode is the original games, each as it was made. The Worlds
  menu switches: "Story mode (the original games)" from the mansion or the
  new engine (the mansion saves where it is, even on its kids' screen; the
  new engine its place), "Explore mode" from inside a game (saved; the
  mansion comes back where it was). The app reopens in the mode it was left
  in, and in Story mode in the game it was left in.
- Story mode's home is its list: each game found, "Continue" or "Start",
  Maniac Mansion's own story among them, and "Explore mode". Leaving a game
  ("Story list" in its Worlds menu, or its own Quit) goes back to the list,
  never to the mansion. A game whose copy lacks a file it cannot start
  without says so ("Full Throttle (needs ROADRASH.RIP)") and is not opened;
  one that plays on without its films, voices or music says that too
  ("(no films, voices and music)"). Story games show text by default.
- Monkey Island 2's recipe screen (its copy protection, which ScummVM leaves
  to the player and which takes any number) is answered by story play, so it
  starts like the others. Sam & Max's dress-up screen checks a real answer (a
  wrong one makes the game quit; pressing its button passed only sometimes in
  testing), so it is still the player's; decoding it is the next step.
- Found while testing: a Sam & Max story save made the moment Sam reaches his
  office (right after its intro is skipped) loads into a script error (room
  92, object 0) that stops the game; under investigation.
- Fixed after an independent review: a game left for the list stayed marked
  to reopen at the next start; Sam & Max's press could stay held; Story mode
  could be taken while the mansion booted or exported; folders added while
  the app runs were missing from the list; a list withdrawn could still
  appear later; and five tests that could pass with the feature broken.
- Tested on the desktop build only: the startup tests (22: Story mode's list
  first, a story chosen, one needing files not taken, Explore; going on only
  in Story mode), the story probe over 10 games (Maniac's own story, Monkey
  Island 1 and 2, Loom, Indiana Jones and the Last Crusade, Fate of
  Atlantis, Day of the Tentacle, The Dig, The Curse, Zak; Full Throttle
  refused, its DATA missing here; Monkey Island 2's recipe answered), the app
  stopped and gone on (from a newer autosave), Save now, and a Story mode run
  (the list, Story list, Maniac's own story, Explore mode, Story mode from
  the mansion through its menu's request, the list, Explore), and the new
  engine's suite (with Maniac -> new engine -> Story mode -> Explore). The
  iPhone list, menus and hidden buttons are compiled for iOS only by Apple
  CI; not tested on an iPhone.

## Patch 0187 — Sam & Max's copy protection answered; its early saves reload

Following the user's "Let's fix all these issues":
- Sam & Max's dress-up screen (its floppy copies' copy protection) is now
  answered by story play, as Monkey Island 2's is: a press wakes the
  wardrobes; the game names a page of its manual and a doll; the clothes
  that page asks for are read from the game's own table at run time (never
  copied into the project), put on, and its button pressed. Read from its
  scripts: a wrong answer gets one more chance, then the game quits; and its
  check, as compiled, only ever looks at the doll's first item, so a bare
  press is wrong on one page of ten (page 4) and right on the rest. That is
  why pressing alone passed "only sometimes" before.
- The Sam & Max save that would not reload (a script error naming room 92,
  object 0): its after-load script sets the cursor from a variable the game
  has not set yet just after its intro. ScummVM already skips that for room
  93 (its bug 14467); it is now skipped for any room.
- The story test has Sam & Max in its default list again, held to page 4
  (the page a press alone gets wrong); it requires the dolls dressed and
  left with no wrong answer.
- Tested on the desktop build only: the story test with Sam & Max (held to
  page 4, Sam's doll: dressed and right the first time; its office save,
  made just after the intro, reopened three times exactly as saved), the
  startup tests (22), the bootstrap test and the IPA stamp. Not tested on an
  iPhone.

## Patch 0188 — Sam & Max's dolls: the review's fixes

An independent review of 0187 found two real problems, both fixed:
- The press was sent as mouse events, which ScummVM halves in some render
  modes (Sam & Max offers EGA): there it would land on the clothes, not the
  button. It now sets the game's own mouse position and a click for the
  next frame, in the game's screen coordinates, as a tap ends up.
- The test could pass with the press broken: its own clicker (used for
  other games' openings) could press the button itself. It no longer clicks
  on Sam & Max's dolls, records when they were left, and is held to a doll
  as well as a page (Max by default; 0187's run had Sam).
- Also from the review: after a wrong answer (a second would end the game),
  or if the page's clothes are not all found, the screen is left to the
  player.
- Tested on the desktop build only: the Sam & Max story test (page 4,
  Max's doll: dressed and right the first time, with nothing else clicking;
  then its saves as before) and the bootstrap test; and a control run with
  the dressing switched off, which the test failed as it should (the game's
  one more chance taken, then the screen left to the player and the game
  still running). Then the whole story test over 11 games (Sam & Max
  among them, through its dolls to Sam's office; Full Throttle refused
  here, its ROADRASH.RIP missing) passed. Apple CI built the IPAs of 0187
  and 0188. Not tested on an iPhone.

## Patch 0189 — Loom's dark rooms: their holes filled

The last of the older exploration list's picture items ("holes in Loom's
dark rooms 26, 28, 31, 50", reported unfixed since 0089):
- Found by logging the exporter's hole test in those rooms: there a hole is
  covered by several tiles a frame (the dragon's hoard, the cave pool, the
  tower's doorway), the other frames being objects the same size in the
  same places. Each tile alone failed the test, the picture around it being
  dark (a night or cave room) or other tiles. Now a black tile with such
  twins counts as a hole too (not the close-up corner at the top left), and
  is filled, as before, only by a frame that lights at least half of it.
- Changed: the dragon's lair (28: the dragon on its gold), the cave pool
  (31: the water), the Elsewhere path (50: the top of its middle), the
  tower (35: its lit doorway) and Bobbin's tent (6: the hanging cloths and
  the floor); room 26 was already right. Each compared with the previous
  export by eye; the other Loom rooms are unchanged. A little of the lair
  (left of the hoard) and of the Elsewhere path's middle stays dark: every
  frame there is dark too.
- Loom's export is one version ahead (its scenes export once more on the
  phone); tools/test_world_setup.py reads the per-game versions again (its
  pattern had not matched since 0183).
- Tested on the desktop build only: the Loom export and the comparison, the
  world setup test with Loom. Not tested on an iPhone.

## Patch 0190 — Monkey Island 2: Dinky Island's jungle and the tunnels under it

From the older exploration list ("run-time doors in Monkey Island 2 and
Fate of Atlantis"). Those doors lead where the game decides as it runs, so
the door map (which lists a door's room only when the analysis can read it)
had dropped them: the jungle's exits all led to the beach, and the tunnels
under Big Whoop were cut off. Five areas of the two games were decoded from
the games' own scripts by one agent each and checked by another (private
analysis, never committed: build/foreign/dynamic/); this patch takes Monkey
Island 2's two:
- The jungle (rooms 96-98, which the game shows as 13 places): every one of
  its 18 exits now leads somewhere fixed. Where the original's own table
  says (the parrot's route: east, north, east, from the beach to the X
  clearing) it is followed; where the original rolls a random place, one of
  its possible outcomes is chosen so that exits pair by side (out on the
  left, back in on the right).
- Under the X: the tunnel junction (93, which the game shows as eight
  places) is exported as its elevator hall with the ceiling hole above and
  the back door beside the elevator; its left, right and back doors lead to
  the storage, first-aid and maintenance rooms and the elevator to the car
  (88), now exported with its gates open on the tunnel wall (it was a black
  void); the lever takes the car up to the street (89). The hole leads back
  up to the X, and the X down (the original's dynamite, left out). The two
  ends of Phatt Island's tunnel lead to each other.
- How: tools/world_maps.py takes fixed doors from the checked private
  tables (they replace the analysis's links for those doors; doors into a
  room with no exported scene are left out); the exporter can give a room
  one of its run-time looks (catalog: kWorldPresetStates, the objects'
  pictures, and kWorldPresetPlaces, where its scripts draw one elsewhere),
  writing those states in the scene. Monkey Island 2's export is one
  version ahead, so it exports again on the phone. The jungle and storage
  room menu entrances are no longer needed.
- tools/test_ai_encounters.py's stand-in for the phone's runtime (shared by
  the engine probes: the door walk among them) lacked two functions added
  in 0184 and 0186 (Story mode's), so those probes no longer linked; added.
- Tested on the desktop build only: the new export of both rooms compared
  by eye with the old; the walk through every door of every world (passes:
  1,589 doors, 69 failing within its allowance, two of them new ones: the
  car's door and the elevator's, which the same walk over just these rooms
  takes correctly, each door to its room; in the long walk the tunnels'
  rooms share the visit slots with the others). Not tested on an iPhone.

## Patch 0191 — Fate of Atlantis: the labyrinth, the rings and the travel screens

The rest of the older list's "run-time doors in Fate of Atlantis", from the
same checked private tables as 0190:
- Knossos's labyrinth and catacombs: the two template rooms (50, 51; the
  game shows them as 38 cells) are exported each as one cell, furnished by
  the game's own entry script for that cell (cell 161, five doorways; cell
  169, its gate's walk box on with a head on the shelf), with that cell's
  doors only: out to the Crete hillside, the elevator, the catacombs, the
  map room, the hideout, the gold-box rooms.
- Atlantis's rings: the overhead plans' doorways (85-88) lead where one
  game's shuffle of the outer ring puts them (the state the analysis found
  in about one game in five: the machine room, the statue room, the lava
  room in their usual places); the outer ring's chamber (92) shows its
  three doors, one leading on into the middle ring (94, its four doorways
  shown, cut to its 144 rows as the game shows it), the inner ring's
  doorway (93) too; the pit room (14) has its pit open, as after the
  digger.
- The travel screens: the Sahara (20) is exported for the first time, as
  the screen with the dig site, on camels (the desert's camel doors stay
  off until the exporter draws the camels, which are actors: the balloon is
  the way in); the sea (95) shows its islands, the way on
  from the dig site's inflated balloon; the chamber of doors (44) its open
  doorways; the dig site (67) its rope ladder; the world map (75) its dig
  site.
- The exporter can now export a v5 template room as one of its instances
  (catalog kWorldPresetInstances: VAR_ROOM the instance, its variables and
  classes set first, the game's state put back after), switch walk boxes
  for a look (kWorldPresetBoxes, the box matrix rebuilt), clear a class for
  one, and cut a room to a height. Fate of Atlantis's export is one
  version ahead. Five menu entrances are no longer needed (the desert, the
  sea, Atlantis, the pool, the labyrinth elevator): doors reach them.
- The ring's four overhead plans (85-88) are maps here (a tap on a doorway
  goes there): their walk paths are thin lines a visitor could not follow,
  so their hallways failed the door walk before too.
- Left out after testing: a second way from the middle ring into the pit
  room, which lay over the doorway to room 16 (the pit room is reached by
  the ring's left edge, its pit and the digger), and the desert's right
  edge (invented; the walker could not reach it).
- Tested on the desktop build only: the new export of every changed room
  compared by eye with the old (the Sahara new); the walk through every
  door of every world (passes: 1,634 doors, 47 failing, against 69 before
  0190; none of 0190's or 0191's new doors among them: the rest are older
  doors in rooms where the walker cannot get about, Atlantis's hillside,
  chamber and dock among them); the same walk over just the changed
  rooms, each door to its room; the bootstrap, startup and world setup
  tests. Not tested on an iPhone.

## Patch 0192 — the mansion's and Zak's own people among the wanderers

Asked for in 0102 ("the mansion's and Zak's own characters in the wanderer
pool too"):
- The original engine's wanderers now take the mansion's and Zak's people
  too (26 with both games' frames exported: Nurse Edna, Weird Ed, Dr Fred,
  Sandy, Dead Cousin Ted, both tentacles, the plant, the Purple Meteor, the
  Meteor Police; Zak, Annie, Melissa, Leslie, Lou, the King, the Caponian,
  the guards, the Guru and the rest), drawn from their exported frames like
  everyone else's, each game's people one game's share as before.
- Never in their own game's places: this engine plays the mansion and Zak's
  world with their own actors, so the mansion's people roam Zak's places and
  the other games, Zak's people the mansion and the other games (never two
  of anyone in view). Wander::Cast marks them away; setting out, doors,
  joining and the pull toward the player all keep them out of their own
  game (with nowhere else to go they stay home).
- The mansion's seven kids are not among them: they are the party played
  there, taken along to other worlds.
- A visiting one steps aside (not drawn) while their own actor is in the
  room (Nurse Edna when her actor is there) or someone there plays their
  look from the character screen (the Purple Meteor, the Meteor Police, the
  plant, Ted; Zak's people by name).
- Saved games: the cast is new, so everyone sets out afresh once (as when
  games are added).
- Hardening from the review of 0189-0191 (no defects found): a staged room
  puts the game's state back after its export too, like an instance. That
  showed one thing that had leaned on the leak: Fate of Atlantis's pit room
  (14) script reads its pit, and its things (the pit and what is by it)
  were touchable in the things file only because the room's scene, staged
  with the pit open, had left that state behind. A staged room's pictures
  are now set before its scripts run as well as after, so the same file
  comes from its own room whatever ran before. Re-exported: all 217 of
  Fate of Atlantis's and Monkey Island 2's files the same as before, byte
  for byte. The fixed door tables count an emptied scene file (a room
  whose export failed) as not exported (the door map the same).
- Tests: test_wander.cpp (away ones never in their own game: setting out,
  doors, joins, jumps, toward the player; nowhere when there is nowhere else;
  through the game's side; ASan/UBSan, TSan); test_wander_engine.py (287
  out, 26 the mansion's and Zak's, none in their own game's places at the
  start, after half an hour or ten minutes by the kitchen; the kids not out;
  Nurse Edna and Lou drawn visiting Monkey Island; the visiting Purple Meteor
  stepping aside while Dave plays it and back after; Edna stepping aside for
  her own actor). Tested on the desktop build only; not on an iPhone.

## Patch 0193 — every other-world door walkable in Maniac's own engine

The walk through every door of every world (test_world_visit) had 47 doors
failing in Maniac's own engine (Monkey Island 2, Fate of Atlantis, Loom,
Indy 3, Full Throttle, the Dig, Curse and Monkey Island). A probe tracing
the walks (private, not committed) found three causes:
- The routes: a V1 room keeps a one-byte start for each row of its
  next-box table, so in a scene with more than 16 walk boxes (other games'
  rooms, converted, often have 20 to 60) the later rows wrapped round to
  another row's numbers, and the walker went the wrong way round the room
  and gave up (Monkey Island's room 65: round six boxes and back). The
  engine now finds a converted scene's rows by number past that point
  (getNextBox; Maniac's and Zak's own rooms read as before).
- Boxes the conversion leaves a diagonal step apart (Loom's room 10) were
  not joined: the scene file already holds the game's own box connections
  (as the new engine uses), and boxes it connects directly are now joined
  too while they are still close (never to a game's dummy box, a point in a
  corner that many connect to).
- The loop guard stopped a walk the first time it came back to a spot it
  had passed, which a path round the end of one box into the next does
  once (Loom's room 32): now the second time.
- The test taps each door where no other door covers it (as a player taps
  what is shown), nearest its middle; a door wholly under others is tapped
  in its middle as before and, if it then leads elsewhere, counted apart.
- Walk test: 1,680 doors through, 0 failing (47 before); one covered
  (Loom's room 22 shows one doorway in two states, to rooms 17 and 18; 18
  is reached from 16 and 20). More than one in a hundred failing is now a
  regression (was one in twenty).
- An independent review (read only) found no engine defect; from it:
  boxes that cross like a plus sign (no corner inside the other) now count
  as touching; a box that is a single point is never joined through the
  game's table; the loop guard's one step back is forgiven again once the
  walk reaches new spots (two corners in one walk); and the test counts a
  door as covered only when a tap can land on it at all and it then leads
  through one of the doors over it (a tram stop never), else as failed.
- Tests: test_world.cpp (rooms joined by their game's table only when
  close, never a point; crossing boxes; ASan/UBSan), test_world_visit.py,
  and the engine tests that walk
  there: wander, tour, camera, lights and doors, world setup, sandbox engine;
  startup, bootstrap, package_ipa.
  Tested on the desktop build only; not on an iPhone.

## Patch 0194 — the new engine's last doors: out of Loom's dragon's lair

After 0193 the new engine's own walk through every door had 18 doors
"short" (the walker stopped and did not go through). Traced one by one,
none was a walk that failed:
- Loom's dragon's lair (28): its one way out lies wholly under the dragon,
  the gold and the straw, and Loom's distaff takes things before doors, so
  no tap found it: in the new engine the lair could only be left by the
  menu. Now a door wholly under things, with no other door here a tap
  finds leading where it does, is taken before them where it lies (the
  dragon is still chosen above the doorway). Loom's crystal room (18) has
  such a door too, but the bell's doorway leads the same way, so its
  crystal is still the thing chosen there.
- The test now taps as a player does: the engine's own reach for doors
  (four pixels, the test had two), the spot checked where the tap lands
  after the screen and back (a pixel's rounding brought one of Loom's
  things within reach); a door wholly off the picture (the second way out
  of 13 of Monkey Island's forest rooms, beside the first) counted as not
  shown; one inside something shut (the grating behind the mansion's
  bushes, two others) opened first, as a player opens it; one under things
  with another door the same way counted apart.
- An independent review (read only) found three things that today's
  files do not trigger but could: a tap now skips a thing only for the
  door the tap itself takes there, and only one that a tap would find
  without the things (not one under another door, nor inside something
  shut); the test counts a door apart as having another door the same way
  only when such a door is found, and checks a spot under a door by the
  tap's own rule; containers the test opens are shut again after each
  door, and one that cannot be shown open counts the door as not shown.
- Door test: 1,915 tried, 1,914 through, 1 elsewhere, 0 short (18 before);
  more than one in a hundred short is now a failure (test_sandbox_engine).
- The tour: its two doors not reached were in Fate of Atlantis's labyrinth
  chamber (43), nearly three screens wide, whose doors at either end were
  forty seconds' walk apart, the tour's limit for a walk to a door: that
  limit now grows with how many screens wide the place is (0 not reached,
  769 stops).
- Tests: test_sandbox_engine.py (all of it). Tested on the desktop build
  only; not on an iPhone.

## Patch 0195 — the mansion's main power (new engine; step 5)

From 0141's "not yet": the original's fuse box and breakers.
- In the new engine, the circuit breakers in the basement (in the fuse
  box, opened first) turned off make the house dark where the mansion's
  own room scripts leave it dark with the main power off: 27 of its places
  (the basement, the halls, the kitchen, the bedrooms and the rest
  indoors; outside, the garage, the lab's rooms and others stay lit). A
  lamp turned on there stays dark without the power; the flashlight still
  lights its window. Turned on again, every place is lit as before (those
  whose own lights were turned off stay dark). Kept with the rest of the
  mansion's state.
- Which places, from the game itself: the export runs the breakers' own
  turn-off script from the game's start, then arrives in each place as a
  kid does (its entry scripts run) with the power on and with it off, and
  lists those lit with it on and dark with it off (a probe of every room
  1..52 agreed). The mansion's things file is "SVO5": "SVO4" with the main
  power (room, object, its picture off) and those places after. The
  mansion is exported once more (maniac-v30); the other games are not.
- An independent review (read only) found nothing wrong with this data;
  from it: the export writes the main power only when the breakers' own
  script turned them off and some place is dark then, and only where the
  lights are a variable it keeps (not the C64's), all of the game's state
  kept for the arrivals with it off; a file whose main power is none of
  its things, or starts in its picture off, is read with no main power (the
  house is never dark from the start); the check turns a lamp off and on
  (on is then the lamp's own answer) and expects the basement as the list
  has it.
- Tests: test_panel.cpp ("SVO5" read whole or not at all, by game and
  place, a nonsense power dropped; its documented -Wshadow build works again: 0171's own block had
  names shadowing others); test_sandbox_engine.py (the verbs check opens
  the fuse box, turns the breakers off as a player does: every place of
  the list dark on going there, the others lit, a lamp there dark still;
  on again, all lit; the mansion left as found). Re-exported: of the
  mansion's files only the things file differs, by its new end. Tested on
  the desktop build only; not on an iPhone.

## Patch 0196 — local WiFi play in the other worlds

From the PR's known remaining list: "players are not relayed in other
worlds". Each device keeps the other worlds' places in slot rooms of its
own (192..199, filled as places are visited), so a slot number meant
nothing on another device and those rooms were not sent at all: a friend
in Monkey Island vanished from the mansion and was never seen there.
- Now the place is sent (its game and that game's room), and the device
  receiving it puts the character in its own slot for that place (the one
  it is already in, else a free slot), only where that place's scene is
  installed. Both see each other there, walking and talking as in the
  mansion.
- Somewhere a device can't show (a place not installed there): the
  character is away from every place on that device (not seen) and still
  its player's, so nobody there can play it, take it along or chat with
  it. A place found missing is not looked up again until the player moves.
- A friend leaving (or the WiFi dropping) while in another world's place:
  their character goes home to the mansion. Another world's slot is never
  kept by a character nobody plays (before, enough of them used up all
  eight and no new place could open). Characters left by this device's
  own player in another world's place go home too, a while after the
  player has gone (a save loaded with one there as well).
- Devices of different builds do not join (the build identity is 79 now).
- Not yet: someone playing a look from the character screen is seen as the
  cast member they control; riding the tram, van or plane together on two
  devices.
- An independent review found the two problems above in the first
  version (a character not kept for its player in a place not installed;
  released characters stuck in slots); both fixed before commit.
- Positions in another world assume both devices exported the same
  edition of that game (as the build identity assumes the same build).
- Tests: test_net.cpp (a place round trips; rooms between the mansion's
  and those refused when sent and when received; ASan/UBSan, TSan);
  test_net_engine.py (over loopback: a room and a place not shown here,
  away and still the player's; the remote in this device's own slot for
  Monkey Island's dock, the local player gone there sent as the place,
  back to the mansion; released from the dock, home; one left there, home
  after a while). One process on one machine: not two devices, not an
  iPhone network test. The full data suite passed at 0195 (44/44, Story
  mode too).


## Patch 0197 — WiFi play: friends see the look you play

0196 left this open: someone playing a look from the character screen
(Guybrush, Dead Cousin Ted...) was seen on the other devices as the cast
member they control.
- Each player's avatar now carries the look played. Each device shows it
  where it has it (its own catalog, and that game's characters exported
  there); one it hasn't (a custom character, played only in the new
  engine; a game not set up there; one of Zak's people where Zak's files
  aren't there) shows the cast member itself. Shown quietly: no "You are
  playing..." notice, nor a Zak files notice, on someone else's device.
  A burst of look changes is tried once (at most every quarter second).
- Saves keep the characters' own looks, never a friend's: the look is
  taken off for the save and put back after it (a friend's character
  walking then goes on walking: a costume change stops a walk). A save
  loaded during a WiFi game: the friend's look goes back on; loaded as
  the character a friend plays, it is the local player's again (the
  friend's frames ignored, as before). When the friend leaves, the
  character gets back the look it had before they came. (Still as before:
  after a load, friends' characters stand where the save has them until
  their players move.)
- WiFi events not yet handled when a game ends (or another starts) are
  dropped, so none reaches the next game.
- Devices of different builds do not join: protocol 2 (the avatar frame
  is two words longer), build identity 80.
- An independent review found the save, load and Zak files problems
  above in the first version; fixed before commit.
- Tests: test_net.cpp (the look round trips in 32 bits; none above the
  limit sent or received; relayed from one client through the host to
  another; ASan/UBSan, TSan); test_net_engine.py over loopback (Zak
  playing the Meteor Police before his player comes, kept for him; a
  Maniac look, Dead Cousin Ted, shown without a notice, and a Monkey
  Island look where exported (it was here); Crispy, not here, as Zak
  himself; Zak himself again; costumes checked; the local player's look
  sent; a real save while Zak walks: it holds his own look, he walks on;
  loading puts the friend's look back; on leaving, the Meteor Police
  again). One process on one machine: not two devices, not an iPhone
  network test. Not tested: a device without Zak's files.

## Patch 0198 — the new engine: flights seen from the cabin, the van from its cockpit

Step 5 of the new engine (rides), from its "not yet" list: followers did
not sit in the plane's seats or appear in the van's cockpit as Maniac's
own engine shows them; the one played simply vanished for the trip.
- Zak's plane cabin and the Shuttle Bug's cockpit are now exported with
  Zak's places (his export is redone once). They are not places: not in
  the menus, the tour or the checks of every place, never where the game
  resumes (a flight closed midway resumes at the stop it left from).
- A flight: once boarded, the cabin. The one played sits in the seat Zak
  takes in the game, those following in the empty seat behind, then in
  the painted passengers' seats (each given the empty seat's back over its
  passenger); more than six aboard, the rest unseen. Everyone is seen from
  the side, sitting (their seated pose where they have one, as Fate of
  Atlantis' camel does, else as they stand), heads where the painted
  passengers' are; anyone too big for that (the camel) is made smaller
  till they fit. Each seat's front is drawn over them, with the dark under
  the cushion as under a painted passenger (as in Maniac's own engine).
  Nobody gets up, nor for a selfie; ten seconds later, the gate where it
  lands.
- The van: once it lifts off, its cockpit, everyone at the controls unseen,
  then the site where it lands.
- While aboard: a tour begun goes home to the stop the ride left from; a
  character chosen goes where they live (the ride is given up); the chat
  asks no one along nor to stay; the Worlds menu's Board the Shuttle Bug
  does nothing; a custom character can't be chosen (they are played where
  the player is, and the cabin is no place).
- An independent review found, in the first version: the seated poses never
  shown (the stage took only standing, walking and talking poses), short
  people in the painted passengers' seats hidden behind the seat's back,
  heads not lined up for seats off screen, a tour begun aboard (or a
  failed choice of character) going back into the cabin, a selfie undoing
  the seating. All fixed before commit; the check now covers them.
- Still: a big one's legs can show beside the seat's front (the front is
  only as wide as a seat); a seated pose's part over the seat's front (a
  leg over the armrest, in Maniac's own engine) is not drawn.
- Tests: test_stage.cpp (a piece of the place's picture drawn over whoever
  sits behind it, by the row asked; someone seated exactly where asked;
  made smaller; ASan/UBSan); test_sandbox_engine.py (all 9 flights seen
  from the cabin; on the first five following, the camel among them in its
  seated pose, everyone in a seat of their own with their head in line and
  seen (drawn, not covered), a selfie aboard keeping them seated, nobody
  getting up; a tour begun aboard home at the stop; the 3 van flights from
  the cockpit; the tour 769 stops without the two insides; the whole
  sandbox check passed). Pictures looked at on the desktop (cabin.png,
  cockpit.png). Not tested on an iPhone. Seated poses exist only for the
  characters that had them for Maniac's own engine; the others sit as
  they stand, partly hidden by the seat's front.

## Patch 0199 — the new engine's plane: the big ones too big for their seats again

User (2026-10-23), on 0198's cabin, where anyone too tall was made smaller
till they fit: "The camel is supposed to look too big for the seat."
- Everyone aboard now sits as Maniac's own engine seats them (the same
  cabin, the same rows and numbers): the big ones it lists (Fate of
  Atlantis' camel, The Dig's Creator and nest monster, Sam & Max's dragon,
  Monkey Island's three-headed monkey) crammed in from the overhead bins
  down, part of them below the seat's front, at least as wide as the seat,
  hilariously oversized as the user asked for Maniac's own; anyone else no
  taller than a seated teenager nor wider than the seat, sunk to the
  cushion (the small ones) or to their waist.
- The stage can now make someone taller and wider by different amounts.
- Tests: test_stage.cpp (fitted taller and wider; ASan/UBSan);
  test_sandbox_engine.py (the camel crammed from the bins' row, as tall as
  Maniac's own engine makes it; the others sitting in their seats; the
  whole sandbox check passed). A picture of the cabin with the camel was
  looked at on the desktop. Not tested on an iPhone.


## Patch 0200 — Sith Ewok 3, Crispy 2 pees, Suzy 4

User (2026-10-23): a new Sith Ewok whose lightsaber comes to his paw by the
Force (as in the video they sent), who swings it and shoots force lightning,
and who answers anyone who mocks him; Crispy 2 lifting his leg to pee at P,
the puddle drying to a stain; a Suzy 4 looking straight ahead.
- Sith Ewok 3 (a new custom character; Sith Ewok 2 unchanged): Sith Ewok 2
  with moves drawn from the side by an artist panel. Played: L once (after a
  third of a second without a second L) a force grab (his paw out, the hilt
  flying off his belt into it, both paws, the blade out), or with it lit,
  put away by hand; L twice a swing right then left with glowing trails
  (not lit: just taken up); F blue-white force lightning for a second and a
  half, from both paws, or the free one with it lit. Walking, a key stops
  him first (at the first L). Not played (left in a place by playing
  another custom character), now and then (every three to four minutes,
  only standing near the one played, not following or talking) a show: the
  saber taken up, swung once or twice, put away; or lightning into the air.
  After a move, half the time, whoever is nearest heckles him and he
  answers back (now and then in angry Ewokese); text only, no one else
  moves. With the iPhone's model in use the lines are its own, in each
  one's personality (his the user's approved one); without it, while a
  chat is open, or when it is slow (four seconds), written lines. A heckle
  waits for anyone else's line to end, and is let go if they talk on.
- Crispy 2: P lifts his far hind leg (mirrored facing left, so always the
  far one) for three seconds, from the side; walking, he stops first. A
  small puddle where the stream lands, spreading while he pees, drying over
  twenty seconds to a stain; each place keeps its stains (twelve at most,
  the oldest let go), saved with the sandbox's state (SVS3) and so kept
  after quitting. Not played, now and then (every two to four minutes) he
  walks to a door or thing nearby and does the same.
- Suzy 4 (a new custom character; Suzy 3 unchanged): Suzy 3 facing the
  viewer squarely and looking straight ahead, her smile as the user called
  perfect, the chin and neck as the user corrected them, by an artist panel
  from Suzy 3 and her photo (not kept).
- Custom characters left in a place (another custom one played) stay only
  until the place changes; they do not roam as the wanderers do.
- Two independent reviews found, in the first versions: a move or a pee
  turned to the other side by a talker faced mid-move (the puddle left
  under his head), a lit Sith Ewok 3 arriving in a new place turned to the
  right, the first L not stopping a walk at once (a door gone through
  meanwhile), heckles said over others' lines, a walk's sentence left
  shown, a pee cut short still spreading a full puddle, the waits for a
  show or a pee on his own running down while he was played (then at once
  once left), a stain not saved at once, a dog peeing mid-conversation
  after his walk, a fresh puddle shown dry on coming back, and the
  generator not making the include it claims to. All fixed before commit,
  each with a check.
- Tests: test_stage.cpp (the moves and the leg lifted from the side, kept
  to the side last faced, not turned mid-move; art points; marks spreading,
  drying, cut short, under everyone, not in the dark, the oldest let go;
  ASan/UBSan); test_talk_runtime.py (the model's remark job, refused during
  a conversation and while one is out; ASan, TSan); test_sandbox_engine.py
  (a new moves check: the keys, walks stopped, heckles written, the
  stand-in model's and slow, waiting for others, shows near and not far or
  walking; Crispy 2's pee both ways, stains back again, saved and read
  back, at most twelve, on his own, cut short, entered again; 11 custom
  characters on the character screen; the whole sandbox check passed);
  test_custom_characters.py (new: the include is what the generator
  writes); startup, bootstrap, package_ipa. Pictures of each looked at on
  the desktop. The model's own heckles were tested only with a stand-in on
  the desktop (no model weights here). Not tested on an iPhone.

## Patch 0201 — Crispy 2's stream where the user showed it; Crispy 2, Sith Ewok 3 and Suzy 4 roam

User (2026-10-23), with a picture of the first round's frame: "The pee
should come out like this from that direction/location"; and "Make them
roam the worlds like the other characters. Suzy too", then "I want the
newest suzy to roam. Also Extra".
- Crispy 2's stream now comes from under his belly and slants down to the
  floor between his legs, as in the picture, in the shipped frames' gold
  with a dark edge where it meets nothing (seen on any floor); his raised
  leg as shipped. The puddle lands there (the generator's mark: 15 art
  pixels behind his feet).
- Crispy 2, Sith Ewok 3, Suzy 4 (the newest Suzy) and Extra 2 (the newest
  Extra) roam the new engine's places with everyone else
  (kWorldCustomRoamers; the two dogs small, never part of a crowd): met
  anywhere, coming in through doors, asked along, talked with; Sith Ewok 3
  shows off and Crispy 2 pees on his own near the one played, as before.
  Not in Maniac's own engine (it cannot draw them). The other custom
  characters still appear only where the player is.
- Tests: test_sandbox_engine.py (the character screen's check: the four
  roaming, one sent here shown once, Crispy not roaming; the moves check
  with the new stream; the whole sandbox check passed); test_startup.py (a
  made-up place now shows the four roamers too); test_custom_characters.py;
  bootstrap, package_ipa. The new stream looked at on the desktop. Not
  tested on an iPhone.

## Patch 0202 — Gameplay fixes from a bug hunt across the new engine

User (2026-10-23): "Can you add more agents to this to get more done and
faster". Eight hunters read the new engine area by area (doors and travel,
verbs, chat and followers, rides, the custom characters, wanderers, the
mansion's moments, keeping progress and the camera); each finding was
checked by a test that fails without its fix where one could be written.
Fixed:
- Doors and travel. A place its game leaves only by a script (71 door
  arrivals over 17 places: Monkey Island, Monkey Island 2, Indy 3's floor
  plans, Atlantis' map room, Full Throttle, The Dig, Curse) has a way back:
  an arrow drawn at the place's left (a white triangle on a darkened
  square, mid-height), a tap on it back the way they came, told so on
  arrival, kept between launches (let go once elsewhere); other taps, at
  the edges too, walk as before. Monkey Island's and Indy 3's switched
  doors (shown open or shut): gone through open, the door back open too
  (24 pairs); two Indy 3 doors its game only walks through are doors
  always. Two ways out drawn as one (Loom room 22): the one whose walk-to
  point is nearer the tap. An arrival door's point off every box no longer
  lands on a lone box cut off from the floor.
- People. Everyone is placed, and walks about, where the picture is (not
  beside, below or at the very top of it) and in the one played's part of
  the place (116 scenes put someone off the picture before; now 0 of the
  298 people placed over all 779 places; the one played put in another
  part afterwards, as a launch, a tour's end or a switch does, the others
  go with them). Curse of Monkey Island's people
  are no longer drawn too small against the 320-wide games' (the height
  limit 4 -> 8). The Purple Meteor counts as small. Playing someone of the
  game's own who is here keeps the one played before where they stood; a
  custom character left beside who does not roam stays through the next
  switch here.
- Rides. Those following ride out of sight with the one played on Zak's
  bus, the Mars tram and The Dig's tram (not left at the stop walking
  about, not shown at the far station before the car). The Shuttle Bug is
  not boarded on the way on another ride (the player was left invisible);
  parked where is no longer installed, it is back at its own landing site.
  After a failed ride, a tour stopped or a choice refused, those following
  are put beside the one played again.
- Verbs. A verb chosen on the way to a door or a thing no longer drops
  the walk's goal (the kid stopped at the door); the flashlight left on
  stays on after a launch. More carried than a box's cells (Sam & Max's,
  The Dig's, the Curse's chest): its last cell turns the page (a white
  arrow; past the last page, the first again). Monkey Island 2's and Day of
  the Tentacle's panels draw their arrows (in the sentence's colour) where
  there is more.
- Chat (iPhone only). The name chips are rebuilt when who is here changes,
  not only how many (a door to as many others showed the last place's);
  with a hardware keyboard, the game's keys come back once the message
  field lets go (L, F and P did nothing until a pinch).
- Keeping progress. A save whose place or character has gone (exported
  again) keeps what was carried, changed and stained (it was wiped); kept
  while touring (where the tour began, with a stain or a thing taken while
  paused); Story mode chosen during a tour saves where it began; kept when
  iOS puts the app in the background.
- Custom characters. A pee cut short by the place changing leaves a puddle
  as big as it got (none before the leg is up); a heckle or Sith Ewok 3's
  answer waits for the line being said, his own too.
- The mansion's padlocked door (room 4): probed in the original (new
  tools/test_mansion_locks.py, in the data suite), the door stays locked
  until both its padlocks are unlocked with the key from the pit, the
  second unlocking it; then Open opens it. The things file has each
  padlock alone, so the door never opened; kManiacPadlocks now opens and
  shuts it once both show unlocked, and its doorway leads to room 31.
- Not fixed yet (found, real): the mansion's wall safe (room 9) cannot be
  opened by a player (its combination is not modelled); two garage things
  (room 16) cannot be picked up
  (their exported pictures are identical); a thing carried whose own place
  is no longer installed is let go on reading the save.
- An independent review of the first draft found the edge taking every
  tap near it (now the arrow), the others left behind when the one played
  is moved after entering, followers left hidden after a failed tram
  arrival, the way back kept after leaving and written during tours, a
  Loom note shown as the sentence, the rescue from a lone box skipped
  (it counted the door come in by), and a walk-only door back given its
  second picture: all fixed.
- Tests: test_stage.cpp (spots in the picture, with room, in a group;
  doors drawn as one); test_panel.cpp (a box's pages; picture panels'
  arrows); test_sandbox_engine.py (every place's people in the
  picture beside the one played, and with them when they are moved; every
  door, the arrow back from each place with no way on (drawn, a tap at the
  other edge a walk), the switched doors back open; a verb chosen on the way to
  a door; the padlocked door opened as a player does it; the flashlight
  kept on; the rides with someone following, the
  van not boarded on the way, called home; switching here; a save with its
  place gone, kept when paused; the tour's save and Story mode; the pee cut
  short by a place change; heckles waiting for his own line). The chat's
  two fixes are iPhone code, not compiled here. Not tested on an iPhone.

## Patch 0203 — things carried kept when their place is gone; the garage's things taken

Two more from the first bug hunt's list.
- A thing carried whose own place is no longer installed (a game taken
  away or exported again) was let go on reading the save. It is kept
  (_carriedAway: saved again with the rest, not shown) for when the place
  is back.
- The mansion's garage (room 16): the tools in the trunk and the water
  faucet handle, which its own script gives to the kid, were refused
  ("I can't pick that up.") because their exported pictures are the same
  with and without them (the garage's export has no picture of its own for
  any of its things). They are taken as the game gives them; the place
  looks as it did. (0162 refused such things so a taken thing would not
  stay drawn; for these two, needed for the mansion's puzzles, taking them
  matters more.)
- The wall safe (room 9), probed in the original: Open or Use takes the
  kid to a keypad (room 43, twelve keys); the combination is a clue found
  elsewhere. Not modelled yet.
- Tests: test_sandbox_engine.py's verbs check (a thing carried from a
  place gone kept through a save and a load; the mansion's things as their
  scripts answer, the garage's two taken: 849 records, 0 failed), the cast
  check, test_startup, bootstrap. Not tested on an iPhone.

## Patch 0204 — ways back from dead ends of any depth; small state fixes in the new engine

From the second bug hunt (a second pass over the new engine).
- The arrow back (0202) was drawn only in a place with no door at all. A
  place whose doors lead only further in, never back to where the player
  came from, left them stuck there. Now the arrow is drawn wherever the
  game's doors (installed ones, those it keeps shut too) cannot lead back
  to the place come from, nor to a ride, a tram stop or the parked van:
  reaches(), a search over the game's door map. Deeper in, the arrow still
  goes back through the door first come through. Leaving the region (a
  ride, another game) lets it go. The message is now "No way back from
  here".
- A tour begun in such a place keeps its way back: the tour's own moves
  no longer drop it or its saved copy, and the tour's end home brings the
  arrow back. If the way back cannot be shown (its place gone), the arrow
  goes and the player stays where they stood, told so.
- A long press while a door walk was starting cleared the door but not
  the walk's goal or a door seen opening.
- Play on a paused tour lets go of a sentence half made while paused.
- The insides of rides are not places among the wanderers (place() is 0
  there): nobody is sent to a plane's cabin to stay.
- Leaving mid-pee (Back, Story mode, the app closing) saves the puddle as
  big as it got, not full-size.
- A message told at the place before is gone on entering the next.
- "Fly the Shuttle Bug" during a tour ends the tour only where the van is;
  elsewhere the tour goes on with the van's whereabouts told.
- The tour's speed is remembered (scummverse_tour_speed, as the mansion's
  tour).
- Tests: the doors check (every dead-end arrival back by the arrow, every
  other one from a place further in first; a tap at the other edge may go
  through a door there, a walk); the tour check (a tour begun past a door
  with no way back, the arrow back after; a half sentence let go on Play;
  the van asked for elsewhere, the tour on); the suite's floors raised
  nearer what the data gives (the mansion's things, pairs, the main power,
  the chat in every game, no door leading elsewhere).

## Patch 0205 — iPhone: the keyboard, the tour's label, the screen kept awake

From the second bug hunt (the iPhone's own controls). Not built here: the
iPhone build (CI) compiles it; not tested on an iPhone yet.
- The chat hidden (turned to landscape with a message half typed and the
  chat not opened) lets the keyboard go; it no longer stays over the game
  with no field to see.
- The tour's label and bar stay in the game's half of the screen, as the
  picture is laid out with the chat open or not, on either side: never over
  the chat or the toolbar.
- The tour no longer puts its label and bar on top five times a second
  (each reorder laid the view out again); only when something else is.
- After a tour the screen stays awake while a game runs, as it does
  without a tour (it was let sleep).
- The on-phone model is loaded again only on coming back from the
  background, which unloaded it; Control Center, a banner or the Photos
  prompt no longer reload it and end the conversation.
- The Worlds menu reads Story mode or Explore mode from a flag the game's
  thread sets, not from the settings file the game may be writing.
- With a hardware keyboard, the game takes its keys back only when no other
  field (the tour's "Go to stop", the WiFi address) is typing and nothing is
  shown over the game.
- One finding left: a menu step said to run only after a dismissal; not
  shown wrong by the code, so left as it is.

## Patch 0206 — the chat: whom a chip talks to, where a sentence ends, what bubbles can show

From the second bug hunt (conversations).
- In Everyone mode a person's chip starts a talk with them alone (it
  added or dropped them from a group of everyone). A group down to one is a
  talk with that one: their chip shown chosen, Follow offered.
- A reply is cut at the end of its first sentence, not at "Dr.", "3.5",
  "...", "U.S." or "Wait... what"; while a reply is still arriving, a
  sentence counts only once what follows shows it ended.
- Maniac's and Zak's speech font draws some characters as other signs
  (=, \, _, |, ~, `, %): those are put as what they mean before a line is
  drawn; the transcript keeps them as typed.
- A character's last line, which a reply avoids repeating, is kept with
  who said it: another place's guests, renumbered wanderers and new parts
  that take the same number no longer get it.
- Someone played as another game's character speaks that character's
  classic lines.
- With the one replying taken out of a group, the next answers at once.
- Zak's residents' shared part is not offered Follow (the game refuses it).
- A message with nothing a bubble can show says so and starts nothing.
- Tests: test_text, test_scene_talk, test_talk_provider (ASan/UBSan, TSan)
  through test_talk_runtime.py; each fix undone one at a time is caught. The
  real model's replies are not run here; the iPhone's chat bar is not built
  here (CI builds it).

## Patch 0207 — the new engine's controls: Loom's notes, people in front, coins, What is

From the second bug hunt (the games' own controls in the new engine).
- Loom: a note played long after the last (2.5 seconds) begins a draft
  again, and a tap on the scene lets the notes go. One stray note no longer
  leaves every later draft a note out until the next place.
- Someone standing in front of a thing or a door: a verb on them is on
  them, not on what is behind. Looking names them; talking (The Dig's tap
  too) walks up beside them, who answer; the rest does nothing. Taps find
  them by a pixel of theirs, not their rectangle (giving too). A walk's tap
  goes where it went before.
- Full Throttle's and the Curse's coins: a press on someone names the coin
  for them. Pushed down to stay on screen, a coin may open with a part under
  the finger: nothing is lit or done until the finger moves.
- The mansion's two garage things (0203), carried into another game, were
  drawn as nothing (their two pictures are the same): drawn whole.
- When a walk ends (a pair done, a door not reached, a walk halted), the
  sentence line shows the verb chosen on the way, as it is still lit, not
  "Walk to".
- What is (the mansion, Zak, Indy 3): names a thing where it is, without
  walking there.
- Tests: test_panel (a thing whose pictures are the same drawn whole), the
  verbs check (a coin let go unmoved, nothing done; a part lit only once
  moved; a draft after a stray note spun; someone in front looked at).

## Patch 0208 — the mansion's engine: playing someone in another world, followers left there, rides

From the second bug hunt (travel in Maniac's own engine, the classic one).
- Someone standing in another game's place (followers brought to Monkey
  Island, say) can be played from the character screen: the place is
  mounted first and gone to as the Worlds menu goes (it did nothing).
- Followers of someone nobody plays any more, left in another game's
  place, go home with them (to the airport, 53) instead of staying there for
  good and keeping a world slot taken.
- No switching while flying the Shuttle Bug (nobody would land it): the
  character screen says "Let's finish this van ride first.", as for the bus.
- "Return to Maniac Mansion" leaves a room whose light was turned off dark
  (it lit it); Zak's places are lit as before.
- The Shuttle Bug launched at Mars no longer takes people aboard the Mars
  tram (its station is the van's landing site).
- Nobody roams, and the tour does not climb, down the pool's ladder while
  the pool is full (the game keeps it untouchable till drained); the tour
  goes to the pit's stop directly then.
- The Dig's tram: the player's followers still on their way to the ledge
  when the doors close ride along, hidden, instead of standing at the far
  station before the car comes.
- Tapping the Mars tram while it runs says where it is going.
- Arrive from a flight takes only those still aboard, not a WiFi friend's
  character or someone who left the cabin.
- Tests: the data suite's roaming, airport, flights, flight join,
  companions, companion presence, seating, Zak cast, portraits, Mars, Dig
  tram, van, appearance, expansion, tram, world visit, tour, lights and
  doors, pool valve (19 of 19), test_startup. No test switches to someone in
  another world yet (that path read and compiled, not run). Not tested on
  an iPhone.

## Patch 0209 — WiFi play: lost links noticed, a taken character refused, places after a load

From the second bug hunt (local WiFi play).
- A quiet link sends a ping every 3 seconds; one silent for 15 seconds is
  gone (the host tells the others; a client says "The host stopped
  answering."). The protocol is 3: devices of the build before and after
  refuse each other with "The host runs a different game version."
  A device that stops for 15 seconds (the ScummVM menu or the app in the
  background) is dropped and must join again.
- A device asking for a character someone else controls is refused and
  closed; the character it had is let go for everyone.
- After a load each friend stands where they really are (put there, not
  walked), not following or riding as the save had them.
- Lines wait their turn (the latest one each, up to 5 seconds) instead of
  being dropped while another shows.
- A broken listener is opened again on the same port, else hosting stops
  with the reason told.
- A join while every place is still held (a leaver removed later in the
  same moment) is refused as full; closing the game always says WiFi play
  is off.
- Tests: test_net (ASan/UBSan, TSan: ping codec, an old protocol refused,
  a taken character refused and closed, a join while full, a broken
  listener reopened, liveness on a moved clock), the WiFi engine probe
  (tools/probes/net.inc: a taken character refused, lines queued, places
  and companions after a load), flights, companions, seating, startup.
  Not run on two devices or an iPhone.

## Patch 0210 — the stage: the person in front, no one on the side bars, a lit saber's crackle

From the second bug hunt (the new engine's stage).
- A tap on people finds the one drawn in front there, in the order they
  are drawn (Scene::actorAt; a prop in front, the van, takes the tap); the
  chat's pick does the same, by a pixel of theirs, not their rectangle.
  0207's pixel test counted only some of the masks that are drawn solid;
  it now counts them all, as drawing does.
- People and props are drawn only within the place: none on the bars
  beside or above a narrower or shorter place (a kid at a left exit was
  drawn half on the bar); taps find them only there too.
- A lit saber standing still crackles (its two lit frames in turn): the
  stage counts as busy while someone is lit, so the screen is drawn again.
- A walk box that is a single point off the picture (Atlantis 75's at
  -1,-1, linked by the game's table) is no box: a tap no longer walks the
  player off the picture's corner.
- Left for later (a fix agent is on it): walks that take a long way round
  or start backwards (the box search ignores distance), and boxes the game
  joins only by its table crossed through what is not floor.
- Tests: test_stage (the front one found under a point, none on the bars
  beside a narrower place, the point box dropped; a lit one busy), the
  moves and talk checks, the full sandbox suite.

## Patch 0211 — Story mode: progress kept when the phone puts the app away

From the second bug hunt (Story mode).
- Put away (the home screen, a call), a story's autosave was only asked
  for: written on the next frame, which never came while the app was
  suspended, so a story stopped by iOS in the background went on from an
  older save. An autosave asked for while the game is held still (no save
  or load pending, no script running, saving allowed) is now written at
  once (ScummEngine::scummverseSaveNow), as the main loop writes one.
- The story's own save runs a v6 game's scripts before and after it, as
  every other save does (Sam & Max keeps its cursor so; the cause of
  0186's "room 92, object 0" error, which 0187 only silenced; that guard
  stays for older saves). The Curse's save gets its own picture and its
  "game loaded" cleared, as its own saves do.
- The game's own menu (F5 in Maniac, Zak, Indy 3 and Loom; F1 or F5 in
  The Curse), where it cannot be saved and where its own Quit is: the story
  is saved quietly as the key opens it, so quitting there goes on from
  there. A menu reached another way is not saved first (nothing is
  overwritten on quitting there).
- Which save a story goes on from (its story save or its autosave): each
  is numbered as it is written (scummverse_story_order0/99 in its target),
  so a load from the game's own menu, or the clock changing, no longer
  makes the older one win; saves from before go by the old rule.
- Left as it is: The Day of the Tentacle's computer still cannot start
  Maniac's own story (doing it safely needs Tentacle's place kept partway
  through its computer script; planned, not done).
- Tests: test_story_engine.py (every game folder: opened, saved, back,
  reopened exactly as saved, quit-saved, the app stopped and gone on; its
  resume run now asks for the autosave with the game held still and fails
  if a frame was needed to write it, the autosave winning by its number),
  test_startup. The save as the game's menu opens is compiled and read, not
  run by a test. Not tested on an iPhone (the suspend itself is iOS's).

## Patch 0212 — the new engine's rides: the van off the doors, everyone seen in the cabin

From the second bug hunt (rides and seats in the new engine).
- The Shuttle Bug parked beside where the player landed could stand over
  a door (at 10 of its 46 sites a door was all but covered: the Ball of
  Twine's museum door, the Carnival's, Puerto Pollo's, Mount Rushmore's...),
  and a tap there walked to the van. It now stands at the nearest spot
  along the place covering the least of any door or ride's boarding place.
- In the plane's cabin the camera was on the one played's seat, and the
  4th and 5th followers sat off screen all flight. It is on everyone
  seated; when they are more than the screen shows, it pans across them,
  there and back in a flight's ten seconds.
- Asked along or told to stay in the chat while riding out of sight (The
  Dig's tram arriving, its doors not yet open), someone stayed hidden at the
  far station; the chat's Follow and Stay now wait until the ride is over,
  as they already did aboard.
  (Where no spot along the place leaves every door's middle clear, as in
  the 320-wide places the van nearly fills, it is drawn smaller, down to
  half.)
- Tests: the rides check (each of 41 van sites installed: no door's or
  boarding place's middle under the van; a flight with five following:
  everyone seated seen whole during it), the full sandbox suite. Not tested
  on an iPhone.

## Patch 0213 — the mansion's engine: the tour's saves, its way back and its end; wanderers out of the flying van

From the second bug hunt (the classic engine's wanderers, tour and camera).
- Wanderers from other games could be shown inside the flying Shuttle Bug
  (the van in flight, 221, where everyone aboard is hidden): it is no place
  of theirs (wanderZakRoom refuses a place that is the cockpit, 81). One
  there from an older save moves on at its next turn.
- No saving during the mansion's tour ("Not during the tour. Stop the tour
  to save."): a save mid-tour kept the room the tour was at and lost where
  it began. ScummVM's autosave tries again later. On the iPhone the
  background autosave is skipped mid-tour too, so an app iOS stops mid-tour
  starts the mansion afresh, as after a force-quit.
- The tour keeps the kid's way back to the mansion (it passed through the
  gate approach, 52, and left that as the way back); it is put back when
  the tour ends.
- At the tour's natural end the guide goes home (where it began, at the
  spot they stood, in another world or Zak's too), and the next tour
  starts at stop 1 (it stayed at the last stop, and "Start at stop N" ended
  at once).
- A selfie aboard the plane leaves those seated in their seats as they
  sit.
- Tests: the data suite's tour (saving refused while touring, the way back
  unchanged after Stop, a tour run to its end home and resuming at stop 1),
  wanderers (221 no place), camera, seating, van, flights, roaming, lights
  and doors, world visit and Story mode probes. The selfie aboard the plane
  is read and compiled, not run by a test. Not tested on an iPhone.

## Patch 0214 — the exporter: what is drawn over things, shared door pictures, containers in every game

From the second bug hunt (the world export). Export version 23: every game
is exported again (markers: maniac-v31; comi, loom, monkey2, atlantis and
zak v24; the rest v23).
- Pictures were taken with what the game draws over a thing still drawn
  (the mansion garage's door slats over the trunk and its tools, the
  shower curtain over the bathroom's things, the wall safe under its
  opened painting): both of a thing's pictures came out alike. While a
  thing's pictures are taken, everything drawn over it is put away a
  moment. Identical pictures under a shown thing: the mansion 12 to 0,
  Loom 57 to 0, Zak 52 to 2, Indy 3 44 to 27, Monkey Island 69 to 49 (those
  left draw nothing of their own: path hotspots).
- The new engine lays things as the games draw them (Scene::layObjects):
  the place without them, then each in its picture now, from the one under
  all up; the oldest games' things whole, the others where they differ.
  The garage: door opened, trunk opened, tools taken, door shut and opened
  again, all drawn right; the drained pool no longer keeps a patch of water;
  Monkey Island 2's people in room 47 are drawn in the right order.
- Version 1 rooms where things share one picture pointer: the one it
  belongs to (whose tiles end just where the next begin) keeps it. The
  mansion's doors 10/454, 12/456, 21/465, 23/459 and 38/460 now open, and
  46 of Zak's (doors and the containers holding things) have pictures.
- Things inside closed containers, in every game: Zak, Monkey Island, Indy
  3, Atlantis, Tentacle and Monkey Island 2 now say what each is inside
  (things files "SVO3" with no effects), so they are hidden and untouched
  while shut.
- Door maps leave out places the export cannot make (Loom 65, Full
  Throttle 13) and doors with nothing to tap (Monkey Island 2's 0x0 ones,
  three of Atlantis', one of Tentacle's, three of Full Throttle's); two
  Monkey Island 2 places get names ("Up the great tree", "Sea map").
- The things pass says so when it fails, and retries without the room's
  entry script in every game: 22 rooms that had none now have things.
- Known limit: in the later games a thing whose colour matched what was
  under it at export can show a few stray pixels of a changed thing under
  it (needs per-picture opacity: a new format).
- Tests: exported again here (all 12 games, the mansion's and Zak's too);
  the full sandbox suite on it (objects with pictures 5860 to 5976; things
  where their games put them 397 in 137 places to 418 in 146; doors 1923 of
  1923 through; 134 arrivals with no way back, 32 from further in; the
  garage's things whose pictures were alike: none now), test_stage (the
  places without their things, laid in order), test_panel (a things file
  with parents and no effects), test_world, the data suite's world visit,
  tour, lights and doors, camera, wanderers, cast, mansion links and locks,
  and world setup. Not tested on an iPhone (it exports on the phone the
  same way, once, at launch).

## Patch 0215 — the new engine's walks: no long way round, not through walls

From the second bug hunt (the stage's walks).
- A walk kept the first chain of boxes with the fewest boxes in the order
  the file lists them, however far it walked: Zak 12's 36-pixel walk took
  129, a 110-pixel walk in The Dig's 4 took 589 round the room's edge,
  some started backwards. Of the fewest-box chains it now takes the one
  walked least (distance to each way in, plus the straight line on), and
  enters each box where the line to the goal crosses it, carrying on from
  where they stand when already inside it.
- Boxes the game joins only by its own table, apart from each other, were
  crossed straight from wherever the walker stood (the mansion's 8: a
  467-pixel diagonal up to 20 pixels off the floor). The walk now goes
  along the floor to the gate first, then across, as ScummVM's own walk
  does.
- Over the 781 places' sample walks: detours 5814 to 1248, walks starting
  backwards 1956 to 175, places with detours 85 to 41, walks straying more
  than 10 pixels off the floor 1324 to 148 (what is left are real gaps the
  games join by script). Every walk still ends where it did.
- Worse: a one-step turn (facing changed for a step and back) shows more
  often, mostly where a walk goes to the gate and then a step across
  (Maniac's 8-pixel gaps, as its own engine walks them).
- Left: The Dig's 4 to 7 still go round where boxes only touch at a corner
  (the box links, not the walk); Full Throttle's 99 unchanged.
- Tests: test_stage (the box listed first not taken over a shorter chain;
  two overlapping boxes not walked back first; no sidestep along a shared
  edge; a table-linked gap not crossed on a slant), the full sandbox suite.

## Patch 0216 — iPhone: game keys after the character screen, buttons off ScummVM's menu, WiFi addresses

From the second bug hunt (the iPhone's menus and screens). The iPhone code
is compiled by CI's iPhone build only; not tested on an iPhone.
- With a hardware keyboard, the game's keys came back only after a pinch
  once the character screen (or the roster) had been up: it took the focus
  from the hidden field that passes keys to the game. It now ends editing
  only on the chat bar and gives the keys back as it closes
  (scummverseGameKeysBack: a keyboard connected, nothing shown over the
  game, no other field typing).
- In portrait, AI, Talk, Worlds and Camera floated over ScummVM's own menu
  and dialogs (a tap there opened the Worlds menu instead): they are hidden
  while it is up, and the touch-mode and menu buttons go back to their own
  corner meanwhile.
- Story mode's list: a game that needs a file says so when tapped (copy it
  into its folder in Documents) and the list stays; no Cancel that only
  brought the list back.
- WiFi play lists the addresses friends can reach: interfaces up and
  running, WiFi first, then a hotspot, no loopback, cellular or VPN, and
  "192.168.1.2" no longer hidden by "192.168.1.20" (Net::reachableAddresses).
- WiFi play says what happened: Join with no address asks again with a
  hint; hosting, joining, players coming and going and a lost host are shown
  a moment on screen and told to VoiceOver.
- VoiceOver can close the camera options (the escape gesture; the panel is
  modal for VoiceOver).
- The hardware keyboard's fn-bar setting is read from a flag the game's
  thread sets, not from the settings file it may be writing.
- Tests: test_net (ASan/UBSan, TSan; the address filter: a phone-like list,
  interfaces down, duplicates; three mutations caught), the WiFi engine
  probe, the Story test (its list), test_startup, the desktop build.

## Patch 0217 — the on-phone model: no crash going to the home screen mid-reply, phones it fits, downloads kept

From the second bug hunt (the on-phone model's own path, which the
scripted tests do not take). The iPhone code and the llama.cpp fix are
compiled by CI's iPhone build only; not tested on an iPhone.
- Going to the home screen (or locking the phone) while the model was
  writing a greeting or a remark on the GPU could stop the app: iOS
  refuses GPU work from the background and llama.cpp aborted on the failed
  copy. Losing the screen now stops any job in flight and waits (at most
  300 ms) until the worker is out of llama.cpp; nothing new starts until
  the app is active again (a cut-off chat reply is written again then; a
  greeting falls back to the game's own line). Going to the background
  waits up to a second before the model is put away. A second llama.cpp
  fix (tools/runtime-patches/0002) makes that failed copy an error, not an
  abort.
- Phones report a little less memory than they are sold with, so "6 GB"
  phones never got the larger model or the GPU, and "3 GB" ones not even
  the small one: memory is rounded up to whole GB first, and a model a phone
  can never run says "Needs a phone with more memory".
- Control Center, a banner or the Photos prompt no longer ends the chat
  (only the keyboard is put away); going to the background still closes it.
- A download put away during its check is installed when it passes (only
  not made current if another was chosen meanwhile); staged files get
  unique names and leftovers are cleared at launch; the storage check comes
  before the current model is turned off; a download may take 6 hours.
- The runtime shuts down before the app or a desktop probe exits (a job in
  flight at exit used freed memory).
- Tests: test_talk_runtime (two new sections: losing the screen stops a
  reply within the bound, nothing starts while held, the reply written
  again, a greeting dropped, a load kept; shutdown prompt and repeatable;
  each part undone caught), test_metal_ownership on the patched llama.cpp,
  the real llama.cpp path on the CPU with small random models under
  ASan/TSan (the wait under 15 ms; exit with a job in flight clean).

## Patch 0218 — iPhone: the AI settings screen steady, settings read off the game's thread, WiFi addresses looked up less

Leftovers from the second bug hunt. The iPhone code is compiled by CI's
iPhone build only; not tested on an iPhone.
- The AI settings screen rebuilt its whole table every second (VoiceOver
  lost its place; a model's row flipped between available and not as free
  memory hovered at its limit). Rows are worked out as the screen appears and
  updated in place only when the status really changes.
- Closing the AI settings screen gives a hardware keyboard's keys back to
  the game, as the character screen does (0216).
- The touch-mode setting (onscreen_control) is read from a flag the game's
  thread sets, not from the settings file, on rotation, suspend and pinch.
- While hosting WiFi play, the device's addresses are looked up as hosting
  starts and then at most every 5 seconds, not on every engine update.
- Tests: test_net (ASan/UBSan, TSan; the address cache: one lookup, none
  for 2.5 seconds, one after 5, again on hosting again; three mutations
  caught), the WiFi engine probe, test_startup, the desktop build.


## Patch 0219 — the mansion's engine without Zak, Zak's twins, the tour taking the controls

Leftovers from the earlier bug hunts (the classic engine).
- Without Zak installed, someone sent "home" from another game's place went
  to San Francisco's airport (53), which exists only with Zak: switching to
  them stopped the engine ("Room 53: data not found"). Home is the airport
  with Zak, else the mansion's front lawn (room 1, where Return to Maniac
  Mansion arrives): roaming, a WiFi friend's character let go, a world
  restored at launch, and the character screen all use it; switching
  mounts Zak's rooms first and, where one cannot be mounted, plays them
  from the front lawn.
- Zak's twins: someone visiting stepped aside only for a look of the same
  name, so the Zaire villager look and the visiting shaman (one costume,
  two names) were both shown, and Zak's own actors without a look (Zak,
  Annie, Melissa, Leslie, the Caponian, the King, the shaman) each stood
  beside a wandering copy of themselves. People are now told apart by the
  costume they wear (Zak's through kZakCastOriginal).
- The mansion's tour takes the controls: while it runs (not paused) the
  player's taps, verbs and keys are ignored (ScummEngine_v2::runInputScript),
  its own controls and the iPhone's menus still work; paused, the player
  has them back. A load ends the tour, and so does switching kids.
- Tested: the full data suite with Maniac's and Zak's data (46 of 46,
  among them the tour, wanderers, worlds, WiFi, camera, Story mode and the
  sandbox suite), test_startup and the desktop build. Not tested on an
  iPhone.

## Patch 0220 — Story mode: Day of the Tentacle's computer opens Maniac Mansion's own story

0211 left this undone. In Story mode, Tentacle's computer now opens
Maniac Mansion's own story (the mansion's data, as Story mode's list
opens it), not a Maniac copy inside Tentacle's folder.
- ScummVM's own way is kept: Tentacle waits in its temporary save (slot
  100) and comes back from it when Maniac's story ends. That same moment
  is also written as Tentacle's story save, so leaving Maniac any other way
  (its Worlds menu: another game, the Story list, Explore mode), or the app
  stopping in it, keeps Tentacle's progress; it goes on from the computer
  next time.
- Maniac's story, opened so, goes on from its own newest story save and
  keeps its place there; Save now works (it was ignored while Tentacle
  waited); its own Quit or ScummVM's menu saves it and goes back to
  Tentacle. Its Worlds menu's ways go where they say, the way back to
  Tentacle dropped (put back if a Go to is refused). If Tentacle's story
  save could not be written, every way out goes back to Tentacle first.
- Without Maniac's own story files, the computer says where they go
  (Documents/maniac on the phone) and Tentacle plays on.
- Explore mode and exports keep ScummVM's original behaviour.
- Not covered: Tentacle's real computer script (the test calls the
  computer's opening where Tentacle can be saved); an autosave asked for in
  the frame between the computer and its temporary save (ScummVM has the
  same window). If the app is stopped inside Maniac's story, the next start
  goes on in Maniac's story (no longer opened by Tentacle); Tentacle's
  Continue resumes at the computer.
- Tests: test_story_engine.py with a new run (Tentacle's computer three
  times: Maniac's story opened, Save now, ScummVM's menu saving it and
  Tentacle back from its temporary save exactly; its Story list going to
  the list and Tentacle from its hand-over save exactly; the app stopped in
  it and started again), test_startup, then the full data suite. Not tested
  on an iPhone.

## Patch 0221 — WiFi play: a paused game stays in; the host's listener kept

From an independent review of 0209.
- A device was dropped once its game loop stood still for 15 seconds (the
  session was polled only from the loop): ScummVM's menu, the pause
  banner, typing a save's name, and on the iPhone Control Center or a call
  banner. A paused host dropped everyone. Now a small thread owned by the
  session (the keeper) polls in the engine's stead once the engine has not
  for 1 second: it answers and sends pings, relays between players, and
  holds what it hears for the engine (each player's last place and last
  line, who left), so a long pause holds little. While the engine polls,
  the keeper only sleeps. If no thread can be made, play goes on as before.
  0209's note above now holds only for the background: once the phone
  suspends the app nothing runs, and a device gone for 15 seconds (killed,
  WiFi off, suspended) is still dropped; a closed connection at once.
- Any error from accepting a new connection closed and reopened the
  host's listener, resetting everyone waiting to join (and ending hosting
  if it could not reopen). Out of descriptors or memory, the host stops
  accepting for a moment; one connection's error skips that connection;
  only a dead listener (or more failures in a row than its backlog) is
  reopened.
- tools/test_talk_provider.cpp waits for the worker's real status instead
  of a 50 ms sleep (it failed now and then under TSan and load).
- Tests: test_net (ASan/UBSan and TSan; new: the engine away for 30 s
  while others walk and talk, every device away at once, leaving and
  joining while away, out of descriptors, a listener shut down, liveness
  on raw silent sockets), the WiFi engine probe (new: the engine paused 18
  s while Zak's player walks on, nobody dropped; the device away 30 s),
  test_talk_runtime, test_startup, the full data suite. Not tested on two
  phones or an iPhone.

## Patch 0222 — the mansion's tour and the menus; a place to go on from

Leftovers from the earlier bug hunts and an independent review (classic engine).
- Somewhere else chosen mid-tour, paused or not (another game's place,
  Return to Maniac Mansion, the mansion's or Zak's places, a teleport pad,
  someone from another game on the character screen, Arrive in the cabin
  mid-flight), ends the tour where it is and goes there. Before, the tour
  pulled the guide back to its own way, and choices from the menus were
  dropped once the tour had changed rooms. The way back to the mansion is
  as the tour began, or the stop the player left from. The mansion's and
  Zak's place lists are offered mid-tour.
- Paused, other games' doors are walked through as tapped (Play forgets a
  tap); a ride boarded while paused (a flight, the van, a tram, the bus)
  ends the tour, and Next or Play then say to finish the ride first.
- The autosave is written as the tour begins and kept while touring
  (autosaves asked for meanwhile, ScummVM's or the phone's as it puts the
  app away, succeed by keeping it), so a phone that stops the app mid-tour
  goes on from where the tour began. Before, it started the mansion afresh.
  Manual saves are still refused mid-tour; play during a paused tour is not
  saved.
- Left as is: the road edges stay off while paused; Story mode and the new
  engine are still refused mid-tour in this engine.
- Tests: the tour probe (new: a place chosen mid-tour, Return to Maniac
  Mansion, the mansion's places, a pad with an old menu token, someone from
  another game, a paused door tap, a flight and the van's flight boarded
  while paused, the tour's autosave kept and loaded), cast and worlds
  probes, the full data suite. Not tested on an iPhone.

## Patch 0223 — visitors in the dark; no greeting for a rider out of sight

From the third bug hunt (wanderers, classic engine).
- A mansion room's own people are drawn grey with black lines with the
  light off, as the original draws them; a visiting character, or someone
  played as another game's character, kept all its colours. They are now
  shaded the same way in the dark (Ted's dress-up too).
- A visitor near Zak's bus stop greeted the empty stop while the player
  rode out of sight; a hidden player is not greeted.
- Tests: test_wander (two schedulers on two threads, ASan/UBSan and TSan),
  the wander probe (new: Guybrush grey in the dark basement and in colour
  with the light back; no greeting during a bus ride), the full data
  suite. The played look and Ted's dress-up in the dark were compiled and
  read, not run. Not tested on an iPhone.

## Patch 0224 — the export's pictures as the scene; the van on the floor (export version 24)

From an independent review of 0214 (new engine and exporter).
- Things hidden inside a shut container (the cabinet in room 3, the coin
  boxes in room 18) left marks where the place was drawn without them: the
  stage now leaves out what the scene file shows hidden when it lays the
  place bare, and a place entered with nothing shown is drawn exactly as
  the game drew it.
- A thing's showing picture differed from the scene in 17 places (laid
  again with nothing changed, 37,075 pixels moved): the exporter takes the
  covers-off picture only where the covers really draw, and the scene
  everywhere else. 20 scene files change (The Dig 49 and 56; Indy3 134,
  136-139, 153, 162, 168, 178; Monkey Island 132; Zak 130, 135, 141, 143,
  145, 160, 184, 192); the garage's sequence is pixel for pixel as 0214.
- The plane's cabin swings by time (600 ticks), not by frames drawn.
- A lit actor standing still is busy only when its next frame is due.
- The van no longer lands with its door off the floor (Atlantis 19: 126
  pixels; Loom 5, Sam & Max 27 and 9): spots on the floor come first.
- Known: Zak 141/143/145's plant shows its first picture as before 0214;
  in some rooms the exporter's own redraw differs from the scene it saves
  (under investigation).
- Tests: a fresh export of all 12 games (version 24), test_stage
  (ASan/UBSan; new: a hidden thing inside a shut container leaves no mark;
  lit frames), the rides self-test (41 of 41 van sites with the door on the
  floor), the full sandbox suite and the full data suite. Not tested on an
  iPhone.

## Patch 0225 — the new engine's character screen; a selfie aboard

From the third bug hunt (new engine).
- Picking whoever is played, in their home place, changed nothing but the
  place was entered again (everyone moved, the chat or a ride dropped):
  now only "You are playing ..." is said.
- Someone else picked in the same place (New kid too): everyone else stays
  where they stood (they were spread to the arrival spots).
- A custom character left in the place and picked again plays from where
  he stood (he took the previous one's spot).
- Someone picked aboard a ride (the plane, the Shuttle Bug): the one left
  stays at the stop it was boarded at (they turned up wherever their
  wanderer record had drifted).
- A selfie in the plane's cabin with the camera panned away (4:3 screens,
  four or five seated) is taken, the camera put on the player first.
- Tests: the cast self-test (four new counts), the camera self-test (also
  at 1920x1440), moves, follow, verbs, talk, tour, rides, walk and back,
  the full sandbox suite and data suite. Not tested on an iPhone or iPad.

## Patch 0226 — the custom characters on a ride out of sight

From the third bug hunt (new engine).
- Crispy 2's pee, or Sith Ewok 3's moves, went on after the bus or a tram
  left with him hidden (the puddle spread at the empty stop and was saved
  full size; a heckle was still said). The ride now ends the move where he
  got on, the puddle as big as it got.
- Sith Ewok 2's L lit the saber unseen in a plane seat (he stepped off
  lit); it does nothing while hidden or seated, as Sith Ewok 3's.
- The moves self-test no longer fails now and then (a show running in the
  Crispy 2 section).
- Tests: the moves self-test (new: out of sight on a ride, 3 of 3, each
  fix mutation-checked), rides, cast, the full sandbox suite and data
  suite. Not tested on an iPhone.

## Patch 0227 — walks: boxes touching only at a corner

From the second bug hunt (new engine's walks).
- Two walk boxes touching only at a corner counted as joined, so walks cut
  round the corner and doubled back (The Dig 4-7: 146 detours each, up to
  257 pixels). Such a corner is now left out where a third box joins both
  along their sides (as the games' own tables and ScummVM do); corners the
  game joins, lines, points and slivers are kept. Which boxes reach which
  is unchanged in all 781 scenes.
- Over all scenes: detours 1248 to 686; walks longer than the game's own
  route 571 to 30; The Dig 4-7 146 to 18 each; Full Throttle 99 83 to 30.
  A few scenes have more small detours (Atlantis 71, COMI 10, FT 43 and
  62), none longer than the game's route.
- Tests: test_stage (ASan/UBSan; new: The Dig 4's layout), 210,400 walks
  with no end point changed, a path fuzzer (200,000 rounds), the full
  sandbox suite and data suite. Not tested on an iPhone.

## Patch 0228 — the custom characters: maps, stains, the saber put away

From the third bug hunt (new engine).
- On a map or floor plan, Crispy 2 no longer pees (it left a stain on the
  map) and Sith Ewok 3 no longer shows off: "Not here."
- At a place's 12 stains, a pee cut short no longer drops the oldest.
- A stain is saved as the pee ends, at the size it reached (it was saved
  full size as it began, so the app stopped mid-pee kept a full one; one
  that ran to its end was not saved).
- Sith Ewok 3's L then a tap: the walk wins over the delayed grab.
- Switching away from a lit Sith Ewok 2 or 3 in the place: he puts the
  saber away beside you.
- The one played is never the heckler of a Sith Ewok 3 show.
- Tests: the moves self-test (new section, each fix mutation-checked),
  test_stage (ASan/UBSan, the 12-mark limit), the full sandbox suite and
  data suite. Not tested on an iPhone.

## Patch 0229 — the new engine opens again after a damaged file

From the third bug hunt (new engine: what it keeps).
- If the app was stopped mid-export and left the saved place's scene or
  the played character's file damaged or gone, the new engine never
  opened again ("could not start the sandbox"). It now starts at the saved
  place with someone who can be shown, else the start place, else each
  game's first place; what was carried, opened and stained is kept.
- The "no way back" arrow followed the player to a start place they never
  came from (tapped, it took them through a door of the old place); it is
  cleared when the start is not where they were saved.
- Checked and kept across a real stop (the process killed after the
  phone's pause): the way back, the tour's stop, a follower, the character
  chosen, rides cut off, where every wanderer was.
- Known: the mansion is not restored from its own save if the phone stops
  the app while the new engine is open (since 0104).
- Tests: new keep/resume self-tests through the engine's real start
  (gone, look and damaged caches; with ASan/UBSan), walk, back, follow,
  cast, tour, the full sandbox suite and data suite. Not tested on an
  iPhone.

## Patch 0230 — wanderers: nobody twice; no greeting for a hidden player

From the third bug hunt (wanderers, both engines).
- The same person from two games could stand side by side (Monkey
  Island's and Monkey Island 2's Guybrush in the mansion's living room;
  Day of the Tentacle's Edisons beside the mansion's own). People are now
  told apart by name (case, punctuation and a leading "the" ignored, one
  trailing family name allowed; small creatures never merged): over the
  cast this joins the same people across games and no others (Guybrush,
  Elaine and Stan in three games, Herman, the Voodoo Lady, Wally, LeChuck,
  Lemonhead, Indy, Marcus Brody, the Edisons, the tentacles, Nurse Edna,
  Dead Cousin Ted: 25 pairs by a later review's count, the patch's own
  count of 29 having included small creatures, which stay apart).
  The scheduler refuses a move into a place where that person already is
  (wandering or standing there: the one played, followers, residents);
  both engines step aside for the same person in view, whoever came first
  staying. Numbered custom characters (Suzy and Suzy 4) stay separate.
- The classic engine's scene guests no longer greet a player out of sight.
- New engine: a wandering Sith Ewok 3's show or Crispy 2's pee no longer
  starts beside a player riding out of sight.
- Tests: test_wander (ASan/UBSan, TSan; new: 6600 places checked with
  nobody twice), the wander probe (two Guybrushes drawn once, both stepping
  aside when Dave plays Guybrush, Tentacle's Edna for the mansion's; an
  hour with nobody twice), the world visit probe (no greeting for a hidden
  player), the sandbox suite (moves out of sight 4 of 4; wander nobody
  twice), and the data tests for wanderers, world visit, cast, looks,
  portraits, companions, camera, lights and doors. Not tested on an
  iPhone.

## Patch 0231 — fixes from a review of 0220-0222: friends' lines, waiting saves, taps, the van

From an independent review of 0220-0222.
- WiFi (0221): a friend who spoke and then moved while this device's game
  was away (a menu, a pause) had the line held before the move, and the
  game dropped it (it takes a line only from someone it has placed). Each
  friend's held news is now: left (if so), latest place, latest line.
- A save or load already waiting (Tentacle's computer asking for its
  temporary save, a load picked from ScummVM's menu) could be taken over by
  an autosave due in the next frame or by the phone saving as the app is
  put away: Tentacle then came back from a missing or old temporary save
  (0220's hand-over lost). Saves now wait while one is pending, and the
  phone writes no restore point for one never made.
- A door tapped and then the tour stopped or a save loaded (into another
  game's map, where a waiting tap is taken at once) no longer takes a door
  near the old tap.
- A van destination answered after Play (its list left open from a pause
  in the tour's cockpit stop) ends the tour first, as other menu choices
  do (0222), instead of pulling the player into the flight from wherever
  the tour had gone.
- The tour probe no longer fails without a Monkey Island export: it says
  so and skips the parts that need it.
- Tests: test_net (ASan/UBSan and TSan; new: speaks then walks while away,
  joins, speaks and moves while the host is away), the tour probe (new:
  waiting saves and loads kept, a tap cleared by Stop and by a load, the
  van chosen as the tour plays on; with and without Monkey Island), the
  story test (an autosave and a phone save injected after the computer:
  failed before, passes now, scratch build), the full data suite. Not
  tested on an iPhone.

## Patch 0232 — the export's scenes as the game shows them (export version 25)

From the third bug hunt (exporter fidelity).
- The exporter drew a place's scene before bringing its things' states up
  to date, which the game does every frame just before drawing. Places
  whose entry scripts change things (all of Zak's, Indy3's castle rooms,
  The Dig's, others) were saved with the states from before their scripts
  ran, and others with whatever the previous place left; a thing's shown
  picture was then taken from that stale scene. In the new engine, places
  showed the wrong furnishing (Zak 130's centrepiece, walls for doorways in
  Zak's pyramid cells 156-167, Indy3's castle rooms, The Dig 43 and 65's
  plate and crystals), and many doors and things never changed look when
  opened or taken.
- Compared with what the game itself shows after 100 frames, places that
  differ fall from 289 (1.89 million pixels) to 153 (1.20 million): Zak
  71 to 13, Indy3 52 to 17, The Dig 29 to 11, Curse 33 to 21, Full
  Throttle 14 to 7, Sam & Max 17 to 13. Zak 130, 156, Indy3 134, 162, The
  Dig 43, 65, Full Throttle 130 and Monkey Island 130 now match exactly.
  133 of Zak's doors, containers and things regain their own pictures.
  The mansion's files are byte for byte as before (the garage too).
- Still different: animation the games' scripts change every few frames;
  places drawn by how they are entered (Monkey Island 131/132 from the
  next beach, Zak's plane in the sky); The Curse's start state (no things
  file); cutscene frames; on purpose, the Dig's bridges, Indy3's floor
  plans and dark places exported lit. Five places got slightly worse (Zak
  16, Monkey Island 131/132 as entered from the beach, Curse 16 and 37).
- Tests: a fresh export of all 12 games (version 25; 233 scene files
  changed, nothing else), test_panel and test_world, the sandbox suite
  (all, doors, verbs) and the full data suite. Not tested on an iPhone.

## Patch 0233 — the sabers on maps and at New kid

From a review of 0228 (new engine).
- On a map or floor plan, L now lights nothing for either Sith Ewok ("Not
  here."; Sith Ewok 2 still lit his there), and an L that puts a lit saber
  away works there for both (Sith Ewok 3 arriving lit could not).
- Maniac's New kid from a lit Sith Ewok 2 or 3: he puts the saber away
  beside you, as the character screen does (it vanished).
- Tests: the moves self-test (new: lit on maps refused and put away; New
  kid twice; each fix mutation-checked), the full sandbox suite and data
  suite. Not tested on an iPhone.

## Patch 0234 — a selfie no wider than 4:3 in a low room

Found as a random data-suite failure (the classic engine's camera test,
wanderers on).
- A selfie in a mansion room (136 rows drawn) with people close on both
  sides came out wider than 4:3 (2180x1572; a row of the kids, 2420x1632):
  the frame grew taller for the group, was cut to the room's height and
  kept its width. Now a frame that needs more than the view gives takes
  the view's whole height and is narrowed to 4:3 around the player, keeping
  the nearest others who fit whole (the player is never cut); rounding no
  longer puts a frame a pixel over 4:3. The new engine uses the same rule.
- The camera probe tests the rule rather than luck: every selfie exactly
  4:5 to 4:3 with Dave whole in it, and a row of the kids placed beside
  him in a mansion room (the frame the room's whole 136 rows, 4:3 at most,
  Dave and those beside him whole). Three shots that come out alike (two
  people, random poses) are taken again.
- Tests: test_camera (ASan/UBSan, TSan; new: low views, 50,000 made-up
  scenes), the camera probe (failed 4 of 4 on the old framing), the
  sandbox camera self-test. Not tested on an iPhone.

## Patch 0235 — desktop builds quit cleanly; probes link on optimised builds

From the third bug hunt (long sessions under AddressSanitizer and
LeakSanitizer; no leaks and nothing growing without bound were found).
- Quitting a desktop build after the mansion, or after the new engine's
  rides or cast self-tests, read freed memory: a static path (0186) and the
  self-tests' stand-ins were destroyed after the system was. Harmless in
  practice, but it stopped the leak check. They are cleared before. The
  iPhone, which does not destroy its system first, was not affected.
- The probes' prelude defines Story mode's and the sandbox's flags, so
  probes link on optimised and sanitizer builds too.
- Measured (desktop, rough iPhone equivalents): the new engine about 0 MB
  per 100 places, idle +0.5 MB per hour for about 5 hours as people arrive,
  then flat; the classic engine about 0 MB per 100 tour stops, up to about
  9 MB as visitors fill a room in the first hour; nothing per engine
  switch; nothing per chat line. A place left idle for hours fills with
  small creatures (by design: small ones always come in).
- Tests: every sandbox self-test and the classic tour loop (3084 stops)
  under ASan/LSan, test_startup (with an ASan build: 2 failures before, 22
  OK after), the tour and camera probes on the desktop build. Not tested
  on an iPhone.

## Patch 0236 — fixes from a review of 0230-0233: twins with followers and on the character screen

From an independent review of 0230-0233 (new engine, and 0231's saves).
- Someone following the player (the chat's Follow) into a place where the
  same person from another game lives or wanders was shown beside them
  (Monkey Island's Elaine in a Monkey Island 2 place): the follower wins,
  the other is not shown.
- Choosing on the character screen the same person as the one played,
  where the one chosen lives, left the one before standing beside them
  (two Guybrushes): the one before goes to their own home place, or stays
  where the wanderers had them if that is here or already holds them.
- The phone put away in the frame a save or load waits (0231) wrote no
  restore point at all; with an autosave there it now keeps that one (as
  before 0231), the waiting request untouched; with none, still refused.
- Tests made to fail when nothing is tested: the wander self-test needs a
  named pair and both steps aside when both Monkey Islands (or the mansion
  and Tentacle) are exported; the tour test fails if Monkey Island is
  exported but its parts were skipped.
- Tests: the follow self-test (new: 2 of 2 following where the same
  person lives or wanders, shown once), cast (new: the same person chosen
  there), wander, the tour probe (new: waiting save and load, with and
  without an autosave, ScummVM's timer and a copy of the phone's logic),
  the story probe with an autosave injected at the computer, the full
  data suite. Not tested on an iPhone.

## Patch 0237 — damaged files and settings never stop the app

From the third bug hunt (fuzzing every reader; the readers themselves
held, the code around them did not).
- A compressed cache file cut short claims a random size (its last bytes):
  the new engine, or the mansion travelling there, tried to read
  gigabytes (a maniac-1 scene cut to 3 KB claimed 3.9 GB; on a phone the
  app dies). A file is read only if its size is sane (above 0, at most 64
  MB, at most deflate's 1032 times its size on disk); else it counts as a
  failed read, which 0229 already starts elsewhere from.
- A setting ConfMan cannot parse (a settings file cut mid-write when the
  phone stops the app, e.g. a half-written true or false) stopped the app at
  every launch, in both engines. Such a value now counts as unset; every
  value ConfMan accepted reads as before.
- A scene claiming thousands of things stalled each entry (20,000: 26
  seconds); scenes are refused above 1024 things (real ones have at most
  66).
- From a save: The Dig's tram trip is range-checked; the van's scale is
  kept within 10 to 1000 (an out-of-range one could loop for ever on an
  iPhone's processor).
- Every real file in the cache reads exactly as before (1212 files, every
  parsed field compared).
- Tests: test_stage (new: scenes and characters cut at every length and
  with counts and sizes made extreme), test_world (sizes, the thing cap),
  test_panel, the relaunch self-test (now with a scene claiming 4 GB and a
  3 GB memory limit), coverage-guided fuzzing of every reader (about
  1,000,000 runs) and of the engine (2,229 runs), the full data suite. The
  classic engine mounting a damaged file and the two save checks are
  compiled and read, not run. Not tested on an iPhone.

## Tests: Maniac Mansion played to an ending

A new data test, tools/test_playthrough_engine.py (with
tools/probes/playthrough.inc), plays the original game with a player's
own taps through the engine as it is now.
- Story mode: from the kid screen to one of the game's endings with three
  kids (18 steps, about 42 minutes of game time, 1.4 seconds on the
  desktop); none of Explore mode's additions show (no visitors, no free
  doors, no blocks).
- Explore mode, built not to be completed (docs/roaming.md): one kid does
  what it keeps of the puzzles (every thing taken, the hall statue, the
  strength machine and garage door, the trunk, the batteries, the valve,
  the breakers, the wiring repair, the padlocks) with other games'
  visitors about (19 rooms of the route, up to 5 at once); every tap
  reached the game and every walk arrived.
- Both pass for many random seeds; a door made to re-lock every frame
  fails it at the step that needs it. No engine change was needed: nothing
  on the original's path was broken.
- Not covered: the other endings, the iPhone's real touch and menus.

## Patch 0238 — fixes from a review of 0234-0237: the autosave timer, the selfie's margin, the tram

From an independent review of 0234-0237.
- ScummVM's own autosave timer, due while a save or load waits, counted
  0236's kept autosave as made and waited a whole period: the autosave is
  kept that way only when the engine is paused (the phone's path), else
  refused and tried again in 5 minutes as before. In Story mode it is
  refused (a story goes on from its newest save, never a restore point
  naming an older autosave).
- A narrowed selfie (0234) could leave the player flush with the frame's
  edge, and the next shots' poses cut: at least a strip (8 pixels, or 0.15
  of the player's height) is kept beside the player where the view and 4:3
  allow; others are kept whole only if they fit beside that.
- The character screen's "is that person home already" check (0236) no
  longer counts the one just chosen.
- The Dig's tram: a damaged phase from a save (0237 checked only the
  trip) disarmed the ledge so the tram never came; both are checked, before
  the stop's approach.
- Tests for what 0237 promised (none failed if it was undone): the
  new-engine start with damaged settings (test_startup: a half-written
  true or false, a non-numeric tour speed, a van place out of range); a new
  data test, tools/test_damaged_engine.py, starting the mansion with
  damaged settings, a cut scene claiming 4 GB refused at once, the van at
  damaged scales, out-of-range tram phases and trips dropped; the tram
  probe calling the tram with a damaged phase; the camera probe checking
  Dave whole in all three shots with a strip beside him.
- Tests: test_camera (ASan/UBSan, TSan), test_startup (23), the camera,
  tour, tram and damaged probes, the full data suite. Not tested on an
  iPhone.

## Tests: the iPhone's UI thread and the game's at once

A review of every SCUMMVERSE change to the iPhone code for state shared
between the UI thread and the game thread (who writes, who reads, what
guards it), for dispatch deadlocks and for blocks outliving what they
point at found nothing left to fix (earlier rounds made the shared flags
atomic). Noted, harmless: the game rect's four atomics can mix two
updates (its only reader uses one); the chat's refresh can mix two frames
for one tick; between a story and Story mode's list the mansion's buttons
can flash for a moment. A new section of tools/test_talk_provider.cpp
runs the dialogue runtime from a UI thread and a game thread at once
under TSan; it caught each of five races planted to check it. No iPhone
code changed; not run on an iPhone.

## Tests: Story mode frame by frame against stock ScummVM 2.9.1

A new data test, tools/test_story_differential.py, runs every game folder
in Story mode (as Story mode's own list starts it) and in stock ScummVM
2.9.1 (built once from the pinned upstream source with --make-stock into
build/stock-2.9.1) with the same seed, the same inputs at the same frames
(clicks on verbs and things, Escape and the talk-skip key, the games' own
menus, ScummVM saves and loads, autosaves) and a clock that moves only
when the game waits, and compares every frame: screen, palette, cursor,
sound, variables, objects, actors and scripts, then the saves both wrote,
byte for byte, and 2000 frames gone on from them.
- Every game the data allows matched exactly: Maniac Mansion, Zak, Monkey
  Island 1 and 2, Loom, Indy3, Atlantis, Tentacle, Sam & Max, The Dig and
  The Curse (3000 + 2000 frames by default; longer runs and other seeds,
  and Maniac's, Zak's and Loom's rooms all visited, also identical).
- The only differences are deliberate: Monkey Island 2's recipe and Sam &
  Max's dolls answered (the test gives stock the same answers to compare
  past them; without them it fails exactly there); a game's own save
  waiting no longer replaced by ScummVM's autosave in the same frame
  (0231; stock loses Atlantis's room change there); Full Throttle refused
  in words for its missing files; Maniac's five guest actor slots (empty in
  a story, not saved); the story saves and settings.
- Stock's own faults met by the test's room moves, the same in both:
  Indy3 room 9 writes past a mask buffer (that game's room tour is left
  out), a Zak room 8 assertion, The Curse's quit question waiting for ever.
- Not covered: deep story progress in the later games; films, voices and
  music (missing from those copies); Tentacle's computer; the iPhone.

## Patch 0239 — the road's ends during a paused tour; the mansion kept when the app stops in the new engine

From a sweep of the record's "left as is" and "known" notes (each checked
against the code; the list is kept in the coordinator's scratch notes).
- The road's ends (the front lawn's left edge, the entry road's right edge,
  Zak's airport gate) did nothing while the tour was paused (0222 left
  them off). They now work whenever the player has the controls: the tour
  ends where it is first (as when somewhere else is chosen), the way back
  is the stop left from. A guide the tour leaves standing on an edge goes
  nowhere until the player has stepped off it.
- 0229's known gap, since 0104: if the phone stopped the app while the
  new engine was open, the mansion started afresh at the next launch, and
  opening the new engine again saved that fresh mansion over its own save
  (progress lost for good). The mansion now remembers that it is waiting
  in its temporary save (a setting written once that save is made) and
  goes on from it at the next start; the setting is cleared on every
  mansion start.
- docs/roaming.md no longer says multiplayer is unimplemented (local WiFi
  play exists since 0053; riding together is not done).
- Still open from the sweep (not small, or the user's call): the mansion's
  wall safe in the new engine (its keypad close-up; being worked on), 26
  chat ids per place, riding together on two devices, the later games'
  stray pixels and missing things files, Zak's original-engine fixes in
  the new engine, the van painted into Mars's landing site.
- Tests: the tour probe (new: the road's end touring, paused, and walked
  off while paused), the airport probe, the sandbox switch test (new: the
  new engine ended without Back, then the mansion from its save), the full
  data suite. Not tested on an iPhone.

## Tests: Zak McKracken played to an ending

A new data test, tools/test_playthrough_zak.py (with
tools/probes/playthrough_zak.inc; in the data suite, given the mansion's
folder and Zak's), plays Zak McKracken (the audited DOS V1 edition) with a
player's own taps through the engine as it is now, by a route worked out
from the game's own data and kept in the probe by room, object, actor and
script number.
- Story mode (Zak's own story from Story mode's list): the whole game to
  its ending in 59 steps with all four played (actors 1 to 4): the card,
  the cash and what it buys, the flights booked on the terminals' screen
  and flown, the capture and the way out of it, the jungles, the drawings,
  the maze, actor 2 joining, actors 3 and 4 on Mars, the complex there
  with its air rules (the gear put on, no one dying), the device two must
  work at once, and the ending's two switches held together (about 63000
  frames, 100 minutes of game time, 3 seconds on the desktop). None of the
  mansion's additions show; afterwards the app goes back to the mansion.
- Explore mode (the mansion's world: roaming, the wanderers on, other
  games' visitors): Zak chosen on the character screen, then 17 steps
  through his places as the sandbox joins them: his street and the bus,
  eight of the ten flights the terminals offer (seated aboard, Arrive; not
  the mansion's and not the home airport's), the places beyond each, the
  maze both ways, the pads to Mars and back, Mars's rooms with and without
  the air gear, and the tram (about 8800 frames, 15 minutes of game time,
  14 seconds); visitors met in 23 to 26 rooms, up to 3 at once. No fares,
  puzzles or ending there, as the sandbox promises (docs/roaming.md).
- Both pass for random seeds 1, 2, 7 and 42. A route step made wrong fails
  at that step; the tram's request turned off in the engine fails Explore
  mode at the tram (step 16); the mansion's safety let into Zak's story
  fails Story mode where actor 2 joins (step 15). No engine change was
  needed: nothing on the original's path was broken.
- Not covered: other orders of play, the deaths (only checked never to
  happen), the iPhone's real touch and menus, the ASan build.

## Patch 0240 — the mansion's wall safe in the new engine (export version 34 for the mansion)

From the sweep of things left undone (0202/0203): in the new engine the
wall safe (room 9) never opened, so what is inside could not be reached.
The original's Open goes to a keypad close-up (room 43), which the export
could not follow; its record said nothing and changed nothing.
- The safe's Open or Use (the painting moved) now shows its keypad, as the
  original does: tap the four digits, the right code opens the safe (what
  is inside shown and takeable), a wrong one closes the keypad with the
  safe shut and the kid's answer said. The code is the game's own pick,
  made as its start makes it (the export now runs the mansion's start from
  the beginning, answering the kid picker as the classic engine's own
  sandbox start does).
- The export records the close-up (a one-row table names the safe, its
  close-up, the keypad's variable and where the code is compared; all else
  is read from the game): room 43 is exported as a scene, not a place, and
  the things file gains a close-ups section (SVO6). Only the mansion's
  things file and the new room 43 scene change.
- In the keypad nobody is shown or walks; saves and the chat keep the
  room; entering any other place lets the keypad go unanswered.
- Still open: the code's clue (the telescope's view, room 34) is not shown
  in the new engine, so only a player who knows the game knows the code;
  the TV and typewriter chain (a film-like close-up and a per-character
  "watched" mark) and the one-time scene the safe's opening starts are not
  modelled.
- Tests: test_panel (ASan/UBSan; new: SVO6), the verbs self-test (new: the
  right code key by key and what is inside taken, a wrong code, a menu
  choice leaving the keypad), a fresh mansion export, test_world_setup,
  the full sandbox suite and data suite. Not tested on an iPhone.

## Patch 0241 — the iPhone's restore point used for the mansion

Found by a review of 0239 and fixed (older than this round).
- When the phone put the app away while the mansion ran, ScummVM's iPhone
  code autosaved it and wrote a restore point naming the mansion and that
  slot; but its restore is applied only from ScummVM's launcher, which
  Explore mode does not show: the restore event reached the mansion
  already running, the point was deleted, and the mansion started afresh
  (then the next New engine or story saved that fresh mansion over its
  own temporary save). The point is now read once at start, before
  anything else runs, and emptied; the mansion goes on from it if it names
  the mansion's own target and its save exists. Precedence: a chained
  return first, then 0239's mark (the new engine opened), then the restore
  point. A point naming a story or the new engine is set aside; Story
  mode's rules are unchanged (and a story's point can no longer leak into
  the mansion when Explore is chosen from the list).
- The reader (common/scummverse_restore.cpp) refuses anything damaged or
  cut short, never stopping the app (ScummVM's own reader stopped it on a
  damaged file).
- It is used whatever the phone asks at launch, after a swipe-away too (as
  the app's other "go on where it was" rules), not only after the phone
  stopped it in the background.
- Still open: a story opened from the mansion and the app stopped in it
  (the point names the story; the mansion starts afresh at its next
  Explore start though its temporary save exists).
- Tests: test_restore (ASan/UBSan; every cut of real-shaped files, 300,000
  mutated ones), test_startup (6 new cases: applied once, no save, a
  story's point, the new engine's mark winning, damaged files, a sandbox
  start), the sandbox suite's switch (new: put away and stopped, started
  again from the autosave; a story's point; the new engine's save winning
  over an older point), the full data suite. The iPhone's side is compiled
  only by CI; not tested on an iPhone.

## Patch 0242 — the telescope's view in the new engine (the safe's clue); close-up fixes (mansion export version 35)

From 0240's open note: the safe opened with the game's code, but nothing
in the new engine showed it.
- The telescope (room 28) now works as the original: Use shows its view
  (exported rooms 34 and 35, as scenes, not places) at the turn it is at,
  for the game's own time or until a tap; at the right end, with the
  painting by the safe moved, the view shows the code. Its two buttons turn
  it a step while a turn is paid for (a coin used in its slot pays one, and
  is used up); unpaid, each says its own line; at an end nothing happens.
  The turn and the turns paid are kept in the new engine's state (SVS4;
  older states still load). The export records every turn and painting
  state, the buttons and the coins by running the game's scripts (things
  file SVO7; SVO6 and older still read).
- From a review of 0240: custom characters could not be chosen while a
  close-up was up (the box was empty); "Board the Shuttle Bug" did nothing
  there; tour commands could leave the player in a close-up. The
  close-up's limits are kept in one place and the exporter leaves out one
  over them instead of writing a things file the reader refuses whole.
- Not modelled: the left end's one-time pan and flash, the telescope's
  sounds, a start that draws one of the code's overlays (the export's
  fixed start draws none, as the game's background shows that code).
- Tests: test_panel (ASan/UBSan; new: SVO7), the verbs self-test (new: all
  eight views as recorded, paid and unpaid turns, coins, save and reload,
  the code's view, everyone back; a custom character and the Shuttle Bug
  with the view up; 18 mutations caught), a fresh mansion export,
  test_world_setup, the full sandbox suite and data suite. Not tested on an
  iPhone.

## Patch 0243 — the mansion kept after the app stops in a story it opened, or before it starts

From 0241's open note and a review of 0241.
- A story opened from the mansion (the mansion saved to its temporary
  slot), the app then stopped in it: the next start goes to the mansion
  (Explore mode), with no chained save, no mark (only the new engine set
  one) and the phone's restore point naming the story, so the mansion
  started afresh and its temporary save was overwritten later. 0239's mark
  now means "the mansion waits in its temporary save for a game it
  opened" and is set by opening a story too (once the story is on its
  way); the setting's name is unchanged, so an older mark still reads.
- The phone's restore point, read once at start (0241), was held only in
  memory: an app stopped again before the mansion's first start (launch
  exports, which follow every update to the export; a story resumed first;
  Story mode's list) lost it, and the autosave timer later overwrote that
  save. It is now kept in the settings until the mansion's first start
  acts on it (once: a save that stops the app is not tried again); a newer
  point replaces it, except a story's over a kept mansion point.
- Precedence unchanged: a chained return, then the mark, then the restore
  point; both are cleared at every mansion start, so they cannot disagree.
- Tests: the sandbox suite's restore switch (new: put away and stopped in
  a story the mansion opened, the mansion back from its temporary save;
  stopped during the mansion's own export at the next start, back from
  the autosave the start after), test_startup (six new cases), the full
  data suite. Not tested on an iPhone.

## Patch 0244 — the mansion's engine in Explore mode: cheaper frames

From the third round (performance; behaviour unchanged).
- Profiled with callgrind: Explore mode cost about 4 times Story mode per
  frame (Maniac 424K instructions against 114K), nearly all in the roaming
  bookkeeping (the guests, wanderers, character mounting) and drawing.
  Full-cast searches every frame, names re-parsed on every comparison, a
  key formatted every frame, linear map searches, a per-pixel division in
  the sprite scalers, a whole-canvas scan per redraw and Zak's bus repainted
  into the street's maps every frame are now cached, tabled, done once per
  column or skipped when nothing changed (the same bytes would have been
  written). Zak's scenes check a tap's point before classifying an object
  (the same object wins).
- Per frame: Maniac's Explore playthrough 424K to 359K instructions, Zak's
  442K to 387K, a scenario bench with visitors 369K to 258K; Story mode
  unchanged. The Zak playthrough test as a whole runs about 13 times faster
  (its tap search had been dominated by the old per-object order).
- Identical results: the playthroughs (both games, both modes, four
  seeds), a scenario bench's screens, the data probes' logs (apart from
  wall-clock lines), fitSprites/fitScene compared byte for byte over 400
  random rounds against the old code, ASan.
- Tests: test_world, test_stage, test_panel (ASan/UBSan), test_wander
  (ASan/UBSan, TSan), the full data suite. Not tested on an iPhone.

## Patch 0245 — the new engine's screen drawn in parts

From the third round (performance; every pixel unchanged).
- Each drawn frame converted and sent the whole screen (about 20 of 25 ms
  at 2556x1179 was the generic pixel-format conversion; the iPhone then
  uploaded the whole 12 MB texture), and any change at all, one person
  walking or one colour-cycle step, redrew everything. The stage now
  remembers what it drew and redraws only the rectangles that changed
  (where someone was and is; colour cycles only where the scene uses the
  moved colours; the flashlight's beam; the scene's area when the camera
  moves); the pieces drawn over it (the panel, the coin, the pointer,
  speech, the way-back sign, the tram's notice) know their own bounds; only
  those parts are converted (the same result as before, by fixed
  swizzles) and given to the screen, so the iPhone uploads only the rows
  they span; a frame with nothing changed sends nothing.
- At 2556x1179 a frame costs about 0.4-2.5 ms instead of 25-36 ms; a whole
  frame 3-4 ms instead of 24-35; places with colour cycles left idle used
  up to 68% of a core and now use under 1%; the iPad's 2732x2048 1.4-5 ms
  instead of 51-60.
- Proof of no visual change: every frame of every self-test and of a walk
  through 257 places at three screen sizes (about 15,000 frames) compared
  byte for byte with the old code, and the screen as sent; a check mode
  (scummverse_check_frames, on in every sandbox self-test) draws each
  frame whole too and fails on any difference.
- Not changed: the shared OpenGL backend still uploads the full rows of
  the changed parts' bounding box; a camera scroll redraws the scene area.
- Tests: test_stage (new: drawn in parts), test_panel (new: where each
  draws), the sandbox suite with the frame check, the full data suite.
  Desktop measurements; not tested on an iPhone.

## Tests: Zak's broom held still; every probe's random seed printed

The broom check in tools/probes/zak_cast.inc failed on about one random
seed in seven (11, 13, 18 and 19 of 1-50): the probe held Annie still
before putting her in the room, so the roaming code started her afresh
there and walked her off through a door mid-hop on those seeds. No engine
fault: she hops while moving and lands once stopped in view. The probe now
holds her as the other probes do (her room set as well), and names the
cause if she wanders off again; seeds 1-100 all pass. tools/test_exploration.py's
run_probe picks a random seed for each run (as the clock did), prints it,
and a failure says how to run it again with that seed
(SCUMMVERSE_PROBE_SEED=N); a fixed seed would have hidden this.
Found while checking: some of the engine's own pauses for characters
after rides are cut short the same way; being looked at.

## Patch 0246 — characters' pauses after rides and doors kept

Found while finding why Zak's broom test failed on some seeds.
- A character's roaming record reset with a long pause (600 ticks) but no
  room was restarted at the next update with a fresh 30-150, so the pause
  never happened: the van's riders stepping out, the Mars tram's and The
  Dig's tram's arrivals (half the time a Mars arrival called the tram
  again at once), a WiFi friend's character let go, the pause after a
  mansion door (cut short 16 times in 20) and after a move between rooms in
  Zak's and other worlds' places (7 in 10). The restart now keeps a longer
  pending pause (the same random calls, so a seed means the same as
  before). Airports, which record the room first, were not affected.
- Visible change: in Zak's and other worlds' places characters now wait
  the 10-25 seconds the code sets between moves, instead of moving every
  half second to two seconds; one left out of sight there goes home after
  that wait.
- Probes hold characters with their room set as well (eleven more probes;
  the hold now really holds).
- Tests: the tram, Dig tram and van probes (new: the pause after a ride is
  at least 500 ticks; they fail on the old code at every seed), sweeps of
  seeds 1-30 over nineteen probes and 1-3 over twenty more, test_startup,
  the full data suite. Not tested on an iPhone.

## Patch 0247 — Sam & Max's things answer as the original in the new engine

From the third round (the new engine's later games).
- Only the mansion's things file recorded answers; Sam & Max had no things
  file at all (its out-of-order room scripts stopped the export: a state
  out of range, an ambient sound flooding the sound queue past its end, Max's
  follow script looping for ever where Max is not). The export now gets
  through Sam & Max (while exporting only: out-of-range states passed over,
  a script stopped after 2,000,000 steps without a break; always: a sound
  command that would overflow its queue is dropped, which normal play,
  emptying the queue each frame, never reaches), places its things as the
  game has them, and plays each of its pointer verbs (look, use, talk, pick
  up) on every touchable thing from its first two pictures, with Sam at the
  thing and Max beside him, the game's own sentence script answering.
- 45 places, 733 things placed; 1390 answers for 186 things (the thing's own
  script or the game's default answer), 39 changing a picture, 28 taking
  the thing, 3 giving another. The new engine plays them: the line, the
  picture after, the thing taken into the box, what is given.
- Every other game's exported files are byte for byte as before.
- Not expressed by the record yet: pictures past the second, who speaks
  (Max's lines shown as the one played's), lines after the first, things
  given with no picture of their own, a carried thing used on another.
- Tests: test_panel (ASan/UBSan; new: a Sam & Max-shaped record), the
  verbs self-test (new: all 1390 answers as recorded, one taken through the
  real controls), all, doors and tour self-tests, a fresh export (two
  exports identical), the full data suite with the story differential. Not
  tested on an iPhone.

## Patch 0248 — the mansion's TV and the typewriter in the new engine (mansion export version 36)

From the sweep of things left undone (the dead end next to the safe).
- With the power on, the TV (room 17) showed and said nothing in the new
  engine (the export ran its cut-scene unseen and recorded only "off
  again"), and the typewriter always refused the envelope (no kid at the
  export's start had watched). The TV now plays its cut-scene as a film
  close-up (room 40 exported as a scene, its actor placed as the game
  places him, each line and picture change on its recorded tick, the
  game's own timing), and marks that the one played watched; with the power
  off it says its own line. A tap skips to the end (and marks, as the
  original's key does); a menu choice leaves it unwatched.
- Per-character and game-wide marks are kept in the new engine's state
  (SVS5; older states load) and answers that read them (the typewriter
  with the envelope, the mailbox, reading the envelope) are exported under
  every combination of marks and chosen by them: the typewriter types the
  address once for a kid who watched; the envelope then reads as
  addressed. The things file is SVO8 where it has a film or a mark (only
  the mansion); every other file is unchanged (Sam & Max's byte for byte).
- Not modelled yet: the stamps, the envelope's contents and posting it
  (the mailbox's next checks), so the chain's end is not reached; the
  typewriter's sound.
- Tests: test_panel (ASan/UBSan; new: SVO8), the verbs self-test (new: the
  TV's power-off answer, the film's lead, events and length, the mark for
  the one played only, the typewriter refusing and answering, save and
  reload; 25 mutations caught), a fresh mansion export, the full sandbox
  suite (frame check on) and data suite. Not tested on an iPhone.

## Patch 0249 — no ride pause kept for the one played

From a review of 0246.
- The Mars tram's and The Dig's tram's arrival gave every rider a ten-second
  pause, the kid being played included; that kid's record is not touched
  while played, so after 0246 (which keeps a longer pending pause) the kid
  stood ten seconds when the player later switched away. The one played
  now keeps no pause from the ride; the others still pause as intended.
- Tests: the tram, Dig tram, Mars, roaming, van, companions, cast, world
  visit, tour and Zak playthrough data tests, test_startup. Not tested on
  an iPhone.

## Patch 0250 — the mansion's letter chain in the new engine, up to the mail pickup (mansion export version 37)

Continues 0248 (which stopped at the addressed envelope).
- The new engine now plays the chain from the TV to the mail pickup, with
  the original's timing: steaming the envelope in the microwave (with the
  jar filled at the tap), opening it (steamed, or torn for good), putting
  the manuscript in, the stamps from the package at the front door, the
  mailbox and the pickup.
- Marks: five game marks join 0248's two (steamed, torn, opened,
  manuscript in, stamped), plus the filled jar: eight, the most a things
  file holds. Twelve new readers (the microwave, the tap, the envelope,
  the package, the stamps, the posted letter picked back up). Readers now
  say which marks they read, so the export plays only those combinations
  (100 answers in all; the answer record layout is unchanged). A reader
  whose thing can be carried is played from the kid's inventory. The
  export now lists only other things whose picture changed, so closing the
  microwave no longer hides what is in it.
- The new engine: things an answer gives are carried; Open works on a
  carried mansion thing (the envelope, the package); the microwave's
  contents (while it is open), the posted letter and the package are
  touchable while shown.
- Timed events (saved as SVS6; SVS1–5 still load) run on the new engine's
  clock: the package comes 18300 ticks after a kid first takes the stairs
  up from the hall, once, with nobody at the front door or in Weird Ed's
  room; the pickup comes on leaving the front door with the letter posted,
  the mailbox shut, its flag up and the letter addressed and stamped, 5400
  ticks later, then every 1800 while a kid is at the front door, as long as
  the letter is still there. None start during the tour, and their clock
  waits while it runs. The export measures the original's two delays
  (18312 and 5412 ticks, within 15 of these) and tools/export_worlds.py
  now fails if that check warns.
- From a review of 0248: the TV's film ends once when the way back fails
  (it no longer retries every frame); a film lead longer than the film or
  than 600 ticks is refused (the real one is 126) and the export leaves
  such a film out; saved timed events that are unknown, due already or
  longer than their wait are dropped.
- Not modelled: what follows the pickup (the reply cut-scene, the contract
  and the ending; the original accepts only a manuscript retyped by one kid
  or a recorded cassette, which would need a ninth mark), the cassette,
  Weird Ed fetching the package and a second set of stamps, the
  microwave's power-off and other lines and its heating time, sounds. The
  keypad close-up still retries a failed way back on each key tap.
- Tests: test_panel (ASan/UBSan; new parser cases), test_world, test_stage
  (-Werror, ASan/UBSan), the verbs self-test (new: every step refused
  before its condition then answered, the whole chain, save and reload
  with the pickup due, the pickup waiting, taken back early, not due with
  a condition missing, the torn path, older and damaged states, the film
  fallback; 26 mutations caught), the tour starting no timed event, a
  fresh export (two exports byte-identical; only the mansion's things file
  changed), test_startup, test_world_setup and the full data suite. Not
  tested on an iPhone.

## Paused after 0250 (work in flight, not in any patch)

Paused at the user's request. Started and stopped before delivery, so
none of it is in a patch, and it has to be redone or restarted:
- The things file's next format (SVO9: who speaks an answer, the full
  picture, several lines, icons) and two Sam & Max fixes (room 30's object
  299, placing things without their owner).
- The Dig's and Full Throttle's things answering as the originals.
- Reviews of 0242-0245 (the telescope, the mansion kept on stopping,
  cheaper frames, drawing in parts) and of 0247 and 0250 (Sam & Max's
  answers, the letter chain).
- The keypad close-up retrying a failed way back on each key tap (0250's
  film-end fix, not yet applied to the keypad).
- The mansion's next dead end in the new engine after the mail pickup.

## Patch 0251 — The Dig's and Full Throttle's things answer as the original in the new engine (dig and ft export version 26)

From the third round (the new engine's later games).
- Neither game had a things file: every thing answered with the generic
  rules only. The export now plays each game's own verbs on every
  touchable, named thing (from its first two pictures) through the game's
  own sentence script, and records the answer as Sam & Max's are (0247):
  the first line, the picture after, taken, others set or given. The new
  engine plays them the same way. The Dig's tap is its click (verb 3, by a
  one-row table used by the export only); Full Throttle's coin: eyes, teeth,
  hand and boot.
- The Dig: 217 answers (195 with a line, 24 changing a picture, 31 taking
  the thing, 12 setting other things). Full Throttle: 1038 (eyes 264, teeth
  268, hand 261, boot 245). Runs that leave the place, end past the second
  picture or call a Dig tram (the new engine shows trams itself) are not
  recorded.
- A thing these games start untouchable becomes touchable once another
  thing's answer shows it (merged with 0250's mansion rule): The Dig's way
  down in room 19 lies wholly under the hatch; a tap opens the hatch and a
  second goes through, as in the original.
- Export-only guards: films and Full Throttle's fights passed over; a walk
  box left over from another room told and passed over instead of stopping;
  animation waits ended by animating the actors each frame; the lead placed
  at the thing's own walk point and dressed by each place's entry scripts;
  arrays and the animation queue put back after each run; a step budget per
  run (4,000,000; the most used was about 235,000). Normal play is
  unchanged.
- Every other game's exported files are byte for byte as before.
- Not expressed by the record yet: pictures past the second, who speaks,
  lines after the first (as for Sam & Max).
- Tests: test_panel (ASan/UBSan; new: a Dig/Full Throttle-shaped record),
  the verbs self-test (new: every record replayed, one thing taken through
  each game's own controls, the hidden way down), the doors self-test (1923
  of 1923 through), test_startup (its version markers now read from the
  catalog), test_world_setup, a fresh export (two identical), the full
  data suite with the story differential. Not tested on an iPhone, nor
  with complete copies of these games (films and voices missing here).

## Patch 0252 — fixes from reviews of 0242-0250: close-ups' way back, saved timed events, the tour

- The safe's keypad: when the place it was opened from could not be shown
  again, the close-up stayed open with the player hidden and every key
  retried. It now finishes once, as the TV's film does (0250): the safe
  shows the picture the code leaves, the player goes on elsewhere and the
  line is said there.
- The telescope's view had the same pattern (a tap, or its time running
  out); it now ends once the same way.
- Saved timed events: a "done for good" record was accepted for the mail
  pickup, which can come more than once, blocking it for ever; a second
  record for the same event was accepted too, so it could fire twice. Now
  "done for good" is kept only for one-time events and repeats are dropped.
- Stopping the tour at the hall (begun upstairs) started the package's
  timer though nobody had climbed the stairs; the way home from the tour
  now starts no timed event.
- Checked against the original and found right: the pickup's and the
  package's delays and conditions, the 100 recorded mark answers, Sam &
  Max's answers and what taking leaves.
- Not fixed: the package gives stamps again each time it is opened once
  the old ones are used (the original says another line; it needs a ninth
  mark or a new kept flag); two Sam & Max things in room 37 (352, 353) are
  taken by the general rules, unconfirmed against the original; filling
  the jar at the pool is not modelled.
- A review of 0242-0245 (the telescope, the mansion kept on stopping,
  cheaper frames, drawing in parts) found no bug a player can hit. Its
  one change is to test_stage: glowing and lit pixels, a screen with bars
  above and below, ticks left undrawn so changes pile up, two dark
  colours; a renderer that drew a glow twice where parts overlap passed
  the old test and fails the new one.
- Tests: test_stage (ASan/UBSan, -Werror), the sandbox self-tests (new: the keypad and the view with the
  character file broken, damaged timed-event records, the tour stopped at
  the hall; each fix undone makes its test fail), test_startup and the full
  data suite. Not tested on an iPhone.

## Patch 0253 — Day of the Tentacle's things answer as the original in the new engine (tentacle export version 26)

From the fourth round (the new engine's other games), on 0251's machinery.
- The export plays each panel verb but walk (open, close, push, pull, use,
  look, pick up, talk) on every touchable thing in Day of the Tentacle's
  50 places, as the kid of that place's time (Hoagie, Bernard or Laverne,
  by a new table of rooms; each kid dressed as the game starts them), the
  game's own sentence script answering, and records the answer as 0251
  does. The new engine plays them from the panel.
- 3738 answers for 243 things (3618 with a line, 97 changing a picture, 76
  taking the thing, 2 giving one). Each kid says their own default lines.
  Give, and Use on things the game asks "with" for (by a new table from
  its verb script), wait for a second thing and are not recorded; runs
  that leave the place or end past the second picture are not either.
- Export-only: the computer in room 42 starting Maniac Mansion is passed
  over while exporting (it stopped the export), so it has no answer.
- The new engine: four things the game takes that have no picture of their
  own are refused (as the new engine's rule already was); the general
  take, use-with and give self-test keeps running for games with a panel.
- Every other game's exported files are byte for byte as before.
- Not expressed yet: who speaks (each kid's line is said by the one
  played), lines after the first, pictures past the second, Give and Use
  with, answers that take the kid elsewhere, the story's progress (every
  answer is as at the game's start), sending things through time.
- Tests: the verbs self-test (new: 3682 of 3738 records replayed as
  recorded, the rest inside something shut; one thing taken through the
  panel; leaving the game out fails 3446 records), the all, doors and tour
  self-tests, test_panel (ASan/UBSan), test_world, test_startup, a fresh
  export (two identical), the full data suite. Not tested on an iPhone.

## Patch 0254 — Monkey Island 1 and 2: things answer as the original in the new engine (monkey export version 26, monkey2 27)

From the fourth round, on 0251's and 0253's machinery.
- The export plays every panel verb but Walk and Give on every touchable,
  named thing in both games' exported places, with Guybrush at the thing
  and the game's own sentence script answering, and records the answer as
  0251 does; the new engine plays them from the panel. A taken thing's
  place shows the picture without it, as the game does.
- Monkey Island 1: 80 places, 6888 answers for 352 things (6656 with a
  line, 153 changing a picture, 56 taken, 75 given, 437 setting others).
  Monkey Island 2: 71 places, 5703 answers for 364 things (5575 with a
  line, 102 changing a picture, 86 taken, 59 given, 211 setting others).
- Export fixes: verb slots put back after each run (a talk stopped half
  way left its verbs; room 17 then ran out of slots), and a disk-swap box
  in Monkey Island 1's jungle passed over while exporting. For these two
  games the line kept is the one played's first, else the first anyone
  says (54 records in room 75 and a few in rooms 14 and 59 had kept a
  sound effect's or a bystander's text instead).
- Every other game's exported files are as before; both games' scenes,
  characters and panels are unchanged (only their things files, now with
  answers, and their markers).
- Not expressed yet: who speaks (a shopkeeper's line is shown as the one
  played's), lines after the first, dialogue choices, Give and using a
  carried thing with another, pictures past the second, the story's
  progress. A few things an answer shows stay untouchable (most such
  things stay untouchable in the games too, so 0251's "shown means
  touchable" rule is not used for them). Only these two editions were
  exported.
- Tests: the verbs self-test (new: Monkey Island 1 6768 of 6888 records
  replayed, the rest inside closed containers; Monkey Island 2 all 5703;
  one thing taken through the panel each), the all, doors and tour
  self-tests, test_panel (ASan/UBSan; new: a Monkey-shaped record),
  test_startup (its version helper reads monkey2's own branch), a fresh
  export (two identical), the full data suite (with 0252 and 0253). Not
  tested on an iPhone.

## Patch 0255 — a review of 0251: a Full Throttle thing kept untouchable; normal play confirmed unchanged

- In Full Throttle's room 131 the hand on 571 shows 573, and 0251's rule
  (a thing shown by another's answer becomes touchable) made it touchable;
  the original keeps it untouchable (no script changes its class), so in
  the new engine it caught taps and the coin meant for 564, for good once
  saved. A table of things kept untouchable all the same now holds it.
  Every other thing a Dig or Full Throttle answer shows was checked
  against the original: their scripts make them touchable as they show
  them.
- The review confirmed normal play unchanged by 0251: every change is
  behind the export's own flag (set only for the export's targets), the
  step budget is reset after every run and never saved.
- 0251's note corrected: runs that call a Dig tram are recorded, with the
  car's pictures left out.
- Not fixed: answers that make a thing untouchable (the record cannot say
  so: The Dig 19/152, 20/161, 31/252, 34/265, 49/367, 56/394, 61/427,
  65/453, 68/466, 75/512; Full Throttle 50/265, 54/284, 54/287, 115/513);
  Sam & Max's room 25 script making two things touchable along with a
  mini-game.
- Tests: the verbs self-test (new: after each answer that shows such a
  thing, it is not a thing; the old rule fails it), test_sandbox_engine.py
  (the new clause, for every game with its own answers), test_startup and
  the full data suite (with 0252-0254). Not tested on an iPhone.

## Patch 0256 — Zak McKracken's things answer as the original in the new engine (zak export version 27)

From the fourth round, on 0251's and 0253's machinery.
- The export plays every panel verb on every touchable thing in Zak's
  exported places, as the one the game has there (Melissa on Mars, by
  0253's table; Zak elsewhere), the game's own scripts answering, and
  records the answer as 0251 does; the new engine plays them from the
  panel. "What is" is not played; things outside a shared room's visible
  part (the airports, the maze cells) and the insides of rides are skipped.
- Use with: a new pass plays each thing the game lets a kid carry (put in
  the inventory as its own pick-up leaves it) used with each touchable
  thing, filed under what it is used on, with a "usual" answer kept once,
  as the mansion's are; the new engine answers such sentences from them.
  Use on a thing the game would ask "with" for waits for the second thing
  (by its own preposition, in 0253's table).
- 65 places with answers (17 on Mars), 279 things: 5816 one-thing answers
  (5616 with a line, 154 changing a picture, 46 taking a thing) and 1214
  Use-with answers (672 for one carried thing, 542 usual; 11 changing a
  picture, 2 taking, 8 giving another, 23 using the carried one up).
- Every other game's exported files are byte for byte as before.
- Not expressed yet: who speaks (Melissa's lines are said by the one
  played), lines after the first, Give, Use started on the thing that asks
  "with" (its plain line is given), verbs other than Read on carried
  things, the story's progress (every answer is as at the game's start).
- Tests: the verbs self-test (new: 5477 of 5816 one-thing records replayed,
  the rest inside something shut; every taken thing shown taken when the
  place is entered again; one taken with the panel; 1167 of 1214 Use-with
  records, the rest with no carried thing to try; leaving Zak out of
  either path fails), a fresh export (two identical), test_startup,
  test_world_setup and the full data suite (with 0252-0255). Not tested
  on an iPhone.

## Patch 0257 — the mansion's radio calls the Meteor Police in the new engine (mansion export version 38)

From the sweep for the next dead end on the original's main ending route
(the first point the new engine could not get past).
- The radio tube (room 3) is taken, and put in its socket in the hidden
  room's radio, only by Bernard, as in the original (readers can now name
  a kid: the export plays that answer as the kid, and the new engine gives
  it only when that mansion kid is played; the others get the game's own
  refusals). The radio turns on only with the tube in and the main power
  on (its on/off is a game variable, now recorded as its picture by a new
  table); taking the tube out turns it off.
- The wanted poster now shows the number the keypad wants (both read from
  the same game start). Using the radio when it is on shows the shared
  keypad; the right number plays the police headquarters film (room 32
  exported, its events on their recorded ticks) and they come 21258 ticks
  later, as measured: with both dungeon doors open they leave the badge
  there, to be picked up, once; with either shut nothing happens and they
  can be called again. 0252's keypad rule holds here too: a failed way
  back ends it once, and the call is still made.
- Every other game's exported files are as before; the safe, telescope,
  TV and mail answers are unchanged.
- Not modelled: what the police's visit does in the original (its
  cut-scene; the meteor and the lab are left as they are, so the ending
  through the lab switch is still unreachable), the radio's later lines
  (each call plays the first call's film), "fix radio with tube", the
  film's camera pan, sounds.
- Tests: the verbs self-test (new: every step of the radio, the keypad's
  last key with the way back failing; 16 mutations caught; ASan/UBSan
  clean), the tour, all, doors, keep and cast self-tests, test_world,
  test_panel, a fresh export (two identical; the police delay measured as
  named), test_startup and the full data suite. Not tested on an iPhone.

## Patch 0258 — things file SVO9: answers whole (who says each line, every line, pictures past the second, icons)

From the fourth round.
- A new things-file format, SVO9, written only where an answer needs it
  (SVO1-8 still read; documented at the top of common/scummverse_panel.h):
  the picture after as a full byte, the flags apart, each other thing's
  picture and whether it is given, up to 16 lines each with who says it
  (the one played, no one, or an actor, with their costume and talk
  colour), and the inventory pictures of things given. Damaged files are
  refused whole.
- The new engine says an answer's lines in turn, each by who says it in
  their colour (over the speaker when on stage, else by the one played; a
  line by no one over the place); the lines stop when someone else speaks
  or the place changes; pictures past the second are shown; things given
  are carried by their own pictures (kept through save and load).
- Exported so for Sam & Max (1447 answers: 92 with several lines, 142
  lines by someone else, Max's said by Max following; 11 given things
  carried by their pictures), The Dig (231), Full Throttle (1038), Day
  of the Tentacle (3908). The Monkey Islands keep their one chosen line,
  now with who says it (recording every line replays the place's own
  background talk); Zak keeps its one line.
- In Sam & Max's room 30, object 299 stays drawn and untouchable after it
  is taken, as the original's scripts leave it.
- Every scene, character and panel file is as before; only those games'
  things files change. Not done: inventory pictures for the other games'
  given things; an answer making a thing touchable or untouchable (the
  record has room for it later).
- Tests: test_panel (ASan/UBSan; SVO9 with every truncation), test_world,
  test_stage, test_startup (its version reader handles a version shared by
  several games), the verbs self-test (every old record reproduced, new
  lines, speakers, pictures and icons; 14 + 23 + 9 mutations caught), the
  other self-tests, a fresh export (two identical) and the full data suite
  (with 0257 and 0259). Not tested on an iPhone.

## Patch 0259 — fixes from a review of 0253-0256: changes filed in the place played; Monkey Island's "use with"

- What an answer changes was filed under the first place listing that
  thing, not the place being played: every part of a room made into
  several places lists all its things (Zak's Earth and Mars twins, its
  airports, Monkey Island's forest). So on Mars the ankh did not switch
  the force field off (the change went elsewhere), the button in 188
  opened the containment device in the Earth half of room 15, and pushing
  the sarcophagus moved things in Egypt's twin pyramid; in Monkey Island's
  forest the sign's change went to place 201 (44 Zak records, 152 Monkey
  Island ones). The export now files a change in the place played, else in
  a place where the same character is played, else as before; both the
  one-thing and Use-with passes.
- Both Monkey Islands' verb scripts ask "with" for Use on things of
  classes 1-4, as Day of the Tentacle's do, so Use alone was recorded
  where the game waits for a second thing (128 records, 40 of them
  taking the thing, e.g. the knife in Monkey Island 2's room 11 carried
  off where the original asks what to use it with). Those are no longer
  recorded.
- Checked against the originals and found right: Day of the Tentacle's
  kid per room, Zak's Mars rooms, the export-only changes only running
  while exporting, Zak's "with" rule and pick-up bits, the verb-slot
  restore.
- Export versions: zak 28, monkey 28, monkey2 29.
- Tests: the verbs self-test (new: a change filed elsewhere than the
  place played fails, for every game with its own answers; it fails on
  the old files), all and doors self-tests, test_world (-Werror,
  ASan/UBSan), test_panel, a fresh export (two identical), test_startup,
  test_world_setup (its version reader reads a version over several
  lines) and the full data suite. Not tested on an iPhone.

## Patch 0260 — Day of the Tentacle's and both Monkey Islands' two things answer as the original in the new engine (tentacle export version 28, monkey 29, monkey2 30)

From the fourth round, on 0256's two-thing pass (Zak's), with 0259's places
and Monkey Island's "with" classes.
- 0253 and 0254 left Give and Use with a carried thing to the new engine's
  plain rules. The export now plays, for these three games, each thing a
  kid can carry (one a recorded answer takes or gives) used with each
  touchable thing of each exported place, through the game's own sentence
  script, the carried thing in the inventory of the one played there as
  the game's own pick-up leaves it (only things of the classes their verb
  scripts ask "with" for). Filed as Zak's are: under what it is used on,
  each target's usual answer kept once; what an answer changes filed in
  the place used in.
- Give: each such thing given to each of the game's people the game puts
  in a place as it sets it up (but its players), filed under the person's
  costume (the record layout is unchanged), each person's usual answer
  kept once.
- Day of the Tentacle: 5504 answers (5017 its own; its Give answers are
  all the game's own out-of-reach check at its start). Monkey Island 4098
  (3403 own; the monkey takes the bananas, the Fettucini brothers' answers).
  Monkey Island 2 3130 (2393 own). Things files 52, 50 and 46 KB (were 28,
  33 and 33).
- The new engine: Use of a carried thing with one here as filed, from the
  picture it is in now; Give to someone: their own answer to that thing,
  else their usual one, looked up where they are, else where the cast puts
  them; the line said by the one played, the thing given used up as
  recorded, the others changed.
- Every other game's exported files are byte for byte as before.
- Follow-up: most own answers are a carried thing's own line whatever it is
  used with; a usual answer per carried thing would make these files much
  smaller (not in the layout yet).
- Not expressed yet: who speaks in a two-thing answer (said by the one
  played), lines after the first, Use with a person, Give to a thing, a
  carried thing used alone where the game does not ask "with".
- Tests: test_panel (ASan/UBSan; new: a two-thing record, Use and Give,
  own and usual, none found by a one-thing lookup), the verbs self-test
  (new: every two-thing record replayed as a player makes it and filed
  where used: Day of the Tentacle 4953 of 5504, Monkey Island 4006 of
  4098, Monkey Island 2 3028 of 3130; the rest a carried thing with no
  picture of its own, one away, or nobody there; the pass without 0259's
  places fails 38), the all, doors and tour self-tests, a fresh export
  (two identical), test_startup and the full data suite. Not tested on an
  iPhone.

## Patch 0261 — Fate of Atlantis's and the Last Crusade's things answer as the original in the new engine (atlantis export version 27, indy3 26)

From the fourth round, on 0251-0260's machinery.
- The export plays each panel verb on every touchable thing in both
  games' exported places, with Indy at the thing, through the game's own
  sentence script and SVO9's whole answers (every line and who says it),
  filed in the place played (0259). Not played: Give, Use on the things
  their verb scripts ask "with" for (classes 1 to 3, found by tracing each
  game's verb script), the Last Crusade's Talk (it names the one talked to
  second) and What is.
- Things the games start untouchable that an answer shows and makes
  touchable are played too, from the picture the answer leaves them in
  (Atlantis room 4 object 70 and room 73 object 1007; the Last Crusade's
  room 29 object 448); the new engine makes them touchable when shown,
  except those the games keep untouchable (a probe of each shown thing's
  class: 5 in Atlantis, 7 in the Last Crusade).
- Two things (0260's pass, switched on by their Give rows): Use of a
  carried thing with another and Give to someone.
- Fate of Atlantis: 3484 one-thing answers for 231 things (3376 with a
  line, 33 with several, 58 lines by someone else, 105 changing a picture,
  65 taking the thing), 2233 two-thing answers (most its use-with default,
  which the game picks at random from several). The Last Crusade: 4251
  one-thing answers for 247 things (4122 with a line, 155 with several, 153
  changing a picture, 224 taking), 558 two-thing answers.
- Every other game's exported files are byte for byte as before.
- Not expressed yet: the Last Crusade's talk-to, a thing made touchable
  with no picture change (Atlantis room 1 object 22), things inside a shut
  thing (recorded with it shut), rooms with their own input scripts
  (recorded as the sentence script answers).
- Tests: the verbs self-test (new: Atlantis 3400 of 3484 one-thing records
  replayed, the rest away; the Last Crusade 3490 of 4251, 761 inside
  things shut at the start; kept untouchable 10 of 10 and 28 of 28; made
  touchable 16 of 16 and 6 of 6; two-thing 1751 of 2233 and 547 of 558,
  the rest not tried), the doors, all and tour self-tests, test_startup,
  test_panel (ASan/UBSan), a fresh export (two identical) and the full data
  suite. Not tested on an iPhone.

## Patch 0262 — The Curse of Monkey Island's things answer as the original in the new engine (comi export version 27)

From the fourth round, on 0251-0261's machinery.
- The Curse of Monkey Island had no things file: the export emptied it
  (only Sam & Max, The Dig and Full Throttle went through among the games
  without a verb panel). Its things are now placed and its coin's verbs
  (hand, skull, parrot) played on every touchable, named thing in its 52
  exported places, with Guybrush at the thing, through the game's own
  sentence script and SVO9's whole answers (every line and who says it),
  filed in the place played; the new engine plays them from the coin.
- 2701 answers for 460 things (296 with several lines, 268 lines by
  someone else). The three things its answers show and make touchable are
  played too (0261's way); the four it keeps untouchable all the same are
  held so (0255's table).
- Export-only guards: a list assigned into an array the game's story would
  have made first (room 20) is told and passed over; inside a run, reading
  an array never made costs the run 1000 steps, so the one run that looped
  on the game's random-line tables ends early and is dropped (its
  warnings fell from about 420,000 to 1,185 an export, which matters for
  the export the iPhone runs at setup).
- Every other game's exported files are byte for byte as before.
- Not done: two things (its coin has no Give or Use-with verb), things
  given or taken that have no picture of their own, runs that leave the
  place, and answers that read the random-line tables the game makes later
  in its story. Tested only with this copy (films and voices missing).
- Tests: the verbs self-test (new: 2695 of 2701 records replayed, the rest
  away; one taken with the coin's hand and seen in the chest; kept
  untouchable and made touchable 10 of 10 each), the all and doors
  self-tests (COMI's places now among them; 9 fewer doors hidden under
  things), test_panel (ASan/UBSan), a fresh export (two identical) and the
  full data suite. Not tested on an iPhone.

## Patch 0263 — the Meteor Police take the meteor, and the ending through the lab's switch, in the new engine (mansion export version 39)

Continues 0257 (the radio calling the Meteor Police), the next dead end on
the original's main ending route.
- What the Meteor Police's visit leaves (script 43, with both dungeon doors
  open at their time) is now kept: the meteor taken (0257's timed event done
  for good; saved as before, no new state format). The lab (room 51) no
  longer has the Purple Meteor among its people, and the wanderers bring it
  nowhere (but it can still be played); its thing there (45) is untouchable;
  the radio used on shows its keypad no more and says its own line instead
  (as its script answers with variable 162 at 3), and the Meteor Police's
  headquarters film is not shown again.
- Once the meteor is taken, turning off the lab's switch (176; or pushing,
  pulling, using it) plays Dr Fred's cut-scene as a film close-up (his lab,
  room 30, after the switch's own wait of about five seconds; script 126,
  the branch the original takes with the meteor gone), and its end starts
  the ending's film at once (the front door, room 1; script 63), each with
  its events on their recorded ticks; a tap skips each. Rooms 30 and 1 stay
  places as well: a film's scene can now be a place too.
- The ending: when the ending's film is over (seen or skipped), the new
  engine does what it does after any film: back in the lab where the one
  played stood, everyone as they stood. Nothing is restarted (the original
  restarts the game after its credits); the switch stays off and the meteor
  gone, so the ending is not played again. If the lab cannot be shown again
  as Dr Fred's film ends, it ends once (someone else played, as 0252's
  close-ups do) and the ending follows only if they are then in the lab.
- Catalog (kWorldCloseUps' `timed`, `then`, `place`; kWorldTimed's `var`,
  `value`, `takes`, `person`; the radio's reader played with 162 at 3). The
  export plays the switch's films with variable 162 at 3 and refuses Dr
  Fred's film unless its end starts the ending's script. The things file
  stays "SVO8" (two more close-ups, one more answer); every other mansion
  file and every other game's export is byte for byte as before (Zak and
  Monkey Island checked).
- Not modelled: the visit's own cut-scene (rooms 4, 31, 30 and 51; a film
  holds one place and one person), Dr Fred's other cut-scene when the switch
  is turned off with the meteor still there (and the meteor then picked up:
  the switch off first leaves no way to this ending in the new engine), the
  radio's line while the police are on their way, the badge given to the
  Purple Tentacle (variable 151; nobody blocks the way in the new engine),
  who speaks in the ending's film (one person per film: the kid's line is
  said by Dr Fred, the kid and Sandy not shown), the credits and music, the
  reply and the contract (a ninth mark). A Purple Meteor on the stage when
  the meteor is taken stays until the place is left.
- Tests: the verbs self-test (new: before and after the meteor is taken,
  the dungeon shut, save and reload, the lab's people and the wanderers,
  the radio's answers and no headquarters film after, both films as
  recorded with their events, back where they stood, not again, skipped,
  the place not shown again, never elsewhere; the radio's last step now its
  line; 16 mutations caught: 14 of the new engine's code and catalog, 2 of
  the export's), the all, doors, tour and cast self-tests, test_world and
  test_panel (ASan/UBSan), a fresh mansion export (repeated: identical),
  Zak's and Monkey Island's exports with and without it identical (239
  files), test_startup, test_world_setup and the full data suite (with
  0260-0262). Not tested on an iPhone.

## Patch 0264 — fixes from a review of 0257 and 0261-0263: Atlantis things kept untouchable, the ending kept when its film is cut short, the meteor no longer following

- Fate of Atlantis: pulling or using 492 in room 42, or opening or picking
  up 1254 in room 97, showed 495, 498 and 1245 in a later picture, and the
  rule that a thing shown so becomes touchable made them touchable; the
  original keeps them untouchable (a probe of each thing's class after
  every answer). They join the table of things kept untouchable. A new
  self-test check holds the table to the game: a thing the new engine makes
  touchable must have answers of its own from the picture shown (the
  export records answers only for things the game makes touchable), and a
  kept one none; leaving the rows out fails, naming all three.
- The ending (0263): the lab switch was set off and saved before the
  ending's film started, so a film cut short (another character chosen, a
  menu, the app stopped) lost the ending for good (the film plays only with
  the switch on). When a film's end starts another, its thing's picture is
  now left to the second film's end (or set at once if that film cannot be
  shown); seen or skipped, the switch ends off and the ending is not played
  again.
- A Purple Meteor asked along by the chat kept following, and appeared in
  every place entered, after the police took the meteor; a cast member a
  timed event takes now stops following.
- Fate of Atlantis's and the Last Crusade's Use waits for a second thing on
  classes 1 to 4, not 1 to 3, as their verb scripts' helpers try (no
  exported thing has class 4 alone, so no file changes).
- Checked and found right: 0262's export-only guards (the array read cost,
  the never-made array) only while exporting; the radio and police states
  saved and not fired twice; the tube and socket rules.
- Not changed: turning the lab switch off before the police come still
  leaves no way to the ending (it needs a kept "ending seen" flag).
- Tests: the verbs self-test (new: the kept-untouchable table against the
  answers, the ending's film cut short, the meteor no longer following;
  each fix undone fails), all, doors, tour, cast, follow, talk, camera and
  wander self-tests, test_panel and test_world (ASan/UBSan), a fresh export
  of the mansion, Atlantis, the Last Crusade and The Curse of Monkey Island
  (identical to before), test_startup and the full data suite. Not tested
  on an iPhone.

## Patch 0265 — fixes from a review of 0258 and 0260: Give to someone where the cast stands them, two-thing answers whole, a stale colour

- Giving a thing to someone the game's cast places in another room than the
  export found them in (Monkey Island's monkey in room 20, recorded in room
  21; four more in Monkey Island 2, two in Day of the Tentacle, Fate of
  Atlantis's and the Last Crusade's) found none of their answers: "No,
  thanks." and nothing used up. The new engine now looks where the person
  is first, then in the cast's rooms, then in every room the things file
  has them in, their own answer to that thing first, else their usual one.
- Two-thing answers (0260) were read with the reader from before SVO9,
  which drops other things set to a picture past the second (Monkey Island
  2's rooms 22 and 38: 7 answers); they are now read whole, their lines
  said by who says them as one-thing answers are.
- A line said by no one left its colour behind: the next notice (the wall
  safe's keypad digits) was drawn in it. A place entered and a close-up's
  notice now reset it.
- Checked and found right: the SVO9 parser (3500 damaged files from the
  real exports: no crash, every one read or refused whole), the line queue,
  Sam & Max's icons carried and kept, Day of the Tentacle's Give answers
  (all its own out-of-reach check at the game's start).
- Noted, not changed: a line by someone not on stage, or wearing a costume
  the cast does not know, is said by the one played (Full Throttle's
  bartender in room 54 among them); all two-thing lines are said by the one
  played.
- Tests: the verbs self-test (new: Give where the cast places them in five
  games; two-thing answers setting another past its second picture; each
  fix undone fails), the all, doors, talk and keep self-tests, test_panel
  (ASan/UBSan), test_startup and the full data suite. Not tested on an
  iPhone.

## Patch 0266 — the lab's switch from either position, Dr Fred's other cut-scene, and the ending seen once (mansion export version 40, state "SVS7")

Removes a dead end 0263 left that the original does not have: the lab's
switch (room 51, object 176) turned off before the Meteor Police took the
meteor left no way to the ending in the new engine (its film played only
from "on").
- What the original does (scripts 126 and 63, read with descumm, nothing
  copied): the switch's script is the same for Push, Pull, Use and Turn
  off and does not read its own state, so it runs each time, on or off,
  and starts Dr Fred's cut-scene in his lab (script 126) after its wait.
  With the meteor still there it is a cut-scene in his lab after which
  nothing else follows; turning the switch again plays it again. Once the Meteor Police have taken the meteor
  (variable 162 at 3, script 43, which does not read the switch), the same
  script takes the other branch and starts the ending (script 63), from
  either position. The original restarts the game after the ending.
- The new engine now does the same. The switch's films are shown from
  either picture (kWorldCloseUps' `from` -1). With the meteor still there
  the switch plays Dr Fred's other cut-scene as a film (his lab, room 30;
  a new close-up record, its events on their recorded ticks; a tap skips
  it), then the player is back where they stood with the switch off and
  nothing following. The film plays again each time the switch is used.
  Once the meteor is taken, the switch, on or off, plays Dr Fred's film
  and then the ending's, as in 0263. So the ending can be reached in
  either order.
- Never again once seen: the ending's film is marked `once`. When it ends
  (seen through or skipped), the new engine keeps it as seen in its state
  file, and from then on neither it nor Dr Fred's film that leads to it is
  shown again, whatever the switch's picture. The switch then answers as
  its own script does. An ending left before its end (another one played,
  the app stopped) is not seen, so 0264's rule holds and both films play
  again.
- State file "SVS7" adds the films seen once for good after the timed
  events (u16 count; s16 game, s16 room, u16 thing, s16 scene). Every older
  version still loads; an older one has no films seen, so an ending seen
  under 0263-0265 can be seen once more. Damaged entries are let go: one
  that is not such a film, of no game, of no place, or listed twice.
- Catalog: kWorldCloseUps gains `once` and `from` -1 and a third row for
  the switch (Dr Fred's other cut-scene: `timed` -42, so it is shown only
  until the meteor is taken). Two rows of the same thing and scene are
  told apart by their order. The export records the later row only after
  each earlier one, and the new engine reads the nth record as the nth
  row. The export refuses a film without `then` whose end starts another
  of its films' `then` script, so the other cut-scene cannot be recorded
  as the ending's branch (checked: with its `timed` made 42 it is refused).
  The things file stays "SVO8": one more close-up record (the count byte
  and 426 bytes, nothing else changed). Every other mansion file and every
  other game's export (1126 files of all eleven others) is byte for byte as
  before.
- Not modelled: the self-destruct countdown (script 123, started when the
  kid meets Dr Fred in his lab, still running through his other cut-scene
  in the original), Dr Fred pacing his lab after it, the meteor picked up
  once the switch is off (and the endings that follow from it), and the
  restart after the ending. 0263's other notes stand.
- Tests:
  - The verbs self-test, with these new checks:
    - Before the meteor is taken, the switch plays Dr Fred's other film as
      recorded (14 events), back where they stood, nothing following, and
      again from off.
    - The switch turned off first is kept through a save and reload. Once
      the meteor is taken, from off, Dr Fred's film and then the ending's.
    - The ending, once seen, is kept through a save and reload and never
      plays again from off or on, in either order.
    - An SVS6 state is read with none seen, and damaged entries are let go.
    - The SVS4 and SVS5 older-state checks now cut an SVS7 file.
  - Mutations: 17 of 17 caught (12 of the new engine's code, 5 of the
    catalog). Two of the export's checks were also seen to fire: the other
    film recorded as the ending's branch is refused, and a row after an
    unrecorded one of its thing and scene is left out.
  - The verbs self-test with sandbox.cpp and scumm.cpp under ASan/UBSan:
    clean.
  - The all, doors, tour, cast and keep self-tests, and keep then resume
    (an SVS7 state).
  - test_world, test_panel and test_stage (ASan/UBSan).
  - A fresh mansion export, and every other game's export with and without
    the change: all eleven others identical, 1126 files.
  - test_startup, test_world_setup and the full data suite (with 0267).
  - Not tested on an iPhone.

## Patch 0267 — what answers make touchable or untouchable, recorded and kept (things file "SVOA", state "SVS8")

From the fourth round's reviews: the record could not say that an answer
makes a thing touchable or untouchable (the originals' scripts change
object classes), so the new engine guessed (0251's rule that a thing shown
by another's answer becomes touchable, with 0255's table of exceptions) and
did nothing for answers that make a thing untouchable.
- Things file "SVOA" (SVO9 plus touches; written for every game with
  answers, the mansion and Zak included): an answer says whether it made
  its own thing touchable or untouchable, and each other thing it touched
  whether it was made touchable or untouchable, and whether that is all the
  answer did to it. Out-of-range values are refused, and so are these bits
  in an SVO9 file.
- The export records the untouchable class (or, in the oldest games, the
  untouchable state bit) of every thing before and after each run, one-
  and two-thing answers alike; a thing an answer merely leaves as it was
  is kept only if some answer really changes it.
- The new engine keeps, per thing, touchable or untouchable as the answers
  left it, saved in its state ("SVS8"; SVS1-7 still load: in the five games
  that guessed, things an older state had in another picture are kept as
  guessed, so they behave as they did). The guess and its table now apply
  only to older things files and to things kept as guessed.
- Answers that touch something: Monkey Island 254, Monkey Island 2 89, Zak
  92, the mansion 67, Fate of Atlantis 61, The Curse of Monkey Island 36,
  Day of the Tentacle 34, The Dig 24, Sam & Max 17, the Last Crusade 13,
  Full Throttle 10. The reviews' 18 known cases (The Dig's ten, Full
  Throttle's five, Atlantis room 1 object 22, Sam & Max room 25's two)
  behave as the originals.
- Every scene, character and panel file is byte for byte as before; only
  things files and their markers change (the mansion v41, Monkey Island 2
  v31, Monkey Island v30, Zak and Day of the Tentacle v29, Sam & Max, The
  Dig, Full Throttle, Atlantis and COMI v28, the Last Crusade v27).
- test_sandbox_engine.py now runs the new engine with a fixed random seed,
  so its self-tests' counts are the same from run to run.
- Not done: the mansion's mark-reading answers say nothing about touch;
  things that start untouchable and are made touchable later have no
  answers of their own in five games (they answer by the plain rules).
- Tests: test_panel (ASan/UBSan; new: SVOA read whole, the bridge calls,
  the bits refused in SVO9, every truncation, out-of-range shapes), the
  verbs self-test (new: every touched thing kept as recorded and a thing or
  not afterwards as the original leaves it, in all eight later games; the
  18 known cases; old states kept as guessed), the doors and other
  self-tests, fresh exports (two identical), test_startup, test_world_setup
  and the full data suite. Not tested on an iPhone.

## Patch 0268 — fixes from a review of 0266 and 0267: the lab's switch works once, from on, as the original's; the shower curtain's touches

- 0266 was wrong about the original: the lab switch's code (room 51,
  object 176; one entry for Push, Pull, Use and Turn off) runs only while
  the switch is on, sets it off and starts Dr Fred's script once; from off
  it does nothing, and nothing ever turns it on again (every script was
  checked). So turning it off before the police come leaves no way to this
  ending in the original too. 0266 made both of its films play from either
  picture, replaying Dr Fred's other film each time and reaching the ending
  from off. Both films are shown only from on again, as 0263 had them;
  0266's once-seen list and its state are kept as a safeguard.
- The bathroom's shower curtain (room 24, its parts moved as one): its
  touch records (0267: the hidden parts untouchable while the curtain is
  aside) were never applied, because things moved as one return before
  answers are applied; the hidden parts still caught taps over the bare
  wall. They are applied there now.
- Found, not fixed: things a mansion one-thing answer gives (a tape taken
  out of a deck, the record off the phonograph) are not recorded, so they
  are lost; Turn on on the switch turns it off by the plain rules; doors a
  record makes untouchable can still be walked through; the original's
  ending branch if the police come within the switch's wait.
- Tests: the verbs self-test (new: the switch from off does nothing, from
  on plays the films, in both orders; the curtain's hidden parts not things
  while aside; each fix undone fails), the doors, all, tour, cast, keep,
  rides, follow, talk, walk, moves and camera self-tests, test_panel,
  test_stage and test_world (ASan/UBSan), test_startup and the full data
  suite (with 0269). No exported file changes. Not tested on an iPhone.

## Patch 0269 — a thing held from the inventory used on a thing or given to someone: Sam & Max, The Dig, Full Throttle and The Curse of Monkey Island (their export version 29)

From the fifth round: the games without a verb panel answered a thing from
their inventory used on another by the plain rules.
- How each game makes that sentence (read with its own scripts): Sam &
  Max's box, its use or pick-up pointer, then a tap; The Dig's grid, a tap
  on the thing, then a tap; Full Throttle's skull, Curse of Monkey Island's
  chest, the same. A new table names each game's held-thing variable and
  verb. The export plays every carriable thing on every touchable thing and
  person in their exported places through the game's own sentence, the
  place restored before each, and files the answers as 0256 and 0260 do
  (each target's usual answer once; for Full Throttle and Curse of Monkey
  Island, whose held things mostly answer the same whatever they are used
  on, each held thing's own usual answer too).
- Sam & Max 499 answers (78 its own), The Dig 512 (236 own), Full Throttle
  18, The Curse of Monkey Island 659 (488 own; carriable things with no
  picture of their own in the scene are left out, as the new engine cannot
  carry them).
- The new engine: a tap on a thing in the box holds it, drawn as the
  pointer, and the box shuts; the next tap on a thing or a person makes the
  sentence and the recorded answer is given; a right click, a tap on the
  floor, opening the box or another place lets it go. A press held while a
  thing is held opens no coin.
- Every other game's exported files are byte for byte as before; one-thing
  answers are unchanged in these four.
- Not done: things filed under ones the Curse of Monkey Island keeps
  untouchable at its start (50 answers, reachable only once another answer
  makes them touchable).
- Tests: test_panel, test_world, test_stage (ASan/UBSan; new: the held
  pointer), the verbs self-test (new: every two-thing record replayed
  through each game's own controls, named when taken, drawn as the
  pointer, answered as recorded; letting go each way; Sam & Max 498 of
  499, The Dig 512 of 512, Full Throttle 18 of 18, COMI 609 of 659; 11
  mutations caught), all other self-tests, a fresh export (two identical),
  test_startup, test_world_setup and the full data suite. Not tested on an
  iPhone.

## Patch 0270 — who says an answer's line, in the new engine (tentacle export version 30, monkey 31, monkey2 32, atlantis 29, indy3 28)

From the fifth round's reviews.
- A line by someone not on the stage, or by someone the cast does not know
  in that costume, was said by the one played, in their colour: Full
  Throttle's bartender in room 54 (172 lines, all said as Ben's), and lines
  in Day of the Tentacle, The Dig, The Curse of Monkey Island and Monkey
  Island 2; Sam & Max's Max where he was not following. Such a line is now
  told over the place in the speaker's own colour, as a line by no one is;
  a line by someone here is said over them, as before; only the one
  played's own lines are said by them.
- Two-thing answers recorded every line as the one played's. Day of the
  Tentacle's, both Monkey Islands', Fate of Atlantis's and the Last
  Crusade's now record who says each line, as their one-thing answers do
  (someone given a thing answers over themselves); 0269's held-thing
  answers already did.
- 1379 of Day of the Tentacle's two-thing answers whose only line the
  original never shows (another kid's, not in the room: the game's own
  speech skips an actor not in the room) are no longer recorded; the
  target's usual answer is given there, as 0258's rule does for one-thing
  answers.
- Only those five games' things files change; every scene, character and
  panel file is byte for byte as before.
- Not done: the speaker's position as the original shows it; a table of
  people the cast knows by another costume (a few in Day of the Tentacle,
  The Curse of Monkey Island and Full Throttle).
- Tests: the verbs self-test (new, per later game: lines by someone else
  said over them or told over the place in their colour, never by the one
  played; two-thing answers' speakers; a check of the rule not depending
  on the data; undoing the rule fails in seven games), the all and doors
  self-tests, fresh exports (two identical), test_panel, test_world,
  test_startup and the full data suite (with 0268 and 0269). Not tested on
  an iPhone.

## Patch 0271 — Loom's things answer as the original's, in the new engine (loom export version 27)

The last of the twelve games: Loom's things file, which used to be left
empty, now places 39 places' 559 things and records their answers.
- The export plays each thing through Loom's own input script, with Bobbin
  holding the distaff as the game gives it: a tap on the thing (where the
  game itself finds it), a second tap at once (the look), and each draft's
  four notes on a thing a tap has chosen, forwards and backwards. The
  first tap runs to its end first and is not part of the draft's answer.
- 4060 runs gave 3537 answers for 66 things in 28 places: 6 taps, 108
  second taps, 2028 drafts forwards and 1395 backwards. 637 lines are
  someone else's, 5 answers change a picture, 137 set other things and 101
  make things touchable or untouchable. Not recorded: runs where no tap
  finds the thing, drafts on things a tap does not choose, runs that leave
  the place, and those that say and change nothing.
- The things file is "SVOA" as the others' (kinds 1 tap, 2 second tap,
  32-63 drafts, backwards adding 16). Catalog: Loom's distaff rows gain
  what a tap finds, chooses and holds.
- The new engine plays a tap's answer on arriving at the thing, a second
  tap's record (or the plain name as before), and a draft's record; with
  none it says "Nothing happens." (the new engine's own words; the
  original shows nothing), and "I can't reach that." out of reach. Older
  caches without answers keep the old Opening and Closing.
- From its review: a draft played while the one played is still walking
  to a thing just tapped took the place of that tap's answer (in room 18,
  object 374's long exchange and what it opens were lost). As Loom's own
  distaff, which plays nothing short of the thing chosen, the draft now
  plays nothing there ("I can't reach that."), and the walk and the tap's
  answer go on.
- A sanitizer fix: an empty copy of room variables, reached first by Loom,
  is guarded in the export's two shared put-backs; nothing changes for the
  other games.
- Not done: drafts are all playable from the start (learning them is not
  modelled); things the game would not choose can still be chosen and
  answer "Nothing happens."; a second tap made before arriving skips the
  first tap's answer; any new input cuts a long answer short, as in every
  game here, where Loom's original plays it as a cut-scene; answers are as
  at the export's start.
- Tests: the verbs self-test (all 3537 Loom records replayed through its
  own controls, 287 touches kept, speakers, a draft played on the way to a
  thing tapped), the other self-tests,
  test_panel (a new Loom case) and test_world under ASan/UBSan, fresh
  exports (two identical; every other game's files byte for byte as
  before), test_startup, test_world_setup with Loom, and the full data
  suite. Mutations: 12 of 13 caught; the review's fix
  undone fails. Not tested on an iPhone.

## Patch 0272 — doors an answer makes untouchable are shut in the new engine, as their games shut them

From the fifth round's reviews (0268's "found, not fixed"): a door a
recorded answer makes untouchable was still a door in the new engine. A tap
there went through it, and with a verb chosen the tap walked through instead
of using the verb.
- What the originals do (read with their own scripts, nothing copied): an
  untouchable door can't be tapped, and none of these has another way
  through.
  - The Dig: the way down under room 19's chest, shut with the chest; the
    four light bridges to room 77, shut by any turn of their lens, which
    also switches off their power elsewhere.
  - Fate of Atlantis: room 48's metal door, once the ladder is taken back
    (its walk box off too).
  - Zak: room 25's stairs, put away with the lever (walk box locked).
  - The mansion: the pool ladder, with the pool filled.
- The new engine now does the same. Such a door is no door: a tap there,
  with or without a verb, walks to that spot, and going through it is
  refused except on the tour's way. It is a door again once another answer
  makes it touchable, and it is kept in the state (SVS8, unchanged).
- Three doors whose games shut them only in a state the new engine doesn't
  play keep their records aside and stay doors: Full Throttle's room 54 way
  out (while the toy car is driven), Monkey Island's room 48 path (from the
  far side of the cable), Sam & Max's room 27 sky car (which comes and goes
  on its own).
- Doors their games start untouchable are doors from the start, as before.
- Not done: Atlantis's record of the stairway picked up doesn't give the
  ladder back, so the metal door stays shut until the ladder is picked up
  again where it lay. The Dig's light bridges have no answer here that
  opens them again.
- Tests: the doors and verbs self-tests (235 records on 36 doors, each
  before and after it, with a verb chosen, refused, kept through a save and
  load, a door again once made touchable; the three set aside; 9 mutations
  caught); all, tour, rides, follow, walk, moves, talk, cast and camera
  unchanged; test_startup, test_sandbox_engine.py and the full data suite
  (with 0271). No exported file changes. Not tested on an iPhone.

## Patch 0273 — the world export runs each game as a player's, whatever debug level logs it

From the review of 0269 and 0270: an export started with a debug level (`-d`)
recorded other answers than one started without. The engine sets each
game's own debug-mode variable from the debug level, and some scripts read
it: Monkey Island's room 14, object 176 (Turn on) starts a debug script
instead of its usual answer, so two records were missing from such an
export. That was the "stale" pair noted in 0271's work, not machine load.
- The export now keeps the game's debug mode off for its whole run and puts
  the engine's back after. An export without `-d` already ran this way, so
  no export version changes and every exported file is byte for byte as
  before.
- test_world_setup.py also sets a game up with and without
  `--debuglevel=1` and requires every file written to be the same.
- Tests: the unfixed export at `-d1` fails the new check with Monkey
  Island's things file, the fixed one passes (Monkey Island 180 files,
  Loom 125); a full `-d1` export of the eleven other games matches the
  cache file for file; test_startup and the full data suite. Not tested
  on an iPhone.

## Patch 0274 — what the mansion's one-thing answers give, and verbs a thing does not answer (mansion export version 42)

Two dead ends and a wrong answer in the new engine, against the original's
scripts (read with descumm, nothing copied).
- Things a one-thing answer gives were never recorded. Picking the tape up
  out of a deck (rooms 3, 17 and 20) took it away and gave nothing, so the
  cassette was lost for good; the same for the record off the Victrola,
  the stamps pulled off the package and the radio's batteries. The export
  now records what the kid has after an answer that it did not have
  before, as the two-thing answers already did (22 records).
- The Victrola gives back the record that was put on it (32 or 188): where
  an answer gives one of several things that could have been put in, the
  new engine gives the one put in now (gone from its place, carried by
  nobody).
- The radio opened while carried gives its batteries: a new reader (room
  2, object 142, Open) is recorded with the thing played as its own
  pick-up leaves it (catalog: `picked`).
- A verb of a pair (open and close, on and off, push and pull) that a
  mansion thing's script does not answer, where it answers the other,
  changes nothing and says the plain refusal, as the original's own
  default does. Before, Turn on turned the lab's switch off; 61 such pairs
  (paintings closed, buttons pulled, bushes and the grate pushed, breakers
  opened).
- Not done: answers that hand the action to another thing (turning the
  tapes or the record on should turn the deck or Victrola on; opening the
  radio where it lies should pick it up) still do nothing; repeats the
  original refuses (pulling the package again gives the stamps again);
  verbs on carried things other than Read; doors that answer only one
  side; Zak and the later games may still flip a picture for a verb they
  don't answer. The hamster, the quarters and the demo tape are recorded
  as given but start hidden, and no recorded answer shows them yet.
- Tests: the verbs self-test (new: 29 of 37 giving records replayed with
  the given thing carried, the cassette back out of all three decks, the
  Victrola's two records, the stamps, the radio's batteries, 56 of 61
  unanswered verbs change nothing, the switch's Turn on plays no film);
  mutations; ASan/UBSan; every other game's export byte for byte as
  before, two mansion exports identical; the other self-tests unchanged;
  test_startup, test_world_setup, test_panel, test_world and the full data
  suite. Not tested on an iPhone.

## Patch 0275 — a debug level only logs; the games' own debug mode stays off, as on a phone

ScummVM turns a debug level (`-d`) into the original game's own debug mode,
which its scripts read. Our tests start the app with a debug level for its
log, so Story-mode tests were not playing every game as a phone does
(found with 0273).
- What changed with it (read with descumm, nothing copied): Monkey Island
  left out a script at boot that draws a random number each frame, so it
  played differently from the first frame, and answered some things
  otherwise (room 14 object 176, room 19 object 261); Day of the Tentacle,
  Full Throttle and The Curse of Monkey Island took keys as debug keys and
  dropped their usual ones. Monkey Island 2's checks need more than a
  debug level; Fate of Atlantis, Sam & Max and The Dig don't read it;
  Loom, the Last Crusade, Zak and the mansion have no such variable.
- Now the game's debug mode stays off whatever the debug level, unless
  `scummverse_game_debug_mode=true` asks for it (as stock); a boot param
  still turns it on. A phone, which has no debug level, is unchanged.
- test_story_engine.py shows each start's debug mode and fails any start
  with it on; test_story_differential.py checks that neither our build nor
  stock 2.9.1 is given a debug level.
- Tests: test_story_engine.py (every game, every start with debug mode
  off; the old engine fails it on Monkey Island); our build given a debug
  level now matches stock 2.9.1 frame by frame for Monkey Island, Monkey
  Island 2, Day of the Tentacle and The Curse of Monkey Island (with the
  opt-in it differs again, as stock); every export byte for byte as
  before; test_startup, test_world_setup and the full data suite. Not
  tested on an iPhone.

## Patch 0276 — things used up stay gone, and Fate of Atlantis's ladder comes back as itself (atlantis export version 30)

Checking 0272's note on room 48: picking up the stairway already gives the
ladder back (the tool that listed the record showed only things with a
touch); the loop works. Two other bugs were found on the way.
- In every game, a thing an answer used up could be picked up again where
  it had lain: putting the ladder on room 48's stairway, then Pick up where
  it was, gave a second, invisible ladder, the first staying on the
  stairway. In the originals, picking a thing up makes it untouchable
  there and using it up doesn't undo that. The new engine now does the
  same; it is kept in the state (SVS8, unchanged), and an answer that makes
  it touchable or gives it back still does. Things so: Atlantis 11, The
  Curse of Monkey Island 6, The Dig 6, the Last Crusade 1, Monkey Island 6,
  Monkey Island 2 7, Sam & Max 4, Day of the Tentacle 12, Zak 8 (the
  mansion's plain rules already refused them).
- Fate of Atlantis's room 18: the ladder put in the hole (object 200) had
  no answers, so picking it up gave a ladder that worked nowhere. The
  export now also plays the things an answer of two reveals, from the
  picture it leaves them in (Atlantis and the Last Crusade; 106 more
  Atlantis records), so picking it up gives the ladder back, as the
  original does. No other game's export changes.
- Correction to 0272's notes: room 48's metal door does open again; the
  stairway picked up gives the ladder back.
- Not done: The Curse of Monkey Island's things revealed by answers of two
  (playing one overfills its engine's queue of texts and stops the
  export); things revealed by any answer in Monkey Island, Monkey Island 2
  and Day of the Tentacle; answers that both change a given thing's
  picture and give it. Found, not fixed: the panel export reads one byte
  past a verb name's end on Atlantis's panel (an older bug, its own patch).
- Tests: the verbs self-test's new check plays every loop where a thing is
  given back and used up again (8 of 10, 2 not loops, 0 failed; room 48's
  door open, shut, open; a save and load after every step; with the fix
  undone all 8 fail); all sandbox modes; two Atlantis exports identical,
  every other game's files byte for byte as before; test_panel, test_stage,
  test_world, test_startup, test_world_setup with Atlantis and the full
  data suite. Not tested on an iPhone.

## Patch 0277 — a verb a Zak or later-game thing doesn't answer changes nothing in the new engine

Zak's and the later games' things files keep every answer of their own
sentences that says a line or changes something, and none that says and
changes nothing or takes the player to another place. For those verbs the
new engine used its plain rules, and so changed things the originals never
change (read with descumm, nothing copied): 114 choices in Zak and seven
later games, 74 where the original says nothing and 40 where it goes
elsewhere. For example, Zak's shut drawers (room 1, objects 92 and 94)
opened by Push; Monkey Island's 70/747 and 748 opened and turned on; Sam &
Max's things in rooms 7, 35, 37, 48 and 61 taken by Pick up.
- Now, where a thing has an answer of another verb from the picture it is
  in and none for the verb used, and the plain rules would change it,
  nothing changes and the plain refusal is said (where the original says
  nothing at all). Full Throttle's 56/305, which its game answers with
  nothing at all, is listed by name.
- 0274's rule (a verb of a pair a thing's script doesn't answer changes
  nothing) now also holds in Zak, both Monkey Islands, the Last Crusade and
  Fate of Atlantis: none of their recorded answers to such a verb changed
  anything. It doesn't hold in Day of the Tentacle, whose own script opens,
  closes and pulls such things (15/107, 23/164, 41/421).
- Things never played from a picture keep the plain rules. The Dig, The
  Curse of Monkey Island and Loom needed nothing.
- Not done: the 40 choices that take the player to another place in the
  original now change nothing here; going there would need the export to
  record it.
- Tests: a new verbs self-test check per game (each case changes nothing
  and says a line; the plain rules kept where they change nothing and
  where the thing was never played; each game's records against the rule's
  list), 10 mutations caught, ASan/UBSan; the all and doors self-tests
  unchanged; test_startup and the full data suite. No exported file
  changes. Not tested on an iPhone.

## Patch 0278 — what the mansion's answers hand on, things picked up first, repeats refused, verbs on carried things (mansion export version 43)

From 0274's "not done", against the original's scripts (read with descumm,
nothing copied).
- Some of the mansion's answers pass the action on to another thing, which
  the original's sentence script runs next; the export never ran it, so
  they did nothing. Now the tape in a deck turned on or off turns the deck
  on or off, the record on the Victrola does the same for the Victrola,
  the toilet opens its lid, the garage door's parts open the garage door,
  and room 10's inner front door opens its other half (56 records).
- A thing that can be carried, lying in its place, is picked up first when
  any verb but Read or Pick up is used on it, as in the original: opening
  the radio where it lies picks it up and gives its batteries; pulling the
  package at the front door picks it up and gives its stamps.
- Answers now depend on what was done before, as the original's scripts
  check: a deck turned on with its tape in, and the Victrola with a record
  on, play (not "no tape"); the tape can't be taken out while its deck is
  on (rooms 17 and 3), nor the record off the Victrola while it plays; the
  package refuses once its stamps are off, and the radio gives its
  batteries only once.
- Verbs on carried things (pull, open, turn on) answer as their own
  scripts do, not by the plain rules.
- From its review: a state kept before this patch with the package or the
  radio picked up but not opened refused the stamps and the batteries for
  good (the older pick-up showed the thing inside as taken out, which the
  new readers read as given); on loading, such a thing is put back inside
  when the thing it's in is carried, it isn't, and the envelope isn't
  stamped. And opened again where it gave, before leaving, the package and
  the radio repeated their giving line: a thing given from the place being
  played is now shown gone from it at once.
- Things file "SVOA": an answer can list a verb it hands on (an other's
  byte 16 alone, its kind in the picture byte); older readers leave these
  parts out.
- Not done: room 9's light pulled while the room is dark stays dark; what a
  tape records and which record plays aren't kept (a deck plays every tape
  as blank, record 32 doesn't break the vase, the Victrola never stops on
  its own); hand-offs that depend on another thing's picture are as at the
  game's start; hand-offs to doors use the new engine's door rules.
- Tests: the verbs self-test's new hand-off check (all 56 records play as
  the handed verbs would; decks, tapes, the Victrola, the radio, the
  package, carried things; opened again where they gave; an older state
  read back), 22 of 23 mutations caught, ASan/UBSan;
  test_panel (a new hand-off case) and test_world; every other game's
  export byte for byte as before, two mansion exports identical;
  test_startup, test_world_setup and the full data suite. Not tested on an
  iPhone.

## Patch 0279 — the export reads no further than a verb's name, and Loom's look taps the same thing

Fixes in the world export; no exported file changes in any game.
- Putting the sentence line's name back after the panel export read past
  the end of an 8-byte copy, in all five games with a sentence line (Monkey
  Island 1 and 2, the Last Crusade, Fate of Atlantis, Day of the Tentacle):
  the name is only codes that take a verb's or a thing's name from a
  variable, their arguments hold zero bytes, and the copy stopped at the
  first. The name is now copied whole, as stored (both places that did
  it).
- Loom: the look's second tap is skipped, and counted, when a click there
  no longer finds the thing (twice, room 18's object 374, already dropped
  before as leaving the place). The distaff's held-notes bound now uses the
  bit-variable count.
- Tests: every game exported twice, identical to each other and to the
  cache (1117 files), and once under ASan with no errors (the old code
  shows the over-read on all five); test_startup and the full data suite.
  Not tested on an iPhone.

## Patch 0280 — doors their games start shut stay shut in the new engine until the answer there opens them

Of the 286 doors the exports record as untouchable at the start, 15 are
read in their games' scripts as shut on arrival, with an answer in the
same place that opens them (nothing copied): Fate of Atlantis's room 48
metal door (until the ladder is used on the stairway) and room 52's
passage; The Curse of Monkey Island's rooms 15, 28 and 65 (two doors); The
Dig's way down under room 19's chest; the Last Crusade's room 53 door;
Loom's rooms 18, 33 and 35 (two doors); Monkey Island's forest place 209;
Zak's room 25 stairs (until the lever) and place 186's door (the plate).
- In the new engine they are no door until that answer is given: a tap
  walks there, with or without a verb, and there is no way through except
  on the tour's. Once opened they are kept in the state (SVS8, unchanged),
  and Atlantis room 48's door opens, shuts and opens again with 0276's
  ladder loop.
- Left as doors: two that Monkey Island's entry scripts open by the way one
  arrives (room 48's path, forest place 207), Sam & Max's sky car (as
  0272), Zak's place 188 door (its only way out; its opener is elsewhere)
  and the mansion's pool ladder (its own rule).
- The other 266 have no recorded opener the new engine can play (story
  steps, entry-script conditions, or unclear), so they stay doors from the
  start, rather than dead ends.
- Not done: Zak's place 186 door stays open after the plate, where the
  original shuts it again once the one who pushed walks off.
- Tests: the doors and verbs self-tests (15 shut, opened, kept through a
  save and load; those set aside or opened elsewhere stay doors; every door
  still walked through), 8 of 11 mutations caught (the other three make no
  difference with today's data); the other self-tests unchanged;
  test_startup and the full data suite. No exported file changes. Not
  tested on an iPhone.

## Patch 0281 — things an answer reveals answered in every game; a thing given no longer drawn where it lay (zak, samnmax, dig, ft, comi export version 30, tentacle 31, monkey 32, monkey2 33)

- A thing its game starts untouchable that an answer shows had no answers
  of its own in Zak, Sam & Max, The Dig, Full Throttle, Day of the Tentacle
  and both Monkey Islands, nor the five things The Curse of Monkey Island
  shows by answers of two; the new engine's plain rules took them instead
  (Monkey Island's room 41, 378; Monkey Island 2's room 12, 106; the
  Curse's room 69, 1164). The export now plays them in every game, from the
  picture the answer leaves them in, as for Fate of Atlantis (0261, 0276).
  Samples checked against the original's scripts with descumm, nothing
  copied.
- Talking to the Curse's 1164 filled its engine's queue of texts to draw
  and stopped the export; the export now lets those texts go each frame, as
  the game's own frame does. Normal play is unchanged.
- A thing an answer gave stayed drawn where it lay while carried, wherever
  the answer set no picture for it: answers of two (Monkey Island 2's map
  piece, room 48) and some answers of one (Fate of Atlantis's tube, room
  73). Answers of two now record the picture their game leaves the thing
  in, as answers of one do; where none is recorded, the new engine shows
  the thing's place as its own pick-up leaves it. Answers that already set
  the picture were right (126 of 126).
- More records: Monkey Island 98 of one thing; Monkey Island 2 78 of one,
  754 of two; Day of the Tentacle 146 of one; Zak 120; Sam & Max 8; The
  Dig 4 of one, 43 of two; Full Throttle 20; the Curse 15. Revealed things
  still with no answers are doors, nameless, or answered by nothing in
  their games. Every scene, character and panel file, and every file of
  the other four games, is byte for byte as before.
- Not done: the mansion's room 6, 172 (revealed from room 29); The Dig's
  pole (room 68, 466) is no longer used on where it lies, since it can now
  be carried; Monkey Island 2's 868 can't be carried here; Sam & Max's sky
  car's records depend on the order of the runs.
- Tests: a new verbs self-test check plays each revealing answer as a
  player would, then each answer of the revealed thing (523 of 523) and
  each answer that gives a thing (154 played, 0 failed); 5 mutations
  caught; ASan/UBSan clean for these changes; the all and doors self-tests
  unchanged; two exports identical; test_startup, test_world_setup and the
  full data suite. Not tested on an iPhone.

## Patch 0282 — the mansion's cassette records what the Victrola plays, and playing it back breaks what it broke (mansion export version 45, things file "SVOB", state "SVS9")

From 0278's "not done", against the original's scripts (read with descumm,
nothing copied).
- The new engine now keeps what the cassette recorded (the original's
  variable 157) and which record is on the Victrola (94), in state "SVS9".
  Every older state still loads; one with a record already on works out
  which.
- With the recorder and the Victrola both on, whichever goes on second,
  the cassette records the record. A deck plays the tape as recorded; only
  a blank tape says its line.
- Record 32 on the Victrola breaks the vase 300 ticks later, and the
  Victrola stops itself 72000 ticks after that; the old record breaks
  nothing and plays until turned off.
- The cassette with record 32 played in the living room: the windows break
  at 240 and 300 ticks, and at 360 the chandelier falls and the old rusty
  key in it can be picked up (it unlocks the dungeon door). The player
  stops itself at 18420. Turned off in time, or with the main power off,
  nothing breaks; turned on again, it starts over.
- A record put on the Victrola while one is on is refused with its line,
  as its script does; before (since 0274) it was used up, and taking the
  record off gave only it back, so record 32 could be lost for good (from
  the review).
- What such a script does after its waits is recorded by the export with
  its ticks and played on the new engine's clock (not while touring); it is
  kept through saves and dropped when the deck or Victrola is turned off,
  and leaves a carried thing alone (from the review: playing the tape again
  once the key was taken drew it under the chandelier while carried).
- Room 9's light pulled while the room is dark now turns it on. The
  recorder and the decks turned on with the main power off do nothing.
- Things file "SVOB" (the mansion's only: SVOA's records plus the answers
  played with each kept value, the values each answer leaves, and its
  later steps); catalog `kWorldKeptValues`, `kWorldValueReaders`.
- Not done: the piano recording (Syd or Razor) and the demo tape; the
  Green Tentacle hearing or being given a tape; a kid's line under the
  falling chandelier; mailing the cassette; a verb passed on by an answer
  of two things (the tape used on the stereo while it is on).
- Tests: a new verbs self-test check (the chain end to end in both orders
  with saves and loads between steps, the old record, a blank tape, turned
  off in time, restart, power off, room 9's light both ways, an older
  state); 19 of 19 mutations caught, and the
  review's two; ASan/UBSan; test_panel (SVOB); every
  other game's export byte for byte as before, two mansion exports
  identical; the all, doors and keep/resume self-tests unchanged;
  test_startup, test_world_setup and the full data suite. Not tested on an
  iPhone.

## Patch 0283 — answers that take the one played to another place, in the new engine (tentacle export version 32)

From 0277's "not done" (choices that go elsewhere in the original changed
nothing here) and 0271's (Loom's runs that leave the place).
- The export now follows each run of one thing that leaves its place (Zak
  and the ten later games). A plain room change (no cut-scene on, the
  player's hold kept, the same one played standing in the room shown, a
  place of the game exported) keeps its lines and what it did before
  leaving, plus where the one played ends up and the way they face, found
  by playing the run on until it settles there. Every other run is left
  out, as before.
- Of 362 such runs, one is plain: Day of the Tentacle's room 23, the door
  164 used once open, whose game hands the walk on to its way out 166, to
  room 21 (read with descumm, nothing copied). By game: Zak 28, Monkey
  Island 14, Monkey Island 2 21, Loom 124, the Last Crusade 60, Fate of
  Atlantis 0, Day of the Tentacle 11, Full Throttle 18, The Dig 56, the
  Curse 30; the rest are cut-scenes, close-ups, views of another room with
  the one played left behind, or rooms the export doesn't have.
- Things file "SVOA"/"SVOB": an answer may end with an other whose byte
  after is 32 alone (the place, x, facing) and one with 64 alone (the y);
  they are read into the answer, not its others, so older readers leave
  them out.
- The new engine plays such an answer, then, once its lines are said,
  takes the one played there as a door does: those following come along,
  it is kept, the one played stands at the spot recorded facing its way,
  and where no door leads back the arrow back appears. Any other way taken
  first lets it go. 0277's refusal stays for the rest.
- Not done: two-thing answers that leave; Sam & Max's and the mansion's
  exporters; runs that come back where they began; room 23's way out
  (166) is still no door in its map (adding it would make the door a map
  door and drop its own answers, this one included).
- Tests: test_panel (new cases, SVOA and SVOB, 4 mutations caught) and
  test_world under ASan/UBSan; a new verbs self-test check (1 of 1, 7
  mutations caught); the all, doors, tour and follow self-tests unchanged;
  two exports identical, every other file byte for byte as before;
  test_startup and the full data suite. Not tested on an iPhone.

## Patch 0284 — the world export puts the whole game back before each run, so no answer depends on the runs before it (export versions: maniac 46, monkey2 34, monkey and tentacle 33, atlantis, zak, samnmax, dig, ft and comi 31, indy3 29)

- Found: played backwards (`scummverse_export_order=reversed`, for tests
  only), the 0281 export recorded otherwise in every game but Loom, and
  Fate of Atlantis's stopped altogether. Each run's put-back covered only
  variables, object pictures, owners and classes and what was carried;
  everyone's place, clothes, walk and talk colour, the carried things'
  code, arrays, verbs, text settings, camera, palette and more were as the
  runs before had left them. In Zak's room 4 every other run arrived in
  room 16; Sam & Max's sky car was set by whichever Give to Max ran first.
- Now the whole game is put back before each run (`ScummverseKept`):
  actors as a save keeps them, the carried things' code, arrays, verbs and
  verb names, text and scale slots, the camera, charset colours, palette,
  pointer, user and talk state; the cut-scene stack is cleared.
- Pictures asked for a thing not yet revealed are asked once it is
  revealed. Fate of Atlantis's actor 11, whose costume can't be loaded,
  wears none. In the mansion, a wait of a minute or more of game time is
  its game's timed event, not the answer (Ed's walk), so the fridge and the
  tap answer as before. The Dig's Brink and Maggie are known by their cast
  costumes (`kWorldSpeakers`), so Give to them answers. Two UBSan reports
  (0-byte copies of room variables) are fixed.
- Films: each film's part shown is now where the original's own camera
  stands at its first line or picture change, with the kid standing at the
  thing first and the camera following, and the ending played as the
  original plays it (Dr Fred's film, then the ending from its end). Dr
  Fred's lab films now show his side of the lab (left 144, was 0 or 280
  left over from other runs); the ending 272 (was 280). The keypads, the TV
  film, the telescope and the police film are as before.
- Result: every game's things file is the same answer for answer forwards
  and backwards; two exports identical; 11 things files change (not
  Loom's) and no other file. Answers now: mansion 1428, Zak 7162, Monkey
  Island 11323, Monkey Island 2 9639, the Last Crusade 4851, Fate of
  Atlantis 6082, Day of the Tentacle 8287, Sam & Max 2006, Full Throttle
  1078, The Dig 862, the Curse 3658. Monkey Island 2's room 60 no longer
  has Guybrush in another costume left by an earlier run; Sam & Max's Give
  to Max answers in every place; the Curse's Give to people in 7 more.
- Not done: other games still wait out long waits within a run.
- Tests: test_world_setup.py also sets each game up in reversed order and
  requires the same answers; sanitizer exports clean; the sandbox verbs,
  all and doors self-tests pass; test_startup and the full data suite. Not
  tested on an iPhone.

## Patch 0285 — the export has the one played in the place as it starts (export versions monkey2 35, monkey and tentacle 34, zak, dig and ft 32, indy3 30)

From the review of 0283 and 0284.
- Putting the whole game back before each run (0284) also put the one
  played back in the start's place, so a place's own scripts read them from
  elsewhere as it started: Monkey Island 2's room 60 read another place's
  walk box and took every verb on its planks for a climb (55 answers fewer
  than 0283's).
- Older, from the same cause: a place whose scripts have the camera follow
  the one played (the Last Crusade's 7 and 179-183, Day of the Tentacle's
  30, Monkey Island 2's 50 and 51, Zak's 220 and 12, Monkey Island's 32,
  Full Throttle's 66) had no answers at all.
- Now each run arrives with the one played standing at the thing it uses,
  and the camera ends where the place's scripts sent it (the SCUMM Bar's
  important-looking pirates keep their lines). Where the place's own
  scripts take them away standing there (Zak's 4 at 152, Monkey Island's 3
  at 44), the place is arrived at as 0284 does.
- The put-back now leaves no cut-scene running (none, not slot 0) and
  keeps the screen's scroll with the camera.
- Result: 7 things files change: Monkey Island 2 +308/-28 (room 60 back to
  0283's answers), Zak +245, Monkey Island +62, Day of the Tentacle
  +630/-16, the Last Crusade +5174/-432 (usual answers now filed per
  second thing), Full Throttle +20, The Dig +1. Loom, Fate of Atlantis, Sam
  & Max, the Curse and the mansion are as before; every other file byte for
  byte the same.
- Tests: exports forwards and backwards identical; a sanitizer export of
  every game clean (ASan, UBSan, LSan); the sandbox self-tests (verbs, all,
  doors, tour, follow, keep then resume); test_sandbox_engine.py's new
  check that records needing the one played in the place are there, and
  lower minimums for answers left to the plain rules; test_startup,
  test_world_setup and the full data suite. Not tested on an iPhone.

## Patch 0286 — the mansion's music in the new engine (the piano, the Green Tentacle, his demo tape, a tape mailed and its reply, the chandelier's line), and its endings checked route by route (mansion export version 47, things file "SVOC")

From 0282's "not done", against the original's scripts (read with
descumm, nothing copied).
- The piano (room 17) played by Syd or Razor while the recorder records
  with the cassette in it records the piano on the cassette; anyone else
  only gets a line. Picking up the Green Tentacle's demo tape gives the
  cassette back as his demo tape.
- The Green Tentacle's stereo turned on with a tape in it while he is
  there, or the tape given to him: he answers what is on it as the original
  does (the piano: his lines and his demo tape shown; a blank tape or the
  old record: a line; his own tape: the kid's line).
- Mailing a tape: the cassette in the steamed-open envelope, addressed and
  stamped, posted in the mailbox with the flag up; after the time the
  original waits, a reply is in the mailbox (a contract for the Green
  Tentacle for his demo tape, for the kid for the piano tape, nothing for
  anything else), which can be picked up and read.
- A kid standing under the chandelier as it falls says the original's
  line; a tape put in the stereo while it plays plays.
- Catalog: value readers take whose answer a row is (`kids`), the marks it
  reads, and cast members as things; a timed event can follow another
  (`after`, `kWorldTimedValues`); later steps can be lines
  (`kWorldLaterLines`). Things file "SVOC": SVOB plus line steps.
- Endings, each driven from afresh in the verbs self-test: the Meteor
  Police's is reached end to end (the radio's tube, the police called, the
  key from the drained pool, the police take the meteor, the lab switch).
  The book contract stops at the reply (the retyped manuscript isn't kept,
  and giving the contract to the Purple Meteor has no film here). The Edsel
  stops at the meteor (picking it up needs a value Dr Fred's cut-scene
  sets, not kept).
- Not done: who played the piano isn't kept (the kid's-contract line is
  always one kid's); the Green Tentacle's friendship; the record company's
  cut-scene; the Purple Tentacle guarding the lab and the lab door's code;
  the reactor alarm with the pool drained; deaths (off in Explore by
  design).
- Tests: new verbs self-test lines "music" (every item, with saves and
  loads between steps, one while the reply is on its way) and "endings";
  10 mutations caught; ASan/UBSan verbs and mansion export; test_panel
  (SVOC); every export identical except the mansion's things file; the
  other self-tests as before; test_startup, test_world_setup and the full
  data suite. Not tested on an iPhone.

## Patch 0287 — the way up to the mansion's lab in the new engine: the dungeon's inner door's code, the Purple Tentacle at his post, the lab's card-key door (mansion export version 49)

From 0286's "not done", against the original's scripts (read with
descumm, nothing copied).
- The dungeon's inner door starts locked. Its keypad takes Dr Fred's high
  score: right opens both sides, wrong gets its line, Close locks it
  again; from the other side it opens freely.
- Dr Fred plays Meteor Mess once the arcade's wires are fixed (the tools,
  the flashlight on, the main power off), waiting as the original does
  while the power is off or the kid is in rooms 18, 13, 19 or 26. After
  that, the quarter in Meteor Mess shows his score; until then no code is
  right. The export draws his score once, so the keypad and the high score
  agree.
- The Purple Tentacle bars the way to the lab with a line written for the
  new engine; nobody is caught or sent to the dungeon (Explore has no
  catches). The badge, a book contract, or the Green Tentacle's friend
  trying the door sends him away for good (kept in saves); the kid's own
  contract is refused.
- The lab's door opens only with the card key (in its slot or on the
  door) and locks again when shut; the garage's slab opens only from the
  lab's side.
- Catalog: close-ups `with` and `drawn`; timed events with `away` rooms,
  `powered` and `draw`; mark readers `holds` and `unpowered`; kept values
  151 and 2960; the badge's value reader. A film's lead can be longer than
  the film.
- From its review: the Purple Tentacle is put first on the stage at his
  post, so a wanderer of his name (Day of the Tentacle's) steps aside for
  him (before, that one stood there refusing the badge and the way to the
  lab stayed barred); nobody of his name is barred while being played; and
  there is no guard when he can't be shown (his character missing or
  damaged), where before his door was barred for good. A thing given to one
  of the mansion's people is answered as his own room's script answers it,
  wherever he is met in the mansion: with wanderers on the Green Tentacle
  is hardly ever home, and his tape and contract got "No, thanks." The
  arcade's wires are fixed with the tools used on them, as with Fix.
- Endings in the verbs self-test now go through the code, the Purple
  Tentacle and the lab's door: the Meteor Police's route in 11 steps.
- Older states (SVS9, unchanged) read the new values as the original's
  start; doors already open stay open, and a kid saved past the Purple
  Tentacle or in the lab can always walk back.
- The classic engine's Explore mode is unchanged: it still lets kids past
  the Purple Tentacle and through the lab's door.
- Not done: Weird Ed's friendship; the catch and the new code after each;
  Dr Fred's other plays; one code per export (the original draws one per
  game); the quarter not used up; the Green Tentacle's rescue as a film;
  the Purple Tentacle's other lines and patrol; Unlock on the inner
  door doesn't show its keypad; the quarter before Dr Fred has played shows
  no score screen.
- Tests: new verbs self-test lines "lab" (11 checks, saves and loads
  between steps) and "lab more" (the review's four, each caught when
  undone); the endings line extended; 16 mutations caught;
  ASan/UBSan verbs and mansion export; test_panel and test_world; every
  other game's export byte for byte as before, two mansion exports
  identical; the all, doors, tour and keep then resume self-tests as
  before (fewer doors opened on the way through, the locked ones);
  test_startup, test_world_setup and the full data suite. Not tested on an
  iPhone.

## Patch 0288 — the mansion's book-contract and Edsel endings, end to end in the new engine (mansion export version 50)

From 0286's endings check, against the original's scripts (read with
descumm, nothing copied). All three of the mansion's endings now play from
a fresh start to the end in the new engine.
- Book contract: the meteor's manuscript retyped at the typewriter
  remembers who typed it, and only Wendy's earns the publisher's contract;
  the publisher's reply comes on its own, shorter wait. The contract sends
  the Purple Tentacle away by 0287's rule, and the kid keeps it. Given to
  the Purple Meteor in the lab, it plays his film and then the talk show's
  ending, and the contract is used up.
- Edsel: the meteor refuses to be taken until Dr Fred's other film has
  played (the lab's switch turned off); once taken, the Purple Meteor is
  gone at once. The yellow key opens the Edsel's trunk and the meteor goes
  in. The Edsel used with the key plays the flight, space and the
  front-door ending.
- Catalog: kept values 160, 108 and 162; value readers that tell the kids
  apart; `kWorldTimedValues`' `also` a mark and its own `first` wait;
  close-ups' `var`, `sets` and `takes`, and films given to one of the
  cast; `kWorldCastThings` (the Purple Meteor is the meteor). Three film
  scenes are added (rooms 42, 46 and 48), not places (the tour leaves them
  out, as the other close-ups).
- The verbs self-test's endings line: the Meteor Police's route 11 steps,
  the book contract's 7 and the Edsel's 11, each from afresh with saves and
  loads between steps; nothing plays again once seen.
- Older states (SVS9, unchanged) load as before. Every other game's export
  is byte for byte as before.
- Not done: radiation and the suit; a launch with the trunk open; the
  Edsel launched empty (its general refusal line, no film); one person per
  film (the Purple Meteor says the host's lines on the talk show); the
  credits and restart; the publisher's cut-scene room.
- Tests: 26 mutations caught; ASan/UBSan verbs and mansion export;
  test_panel and test_world; the all, doors, tour, cast and keep then
  resume self-tests as before (three more film scenes skipped); two mansion
  exports identical, one reversed; test_startup, test_world_setup and the
  full data suite. Not tested on an iPhone.

## Paused after 0288 (work in flight, not in any patch)

Paused at the user's request. Started and stopped before delivery, so
none of it is in a patch, and it has to be redone or restarted:
- Three small leftovers: Unlock on the dungeon's inner door showing its
  keypad (as Open does), the quarter in Meteor Mess before Dr Fred has
  played showing the score screen, and Zak's place 186 door shutting again
  once the one on the plate walks off.
- A bug hunt in the new engine through the eleven games other than the
  mansion, after the export changes of 0281-0285.
Known, not started: the mansion's radiation and the suit, Weird Ed's
friendship, the catch and the dungeon, the credits after an ending; two-
thing answers that go elsewhere; Story mode for Full Throttle, The Dig and
The Curse of Monkey Island still needs their films, voices and music
copied from the game discs.

## Patch 0289 — Unlock on the dungeon's inner door shows its keypad, and Meteor Mess's score screen before Dr Fred has played, in the new engine (mansion export version 51)

From 0287's "not done" and 0280's, against the original's scripts (read
with descumm, nothing copied).
- The inner door (room 4, 163): its script answers Unlock as it answers
  Open, Push, Pull and Use, with its keypad, whatever it is unlocked with.
  The export now plays a keypad's Unlock too, and the new engine shows it
  for Unlock with anything carried, as Open shows it (the door shut).
  Before: "That doesn't seem to work."
- Meteor Mess (room 18, 442) with the quarter, the arcade's wires fixed,
  before Dr Fred has played: the same score screen with none of its four
  high scores, as the original shows it; with the power off, its line. A
  second film of it (kWorldCloseUps `timed` -101), shown only until he has
  played and only with the wires fixed; the export records a close-up
  scene's things that differ from the first film's at its first tick.
  Before: nothing.
- Not changed: Zak's place 186 door stays open after the plate. In the
  original only a second kid standing on the plate keeps it open, and in
  the new engine nobody but the one played can stand there, so shutting it
  would leave place 188 reachable only on the tour.
- Not done: the keypad with the inner door open; the quarter used up; the
  original's line for the quarter with the wires not fixed.
- Tests: a new verbs self-test line "lab keypad and score" (Unlock before
  and after Dr Fred has played and with the door open; the quarter before
  the wires, with the power off, then the score screen with no high score
  and the quarter kept); 7 of 8 mutations caught (the eighth makes no
  difference with today's data); ASan/UBSan; test_panel and test_world;
  every other export file byte for byte as before, two mansion exports
  identical; the all, doors and keep then resume self-tests as before;
  test_startup and the full data suite. Not tested on an iPhone.

## Patch 0290 — things with no picture of their own carried by their names, Zak's living room answered, the CashCard's place (zak export version 33)

From a bug hunt in the eleven later games, against the original's scripts
(read with descumm, nothing copied).
- A thing a later game's answer takes or gives that its place has no
  picture of was refused ("I can't pick that up.", or it never arrived),
  so every puzzle needing it was a dead end: Day of the Tentacle's
  hamster (room 42), crank, dime, hammer and crowbar; Fate of Atlantis's
  gum and coal; Monkey Island's bananas, gunpowder and voodoo root; Monkey
  Island 2's drinks, syringe and gloves; the Curse's room 31 and others. It
  is now carried by its name: in a names list as any other; in a slot of
  pictures, a chest cell and the held pointer, its name in the panel's
  lettering (PanelBridge::addNamed, Panel::lettered). Two-thing answers
  now playable: Monkey Island 2 +832, Fate of Atlantis +522, Day of the
  Tentacle +522.
- Zak's living room and kitchen (room 2) and the San Francisco airport had
  no answers: room 2's entry starts a cut-scene shown the first time that
  loads another room, and the export never arrived there. It now skips
  such a cut-scene as a player does, with the one played put in the place.
  Zak +610 records; every other game's files byte for byte as before; two
  exports identical, the reversed order the same answers.
- Zak's CashCard (room 1, 18), given by the torn wallpaper used under the
  desk, was drawn there again once the place was entered again or a state
  read back: an answer of two now keeps the picture it gives a given thing
  in the oldest games where it says one (the mansion has none).
- Not done: Monkey Island's red herring (room 41) can't be taken (its
  game's walk along the dock isn't recorded); places whose entry plays a
  story cut-scene ending elsewhere (Monkey Island 19 and 39, Fate of
  Atlantis 35, 50 and 66, Full Throttle 27, 65, 70, 129 and 174) keep the
  plain rules; Day of the Tentacle's ice machine answers the hamster only
  once opened.
- Tests: test_panel (a new case, 3 mutations caught, ASan/UBSan); the verbs
  self-test's new lines "named" (16 of 16 carried by name, drawn, kept
  through a save and load) and "Zak McKracken given and placed" (4
  mutations caught; ASan/UBSan clean); the all, doors, tour and follow
  self-tests as before; test_startup, test_world_setup and the full data
  suite. Not tested on an iPhone.

## Patch 0291 — the Purple Meteor kept in the lab, the Edsel's way from an older save, the book contract kept from the Green Tentacle

From the review of 0288, against the original's scripts (read with
descumm, nothing copied).
- With everyone out (the default), the Purple Meteor stays in the lab
  while the meteor lies there and is met nowhere else, as in the original.
  Before, he was hardly ever there, and the book contract, whose film is
  given only there, had nobody to go to. Once the meteor is taken he is gone
  everywhere, as before.
- A state from before 0288 with the lab's switch already off now lets the
  meteor be taken: the value Dr Fred's other film leaves (108) was never
  saved, and the switch turns off only once, so the Edsel's ending was out
  of reach for good. On loading, a film's value is set when its thing
  stands as the film's end leaves it.
- The Green Tentacle given the book contract or the kid's own contract
  refuses it and the kid keeps it. Before, it was gone without a word (the
  original's script takes it just before the kid's death, which this
  engine never plays), and the book's ending was lost.
- Not done: states from before 0288 that already posted the manuscript
  (who retyped it was never saved); the lab's switch turned off before the
  Meteor Police take the meteor (the original's meltdown would end the game
  first; there's none here).
- Tests: a new verbs self-test line "endings more" (3 checks, each failing
  with its fix undone; 4 mutations); ASan/UBSan verbs; the all, doors,
  tour, cast, follow, moves, talk, walk, camera, rides and wander
  self-tests, and keep then resume, as before; test_startup and the full
  data suite. No exported file changes. Not tested on an iPhone.

## Patch 0292 — Monkey Island's red herring as a player gets it, and the bridge's troll given it, in the new engine (monkey export version 35)

From 0290's "not done", against the original's scripts (read with
descumm, nothing copied). Before, the herring could never be taken, a dead
end at the troll bridge.
- The herring (room 41, 378) is refused while the seagull sits on it. With
  the dock's door open, stepping on the loose plank (902) flips it and
  sends the gull up, and the herring can be taken until it lands; its
  flights last as long as the game's count says (72, 102, 246, 378 and 510
  ticks, then the last three over again). Nothing else gives the herring.
- The export plays this as a player does (kWorldStepAways): the door open,
  the room's scripts started again, the plank stepped on, then Pick up;
  the answer is filed as one of two, the plank its second, so the file
  stays "SVOA". The export checks each flight's length against the
  scripts, and a mismatch fails the export.
- In the new engine, a step on the plank hides the seagull for its flight;
  Pick up meanwhile takes the herring, and the gull is then gone for good.
  Standing still does nothing more until stepped off and on again; leaving
  lets it land.
- The troll (room 57) is given to as his object (637), as his game gives
  to him (kWorldGivenAs); before, nothing he does was recorded and giving
  him anything got "No, thanks." The herring is taken for good, and the one
  played crosses the bridge to the map (room 85); anything else gets his
  line.
- Monkey Island's things file only: the herring's answer, 242 more with it
  carried, the troll's two, 4 obsolete ones gone. Every other file of
  every game byte for byte as before; two exports identical; the reversed
  order the same answers.
- Not done: the gull's flights and the plank's flip aren't drawn; the
  flight count isn't kept in saves; the troll stays on his bridge; the
  herring put in the stew is used up for good, as the meat already is; the
  ghost ship's jug of grog (room 73), shown only after a timer; Monkey
  Island's ten other people given to through their objects.
- Tests: a new verbs self-test line "herring" (the door shut then open,
  refused while the gull sits on it, three steps each with its flight,
  taken while the gull is away, kept through a save and load, given to the
  troll, across the bridge); 12 sandbox and 5 export mutations caught;
  test_panel (a new case); ASan/UBSan export and verbs clean; the all,
  doors, tour and follow self-tests as before but for the troll's two
  doors; test_startup, test_world_setup and the full data suite. Not
  tested on an iPhone.

## Patch 0293 — places no run arrived at, arrived at as a player arrives (export versions monkey 36, atlantis 32, ft 33)

From 0290's "not done", against the original's scripts (read with
descumm, nothing copied).
- Found: Monkey Island's deck (19) plays the crew's meeting until a story
  value says it's over, and its end leaves Guybrush in the cabin; its
  catacombs (39) blank a cell with no way on and draw it again, in a
  cut-scene no player can skip. Fate of Atlantis's 35 and Full Throttle's
  27 have the camera follow the one played, who was still in the start's
  place. Atlantis's labyrinth (50) is a template room. Full Throttle's 65
  plays a cut-scene until two story bits are set; its 70, 129 and 174
  start a one-minute wait that ends in a death and the retry. Every run
  there found itself elsewhere, and the places kept the plain rules.
- Now a place no run arrives at (found once before the runs) is arrived
  at, where the usual ways fail, as a player arrives: with its story state
  (kWorldArrivalVars), the one played in the place before its entry runs,
  a template room as its instance (Atlantis 50 as cell 161), a cut-scene
  no player can skip played on until it comes back, and its game's clock
  not waited.
- Result: Monkey Island +723 (19: 153, 39: 570), Fate of Atlantis +104 (35
  and 50), Full Throttle +94 (27, 65, 70, 129, 174). Every other game's
  files byte for byte as before; two exports identical; the reversed order
  the same answers.
- Fate of Atlantis's sub (66) is left without answers: it is played as the
  sub with its own controls, so no object verb there is a player's.
- Not done: the start's scroll script left set (Atlantis, Monkey Island 2);
  arrivals with no thing in places whose camera follows the one played;
  The Dig's room 8.
- Tests: check_arrivals (9 new places, the sub with none; 6 of 6 mutations
  caught; the herring's checks now run on any later export); the sandbox
  verbs, all and doors self-tests (every new record replays); test_panel,
  test_stage and test_world under ASan/UBSan; test_startup,
  test_world_setup and the full data suite. Not tested on an iPhone.

## Patch 0294 — people given to as their games give to them, through a thing, and things given that their places don't show, in the new engine (export versions monkey 37, monkey2 36, atlantis 33, tentacle 35, indy3 31, ft 34, dig 33, comi 32)

From 0292's "not done" and a scan of every later game's pick-ups, against
the original's scripts (read with descumm, nothing copied).
- Monkey Island, Monkey Island 2, Fate of Atlantis and Day of the Tentacle
  give to their people through an object (kWorldGivesThrough), so nearly
  every Give to them got the usual answer. The export now gives each
  person through the object they stand under on arriving (kWorldGivenAs
  first, with new rows for Red Edison, Nurse Edna and Dead Cousin Ted),
  filed under them; objects with nobody of the cast under them are given
  to as objects (Monkey Island's poodles, Monkey Island 2's Captain
  Dread), and the new engine looks a Give up under the object given to.
  Their own Give answers: Monkey Island 2 1 to 113, Monkey Island 7 to 16,
  Atlantis 2 to 6, Day of the Tentacle 0 to 6.
- A thing an answer gives that its place doesn't show was dropped. It is
  now given, carried by its name, and used as any thing carried: Monkey
  Island's gunpowder, grease and yellow petal; Monkey Island 2's paper,
  oar, fish and the three things in room 90; Atlantis's cold cuts, bread
  and spark plug; Full Throttle's fertilizer; the Last Crusade's uniform;
  the Curse's coffin nails.
- For these new Give targets a tie for the usual answer goes to the lowest
  thing given, so the reversed order records the same answers.
- Not done: things defined in rooms no place exports (Atlantis's three
  stones; the Curse's rooms 1, 24 and 83); things shown only by story
  state, timers or another thing's picture (Monkey Island's mugs, rope,
  root beer and grog; Monkey Island 2's bra, hammer and nails; most of
  Atlantis's and Day of the Tentacle's); the cannibals; the poodles' meat
  with the petal; Sophia; the founding fathers; Zak not scanned.
- Tests: two exports identical, the reversed order the same answers, every
  other file byte for byte as before; ASan/UBSan export and verbs clean;
  the verbs ("given through" 3 of 3, "unlisted" 21 of 21), all and doors
  self-tests; 7 mutations caught; test_panel (two new cases) and
  test_stage; test_startup, test_world_setup and the full data suite. Not
  tested on an iPhone.

## Patch 0295 — things carried by name drawn readably in every game's slots

From the review of 0290 to 0294.
- A thing carried by its name (0290, 0294) was shrunk to fit its slot or
  the pointer whatever its size, and came out unreadable: Sam & Max's room
  20, 209 at 0.29 of its size; Full Throttle's fertilizer (room 130, 553)
  at 0.53; Day of the Tentacle's hammer (room 22, 149) at 0.56; The Dig's
  names in its grid. Now a name is never smaller than 0.85 of its
  lettering (15 rows for The Curse's): words are broken after a hyphen,
  else between letters, and lines past the slot's height are left out, the
  last ending "...". Names that fitted before draw as before. Each name
  keeps its game's own sentence colour.
- Checked and sound: the herring's gull across saves, the tour and
  followers; every Give through an object filed under the right person;
  0293's new places give nothing and touch no doors they shouldn't.
- Not done: Monkey Island's meat given to the poodles is lost, where its
  game puts it back in the kitchen (not a dead end yet); walking to the
  troll's object crosses the bridge without the herring; Monkey Island 2's
  Captain Dread keeps his pose after any verb.
- Tests: test_panel (a new case, failing without the fix; ASan/UBSan);
  the verbs, all and doors self-tests on a fresh export; test_startup and
  the full data suite. Not tested on an iPhone.

## Patch 0296 — a later game's story values kept in the new engine: Monkey Island's ghost crew's jug, its captain's chest, its SCUMM Bar by its trials (monkey export version 38)

From 0294's "not done", against the original's scripts (read with
descumm, nothing copied).
- The mansion's kept values (kWorldKeptValues, kWorldValueReaders) now
  work for a later game too: the export plays each row's answer at each
  value its variable can hold and files it with the values it leaves, and
  the new engine answers by the kept value and keeps what the answer
  leaves. Monkey Island's ghost crew (room 73), tickled with the ghost
  feather a second time, shows the jug of grog, which can then be picked up
  (before, a dead end). Its captain's chest (room 7), looked at with its
  lid open, gives the piece of paper and the cinnamon sticks.
- New kWorldValueArrivals: a place whose entry reads a kept value is
  exported arrived at with it, both what that changes and its changed
  things' answers, and the new engine shows the place so each time it is
  entered. The SCUMM Bar with the three trials done has its mugs full of
  grog and its tables as they are then.
- Kept values may be bit variables. The state stays "SVS9"; older states
  load with the values as the game starts.
- Not done: the three trials themselves (the Sword Master's fight isn't
  played, the harbour's ladder leads to a room not exported, the dig's
  cut-scene stops waiting on its camera), so the mugs can't be reached in
  play yet; a mug's grog and Otis's lock; the rope (the dam's cut-scene);
  the root beer (the last part's opening); the bookmark (a carried thing's
  own verbs).
- Tests: a new verbs self-test line "kept values" (the jug, the chest,
  the mugs at each value, each through a save and load); 15 mutations
  caught; test_panel (a new case) and test_world under ASan/UBSan; every
  other file byte for byte as before, two exports identical, the reversed
  order the same answers; the all, doors and keep then resume self-tests
  as before; test_startup and the full data suite. Not tested on an
  iPhone.

## Patch 0297 — two of Monkey Island's trials and its grog as a player plays them in the new engine: the treasure dug, the idol brought up onto the dock, a mug of grog carried to Otis's lock (monkey export version 39)

From 0296's "not done", against the original's scripts (read with
descumm, nothing copied).
- What the original does. Global script 68 counts a trial (195 one more),
  sets its own bit (83 + its number) and 197 + its number to 2; nothing
  else raises 195. The treasure: the X (room 64, 726) used with the shovel
  (410) runs local 200 unless bit 86 is set (then a line): a cut-scene that
  pans its camera and waits for it, gives the T-shirt (729) and counts
  trial 3. The idol: picked up under the harbour (room 42, 586), local 203
  unties the one played and walks them to the ladder, local 200 counts
  trial 2, sets 276 (4, or 5 if that was the last trial: read by the dock's
  entry) and puts them on the dock (room 83, a close-up the door maps left
  out). The Sword Master (61/720 Walk or Talk, global 113) is an insult
  sword fight (scripts 70, 71, 76-87, 97, 98): it needs the sword, Captain
  Smirk's training (bit 19) and three pirate fights won (281); she insults
  from her own set, the player answers from the comebacks learned from
  pirates, first to five; won, bit 20, the other T-shirt (721) and trial 1.
  The grog: with the trials done the SCUMM Bar's entry makes its mugs
  (373 to 377) empty mugs (class 12, not 18: 0296's "full of grog" was
  wrong; corrected in its comments); a mug used with the kitchen's barrel
  (room 41, 380) is filled (local 215: class 18, global 65 started on it;
  its line the first time only, bit 421); 65 waits, melts it by 2 on the
  dock (33), 3 under the archway (35), 5 on the high street (34), else 1 a
  frame, holds it a while more, turns it into a wad and gives it back to
  the bar; global 66 pours one mug into another (the first given back, the
  second's clock from the start); 67 at Otis's cell or lock (31's 414, 416)
  frees him (bit 76, the mug given back), at the other cell's (415, 417)
  the rat (bit 134).
- New engine: the dig gives the T-shirt and counts the trial once, in any
  order (kWorldValueReaders' row reading bit 86; kWorldKeptCounts: 195 is
  added to, so trials count in any order); the idol is taken and the one
  played climbs onto the dock (room 83, now a place: tools/world_maps.py's
  STORY_PLACES, its two ends to the harbour street, 33; kWorldStoryPlaces),
  at the spot its game leaves them, the trial counted. The mugs are
  holders (kWorldHolders, kWorldHolderUses): filled at the barrel, melting
  on this engine's clock as script 65 melts them where the one played is,
  poured from one to another, drunk at Otis's lock (Otis, costume 13, gone
  from the jail for good, kWorldCastGones), given back to the bar as their
  game gives them back (on its table again), each answer as its game
  answers it then. Which mug holds it and how far its clock is are kept
  values (kWorldHeld, kWorldHeldFor): the state stays "SVS9".
- Export: the valued runs move the camera as the game does (the dig's
  wait goes on), may take the one played to another place exported
  (0283's arrives, a cut-scene there played on), file what a counted
  value gains; each mug used with each use and each other mug with them
  as each can be (empty, holding, a wad; another holding; the first fill
  or not), 450 answers, filed under kWorldHolderAnswer; the clock checked
  against script 65 in four rooms (a mismatch fails tools/export_worlds.py).
  The things file's limit of such answers is now 1024 (was 256).
- Results: Monkey Island's things file (561 valued answers, was 99) and
  its new dock scene; every other file of every game byte for byte as
  before (1005 files; the mansion's included); two exports identical; the
  reversed order the same answers.
- Not done: the Sword Master's trial (the fight, its learning from pirate
  fights on the map, global 111, and Smirk's training, global 57: to be
  played by its own rules, not recorded as a win), so the mugs still need its trial counted to be reached in
  play; the dock's cut-scenes (276: Elaine's visit, or the kidnapping with
  the note, 940, and bit 304; also the routes there from 35, 38 and 85
  once the trials are done); the mugs' changing names; the jail's lock
  after Otis is freed answering as before (its classes not kept); 197 + n
  and the important-looking pirates' report; the arrow back from the dock
  (0283's rule, no door into 42).
- Tests: a new verbs self-test line "Monkey Island's trials" (3 of 3:
  treasure then idol, idol then treasure, all three with the idol last and
  then the bar's mugs and the grog to Otis, saves and loads between); the
  verbs self-test's two-thing and plain-rules checks leave answers by a
  value kept to their own check (valuedNow); test_panel (a new case) and
  test_world (story places) under ASan/UBSan, test_stage; the all (+1 place),
  doors (+2), keep then resume self-tests; 14 mutations caught;
  test_startup, test_world_setup and the full data suite. Not tested on an
  iPhone.

## Patch 0298 — Monkey Island's insult sword fighting played by its own rules in the new engine: Captain Smirk's training, pirates met on the map, the Sword Master's talk and fight, the first trial won (monkey export version 40)

From 0297's "not done", against the original's scripts (read with
descumm, nothing copied).
- What the original does. Captain Smirk's door (room 43, 592, Open:
  global 57) trains the one played once paid with the sword carried: its
  long cut-scene, skippable, ends teaching two insults and two comebacks
  (bits 140 + n, 222 + n) and setting bit 19. From the map's fourth visit
  (room 85's entry, variable 289) while the trials are not all done, one
  pirate wanders it (local 202), three once trained; met (111), one of six
  types at random (110: skill 4 to 8), its talk (room 49's local 200): a
  greeting, then options as it builds them (the fight only once trained;
  leaving). The Sword Master (61/720, Walk or Talk: 113) talks in room 44
  (58): her start, three choices the first time, then her answer by the
  sword carried, the training, her long answer heard (518) and the pirate
  fights won (281); with three won, the fight (283 counts them; after the
  first, at once). The fight (87): first to 5 against her (she insults each
  exchange, 17..33, one not used this fight, 20 draws), first to 3 against a
  pirate (the one played first, then the exchange's winner); insults heard
  are learned (not usable until the next fight), comebacks are learned when
  a pirate answers an insult right (skill in 11), an insult takes up to
  three comebacks (string 29 as 87 sets it up), comebacks 17..21 always
  listed (17-19 lose, 20 asks again, 21 gives up), insults 34..37 too (they
  lose, 37 gives up), one of hers used on a pirate wins the exchange; won
  or lost, lines (71); against her, won: her lines, bit 20, the T-shirt
  (721), trial 1 (68: 195 one more, bit 84); either way she walks into her
  house.
- New portable module common/scummverse_duel.{h,cpp} (and the plain-types
  bridge scummverse_duel_engine.h): the fight file read and written
  ("SVD1") and the fight by scripts 71, 76-81, 84, 87, 157, 158 (and 97's
  pause), seeded; tools/test_duel.cpp (ASan/UBSan, TSan).
- Export: "monkey-duel.svd" from the game's own scripts: the insults' and
  comebacks' lines (82, 83), the comebacks each insult takes, the targets,
  each type's skill, colour and costume, every line of the fights, her talk
  (each choice in each of her seven states, once fought), a pirate's talk
  (greetings, options, answers), Smirk's; checked against the scripts (80's
  draws, 157/158's lists, 84 on every pair, 79's skill, the pirate's menus,
  57's teaching, 68's trial, the map's pirates): a mismatch fails
  tools/export_worlds.py (which now copies *.svd).
- Map: 61/720 is no door now (tools/world_maps.py TALKS), so room 44 is a
  story area of its own ("Sword Master's clearing").
- New engine: a choice list over the panel in the game's lettering, across
  the panel's own columns (clear of a phone's notch), rows a ninth of the
  screen at least (a finger's), at most half the screen, its
  page turned by arrows, lit under the pointer (Panel::setChoices,
  PanelBridge). Walk or Talk on her (or her object) plays her talk and fight
  where she stands (her game plays them in room 44); Smirk's door with the
  sword and the pieces of eight carried trains (his conversation and
  payment not played: no purse here); pirates stand on the way between two
  of the map's places, covering none of them (a tap on a place still goes
  there), drawn as the cast's townsfolk pirates (costume 18, a stand-in for
  the map figure); walked or talked to: their talk and fight; met, gone
  until the map is entered again; neither strolls off meanwhile. A fight
  file that cannot be read is not read again until the worlds are scanned. Won: the T-shirt carried (by
  its name: room 44 lists no thing), trial 1 counted (kWorldKeptCounts),
  bit 20; she walks to her door and is gone until her place is entered
  again. Learned insults and comebacks, 19, 20, 84, 280, 281, 283, 289,
  270, 359, 21, 518, 501, 506 are kept values (worldDuelValue; "SVS9";
  older states load with none).
- Results: Monkey Island's files: monkey-duel.svd new, its things file +40
  answers of 61/720 (no door now), the map's door and story area; every
  other file of every game byte for byte as before; two exports identical;
  the reversed order the same answers.
- Not done: the talks' cut-scenes and staging (her start's close-up, room
  62, its lines told over the place; the fight's swordplay, 97/98, as a
  pause; the fights in room 44 and 49); Smirk's conversation, its payment
  and the pieces of eight's count (194); the pirates' walks across the map
  and their own figure (costume 3, recoloured); the troll's insult (55,
  bit 145); her talk after the trial (61); the important-looking pirates'
  report (198 = 2 not kept); with wanderers on she may be elsewhere.
- Tests: a new verbs self-test line "Monkey Island's sword fighting" (5 of
  5: the training, her refusals and her walk home, the map's pirates
  (none before the fourth visit, one untrained with no fight, three
  trained), 43 fights (25 won) as a player learning plays them until all
  16 comebacks are known, one given up, her fight lost (an insult asked
  again first) then won 5-0, the T-shirt and the trial, the three trials and
  the bar's mugs; saves and loads between; choices chosen by taps on them);
  test_duel (ASan/UBSan, TSan), test_panel (a new case); every other verbs
  line as before but Monkey Island's +1 thing; the all, doors and keep then
  resume self-tests; 21 mutations caught (11 of the new engine's, 2 of the
  export's, 8 of the module's; one equivalent set aside); test_startup,
  test_world_setup and the full data suite. Not tested on an
  iPhone.

## Patch 0299 — the app's own name in its pictures: "NearGROG" at the top of the launcher, an N on its icon

Asked for by the user (meant for another app of theirs, "Near-Grog"; kept
here at their word).
- The launcher's logo reads "NearGROG": "Near" green as "Scumm" was (its
  outline, its darker depth below, its shadow), "GROG" gray stones with
  cracks as "VM" was (outlined, each letter tilted, behind the green
  word). gui/themes/common-svg/logo.svg, the scalable logo the Remastered
  and ResidualVM themes draw (nanosvg draws it as a browser does; plain
  filled paths, its size and the launcher's layout unchanged), and the
  bitmaps the themes fall back to (Remastered, ResidualVM, Modern; magenta
  for clear, their edges on each theme's own background, as before); their
  zips rebuilt with scummtheme.py, only the logo files changed (help.bmp
  and help.svg, missing from the source folders, kept from the old zips).
  The Classic theme has no logo.
- The app icon: an N for the S, the same green, outline, depth and shadow
  on the same orange; its dark and tinted variants made as the S's were;
  all 51 sizes from the 1024 masters, each at its own size and mode
  (Contents.json unchanged). The launch screen's wordmark
  (ScummVM.imageset, drawn on every start) reads "NearGROG" too.
- Shapes: "Near" and the N from Rubik (SIL Open Font License 1.1), baked
  as paths (no font at run time); "GROG" drawn as polygons. The app's
  bundle name is unchanged.
- Tests: every picture's size and mode as before; the new logo drawn by
  the engine's own nanosvg and by Chromium alike; each theme zip the same
  files in the same order; test_startup, the bootstrap check (a binary
  patch: applied, reversed and reapplied). Not tested on an iPhone.

## Patch 0300 — Monkey Island's leftovers in the new engine: the poodles' meat put back in the kitchen, the troll no door, no way back into the water from the dock, the jail's cells and locks once Otis and the rat are freed; Monkey Island 2's Captain Dread asleep again (export versions monkey 41, monkey2 37)

From 0295's and 0297's "not done" and the review of 0296 and 0297,
against the original's scripts (read with descumm, nothing copied).
- The meat (room 41, 331) given to the poodles (room 36, 475), or used with
  them, was lost: the new engine used it up, untouchable in the kitchen. The
  poodles' local script 201 puts it back in the kitchen whatever they do
  with it (its owner the room again, its picture 0, its untouchable class
  and the petal's, 6, cleared); put in the stew it is gone for good (owner
  13), as before. Now a thing kWorldPutBacks names is listed, where an
  answer of two puts it back, in its place in the picture it leaves it in,
  touchable or not as it is then, and the new engine, using it up, shows it
  there to be taken again. The export warns where no answer puts a row's
  thing back (tools/export_worlds.py fails).
- Walking to the troll (room 57, 637) crossed the bridge without the red
  herring: the door maps took the link out of his Give (entry 80, the
  herring's crossing, local 204) for a door. His game's verb script (201)
  plays his challenge (global 55) for any walk past him, and nobody crosses
  until he has the herring. tools/world_maps.py now leaves out every link
  of a game's give-through entry (GIVES_THROUGH, as kWorldGivesThrough);
  the troll is a thing of the bridge (his own answers), and the herring
  still takes the one played across (its answer's "goes", from 0292).
  Monkey Island 2's cartographer (room 8, 65), the same: any tap on him went
  to room 7; now his own answers.
- The arrow back from the dock (room 83, a story place since 0297): the
  idol's climb kept a way back into the water under the harbour (42), which
  no door reaches, so the one played was told there was no way back though
  the dock's two ends lead to the harbour street (33), and the arrow showed
  in every place of the game (none reaches 42); tapped, it put them in 42,
  which has no doors, the arrow gone: stranded. The dock's ends then set an
  arrow back onto the dock on every place of Melee Island. Now no way back
  is kept into a story place or the place it is reached from
  (worldNoWayBackInto, kWorldStoryPlaces, declared by 0297 and unused till
  now: by the climb, nor by the dock's ends), and one kept from before is
  let go on entering any place of the game; the doors self-test expects no
  arrow from a story place's doors. A player on the dock always has its two ends to 33.
- The jail's cells and locks (room 31) answered after Otis was freed as
  they do with him locked in: Otis's cell (414) looked at or opened answers
  by its own class 12, and its lock (416) hands both to it; global 67, the
  grog drunk at a lock, clears that class on both as it sets bit 76; the
  rat's (415, 417) likewise with 134. New kWorldValueClasses (the classes a
  value kept comes with) and kWorldValueReaders rows for their Look and
  Open: the export plays each with the value and the classes so (checked
  against the runs that free them: a mismatch, or none run, fails
  tools/export_worlds.py). The locks' holder uses read the prisoner freed
  (kWorldHolderUses' `reads`): once freed, a mug there is the cell's own
  Use (its line, the mug kept, still holding it); before, a second mug of
  grog freed Otis again.
- Monkey Island 2's Captain Dread (room 22) stayed awake for good once any
  verb was used on him (239: his answers draw 235 in its picture 3, 236 and
  237 in 1). His place's entry starts local 200 each time, which draws him
  asleep (235 in 1, 236 and 237 in 0) and clears bit 129. New
  kWorldEntryPictures: the new engine shows those things so each time the
  place is entered; the export arrives there twice, each set to another
  picture between, and checks them (a mismatch fails
  tools/export_worlds.py).
- From the review of 0296 and 0297: grog used on Otis himself (31, 418) did
  nothing; the mug's Use hands any thing of class 12 to global 66, which
  hands 414, 416 and 418 to 67 as 414: now a holder use too (Otis freed,
  untouchable then). A mug whose clock ended while a sentence with it was
  half made or on its way let only one held first go: a walk to the lock
  then used the next thing carried, and a thing held after it was held by
  its old number (holderBack: the sentence with it let go, the walk
  stopped; the others' numbers one lower). A state's holder that is none
  of the holders is let go, and its clock is kept within its length (a
  damaged state could hold it for good or overflow it). The export left
  room for seven values changed and then two of the holder's, nine, which
  the reader refuses with the whole things file: now six at most (not
  reachable today). The trials' check asserts no way back after the climb.
- Results: Monkey Island's things file (13516 answers, was 13510: the
  poodles' four with the meat put back, the troll's own six; 793 answers
  by a value kept, was 561: the cells' 32, the locks once freed 160, Otis's
  40); Monkey Island 2's (+32: the cartographer's thing); their door maps
  one door fewer each; every other file of every game byte for byte as
  before (1075 files); two exports identical; the reversed order the same
  answers.
- Not done: the troll's challenge (global 55, its choices) and the
  herring used on him (his sentence makes it a Give) not played; Dread's
  talk on every entry once given the monocle (bit 125), and a state saved
  with him awake read back asleep; the same putting back in other games
  (Monkey Island 2's monocle and mixed drinks, a few of Fate of Atlantis's,
  Day of the Tentacle's, the Curse's and Zak's: found, not listed); the
  meat with the petal (the poodles asleep) and the petal put back where it
  grows.
- Tests: a new verbs self-test line "put back and answered so" (5 of 5:
  the meat given and used, put back, taken again, through a save and a
  load; the troll tapped and walked to, nobody across; the idol's climb
  with no way back, the dock's end to 33 with none, one kept from before
  let go; the cells looked at and opened before and after, grog on Otis
  himself, a second mug at his lock, the rat, a mug put back mid-sentence
  and while another is held, damaged holders; Dread looked at, awake, his
  place left and entered again, asleep) and tools/test_sandbox_engine.py's
  check of it; the trials' line asserts no way back; test_world (no door
  out of a thing given to by its own entry, no way back into a story
  place, the new rows each read; ASan/UBSan, 2 mutations caught);
  test_panel and test_stage as before; every other verbs line as before but
  Monkey Island's and Monkey Island 2's counts of their new answers, the
  doors touched one fewer (the troll), the sword fighting's fights (its
  seed the engine's random, drawn more before it); the doors self-test two
  fewer doors and two fewer with no way on (the dock's ends); the all,
  keep then resume as before; 13 more mutations caught (10 of the new
  engine's, 3 of the export's checks); test_startup, test_world_setup
  (both games) and the full data suite. Not tested on an iPhone.

## Patch 0301 — Monkey Island 2's skull, and its woodsmith's hammer and nails with him away, by the values its game keeps in the new engine; its bra's way traced (monkey2 export version 38)

From 0294's "not done", against the original's scripts (read with
descumm, nothing copied).
- What the original does. The skull (room 92, 866) is untouchable from its
  game's start: any verb on 864 or 865 there while 864 is without class 19
  runs the room's local script 201 (864 given class 19, both named anew,
  the one played's line); with it, Pick up on either hands on to the
  skull's own Pick up, which reads the same class: the skull taken. The
  hammer (room 15, 140) and nails (141): Pick up is the woodsmith's refusal
  (local script 202, his line) unless bit 361 is set (he is away); his
  shop's entry with it set takes him out, shows its sign (144) touchable,
  makes his own thing (143) untouchable and sets 362. Bit 361 is set only by
  room 14's local script 222, as the one played leaves by its street (126)
  with its peg leg (130) sawn (the saw, room 48's 540, used on
  it: verb 28, local 221, 130's class 6 and variable 166); room 14's entry
  (with 362) and global script 77 (18000 ticks away from rooms 7, 14 and 15)
  clear it. The saw is sold by room 48's antique dealer (its local 211: the
  pieces of eight, 76, carried, global variable 305 at its price, then a
  choice of two). The bra (room 14, 128) is given by room 14's local 203 (a
  cut-scene) when the laundry claim ticket (111) is given to Mad Marty
  (127), or chosen in his talk with it carried; the ticket lies in room 13,
  touchable only once bit 369 is set (room 13's entry and local 213, its door
  not open); room 14's entry sets 369 once 368 is (local 201); 368 is set by
  room 13's local 209 (its occupant under the bucket of mud over his door:
  the bucket, 124, filled, bit 367, used on the door, 123: local 207, then
  208's 7200 ticks or the one played at the room's left); the bucket is got
  in room 14 only through a choice (local 211, two of its three choices).
- New engine, before. 864 and 865 answered every verb with 201's line (the
  export played them from the game's start only, their class not kept), the
  skull never touchable: never taken. The hammer and nails: only the
  woodsmith's refusal (played only with him in). Dead ends.
- Now a later game's value kept may be a thing's class (kWorldKeptClasses,
  kept as kWorldClassValue + its row: the export's runs of
  kWorldValueReaders and kWorldValueArrivals read and write the class for
  it). Monkey Island 2's rows: 864's class 19 (864's and 865's Pick up,
  Look, Use, Push, Pull and Talk at 0 and 1: 201's line leaving 1; at 1
  their own lines, Pick up giving the skull); bit 361 (the hammer's and
  nails' Pick up: at 1 taken); room 15 arrived at with 361 at 1 (the sign
  shown and touchable, 143 untouchable); the woodsmith (costume 25) off the
  stage while it is set (kWorldCastGones, read as the value is now). The
  verbs self-test's one-thing check puts back the values a record's rows
  read (0, as its record is played from its game's start) before each.
  (Not 0300's kWorldValueClasses: those classes go with a variable kept,
  its script setting both, and the export sets them with the value it
  plays; here the class is itself the value, no variable with it, read back
  after each answer for what it leaves. A class of kWorldValueClasses is
  never one kept as a value, test_panel checks.)
- From the review of 0300 and 0301: a value kept read back from a state is
  kept only as an answer leaves it (worldKeptValueAs: 0 or one its row
  lists; one only added to within 0 and its largest; a row listing none,
  any), a holder's and a fight's as before. Before, a damaged state's at
  another value (864's class or bit 361 at 2) had no answer of its things,
  so the skull could never be taken and the woodsmith's shop was shown as
  with him in while he was gone. Captain Dread's place (0300's
  kWorldEntryPictures) puts him to sleep only arriving there, not shown
  again (another played there, a door not gone through, a way not taken)
  nor back from a close-up; before, choosing another to play there put him
  to sleep. The export's holder runs read a class kept as the rest do (no
  game with holders has one yet; none is a class of kWorldValueClasses).
- Results: Monkey Island 2's things file ("SVOB": 56 answers with a value
  kept, and its shop's arrival with 16 answers of its things so; was
  "SVOA", none); its scenes and characters byte for byte as 0300 left them;
  every other file of every game byte for byte as before (1136 files, the
  mansion's included); two exports identical; the reversed order the same
  answers.
- Not done: in play the woodsmith is never away yet (the saw's purchase:
  the dealer's choices and the pieces of eight, not played; the peg leg
  sawn and the way out of room 14 not modelled, nor his return: once set,
  the bit stays); the bra: none of its way can be played (the bucket's
  choice, the mud, the bucket over the door and its wait, the laundry, the
  ticket by bit 369, the ticket given: a thing taken only in a place arrived
  at with a value is not among those its export gives people); room 15's
  other things that read 361 (its stools, workbench, peg legs, chair, fish
  plaque, calendar) still answered as with him in; 864 and 865 used
  with a second thing; their new names; Pick up on them with the skull
  carried says the line for it still there; the other Monkey Island 2
  things away from its start that their own Pick up takes once a story
  value shows them (room 29's bottle, room 39's mug, room 93's ticket, room
  97's dynamite and rope; 93 and 97 template rooms): not traced to their
  ends.
- Tests: a new verbs self-test line "Monkey Island 2's things" (2 of 2: the
  skull, 864's class kept through a save and a load, given by 865 once; the
  hammer refused with him in, then with him away his shop as its entry
  leaves it, the hammer and nails taken, through a save and a load; each
  value from a damaged state at 2 let go first; on the export before it,
  both fail); 0300's Captain Dread case with another played in his place
  (still awake); test_panel (a new case: the classes kept, the values read
  back) under ASan/UBSan,
  test_world and test_stage; every other verbs line as before (the one-thing
  check's put back: without it, 864's and 865's records fail); the all,
  doors, keep then resume self-tests as before (0300's "put back and
  answered so" among them, passing); 15 mutations caught (3 of the
  export's, 6 of the catalog's, 6 of the new engine's); test_startup,
  test_world_setup and the full data suite. Not tested on an iPhone.

## Tools after 0301 — the bootstrap's patch check without needless copies

tools/bootstrap.py's applied_prefix made a fresh copy of every file the
patches touch (176 files, about 13 MB) for each count of patches it tried,
though a patch that does not reverse leaves the copy as it was (git apply
is all or nothing); tools/test_bootstrap.py, which asks it at every prefix,
took 75 minutes with 301 patches. Now the copy is made again only after a
patch did reverse, and each patch's file list is read once per run. The
same answers: test_bootstrap passes in 8.5 minutes; with the copy kept after
a reversal (a mutant), it fails at prefix 165.

## Patch 0302 — a person's or a shop's conversation played as its game's scripts play it in the new engine: Monkey Island 2's antique dealer's sale of the saw by the money carried, the peg leg sawn and the woodsmith called away, the dealer talked to, the laundry's bucket asked for and filled (monkey2 export version 39)

From 0301's "not done", against the original's scripts (read with
descumm, nothing copied).
- What the original does. A later game's conversation is a menu of its
  verbs (Monkey Island 2's 120 to 128, built by the talk's own script,
  script 32 clearing them), a tap on one taken by its verb script (14 while
  a talk is under way: the choice said by the one played, then its number
  in variable 175), the talk going on by the number. The antique dealer
  (room 48) sells by a thing's Pick up (local script 211): its price from
  the thing's verb 32 (the saw, 540: 25), then, with less than that in 305
  (the pieces of eight, 76, carried while 305 is above 0, named by its
  count by 76's verb 250), his line and nothing; with enough, a choice of
  two, the first the thing given and the price paid (250 run again). The
  laundry's bucket (room 14, 124; Pick up, or Use while it lies there: its
  local 211): three choices (two of them the bucket given; one asking for
  it again, up to fifteen times, given the fifteenth). The dealer's own
  talk (room 48, 545, Talk: local 206): his questions, back to them after
  each answer, one set aside once asked, until the one played goes. The
  saw used on the peg leg of room 14 (130; local 221, while 130 is without
  class 6) gives 130 class 6 and sets 166; leaving by the street (126,
  its verb 255) with 166 set clears it and plays 222, bit 361 (the
  woodsmith called away, 0301's rows); room 14's entry clears 166. The
  bucket used with the mud of room 20 (211, 212, 213; local 212) sets bit
  367 while it is clear.
- New engine, before. Each of these was the first line of its talk and
  nothing more: no saw, no bucket, so the woodsmith was never away; Talk to
  anyone of a later game's cast said "Hello.". And every answer in the
  antique shop that moved the camera (every Pick up of a thing for sale,
  516 used with 245) gave the Big Whoop map piece (519): the game's start
  keeps room 7's own scroll script (its local 207), and the things
  export's arrival in room 48 ran room 48's own 207, the figurehead's
  trade, at each move of the camera (0293 found that start's script, not
  this). A free map piece, the figurehead never traded.
- New portable module common/scummverse_talks.{h,cpp} (and the plain-types
  bridge scummverse_talks_engine.h): the talks file "<game>-talks.svq"
  ("SVQ1") read and written; per talk its thing, verb and person (costume),
  the value kept it reads, its ways of beginning by that value and the
  money carried (a range), its menus (each choice's number in its game, its
  text, its step), each step's lines (who says each), values kept left,
  money added, things given, taken and shown anew, and its next menu or the
  end; menus a graph (a talk that comes back to its questions comes back to
  one menu). Damaged files refused (cut short, longer, a menu that is
  none, a choice twice, ways of beginning that overlap, a line by no one,
  past its most: 64 talks, 256 menus, 16 choices); tools/test_talks.cpp
  (ASan/UBSan, TSan).
- Export (scummverseExportTalks, after the things and the fights): each
  row of kWorldTalks from the game's start, its place arrived at, the one
  played at the thing, its verb as the game's sentence runs it; frames
  played on until a menu is up (kWorldTalkChoices) or the game hands the
  hold back (or nothing of the talk runs); every choice of every menu
  played again from the start as a tap on it through the game's verb
  script. Menus told apart by everything the game has then (variables,
  bits, owners, pictures, classes, the talk's running scripts, where and
  with what) but what changes by itself while it waits. Money none and
  plenty; where they differ, the least that plays as plenty, found by
  halves, each side of it checked (the sale: 0..24, 25 on). A choice not
  taken as a tap takes it, a talk that never ends or leaves its place,
  more menus than a file holds, money not told apart at one count, or a
  row's `gives` given by none fail tools/export_worlds.py (which now copies
  *.svq). Mad Marty's talk (room 14, 127) is such a failure: his ten
  asked-once bits make more than 256 menus, so it is not a row. The things
  a talk gives (`gives`: the saw, the bucket) are carried in the answers of
  two. kWorldDoorValues and kWorldEntryValues checked by playing the door
  and the entry. kWorldScrollStarts (Monkey Island 2): the start's own
  scroll script let go on arriving elsewhere, in the things export and the
  talks export.
- New engine: a verb on a thing (Pick up, Use, Talk on its person's own
  thing) or Talk to a person that opens a talk plays it: its opening's
  lines, then its choices in 0298's choice list (phone-sized rows, paged),
  each tapped: its lines (the choice said first by the one played), the
  values kept it leaves, its money, the things it gives (carried, gone from
  where they lay) or takes, those shown anew; to its next menu or its end.
  No way of beginning so (none here): the thing's usual answer. The money
  is a value kept (305; "SVS9", never below 0, older states with none); its
  thing carried while there is any, by the name its game gives that count.
  Leaving a place by a door with a value so (kWorldDoorValues), and
  arriving at a place (kWorldEntryValues), as their scripts leave them. A
  talk under way is let go on entering another place or loading.
- Results: Monkey Island 2's talks file (4 talks, 34 menus, 70 choices, the
  sale told apart by money; 186 runs; 7436 bytes); its things file: 72
  answers by a value kept (was 56: the peg leg and the mud), 8326 answers
  of two (was 6874: the saw and the bucket carried; the map piece's own
  gives gone), 5937 of one (was 5945: room 48's Pick ups, and rooms 20, 50
  and 53, without the stray scroll script; no answer gives 519 but the
  figurehead given to the dealer); its scenes and characters byte for byte
  as 0301 left them; every other file of every game byte for byte as before
  (1139 files, the mansion's included); two exports identical; the
  reversed order the same answers (its talks file identical).
- Checked on another game, not shipped: a scratch catalog row for Monkey
  Island's SCUMM Bar (room 28, 350, Talk; its choices 120.. into 193, a v4
  edition) exported two menus of four, eight choices, each its lines; its
  export unchanged here (no dead end found that a talk there fixes).
- Not done: money's ways in are not played (the Bloody Lip's job, room 9,
  420 pieces of eight, needs its cook fired first, bit 567, the rat in the
  stew; polishing the peg leg gives one at a time only up to 19), so in
  play the saw is still not afforded; the check gives the wages directly.
  The woodsmith's return (362, global script 77) not played: once away he
  stays. The bra's way after the mud: the bucket over room 13's door (123,
  local 207) and its wait (208: 7200 ticks or the one played at the room's
  left; 209 sets 368), room 14's entry with it (369), the ticket (111)
  shown by 369, given to Mad Marty (local 203: the bra, 128) — none played.
  The bucket's new name once filled; a talk's own bits not kept between its
  plays (each begins as from the game's start but for kWorldKeptValues and
  the money); a random line of a talk recorded as one of its variants;
  Mad Marty's talk and talks of more menus than a file holds; the shop's
  other things for sale (their overstock copies, 547 to 552); 0281's
  example comment (516 used with 245 giving the map piece) was this bug;
  Fate of Atlantis's start's scroll script left as it is (15 more Give
  answers there once let go, rooms 29 and 66, not checked).
- From the review of 0302: a place's entry values (kWorldEntryValues) were
  applied on every arrival enter() saw, the app resuming where it was kept,
  the tour's stops and its return, someone else played or another game and
  back among them; each let the laundry's 166 go once the peg leg was sawn,
  and sawn already it could not be sawn again, so the street never called
  the woodsmith away and his hammer and nails were lost for good. Now they
  are applied only on arriving by a way of its game (a door gone through,
  an answer's way), never on the tour; a door's values (kWorldDoorValues)
  the same, the tour paused counting as the player's own (as doorAllowed).
  A place left any other way keeps its value, so its door (the laundry's
  only exit) does what its script does on coming back. A step's kept values
  are held only as worldKeptValueAs reads them back, as a load does. Counts
  and money are summed wide and held within 0 to the most an int holds, on
  load too. Game text in comments and progress entries replaced by numbers
  (choice 122, the saw). The conversations line's peg-leg step now covers a
  launch there and the tour out, back, out and home (166 kept), and an
  arrival by the door letting 166 go; 3 mutations caught; test_talks
  (ASan/UBSan, TSan), test_panel, the verbs self-test (every line as
  before) and keep then resume.
- Tests: a new verbs self-test line "Monkey Island 2's conversations" (4 of
  4, 23 choices tapped as a player taps them, each choice's step said
  first by the one played: the saw picked up with no money, nothing; with
  the wages the dealer's two choices, the second nothing, the first the
  saw and 25 paid, the pieces of eight renamed, through a save and a
  load; the peg leg sawn, again redundant, the street calling the woodsmith
  away, his shop without him, the hammer taken, through a save and a load;
  sawn on a visit left another way, the laundry's entry letting it go; the
  dealer talked to; the bucket: choice 122 nothing, given up on nothing, asked
  fifteen times given, the other way given at once, filled with mud, again
  their line, through a save and a load) and tools/test_sandbox_engine.py's
  check of it, gated on monkey2-v39; the given-away and two-things replays
  leave a record a talk plays to it and carry what a talk gives;
  test_talks (ASan/UBSan, TSan), test_panel, test_world; every other verbs
  line as before but Monkey Island 2's counts of its answers (above) and,
  as the random draws before them go, the Curse's untapped held things (4,
  was 0; as before with 0301's worlds) and the sword fighting's fights;
  the all, doors and keep then resume self-tests as before (and with
  0301's worlds every verbs line as before but the version-gated one);
  25 mutations caught: 11 of the module's (one equivalent set aside), 6 of
  the export's and catalog's (money not banded, the tap written straight
  into its variable, the start's scroll script kept, the wrong choice
  variable, Mad Marty's row, a door's check turned: each fails
  tools/export_worlds.py, or the new check), 8 of the new engine's (the
  door's value not let go, the entry's values, the money not paid, the
  money not loaded, the money not read at the start, its thing not
  carried by name, the act and Talk hooks); one equivalent with today's
  data set aside (the given-away replay's leaving of a record a talk plays:
  no such record gives a thing now). The python check run on the verbs
  output as it is, and changed (a failure, no talks read, few choices):
  each caught; test_startup, test_world_setup and the full data suite.
  Not tested on an iPhone.

## Paused after 0302 (work in flight, not in any patch)

Paused at the user's word. Everything through 0302 is committed and
pushed; the engine tree is exactly 0001-0302.
- 0302's full data suite was stopped after 45 of 50 had passed (the sandbox
  test among them, and the bootstrap check): test_story_engine,
  test_story_differential, test_playthrough_engine, test_playthrough_zak and
  test_scene_authenticity were not run on it. 0301 passed all 50.
  Resumed: those five then passed on 0302 too, so 0302 has passed all 50.
- Two agents were stopped mid-work; their drafts were in the session's
  scratch folder only and are not kept: Day of the Tentacle's things shown
  only by story state (planned as 0303) and Monkey Island 2's money (the
  Bloody Lip job once the cook is fired, bit 567; the peg leg's polishing,
  up to 19; planned as 0304, so the saw can be bought in play).
- Next: run the five suites above on 0302; then those two again from the
  start, and Monkey Island 2's other talks (Mad Marty's, over 256 menus
  as exported), the rest of the bra's way, and the woodsmith's return (362).

## Patch 0303 — Day of the Tentacle's kids' own things from its start carried in the new engine, what they open and show played as a player plays them (the horse's dentures, Oozo's box), and its time capsule's vinegar by the wine put in (tentacle export version 36)

From 0294's "not done", against the original's scripts (read with
descumm, nothing copied).
- Survey. The 59 things its scripts ever carry (its boot script, global
  script 1, hands every one out on a debug start) against its things file
  as exported (0302's, "tentacle-v35"): 28 could be had in the new engine
  (lying touchable with an answer that takes them, made touchable by an
  answer and then taken, or given by one), 31 were dead ends. Of those, the
  kids' own three and the three things only they lead to are this patch's;
  the rest are below ("not done").
- What the original does. The end of its opening (global script 55) picks
  up 709, 710 and 711 from room 61 and gives them to Laverne (2), Bernard (1)
  and Hoagie (3): the scalpel, the textbook and the can-opener. Room 61 is
  no place (a room of the kids' inventory things only), and the export
  carried only what the start leaves lying in a place exported, so none of
  them was ever carried. The textbook used on the horse of room 21 (145:
  its verb 23, which 710's Use hands on to) plays local script 202 while bit
  104 is clear: the glass (146) shown with the dentures (147) in it, 147 no
  longer untouchable; picked up, they are taken and the glass shown
  without them. The scalpel used on Oozo (room 26, 186: its verb 49) plays
  local script 201: Oozo popped, his box (185) and 191 made touchable. In
  the past (room 13) the wine (128) used with the time capsule (84) or with
  Thomas Jefferson (85), or given to him (his verb 13 hands each to the
  capsule's verb 60), is put in the capsule: the wine gone, bit 6 set. In
  the future (room 44) its capsule (441) is opened only by the can-opener:
  441's verb 13 hands that Use, while it is shut, to local script 200, which
  opens it and, with bit 6 set, shows the vinegar (442) and makes it
  touchable; the room's entry, with bit 6 set and the capsule open, shows it
  likewise (and with bit 6 clear hides it, untouchable); the vinegar's Pick
  up (and its Pull, which hands on to it) clears bit 6 and takes it. The
  vinegar is one of the three things Red Edison (room 16, his local script
  205, once given the paper: bit 7, local 208) takes for his battery.
- New kWorldStartThings (common/scummverse_world_catalog.h): a thing a
  game's start gives one of its players where its code lies in a room no
  place exports; Day of the Tentacle's three from room 61. The export
  carries each in its answers of two as any thing carried, the one played
  there's (one its start left in another kid's hands given to them, as its
  toilets' flushes give them; else an answer with Laverne's scalpel in the
  present is filed as using it up), named for its things file's icons; each
  row checked against its game's start (one of its players has it, or no
  one: the export's start has the lead's, Bernard's, hands emptied for its
  panel, his textbook too; its code in that room, which is none of the
  places): a mismatch fails tools/export_worlds.py. The new engine carries
  them, by their names, the first time one of the game's places is shown,
  once (kept as the value kWorldStartGiven of the game, "SVS9"; a state of
  before 0303 given them then; a damaged state's at another value let go),
  never two of one; not on the tour, for a close-up, nor while self-testing
  but in its own check.
- The vinegar: bit 6 kept (kWorldKeptValues) and read by six rows of
  kWorldValueReaders (the wine with 84 and 85 and given to 85; the
  can-opener on 441; 442's Pick up and Pull with 441 open). New
  kWorldValueArrivals `need`, a thing of the place its entry also wants in
  its picture 1, as a value reader's: room 44 arrived at with bit 6 and the
  capsule open shows the vinegar; the new engine shows the place so only
  while that thing is in its picture 1 too. The export's value-reader runs
  file a thing the answer shows in a picture of its own that the place as
  exported has away, and the arrival with the value left touchable already,
  as made touchable by it: the entry with bit 6 set and the capsule shut
  leaves 442 touchable unseen, and the new engine shows the place as
  exported then (no arrival so), where 442 is untouchable.
- The kids and the Chron-O-Johns in the new engine. Each kid is one of the
  cast in a place of their own time (Hoagie in room 7, Bernard in 26,
  Laverne in 44); the one played is whoever the player chooses (any of the
  cast, a visitor, one of the kids), and kWorldPlayedIn only says whose
  lines its export records where. What is carried goes with the one played
  to every place of the game, so no flushing is needed to hand a thing to
  another time. The three Chron-O-Johns are doors of its map: the past's
  (room 11, 50) to the present's (29, 216) and back, the future's (57, 593)
  to the past's; no door leads into the future, whose places are reached
  from the game's list (its landmark 46). The original's toilets (51, 217,
  591), its kid switching and its time travel's battery and diamond are not
  played, and none of them stands in the way of a thing here: no step of
  time travel was needed for these dead ends.
- Results: Day of the Tentacle's things file "SVOB" (was "SVOA"): 9965
  answers (was 8928: 970 of two with the kids' own things, 30 of theirs used
  with another carried, 37 of the things they show, from the pictures they
  leave them in: the dentures, Oozo's box and 191, the vinegar, Nurse
  Edna's 206 once she is read the textbook in room 28), 53 by a value kept
  (the wine's 12, the can-opener's 4, the vinegar's 8, room 44's arrival
  and 28 answers of its things so), 3 icons (the kids' own, carried by
  their names); its scenes, characters and verb panel byte for byte as
  before; every other file of every game byte for byte as before (1137 files
  exported from nothing, the mansion's included); two exports identical;
  the reversed order the same answers. Now 25 of the 59 are dead ends: the
  scalpel, the textbook, the can-opener, the dentures, Oozo's box and the
  vinegar can be had.
- Not done (traced, by number): the quill pen (room 13, 82: its Pick up
  only with 216 at 5, the founding fathers' story of global scripts 21 and
  22 and room 13's local scripts) and the blanket (88: bits 11 and 47, the
  same story); so Red Edison's battery (114: local 210 after the paper, the
  oil, the vinegar and the pen, bits 7 and 140 to 142, 213 counted; then its
  Pick up, local 212) and its charge by Ben Franklin's kite (room 9, 34 and
  the lab coat, global script 11) are not played; the lab coat (room 16,
  112: its Pick up only once class 6 is cleared, local 204, the sign of room
  34, 300, given to Red Edison; its game starts it with that class, which a
  value kept as a class, 0 as the game starts, cannot say yet); the dime of
  room 34 (309, global script 56, the gum 307 freed by the crowbar 364: no
  answer of two with the crowbar is recorded, its runs left out); the wine
  given to Thomas Jefferson in room 11 (48, bit 6 too: he is not there as it
  is exported). One thing's answers that read who has a kid's own thing
  (room 26's Oozo opened, 186's verb 2, by Bernard with the scalpel; room
  50's local 201 by Laverne's) are still recorded as the start has them.
  Not traced: 121, 163, 182, 184, 187, 252, 267, 275, 305, 337, 347, 423,
  439, 508, 513, 533, 586, 613; 576 and 577 lie in room 55, which no place
  exports.
- Tests: a new verbs self-test line "Day of the Tentacle's things" (4 of
  4: the kids' own things given at 2 from a damaged state let go, none given
  while self-testing, all three carried by their names once on showing a
  place, through a save and a load, not again on showing another nor once
  one is gone; the textbook read to the horse, the dentures made touchable
  and taken, the glass so, through a save and a load; the scalpel on Oozo,
  his box made touchable and taken, the scalpel kept; the wine taken and put
  in the past's capsule, bit 6 at 2 from a damaged state let go, the
  future's capsule shut and its vinegar unseen, Open not opening it, the
  can-opener opening it (kept) and the vinegar shown, taken, bit 6 let go,
  through a save and a load, not shown again; the capsule opened first,
  nothing shown, nor on entering again, the wine given to Thomas Jefferson,
  the vinegar shown on entering, pulled, bit 6 let go, not shown again; the
  wine in with the capsule shut, nothing shown) and
  tools/test_sandbox_engine.py's check of it, gated on tentacle-v36 (with
  its records with the kids' own things replayed: one in fifty untried at
  most, 18 things revealed at least); test_panel (a new case: the rows, the
  value kept given, an arrival's need, the time capsule's rows), test_world,
  test_stage and test_talks under ASan/UBSan; every other verbs line as
  before but Day of the Tentacle's counts of its new answers and, as the
  random draws and the state its replays leave go, the sword fighting's
  fights won and The Curse of Monkey Island's untapped held things (0, was
  4); with 0302's worlds every verbs line as before but the version-gated
  ones (the new one 0 of 0; the revealed line's exports of 0281, 7 of 7:
  the tentacle marker is v35 there); the all, doors and keep then resume
  self-tests as before; 19 mutations caught: 6 of the export's (a row's
  check turned: tools/export_worlds.py fails; a kid's thing not given to the
  one played, the arrival's need not set, the touch not filed, the icons not
  written: the new check, the arrival's once its vinegar's picture is
  checked too; the rows not carried at all: the python check), 6 of the
  catalog's (the Pull and Give rows, room 44's need: the new check; a row,
  the given value at kWorldHeld, a need of the cast: test_panel), 7 of the
  new engine's (the start's things not given, given while self-testing, the
  arrival's need not read, the given value at 2 kept or at 1 not kept, never
  kept so: the new check; the two-thing replay without them: the python
  check); one not caught (the revealed check's replay without them: its
  answers 133 to 111, not playable 4 to 7, counted, not asserted) and one
  equivalent with today's export (none carried twice: all three are always
  given at once); the python check run on the verbs output as it is and
  changed (a failure, fewer cases, no line, fewer revealed, many untried):
  each caught; test_startup, test_world_setup and the full data suite.
  Not tested on an iPhone.

## Paused after 0303 (work in flight, not in any patch)

Paused at the user's word. Everything through 0303 is committed and
pushed; the engine tree is exactly 0001-0303.
- 0303's data suite was stopped after 45 of 50 had passed (the sandbox
  test among them, and the bootstrap check): test_story_engine,
  test_story_differential, test_playthrough_engine, test_playthrough_zak and
  test_scene_authenticity were not run on it. Resumed: those five then
  passed on 0303 too, so 0303 has passed all 50.
- Ready but not integrated (in the session's scratch folder only, not
  kept if the machine is reclaimed): 0304, Monkey Island 2's money earned
  in play (the rat trapped in room 14's box and put in the kitchen's soup,
  bit 74; the cook fired, bit 71; the bartender's job, room 9, paying 420;
  the saw bought with it; talks file "SVQ2": talks reading up to three
  more values, steps that take the one played elsewhere). Its review was
  stopped before it reported.
- Stopped mid-work: the review fixes of 0303 (Oozo's box drawn, room 26's
  185 in picture 1 while touchable; bit 104 kept so the horse's sleep is
  not played twice; Oozo, costume 107, gone once popped; each start thing
  recorded as given by itself), planned as 0305 (tentacle v37); and
  Monkey Island after its three trials (the dock's cut-scenes, the
  governor's mansion, the crew and Stan's ship, the purse 194), planned
  as 0306.
- Next: the five suites above on 0303; review and integrate 0304 (or redo
  it from its doc if the scratch is gone); then the 0303 review fixes and
  Monkey Island after its trials again.

## Patch 0304 — Monkey Island 2's money earned as a player earns it in the new engine: the rat trapped in the laundry's box and put in the Bloody Lip's soup, its bartender's talk by the values it reads, the cook fired, the job taken and its wages paid, the one played sent into the kitchen; the saw bought with them (monkey2 export version 40)

From 0302's "not done", against the original's scripts (read with
descumm, nothing copied).
- What the original does. The money (305, the pieces of eight, 76) is 0
  from the export's start (only the start's test shortcuts, global script
  1, set it). Its early ways in and out: the Bloody Lip's job (room 9, its
  bartender 73: his local scripts 213 then 202; 420 by local 204's first
  choice); polishing a peg leg in the laundry (room 14, its actor 12: local
  212 and a choice of 209, one at a time while below 19, 5912 once bit 321
  is set), with polish the woodsmith sells for one (room 15, 148, while bit
  356); the bartender's drinks (local 220: one each, the eleventh on him,
  variable 504), offered only once a library card (306) is shown, never
  from the start; Captain Dread's charter (room 22: 20, with more than that
  carried); the antique dealer's sale (room 48: the saw at 25) and the later
  islands' (rooms 33, 46 and 48). The job: the bartender offers the
  stew (choice 120) only with the rat in the soup (bit 74). The rat (room 14,
  135; its actor 4, the cast's costume 73) is trapped in the laundry's box
  (131): opened (its local 213: picture 2), the stick (133, given by room
  4's 26) used on it lays it there propping it (local 215: its owner the
  place, picture 1, touchable), the cheese (132, given by room 12's bowl 106,
  which 105 used with the kitchen's knife 99 reveals) used on it lays it in
  the box (local 216), the string (134, given by room 21's 216) used with the
  stick lying there is tied to it (the stick's Use: laid there too); the rat
  comes to the cheese 2 to 4 seconds after it lies in the open box and stays
  while the one played keeps 30 away (local 218 sets 165, 219 clears it);
  the string pulled (local 217) shuts the box, gives back the stick and the
  string and, with 165 set, traps the rat (135 given class 6, its actor
  gone, the cheese gone: owner 14); opened again the box shows the rat,
  touchable, and its Pick up takes it (class 6 let go). The rat used with the
  kitchen's soup (room 11, 96: 135's Use hands on to 96's) sets 74 and is
  gone. Asked about the stew, the bartender tastes it, fires his cook (bit
  71; local 201 walks the cook out of the bar) and offers the job (bit 94,
  local 203, then 204's choices): the first takes it (bit 77), pays a week
  in advance (420, the money's thing named by 76's verb 250) and sends the
  one played into the kitchen (204's loadRoomWithEgo, by its door 91); with
  71 and not 77 the job is asked about again (choice 120: 204's choices).
  The kitchen's entry leaves the cook out once 94 is set. Bit 567, which
  0302's notes took for the cook fired, is the game's easy mode (global
  script 131, chosen at its title; 0 as the export starts it): with it the
  cook is gone from the start and the job is in the talk at once.
- New engine, before. None of it was played. The cheese, given only by an
  answer the export plays after its answers of two (106, which only an
  answer of two reveals), was never used with anything; the box's answers
  of two were played only shut; the stick and the string were never laid
  there, the rat was untouchable as its game starts it and never carried, so
  74 was never set; the bartender's talk was none ("Hello."), the job never
  offered. In play the saw could never be afforded (0302's check gave the
  wages directly). Nor was an answer of two on a thing in a picture past 1
  (the box opened) ever looked up.
- Now the talks file is "SVQ2" (common/scummverse_talks.{h,cpp}; "SVQ1" is
  none now, the version moved on): a talk may read further values kept
  (kWorldTalks' `also`, at most 3), its ways of beginning by them all; a step
  may take the one played to another place (its room, spot and way; the talk
  over there). The export plays a talk with every combination of the values
  it reads (each at 0 and at each kWorldKeptValues lists), a way whose graph
  is an earlier way's sharing its menus; a cut-scene that shows another
  room a while, the one played still in the talk's place (its caption:
  the bartender's talk of business, Largo come in, global script 70, room 10)
  played on there; a step that takes the one played to another place
  exported played on until it settles, the talk's end there (else, as
  before, a mismatch). The things export: rows of kWorldValueReaders on a
  thing of kWorldPastPictures played from that picture too (the box's 2);
  their thing or `need`, where one of kWorldPutBacks, lying there (its owner
  the place, touchable); the one used, put back there, listed in its place
  as 0300's answers of two list one (and counted for 0300's check, now made
  after these); a value of kWorldLyingValues set while its thing lies so
  (165 with the cheese in the box: the rat's walk not waited); the things
  of kWorldLateCarried carried in the answers of two and these rows though
  no answer before them gives them (the cheese and the rat). The new engine:
  an answer of two on a thing in a picture past 1 where a value reader
  answers it so; a talk begun by every value it reads; a step's way taken
  once its lines are said, as an answer's way (goThere: arrived at by a way
  of its game, its entry values so). Catalog (Monkey Island 2's): the rat
  trapped kept as 135's class 6 (kWorldKeptClasses' third row), bits 74, 71,
  94, 77 kept; nine rows of kWorldValueReaders (the stick and the cheese
  into the box opened, the box shut with the stick there (its line), the
  string tied to the stick, the string pulled with the cheese there and
  without, the box opened and the rat picked up by the rat trapped, the rat
  into the soup); the stick, string and cheese put back in room 14; the box's
  picture 2; 165 while the cheese lies in its picture 1; the cheese and the
  rat carried late; the bartender's talk (room 9, 73, Talk, costume 17) by
  74, 71 and 77; the cook (costume 29) gone once fired, the rat (73) gone
  trapped, once in the soup and while carried or shown in the box
  (kWorldCastThings); the kitchen arrived at with 94 (98 untouchable).
- Results: Monkey Island 2's things file: 100 answers by a value kept (was
  72), 8362 answers of two (was 8326: the cheese and the rat used with
  others), two places arrived at with a value (the kitchen too); its talks
  file 5 talks, 58 menus, 148 choices, 598 runs, 42824 bytes (was 4, 34,
  70, 186, 7436; the bartender's 24 menus, three graphs for his eight ways
  of beginning); its scenes and characters byte for byte as 0302 left them;
  every other file of every game byte for byte as before (1139 files, the
  mansion's included, against 0303's tree and against 0302's: Monkey Island
  2's own files the same on both); two exports identical; the reversed order
  the same answers (its talks file identical). tools/export_worlds.py also
  fails now where a game's talks file is not written at all ("talks
  skipped": ways of beginning by several values that overlap, not a whole
  file).
- Not done: the rat's walk to the cheese and away from the one played (165
  taken as set while the cheese lies in the open box), the box shutting as
  the one played walks away unless propped (213: the cheese laid before the
  stick is laid as with the stick there, where its game shuts the box over
  it; the box shut with the cheese in it leaves it touchable unseen), a
  trapped rat let out by the box left open on coming back (202), the rat
  still shown in the laundry once trapped until it is entered again (gone
  at once when picked up), the
  string's Pick up and Use (which pull it too), the stick taken back out of
  the box as recorded (the box shut, the cheese hidden; the bowl gives
  another, where the original says none is needed); the other money (the
  polish and the polishing, the drinks, Dread's charter: the new engine's
  sea map needs none; the later islands'); the kitchen's door to the bar not
  barred while the job is held (91's refusal), the soup's new names, Largo's
  business bit (72) and the talk's other asked-once bits not kept between
  plays; Mad Marty's talk (more menus than a file holds) and the bra's way:
  not reached. Not tested on an iPhone.
- From the review of 0304: the string used with the stick while both were
  carried tied itself (the export lays a put-back row's thing in the box
  for every run, so its tied answer was filed from picture 0 too, and a
  carried thing reads as in picture 0): the string left the inventory and
  showed tied in room 14 with the box shut. A value reader of a put-back
  thing is not read while it is carried (its plain answer: the refusal,
  the string kept). The cook fired by the stew asked about stayed in the
  bar until it was entered again: one of the cast a talk's value takes
  away (castGone) is now off the stage at once. The saw's check earns the
  wages only with every place of their way installed (else given, as
  before). A comment's facing order corrected (0 left, 1 right, 2 down, 3
  up), the cut-scene's caption no longer quoted, and tools/export_worlds.py
  keeps its executable bit.
- Tests: the verbs self-test line "Monkey Island 2's conversations" (5 of
  5, was 4 of 4: 26 choices tapped, 4 kept through saves and loads, 420
  pieces of eight earned in play; the saw bought with them, no money given):
  the knife taken, used on 105, the bowl picked up (the cheese); the stick
  and the string picked up; the box opened, the stick and the cheese laid
  in it, the string tied to the stick, through a save and a load; the string
  pulled (the rat trapped, the stick and the string carried again, the cheese
  gone); the box opened, the rat picked up, off the laundry's stage through a
  save and a load; put in the soup (74); the bartender talked to, the stew
  asked about (71, 94), the job taken (77, 420, the one played in the
  kitchen), through a save and a load, the cook gone from the bar; talked to
  again, no job among his choices; tools/test_sandbox_engine.py's check of it
  gated on monkey2-v40 (five cases, 26 choices, 4 kept, 420 earned, its
  talks file wanted). Every other
  verbs line as before but Monkey Island 2's counts of its answers (above:
  its two things 8327 of 8362, 7 more not tried as answered now by a value
  kept; its one thing 5975 records, 7 away, the rat's from its picture 1; its
  speakers 122; its unanswered 2370 records; given through 102 and 48) and,
  as the random draws before them go, the sword fighting's fights (40, 24
  won; was 30, 16 won); the all, doors and keep then resume self-tests as
  before (each on 0303's tree and on 0302's); test_talks (ASan/UBSan, TSan: a
  talk by three values, a step's way, damaged further values and ways
  refused), test_panel (a new case: the rows above), test_world and
  test_stage. 23 mutations caught: 5 of the module's (by test_talks: the
  further values not read, a step's way not written, a way going on to a
  menu accepted, a begin's further values dropped, ways by other values
  taken as overlapping), 9 of the export's (the further values not set, the
  caption not played on, a step's way not filed, the one used not put
  back, nothing laid, the rat's value not set, the box's picture 2 not
  played, the cheese and the rat not carried: each by the export's own
  check or the verbs line; the combinations' index not moved on: no talks
  file, caught by tools/export_worlds.py's new check and the python gate), 6
  of the catalog's (the rat not taken off the stage while carried, the cook
  not gone once fired, the bartender's further values, the string pulled
  with the cheese there, the stick not put back, bit 74 not kept) and 3 of the
  new engine's (an answer of two from a picture past 1 not looked up, a talk
  begun by its first value alone, a step's way not taken); the python check
  run on the verbs output as it is and changed seven ways (none earned, a
  case fewer, one kept fewer, another sum, a failure, no cases, fewer
  choices): each caught; test_startup, test_world_setup and the full data
  suite. Not tested on an iPhone.

## Patch 0305 — the Last Crusade's opening as a player plays it in the new engine: Henry's house's table cloth off by its plant moved, the sticky tape made the small key at Indy's office's jar, the chest under the cloth unlocked with it and opened, its old book taken; Venice's wine bottle given once looked at (indy3 export version 32)

A survey of the opening (Barnett College, Henry's house, then Venice and
its catacombs) against the original's scripts (read with descumm, nothing
copied), for the steps a player needs that the new engine could not play.
- What the original does. Indy's office (room 2): the package (68) picked
  up by its local script 201 (the junk mail, 65 to 67, gone), opened (bit
  1503, named anew as the diary). Henry's house (room 7, its menu's area):
  the table cloth (134), pulled or picked up, is pulled off only with the
  plant (131) moved first (its Pick up: its picture 1, untouchable); else
  the one played's line. The chest (135) is shown while the cloth is in its
  picture 1 (its parent), the old book (136) while the chest is (opened),
  the sticky tape (133) while the bookcase (129) is (pushed). The chest
  starts with class 6, locked: opened, its line; used with 133 while 133
  has class 6, unlocked (its class 6 taken) and opened (global script 26),
  else their line. The tape has no class 6 from its start: used with the
  jar of Indy's office (room 2, 71; the tape's Use hands on to the jar's),
  a cut-scene names it the small key and gives it class 6; with class 6,
  their line. The old book is offered in the diary's place in a later
  scene (global script 104). Venice's piazza (room 15): the wine bottle
  (203) on its café patron's table, looked at while it lies there, his
  local script 210 gives it class 6 (the one played's line and his);
  picked up, his 209: with class 6 given (his line), without it his
  refusal. Filled at a fountain (room 15, 204; room 1, 24: global script
  127, class 10), it puts out the catacombs' torch (room 51, 669), whose
  pull opens the way to room 60.
- New engine, before. The export played each of these from the game's
  start: the plant in place, the tape still tape, the chest locked, the
  bottle not yet looked at. So the cloth never came off and the chest was
  never found, the tape never became the key, the chest was never
  unlocked or opened, the old book could never be taken, and the bottle
  was refused for good, never carried nor used with anything (its answers
  of two none).
- Now. kWorldValueReaders' rows of a later game read the plant's picture
  (the cloth's Pull and Pick up, `need` 131), the tape's class (the jar's
  and the chest's Use with 133), the chest's (its Open) and the bottle's
  (its Look and Pick up), each played by the export at each value, its
  answer and what it leaves filed, the new engine answering by the value
  kept now. kWorldKeptClasses (0301's) takes a class given as its negative:
  one its game starts the thing with, which its scripts take (the chest's
  6), kept as 1 while the thing is without it, so that 0 is the thing as
  its game starts it as every value kept is before an answer leaves one
  (worldKeptClassNumber, worldKeptClassHas, worldKeptClassValue: the
  export's runs read and write it so). The bottle is carried in the answers
  of two (kWorldLateCarried, 0304's), and in the "verbs" check's replay of
  them likewise from the place it lies in. The "verbs" check's replay of a
  thing's own records puts a thing its rows want in its picture 1 (`need`)
  back in the picture its game starts it in first, as 0301's puts a value
  kept back (the plant moved by its own record, before the cloth's).
- Results: the Last Crusade's things file: 23 answers by a value kept (was
  none), 10185 answers in all (was 9599: 592 of the bottle used with
  others; 6 of it used on from its picture 1, which no thing carried
  lies in, not now), its answers of two 3865 (was 3324: 29 things carried,
  was 28); its scenes and characters byte for byte as before; every other
  file of every game byte for byte as base+0304 (the mansion's included);
  two exports identical; the reversed order the same answers.
- Dead ends found and not fixed here (by number): the whip (room 15, 202),
  which the piazza's entry gives the one played, never carried (no answer
  takes it; its uses: the catacombs' wooden plug, room 61, 749, the
  castle's brick, room 13, 164, and the Grail, room 93, 945); the
  library's slabs (rooms 179 to 183, 253 to 261) all doors to room 19,
  which has no door out (its hole overhead, 278, runs global script 53
  back to the room it came from), where the original takes the one played
  there only with the metal post (272) used on a wrong slab and the diary
  carried (local 204), and to room 50 for the one slab its global script
  119 chose at random (local 201): the door maps' (tools/world_maps.py);
  the bottle's water (class 10) and the torch: the torch a door here; the
  new names the tape and the package take (133, 68); the chest opened again
  while open and unlocked, the plain answer (its locked line), as a run
  that says and changes nothing is filed for none. Conversations: the
  opening's only menus are travel (room 6's local 200, room 15's local
  204: verbs 90 to 92 by a local verb script setting variable 114); the
  castle's guards' talks are v3 menus of verbs 120 to 125 by global verb
  script 18 into 114 (global scripts 70, 71, 86, 103), which
  kWorldTalkChoices could take as {3, 114, 120, 125}: not tried. No IQ or
  fight scene in the opening blocks the way (the gym's boxing, room 73,
  is apart from it).
- From the review of 0305: the small key used at a fountain still said the
  tape's line (global script 127 reads 133's class 6 for room 15's 204,
  room 1's 24 and room 55's 707; their records of two were filed from the
  game's start): three value-reader rows for them, reading the tape's kept
  class. An unused helper of the self-test let go (a compiler warning).
- Tests: a new verbs self-test line "the Last Crusade's things" (2 of 2, 2
  kept through saves and loads): Henry's house as its game starts it (the
  cloth and the plant there, the chest hidden); the cloth pulled with the
  plant in place, its line alone; the plant picked up (its picture 1,
  untouchable), through a save and a load; the cloth pulled off, the chest
  there, opened: locked (its line); the bookcase pushed, the tape behind
  it taken; used with the chest as tape, their line; at Indy's office used
  with the jar: the key (kept), again: their line, still the key, through
  a save and a load; the chest unlocked and opened with it, the old book
  in it; shut and opened again, opened; the old book taken, through a save
  and a load; the cloth picked up, not pulled, once the plant is moved;
  the bottle picked up before it is looked at: refused; looked at: its
  class kept, through a save and a load; picked up: carried; used with the
  piazza's fountain: its line; through a save and a load, not shown again;
  each line the one its things file has for that value; a damaged state's
  key, chest and bottle at 2 let go. tools/test_sandbox_engine.py's check
  of it gated on indy3-v32 (two cases: rooms 7 and 2, room 15), with its
  records of two tried but one in fifty at most (the bottle's replayed);
  passes with the export before (0 of 0). Every other verbs line as before
  but the Last Crusade's records of two (4105 of 4168, 63 not tried; was
  3531 of 3582, 51: the bottle's), and, as the random draws before it go,
  Monkey Island's sword fighting's fights (38, 20 won; was 40, 24 won);
  the one thing records of the Last Crusade as before (the plant put back
  first); the all, doors and keep then resume self-tests as before.
  test_panel (a new case: the negative class's reading and writing both
  ways, every row read back as written, the Last Crusade's rows, the
  bottle carried late, the version; ASan/UBSan), test_world and test_stage
  (ASan/UBSan). Two exports identical; the reversed order the same answers
  (its things file in another order); every other file of every game byte
  for byte (1139 files against base+0304, the mansion's included). 13
  mutations caught: 6 of the catalog's (the cloth's Pull row dropped: its
  case not counted, caught by the python gate; the chest's class not
  negative; the bottle not carried late; the jar's row reading nothing;
  the bottle's class another; the chest's Open row dropped), 2 of the
  export's (a class written, or read, as itself whatever its sign), 2 of
  the new engine's (the plant not put back before the cloth's records:
  four records not as recorded; the bottle not carried in the replay of
  the records of two: the python gate) and 3 of test_panel's (the negative
  ignored, the bottle not carried late, the bottle's Look row dropped);
  two of them (the bottle not carried late, the jar's row reading nothing)
  passed the verbs line's first form, whose checks of a line said are now
  each against its things file's line for that value. The python check run
  on the verbs output as it is and changed six ways (one failed, a case
  fewer, cases fewer in all, one kept fewer, no line, the records of two
  not tried): each caught. Built and checked on base+0304 as staged, then
  rebased onto the tree with 0304 applied (its review's changes
  elsewhere): there too the Last Crusade's export the same and the verbs
  self-test as above against that tree's own; test_startup,
  test_world_setup and the full data suite. Not tested on an iPhone.

## Paused after 0305 (the agents' weekly usage limit reached)

Everything through 0305 is committed and pushed; the engine tree is
exactly 0001-0305. 0305's sandbox test and bootstrap check passed; the rest
of its data suite was left running. Staged in the session's scratch folder
only (not kept if the machine is reclaimed), each to be integrated, tested
and reviewed in this order:
- 0306, Sam & Max: Max (35, from room 1) carried from the start through
  0303's start things, his box icon, his uses (the carnival tickets, 95,
  from actor 4 in room 9); samnmax v32. Its review was cut off.
- 0307, Fate of Atlantis: the Tikal temple (rooms 76, 77: the lamp lit while
  carried, kWorldCarriedNeed; the spiral and the lamp kept as classes the
  game starts with, 0305's negative encoding; the head, the nose, the tomb)
  and its start's scroll script let go; atlantis v34. Not reviewed.
- 0308, Day of the Tentacle, from the review of 0303: Oozo's box drawn
  (kWorldActorThings), the horse's bit 104 kept, Oozo gone once popped, each
  start thing recorded as given by itself (0x4003); tentacle v37. Its
  rebase over 0307 was cut off.
- Monkey Island after its three trials (planned 0309): in progress, cut off.
- Next: when the limit resets, resume those agents, review 0306-0308 and
  integrate them one by one.

## Patch 0306 — Sam & Max's Max from its start carried in the new engine, held from its box and used as a player uses him (the dead guy of the street turned inside out for the carnival tickets among his uses); its opening surveyed (samnmax export version 32)

From the coordinator's ask (a survey of Sam & Max's opening in the new
engine), against the original's scripts (read with descumm, nothing
copied).
- Survey. The things its scripts ever carry (its pick-up scripts, global
  scripts 54 and 55, and pickupObject) in the places of its opening (rooms 7
  to 26: the office, the hallway, the street, the travel map, Snuckey's, the
  carnival's entrance, freak show and midway, the trailer, the Tunnel of
  Love, the swan ride, Doug's lair, Gator Golf) against its things file as
  exported (0284's, "samnmax-v31"): 63, 126, 135, 150, 152, 178 and 242 taken
  and 70, 209 and 259 given could be had; 35, 95, 127, 151, 176, 179, 210,
  221, 230, 269 and 272 were dead ends. Its places are no dead end: the map
  (room 10) is a door to every place its game ever shows on it, its doors
  open whatever its scripts bar (the midway's gate, 15's 140; the trailer's
  lock, 17's 171 and 172), and the swan ride (22), which no door reaches, is
  a story area of its game's list.
- What the original does. Its boot script (global script 1) picks up Max
  (35, his code in room 1, which no place exports) for Sam (actor 2): he
  lies in its box, drawn after its five verbs in their row above its cells
  (his picture its icon object 1008, by his verb 91: variable 182), and is
  used on things and people as any thing held (its pick up verb, 3, with
  variable 181 the thing held). The street's dead guy (room 9, actor 4, his
  cast's costume 51: set up by the street's entry while 95 has class 6, his
  verb script its local script 205): Max used on him turns him inside out
  and gives the carnival tickets (95, by global script 54; its class 6
  cleared, the dead guy gone for good). The tickets given to the carnival's
  doorman (room 15, actor 4, costume 67: local script 208) open its way to
  the midway (140's class 6 cleared) and take the one played into the freak
  show (room 16, by its door 148).
- New engine, before. Max was never carried: the export carries what lies
  in a place exported, and room 1 is none. None of his uses was ever
  played, the tickets never had.
- Now kWorldStartThings has Sam & Max's row (game 6, room 1, 35; in its own
  line). Its export (scummverseExportThings' Sam & Max part) carries him in
  its answers of two as its box holds a thing (0269's), checked against its
  start (Sam's then, in his hands, his code in room 1, which is none of the
  places, lying in none; else told: tools/export_worlds.py fails); his
  picture in the box as its start shows it, the picture its box has with him
  and not with him let go (as its game lets a thing go: its box script, 53,
  drops him), looked for in the row of its verbs too: a things file icon
  (else told). The new engine carries him as 0303 carries Day of the
  Tentacle's kids' own things: by his name and that picture, the first time
  one of its places is shown, once (kWorldStartGiven); held from the box as
  the pointer and tapped on a thing or someone, his answers. The verbs
  self-test's replay of two things carries him into the records that use
  him (as 0303's replay of one thing).
- Results: Sam & Max's things file (still "SVOA"): 2021 answers (was 2006:
  15 answers of two with Max held: the dead guy's, five lines and the
  tickets given; the doorman's; room 12's 137, 15's 144, 28's 285, 35's
  324 and the person of room 30 in costume 158, their lines; room 7's 65 in
  its picture 1, untouchable then; room 59's 566, room 58's 991 in its
  picture 1), 7 icons (was 5: Max's and the tickets'); 8930 runs of two
  (was 8482); 47 own
  answers saying and changing nothing left out (was 5: Max on Max himself
  in each of 40 places and on 35's 323); its scenes, characters and verb
  panel byte for byte as before; every other file of every game byte for
  byte as base+0304 (1139 files exported from nothing, the mansion's
  included); two exports identical; the reversed order the same answers.
  Now 9 of the 11 are dead ends: Max and the tickets can be had.
- Not done (traced, by number). Things: the free ride pass (151) is given
  by the freak show's entry the first time (bit 32 clear: global script 72,
  a cut-scene), which no answer records; so the Cone of Tragedy (room 17,
  its operator, costume 81: the pass given, local scripts 201 and 202, the
  magnet 176 given and all but Max taken to the lost and found, owner 14)
  and the swan (21's 214, owned) are not played (the ride's cut-scene also
  runs past a run's 600 frames); the claim ticket (179) is given by the
  operator's talk (global script 76) and taken back at the lost and found
  (15's 142, local 207); the toy flashlight (221) is the Wak-A-Rat's prize
  (169: its pick up loads room 18, its minigame, not exported; won, its
  state 1, its Use gives 221) and the black light (63) used on it is a thing
  held used on another carried, which Sam & Max's export does not play
  (0269), nor the magnet, the cup (135) or the hand (152) on the ball
  retriever (242); the trailer key (230) is given by global script 120, Doug
  (room 23, costume 102) given the treat (126), a cut-scene that shows room
  76 a while and comes back (a run leaving the place: not recorded; the
  trailer is open anyway); 127 by global script 27, a talk Snuckey's
  clerk's (room 11, costume 63, global script 67) leads to; the golf card
  (20's 210, made touchable by the closet, 206) and the snow globe (26's
  272, made touchable by the hatch, 270; needed later, rooms 40 and 54) are
  taken by answers that put a place on the travel map (global scripts 45
  and 24: a temporary save, the map room shown, a load), recorded as
  leaving the place; the golf mange (269) by the dunk booth's door (26's
  273) while bit 67 is set (its local script 201). Talks: Sam & Max's are
  menus of icons (global scripts 9 to 16: the icons of array 190, drawn in
  a strip at its bottom,
  a tap there setting variable 171), not verbs; 0302's talks export reads a
  menu of verbs (kWorldTalkChoices) and its file and the new engine's choice
  list hold texts, so none is played (the operator's, Doug's, the clerk's,
  the freaks', costume 78, local 204). Fidelity: the dead guy stays in the
  street once turned inside out (gone for good in the original: his entry
  reads 95's class 6, which starts set and which no value kept can say yet);
  used on him again, his lines again, the tickets not carried twice; the
  swan ride's fusebox (22's 220, Max used on it during the ride, script 200)
  not played. Not tested on an iPhone.
- Tests: a new verbs self-test line "Sam & Max's things" (2 of 2: Max given
  at 2 from a damaged state let go, none given while self-testing, carried
  by his name once on showing a place, held from the box through its own
  controls and drawn as the pointer by his picture, through a save and a
  load, not again on showing another nor once gone; Max held from the box
  and tapped on the dead guy in the street, its five lines said in turn as
  recorded, the tickets carried, Max kept, through a save and a load, again:
  not carried twice) and a "two things held from its start" line after Sam &
  Max's replay of two things (15 of 15 records with Max held through its own
  controls as recorded), and tools/test_sandbox_engine.py's check of them,
  gated on samnmax-v32; test_panel (a new case: Max's row, a game whose box
  holds things, the version) and test_world under ASan/UBSan; every other
  verbs line as before but Sam & Max's replay of two things (560 of 565, was
  545 of 550: the same 5 away there; 20 lines by someone else over them, was
  13) and, as the random draws before them go, the sword fighting's fights
  (23, 10 won; was 38, 20 won) and The Curse of Monkey Island's held things
  where no tap finds them (12, was 0; its check passing as before); the Last
  Crusade's line (0305's) 2 of 2 as before; the all, doors and keep then
  resume self-tests as before (each line the same, all passing). 9 mutations
  caught: 5 of the export's (Max not carried in its answers of two: the new
  check, no case played; his row not as its start has him, the row above the
  box's cells not looked in, Max not let go for the box without him: each
  the warning tools/export_worlds.py fails on; his icon not written: the new
  line, Max never carried), 2 of the new engine's (the replay without him:
  the held-from-start line, none of 15 seen; a thing an answer gives carried
  twice: the new line), 2 of the catalog's (his row, the version:
  test_panel); the python check run on the verbs output as it is and changed
  nine ways (a failure, a case fewer, fewer lines, fewer kept, no line, no
  held-from-start line, fewer records, fewer seen, the output of the engine
  before it): each caught (on 0304 as integrated). Built on that and the Last
  Crusade's 0305, its line passing with it; test_startup, test_world_setup
  and the full data suite. Not tested on an iPhone.

## Patch 0307 — Fate of Atlantis's Tikal temple as a player plays it in the new engine: the kerosene lamp lit carried, the spiral design loosened with it and taken, set in the animal head, the elephant's nose pulled, the tomb opened; its start's scroll script let go (atlantis export version 34)

From the task's survey of Fate of Atlantis's opening (Barnett College, New
York, Iceland, the Azores, Tikal) and 0302's "not done", against the
original's scripts (read with descumm, nothing copied).
- Survey. The things the opening's scripts take or need, against its things
  file as exported ("atlantis-v33", base and 0304): Barnett College's jar
  (room 1, 22: the ice box's Open makes it touchable), coal and rag (room 3,
  53, 54), arrowhead (room 5, 88) and gum (room 6, 102: the desk looked at
  makes it touchable), New York's newspaper (room 10, 141) and Tikal's lamp
  (room 76, 1050) could be had; the dead ends are below. The one on the
  main path that existing mechanisms reach is Tikal's temple: this patch.
- What the original does (rooms 76 and 77). The kerosene lamp (1050) starts
  with class 6 (not lit); its Open, only while it is carried, clears it and
  names it anew (its Close gives it back; where it lies, both say it is not
  carried), then its place's local script 201. The temple's spiral design
  (1056) starts with class 6 (stuck): Pick up and Pull say so and stop; the
  lamp used on it while it is stuck clears the spiral's 6 if the lamp is lit
  (its keeper's line, local 201), else the one played's line; loose, Pick up
  and Pull take it. The
  spiral's own Use hands on to the animal head (1053) only while it is loose:
  the head's Use with it sets it in (the spiral's owner 0), draws the
  elephant (1059) in its picture 1, makes its nose (1054) touchable and
  changes the walk boxes; the nose pulled opens the tomb (1058), the keeper's
  way in (local 200: bit 174, the disk 1055 taken, the keeper gone in).
- New engine, before. The lamp could be taken, but no verb on a carried
  thing of a later game had an answer, so it was never lit; the spiral's
  answers were all as its game starts them (stuck), so it was never taken;
  the head's answer with it was the stuck spiral's usual line, and the nose,
  untouchable from the start, had no answers at all. The tomb never opened.
- Now (common/scummverse_world_catalog.h): the lamp's and the spiral's class
  6 kept as classes their game starts them with, taken (kWorldKeptClasses'
  negatives, 0305's: {4, 1050, -6} and {4, 1056, -6}, kept 1 once taken
  away), as kWorldClassValue + 6 and + 7 (after 0305's three). New
  kWorldCarriedNeed, a row's `need`: its
  verb used on its thing while the one played carries it, played so by the
  export (the thing carried from its place, from its picture 1 alone, as its
  pick up leaves it) and answered so by the new engine only while it is
  carried (valueReader; carriedAnswer for a later game's carried thing, its
  rows of kWorldCarriedNeed only, as valueCarried answers the mansion's).
  Rows: the lamp's Open and Close carried; the spiral used with the lamp
  (reading the lamp); the spiral's Pick up and Pull and the head used with
  the spiral (reading the spiral); the spiral carried late
  (kWorldLateCarried, 0304's). The nose, made touchable by the head's answer,
  is played on as revealed (0281), its Pull answered as its game opens the
  tomb.
- kWorldScrollStarts (0302) now has Fate of Atlantis too: its start's own
  scroll script (216, a local script of whichever place it is in: in the
  market of Algiers, room 29, a cut-scene that took the runs elsewhere) let
  go elsewhere. Give to the grocer and the knife-thrower there (costumes 67
  and 68, through 305 and 306) answered as their scripts answer it; the sub
  (room 66) arrived at by the plain runs, its own controls still without
  answers, nor any Give there (from the review of 0307, below).
- From the review of 0307: letting the scroll script go took the export's
  people of each place (who can be given to) into the sub too, where its
  entry makes the sub (actor 11, costume 80) the one played among sea
  creatures in the cast's costume 99 (the crab's): 14 Give answers filed
  there under costume 99, the sub's refusals, which
  tools/test_sandbox_engine.py's check_arrivals refuses (none of the sub's
  answers a player's), and which the new engine gave the crab, wandering
  outside its rooms, given any of those things (its answers looked up in
  another room of its game). Now the export's people loop leaves out a
  place whose entry hands the one played to someone else (VAR_EGO not the
  one it set), in any game: no Give in the sub; every other file of every
  game byte for byte as before.
- Results: Fate of Atlantis's things file: 20 answers by a value kept (was
  none: the lamp's Open and Close carried 4, the spiral used with the lamp 4,
  its Pick up 4 and Pull 4, the head used with it 4), 6453 others (was 6363:
  the nose's 16 from its two pictures, the tomb's 6 from its picture 1, 72 of
  things used with the spiral carried, Give in Algiers 2;
  6 fewer: the spiral's five from its picture 1 with a thing carried, now
  carried itself, and one with the lamp filed again with its keeper's other
  background line); 11 things answers of two reveal played on (was 10). Its
  scenes, characters and verb panel byte for byte as before; every other
  file of every game byte for byte as before (1137 files exported from
  nothing, the mansion's included, against 0306's tree: the Last Crusade's
  and Sam & Max's files as 0305 and 0306 export them); two exports
  identical; the reversed order the same answers.
- Not done (traced, by number): the orichalcum beads (room 68's 933, counted
  by 229 through its verb 250; room 68 is no place): never carried, so the
  temple's shiny bead (1063, shown by the nose's Pull only with beads
  carried, its Pick up local 207 giving one) is never shown, Iceland's
  figurine (room 26, 277: drawn in its picture 2 by the entry and freed by a
  bead used on it only with 229 above 0, local 200 then 201, state 3, then
  taken) is never had, and the Azores' Costa (room 19, given it: owner 7)
  never given it; the keeper after the tomb (bit 174 not kept: still in 76
  and 77; the disk shown in its picture 1); the lamp's new name; the lamp on
  a spiral already loose answered as on one stuck (its row reads the lamp's
  value only); the lamp (76, 1050) taken in front of its keeper: its Pick up
  while he (actor 11, costume 62) is in room 76 plays his cut-scene and
  takes nothing, but the export records it with him away, as its arrival
  there has him, and the new engine stands him in 76, his cast place
  (nothing here takes him into the temple, as his game's entries and bits
  167 and 174 do), so gating the Pick up by his presence (a row whose need
  is one of the cast) would refuse the lamp whenever he stands there, a
  dead end again; New York's backstage (room 12): the stagehand (159, costume
  37) given the newspaper or the magazine plays his own answer (bits 37 + 9,
  37 + 10, local scripts 201, 205, 210), recorded only as his usual line; the
  magazine (room 1, 23) given only by the office's cut-scene (local 205),
  never carried; the light button (149, by its class 6, local 211) not
  played; room 4's urn (68, taken only once 65's Open clears 65's class 6,
  local 202) never taken; the wax cat (room 7, 112: a local script's pick
  up) and the cat figurines (116 to 119, doors of the map) not traced; the
  talks with Atlantis's own choice verbs (120 on, the choice in variable
  165: Sophia's in room 76, its local scripts 211 to 213; those of rooms 13
  and 26) not rows, not traced further; the temple's entrance (76, 1049) a
  door of the map, whatever its keeper there gates not traced; the three
  stones (room 68: 934, 935, 936) and the sub's controls (66) as before.
- Merging: the new kWorldKeptClasses rows are numbered by their place in
  the table (kWorldClassValue + 6, + 7 after 0305's three): a patch adding
  rows before them moves them (renumber the rows' `reads`, the self-test's
  and test_panel's).
- Tests: a new verbs self-test line "Fate of Atlantis's temple" (2 of 2:
  the lamp's and the spiral's values at 2 from a damaged state let go; the
  lamp opened where it lies, not lit; taken, opened carried, lit; opened
  again, its line; closed, put out; lit again, through a save and a load;
  the spiral picked up and pulled while stuck, not taken; the lamp put out
  used on it, not loosened; lit, loosened; picked up, carried, through a save
  and a load, not shown again; set in the animal head (used up, the elephant
  in its picture 1, its nose touchable); the nose pulled, the tomb open and
  touchable, through a save and a load; the other way: lit before the
  temple, the spiral loosened, the lamp on it again, pulled, set in the
  head) and tools/test_sandbox_engine.py's check of it, gated on
  atlantis-v34; test_panel (a new case: the carried need, the rows, the
  classes as their negatives), test_world and test_talks (ASan/UBSan;
  test_talks TSan too; its 0302 check of the starts' scroll scripts now
  wants Fate of Atlantis's listed); against 0306's tree, every other verbs
  line as before (the Last Crusade's things and Sam & Max's things, 2 of 2
  each, among them) but Fate of Atlantis's counts of its answers (one thing
  3716 of 3759 records, was 3662 of 3737; two things 2678 of 2694, 16 not
  tried, was 2603 of 2626; touches 97, was 76; revealed 25 things, 159
  answers, was 22, 137; unanswered 6 verbs, 1593 records) and, as the
  random draws before them go, the sword fighting's fights (24, 11 won; was
  23, 10 won); the all, doors and keep then resume self-tests as before,
  line for line; 6 mutations caught (the lamp's and the spiral's classes not as
  their negatives, the head's row reading the lamp, the spiral not carried
  late, the lamp not carried by the export, the later games' carried answer
  not looked up: each by the verbs line or, where no case is played, the
  python check; the catalog's by test_panel too). Before the rebase onto
  0305 (its own `cleared` then, since dropped for 0305's negatives), with
  0304's worlds every verbs line as before but the new one, 0 of 0, and 13
  mutations caught (Fate of Atlantis's scroll start left out by test_talks;
  the export's answers from picture 0, the engine's from picture 0, the
  carried need never matched, the spiral's Use reading its own value, the
  lamp's rows without the carried need: the verbs line or the python
  check), one equivalent set aside (a carried need matched where its thing
  lies: its answers are filed from picture 1, it lies in its picture 0); the
  python check run on the verbs output as it is and changed six ways (a
  failure, fewer cases, fewer played, fewer kept, no cases, no line): each
  caught, and passing with no cases on a v33 export; from the review of
  0307, tools/test_sandbox_engine.py's checks of the worlds alone
  (check_cycles, check_things, check_arrivals, check_herring,
  check_given_through, check_lit_people) on the export: each passes
  (check_arrivals failed before the fix: Give in the sub); test_startup,
  test_world_setup and the full data suite. Not tested on an iPhone.

## Patch 0308 — Day of the Tentacle's Oozo popped as its game shows it (his box drawn, he gone), its horse asleep for good once read to, and each of its kids' own things given by itself (tentacle export version 37)

From the review of 0303, against the original's scripts (read with
descumm, nothing copied).
- Oozo's box. What the original does: the scalpel used on Oozo (room 26,
  186) plays local script 201, which makes 185 and 191 touchable (186
  untouchable) and starts local 209, as the room's entry does: with 191
  touchable it shows 191 in its picture 1 (popped Oozo) and 186 in its
  picture 0, and while 185 is touchable it puts actor 10 in costume 116 at
  115, 139, turned right (its animation 249); 185's Pick up takes that actor
  away (putActorInXY to 0) and picks 185 up. No script ever shows 185 in a
  picture of its own: its own picture 1 (24 by 16) is a part of popped Oozo
  that 191's picture 1 shows too, pixel for pixel (79 of 79). Before, the
  export left 185 in its picture 0 after the scalpel (only made touchable),
  so the box was touchable but never drawn, and carried by its name.
- Now kWorldActorThings (common/scummverse_world_catalog.h): a thing its
  game draws as an actor in a costume while it is touchable in its place,
  never in an image of its own; Day of the Tentacle's 185 in costume 116 at
  its spot. The scene export draws its picture 1 as that costume standing
  there over the place, within its rectangle (by an actor in no room, as the
  engine starts it again after: else it would stay in the room, shown
  whenever it is entered later in the export, though nothing exported today
  depends on it); a costume not drawn, or
  mostly outside the rectangle, fails tools/export_worlds.py. The things
  export files the thing in its picture 1 wherever it is touchable in its
  place, 0 else (the scalpel's answers leave it so, with its touch; its own
  answers are played from there; its Pick up leaves it in 0, carried, by
  its picture). Box 116's 106 pixels, 17 by 10, 105 within 185's rectangle:
  65 of them over what popped Oozo shows there. The new engine draws it as
  any thing in a picture of its own, on top of 191 as its game's actor is.
  A state of 0303's with Oozo popped (the box touchable in its picture 0) is
  read back with the box in its picture 1, where its things file answers it
  from there (not once carried, nor made untouchable).
- Oozo himself (costume 107, the cast of room 26): a row of kWorldCastThings
  (191, room 26): off the stage there for good once 191 is in its picture 1,
  at once (the scalpel's answer takes him off, as an answer that takes the
  thing does; now also ownAnswer's and pairOwn's that set it so) and on
  every entry after, as the original's 209 takes his actor away; and, as the
  row has every one of the cast so (0291's Purple Meteor), put first on room
  26's stage till then and on no other. Before, he stood on beside what was
  left of him.
- The horse asleep. What the original does: room 21's local script 202
  (the textbook read to the horse, 145's verb 23, which 710's Use hands on
  to) sets bit 104 first; with 104 set 145's verb 23 is the one played's
  line only, its Talk (verb 10) too (clear: local 203, the horse's talk), and
  the glass's (146) Look, Pick up, Push, Pull and Use, through local 204
  (all but Look after bit 137, its first time, not kept: played clear), the
  one played's line, not 204's cut-scene and talk; its entry draws the horse
  asleep. Before, 104 was not kept: read to again, the horse fell asleep
  again, the glass was shown with the dentures in it and 147 touchable
  again, though carried. Now 104 is kept (kWorldKeptValues) and read by
  seven rows of kWorldValueReaders (145's Use with 710 and Talk, 146's five
  verbs).
- Each start thing given by itself. 0303 kept one value for all of a
  game's kWorldStartThings (kWorldStartGiven, 0x4002): a row added later
  would never be given to anyone whose state had it. Now the value
  kWorldStartGivenRows (0x4003) of the game, bit k its k-th row there (a
  game's rows only appended, 31 at most), set for each thing as it is given
  (or is carried already); 0x4002 at 1, as 0303 to 0307 wrote it, is read
  back as each of the rows marked `before0308` given (Day of the Tentacle's
  three and Sam & Max's Max, 0306's row) and let go; a row added from now on
  is given by its own bit; loadState reads both through worldKeptValueAs
  (0x4003 only as bits of its game's rows, 0x4002 only at 1; else let go, as
  a damaged state's). 0306's check of Max reads his bit now.
- The verbs self-test's Day of the Tentacle check leaves the random draws,
  the strolls' clock, the later steps, the keepers sent away and the way
  back as it found them (it let them go before), and the check itself fails
  if it does not.
- Results: Day of the Tentacle's things file 9965 answers as before, 9 of
  them changed (185's seven, now from its picture 1; the scalpel's two, 185
  in its picture 1 with its touch), 81 by a value kept (was 53: 28 more, the
  horse's and the glass's at 104 clear and set); its room 26 scene only
  185's picture 1 changed; its other scenes, characters and verb panel byte
  for byte as before; every other file of every game byte for byte as
  0304's (1137 files exported from nothing, the mansion's included: only
  tentacle-26.svw, tentacle-things.svo and the marker differ); two exports
  identical; the reversed order the same answers; on 0307's tree (0305 to
  0307 applied) Day of the Tentacle's files byte for byte as on 0304's, and
  Sam & Max's (samnmax-v32), Fate of Atlantis's (atlantis-v34) and the Last
  Crusade's (indy3-v32) byte for byte as without this patch.
- From the review of 0308: Sam & Max's saves of 0306 and 0307 kept Max
  given as 0x4002 at 1 (0306's startCarried wrote it), which 0308 first
  read as Day of the Tentacle's rows only: dropped, so Max was carried again
  on the next Sam & Max place shown (harmless today, nothing uses him up,
  but wrong). Now the flag is `before0308` and Max's row has it: 0x4002 at 1
  reads as his bit set, nothing given again. And the read-back of a 0303
  state with Oozo popped (keptFromActorThings) left alone a box carried
  away (its place's file missing as the state is read, so carry() failed and
  it went to _carriedAway, isCarried false): before, it was put in its
  picture 1 too, so once the file was back it was both carried and drawn.
  Tests: Sam & Max's check (0306's value read back as Max's bit, Max not
  given again on showing a place) and Day of the Tentacle's fifth case (a
  box carried away not put in its picture 1); test_panel (Max's row of
  before 0308); two mutations, each caught (Max's row not of before 0308:
  the Sam & Max check and test_panel; the carried-away check dropped: the
  Day of the Tentacle check).
- Not done: the horse drawn asleep on entering once 104 is set (its entry's
  animation; the cast's horse stands as before); a state of 0303's in which
  the horse was read to (104 not kept then: read to again it falls asleep
  again once more); the box's own costume animation (a still frame); the
  other things 0303 left as dead ends. Not tested on an iPhone.
- Tests: the verbs self-test line "Day of the Tentacle's things" 5 of 5 (was
  4 of 4): its first case also 0303's one value read back as all three
  given (none given again) and a state with two given giving the third
  alone; a new fifth, where the export is of this version: the textbook read
  to the horse (104 set, the dentures shown and taken), through a save and a
  load read to again (104 kept, only a line: the dentures not back in the
  glass, the textbook kept), its Talk and the glass answered by 104; Oozo
  there before he is popped, gone at once once popped (191 in its picture
  1), his box shown in its picture 1, through a save and a load and on
  entering again, carried from its picture 1; a state of 0303's with Oozo
  popped read back with the box in its picture 1 and carried from it, one
  with the box made untouchable not. tools/test_sandbox_engine.py's check
  of it gated on tentacle-v37 (five cases; room 26's 185's picture 1 showing
  at least 32 pixels of its own over popped Oozo's: 65); with 0303's export
  (v36) four of four, as before (and, as there, the version-gated lines of
  revealed and goes). Sam & Max's check of Max (0306's) by his own bit, and
  0306's value read back as his bit: Max not given again.
  On 0307's tree every other verbs line as without this patch, the Last
  Crusade's, Sam & Max's and Fate of Atlantis's 2 of 2 each, but Day of the
  Tentacle's two things (5668 of 5709, 41 not tried, was 39: the textbook
  read to the horse answered by 104 now) and, as the random draws and the
  replays before them go, the sword fighting's fights and The Curse of
  Monkey Island's two things (798 of 848, was 786; on 0304's tree 798
  either way); on 0306's and 0304's trees likewise; the all, doors and keep
  then resume self-tests as without it, on each tree; test_panel (a new case:
  the rows' bits, the value of before, Sam & Max's row among them, the actor thing,
  Oozo's row, the horse's rows), test_world, test_stage and test_talks under
  ASan/UBSan. 19 mutations (on 0304's tree but the last), 18 caught: 8 of
  the catalog's (the box's costume 0: tools/export_worlds.py fails and the
  python check; Oozo's row, bit 104 not kept, the horse's Use, its Talk, the
  glass's Look, the textbook not of 0303's, the rows' bits not checked: the
  verbs line, each by test_panel too), 4 of the export's (185 not filed by
  its touch, the box not drawn: the python check alone, 185 filed as
  touched only; the drawing actor left in the room: equivalent with today's
  export, its files byte for byte the same), 6 of the new engine's (Oozo not
  taken off by a pair's answer, a later row never given once one was, 0303's
  value let go, the bits not checked on loading, the random draws not put
  back: the check of it, 0303's popped Oozo not read back), Sam & Max's row
  taken as 0303's (the Sam & Max check and test_panel); the python check
  run on the verbs output as it is and changed five ways (four of four, a
  failure, no line, many untried, 0303's room 26 under a v37 marker): each
  caught; test_startup, test_world_setup and the full data suite. Not
  tested on an iPhone.

## Patch 0309 — The new engine's state read back with a damaged file's sword fighting values as its game counts them

From a review of how the new engine reads back its own state and settings
when a phone stopped mid-write leaves them cut short or garbage.
- Survey. loadState and every reader of what it keeps (the place and the one
  played, the wanderers, the pictures, what is carried and carried away, the
  stains, the views' turns, the marks, the timed events, the films seen,
  what answers made touchable, the values kept, the later steps), and the
  settings read at its start (the way back, those following, the lights, the
  van, the tram, the tour). Driven through a scratch build of the null
  backend (only sandbox.o rebuilt; also with ASan/UBSan) on test_startup's
  made-up place, about 230 damaged states: the file cut at every third byte
  of one with every section filled, counts of 65535 with nothing after them,
  games, rooms, keys and things out of range or negative, places far off the
  screen, a wrong number of wanderers, old tags, gzip cut short or garbage,
  plain garbage, and damaged settings for each of those keys. Each started
  and went on (or was refused and started afresh); none crashed, overran or
  hung. Each section is already checked as it is read: its game, room and
  value, the whole dropped where the file ends early.
- What was wrong. One kind of value was kept as the file had it: a sword
  fight's (worldDuelValue: Monkey Island's wins, losses, fights with the
  master, map visits, meetings, last pirate met, and its bits). Every other
  kept value is held to what its game can leave (0300's holder, 0301's rows,
  0302's money). A damaged state's visits below 0 kept the map's pirates
  away for good (for some two billion visits); its meetings past 3 never
  again offered the third meeting's option (it is offered at exactly 3, and
  counted only below it); its wins below 0 left the master's answer once
  trained out of its rows (3 plus the wins, per choice of 8); one at the most
  an int holds overflowed when counted on. The scratch build showed each
  read back and saved again unchanged (wins -1000, visits -2^31, fights
  2^31-1, meetings 4).
- Now (engines/scummverse/sandbox.cpp, loadState): a fight's value below 0,
  or its meetings past 3, let go (0, as never set); any other held at one
  less than the most an int holds. Bits and the last pirate met are kept as
  they were.
- Tests: test_startup's new test_sandbox_damaged_fight_values writes a state
  in the made-up place with those values, starts the sandbox there ("resume",
  which stops once there: no check kept to compare) and reads the state it
  saves: wins, visits and meetings let go, the fights at 2^31-2, the last
  pirate met and the trained bit as they were. It fails without the fix
  (all kept as written). All 36 test_startup tests pass with the scratch
  build, plain and with ASan/UBSan. The sword fighting with such a state was
  not played. Integrated in a fresh container without the game data: the
  build, test_startup (36 of 36), the portable unit tests and
  test_bootstrap passed; the data suite, exports and the verbs self-test
  were not run (no game data). Not tested on an iPhone.

## Note (2026-11-21) — fresh container, game data gone; lost drafts; damaged-file checks

The cloud container was replaced while work was paused. Everything pushed
(through 0308) was intact: bootstrap, the null build, test_startup and all
portable unit tests passed in the fresh container. Lost with the old
container (never pushed, in temporary folders): the user's supplied game
data, and the drafts of Monkey Island after the trials (applied but not
fully tested), a Sam & Max follow-up, Loom's boat (reviewed, with its review
fix), The Dig's start things and wreck device, and three agents' partial
work (Monkey Island's ship, Day of the Tentacle's dead ends, The Dig's Pen
Ultimate). They must be redone once the data is supplied again; their
numbers are free (0309 is now the fix below's).
Without data, the readers of outside input were checked with sanitizer
mutation loops (libFuzzer is not available here): WiFi frames and live
sessions (about 90 million frames, and both roles of a session over
loopback, under ASan/UBSan and TSan), the restore point (about 91 million),
scenes and characters, with the stage's use of them (about 17,000 damaged
and odd scenes): nothing found. Noticed, not fixed (not from a damaged
file): a 1x1 screen takes the address of an empty row; a hand-built scene
of 255 boxes cross-linked by their next-box table makes one walk take about
0.8 s; a 4096-wide scene keeps a large scaled copy. The things and talks
readers' check was still running at this note.

## Patch 0310 — The Dig's opening in the new engine: its start's three things carried, the wreck's device no door (dig export version 34)

Redone from the notes of a draft lost with the old container (never pushed).
Every number checked again against the user's copy with descumm (nothing
copied).
- What was wrong. Boston's boot script (global script 1, by its script 18,
  which picks a thing up) gives him three things: the Pen Ultimate (40, its
  code in room 1), the arming key (43, room 2, the shuttle's cockpit) and
  the flashlight (139, room 17). None was ever carried in the new engine: no
  row of kWorldStartThings had them, and the things export dropped any
  thing of a game whose grid holds it that its place's scene has no picture
  of (rooms 1 and 17 are no places; room 2's scene lists not the key). Every
  answer of two with one of them held was never played (the arming key on
  the tool chest, room 2, 42, among them). And the wreck's device (room 19,
  155) was a door to room 21: the private analysis had followed its use once
  carried (its verb 3 picks it up; carried, global script 162 plays its use,
  by 168, which ends with loadRoomWithEgo into room 21) as an exit. A tap
  on it, once the chest (154) showed it, took the one played to room 21
  instead of taking it; it was the one door the verbs check counted "kept
  untouchable until another's answer shows it".
- Now. common/scummverse_world_catalog.h: three rows for The Dig (bits 0 to
  2, none `before0308`: no state of before had them given; the value of
  before at 1 reads back as none of them given). engines/scumm/
  scummverse_world_export.inc (scummverseExportOwnAnswers): a row's room
  may be a place whose scene lists not the thing (listedIn; before, a row in
  any place was refused); one its start gives is kept among those a held
  thing's runs carry, by its name (its things file's name-only icon, as
  0294's things given that their scenes list not). tools/world_maps.py: a
  CARRIED_USES set, the device's link left out; build/foreign is gone, so
  engine/common/scummverse_world_maps.inc was edited by hand to match (the
  one link removed, the rows after it reflowed six to a line as the
  generator writes them, the count 139 to 138; its rooms and story areas
  unchanged: room 21 is still reached from 16). The new engine gives the
  three once, the first time a Dig place is shown (startCarried, as for
  Sam & Max's Max); they are held from the grid, drawn as the pointer (their
  names lettered), and used. The device is taken by its own answer (from
  its picture 1, its line said) and held and given like any thing carried.
  worldExportVersion: The Dig its own line (it shared Zak's before), 33 to
  34.
- Results: The Dig's things file 703 answers of two (was 627; 59 with one of
  the three held, all lines) and 237 of one thing (was 236: the device's
  own); its scenes, characters and verb panel byte for byte as before; the
  mansion's files byte for byte the same; Day of the Tentacle's and Sam &
  Max's every file byte for byte as without this patch (both exported with
  the 0309 binary and this one); two exports of The Dig identical.
- Tests: the verbs self-test line "The Dig's things" 3 of 3: the start's
  three given once (none while self-testing, the value of before 0308 not
  reading them given), each held from the grid through its own controls and
  drawn as the pointer, kept through a save and a load, not given again, nor
  once one is gone; the arming key held from the grid and used on the tool
  chest by a tap, its two lines said in turn, the key kept; the device shown
  by the chest's answer (its picture 1), taken by its own (its line said),
  kept through a save and a load, not shown again nor taken twice once the
  chest is opened again. "The Dig two things held from its start": 59 of 59
  records through its own controls. tools/test_sandbox_engine.py checks
  both where the export is dig-v34 (three cases, two lines at least), and
  The Dig's own-sentences check now wants none of its doors kept untouchable
  there (before it wanted one: the device). test_panel: the three rows
  (rooms, bits, not of before 0308, the value of before reading none), the
  device no door with 138 doors and the wreck's way out kept, The Dig's
  export version 34 on; a row of after 0308 may lie in a place. Mutations,
  each caught: the rows of before 0308 (the verbs check's first case;
  test_panel), the door kept (its third case and the own-sentences check),
  the export not keeping the three among those held (re-exported: the python
  check, 0 of 0 and none held from its start), a row in a place refused as
  before (re-exported: tools/export_worlds.py fails on its warning), The
  Dig's version shared again (test_panel). Run with a scratch build of the
  null backend on exports of The Dig and the mansion alone; the verbs
  self-test's other lines as without this patch but The Dig's (the doors'
  lines one door fewer, the revealed line one thing more: the device); its
  two other failures there are the same without
  this patch (other games' places not exported). test_panel under
  ASan/UBSan. The python checks were run on the verbs output, not the whole
  suite; the data suite, a full export of every game and the sandbox suite
  were not run.
- Not done: the Pen Ultimate's own use (its tap carried plays its answer and
  opens its screen, room 79: calling Borden releases the Flying Pig, calling
  Miles detonates the charges): a close-up of its own with story effects
  elsewhere, left for a later patch. Not tested on an iPhone.

- Also (integration): tools/test_sandbox_engine.py's Day of the Tentacle
  check of its unanswered verbs no longer needs a tentacle-v34 marker left
  in build/worlds by an older export (a fresh container's export has none,
  and the check failed there though nothing was wrong).
- Integrated (with 0310 to 0314 stacked): build, the portable unit tests,
  test_startup, two full exports byte for byte the same (only the five
  patches' files changed), tools/test_sandbox_engine.py and test_bootstrap.
  Not tested on an iPhone.

## Patch 0311 — Fate of Atlantis's fixes checked on its DOS floppy edition; its kerosene lamp refused in front of Sternhart in the new engine (atlantis export version 35)

The Atlantis work so far (0191, 0261, 0264, 0270, 0276, 0284, 0293, 0294,
0307) was checked against a copy named atlantis-mac. Nobody recorded which
edition that was. The user's copy is now the DOS floppy edition
(game-data/atlantis-dos; game-data/atlantis-mac is now a link to it).
- The edition, checked first. A scratch build of 0309 exported Atlantis (and
  the mansion) from nothing: 73 places, 28 people, its things file and
  verb panel, with none of the warnings tools/export_worlds.py fails on. The
  verbs self-test's Atlantis lines all came out at the counts 0307 recorded:
  one thing 3716 of 3759 records (43 away), two things 2678 of 2694 (16 not
  tried), touches 97 of 97, revealed 25 things and 159 of 159 answers,
  unanswered 6 verbs and 1593 records, given back 8 of 8 (0276's ladder), the
  temple 2 of 2 (0307). The doors self-test passed: 331 of 331 doors through,
  15 places with no way on left by the arrow, the doors answers make
  untouchable or touchable, and those their games start shut (0191's
  labyrinth, rings and travel screens among them). So did walk, all,
  wander, talk, follow, cast, moves, camera and tour.
  tools/test_sandbox_engine.py's checks were run on that output: check_arrivals
  (rooms 35 and 50 answered as arrived, no answers in the sub, room 66),
  check_cycles, the things, two things, touches, speakers, unanswered, given
  back and temple checks. Every Atlantis check passed. Every number the
  catalog's Atlantis rows use, read again with descumm on this edition
  (nothing copied), is the same: the lamp 1050, the spiral 1056, the head
  1053, the nose 1054, the tomb 1058 and the elephant 1059 (rooms 76 and
  77), Sternhart as actor 11 in costume 62, bits 149, 166, 167 and 174, the
  scroll script 216, and the labyrinth's instances (rooms 50, 51 and 20).
  Nothing differed between the editions, and no fix was needed for this one.
  The one failure in that run is the mansion's: the verbs check's "two things"
  (room 27's 416 used with 210). It also fails with
  the mansion's files alone, and the mansion export is byte for byte
  build/worlds'. It is not Atlantis's and not this patch's; it was not
  looked into.
- What the original does (room 76, read with descumm, nothing copied). The
  kerosene lamp's Pick up checks Sternhart's room (actor 11). While he is in
  the one played's room, it plays a cut-scene: he walks to the lamp and says
  his line, and nothing is taken. Otherwise the one played's line, and the
  lamp is taken. Room 76's entry puts him there (costume 62, talk colour 11)
  once bit 149 is set and while neither 167 nor 174 is. His talk (local
  script 211) can take everyone into the temple. There, Sophia asked to keep
  him busy (room 77's local scripts 203, choice 122, and 205) sets bit 167:
  he stays in the temple while the one played goes back out for the lamp.
  The tomb opened sets bit 174, and he is gone in for good.
- New engine, before. The export arrives in room 76 as the jungle before him
  (bit 149 clear), so its one record of the lamp's Pick up was "taken". The
  new engine stands him there (his cast place) and gave that record in front
  of him: the lamp was taken while he watched.
- Now (common/scummverse_world_catalog.h, engines/scumm/scummverse_world_export.inc):
  - A later game's row of kWorldValueReaders whose `need` is one of its cast.
    Before, the export skipped these outside the mansion. Now it plays them
    with that person put beside the one played. The person is the actor the
    game's entries make them, as they dress them: the new kWorldCastActors,
    {4, 62, 11, 11}, Sternhart as actor 11 in costume 62 with talk colour 11.
    Where no row names the actor, it uses an actor wearing their costume.
    With neither, the row is not played and a warning says so. The answer is
    filed under them.
  - The new row {4, 76, 1050, Pick up, need kWorldPersonThing + 62} reads no
    value. The new engine answers it so while he is on the stage there
    (valueReader, personHere, 0286's), and by its plain record otherwise.
  - In the verbs check's replay of each record of one thing
    (engines/scummverse/sandbox.cpp), the person such a row needs is off the
    stage while the plain record is played (the export played it with them
    away), and back on it after.
- The dead end left, and the next ones. In this engine nothing takes him into
  the temple (its door is open) and Sophia is not at Tikal: the cast has her
  only in New York, room 10. Her talk in room 77 is not exported (Atlantis's
  choice verbs, 120 on, the choice in variable 165, are not kWorldTalks rows),
  so bit 167 is never set. Sternhart's own talk (local 211, the title from
  the parrot) is not exported either. With the wanderers on (the default),
  he goes elsewhere now and then, though not while the one played watches him
  (common/scummverse_wander.h). The lamp can be taken then, so the temple can
  still be reached. With the wanderers off, the lamp is never had, as in his
  game without Sophia. Not done, traced by number: Sophia at Tikal and her
  talk in room 77 (bit 167: kWorldKeptValues, and kWorldCastGones {4, 62,
  167}); his gone-for-good after the tomb (bit 174, set by room 77's local
  200, not kept); his talk (local 211: Local[2] at 1 walks him in, then
  loadRoom 77). The rest of 0307's list stands.
- Results. Fate of Atlantis's things file: 2 answers by a value kept more,
  22 (his refusal from the lamp's pictures 0 and 1). Its 6453 other answers,
  its scenes, characters and verb panel are byte for byte as before. All 1137
  files of every game were exported from nothing. Against build/worlds (the
  0309 binary's): every file both have is byte for byte the same but
  atlantis-things.svo and the markers. build/worlds has no Monkey Island
  files; Monkey Island has no row this patch's code plays. Two exports are
  byte-identical. The reversed order gives the same answers
  (test_world_setup's comparison).
- Tests.
  - A new verbs self-test line, "Fate of Atlantis's lamp in front of its
    keeper", 2 of 2:
    - His line is recorded as his (costume 62, talk colour 11).
    - With him on room 76's stage, Pick up twice: refused, his line said over
      him, the lamp still lying there.
    - With him off the stage (as the wanderers have him elsewhere): taken.
      Kept through a save and a load, not shown again with him back, and lit
      when opened carried.
    - The other way: refused again after a save and a load, and after the way
      to the temple and back (his presence read anew), then taken once he is
      away.
  - The temple's line (0307's) now has him off the stage before the lamp is
    picked up. Still 2 of 2.
  - tools/test_sandbox_engine.py checks the new line, gated on atlantis-v35
    (and Sternhart's character file).
  - test_panel: a new case (a later game's row needing one of its cast, the
    actor of kWorldCastActors, the lamp's row, version 35), and 0296's case
    now lets a later game's row need one of its people where
    kWorldCastActors names their actor. test_panel, test_world and test_talks
    pass (ASan/UBSan).
  - Every other verbs line, and every walk, all, doors, wander, talk,
    follow, cast, moves and tour line, is as before line for line (camera:
    its milliseconds only).
- Mutations, 8 caught:
  - The lamp's row left out: by the python check (0 cases), and by
    test_panel.
  - The cast actor's row emptied: by the export's warning, the python check
    and test_panel.
  - Its actor wrong: by test_panel.
  - The person not put in by the export: by the verbs line ("taken in front
    of him").
  - Their costume not set: by the verbs line.
  - Their talk colour not set: by the verbs line ("his line not recorded as
    his, in his colour").
  - The replay's send-off left out: by the python check of the things'
    answers, one thing 3714 of 3759.
  - The version left at 34: by test_panel.
  One mutation was set aside as equivalent: valueSet's need left as the
  person's. It is no thing of the place, and the things file was byte for
  byte the same.
  The python check was also run on the verbs output as it is and changed
  seven ways (a failure, fewer cases, fewer played, fewer refused, fewer
  kept, no cases, no line). Each change was caught. It passes with no cases
  on a v34 export.
- tools/test_story_engine.py and tools/test_story_differential.py: Fate of
  Atlantis's default folder is atlantis-dos (was atlantis-mac), named in
  their usage too.
- Not run: the data suite, tools/test_sandbox_engine.py whole, the story and
  differential tests, test_world_visit. The full verbs run was with Atlantis
  and the mansion only. Not tested on an iPhone.

- Integrated (with 0310 to 0314 stacked): build, the portable unit tests,
  test_startup, two full exports byte for byte the same (only the five
  patches' files changed), tools/test_sandbox_engine.py and test_bootstrap.
  Not tested on an iPhone.

## Patch 0312 — Loom Island left as a player leaves it in the new engine: Opening spun on the sky over the cliff brings the boat to the shore, and the boat boarded sails to the waterspout (loom export version 28)

Redone from the notes of a lost draft (reviewed, never pushed; see the note
of 2026-11-21), every number checked again against the original. The
original's scripts were read here with the engine's own trace (a scratch
build logging the opcodes, variables, classes and states of the scripts
named below while the export ran; scummvm-tools' descumm could not be built
in this container), nothing copied.
- What the original does. Opening spun on the sky over the cliff (room 2,
  156; its verb 58, global script 49) with bit 3493 clear sets 3493, makes
  154 untouchable, waits for bit 3450 to clear (set by global script 42,
  an actor's animation over the cliff that room 2's entry starts, while it
  plays) and plays a cut-scene of the boat called (rooms 11, 3 and 10,
  global script 50) that a player can skip (its override). Skipped, it sets
  bit 3530 and comes back to the cliff, whose entry shows 155 in its
  picture 1 while 3493 is set; no line. With 3493 set, Opening is a line,
  as Closing (verb 59) and Night Vision (verb 64) are either way. The
  shore's entry (room 10) with 3530 set puts actor 3 in costume 19 at 228,
  120, turned left (its local script 202), and makes 286 touchable and 294
  untouchable (local 204); the boat's own thing (295, no image, no name)
  stays untouchable until Bobbin wades in: local 200 watches his walk box,
  and in box 3 (the water) he wades out to the boat and local 203 makes 295
  touchable (286, 294 and 296 to 300 untouchable). A click on 295 then
  boards it and sails to the waterspout (room 13), Bobbin at 280, 117; room
  13's 324 leads back to the shore (as the door map had it).
- What was wrong. The export played Opening on the sky only until 49's wait
  for 3450 (the arrival stops 42 midway, so the wait never ended): its
  record had 154 untouchable and nothing else, no bit was kept, and the
  shore never had the boat. Loom Island could not be left.
- Now, in the export (engines/scumm/scummverse_world_export.inc) and the
  catalog (common/scummverse_world_catalog.h):
  - kWorldLetGoValues: a value one of a place's own scripts holds only while
    it plays on, let go as each arrival there ends (the arrival stops the
    place's scripts). Loom's room 2, bit 3450 at 0.
  - Three rows of kWorldValueReaders for the sky, by bit 3493 (Opening,
    Closing, Night Vision: kinds 32, 48 and 35), both bits 3493 and 3530
    kept (kWorldKeptValues). The answers with a value kept are played
    through Loom's own controls, as its plain runs are (the thing chosen by
    a click first, then the draft's notes); a cut-scene such a run starts
    that shows another room is skipped as a player skips it and played on
    until it settles back in the place (as one that stays; else none).
    Opening at 0 leaves 3493 and 3530 set, 155 in its picture 1, 154
    untouchable, no line; at 1, Closing and Night Vision: a line each.
  - kWorldValueArrivals' new `wade`: a walk box the one played steps into
    once arrived, the place's scripts playing on until the cut-scene that
    starts there has ended (else told, and tools/export_worlds.py fails).
    Loom's shore (room 10) with 3530 at 1, waded into from box 3: the
    arrival files 295 in its picture 1 and touchable (and 294, 296 to 300
    untouchable), and its one answer is the boat's tap (by the arrival key),
    which sails to room 13 at 280, 117. A Loom run for a thing a value's
    arrival shows may leave in a cut-scene too, played on until it settles,
    as the answers with a value kept are (0297).
  - The boat is a row of kWorldActorThings (costume 19 at 228, 120, facing
    270): the scene export draws its picture 1 so (295 has no image: its
    picture 0 is the scene within its rectangle), and the things export
    answers it though it has no name. The costume reaches past the
    rectangle (its prow's curls, the water it stirs): 1462 of its 1985
    pixels are within it, so "most" is now more than half, not three
    quarters (a warning only; Oozo's box as before).
- In the new engine: the things file's answers with a value kept may be of
  a kind below 64, not 32 (common/scummverse_panel.cpp: Loom's drafts); a
  thing its game draws as an actor is a thing named or not. From the lost
  draft's review, both kept:
  1. A second tap on the boat, or a tap on it once chosen, never boarded it:
     chooseThing makes a tap on the thing chosen a Look, and the boat has no
     Look answer. Now, in act(), Loom's Look on a thing with no answer of its
     own where its tap has one plays the tap's, as the original's double
     click does (ownAnswer's new `onlyFound` tells whether an answer exists,
     doing nothing).
  2. Taps near the boat boarded it, its rectangle covering the shore's path.
     Now tap()'s Loom branch takes a thing drawn as an actor only where it
     is drawn (tapTakes: its picture shown differs from its picture 0 within
     2 pixels; Stage::Scene::objectDrawnAt and its bridge).
- Results: Loom's things file 3535 answers (was 3537: Opening on the sky
  from either picture, now in its answers with a value kept), 15 answers
  with a value kept (was none: the sky's 12, the shore's arrival and the
  boat's tap from either picture); loom-10.svw changed (the boat's
  pictures); every other file of every game byte for byte as 0309's export
  (1003 files of build/worlds, and Monkey Island's 120 exported by 0309's
  binary); two exports identical (1137 files); one without a debug level
  identical, and one in the opposite order the same answer for answer.
- Tests: the verbs self-test's new loomIslandPlayed, 4 of 4 cases: Opening
  spun on the sky and the boat boarded (sailed to room 13 near 280, 117,
  its 324 leading back; kept through a save and a load); Night Vision first
  (its line, nothing kept), then Opening; the boat tapped twice at once,
  boarded; the boat tapped, a tap in its rectangle off it (a walk, not
  boarded), the boat tapped again, boarded. tools/test_sandbox_engine.py
  requires all 4 where Loom's export is 0312's (loom-v28) with rooms 2, 10
  and 13. The rest of the verbs self-test as before with the same worlds
  (Loom's 3535 records replayed through its controls). test_stage (a new
  case for objectDrawnAt), test_panel (a draft's kind in an "SVOB" read, 64
  refused; Loom's rows in the catalog) and test_world under ASan/UBSan.
  Mutations, each caught: fix 1 undone (cases 3 and 4 fail), fix 2 undone
  or objectDrawnAt true anywhere within the slack (case 4), the let-go row
  off (cases 1 and 2), the cut-scene not skipped, the wade off, a Loom
  run's cut-scene not played on, the kind limit back below 32 (none of the
  cases made: the version-gated check fails), the name rule for actor
  things undone (all four), the boat's picture 0 not made (cases 1, 3 and
  4); test_panel fails with the old parser, test_stage with the mutated
  objectDrawnAt.
- Not done: the boat's voyage cut-scene is not shown (skipped, as a player
  may skip it); once the boat is called the shore is shown as with Bobbin
  in the water (286, 294 and 296 to 300 untouchable) though he stands on
  the shore; the boat is drawn only within its rectangle; drafts are all
  playable from the start, as before.
- The coordinator's data suite, test_startup and the full
  tools/test_sandbox_engine.py were not run here. Not tested on an iPhone.

- Integrated (with 0310 to 0314 stacked): build, the portable unit tests,
  test_startup, two full exports byte for byte the same (only the five
  patches' files changed), tools/test_sandbox_engine.py and test_bootstrap.
  Not tested on an iPhone.

## Patch 0313 — Day of the Tentacle's lab coat taken once Red Edison is given the help-wanted sign, and its horse drawn asleep once read to, in the new engine (tentacle export version 38)

From 0303's and 0308's "not done", against the original's scripts (read
with descumm, nothing copied). Of the dead ends left there, two are played
now; the rest are traced below.
- The lab coat. What the original does: room 16's lab coat (112) starts
  with class 6; its Pick up (verb 9) runs Red Edison's "only employees"
  cut-scene while the coat has it, else picks it up. Red Edison (his
  cast's costume 83, given to through his thing 113, kWorldGivenAs) given
  the help-wanted sign (room 34, 300) runs his local script 202, which hands
  it to 204: the sign gone, his lines, class 6 cleared on 112. Before, the
  export played the coat only as the game starts it and nothing kept the
  class: the coat could never be taken. (0303's note said a class its game
  starts a thing with could not be kept; 0305 made that possible, a class
  given as its negative.)
- Now (common/scummverse_world_catalog.h): kWorldKeptClasses' ninth row
  {5, 112, -6}, kept as kWorldClassValue + 8 (1: the coat free), and two
  rows of kWorldValueReaders reading it: the coat's Pick up, and the sign
  given to Red Edison, a later game's first value reader of one of its cast
  (object kWorldPersonThing + 83, Give, `with` 300).
- The export (engines/scumm/scummverse_world_export.inc): a later game's
  value reader whose object is one of its cast given to through a thing
  (kWorldGivenAs) is played as the answers of two give to them: the place
  arrived at with the value so, the one played put beside the one who
  stands under that thing (worldStandsUnder, the nearest), Give with the
  thing carried to that thing, filed under the person (its picture after
  0, never taken). Any other row of a person is still left out, as before.
- The new engine (engines/scummverse/sandbox.cpp, pairPerson): a later
  game's Give to one of its cast looks up such a row first (where they are,
  else where its cast puts them), answers by the value kept (its lines in
  turn, the thing used up, what it shows and makes touchable) and keeps what
  it leaves (valuesAfter); else as before.
- The horse asleep. What the original does: room 21's entry puts the horse
  (actor 5, costume 89) in, and with bit 104 set (kept from 0308) animates
  it in its animation 9 (asleep, eyes shut), as the textbook's local script
  202 leaves it; clear, its local 201 (awake). Before, the cast's horse
  stood awake whatever was read to it.
- Now kWorldCastPoses (catalog): one of a game's cast drawn in another
  animation of its own costume while a value kept is set; Day of the
  Tentacle's {5, 89, bit 104, 9}. The export writes it beside its costume
  as "tentacle-c89-p9.svc" (scummverseExportGuest's new `pose`: that
  animation its stand and walk, no talk of its own, as a variant naming one
  draws it; the name's "-p9" keeps it out of the characters to play). The
  new engine (dressPoses, each tick and on entering) dresses each of the
  cast there (not the one played) in that art where they are while the
  value is set, and in their own again once it is not; one so dressed does
  not stroll about. The stage (common/scummverse_stage.cpp) has a new
  Scene::dress / StageBridge::dress: another character's art for an actor,
  where it is, as tall, the whole screen drawn again.
- Results: Day of the Tentacle's things file 9965 answers as before, 87 by a
  value kept (was 81: the coat's Pick up from its pictures 0 and 1 at 0 and
  1, the sign given to Red Edison at 0 and 1, leaving the coat free); a new
  file tentacle-c89-p9.svc (the horse asleep: 41 frames, its stand with its
  eyes shut); its scenes, characters, verb panel and every other file byte
  for byte as before but the marker (v38); every other game's files byte
  for byte as 0309's (1137 files exported from nothing, the mansion's
  included; 1138 now: tentacle-things.svo changed, tentacle-v37.svx and
  .try replaced by v38's, tentacle-c89-p9.svc new); two exports identical.
- Not done (traced, by number): the quill pen (room 13, 82: its Pick up
  only with variable 216 at 5). 216 is the founding fathers' story: the
  exploding cigar (184) given to George Washington (86, his local 204: 216
  at 2, his teeth blown out), the chattering teeth (182) given to him (209:
  216 at 3, then global script 21, a cut-scene through rooms 24 and 13 that
  sets 4 and bit 11), the blanket (88, untouchable until 21; its Pick up sets
  bit 47) used on room 24's chimney (168: global script 28, a cut-scene
  through rooms 13, 66 and 11 and back that sets 216 to 5). Both 182 and 184
  lie untouchable in room 26 from the start (182 is the teeth that walk off
  as actor 6, room 26's local 203, trapped by 190 pushed), and both
  cut-scenes leave the room the export's runs play in, which no answer of
  the export follows yet. So Red Edison's battery (114: bit 7 by the paper,
  218, then the oil 98, the vinegar 442 and the pen 82 counted in 213, its
  local 210 at 3 showing it, 212 its Pick up) is still not played: the
  paper, the oil and the vinegar can be had, the pen cannot. The coat's use
  with Ben Franklin's kite (room 9, global script 11) is not played. The
  horse posed stands where the cast puts it (not in its bed), and with the
  wanderers on it may be dressed asleep elsewhere; the posed art's frames
  are a still stand (its sleep animation's frames are in the file as its
  walk, never shown standing).
- Tests: the verbs self-test line "Day of the Tentacle's things" 7 of 7 (was
  5 of 5): a sixth case, where the export has the coat's and the sign's rows
  (tentacle-v38): a damaged state's coat value at 2 let go; the sign taken
  in room 34; the coat refused in room 16 (not carried, still there, the
  value 0); the sign given to Red Edison on the stage there (used up, the
  coat free); through a save and a load the coat taken; kept carried. A
  seventh, where the pose file is there: the horse awake not dressed; the
  textbook read to it, dressed asleep at once; standing still through 3000
  ticks of strolls; dressed asleep on entering again, through a save and a
  load; not as the one played; not with bit 104 clear; dressed and undressed where it is as the bit
  is set and let go. tools/test_sandbox_engine.py's check gated on
  tentacle-v38 (with rooms 16 and 34 exported): seven cases, and
  tentacle-c89-p9.svc there, not the costume's own, with stand and walk
  frames only; with 0308's export (v37) five of five as before (and, as
  there, the version-gated lines of revealed and goes 0 of 0). test_panel (a
  new case: a later game's value reader of one of its cast only through
  kWorldGivenAs; the coat's class and rows; kWorldCastPoses' rows; 0296's
  case let such a row through), test_stage (a new case: dressed in another's
  art, where it stands, as tall, its colours drawn; damaged art or no such
  actor refused, the art kept) under ASan/UBSan. Every other line of the
  verbs self-test (run on a tentacle-only worlds folder, base and new) as
  before but Day of the Tentacle's two things (5667 of 5709, 42 not tried,
  was 5668 and 41: the sign given to Red Edison answered by a value kept
  now, 17 given to someone, was 18) and its speakers' first lines (61, was
  62); the same on every game's export (1137 and 1138 files, base and new):
  only those three lines differ, exit 0 both (the final build, with the
  played horse's check, on Day of the Tentacle's export alone: 7 of 7).
  "given through" (Red Edison given the sign, his lines in turn, used up) as
  before. 11 mutations, each caught: 2 of the catalog's (the sign's row, the
  coat's row: the python check, the case not run; test_panel too), 3 of the
  export's (a person's row left out, the pose not written: the python check;
  the pose with talk frames: first not caught, then the python check's frame
  kinds, added), 6 of the new engine's (the value not kept after the give,
  the valued lookup dropped, dressPoses not run each tick, the posed one
  strolling, never undressed, the one played dressed: first not caught, then
  the new check of the horse played, added), and the python check run on the
  verbs output changed four ways (6 of 6, a failure, the pose file the
  costume's own, no pose file): each caught. Not mutated: Scene::dress's
  whole redraw (the frames check, 57 of 57 drawn in parts as whole, passed
  with it). Not run here (coordinator's): tools/test_sandbox_engine.py
  whole, test_startup, the data suite.
  Not tested on an iPhone.

- Integrated (with 0310 to 0314 stacked): build, the portable unit tests,
  test_startup, two full exports byte for byte the same (only the five
  patches' files changed), tools/test_sandbox_engine.py and test_bootstrap.
  Not tested on an iPhone.

## Patch 0314 — Sam & Max's carnival as a player plays it in the new engine: the carnival tickets given to its doorman, into the freak show; the free ride pass its entry gives the first time; the Cone of Tragedy's ride it pays for, the magnet given; Max answering when called over (samnmax export version 33)

From the coordinator's ask (Sam & Max's dead ends after 0306, its ride pass
and icon talks named; a follow-up to 0306 was written once and lost),
against the original's scripts (read with descumm, nothing copied).
- Survey. After 0306 (its export "samnmax-v32" as base): its things file's
  answers, the things its answers carry, and the scripts of its opening
  (rooms 7 to 26 and global scripts 1, 6, 9 to 16, 24, 29, 54, 72, 76).
  Found, besides 0306's list:
  - The carnival tickets (95), carried since 0306, were never held on
    anything: the export carries into its answers of two only what an
    answer of one thing takes or gives (and its start's), and the tickets
    are given by one of two (Max used on the dead guy). Every use of them
    was the usual answer, the carnival's doorman's (room 15, costume 67)
    among them, which in the original takes them and the one played into
    the freak show (his local script 208, its door 148, loadRoomWithEgo).
  - Max called over. Many of its answers' cut-scenes set bit 2 and wait
    for bit 3 (Max come to Sam), which its follower, global script 29
    (started by its places' own scripts), sets once bit 2 is set. The
    export's arrival lets go every script an arrival starts, the follower
    among them; where it had cleared bit 3 first (room 15, for one), those
    answers waited out their 600 frames, said their first line or nothing
    and changed nothing: the doorman given the tickets or the money (70),
    the lost and found's window (142), room 44's portraits, and more.
  - The free ride pass (151): the freak show's entry (room 16) starts
    global script 72 while bit 32 is clear, a cut-scene that picks it up
    for Sam (global script 54) and sets the bit. No answer recorded it.
  - The Cone of Tragedy (room 17, its operator costume 81, his local script
    205): the pass given starts the ride (local 201), which ends within a
    run's frames (0306 thought it ran past them) in local 202: the magnet
    (176) picked up, and everything Sam carries but Max given to actor 14,
    the lost and found's, the magnet with it; given back at room 15's
    window (142, local 207) for the claim ticket (179), which the
    operator's talk gives (global script 76). The export filed the ride as
    the pass used up, the magnet given to nobody.
  - A hang: holding the toupee (room 45, 431, which an answer of two gives
    once Max answers) while the box's pictures are found asks for the
    travel map's temporary save (global script 24), which the export's box
    pass (scummLoop) let through; its failure's dialog waited for ever.
  Its places block nothing (0306: the map, its doors), nor Max.
- Now (common/scummverse_world_catalog.h): kWorldStartThings rows have an
  `entry` (0: none): a thing a place's entry gives the first time (while
  that variable is clear, which it sets), `room` that place; Sam & Max's
  pass, {6, 16, 151, entry bit 32}, after Max's (its row bit 1, not of
  before 0308). kWorldKeepers: one its scripts give the one played's things
  to, to keep for them (Sam & Max's 14): a thing an answer of two gives it
  that was none of theirs is filed as given to them. WorldOverlay's `asks`
  and `answers` (bits 2 and 3 for Sam & Max; The Dig none): the follower's
  answer to a call. The export (scummverseExportThings' Sam & Max part):
  - each entry row played and checked: the place arrived at from the game
    put back, its entry and what it starts played on (the one played and
    Max standing in it, the camera moving, cut-scenes skipped as a player
    skips them) until the thing is theirs, its value set; and not with the
    value set first (a mismatch warns "(kWorldStartThings": export_worlds.py
    fails); carried in its answers of two with its code as given, its
    picture in the box as for one given;
  - each run (of one thing and of two, the entry's and the settling below)
    answers a call as the follower does: bit 3 set once bit 2 is;
  - answers of two in rounds: each thing an answer of two of the round
    before gives that none carried yet, held on each one as any, by number
    (the tickets, the magnet, the toupee), each one used on's usual answer
    its first round's;
  - an answer of two that takes the one played to another place exported
    (the same one played, nothing spent): what it did before leaving, to
    the place it left, not what the place arrived in's entry gives, played
    on until it settles there (cut-scenes skipped as a player skips them,
    ten frames on end, at most 600), where they stand and face (0283's
    others): the doorman given the tickets, to 329,143 in the freak show;
    room 45's 429 given the vegetable head (547), to room 42;
  - a thing given to a keeper filed as given (the magnet);
  - the box pass asks for no save or load (Sam & Max's part only).
- The new engine: a row with `entry` is given on entering its place, not on
  showing another, once (its row's bit), carried as one an answer gives in
  no place, by its icon; the doorman's answer takes the one played into the
  freak show once his lines are said (0292's pairPerson), where its entry
  gives the pass; the operator's, the magnet. The verbs self-test's replay
  of two things carries what a record of two gives into the records that
  use it. What the original's lost and found keeps stays carried here
  (nothing is taken to it), so its claim ticket is not needed.
- Results: Sam & Max's things file (still "SVOA"): 2052 answers (was 2021):
  of one thing 1482 (was 1456: Max answering a call, 13 runs leaving the
  place, was 8, 61 saying and changing nothing, was 92, 40 lines past 16
  left out, was 0), of two 570 (was 565: the pass to the operator, the
  magnet given; the tickets to the doorman, into the freak show; the
  magnet on the ball retriever lying in Gator Golf, two; the toupee given
  and room 42; the money to the doorman, Max on room 15's 144 and room 59's
  566, room 41's 383 with 150 and 377 now as their scripts play on); 10722
  runs of two (was 8930); 10 icons (was 7: the pass, the magnet, the
  toupee); its scenes, characters and verb panel byte for byte as before;
  the mansion's files byte for byte as before (exported with it); two
  exports identical, and the reversed order byte for byte the same.
- Not done (traced, by number). Its talks: menus of icons (global scripts
  9 to 16: array 190's icons, room 93's nameless objects 997 to 1067 drawn
  in a strip at its bottom, a tap there setting variable 171 to the one
  tapped), not verbs; 0302's talks file and the new engine's choice list
  hold texts, so none is played (the operator's, global script 76, which
  gives the claim ticket; Snuckey's clerk's, which leads to 127; Doug's;
  the freaks'): a talks file with pictures per choice and a choice list that
  draws them would be needed. Things carried used on each other (its box: a
  thing held tapped on another there): the ball retriever (242) with the
  magnet, the cup (135) and the hand (152), its verb 3 by their classes 134,
  135 and 140; the black light (63) on the toy flashlight (221): neither
  the export's runs nor the new engine's box (opening it lets the held
  thing go, 0269) play it. The toy flashlight (the Wak-A-Rat's prize, room
  18's minigame), the trailer key (Doug given the treat: a cut-scene in
  room 76, not exported), the golf card and the snow globe (the travel map's
  temporary save), the golf mange (bit 67) and 127 as 0306 found them; room
  54's 515 given the pillow (428) leaves for room 55 and never settles.
  Fidelity: the claim ticket and the lost and found's window are not
  played (nothing is taken to it here); the freak show's cut-scene is
  skipped as a player skips it (its lines not said); the dead guy stays in
  the street (0306's).
- Tests: the verbs self-test's Sam & Max line (0306's: the damaged value
  now 4, as 2 is the pass's row) and a new line "Sam & Max's ride" (3 of 3:
  the pass not given on showing another place, carried by its picture once
  on entering the freak show, held from the box and drawn as the pointer,
  through a save and a load, not again, nor once gone; given to the
  operator through its own controls, the ride's 7 lines in turn as
  recorded, the pass used up, the magnet carried, Max kept, through a save
  and a load; the tickets given to the doorman, his 6 lines in turn, into
  the freak show where its record leaves them, the pass carried there,
  through a save and a load), and tools/test_sandbox_engine.py's check of
  it, gated on samnmax-v33 (its records with one its start or entry gives
  held 16, was 15; its verbs a thing does not answer 6 at least from
  samnmax-v33, was 8: four of them answered now, Max answering a call);
  test_panel (a new case: the pass's row, its place and
  bit, the lost and found, Max's answer to a call, the version; 0303's,
  0306's and 0308's cases as the catalog has them now), test_world and
  test_stage under ASan/UBSan;
  Sam & Max's replay of two things 565 of 570 (5 away there, as before;
  was 559 of 565), its records of one 1474 of 1482 (8 away, as before);
  every other verbs line as before in a worlds folder of the mansion and
  Sam & Max (its two failures there, the mansion's typewriter with the
  envelope, as before this patch). Mutations caught: 4 of the catalog's
  (the pass's row, the keeper, Max's answer, the version: test_panel), 2
  of the new engine's (the entry's row given on showing any place; given
  again: the ride line), 5 of the export's (the keeper, the answer that
  goes, the rounds, Max's answer in the runs of two: the ride line and the
  python check; the pass's row on another bit: the "(kWorldStartThings"
  warning export_worlds.py fails on); the save and load let through: the
  hang, seen. The python check run on the verbs output as it is and
  changed eight ways (no line, fewer played, fewer lines, fewer kept, fewer
  cases, fewer held records, fewer seen, a failure) and on the engine's
  before: each caught; on the export of before (samnmax-v32) it passes.
  The checks tools/test_sandbox_engine.py makes of the verbs self-test's
  output run on that output (a harness, not the suite): all passing but
  the mansion's two things, which fail so before this patch too in a
  worlds folder of the mansion and Sam & Max alone.
  Built on 0309 as committed; the data suite, test_startup and
  tools/test_sandbox_engine.py were not run here (the coordinator's).
  Not tested on an iPhone.

- Integrated (with 0310 to 0314 stacked): build, the portable unit tests,
  test_startup, two full exports byte for byte the same (only the five
  patches' files changed), tools/test_sandbox_engine.py and test_bootstrap.
  Not tested on an iPhone.

## Patch 0315 — a CD edition's missing audio tracks no longer stop an export, a self-test or the phone

Found while setting up 0316 (Monkey Island after its trials) in the fresh container.
- What was wrong. When a CD edition starts without its ripped audio tracks
  (Monkey Island's DOS CD, MONKEY.000/.001 alone in its folder), the classic
  engine's setupScumm shows the "rip its tracks" box
  (Engine::warnMissingExtractedCDAudio) and waits for OK. Nobody can press
  it in an export (tools/export_worlds.py, the app's export at launch), a
  self-test or a probe, so the run waited for good, and so did every game
  after it in the queue. Monkey Island comes first in kWorldGames, so a
  full export of every game hung with an empty worlds folder: the
  coordinator's export had used 4 s of CPU in 24 minutes. On a phone the box
  can be dismissed, but there is nothing useful to do about it there.
- Now (engines/scumm/scumm.cpp, scummverseUnanswered): the box is not shown
  in an iPhone build, in a world export (scummverse_world_export), or in any
  run with a scummverse_selftest* or scummverse_*probe* key in the
  transient, active, session or application domain. The engine logs "<game>'s CD
  audio tracks are not in its folder; it plays without them" and goes on as
  it does after OK. On the desktop, outside those runs, the box is shown as
  before. The sandbox engine has no such box: its only dialogs are its own
  talk and choice lists, drawn in-game. Its start shows no modal.
- Tests: test_startup's new test_cd_edition_without_tracks_does_not_wait.
  It builds a made-up Monkey Island CD folder: a small index and data file,
  XOR-coded as the CD edition's, no game's bytes. An unknown MD5 is taken as
  the first candidate, the CD edition. The app sets it up for export as it
  finds it. The run must end within 15 s and log the missing tracks. Without
  the fix (the 0309 binary) it times out: caught. Its index then fails in
  readIndexFile (the debugger, with no input, ends it). All 37 test_startup
  tests pass with a scratch build. The real CD edition, with no track file,
  exported through tools/export_worlds.py with the scratch binary, returns
  in 7 s (where it is refused as not the supported edition). Before
  the fix it hung. Not run: the data suite, the probes and self-tests with a
  CD edition.
- Noticed, not fixed (upstream ScummVM): error() inside
  readIndexFile with the engine's sound not yet set up crashes in
  Sound::pauseSounds when the debugger is entered (a made-up index of 0x69
  bytes). Only a damaged game folder does this.
- Not tested on an iPhone.
- Integrated (0315 and 0316 stacked on 0314): build, the portable unit
  tests, test_startup, two full exports byte for byte the same (only
  Monkey Island's things and new talks files changed),
  tools/test_sandbox_engine.py and test_bootstrap. Not tested on an iPhone.

## Patch 0316 — what comes after Monkey Island's three trials as a player plays it in the new engine: the dock's scenes by each way there, the ways onto it, the Sword Master's note and her talk once beaten, Meathook's cable, talk, test and beast, Stan's ship (monkey export version 42)

From 0297's and 0298's "not done". On 0315 (and 0310 to 0314). This redoes a patch that was done once,
never pushed, and lost with the old container. Checked against the VGA
floppy edition (v4), the one the catalog is for, against the original's
scripts (read with descumm, nothing copied). Its notes' numbers were checked
again; all held.
- What the original does. The dock (room 83) is reached only by the story.
  Its entry reads variable 276, which each way there sets:
  - 1: the sheriff's throw into the harbour (the Governor's mansion, room
    53, its local 217; global 62 puts the one played under it, room 42, at
    150,130);
  - 4: the idol brought up from under the harbour (room 42, its local 200)
    before the last trial; 5: brought up as the last trial;
  - 2 or 3: from under the archway (35, 458), the lookout (38, 494) and the
    map's town (85, 872), with the trials done (195 at 3). With bits 88, 89,
    76 and 51 all set (the crew joined, the ship bought) it is 3 and onto
    the dock; else, while bit 449 is clear, 2 and onto the dock; else the
    harbour street (33).
  The dock's entry plays a scene by 276:
  - at 2 and 5, its local 203: the lookout comes, local 202 shows the ghost
    ship leaving and sets 449, then his talk (choices into 193, the first
    asked once), each way ending with the note (940) picked up and bit 304
    set;
  - at 4, its local 201: Elaine's lines only;
  - at 3, its local 200: Stan with the ship, two menus, the crew aboard, the
    brochures (859 to 861) picked up, the one played put on the ship's deck
    (room 19, 110,110), global 119 started (the journey's titles; it takes
    things away).
  The Sword Master (61, 720), given the note (global 136): her clearing (room
  44), then back at her house she goes in (720 class 24, her actor gone) and
  bit 89 is set; room 61's entry leaves her out once 89 is set. Talked to
  once beaten (bit 20; global 113, chaining 61, rooms 44 and 62): three
  choices, the third only with 304 set, which sets 89. Meathook's island
  (room 48): its entry runs local 201 (the far side) when the one played comes
  from his house (variable 101 at 37), else local 202 (the near side). 201
  makes the far side's things touchable and the near side's not, and gives
  the path to the map (597) class 24; 202 is the reverse. The rubber chicken
  (391) used with the cable (602, or 603 to 605 handing on to it) rides
  across, either way: local 207 walks to the pole, 203 rides, then 201 or
  202. His house (37): his talk (global 60, which the entry starts
  freeze-resistant) as the one played comes in. With 304 set, its first
  choice leads to his test (local 201: 481 shown). The beast's door (486)
  opened with 481 shown (global 49): the beast let out, its close-up (room
  50) the first time, 486's class 6 cleared. Then any verb on it (local
  205): Meathook joins (88) and the one played is back on the island's far
  side.
- New engine, before. The dock showed none of it; the ways onto it led to
  the harbour street whatever was done. The note did nothing given. Her talk
  once beaten was none. Meathook's house was reached from the island's near
  side without the cable, its door and the path set aside (0272's and
  0280's lists). The beast's door (486) was a door to the island. His talk,
  test and beast were not played.
- Now:
  - A talk begun by arriving (kWorldTalks' `object` kWorldArrivalAnswer,
    Walk), by the value it reads, the place's entry's own scripts the talk.
    The new engine begins it on arriving by a way of its game (a door, an
    answer's or a step's way; never on the tour, a resume, or someone else
    played there: arrivalTalk). The export arrives with the value so,
    nothing stopped. A step that puts the one played in another place
    exported ends the talk there, where they are put, its game's cut-scene
    taking them on played on (skipped), what it takes away taken. A talk
    with the hold still taken is under way, its script freeze-resistant or
    not.
  - kWorldTalksElsewhere: a talk not begun below a value (the dock at 0; the
    Sword Master's before she is beaten, her fight's then), and one played
    in other rooms too (hers, 44 and 62).
  - kWorldTalkAnimated: things a place's own animation draws (Meathook's
    house, 491 to 493), told apart by neither menus nor steps.
  - TalksBridge::gives: a thing any talk's step gives is carried by its
    talks file's name where its place lists it not (the brochures). A talk's
    `gives` not in a place's list is carried in the answers of two from the
    talk's place (the note, 940: given to the Sword Master).
  - kWorldValueWays: a door whose script takes the one played elsewhere by
    values kept. The new engine goes there, its value set first. The export
    goes through each door with its row's values so and with each not so;
    a mismatch fails tools/export_worlds.py. tools/world_maps.py keeps them
    out as doors (VALUED_WAYS; its output is unchanged).
  - kWorldAwayAnswers: an answer of kWorldValueReaders its game plays a
    while in another room, or long here. The export plays it on there, its
    lines kept; where its scripts stand still for 300 frames, its cut-scene
    is skipped as a player skips it (Meathook's walk out of view).
  - An answer that ends in a place whose arrival begins a talk: there once
    entered, and the values kept that the entry changes as the talk begins
    (all but the one it reads) are put back. The idol's climb no longer
    carries the dock's 449.
  - kWorldEntriesFrom: a place whose entry reads where the one played came
    from. The new engine keeps the side by the way it is entered (from 37:
    the far side, shown by the place's value arrival; else the near side,
    what the far side made touchable or not let go). Its two doors (596,
    597) follow the side. The export writes variable 101 as from 37 before
    arriving with that side, and checks both sides' doors; a mismatch fails
    tools/export_worlds.py. 48's 597 and 596 are no longer set apart
    (kDoorTouchApart, kDoorStartApart, the doors checks' lists).
  - A value an answer of kWorldValueReaders leaves that takes one of the
    cast away (castGone) takes them off the stage at once, as a talk's step
    does (the Sword Master gone in).
  - tools/world_maps.py NOT_DOORS: Meathook's beast's door, 37's 486, no
    door. engine/common/scummverse_world_maps.inc was edited by hand to
    match (one link fewer, 230; build/foreign/ is lost, so world_maps.py was
    not run).
  - WorldKeptValue holds five values.
  - Monkey Island's rows (catalog): the talk choices into 193 (120 to 128);
    talks: the dock by 276 (1 to 5, least 1, gives 940), Meathook's house by
    88 and 304, the Sword Master's 720 Talk (costume 25) by bit 20 and 304
    (least 1, rooms 44 and 62); kept: 276 (1 to 5), bits 449, 304, 88, 89
    and 51, 597's class 24 and 486's class 6 taken; value readers: 720 given
    940 (by 89; played in 44), the cable's 602 to 605 used with 391 (by the
    side), 486 opened with 481 shown and picked up (by its class); 61
    arrived at with 89 (720 untouchable) and she gone (costume 25); 48
    arrived at on its far side; the ways onto the dock (six rows, the crew's
    first).
- Results: Monkey Island's talks file monkey-talks.svq new: 3 talks, 60
  menus, 170 choices, 308 runs, 69556 bytes. Its things file: 728 answers by
  a value kept (was 702), 3 places arrived at with one (was 1), 13562
  answers (was 13516), the note carried in its answers of two, the beast's
  door a thing now (381 things, was 380). Its door map: one link fewer
  (230). The talks
  export checks 27 ways by values kept. Every other file of every game byte
  for byte as before (1126 files of 0314's export, the mansion's included;
  the monkey marker's version only); two exports identical. Its kept classes
  are kWorldClassValue + 9 (597) and + 10 (486), after 0313's + 8.
- Not done:
  - The Governor's mansion's idol (53, 884) and the sheriff's talk (217) are
    not played, so the dock's sheriff scene (276 at 1, exported: under the
    harbour at 150,130) is reached by no way in the new engine.
  - Stan's ship (bit 51) is not played; the check sets it, as the ways read
    it.
  - The journey's titles (global 119) take away only what the export carried
    (nothing): the sword, the shovel and the like stay carried on the deck.
  - Part two's start on the deck is not played (room 19's entry, then the
    cabin, 7).
  - The talks' asked-once bits are not kept between visits: Meathook's
    first-meeting lines each time (bit 18), the lookout's first choice again.
  - Meathook throwing the one played out if they walk away with the beast
    out (his local 207) is not played.
  - The island's pole climb and the ride are not shown as movement: the one
    played stays where they stood; the far side's door is reached as near
    as the walk boxes allow.
  - The joining's lines after its skipped override are not kept.
  - The Sword Master's talk is played where she stands, not in her clearing
    or its close-up.
  - Bit 304 also changes Meathook's talk elsewhere; only the way to his test
    is checked.
- Tests:
  - A new verbs self-test line, "Monkey Island after its trials" (8 of 8,
    12 choices tapped as a player taps them, 8 kept through saves and
    loads):
    - the idol brought up as the last trial (the lookout's news and talk,
      his first choice asked once, the note and 304), its climb's answer its
      own (no 449, 276 at 5 once);
    - before the last trial (Elaine's lines, nothing given);
    - the ways onto the dock (the harbour street before the trials, onto the
      dock at 2, the street once the ghost ship sailed);
    - Stan's (two menus, the brochures, the ship's deck, room 19);
    - the Sword Master given the note got on the dock (89, gone in, gone
      from her house after);
    - her talk once beaten (no third choice without 304; with it, 89 and
      gone in);
    - Meathook's island crossed both ways with the chicken (the near side
      from the map, his door shut there; the far side across, back from his
      house, across again, the path to the map; the near side again from
      the map; its things' touches and its doors by the side);
    - his talk, test and beast (88, back on the far side).
  - tools/test_sandbox_engine.py checks that line, gated on monkey-v42 with
    its talks file and places; run on the verbs output as it is and changed
    six ways (a failure, a case fewer, fewer cases, fewer choices, one kept
    fewer, no line): each caught.
  - test_panel: a new case for the new rows (ASan/UBSan). test_talks: the
    bridge's `gives` and the catalog's new rows (ASan/UBSan, TSan).
    test_world and test_stage as before.
  - The verbs self-test with all games exported, against 0314's binary and
    worlds, every line as before but these:
    - Monkey Island's one thing 7276 of 7414 records of 381 things (was 7258
      of 7396 of 380: the beast's door);
    - its two things 6017 of 6148 (6 more not tried, the note, carried by
      name only; the cable's answered by a value kept);
    - its speakers and its unanswered counts by the beast's door;
    - the doors touched 215 records of 32 doors (was 223 of 33: 48's 597
      now the side's), 4 set apart in a state this engine does not play
      (was 12);
    - the doors start shut 1 set aside (was 2: 48's 596);
    - the sword fighting's fights by the random draws before them (20
      fights, 9 won; was 30, 16);
    - The Curse's two things 798 of 848 (was 769: 29 "where no tap finds
      it" fewer). Its files are byte for byte the same. 0309's run had 798
      too, so this looks like the random draws before it, not a change of
      its own (not looked into further).
    - the new line.
    It passes, with The Dig's 3 of 3, Fate of Atlantis's lamp 2 of 2,
    Loom's island 4 of 4, Day of the Tentacle's things 7 of 7 and Sam &
    Max's ride 3 of 3. The doors self-test passes (1920 through, was 1922:
    the beast's door, and 596 shut as exported on the near side).
    test_startup 37 of 37 (with 0315's test). Against 0309 (before the
    rebase): all, and keep then resume, as before.
  - Mutations, 26 caught:
    - 7 of the new engine's (no arrival talk; no way by values; the side not
      kept from 37; the side's doors not shut; what the far side made
      touchable not let go; the master not off the stage; the brochures not
      by name);
    - 9 of the export's (the entry's values not put back; a way's row
      wrong; the sides' doors swapped; no answer played away; the hold not
      under way; no skip on a stall; 101 not written; the put way not filed;
      the animated things in a step), each by the verbs line or by
      tools/export_worlds.py;
    - 3 of the catalog's by test_panel (the beast's door a door again; the
      ways' rows out of order; the dock's least);
    - 1 of the talks module's by test_talks;
    - the 6 python ones above.
    Two changes were dropped as unneeded, since a mutation showed they
    changed nothing: the master's talk tried before her fight's (which
    declines once she is beaten) and no way back kept after a way by values
    (the harbour street's doors reach the place left).
- Not run (the coordinator's): the data suite, tools/test_sandbox_engine.py
  whole, test_startup, test_world_setup, the story tests. Not tested on an
  iPhone.
- Integrated (0315 and 0316 stacked on 0314): build, the portable unit
  tests, test_startup, two full exports byte for byte the same (only
  Monkey Island's things and new talks files changed),
  tools/test_sandbox_engine.py and test_bootstrap. Not tested on an iPhone.

## Patch 0317 — The Dig's Pen Ultimate in the new engine: its own tap shows its screen, Miles called releases the Flying Pig (dig export version 35)

Every number read with descumm from the user's copy (nothing copied).
- What was wrong. The Dig's grid script (global script 65) answers a tap on
  the Pen Ultimate (40) on its own: nothing is held, its screen (room 79) is
  shown (its verb 3 alone does the same, as a double click plays it). The
  new engine held the Pen as the pointer like any thing carried (0310), so
  its screen was never shown and none of its calls could be made; its
  export also played 15 answers of two with the Pen held, which no player
  can hold. On the screen, Miles's button (543) puts 13 in variable 263 and
  starts the talk (global script 124); her topic of the Flying Pig (global
  script 91, for her 92), asked with Boston in the shuttle's cockpit (room
  2) and its tool chest (42) shut, says her lines and starts global script
  151, which opens the chest and releases the pig (44 at its picture 1, made
  touchable): the pig is the cockpit's door to room 4 (its own script, 152,
  flies Boston there), kept untouchable until then. It was never released:
  room 4 was reached only through the quadrants.
- Note on the brief: in the scripts it is Miles (13) whose call releases the
  pig, and Borden (12, room 79's 544) who gives the go-ahead on the
  explosives (his topic, global scripts 93 and 94, starts the detonation,
  global script 153); the brief had the two the other way round.
- Now. common/scummverse_world_catalog.h: kWorldOwnTaps (a thing carried
  whose own tap in its game's grid plays its own answer, and the screen it
  shows: {8, 40, 79}) and kWorldCalls (a button of such a screen, the
  variable its script sets and to whom, the topic's script, the place it is
  called from: Miles, {8, 79, 543, 263, 13, 91, 2}); worldExportVersion: The
  Dig 34 to 35. engines/scumm/scummverse_world_export.inc: the screen's scene
  exported as a close-up's (dig-79.svw; no place, not among the rooms its
  things are listed for); the own tap checked (from the cockpit arrived at,
  the Pen carried, its verb 3 run until room 79 is shown, else warned); each
  call played from its place with the screen shown (263 at 13, script 91 run
  as a run plays a verb, to its end) and filed as an answer of one thing of
  the screen (79, 543, the tap, picture 0: its lines, the things it sets,
  what it makes touchable), the things it shows played on as any revealed;
  the Pen left out of the things held in the answers of two. tools/
  export_worlds.py fails on the export's warnings for these. engines/
  scummverse/sandbox.cpp: the screen a close-up scene (not a place); a tap
  on the Pen's cell (ownTap) shows it from where the one played stands
  (hidden there, the place kept as where it was shown from, Miles's button
  in its picture 1, as the comm button shows it), nothing held; a tap on
  the screen goes back (screenTap), on Miles's button with her call
  (screenCall): from the cockpit her lines in turn, the chest opened and
  untouchable, the pig made touchable (a door to room 4 then); called again
  once its things are as it leaves them, or from any other place, nothing.
  With an older export (no screen) the Pen is held as before. The door map
  is unchanged (the pig stays a door; build/foreign not needed).
- Results: The Dig's things file 688 answers of two (was 703: the 15 with
  the Pen held left out) and 238 of one thing (was 237: Miles's call, 7
  lines, the chest, the pig and 940); one scene more (dig-79.svw); its other
  scenes, characters and verb panel byte for byte as before; the mansion's
  files and every other game's (Monkey Island 1 and 2, Loom, both Indianas,
  Day of the Tentacle, Sam & Max, Full Throttle, The Curse, Zak) byte for
  byte as with the binary before this patch (each exported with both); two
  exports of The Dig identical.
- Tests: the verbs self-test line "The Dig's things" 4 of 4 (was 3 of 3):
  the new case, the Pen tapped in the grid through its own controls shows
  room 79, not held, the one played hidden, Miles's button there; Miles
  called: back in the cockpit, her 7 lines in turn, the chest at its
  picture 1, the pig a door (its picture 1, touchable); through a save and a
  load; called again, nothing said or changed; the pig tapped flies the one
  played to room 4; called from the wreck (room 19), nothing changed. The
  first case holds the Pen no more where the screen is exported. "The Dig
  two things held from its start" 44 of 44 (was 59: the Pen's), "The Dig
  two things" 684 of 688, the own-sentences line 237 of 237 (the call is the
  screen's, not counted there), "doors touched" 23 records of 8 doors (the
  pig one more). tools/test_sandbox_engine.py: where the export is dig-v35
  with rooms 4 and 79, four cases and five lines at least. test_panel: the
  rows (a thing its start gives, of a game whose grid holds things; the
  screen no place, ride or close-up; Miles's row; Borden none; the pig a
  door to room 4), The Dig's export version 35 on. Mutations, each caught:
  the own tap not played (the verbs check's new case), a call played again
  (its "played again" check), the screen taken as a place (the python
  check: 3 cases of 4), the call counted among the places' records (237 of
  238: the own-sentences check), the call not recorded and the Pen held in
  the answers of two (each re-exported: the python check, the Pen's case not
  run and 59 records with its start's things held, 44 through its own
  controls), Miles's row calling 12, the version not
  bumped, the row on another thing (test_panel). Run with a scratch build of
  the null backend on exports of The Dig and the mansion; the verbs
  self-test's other lines as without this patch but The Dig's and "doors
  touched"; its other failure there is the same without this patch (other
  games' places not exported). test_panel under ASan/UBSan. The python
  checks were run on the verbs output, not the whole suite; the data suite
  and the sandbox suite were not run.
- Not done: the screen's other buttons (Comm's menu itself, Maggie, Brink,
  the lander, help, to do) and the talk's other topics; a call from any
  place but the cockpit (its talk says other lines there); Borden's go-ahead
  on the explosives: the charges are set in rooms 5 and 6 (63 and 68) from
  the explosive units, the digger and the shovel that lie in the pig (room
  17, no place), never carried here, so the detonation does not fall out;
  the pig in room 4 (58) stays untouchable (its flight's script makes it
  touchable after the arrival, which the door does not play), and the pig
  stays in the cockpit after a flight. Not tested on an iPhone.

- Also (integration): tools/test_sandbox_engine.py's tour check counts the
  Pen Ultimate's screen (dig-79.svw) among the close-ups, no place.
- Integrated (0317 to 0319 stacked on 0316): build, the portable unit
  tests, test_startup, two full exports byte for byte the same (only the
  three patches' games' files changed), the data suite (49 of 50, the
  sandbox suite's tour check then fixed as above and the sandbox suite run
  again: passed) and test_bootstrap. Not tested on an iPhone.

## Patch 0318 — Sam & Max's conversations as a player plays them in the new engine: menus of icons, each choice's picture in its talks file ("SVQ3"), drawn and tapped in the choice list; the Cone of Tragedy's operator, Doug, the Kushmans, the freaks, the clerk, the doorman and the golf attendant talked to (samnmax export version 34)

From the coordinator's ask (0314's "not done": its talks, menus of icons),
against the original's scripts (read with descumm, nothing copied). Built
on the engine tree through 0316 with 0317 (The Dig's Pen) on top, merged
with 0316's talks export (its arrivals, talks elsewhere, animated things:
untouched for a game of verbs).
- What the original does. A talk (global script 9 begins it, its verb
  script 16 meanwhile) shows a set of icons (15: 14 fills array 190 from
  the set, 12 draws them): room 93's nameless things 997 to 1063 in a strip
  at the screen's bottom (eight slots 40 pixels across from y 176; 1064 to
  1067 its blanks, 1004 and 1005 its pages' arrows above it); a click there
  (16) puts the one tapped into variable 171, which the talk's script waits
  on; 10 ends it. Talk to someone sets variable 224 to them and starts the
  script variable 194 names (each place's entry sets it: room 23's is
  global script 77, Doug's talk; room 17's its local 204, which starts the
  operator's, global script 76); a freak of the freak show is talked to by
  his own thing (room 16's 153, 154, 155: global scripts 70, 69, 71).
- Before. 0302's talks file and the new engine's choice list carried and
  drew texts only, and its export read menus of verbs (kWorldTalkChoices):
  none of Sam & Max's talks was played; Talk to any of them was its thing's
  usual answer or nothing.
- Talks module (common/scummverse_talks.{h,cpp}, _engine.h): "SVQ3": all
  SVQ2 has (a choice's text may be empty where an icon draws it), then the
  file's icons (Talks::Icon), each by the place of the talks it is drawn in
  (its colours that place's palette) and the number of the choices it
  draws, its picture (u16 width and height, 1 to 128; a mask byte and an RGB
  triplet per pixel). Read: "SVQ2" exactly as before (an empty text still
  refused there), "SVQ3" with its icons; refused: an icon twice, out of
  order, of no talk's place or no choice there, of no size or past 128, a
  mask byte neither 0 nor 1, past 256 icons, a choice with no text and no
  icon. Written "SVQ2" where a file has no icons: every other game's talks
  file byte for byte as before. Bridge: choiceIcon (the k-th choice's
  picture, 0xAARRGGBB, a pixel not drawn 0); builder: fileIcon,
  fileHasIcon; Play::talk().
- Choice list (common/scummverse_panel.{h,cpp}): a choice may come with
  its picture (Panel::ChoiceIcon; PanelBridge::setChoices with widths,
  heights and pictures, copied; choicePictured). One with no text is a cell
  of its own, its picture at the panel's scale and a margin round it (a
  ninth of the screen at least), the cells in turn across a row as many as
  fit, as the original's strip; the lit one framed in the talk's colour;
  one with a text has its picture before its text; more than fit, its
  arrows as before. A list of texts alone is laid out exactly as before
  (Monkey Island 2's talks, the sword fights).
- Catalog (common/scummverse_world_catalog.h): kWorldTalkIcons (Sam &
  Max's: choice 171, array 190, 8 slots at y 176, 40 across, arrows 1005
  and 1004, blanks 1064 to 1067, the one talked to in 224, the place's talk
  script in 194); kWorldTalks rows for Sam & Max: Snuckey's clerk (room
  11, costume 63), the freak show's doorman (15, 67), the Kushmans (16, 78),
  the three freaks by their things (16's 153 to 155), the Cone of Tragedy's
  operator by his thing (17, 174, costume 81), Doug (23, 102), Gator Golf's
  attendant (24, 109); one of the cast talked to is `object`
  kWorldPersonThing and their costume. samnmax export version 33 -> 34.
- Export (scummverseExportTalks, engines/scumm/scummverse_world_export.inc;
  scummverseReadArray, scumm.h/scumm_v6.h): for a game of icons, a menu is
  up while array 190's first eight slots hold things drawn (picture 1, as
  drawObjectAt leaves them; blanks and arrows apart) and 171 is 0; its
  choices those things in slot order, no texts; a tap is a click on its slot
  of the strip through the game's verb script as a player's (the pointer's
  variables put back after: else every tap made a menu of its own); a strip
  paged (an arrow drawn) is refused. Each icon captured as the game draws it
  there (scummverseCaptureObjects, its mask and its place's colours) the
  first time it is up in that place; later captures of another shape are
  refused; their colours may differ (Doug's lights, room 23's local scripts
  203 and 204, which his talk starts again, cycle its palette): the first
  kept. One of the cast talked to as its verb script does it (224 set, the
  place's 194 script started), Sam put beside them, Max beside Sam; each
  frame Max's follower answer to a call (0314's `asks`/`answers`), else a
  talk that calls him waits for ever; a temporary save its scripts ask for
  (the travel map, global script 24, which Doug's choice 1025 asks for)
  taken as saved and loaded back at once (nothing changes between); one
  taken elsewhere a while and back in the talk's place, settled there (the
  ride, the operator's choice 1009: global script 76 starts his local 201),
  the talk's end there; what the lost and found (kWorldKeepers) takes stays
  carried and what it is given that was none of theirs is given (0314's
  rule: the magnet); a thing given is of its place only where its place
  shows it (scummverseExportScene's things, as the things export files it:
  the magnet, 176, of no place, the same thing as 0314's ride answer
  gives); the strip's own things (flObjects of room 93) are never its
  place's pictures. Monkey Island's and Monkey Island 2's talks exports take
  none of these paths (each is gated on kWorldTalkIcons).
- New engine (engines/scummverse/sandbox.cpp): dialogStep gives the choice
  list each choice's picture from the talks file; a tap on a cell chooses
  it (dialogTapWhile as before).
- Results: Sam & Max's first talks file (samnmax-talks.svq, "SVQ3"): 9
  talks, 79 menus, 411 choices, 33 icons (4 to 7 a place), 420 runs, 211716
  bytes (11399 compressed); only the operator's ride gives a thing (the
  magnet, 176, of no place, in 16 of its steps). Its scenes, characters,
  things and verb panel byte for byte as samnmax-v33's; the mansion's,
  Monkey Island's (0316's talks file among them) and The Dig's files byte
  for byte as the tree before this patch exports them (exported with it);
  two exports identical; the reversed order's talks file the same (its
  things file differs from the forward one's, as with 0314's own binary:
  not this patch's).
- Not done. The claim ticket (179): the operator's choice of it (1010)
  needs bits 35 and 36 (the ride, then the box found empty, global script
  25 from the verb script), which the new engine never sets, taking nothing
  to the lost and found (0314); not needed here. 127: given by Max's talk
  (global script 27, his topics in array 188, choice 1032), which only the
  clerk's talk adds (global script 17): a set of topics kept across talks,
  which a talks file (each talk from its game's start) does not hold; Max's
  talk is not a row. A talk's own bits (asked once: 19, 20, 21, 29) and
  locals are told apart within a talk, not kept between its plays (0302's);
  the travel map's place (class 19 of the place's thing, set after the save)
  not kept; a strip of more than eight (its pages) refused, none from the
  game's start has one; a random line recorded as the export's seed draws
  it (0302's).
- Tests: tools/test_talks.cpp (ASan/UBSan and TSan, -Werror -Wshadow): a
  new section (a made-up talk of icons in two places: read as written,
  without icons "SVQ2" the same bytes as before, an "SVQ3" with no icons
  read as its "SVQ2", a pixel not drawn read back as none, cut short,
  longer, every byte flipped, ten made damages refused, "SVQ2" holding an
  empty text refused; the bridge's pictures by place, none for a choice of
  text or a talk of texts, dropped with a file of texts loaded; the
  builder's icons in any order the same bytes; on four threads) and the
  catalog's (kWorldTalkIcons, Sam & Max's nine rows, version 34);
  tools/test_panel.cpp (ASan/UBSan): a new case (cells across a row in
  turn, a tap on each choosing it, their own colours drawn, the lit one
  framed, a picture before a text, thirty paged by the arrows, texts alone
  as before, the bridge's copied) and 0314's version check now >= 33.
  The verbs self-test: a new line "Sam & Max's conversations" (3 of 3: the
  operator talked to through its own controls (the talk pointer chosen in
  the box, a tap on him), his first menu as recorded, each choice drawn by
  its icon, 997 tapped, his questions drawn, come back to as one menu
  whichever of 998, 997 and 1001 is asked (each from its own slot), the
  ride (1009) tapped, its 7 lines in turn, the talk over, the magnet carried
  once, Max kept, through a save and a load; Doug: 997, the vortex (1025),
  back at a menu, left (999); a freak by his own thing, left: 9 choices
  tapped, 19 icons drawn, 46 lines said in turn); every other verbs line as before this
  patch in a worlds folder of the mansion, Sam & Max, Monkey Island and The
  Dig (0316's "Monkey Island after its trials" 8 of 8, The Dig's things 4
  of 4; the mansion's two failures there, its typewriter with the
  envelope, as before); with samnmax-v33's
  worlds, "0 of 0". tools/test_sandbox_engine.py's check of it, gated on
  samnmax-v34 and the talks file: run on the output as it is (passes), the
  base engine's (no line: caught), samnmax-v33's worlds (passes) and the
  output changed eight ways (no line, fewer played, fewer cases, a failure,
  fewer choices, icons, lines, none kept: each caught).
  Mutations caught: 7 of the talks module's (empty texts in SVQ2, always
  "SVQ3", icons by number alone, the mask, a choice with neither, icons'
  order and choice, the bridge's picture: test_talks), 4 of the panel's
  (cells each a row, the frame, the text after the picture, the bridge's
  copy: test_panel); 8 of the export's: Max's answer to a call, the
  temporary save, icons not filed, the ride's return, a tap a slot off
  (export_worlds.py's talks warnings: 3 to 412 of them), the lost and found
  not followed, the magnet of room 17 (the verbs line and the python
  check), the pointer not put back after a tap (117 menus for 79: the verbs
  line's one-menu check, with the engine as patched on that export); 2 of
  the new engine's (no pictures given to the list, none read from the
  file: the verbs line and the python check).
  Built on the engine tree through 0317; the data suite, test_startup and
  tools/test_sandbox_engine.py were not run here (the coordinator's).
  Not tested on an iPhone.

- Integrated (0317 to 0319 stacked on 0316): build, the portable unit
  tests, test_startup, two full exports byte for byte the same (only the
  three patches' games' files changed), the data suite (49 of 50, the
  sandbox suite's tour check then fixed as above and the sandbox suite run
  again: passed) and test_bootstrap. Not tested on an iPhone.

## Patch 0319 — Day of the Tentacle's founding fathers' story played as a player plays it in the new engine: Dwayne's letter, the lighters swapped, the salesman's cigar, the chattering teeth chased into the grate, both given to George Washington, the blanket on the chimney, the cut-scenes of global scripts 21 and 28 played on through the rooms they show, the quill pen (tentacle export version 39)

From 0313's "not done", against the original's scripts (read with
descumm, nothing copied). Stacked on the live tree through 0316, 0317's
Dig and 0318's Sam & Max icons (first made on 0314's tree, then rebased:
the catalog's version comment and line, its kept values', cast gones',
talk choices' and talks' last rows merged by hand; the rest applied as it
was).
- What the original does. The quill pen (room 13, 82) is taken only with
  variable 216 at 5; 216 is the founding fathers' story. In the present,
  Dwayne (room 30, 253) used with the letter (26, in room 7's 24) walks out
  (local 205: bit 41; the entry's 206 puts him in and locks the room's walk
  boxes only while it is clear), so the gag lighter (252) can be reached
  and picked up. Used on the cigar salesman's own lighter (room 26, 187:
  local 211) it swaps them (bit 61; 187 carried, 252 used up, 192 shown).
  The salesman's talk (local 202, his verbs 120 to 128 into 177) gives the
  exploding cigar (184, bit 52) only with bit 61, else his cigar blows up
  (bit 75). The chattering teeth (182, actor 6, costume 115) jump out of
  their box once Bernard comes near (local 205, bit 68), keep 40 pixels off
  him (208, from 203) and, while the air-conditioning grate (190) is open,
  are caught within 12 pixels of it (203: bit 69, 182 touchable, actor 6
  walked to 187, 103); picked up they are carried (bit 70). In the past,
  the cigar given to George Washington (room 13, 86: his entry 80 hands it to
  local 204) with Hoagie holding the real lighter sets 216 to 2 (the cigar
  used up), without it his refusal; the teeth then (209: 216 at 3, the
  teeth used up) start global script 21, a cut-scene through room 24 and
  back that sets 216 to 4 and bit 11 and shows the blanket (88) touchable;
  the blanket used on room 24's chimney (168) starts global script 28, a
  cut-scene through rooms 13, 66 and 11 and back to 24 that sets 216 to 5
  and bit 135, the blanket used up, the fathers off room 13 (85 to 87
  untouchable, room 11's 47 to 49 touchable). The quill pen picked up
  then (its verb 9: bit 11 clear, local 211) sets 216 to 6 and takes Hoagie
  to room 12. Room 13's 204 and 209 wait until Washington faces Hoagie,
  which his local 206 (started by the entry's 203) turns him to.
- Before: 182 and 184 lay untouchable in room 26 for good and 187 and 252
  were never carried (252 out of reach, Dwayne never gone); none of the
  answers above was recorded: the export's runs stopped Washington's 206
  on arriving, so every give to him stopped at its first line, frozen by
  its cut-scene, and the runs of 21 and 28 left the place and were none.
- Now (common/scummverse_world_catalog.h): kWorldKeptValues 216 (2, 4, 5,
  6; 3, which 209 passes, let go) and bits 41, 61, 52, 75, 69 and 70;
  kWorldValueReaders' rows: the letter used on Dwayne, the gag lighter's
  Pick up, the lighters swapped, the cigar and the teeth given to
  Washington, the blanket used on the chimney, the quill pen's and the
  teeth's Pick up; a new `need`, kWorldAlsoCarried and a thing: answered so
  only while the one played carries that thing too (the cigar: the real
  lighter); kWorldCastGones' Dwayne by bit 41; kWorldLateCarried 252, 187,
  184, 182 and 88; kWorldTalkChoices and kWorldTalks for the salesman (by
  bit 61, also 52 and 75, giving the cigar); kWorldActorThings' 182 (the
  teeth caught, costume 115 at 187, 103). New tables: kWorldChases (one of
  its game's actors its place's scripts let the one played chase into a
  thing that catches it: the teeth into the open grate), kWorldComesBacks
  (21 and 28, by the value they leave), kWorldLiveEntries (room 13) and
  kWorldValuesWith (bits 11 and 135 with 216 at 4 and 5, as 21 and 28 set
  them); kWorldChaseAnswer.
- The export (engines/scumm/scummverse_world_export.inc): the runs with a
  value kept carry a row's kWorldAlsoCarried thing too; start room 13's
  entry again once arrived (kWorldLiveEntries); arrive with the variables
  kWorldValuesWith names set with the value, and check each against the
  runs that set it (21 and 28 do: told as named); a cut-scene of
  kWorldComesBacks that leaves the place is played on through the rooms it
  shows, not skipped, its lines heard, until it settles back there (21: 13
  frames; 28: 87), its answer then as one that stays (not with its value at
  what it leaves already: 28 at 5 has the fathers in room 11 and never
  ends); a chase: room 26 arrived at with the grate open, its entry's
  scripts running, Bernard from the display's side walking at the teeth from
  below on their right until 182 is touchable (caught at frame 90, Bernard at
  213, 117, within 24 of the row's 222, 117), filed as Walk on 182 under
  kWorldChaseAnswer with what it leaves (bit 69); with the grate shut never
  caught in 6000 frames. Each told otherwise fails tools/export_worlds.py
  (its patterns: kWorldValuesWith, kWorldComesBacks, kWorldChases).
- The new engine (engines/scummverse/sandbox.cpp): a value reader of
  kWorldAlsoCarried only while that thing is carried; chaseStep each tick:
  the one played within a chase's reach of its spot, its thing's need in
  picture 1, its two values clear and its thing not carried, plays its
  answer (lines, picture, touches, values left). The talk, the gives, the
  cut-scenes' answers, the quill pen's way to room 12 and Dwayne gone are
  the existing mechanisms reading the new rows.
- Results: Day of the Tentacle's things file 11524 answers (was 9965; as
  the verbs self-test counts them 7213 of two, was 5709, those with 252,
  187, 184, 182 and 88 among them, and 4270 of one, was 4224, the
  blanket's own from its picture 1 among them), 142 by a value kept (was
  87); a talks file, tentacle-talks.svq (1 talk, 17 menus, 49 choices);
  room 26's scene with 182's picture 1 drawn (the teeth in the grate, 85
  pixels); every other file byte for byte as before but the marker (v39);
  every other game's files byte for byte as the base's (1138 files
  exported from nothing, the mansion's included; 1139 now: tentacle-v38
  replaced by v39, tentacle-talks.svq new, tentacle-things.svo and
  tentacle-26.svw changed); two exports of every game identical, and two
  of Day of the Tentacle alone. On the stack through 0318 likewise: every
  other game's 1141 files byte for byte as that stack's own export (1142
  now), Day of the Tentacle's byte for byte as on 0314's tree, two exports
  identical.
- Not done (traced): Red Edison's battery (room 16, 114). Given the paper
  (218, his local 208: bit 7), each of the oil (98), the vinegar (442) and
  the quill pen given to him (his 205) counts one in 213 only while bit 7
  is set, and the third starts 210 (215 at 3, 114 shown touchable; 212 its
  Pick up). Its answer reads two values at once (bit 7 and the count),
  which a later game's row of kWorldValueReaders cannot (one value, no
  marks): not played; all four things can be had now. The loose teeth are
  not drawn (only caught, in the grate): the catch is played where the
  export's chase drove them, not by the teeth running about. The coat's
  use with Ben Franklin's kite (room 9) is still not played.
- Tests: the verbs self-test line "Day of the Tentacle's things" 8 of 8
  (was 7 of 7): an eighth case where the export has the rows
  (tentacle-v39): a damaged state's 216 at 3 let go; the letter taken from
  room 7's 24 opened; the gag lighter out of reach with Dwayne there; the
  letter used on him (used up, bit 41), he gone on entering again, the gag
  lighter taken; the lighters swapped (bit 61); the salesman talked to and
  his choices 120 and 120 tapped (the cigar carried, bit 52); the teeth not
  caught with the grate shut, nor away from the spot, caught there with it
  open (182 shown in its picture 1, bit 69), kept through a save and a
  load, taken (bit 70), not caught again; the teeth refused by Washington at
  216 at 0, the cigar refused without the real lighter, given with it (216
  at 2), the teeth given (216 at 4, more than ten lines, the blanket shown),
  not caught again once given away, through a save and a load, the blanket
  taken and used on the chimney (216 at 5), the fathers off room 13 and in
  room 11, the quill pen taken (216 at 6, the one played in room 12),
  through a save and a load. The verbs self-test's replay of two things
  carries a kWorldLateCarried thing that only a row of kWorldValueReaders
  picks up (the teeth) from that row's place. tools/test_sandbox_engine.py's
  check gated on tentacle-v39 (with rooms 7, 11, 16, 24, 30 and 34
  exported): eight cases, the talks file there ("SVQ" and any version:
  0318's "SVQ3" is Sam & Max's icons'), and 182's picture 1 drawn
  (32 pixels at least not the place's); with 0313's export as before.
  test_panel (a new case: the values kept and their rows, kWorldAlsoCarried,
  Dwayne, kWorldLateCarried, the salesman's talk, kWorldChases,
  kWorldComesBacks, kWorldValuesWith, kWorldLiveEntries), test_world,
  test_stage and test_talks under ASan/UBSan. Every other line of the verbs
  self-test (every game's export, base and new) as before but Day of the
  Tentacle's two things (7160 of 7213, 53 not tried; was 5667 of 5709, 42),
  its one thing (4161 of 4270, 109 away; was 4224, 63), its speakers' first
  lines of two (69, was 61), given through (106 own and 49 of the cast,
  was 102 and 48) and The Curse of Monkey Island's held things (798 of 848,
  0 where no tap finds them; was 769, 29: its files are byte for byte the
  same, and the new engine on the base's worlds gives every line as the
  base's, so this is the state Day of the Tentacle's longer replays leave,
  as 0303 found); exit 0 both.
  16 mutations, each caught: 6 of the catalog's (28's value at 4: the
  python check, the case not run, and test_panel; 216's 6 not kept, the
  cigar's row without kWorldAlsoCarried, the chase's two values one, the
  teeth not late carried, the live entry room 24's: test_panel), 5 of the
  export's (the cut-scene not played on: the python check, and its
  kWorldValuesWith "not checked"; the entry not run again, the lighter not
  carried: the eighth case; kWorldValuesWith not set on arriving: only the
  export's own check, "not as its scripts leave it", which fails
  tools/export_worlds.py; the chase walking straight at the teeth: "never
  caught", and the python check), 5 of the new engine's (chaseStep not run,
  the grate not read, kWorldAlsoCarried not read: the eighth case; `gone`
  not read: first not caught, then the eighth case's teeth not caught again
  once given away, added; the replay of two not carrying the teeth: the
  python check's one in fifty), and the python check run on
  the verbs output and worlds changed four ways (7 of 7 with tentacle-v39,
  no talks file, 182's picture 1 the place's, and 0313's export: 7 of 7
  passing as before): each as named.
  On the stack through 0318: test_panel, test_world, test_stage and
  test_talks again, two exports of every game, and the verbs self-test on
  them against that stack's own: every line as there but Day of the Tentacle's
  things (8 of 8), two things, one thing and given through, as above (The
  Curse of Monkey Island's held things as there too); exit 0 both.
  Not run here (coordinator's): tools/test_sandbox_engine.py whole,
  test_startup, the data suite.
  Not tested on an iPhone.

- Integrated (0317 to 0319 stacked on 0316): build, the portable unit
  tests, test_startup, two full exports byte for byte the same (only the
  three patches' games' files changed), the data suite (49 of 50, the
  sandbox suite's tour check then fixed as above and the sandbox suite run
  again: passed) and test_bootstrap. Not tested on an iPhone.

## Patch 0320 — Monkey Island 2's things of Largo's got as a player gets them in the new engine: his bra (the bucket of mud over his door, his laundry left, its claim ticket given to Mad Marty), Mad Marty's talk with each question asked once, his spit, his grandfather's bone (monkey2 export version 41)

From 0301's, 0302's and 0304's "not done" and a survey of Scabb Island's
first part (Woodtick, the cemetery, the voodoo lady: what its voodoo doll
needs), against the original's scripts (read with descumm, nothing copied).
- What the original does. The bra (room 14, 128): the bucket (124) filled
  with mud (bit 367) and used on Largo's door (room 13, 123) hands on to the
  door's verb 30, its local script 207 (a cut-scene: the door shut, the
  bucket set over it), which starts 208: while the clock VAR_TMR_3 is below
  7200 and the one played is not at the room's left it waits, then chains to
  209 (Largo comes in under it and goes; the bucket gone, bit 368). The
  laundry's entry with 368 set clears it and sets 369 (its local 201: his
  laundry left, his cut-scene 205). Room 13's door shut (its Close and Push,
  local 213) shows his laundry claim ticket (111) touchable once 369 is set.
  The ticket given to Mad Marty (127; Give, or Use, his verb 80) plays room
  14's local 203: the bra given. His talk (Talk, local 204): his questions,
  each asked once by its own bit (112 to 121: one shown only while its bit is
  clear; the one leading to three more, 123, while any of theirs is), his
  name's question setting 753. The voodoo doll's other things: his spit
  (room 9, 74), drawn and made touchable only by global script 70, the
  bartender's talk of business (Largo comes in), taken with the
  cartographer's paper (room 8, 68, from its pile 67: 74's Use, the paper
  used up); his toupee (room 13, 112), taken at once; his grandfather's bone
  (room 17, 179), the shovel (45, which Woodtick's sign, 46, gives when
  picked up) used on his grave (175) hands on to its verb 22, local 202 (a
  cut-scene: dug, bit 100, the bone given; unskipped, global script 53
  follows, showing Largo in room 13).
- New engine, before. The bucket stayed over the door for good (the export
  played 207 and left 208 waiting); the ticket was never shown (a door's own
  answers were never looked up, and 369 was never set); the ticket was
  carried in no answer of two, so not given; Mad Marty's talk was none (his
  ten bits made more menus than a file holds); the spit was shown by the
  talk of business but never touchable, and had no answer; the grave had no
  answer (the dig leaves its place), the bone was never got. Of the doll's
  four things only the toupee could be got.
- Now (catalog, export): kWorldWaitedOns, a row of kWorldValueReaders whose
  cut-scene leaves one of its place's scripts waiting on its game's clock:
  the export plays it with that clock just short of the row's ticks for two
  frames (the script still waiting, else warned), then at them, until what it
  goes on to is over (the wait not waited, as kWorldLyingValues' is not);
  warned too where no run played on past it (tools/export_worlds.py fails on
  either). kWorldEntryTurns: a value kept a place's entry turns into another
  (as kWorldDoorValues' door does on leaving), checked by the export at its
  value and at 0. kWorldSkippeds: a row whose cut-scene the export skips as a
  player skips it. kWorldTalkOnces: a talk's own values, each a question
  asked once: menus told apart without them, each choice whose step leaves
  one set shown only while it is not, one leading on to a menu of only such
  set aside too (Talks::setAside); the export checks every menu a run comes
  back to with some set against its game's choices then, and each choice
  taken on from there against its game (the step as recorded, the menu it
  leads to so set aside): a mismatch fails tools/export_worlds.py. (Menus
  his script numbers and places anew as a question is asked stay apart, as
  before; those it shows the same are one.) A talk's step records what it makes touchable or
  untouchable of its place, in a game of kWorldTalkTouches (Monkey Island
  2's only): its talks file "SVQ4", a superset of 0318's "SVQ3" (icons and
  touches), written only where a step has touches, else exactly as before
  ("SVQ2", or "SVQ3" with icons), so no other game's file changes. Every
  older talks file well formed is read as written ("SVQ1", 0302's, too),
  none refused: an older export on a phone keeps working.
  Monkey Island 2's rows: the bucket on the door by 367 (208, VAR_TMR_3,
  7200), the door's Close and Push by 369, the spit with the paper, the grave
  with the shovel by bit 100 (skipped); 368, 369, 100, the ten question bits
  and 753 kept; the laundry's entry turning 368 into 369; the ticket carried
  late (kWorldLateCarried); Mad Marty's talk (room 14, 127, Talk, his cast's
  costume 23) by 753.
- Now (new engine): a door of a later game whose own answer reads a value
  kept is answered so (its things file) instead of opened as the new engine
  opens doors; a place's entry turns its values (kWorldEntryTurns) only
  arriving by a way of its game, as kWorldEntryValues; a talk begun is given
  its game's own values as kept (TalksBridge::ownValues), its choices set
  aside by them, and a menu of none ends it; a step's touches kept as an
  answer's are.
- Results: Monkey Island 2's things file: 118 answers with a value kept (was
  100), 8377 answers of two (was 8362: the ticket and the shovel's); its
  talks file 6 talks, 69 menus, 193 choices, 908 runs, 50813 bytes (was 5,
  58, 148, 598, 42824: Mad Marty's 11 menus by 753 at 0 and 1; 52 menus come
  back to with his bits set and 216 choices taken on from them, each as his
  script plays it), 28
  steps making a thing touchable or untouchable (the spit's 24, the cook's
  4); three entries' values checked (was one); its scenes and characters
  byte for byte as before; every other file of every game byte for byte as
  before (1130 files, the mansion's included, against the stack through
  0319's exports: Monkey Island's, Sam & Max's and Day of the Tentacle's
  talks files still "SVQ2", "SVQ3" and "SVQ2"); two full exports identical; the reversed order the same answers
  (every answer and value's answer of its things file read back the same;
  its talks file identical).
- Survey, not done: the voodoo lady (room 21) begins her talk by a step (her
  room's local 204 watches the one played walk in), not a verb, so none of
  her talk is played: the doll is never made, nor Part I ended. Largo's
  laundry cut-scene (205) not shown, his business bit (72) still not kept
  (asking again shows the spit again); the ticket given through Mad Marty's
  talk (its choice 124 then 121, only with it carried: a thing carried is no
  way of beginning yet); his talk's two ways a menu of fewer than two choices
  plays (a line instead of the menu, as all of 124's questions or all but
  goodbye are asked) and his new name not played; 123's three questions'
  menu set aside by the recursive rule, checked only as the export's runs
  reach it; the bucket's wait taken as over at once (no clock, no step to the
  room's left), the ticket hidden behind the door opened again not modelled
  (the new engine opens its doors as it goes); the bone's cut-scene skipped
  (its lines not said); the ashes and the voodoo lady's other things not
  traced. Not tested on an iPhone.
- Tests: a new verbs self-test line "Monkey Island 2's Largo's things" (4 of
  4, 15 choices tapped, 4 kept: the bra, the bucket asked for, empty on the
  door its line, filled, over the door, Largo under it (368), kept; the door
  shut then no ticket; the laundry entered as a launch leaves 368, arrived at
  by its door turns it into 369, kept; the door shut, the ticket shown,
  picked up, kept, given to Mad Marty, the bra carried, kept; Mad Marty's
  questions each asked once and set aside, 123 once its three are, kept
  through a save and a load, talked to again none of them, 124's likewise;
  the spit shown touchable by the talk of business, taken on the paper,
  kept; the grave dug, the bone carried, again its line, kept) and
  tools/test_sandbox_engine.py's check of it gated on monkey2-v41; every
  other verbs line as before but Monkey Island 2's counts of its answers
  (above: its two things 8342 of 8377, its one thing 5968 of 5982, 14 away;
  given through 108 and 50, was 106 and 49; 0316's to 0319's lines as
  before); first made on 0314 (where the Curse's untapped held things and
  the sword fighting's fights moved as the random draws before them go),
  then rebased onto 0316 to 0319, all of it run again there; the all, doors and keep then resume self-tests as before
  (each line the same); test_talks (ASan/UBSan, TSan: "SVQ4" read as
  written, with icons too, "SVQ2" and "SVQ3" as before, 0302's "SVQ1" read
  as written, touches damaged refused, a talk's own values
  through the module and the bridge, the catalog's rows), test_panel (a new
  case: the waits played on, the cut-scenes skipped, the rows above),
  test_world and test_stage; test_startup (36 of 36). 24 mutations caught: 6
  of the export's (the wait's clock never set, set at its ticks at once,
  menus told apart by Mad Marty's bits, a step's touches not recorded, the
  set-aside rule without its own values, an entry's turn not checked at its
  value: each by tools/export_worlds.py but the touches, by the verbs line;
  the set-aside rule's was at first not caught, as every menu come back to
  then showed the same choices: hence the check of each choice taken on),
  4 of the new engine's (a door's valued answer, an entry's turn, a talk's
  own values not given, a step's touches not kept), 1 of the bridge's (a
  choice's own values not kept as the talk goes on), 4 of the catalog's (the
  ticket not carried late, Mad Marty's talk not by 753, the laundry's turn to
  0, the wait's ticks one more), 5 of the module's by test_talks (touches not
  read, the set-aside rule not followed on, a thing touched twice read, a
  menu of none still up, an older magic read: since dropped, older files
  read), 4 of the catalog's by test_panel
  and test_talks (the grave's row gone, the door's Close by another value,
  bit 100 not kept, one of Mad Marty's bits not his own). The python check run on the verbs
  output as it is and changed five ways (a failure, a case fewer, fewer
  choices, one kept fewer, no line): each caught; with older worlds it
  passes (no line wanted). (The mutations were run on 0314's tree, before
  the rebase.) Not run: tools/test_sandbox_engine.py and the data
  suite (the coordinator's). Not tested on an iPhone.

- Integrated (0320 to 0328 stacked on 0319): build, the portable unit
  tests, test_startup, two full exports byte for byte the same (only the
  five games' files the series changes), the data suite (49 of 50, the
  sandbox suite's tour check then fixed as in 0321 and the sandbox suite
  run again: passed) and test_bootstrap. Not tested on an iPhone.

## Patch 0321 — The Dig's Flying Pig: its flight through the cockpit's door, its inside's things carried, the charges set in rooms 5 and 6 (dig export version 36)

Stacked on 0317. Every number was read with descumm from the user's copy;
nothing was copied.

### What was wrong
After 0317 released the pig, the cockpit's pig (room 2, 44) was a door to
room 4 and nothing more. Its own tap (global script 152) flies Boston to
room 4. It also makes room 4's pig (58) touchable and puts the cockpit's pig
back in its picture 0, untouchable. The new engine went through the door
without any of that: room 4's pig was never touchable, and the cockpit's pig
stayed after a flight.

Room 4's pig opens its hatch on a first tap (its class 135). On the next tap
it shows its inside, room 17, which is no place. There a tap takes each of
four things through global script 18: the shovel (137), the zero-G digger
(140), and explosive units Alpha (142) and Beta (143). None of them was ever
carried, so none of their uses could be played:
- room 5's target surface (63) starts in its picture 3; the digger digs it
  (room 5's local script 2001) and Alpha is set there;
- room 6's boulder (69), moved with the shovel, shows its surface (68), and
  Beta is set there.

The export played answers of two only from pictures 0 and 1, and only as
untouchable as a place starts its things. So the dig and Beta's placing were
never recorded, even with the things carried.

### Now
**common/scummverse_world_catalog.h** has three new tables:
- **kWorldDoorTaps** `{8, 2, 44, 1}`: a door whose own tap's answer is played
  as it is gone through.
- **kWorldInsides** `{8, 4, 58, 17}`: a place's thing whose tap shows a
  screen whose things are taken there.
- **kWorldPairPictures**: a thing whose answers of two are also played from
  a picture past 1, or touchable once revealed. Rows: 63 from its picture 3;
  68 from its pictures 0 and 1.
- worldExportVersion: The Dig 35 to 36.

**engines/scumm/scummverse_world_export.inc:**
- The inside (room 17) is listed with the rooms whose things are exported,
  but it is no place. The flashlight is left out of its things, since it is
  its start's (kWorldStartThings).
- Its scene is exported as a close-up's (`dig-17.svw`).
- Room 4's pig is checked to show the inside within two taps. If it does
  not, the export warns.
- The pig's door tap is played from its picture 1, with the door touchable,
  and filed as an answer of one thing: (2, 44, the tap, 1). It records 7
  lines; its picture after is 0 and it is made untouchable; room 4's pig is
  made touchable. These are recorded as they were before the run, not as an
  arrival's entry leaves them.
- The kWorldPairPictures rows are played as targets of the answers of two,
  touchable then.
- **tools/export_worlds.py** fails on the new warnings.

**engines/scummverse/sandbox.cpp:**
- **Door:** going through the pig's door from its picture 1 plays that
  answer (doorTapped). Its things are set before room 4 is shown, and its
  lines are said there.
- **Inside:**
  - The inside is a close-up scene. Room 4's pig, reached by a tap, shows
    it (screenShow, shared with 0317's screen).
  - A tap there on one of its things takes it as its answer has it, by name,
    and the inside stays shown; any other tap goes back.
  - pairOwn answers a thing from a kWorldPairPictures picture past 1.
- The own-sentences checks leave out the inside's records and the door's
  tap. These are played by the new case instead.

### Results
- **The Dig's things file:** 1065 answers (was 926):
  - 810 answers of two, was 688: the four carried, each on the places'
    things, and the surfaces from their new pictures;
  - 239 of one thing in places, was 237;
  - room 17's taps;
  - the door's tap.
- **Scenes:** one more scene (`dig-17.svw`). Its other files are byte for
  byte as with 0317's binary.
- **Other games:** every other game's files are byte for byte the same,
  exported with both binaries: the mansion, both Monkey Islands, Loom, both
  Indianas, Day of the Tentacle, Sam & Max, Full Throttle, The Curse and Zak.
- **Repeat export:** two exports of The Dig are identical.

### Tests
**Verbs self-test, "The Dig's things": 5 of 5** (was 4 of 4). The new case:
- releases the pig by calling Miles and flies it, with its flight's 7 lines
  in turn in room 4;
- checks room 4's pig is a thing and the cockpit's pig is no door (its
  picture 0), through a save and a load;
- taps room 4's pig to show its inside, Boston hidden;
- takes the shovel, the digger, Alpha and Beta, each by a tap where a tap
  finds it, carried by its name; any other tap goes back to room 4;
- shown again, finds none of them there, and keeps them through a save and
  a load;
- uses the digger on room 5's surface (its picture 3 to 0), then Alpha (its
  picture 1, used up);
- uses the shovel on room 6's boulder (the surface a thing then), then Beta
  (its picture 1, used up); both charges are kept through a save and a load.

**Other self-test lines that changed:**
- "The Dig two things": 796 of 810 (14 away there: room 6's surface before
  the boulder is moved).
- The Dig's own sentences: 239 of 239.
- Touches: 30 of 30.
- "doors touched": 24 records.
- "revealed": 7 things.
- Every other line is the same as with 0317's binary. Its remaining failure
  (other games' places not exported) is the same without this patch.

**tools/test_sandbox_engine.py:** where the export is dig-v36 with rooms 5,
6 and 17, it wants five cases and twelve lines at least.

**test_panel** (ASan/UBSan) checks:
- the door row: a door, its picture 1;
- the inside row: its screen no place, ride or close-up, its pig not a door,
  the flashlight its start's;
- the surfaces' rows;
- The Dig's export version 36 on.

### Mutations, each caught
| Mutation | Caught by |
|---|---|
| The flight not played | the new case: its lines |
| The inside not shown | the new case |
| The inside's things not taken | the new case |
| A picture past 1 not answered | the new case: the dig |
| The surfaces not played from their pictures (re-exported) | the Python check |
| The door's tap not recorded (re-exported) | the Python check |
| The flashlight listed in the inside (re-exported) | tools/export_worlds.py, on its start-thing warning |
| The door row from picture 0 | test_panel |
| The version not bumped | test_panel |
| The inside's screen changed | test_panel |

The new binary on 0317's export passes as before.

### What was run, and what was not
- Run with a scratch null build on exports of The Dig and the mansion.
- The Python checks were run on the verbs output: The Dig's things, two
  things, doors touched and own sentences. The whole suite was not run.
- The data suite and the sandbox suite were not run.

### Not done
- **Arming the charges** with the arming key does not fall out. Room 5's and
  room 6's scripts read bit variables 193 and 194, which the placing sets,
  and give 63 and 68 their class 17 once armed. Global script 154 then sets
  variable 315 at 1. None of these values is kept here.
- **Borden's go-ahead:** his topic (global scripts 93 and 94) starts the
  detonation (global script 153) only with variable 315 at 1 and Boston in
  the cockpit. So the detonation is still not played, and Borden has no
  call row.
- **The pig's hatch** is opened by the first tap here; it is no step of its
  own.
- **Room 4's pig** is drawn as its game draws it: an actor in costume 7,
  not modelled. It is touchable where it stands but not drawn.

Not tested on an iPhone.

- Also (integration): tools/test_sandbox_engine.py's tour check counts the
  Flying Pig's inside (dig-17.svw) among the close-ups, no place.
- Integrated (0320 to 0328 stacked on 0319): build, the portable unit
  tests, test_startup, two full exports byte for byte the same (only the
  five games' files the series changes), the data suite (49 of 50, the
  sandbox suite's tour check then fixed as in 0321 and the sandbox suite
  run again: passed) and test_bootstrap. Not tested on an iPhone.

## Patch 0322 — Day of the Tentacle's battery by what Red Edison is given, a later game's row reading two values kept at once, in the new engine (tentacle export version 40)

From 0319's "not done", against the original's scripts (read with
descumm, nothing copied). Stacked on 0319 (the live tree through 0316,
0317's Dig, 0318's Sam & Max icons, then 0319).
- What the original does. Red Edison (room 16, given to through his 113:
  his entry 80, local 202) given the paper (218) takes it (local 208: bit
  7, the paper used up). Given the oil (98), the vinegar (442) or the quill
  pen (82), his 205: while bit 7 is set, the thing used up and counted in
  213 (one each, its bits 140 to 142 too); the third starts 210, a
  cut-scene in his room that shows the battery (114, its class 32 cleared,
  picture 1; 215 at 3); with bit 7 clear his refusal, the thing kept. The
  battery picked up (its verb 9, local 212: 215 at 4) is taken.
- Before: none of it was played. A later game's row of kWorldValueReaders
  is filed under one value it reads, and these gives read two (bit 7 and
  the count); the vinegar and the quill pen, taken only by rows of
  kWorldValueReaders, were never carried in the export's answers of two.
- Now (common/scummverse_world_catalog.h): kWorldValueAlsos, a small table
  naming the rows of kWorldValueReaders that read a second value kept
  (their `also`; worldValueAlso), filed under worldValueKey (the first
  value's in the low byte, the second's times 256; never with the
  mansion's `marks`, which use the same byte). Rows: the paper given
  (reading bit 7), the oil, the vinegar and the quill pen given (213, also
  bit 7), the battery's Pick up (215); kept bit 7, 213 (1 to 3, a count,
  kWorldKeptCounts) and 215 (3 to 6); kWorldLateCarried 442 and 82.
- The export (engines/scumm/scummverse_world_export.inc): a row with an
  `also` played with each value its first can hold and, for each, each its
  second can (0 and kWorldKeptValues'), arrived at with both so
  (ValueSet's `also`); filed under both. Rows without one run and are filed
  as before (the same order, the same keys).
- The new engine (engines/scummverse/sandbox.cpp, valueReader): such a row
  looked up by both values now. What the answers leave (the count added to,
  bit 7 and 215 kept), the battery shown and its Pick up are the existing
  mechanisms.
- Results: Day of the Tentacle's things file with the new rows' answers
  (the oil, the vinegar and the quill pen each at 213 0 to 3 with bit 7 0
  and 1; the paper at 0 and 1; the battery's Pick up at 215 0, 3 to 6),
  11632 answers in all (was 11524), 178 by a value kept (was 142); every
  other file byte for byte as 0319's but the marker (v40), every other
  game's byte for byte as 0319's (1142 files); two exports identical.
- Tests: the verbs self-test line "Day of the Tentacle's things" 9 of 9
  (was 8 of 8): a ninth case where the export has the rows (tentacle-v40):
  the oil, the vinegar, the quill pen and the paper carried; the oil
  given before the paper refused (kept, nothing counted); the paper given
  (used up, bit 7); the oil and the vinegar given (used up, 213 at 1 and
  2), through a save and a load; the quill pen given (213 at 3: the
  battery shown touchable in its picture 1, 215 at 3), through a save and
  a load; the battery taken (215 at 4), kept carried.
  tools/test_sandbox_engine.py's check gated on tentacle-v40 (with rooms
  14 and 29 exported too): nine cases; with 0319's export eight as before.
  test_panel (a new case: kWorldValueAlsos, each naming one row, never
  with marks, both values kept; worldValueKey; the five rows; 213 a count
  within 0 to 3; 442 and 82 late carried), test_world, test_stage and
  test_talks under ASan/UBSan. Every other line of the verbs self-test
  (every game's export) as 0319's but Day of the Tentacle's things (9 of
  9), two things (7261 of 7315, 54 not tried; was 7160 of 7213, 53), one
  thing (4161 of 4276, 115 away; was 4270, 109) and given through (108
  own, was 106); exit 0. 5 mutations, each caught: the new engine's lookup
  without `also` (the ninth case: the oil not counted), the export not
  playing the second value or filing by the first alone (the python check:
  the case not run), kWorldKeptCounts' 213 row dropped (test_panel; the
  verbs self-test not: the export plays each count, so what is left is the
  same either way), the vinegar not late carried (test_panel).
  Not run here (coordinator's): tools/test_sandbox_engine.py whole,
  test_startup, the data suite.
  Not tested on an iPhone.

- Integrated (0320 to 0328 stacked on 0319): build, the portable unit
  tests, test_startup, two full exports byte for byte the same (only the
  five games' files the series changes), the data suite (49 of 50, the
  sandbox suite's tour check then fixed as in 0321 and the sandbox suite
  run again: passed) and test_bootstrap. Not tested on an iPhone.

## Patch 0323 — Sam & Max's things file written in the same order whatever the order of its export's runs

From the coordinator's ask (0318's note: Sam & Max's things file, exported
with its runs in the opposite order, not the same bytes; there since 0314
at least: 0314's own binary writes it so).
- What was wrong. Its answers were the same either way, each of them
  (tools/test_world_setup.py's answer-for-answer reading: 2052 the same);
  only their order in the file was not. Sam & Max's part of the things
  export (scummverseExportThings, its own branch since 0247) wrote its
  answers of one thing in the order its runs ran, and gave the things held
  (answers of two) the things run from their pictures 0 and 1 (`ranThere`)
  in that order too. Reversed, the places, their things, the verbs and the
  pictures run from the last, and the pictures asked for later run first
  (a stack, not a queue), so both came out in another order; the other
  branches put theirs back (scummverseRunOrder) as 0284 has them do, this
  one only its answers of two.
- Now (engines/scumm/scummverse_world_export.inc). Reversed, each run keeps
  what it asks for: the picture it leaves its thing in, the pictures it
  leaves others in (and whether that one is away until revealed) and what
  it reveals. After the runs, the forward order is played again from those
  alone (the things from their pictures 0 and 1 in the places' order, then
  what was asked for, first asked first, once each; one away once
  revealed), each run given its place in it; the answers of one thing and
  `ranThere` put back in that order (a warning if one has none). Forwards
  nothing changes: the file byte for byte as before.
- Results: Sam & Max's things file the same bytes reversed as forwards, and
  the forward one byte for byte as 0318's; every other file of every game
  as before (all twelve exported both ways). Every other game's things file
  is the same answer for answer either way, as 0284 checks, but not byte
  for byte (each but the mansion's writes its answers in another order
  reversed); not changed here.
- Tests: tools/test_world_setup.py: the mansion's and Sam & Max's things
  files byte for byte in the opposite order (IN_ORDER), and further games
  given after the first (`also`: only their debug-level and opposite-order
  checks); AGENTS.md's launch-time line gives samnmax=game-data/samnmax-floppy.
  Run here with the mansion, Loom and Sam & Max (from a scratch root): passes;
  with the engine of before (0318's), Sam & Max's things file caught.
  Not tested on an iPhone.

- Integrated (0320 to 0328 stacked on 0319): build, the portable unit
  tests, test_startup, two full exports byte for byte the same (only the
  five games' files the series changes), the data suite (49 of 50, the
  sandbox suite's tour check then fixed as in 0321 and the sandbox suite
  run again: passed) and test_bootstrap. Not tested on an iPhone.

## Patch 0324 — Sam & Max's things carried used on each other in its box in the new engine; the golf card through the travel map, the trailer key through room 76 (samnmax export version 35)

From the coordinator's ask (0314's "not done": things carried used on each
other, the ball retriever and the black light), against the original's
scripts (read with descumm, nothing copied). Stacked on 0323.
- What the original does. Its box's script (global 60), a thing held (its
  pick up or use pointer on a cell: variable 181) tapped on another there,
  runs the other's verb 3 with the one held its first argument (variable 7
  the one tapped), else global script 63, its usual answer. The ball
  retriever (242) takes the magnet (176), the cup (135) and the hand (152),
  each setting a class of its (6, 7, 12: its picture in the box by them,
  its verb 91); the black light (63) on the toy flashlight (221) sets the
  flashlight's class 6 and uses the black light up (global script 32),
  either way round. Picking up the golf card (room 20, 210) puts a place on
  the travel map (global scripts 45 and 24: a temporary save, the map shown,
  the save loaded back); Doug (room 23) given the treat (126) plays global
  script 120, a cut-scene that shows room 76 a while and comes back, the
  trailer key (230) given.
- Before. The export recorded no answer of two carried things; the new
  engine's box let the thing held go when opened again (0269), so none could
  be played. The golf card's answers and Doug's treat were recorded as
  leaving the place, so neither was given.
- Catalog (common/scummverse_world_catalog.h): kWorldBoxUses (a game whose
  box plays one thing on another: the other's verb, the usual answer's
  script, the variables of the one held and the one tapped; Sam & Max's {3,
  63, 181, 7}), kWorldInBox (255: the `from` such an answer is filed with,
  under the one tapped where it is carried from, the one held its second);
  kWorldTemporarySaves (a game whose scripts' temporary saves its things
  export takes as saved and loaded back at once; Sam & Max's). Rows of Sam &
  Max only: no other game's export changes. samnmax 34 -> 35.
- Export (Sam & Max's part of scummverseExportThings): in each round of its
  answers of two, every thing carried so far is also one used on in its box
  (HeldOn's `box`): both carried, in its first exported place, the one held
  in 181, its box's way played (the other's verb 3, else 63); its own
  answers filed (not its usual one), what it uses up as its flags say (the
  one tapped, `firstGone`; the one held). Each run's frames also take a
  temporary save as saved and loaded back at once (kWorldTemporarySaves),
  and an answer of two plays on through a cut-scene that shows another room,
  the one played still in its place.
- New engine (engines/scummverse/sandbox.cpp): in a game of kWorldBoxUses
  the box opened from its button keeps the thing held (boxUses); a cell
  tapped with one held uses the two together (pairWith, whatever the
  pointer); pairOwn reads two carried from kWorldInBox. The verbs
  self-test's replay of records of two leaves those records to the new
  check; its let-go check's box step: opened with it still held, shut by a
  right click, let go by another.
- Results: Sam & Max's things file: answers of two 600 (was 570): 18 in its
  box (the magnet, the cup, the hand on the retriever; the black light and
  the flashlight either way; others' lines), the trailer key given by Doug,
  that key on the trailer's lock (room 17, 172: into room 20), four more of
  room 54's 515 given the pillow (its travel map), leaving or running on 0
  (was 4); answers of one 1484 (was 1482: the golf card taken by Look and
  Use). Its scenes, characters, talks file and panel, and the mansion's
  files, byte for byte as 0323's; two exports identical; the reversed order
  byte for byte the same (0323's check).
- Not done. What the box's answers set is classes of things carried (the
  retriever with the magnet, the flashlight with the black light), which no
  value kept holds yet: their later uses (the retriever at Gator Golf, the
  flashlight in room 22's local 202) and their pictures in the box by those
  classes are not played; the usual answer in the box (global 63's line) is
  not filed: the new engine's plain line. The snow globe (26's 272, made
  touchable by its hatch, 270) still unrecorded; the toy flashlight is the
  Wak-A-Rat's prize (room 18's minigame, not exported).
- Tests: the verbs self-test: a new line "Sam & Max's box" (4 of 4: the
  magnet held from the box, the box opened again with it, the retriever's
  cell tapped, its line as recorded, both kept; the black light on the
  flashlight, the black light used up, through a save and a load; the
  flashlight on the black light, the black light used up; the golf card
  taken by its use and Doug's treat giving the trailer key, as recorded);
  every other line as 0323's but Sam & Max's replays (records of two 571 of
  576, was 565 of 570; of one 1474 of 1484, the golf card's two away; its
  revealed 10 of 10), with samnmax-v34's worlds "0 of 0" and every line as
  before. tools/test_sandbox_engine.py's check, gated on samnmax-v35:
  passes; caught on the engine before, on the output changed four ways.
  tools/test_panel.cpp: the catalog's rows. test_talks, test_world,
  test_stage (ASan/UBSan) pass. Mutations caught (5 of 5): no box rows, no
  temporary save, no cut-scene shown elsewhere (the verbs line, the python
  check); the box letting the held thing go, two carried not read from
  kWorldInBox (the verbs line). Not tested on an iPhone.

- Integrated (0320 to 0328 stacked on 0319): build, the portable unit
  tests, test_startup, two full exports byte for byte the same (only the
  five games' files the series changes), the data suite (49 of 50, the
  sandbox suite's tour check then fixed as in 0321 and the sandbox suite
  run again: passed) and test_bootstrap. Not tested on an iPhone.

## Patch 0325 — Day of the Tentacle's rain in the new engine: the bucket filled at the well, the bucket of soapy water on the weather vane, global script 10 played on through room 8, Ben Franklin indoors; the lab coat and the kite traced (tentacle export version 41)

From 0322's "not done", against the original's scripts (read with
descumm, nothing copied). Stacked on 0322.
- What the original does. The lab coat (room 16, 112) is for Ben Franklin
  indoors (room 19, 130: his entry 80 hands it to global script 11), and
  he is indoors only once it rains (bit 13: room 19's entry, its local 201,
  puts him there and makes 130 touchable only then). The rain: the bucket
  (room 15, 105) used with room 14's well (97: 214 0 to 2, filled) and
  with the soap (room 17, 121: 214 2 to 3), then used on room 7's 25 with
  106 (room 15's, shown by its 107 or 108 opened) carried and 214 at 3
  (25's verb 7) starts global script 10: a cut-scene through room 8 and
  back to room 7, bits 8 (the rain) and 13.
- Before: the bucket's water was never kept (its fill a picture of the
  well's only), so the rain was never played and Ben Franklin never
  indoors.
- Now (common/scummverse_world_catalog.h): kWorldKeptValues 214 (2, 3) and
  bits 8 and 13; kWorldValueReaders' rows: the well used with the bucket
  (reading 214) and 25 used with it with 106 carried too
  (kWorldAlsoCarried); kWorldComesBacks' 10 (leaving bit 8 at 1); room 19
  arrived at with bit 13 (kWorldValueArrivals: 130 touchable, its answers
  so). No new mechanism.
- Results: the things file with the well's answers by 214 (0 fills it: 214
  at 2), 25's (at 3 with 106: the rain, 13 lines, 22 and 72 shown, bits 8
  and 13 left), room 19's arrival and 44 answers of its things so; every
  other file as 0322's but the marker (v41), every other game's byte for
  byte as 0322's; two exports identical.
- Not done (traced): the soap (room 17, 121). Its Pick up and its Use with
  the bucket are taken only while room 18's 125 is in its picture 1 (opened
  while the maid, actor 6, is not in room 18: its local 208) or the maid
  is called away (room 18's 126 pulled: its local 200, her while away,
  local 202, on her own clock); else she catches the one played (room 17's
  local 200, to room 12). Played on its own here it is her catch, so 214
  never reaches 3 in play: the rain's row is played by the export and the
  new engine, but its soapy water is had only by a value set (the tenth
  case's, below). A thing of another room in a row's `need` and a while
  away on someone's clock are not modelled. The lab coat given to Ben
  Franklin indoors: global script 11 ends in room 9 in his kite's session,
  room 9's local 203, which runs its own talk (choices 120 on, into 177),
  holds the kite's string (33) for Hoagie and takes its own verbs and
  sentences (its 204 and 205: the string, the key, 34, and the battery used
  with them; anything else ends it); the string pulled (its 201) shows the
  kite's sky (room 10, its 201 and global script 13, the lightning: 215 at
  6, the battery charged, on the ground, room 9's 35, its entry's 206).
  Not played: a place in such a session (its own verbs, its talk, its way
  through room 10) is no mechanism of the new engine's yet, and giving the
  coat without it would only lose it; the coat's Give is left as before.
- Tests: the verbs self-test line "Day of the Tentacle's things" 10 of 10
  (was 9 of 9): a tenth case where the export has the rows (tentacle-v41):
  the bucket carried; Ben Franklin not indoors; the bucket filled at the
  well (214 at 2, kept); with it soapy (214 set to 3), 25 used with it
  without 106 carried: nothing; with it: the rain (more than ten lines,
  bits 8 and 13), through a save and a load, Ben Franklin indoors in room
  19. tools/test_sandbox_engine.py's check gated on tentacle-v41 (rooms 15
  and 19 too): ten cases. test_panel (a new case: 214, bits 8 and 13, the
  two rows, 10 come back, room 19's arrival; 0319's case lets the weather
  vane's row carry 106 too), test_world, test_stage and test_talks under
  ASan/UBSan. Every other line of the verbs self-test (every game's
  export, twice identical, 1142 files) as 0322's but Day of the Tentacle's
  things (10 of 10) and two things (7259 of 7315, 56 not tried; was 7261,
  54), and The Curse of Monkey Island's held things (787 of 848, was 798:
  its files byte for byte the same; the state Day of the Tentacle's replays
  leave, as 0319 found); exit 0.
  3 mutations, each caught: 10 not come back, the weather vane's row
  without 106 (the python check: the case not run), room 19's arrival
  dropped (the tenth case: Ben Franklin not indoors).
  Not run here (coordinator's): tools/test_sandbox_engine.py whole,
  test_startup, the data suite.
  Not tested on an iPhone.

- Integrated (0320 to 0328 stacked on 0319): build, the portable unit
  tests, test_startup, two full exports byte for byte the same (only the
  five games' files the series changes), the data suite (49 of 50, the
  sandbox suite's tour check then fixed as in 0321 and the sandbox suite
  run again: passed) and test_bootstrap. Not tested on an iPhone.

## Patch 0326 — Sam & Max's box: the classes its answers give things carried kept, its usual answer filed (samnmax export version 36)

From the coordinator's ask (0324's "not done"), against the original's
scripts (read with descumm, nothing copied). Stacked on 0324.
- What the original does. The toy flashlight's verb 3 with the black light
  (room 22's 221, 63) gives the flashlight class 6 (its box picture then
  1063, its verb 91) and uses the black light up. The ball retriever's (room
  24's 242) takes the hand (152) only while the hand is without its class 6
  (cleared by Snuckey's clerk's talk, choice 1034), giving 242 class 12; the
  magnet (176) and the cup (135) only once it has class 12, giving class 6 or
  7 and handing back the other. Its box's usual answer is global script
  63's line.
- Before. These classes were set in the export's runs and lost: no value
  kept held them, so nothing could read them; the box's usual answer was not
  filed (the new engine's plain line).
- Catalog: kWorldKeptClasses for Sam & Max (221 class 6, kWorldClassValue +
  11; 242 classes 12, 6, 7, + 12 to + 14), kept values (kWorldKeptValues);
  kWorldValueReaders rows of two in its box: the black light and the
  flashlight either way, reading + 11; the magnet and the cup on the
  retriever, reading + 12 (the hand). samnmax 35 -> 36.
- Export (Sam & Max's part of scummverseExportThings): its rows of
  kWorldValueReaders of two played at each value of what they read (in its
  box where the one used on is carried from the row's place: kWorldInBox),
  what each leaves of the values kept filed with it ("SVOB", as the other
  games' exports file theirs); each one used on in the box now also files
  its usual answer (0xFFFF, read as any usual answer of two).
- New engine: nothing new is needed: pairOwn reads a row of
  kWorldValueReaders from kWorldInBox and leaves its values (valuesAfter).
- Results: Sam & Max's things file: 8 answers by a value kept (the four rows
  at 0 and 1), 22 more usual answers (its box's: 622 answers of two, was
  600); every other file of every game exported here (the mansion, Monkey
  Island, The Dig, Sam & Max's others) byte for byte as before; two exports
  identical; the reversed order byte for byte the same.
- Not done. The box pictures by class (the flashlight's 1063, the
  retriever's 1019/1020/1023/1083): the things file's icons are by object,
  one each. The later uses: the flashlight with class 6 used in room 22 is
  its black-light mode (room 22's local 202: a beam following the pointer,
  a shadow palette, three things made touchable), an interactive mode the
  new engine has no form for; the retriever's (rooms 28, 29, 35, 45) need
  the hand first, whose own class only Snuckey's clerk's talk (1034) clears,
  a choice its talks file holds only with bit 38 and the hand carried with
  class 134, never from its start: so the magnet's and the cup's rows are
  filed (their line without the hand) but none sets a class in play. The
  snow globe (26's 272): its hatch (270) is no thing of its place's scene
  (untouchable from its start), so nothing reveals it.
- Tests: the verbs self-test's "Sam & Max's box" line 5 of 5 (0324's four;
  the black light on the flashlight keeps its class, kWorldClassValue + 11 at
  1, through a save and a load; the tickets on the flashlight: its usual
  answer's line as recorded, both kept); every other line as 0324's.
  tools/test_sandbox_engine.py's check: 5 cases from samnmax-v36 (4 from
  v35): passes; 0324's engine on v36 worlds caught. tools/test_panel.cpp:
  the rows. test_talks, test_world, test_stage pass. Mutations caught (2 of
  3): the values left not filed (the verbs line), the box's usual answer not
  filed (the python check); a separate box-usual path in the new engine,
  which a mutation showed redundant, removed. Not tested on an iPhone.

- Integrated (0320 to 0328 stacked on 0319): build, the portable unit
  tests, test_startup, two full exports byte for byte the same (only the
  five games' files the series changes), the data suite (49 of 50, the
  sandbox suite's tour check then fixed as in 0321 and the sandbox suite
  run again: passed) and test_bootstrap. Not tested on an iPhone.

## Patch 0327 — The Dig's charges armed and Borden's go-ahead; the pig drawn, its hatch its own tap (dig export version 37)

Stacked on 0321. Every number was read with descumm from the user's copy;
nothing was copied.

### What was wrong
- **Room 4's pig (58).** Its game draws it as actor 14 in costume 7 while it
  is touchable. It has no image of its own, so it was touchable but never
  drawn.
- **The pig's hatch.** Its first tap only opens the hatch (58's class 7);
  only the next tap shows the inside. 0321 showed the inside at once.
- **Arming the charges.** Each placing sets a bit: Alpha on room 5's surface
  (63) sets bit 193, and Beta on room 6's surface (68) sets bit 194. The
  arming key (43) used on a charge with its bit set arms it: it gives that
  surface class 17 and starts global script 154. With both armed, 154 sets
  variable 315 at 1. None of these values was kept, and The Dig's export
  never played answers by a value kept: those were skipped for every game
  whose grid holds things. So arming was never played.
- **Borden's go-ahead.** His explosives topic (global scripts 93 and 94)
  starts the detonation, global script 153, only with 315 at 1 and Boston
  in the cockpit. So it was never played either.

### Now
**common/scummverse_world_catalog.h:**
- **kWorldActorThings:** `{8, 4, 58, 7, 160, 100, 90}`.
- **kWorldKeptClasses:** 58's class 7 (the hatch), and the class 17 of 63
  and of 68 (armed).
- **kWorldKeptValues:** those three classes, bits 193 and 194, and variable
  315 (values 1 and 2).
- **kWorldValueReaders:** five rows.
  - The hatch's tap (it reads 58's class).
  - Alpha on 63, which reads bit 193.
  - Beta on 68, which reads bit 194.
  - The arming key on 63, which reads bit 193.
  - The arming key on 68, which reads bit 194.
- **kWorldCalls** gains `needs`: values kept a call is played with, at 1. It
  also gains `sets` / `setsValue`: a variable the export puts so with them.
  - Borden's row is `{8, 79, 544, 263, 12, 93, 2}`, needing both charges'
    class 17, with 315 set at 1.
  - Miles's row needs nothing.
- **worldExportVersion:** The Dig 36 to 37.

**engines/scumm/scummverse_world_export.inc:**
- **Value readers:** a later game's value readers are now played for a game
  whose grid holds things too. The thing held is put in its variable (243)
  and the sentence is made as its answers of two make it. A thing that is
  revealed, or played from a kWorldPairPictures picture, or an inside's
  thing, is made touchable first.
  - No game whose grid holds things had rows before this patch, so the other
    games are unchanged.
  - 18 answers with a value kept are recorded. Placing a charge leaves its
    bit, the key on a charge with its bit set leaves its class 17, and the
    hatch's tap leaves its class 7.
- **Calls:** a call is played with its `needs` written and its `sets` put.
  The export checks that the call leaves `sets` one past `setsValue`
  (global script 153 sets 315 at 2); if not, it warns and
  tools/export_worlds.py fails.
  - A call with `needs` may end in a room no place. Borden's goes on in room
    10. It is recorded as made from the cockpit.
  - A call ending in another exported place would be recorded with its
    `goes`. None does.

**engines/scummverse/sandbox.cpp:**
- **The hatch:** room 4's pig shows its inside only once its own answer has
  none (its hatch open). Its first tap plays the hatch's answer, kept.
- **Calls with `needs`:** played only with each need kept at 1, and once:
  `sets` is kept at 2 after.

### Results
- **The Dig's things file:** 1067 answers (was 1065), and 18 answers by a
  value kept (was 0). The changes:
  - Borden's call is one more answer.
  - Room 6's surface has one more answer, from its picture 1.
  - The pig's flight now leaves room 4's pig in its picture 1, drawn.
- **The Dig's scenes:** `dig-4.svw` has the pig drawn: 751 of costume 7's
  760 pixels within its rectangle. Its other scenes, characters and verb
  panel are byte for byte as with 0321's binary.
- **The mansion and every other game:** byte for byte the same, exported
  with both binaries.
- **Two exports of The Dig** are identical.

### Tests
**Verbs self-test, "The Dig's things": still 5 of 5, now with 32 lines** (was
16). Its last case now also checks:
- room 4's pig drawn, its picture 1;
- the hatch opened by the pig's first tap, its class kept, the inside shown
  only at the next tap;
- both charges' bits kept from their setting;
- Borden called before arming: nothing said, nothing kept;
- each charge armed with the arming key, its class 17 kept, through a save
  and a load;
- Borden called from the cockpit: his 16 lines in turn, 315 kept at 2;
- called again: nothing.

**Other checks:**
- The new binary still passes on 0321's export.
- tools/test_sandbox_engine.py: where the export is dig-v37, it wants 28
  lines at least.
- test_panel (ASan/UBSan) checks:
  - the actor row;
  - the three kept classes, each a value kept;
  - the five reader rows (each reads a value kept, its thing, verb and
    second as named);
  - Borden's row with its needs and its variable;
  - Miles's needing none;
  - The Dig's export version 37 on.
  - 0317's catalog check now counts two calls.

### Mutations, each caught
| Mutation | Caught by |
|---|---|
| The hatch not needing its own tap | the verbs case |
| Borden's go-ahead not kept played, so played again | the verbs case |
| His call played without the charges armed | the verbs case |
| The export's value readers kept off for games that hold things (re-exported) | the verbs case: the bits not kept |
| The pig's actor row removed (re-exported) | the verbs case: not drawn |
| The call's variable not set (re-exported) | tools/export_worlds.py, on its warning |
| The version not bumped | test_panel |
| A need of Borden's row removed | test_panel |
| A reader's bit swapped | test_panel |

### What was run, and what was not
- Run with a scratch null build on exports of The Dig and the mansion, plus
  every game with both binaries.
- The Python checks were run on the verbs output, not the whole suite.
- The data suite and the sandbox suite were not run.

### Not done
- **The detonation's aftermath.** Global script 153 goes on in room 10 (no
  place), so Boston stays in the cockpit. It also takes the arming key
  (global script 19), but the key is not taken here.
- **The hatch's look.** The pig is drawn in one pose (costume 7's stand);
  the hatch open is not drawn apart.

Not tested on an iPhone.

- Integrated (0320 to 0328 stacked on 0319): build, the portable unit
  tests, test_startup, two full exports byte for byte the same (only the
  five games' files the series changes), the data suite (49 of 50, the
  sandbox suite's tour check then fixed as in 0321 and the sandbox suite
  run again: passed) and test_bootstrap. Not tested on an iPhone.

## Patch 0328 — Day of the Tentacle's soap had as its game lets it be in the new engine: room 18's bell pulled with its 125 open, the maid staying away, her soap used with the bucket; the kite's session described (tentacle export version 42)

From 0325's "not done", against the original's scripts (read with
descumm, nothing copied). Stacked on 0325.
- What the original does. The maid (actor 6, the cast's costume 86) is in
  room 17 with her things (120, and the soap, 121: untouchable, its
  picture 0). Room 18's bell (126) pulled (its local 200) calls her in:
  120 and 121 shown in room 17 and touchable, and, only while room 18's 125
  is shut, 202 starts, which walks her back after ten seconds and hides
  them again (her while away on her own clock). 125 opens only while she
  is out of room 18 (its 208). The soap's Pick up takes it only while 125
  is open (else room 17's local 200: she catches the one played, to room
  12), and its Use with the bucket picks it up first (the sentence script,
  121) and then, with 214 at 2, makes the water soapy (3), the soap used up.
  Entering room 18 again with her there shuts 125 and sends her back.
- Before (0325): the soap was never had in play; the rain's test set 214
  at 3.
- Now (common/scummverse_world_catalog.h): kWorldKeptClasses' twelfth row
  {5, 121, -32} (1: the soap out, her class cleared), kept; kWorldValueReaders'
  rows: the bell's Pull with 125 in its picture 1 (reading it: at 0 the maid
  called and staying, 120 and 121 shown touchable, the value left at 1),
  the soap's Pick up by it, and its Use with the bucket by 214 and it
  (kWorldValueAlsos); kWorldCastGones' maid while it is 1; kWorldValuesWith's
  new kind, an `also` of kWorldThingPicture and a thing: 125 open with the
  soap out, so the export's runs with it so have 125 open as a player has
  it then (checked against the bell's runs: told as named).
- The export (engines/scumm/scummverse_world_export.inc): kWorldValuesWith
  applied for a row's second value (`also`) too, and a thing's picture so;
  its check reads that picture.
- The new engine: nothing new (the rows, the kept class and the cast gone
  are the existing mechanisms).
- Results: the things file with the bell's, the soap's Pick up and its Use's
  answers by these values; every other file as 0325's but the marker
  (v42), every other game's byte for byte as 0325's; two exports identical.
- Approximations: with the soap out the maid stays out of room 17 and 120
  and 121 stay shown there until the soap is taken (the original sends her
  back once room 18 is entered again, shutting 125); the way while she is
  away on her clock (125 shut, ten seconds) is not played: the bell pulled
  so is its plain record (she comes and goes, nothing left out).
- Not done: the kite's session (room 9), described, not built. Global script
  11 (the lab coat given to Ben Franklin indoors, room 19's 130) ends in
  room 9 starting its local script 203: a session of its own, which (1)
  plays a talk (its own choices, 120 on, into 177: "Got it" goes on, the
  other has Franklin think it over, bit 76); (2) gives Hoagie the kite's
  string (33, pickupObject); (3) sets room 9's verb and sentence scripts to
  its 204 and 205, which take only the string (Push and Use: its 201), the
  key (34: Pick up gives the battery back) and the battery used with the
  key (114's Use: 215 at 5, the battery on the kite) and end the session for
  anything else (variables 157 to 159); (4) the string pulled (201) goes to
  room 10, the kite's sky, whose 201 (bit 214) starts global script 13: the
  lightning, 215 at 6 with the battery on the key, then room 9 again,
  whose entry (bit 219, its 206) lays the charged battery down (35, picked
  up: 114 carried). What it would need: a place in a session its own
  script runs (kept as that script running there, started by the answer
  that leaves the one played there, let go on leaving), arrived at so by
  the export (its script started, not its entry alone); its talk played as
  kWorldTalks plays one but begun by that script, not a verb; its own verb
  and sentence scripts answering there (a set of rows filed under the
  session, the rest ending it); and the string's way out through room 10
  and back, played on as kWorldComesBacks plays a cut-scene (it leaves
  from no cut-scene). Without the session, giving the coat would only
  lose it, so its Give is still left as its plain record.
- Tests: the verbs self-test's tenth case (Day of the Tentacle's things,
  10 of 10) now has the soap as a player has it: the bell pulled with 125
  shut, nothing left out and the maid still in room 17; 125 opened, pulled
  again: the soap out (the value at 1), through a save and a load, the
  maid gone from room 17 and the soap there; used with the bucket of water
  (214 at 3, the soap used up); then the rain as before. tools/
  test_sandbox_engine.py gates the ten cases on tentacle-v42 (rooms 17 and
  18 too). test_panel (a new case: the kept class, the three rows, the
  thing's picture with the value, the maid gone; 0322's case lets a fourth
  row of kWorldValueAlsos in), test_world, test_stage and test_talks under
  ASan/UBSan. Every other line of the verbs self-test (every game's
  export, twice identical, 1142 files) as 0325's but Day of the Tentacle's
  one thing (4161 of 4298, 137 away; was 4276, 115), its touches (88 of
  88, was 84) and goes (1 of 7, 6 not playable here: the soap's answers
  with the maid there, which take the one played to room 12 caught; was 1
  of 1); exit 0. 3 mutations, each caught: the bell's row without 125 (the
  python check: the case not run), 125's picture not set with the value
  (the tenth case: the soap not used), the maid not gone (the tenth case).
  Not run here (coordinator's): tools/test_sandbox_engine.py whole,
  test_startup, the data suite.
  Not tested on an iPhone.

- Integrated (0320 to 0328 stacked on 0319): build, the portable unit
  tests, test_startup, two full exports byte for byte the same (only the
  five games' files the series changes), the data suite (49 of 50, the
  sandbox suite's tour check then fixed as in 0321 and the sandbox suite
  run again: passed) and test_bootstrap. Not tested on an iPhone.

## Patch 0329 — The Dig after the detonation: on to the asteroid's surface, the arming key taken, the pig's hatch drawn open (dig export version 38)

Stacked on 0327 (the arming and Borden's go-ahead), on the live tree through
0328. Every number was read with descumm from the user's copy; nothing was
copied.

### What was wrong
- **After the go-ahead.** The detonation's script, global script 153:
  - takes the arming key (43), through global script 19;
  - ends in room 8, the asteroid's surface as the blast leaves it. Room 8
    is a place of the door map, but no door leads into it.
  - room 8's entry (its first time, bit 24 clear) then starts global script
    155, a cut-scene that takes Boston on into the tunnel (room 10, at its
    object 82).

  The new engine left Boston in the cockpit with the key still carried.
- **The hatch.** Room 4's pig is drawn in animation 7 shut and 8 with its
  hatch open (its class 7). Only one picture was drawn.

### Now
**common/scummverse_world_catalog.h:**
- **kWorldCalls** gains `takes`, a thing carried the call takes. The export
  checks it is let go. Borden's row takes 43.
- **kWorldStoryPlaces** gains `{8, 8, 2}`: the surface, reached from the
  cockpit by the go-ahead.
- **kWorldActorThings** gains `anim`, `openAnim` and `openClass`. The pig is
  `{8, 4, 58, 7, 160, 100, 90, 7, 8, 7}`; every other row is 0 0 0, as
  before.
- **worldExportVersion:** The Dig 37 to 38.

**engines/scumm/scummverse_world_export.inc:**
- **Calls going on:** a call that ends in a room no place now goes to the
  last exported place it passed through, where the one played stood there.
  It is filed with its `goes` (kScummverseGoes). The go-ahead goes to room 8
  at 128, 182, as room 8's entry puts Boston.
- **Calls taking things:** a call's `takes` is checked; if it is not let go,
  the export warns and tools/export_worlds.py fails.
- **The pig's open picture:** an actor thing with `anim` is drawn in it.
  With `openAnim`, its picture 2 is drawn in that animation. The pig's
  answers file it in picture 2 while it has `openClass`. So the hatch's
  answer leaves the pig in picture 2, and its scene `dig-4.svw` has three
  pictures of it.

**engines/scummverse/sandbox.cpp:**
- **Calls:** a call lets go of what it takes. One that goes is played as an
  answer that goes: Boston is there once its lines are said.
- **The goes self-test** leaves out screens' calls; digThingsPlayed plays
  them.

### Room 10 and the rest of the asteroid
**Room 10 is not exported, not even as a story scene.** It is taller than
the screen (it scrolls up and down), and the export takes only rooms no
taller than the screen ("unsupported room size"). Exporting it would need
tall rooms in the scene format, the stage and the camera, which is beyond
this patch. Its other ways out depend on it too:
- the dark tunnel (83) into the core, room 9;
- the surface's crack (room 8, 77) back into the tunnel.

So the story stops on the surface. Room 8's own answers are its export's,
as any place's. Its crack leads into room 10, which is not exported, so
that answer is not recorded. 0329's door map is unchanged.

### Results
- **The Dig's things file:** Borden's go-ahead now records a `goes` to room
  8. The pig's hatch answer leaves it in picture 2.
- **The Dig's scenes:** `dig-4.svw` has the pig's open picture. Its other
  scenes, characters and verb panel are byte for byte as with 0328's binary.
- **Two exports of The Dig** are identical.
- **Every other game:** every game but The Dig was exported with both
  binaries (0328's and this patch's): byte for byte the same.

### Tests
**Verbs self-test, "The Dig's things": 5 of 5.** Its last case now also
checks:
- the hatch drawn open: picture 2, which differs from picture 1;
- the arming key taken by the go-ahead;
- the one played on the surface (room 8) where its record leaves them, not
  hidden, through a save and a load;
- Borden called again from the cockpit: nothing.

Where its export is 0329's (the go-ahead's record goes on), the open
picture is required. The new binary on 0328's export plays as before.

**test_panel** (ASan/UBSan) checks:
- the pig's animations and its hatch's kept class;
- that every other actor thing has none;
- that the go-ahead takes 43 and Miles's call nothing;
- the surface as a story place: in the door map, no door into it;
- The Dig's export version 38 on.

test_world (-Werror) passes.

### Mutations
Each caught on the work3 stack before the rebase: the key not let go, the
call not going on (the verbs case). The export's open picture, the passed
place and the taking check were not re-run after the rebase.

### What was run, and what was not
- Run with a scratch null build of the live tree through 0328, with this
  patch, on exports of The Dig and the mansion, and on every game with both
  binaries.
- The data suite and the sandbox suite were not run.

Not tested on an iPhone.
- Integrated (on 0328): build, the portable unit tests, test_startup, two
  full exports byte for byte the same (only The Dig's files changed), the
  data suite (50 of 50) and test_bootstrap. Not tested on an iPhone.

## Patch 0330 — Monkey Island 2's voodoo doll made as a player makes it in the new engine: the voodoo lady's talk begun as the one played walks in, Largo's four things given her, the bra by Mad Marty's talk with the ticket carried, Largo's business kept (monkey2 export version 42)

From 0320's "not done", against the original's scripts (read with descumm,
nothing copied).
- What the original does. The voodoo lady's place (room 21): its entry
  starts its local script 204, which waits for the one played past x 210,
  then (a cut-scene: the camera let go to 296, waited on as it moves) begins
  her talk, local 205 (or 207 once the juju bag is given, bit 259). Her talk
  reads her first visit (bit 62), her questions' bits (101 to 108), the
  doll's recipe told (107: choice 121 the first time), the doll made (509)
  and what is carried: with 107, choice 121 asks for Largo's four things
  carried (his toupee, room 13, 112; his spit on paper, room 9, 74; his
  grandfather's bone, room 17, 179; his bra, room 14, 128), each given in
  turn (bits 63 to 66, Var 517 counting them; the toupee, bone and bra used
  up, the spit's paper renamed), the fourth making the doll (a cut-scene:
  117 and 118 given, 509). Mad Marty's talk (room 14, local 204) offers the
  bra's choices under 124 only with the laundry claim ticket (111) carried:
  121 plays 203, the bra given. The bartender's talk (room 9, local 202)
  offers Largo's business only while bit 72 is clear; global script 70 sets
  it.
- New engine, before. The voodoo lady had no talk (a talk begun by
  arriving waited on a walk and a camera the export never moved), so the
  doll could never be made, nor Part I ended; Mad Marty's talk was always
  begun as with nothing carried (the bra only by giving the ticket); bit 72
  was not kept, so the business, and the spit, came again each time.
- Now (catalog, export). kWorldCarriedValues: a value a talk reads that is
  things carried (kWorldCarriedValue + its row: 1 while every one of them
  is carried), played by the export with them carried and without, as by
  any value it reads; the new engine begins the talk by what is carried.
  kWorldArrivalSpots: an arrival's talk that its place's script begins only
  once the one played walks in: the export puts them at the row's spot, the
  camera following, its position read each frame as the game's own loop
  sets it (VAR_CAMERA_POS_X, which the export's frames never set: the
  cut-scene waited on it for good); the new engine begins it on arriving.
  Talks::kMostMenus 1024, was 256 (her talk's sixteen ways of beginning by
  62, 107, the four carried and 509: 462 menus; a file of before read as
  before). Monkey Island 2's rows: her talk (room 21, an arrival's, by 62,
  107, the four, 509, giving the doll), its spot (212, 112); Mad Marty's
  talk by the ticket carried too; the bartender's by 72 too; bits 72, 62,
  107, 509 and 63 to 66 kept.
- Results: Monkey Island 2's talks file 7 talks, 582 menus, 1731 choices,
  4638 runs, 418228 bytes (was 6, 69, 193, 908, 50813: her talk's 462 menus,
  the bartender's 64 by four values, Mad Marty's 22 by two); "SVQ4" as
  0320's; its things file: the doll and the recipe's paper carried in its
  answers of two (9125 records of two things, was 8377; 746 of them not
  tried by the verbs check, the doll having no picture to carry); its
  scenes and characters byte for byte as before; every other file of every
  game byte for byte as the live tree through 0329 exports them (1131 files;
  Monkey Island's, Sam & Max's and Day of the Tentacle's talks files the
  same); two full exports identical. (Rebased onto 0321 to 0329, the live tree: its things
  carried numbered from 0x6800, kWorldCarriedValue, apart from 0319's
  kWorldAlsoCarried, 0x6000; no kept class of its own.)
- Not done: the things given in part on one visit and the rest on another
  (a talk begun by the four carried only all together; with some given
  already her talk begins as with none carried), and the spit's paper's new
  name; the juju bag and her other talk (207), the ashes and Ash-2-Life;
  the doll's own uses (Part I's end) not traced; Largo's laundry cut-scene
  (205) still not shown; her talk begun at once on arriving (not after the
  walk in) and her place's own scripts' camera not played. Not tested on an
  iPhone.
- Tests: the verbs self-test line "Monkey Island 2's Largo's things" (6 of
  6, was 4 of 4; 25 choices tapped, 6 kept): the business asked about,
  then, talked to again, none of it (72 kept); the bra by Mad Marty's talk
  with the ticket carried (124, then 121 and 122 among its choices, 121:
  the bra carried, the ticket used up), through a save and a load; the
  voodoo doll: her place arrived at by its door from the swamp (room 20)
  with the four carried, her talk begun, its first visit (62); 124, 122
  twice, the recipe (121: 107), the four given in turn (each taken, the
  spit kept), the doll carried and 509, through a save and a load; arrived
  at again, her talk. tools/test_sandbox_engine.py's check gated on
  monkey2-v42 (six cases, 25 choices), run on the verbs output and changed
  five ways: each caught. Every other verbs line as with 0320's worlds but
  Monkey Island 2's two things' count (above) and given through (112 and 51,
  was 110 and 50); test_talks (ASan/UBSan, TSan: the catalog's things
  carried and arrival spots, its rows), test_panel and test_startup (36 of
  36), on the rebased tree too. 6 mutations caught (before the rebase): things carried not read by a talk's beginning
  (the verbs line), the place not walked into, things carried not set by
  the export, the camera's place not read each frame, menus at most 256
  (each by tools/export_worlds.py), the bartender not by 72 (the verbs
  line). Not run: tools/test_sandbox_engine.py and the data suite. Not
  tested on an iPhone.
- Numbering: renumbered 0330 at landing (its comments "From 0330"); the
  live tree's 0329 is The Dig's go-ahead.
- Integrated (0330 to 0333 stacked on 0329): build, the portable unit
  tests, test_startup, two full exports byte for byte the same, the data
  suite (50 of 50) and test_bootstrap. Not tested on an iPhone.

## Patch 0331 — a script session in the new engine, and Day of the Tentacle's kite in it: the lab coat given to Ben Franklin, the battery on the kite's key, the string pulled, the lightning, the battery charged (tentacle export version 43)

From 0328's "not done", against the original's scripts (read with
descumm, nothing copied). On the live tree as committed through 0328
(0322 the battery, 0325 the rain, 0328 the soap, its kept class at +18).
- What the original does. The lab coat (112) given to Ben Franklin indoors
  (room 19's 130, his entry 80) starts global script 11: a cut-scene that
  ends in room 9, the coat used up, its string (33) picked up for Hoagie
  and room 9's local script 203 started. 203 is a session: it sets the
  verb and sentence scripts to its 204 and 205, which take only the
  string pushed (its 201), the key (34) picked up or pushed, and the
  battery (114) used with the key (114's own Use: 215 at 5, the battery
  used up, 34's class 21); anything else ends it (variables 157 to 159).
  Its clock (its local 202) has Franklin call for the string after five
  seconds (157 at 1), then three more times, then Hoagie lets it go (a
  cut-scene, then a talk to try again). The string pushed once he has
  called (201) goes, outside any cut-scene, to the kite's sky (room 10),
  whose 201 (bit 214) starts global script 13, the lightning: 215 5 to 6,
  bit 219, back to room 9, whose entry (206, bit 219) lays the battery
  down charged on the ground (35: picture 1, touchable) when the battery
  was on the key (its class 21); 35 picked up gives the battery back.
- Before: the coat's Give was left unrecorded (giving it would only lose
  it), and none of this was played.
- Now, a general script session (common/scummverse_world_catalog.h):
  - kWorldSessions {game, room, script, verbs, clock, late, lateVar,
    lateValue}: a place one of its local scripts holds the one played in,
    kept as kWorldSessionValue and the row's index, 1 while on. The export
    reads it as that script running there with its verb script, writes it
    by starting it there (or stopping it), arrives in it so (arriveOnce:
    started once arrived), leaves the session's clock to its own waits in
    the runs played in it (an answer's frames otherwise pass every wait at
    once), and plays the verbs on its `late` thing with its clock run out
    (157 at 1, as a player who waits for Franklin's call has it). The new
    engine keeps it while the one played stays there; any verb there (of
    one thing, of two, or on a thing carried) that no row of
    kWorldValueReaders reading it answers ends it (sessionVerb), and so does
    leaving the place.
  - kWorldComesBacks gains `to` (a cut-scene that ends in another room
    exported, played on until it settles there or a session of that room
    is on there, then as an answer that goes there: global script 11 to
    room 9) and `via` (with no script: a run that leaves the place for that
    room outside a cut-scene, played on until it settles back: the string,
    through room 10).
  - kWorldValueClasses' check now also against the value readers' runs (it
    was only the holders'): 34's class 21 with 215 at 5.
  - Rows: the coat given to 130 (reading bit 13); in the session (reading
    215, also the session: kWorldValueAlsos) the battery used with the key,
    the key picked up and pushed, the string pushed carried
    (kWorldCarriedNeed); kWorldValueArrivals' room 9 in the session (33 and
    34 touchable); kWorldValueClasses' key class; kWorldLateCarried the
    coat, the battery and the string; kept the session.
- The export (engines/scumm/scummverse_world_export.inc) as above; the
  talks export reads a session as the things export does (its state of
  every value kept read one with readVar before, and stopped there).
- The new engine (engines/scummverse/sandbox.cpp): sessionVerb (act,
  pairUp, useItem), the session let go on entering another place of its
  game, and a later game's answer of two by a value kept that takes the
  one played elsewhere followed (pairOwn: answerGoes, as one thing's).
- Results: Day of the Tentacle's things file with the coat's answer (at 1:
  to room 9, 16 lines, the string given, bit 13 and the session left), the
  session's rows (the string pushed at 215 5: 16 lines, 35 shown
  touchable, 215 at 6, the session over) and room 9's arrival in it; its
  talks file byte for byte as 0328's; every other file as 0328's but the
  marker (v43); every other game's byte for byte as 0328's; two exports
  identical (the live tree's 0328 exported the same way the base). The verbs self-test over every game as 0328's but Day of
  the Tentacle's: one thing 4161 of 4314 (was of 4298: the new rows that
  ask the session or the coat's way, played in the eleventh case), two
  things 7409 of 7480 (was 7259 of 7315); 0 failed.
- Not done: the session's clock in the new engine (no clock runs there:
  the string pushed always finds Franklin calling, and he never gives up,
  so the cut-scene of the kite let go and the talk to try again, which the
  original plays after it, are never reached; the export leaves them
  unplayed too). Of the five parts asked for, a talk begun by a script is
  therefore not built: none is on this way. A verb on a carried thing with
  a second (Use, Give) ends the session only when given (pairUp).
- Tests: the verbs self-test's "Day of the Tentacle's things" 11 of 11 (was
  10 of 10): an eleventh case where the export has the rows
  (tentacle-v43): Ben Franklin indoors and the battery carried (the
  values the ninth and tenth cases' ways leave); the coat given to him
  (used up, room 9, the session on, bit 13 clear, the string carried);
  room 9's 31 looked at ends it; leaving room 9 ends it; given again, the
  battery used with the key (used up, 215 at 5, still on), through a save
  and a load; the string pushed: 215 at 6, the session over, the charged
  battery shown on the ground (35); picked up (the battery carried);
  through a save and a load, not on again on coming back.
  tools/test_sandbox_engine.py gates eleven cases on tentacle-v43 (room 9
  too). test_panel (a new case: sessions, their rows, arrival, the coat's
  `to`, the string's `via`, the key's class; 0319's case reads `to` and
  `via` rows, 0307's counts Fate of Atlantis's carried rows alone),
  test_world (a value's class row in a game with no holders: its value
  readers alone), test_stage and test_talks under ASan/UBSan: all pass.
  Mutations, each caught: a verb outside the session not ending it, leaving
  not ending it (both by the self-test); in the export the session's clock
  not kept, `via` not followed (the rows gone: the Python gate's eleven
  cases), the key's class row dropped, `to` not settled on the session.
  Not run here (coordinator's): tools/test_sandbox_engine.py whole,
  test_startup, the data suite.
  Stacked on the live tree through 0329 and 0330 (Monkey Island 2's
  doll): the version comments joined by hand, and its talks export's
  keptRead/keptWrite beside 0330's things carried.
  Not tested on an iPhone.
- Integrated (0330 to 0333 stacked on 0329): build, the portable unit
  tests, test_startup, two full exports byte for byte the same, the data
  suite (50 of 50) and test_bootstrap. Not tested on an iPhone.

## Patch 0332 — a script session's clock and its own talk in the new engine: Day of the Tentacle's kite let go, Franklin's talk and his offer to try again; the battery charged plugged into the Chron-o-John (tentacle export version 44)

From 0331's "not done", against the original's scripts (read with
descumm, nothing copied). Stacked on 0331 (the kite), on the live tree
through 0330.
- What the original does. In the kite's session (room 9, local 203) the
  clock (local 202) has Franklin call for the string after five seconds
  (157 at 1), then three more times five seconds apart, then lets the
  kite go (159). A verb the session's verb or sentence script (204, 205)
  does not take sets 158 and 159 at once, and so does the string pushed,
  or the key (34) pushed (its own script pushes the string), before his
  first call (201). Then 203's cut-scene has the string let go, sets bit
  339 and enters room 9 again; the entry (its global entry script 93
  clears 157 to 176 first) starts 203 again, which, the first time (bit
  216), has Franklin ask what part of his word Hoagie did not understand,
  a menu of three; then his talk: try again (the string picked up again,
  the session from its start) or think about it (bit 76: Hoagie walks
  off). Room 9 entered with bit 76 (and the rain's bit 8) starts local
  207, which waits for the camera past 216, then Franklin's offer: try
  again (as above) or not (Hoagie walks off again, 207 again).
  The battery charged (215 at 6) used with the Chron-o-John's socket
  (room 11, 64, which passes it to 50; global 9) plugs it in: bit 9, the
  battery used up, the generator (66) running.
- Before (0331): no clock ran; a verb the session does not take ended it
  quietly; the key pushed was played with the clock not run out (the kite
  let go, the session over, nothing more); the battery charged had no use.
- Now (common/scummverse_world_catalog.h):
  - kWorldSessionClocks {game, session, late, over, waited, overVar}: a
    session's clock, `late` ticks until its `late` thing's verbs are taken,
    `over` until it runs out; its end in its scripts' own talk, kWorldTalks'
    row whose object is the session's value (Walk). The kite: 5 and 20
    seconds, 158, 159; its talk reads bit 216.
  - kWorldSessionLates: further verbs taken only once `late` is past (the
    key pushed).
  - kWorldTalkBegins {game, room, object, var, value, x, y}: a talk its
    place's script begins only with a value so, once the one played is at
    a spot: Franklin's offer, room 9's arrival talk reading bit 76, with bit
    8, at 420, 120; kWorldTalksElsewhere's row for its least (1).
  - Kept: bits 216, 76 and 9. kWorldValueReaders: room 11's 64 used with
    the battery, reading 215.
- The export (engines/scumm/scummverse_world_export.inc):
  - Talks: a talk begun with kWorldTalkBegins' value written and the one
    played put at its spot (the camera on them, its variable as its game's
    loop sets it); a session's own talk begun in the session (its script
    started, its `late` thing carried, `lateVar`, `waited` and `overVar` at
    1, as a verb not taken ends it); either over once the place's session
    is on again after being off (at once: its clock's waits its own).
  - Things: kWorldSessionLates' verbs played with the clock run out; an
    arrival talk with a row of kWorldTalkBegins counted as begun (an
    answer's run into its place) only with its value so and the value it
    reads set.
- The new engine (engines/scummverse/sandbox.cpp): sessionStep counts the
  clock while the one played is in the session there and nothing is under
  way (a talk, a line, a way, a close-up, a verb walking); run out,
  sessionEnd: the session off, its talk begun (its opening takes the
  string). A verb not taken, or a late verb before `late`, ends it so
  (sessionVerb, the verb not played); a session without a clock as
  before. arrivalTalk begins a talk of kWorldTalkBegins only with its
  value so.
- Results: Day of the Tentacle's talks file with two more talks: the
  session's (three menus: its first time's, then try again or think about it;
  try again leaves the session on and gives the string, thinking leaves
  bit 76) and the offer (try again so, or not and offered again); its things file: the key
  pushed in the session now the kite flown (at 215 5 the battery charged,
  as the string's), room 11's 64 at 6 (the battery used up, bit 9, 66 in
  its picture 3), the generator's own answers there; nothing else
  changed (its talks file's salesman's talk byte for byte as before). Every other game's files byte for byte as 0331's; two exports
  identical. The verbs self-test over every game as 0331's but Day of
  the Tentacle's: one thing 4161 of 4322 (was of 4314: the generator's
  eight, untouchable but there), two things 7407 of 7480 (was 7409: two
  more not tried); 0 failed.
- Not done:
  - Franklin's calls while the clock runs are not said, and Hoagie's
    "let go" line before the talk: no answer or talk holds them (the export
    begins the talk as a verb not taken ends the session; the original's
    entry script makes the two ways one talk).
  - Clicks on the floor during the session do not end it (its verb script
    ends it on any click but the string and the key); leaving the place
    ends it quietly (the original lets no one leave). A save and a load
    restart the clock.
  - The offer begins on entering room 9 again, not once Hoagie walks near
    the kite.
  - Next dead ends: with the battery plugged in (bit 9) the Chron-o-John
    waits for the contract (216's row of global 9, bit 10) and the other
    kids' parts (bit 40, global 30): not played.
- Tests: the verbs self-test's "Day of the Tentacle's things" 11 of 11, its
  eleventh case grown where the export has the talks (tentacle-v44): 31
  looked at ends the session in Franklin's talk (the string let go), two
  menus the first time, try again (on, the string carried); the clock run
  out (20 seconds of ticks) ends it so, one menu, think about it (bit 76,
  off, no string); room 9 entered again: no offer without bit 8, then the
  offer, try again (on, the string carried); the string pushed before his
  call, and the key, each its talk and try again; then, after the call, the
  battery and the string as before; then the battery charged plugged into
  room 11's 64 (used up, bit 9, 66 in its picture 3), through a save and a
  load. It now counts "talks of a session played" (5);
  tools/test_sandbox_engine.py fails fewer than five where the export is
  v44 with its talks file. test_panel (a new case: the clock, its talk,
  kWorldTalkBegins; 0319's case leaves room 9's talks to it), test_world,
  test_stage and test_talks under ASan/UBSan: all pass. Mutations, each
  caught: no clock run out, no early verb, a verb not taken ending it
  quietly, the offer begun without bit 8 (all by the self-test); in the
  export no hand back to the session, no spot, no kWorldSessionLates (the
  key's flight case), no kWorldTalkBegins value written (the talks file
  then not whole: the Python gate).
  Not run here (coordinator's): tools/test_sandbox_engine.py whole,
  test_startup, the data suite.
  Not tested on an iPhone.
- Integrated (0330 to 0333 stacked on 0329): build, the portable unit
  tests, test_startup, two full exports byte for byte the same, the data
  suite (50 of 50) and test_bootstrap. Not tested on an iPhone.

## Patch 0333 — the Last Crusade's Venice library and catacombs as a player plays them in the new engine: the metal post taken with its cordon, a slab broken open with it and the diary into the pit or the catacombs, the post back once out of the pit; the whip given by the piazza, the catacombs' plug hooked and pulled out with it (indy3 export version 33)

A survey after 0305 of the college, Henry's house and Venice (its library,
its catacombs) against the original's scripts (read with descumm, nothing
copied), for the steps a player needs that the new engine could not play.
- What the original does. Its start (global script 119) chooses at random
  the reading room (179 to 183, the instances of room 18) where the metal
  post (272) stands behind a red cordon (270; variable 120), the one under
  whose floor the catacombs lie (121) and which of its nine slabs (253 to
  261) is over them (122). The room's entry lets the post and the cordon be
  touched there alone. The post picked up (local script 200): the cordon
  taken off first, both carried. A slab used with the post (local 204):
  without the diary (68) carried, the one played's line; with it the slab
  broken open (201), the guard's alarm, and the one played drops into the
  catacombs (room 50, at 668) under that one slab, else into the pit under
  it (19, at 278), the post let go. The pit's hole overhead (global script
  53): the guard's capture, back up into the reading room and out onto the
  piazza (room 15), the post put back in its reading room; the third time,
  the game's end (script 83). Out of the catacombs: room 53's lid (681)
  opens the manhole (679, and the piazza's 179). The whip (202): Venice's
  piazza's entry picks it up for Indy while it lies there (by its owner; no
  value tells); its Use hands on to a thing of class 18 (the castle's brick,
  room 13, 164; the catacombs' wooden plug, room 61, 749; the Grail, room
  93), else the one played's line. The plug: the old pirate's hook (room 52,
  676) used with it is screwed in (its class 6, the hook gone, the plug
  named the hook's); the whip used with it then pulls it out and lets the
  water out (751, global script 51; the plug untouchable).
- New engine, before. The things export listed the places' things with
  the one played still in room 73, where the start leaves Indy: an entry
  that plays a cut-scene ends it with global script 23, whose camera
  follows him there, so twelve places (Henry's house among them, and all
  five reading rooms) were listed as drawn without their entry, and the
  post and the cordon were untouchable everywhere: never touched, never
  carried. Each slab was a door into the pit, which no door leaves; no way
  led into the catacombs (the piazza's manhole opens only from below, and
  room 53's lid lies inside them). The whip was never carried (a row of
  kWorldStartThings is refused for a v3 game, its code not found there), so
  none of its uses could be played; the hook screwed into the plug was
  forgotten.
- Now. kWorldEntriesWithPlayed (the Last Crusade alone): listing its things
  the export puts the one played in the place before its entry runs, as a
  door leaves them (the rest put back before each run); the export's start
  (its seed) has the post in 182 and the catacombs under 180's slab 260.
  The slabs are no doors (tools/world_maps.py's NOT_DOORS; the door map's 45
  links taken out by hand, the analysis under build/foreign being gone: 340
  doors to 295); each is a row of kWorldValueReaders of two, with the post
  while the diary is carried (kWorldAlsoCarried, 0319's), reading no value;
  its run going there is filed with its things file's "goes" (0297's), and
  pairOwn plays a later game's answer of two by such a row that goes (the
  one played there once its lines are said, as an answer of one thing's);
  any other answer of two as before (Sam & Max's four of two that go, filed
  by no row, still not). The pit is a place only an answer reaches
  (kWorldAnswerPlaces; world_maps.py's ANSWER_PLACES keeps it): the new
  engine's arrow leads back into the reading room, and leaving by it shows
  the post lying in 182 again (its `back`, as the capture puts it back) so
  that another slab can be tried. A row of kWorldStartThings whose `entry`
  is kWorldEntryOwned is given by its place's entry by its owner: the export
  arrives there from its game put back and checks it given (else told,
  tools/export_worlds.py fails), carries it in its answers of two from that
  room and names it; the new engine gives it on entering that place the
  first time (0314's). The whip so, from the piazza. The plug's class 6
  kept (kWorldKeptClasses' row of 749), read by five rows (the hook and the
  whip used with it, its Look, Pick up and Pull).
- Results: the Last Crusade's things file: 13450 answers (was 10185):
  answers of one 6663 (was 5999: the slabs' as things, the post's and the
  cordon's; four windows of the castle's rooms 153 and 154 and room 13's
  163, as their entries leave them, not now; 13's 165 now), of two 6331
  (was 3865; 32 things carried, was 29: the post, the cordon, the whip),
  145 by a value kept (was 35: 90 of the slabs, 20 of the plug); its
  scenes, characters and panel byte for byte as before; every other file of
  every game (1012, the mansion's and Zak's included) byte for byte as the
  base's own export; two exports identical. The new engine's "all" check:
  528 things shown other than its scenes draw them (was 539: the twelve
  places' things now as their entries leave them); doors 1875 tried (was
  1920: the 45 slabs), 88 with no way on (was 133), 14 inside something
  opened first (was 8); the tour's 770 stops as before (19 gone through
  from as near as the walk boxes allow, was 20).
- Not played (dead ends left, by number): the guard's capture itself (back
  on the piazza, the third time the end; the cordon's line said again when
  the post is taken again); the pit's own line on landing; the catacombs'
  water level (variable 118, set by the plug pulled out and room 61 left),
  which room 47's 638 reads (into 56 at 709 once down, else 55) and room
  61's 758 (across to 91 only while up): doors here as before; the castle's
  brick (room 13, 164) with the whip from its picture 1 (set in the castle
  room 155's 338: its swing leaves in a cut-scene, not recorded); the
  library's own clues (the stained-glass window's line with the diary
  carried, 250; the Roman numerals); the bottle's water and the torch
  (0305's); the castle guards' talks; the Grail (room 93, no place). The
  right slab and the post's room are the export's start's (its seed); the
  catalog's `backRoom` (182) is checked by the "verbs" check, not by the
  export.
- Tests: the "verbs" self-test's "the Last Crusade's things" 4 of 4 (was 2
  of 2), 4 kept through saves and loads: the post taken with its cordon in
  182; a slab no door; used with the post without the diary, its line, still
  there; the diary taken at Indy's office, through a save and a load; 180's
  slab 253 into the pit, the post let go, the arrow back into 180, the post
  back in 182, taken again; 180's 260 into the catacombs, the post let go,
  through a save and a load; the whip not carried before the piazza, given
  by its entry once (not again on coming back); used with the plug as it
  starts, their line; the hook taken and screwed in (kept, used up), through
  a save and a load, looked at, the hook's line; the whip pulling it out
  (untouchable, nothing said), through a save and a load. Its records of
  two 6672 of 6769 (97 not tried; was 4099 of 4168, 69), of one 5867 of 6681
  (was 5203 of 6017); every other verbs line as before but, as the random
  draws before them go, The Curse's records of two (791 of 848, was 787),
  Monkey Island's fights (23, 9 won; was 50, 31), the given-away count (176,
  was 174) and the goes count (1 of 8, was 1 of 7).
  tools/test_sandbox_engine.py's check gated on indy3-v33 (two cases more:
  rooms 182, 180, 2, 19 and 50; rooms 15, 16, 52 and 61); passes on the
  base's own output (2 of 2). The "all", "doors" and "tour" self-tests pass
  (numbers above). test_panel (a new case: the slabs' 45 rows, no doors,
  the pit an answer's place with its post back, the whip's row by its
  owner, the plug's class and its five rows, kWorldEntriesWithPlayed its
  game's alone, the version; three existing counts updated; ASan/UBSan),
  test_world (the pit reached as an answer's place, no door in or out, no
  slab a door) and test_stage (ASan/UBSan). 16 mutations caught: 6 of the
  catalog's by test_panel (a slab row dropped, a slab row without the diary,
  kWorldEntriesWithPlayed emptied, the whip's row from the start, the
  plug's class another, the post not put back), 2 by test_world (the pit's
  reach dropped, a slab a door again); 4 through the export and the "verbs"
  check (the whip not checked given, kWorldEntriesWithPlayed emptied, the
  whip's row from the start, a slab row dropped: a case not counted, caught
  by the python gate; two of them also told by the export), 4 of the new
  engine's and its door map through the "verbs" check (pairOwn's way off,
  the post not put back by the way back, a slab a door again, the row's
  `back` none); the python check run on the verbs output changed seven ways
  (one failed, a case fewer, cases fewer in all, one kept fewer, one played
  fewer, no line, the records of two not tried) caught each, and passes it
  as it is. Built and checked on the tree through 0328 (the base copy);
  engine-on-live.patch is the same change rebased by hand onto the live tree
  with 0329 applied (two hunks of the catalog: the version's comment, and
  kWorldStoryPlaces' line, which 0329 extends). Not run: the data suite,
  test_startup, test_world_setup, the keep and resume self-tests. Not tested
  on an iPhone.
- Integrated (0330 to 0333 stacked on 0329): build, the portable unit
  tests, test_startup, two full exports byte for byte the same, the data
  suite (50 of 50) and test_bootstrap. Not tested on an iPhone.

## Patch 0334 — Loom's sanctuary as the Elders hold it, its egg heard and hatched, and drafts written into the book as they are heard, in the new engine (loom export version 29)

From 0312's and 0271's "not done" and a survey of Loom Island and what lies
past the waterspout, against the original's scripts (read with descumm,
nothing copied). Stacked on 0333 (stack4: 0334 to 0342 on the live tree through 0333).
- What the original does. At its start the sanctuary's entrance (room 8,
  255) is touchable and its own door (254) is not. A tap on 255 (its verb
  56) plays the Elders' meeting (global script 46, a cut-scene a player can
  skip): 255 untouchable, 254 touchable, the egg (room 9, 270) and the
  Elder's distaff (271) touchable in the sanctuary, Bobbin left there at
  160, 132. The sanctuary's entry with 270 touchable puts actor 9 in costume
  50 at the egg (its local script 203). The egg tapped twice (verb 54) plays
  the notes of Opening and says a line (local scripts 200 and 213); Opening
  spun on it (verb 58, global script 47) hatches Hetchel, her talk shown in
  rooms 81, 9 and 8 (skippable), back in the sanctuary with 270 untouchable.
  Its draft table (room 1's local script 211) knows Opening and
  Transcendence at the start; global script 25 writes a draft into the
  book of patterns (its first variable's 0x2000) as a player hears it in
  Practice, the level the distaff's export chooses: the spinning wheel
  (room 62, 810 and 811: Straw into Gold), the dye pot (room 6, 205:
  Dyeing), the waterspout (room 13, 325: Twisting), room 20's 386
  (Sharpening) and room 31's 523 (Reflection), each tapped twice. Its own
  matcher (global script 22) spins any draft whose notes are played, heard
  or not.
- What was wrong. 255 was a door straight into the sanctuary: the meeting
  never played, the egg was never there (no answer of it was exported at
  all), and no draft was ever heard.
- Now, in the catalog and the export:
  - kWorldKeptClasses' twenty-first row {2, 270, -24} (kWorldClassValue +
    20: 0333's Last Crusade plug is the twentieth): the egg there (its class
    24 cleared), kept. kWorldValueReaders' row of 255's tap reads it: the
    meeting, skipped as a player may skip it, goes to the sanctuary at 160,
    132, leaves the egg's value at 1, 255 untouchable and 254 touchable. 255
    has no name: a thing all the same where its tap is such a row
    (worldValueTap), and no door of its map (tools/world_maps.py's
    NOT_DOORS; engine/common/scummverse_world_maps.inc edited by hand to
    match, Loom's links 94 to 93, as build/foreign/ is gone).
  - kWorldValueArrivals' row of the sanctuary with the egg there;
    kWorldActorThings' egg (costume 50 at 140, 134; 0329's anim, openAnim
    and openClass 0). The arrival's things' runs: a draft spun on one that
    leaves in a cut-scene is skipped and played on until it settles back in
    the place, as one that stays (as 0312's answers with a value kept are);
    Loom's arrival answers file the values kept they leave changed (the egg
    hatched: its value 0), and the new engine applies what an arrival
    answer leaves.
  - kWorldDraftHeard (0x5900 and the draft's index; 0331's sessions have
    0x5800): a value kept, read and written by the export as the draft's
    0x2000; rows for Straw into Gold, Dyeing, Twisting, Sharpening and
    Reflection, each read by a second tap of the thing that teaches it (six
    rows). The distaff's export tells any of them its game's start knows.
- In the new engine (engines/scummverse/sandbox.cpp): every draft spins
  when its notes are played, heard or not, as its game's matcher spins it;
  heard, it is in the book and its notes are told ("Heard: Dyeing," and its
  letters, as Practice shows them). Loom's taps choose a thing whose tap is
  a value reader's before a door under it (the sanctuary over 254, until the
  meeting makes it untouchable); 254 then leads in, to the egg still there.
- Results: Loom's things file 3535 plain answers as before; 40 answers with
  a value kept (was 12), 2 places arrived at with one (was 1), 31 answers of
  their things (was 2); loom-9.svw changed (the egg's picture 1). Every
  other file of every game byte for byte as 0333's export (stack3's tree
  built here: 1131 files in all, Zak's apart as tools/export_worlds.py
  does); two Loom exports' logs identical.
- Tests: the verbs self-test's new loomEldersPlayed, 3 of 3: the sanctuary
  tapped over its door chooses it, the meeting ends in the sanctuary with
  the egg drawn and touchable and kept, back in room 8 the door leads in
  (through a save and a load); the egg tapped twice (its line) and hatched
  by Opening (gone, kept so); Dyeing spun at the dye pot before it is heard
  (its answer, not in the book, no notice), heard there (in the book, kept,
  its notes told), spun after (through a save and a load). Loom's 3535
  records, its touches and Loom Island's four cases as before.
  tools/test_sandbox_engine.py requires the three where Loom's export is
  0334's (loom-v29) with rooms 6, 8 and 9. test_panel (a new case: the
  egg's class, 255's row, the arrival, the egg's costume, the heard rows
  apart from the sessions' values, the version), test_world, test_stage and
  test_talks under ASan/UBSan. The whole verbs self-test on every game's
  export: exit 0, 0 failed, every line but Loom's new one as 0333's binary
  on 0333's export; the doors, all and tour self-tests on Loom's and the
  mansion's exports (166 doors, was 167: 255).
- Mutations, each caught: the gate back (a draft not heard spinning
  nothing: case 3); 255 not a thing (case 1), the door taken before it
  (case 1), an arrival answer's values not applied (case 2), the notes not
  told (case 3); in the export: the arrival's row off, the egg's actor row
  off or 255's row off (no case run: the version-gated Python check fails),
  the cut-scene not played back (case 2), the heard value not read (case
  3), the arrival answers' values not filed (case 2); test_panel with the
  version not bumped, a heard row removed, the egg's class not negative or
  the arrival waded. (Run on the 0328 base before the rebase, which
  changed only numbers and merged rows.)
- Rebase onto 0333: the catalog's version comment and four row lists
  merged by hand (kWorldActorThings with 0329's three fields,
  kWorldKeptClasses, kWorldKeptValues, kWorldValueArrivals), the egg's
  class value renumbered (+19 to +20), kWorldDraftHeard moved off 0331's
  sessions (0x5800 to 0x5900, test_panel checks them apart), the door
  map's counts (Loom 93, Indy 3 295 as 0333 has it), world_maps.py's
  NOT_DOORS beside 0333's slabs.
- Not done (surveyed; see 0339): the waterspout's way on; the notes known
  (variable 122); Night Vision; Healing (room 25, 447, by a turn of its
  story not played), Sleep (room 24, 432, no answer exported) and the later
  drafts are in the book from the start as before; the Elder's distaff
  (271) stays untouchable in the sanctuary, Bobbin's from the start; the
  sanctuary's other way out before the hatching (268, local 214) is not
  played; Hetchel's talk is skipped.
- Stacked in stack4 (0334 to 0342 on the live tree through 0333): built at each step with test_panel, test_world, test_stage and test_talks passing (ASan/UBSan); at the end every game exported twice, identical (1138 files; every game's files but The Dig's, the Last Crusade's, Loom's, Monkey Island 2's and Day of the Tentacle's byte for byte as the live export), and the verbs, doors and tour self-tests on it passing tools/test_sandbox_engine.py's checks of them. The kept-class row of 0333's hook keeps its "from 0333" (this patch had relabelled it). In the doors self-test 254 stops 18 short of its door (one of three short in all, within the check).
- Not run here (coordinator's): the data suite, tools/test_sandbox_engine.py
  whole, test_startup. Not tested on an iPhone.
- Integrated (0334 to 0342 stacked on 0333): build, the portable unit
  tests, test_startup, two full exports byte for byte the same (only The
  Dig's, the Last Crusade's, Loom's, Monkey Island 2's and Day of the
  Tentacle's files changed), the data suite (50 of 50, with the story
  differential against stock 2.9.1 now built) and test_bootstrap. Not
  tested on an iPhone.

## Patch 0335 — Rooms taller than the screen; The Dig's tunnel and core after the detonation (dig export version 39)

Stacked on 0334 (stack4: 0334 to 0342 on the live tree through 0333). It
carries 0329's follow-up (work4-fix, below) too. Every number was read with
descumm from the user's copy; nothing was copied.

### What was wrong
- **Tall rooms were refused.** The export refused every room taller than its
  game's screen ("unsupported room size"). The new engine's stage scaled a
  scene to fit its whole height and had no vertical camera.
- **The Dig's tunnel (room 10, 320 by 399) was one of them.** Global script
  153, the detonation, ends in it, through room 8's entry's cut-scene
  (global script 155). So 0329 stopped Boston on the surface (room 8).
- **The tunnel's doors were missing too.** It leads up to the surface (its
  82) and on into the core (room 9, through 83, back by 80). The surface's
  crack (77) leads into it. None of these was a door.

### Now
**engines/scumm/scummverse_world_export.inc:**
- A v7 or v8 game's room taller than its screen, at most 480 rows (a scene
  file's most), is exported whole.
  - Its game makes its main screen as tall as the room (initVirtScreen); if
    that screen is not so, the export sets its screens up as its game does.
  - Its background is drawn as before, every row.
- **The scene format is unchanged:** "SVW5" already carries any height up to
  480. Old scene files read as before.

**common/scummverse_stage.{h,cpp}:**
- **Scaling:** `View::fit` scales a scene taller than its game's own screen
  as that screen. That screen is 200 rows, or 480 for a game whose screen is
  640 wide.
- **Scrolling:** the rest scrolls up and down through `View::cameraY`.
  `centredY` and `followY` set it. `toScene` and `toScreen` take it in, as
  do the background's rows, the clipping of people, marks and changes, and
  a full redraw when it moves.
- **Following:** the camera follows the one played up and down as across:
  near the top or bottom quarter, it scrolls until they are in the middle.
- **Looking:** `lookAt` takes an optional row, which centres a tall scene
  there. The two-things replay looks at a thing's or a person's row as well
  as its column.
- **Other scenes:** for a scene no taller than its game's screen, nothing
  changes; its `cameraY` stays 0.

**engines/scummverse/sandbox.cpp:**
- The verb panel's layout takes a tall scene's rows as its game's screen's.
- The line "two things held from its start" also tells how many were not
  tried (away there). tools/test_sandbox_engine.py's Dig check counts them:
  4 of The Dig's are on tunnel things its game keeps untouchable until
  another's answer shows them.

**The Dig:**
- **Door map:** rooms 9 and 10 are added, with four doors (63 rooms, 142
  doors):
  - the surface's crack, 8:77 → 10;
  - the tunnel's way up, 10:82 → 8;
  - its dark tunnel, 10:83 → 9;
  - the core's way back, 9:80 → 10.
- **Generator:** tools/world_maps.py's STORY_PLACES keeps these doors for
  the generator. engine/common/scummverse_world_maps.inc was edited by hand
  to match (build/foreign is gone).
- **Story places:** 0329's `{8, 8, 2}` row is removed, since a door now
  leads into the surface. The surface stays its story area's first room
  ("Asteroid").
- **The go-ahead:** Borden's record now goes to room 10, at 100, 230, as its
  game leaves Boston.
- **Version:** worldExportVersion, The Dig 38 to 39.

### Results
- **Every other game:** every file is byte for byte the same as with 0329's
  binary. None of their door-map rooms was newly exported; their tall rooms
  are taller than 480 rows or not in their lists.
- **The Dig:** `dig-10.svw` is new, the whole tunnel at 320 by 399; room 9
  was exported before. The things file is changed by rooms 9 and 10's
  answers and the go-ahead's record.
- **Two exports of The Dig** are identical.

### Tests
**test_stage (ASan/UBSan):** a scene of 320 by 399 is scaled as one of 200.
It is tall, with its camera row centred and clamped, and `toScene` and
`toScreen` invert each other with it. One of 200 rows stays at row 0, and
one of 640 by 470 in a 640-wide game is not tall.

**test_panel (ASan/UBSan):**
- the door map's four new doors, each with its way back;
- rooms 9 and 10 places (63 rooms, 142 doors);
- no Dig story place;
- the surface its story area's first room;
- version 39 on.

**test_world (-Werror):** passes; every room is reachable, and no door leads
into a story place.

**Verbs self-test, "The Dig's things": 5 of 5, 32 lines.** After the
go-ahead, Boston is in the tunnel where its record leaves him, through a
save and a load. The case then checks:
- the stage taller than the screen, scrolled so he is on it;
- the dark tunnel into the core, the core's way back;
- the way up to the surface, the crack back down into the tunnel, kept
  through a save and a load.

**tools/test_sandbox_engine.py:** where the export is dig-v39, it wants
rooms 8, 9 and 10 exported.

### Mutations
| Mutation | Caught by |
|---|---|
| No vertical following | the verbs case: the way up not reached |
| A tall scene scaled to fit its whole height | the verbs case: "not scrolled ... not taller than the stage" |
| Tall rooms refused by the export (re-exported) | the Python check: the tunnel not exported |
| Doors' and rows' changes | test_panel and test_stage |

One mutation was **not** caught: `follow()` not centring the camera's row
at once. The camera still scrolls there within the next steps of the walk,
so it behaves as before.

The new binary on 0329's export (dig-v38) passes. The verbs self-test's
other lines are as with 0329's binary, but for The Dig's (more records:
the tunnel's and the core's things) and "doors touched" (one door more).

### What was run, and what was not
- Run with a scratch null build of the live tree through 0328 with 0329,
  its follow-up and this patch.
- The Dig and the mansion were exported twice, and every other game with
  0329's and this patch's binaries.
- The Python checks were run on the verbs output, not the whole suite.
- The data suite and the sandbox suite were not run (their tours of every
  door and place include the new rooms).

### Not done
- Rooms taller than 480 rows (none of The Dig's door map has one).
- The core's own story (its pedestal, its vent) and further into the
  asteroid: only what its things' own answers give, as any place's.

### Also in this patch: 0329's follow-up

**Mutations run against work4-live:** the three export mutations that were
cut off. One was missed at first, and the test is fixed.

| Mutation | Caught? |
|---|---|
| The open picture not drawn | Yes: tools/export_worlds.py fails on its kWorldActorThings warning, and the verbs case reports "not drawn open". |
| The take check inverted | Yes: tools/export_worlds.py fails ("what it takes not taken"). |
| The passed-through place not filed | **No, at first.** The call was then recorded with no `goes`, and the verbs case played the going on only where a record had one. |

**Fix (engines/scummverse/sandbox.cpp, digThingsPlayed):**
- With The Dig's current export marker (`dig-v38.svx`) present, the
  go-ahead's record must go on.
- With the fix, the mutation is caught.
- The real export and 0328's export still pass.

### In the stack
Stacked in stack4 (0334 to 0342 on the live tree through 0333): built at each step with test_panel, test_world, test_stage and test_talks passing (ASan/UBSan); at the end every game exported twice, identical (1138 files; every game's files but The Dig's, the Last Crusade's, Loom's, Monkey Island 2's and Day of the Tentacle's byte for byte as the live export), and the verbs, doors and tour self-tests on it passing tools/test_sandbox_engine.py's checks of them. Applied after 0334 as it is. In the doors self-test the tunnel's way up (room 10, 82) stops 165 short of it: one of three short doors in all (within the check); the verbs case reaches it.

Not tested on an iPhone.
- Integrated (0334 to 0342 stacked on 0333): build, the portable unit
  tests, test_startup, two full exports byte for byte the same (only The
  Dig's, the Last Crusade's, Loom's, Monkey Island 2's and Day of the
  Tentacle's files changed), the data suite (50 of 50, with the story
  differential against stock 2.9.1 now built) and test_bootstrap. Not
  tested on an iPhone.

## Patch 0336 — The Dig's core: the pedestal's plates, the squares and the asteroid's flight to Cocytus's canyon (dig export version 40)

Stacked on 0335 (written on the live tree through 0333 with 0335). Every number was read with descumm
from the user's copy; nothing was copied.

### What was wrong
After 0335, Boston reached the core (room 9) but went no further.
- **The core's pedestal.** The core's pedestal (79) leads to the pedestal
  (room 12; its `loadRoomWithEgo` to 101). Its four plates (106 to 109) are
  shown only by the tunnel's plates:
  - room 10's 84, 85, 86 and 89, tapped once the zero-G digger has worked
    on them;
  - 86 and 89 shown first by the digger used on two projections, 93 and 91;
  - room 10's local script 2010 then shows each pedestal plate.
- **The squares.** The pedestal's square indentations (105) show the squares
  (room 14; its exits go back). Each plate used on its square (900 to 903)
  sets one of 115 to 118 and starts global script 158.
- **The flight.** With all four set, script 158 plays the asteroid's flight
  (a film) and ends on Cocytus, in the canyon (room 15, 320 by 528). The
  canyon's clearings (119, 120) lead into the first chamber (room 16, whose
  dais, 133, leads back).

None of rooms 12, 14 and 15 was a place. The canyon was also taller than a
scene file's 480 rows, and the last two plates were carried in no answer of
two: only answers of two show them.

### Now
**common/scummverse_world_maps.inc**, edited by hand to match
tools/world_maps.py's STORY_PLACES (build/foreign is gone):
- rooms 12, 14 and 15 added (66 rooms, 155 doors);
- the pedestal: 9:79 → 12;
- the pedestal's core views back: 12:101 to 104 → 9;
- the indentations: 12:105 → 14;
- the squares' exits back: 14:111 to 114 → 12;
- the canyon's clearings: 15:119 and 15:120 → 16;
- the dais back: 16:133 → 15.

**common/scummverse_world_catalog.h:**
- **kWorldCompletions,** a place's script that runs once its things are all
  in picture 1: the squares, `{8, 14, {115, 116, 117, 118}, 158}`.
- **kWorldLateCarried** gains `{8, 108}` and `{8, 109}`.
- **worldExportVersion:** The Dig 39 to 40.

**common/scummverse_world.cpp:** a scene may be up to 1024 rows (was 480).
Older files read alike.

**engines/scumm/scummverse_world_export.inc:**
- A v7 or v8 game's room taller than its screen is exported up to 1024
  rows.
- **Completions:** each completion is played from its place with its things
  set, its script run to its end. It is filed under the place and the
  script, as an answer of one thing (the game's tap, picture 0): its lines,
  what it sets and makes touchable, and where it takes the one played (the
  place it ends in, else the last it passed through). If it isn't recorded,
  the export warns.
- **Squares:** the squares' record goes to the canyon at 200, 442.

**engines/scummverse/sandbox.cpp:**
- **completionStep:** when an answer there makes the last of a place's
  things so, the completion's record is played: its lines, its changes,
  then on to where it goes.
  - It is not played on arriving with them so, nor again while they stay
    so, nor while touring.
- The completion's record is left out of the own-sentences, door and goes
  self-tests, as calls are.

### Results
- **Every other game's files:** byte for byte the same as with 0335's binary
  (each exported with both). Their rooms taller than 480 rows are not in
  their lists.
- **The Dig:**
  - `dig-12.svw`, `dig-14.svw` and `dig-15.svw` are new (the canyon is 320
    by 528).
  - The things file gains rooms 12 and 14's answers (the plates taken, each
    plate on its square), the squares' completion, and the late plates' pairs.
- **Two exports of The Dig** are identical.

### Tests
**Verbs self-test, "The Dig's things": 5 of 5.** After the tunnel, its last
case:
1. In the tunnel, uses the zero-G digger on 84, 85, 93 and 91 and taps the
   plates, showing each of the pedestal's four plates.
2. Goes through the core to the pedestal and takes the four plates, kept
   through a save and a load.
3. In the squares, sets each plate on its square: used up, the squares set
   one by one, still in the squares before the last.
4. After the last plate, is on Cocytus's canyon where the record leaves
   Boston, the stage taller than the screen and scrolled to him.
5. Goes into the first chamber and back, through a save and a load.

**Other checks:**
- tools/test_sandbox_engine.py: where the export is dig-v40, it wants rooms
  12, 14 and 15 exported.
- test_panel (ASan/UBSan) checks:
  - the thirteen doors and their ways back;
  - the completion's row, of a place of the map, its script no door there;
  - the late plates;
  - version 40 on.
- test_world (-Werror) and test_stage (ASan/UBSan) pass.

### Mutations, each caught
| Mutation | Caught by |
|---|---|
| The completion not played | the verbs case: "not taking the one played to Cocytus's canyon" |
| A completion row's thing dropped | test_panel |
| A late plate's row dropped | test_panel |
| The version not bumped | test_panel |

Also caught:
- the late rows dropped (re-exported): the verbs case, "a plate not set on
  its square";
- the scene size limit back at 480: the verbs case, the canyon not loaded.

The new binary on 0335's export passes.

### What was run, and what was not
- Run with a scratch null build on The Dig and the mansion (exported twice)
  and every other game.
- The Python checks were run on the verbs output, not the whole suite.
- The data suite and the sandbox suite were not run.

### Not done
- The flight's film.
- The zero-G digger taken by global script 158.
- Cocytus beyond the canyon and its first chamber: its other rooms are its
  map's already, each as its things' own answers give it.

### In the stack
Stacked in stack4 (0334 to 0342 on the live tree through 0333): built at each step with test_panel, test_world, test_stage and test_talks passing (ASan/UBSan); at the end every game exported twice, identical (1138 files; every game's files but The Dig's, the Last Crusade's, Loom's, Monkey Island 2's and Day of the Tentacle's byte for byte as the live export), and the verbs, doors and tour self-tests on it passing tools/test_sandbox_engine.py's checks of them. Applied after 0335 as it is; its root changes are work6's root.patch on 0335's (the same as the Dig agent's resolution's part for it).

Not tested on an iPhone.
- Integrated (0334 to 0342 stacked on 0333): build, the portable unit
  tests, test_startup, two full exports byte for byte the same (only The
  Dig's, the Last Crusade's, Loom's, Monkey Island 2's and Day of the
  Tentacle's files changed), the data suite (50 of 50, with the story
  differential against stock 2.9.1 now built) and test_bootstrap. Not
  tested on an iPhone.

## Patch 0337 — The Dig: the zero-G digger taken by the squares' script, no arrow back from Cocytus, and its first clearings played (dig export version 41)

Stacked on 0336. Every number was
read with descumm from the user's copy; nothing was copied.

### What was wrong
- **The digger.** When the last plate is set, global script 158 runs. It
  starts script 19 with the zero-G digger (140), and 19 runs 74, which
  takes it out of the game's inventory array (244) and sets its owner to
  none. The new engine kept carrying the digger on Cocytus.
- **The way back.** Borden's go-ahead leaves the cockpit with no door back,
  so the sandbox's "way back" arrow (to room 2) followed the one played
  deeper in, onto Cocytus too. Script 158 leaves the asteroid for good (it
  nukes rooms 2, 9, 10, 12 and 14). On Cocytus the arrow led back to the
  Flying Pig's cockpit. It also sat over the left-edge clearing of the
  ramp's clearing (room 21, door 167): a tap on that way out went to the
  cockpit.
- **Beyond the first chamber.** Rooms 18 to 21 were already places, and
  their things already had answers from the generic export. Nothing
  checked that they play.

### Now
**common/scummverse_world_catalog.h:**
- **WorldCompletion** gains `takes`, a thing carried that its script takes.
  The squares' row is now `{8, 14, {115, 116, 117, 118}, 158, 140}`.
- **worldExportVersion:** The Dig 40 to 41 ("dig-v41").

**engines/scumm/scummverse_world_export.inc:**
- Before a completion's script runs, its `takes` is carried the way the
  game files a thing picked up: `setOwnerOf` to the one played, which runs
  the game's inventory script (71, which files it in 244).
- Afterwards the export checks that the script let it go. If it did not,
  the completion is not recorded and the export warns "what it takes not
  taken".

**engines/scummverse/sandbox.cpp / sandbox.h:**
- **completionStep:** once the completion has played, its `takes` is no
  longer carried.
- **Going `final`:** a completion's going is marked `final`. goThere then
  lets any way back go and sets no new one, so there is no arrow on
  Cocytus.

### Results
- **Every other game's files:** byte for byte the same as with the 0336
  binary (on live0333; each exported with both, 1046 files).
- **The Dig:** apart from the version marker (dig-v40.svx to dig-v41.svx),
  every file is the same as 0336's export, the things file included. The
  completion's record is unchanged; it is now checked to take the digger.
- **Two exports of The Dig** are identical.

### Tests
**Verbs self-test, "The Dig's things": 5 of 5**, 32 lines, 5 kept. After
the canyon and the first chamber, its last case goes on:
1. The digger is no longer carried and the shovel still is. No arrow back
   to the asteroid shows on the canyon.
2. First chamber (16) to the derelict ship's clearing (18) to the wreck
   (19). Tapping the hanging wire (152) shows the wire (153) and the
   engraved rod (156). Both are taken. Tapping the chest (154) shows the
   device (155), which is taken. All are kept through a save and a load.
3. Back through 18 to 16, then to the grave's clearing (20). The shovel used
   on the grave (163) shows the jaw bone (164), which is taken and kept
   through a save and a load.
4. Back to 16, to the ramp's clearing (21), and back.
5. With an export of this version, the squares' record and rooms 18 to 21
   are required, not only played where present.

**Other checks:**
- tools/test_sandbox_engine.py: at dig-v41 it wants rooms 16 and 18 to 21
  exported, and its PASS line names the new steps. Its Dig blocks pass on
  this export, and with the new binary on 0336's export.
- test_panel (ASan/UBSan) gains "The Dig's squares' script taking the
  zero-G digger in the catalog", which checks:
  - `takes` is 140;
  - no completion takes one of its own things;
  - the digger's inside (room 17) is in kWorldInsides;
  - version 41 on.
- test_world (-Werror) passes.

### Mutations, each caught
| Mutation | Caught by |
|---|---|
| The sandbox not removing `takes` | the verbs case: "the zero-G digger not taken by the squares' script" |
| The going not `final` | the verbs case: "an arrow back to the asteroid from Cocytus" |
| The export not giving the digger first (re-exported) | the verbs case: "the squares' record or their places not exported" (the record is refused) |
| `takes` set to 0 | test_panel |
| The version not bumped | test_panel |
| `takes` made one of the completion's things | test_panel |

### Notes
- The verbs run's mansion lines are the same with the 0336 binary on its own
  export. They come from a scratch export of the mansion alone: "two things
  not as the mansion's own scripts answer" and "not shown again after its
  close-up". They are not Dig changes.

### What was run, and what was not
- A scratch null build was run on The Dig and the mansion (exported twice)
  and on every other game.
- The Python checks were run on the verbs output, not the whole suite.
- The data suite and the sandbox suite were not run.

### Not done
- **The flight's film (sq3.san)** as a close-up scene. It is a SMUSH
  video, and films end at once while exporting. No path makes a scene from
  a film's frames, so it is not cheap. The flight still cuts straight to
  the canyon.
- **Room 21's bracelet (168) and small mound (169)** have no answers in the
  things file. The grave's tusk (159) is shown by the tusks (161), but has
  no pick-up record. Neither was looked into further.
- **Cocytus beyond rooms 18 to 21:** the beach, the nexus and the rest are
  places of the map already, each as its things' own answers give it, but
  not walked by this case.

### In the stack
Stacked in stack4 (0334 to 0342 on the live tree through 0333): built at each step with test_panel, test_world, test_stage and test_talks passing (ASan/UBSan); at the end every game exported twice, identical (1138 files; every game's files but The Dig's, the Last Crusade's, Loom's, Monkey Island 2's and Day of the Tentacle's byte for byte as the live export), and the verbs, doors and tour self-tests on it passing tools/test_sandbox_engine.py's checks of them. Applied after 0336 as it is. Verbs: The Dig's things 5 of 5.

Not tested on an iPhone.
- Integrated (0334 to 0342 stacked on 0333): build, the portable unit
  tests, test_startup, two full exports byte for byte the same (only The
  Dig's, the Last Crusade's, Loom's, Monkey Island 2's and Day of the
  Tentacle's files changed), the data suite (50 of 50, with the story
  differential against stock 2.9.1 now built) and test_bootstrap. Not
  tested on an iPhone.

## Patch 0338 — the Last Crusade's catacombs and castle as a player plays them in the new engine: the water let out with the plug and the ways it opens and shuts, the guard's capture out of the pit, the torch washed with the bottle's water and pulled, the castle's brick and the whip's swing (indy3 export version 34)

Stacked on 0337 (written on 0333, the Venice library; in stack4 its two kept classes are kWorldClassValue + 21 and + 22, after 0334's Loom egg at + 20). This patch checks the original's scripts for the steps 0333 left as dead ends. The scripts were read with descumm and nothing was copied.

- **The random library.** The original's start (global script 119) picks at random:
  - the reading room the metal post stands in (variable 120);
  - the reading room the catacombs lie under (121);
  - the slab over them (122, one of nine).

  The new engine fixes all three to its export's start, with its seed: the post in 182, the catacombs under room 180's slab 260. The choice is not kept as a value, because that is not cheap:
  - the slab would need nine values read together with the room, and a kept value holds five at most;
  - the post's room would need an arrival for each reading room;
  - the new engine would need its own random start.
- **What the original does.**
  - **The catacombs' water** (variable 118). The plug pulled out with the whip runs 751's local script, which starts global script 51. That script sets 118 to 1 and then, once room 61 is left, to 2.
    - Room 61's gap (758) crosses to room 91 only at 0, else the one played's line.
    - Room 47's 638 leads into room 56 (at 709) at 2, else into room 55.
    - Room 61's entry at 2 draws it dry.
  - **The guard's capture** (global script 53). Walking to the pit's hole (room 19, 278) brings the guard:
    - the one played is taken up into the reading room whose slab they broke (133, 119);
    - his line depends on how many times he has caught them (132);
    - then the one played is out on the piazza (room 15, at 178) and the post goes back to its room;
    - the third time, the game ends (script 83).
  - **The bottle and the torch.**
    - The bottle used with a fountain (room 15's 204, room 1's 24, room 55's 707; global script 127) fills it with water (203's class 10).
    - Used with the catacombs' torch (room 51, 669), the water washes away the mud holding it (its class 6). With wine in the bottle there is not enough; with nothing in it, nothing happens.
    - The torch pulled turns the wall into room 60 (at 727), but only once the mud is washed away.
  - **The castle's brick.**
    - Room 155's loose stone (338) pushed puts room 13's brick (164) in its picture 1.
    - The whip used with the brick then swings the one played up from the ledge below onto the ledge above (local script 204, at 400,51).
    - Room 13's local script 205 then makes the way down (165) touchable.
- **New engine, before.**
  - The plug pulled out changed nothing, so room 56's lower way had no way in.
  - The pit was left only by the new engine's arrow back into the reading room.
  - The torch was a door from the start, and the bottle's water was never had.
  - The swing was never filed: the export left the camera's variable unset for a game with no scroll script, so the swing waited for ever on its camera's pan.
- **Now: new catalog entries.**
  - `kWorldLeftValues`: a value that a script turns as a place is left. Room 61's 118 goes from 1 to 2. The new engine turns it on leaving the place by any way. The export checks it by starting global script 51 there and leaving by 757; a mismatch fails `tools/export_worlds.py`.
  - A door's own walk answered by a value kept: rows of `kWorldValueReaders` of Walk on the gap (758, reading 118) and on the pit's hole (278, reading the captures, 132, kept and counted through `kWorldKeptCounts`).
    - The export plays them by the game's own walk verb.
    - In the new engine's `travel`, an answer at the value now that goes nowhere is said, and the door is not gone through. An answer that goes somewhere is gone through, its lines said there and the values it leaves left.
  - `kWorldDoorVerbs`: a door gone through by a verb of its own. The torch is pulled (a row reading its mud washed, class value 22).
  - `kWorldValueWays` gets room 47's 638 into room 56. Its row is checked by the things export, because the talks export (which checks the Monkey Island rows) never runs for a v3 game.
  - The capture:
    - is a row of `kWorldAwayAnswers` (played a while in reading room 180, filing only the pit's own things);
    - has `kWorldRowVars`: 133, 119 and bit 1495 set as the slab broken last leaves them;
    - the pit's hole is a door of the map onto the piazza (`tools/world_maps.py`'s `ANSWER_DOORS`; the link added by hand, 295 links to 296);
    - there is no way back down into the pit (`worldNoWayBackInto`);
    - the post goes back in 182 however the pit is left;
    - the 0333 arrow back from the pit is gone, because the hole now leads on.
  - `kWorldValueArrivals` gets room 61 at 118 = 2, with a new `drawn` field: every thing the room's entry draws is listed, so the plug's picture of the water running out is let go.
  - Kept: 118, 132, 203's class 10 (class value 21) and 669's class 6 as its negative (class value 22). The fountains and the torch are rows reading the water; the torch also reads its wine (`kWorldValueAlsos`).
  - `kWorldLedges`: an answer that leaves the one played in a part of their place that no walk box joins, filed as going there in its own place. The brick used with the whip is a row reading nothing.
  - The export's value-answer frame loop now sets the camera's variable each frame for v3 to v6, as the game's own loop does.
- **Results.**
  - The Last Crusade's things file has 13412 answers (was 13450):
    - one thing: 6645 (was 6663; the pit's hole is a door now, so its 18 records are gone);
    - two things: 6311 (was 6331; the hole's 20 are gone);
    - by a value kept: 181 (was 145).
  - Its scenes, characters and panel are byte for byte as before.
  - Every other game's files (1012) are byte for byte as the 0333 binary's own export, with every game exported by each.
  - Two exports are identical, on the base tree and on the live tree.
- **Not played.**
  - The third capture (the game's end): not filed, so the hole leads onto the piazza with nothing said and 132 stays at 2.
  - The library's own clues:
    - the diary opened in a reading room shows its page (room 75, a close-up, bit 1501), which the stained-glass window (250) reads;
    - the Roman numerals.
  - The castle guards' talks; the Grail (room 93, no place).
  - The capture's own walk up and the reading room it passes through are not shown (only the guard's line, said over the piazza).
  - In the new engine the ledges' windows were already reachable across ledges, so the swing only moves the one played.
  - Room 13's entry choosing 163 or 165 by the ledge is as exported.
- **Tests.**
  - **"verbs" self-test:** "the Last Crusade's things" 8 of 8 (was 4 of 4), 8 kept through saves and loads. The four new cases:
    - **Water:** 638 into 55, the gap crossed; plug hooked and pulled, 118 at 1; the gap refused with the line; 61 left, 118 at 2, through a save and a load; 61 dry, the gap still refused, 638 into 56.
    - **Capture:** three times, by slabs 253 to 255. His first and second lines, then nothing; 132 at 1, 2, 2; no arrow; the post back in 182 each time; through a save and a load.
    - **Bottle and torch:** the bottle's wine not enough; the torch held fast with the line; filled at the fountain, through a save and a load; washed; pulled into 60, through a save and a load.
    - **Brick:** from 162 below, the whip's line; room 155's stone pushed, 164 at 1; the swing up to (400,51), 165 touchable, the whip kept; through a save and a load.
    - The 0333 library case now leaves the pit by its hole, and no arrow is shown.
  - **Other "verbs" numbers:** its records of two 6645 of 6749 (104 not tried, was 97: the fountains' and the brick's records are answered by value now); of one 5849 of 6663. Every other verbs line is as 0333's.
  - **`tools/test_sandbox_engine.py`:** the gate counts four cases more from indy3-v34 (and room 15 for the library case). It passes on this output and fails each of seven altered outputs.
  - **The "doors" self-test:** 1876 tried (the pit's hole is new), 1875 through; the torch is held fast at the start (1 short).
  - **The "all" and "tour" self-tests:** as 0333's.
  - **`test_panel`:** a new case, three counts updated; ASan/UBSan.
  - **`test_world`:** the pit's one door out is its hole's own answer; the slabs are no doors.
  - **`test_stage`:** passes (ASan/UBSan).
- **Mutations:** 18, all caught.
  - 6 of the catalog's by `test_panel`: a wrong turned value; the gap's row dropped; the torch's door verb on another door; `drawn` off; a row value dropped; the way into room 55.
  - 2 by `test_world`: the hole's door on another object; the pit allowed a way back.
  - 5 through the export:
    - the walk verb not given to rows: two export warnings, cases fewer, caught by the python gate;
    - the camera's variable not set: the brick case not counted, gate;
    - global script 51 wrong: the export's `kWorldLeftValues` warning;
    - the way's value wrong: the export's `kWorldValueWays` warning, and the verbs case fails;
    - the ledge row on another thing: the verbs case fails.
  - 5 of the new engine's, through the "verbs" check: the turn on leaving not made; the refusal going through; the post not put back; the torch walked, not pulled; the capture's values not left.
- **Stacked in stack4** (0334 to 0342 on the live tree through 0333): built at each step with test_panel, test_world, test_stage and test_talks passing (ASan/UBSan); at the end every game exported twice, identical (1138 files; every game's files but The Dig's, the Last Crusade's, Loom's, Monkey Island 2's and Day of the Tentacle's byte for byte as the live export), and the verbs, doors and tour self-tests on it passing tools/test_sandbox_engine.py's checks of them. Its two kept classes are kWorldClassValue + 21 and + 22 (written as + 20 and + 21: 0334's Loom egg is + 20); its catalog rows merged after 0334's to 0337's by hand (the version comment and line, kWorldKeptClasses, kWorldKeptValues, kWorldValueArrivals with 0334's egg row given the new `drawn` field, the door map's counts: Loom 93, the Last Crusade 296). Its verbs line 10 of 10 with 0340; its records of two 6645 of 6749 and of one 5849 of 6663, as above. In the doors self-test the torch (room 51, 669) stops 3 short of it (within the check).
- **Where built and checked:** built and checked on the base copy (0328 with 0333), and on the live tree with 0329 to 0333 applied, which `engine.patch` and `root.patch` are made against: the build, the unit tests, the export, and "verbs", "doors", "all" and "tour" on full worlds.
- **Not run:** the data suite, `test_startup`, `test_world_setup`, the keep and resume self-tests. Not tested on an iPhone.
- Integrated (0334 to 0342 stacked on 0333): build, the portable unit
  tests, test_startup, two full exports byte for byte the same (only The
  Dig's, the Last Crusade's, Loom's, Monkey Island 2's and Day of the
  Tentacle's files changed), the data suite (50 of 50, with the story
  differential against stock 2.9.1 now built) and test_bootstrap. Not
  tested on an iPhone.

## Patch 0339 — Loom's waterspout as a player passes it (carried off to the beach until Twisting is spun backwards on it), and its notes known: three at the start, a fourth by Opening, Straw into Gold and Dyeing used, a fifth past the waterspout, in the new engine (loom export version 30)

From 0334's "not done", against the original's scripts (read with
descumm, nothing copied). Stacked on 0338 (written on 0334).
- What the original does.
  - The waterspout (room 13, 325) twists at the start (class 24 clear). Its
    entry then animates it (local script 200) and starts local script 201,
    which watches Bobbin's walk box: in box 2, where the way on (323, its
    verb 55) walks him first, it plays global script 53. He is carried off
    (a skippable cut-scene) to the beach (room 12, at 192, 120) with the
    boat there (322's class 24 cleared). The beach's entry then puts actor 9
    in costume 19 at 64, 119. The boat tapped (322's own script) sails back
    to the waterspout, at 324, its class given again.
  - Twisting spun backwards on the waterspout (its verb 66, local script
    202) calms it: class 24 given, 326 drawn, its scripts stopped, Twisting
    used (global script 34). The entry then draws it calm. Calm, the way on
    tapped (verb 56, global script 54) leads to room 15 and calls global
    script 29 with five: a fifth note.
  - Notes known (variable 122): three at the start (room 1's local 211). A
    note past them is refused (global script 10, script 11's line). A draft
    spun to an end its scripts take sets its first variable's 0x4000
    (global script 34). On Loom Island the answers that do so for Opening,
    Straw into Gold and Dyeing each check the other two and, once all three
    are used, call script 29 with four.
  - Night Vision (room 4's owl holes, local script 200): a hole tapped twice
    is looked in. While fewer than three owls are found (variable 195),
    there is an owl; the fourth hole is empty. Its notes are heard only when
    the owl tapped and three others hoot, which this edition never reaches.
- What was wrong. 323 was a door to room 15 from the start: the waterspout
  never needed calming and the beach was never shown. All eight notes were
  playable from the start. The catalog said Night Vision is heard "once all
  four are woken".
- Now, in the catalog and the export:
  - kWorldKeptClasses {2, 325, 24} (kWorldClassValue + 23: the waterspout
    calm) and {2, 322, -24} (+ 24: the boat on the beach), kept.
    kWorldValueReaders' rows: 323's tap and Twisting backwards (kind 52) on
    325, each reading the calm value. 323 is no door now (NOT_DOORS; the map
    edited by hand, Loom's links 93 to 92, rooms 39 to 40 with the beach).
  - kWorldValueArrivals for the waterspout calm and for the beach with the
    boat there; kWorldActorThings' boat (costume 19 at 64, 119, facing left).
  - kWorldStoryPlaces {2, 12, 13}: the beach, from the waterspout. No door
    leads into it, and there is no way back into either, as in the game. No
    arrow back to the beach once its boat has left it (it would cover the
    way on), and none back to the waterspout from room 15. world_maps.py has
    it in STORY_PLACES, and in ANSWER_PLACES so that it is kept.
  - kWorldLiveEntries {2, 13}: the export's runs with a value kept start
    the waterspout's entry again, so its walk-box watcher runs. A run of an
    arrival-shown thing that leaves its room after its cut-scene, with the
    player off the screen's edge, is now played on until it settles (as one
    leaving in a cut-scene was since 0312): the beach's boat.
  - kWorldNotesLearned: three at the start; four once Opening, Straw into
    Gold and Dyeing are used; five once 323's tap is answered with the
    waterspout calm.
  - kWorldDraftUses: 21 answers (room, thing, draft kind) that use their
    draft. The export checks them: any run that sets a draft's 0x4000
    without a row, or a row whose answer never does, is told
    ("(kWorldDraftUses)"), and tools/export_worlds.py fails on it. The
    egg's Opening is not one: its object script ends with the room as the
    hatching leaves it.
  - The new engine keeps its own values: kWorldNotesKnown (0x5910, notes
    past the start's) and kWorldDraftUsed (0x5920 and the draft). They are
    not export values, because the export plays every answer with every
    note known.
- In the new engine (engines/scummverse/sandbox.cpp):
  - A note past those known is refused: "I don't know that note yet." (its
    own words), and the notes played so far are let go.
  - An answer listed in kWorldDraftUses marks its draft used. A row whose
    drafts are all used, or whose answer is played with its value so,
    teaches its notes, told as "A new note: f". When the answer goes to
    another place, it is told once there.
  - Saves keep both values. The verbs self-test's record replays, and its
    panel check, play with every note known.
- Results: Loom's things file has 3535 plain answers as before; 46 answers
  with a value kept (was 40), 4 places arrived at with one (was 2), 33
  answers of their things (was 31); loom-12.svw is new; loom-13.svw is
  unchanged. Every other game's files are byte for byte 0334's (1132 files
  in all, Zak's apart as tools/export_worlds.py does), and two Loom exports
  are identical. The export tells no draft used without a row, and no row
  unused.
- Tests:
  - The verbs self-test's new loomWaterspoutPlayed, 3 of 3:
    1. 323 tapped while the waterspout twists: carried off to the beach,
       the boat drawn, touchable and kept (through a save and a load),
       sailed back, no arrow back offered.
    2. With four notes known, Twisting spun backwards: calm, untouchable,
       Twisting used. 323 then leads to room 15, a fifth note known and
       told, no arrow back. Kept through a save and a load, the waterspout
       calm on coming back, 323 to room 15 again.
    3. At the start, three notes and the fourth refused. Opening on 296
       (room 10) and Straw into Gold on 809 (room 62) teach nothing; Dyeing
       on 207 (room 6) then teaches the fourth, told, and it plays. Kept
       through a save and a load.
  - Loom's 3535 records, Loom Island's four, the sanctuary's three and
    every other line as 0334's (Loom's export).
  - tools/test_sandbox_engine.py requires the three where Loom's export is
    0339's (loom-v30) with rooms 6, 10, 12, 13, 15 and 62.
  - test_panel (a new case: both classes, the two reader rows, the two
    arrivals, the boat's costume, the story place, the notes rows, the
    draft uses, the values' ranges, the version) and test_world (the story
    place, 323 no door), with test_stage and test_talks, under ASan/UBSan.
  - The whole verbs self-test on every game's export: exit 0, 0 failed,
    every line as 0334's but the new one. Doors, all and tour on Loom's and
    the mansion's exports pass: 165 doors (was 166: 323). Doors with no
    way on: 2 (was 4: 323, and 324, because no arrow back into the
    waterspout is offered now). One more place shown (the beach): 77.
- Mutations, each caught:
  - In the new engine: the note gate off (case 3); a draft used not marked
    (case 2); the notes rows of an answer not read (case 2); the notes
    values not kept by a load (case 2); the note told at once though its
    answer goes (case 2); the replays without every note known (1120 of
    3535 records); the beach no story place (case 1: the arrow over the way
    on); the fourth note by two drafts (case 3).
  - In the export: the waterspout's entry not live (the way on at 0 not
    filed: no case runs, and the version-gated Python check fails); a run
    off the edge not played on (the beach's boat not filed: case 1); a row
    of kWorldDraftUses removed (the export tells it, so
    tools/export_worlds.py fails; case 2 too).
  - test_panel with the version not bumped.
  - A second story place for the waterspout (from its shore) changed
    nothing, as the beach's row already rules out a way back into it, so
    it is not in the patch.
- Not done (surveyed):
  - In the game, any walk into box 2 while the waterspout twists carries
    Bobbin off. Here only the way on's tap does.
  - The later notes are not played: six (room 28's local script 200), seven
    (room 46's 204) and eight (global script 104).
  - The distaff still draws all eight notes alike (its game greys those not
    known, global script 18).
  - Bobbin's costume on the beach (17, wet) is not shown.
  - Night Vision: never heard, as read (only three owls; its hoot needs
    four). Not checked by play in the original.
  - Healing (room 25, 447), Sleep (room 24, 432) and the later drafts are
    in the book from the start, as before.
- Stacked in stack4 (0334 to 0342 on the live tree through 0333): built at each step with test_panel, test_world, test_stage and test_talks passing (ASan/UBSan); at the end every game exported twice, identical (1138 files; every game's files but The Dig's, the Last Crusade's, Loom's, Monkey Island 2's and Day of the Tentacle's byte for byte as the live export), and the verbs, doors and tour self-tests on it passing tools/test_sandbox_engine.py's checks of them. Its two kept classes are kWorldClassValue + 23 and + 24 (written as + 21 and + 22: 0338's are + 21 and + 22); merged after 0338 by hand: the version comment, kWorldKeptClasses, kWorldKeptValues, kWorldValueArrivals (its rows given 0338's `drawn` field), kWorldStoryPlaces (beside 0335's comment, The Dig's row gone), the door map's counts (Loom 40 rooms, 92 links; the Last Crusade 296); in tools/ export_worlds.py's lists beside 0338's, world_maps.py's STORY_PLACES and ANSWER_PLACES beside 0335's and 0338's, test_world beside 0338's. Verbs: Loom Island 4 of 4, the sanctuary 3 of 3, the waterspout 3 of 3.
- Not run here (coordinator's): the data suite, tools/test_sandbox_engine.py
  whole, test_startup, export_worlds.py itself. Not tested on an iPhone.
- Integrated (0334 to 0342 stacked on 0333): build, the portable unit
  tests, test_startup, two full exports byte for byte the same (only The
  Dig's, the Last Crusade's, Loom's, Monkey Island 2's and Day of the
  Tentacle's files changed), the data suite (50 of 50, with the story
  differential against stock 2.9.1 now built) and test_bootstrap. Not
  tested on an iPhone.

## Patch 0340 — the Last Crusade's Grail diary opened in the Venice library, its page shown, the stained-glass window read by it; the knight's shield and the way out of the catacombs on to Castle Brunwald (indy3 export version 35)

Stacked on 0339 (written on 0338). The original's scripts were read with descumm; nothing was copied.

- **What the original does.**
  - **The diary's page.** The Grail diary (68) is opened while carried (its local script). The first time, it is named (bit 1503). In a reading room (room resource 18, rooms 179 to 183), its page shows (a cut-scene in room 75):
    - Henry's drawing of the stained-glass window (838 to 841, by the catacombs' room, variable 121);
    - his note: which pillar to follow and on which side (by 123 and 124: the slab, 122), and the Roman numerals;
    - its entry sets bit 1501.

    In its other rooms the diary shows other pages (69, 90, the Grail's: not here). Elsewhere it gives a line.
  - **The window.** Each reading room's stained-glass window (250) is read by bit 1501. Before the page, the window gives its first line. After it, the window matches the diary's picture in the room over the catacombs and only resembles it in the others.
  - **The shield.** The Grail knight's tomb (room 58, 718), opened (723 shown) and looked at, shows the shield (room 78, its local script 200), which sets bit 1511.
  - **The way out.** The catacombs' manhole (room 53, 679), climbed once their lid is open (681), leads onto the piazza (room 15, at 179). With bit 1511 set, it plays the boat chase (global script 124, a cut-scene a player can skip) and the flight to Austria (84), and arrives at Castle Brunwald's gate (room 12, at 156).
- **New engine, before.** A thing carried had no answer to a verb used on it in another place. The diary was never opened there: no page, and the window never read it. The manhole led onto the piazza for good. Brunwald was reached by the scene menu alone.
- **Now.**
  - **`kWorldCarriedIns`:** a thing carried whose verb its script answers by the place it is used in (a row of `kWorldCarriedNeed` there).
    - The export arrives there (as at a thing of the place), carries the thing and plays the verb.
    - Its `screen`, a room no place, is exported as a close-up's scene.
    - The diary is opened in each reading room, reading bit 1503. The page is played on in room 75 (`kWorldAwayAnswers`), and its entry sets 1501.
    - The text the page draws is filed as its lines (an engine hook: `drawString`'s strings while the export plays it, not the verbs), in lines of a sentence or more, told over the place.
    - The new engine shows that screen (as The Dig's screens are shown), tells the note over it, and goes back at a tap.
    - This uses the screen machinery of The Dig's Pen Ultimate and the Flying Pig (`screenShow`), not `kWorldCloseUps`. `kWorldCloseUps` is the mansion's: its keypads, films and views are exported only for the oldest games' things files.
  - **The window:** a row of each reading room reading 1501.
  - **The tomb's Look:** a row reading 1511 with 723 shown, played on in room 78. Its lines are said; the shield's screen is not shown.
  - **The manhole:** a door's own walk reading 1511 (as 0338's pit's hole).
    - With 1511 set, it goes elsewhere than its map's way, to room 12 at the spot the game leaves them. `travel` takes the answer's place and spot; before, only a way that goes the map's way was played so.
    - The export plays on the boat chase and the flight as a player skips them.
    - The piazza's whip, given by its entry, is not filed in an answer that goes on (from 0338 the capture's alone).
  - Kept: bits 1503, 1501 and 1511.
- **Results.**
  - The Last Crusade's things file: 13412 answers, as 0338's; 219 by a value kept (was 181).
  - Its scenes, characters and panel are as before, plus room 75's scene (the page).
  - All 1140 other files of every game, the Last Crusade's included, are byte for byte as 0338's export (every game exported by each); two exports are identical.
  - Room 78's scene is not exported. Neither is the boat chase's: none is shown.
- **Not played.**
  - **The boat chase and the flight:** played on as a player skips them, nothing of either shown; Kazim and Elsa's talk in it is not said.
  - **The castle, beyond its gate:** Castle Brunwald's way in (room 12's door into room 22: the butler), its first keys and its guards (its talks, the uniform and the passes). Not played here; they need a talk engine of their own (`kWorldTalks` is the v4 to v6 games'). Investigated only as far as finding where the gate is reached.
  - The diary's other pages; the shield's own screen; the random library (fixed, as 0338 says).
- **Tests.**
  - **"verbs" self-test:** "the Last Crusade's things" 10 of 10 (was 8 of 8), 10 kept through saves and loads.
    - **Diary:** taken at the office; the window's first line; opened, named, no page; opened again, the page shown as a screen, the note told over it, 1501 set; a tap back in 180; the window matching the page in 180, through a save and a load, and resembling it in 182.
    - **Way out:** the manhole onto the piazza; the tomb opened and looked at, 1511 set, through a save and a load; the manhole on to room 12.
  - **`tools/test_sandbox_engine.py`:** the gate counts two cases more from indy3-v35. It passes on this output and fails each of seven altered outputs.
  - **`test_panel`:** a new case; two counts updated; ASan/UBSan.
  - **`test_world`** and **`test_stage`:** pass.
  - **"doors", "all" and "tour" self-tests:** "doors" and "tour" as 0338's; "all" with 12 skipped (was 11: the page's screen).
  - **Other "verbs" numbers:** every other line, the Last Crusade's records included, as 0338's.
- **Mutations:** 8, all caught.
  - 2 by `test_panel`: a page's screen dropped; the manhole reading another value.
  - 3 through the export: the page's text not captured (the verbs case fails); the carried thing not played where it is used, and the shield not played on in room 78 (a case fewer: the python gate).
  - 3 of the new engine's, through the "verbs" check: the page not shown; the diary not answered where it is used; the manhole's answer's own place not taken.
- **Stacked in stack4** (0334 to 0342 on the live tree through 0333): built at each step with test_panel, test_world, test_stage and test_talks passing (ASan/UBSan); at the end every game exported twice, identical (1138 files; every game's files but The Dig's, the Last Crusade's, Loom's, Monkey Island 2's and Day of the Tentacle's byte for byte as the live export), and the verbs, doors and tour self-tests on it passing tools/test_sandbox_engine.py's checks of them. Its kept classes as 0338's (+ 21 and + 22 there); its version comment and kWorldKeptValues merged by hand after 0339. tools/test_sandbox_engine.py's tour check now leaves the page's screen (indy3-75.svw) out of the places, as The Dig's 79 and 17: the tour is 776 stops of 776 places with it (777 without). Verbs: the Last Crusade's things 10 of 10.
- **Where built and checked:** on the live tree with 0338 applied (then stacked in stack4: see below). Not run: the data suite, `test_startup`, `test_world_setup`, the keep and resume self-tests. Not tested on an iPhone.
- Integrated (0334 to 0342 stacked on 0333): build, the portable unit
  tests, test_startup, two full exports byte for byte the same (only The
  Dig's, the Last Crusade's, Loom's, Monkey Island 2's and Day of the
  Tentacle's files changed), the data suite (50 of 50, with the story
  differential against stock 2.9.1 now built) and test_bootstrap. Not
  tested on an iPhone.

## Patch 0341 — Day of the Tentacle's contract and diamond in the new engine: Dr. Fred's contract put in the colonial mailbox with his word, the diamond ordered by telephone (tentacle export version 45)

From 0332's "not done", against the original's scripts (read with
descumm, nothing copied). Stacked on 0340 (written on stack3, 0330 to 0333).
- What the original does. The Chron-o-Johns' three parts end in global
  script 9: Hoagie's battery (50, bit 9), Bernard's diamond (216, bit 40),
  Laverne's (593, bit 10); with all three, global 30. Bernard's diamond:
  - Dr. Fred's contract (room 37, 347) used with room 43's 439 sets 221
    at 1 (347's own script).
  - With his word (bit 37: his talk, room 29's 222, local 202, with the
    contract carried once he has been talked to, bit 198), the contract
    put in room 7's 24 (in Hoagie's time) plays global 7: through Dr.
    Fred's office (room 37) and back, 221 at 2, bit 38, the contract gone.
  - The diamond's number known (bit 39: the television's advertisement,
    global 48) and the credit card (352) carried, room 37's telephone (357,
    global 49) with bit 38 orders it (bit 331), then global 8: its
    delivery, Bernard taken to room 29, then global 9's 216 (bit 40).
- Now (common/scummverse_world_catalog.h), rows only:
  - kWorldValueReaders: 439 used with the contract (reading 221); 24 used
    with it (221, also bit 37: kWorldValueAlsos); the telephone picked up
    with the credit card carried (kWorldAlsoCarried, reading bit 38, also
    bit 39).
  - kWorldComesBacks: global 7 (bit 38 at 1), played on through room 37
    and back.
  - Kept: 221 (1, 2), bits 37, 38, 39, 331. kWorldLateCarried: the
    contract and the credit card.
- The export and the new engine: no change but the self-test's case below
  (engines/scummverse/sandbox.cpp) and Day of the Tentacle's version.
- Results: Day of the Tentacle's things file with the three rows' answers.
  439 used: 221 at 1. The mailbox at 221 1 with the word: its cut-scene's
  lines, the contract used up, 221 at 2, bit 38, room 37's 346 and 357 in
  its pictures as left. The telephone at bit 38 and 39 with the card: its
  lines, bit 331, the one played taken to room 29. Its talks file as
  0332's. Every other game's files byte for byte as stack3's. Two exports
  identical. The verbs self-test over every game as stack3's but Day of
  the Tentacle's: two things 7407 of 7507 (was of 7480: the contract's and
  the card's 27 more, not tried); 0 failed.
- Not done:
  - Dr. Fred's talk (room 29, 222): its scripts give it back to his lab's
    own verb script (207, not the game's), and one choice's cut-scene
    shows room 68 and goes on in a room of none; the talks export takes
    neither, so it is not exported and bit 37 (his word) is never set in
    play.
  - 439 is not touchable in room 43 in the new engine, so its row plays
    only in the export.
  - The diamond's delivery (global 8) is recorded only as far as the way
    to room 29: bit 40 (global 9's 216) is not left. The television's
    advertisement (bit 39) is not checked.
  - Laverne's part (593, bit 10) and global 30 are not played.
- Stacked in stack4 (0334 to 0342 on the live tree through 0333): built at each step with test_panel, test_world, test_stage and test_talks passing (ASan/UBSan); at the end every game exported twice, identical (1138 files; every game's files but The Dig's, the Last Crusade's, Loom's, Monkey Island 2's and Day of the Tentacle's byte for byte as the live export), and the verbs, doors and tour self-tests on it passing tools/test_sandbox_engine.py's checks of them. The kept row of bit 40 (the delivery's, global script 8's) is taken out: nothing in this patch sets it, so it kept nothing; test_panel's case no longer asks for it. (No comes-back row of global script 8 is in this patch.) kWorldLateCarried and kWorldValueAlsos merged by hand after 0336's and 0338's rows. Verbs: Day of the Tentacle's things 12 of 12, two things 7407 of 7507.
- Tests: the verbs self-test's "Day of the Tentacle's things" 12 of 12. A
  twelfth case where the export has the rows (tentacle-v45):
  - the contract carried, 221 at 1 (as 439 would leave it);
  - put in room 7's 24 without the word: nothing; with it (bit 37 set, as
    his talk would leave it): used up, 221 at 2, bit 38, through a save and
    a load;
  - the telephone picked up without the number: no order; with bit 39 and
    the card: bit 331, room 29, through a save and a load.
  tools/test_sandbox_engine.py gates twelve cases on tentacle-v45 (rooms 37
  and 43 too). test_panel (a new case: the rows, kept values, the
  cut-scene's row; 0319's case allows the telephone's thing carried too),
  test_world, test_stage and test_talks under ASan/UBSan: all pass.
  Mutations, each caught (the Python gate: the twelfth case's rows not
  filed): the mailbox's cut-scene row dropped, its `also` (the word)
  dropped, the telephone's card not needed.
  Not run here (coordinator's): tools/test_sandbox_engine.py whole,
  test_startup, the data suite.
  Not tested on an iPhone.
- Integrated (0334 to 0342 stacked on 0333): build, the portable unit
  tests, test_startup, two full exports byte for byte the same (only The
  Dig's, the Last Crusade's, Loom's, Monkey Island 2's and Day of the
  Tentacle's files changed), the data suite (50 of 50, with the story
  differential against stock 2.9.1 now built) and test_bootstrap. Not
  tested on an iPhone.

## Patch 0342 — Monkey Island 2's Part I's end played as a player plays it in the new engine: Largo in his room with the voodoo doll carried, the pins used on it there, the voodoo lady's talk after it (monkey2 export version 43)

From 0331's survey, against the original's scripts (read with descumm,
nothing copied). Stacked on 0341 (written on the live tree through 0333).
- What the original does. Largo's room (13): its entry, with the voodoo doll
  (117) carried and bit 56 clear, starts its local scripts 201 to 204 (Largo,
  actor 6, back in his room). The pins (118) used on the doll hand on to its
  verb 23: in room 13 that plays local 200, Part I's ending (a cut-scene:
  bit 56 at once, Largo driven off, his lines and the one played's), which
  sets 535 and takes the one played to the voodoo lady's place (room 21);
  its entry with 535 begins her talk 206 (which clears 535 first) instead of
  204. Elsewhere, or with 56 set, the doll's line.
- New engine, before. Largo was never in his room; the pins on the doll were
  its line everywhere (the pins carried in no answer of two); her talk after
  the ending was none. Part I could not be ended.
- Now (catalog, export). kWorldCastWhiles: one of a game's cast in a place
  only while a value is so (kept, or things carried) and `unless` is not;
  the new engine puts them on its stage so. The pins carried in the answers
  of two (kWorldLateCarried, from where its game gives them when its place
  lists them not, as a talk's `gives`). The pins on the doll a row of
  kWorldValueReaders needing Largo (kWorldPersonThing + 16, his actor 6,
  kWorldCastActors) by bit 56: played, it takes the one played to room 21,
  its way recorded (0316's arrival's talk). kWorldGoesWith: a value an
  answer's way into a place leaves set where that place's entry clears it
  at once (535, the export seeing it cleared already: kept with that answer,
  else warned, tools/export_worlds.py failing). The voodoo lady's talk read
  by 535 too (a fourth further value: Talks::kMostAlso 4, was 3, ways of
  beginning 32, was 16; files of before read as before). A talk's step giving a thing of another place that a talk
  reads carried (kWorldCarriedValues) gives it from that place's room (the
  doll, room 13's), in a game of kWorldTalkTouches. Largo gone by 56
  (kWorldCastGones). Bits 56 and 535 kept.
- Now (new engine). Those of kWorldCastWhiles on the stage while so. (The
  pins on the doll take the one played to room 21 by 0331's answer of two
  by a value kept that goes to another place: nothing more needed.) The
  comment of 0328's row of kWorldKeptValues on its own line again (0330
  left it on 0330's).
- Survey, not done: bit 341, the juju bag and her other talk (207). 341 is
  set only by the cartographer's room 8's local script 205, which counts the
  four pieces of the Big Whoop map carried (700, 519, 424, 200): a later
  part's, not Part I's end (0331's survey had it set by the ending: wrong);
  the juju bag (her choice 127, bits 342 and 259) and 207 follow it. Her talk
  206's own way on (the book it gives, 302, and Part II) not traced; the
  ending's cut-scene's lines said as an answer's, its pictures not shown as
  a film.
- Stacked in stack4 (0334 to 0342 on the live tree through 0333): built at each step with test_panel, test_world, test_stage and test_talks passing (ASan/UBSan); at the end every game exported twice, identical (1138 files; every game's files but The Dig's, the Last Crusade's, Loom's, Monkey Island 2's and Day of the Tentacle's byte for byte as the live export), and the verbs, doors and tour self-tests on it passing tools/test_sandbox_engine.py's checks of them. Merged by hand after 0341: the version comment (as one more "from 0342" clause) and line, kWorldLateCarried, kWorldKeptValues (the 0328 comment moved to the row it names, as this patch has it), kWorldValueReaders after 0340's; in tools/ export_worlds.py's list and test_panel's case after 0341's. Verbs: Monkey Island 2's Largo's things 7 of 7, two things 8342 of 9874.
- Tests: the verbs self-test line "Monkey Island 2's Largo's things" (7 of 7,
  was 6 of 6): with the doll and the pins carried, Largo in his room; the
  pins used on the doll: 56, the one played in the voodoo lady's place, her
  talk begun by 535 and 535 let go; through a save and a load Largo gone from
  his room and from Woodtick; the pins on the doll again there, its line,
  nowhere taken. tools/test_sandbox_engine.py's check gated on monkey2-v43
  (seven cases). test_talks (ASan/UBSan, TSan), test_panel (a new case: the
  cast while a value is so, a way's value, the rows above; 0311's check of a
  row needing one of the cast now allows Use with a second and one there by
  kWorldCastWhiles), test_world, test_stage, test_startup (36 of 36). A full
  export: every file of every other game byte for byte as live (0333)
  leaves it (1131 files); Monkey Island 2's things file 9874 records of
  two things (was 9125: the pins carried, 749 more not tried by the verbs
  check, with no picture to carry them by); its talks file by 535 too.  (Before the
  rebase onto 0333, every other verbs line as with 0330's worlds but Monkey
  Island 2's two things' count and given through, 114 and 51, was 112 and
  51; rebased, the verbs self-test passes.) The python check run
  on the verbs output and changed five ways: each caught. Mutations (before the rebase)
  caught by the verbs line: the cast while a value is so not put on the
  stage, the way's value not kept; one change found needless so (an arrival's further
  values not put back: its talk clears 535 itself) and taken out. Not
  tested on an iPhone.
- Integrated (0334 to 0342 stacked on 0333): build, the portable unit
  tests, test_startup, two full exports byte for byte the same (only The
  Dig's, the Last Crusade's, Loom's, Monkey Island 2's and Day of the
  Tentacle's files changed), the data suite (50 of 50, with the story
  differential against stock 2.9.1 now built) and test_bootstrap. Not
  tested on an iPhone.

## Patch 0343 — Full Throttle's opening as a player plays it in the new engine: the bartender's keys, the bike ridden out to Mo's garage; the bar, the junkyard and the road surveyed (ft export version 35)

Stacked on 0342 (written on the live tree through 0333). Every number was read with descumm from
the user's copy. Nothing was copied.

### What was wrong
The opening's places (the alley 10, outside the Kickstand 6, the bar 7) had
no way on into the rest of the game. In the original:
- The hand on the bartender (room 7, 80) starts global script 68. That is a
  cut-scene in his close-up (room 77) and back. It ends with the keys (59,
  an object of room 6 that only the inventory uses) picked up, him
  untouchable and his other object (85) touchable.
- The keys used on the bike (room 6, 60) ride out. So does the hand on the
  bike with the keys carried. The keys' verb 7 and the bike's verb 9 both
  hand on to the bike's 44. That runs local 2001, then global 64 (a film),
  79 and 82. Script 82 is the road, room 13, outside a cut-scene. Its
  INSANE is the ambush ride, not a fight. Then come 81 (the crash) and 280
  (through rooms 1 and 16), ending in Mo's garage (room 17).

The new engine played none of this:
- **Bit 104 was left set.** The bartender's idle script (local 2003) sets
  it while he wipes the bar and clears it a few waits later. The export's
  arrival stops the place's scripts, so the bit stayed set. Each of his
  answers waits for it to clear, so only Ben's first line was recorded (his
  Look had 1 line, not 2). His hand's scene never began, and its record was
  that one line.
- **The scene is lost even with the bit clear.** It leaves the place in a
  cut-scene, so a plain answer is not recorded.
- **The keys were never given.** They have no picture in any place and no
  name of their own, so nothing could carry them.
- **The bike's ride was never played,** so nothing linked the bar to Mo's
  garage.

### Now
**common/scummverse_world_catalog.h:**
- **kWorldLetGoValues** `{7, 7, 0x8000 + 104, 0}`: the export lets go of
  the bar's bit 104 on arriving.
- **kWorldValueReaders** gains three Full Throttle rows. None reads a value:
  - the bartender's hand (7, 80);
  - the keys used on the bike (6, 60, `with` 59);
  - the hand on the bike while the keys are carried (`kWorldAlsoCarried`
    + 59).
- **kWorldComesBacks** gains a row for global script 68, the bartender's
  scene. Its `var` and `value` are 0: a row may now leave no value kept, and
  is then played on whatever is kept.
  - The ride needs no row. It leaves room 6 for the road outside a
    cut-scene, so it is played on as any answer that goes elsewhere, until
    it settles in Mo's garage.
- **kWorldLateCarried** `{7, 59}`: the keys, given only by the bartender's
  row.
- **kWorldNamedAs** (new): a thing carried with no name and no picture,
  named as another thing of its game is named in a room. The export reads
  that name there. The keys are named as room 7's 83, the keys he hands
  over: `{7, 59, 7, 83}`.
- **worldExportVersion:** Full Throttle 34 to 35.

**engines/scumm/scummverse_world_export.inc:**
- **The name:** each place's arrival in the unlisted names' pass sets the
  name of a kWorldNamedAs row. A row left unnamed is warned about.
- **The keys held:** one named so counts as pictured for a game whose box
  holds things. So the answers of two are played with the keys held, and
  the things file gets the keys' name icon.
- **Comes-backs with `var` 0** are played whatever value is read. No such
  row existed before.

**engines/scummverse/sandbox.cpp:**
- **The two-things self-test** carries a kWorldNamedAs thing from the place
  that a row of kWorldValueReaders gives it in. Its records with the keys
  held are now tried; before, 9 of them were counted "not tried".
- **New verbs case: ftThingsPlayed.**

The door map is unchanged. tools/world_maps.py is untouched.

### Results
**Full Throttle's things file:**
- **Its opening:** 6 answers by a value kept (was 0):
  - the bartender's scene: 16 lines, the keys given, him untouchable, 85
    touchable;
  - the keys on the bike: the keys used up, the bike untouchable, the one
    played going to room 17 at 196,156;
  - the hand on the bike with the keys: the same ride.
- **The bartender:** his Look now says its 2 lines (was 1). His hand's
  one-line record is gone, and 85 has its own 4 answers.
- **Records of two:** 27 (was 18). The keys' usual answer and their uses on
  room 7's piano and the bartender and room 10's dumpster and door are
  new.
- **Icons:** one more, the keys by their game's name.
- **Unchanged:** its scenes, characters and verb panel are byte for byte as
  before.

**Exports:**
- **Two exports of Full Throttle** with this patch's binary are byte for
  byte the same.
- **Every other game,** exported with the base binary and with this patch's
  binary before its last change: byte for byte the same.
  - That last change only dropped the redundant road row and lets a
    comes-back row leave no value; neither touches another game's rows.
  - The final binary's Full Throttle export is byte for byte that binary's.

### The opening surveyed (not fixed here)
- **The bar's door** (6, 55). The original opens it only once kicked (its
  boot, local 2002, sets its state). The new engine goes through it as a door
  of its map.
  - This is a short cut, not a dead end.
  - The bar's "fixed your door" scene (local 2016, bit 208) is not played.
- **Riding without the keys.** The hand on the bike without the keys plays a
  cut-scene (global 65, through room 92), which is still not recorded. The
  plain rules answer instead.
  - The hand's ride lets go of the keys in the original (the bike's 44 sets
    their owner to 0). The new engine keeps them carried after that ride.
  - Nothing more uses the keys: the bike is untouchable then.
- **The junkyard** (rooms 26, 27, 28 and 91):
  - **What works:** the gas gate's lock picked (26, 178, with the lockpick),
    the lock shown and taken, and the meat on its wrecks.
  - **The chain is a door.** The junkyard gate's chain (27, 187) is a door of
    the map into room 91. So the gate's lock (188) and the hanging from the
    chain (local 2009) are passed over.
  - **Not recorded:** the parts pile (91, 456), the magnet (461) and the
    door (462) have no answers recorded. Nor do the crane's cab's four
    objects (room 28).
  - **The forks are the dead end that remains.** The pile gives them (global
    86 with 189) only once bits 96, 99 and 101 are set. The dog's cut-scene
    (global 267, three films) sets 100. The cab's local scripts (2011, 2012
    and 2023) set 96, 99 and 101. Those are the crane's own controls, which
    the new engine does not play.
  - **Conversations:** Mo's and Todd's talks are unplayed. Full Throttle has
    no kWorldTalks rows.
- **The road and the bike fights** (INSANE):
  - **The opening ride** is an INSANE sequence but not a fight. The export
    passes it over (as all films), and its script goes on to the crash. That
    is how this patch rides it.
  - **Every later ride** goes through global 82 to the road's fights and
    choices: array 233's results pick where the ride ends (rooms 130, 45,
    43, 47, 144, 20, 12). These need the bike fixed (forks, torch, gas),
    which already stops at the forks above.
  - **So the fights block** everything past Melonweed: the mine road, Vulture
    Rock, the derby and the finale (story areas 47, 53, 56, 174, 12). They
    are reached only by the menu of places, not by playing on.

### Tests
**The verbs self-test, new line "Full Throttle's opening": 2 of 2,** all
through the game's own controls:
1. **The bartender:**
   - taken by the hand through his coin: his scene's lines said to the
     last;
   - the keys carried by their name (named);
   - him untouchable and his other object touchable;
   - kept through a save and a load;
   - his other object taken by the hand: no keys given twice.
2. **The bike:**
   - the hand on it without the keys: here still;
   - the keys held from the skull (a right click, a tap on their cell) and
     tapped on the bike: in Mo's garage, the keys used up;
   - kept through a save and a load, the bike gone from the Kickstand;
   - the hand on it with the keys: the same ride.

16 lines said in turn, 2 kept, 0 failed. "Full Throttle two things": 27 of
27 (was 18 of 18 on the old export, and 18 of 27 before the self-test
carried the keys).

**The other self-test lines:** every line of the verbs self-test is as on
the base export with the base binary, except Full Throttle's and two later
ones.
- **Full Throttle's own lines:** 1155 of 1176 records (21 away: the
  bartender's other object, untouchable until his scene).
- **Two later lines move:**
  - The Curse of Monkey Island's two things: 798 of 848 (was 791; 7 fewer
    "where no tap finds it").
  - Monkey Island's sword fighting: 58 fights (was 23; still 5 of 5, 16
    comebacks, 0 failed).

  These follow from what Full Throttle's records of two now play before
  them (27, was 18). The final binary on the old export gives the old
  counts, and two runs of the base binary agree, so the runs are
  deterministic.

Exit 0, PASS.

**tools/test_sandbox_engine.py:** a new check gated on ft-v35 and rooms 6, 7
and 17 exported. It wants:
- the opening line with every case played and kept, at least 10 lines, and
  0 failed;
- every record of two tried, at least 27.

An older export wants only the line with 0 failed. The check was run on
this patch's verbs output (passed) and on the final binary's run over the
old export (passed: 0 of 0).

**test_panel** (ASan/UBSan) has a new case:
- the let-go row, the three rows (none a door), the two comes-backs;
- room 17 a place of the door map;
- the keys carried late once and named as 83;
- Full Throttle at version 35.

0312's let-go count and 0319's also-carried list now include Full
Throttle's rows. 0319's comes-backs check allows `var` 0 with `value` 0.

test_world and test_stage pass under ASan/UBSan.

### Mutations
Each was caught. One more was not caught, and showed a row to be
redundant: with an earlier draft's `via` row for the road removed, the ride
still went to Mo's garage, so this patch has no such row.

| Mutation | Caught by |
|---|---|
| The bar's let-go row removed | the verbs case (his scene's lines not said to the last) and the python check |
| The keys named in the wrong room | the verbs case (the keys not carried by their name) and the python check; test_panel |
| The export not counting a named thing as pictured | the python check: two things 18 of 18 |
| The bartender's comes-back row naming another script | the python check (the rows not filed: 0 of 0 cases) |
| The self-test not carrying the named keys | the python check: 18 of 27 |
| The version back at 34 | test_panel |
| A stray Full Throttle row of kWorldValueReaders | test_panel |

### What was run, and what was not
- **Run** with a scratch null build of the live tree through 0333, with
  this patch.
- **Not run:** tools/test_sandbox_engine.py as a whole, test_startup and
  the data suite.

- Stacked in stack5 (0343 to 0355 on the live tree through 0342): kWorldExportVersion's comment and line, kWorldLateCarried, kWorldComesBacks and test_panel merged by hand after 0334's to 0342's rows; nothing renumbered. built at each step with test_panel, test_world, test_stage and test_talks passing (ASan/UBSan); at the end every game exported twice, identical (1140 files; every game's files but Full Throttle's, The Curse of Monkey Island's, The Dig's, Day of the Tentacle's, Monkey Island 2's, Loom's and the Last Crusade's things and talks files byte for byte as the live export), and the verbs, doors and tour self-tests on it passing tools/test_sandbox_engine.py's checks of them (Full Throttle's opening 4 of 4, The Curse of Monkey Island's things 1 of 1, The Dig's 5 of 5, Day of the Tentacle's 14 of 14, Monkey Island 2's Largo's 8 of 8, Loom past the waterspout 3 of 3 and its Crystalgard 2 of 2, the Last Crusade's 13 of 13; the tour 776 stops, every place, no close-up to add to its list).

Not tested on an iPhone.
- Integrated (0343 to 0355 stacked on 0342): build, the portable unit
  tests, test_startup, two full exports byte for byte the same, the data
  suite (50 of 50, the story differential against stock 2.9.1 among
  them) and test_bootstrap. Not tested on an iPhone.

## Patch 0344 — The Curse of Monkey Island's Part I and Plunder Island's start surveyed; the Voodoo Lady's pin taken through the cut-scene its hand shows (comi export version 33)

Stacked on 0343 (written on the live tree through 0333). Every number was read with descumm from the
user's copy; nothing was copied.

### The survey
Part I (LeChuck's ship), then Plunder Island as Part II begins. Checked
against the original's scripts and the new engine's export.

**Part I: the gun deck, room 9.** In the original:
1. The small pirate (277) is Wally in disguise. His talk (local script
   2004) ends in 2009, which:
   - shows Wally (288) and his hook (280);
   - takes the small pirate away;
   - swaps the cannon 276 for 289;
   - sets bit 167.
2. The hook used with the ramrod (279) makes the gaff (281).
3. The cannon (289), still tied, opens the aiming game in room 10. Hitting
   its four targets (array 467) starts global script 132. That script sets
   bit 159 and puts Guybrush at the gunport (278).
4. The gunport leads outside the hull, room 11 (global scripts 133 and
   134). With bit 159 set, its debris (334) is shown there. The gaff used
   on the debris gives the cutlass (335) and the skeleton arm (336), by
   local script 2010.
5. The cutlass cuts the cannon's rope (282, local script 2016). The
   cannon fired then sinks the ship (global script 131), which leads to
   LeChuck's hold, room 12.
6. In room 12, the porthole (342, local script 2005) takes the ring and
   starts global script 141. That script leads to Danjer Cove (room 14).

**In the new engine, Part I can't be played past step 1:**
- **The talk.** The export plays no talk of a later game (version 7 or 8).
  An attempt for this one, kept out of this patch, was not finished:
  - with COMI's choices tapped through its verb script 13 (500 to 539 into
    variable 255), the talk's graph had more than 1024 menus;
  - its menus are told apart by many bits: 111 to 114, 182, 185, 187, 188,
    190 to 192, 194 and 205;
  - two counters of its answers, 494 and 497, run 0 to 3;
  - only 115, 119, 186, 189, 193 and 197 are asked-once bits.

  So the hook, Wally and cannon 289 are never shown.
- **Room 10** has no answers at all (it is the aiming game).
- **Room 11** is not exported. Its own entry shows nothing to use there
  until bit 159 is set.
- Room 12 is reached only from the story areas menu ("Buried treasure").
  Its porthole is a plain door to room 14. The ring is kept, where the
  original takes it.

**Plunder Island's start.** The export's runs that leave their place were
listed at debug level 2: 30 runs, 0 recorded. Plunder Island's are:
- **Room 30, the Voodoo Lady's shop: the pin (707).** Its hand starts
  global script 223 (see below). Its answer was dropped as "a cut-scene",
  so the pin was never carried. The later parts' places use the pin (rooms
  54 and 75, and every later part's start in global script 71). This is a
  dead end.
- **Room 16's hideous portrait (455).** Looking at it shows its close-up,
  room 17, which has no things. Not a dead end.
- **Room 22's mysterious door (591).** Guybrush goes in and comes out, by
  local script 2006 and counter 522. Nothing is changed. Not a dead end.

### What was wrong
The pin's hand starts global script 223, which:
- picks the pin up;
- shows room 72 a while, with one line by someone there;
- loads the shop again.

The export's answers of one thing stopped as the room changed. It counted
the answer as leaving the place in a cut-scene, and dropped it.
kWorldComesBacks already plays such a cut-scene on through its rooms and
back (0319), but only for runs with a value kept.

### Now
**common/scummverse_world_catalog.h:**
- **kWorldComesBacks** takes a row whose `var` is 0 (no value): an answer
  of one thing's cut-scene. The Curse's row is `{9, 223, 0, 0, 0, 0}`. The
  other games' rows all keep a value, so they are unchanged.
- **worldExportVersion:** The Curse 32 to 33.

**engines/scumm/scummverse_world_export.inc** (scummverseExportOwnAnswers):
- Such a run is played on through the rooms it shows, not skipped, its
  lines heard.
- It plays until it has settled back in the place: no cut-scene, the hold
  back, the one played standing there, ten frames on end; at most 2400
  frames.
- It is then recorded as one that stays.
- One that does not come back is warned ("..., kWorldComesBacks)").

**tools/export_worlds.py:**
- That warning, and 0319's for runs with a value, end ", kWorldComesBacks)".
  The check looked for "(kWorldComesBacks)" and so never caught either. It
  now looks for "kWorldComesBacks)". A bug since 0319.

**engines/scummverse/sandbox.cpp:** no new mechanism (the pin's answer
plays as any taken thing's). It has the new self-test case below.

### Results
- **The Curse's things file:** 2827 answers of one thing (was 2825); the
  pin's hand from pictures 0 and 1 is taken now, with its line. Its
  answers of two: 856 (was 848), the pin among the 26 things that can be
  carried (was 25).
- **Its other files** are byte for byte as with 0333's binary, the marker
  aside (comi-v33).
- **Two exports of The Curse** are identical.
- **Every other game:** every game exported with this binary (1143 files):
  each of the 1130 files that build/worlds (0333's export) has is byte for
  byte the same, but The Curse's things file. Its marker is comi-v33.

### Tests
**Verbs self-test, a new line "The Curse of Monkey Island's things": 1 of
1.** It checks, in room 30:
- the pin is a thing of the shop;
- its coin's hand, through its own controls (a press held on the pin, the
  hand lit and let go), plays its answer;
- its line is said as its things file has it (by someone in room 72, told
  over the place);
- the pin is carried once, in its chest, and no longer a thing of the shop;
- it is kept through a save and a load, and is not shown when the shop is
  entered again;
- a second press finds nothing.

**Other lines of the verbs self-test, against 0333's:**
- The Curse's own sentences: 2806 of 2812 (was 2804 of 2810), 75 taken.
- Its two things: 806 of 856 (was 791 of 848), 0 where no tap finds it
  (was 7).
- Its speakers: 150 lines by someone else (was 148).
- Its unanswered verbs whose plain rules change nothing: 6 (was 8).
- Monkey Island's sword fighting: 21 fights (was 23). Its fights go as the
  random draws before it leave them.
- Every other line is the same. Exit 0.

**tools/test_sandbox_engine.py:** where The Curse's export is comi-v33 and
room 30 is installed, it wants that case, a line said and nothing failed.
Run on the verbs output as is (passed) and changed (each failed): one
failed, no case, no line, the line missing. With an older export the case
is not wanted (passed).

**test_panel** (ASan/UBSan) checks:
- kWorldComesBacks' rows: one of no value has a script and nothing else;
- The Curse's row (its only one, the only row of no value);
- its version 33.

test_world (-Werror) and test_stage (ASan/UBSan) pass.

### Mutations, each caught
| Mutation | Caught by |
|---|---|
| The version not bumped | test_panel |
| The row's script 224 | test_panel |
| The row given a value | test_panel |
| The export's play-on of such a row off (re-exported) | the verbs case: 0 of 0; tools/test_sandbox_engine.py's check |
| The play-on given 3 frames, so not back (re-exported) | its warning, caught by tools/export_worlds.py's check; the verbs case: 0 of 0 |
| tools/export_worlds.py's check as before (that warning, and 0319's form of it) | not caught: the reason for its fix |

### What was run, and what was not
- Run with a scratch null build of the live tree through 0333, with this
  patch, on The Curse's exports (two, identical) and every game's.
- The verbs self-test on every game's export (exit 0, 399 s).
- The Python checks were run on its output alone, extracted from
  tools/test_sandbox_engine.py.
- test_panel, test_world and test_stage were run.
- The data suite, the sandbox suite and test_startup were not run.

### Not done
- **Part I's talk with the small pirate (Wally).** Its menus need a way to
  tell them apart by fewer values, or to play it in parts. Until then, Part
  I stops at the start in the new engine.
- **Room 10's aiming game, and room 11 outside the hull.**
- **The ring taken at room 12's porthole.**
- **Plunder Island's talks.** The export plays none for a later game.

- Stacked in stack5 (0343 to 0355 on the live tree through 0342): Full Throttle's bartender's row of kWorldComesBacks (0343) is one of no value too: test_panel's count of such rows is 2 (was 1), the check of rows of no value comi's (a script, nothing else), which 0343's row meets; the export's own answers play 0343's row too (Full Throttle's opening still 4 of 4). tools/export_worlds.py's patterns merged with 0338's and 0342's. built at each step with test_panel, test_world, test_stage and test_talks passing (ASan/UBSan); at the end every game exported twice, identical (1140 files; every game's files but Full Throttle's, The Curse of Monkey Island's, The Dig's, Day of the Tentacle's, Monkey Island 2's, Loom's and the Last Crusade's things and talks files byte for byte as the live export), and the verbs, doors and tour self-tests on it passing tools/test_sandbox_engine.py's checks of them (Full Throttle's opening 4 of 4, The Curse of Monkey Island's things 1 of 1, The Dig's 5 of 5, Day of the Tentacle's 14 of 14, Monkey Island 2's Largo's 8 of 8, Loom past the waterspout 3 of 3 and its Crystalgard 2 of 2, the Last Crusade's 13 of 13; the tour 776 stops, every place, no close-up to add to its list).

Not tested on an iPhone.
- Integrated (0343 to 0355 stacked on 0342): build, the portable unit
  tests, test_startup, two full exports byte for byte the same, the data
  suite (50 of 50, the story differential against stock 2.9.1 among
  them) and test_bootstrap. Not tested on an iPhone.

## Patch 0345 — The Dig: the device pointing at the mound, the bracelet, the tusk and the first engraved rods (dig export version 42)

Stacked on 0344 (written on The Dig's 0335 to 0337 as first made, on the live tree through 0333). Every number was read with descumm from the user's
copy; nothing was copied.

### What was wrong
- **The ramp's clearing (room 21).** The small mound (169) starts
  untouchable, and so does the bracelet (168).
  - Only the wreck's device (155) shows the mound. Its tap in the grid runs
    its verb 3, which starts global script 162. In room 21, 162 runs 167:
    the device points at the mound and makes it touchable.
  - The shovel used on the mound then digs it up (script 171, the mound's
    picture 1).
  - The mound's tap then takes the bracelet (local script 2003, the mound's
    picture 2, a hole).
  - Before this patch, the device's own tap was never played, so the mound
    and the bracelet had no answers.
- **The grave's tusk (room 20, 159).** The shovel used on the grave shows the
  tusk. That reveal comes from an answer of two, which runs after the
  answers of one are played but before the reveals of the answers of two
  are played on. So the tusk was asked for in a gap no loop played, and it
  could never be picked up. The mound's picture 1, left by the shovel, was
  never played from either.

### Now
**common/scummverse_world_catalog.h:**
- **kWorldOwnTapPlaces** `{game, object, room, from}`: a thing carried whose
  own tap plays its answer where it is tapped, with no screen. The device
  row is `{8, 155, 21, 19}`.
- **kWorldAskedBetween** `{8}`: The Dig's export now plays the pictures
  asked for in that gap, and also the picture an answer of two leaves its
  target in.
  - This is gated per game. Made generic, it changed Day of the Tentacle's
    things file, so it is left as it was.
- **worldExportVersion:** The Dig 41 to 42.

**engines/scumm/scummverse_world_export.inc:**
- **Own taps in a place:**
  1. The one played arrives in the place as a player arrives
     (`arriveOnce(..., true)`). The game's script reads where actor 3
     stands; with the plain `arrive`, script 162 took its "elsewhere"
     branch and loaded room 2.
  2. The thing is carried as the game files a pick-up (`setOwnerOf`).
  3. Its verb is run alone until it ends.
  4. It is filed as an answer of one thing of the place, and what it
     reveals is played on. If it can't be recorded, the export warns.
- **For kWorldAskedBetween games:** the answers of two's reveal loop starts
  where the one-thing loop ended, so nothing asked for in between is lost.
  Each answer of two's target is also played on from the picture it
  leaves.

**engines/scummverse/sandbox.cpp / sandbox.h:**
- **ownTapHere:** when a thing in the grid has a record for the current
  place, its tap plays that record instead of holding the thing. The record
  gives its lines in turn, what it sets, and what it makes touchable or
  untouchable. The box shuts with nothing held. Everywhere else the device
  is held as before.
- **Self-test exclusions:** these records are left out of the own-sentences,
  door and goes self-tests, as calls and completions are.

### Results
- **Every other game's files:** byte for byte the same as with the 0337
  binary (all exported with both).
- **The Dig:** only `dig-things.svo` and the version marker change. The new
  answers are:
  - the device at 21 (making 169 touchable);
  - 169 from pictures 1 and 2 (the bracelet given from 1);
  - 159 taken.
- **Two exports of The Dig** are identical.

### Tests
**Verbs self-test, "The Dig's things": 5 of 5**, 32 lines, 5 kept. Its last
case now also:
- **In the grave's clearing:** after the jaw bone, the tusks are untouchable
  and the tusk shows; the tusk is taken.
- **In the ramp's clearing:**
  1. The device is tapped in the grid: its line is said, nothing is held,
     the small mound shows and the device is kept.
  2. The shovel digs the mound up (picture 1).
  3. The mound's tap takes the bracelet (picture 2), kept through a save
     and a load.
- **The first engraved rods:** the orange rod in the cavern view (room 24,
  213) and the red rod in the museum (room 34, 264) are taken there and
  kept through a save and a load. Both rooms are entered directly: no door
  leads there from the first chamber's group.
- It passes with the new binary on 0337's export (v41) too: those steps are
  then skipped.

**Other checks:**
- tools/test_sandbox_engine.py: at dig-v42 it wants rooms 24 and 34
  exported, and its PASS line names the new steps. Its Dig blocks pass.
- test_panel (ASan/UBSan) gains "The Dig's device's own tap at the ramp's
  clearing and its pictures asked for between in the catalog", which checks:
  - the row;
  - both of its places are in the map;
  - no screen own tap for the device;
  - The Dig the only kWorldAskedBetween game;
  - version 42 on.
- test_world (-Werror) passes.

### Mutations, each caught
| Mutation | Caught by |
|---|---|
| ownTapHere off | the verbs case: "the device's own tap at the ramp's clearing not played as its record has it" |
| The export arriving not as a player (re-exported) | the verbs case: the same failure |
| kWorldAskedBetween ignored (re-exported) | the verbs case: "the grave's tusk not taken once the grave is dug" |
| The answer of two's after picture not played on (re-exported) | the verbs case: "the bracelet not taken from the mound dug up" |
| The row's `from` changed | test_panel |
| The version not bumped | test_panel |
| Another game added to kWorldAskedBetween | test_panel |

### What was run, and what was not
- A scratch null build was run on The Dig and the mansion (exported twice)
  and on every other game.
- The Python checks were run on the verbs output, not the whole suite.
- The data suite and the sandbox suite were not run.
- The verbs run's mansion lines are the same as before; see 0337's doc.

### Not done
- **The light bridges (room 31).** The lens (253) already has answers
  turning it through its three pictures, and the bright light (252) is a
  door to The Dig's world map (77). How the lens should open or close that
  way was not modelled.
- **The creature.** The pool's dead and sea creatures (room 32, 257, 826,
  827) start untouchable, and what shows them was not traced.
- **Cocytus past the first chamber's group.** It has no door from rooms 15
  to 21 to the rest of the map; the rods' rooms are reached here only by
  entering them.

- Stacked in stack5 (0343 to 0355 on the live tree through 0342): The Dig's own numbers renumbered to the live tree's (its 0340 and 0342 as 0336 and 0337) in added lines. built at each step with test_panel, test_world, test_stage and test_talks passing (ASan/UBSan); at the end every game exported twice, identical (1140 files; every game's files but Full Throttle's, The Curse of Monkey Island's, The Dig's, Day of the Tentacle's, Monkey Island 2's, Loom's and the Last Crusade's things and talks files byte for byte as the live export), and the verbs, doors and tour self-tests on it passing tools/test_sandbox_engine.py's checks of them (Full Throttle's opening 4 of 4, The Curse of Monkey Island's things 1 of 1, The Dig's 5 of 5, Day of the Tentacle's 14 of 14, Monkey Island 2's Largo's 8 of 8, Loom past the waterspout 3 of 3 and its Crystalgard 2 of 2, the Last Crusade's 13 of 13; the tour 776 stops, every place, no close-up to add to its list).

Not tested on an iPhone.
- Integrated (0343 to 0355 stacked on 0342): build, the portable unit
  tests, test_startup, two full exports byte for byte the same, the data
  suite (50 of 50, the story differential against stock 2.9.1 among
  them) and test_bootstrap. Not tested on an iPhone.

## Patch 0346 — Day of the Tentacle's Dr. Fred's talk, the stamp, the television and the diamond delivered in the new engine (tentacle export version 46)

From 0341's "not done", against the original's scripts (read with
descumm, nothing copied). Stacked on 0345 (written on 0341 as first made, on the live tree through 0333).
- What the original does:
  - Dr. Fred's talk (room 29, 222):
    - With the contract carried, once he has been talked to (bit 198), his
      lab's local 202 gives two menus. Choice 123, then any choice there,
      plays local 210, which sets bit 37 (his word).
    - 210 puts Bernard in room 0 (off the stage, to sign) during its
      cut-scene.
    - The talk then gives the player back to the lab's own verb script
      (207), not the game's.
    - His first talk (local 201) calls global 85. 85 saves the game, shows
      a chapter card in room 68 (global 147), and loads the save back.
    - His actor is placed only by the lab's entry (local 206), with him in
      his lab (223 at 29) and 256 not 29.
  - The stamp: the disappearing ink (room 30, 251) used on the stamps (room
    42, 428) plays global 66, whose cut-scene goes on to room 43. There it
    clears the stamp's (439) untouchable class. (In v6 `setClass` a class
    without 0x80 clears it; 0341 had that backwards.)
  - The television (room 30, 249), used or looked at while on (bit 41),
    plays global 48: its advertisement, bit 39.
  - The diamond: the telephone's order (0341) plays global 8, the
    delivery through rooms 36 and 69 to 29. Global 8 begins its cut-scene
    without an override; it then starts global 9's 216 branch, which sets
    bit 40.
- The talks export (engines/scumm/scummverse_world_export.inc):
  - A talk given back to its place's own verb script is over, as one given
    back to the game's (kWorldPlaceVerbs: room 29, 207).
  - A game's own save-and-load-back is played as loaded back at once, as
    0318 does for games of icons (kWorldTalkReloads: Day of the Tentacle).
  - The one played off the stage (room 0) in a cut-scene of the talk's
    place: played on.
  - Every kWorldTalkBegins row of the talk written, not only the first:
    Dr. Fred's two, 223 at 29 and 256 at 0.
- The things export:
  - kWorldComesBacks' new `keeps` (with `to`): what that row's cut-scene
    leaves of `to`'s things is listed too. Before, a room arrived in had
    only its entry's.
  - A cut-scene begun without an override (none named on the cut-scene
    stack) is matched to the global script of a kWorldComesBacks row that
    holds a cut-scene.
- Catalog rows (common/scummverse_world_catalog.h):
  - kWorldTalks: Dr. Fred's, reading bit 198, also the contract carried
    (kWorldCarriedValues) and bit 37.
  - kWorldValueReaders: the ink on 428 by bit 66; the television's Use and
    Look by bit 41.
  - kWorldComesBacks: global 66 (bit 66, to room 43, keeps); global 8
    (bit 40, to room 29). The rows before it get `keeps` 0.
  - Kept: bits 66 and 198.
  - The global 8 row 0341 had dropped is back, and now works.
- Results:
  - Dr. Fred's talk is exported (51 menus more in the talks file). Opened
    with the contract carried and bit 37 clear, it gives menu 49. Choice
    123 leads to menu 50, and each of 50's four choices leaves bit 37 at 1.
    Every Day of the Tentacle talk passes the export's check.
  - The ink on the stamps goes to room 43 (153,84). It leaves bit 66, and
    room 43's 437, 438 and 439 as global 66 leaves them: 439 touchable,
    picture 0.
  - The television on: its advertisement, bit 39.
  - The telephone's order now plays the delivery (lines 10 to 16, room 36's
    things). It leaves bits 331 and 40, the one played in room 29.
  - Every game's files byte for byte as 0341's but Day of the Tentacle's
    things and talks files (two full exports of all games identical).
  - The verbs self-test over every game, 0 failed, as 0341's except:
    - Day of the Tentacle's records: 4161 of 4336 (was of 4322: the new
      rows, not tried).
    - Its things: 13 of 13 (was 12).
    - The Curse of Monkey Island two things: 798 of 848 (was 791). Its
      files are unchanged. The same binary on 0341's worlds gives 791, so
      this comes from the 14 more Day of the Tentacle records run before it
      (the random draws and strolls they leave), not from this patch's
      code.
- Not done:
  - Dr. Fred's thing (222) is untouchable in room 29 as exported (he is not
    in his lab at the start). He gets there by globals 44 (room 29's 218)
    or 64 (room 40's 402), and wakes by his coffee (room 27's 197 or 198,
    global 43, which also sets bit 198). None of these are exported, so in
    the new engine his talk is not begun by tapping him yet. The self-test
    begins it as that tap does.
  - The chapter card (global 147 in room 68) is not shown.
  - Laverne's part (room 57's plug 593 and 594, bit 10) does not fall out:
    - it needs room 53's local 201 (bit 22), 203 (545 at 1) and Laverne's
      var219 states;
    - its plug (593) is used on 594 as two things of the place, which the
      export does not pair.
    So the ending (global 30) is not played either.
- Tests:
  - The verbs self-test's "Day of the Tentacle's things" is 13 of 13. Its
    thirteenth case, where the export has the rows (tentacle-v46), plays in
    order:
    - the ink used on the stamps (room 43, bit 66, 439 touchable);
    - the contract used on the stamp (221 at 1);
    - Dr. Fred's talk (bit 198 set as his coffee would leave it), choices
      123 then 120: bit 37;
    - the mailbox: bit 38;
    - the television on (bit 41 set as 253 used with 26 leaves it), looked
      at: bit 39;
    - the card carried, the telephone: bits 331 and 40, room 29;
    - through saves and loads.
  - tools/test_sandbox_engine.py gates thirteen cases on tentacle-v46
    (rooms 42 and 43 too).
  - test_panel: a new case (the rows, both comes-backs, the talk and its
    begins, reloads, the lab's verb script). 0332's and 0319's cases now
    allow Dr. Fred's rows. test_world, test_stage and test_talks: all pass
    under ASan/UBSan.
  - Mutations, each caught:
    - global 8's comes-back row dropped (the thirteenth case: bit 40);
    - `keeps` 0 (the stamp not touchable in room 43);
    - the room 0 play-on dropped (Dr. Fred's talk not exported);
    - his begins rows dropped (likewise);
    - kWorldTalkReloads emptied: the self-test still passes (the contract
      path does not reach the card), but the export warns "a talk that
      leaves its place 222" and tools/export_worlds.py fails on it.
  - Not run here (coordinator's): tools/test_sandbox_engine.py whole,
    test_startup, the data suite.
- Stacked in stack5 (0343 to 0355 on the live tree through 0342): Renumbered 0341 to 0346 and its own 0337 to 0341 (the contract, as landed). kWorldCarriedValues' row of the contract is the fourth, kWorldCarriedValue + 3 (was + 2: 0342's voodoo doll holds row 2). The kept row of bit 40 (the delivery's), taken out of 0341 as it landed, is back here with the delivery's row of kWorldComesBacks that sets it. kWorldComesBacks' `keeps` given to 0343's and 0344's rows too (0). built at each step with test_panel, test_world, test_stage and test_talks passing (ASan/UBSan); at the end every game exported twice, identical (1140 files; every game's files but Full Throttle's, The Curse of Monkey Island's, The Dig's, Day of the Tentacle's, Monkey Island 2's, Loom's and the Last Crusade's things and talks files byte for byte as the live export), and the verbs, doors and tour self-tests on it passing tools/test_sandbox_engine.py's checks of them (Full Throttle's opening 4 of 4, The Curse of Monkey Island's things 1 of 1, The Dig's 5 of 5, Day of the Tentacle's 14 of 14, Monkey Island 2's Largo's 8 of 8, Loom past the waterspout 3 of 3 and its Crystalgard 2 of 2, the Last Crusade's 13 of 13; the tour 776 stops, every place, no close-up to add to its list).
  - Not tested on an iPhone.
- Integrated (0343 to 0355 stacked on 0342): build, the portable unit
  tests, test_startup, two full exports byte for byte the same, the data
  suite (50 of 50, the story differential against stock 2.9.1 among
  them) and test_bootstrap. Not tested on an iPhone.

## Patch 0347 — Monkey Island 2's Part II's end as far as it falls out in the new engine: the four pieces of the map to Big Whoop given to Wally, the voodoo lady's love potion, the juju bag, her talk after it (monkey2 export version 44)

Stacked on 0346 (written on the live tree through 0342, Part I's end), against the original's scripts (read with descumm,
nothing copied).
- What the original does. The four pieces: room 62's (700: the dog let
  loose on the maps, room 53's bit 43 first), room 48's (519: the Mad
  Monkey's figurehead, 704, given to the antique dealer), room 40's (424:
  the skeleton's, picked up), room 19's (200: no place exported). Wally
  (room 8, 65) given any of them hands on to his local script 205, which
  counts the four carried: with all four, bit 341, the four owned to none,
  the one played put by room 7's 41 (Woodtick); fewer, his lines. The voodoo
  lady's arrival (room 21, local 204) begins her talk 205 while bit 259 is
  clear, else her 207 (lines, no menu). 205 offers the love potion (127) by
  341: bits 342 and 259, the juju bag (231) given. Room 8's entry with 259
  takes Wally away (LeChuck's).
- New engine, before. Wally's answer to a piece was his line for one; the
  pieces were never read together; 341, 342 and 259 were kept by nothing;
  her talk had no love potion and no 207; Wally stayed.
- Now (catalog, export). kWorldCarriedValues' fifth row, the four pieces;
  a row of kWorldValueReaders, the skeleton's piece (424) given to Wally,
  read by it. Not the other three: the export carries none of them (700 and
  519 given only by their places' scripts, 200 in no place), and carrying
  700 and 519 late (kWorldLateCarried) took the antique dealer's shop's
  answers to 519 lying there as answers to a thing carried (10 records of
  two things no longer played by the verbs check): left so. The things export reads and
  writes a value of things carried as the talks export does (0330), and
  plays such a row with them carried and without. kWorldCarriedTakes (new):
  an answer by such a value that, leaving `var` at `value`, takes every one
  of its things (341 at 1: the four); the export warns where one is still
  carried (tools/export_worlds.py failing). Her talk read by 341 and 259 too
  (Talks::kMostAlso 6, was 4; ways of beginning 128, was 32; menus of one
  4096, was 1024; a talk's runs 24000, was 6000; files of before read as
  before). The juju bag carried late (kWorldLateCarried: given
  only by her talk). Bits 341, 342, 259 kept; Wally
  (costume 22) gone by 259 (kWorldCastGones). kWorldCarriedValue moved above
  kWorldValueReaders.
- Now (new engine). A row of kWorldValueReaders reading things carried read
  so (valueNow); the things of kWorldCarriedTakes taken; one of a row of
  kWorldCarriedValues carried by its name from its room though no place
  exports it (room 19's piece).
- Falls out: the skeleton's piece, picked up in room 40. Not done (survey):
  the dog's piece (bit 43, room 53's local 213, the dog in room 62), the
  antique dealer's (the figurehead, from the Mad Monkey), Rapp Scallion's
  (room 19, not exported); Wally's lines on arrival with 341 (his love
  potion asked for) and the table's message after 259 (room 8's 70, 210);
  where 207 sends the one played (Part III) not traced.
- Tests: the verbs self-test line "Monkey Island 2's Largo's things" (8 of
  8, was 7 of 7): the skeleton's piece picked up; given to Wally alone, his
  line, nothing taken; the four carried, one given: 341, the four taken,
  Woodtick; her place arrived at: the love potion, the juju bag, 342 and
  259; through a save and a load, Wally gone; arrived at again, 207's lines,
  no menu. tools/test_sandbox_engine.py's check gated on monkey2-v44 (eight
  cases). test_talks (ASan/UBSan, TSan), test_panel (a new case; a row of
  kWorldValueReaders may read things carried), test_startup (OK). A full
  export: every file of every other game byte for byte as live's
  build/worlds (1138 files); Monkey Island 2's things file 9891 records of
  two things (was 9874: the juju bag's, not on its place's stage, and the
  skeleton's piece given to Wally), its talks file by 341 and 259. Against 0342's
  worlds every other verbs line as before but Monkey Island 2's two things'
  not tried (49 away there, was 35; 8342 played, as before) and given
  through (118, was 116); the verbs self-test passes. The python check run on the verbs output and with a case fewer: the
  latter caught. Mutations: the four not taken, her talk not by 341 and
  259, a value reader not read by things carried: each caught by the verbs
  line; the things export not playing such a row at 1: the case not run
  (its gate), caught by the python check (eight cases wanted). Not tested
  on an iPhone.
- Stacked in stack5 (0343 to 0355 on the live tree through 0342): kWorldCarriedValues' row of the four pieces is the fifth, kWorldCarriedValue + 4 (was + 3: 0346's contract holds row 3). The juju bag's row of kWorldLateCarried after 0343's keys. built at each step with test_panel, test_world, test_stage and test_talks passing (ASan/UBSan); at the end every game exported twice, identical (1140 files; every game's files but Full Throttle's, The Curse of Monkey Island's, The Dig's, Day of the Tentacle's, Monkey Island 2's, Loom's and the Last Crusade's things and talks files byte for byte as the live export), and the verbs, doors and tour self-tests on it passing tools/test_sandbox_engine.py's checks of them (Full Throttle's opening 4 of 4, The Curse of Monkey Island's things 1 of 1, The Dig's 5 of 5, Day of the Tentacle's 14 of 14, Monkey Island 2's Largo's 8 of 8, Loom past the waterspout 3 of 3 and its Crystalgard 2 of 2, the Last Crusade's 13 of 13; the tour 776 stops, every place, no close-up to add to its list).
- Integrated (0343 to 0355 stacked on 0342): build, the portable unit
  tests, test_startup, two full exports byte for byte the same, the data
  suite (50 of 50, the story differential against stock 2.9.1 among
  them) and test_bootstrap. Not tested on an iPhone.

## Patch 0348 — Loom's distaff greying the notes not known, its sixth note, the waterspout's walk box, and room 18's ways on past Bishop Mandible and Master Crucible, in the new engine (loom export version 31)

From 0339's "not done" and a survey past the waterspout (Crystalgard,
rooms 15 to 23), against the original's scripts (read with descumm,
nothing copied). Stacked on 0347 (written on Loom's 0334 and 0339 as first made, on the live tree through 0333).
- What the original does.
  - Its distaff draws the notes not known yet in grey (global script 18,
    colour 8 for those past variable 122).
  - The sixth note: Straw into Gold spun backwards on room 28's 470, 471 or
    472 (local script 200: the gold turned back to straw, a line from
    someone there) calls global script 29 with six, once (bit 221.5).
  - The seventh needs room 46's four holes (682 to 685) all sealed (local
    script 204), and the eighth is the endgame (global script 104, from the
    sanctuary's 272).
  - The waterspout (room 13): while it twists, its local script 201 plays
    global script 53 whenever Bobbin walks into walk box 2, by any walk.
  - Room 18: while Bishop Mandible and Master Crucible stand there talking
    (372 touchable, local script 204), its ways on (367 to room 16, 368 to
    room 22) and 372 tapped twice play their talk overheard (local script
    205, a skippable cut-scene). They leave, 372 and 374 become untouchable,
    and the furnace's door (371, to room 20) becomes touchable; the entry
    shows 371 from then on. Only then do 367 and 368 lead on.
- What was wrong.
  - All eight notes were drawn alike.
  - No sixth note was ever learned.
  - Only the way on's tap carried Bobbin off at the waterspout.
  - 367 and 368 were doors from the start, the talk was heard only by
    372's tap, and the furnace's door was never shown.
- Now, in the catalog and the export:
  - kWorldNotesLearned's sixth-note rows: 470, 471 and 472, Straw into Gold
    backwards. The export now checks every row of an answer: any run that
    leaves the notes known below eight must be a row's (its notes and
    value), and every such row's answer must do so; a mismatch is told
    ("(kWorldNotesLearned)") and fails tools/export_worlds.py.
  - kWorldBoxAnswers {2, 13, 2, 323, Walk, the waterspout's calm value, 0}:
    walking into box 2 while it twists plays the way on's tap.
  - kWorldKeptClasses {2, 372, 24} (kWorldClassValue + 25): 1 once
    Mandible and Crucible are gone. kWorldValueReaders: 372 tapped twice,
    and 367 and 368 tapped (both no doors now: NOT_DOORS; Loom's links 92
    to 90). kWorldValueArrivals: room 18 with them gone (372 untouchable).
    The furnace's door is shown by the talk's own touches (371 touchable,
    374 not), kept by the new engine.
  - The export's runs with a value kept now play on, for Loom, where the
    room they arrive in walks the one played in from off its edge (368 into
    room 22), as 0339's arrival runs do.
- In the new engine (engines/scummverse):
  - The distaff greys the notes not known, a third as bright
    (Panel::setNotesKnown, set each tick from notesKnown).
  - A note an answer teaches is told once that answer's lines are said
    (before: told at once, then replaced by them).
  - Walking into a box of kWorldBoxAnswers from another box of the place
    stops the walk and plays its answer. Arriving in that box does not
    count, as the game's script waits for the box to change
    (StageBridge::sourceBoxAt, sourceBoxMiddle).
  - A value tap (worldValueTap) is answered from as near as the walk boxes
    let Bobbin come, as the game's click goes on once his walk ends: room
    18's ways on, behind the two talking.
- Results. Loom's things file has 3535 plain answers as before; 56 answers
  with a value kept (was 46), 5 places arrived at with one (was 4), 33
  answers of their things as before; no room's scene changed. Every other
  game's files are byte for byte 0339's (1132 files in all, Zak's apart as
  tools/export_worlds.py does); two Loom exports are identical. The export tells no notes row or draft use amiss.
- Tests:
  - The verbs self-test's new loomGlassmakersPlayed, 3 of 3:
    1. With five notes known, the distaff greys those past five. Straw into
       Gold backwards on 470 teaches a sixth note, told (after the line said
       over the place), no longer greyed, kept through a save and a load.
    2. A walk (no tap) into the waterspout's box 2 while it twists carries
       Bobbin off to the beach, the boat there. With it calm, or coming into
       the place inside box 2 from another room, nothing.
    3. Room 18: 367, 368 and 372 are things and 371 is no door. 367 tapped
       plays their talk (Bobbin left in room 18, their going kept, 372 gone,
       371 a door), kept through a save and a load. Then 367 leads to room
       16 and 368 to room 22.
  - Every other line is as 0339's (Loom's export).
  - The doors-touched check (doors its game starts untouchable) now puts
    the place back as its game starts it, values kept included, before
    asking whether the thing whose answer opens the door is there. Its
    earlier taps at the door's spot may play an answer: at room 18's
    furnace door, that spot is on 367, which plays the talk.
  - tools/test_sandbox_engine.py requires the three where Loom's export is
    0348's (loom-v31) with rooms 12, 13, 16, 18, 22 and 28.
  - test_panel: the distaff's greying (three known: g greyed, c and e and
    the rest as drawn; eight: none), and a catalog case (the sixth rows, the
    box row, room 18's rows and arrival, 371 still a door, the version).
  - test_world: 367 and 368 no doors.
  - test_stage and test_talks pass, all four under ASan/UBSan.
  - The whole verbs self-test on every game's export: exit 0, 0 failed,
    every line as 0339's but the new one. Doors, all and tour on Loom's and
    the mansion's exports pass: 163 doors (was 165: 367 and 368). Doors with
    no way on: 4 (was 2): 16's 346 and 22's 402 lead into room 18, whose
    ways back are answers now; both go back by the arrow.
- Mutations, each caught:
  - In the new engine: the distaff not told its notes (case 1); the note
    told at once over its answer's lines (case 1); the box step off (case
    2); the box answered on coming into the place there (case 2); the box
    row at the calm value (case 2); a value tap answered only from near
    (case 3).
  - In the catalog and export: a sixth-note row removed, or one at seven
    (the export tells it, so tools/export_worlds.py fails); valued runs off
    the edge not played on (368 to room 22 not filed: case 3); room 18's
    arrival off (no case runs, and the version-gated Python check fails);
    367 read by another value (case 3).
  - test_panel with the greying off.
- Not done (surveyed):
  - Notes seven and eight (above).
  - A draft spun on 372 plays their talk too, but as a plain answer: its
    touches are kept but not their going. 367 and 368 then play the talk
    once more before leading on.
  - Mandible and Crucible are not drawn in room 18 (its export draws none
    of its actors).
  - Past room 18: the doors of rooms 15, 16, 17, 20, 22 and 23 read no
    value kept (only 15's 339, Bobbin's walk box), so no further gate falls
    out of them; their things' answers past the doors were not surveyed.
- Stacked in stack5 (0343 to 0355 on the live tree through 0342): Loom's kept classes renumbered: its 0339's kWorldClassValue + 21 and + 22 are + 23 and + 24 on the live tree (0338's Last Crusade's hold 21 and 22), and this patch's room 18 row + 25 (was + 23). The door map's Loom count 90 merged with 0340's Last Crusade's 296. The row of kWorldValueArrivals with 0338's `drawn`. built at each step with test_panel, test_world, test_stage and test_talks passing (ASan/UBSan); at the end every game exported twice, identical (1140 files; every game's files but Full Throttle's, The Curse of Monkey Island's, The Dig's, Day of the Tentacle's, Monkey Island 2's, Loom's and the Last Crusade's things and talks files byte for byte as the live export), and the verbs, doors and tour self-tests on it passing tools/test_sandbox_engine.py's checks of them (Full Throttle's opening 4 of 4, The Curse of Monkey Island's things 1 of 1, The Dig's 5 of 5, Day of the Tentacle's 14 of 14, Monkey Island 2's Largo's 8 of 8, Loom past the waterspout 3 of 3 and its Crystalgard 2 of 2, the Last Crusade's 13 of 13; the tour 776 stops, every place, no close-up to add to its list).
- Not run here (coordinator's): the data suite, tools/test_sandbox_engine.py
  whole, test_startup, export_worlds.py itself. Not tested on an iPhone.
- Integrated (0343 to 0355 stacked on 0342): build, the portable unit
  tests, test_startup, two full exports byte for byte the same, the data
  suite (50 of 50, the story differential against stock 2.9.1 among
  them) and test_bootstrap. Not tested on an iPhone.

## Patch 0349 — a value kept that its game starts set; the Last Crusade's talks exported, a v3 game's; the butler at Castle Brunwald's door (indy3 export version 36)

Stacked on 0348 (written on the Last Crusade's 0338 and 0340 as first made, on the live tree through 0333). The original's scripts were read with descumm; nothing was copied.

- **The blocker: `kWorldKeptStarts`.** A value kept that its game starts at something other than 0 is kept as it differs from that start, bit by bit (the game's value exclusive-or'd with its start). This is how `kWorldKeptClasses` keeps a class its game starts a thing with, as its negative.
  - A kept 0 in the new engine is the game's own start.
  - The export's three readers and writers of kept values read and write it so.
  - Its rows in `kWorldKeptValues` list kept values.
  - The Last Crusade's castle-not-entered (bit 1493):
    - its start (global 118) sets it;
    - the castle chapter's start (global 54, run by room 22's entry) clears it;
    - it is kept as 1 once the castle is entered.
- **The talks export for v3.** The talks export (`kWorldTalks`) now takes v3 games as well as v4 to v6.
  - The Last Crusade's talk menus are verbs 120 to 125, the one chosen put in variable 114 by its verb script (18). This is `kWorldTalkChoices` `{3, 114, 120, 125}`.
  - With talks, indy3's `kWorldValueWays` row (room 47's 638) is now checked by the talks export, as Monkey Island's are. It passes.
- **The butler.**
  - Through the gate's door (room 12, 153) into the hall (room 22), the first time: the room's entry plays the butler (global 77, actor 10), whose talk is global 76.
  - Its outcome is in 115: 2 lets Indy in, 1 has him punched out.
  - A row of `kWorldTalks` begun on arriving, reading 1493. Its export: 1 talk, 4 menus, 14 choices.
  - The new engine plays it through its talk runtime, unchanged.
- **Not played:**
  - **The castle's guards.** They roam its corridors (castle scripts 58 and 64). Caught, they show their close-up (room 132, global 60). Whether Indy talks his way past depends on the outfit he wears (variable 180: the uniforms' costumes) and the passes he has. A fight is a boxing match.
  - **Needed for them:** a roaming-guard model, that close-up, and a fight engine of its own (`kWorldDuels` is Monkey Island's insult fighting).
  - **The uniform and the passes:** not played, as they only matter there.
  - **The butler's other ending:** played only as its talk files it.
- **Results.**
  - The Last Crusade's things file is byte for byte as 0340's.
  - Its new talks file is `indy3-talks.svq`, the same from two exports.
  - Every other file of every game (1142) is byte for byte as 0340's export, with every game exported by each.
- **Tests.**
  - **"verbs" self-test:** "the Last Crusade's things" 11 of 11 (was 10 of 10), 11 kept through saves and loads. The new case:
    - into the hall the first time, the butler's talk begun;
    - three choices (121, 120, 121), Indy let in;
    - the castle entered, kept through a save and a load;
    - no talk again.
  - **Every other verbs line:** as 0340's.
  - **"doors", "all", "tour" and "talk" self-tests:** as 0340's.
  - **`tools/test_sandbox_engine.py`:** the gate counts one case more from indy3-v36 with its talks file. It passes on this output and fails each of seven altered outputs.
  - **`test_panel`:** a new case; two older assertions updated (indy3 is a game of talks now); ASan/UBSan.
- **Mutations:** 5, all caught.
  - 3 by `test_panel`: a start of 0; no choices row; the talk reading another value.
  - 2 through the export:
    - the talks export's writer without the start: the verbs case fails;
    - v3 refused again: no talks file, a case fewer, caught by the python gate.
- **The drawString hook (0340):** the pointer is null except inside the export's run of a page row, and the hook only reads. Classic play is unchanged; the story differential will confirm it once the stock 2.9.1 tree is built.
- Stacked in stack5 (0343 to 0355 on the live tree through 0342): Renumbered 0346 to 0340 (the diary, as landed); the Last Crusade's kept classes of 0338 as on the live tree (+ 21 and + 22). The kept start's reads and writes merged with 0334's draft values in the export's three readers. built at each step with test_panel, test_world, test_stage and test_talks passing (ASan/UBSan); at the end every game exported twice, identical (1140 files; every game's files but Full Throttle's, The Curse of Monkey Island's, The Dig's, Day of the Tentacle's, Monkey Island 2's, Loom's and the Last Crusade's things and talks files byte for byte as the live export), and the verbs, doors and tour self-tests on it passing tools/test_sandbox_engine.py's checks of them (Full Throttle's opening 4 of 4, The Curse of Monkey Island's things 1 of 1, The Dig's 5 of 5, Day of the Tentacle's 14 of 14, Monkey Island 2's Largo's 8 of 8, Loom past the waterspout 3 of 3 and its Crystalgard 2 of 2, the Last Crusade's 13 of 13; the tour 776 stops, every place, no close-up to add to its list).
- **Where built and checked:** on the live tree with 0338 and 0340 applied, which these patches are made against. Not run: the data suite, `test_startup`, `test_world_setup`, the keep and resume self-tests. Not tested on an iPhone.
- Integrated (0343 to 0355 stacked on 0342): build, the portable unit
  tests, test_startup, two full exports byte for byte the same, the data
  suite (50 of 50, the story differential against stock 2.9.1 among
  them) and test_bootstrap. Not tested on an iPhone.

## Patch 0350 — Full Throttle's talks: the talks export for a version 7 game, Mo's talk played as a player plays it in the new engine (ft export version 36)

Stacked on 0349; written on the live tree committed through 0333, with 0343 applied (Full
Throttle's opening). Every number was read with descumm from the user's
copy. Nothing was copied.

### What was wrong
- **The talks export refused any game past version 6.** Full Throttle
  builds its menus from verbs, as Day of the Tentacle does, but it is a
  version 7 game. So none of its talks was played, and it had no talks
  file.
- **Mo's Talk was two lines and nothing more.** The coin's teeth on her
  (room 17, 106, her verb 10) start her local script 2003. That script sets
  the verb script to 12 and has global 3 [5] set up verbs 120 to 128, and
  each of her menus is shown with them. The things file kept only what came
  before her first menu: two lines.
- **A tap on a choice is read differently.** Day of the Tentacle's verb
  script takes the verb from its arguments. Full Throttle's (global 12)
  reads the verb under the pointer (getVerbFromXY). A version 7 verb's
  width is known only once it has been drawn.
  - Global 12 puts the verb tapped into 255. It has Ben say the verb, except
    where array 373 marks it. Then it turns the verbs off.

### Now
**engines/scumm/scummverse_world_export.inc** (`scummverseExportTalks`):
- **Version 7 is let in.**
- **A tap in a version 7 game:** the choice's verb is drawn, so its text is
  measured as the game measures it. The pointer (VAR_VIRT_MOUSE_X/Y) is put
  on the verb's middle for the click, then put back.
- **Earlier games** keep their own tap. Their talks files are byte for byte
  as before.

**common/scummverse_world_catalog.h:**
- **kWorldTalkChoices** `{7, 255, 120, 128}`.
- **kWorldTalks** `{7, 17, 106, Talk}`: Mo's talk. It has no person's
  costume, reads no value and gives nothing.
- **kWorldKeptValues** bit 44, the bike asked about (choice 122). Her talk
  leaves it set, and the new engine keeps it for the bike's repair. No row
  reads it yet.
- **worldExportVersion:** Full Throttle 35 to 36.

**engines/scummverse/sandbox.cpp:**
- **The records check.** One record of a thing can be answered by a talk.
  Where its line has the same text but the record's speaker does not match,
  it may now be said as the talk's step says it.
  - Mo's Talk record has her line in costume 71. The things export reads the
    costume she wears as its run begins. Her talks file has costume 70, her
    cast's: the talks export reads the costume she says the line in.
  - This only accepts more: a record that passed before passes the same way.
- **ftThingsPlayed** has a third case, Mo's talk (below).

**What was left out, and why:**
- **No value is read.** Reading bit 44 as well makes 1364 menus, more than a
  file holds (1024).
- **No question is set aside once asked** (kWorldTalkOnces). Her questions
  asked once are bits 147 to 150, 45 and 46. Her scripts show another
  question in the place of one asked: no menu holds more than three and her
  goodbye. So setting them aside fails the export's own check, and her
  graph is 788 menus.
- **Her count of visits** (variable 234) is not read. Each talk is played as
  her first.
- **Todd has no talk.** The survey's rows for him (room 23: 156, 163, 164)
  were not added. Those three things answer no Talk: they have only Look and
  the hand or the boot (verbs 8, 9 and 5). A row would only record the plain
  answer's line.

### Results
- **Full Throttle's talks file (new):**
  - 1 talk, 788 menus and 2352 choices, from 2353 runs;
  - 17760 bytes, 0 mismatches.
- **Full Throttle's other files:** its things file, scenes, characters and
  verb panel are byte for byte as 0343's export. Only the version marker
  changed (v35 to v36).
- **Every other game:** byte for byte the same as 0343's export (scratch
  ft/exp/allnew), its talks files included (monkey, monkey2, tentacle,
  samnmax).
- **Two exports of every game** with this patch's binary are byte for byte
  the same (1144 files each).

### Tests
**The verbs self-test, "Full Throttle's opening": 3 of 3** (was 2), 29
lines said in turn (was 16), 3 kept, 0 failed. The new case is Mo's talk,
all through the game's own controls:
1. The coin's teeth on Mo give her first menu. The bike is among its
   questions, and nothing yet of what it needs.
2. Choice 122, the bike. Its line is said by the one played as tapped. Bit
   44 is kept, and a menu follows.
3. Choice 125, what the bike needs: her menu of parts.
4. Her goodbye there (123): the talk is over, the one played still in the
   garage.
5. Through a save and a load: bit 44 kept.
6. Talked to again: her talk from its first menu, over by her goodbye
   (128).

**The other self-test lines:** every line of the verbs self-test (PASS, exit
0) is as 0343's final run, except two:
- that line;
- Full Throttle's speakers: 2 lines now said over Mo herself, out of the 252
  told over the place before.

"Full Throttle: 1155 of 1176" is unchanged.

**tools/test_talks.cpp** (ASan/UBSan and TSan), two new blocks:
- **A talk of verbs with Mo's 788 menus:**
  - read as written, played through every menu to its goodbye;
  - one menu past kMostMenus refused;
  - read on four threads at once.
- **Full Throttle's rows in the catalog:**
  - its choices into 255, verbs 120 to 128;
  - Mo's one row;
  - bit 44 kept, and not one of her talk's own values;
  - no row of room 23;
  - version 36 on.

**tools/test_panel.cpp** (ASan/UBSan):
- Mo's row by the coin's teeth (verb 10), not a door;
- bit 44 Full Throttle's only value kept, read by no row;
- version 36.

test_world and test_stage pass (ASan/UBSan).

**tools/test_sandbox_engine.py:**
- **Gated on ft-v36:** it wants 3 cases and at least 20 lines.
- **Gated on ft-v35:** 2, as before.
- **Run:** on this patch's verbs output (passed), and on 0343's output with
  a v36 export (failed, as it should).

### Mutations
Each was caught.

| Mutation | Caught by |
|---|---|
| The version gate back at 6 | the export ("talks skipped", which tools/export_worlds.py fails); the python check (2 of 2) |
| A version 7 tap left as before (no pointer put on the verb) | the export ("a choice not taken as a tap takes it"); the python check |
| The verb not drawn before the tap (its width not measured) | the same two |
| The choices' range to 127 | the verbs case (2 of 3); the python check |
| Bit 44 not kept | test_panel; test_talks; the verbs case (2 of 3); the python check |
| Mo's row on room 17's 107 | test_panel; test_talks; the python check (2 of 2) |
| The version back at 35 | test_panel; test_talks |
| The records check's talk speaker dropped | the verbs records line, 1153 of 1176; the python things check |

One more was run on the test itself, and was not caught by the others: the
verbs case with its own check of bit 44 removed. Bit 44 kept is still caught
by test_panel and test_talks.

### Not done
- **The crane's cab (room 28):** not attempted. Its controls are walk boxes
  held down under the pointer, not things. It needs a state machine of its
  own, which is a patch-sized mechanism (see 0350's survey). So the forks,
  and with them the bike's repair, remain the dead end.
- **The meat and the dog's car:** not touched.

### What was run, and what was not
- **Run** with a scratch null build of the tree through 0333 with 0343 and
  this patch.
- **Not run:** tools/test_sandbox_engine.py as a whole, test_startup and the
  data suite.
- **Not applied to the live tree:** this patch and 0343 were checked on the
  tree committed through 0333. The live engine has since had later patches
  applied, and 0343's engine patch no longer applies to it as is.

- Stacked in stack5 (0343 to 0355 on the live tree through 0342): The talks export's version range (to 7) merged with 0349's (from 3). test_talks: Mo's block's own Data renamed `dm` (it shadowed main's `d`: an error with -Wshadow -Werror). built at each step with test_panel, test_world, test_stage and test_talks passing (ASan/UBSan); at the end every game exported twice, identical (1140 files; every game's files but Full Throttle's, The Curse of Monkey Island's, The Dig's, Day of the Tentacle's, Monkey Island 2's, Loom's and the Last Crusade's things and talks files byte for byte as the live export), and the verbs, doors and tour self-tests on it passing tools/test_sandbox_engine.py's checks of them (Full Throttle's opening 4 of 4, The Curse of Monkey Island's things 1 of 1, The Dig's 5 of 5, Day of the Tentacle's 14 of 14, Monkey Island 2's Largo's 8 of 8, Loom past the waterspout 3 of 3 and its Crystalgard 2 of 2, the Last Crusade's 13 of 13; the tour 776 stops, every place, no close-up to add to its list).

Not tested on an iPhone.
- Integrated (0343 to 0355 stacked on 0342): build, the portable unit
  tests, test_startup, two full exports byte for byte the same, the data
  suite (50 of 50, the story differential against stock 2.9.1 among
  them) and test_bootstrap. Not tested on an iPhone.

## Patch 0351 — Day of the Tentacle's Dr. Fred woken by the coffee in his lab, then tapped, in the new engine (tentacle export version 47)

From 0346's "not done", against the original's scripts (read with
descumm, nothing copied). Stacked on 0350 (written on 0346 as first made).
- What the original does:
  - Dr. Fred asleep in his lab: var223 at 29 and bit 36. The lab's entry
    (local 206) then places him asleep. His object 233 is touchable and 222
    is not.
  - 290 used on him (233's own script) opens his mouth: bit 45, 239
    touchable.
  - The coffee (room 27, 197) used on 239, or on 233 with bit 45, plays
    global 43. It wakes him: bit 36 clear, bit 198 set, 222 touchable, 233
    not. Tapping 222 then begins his talk (0346's).
- The export (engines/scumm/scummverse_world_export.inc): a place arrived
  at with a value of kWorldValueArrivals at its `first` (as the value or a
  row's `also`) also gets its things' talk begins written (kWorldTalkBegins
  rows of that room but arrivals'). For the lab that is Dr. Fred's, 223 at
  29 and 256 at 0, so its entry places him.
- Catalog rows (common/scummverse_world_catalog.h):
  - kWorldValueArrivals: room 29 by bit 36 at 1.
  - kWorldValueReaders, by bit 36: 290 on 233, the coffee on 239, the coffee
    on 233 (also bit 45, kWorldValueAlsos).
  - Kept: bits 36 and 45.
- Results:
  - Room 29's arrival with bit 36 is exported: Fred asleep, his answers
    filed under it.
  - 290 on 233 leaves bit 45 and 239 touchable.
  - The coffee on 239 (or on 233 with bit 45) leaves bit 198 at 1, bits 36
    and 45 at 0, 222 touchable and 233 not.
  - Two full exports of all games identical. Every game's files byte for
    byte as 0346's but Day of the Tentacle's things file (its talks file
    unchanged).
  - The verbs self-test over every game, 0 failed, as 0346's except Day
    of the Tentacle's records, 4161 of 4351 (was of 4336: the new rows, not
    tried), and its things, 14 of 14 (was 13). The Python gate passes.
- Not done:
  - Getting Fred into his lab, with three gaps:
    - Global 44 (the opening's end, the patent application, room 29's 218)
      sets var223 at 29 but then switches play to Hoagie (VAR_EGO 3, room
      11). The export can't follow a switch of the played character.
    - Global 64 (room 40's 402 with bit 35) is a cut-scene to the lab
      without a switch. But 402 is touchable only through room 40's local
      206, and bit 35 comes from room 39's 379: the rope chain of rooms 39
      and 40, not done.
    - What puts him to sleep first is global 42 (the coffee given to him
      awake: var223 at 37, bit 36).
    So the self-test sets bit 36, as 42 then 64 would leave him.
  - Laverne's future chain:
    - It needs var219's states 1 to 7 across rooms 31, 46, 48 and 53, and
      bit 22 (room 53's local 201, by 541 with var219 at 4).
    - Its plug step is not a carried thing: the cord's end (594, lying in
      room 57 once the cord 456 is used on 597) used on 600, two things of
      the place. Neither the export nor the new engine pairs two things
      lying in a place.
    It needs its own patch, so the ending (global 30) is not played either.
- Tests:
  - The verbs self-test's "Day of the Tentacle's things" is 14 of 14. 0346's
    case, where the export has the rows (tentacle-v47), no longer sets bit
    198 or calls its talk directly. It plays, counted as a fourteenth case:
    - Fred asleep in his lab (bit 36 set);
    - 290 on him (bit 45, 239 touchable);
    - the coffee on 239 (bit 198, bit 36 clear, 222 touchable, 233 not);
    - through a save, a load and the lab entered again;
    - Fred tapped: his talk to his word as before.
  - tools/test_sandbox_engine.py gates fourteen cases on tentacle-v47
    (rooms 27 and 33 too).
  - test_panel: a new case. test_world, test_stage and test_talks: all pass
    under ASan/UBSan.
  - Mutations, each caught:
    - the room 29 arrival row dropped: Fred not shown asleep;
    - the begins write dropped: Fred not placed, so not shown asleep;
    - the coffee-on-239 row dropped: the fourteenth case not counted, so
      the Python gate fails (13 of 13, 14 wanted).
  - Not run here (coordinator's): tools/test_sandbox_engine.py whole,
    test_startup, the data suite.
- Stacked in stack5 (0343 to 0355 on the live tree through 0342): Renumbered 0341 to 0346 and 0337 to 0341; Dr. Fred's talk's kWorldCarriedValue + 3 (as 0346's). The row of kWorldValueArrivals with 0338's `drawn`. built at each step with test_panel, test_world, test_stage and test_talks passing (ASan/UBSan); at the end every game exported twice, identical (1140 files; every game's files but Full Throttle's, The Curse of Monkey Island's, The Dig's, Day of the Tentacle's, Monkey Island 2's, Loom's and the Last Crusade's things and talks files byte for byte as the live export), and the verbs, doors and tour self-tests on it passing tools/test_sandbox_engine.py's checks of them (Full Throttle's opening 4 of 4, The Curse of Monkey Island's things 1 of 1, The Dig's 5 of 5, Day of the Tentacle's 14 of 14, Monkey Island 2's Largo's 8 of 8, Loom past the waterspout 3 of 3 and its Crystalgard 2 of 2, the Last Crusade's 13 of 13; the tour 776 stops, every place, no close-up to add to its list).
  - Not tested on an iPhone.
- Integrated (0343 to 0355 stacked on 0342): build, the portable unit
  tests, test_startup, two full exports byte for byte the same, the data
  suite (50 of 50, the story differential against stock 2.9.1 among
  them) and test_bootstrap. Not tested on an iPhone.
