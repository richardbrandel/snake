# QA — realism first, checklist second

**Realism is the master principle.** A checklist item is a floor, not the aim. When a
check and looking real disagree, the check is wrong. Checklist items are phrased as
"does this look like a real X", not "is this not broken".

## Two review types, run on every milestone and every visual pass

1. **Blind defect review.** Reviewer gets a packet (frames + `MANIFEST.md`) only —
   never the code, the design doc, or what I think is right. Ask only for a defect list:
   `file | item | what is wrong | confidence`. No praise, no summary.
2. **Realism review (not a defect hunt).** Same blind packet, different question, to the
   same reviewer: *"What is the least real thing in this frame?"* One line per frame.
   This finds the "looks wrong but no rule covers it" class.

Reviewer: `subagent` with `provider: "qwen-us"`, `model: "qwen3-vl-plus"` (a different
model with different blind spots, can read images).

**Triage every finding** against the frame and the code: confirmed / false positive /
open. A reviewer's list is evidence, not a verdict. Record findings verbatim and the
triage in `docs/QA-LOG.md`. Fix confirmed defects, re-capture, and run the packet again.

**Provider limit (measured 2026-12-28):** `qwen3-vl-plus` returned HTTP 400
`INVALID_REQUEST` when a subagent tried a 4th image in one request. Packets for one
reviewer must hold **at most 3 frames**; split the rest into another packet.

## Checklist per object (these are questions, not pass/fail boxes)

### Snake body
- Do the body segments read as one continuous animal — no gaps, beads, kinks, or a tail
  left behind?
- Does the body follow the head's path? Does it stay a metre long and ~3 in thick next
  to a person and a fixture?
- Do the teeth, mouth and eyes read as a real reptile mouth, not floating primitives?
- In the snake-view frame, does the camera read as the snake's eyes, with no own-body
  blob or shadow covering the scene?

### Emergence fixture fit
- Does the snake look like it fits through this fixture, and does the opening look like
  plausible plumbing for this animal? (The fiction: overbuilt legacy plumbing; a 1 m ×
  7.6 cm animal.)
- Does the snake emerge from the opening, not beside it or through a wall?
- After emerging, does it stay on the fixture or settle onto the floor without floating
  or clipping?

### People
- Do the people read as real human beings — proportions, hands, feet, faces, clothing,
  weight?
- Do they look like they are in this room (size next to the fixture, shadows)?
- Do their poses/animations read as panic/fleeing/ragdoll, not a sliding statue?
- Do they face the thing they react to?

### Clipping and contact
- Does anything visibly interpenetrate — body through wall, person through fixture,
  teeth through floor, props through people?
- Are feet on the floor, bodies on the bed/bench/mat, not floating?

### Lighting and materials
- Does the light look like it comes from a real source (ceiling fixture, street lamp,
  window) with readable shadows, no blown-out white patches?
- Do surfaces look like porcelain, tile, steel, wood, water, wet floor — with wear and
  grime, not flat untextured colour?
- Do reflections/water/puddles read as wet?

### Scale
- Does the snake read as 1 m × 3 in, the people ~1.8 m, the doorway ~2.1 m?
- Are the tunnel mouths and openings oversized in the same consistent way?

### Sound (cannot be judged from frames)
- Do the screams and drone sound like they come from a real room? Audit by ear at each
  realism pass; record the result.

## Realism pass per milestone

Schedule a pass at every milestone boundary (M0–M6) covering materials, lighting, wear,
scale and sound. This one-block build is a prototype; the passes so far are the street /
sewer / nine-room captures and the review packet on 2026-12-28. Record each pass in
`docs/QA-LOG.md`.
