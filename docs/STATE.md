# State

**Updated: 2026-11-13 20:25 America/New_York — phase: pre-M0. No game code exists yet.**

Read this first on every resume. The full charter is `docs/CHARTER.md`. Decisions are
`docs/DECISIONS.md`. The next physical action is the M0 checklist at the bottom.

## Where things are

- Repository: `/home/richard/Documents/deepseek-harness/default-workspace/snake`
  (git initialised, local only, **no remote**, nothing pushed).
- Engine: `/home/richard/.local/bin/godot` → `Godot_v4.7.2-stable_linux.x86_64`.
- Blender: `/usr/bin/blender` 5.0.1 — asset generation only, not used yet.
- Neighbouring repo `~/dev/home-invasion-godot` has uncommitted probe files from an
  earlier session. They are not ours. Do not touch, stage, or clean that repository.

## Verified on this machine (measured 2026-11-13)

| check | command | result |
|---|---|---|
| engine runs | `godot --version` | `4.7.2.stable.official.ed1daf0bf` |
| OS / hardware | — | Ubuntu 26.04.1, kernel 7.0.0-43, 4 cores, 22 GiB RAM, 826 GiB free, RTX 5060 Ti |
| no display in the DSH shell | `echo "$DISPLAY $WAYLAND_DISPLAY"` | both empty |
| offscreen X available | `command -v Xvfb xvfb-run` | `/usr/bin/Xvfb`, `/usr/bin/xvfb-run` |
| Compatibility renderer capture | `xvfb-run -a -s "-screen 0 1280x720x24" env LIBGL_ALWAYS_SOFTWARE=1 godot --path /tmp/snake_probe --rendering-driver opengl3` | exit 0, 640×360 PNG, red cube on grey (not blank) |
| Forward+ capture | `xvfb-run -a -s "-screen 0 1280x720x24" env VK_ICD_FILENAMES=/usr/share/vulkan/icd.d/lvp_icd.json godot --path /tmp/snake_probe_vk --rendering-driver vulkan` | exit 0, 1280×720 PNG, **3.08 s wall** |
| headless sim tests | `godot --headless --path /tmp/snake_probe --script res://test.gd` | prints `TEST_HARNESS PASS`, exit 0 |

Notes:

- Both renderers use Mesa 26.0.8 **llvmpipe / lavapipe** (software). That is correct for
  offscreen captures; it says nothing about frame rate on the real GPU.
- The throwaway probe lived in `/tmp/snake_probe{,_vk}`; it is evidence, not project
  code. The durable version of the same recipe is `tools/capture.sh` in M0.
- The M0 pixel method was dry-run on that 1280×720 probe: **35,344 red pixels,
  centroid (639.5, 359.5)** against an expected (640, 360) — a 1.0 px error. The 3 px
  gate and the 20,000-pixel floor are therefore both reachable, and the checker is
  measuring the PNG on disk rather than asking the engine.
- `ffmpeg` is absent and not needed: when motion needs inspecting, Godot's
  `--write-movie` writes a deterministic PNG sequence.
- Audio output from the DSH shell has not been checked. M5 concern.

## Constraints and risks

- Everything visual must go through `xvfb-run`; there is no `DISPLAY` here. Interactive
  play-testing needs Richard's desktop session, not this shell.
- Captures use Forward+ (lighting, fog, shadows). If a scene gets slow on llvmpipe, lower
  the capture resolution before changing the renderer — the renderer is part of the look.
- 4 cores: do not run a Blender conversion and a capture at the same time and then trust
  the timing.
- No system packages are to be installed (autonomy charter). Everything above was
  already present. PIL 12.1.1 and numpy 2.3.5 are available for pixel checks.

## M0 Harness — NOT STARTED

Acceptance criteria, written before the work. All five must hold:

1. `tools/capture.sh captures/M0.png` renders the reference scene and writes a
   1280×720 PNG, exit 0, in **≤ 30 s** wall on llvmpipe. (Probe: 3.08 s, so this is
   10× headroom, not a hard target.)
2. Reference scene: one 1 m red cube at the world origin, camera at `(0, 0, 3)` looking
   down −Z, vertical FOV 70°. Checker: red-pixel centroid within **3 px** of (640, 360);
   at least **20,000** red pixels. Both numbers are checked by `tools/check_capture.py`
   against the PNG on disk, not against the engine's own report.
3. `godot --headless --path . --script test/run_tests.gd` exits 0 and prints
   `TESTS PASS 1`.
4. Capture run's stderr contains no `ERROR`, `SCRIPT ERROR`, or `Failed` lines. The
   known `Could not set V-Sync mode` warning is allowed.
5. `captures/M0.png` is committed and this file records the measured centroid, pixel
   count, and wall time. From M0 on: one screenshot per commit.

Definition of done (charter): builds, tests pass, harness invariants hold and are logged,
capture exists, this file says what was verified and how.

## Milestone order (from the charter, do not reorder)

M0 harness → M1 snake body → M2 building and sewer → M3 emergence table → M4 hunt →
M5 realism pass → M6 feel. No M5 work before M4 is playable.
