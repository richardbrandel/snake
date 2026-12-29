# SNAKE

A first-person(ish) horror comedy about one metre of snake with a three-inch waist and a
very large mouth, living in the plumbing of an old building.

You start on a wet street. Slip through the glowing sewer grate, pick one of nine signed
tunnels, and come up through the fixture at the other end. The screen splits: your eyes
on the left, the room on the right. Bite someone. Slip back into the dark.

## Play

- **Desktop icon**: `Snake` on the desktop, or the Snake entry in the application menu.
- **Terminal**: `./run.sh`

Controls: **W A S D** move, **mouse** look, **left mouse** bite, **E** slip back into the
sewer when you are at the opening, **Escape** quit.

## The nine rooms

Toilet (ass), kitchen sink (nose), shower (calf), school locker room (four kids, ankle),
restaurant kitchen (chef's nose), hotel bathroom (guest's toe), hospital washroom
(nurse's hand), office break room (intern's ear), morgue (mortician's hand).

The kitchen woman is **Maya**, the first Character Library MetaHuman. She is the
nose-bite victim of the KITCHEN tunnel; her panic/death animations are Mixamo
retargeted to her MetaHuman skeleton. Captures: `captures/maya_kitchen_jog.png` and
`captures/maya_kitchen_bite.png`.

## Build

Engine: `/data/UnrealEngine` (UE 5.8.3). From this directory:

```bash
nice -n 10 /data/UnrealEngine/Engine/Build/BatchFiles/Linux/Build.sh \
  SnakeEditor Linux Development -project="$PWD/Snake.uproject" -NoEngineChanges -WaitMutex
```

Then `./run.sh`. The first run ever compiles shaders (minutes); later runs start in ~10 s.
See `docs/STATE.md` for the full verification record, known issues, and harness switches.

## Status

Playable prototype built in one block. Offscreen captures of the street, sewer, and all
nine rooms are in `captures/`. The windowed desktop launch has not yet been proven because
the sibling Intruder session killed the test process by name; see `docs/STATE.md`.

The rules that produced this are in `docs/CHARTER.md`; decisions in
`docs/DECISIONS.md`; the shared-machine isolation rules in `docs/ISOLATION.md`.
