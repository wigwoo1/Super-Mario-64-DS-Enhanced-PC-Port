"""Package native object code while omitting every ROM-derived data object.

The consumer regenerates and compiles those objects using their own ROM. A
fresh-folder reconstruction and runtime check are required before publication.
"""
import argparse
import hashlib
import json
import pathlib
import re
import shutil
import sys
from native_kit_data import DATA_SOURCES, HOST_DATA, local_source, validate_generated_inputs, validate_manifest, source_snapshot_digest

ROOT = pathlib.Path(__file__).resolve().parents[2]
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('public_source', type=pathlib.Path)
    parser.add_argument('output', type=pathlib.Path)
    args = parser.parse_args()
    output = args.output.resolve()
    if output.exists():
        raise ValueError('Use a fresh build-kit output directory')
    sys.path.insert(0, str(ROOT / 'tools'))
    from pc_publication import source_files
    snapshot_digest = source_snapshot_digest(ROOT, args.public_source.resolve(),
                                             [name for name, _ in source_files()])
    ninja = (ROOT / 'build/port/build.ninja').read_text()
    line = next(x for x in ninja.splitlines() if x.startswith('build sm64ds_pc.exe:'))
    inputs = line.split(': ', 1)[1].split(' | ', 1)[0].split()[1:]
    assert all(x.endswith('.obj') for x in inputs)
    validate_generated_inputs(inputs)
    if {local_source(x) for x in inputs if local_source(x)} != DATA_SOURCES:
        raise ValueError('Reviewed local-data object roster differs from this build')
    shutil.copytree(args.public_source, output,
                    ignore=shutil.ignore_patterns('.git', '__pycache__', '*.pyc'))
    kit = output / '.native-kit'
    (kit / 'objects').mkdir(parents=True)
    prebuilt, local = [], []
    for index, original in enumerate(inputs):
        original = original.replace('\\', '/')
        source = local_source(original)
        if source:
            local.append({'source': source, 'object': f'local-{index:04d}.obj',
                          'source_sha256': hashlib.sha256((ROOT / source).read_bytes()).hexdigest()})
            continue
        data = (ROOT / 'build/port' / original).read_bytes()
        # Replace the compiled-in local checkout fallback with ".". The launcher
        # supplies SM64DS_ASSET_ROOT explicitly. Preserve COFF offsets and sizes.
        for prefix in (str(ROOT).encode(), ROOT.as_posix().encode()):
            data = data.replace(prefix, b'.' + bytes(len(prefix) - 1))
        relative = f'.native-kit/objects/{index:04d}.obj'
        (output / relative).write_bytes(data)
        prebuilt.append({'path': relative, 'sha256': hashlib.sha256(data).hexdigest(), 'origin_object': original})
    assert {x['source'] for x in local} == DATA_SOURCES
    library = (ROOT / 'build/port/ntr.lib').read_bytes()
    for prefix in (str(ROOT).encode(), ROOT.as_posix().encode()):
        library = library.replace(prefix, b'.' + bytes(len(prefix) - 1))
    (kit / 'ntr.lib').write_bytes(library)
    prebuilt.append({'path': '.native-kit/ntr.lib', 'sha256': hashlib.sha256(library).hexdigest(), 'origin_object': 'ntr.lib'})
    # Read the same build graph used for the objects above. A saved command
    # listing can predate new data symbols while still having the right number
    # of generators, yielding a kit that cannot reproduce the tested data.
    commands = [line.split(' = ', 1)[1] for line in ninja.splitlines()
                if line.lstrip().startswith('COMMAND = ')]
    generators = []
    for command in commands:
        if ' && ' not in command or '.py ' not in command:
            continue
        match = re.search(r'(' + re.escape(ROOT.as_posix()) + r'/port/tools/\S+\.py) (.*)"$', command)
        if not match:
            continue
        argv = [match[1]] + match[2].split()
        if any(pathlib.Path(a).name in HOST_DATA for a in argv):
            generators.append([a.replace(ROOT.as_posix(), '{root}') for a in argv])
    assert len(generators) == len(HOST_DATA), (len(generators), generators)
    generators.append(['{root}/port/tools/native_kit_data.py', '{root}'])
    shutil.copyfile(ROOT / 'build/port/host-src/pc_link_data.json', kit / 'link-names.json')
    requests = []
    for line in (ROOT / 'build/pc-game-link-history.log').read_text(errors='replace').splitlines():
        if 'unresolved external symbol ' in line:
            requests.append('unresolved external symbol ' + line.split('unresolved external symbol ', 1)[1])
    (kit / 'link-requests.txt').write_text('\n'.join(dict.fromkeys(requests)) + '\n')
    link_block = ninja.split('build sm64ds_pc.exe:', 1)[1].split('\n\n', 1)[0]
    libraries = re.search(r'  LINK_LIBRARIES = (.+)', link_block)[1].split()
    libraries = [x for x in libraries if x.lower() != 'ntr.lib']
    assert all(re.fullmatch(r'[A-Za-z0-9_]+\.lib', x) for x in libraries)
    metadata = {'format': 2, 'source_commit': 'PENDING', 'source_manifest_sha256': snapshot_digest,
                'runtime_dependencies': [{'id': 'sdl3', 'version': '3.2.28',
                    'sdk_sha256': 'dc8328a923643a19a53e54ca418e8e2ac49f3cf6c95e90bbebf758cd3a00c2fb'}],
                'prebuilt': prebuilt, 'local_objects': local, 'generators': generators,
                'system_libraries': libraries, 'root_fallback': 'Compiled local checkout paths replaced with dot; launcher sets SM64DS_ASSET_ROOT.'}
    metadata['status']=(
        f'Experimental incomplete native port. Format 2 omits all {len(DATA_SOURCES)} reviewed ROM-derived '
        'data objects, including camera/minigame/stage-sound data, for local regeneration. '
        'Native Scuttlebugs pass selected HMC spawning/rendering, lunge/contact/recovery, '
        'Mario punch defeat and three real coin pickups, plus original Exit Course/castle/'
        'basement re-entry with fresh actors and another three-coin payout. Earlier access '
        'is prepared. Selected Yoshi swallow/egg flight/wall burst and three physical '
        'coin pickups also pass, including an original course round trip and second '
        'egg payout. Stomp, child/cap variants, BBH placements and long-session '
        'resources remain open. Baby/mother penguin adapters compile and pass linked '
        'data checks. A prepared-save Mario mission check verifies correct baby '
        'pickup, snowman crossing, mother recognition, Star collection and saving. '
        'Fresh reload and repeated delivery/collection preserve 32 Stars without '
        'duplicate credit. Other characters and full campaign coverage remain open. '
        'The native Cool, Cool Mountain slide Star trigger passes selected Mario '
        'chimney entry, original slide/lower exit, physical Star1 collection and '
        'disk saving. A fresh-process repeat preserves the earned Star total. '
        'The input-only QA pilot does not change original player physics. '
        'Other characters and normally earned course access remain unverified. '
        'Native slide manager356 has selected prepared Mario trigger/countdown/removal, '
        'original castle/course reentry and repeat trigger checks; native sub-sequence32 '
        'starts on both visits with saves unchanged. Listening accuracy and full campaign '
        'remain unverified. '
        'Native racing penguin259 has selected prepared Mario original chimney/race/valid '
        'finish/winning-dialogue/physical Star3/save checks, first33to34 and fresh-process '
        'repeat34to34. Race rules, shortcut detection and player physics are unchanged. '
        'A separate prepared source-build losing-race check verifies original loss dialogue, '
        'no Star and unchanged saves. A later source-build original castle/course round trip '
        'reloads a fresh racer and verifies winning Star3 collection/save33to34 and '
        'fresh earned-save repeat34to34. Initial '
        'access is prepared. A separate source-build shortcut-tunnel check verifies '
        'the original penalty dialogue, no reward and unchanged saves; earned '
        'access, other characters and long sessions remain open. '
        'Native Cool, Cool Mountain snowman manager/head/body source tests cover prepared '
        'Mario dialogue, checkpoint, reunion, physical Star5 collection/save35to36 and '
        'fresh-process repeat36to36. Original course cycles recreate the saved manager '
        'or Mission5 head/body at their original placements with unchanged saves. '
        'Those cycle checks use a spawn-area census; a complete reunion after an '
        'in-process cycle, other characters and dialogue-camera polish remain open. '
        'Native ice-sheet actor295 has prepared Wario source-build checks for the '
        'roof/chimney/slide approach, ground-pound break, shatter effects, collision '
        'removal and original course re-entry respawn. Mario ground-pound refusal '
        'also passes, with saves unchanged. Luigi/Yoshi refusal, Mega interaction '
        'and repeated breaking after in-process reset remain unverified. '
        'Original actor rules and player physics are unchanged. '
        'Native mountain ski lift63 has selected prepared Mario boarding, neutral '
        'riding, endpoint reversal, lower-bank jump dismount/reboarding, original '
        'castle/course reset and upper-bank jump/one-red-coin source checks. '
        'Walking off the tilted lower end failed. Other characters, all eight '
        'red coins and their Star, Mega interaction and listening remain open. '
        'Prepared Yoshi source-build tests verify lower campfire swallowing, '
        'ice-block melting, red-coin collection and original course reset. '
        'Manual controller acceptance and the full eight-red-coin reward remain open. '
        'A kit is not verified until its own fresh reconstruction and runtime pass. '
        'The white-door Star receiver bridge is '
        'repaired; selected reward/save, fresh reload/no-repeat award, no-key refusal '
        'and original castle/character-room round trips pass with prepared prerequisites. '
        'Native regular Piranha Plants have selected sleep/wake/bite, punch/five-coin '
        'reward, regrowth and repeat-defeat checks. Course re-entry creates fresh plants '
        'and a fresh reward; selected Mario new-visit pickup and bite/recovery '
        'source checks pass. These are '
        'source-build encounter checks; each kit has a separate fresh runtime scope. '
        'Native Manta/water rings have selected original Mission2 five-ring/healing, '
        'Star7 collection/save, fresh reload/repeat without duplicate credit, and '
        'original castle/shifted-portal course-reentry/reset/reward checks. These use '
        'muted isolated tests with explicit prepared prerequisites. Skipped-ring reset, '
        'other characters, long-session resources and listening fidelity remain open. '
        'Each kit has its own narrower fresh reconstruction/runtime verification. '
        'Native giant clams have selected Dire Dire Docks opening/closing, damage/recovery, '
        'hidden 1-Up pickup and original course re-entry/recollection checks. Each visit '
        'grants one life. Prepared prerequisites and diagnostic initial entry are explicit. '
        'The bay observation route still dies underwater; other placements/characters, '
        'long-session resources, full popup framing and listening fidelity remain open. '
        'Selected recorded native builds verify treasure-chest ordering, cave/underwater Star '
        'collection/save/repeat and course reset. Native ship water drains after the original '
        'single chest opens; natural air bubbles pass pickup, timer expiry and moving-water '
        'surface removal. Initial diagnostic entries and prepared prerequisites are explicit. '
        'Original bay/eel/ship access and the ship box Star remain unverified; its current '
        'test route stops at a wooden step before the box. Each kit has its own narrower '
        'fresh reconstruction/runtime record in BUILD-VERIFICATION.txt. '
        'Secret Slide original castle-to-slide entry through Peach\'s window, ITEM_BLOCK21 '
        'hit by Mario, Star pickup, Save & Continue, reload and repeat without duplicate credit '
        'pass in muted isolated tests. Yoshi box hits, collection, saving and repeat '
        'pickup without duplicate credit also have isolated checks. The timer '
        'starts/stops through original course surfaces and its colorful original-art PC HUD '
        'is top-centered. Pause, high-score and timed-Star flows remain unverified. The original '
        'course uses a floor-triggered finish and timed Star, with no separate finish-line actor; '
        'its original checkerboard finish stripe is visible in a selected current replay. '
        'Selected title/file/course, Toad/Star Gate reward/save/reload/repeat, cannon, '
        'original gold cannon aiming sight at DS/720p/4K (including map-hidden), repeat rides '
        'and Battlefield re-entry, Chain Chomp release, Battlefield flower-warp return/re-entry, '
        'Lethal Lava Land painting entry and moving bridge reload/collision, and Wanted flows '
        'have isolated checks. Koopa the Quick spawns, talks, accepts and completes its native '
        'path. '
        'A genuine earned File A also completes Lethal Lava Land Missions 1 through 4 in order '
        'through the original menu and Save & Continue; the first three Star flags are carried '
        'into Red-Hot Log Rolling, whose original Star saves as the fourth flag. This is one '
        'course chain, not full-game completion. Selected original Mario wins, winning dialogue, Star spawn, actual '
        'collection, original Save & Continue, and a fresh-process repeat pickup '
        'without duplicate Star credit pass with CRC-valid disk saves. '
        'The October24 native OS clock correction passes a real elapsed-time test '
        'through the original HUD conversion; complete timer/pause/high-score flows '
        'remain unverified. Battlefield lifts, tilting bridge and switch gates are '
        'covered by selected checks. Yoshi rides and dismounts both original orange '
        'lifts; one also passes original Exit Course/painting re-entry/repeat ride. '
        'Mission2 Mario reaches the original switch, opens both shortcut gates and '
        'walks through. Original Exit Course/painting re-entry resets the switch and '
        'gates; Mario presses and passes through again. Broader variants remain unverified. '
        'The native seven-tile falling-block row in level46 has selected muted, ' +
        'two-way crossings and original reset-door scene reload checks for Yoshi, ' +
        'Mario, Luigi and Wario. All seven tiles receive grounded contact and the ' +
        'fresh row is crossed again after reload. Prepared diagnostic saves/course ' +
        'picker only; earned campaign entry and other placements/courses remain ' +
        'unverified. Wario also completes a native profile160 trapdoor long-jump ' +
        'landing, tilt, natural settling and safe recovery. This is a diagnostic ' +
        'level46 route. KAIDAN65 passes authored three-step spawn and master ' +
        'visibility checks in level12 missions1/2; all three render, child links ' +
        'are correct, and Mario traverses all three steps and the upper landing in a muted test. ' +
        'Boss-triggered rise and lifecycle remain open. ' +
        'Bookshelf158 and switch213 now pass the original three-book puzzle, ' +
        'shelf opening and original course exit/re-entry with a fresh closed shelf. ' +
        'Native piano249 and chairs326 spawn/render; selected checks cover piano ' +
        'attack/damage, linked-chair tipping, safe escape, fresh course instances ' +
        'and repeated piano activation. An independent chair leaps and breaks ' +
        'with original wood/dust; the stationary replay later dies. Safe independent ' +
        'chair escape and destroyed-chair re-entry remain unverified. ' +
        'Native attacking books327 and hidden generators328 use their original ' +
        'profiles. All four corridor generators fire visible projectiles in a ' +
        'selected muted test. Mario defeats one attacking book, collects its ' +
        'original five-coin blue reward, exits and re-enters through the original ' +
        'game, then defeats and collects it again. All three books and four ' +
        'generators receive fresh instances. Other characters/placements and ' +
        'repeated corridor firing remain unverified. ' +
        'Native Boo/Big Boo resources load; ' +
        'three distinct ordinary Boo defeats, separate five-coin payouts and the main-hall boss counter ' +
        'advancing to three are verified. A separate Mission1 replay verifies the original rear entrance, ' +
        'the two additional area6 Boo defeats and their five-coin payouts. A continuous Mission1 run ' +
        'now verifies all five defeats and collected payouts, the same boss counter reaching five, ' +
        'and Big Boo activation with safe player control. Selected later checks cover ' +
        'Big Boo defeat and Star spawn; full campaign acceptance remains open. ' +
        'Selected original brick debris and the opening sleep-bubble pop render; '
        'Mario collects the brick coins and the original Yoshi restriction is preserved. '
        'Wider effects remain open. '
        'October22 camera '
        'lens/menu-input fixes and original-menu audio/stage-bank routing have selected '
        'muted checks; physical Nintendo Switch Pro and listening fidelity are unverified. '
        'Some mixed audio still clips. Lakitu cloud timbre, mountain/all-course warp coverage, minimap '
        'broader gameplay remain open. Star/coin/health/life counters now use original art and scale with '
        'the minimap; selected English/Yoshi coin/damage/scaling/map-off checks pass. Other character/language '
        'coverage remains incomplete. Native audio remains opt-in/diagnostic. '
        'A selected authored Hazy Maze Cave wooden crate receives Yoshi ground-pound, '
        'renders original debris and releases three coins that are collected. Entry used '
        'the diagnostic picker; same-session respawn/repeat pound yields no duplicate payout. '
        'Yoshi capture/swallow creates the original cuboid egg carrying three coins. '
        'A nearby-wall egg flight/burst and three-coin pickup are verified. '
        'Mario collects all three coins after an ordinary crate throw; Luigi and Wario '
        'have selected carry/throw/break checks. Original HMC entry and Yoshi crate '
        'course re-entry/repeat payout have isolated acceptance. Long-distance egg '
        'targeting, other placements and broader character coverage remain unverified. '
        'Selected Battlefield question-block rewards and course re-entry pass for '
        'Yoshi fire, Mario wings, Luigi vanish and Wario metal. Mario active-wing '
        'refresh passes after a native music-call signature repair. The original '
        'question-block activation switch presses, animates, saves and reloads; '
        'an actually earned activation save enables a real Battlefield Feather pickup. '
        'Original castle inspection entry with a prepared14-Star Mario save and '
        '13-Star denial pass selected checks. The lobby light-beam model/hint and '
        '13-Star/activated-save visibility have native checks. An original front-door '
        'round trip reloads the model and repeats its hint. Earned '
        'prerequisite progression and other block contents/placements remain unverified. '
        'Native ambient emitters have selected castle playback/range/room reload and '
        'camera-underwater suppression/resumption checks. Their original level8 '
        'mission/collected-Star gate passes isolated comparisons. Native sound-range '
        'defaults use the original preset initializer. Nearby level8 playback, other '
        'gates, listening fidelity and spatial mixing remain unverified. '
        'Native recovery-heart model/spin/contact/actual health restoration and '
        'original Battlefield Exit Course/castle/painting re-entry/repeat healing '
        'pass a selected Mario test with prepared prerequisites. The native '
        'common-model cache now reserves the original100 twelve-byte entries '
        'instead of64; a muted course cycle exercises68, clears and rebuilds '
        'the cache without the earlier stage-cleanup crash. Other heart '
        'placements/characters and full campaign coverage remain unverified. '
        'Both native arrow directions have selected Mario mesh/player collision '
        'and original Battlefield course-reentry checks, with five old actors '
        'unloaded and five fresh placements restored. The original Star selector '
        'uses one canvas with live character controls; controller-style Mission1 '
        'and composed face-click Mission2 entry pass selected4:3/16:9 checks. '
        'Other character strips/courses, destruction attacks, physical controller '
        'hardware and alternate renderer runtime remain unverified. '
        'Five original castle signposts spawn; Yoshi\'s selected original sign read, two '
        'ground pounds, dialogue close and normal control restoration pass muted runtime checks. '
        'Black sign text receives a light parchment dialogue card while white Lakitu text keeps '
        'the dark card; contrast was visually checked on D3D11. Software-renderer appearance and '
        'other dialogue coverage remain unverified. '
        'The first native Rainbow Ride flying carpet has a selected Yoshi route check, '
        'including obstacle climb, long-jump reboarding, safe endpoint dismount and '
        'reset. The other three paths and Rainbow Ride course re-entry remain unverified. '
        'Native Hoot has selected dialogue, carry, steerable flight, release and movement '
        'recovery checks for prepared character saves. Yoshi completes original Tall Tall '
        'Mountain Exit Course, castle key-door/stair/painting return, mission2 re-entry '
        'and a second ride with a fresh Hoot instance. Dialogue controller icons and '
        'card contrast have selected checks. High drops cause fall damage. Earned unlock '
        'progression, full hold timeout and broader placements remain unverified. '
        'Selected isolated Luigi Snowman Mission6 checks cover the original entrance, igloo, '
        'Power Flower, invisible grate crossing, Star6 collection, saving50to51 and '
        'fresh-process repeats without duplicate credit, with Stay after Star on and off. '
        'Selected Luigi Mission7 development tests also collect all eight original red coins '
        'and the original reward, save51to52 and repeat without duplicate credit. Both '
        'Stay after Star settings have selected checks with normal control restored. '
        'Each downloadable kit has its own reconstruction/runtime verification record. '
        'The100coin Star and same-process course cycles are outside these checks. '
        'Other character paths and full campaign remain unverified. '
        'High-refresh presentation repeats original-rate game frames; interpolation, '
        'HD texture packs, online/browser VS and other roadmap features remain unfinished.')
    metadata['status'] += (
        ' Selected prepared Mario source tests verify original pyramid course exit/'
        're-entry, settled lift ride, regenerated brick attack, six-hit Eyerok defeat, '
        'repeated Star and original Save and Continue without duplicate credit. '
        'Selected native Pokey tests verify original growth, body hits and regrowth, '
        'Yoshi body/head digestion, original course re-entry/repeated head reward, '
        'contact damage/recovery and a backflip/ground-pound dropped blue-coin pickup '
        'for exactly five coins. Alternate attacks and broader character coverage remain open. '
        'Full campaign, other character routes and audiovisual fidelity remain open. '
        'Sort or Splode has selected prepared-save source tests for both correct pens, '
        'three-point scoring, timeout, wrong-pen explosion, retry, Quit and preserved '
        'high score after a fresh process. Forty-same-color transport, long sessions '
        'and listening remain unverified. '
        'Shuffle Shell has selected prepared-save source tests for five native shell '
        'launches, collisions, score800, Retry with a new target, Quit, and a fresh reload '
        'with the same high score. Longer sessions, target scoring variety and the separate '
        'Curling2 scene remain unverified. '
        'Exact-kit reconstruction and runtime scope are recorded in BUILD-VERIFICATION.txt.'
    )
    validate_manifest(metadata)
    (kit / 'manifest.json').write_text(json.dumps(metadata, indent=2) + '\n')
    (output / 'ASSEMBLE-PC.cmd').write_text('''@echo off
setlocal
cd /d "%~dp0"
set "VSWHERE=%ProgramFiles(x86)%\\Microsoft Visual Studio\\Installer\\vswhere.exe"
if not exist "%VSWHERE%" (echo Install Visual Studio C++ Build Tools first. & pause & exit /b 1)
for /f "usebackq delims=" %%I in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSINSTALL=%%I"
if not defined VSINSTALL (echo Install the Desktop development with C++ workload first. & pause & exit /b 1)
call "%VSINSTALL%\\VC\\Auxiliary\\Build\\vcvars32.bat"
py -3 tools\\assemble_pc_build.py "%~1"
pause
''')
    print(f'Kit: {len(prebuilt)-1} precompiled objects, one native library, {len(local)} private-data objects omitted')


if __name__ == '__main__':
    main()


