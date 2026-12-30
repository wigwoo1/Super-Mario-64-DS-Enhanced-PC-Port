# Super Mario 64 DS Enhanced PC Port

An **unfinished, experimental native Windows PC port**, based on
[tangosdev/sm64ds-decomp](https://github.com/tangosdev/sm64ds-decomp).
This repository contains the current development source. It is not a complete
game release, and planned features are not promises of current functionality.

The native game uses recovered game code and a Windows hardware layer. It
requires your own **unmodified European Rev 0 cartridge dump**. No ROM, extracted
game assets, personal saves, or proprietary compiler is included here.

After assembling a native kit with your ROM, use `PlayWithAudio.cmd` to enable
the experimental native audio, or `Play.cmd` for the existing launch behavior.
Audio listening accuracy and complete gameplay remain unverified.

To enable optional CPU-based OpenGL rendering, run
`powershell -ExecutionPolicy Bypass -File port/tools/setup_mesa_runtime.ps1`
from the assembled kit's root folder. This fetches the pinned, checksum-checked
Mesa runtime into `build/port/renderers/mesa`. Select `OPENGL CPU` on the Graphics
page after launching the game. Without an available llvmpipe runtime, the game
restores Direct3D 11. No system graphics driver installation is required.

## Current state

The next December 30 source checkpoint connects Lakitu Launch and its 28
callback slots to the native host. With prepared minigame access, four drag
and release actions launched balls, a basket caught a ball, the 30-second
countdown expired and one successful ball was counted. The PC adapter now
passes the actual high-score value to the original display helper. The
corrected replay matched all 692 earlier scene samples and only changed the
high-score number in the four affected screenshots. Controller confirmation,
Play Again, Pause, Continue, Quit and Rec Room return passed. A fresh process
displayed the saved score of 1 and retained both that score and Bob-omb Squad's
previous score of 1000. The two timed pauses froze the timer and the complete
minigame save was unchanged. All 117 automated source tests and the native
linkage audit passed. Twenty distinct minigame scenes are registered; ten
remain. Broader gameplay and fresh build-kit coverage for this checkpoint
remain open.

The December 30 Bob-omb Squad checkpoint connects its supplied scene and 25
callback slots to the native PC host. Muted tests entered from the Rec Room,
confirmed four drag-and-release slingshot actions and earned 1,000 points.
The native results screen accepted the high score and Play Again, reset the
round, retained the best score and returned to the selector after Quit. A fresh
process reloaded the earned score, accepted controller Pause, Continue, Quit
and Back, and returned to normal Rec Room control. Both paused intervals held
the sampled gameplay state steady; all isolated save checksums were valid and
the reloaded minigame save was unchanged. All 117 automated source tests and
the native resource and callback audit passed. The corresponding fresh ROM-free
build kit also passed the results, reload and Jump2 regression replays with
6,283 matching gameplay samples and 45 matching captures. Additional rounds,
physical controller testing, listening accuracy and full campaign remain open.

The Display page now has a Clothing submenu with independent Toad Original/Casino
and Luigi Original/Casino choices. The supplied casino models use the adventure
actors' animated poses through native reference-pose adapters. Both settings
default to Original and are saved independently of game saves. Toad's earlier
muted tests verified its dialogue and Star reward across both outfits. Luigi's
muted source replays verified live changes, restoring a saved choice at startup,
room-transition resource release and loading, two Moneybags five-coin payouts
on each run, identical gameplay state samples and original saves. The original
hatless and wing-cap appearance is retained for those special states. All 117
source tests passed. A muted 256x192 Mesa llvmpipe installed-path replay verified
the costume, course entry, the first Moneybags payout, 1,201 matching gameplay
state samples and original saves against Direct3D 11. The Power Flower keeps
the casino outfit translucent using native material opacity, because the supplied
casino model has no matching cutout texture variant. Two natural block rewards,
course re-entry, expiry, 3,201 equivalent gameplay samples and unchanged saves
were verified in muted Direct3D 11 and installed native-resolution Mesa llvmpipe
replays. A prepared lost-cap save verified
the original hatless appearance with Casino selected. Natural cap recovery and
separate wing-cap runtime coverage remain open. Fresh local reconstruction and
all three clothing/Power Flower replays passed in the corresponding ROM-free
development release.

The first local achievement is implemented. Collecting the first Power Star
awards Twinkling Beginnings ([reference requirement](https://retroachievements.org/achievement/91455))
and displays an original native notification banner. An isolated normal gameplay
replay earned the first Star, saved it and returned to castle control. A fresh
process reloaded the same save and unlock record without replaying the banner.
The Gameplay page includes an achievement popup toggle. All 116 source tests
passed, including local duplicate-event suppression, persistence, setting
reload and banner drawing at Native DS, 720p and 4K raster sizes. Tests were
muted. The first achievement is local, with the rest of the reference set and
official account integration still open. Fresh build-kit coverage is recorded
in the release verification.

The follow-up source extends local progression achievements to 1, 8, 12,
30, 50, 80 and 150 Stars, with ordered popups and wrapped long titles on
small render targets. Normal gameplay tests verified the 12-, 30- and
50-Star unlocks from previously earned saves and repeated 30-Star collection
without a duplicate. The 80- and 150-Star boundary tests use isolated prepared
starting counts and real Star collection. At Native DS resolution, the
150-Star notification displays its full title on two lines. The 8-Star rule
passes the component test, but two gameplay routes failed before earning
the Star. Natural progression to 80/150 Stars, additional reference rules,
full campaign acceptance and official account integration remain open.

The automation-only replay motion guard also detects slower repeated movement
within a confined area at the same waypoint. A muted regression replay of the
known stalled Bay swim route shut down normally with diagnostic failure code 12
at tick 10592, preserving the seven-Star save and local achievement store.
All 2,119 sampled gameplay states before the stop matched the earlier run.
The guard excludes completed routes, advancing waypoints, and interrupted
control; longer movement checks account for vertical progress. All 116 source
tests passed, and the 22,000-frame Moneybags re-entry and both five-coin rewards
matched the earlier verified run. The 8-Star route itself still needs repair.

The December 29 native data allocation fix reserves the full 16 KiB DTCM
region. A debugger watchpoint identified an interrupt flag write outside the
earlier 32-byte allocation that corrupted an adjacent player animation
resource pointer during a reconstructed game's Rec Room transition. The
generated storage now contains the interrupt flags and vector word, and
a regression test verifies its extent. The corrected source build reproduced
the previous Bounce and Pounce score and reload replays and the Jump2
results replay, with identical gameplay traces, navigation, captures and
isolated saves. All 115 automated source tests passed. The ROM-free kit at
source revision `8e23b0e` passed fresh reconstruction and the three muted
minigame regression replays described in its release verification.

That same reconstructed kit also passed the prepared-save Moneybags replay in
Snowman's Land at Native DS resolution (256x192) in two configurations. The
first confirmed automatic Direct3D 11 fallback when Mesa was unavailable. The
second confirmed actual Mesa llvmpipe rendering with the application-local
runtime installed. Both verified five collected coins on each course visit,
normal control after the payout, silent audio output and save files identical
to the previous verified replay. Higher-resolution software-renderer gameplay
performance and full campaign coverage remain unverified.

The same kit was also installed locally and tested at 1280x720 with
60, 120 and 240 FPS targets on one castle route. The measured game simulation
held approximately 60 ticks per second in all three runs, and sampled player,
input and camera coordinates matched across settings. Render-entry callback
rates were approximately 60, 117 and 204 per second on the tested GPU.
Actual monitor output and sustained 240 FPS across all courses remain open.

A subsequent host rendering change reuses the minimap transparency mask and
alpha-converted pixels when the source map and opacity are unchanged. In a
720p castle replay, the mask was reused on 1,106 of 1,201 sampled simulation
frames. The game-clock and camera traces, captures and saves matched the
previous build. A separate paired settings replay changed map opacity and
scale, with matching gameplay states, screenshots and persisted settings.
All 115 source tests passed. Overall rendering performance remains dependent
on host conditions; sustained 240 FPS is still unverified. Fresh build-kit
verification of this follow-up is recorded in its own release verification.

The latest December 29 source checkpoint connects the supplied Bounce and Pounce
scene (Jump) to the native PC host. Muted gameplay tests verify both screens,
19 accepted touch bounces, defeating all three Fly Guys, completing the first
round with score 1 and all three lives, and reaching the next round. A repeated
test with the same recorded input saves score 1, accepts Play Again, pause,
Quit and Rec Room return. A fresh process displays the saved score and retains
the complete minigame save after Continue and Quit. The prior Jump2 results
replay matched its earlier 103 gameplay states, 151 navigation rows, all ten
captured frames and four save files. Natural minigame unlocking, physical
controller testing, listening accuracy, other host configurations and the
remaining 12 distinct minigame scenes are open. The subsequent DTCM fix's
ROM-free kit also verified this scene. All 114 automated source tests passed
at the original checkpoint.

The preceding December 29 source checkpoint connects the supplied Jump2 scene to
the native PC host. Muted isolated tests verify the two-screen display, three
accepted touch bounces, a completed round with a score of 2, controller result
confirmation, Play Again, pause, Continue, Quit and return to the Rec Room.
A fresh process displays the saved score and records a second score of 2,
with valid save checksums and unrelated save data preserved. Both previously
verified trampoline minigames passed their same-process regression, with all
186 sampled scene states, navigation events, 13 captured frames and four save
files matching the preceding source replay. All 114 automated source tests
passed. Prepared access was used. Natural unlocks, physical controller testing,
listening accuracy, more effective touch strategies, other host configurations
and the remaining 13 minigame scenes were open at that checkpoint. Its ROM-free
development kit subsequently passed fresh reconstruction and three exact-kit
runtime checks, as recorded in its release verification.

A December 29 source checkpoint connects the existing Trampoline Terror scene,
its native callback and resource adapters, and shared Trampoline Time
initialization. Muted isolated source tests verify the two camera views,
a completed round with score 100, synthetic controller high-score confirmation,
Play Again, pause, Quit and Rec Room return. A fresh-process reload displays
the earned 100, accepts two continuous strokes, and records a second score of
100 while preserving unrelated save data. A same-process regression replays
Trampoline Time, saves score 1, quits to the selector and enters Trampoline
Terror, then returns to the Rec Room with both records intact. All 114 source
tests passed.
Prepared access was used for the tests. Natural unlocks, physical controllers,
listening accuracy, higher scoring attributable to the gestures, other host
configurations and the remaining 14 distinct minigame scenes are open.

The preceding December 29 checkpoint connects the existing Trampoline Time
scene and its object and resource initialization to the native host. It adds
native-resolution capture of the alternating camera views for the two
physical screens, with a reference-renderer fallback. Muted isolated source
tests verify both screens, two accepted drawn trampoline strokes, natural
Game Over, a saved score of 1, synthetic controller Play Again, pause,
Continue, Quit, Rec Room return and a fresh-process reload retaining that score.
All 114 automated source tests passed. Native D3D11 and OpenGL software tests
also cover the capture history, foreground composition and changing screen
layout during capture. The prepared-access tests leave natural unlocks,
increased score from deliberate strokes, physical controller testing, other
hardware and the remaining 15 minigame scenes open. This is a development
checkpoint; see each kit's own verification record for reconstruction coverage.

The December 29 checkpoint connects the existing Pair-a-Gone and On scene
to the native host resources and fixes the minigame score and Rules display
over the 3D scene. Muted isolated tests with prepared saves verify 74 matching
pairs, seven board refills, a natural Game Over at score 148, ranked scores
148/20/2, Play Again with a fresh board, and return to the Rec Room. The
earlier Pair-a-Gone scene also passed its save, Continue and Quit recheck.
All 114 source-build tests passed. Each downloadable kit has its own fresh
reconstruction and gameplay verification record. Natural minigame unlocks,
listening fidelity, the remaining scenes and full campaign are still open.

A subsequent source checkpoint connects the Pair-a-Gone and On initial
Game Over prompt to the existing controller navigation bridge. A muted
synthetic gamepad replay verified A to dismiss the prompt, D-pad navigation
between the result choices, Play Again, pause-menu Quit and Rec Room Back.
It matched all 841 sampled gameplay states of the earlier touch replay and
preserved the ranked save. All 114 source-build tests passed. Physical
controller acceptance and fresh-kit verification of this follow-up are open.

The December 23 source checkpoint fixes Save & Quit opening Controller
Bindings from the stage pause menu. A muted prepared-save replay opened
Battlefield's cannons through the Bob-omb Buddy dialogue, saved through the
original menu, and observed the open cannon after reloading. The replay also
landed on the floating island and obtained its original Wing Cap. Winged
flight through all five secret coins and the mission's Power Star remain
unverified. This checkpoint adds native actor and Tick Tock Clock adapters
with scoped diagnostic tests. The high-frame-rate timing checks missed their
presentation targets during separate runs. Full campaign completion remains
unverified.

The later December 15 source checkpoint connects native Monty Moles and their
thrown rocks, and restores the original METER health/life controller. Selected
muted prepared-input source tests cover the solo Hazy Maze Cave mole's eight-hit
1-Up reward, one life credit and normal course exit. Separate pit-death and
enemy-damage tests confirm one life deduction and recovery of health and controls.
These are limited source-build checks, not a fresh downloadable-kit verification.
Post-combat healing and the Hazy Maze Cave maze reset remain diagnostic: two
return-route tests died before reaching the recovery heart. Full campaign,
game-over behavior and reward persistence across a later save reload remain open.
Monty's ROM-derived collision curves regenerate locally and their compiled data
object is excluded from downloadable kits. Existing releases retain their own
earlier verification scope; this source checkpoint does not replace their assets.

The December 15 source checkpoint adds native upstairs wall signs and the
eight original bobbing-log placements in Goomboss's course. Selected Yoshi
source tests cover boarding all eight logs and crossing the western group
in both directions, including original course exit and re-entry. Some routes
take damage. A fresh local kit reconstruction additionally passes the four
eastern logs, the upstairs sign's original dialogue and dismissal, and
Snowman's Land Moneybags resetting after original course re-entry. Yoshi
swallows the fresh Moneybags, spits its reward egg and collects five distinct
world coins for exactly five credits. These muted checks use prepared saves
and preserve their contents. They do not establish full campaign completion,
other-character coverage or listening accuracy. The kit exporter now reads
data-generation recipes from the current build graph, preventing stale recipes
from omitting collision tables. Both new actors' ROM-derived data objects
remain excluded from downloadable kits and regenerate locally from your ROM.
Each release must still have its own reconstruction and verification record.

The December 7 source checkpoint remains experimental and incomplete. It adds native moving
mechanisms and scenery, the Docks moving poles and Bowser-pipe shutter, a
native swimming health-call fix, and the pyramid's top/contact actors.
Selected Docks passage, ordinary hut-roof approach, native Shell pickup and
four distinct pyramid-pillar contacts pass. The original pyramid top animates
and removes itself. A fresh muted replay directly observes original Event 0xE
changing to set before the top actor is removed. The nearby original Feather
pickup, held-Jump winged launch, flight to the opened summit and original
transition into the pyramid interior pass prepared-input checks. Interior
descent now has selected native DP_LIFT actor88 acceptance: original player
contact, shake, supported descent and settlement at Y128 pass in a muted
prepared replay. Cage dismount, breaking the original brick barrier and the
original interior room transition also pass selected prepared-input checks.
Original course re-entry resets the opening event, closed top and four pillar
triggers in the same running process. A second elevator ride now waits for
settlement, clears the cage rail and reaches the regenerated barrier.
Selected prepared Mario tests finish the native Eyerok fight:
six ordinary punches defeat both hands, followed by the original victory
dialogue, gold Star4 spawn, physical pickup, original Save & Continue screen,
valid disk save from31to32 Stars and restored castle control. An earned-save
reload and repeat collection leaves the count at32. A same-process course
re-entry reinitializes the opt-in test route and creates fresh Eyerok actor
instances. The current prepared Mario replay completes that second lift ride,
breaks the regenerated brick with one ordinary attack, defeats both hands,
collects the Star again and completes original Save & Continue. The total
stays at32; the primary save is unchanged and the backup refreshes correctly.
Other characters, full campaign coverage and complete visual/audio
fidelity remain open; initial course access is prepared.
See `port/docs/native-eyerok-2026-12-06.txt` for the separate build/test scopes.
See `port/docs/native-docks-polelift-2026-12-06.txt`,
`port/docs/native-docks-shutter-2026-12-06.txt`,
`port/docs/native-swim-health-receiver-2026-12-06.txt`, and
`port/docs/native-pyramid-mechanism-2026-12-06.txt` for their exact scope.

Native Pokey heads and body segments now spawn, grow and render through their
original actor code. Selected prepared tests cover Mario's body hit/regrowth,
Yoshi's automatic body/head digestion and original five-coin head reward,
original course exit/re-entry with a fresh stack and second reward, and contact
damage followed by ordinary movement recovery. A separate Yoshi backflip and
ground-pound replay verifies the original dropped blue coin and its real
five-coin pickup, with stable credit and cleanup of the remaining body pieces.
The replay is muted and uses isolated saves. Its screenshots show the overhead
approach and seven-coin result; the coin itself is occluded in those samples,
so its identity and collection are established by actor/reward telemetry.
A later source replay follows original Exit Course, the castle/basement route
and mission1 re-entry, then defeats a fresh full stack for another real dropped
blue coin. Stage coins reset and the second pickup credits0to5 once. Both
visits pass their independent checks, with unchanged copied saves and normal
control. The published Pokey kit remains pinned to source9ff1979; its fresh-kit
runtime scope is the earlier single encounter, not this later source cycle.
Alternate egg/explosion attacks, other characters and full campaign coverage
remain open. See `port/docs/native-pokey-2026-12-07.txt` for the exact scope.

Native Klepto now loads and flies through its original actor code, with the
bird and its carried Star visible overhead. A prepared muted Yoshi replay
verifies its model placement, original course exit, resource cleanup, and
fresh first-mission re-entry with a new bird and Star. The copied saves and
32-Star total remain unchanged. A later muted run also verifies Yoshi's
ordinary rising body hit, Klepto's original HURT response, removal of its
carried Star and a distinct released Star completing its original reveal.
Released Star collection and saving remain unverified; failed collection
routes are diagnostic. Other attacks, cap theft and variants remain open.
This is current source-build verification; the published Pokey kit remains
at its existing revision. See `port/docs/native-klepto-2026-12-07.txt`.

The latest native compilation and linked-data audit pass. Two earlier
`smoke_scene_clock` failures are retained; a later instrumented run and a
separate standard ten-test focused run pass with the original limits intact.
The intermittent cause remains unresolved; no scheduler fix is claimed. See
`port/docs/native-scene-clock-observations-2026-12-06.txt`.
Earlier 72-test passes described below belong to their recorded checkpoints,
not this latest build.
This source update is not a new verified build-kit release or a complete-game
release. Existing kits remain pinned to their own source revisions.

The [waterfall-mist diagnostic kit](https://github.com/wigwoo1/Super-Mario-64-DS-Enhanced-PC-Port/releases/tag/dev-2026-12-05-waterfall-mist-verified)
is pinned to source `bc918ad027ca98f2a05bdb2f42e9e6e5822f9e36` and must be
reconstructed using your own compatible ROM. Its fresh-build muted runtime
check covers one prepared Tall, Tall Mountain lower-waterfall view; the fish
and seaweed checks below were separate source-build tests, not fresh-kit tests.
The kit is a diagnostic preview, not a complete game release.

- Current source connects the original waterfall-mist actor197. A muted
  prepared-save Tall, Tall Mountain mission2 run found all 12 authored actors
  alive at three sampled frames. A lower-pool view shows white spray beside
  the waterfall. The native data audit and all 72 host tests passed; both isolated saves stayed
  unchanged. Other placements, course variants and reset remain unverified.
  Earlier downloadable kits do not include this actor. See
  `port/docs/native-waterfall-mist-2026-12-05.txt`.

- Current source connects the original seaweed scenery actor296. A muted
  prepared-save Dire, Dire Docks mission1 test found all eight authored
  seaweed props and showed their models beside the underwater treasure chest.
  Build, native data audit and all 72 host tests passed. A separate muted
  Jolly Roger Bay mission7 run found all four authored seaweed actors; a
  focused deep-water route visibly rendered one model. An original Docks exit
  and mission re-entry recreated eight seaweed actors and showed textured models
  beside the chest again. A fresh-kit seaweed runtime check remains open.
  Earlier downloadable kits do not contain this change. See
  `port/docs/native-seaweed-2026-12-05.txt`.

- Current source connects the original fish-school actor344. A source-built,
  muted Dire, Dire Docks mission1 diagnostic check observed all five placed
  spawners and 25 spawned fish. An original course exit and mission re-entry
  created five fresh spawners and 25 new fish; the school was visible underwater
  on the second visit. Both isolated saves stayed unchanged. The native
  actor-data audit checks the original profile, callback order and resource
  pointers. A separate prepared-save Jolly Roger Bay mission7 run found its
  four spawners and 12 spawned fish, exited cleanly and preserved both saves.
  Other course placements and a fresh-kit fish runtime check
  remain unverified. Earlier downloads are pinned to older revisions and
  do not contain this change. See `port/docs/native-fish-school-2026-12-05.txt`.

The [snowman development kit](https://github.com/wigwoo1/Super-Mario-64-DS-Enhanced-PC-Port/releases/tag/dev-2026-12-03-snowman-preview-verified)
is pinned to source `98d44c1083431869f7187f120c72bbecf36378ac`. Fresh
reconstruction passed an 8,000-frame muted snowman repeat collection/save check,
keeping 36 Stars, plus a separate 2,400-frame prepared-Wario startup check.
Ice-sheet contact and breaking remain unverified. The kit requires your own
compatible ROM and remains an incomplete diagnostic preview.

- Current source additionally connects the original Cool, Cool Mountain ski
  lift (actor63). Prepared Mario tests verify boarding, neutral riding,
  lower-bank jump dismount/reboarding, original castle/course re-entry with a
  fresh lift, and an upper-bank jump followed by one red-coin pickup. The linked
  ski-lift source revision passed its native-data audit and all72 host tests.
  Walking off the tilted lower end failed; other characters, all eight red
  coins, their Star reward and full campaign progression remain unverified.
  The [ski-lift development kit](https://github.com/wigwoo1/Super-Mario-64-DS-Enhanced-PC-Port/releases/tag/dev-2026-12-04-ski-lift-verified)
  is pinned to source `b7ae7b215cd41dd392b0f59fbc6f2351ae52126f`; its fresh
  reconstruction passed a muted lift ride/reboarding check. The downloadable
  snowman kit above predates and does not include the lift. See
  `port/docs/native-ccm-ski-lift-2026-12-04.txt`.

- Native Cool, Cool Mountain ice-sheet actor295 is connected with its original
  Wario-only ground-pound rule, Mega-hit path and resources. Current source
  passes a prepared-Wario roof/chimney/slide approach and physical ground-pound
  break, including collision removal and visible shatter particles. A separate
  original course exit and painting re-entry recreates the sheet with collision
  enabled; saves remain unchanged. Mario refusal passes. Luigi/Yoshi refusal,
  Mega hits, and a second
  break after that same-process reset remain unverified. The latest changes
  repair opt-in test steering only. This is source-build evidence, not new kit
  acceptance or normally earned campaign access. See
  `port/docs/native-ice-board-2026-12-03.txt`.

- Two fresh muted Yoshi runs now verify swallowing the lower campfire,
  melting the lower Cool, Cool Mountain ice block, and collecting its red
  coin. A separate original Exit Course/painting re-entry test verifies both
  objects respawn and course coins reset. Saves remain unchanged. These tests
  use automated route inputs, not forced fire charge; manual controller checks,
  all eight red coins and their Star remain open. No new kit reconstruction
  or release includes the latest test-route fix. See
  `port/docs/native-ccm-lower-ice-2026-12-04.txt`.

- Native Cool, Cool Mountain snowman manager, head and rolling body pass a
  prepared Mario mission5 test: dialogue, original checkpoint, reunion,
  physical Star5 collection and Save & Continue35 to36. A fresh-process repeat
  of that earned save collects the blue Star again and stays36, preserving
  the primary save byte-for-byte. A separate original Mission1 Exit Course,
  castle/painting and mission re-entry creates a fresh completed-assembly
  manager, with saves unchanged. A Mission5 cycle also recreates the head
  and body at their original placements with fresh identities and unchanged
  saves. These cycle checks use a spawn-area census, not close-up visual
  acceptance or a full reunion repeated after in-process re-entry.
  A separate saved-manager approach shows its assembled head/body textures
  in selected views; an unobstructed full-model/shadow check remains open.
  The unchanged current build passes the
  native data audit and all72 host tests; runtime checks are muted. Normally
  earned initial access, initial head/body state fields, other characters
  and close dialogue-camera presentation remain open. No
  new kit acceptance is claimed. See
  `port/docs/native-big-snowman-2026-12-03.txt`.

- Native ice-slide manager356 now uses its original profile and behavior.
  A prepared Mario test triggers its countdown, exits through the original
  castle/course route, and triggers a fresh instance after re-entry. Native
  sub-sequence32 starts on both visits; saves remain unchanged. Build, native
  data checks and all72 host tests pass. Listening accuracy, other characters
  and full campaign progression remain unverified. This is current source-build
  evidence; older downloadable kits retain their own pinned scope. See
  `port/docs/native-slide-sound-manager-2026-12-03.txt`.
  The [slide-manager development kit](https://github.com/wigwoo1/Super-Mario-64-DS-Enhanced-PC-Port/releases/tag/dev-2026-12-03-slide-manager-verified)
  is pinned to source `066ce52175d5cba5a89446c59e760622d952bef7`. Its fresh
  reconstruction passed the muted9,500-frame original course round trip and
  repeated manager activation, with saves unchanged. It requires your ROM
  and remains an unfinished diagnostic preview.

- The native racing penguin now passes a prepared Mario mission3 race: original
  chimney entry, invitation, full slide, valid first-place finish, winning
  dialogue, physical third-Star collection and Save & Continue. The first save
  advances33 to34 Stars; a fresh-process repeat remains34 without duplicate
  credit. The recovered race rules, shortcut detection and player physics are
  unchanged. A separate prepared source-build losing-race test verifies the
  original loss dialogue, no Star and unchanged saves. Build, native data audit
  and all72 host tests pass. A later source-build test completes the original
  Exit Course, castle door/painting, mission3 re-entry and fresh penguin race,
  then collects Star3 and saves33 to34 with normal castle control restored.
  A fresh earned-save repeat completes the same round trip and collection/save
  with the total still34 and course Star credit unchanged.
  A separate prepared source-build run also enters the actual shortcut tunnel,
  receives the original shortcut penalty dialogue, restores control and awards
  no race Star, with unchanged saves. A prior fatal hillside fall was rejected
  as shortcut evidence. See `port/docs/native-ccm-shortcut-penalty-2026-12-04.txt`.
  Initial access uses prepared prerequisites. Normally earned initial access,
  other characters and long sessions remain unverified.
  Each kit requires its own fresh reconstruction/runtime
  check. See `port/docs/native-racing-penguin-2026-12-03.txt`.
  The [racing-penguin development kit](https://github.com/wigwoo1/Super-Mario-64-DS-Enhanced-PC-Port/releases/tag/dev-2026-12-03-racer-verified)
  is pinned to source `df236f5ea297afc27afeb837e66954413e6bf973`. Its fresh
  reconstruction passed a 6,600-frame muted race, repeat Star collection and
  save check, preserving 34 Stars with normal castle control restored. It
  requires your compatible ROM and remains an incomplete diagnostic kit.

- Cool, Cool Mountain's first slide Star now has a native reward trigger. A
  prepared Mario route enters the chimney, completes the original slide and
  lower exit, collects the Star and saves. A fresh-process repeat preserves
  the earned total without duplicate credit. The QA pilot uses ordinary stick
  input; original player physics are unchanged. These are development-build
  checks. The [slide development kit](https://github.com/wigwoo1/Super-Mario-64-DS-Enhanced-PC-Port/releases/tag/dev-2026-12-03-slide-verified)
  is pinned to source `26cd063121f9329e38172a5b2476d2d53131b8b4`. Its fresh
  reconstruction passed a 6,600-frame muted repeat-collection/save check,
  preserving 33 Stars with normal control restored. This remains an incomplete
  diagnostic kit requiring your compatible ROM. See
  `port/docs/native-slide-star-trigger-2026-12-03.txt`.

- Native baby/mother penguins have a verified Cool, Cool Mountain mission check:
  Mario picks up the correct baby, crosses the snowman bridge, returns it to
  its mother, collects the spawned Star and saves. A fresh reload and repeated
  delivery/collection keep the total at 32 Stars with no duplicate credit.
  The test uses an isolated prepared save and ordinary automated inputs;
  it does not establish full campaign or all-character coverage.
  The current development build and all 72 host tests pass. See
  `port/docs/native-penguin-delivery-2026-12-03.txt`.
  The [penguin development kit](https://github.com/wigwoo1/Super-Mario-64-DS-Enhanced-PC-Port/releases/tag/dev-2026-12-03-penguin-verified)
  is pinned to source `b79e2e222992937dc784dfa4d30885f02444ddd6`. Its fresh
  reconstruction passed a 10,000-frame muted repeat-delivery, Star collection
  and save test, preserving 32 Stars. The kit requires your compatible ROM
  and remains an incomplete diagnostic release. Older releases retain their
  own earlier verification scope.
- Native Scuttlebugs have selected Hazy Maze Cave checks for spawning, visible
  movement, lunges/damage recovery, Mario punch defeat and three physical coin
  pickups. An original Exit Course/castle/basement/HMC round trip creates fresh
  actors and allows another three-coin payout. These are muted isolated tests
  with prepared earlier access, not a complete earned campaign. Selected Yoshi
  swallowing, egg throwing/wall bursting and three physical coin pickups also
  pass, including an original course round trip and a second three-coin payout.
  Stomp, child/cap variants, Big Boo's Haunt placements and long-session resource
  coverage remain open. See `port/docs/native-scuttlebug-2026-12-02.txt`,
  `port/docs/native-scuttlebug-original-cycle-2026-12-02.txt` and the Yoshi
  swallow/reward/original-cycle follow-ups. Each kit has its own narrower fresh
  reconstruction/runtime record; source checks do not upgrade an older kit.
- The white-door Star receiver/argument bridge is repaired. Selected original
  reward/save, fresh reload/no-repeat award, no-key refusal and original
  castle/character-room exit/re-entry pass. Rabbit/key prerequisites were
  prepared; earning them through a complete campaign and other characters
  remain unverified. See `port/docs/native-white-door-star-2026-12-02.txt` and
  its reload/no-key/original-cycle follow-up records.
- Native regular Piranha Plants have selected visible sleep/wake/bite, Mario
  punch/five-coin reward, regrowth and repeat-defeat checks. Original course
  re-entry creates fresh plants and a fresh coin, but the new-visit pickup
  pilot remains incomplete. This is partial encounter coverage, not complete
  Whomp's Fortress acceptance. See `port/docs/native-piranha-plant-2026-12-02.txt`.
- Native Manta and water rings have selected Dire Dire Docks Mission 2 checks:
  five real ordered ring crossings and healing, Star 7 collection/save, fresh
  reload/repeat without duplicate credit, and original castle/shifted-portal
  re-entry with a fresh Manta and another five-ring reward. Tests use muted
  audio, isolated saves and explicit prepared prerequisites. Skipped-ring reset,
  other characters, long-session resources and listening fidelity remain open.
  Each kit has its own fresh reconstruction/runtime record; see
  `port/docs/native-manta-rings-2026-12-02.txt` for scope.
- Native giant clams now load their original models and animations. Selected
  Dire Dire Docks tests cover opening/closing collision timing, actual damage
  and recovery, the hidden 1-Up pickup, and original castle/portal re-entry
  followed by another pickup without extra credit per visit. Tests use isolated
  prepared prerequisites and muted audio. The Jolly Roger Bay observation route
  still dies underwater; other placements/characters, long-session resource
  accounting and full popup framing remain unverified. Each downloadable kit
  has its own reconstruction/runtime record. See
  `port/docs/native-giant-clam-2026-12-02.txt` for exact scope.
- Native treasure chests and air bubbles are connected. Selected Jolly Roger
  Bay cave checks cover wrong-order reset, correct opening, Star collection,
  saving, repeat credit and original course re-entry. Selected Dire Dire Docks
  checks cover the three underwater chests, air restoration, Star collection,
  save/repeat and course reset. Uncollected bubbles pass original timer expiry
  and draining-water surface removal. The ship interior now has its original
  draining-water actor: opening the single chest lowers the water and restores
  grounded control. These use isolated prepared saves and recorded development
  builds; each kit has a separate reconstruction/runtime record. Original bay/
  eel/ship access and the ship's box Star remain unverified. The current ship
  box test route stops at a wooden step before reaching the box; it is diagnostic.
  See `port/docs/native-treasure-chests-2026-12-02.txt` and
  `port/docs/native-ship-water-2026-12-02.txt` for scope and limitations.
- Selected Luigi Snowman's Land Mission 7 tests collect all eight original
  red coins and the resulting Power Star, save from 51 to 52 Stars, and
  reload/repeat without duplicate credit. Both Stay after Star settings have
  selected checks, including restored igloo control when enabled. These are
  isolated development tests; each downloadable kit has its own narrower
  reconstruction/runtime record. Same-process course cycles, the 100-coin
  Star, other characters and full campaign completion remain unverified.
- Selected Luigi Snowman's Land Mission 6 checks cover the original entrance,
  igloo entry, Power Flower, invisible grate crossing, Star collection and
  saving 50 to 51 Stars. Fresh-process repeats keep 51 without duplicate
  credit. Both Stay after Star setting values have selected muted checks:
  remain in the igloo or return to the castle. These use isolated prerequisite
  saves; they do not establish a complete campaign or all character routes.
- Native attacking books and hidden book generators now use their original
  profiles. Selected muted tests cover all four corridor generators firing,
  one attacking book's activation/damage and Mario defeating it for a blue coin
  worth five coins. Original course exit/re-entry restores fresh book instances;
  the selected book can be defeated and collected again. Other placements,
  characters and repeated corridor firing remain unverified.
- Native Boo, Big Boo, bookshelf and book-switch factories load their original
  resources. Selected muted tests verify the five-Boo prerequisite sequence,
  Big Boo defeat and Star spawn, and a separate three-book puzzle opening.
  The original courtyard entrance-Boo/cage route and course re-entry now pass
  with an isolated prerequisite save. The bookshelf resets closed with all
  three switches restored. These are selected diagnostic checks, not complete
  campaign acceptance.
- Native Mad Piano and haunted chairs now spawn and render. Selected muted
  tests verify piano attacks, damage, linked-chair tipping, safe room-door
  escape, course re-entry with fresh actors and a second piano encounter.
  An unlinked chair jumps, pursues and breaks with original wood/dust effects.
  That stationary chair replay later dies; safe escape and respawning the
  destroyed chair remain unverified. Other placements/courses remain open.
- Native falling blocks and the original spinning floor now have selected
  Mario checks in Luigi's ghost-house maze. The block receives real player
  contact, shakes, drops and disables collision; normal ledge input restores
  Mario to the bank. The spinning floor renders, rotates and supports him.
  Yoshi, Mario, Luigi and Wario each cross the selected seven-tile row in both
  directions with grounded contact on every tile. The group resets after outward
  crossing; each character returns safely. Each also passes the original room
  reset door and a full scene reload, then crosses again on newly created tiles.
  This uses prepared diagnostic saves, not earned campaign entry. Other courses
  and placements remain unverified;
  see `port/docs/native-falling-block-and-spinning-floor-2026-10-27.txt`.
- The original level46 tilting trapdoor (profile160) now receives a real native
  long-jump landing, tilts, settles naturally, and allows a safe jump back to
  solid ground in a muted Wario replay. This is an isolated diagnostic route;
  earned course entry and other variants/placements remain unverified.
  The recovered staircase65 factory creates all three original steps in
  level12 missions 1 and 2. Muted tests verify all three render, child links,
  contact on all three steps and a jump onto the upper landing. Boss-triggered rise has separate selected runtime evidence. Full lifecycle
  remains open. Bookshelf158 and switch213 are connected; see
  `port/docs/native-kaidan65-integration-2026-10-28.txt` and
  `port/docs/native-trapdoor160-integration-2026-10-28.txt`.
- The original course/Star selector now uses one composed screen, with its
  character face and controls below the score. Selected Mario tests verify
  controller-style Mission 1 navigation in 4:3, inverse-mapped face-click
  confirmation for Mission 2 in 16:9, and original course re-entry. Eleven
  focused tests pass. Physical controller hardware, other character strips,
  alternate renderer runtime and arbitrary window resizing remain unverified;
  see `port/docs/native-star-select-single-screen-verified-2026-10-27.txt`.
- Both native arrow-sign types now render and block Mario in selected
  Battlefield tests. Original Exit Course/castle/painting re-entry destroys
  five old signs and loads five fresh instances at matching placements;
  repeat player collision and live mesh queries pass for each direction.
  Other courses, characters and destruction attacks remain unverified;
  see `port/docs/native-arrow-signs-verified-2026-10-27.txt`.
- Native recovery hearts now render, spin and heal in a selected Battlefield
  test. Original Exit Course, castle return and painting re-entry reload a
  fresh heart, which again restores health after real enemy damage. Testing
  exposed a native model-cache buffer sized for 64 entries instead of the
  original 100; the original capacity is restored. A muted course cycle safely
  registers 68 models, clears and reloads the cache, and preserves isolated
  saves. Earlier development builds may crash during this course exit. Other
  heart placements, characters and complete campaign coverage remain unverified;
  see `port/docs/native-healing-heart-reentry-2026-10-27.txt`.
- Native ambient emitters have selected castle playback, range, room reload
  and camera-underwater suppression/resumption checks. The original level8
  mission/collected-Star gate passes a three-case comparison with isolated
  prerequisites. Native sound-distance defaults are initialized through the
  original preset function. Nearby level8 playback, other gates, listening
  accuracy and spatial mixing remain unverified; see the October27 ambient
  reports in `port/docs/`. These are muted component checks, not full campaign
  acceptance.
- Selected Battlefield question blocks have native underside-hit and reward
  checks for Yoshi's fire, Mario's wings, Luigi's vanish and Wario's metal
  abilities, including course exit/re-entry. The separate One-Up, Mega
  Mushroom and Koopa shell block-item tag profiles are linked and ROM-data
  audited. A prepared mission-4 Mega block produced a rendered mushroom that
  Mario collected; the original growth flag and 3Ã— model scale were verified.
  After original Exit Course and painting re-entry, a fresh tagged brick
  paid out a second Mega Mushroom and Mario grew to 3Ã— again in the selected
  prepared-save mission-4 replay. Other placements remain unverified.
  Selected One-Up and shell tags spawn beside their bricks in Whomp's Fortress
  and Jolly Roger Bay. A prepared Jolly Roger Bay replay breaks the tagged
  brick, spawns a shell and has Mario ride it. A prepared Whomp's Fortress
  replay breaks the upper One-Up brick, spawns the green mushroom and raises
  Mario's life count from 4 to 5. After original Exit Course and painting
  re-entry, the brick resets and a second pickup raises lives from 5 to 6.
  A separate replay breaks the lower Whomp's Fortress One-Up brick and
  physically collects its mushroom, raising lives from 4 to 5. After an
  original Exit Course and painting re-entry, this lower brick resets and
  a second physical pickup raises lives from 5 to 6.
  In a selected Jolly Roger Bay course cycle, the shell brick also resets and
  Mario rides a second shell after painting re-entry. A prepared Cool, Cool
  Mountain replay breaks its authored shell brick and has Mario ride the
  spawned shell briefly. After original Exit Course and painting re-entry,
  a fresh brick pays out another shell and Mario rides it briefly again.
  The input pilot later sends him off the mountain, so a long safe ride
  remains unverified. Other
  One-Up placements remain open. See
  `port/docs/native-block-item-tags-2026-12-05.txt`. Mario's active-wing refresh also
  passes after fixing an incomplete native music-call signature. The original
  question-block activation switch now presses, animates, saves and reloads;
  its earned save enables a real Battlefield block reward. Original castle
  inspection entry now passes with a prepared 14-Star Mario save, while a
  13-Star save correctly stays in the castle. The original lobby light-beam
  model and action-button hint now have native checks; it is hidden below
  14 Stars or on reloading an activated save. One original front-door round trip
  reloads the beam and repeats its hint successfully. Earned prerequisite
  progression and broader block contents/placements remain unverified. These tests used isolated saves
  and muted audio. See the October27 question-switch and character reports in
  `port/docs/` for exact scope.
- The Secret Slide's opaque black background replaces the incorrect green
  palette backdrop. Mario's original castle route through Peach's window,
  Star-box hit, Star pickup, Save & Continue, reload and repeat without duplicate
  credit have muted isolated checks. The timer now uses the game's colorful
  number sprites at the top center, and the original timer start/stop behavior
  has a selected runtime check. The checkerboard finish stripe and timed Star
  are visible in the current Secret Slide end replay. Yoshi's original box hit,
  Star collection, saving and repeat collection without duplicate credit also
  have isolated checks. Full course completion and timed-Star save/reload
  remain unverified.
  Rear-plane, fog and all-course rendering still need coverage.
- The October24 checkpoint corrects the native OS clock units: the original
  stopwatch conversion now agrees with real elapsed time in a focused Windows
  test. Timer rendering is verified, while pause, high-score and timed-Star
  flows still need gameplay acceptance. Battlefield lifts, the tilting bridge and switch
  gates have selected gameplay checks. Yoshi boards and dismounts both original
  orange lifts; one also passes original menu exit, painting re-entry and a
  repeated ride. In Mission2, Mario reaches the original switch from the rear,
  activates it, opens both shortcut gates and walks through. After original Exit
  Course and painting re-entry, the switch and both gates reset to their original
  off/closed states; Mario can press and pass through them again. Wider variants
  remain unverified. Koopa's original player win, winning dialogue, Star spawn,
  actual reward collection and original Save & Continue pass selected tests with
  a CRC-valid disk save. A fresh-process reload and repeat pickup also pass
  without duplicate Star credit.
  A selected Mission2 Mario crossing of the tilting bridge now passes with
  native contact, tilt, player carry and stable landing on the far bank.
  Yoshi now also crosses in both directions with native grounded contact and
  stable landings on both banks, including a selected original course re-entry.
  Other characters and broader course-reload coverage remain unverified.
- Native original title/file flow, selected courses and actors, Power Star
  rewards, course-clear behavior, Wanted, and portions of the Rec Room work.
- Coincentration launches through the original Rec Room selector on an isolated
  prepared save. Selected correct and empty block taps, score display, retry,
  Quit and return to the Rec Room pass. A fresh-process reload displays the
  saved high score. Its alternate selector entry also passes two correct taps,
  game over, retry, Quit, and a fresh reload of its separate four-coin record.
  Other minigames and full visual/audio coverage remain open.
- Puzzle Panel launches through the original Rec Room selector on an isolated
  prepared save. Two consecutive board solves, three incorrect moves and
  life exhaustion, game-over notice, retry, Quit and normal Rec Room control
  pass source-build tests. A new process restores the saved high score of 2;
  a zero-score result preserves that record and writes a valid backup. The
  alternate 6x6 entry passes a board solve, advance, Quit and Rec Room return
  on the reconstructed build. Long sessions and listening accuracy remain open.
- Where's Yoshi? launches from the original Rec Room selector on an isolated
  prepared save. Selected source-build tests cover rendering the boxes and
  character, shuffling, a correct selection and next round, two incorrect
  choices, game over, high-score acknowledgement, retry, Quit and normal
  Rec Room control. A fresh process restores the saved high score of 1.
  Later difficulty levels, long sessions and listening remain unverified.
- Sort or 'Splode launches through the original Rec Room selector on a prepared
  isolated save. Background alpha blending restores the upper factory scene.
  Selected source-build tests cover touch dragging into both correct pens,
  two black and one red Bob-omb yielding score 3, timeout and wrong-pen
  explosions, result acknowledgement, retry, Quit and restored Rec Room
  control. A fresh process displays the saved high score of 3 and a
  zero-point wrong-pen result preserves that record. The forty-same-color
  transport threshold, long sessions and listening accuracy remain unverified.
- Shuffle Shell launches through the original Rec Room selector with an
  isolated prepared save. The native source build verifies the two-screen
  ice board, five ordinary touch flicks, shell movement and collisions,
  an 800-point round, result acknowledgement, retry with a relocated target,
  Quit and normal Rec Room control. A fresh process reloads the saved high
  score of 800, launches another shell, and preserves the record through Quit.
  Later target scoring variety, longer sessions, listening accuracy and the
  separate Curling2 scene remain unverified.
- Original particle rendering has selected brick-debris and opening sleep-bubble
  pop checks. Mario breaks a red brick and collects its three coins; Yoshi's
  original character restriction is preserved. A fresh-file intro shows the
  original yellow pop and smaller bubbles, cleanup, and return of Yoshi's normal
  control. Wider effects, renderers and resolutions still need acceptance.
- The native wooden crate has a selected authored Hazy Maze Cave check: Yoshi
  ground-pounds it, original debris renders and all three released coins are
  collected. A same-session distance/off-screen respawn and second Yoshi
  ground-pound also pass with no extra coins. Yoshi can capture this crate,
  swallow it and create its original cuboid egg containing three coins. Mario
  collects all three coins from an ordinary throw. Luigi and Wario also carry,
  throw and break the original HMC crate in muted isolated checks. Yoshi's HMC
  crate resets after course re-entry. Long-distance egg targeting, other crate
  placements and broader course coverage remain unverified.
- Five original castle signposts spawn; Yoshi's selected sign read, dialogue
  closure and two ground pounds have muted runtime checks. Black sign text now
  appears on a light parchment card, while white Lakitu dialogue retains its
  dark translucent card. Dialogue appearance was checked on D3D11; software
  renderer appearance and wider dialogue coverage remain unverified.
- Controller navigation is verified for several original title, file, pause,
  Game Options, course-clear and minigame menus. Physical Xbox hardware and all
  menu/game combinations have not been accepted. Recent player feedback reports
  that A does not confirm selections in the in-game pause menu. The October22
  checkpoint adds a keyboard/controller Controls page through Controller Modes,
  configurable gameplay bindings and separate stick deadzones, with selected
  muted menu/gameplay checks. It does not establish every pause-menu action;
  physical Nintendo Switch Pro acceptance remains pending.
- The Windows renderer offers resolutions up to 3840x2160, a repositionable
  minimap, and other PC settings. Render-distance presets have a verified native
  4K distant-Goomba body/shadow case and a 720p Bob-omb body/shadow and red-coin
  body case. Internal resolution can change independently of window size and
  includes Native DS (256x192), 360p (640x360), and 480p (854x480). All three
  lower presets now pass muted castle runtime captures at their requested
  internal sizes; window preference remains fixed at 1280x720. Dedicated video,
  window-independence and minimap-HUD CTests pass.
  Coin-shadow pixels and broader actor coverage remain incomplete. Game logic remains at
  the original scene rate; higher presentation targets repeat frames, and
  interpolation is future work.
- Native audio can be enabled with `SM64DS_PC_NATIVE_AUDIO=1`. It plays original
  sequences and effects in selected tested scenes, but remains opt-in and
  diagnostic. Listening fidelity, spatial effects, shared voice/channel
  behavior and coverage across the game remain incomplete.
  `SM64DS_PC_AUDIO_MUTED=1` silences device output while keeping the engine
  running for tests. Castle footsteps/birds, coin sound completion, and two
  Battlefield cannon positions have bounded checks; this does not establish
  listening accuracy or complete sound compatibility. Recent player feedback
  reported missing title/start/selection and save-selection sounds. The October22
  checkpoint connects the original menu's SDK events and handle lifetimes;
  selected muted title/save/options checks now produce non-silent PCM. The stage
  sound-bank table also retains its correct shared layout. Lakitu cloud timbre,
  some mixed-scene clipping and broader audio fidelity remain open.
  An optional Gameplay setting plays Rec Room music while paused, retaining the
  current song's sample position for resume; selected castle/Battlefield/Wanted
  flows and an exact resumed-PCM comparison have muted/offline checks.
- Original title/course entry, selected cannon and water-bomb encounters,
  repeat Star credit, pause/re-entry and selected audio flows have isolated
  runtime checks. See the dated `port/docs/` checkpoints for exact coverage and
  limitations; no single checkpoint establishes a complete port.
- The original 20-, 40- and 60-Star Toad placements have selected isolated
  runtime checks. The 20-Star reward was collected, saved, reloaded and repeated
  without duplicate credit. The 60-Star reward was also collected, saved,
  reloaded and repeated without duplicate credit using a synthetic 60-Star
  prerequisite save. The companion/variant branch still needs separate checks.
- The original upstairs Star Gate now renders and follows its 50-Star/Mario
  rule. Yoshi's denial, Mario's eligible entry, return of normal player control,
  and the original 60-Star Toad Star's collection/save/reload/repeat path have
  muted isolated checks. This is selected coverage, not a complete castle or
  all-course gameplay acceptance.
- Native Chain Chomp, its stump/fence release and Star reward, plus castle and
  Battlefield tree visibility/reload, have selected isolated runtime checks.
  The October22 audio checkpoint restores Battlefield's bank33 for Chain Chomp
  bark/bounce; isolated cue renders are non-silent and gameplay events reach the
  correct bank. Listening accuracy is unverified. A diagnostic approach replay
  stalls at a bridge wall and does not establish full encounter acceptance.
  The Battlefield flower warp works in both directions, preserves its original
  destination/fade/cooldown behavior, and survives course exit and re-entry in
  a muted isolated replay. The original Lethal Lava Land painting can also be
  entered again after course exit; both moving lava bridges unload and respawn
  with working collision for repeat crossings. These results use isolated
  test saves and selected courses; other course and mountain warp points were
  not tested.
  The volcano ring launches visible flame particles. A Mission 1 replay
  verifies that a falling flame hits Luigi on the ring, starts his burn
  animation, and removes one health wedge before he touches the lava.
  The flame actor retires after the hit. A follow-up replay steers Luigi
  along the ring during the burn and verifies that he regains normal
  movement and stops safely on the walkway.
  Another Luigi replay jumps from the stone ring to the crater and enters
  the volcano interior through the original transition. Luigi lands on the
  interior entry platform and crosses the lower stepping stones. One
  replay rides the first lift to the end of its rising path. Another
  backflips off the lift earlier, lands safely on the slamming slab's
  ledge, and triggers its full tip, hold, rise and reset cycle. The slab
  draws with its original collider enabled. Additional replays verify
  side collision and Luigi landing on the deployed slab. Walking off
  and attempting a jump back both led to a downhill slide. A safe
  return from the deployed slab remains unverified. A separate route
  waits for the slab to rise, crosses on fixed ground and backflips
  from the lower ledge to the raised west shelf. Luigi finishes standing
  safely on the shelf with normal control and full health. A second
  replay follows the shelf to the first coin island along the west wall.
  A longer replay makes all five island landings and collects each
  coin in order. Luigi finishes safely at full health after landing
  farther west on the fifth island. A separate replay shows the first
  interior jet hitting Luigi there, followed by his normal controls
  returning on the stone ledge. A timed replay waits for each jet to
  retract, walks across both paths safely, and jumps to the next raised
  ledge. Luigi finishes grounded with full health. The north-ramp
  replay long-jumps over the Bully, recovers from one grounded knockback
  on the far side, then crosses the ramp gap and reaches the first
  climbing pole at full health. Luigi grabs and climbs that pole, jumps
  across to the next pole's platform, and stops safely on the stone.
  A longer replay climbs the second pole, lands on the walkway, and
  collects the Hot-Foot-It into the Volcano Star. The original Save &
  Continue screen writes the Star to an isolated save and returns
  control in the castle. A fresh launch restores the earned Star and
  the total of 23. Luigi enters through the original painting and
  volcano entrance, collects the same Star again, and uses Save &
  Continue. The total stays at 23 and both isolated save files remain
  byte-identical. A separate replay on the route to the other volcano
  Star verifies Luigi landing on the second moving lift from the
  first, riding it, and jumping to the original pole. Luigi climbs
  and jumps off the first pole, lands on the ledge at the base of the
  taller pole, and regains normal control. A longer replay climbs
  the taller pole and jumps onto the shelf above it. Luigi clears
  the last two gaps, collects Inside the Volcano during the second
  jump, and lands on the Star shelf. Save & Continue writes the
  distinct Star to the isolated file and returns control in the
  castle. A fresh launch restores Inside the Volcano and 23 Stars.
  Luigi collects it again and saves with the same total and
  byte-identical isolated save files. A knockback-free passage by
  the interior Bully still needs verification.
  The original course menu opens Flaming Silver Stars from an isolated
  save prepared with the first six course Stars. All five Silver Stars,
  the reward and its camera, and the shell block spawn at their original
  placements. The same build's Mission 1 replay has none of those
  mission-specific placements. Luigi hits the item block from
  underneath, the original green shell appears, and contact puts him
  in the native riding state. The muted replay rides across the lava at
  full health before eventually taking damage on the unattended route.
  A controlled replay steers the shell through open lava and hops
  onto the eastern Silver Star. The mission counter advances to one,
  and Luigi remains mounted. A longer replay crosses the open lava,
  clears the wall at the second island, then jumps into its Silver Star.
  Luigi stays mounted and takes the open lane past the sliding puzzle
  to the next ramp, where he rides into a third Silver Star. The
  replay then follows the outer lava lane and jumps into a fourth
  Silver Star. The replay then jumps onto the tall ramp and collects
  the fifth Silver Star, which reveals the Power Star. Luigi regains
  control after the reveal and rides to the reward on the same shell.
  Luigi collects the Power Star, uses the original Save & Continue
  screen, and regains control in the castle. The new Star is recorded
  in an isolated save. A fresh launch restores 29 Stars and the gold
  Mission 7 plate. Luigi repeats all five pickups, collects the same
  Power Star, and uses Save & Continue. The total stays at 29 and both
  isolated saves remain byte-identical. A continuous unlock playthrough
  remains unverified.
  The native lava surface effect produces bubbling particles in the
  exterior and inside the volcano.
  The two original lava-bubble fountains in the volcano interior each
  completed four launch, bounce, and retirement cycles during a Luigi
  replay. Both fire and smoke effects rendered. A second replay verifies
  that a jumping bubble hits Luigi on the east stone ledge and starts the
  original burn and health loss. Luigi recovers normal control on the ledge.
  The original flamethrowers now run natively. A selected Luigi replay
  shows the outdoor grate firing and verifies that the three interior
  nozzles extend and retract on their 60-update phases. The interior
  particle trace records both flame effects during the entrance sweep,
  where the star transition masks the view of the jets. On the outdoor
  grate, a second Luigi replay verifies contact, the original burn and
  health loss, and returning to normal walking on the stone path. Other
  flamethrower placements and variants still need contact coverage.
  Both original Lethal Lava Land mesh lifts spawn. A selected Luigi replay
  clears the guarded island, boards the east lift, rides its entire route
  and jumps onto the far bank. The west lift cycles through both original
  endpoints. Luigi then balances along the rolling log, jumps onto the
  raised stone bank and walks farther across it. After Exit Course and
  re-entry through the castle painting, both mesh lifts and the log spawn
  fresh. Luigi repeats the full east lift ride and safe log dismount.
  A Red-Hot Log Rolling replay uses a prepared prerequisite save to
  select Mission 4 through the original menu. Luigi waits before
  boarding the volcano ring, crosses while the flame jet is retracted,
  rides the eastern lift and log, and walks down the narrow slope to
  collect the original Power Star. Save & Continue records the new Star
  and returns control in the castle. A fresh launch restores the gold
  Mission 4 plate and the 18-coin record. Luigi repeats the route and
  collects the Star again. Save & Continue keeps the total at 26 and
  both isolated saves remain byte-identical.
  A separate earned-progression run now carries one genuine File A through
  original Missions 1, 2, 3, and 4 in order. Each mission is selected by the
  original course menu with no mission override, and each Star is saved with
  the game's Save & Continue. The Mission 4 run starts at 25 Stars with the
  first three Lethal Lava Land flags, rides the original log, reaches the
  authored Star, and saves at 26 Stars with all four flags. Its CRC-valid
  save changes only the new course-Star flag; the existing 27-coin course
  record and minigame save are preserved. This verifies one course's earned
  four-mission chain, not completion of the full game.
  The November 19 Windows preview has separate Luigi replays for the three
  small Bullies, Big Bully, and the Power Star. The first pickup increases
  File A from 22 to 23 Stars. A repeat pickup keeps the total at 23 through
  the original Save & Continue flow and a fresh launch.
  The November 20 development replay also completes the fight and saves
  with 23 Stars and unchanged course Star flags. Its test pilot reacts to
  a charging Bully even when a stunned Bully is closer to Luigi.
  An earned save from Mission 1 unlocks Bully the Bullies in the original
  mission menu. Luigi defeats all three small Bullies and Big Bully,
  collects the Mission 2 Star, and uses Save & Continue. The isolated
  campaign save advances from 23 to 24 Stars and records both missions.
  A separate Boil the Big Bully replay enters Mission 1 through the
  original painting, rides the moving mesh lift across the lava, and
  jumps onto the solo Big Bully's arena. All nine original falling
  blocks on the way to the reward platform initialize and remain hidden
  and non-solid before the reward. Luigi defeats the solo Big Bully,
  and his Power Star appears at the original reward platform. All nine
  blocks render after the reveal. Luigi triggers the falling blocks,
  jumps across three tiers and reaches the stone reward platform. He
  collects the Power Star, uses the game's Save & Continue menu and
  regains control in the castle. The isolated save records the new Star.
  A fresh launch restores the recorded Star. Luigi repeats the boss,
  bridge and collection sequence through the original menu. Save &
  Continue keeps the total at 23 and both isolated saves byte-identical.
  Selected Luigi replays verify Lethal Lava Land puzzle tile contact, all
  14 bonus coins spawning, and a route that collects all eight red coins.
  Luigi collects the revealed Power Star, saves, and reloads with the new
  credit in an isolated file. A second Luigi pickup leaves the total and
  saved credit unchanged. Separate Mario, Yoshi, and Wario fixtures also pass
  the eight-coin route, Star pickup, Save & Continue, and a fresh reload. The
  Yoshi and Wario replays time the jump using the moving tiles' live state.
  With Gameplay's Stay After Star setting enabled, a local Luigi replay
  also verifies the in-course save prompt, continued movement in the
  course, and retained Star credit after a fresh launch. A separate replay
  chooses Not now, continues in the course with the new Star for that session,
  and reloads the prior total from an unchanged save.
  The original gold choice cursor remains visible over the PC dialogue card.
  The native save prompt's cursor follows directional input in tested D3D11
  and Mesa llvmpipe OpenGL software sessions.
  A selected open-ground camera test confirms that stopping Yoshi no longer
  pulls the original camera closer. Free-camera movement has software replay
  checks; physical Nintendo Switch Pro behavior remains unverified.
  The October22 checkpoint adds25..300% free-camera sensitivity, independent X/Y
  inversion and Off/Gentle/Smooth acceleration. Selected menu/gameplay checks
  pass; physical Nintendo Switch Pro acceptance remains pending.
  Broader all-course acceptance remains incomplete. Star, coin, health and life counters
  use original game artwork beside the minimap, scaling with its size. The counter
  layer now renders at the selected internal resolution, including 4K; original
  DS icon detail and the minimap itself remain source-resolution. Selected
  English/Yoshi coin collection, contact damage, large-map and map-off checks
  pass with muted output; other character/language coverage remains incomplete.
  Local SUPIR and AI Generated 4K pack loading is available for supported
  materials. Production packs, broader asset coverage, online VS and browser
  Download Play remain open.

## Downloading a development build

Use the repository's **Releases** page. Build kits contain precompiled native
code, with ROM-derived data objects omitted. They are developer previews, not
ready-to-run game executables. A local assembly step recreates those objects
from your own ROM and links the native game on your computer.

**Packaging correction, October22:** use only a corrected format-2 kit. An audit
found ROM-derived camera configuration data in older precompiled kit objects;
those downloads did not meet the intended ROM-free rule. Format2 omits every reviewed
generated data object, including camera, minigame and stage-sound
tables. They are regenerated locally from your cartridge. A source checkout or
an older kit with only10 omitted objects is not equivalent to a corrected kit.

Requirements: Windows, Python 3, `ndspy==4.2.0`, and Visual Studio Build Tools
with **Desktop development with C++** (x86 tools and Windows SDK). The release
archive contains the matching source; extract it to a short writable path.

1. Install those requirements. Install ndspy with `py -3 -m pip install ndspy==4.2.0`.
2. Drag your ROM onto `ASSEMBLE-PC.cmd` in the extracted build-kit folder.
3. Once local assembly succeeds, double-click `Play.cmd`.

The ROM must have SHA256
`ce5829aaa79f06c67140ed1f45cbca738b0a9d0180538c8c1498472d859db032`.
Keep your normal saves separate when experimenting with previews.

## Source and verification

The original decompilation source lives in `src/` and `include/`; host changes
live in `port/` and generated local copies. `SOURCE-MANIFEST.json` records the
published source hashes. Each build kit records its exact source commit,
precompiled-object hashes, and generated-data hashes.

The October 18 development checkpoint compiled and passed 52/52 CTest checks
and 8/8 Buddy adapter checks. The later Buddy checkpoint also passed a
6,000-frame grounded conversation replay and a 7,500-frame mission-2 cannon
opening replay. See `port/docs/native-buddy-cannon-verified-2026-10-18.txt`.
The persistence checkpoint additionally verified repeat conversations and
Save/Quit/reload across 7,800- and 7,500-frame replays; see
`port/docs/native-buddy-persistence-verified-2026-10-18.txt`.
These checks do not establish complete gameplay compatibility.
The cannon checkpoint additionally passed 53/53 CTests, four cannon adapter
checks and a 7,500-frame original-menu/Buddy opening/cannon aim-and-fire replay.
See `port/docs/native-cannon-integration-2026-10-19.txt` for exact scope and limits.

For a full source build, prepare your local ROM extraction and asset catalog,
then use `port/build-port.cmd` for the component checks and build the explicit
`sm64ds_pc` CMake target for the game. ROM-free symbol lists in `port/build-support/`
supply the current indirect data link closure on a fresh checkout. The native
build does not need the proprietary original DS compiler.

## Credits and license

Original decompilation: Tango and the contributors listed in [CREDITS.md](CREDITS.md)
and the attribution files. The upstream [README](README.upstream.md) is retained.
Source is distributed under the original [MIT license](LICENSE). Nintendo game
assets are not covered by that license and are supplied locally by the user.
This is an independent fan development project and is not affiliated with Nintendo.


