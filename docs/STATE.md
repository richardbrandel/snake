# State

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
  MORGUE (the last one on the end wall). Walking within 115 cm of a mouth enters its room.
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
