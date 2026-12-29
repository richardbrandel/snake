# Daily log

One short entry per work block. Newest last.

## 2026-11-13 — charter absorbed, instrument stack verified (no game code)

- Read the charter. Took the recommended reading: the player is the snake (D001).
- Fixed the scale contradiction the charter warns about by choosing "the fixture is the
  lie" (D002): an 8–9 m, 90–110 mm-girth animal; only true drain lines ≥ 90 mm can be
  emergence points, and the small grate is a story lie, not evidence.
- Verified the harness prerequisites on this box: Godot 4.7.2 runs offscreen under Xvfb
  on llvmpipe for both Compatibility and Forward+; a 1280×720 Forward+ frame saved in
  3.08 s; `godot --headless --script` runs tests with no window.
- Wrote docs only. The instruction was "don't code yet", so no Godot project, no capture
  script, no simulator. M0 is specified but not started.
- Learned: the DSH shell has no `DISPLAY` at all, so every capture must go through
  `xvfb-run`; lavapipe supplies working Vulkan, which keeps Forward+ lighting available
  for screenshots without touching the NVIDIA device.

## 2026-11-13 — second block: target switched to Unreal

- Richard changed the target from Godot to Unreal. D005 (engine) and D006 (C++ sim
  module) record it; D003/D004 are marked superseded. No SNAKE code existed in Godot, so
  nothing was ported or lost.
- Inventoried the engine: UE 5.8.3, built, at `/data/UnrealEngine`; `UnrealEditor-Cmd`
  and the sibling project's headless automation runner are present.
  `/home/richard/UnrealEngine` is stale (holds only `UnrealTrace`) — do not use it.
- Found the Home Invasion session actively using the engine and GPU (two `UnrealEditor`
  processes, load 9.1 on 4 cores). SNAKE captures must not kill `UnrealEditor` by name,
  and must check before taking the GPU.
- Still no build: waiting for the brief, as instructed.

## 2026-11-13 — isolation agreed for the shared Unreal machine

- Richard asked whether SNAKE can coexist with the Intruder game. Yes: separate project,
  modules, logs, pidfile and git; never kill `UnrealEditor` by name; builds are
  project-only with `-NoEngineChanges` and scheduled around the other session.
- The engine is a **source** tree, so builds write shared `Engine/Intermediate` caches
  (measured: files there carry today's timestamps). That is the one shared writable
  surface; it is why SNAKE never rebuilds engine targets and never builds concurrently.
- Still no SNAKE code: awaiting the brief.

## 2026-11-14 (evening block) — SNAKE built end to end

- Built the Unreal project, pawn, simulated body, street, sewer hub, nine rooms,
  split-screen room view, victim AI, ragdoll bites, procedural screams/drone, and the
  desktop launcher.
- Fixed by measurement: the ground trace started 3 m above the pawn and caught the
  **ceiling**, launching the snake onto it (observed pawn Z=348 in the log); starting the
  trace 10 cm above the pawn fixed it. The room view initially showed the snake side-on
  because the pawn's actor yaw stayed 0 while the controller yaw was 90; setting the
  actor rotation on emergence fixed the first-person capture.
- The hotel guest was spawned at 1 m above the floor; moved into the tub. The morgue was
  added as the ninth scene after re-reading the brief (four named fixtures + five extra).
- The engine's `NetCore` module was relinked once by UBT when the first new source file was
  added to a source-tree engine; no `UnrealEditor` process was running at the time. After
  that, all builds used `-NoEngineChanges` and passed.
- Launcher test at 02:40:31: the windowed game was SIGTERM'd 4 s after engine start while
  the sibling Intruder game was running (likely its capture's `pkill UnrealEditor`). It
  did not reach gameplay, so the desktop path is unproven.
- Captures are in `captures/`; offscreen startup with a warm shader cache is ~10 s.

- Final capture set (`captures/final_*.png`) covers the street, sewer, and all nine rooms.
  Moving the sink openings onto the counters made the snake's head visible above the
  basins, but the room camera still frames mostly the victim; noted as a framing limit,
  not a gameplay bug.

- 22:04: with the sibling editor exited, `./run.sh` reached `Starting Game` and brought
  `/Engine/Maps/Entry` up for play in a window; it ran until the 50 s test timeout, with
  no errors. The desktop path is now verified end to end.

- Tried launching through a local symlink named `Snake` so the process name would not
  match the sibling's `pkill UnrealEditor`. It worked as a name change but the engine
  spent >30 s before shader initialisation (vs ~14 s directly); reverted. The launcher is
  the direct editor binary again.

## 2026-12-28 — QA process + first blind review (Qwen-VL)

- Added docs/QA.md (realism-first checklist), docs/QA-LOG.md (verbatim findings + triage),
  tools/qa-packet.sh, and reconciliation of the old 8–9 m scale decision: the brief's
  1 m × 3 in snake is the animal; the openings are the lie (D012).
- Reviewer: qwen-us / qwen3-vl-plus, blind packets only. 12-frame packet failed with
  HTTP 400 at the 4th image for both questions; split into four 3-frame packets and
  reviewed both questions. All findings recorded verbatim with triage.
- Confirmed defects fixed: body bead/seam look and body floating 4.7 cm above the floor;
  white featureless mannequins; blown-out ceiling panels; flat surfaces; towel bars,
  sewer pipes, car wheels and spouts oriented with the wrong Euler axis (the hotel
  "floating black arrow" was the towel bar pointing out of the wall). False positives
  recorded: snake length claims (1.02 m measured; reviewer contradicted itself) and the
  "countertop" in the hotel bathroom (it is a bathtub).
- After 44 days the shader DDC was cold again; one long compile run was started to warm it.

- Second blind packet (pass3 frames): confirmed the painted-cylinder clothing looked
  artificial, the snake still read as a toy/segmented, the tub water was unconvincing,
  and the morgue bite line mentioned a clipboard that does not exist. Removed the
  rigid shirt/pants cylinders, went to 30 body segments at 2.7 cm, slit pupils, added
  a tub faucet and foam, fixed the morgue line, lowered the room light and darkened
  the ceiling panel. Final captures are `captures/pass5_*.png`. Residual realism
  limits are recorded in QA-LOG; they need real character meshes and textured materials.

- Third blind round (pass5 frames): confirmed remaining segmentation, mannequin people,
  cartoon head, flat materials/water; false positives noted (the hotel room has a
  bathtub, not a sink; length claims flip between rounds). No further code edits; the
  residual gaps need real character meshes and textured materials. Three blind rounds
  and two fix passes are recorded in QA-LOG.


## 2026-12-29 — Maya inserted into Snake's Kitchen

- Richard deferred jeans/sneakers and asked for the first Character Library character in
  the game plus the room she is in. Placed her in **THE KITCHEN** (room 1), replacing the
  existing "a woman" nose-bite victim; victim name now `Maya`, bite line now mentions Maya.
- Copied the built runtime Maya content (447 MB) from character-library into
  `Content/Characters/Maya/`; copied the retargeted Mixamo idle as well. Enabled
  `MetaHumanCharacter`, `MetaHumanSDK`, `MetaHumanCoreTech` in `Snake.uproject` (removed
  `MetaHumanGenerator` after its Python editor init errored in `-game`; not needed).
- Added a `Maya` branch to `AVictim`: spawns `BP_Maya`, attaches it to the victim capsule
  at the mannequin's foot line, hides the mannequin and its face/hair/clothes, clears
  collision on Maya's components, and routes animation to her Body component. The
  capsule/gameplay stays as before; `GetBitten` plays her death clip instead of ragdolling
  the hidden mannequin.
- Downloaded two more Mixamo clips (Richard's signed-in account, headless browser):
  `Jogging` in place and `Death`, both with skin. Imported/retargeted them from X Bot to
  Maya's MetaHuman skeleton with the same IK Rig/Retargeter flow as the idle. Result:
  idle 1.90 s, jog 2.57 s, death 3.03 s, all on `metahuman_base_skel`.
- Verified with the Snake offscreen harness: Build `Result: Succeeded`; entering the
  Kitchen shows Maya and her panic jog (`captures/maya_kitchen_jog.png`), and auto-bite
  reaches 1/9 with her death on the floor (`captures/maya_kitchen_bite.png`). Log line:
  `HI: kitchen woman is Maya MetaHuman (jog=Mixamo_Jogging_WithSkin_Anim
  death=Mixamo_Death_WithSkin_Anim)`; `SNAKE INVARIANT rooms=9 openings=9 tunnels=9
  victims=14`; no missing material errors after cleanup.
- Cleanup: an earlier character-library capture-scene run had saved 8 studio actors into
  the shared engine `/Engine/Maps/Entry` after `NewLevel` silently failed; cleaned there
  (PlayerStart kept) and verified no dangling Capture material loads. Removed
  `MetaHumanGenerator` from Snake. Restored/checked `Config/` after `-game`; not committed.
  No Intruder project (HIUnreal) was modified.
