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

Chose `RefCounted` simulation classes (metres, seconds, plain data) over logic living in
`Node` scripts, because the body model has to be testable without a window or a frame.
"Testable with no engine running" is read as: runs under `godot --headless --script`,
builds no SceneTree of game nodes, opens no window, is deterministic, and finishes in
under a second. The GDScript VM is the interpreter, not the game.

## D004 — 2026-11-13 — Godot 4.7.2, local-only repository

Chose Godot 4.7.2 (already installed) over Unreal or a custom renderer because it
starts a headless simulation in about a second, captures at 720p in about three, and
keeps the grey-box milestones cheap. Blender 5.0.1 is reserved for asset generation.
The repository is local-only: no remote is configured and nothing is pushed.
