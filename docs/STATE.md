# State

**Updated: 2026-11-13 20:20 America/New_York — phase: awaiting Richard's brief.
Engine is Unreal 5.8.3. No SNAKE code exists and nothing has been built. Isolation
rules are agreed; see `docs/ISOLATION.md`.**

Read this first on every resume. The full charter is `docs/CHARTER.md`; decisions are
`docs/DECISIONS.md`; the working log is `docs/DAILY.md`.

## Where things are

- Repository: `/home/richard/Documents/deepseek-harness/default-workspace/snake`
  (git initialised, local only, **no remote**, nothing pushed).
- Engine: **`/data/UnrealEngine`** — UE 5.8.3, built. `Engine/Binaries/Linux/UnrealEditor`
  and `UnrealEditor-Cmd` both exist.
- **Do not use `/home/richard/UnrealEngine`.** It now contains only `UnrealTrace`; the
  bind-mount alias described in Home Invasion's AGENTS.md is stale.
- Toolchain present: `clang++` 20 at `/usr/lib/llvm-20/bin/` (not on `PATH`), `cmake`,
  `ninja`, Python 3.14, PIL 12.1.1, numpy 2.3.5. `dotnet` and `mono` are absent.
- Prior art, read-only: `/data/projects/HIUnreal` (active sibling project) and
  `~/tools/ue-run-tests.sh` (log-verdict automation runner). Do not modify either.
- `~/dev/home-invasion-godot` is the retired Godot version of the other game. Leave it
  alone; it has uncommitted probe files that are not ours.

## Isolation from the Intruder game — rules in `docs/ISOLATION.md`

- The Intruder project is `/data/projects/HIUnreal`; SNAKE is this repository, on `/`.
  Separate project, modules (`Snake`, `SnakeSim`), logs, pidfile and git. **Never kill
  by process name**; kill only the pid in `snake/.run/editor.pid` after checking its
  cmdline names this repository.
- `/data/UnrealEngine` is a **source** tree and builds write its `Intermediate` caches.
  SNAKE builds only `SnakeEditor` with `-NoEngineChanges` (flag verified in UBT source),
  never rebuilds the engine, and never builds or captures while the Intruder editor or a
  build is running. `nice -n 10`.
- Measured at 20:14–20:18: two `UnrealEditor` processes for HIUnreal and load ~9 on
  4 cores. Compute is physically shared; SNAKE yields and labels any contended
  measurement. File and process isolation is complete.

## Known-good on this engine (measured in the sibling project, not yet by SNAKE)

| thing | command / fact |
|---|---|
| editor binary | `/data/UnrealEngine/Engine/Binaries/Linux/UnrealEditor` |
| headless automation | `UnrealEditor-Cmd <uproject> -ExecCmds="Automation RunTests <filter>" -unattended -nopause -NullRHI -nosplash -TestExit="Automation Test Queue Empty" -stdout -abslog=<log>` |
| **exit-code trap** | `-TestExit` always calls `RequestExit(1)`; pass/fail must be grepped from the log. `~/tools/ue-run-tests.sh` does this correctly. |
| offscreen game capture | `UnrealEditor <uproject> -game -RenderOffscreen -ResX=1280 -ResY=720 -unattended -nopause -nosplash -log -abslog=<log>` |
| build | `Engine/Build/BatchFiles/Linux/Build.sh <Target> Linux Development -project=<uproject>` |

These are the starting recipe, not verified for a SNAKE project. M0 verifies them here.

## M0 Harness — NOT STARTED

The shape is fixed by the charter: the project builds, headless capture works, the
harness reports a real pass/fail, and one screenshot is committed. **Numeric acceptance
criteria are deliberately not fixed yet** — they depend on the scene and capture
mechanism in Richard's brief, and the charter requires them written before the work.
The candidate gates to adapt:

1. Capture produces a 1280×720 PNG in a measured, bounded wall time (30 s is the
   working ceiling; first shader compile may exceed it, in which case measure a warm run
   and record both).
2. Pixel check on the PNG on disk, not on an engine report: known red cube centroid
   within **3 px** of image centre, at least **20,000** red pixels. This method is
   proven — it was dry-run on a retired probe at 1.0 px error.
3. Automation tests print `TESTS PASS n` and the wrapper exits 0; never trust
   `UnrealEditor-Cmd`'s own exit status.
4. Log free of `Error:`/`SCRIPT ERROR`; known engine warnings allowed explicitly.
5. `captures/M0.png` committed, with the measured centroid, pixel count, and wall time
   recorded here.

## Next action

Wait for Richard's brief. When it arrives: restate M0 as numbers, create the Unreal
project, and build the harness before any gameplay. Do not scaffold ahead of the brief.
