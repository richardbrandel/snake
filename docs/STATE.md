# State

**Updated: 2026-11-14 03:05 UTC / 22:05 America/New_York — playable prototype, verified
offscreen and through the windowed desktop launcher.**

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
- **Victims**: UE template mannequins (Simple meshes) with idle / jog / death animations;
  shout "!", flee, and ragdoll when bitten. Procedural screams are synthesised at
  runtime; a low procedural drone plays in the world.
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

## Next

- If the icon must survive the sibling's captures, package a Linux build (binary name
  `Snake`) and point the desktop entry at it.
- Polish pass: frame each room camera, add a title/ending beat, tune audio by ear.
