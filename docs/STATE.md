# State

## Kitchen prototype — 2026-12-30

- 15 characters. Priya wears a procedural sari over WorkwearV2; husband Ravi is a separate
  assembled character. Kitchen only: rangoli, marigolds, spice tin, palak paneer, laptop,
  Quickie Mart groceries, reaction camera, cartoon eyes and two-step swept retreat.
  East wall: eight-armed Ganesha, offerings and incense with stylized static smoke.
- Split HUD and bite use mouse yaw with assisted vertical targeting, 245 cm reach and
  a named orange lock. Left click or Left Ctrl. Kitchen target is the ankle.
- Across rooms a bite follows an animated attachment point for ten game seconds.
  A previous bite records history, not immunity. A room contributes to progress only once.
  While holding, further clicks and E are ignored. On release, face the target again.
- `-SnakeDemoRoom=1 -SnakeKitchenCheck -SnakeShot -SnakeShotDelay=27.5` exercised two
  pawn bites on Priya from normal emergence without relocating actors. Holds measured
  10.009 and 10.012 seconds; extra click ignored; two bites, one room. Her grip tracks
  the right hem. The test temporarily frames the statue during emergence.
  See `captures/KitchenStatue.png`, `KitchenHold.png`, `KitchenRepeat.png`.
  Earlier SDL disk output matched all three generated cues (correlation > .97); physical HDMI
  playback not tested. `tools/make-kitchen-voices.py` uses local Flite SLT/RMS and NumPy.
- `-SnakeGameplayCheck` passed 241 checks in nine rooms including blocked exits during
  holds and release after 10.000–10.020 s (`Saved/Logs/hold_qa.log`). This test stages
  positions and calls world rules directly; the kitchen check above exercises pawn scoring.

## Sewer follow-up — 2026-12-30

- Chase camera pivots above the snake, sweeps for walls/floor, and clears its lag history
  after transitions. Normalized pitch avoids wrapping downward mouse movement upward.
- All nine signed branches now have hollow 104 cm diameter sewer pipes with bolted rims,
  recessed joints and a flat channel bed. Room entry is 50 cm past the wall centre.
- Left click or Left Ctrl bites. The room HUD uses the actual target selector to show
  BITE NOW when a target is in reach. Captures: `pipe_hall.png`, `pipe_hint.png`.
- `-SnakeGameplayCheck -SnakeTunnelCheck` passed 230 checks, zero failures, including
  nine correct room transitions via swept movement from staged approaches 320 cm before
  each trigger. This does not test manual steering from the street. See `Saved/Logs/pipe_crossings.log`.

## Active rewrite — 2026-12-29 (GPT-6 Astra)

Richard commissioned a realistic rewrite, a varied new cast for every room and an
animal-like snake. **Work in progress: initial build passes; visual QA found defects.**
The old verified prototype below remains historical evidence, not proof of the new code.
Acceptance and direction: `docs/REWRITE.md`. No Intruder changes or remote pushes.

- Continuous anatomical snake source replaces the primitive chain. Shared standalone
  geometry test passes: 100 cm profile, maximum sampled diameter 7.5987 cm, 61,632
  triangles, closed manifold (all edges paired/opposite winding, Euler 2). UBSan run
  passes with 49,152 explicit UE-handedness checks including both caps. Latest original
  pigment/embedded-eye refinement compiled and captured in `captures/rewrite_detail_skin.png`:
  black-side defect gone, scales and mottled color visible. Runtime length100.32cm,
  maxstep.389cm,263supported/0unsupported, clearance.120cm. Motion/room tests pending.
  `tools/test-snake-anatomy.cpp`; compiled executable under ignored `Saved/Tests/`.
- ProceduralMeshComponent enabled. Added `-SnakeDetail` / `-SnakeDetailMotion` isolated
  capture stage; these need UE build/runtime verification.
- Canonical 14-person roster and resumable MetaHuman builder live in sibling
  `character-library/tools/snake_cast_roster.json` and `build_snake_cast.py`.
  `tools/sync_cast_roster.py` generates `Source/Snake/SnakeCastRoster.h`.
  New main characters: Arthur, Priya, Elena, Marcus, Lucia, Nia, Mei, Ingrid, Leon.
  Companions: Kenji, Diego, Hugo, Owen, Samira. Maya source remains untouched.
- Cast uses distinct face presets, 7 men/7 women, adult ages 27–67 and heights
  157–188 cm. Authored backgrounds are fiction, not inferred preset demographics.
  Locker room is now adult recreational sports rather than schoolchildren.
- Cast loads only for the current room, releasing nested visual actors on exit;
  bitten state persists by name. Startup reports **authored_victims**, not resident
  actor count. Per-room log reports live actors.
- Victim behavior changed to stationary startle then obstacle-tested flight; animation
  switches to idle when blocked. Bite pauses then slows retreat, rather than instant
  death/ragdoll. These changes still need gameplay/animation review.
- Broad neutral ceiling lights and five original surface materials generated and copied.
  Corrected Noise input pin to `World Position`; generation explicitly completed.
- Arthur's MetaHuman build completed (manifest complete=true), and 292 runtime assets
  including Common were copied into Snake. Animations and clothing remain unfinished.
  Corrected clothing exporter is being runtime-tested; previous NullRHI attempt hit a
  Python API error followed by a shutdown crash. Saved character assets remain intact.
- Hollow procedural sinks, toilet and tub integrated; UE collision/render tests pending.
- Rewrite C++ build PASSED with `-UsePrecompiled -NoEngineChanges -WaitMutex`.
  Log: `Saved/Logs/rewrite_fresh_precompiled_build.log`; only Snake sources linked.
  Earlier failures reused a stale source-engine action graph even with UsePrecompiled.
  Backed up ONLY project `Intermediate/Build/Linux/x64/SnakeEditor/Development/Makefile.bin`
  to `Makefile.before-precompiled.bin`, then regenerated it. Keep UsePrecompiled on future
  builds. No engine source/content/binary changes and protection never disabled.
- Arthur geometry export and runtime animation preparation now explicitly complete;
  Idle 1.90s and Jog 2.57s match his target skeleton. Updated assets copied into Snake.
  Fitted clothing is being authored against his exported actual mesh; appearance pending.
- First detail capture FAILED: head spawn override and grounding descent polluted the
  spine trail, producing an upright body and 78.821cm ring discontinuity. Anatomy fix
  removes the override, excludes grounding correction from locomotion history, extends
  support rays and clamps hit/miss continuity. Numerical reproduction matches original
  runtime exactly; rebuilt detail capture `captures/rewrite_detail_fixed.png` confirms
  continuous floor-level shape. Skin/eyes still too toy-like; anatomy agent refining them.
  Black sides diagnosed as reversed UE triangle winding (outward normals correct).
  Pawn/anatomy correction underway; lead reversed fixture indices AFTER normal generation.
  New fixtures also need runtime render/collision validation after this correction.
- Arthur Workwear creation and offline topology checks PASS; copied into Snake. Runtime
  explicit clothing leader-pose setup compiled, but `captures/rewrite_Arthur_workwear.png`
  still shows shoulder sleeve/arm mismatch and missing front trousers/shoe surfaces.
  Cast agent diagnosing pose/bind and winding, not accepted. Full-body camera now fits.
- Priya build+animation batch completed successfully; geometry exported and offline fitted
  clothing test passed against her actual dimensions. Runtime assets copied into Snake.
- Arthur WorkwearV2 rebuilt with UE winding parity and skeletal shoe-material usage.
  Use `-SnakeWorkwearSuffix=WorkwearV2` to inspect it; default still Workwear pending QA.
  `-SnakeClothingDebug` logs initial/after2s corrective-bone, raw-pose, required-bone,
  postprocess instance/counter evidence. `SNAKE_STOCK_OUTFIT=1` selects original outfit.
  Source diagnostics prove stock and generated garment weights match for sampled sleeves.
  Stock/V2 runtime captures completed. V2 exterior surfaces now correct. Diagnostics
  prove follower/postprocess operates: corrective bones required/evaluated, counters advance,
  leader/identity attachment unchanged. Arm fault was retarget A/T-pose calibration:
  exact chain mapping plus target ChainToChain alignment fixes it. Verified in
  `captures/rewrite_Arthur_calibrated.png`: natural arms, sleeves follow. Default source
  now selects WorkwearV2 (pending next compile); old version kept for comparison.
- Snake motion capture completed without process error but moved outside useful studio
  lighting. Harness now changed to bounded circle (pending rebuild) for useful frame checks.
  Bounded-circle capture still clipped the body because camera offset was world-fixed;
  camera now follows actor forward/right (pending compile). No smooth-motion claim yet.
- Room0/1 captures completed. Reduced material noise and brighter neutral fills verified
  in `captures/rewrite_room0_light.png`. Major emergence defect: straight vertical path
  leaves head over toilet drain, then grounding drops it inside bore tofloor; tail remains
  belowfloor. Anatomy agent owns Pawn + World EnterRoom-only multi-stage exit-path fix.
- Priya calibrated-animation + fitted WorkwearV2 batch completed; full-body runtime
  capture `captures/rewrite_Priya_calibrated.png` visually passes idle pose/outfit checks.
  Two distinct bodies now verified. All lead background UE jobs collected; engine idle.
  Remaining12 batch supports `--with-clothing`; none of remaining12 built yet.
- Multi-stage emergence compiled and room0/1 exit captures completed; room0 returns to
  sewer at8.2s successfully. AutoBite missed (0bites), NOT accepted. Added harness aiming
  toward nearest live victim without teleport/range bypass (pending compile).
- Snake-eye lowerhalf still black even outsidefixture: default10cm nearplane clips floor
  from eyeheight~6cm. Added SceneCapture customnearclip0.5cm (pending visual verification).
- Support spikes fixed: world-static+world-dynamic OBJECT queries exclude Pawn, reject
  penetration/downward normals. room0_support.log verifies postemergence263supported,
  zero unsupported, min/max.120cm. Nearclip0.5 also verified: lowerhalf floor now visible.
- Movement patch compiled: capsule halfheight86 gives2cm clearance with visualoffset-88;
  Elena center98 on10cm tray, Diego y220 clear ofbench; bounded floorfollow, backward
  fallback, bittenreentry retreat. Arthur debug proves actual=requested motion, jog gating
  and no floor block. AutoBite now misses because Arthur genuinely escaped; no hit-test
  bypass. Need successful in-range bite/re-entry/remainingroom acceptance separately.
- Remaining12 --with-clothing batch `bash-7a7d628a9618417d` COMPLETE exit0:
  Elena Marcus Kenji Diego Lucia Hugo Nia Owen Mei Samira Ingrid Leon all passed build,
  calibrated animations and clothing wrapper (Elena shower additions intentionally skipped).
  Completed runtime cast and surfaces copied into Snake. Visual acceptance still pending.
- Protected full-cast build passed. First attempt found QA UE_LOG macro needing braces
  before else; corrected, rebuild exit0 (`Saved/Logs/rewrite_fullcast_build.log`).
- Full14 portrait and nine-room rule run completed exit0. All14 portraits inspected;
  assembled cast/idle poses pass, but simple shared outfits, trouser transition seams
  and Leon's ochre scalp boundary remain visual limits. Cast agent reviewing scalp read-only.
  Rule QA:221checks/0failures/9rooms/complete1. See `docs/REWRITE-QA.md` for exact scope.
- All9 room screenshots and snake motion samples at3/5/8s completed and inspected.
  Grounded continuous body and assembled moving cast visible; stills do not prove smoothness.
  Room overview FAILED framing (too much ceiling, corner clipping). Cutaway-only ceiling/
  near-wall hiding and elevated camera compiled; gameplay collision/visibility unchanged.
- Cutaway compiled/captured in rooms0/3/5/8: full floor and all people visible, no ceiling
  crop. Camera-only ceiling/near-wall hiding; gameplay collision/visibility unchanged.
- Leon hair probes found TWO external360Waves keys; public get_slot_selection_data identifies
  active appended None_1 variant. Source collection lacks BuiltData, so descriptors require
  transient editor preview. Semantic comparator is references_same_asset + variation,
  not Python struct==. No hair/skin assets changed; all failed probes collected.
- Leon transient preview inspection completed successfully, job collected. Measured active
  None_1 Hair.Melanin=.8000000119 ALREADY, Redness=.25, Whiteness0, highlights/ombre off.
  The proposed light-default cause is DISPROVEN; setting .8 would be a no-op. No source
  copy/save or hair/skin mutation performed. Baked scalp appearance remains a documented
  cosmetic limitation; do NOT run obsolete fix_leon_hair.py. Engine idle; no active jobs.
- Latest compiled source (runtime acceptance pending): lowered grout, wider room overview camera,
  flush floor-drain markers, sequential `-SnakePortraitAll`, and `-SnakeGameplayCheck`.
  GameMode now connects the QA entry point and skips conflicting demo timers.
  QA uses normal room entry and 6.25s emergence waits, actual floor/cast wiring checks,
  explicit TEST_PLACEMENT teleports for ordinary near/far bite and return rules,
  exact bitten-name persistence on reentry, and final nine-room completion.
  **A QA PASS does not verify navigation, chasing, animation quality or appearance.**
  Every teleport and final summary records this limitation. Compiler/rule runtime passed.
- Offline `tools/test-cast-layout.py` passes all14 identities/9rooms, support clearance
  and separation from32 literal axis-aligned colliding cubes, including Elena tray and
  Diego bench regressions. This excludes loop-created geometry, cylinders and fixtures;
  it does not replace runtime collision checks.
- Remaining: inspect all9 room/motion captures; moving garment/scalp review; actual
  traversal/chasing/collision checks beyond teleport QA; final review/docs. No concurrent UE.

**Updated: 2026-12-28 — playable prototype, verified offscreen and through the windowed
desktop launcher. QA/realism process added; first blind review packet built and in
review. Scale decision reconciled with the brief (D012).**

Read this first on every resume. The charter is `docs/CHARTER.md`; decisions are
`docs/DECISIONS.md`; the build log is `docs/DAILY.md`.

## What exists and works

- **Unreal Engine 5.8.3 project** at this repository, target `SnakeEditor`, built cleanly
  with `-NoEngineChanges` (incremental build ~9–26 s).
- **Street start**: a night street, a glowing sewer grate, a "SEWER" sign, a car, a
  dumpster. Walking within 135 cm of the grate moves the snake into the sewer.
- **Sewer hub**: a green corridor with **nine** tunnel mouths and nine 3D signs:
  TOILET, KITCHEN, SHOWER, LOCKER ROOM, RESTAURANT, HOTEL BATH, HOSPITAL, OFFICE,
  MORGUE (the last one on the end wall). Cross the opening to enter its room.
- **Nine rooms**, each with a fixture the snake emerges from, 1–4 people, panic AI,
  a room camera and a split-screen view:
  1. Toilet — bite the man's ass; 2. Kitchen sink — bite the woman's nose;
  3. Shower — bite a calf; 4. School locker room — four panicking kids, ankle bite;
  5. Restaurant kitchen — chef's nose; 6. Hotel bathroom — guest's toe in the tub;
  7. Hospital washroom — nurse's hand; 8. Office break room — intern's ear;
  9. Morgue — mortician's hand.
- **Split screen** on emergence: left = first-person snake view (scene capture at the
  head), right = fixed room camera (scene capture), both drawn as 640×720 render targets
  by the HUD. Exiting the room turns it off.
- **Victims**: 13 of the 14 are UE template mannequins (Simple meshes) with idle / jog /
  death animations; the kitchen's woman is **Maya**, the first Character Library
  MetaHuman. All shout "!", flee, and the mannequins ragdoll when bitten; Maya plays her
  own Mixamo-retargeted death clip. Procedural screams are synthesised at runtime; a low
  procedural drone plays in the world.
- **Bite**: LMB, 245 cm reach in front; per-room bite line in the HUD; the objective
  counts unique rooms bitten; E near the fixture slips back into the sewer.
- **Desktop icon** named Snake at `~/Desktop/Snake.desktop` and in the application menu;
  it runs `run.sh`, which starts the built editor in `-game` mode at 1600×900.
- **Runtime invariant** logged at startup:
  `SNAKE INVARIANT rooms=9 openings=9 tunnels=9 victims=14` (measured). Body continuity
  is checked each tick and warns if a segment exceeds 1.75× rest spacing (no warnings in
  the verified runs).

## Build and run

```bash
# build (from this directory)
nice -n 10 /data/UnrealEngine/Engine/Build/BatchFiles/Linux/Build.sh \
  SnakeEditor Linux Development -project="$PWD/Snake.uproject" -NoEngineChanges -WaitMutex

# play on the desktop
./run.sh
# or click the Snake desktop icon

# offscreen harness (no window)
DISPLAY=:0 XAUTHORITY=/run/user/1000/.mutter-Xwaylandauth.SPSRY3 \
  /data/UnrealEngine/Engine/Binaries/Linux/UnrealEditor "$PWD/Snake.uproject" \
  -game -RenderOffscreen -ResX=1280 -ResY=720 -unattended -nopause -nosplash \
  -SnakeShot -SnakeShotDelay=7 -log -abslog="$PWD/Saved/Logs/shot.log"
```

Harness switches: `-SnakeShot`, `-SnakeShotDelay=<s>`, `-SnakeDemoRoom=<0..8>`,
`-SnakeDemoTunnel=<0..8>`, `-SnakeDemoSewer`, `-SnakeDemoGrate`, `-SnakeAutoBite`,
`-SnakeAutoReturn`, `-SnakeNoSplit`.

**First ever run** compiled shaders for ~11 minutes (3 workers, 4 cores, sibling game
running). The cache is now warm: an offscreen run starts in roughly 10 seconds and the
whole capture takes ~20–30 s. This timing is machine-specific.

## Verified (captures in `captures/`)

| check | evidence |
|---|---|
| street → sewer trigger | `captures/grate.png` shows the hub after teleporting onto the grate |
| tunnel → room trigger | `captures/tunnel3.png` entered the school locker room via tunnel 3 |
| split screen + victims + bite | `captures/rooms_montage.png` and `captures/room0_bite.png` |
| all nine rooms bite successfully | each room was launched with `-SnakeDemoRoom=N -SnakeAutoBite`; every run ended at 1/9 with its bite line on screen; final frames are `captures/final_room0..8.png`, montage `captures/rooms_montage_final.png` |
| return to sewer | `captures/return3.png` shows the hub and the "slip back into the dark" line |
| body continuity | no `SNAKE INVARIANT body discontinuity` warnings in the room logs |
| icons | `assets/snake_icon.png`; `~/Desktop/Snake.desktop` is executable and trusted |
| windowed desktop launch | `./run.sh` at 22:04: `Game Engine Initialized` -> `Starting Game` -> `Bringing World /Engine/Maps/Entry up for play`; 50 s run, exit only from the test timeout, no errors |

## Known issues / limits

1. **The sibling Intruder session kills `UnrealEditor` by process name.** A windowed
   Snake launched by the icon was SIGTERM'd 4.0 s after engine start on 2026-11-14
   02:40:31 while the Intruder game was running; the log shows a normal shutdown request,
   not a crash. **A symlink named `Snake` was tested as a workaround and reverted:** it
   did make the process name `Snake`, but the engine took >30 s to reach shader
   initialisation through the symlink versus ~14 s directly, so the startup cost was not
   worth it. A packaged game named `Snake` is the clean fix; packaging was not attempted.
2. **Windowed launch verified 2026-11-14 22:04**, but the sibling capture can still kill
   it by name. Retest was clean once the Intruder editor had exited.
3. **Victim meshes are the UE template "Simple" mannequins**, untextured white. They read
   as mannequins, not people; custom characters were out of scope for this block.
4. **Room-camera framing varies by room**; in the sink rooms the counter hides most of
   the snake's body from the room camera (the first-person snake view is unaffected).
   Raising the camera or moving the basin to the counter's front edge are the two fixes
   tried; the latter still leaves only the head visible, which is acceptable for now.
5. **Procedural audio has not been audited by ear**; it runs (no audio errors) but the
   scream/drone mix and levels are unjudged.
6. No menu, pause, save, restart, or packaging. Escape quits.
7. The first runtime invariant run happened at 02:43; the one-time engine `NetCore`
   relink (see DAILY) was forced by UBT when source files were added to a source-tree
   engine. After it, `-NoEngineChanges` builds pass.

## QA / realism (2026-12-28)

- Realism is the master principle (D013). Checklist questions live in `docs/QA.md`;
  findings and triage in `docs/QA-LOG.md`.
- Independent reviewer: `qwen-us` / `qwen3-vl-plus` subagent, blind packet only
  (`tools/qa-packet.sh`). Packet `qa/2026-12-28-first/` (street, sewer, locker-room
  pre-bite, nine post-bite rooms).
- First review complete (4×3-frame packets; the provider rejects a 4th image with HTTP
  400). Findings and triage are in `docs/QA-LOG.md`. Confirmed defects and fixes:
  bee-like body segmentation (20 segments, 4 cm), body floating 4.7 cm above the floor
  (body rest height), untextured white mannequins (skin material + shirt/pants/hair),
  blown-out ceiling panels, flat surfaces (grout + grime), and wrong Euler axes on
  towel bars, sewer pipes, car wheels and spouts (the hotel "floating black arrow" was
  the towel bar sticking out of the wall).
- Scale decision reconciled: 1 m × 7.6 cm animal; openings are the lie (D012).
- Three blind rounds complete (first 12-frame packet split due to the 4th-image HTTP
  400; second pass3; third pass5). Fix pass 2 applied (30 body segments at 2.7 cm, slit
  pupils, rigid clothing cylinders removed, tub faucet/foam, morgue line fixed, light
  moved and panel darkened). Current captures `captures/pass5_*.png`; `final_*.png` are
  the before set. Residual open realism limits: mannequin people need real character
  meshes/clothing; snake skin/scales; water/fluid; textured/worn materials; ragdoll
  floor contact. Full triage in `docs/QA-LOG.md`.
- Shader DDC was cold after the 44-day gap; the long compile run warmed it again. UBT
  again forced a one-time NetCore relink (no UnrealEditor running); no engine source
  edited. After that, `-NoEngineChanges` builds pass.

## Character library (2026-12-29)

- Richard: build the character library standalone now; sharing with Intruder comes
  later, so keep it flexible (D015). No Intruder project changes.
- Canonical rig, scale, material convention, LODs/physics assets and licence manifest
  belong in the library from the start; gameplay/AnimBlueprints stay per game.
- Tool choice still open: Character Creator + iClone (paid, fastest variety) vs
  MetaHuman + Mixamo + Blender (free). Test one character end-to-end first.

## Next

- Triage the 2026-12-28 reviews, fix confirmed defects, recapture and re-review.
- If the icon must survive the sibling's captures, package a Linux build (binary name
  `Snake`) and point the desktop entry at it.
- Polish pass on the actual realism findings: materials, lighting, wear, camera framing.


## Maya in the Kitchen (2026-12-29)

Richard asked for the first Character Library character to be inserted into the game; the
jeans/sneakers were explicitly deferred. **Maya is the kitchen's woman** — the nose-bite
victim at `C + (0, -190, 88)` in room index 1 (`THE KITCHEN`). Reach her by taking the
KITCHEN tunnel: in `BuildSewer` it is `Mouths[1] = { X 4100, Side -1, Room 1 }`, at the hub
end of the corridor beside the TOILET tunnel.

- The 447 MB runtime character was copied into `Content/Characters/Maya/` (the standalone
  library keeps its own copy in `character-library/Content/Characters/Maya/` and the
  master `MetaHumans/Maya.uasset` was not copied). `Snake.uproject` enables only the
  MetaHuman plugins needed to load it: `MetaHumanCharacter`, `MetaHumanSDK`,
  `MetaHumanCoreTech`. `MetaHumanGenerator` was tried and removed: its editor Python
  startup script errors in `-game` (`MetaHumanCharacterEditorSubsystem` unavailable) and
  it is not needed at runtime.
- `AVictim::BuildMaya()` (Victim.cpp) spawns `/Game/Characters/Maya/Maya/BP_Maya` for the
  victim named `Maya`; it attaches the nested actor to the victim capsule at the same
  foot line and facing, hides the original mannequin plus its face/hair/clothes, clears
  collision on all of Maya's components, and routes gameplay animation through her
  `Body` component. The existing capsule remains the gameplay body, so the room's panic,
  clamp, proximity and bite code are unchanged. `PlayAnim` now branches to Maya's body;
  `GetBitten` plays her death clip and does **not** ragdoll the hidden mannequin.
- Clips on Maya's MetaHuman skeleton: `Mixamo_Unarmed_Idle_WithSkin_Anim` (idle, 1.90 s),
  `Mixamo_Jogging_WithSkin_Anim` (panic, 2.57 s, downloaded In Place), and
  `Mixamo_Death_WithSkin_Anim` (bite, 3.03 s). All three are under
  `/Game/Characters/Maya/Animation/Retargeted/`. Jogging and Death were downloaded from
  Mixamo and IK-retargeted from the X Bot asset, using the same pipeline as the library's
  idle. If a clip is missing, the code falls back to the idle (mannequin if the BP or idle
  is missing).
- The kitchen bite line now reads "You come up the sink and bite Maya's nose." Its
  `VictimName` is `Maya`; the HUD still only shows the room title and bite line.
- She keeps the library look: dark hair, charcoal velour T-shirt, the default light
  shorts and bare feet (the user said to skip jeans/sneakers for now). The build result
  has no LOD/cooking optimization beyond what MetaHuman produced; the extra content is
  447 MB in the repo.
- Verified by the offscreen harness: `-SnakeDemoRoom=1 -SnakeShot -SnakeShotDelay=8`
  reaches the Kitchen with Maya visible and in a jog pose (`captures/maya_kitchen_jog.png`);
  with `-SnakeAutoBite -SnakeShotDelay=10` the HUD reaches `BITE IN ALL 9 ROOMS 1 / 9` and
  she is lying on the floor from the death clip (`captures/maya_kitchen_bite.png`). Logs:
  `HI: kitchen woman is Maya MetaHuman (jog=Mixamo_Jogging_WithSkin_Anim
  death=Mixamo_Death_WithSkin_Anim)`, invariant 9/9/9/14, no missing-asset errors. Build:
  `Result: Succeeded`. The test run also made `Config/*.ini` clean again (no game config
  changes were committed).
- Library-side note: the character-library project briefly saved its capture studio
  actors into the shared engine's `/Engine/Maps/Entry` because a failed
  `LevelEditorSubsystem.NewLevel` was not checked. Those 8 extra actors were removed on
  2026-12-29 (the map now holds only PlayerStart0) and the Snake run after that shows no
  dangling `/Game/Characters/Maya/Capture/...` loads. The library scripts now guard on
  `new_level` succeeding; details in character-library `docs/STATE.md`.

### Still open for Maya

- Jeans and white sneakers — deferred by Richard (barefoot, shorts).
- The game does not have Maya's full armed/pistol locomotion set; only idle/jog/death are
  used because the Snake victim only ever needs those. Her face ABP still runs its own
  idle expression.
- The two copies of the runtime content (library + Snake) are deliberate for now; D015's
  future plugin/shared-content step would remove the duplication. No Intruder assets or
  project were touched.
