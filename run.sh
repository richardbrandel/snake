#!/usr/bin/env bash
# Launch SNAKE on the desktop session.
set -euo pipefail
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
mkdir -p "$HERE/Saved/Logs"
ENGINE="/data/UnrealEngine/Engine/Binaries/Linux/UnrealEditor"
exec "$ENGINE" "$HERE/Snake.uproject" -game -windowed -ResX=1600 -ResY=900 -nosplash -nopause \
  -log -abslog="$HERE/Saved/Logs/play.log"
