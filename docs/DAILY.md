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
