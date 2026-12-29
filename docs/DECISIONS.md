# Decisions

Append-only, one entry per decision, phrased `chose X over Y because Z`. Reversible
choices (layout, tuning, code structure) are not logged here unless a later session
would otherwise re-argue them. Dates are America/New_York.

## D001 — 2026-11-13 — the player is the snake

Chose "the player IS the snake" over "the player is a human surviving in a building with
it", because the emergence network only becomes a game mechanic if choosing where to
come out is a move the player makes: a fixture is then a route and a weapon, not a
scripted scare. The human-survivor reading is also the game Richard already shipped
(Home Invasion), and repeating it would waste the one distinctive thing here.
Not to be re-litigated.

## D002 — 2026-11-13 — scale: the fixture is the lie

**Superseded 2026-12-28 by D012: the brief's 1 m × 3 in animal replaced the 8–9 m
sketch; the chosen lie is now "bigger pipes / openings", not a fixture lie.**

Chose "the fixture is a lie the story tells" over "a smaller snake" and over "the pipe is
secretly bigger with no story", because it keeps one body and one consistent world.
Numbers, fixed now for the M3 fixture gate (body tuning at M1 may move these, the gate
may not):

- animal: 8–9 m long, 45–65 kg, 90–110 mm maximum girth, compressed when passing;
- it cannot pass a 40 mm trap or a 50 mm lavatory waste;
- the building is a 1920s hotel converted to flats. The original 100–150 mm cast-iron
  stacks are still in the walls. Several bathrooms and the ground-floor kitchen were
  re-branched onto those stacks in a later renovation that left the old small trap in
  place; the visible grate is the lie, the line behind it is not;
- rule: an emergence fixture must sit on a true line of at least 90 mm. A small grate is
  never sufficient evidence on its own. Fixtures under the gate are not emergence points.

## D003 — 2026-11-13 — simulation is pure GDScript, the renderer is an adapter

**Superseded 2026-11-13 by D005 (engine) and D006 (language). The reasoning about the
split survives; GDScript does not.**

Chose `RefCounted` simulation classes (metres, seconds, plain data) over logic living in
`Node` scripts, because the body model has to be testable without a window or a frame.
"Testable with no engine running" is read as: runs under `godot --headless --script`,
builds no SceneTree of game nodes, opens no window, is deterministic, and finishes in
under a second. The GDScript VM is the interpreter, not the game.

## D004 — 2026-11-13 — Godot 4.7.2, local-only repository

**Superseded 2026-11-13 by D005 — the engine is Unreal. "Local-only, no remote" survives.**

Chose Godot 4.7.2 (already installed) over Unreal or a custom renderer because it
starts a headless simulation in about a second, captures at 720p in about three, and
keeps the grey-box milestones cheap. Blender 5.0.1 is reserved for asset generation.
The repository is local-only: no remote is configured and nothing is pushed.

## D005 — 2026-11-13 — the engine is Unreal 5.8.3, not Godot

Chose Unreal Engine 5.8.3 (built, at `/data/UnrealEngine`) over Godot 4.7.2 because
Richard named Unreal as the target on 2026-11-13 and this box already has a working,
built Unreal chain from the sibling Home Invasion project. Godot is dropped; **no SNAKE
code was ever written in it.** Use `/data/UnrealEngine` and never
`/home/richard/UnrealEngine`: that path now holds only `UnrealTrace`, so the old
bind-mount alias recorded in Home Invasion's AGENTS.md is stale.

## D006 — 2026-11-13 — simulation in a C++ module, tests through automation

Chose a C++ gameplay/simulation module with no actor, mesh, or world dependencies over
Blueprint or a script-only approach, because the charter's split requires the body model
to run with no rendering. Verification is Unreal's automation harness under
`UnrealEditor-Cmd -NullRHI`, whose verdict is read from the log:
`-TestExit="Automation Test Queue Empty"` **always calls `RequestExit(1)`**, so the
process exit status says nothing about pass/fail. The prior project's
`~/tools/ue-run-tests.sh` already wraps that correctly and is the starting point.

## D007 — 2026-11-14 — split screen is two scene captures drawn by the HUD

Chose one `USceneCaptureComponent2D` at the snake's head plus one fixed room capture,
both rendered into 640×720 render targets and drawn side by side by `AHUD`, over Unreal's
two-local-player split screen, because it gives exact layout control, needs no second
player controller or input routing, and makes the "room view" a deliberately framed
camera rather than a second player's eyes. The first-person snake capture also matches
"snake view" better than a third-person boom, and it cannot clip through the bathroom
wall behind a toilet.

## D008 — 2026-11-14 — nine scenes, not eight

Chose nine emergence scenes over the eight first built, because the brief names four
fixtures (toilet, kitchen sink, shower, school locker room) and then asks for **five**
additional scenes: 4 + 5 = 9. The five extras are the restaurant kitchen, hotel
bathroom, hospital washroom, office break room, and morgue. The objective and the final
message count `Rooms.Num()`, not a hard-coded eight.

## D009 — 2026-11-14 — primitives and procedural audio, no downloaded art

Chose engine primitives (`/Engine/BasicShapes`) and runtime-synthesised sound over
downloaded models or sound packs, because no asset with an unverifiable licence is worth
the risk in a one-block build. The only imported content is Epic's own UE template
mannequin folder (Manny/Quinn Simple meshes and their animations), used under the Unreal
Engine EULA and recorded in `docs/ASSETS.md`. All geometry, materials, icon, screams and
drone are generated in this repository.

## D010 — 2026-11-14 — the desktop icon launches the editor in `-game` mode

Chose `UnrealEditor Snake.uproject -game -windowed` over a packaged Linux build for the
desktop entry, because it runs the current source with no cook step and the project builds
in seconds. The cost is that the process is named `UnrealEditor`, so the sibling
Intruder session's by-name capture kill can kill it. If that becomes a real problem, the
fix is a packaged game whose binary is `Snake`, not a change to this project.

## D011 — 2026-11-14 — engine writes are limited to a forced UBT relink

When the first source files were added, UBT declared the source-tree engine's `NetCore`
module outdated and `-NoEngineChanges` refused the build. Chose to allow that one
`NetCore` relink over forking or copying the engine, after confirming no `UnrealEditor`
process was running. No engine source, config or content was edited; subsequent builds
with `-NoEngineChanges` pass. The isolation rules in `docs/ISOLATION.md` still stand for
everything else.

## D012 — 2026-12-28 — final scale: 1 m × 3 in, and the openings are the lie

The headline brief of 2026-11-13 overrides D002's 8–9 m animal: the snake is **1.0 m
long and 3 inches (7.6 cm) thick**, as built (11 body segments at 7.2 cm + the 23 cm
head). Chose **"bigger pipes / openings"** over "a smaller snake" or "the fixture is
the lie", because the brief explicitly permits the tunnels and openings to be made big
enough for the animal. The fiction is a 1920s hotel converted with overbuilt legacy
drainage; every tunnel mouth (2.2 m) and every fixture basin/bowl/tub is sized at least
twice the snake's girth, consistently across all nine rooms. D002's 8–9 m, 45–65 kg,
90–110 mm numbers are retired; the "90 mm true line" gate no longer applies to this
1 m snake. The consistency rule that survives: the animal is always 7.6 cm thick, the
openings are always visibly bigger than that, and no room has a 4 cm hole a 7.6 cm snake
could not pass.

## D013 — 2026-12-28 — realism is the master principle

Realism (plausible and consistent) ranks above the checklist. When a check and looking
real disagree, the check is wrong. Checklist items are questions ("does this look like a
real X"), not pass/fail boxes. Every visual pass runs two blind reviews (a defect hunt
and "what is the least real thing in this frame?"), triages every finding against the
frame and the code, and records the result in `docs/QA-LOG.md`. A realism pass (materials,
lighting, wear, scale, sound) is scheduled at every milestone boundary, not hoped for.

## D014 — 2026-12-28 — independent blind review by a different model

Use a `subagent` with `provider: "qwen-us"`, `model: "qwen3-vl-plus"` as the independent
reviewer. It receives a packet folder containing only frames and a `MANIFEST.md` (built
by `tools/qa-packet.sh`), never my reasoning, code or design notes. Defect review returns
only `FILE | ITEM | WHAT IS WRONG | CONFIDENCE`; the realism review returns one line per
frame answering "what is the least real thing in this frame?". Findings are pasted
verbatim into `docs/QA-LOG.md` and triaged confirmed / false positive / open. A
reviewer's list is evidence, not a verdict.

## D015 — 2026-12-29 — character library: standalone now, shareable later

Chose to build the character library as its own source-of-truth folder (source files,
exports, previews, licence manifest) with an Unreal plugin-content-shaped export over
putting characters directly inside the Snake project, because Richard wants the option
to hand the same library to Intruder later without rework. **No Intruder integration
now**: do not edit the Intruder project, do not wire up a shared plugin with it yet.
Keep the library flexible: one canonical rig/skeleton, consistent scale/orientation,
one material parameter convention, LODs and physics assets in the library, gameplay
Blueprints and AnimBlueprints per game, and a licence line per character. The exact
character tool (Character Creator + iClone vs MetaHuman + Mixamo + Blender) is still
open; decide before creating the first batch.


## D016 — 2026-12-29 — Maya as the Kitchen victim

Richard asked to put the first Character Library character into Snake and to be told which
room; he explicitly deferred jeans/sneakers. Put Maya (the Aera-derived MetaHuman) in the
**KITCHEN** (room index 1), the existing nose-bite woman, naming the victim `Maya` and
changing the bite line to "…bite Maya's nose." Keep the library standalone (D015) and
copy its built runtime content into Snake's `Content/Characters/Maya` for now; the future
plugin/shared-content step can remove the duplication.

Implement the game integration as a branch inside `AVictim` rather than a second gameplay
actor: spawn `BP_Maya` as a nested actor attached to the existing victim capsule, hide the
mannequin, and let the existing panic/movement/bite logic drive the capsule. Route
`PlayAnim` to Maya's `Body`, use Mixamo-retargeted idle / Jogging (In Place) / Death clips
on her MetaHuman skeleton, and on bite play the death clip instead of ragdolling the hidden
mannequin. This keeps the room's AI, invariant count (14 victims) and the new HUD bite line
intact. `MetaHumanCharacter`, `MetaHumanSDK`, `MetaHumanCoreTech` are enabled in the
Snake project; `MetaHumanGenerator` was removed because its editor Python init errors in
`-game` and it is not needed at runtime. See STATE.md "Maya in the Kitchen" and the two
captures in `captures/`.
