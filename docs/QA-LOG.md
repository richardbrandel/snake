# QA log

Findings are pasted verbatim from the reviewer; triage is mine.

Triage legend: **confirmed** (visible in the frame or reproduced in code),
**false positive** (not present in the frame/code), **open** (needs another look).

## 2026-12-28 — first blind packet

Packet: `qa/2026-12-28-first/` (frames + MANIFEST.md only). The 12-frame review failed
at the 4th image with HTTP 400 on both questions, so it was split into 3-frame packets
`realness-p1`..`p4` (same frames, same blind rule). Reviewer: `qwen-us` /
`qwen3-vl-plus`.

Note: the reviewer often emitted unrequested preamble before its list; only the list
lines are reproduced here verbatim.

### Defect list (verbatim)

Packet p1 (final_street, final_sewer, tunnel3):

```
frames/final_street.png | Snake body | Segments are visibly distinct rather than appearing as one continuous animal; mouth/teeth/eyes have cartoonish appearance rather than realistic reptile features | high
frames/final_street.png | Emergence fixture fit | Snake appears to float above ground rather than settling naturally after emerging from sewer grate | medium
frames/final_sewer.png | Lighting/materials | Consistent green tint feels artificial; shadows don't consistently match light sources | medium
frames/tunnel3.png | Snake body | Snake appears too small relative to human figures (violates 1m length requirement) | high
frames/tunnel3.png | People | Human figures have distorted proportions, elongated limbs, and lack realistic hands/feet/face details | high
frames/tunnel3.png | Clipping/contact | Snake partially clips through floor surface in some areas; human figures float slightly above floor | medium
frames/tunnel3.png | Lighting/materials | Wet floor lacks realistic reflections or puddles; materials appear overly smooth and uniform | medium
```

Packet p2 (final_room0, final_room1, final_room2):

```
frames/final_room0.png | Snake emergence | Snake clips through fixture edges with unnatural intersection | high
frames/final_room0.png | People | Human figure has distorted hands/feet and unnatural panic pose | high
frames/final_room0.png | Lighting | Shadows don't align with ceiling light source; inconsistent lighting direction | medium
frames/final_room0.png | Scale | Snake appears significantly longer than 1m relative to human figure | high
frames/final_room1.png | Clipping | Human figure partially embedded in floor surface | high
frames/final_room1.png | People | Human figure has simplified, unrealistic facial features and proportions | medium
frames/final_room1.png | Lighting | Lighting appears artificial with no discernible real light source | medium
frames/final_room2.png | Snake body | Snake mouth/teeth/eyes not visible or realistically rendered | medium
frames/final_room2.png | People | Human figure has distorted proportions, especially in limbs | high
```

Packet p3 (final_room3, final_room4, final_room5):

```
frames/final_room3.png | Snake body | Snake appears segmented rather than continuous; emergence from floor opening shows slight clipping/interpenetration | high
frames/final_room3.png | People | Human figures lack realistic facial features and hand/foot details | medium
frames/final_room4.png | People | Human figures have simplified proportions and lack realistic anatomy in hands/feet | medium
frames/final_room4.png | Clipping/contact | Figure appears to partially intersect with another figure/object | medium
frames/final_room5.png | Clipping/contact | Figure on countertop appears slightly floating rather than making proper contact | medium
frames/final_room5.png | Lighting/materials | Wet floor effect looks artificial; surfaces lack realistic wear and detail | medium
```

Packet p4 (final_room6, final_room7, final_room8):

```
frames/final_room6.png | Snake body, People, Clipping/contact, Lighting/materials | Snake lacks realistic reptile texture; human hands/feet have distorted proportions; nurse's body clips with floor; lighting shadows inconsistent; washroom surfaces lack realistic material texture | high
frames/final_room7.png | Snake body, People, Clipping/contact, Lighting/materials | Snake proportions inconsistent with 1m x 3in specification; intern's ear anatomy simplified; body clips with floor; lighting inconsistent; office surfaces look plastic-like | high
frames/final_room8.png | Snake body, Emergence fixture fit, People, Clipping/contact, Lighting/materials, Scale | Snake looks cartoonish rather than realistic; snake clips through morgue table surface; mortician's hand lacks anatomical detail; snake head disproportionately large compared to hand; morgue surfaces lack realistic material properties; scale inconsistencies between snake and human figures | high
```

### Realism review — "what is the least real thing in this frame?" (verbatim)

Packet p1 (order: final_street, final_sewer, tunnel3):

```
FRAME | The snake's head has cartoonish, oversized eyes, simplified mouth, and appears to float above the ground rather than making proper contact | high
FRAME | The hallway has perfectly symmetrical, evenly spaced doors with identical lighting creating an unnatural, artificial appearance that doesn't match real-world construction | medium
FRAME | The human figures have distorted proportions with overly smooth, featureless surfaces lacking realistic details like facial features, clothing textures, or proper hand/foot anatomy | high
```

Packet p2 (order: final_room0, final_room1, final_room2):

```
FRAME 1 | The person's limbs have unnatural joint angles and proportions, particularly the twisted torso and legs that don't align with realistic human anatomy | high
FRAME 2 | The person lying on the floor has distorted facial features and hands that appear fused or malformed rather than having distinct fingers | medium
FRAME 3 | The snake's head appears overly smooth and plastic-like with no visible scales or texture details that would be expected on a real reptile | high
```

Packet p3a (order: final_room3, final_room4):

```
final_room3.png | The snake's head has exaggerated, cartoonish teeth and eyes that don't look like a real reptile; the mouth opening is too large and stylized | high
final_room4.png | The human figures have overly smooth, plastic-like skin texture with no visible pores, wrinkles, or realistic skin imperfections; they look like mannequins rather than real people | high
```

Packet p3b (final_room5):

```
final_room5.png | The floating black arrow-like object in mid-air above the table | high
```

Packet p4 (order: final_room6, final_room7, final_room8):

```
FRAME 1 | The snake's head emerging from the sink has unnaturally smooth, plastic-like texture with no scale detail, and its eyes are simple black dots without depth or reflection | high
FRAME 2 | The intern's body lying on the floor has overly smooth, featureless skin with no clothing texture or wrinkles, and the pose appears rigid rather than naturally collapsed | medium
FRAME 3 | The snake's body segment near the morgue table has inconsistent thickness and unnatural segmentation with visible "seams" between segments that don't match reptile anatomy | high
```

### Triage

| finding | triage | evidence / action |
|---|---|---|
| Snake body visibly segmented / beads / seams | **confirmed** | Code: 11 body spheres of 7.6 cm at 7.2 cm spacing overlap only 0.4 cm. Fix: 20 segments at 4.0 cm (80 cm + 23 cm head ≈ 1.03 m), stronger banding. |
| Snake floats above ground (street/tunnel/rooms) | **confirmed** | Code: head centre is z=8.5, body segments share head Z but have radius 3.8 cm, so body bottom is 4.7 cm above the floor. Fix: interpolate body Z to head Z − 4.2 cm (resting on the same surface). |
| Snake "too small" (tunnel3) / "significantly longer than 1 m" (room0) | **false positive** | Measured code: 11×7.2 + ~23 cm head ≈ 1.02 m, girth 7.6 cm; rendered next to a 1.8 m mannequin. Reviewer contradicted itself between frames; not changed. |
| Snake clips fixture/floor/morgue table | **open / partly false** | Toilet: the head sits on the seat at the opening, body floats (above). Morgue: opening at (0,−120) is outside the tables' ±x extents; no table overlap seen in frame. Room3 floor "clip" is the body-gap artefact. Re-check after body fix; no geometry change yet. |
| People are featureless white mannequins; distorted hands/feet/faces; fused hands | **confirmed** | `SKM_Manny_Simple`/`SKM_Quinn_Simple` are untextured template mannequins. Fix: skin-tone material, plus shirt/pants/hair meshes attached to spine_03/pelvis/head bones; keep simple hands (open limitation). |
| Ragdoll limbs embedded in floor / figure intersecting another figure | **open** | Frames show limbs touching floor, no clear penetration. Physics asset settles against the floor; revisit with a closer crop after re-capture. Room4 has two victim ragdolls that may overlap. |
| Snake head/teeth/eyes cartoonish, smooth, plastic; eyes simple dots | **confirmed (design tension)** | The brief asks for a big toothy mischievous smile; it is deliberately cartoonish. Add nostrils, forked tongue, yellow irises and dorsal spots for reptile detail; keep the smile. |
| Lighting shadows don't align / no discernible source; green tint artificial; blown-out ceiling | **confirmed in part** | There is a ceiling point light and a fill light, and the white ceiling panel is a white box lit 20 cm from the main point light, so it blows out. Fix: dimmer/darker panel, lower main/fill intensities; the green sewer tint is a deliberate palette, kept. |
| Surfaces smooth/plastic, no wear, no reflections/puddles; wet patch artificial | **confirmed** | BasicShapeMaterial is flat colour. Fix: floor grout lines, wall grime patches, brighter wet patches; a full textured material pass is still open. |
| Sewer too symmetrical / identical lighting | **confirmed** | Nine mouths at regular spacing. Not fixed this pass; recorded open. |
| "Figure on countertop floating" (room5) | **false positive (misread)** | Room5 (hotel) has a bathtub, not a countertop; the victim is in the tub and the ragdoll ends on the bath mat. |
| Floating black arrow above the "table" (room5) | **confirmed** | It is the towel bar at z=185 on the back wall, with no visible brackets. Fix: add wall brackets and lighten it. |
| Snakes "too thick"/"head disproportionately large" | **open (design)** | 7.6 cm girth is the brief. Head is 23 cm long with the big mouth the brief asks for; judged deliberate. |

### Fix pass 1

Applied: 20-segment body + rest height; nostrils, forked tongue, irises, head stripes;
victim skin material + shirt/pants/hair; dimmer ceiling panel/room lights; floor grout,
wall grime; hotel towel-bar brackets. Re-capture and second blind review follow.

### Fix pass 1 — details (2026-12-28)

- Body: 20 segments at 4.0 cm spacing (body span 80 cm + 23 cm head ≈ 1.03 m), body
  segments lowered 4.2 cm to rest on the surface; stronger colour bands; head gets
  yellow irises with black pupils, nostrils, a forked tongue and six dorsal marks.
- The towel-bar finding led to a broader orientation audit: several horizontal bars
  and pipes used the wrong Euler component. The hotel and toilet towel bars and the
  hospital grab bar were `FRotator(0,0,90)` (roll → axis Y, i.e. a rod sticking out of
  the wall — the "floating black arrow"); the sewer's two long pipes used yaw 90 (axis
  stays Z, so they were 33 m tall vertical poles); the car wheels used pitch 90 instead
  of roll; the kitchen faucet spout and shower spout were parallel to the wall. All
  corrected to pitch/roll 90 as appropriate. Towel brackets added.
- Victims: skin-tone dynamic material on the mannequin plus shirt / pants / hair
  components attached to `spine_03` / `pelvis` / `head`.
- Lighting: ceiling panels darkened from near-white to grey, room main light 9000 → 6000,
  fill 3500 → 2200. Floor grout lines and wall/floor grime patches added.
- Build: UBT again wanted a one-time `NetCore` relink (no `UnrealEditor` running); built
  cleanly afterwards with `-NoEngineChanges`.

### Second review

Pending: re-capture after pass 1, build a second blind packet, run both review types
(3-frame packets only — the provider rejects a 4th image with HTTP 400).

## 2026-12-28 — second blind packet (after fix pass 1)

Packet `qa/2026-12-28-second/p1,p2`: pass3_street, pass3_room0, pass3_room1,
pass3_room3, pass3_room5, pass3_room8. Same reviewer/model; 3-frame packets.

### Defect list (verbatim)

p1:

```
pass3_street.png | Snake body | Snake appears too short and segmented rather than one continuous 1m-long animal; proportions don't match expected 1m x 3in size | high
pass3_street.png | Emergence fixture | Snake doesn't convincingly emerge from sewer grate; appears to float above rather than fitting through opening | medium
pass3_room0.png | People | Human figures lack realistic hand/foot detail and facial features; proportions are simplified | medium
pass3_room0.png | Clipping/contact | Person on floor partially intersects with floor surface (clipping) | high
pass3_room1.png | People | Human figures lack realistic hand/foot detail and facial features; proportions are simplified | medium
pass3_room1.png | Clipping/contact | Person on floor partially intersects with floor surface (clipping) | high
pass3_room0.png | Lighting/materials | Floor surfaces don't clearly read as specific materials (tile, wood) with appropriate wear; lighting/shadow consistency issues | medium
pass3_room1.png | Lighting/materials | Floor surfaces don't clearly read as specific materials with appropriate wear; lighting/shadow consistency issues | medium
pass3_street.png | Scale | Snake appears significantly shorter than specified 1m length when compared to surrounding fixtures | high
```

p2:

```
frames/pass3_room3.png | Snake body continuity | Snake appears as disconnected segments rather than one continuous animal | high
frames/pass3_room3.png | Snake scale | Snake appears significantly shorter than 1m when compared to human figure | high
frames/pass3_room3.png | Lighting | Uniform green lighting with no discernible light source or readable shadows | medium
frames/pass3_room5.png | Emergence fixture fit | Snake sits on top of sink rather than emerging from it, causing clipping | high
frames/pass3_room5.png | People | Human figure has unnatural ragdoll pose that doesn't convincingly read as panic/fleeing | medium
frames/pass3_room5.png | Scale | Snake appears too small relative to bathroom fixtures (sink, tiles) | high
frames/pass3_room8.png | Clipping/contact | Snake partially clips through morgue table surface | high
frames/pass3_room8.png | Snake realism | Mouth and teeth appear cartoonish rather than realistic reptile features | medium
frames/pass3_room8.png | People | Human figure's hand position doesn't match the described action of holding a clipboard | medium
```

### Realism review (verbatim)

p1 (order: pass3_street, pass3_room0, pass3_room1):

```
pass3_street.png | The snake's oversized cartoonish eyes and simplified texture that don't resemble real reptile scales | high
pass3_room0.png | The human figure's simplified, blocky anatomy with unnatural hand/foot proportions and lack of realistic detail | high
pass3_room1.png | The pink cylindrical object covering part of the human figure that appears artificial and doesn't integrate naturally with the body | high
```

p2 (order: pass3_room3, pass3_room5, pass3_room8):

```
pass3_room3.png | The snake's cartoonish appearance with oversized teeth and eyes makes it look like a toy rather than a real reptile. | high
pass3_room5.png | The water effect that "goes everywhere" appears artificial and doesn't simulate realistic fluid dynamics. | medium
pass3_room8.png | The snake's plastic-like texture and exaggerated features make it look like a toy rather than a real reptile. | high
```

### Triage

| finding | triage | evidence / action |
|---|---|---|
| Pink/pale cylinder covering the person looks artificial | **confirmed** | The rigid shirt/pants cylinders attached to one bone read as tubes, especially on ragdolls. Removed both; kept skin material, hair, eyes, mouth. Remaining people realism (mannequin anatomy, no skinned clothing) is **open** — needs real character meshes. |
| Snake looks like a toy: cartoonish eyes/teeth, no scales | **confirmed, design tension** | The brief asks for a big toothy mischievous smile. Fix pass 2: slit pupils, 30 body segments at 2.7 cm; head scales/texture still open. |
| Snake disconnected/segmented | **partially confirmed** | 20→30 segments at 2.7 cm (body ~81 cm + head ≈ 1.04 m); still overlapping spheres, not a skinned body. |
| Snake "too short" / "too small" (both reviews) | **false positive** | Measured 30×2.7 + 23 cm head ≈ 1.04 m, girth 7.6 cm; the street camera foreshortens the body. Reviewers gave contradictory length claims in round 1. |
| Snake floats above grate / emerges from a sink in room5 | **false positive** | In the street frame the snake is on the street approaching the grate, not emerging from it. Room5 has no sink; it is a bathtub and the snake sits on its rim. |
| Water "goes everywhere" not visible / fluid fake | **confirmed (partly)** | Added a faucet, spout, handle and six foam patches to the tub; there is still no fluid simulation or realistic refraction. Open. |
| Clipboard line without a clipboard | **confirmed** | Changed the morgue bite line to "You bite the mortician's hand. The morgue is suddenly very loud." No prop mismatch. |
| People clip into the floor | **open** | Ragdoll settles on the floor; no clear penetration in the frames or code. Revisit with a close crop. |
| Lighting flat/green/no source | **partly confirmed** | Green is the sewer/room palette; the ceiling fixture was still blown out by the point light 21 cm below it. Fix pass 2: light moved to z=200 and panel darkened to 0.08. Material wear remains open. |
| Morgue table clipping | **open** | Opening at (0,−120) is 50 cm from the table's x edge; no overlap in code. The 30-segment body may swing; check in play. |

### Fix pass 2 (2026-12-28)

- 30 body segments at 2.7 cm spacing; slit pupils.
- Removed rigid shirt and pants cylinders from mannequin victims.
- Hotel: faucet + spout + handle, six foam patches; morgue bite line fixed.
- Room main light to z=200 and ceiling panel to 0.08 (less blowout).
- Captures: `captures/pass5_room0.png`, `room1`, `room3`, `room5`, `room8`.
- Two blind rounds and two fix passes complete. Residual open items: character realism,
  snake skin/scales, water/fluid, worn materials, ragdoll/floor contact — the next realism
  pass needs real character/clothing meshes and textured materials, not more primitives.

## 2026-12-28 — third blind packet (after fix pass 2)

Packet `qa/2026-12-28-third/p1`: pass5_room1, pass5_room3, pass5_room5. Same reviewer/model.

### Defect list (verbatim)

```
1. frames/pass5_room1.png | Snake body | Snake appears segmented rather than one continuous animal; mouth/teeth lack realistic reptile detail | high
2. frames/pass5_room1.png | People | Human figure has distorted proportions, particularly in limbs and torso; hands/feet not clearly defined | high
3. frames/pass5_room3.png | Snake body | Snake head has cartoonish features rather than realistic reptile appearance; teeth are oversized and unnatural | medium
4. frames/pass5_room3.png | Clipping/contact | Snake appears to float slightly above floor surface with no contact shadow | medium
5. frames/pass5_room5.png | Emergence fixture fit | Snake emerges from sink but doesn't appear to fit naturally through the opening; disproportionate size relative to fixture | high
6. frames/pass5_room5.png | Lighting/materials | Sink surface lacks realistic porcelain material properties; reflections don't match light source direction | medium
7. frames/pass5_room5.png | Scale | Snake appears significantly larger than 1m length relative to human figure and sink dimensions | high
```

### Realism review (verbatim)

```
pass5_room1.png | The snake's body has an unnaturally smooth texture and lacks realistic scale detail | high
pass5_room3.png | The snake has cartoonish features with oversized eyes and teeth that don't match real snake anatomy | high
pass5_room5.png | The snake's head has a toy-like, overly stylized appearance with simplified features unlike a real reptile | medium
```

### Triage

| finding | triage | evidence / action |
|---|---|---|
| Snake still segmented | **partially confirmed** | 30 spheres at 2.7 cm overlap heavily but remain a sphere chain; a skinned/deforming body mesh is the real fix. |
| People distorted / hands/feet unclear | **confirmed, open** | Simple mannequins; clothing cylinders removed. Needs real character meshes/clothing. |
| Snake head cartoonish, oversized eyes/teeth | **confirmed, design tension** | Brief explicitly asks for a big toothy mischievous smile; slit pupils added. More scale texture is open. |
| Snake floats above floor with no contact shadow | **open / likely false** | Code rests the body ~0.5 cm above the surface; shadows exist from the ceiling light. Check with a close crop. |
| Snake emerges from a sink in room5; sink porcelain | **false positive** | Room5 is the hotel bathroom with a bathtub, not a sink. |
| Snake larger than 1 m (third round) vs too small (first two) | **false positive** | Measured 30×2.7 cm + 23 cm head ≈ 1.04 m; reviewers contradict one another on length. |
| Water/fluid unconvincing; smooth scales; flat porcelain | **confirmed, open** | Added faucet/foam; still no fluid simulation, no scale texture, flat BasicShapeMaterial. |

### Status after three rounds

Fix pass 1 and 2 are built; `captures/pass5_*.png` are the current frames. The blind
review loop is working: it found real orientation bugs (towel bar "arrow", sewer pipes,
wheels), the bead-like body, the floating body and the artificial clothing tube. The
residual realism gaps (mannequin people, scale texture, water, worn materials) need
real character meshes and textured materials; more primitive geometry will not close
them. Open items are the next realism pass.
