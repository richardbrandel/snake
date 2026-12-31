# Snake realism rewrite — 2026-12-29

Richard commissioned a rewrite with new characters in every room, freely chosen
racial backgrounds and genders, and a snake that reads as an animal rather than a toy.
This supersedes the prototype's mannequin scope; the nine-room sewer premise stays.
Intruder is outside this work. Existing Maya source assets remain intact.

## Direction

- Distinct face identities, body proportions, hairstyles and clothing palettes, not
  one face tinted fourteen ways. An intentionally varied fictional adult ensemble.
- A continuous anatomical snake: tapered tail, neck transition, small lateral eyes,
  a defined jaw and scale/ventral detail. Its spine follows its actual travelled path.
- Practical room illumination with soft shadows and readable skin, rather than
  saturated point-light spotlights. Room materials distinguish ceramic, metal and wood.
- Startle, pause, avoidance and flight instead of everyone jogging on the spot.
  A bite is an injury/reaction, not automatic instant death.
- Preserve controls, entrances, room completion and return routes; verify those after
  the visual changes. No purchases, remote pushes, or shared-engine content edits.

## Acceptance before implementation

1. All nine rooms have new named characters; no visible mannequin fallback in captures.
2. Ensemble includes multiple distinct male and female identities and varied skin tones,
   facial structures and hair. Record authored backgrounds without inferring identity
   from rendered faces.
3. Snake has a closed continuous body surface and tail taper, not overlapping beads;
   nominal length remains 100 cm and maximum body diameter 7.6 cm.
4. Grounded body contact and continuous spine are checked during rest, travel, turns,
   emergence and bite, with closeups and sampled motion frames.
5. No stationary jogging at initial startle; no uncontrolled travel through furniture.
6. Nine room entry/bite/return checks pass. Completion reports nine, not eight.
7. Build succeeds with -NoEngineChanges. No missing character assets or fallback warnings.
8. Inspect all room captures and at least one snake detail view; repair observed defects
   before claiming the overhaul complete. Frame samples do not prove smooth animation.

## Work ownership

- Lead: cast integration, room presentation, build/run scheduling, final review.
- snake-anatomy: SnakePawn and new snake-specific geometry helpers only; no builds.
- cast-pipeline: read-only pipeline investigation and new cast_probe scripts only.

Status: implementation underway; no rewrite visuals verified yet.
