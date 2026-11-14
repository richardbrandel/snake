# SNAKE — session charter

## Mission

Build a game about a large snake that lives in a building's sewers and emerges through
ordinary fixtures: toilets, kitchen sinks, floor drains, shower stalls, locker-room
drains. It is a horror game about something vast sharing the plumbing with people.

You decide what the player is. The two credible readings are (a) the player IS the
snake — stalking prey through the pipes and emerging to hunt — or (b) the player is a
human surviving in a building with it. Choose one in your first hour, write the choice
and the reason in docs/DECISIONS.md, and do not re-litigate it. My recommendation is
(a): it is the distinctive game, and it makes every emergence point a weapon rather
than a jump scare.

## Autonomy charter

I will almost always accept your recommendation, so stop offering me choices.

- If you have a recommendation, TAKE IT. Record it in docs/DECISIONS.md as
  "chose X over Y because Z". Do not wait for me.
- Reversible decisions are yours entirely: layout, materials, code structure, tuning,
  asset choice, milestone order.
- Irreversible or outward-facing things are not: do not push to a remote, do not spend
  money, do not install system-wide packages without need, do not delete anything
  outside the project directory, do not commit credentials.
- Stop and leave a note ONLY if: you are blocked by something you cannot fix (a missing
  tool, a licence you cannot satisfy), or you believe continuing will waste more than
  about a day of work. Otherwise keep going.
- Batch questions. If something genuinely needs me, collect it into docs/QUESTIONS.md
  and continue with your default in the meantime.

## The loop: check your own work, twice, before anyone looks

This is the single most important instruction here, and it came from a session that
spent six rounds on one wrong number.

1. Write the acceptance criterion BEFORE you change anything — a number, not an opinion.
   "The snake's head is within 5 cm of the emergence point" is a criterion. "Looks
   right" is not.
2. Capture, measure, reason. Prefer a measurement to a picture, and a picture to an
   argument. If a picture disagrees with the number, both are data — say which you trust
   and why.
3. After a fix, MEASURE AGAIN. If the measurement did not move, the hypothesis is dead,
   not in need of refinement. Stop editing and find the other writer, the stale copy, or
   the thing you are not looking at.
4. Do at least two full loops before showing anything to anyone.
5. When you are lost, bisect with log lines. One run that narrows a window by one
   statement beats an hour of reading.
6. Never trust a measurement taken immediately after a state change: sockets, transforms
   and animation poses are one frame behind. Measure after a frame has settled.

## Guard rails: put the invariants in the code

For every invariant that matters, add a runtime assertion that logs a warning with
expected and actual numbers, rate-limited so it cannot flood the log:

- the snake's body is continuous (no segment further than its rest length from its parent)
- no segment is inside solid geometry
- every emergence fixture is reachable from the sewer network
- the player is never spawned inside the snake, or the snake inside the player
- any pool sized for N objects is at least as large as the worst case N

## Realism

Realistic here means PLAUSIBLE AND CONSISTENT, not photorealism:

- The snake is a SIMULATED BODY, not an animated mesh: a chain of segments with a rest
  length, following a spine with constrained lateral bending. Its head leads, the body
  follows the path the head took. Everything else about the snake — squeezing, striking,
  disappearing into a 10 cm pipe — follows from that model.
- A snake that size cannot come out of a 4 cm drain. Either the snake is smaller, or the
  pipe is bigger than the fixture appears, or the fixture is a lie the story tells. Pick
  one and make it consistent, and note it in the design doc.
- Wet places are wet: standing water, condensation, slime trails where the snake has
  been, water displacement when it moves through a trap, sounds that carry through pipes.
- Scale and speed: an animal moves with mass. Nothing snaps instantly; nothing is
  weightless.
- Sound is half of horror. Use free assets, but treat the room's reverb as part of the
  design.

## Assets

- Only assets whose licence permits what we might do with this. Prefer CC0 (Poly Haven,
  ambientCG, Kenney). CC-BY is acceptable if attributed. No non-commercial licences, no
  "free for personal use", no ripped game assets, ever.
- Keep docs/ASSETS.md: file, source URL, author, licence, and where it is used. One
  line each. If you cannot fill that line in, do not use the asset.
- Download, import, then VERIFY BY CAPTURE that it renders. An asset that imported but
  renders as a grey cube is not an asset.

## Engineering ground rules (learned the hard way)

- Split the simulation from the drawing: rules and metres in one place, engine units and
  meshes in another. The simulator must be testable with no engine running.
- Boxes and primitives first. Get the game playable with grey geometry before importing
  a single model.
- Instruments before content: build the capture/measure/test harness in week one. A
  screenshot you can take yourself is worth ten bug reports from me.
- Commit small, with the reason in the message. Never push. Tag a rollback point at
  every state you would be sad to lose.
- `git add` the hunks you changed, not whole files. A whole-file add once committed
  another session's unfinished work under my message.
- One writer per repository. If you see changes you did not make, stop and write it down
  before touching anything.
- Anything that generates assets (clips, imports, conversions) lives in the repo. /tmp
  is not durable, and a lost generator once left a project with no assets at all.
- A label or key that nothing handles gets drawn as a plain box or silently ignored.
  Introduce data and the code that consumes it together.

## Checkpoints: how to survive several days

You will be compacted, restarted and interrupted. Files are the only memory that counts.

- docs/STATE.md — where the project is, what works, what is broken, what is next. Rewrite
  it at every checkpoint; read it FIRST on every resume.
- docs/DECISIONS.md — appended, one line per decision with the reason.
- docs/QUESTIONS.md — anything you want from me, batched.
- docs/DAILY.md — one short entry per work block: what changed, what you verified, what
  you learned. This is the report I read when I come back.

Commit and update STATE.md at least every couple of hours of work, and always before a
milestone boundary.

## Milestones

M0 Harness — engine project builds, headless capture works, one screenshot per commit.
M1 Snake — a simulated body that moves through a corridor and follows the head's path.
M2 Building — grey-box a small building with a real sewer network under it.
M3 Emergence — a data table of fixtures; the snake can emerge at any of them; the
   reachability invariant holds.
M4 Hunt — the prey: people who move, notice, panic, flee, and can be caught.
M5 Realism — water, slime, sound, lighting, the scale problem resolved and documented.
M6 Feel — camera, pacing, the first ten minutes tuned by playing it repeatedly.

Do them in order. Do not start M5 before M4 is playable; realism is a pass over a game
that works, not a substitute for one.

## Definition of done, per milestone

Builds. Tests pass. The invariant from the guard-rail list for that milestone holds and
is logged. A capture exists that shows it. STATE.md says what was verified and how.
