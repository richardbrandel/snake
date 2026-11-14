# Isolation from the Intruder game

The Intruder game is `/data/projects/HIUnreal` (engine `/data/UnrealEngine`). SNAKE is
this repository, on a different filesystem. Both sessions run as the same user on one
4-core box, so isolation is a matter of paths, process discipline and scheduling, not of
permissions. These rules are mandatory for every SNAKE command.

## Fully separate

- **Project tree.** `/home/richard/Documents/deepseek-harness/default-workspace/snake`
  only. SNAKE has its own `Config/`, `Content/`, `Intermediate/`, `Saved/`, `Binaries/`
  and its own git repository with no remote.
- **Names.** Project `Snake`, modules `Snake` and `SnakeSim`, target `SnakeEditor`, map
  prefix `S_`. No `HI`/`HomeInvasion` identifiers anywhere. Binaries cannot collide.
- **Logs.** Every `-abslog` path is under `snake/Saved/Logs/`. Never `/tmp/hi*.log`.
- **Process ownership.** Any SNAKE editor writes `snake/.run/editor.pid`. A capture may
  kill only the pid in that file, and only after `/proc/<pid>/cmdline` is checked to
  contain this repository path. **Never `pkill UnrealEditor`** — that is how the other
  game dies.

## Shared, and therefore constrained

- **Engine tree `/data/UnrealEngine`** is a *source* tree (no `InstalledBuild.txt`), and
  builds write into its `Engine/Intermediate/Build/...` caches. Measured 2026-11-13:
  engine intermediate files carry that day's timestamps, so builds do write there.
  SNAKE therefore:
  - treats `Engine/Source`, `Engine/Config` and `Engine/Content` as read-only;
  - builds **only** the `SnakeEditor` project target, with `-NoEngineChanges` (the flag
    exists: `UnrealBuildTool/Modes/BuildMode.cs:87`) so UBT errors instead of rebuilding
    engine modules;
  - never deletes or rewrites engine caches or `~/.config/Epic/...`;
  - does not build while the Intruder editor or a build is running: check
    `pgrep -a UnrealEditor`, `pgrep -af 'UnrealBuildTool|clang\+\+'` and `uptime` first,
    and `nice -n 10` the build. A queued build is acceptable; a concurrent one is not.
- **CPU and GPU.** Physically shared. A SNAKE capture can slow the other game and vice
  versa. SNAKE yields: no capture while an Intruder `UnrealEditor` is running, unless the
  measurement is explicitly marked as contended. Captures are 1280×720 offscreen, not
  windowed play.
- **Disk.** SNAKE is on `/` (826 GiB free), the Intruder game on `/data` (694 GiB free),
  so I/O contention is the only interaction.

## Not done, and why

- No separate engine copy. `Engine/Binaries` alone is 25 GB (measured) and a copy at a
  new path tends to trigger a large rebuild; the cost is not justified while SNAKE never
  modifies engine source. If engine changes ever become necessary, that is the point to fork the
  engine, and it becomes a `docs/QUESTIONS.md` item rather than a quiet edit.
- No separate Unix user, container or VM. Same user, different paths and processes. The
  guard rules above are the enforcement, and M0 turns them into checks.

## M0 isolation checks (to implement with the harness)

1. Static: no file in `snake/tools` or `snake/Config` contains `pkill UnrealEditor`, a
   bare `UnrealEditor` kill, `/data/projects/HIUnreal`, or an `-abslog` outside the repo.
2. Live: record the Intruder editor's pid before a SNAKE capture; after the capture it is
   still alive and its `cmdline` is unchanged.
3. Live: after a SNAKE capture, no `UnrealEditor` process remains whose cmdline names
   `snake/Snake.uproject`.
4. Build: a SNAKE build's log names no engine module being rebuilt; if `-NoEngineChanges`
   trips, stop and record it — do not retry without it.
