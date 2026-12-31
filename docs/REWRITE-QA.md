# Rewrite acceptance evidence

Work in progress. Evidence below does not certify the whole rewrite.

## Build and cast

- All 14 distinct roster identities built in Character Library; remaining-12 serial batch completed with exit 0 and per-stage completion checks.
- Runtime cast and original surface materials copied into Snake at matching asset paths.
- Protected SnakeEditor build passed with `-UsePrecompiled -NoEngineChanges`; log `Saved/Logs/rewrite_fullcast_build.log`.
- Full-cast portrait run completed `count=14`; all 14 images individually inspected under `captures/rewrite_Portrait_<Name>.png`.
- Idle portraits show distinct faces, bodies and hair, no primitive fallback, and corrected arms/sleeves. Elena is barefoot in shorts; locker-room cast wears shorts/shoes; other cast wears fitted trouser additions/shoes.
- Limits observed: largely shared T-shirt silhouettes, visible upper-thigh transition seams on trouser additions, simple shoe geometry. Leon has an ochre scalp/color boundary under review. These are not photorealistic bespoke outfits. Idle portraits do not establish moving garment quality.

## Rule harness: PASS

`Saved/Logs/nine_room_rules.log`: **221 checks, 0 failures, 9 rooms checked, 9 visited, complete=1**.

Checks include normal fixture entry and 6.25-second waits; post-emergence head height and actual world support; return radius; expected live cast names and visible assembled bodies without fallback; normal out-of-range misses and in-range hits; far-return rejection and near-return acceptance; cast cleanup; bitten-name persistence on re-entry; final completion.

**Scope:** near/far bite and return tests explicitly teleport the snake to test positions. This proves state/range rules, not player navigation, chasing, collision-free traversability, smooth motion, or visual quality. The log marks every test placement and ends `navigation_verified=0 visual_quality_verified=0`.

## Runtime movement evidence

The same run's movement diagnostics verify Elena starts on the 10 cm shower tray (actor Z98), crosses its edge and settles to room floor (Z88), with measured displacement matching requested displacement. Her bitten re-entry also moves rather than remaining idle. Diego moves clear of the locker bench without initial penetration. These samples support the spawn/support fixes, not a general navigation guarantee; retreat can still oscillate in furnished dead ends.

Arthur's earlier room0 support run verifies real retreat, grounded snake body (263 supported rings, 0 unsupported, clearance 0.120 cm) and usable low-eye camera after near-plane correction.

## Offline regression checks

- Shared anatomy test: closed 61,632-triangle manifold, Euler 2, paired opposite edges, finite profile, 49,152 UE-handedness checks including caps; UBSan passed.
- Cast layout test: 14 unique adults, all 9 rooms, support clearance and separation from 32 literal colliding cubes; specific Elena tray/Diego bench regressions pass. Loops, cylinders, curved fixtures and runtime movement are outside this offline test.

## Room and motion capture review

All nine `captures/rewrite_full_room<N>.png` images individually inspected. Assembled cast and moving garment silhouettes are visible, without the earlier crossed-arm defect. These distant samples are not exhaustive skinning acceptance. The first overview camera cropped people and wasted space on ceiling; replaced with elevated cutaway capture. Only the overview hides ceiling and near wall; collision and snake-eye rendering remain unchanged. Fresh cutaway captures for rooms0/3/5/8 show the full floor and all present people.

Snake motion samples at3/5/8 seconds individually inspected: continuous tapered body remains grounded at different travel positions. The8-second run reports length100.31cm, max ring step.390cm,263supported/0unsupported and.120cm clearance. These are sampled stills and numeric evidence, NOT direct observation of smooth animation.

## Leon hair investigation: no change

Transient no-save editor preview measured the active360Waves None_1 hair item: Melanin=.8000000119, Redness=.25, Whiteness0, highlights/ombre disabled. This DISPROVES the proposed low-melanin-default explanation. The planned .8 repair would be a no-op and was not executed. No hair/skin source save or shared-asset mutation occurred. The baked scalp color boundary remains an unresolved cosmetic issue. `fix_leon_hair.py` is obsolete/unready and must not run.

## Still required

- Verify player-controlled traversal/chasing and collision behavior separately from test teleports.
- Final source/asset diff review and updated asset provenance/status.
- Remaining visual limits include basic room props, shared outfit silhouettes, trouser transition seams, simple shoes and Leon's baked hair appearance. Do not describe this build as photorealistic.
