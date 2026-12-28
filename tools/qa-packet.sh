#!/usr/bin/env bash
# Build a blind QA packet: frames + MANIFEST.md. The reviewer reads only this folder.
# Usage: tools/qa-packet.sh OUTDIR FRAME [FRAME...]
set -euo pipefail
OUT="${1:?usage: tools/qa-packet.sh OUTDIR FRAME [FRAME...]}"
shift
if [ "$#" -lt 1 ]; then
  echo "no frames given" >&2
  exit 2
fi
mkdir -p "$OUT/frames"
{
  echo "# QA packet"
  echo
  echo "- generated: $(date -Iseconds)"
  echo "- frames: $#"
  echo "- reviewer sees: only this folder (frames + this manifest). No code, no design notes."
  echo
  echo "## Checklist (questions, not pass/fail boxes)"
  echo
  echo "1. Snake body: does it read as one continuous animal; does it look 1 m long and ~3 in thick next to people/fixtures; do the mouth, teeth, eyes read as a real reptile?"
  echo "2. Emergence fixture fit: does the snake look like it fits through the fixture; does it emerge from the opening and settle without floating/clipping?"
  echo "3. People: do they look like real humans (proportions, hands, feet, faces, clothing); do poses read as panic/fleeing/ragdoll; do they face what they react to?"
  echo "4. Clipping/contact: any interpenetration or floating?"
  echo "5. Lighting/materials: does light come from a real source with readable shadows; do surfaces look like the real material (porcelain, tile, steel, wood, water, wet floor) with wear?"
  echo "6. Scale: does the snake read 1 m x 3 in, people ~1.8 m, doors ~2.1 m, tunnels consistently oversized?"
  echo
  echo "## Frames"
  echo
  for f in "$@"; do
    cp "$f" "$OUT/frames/"
    b="$(basename "$f")"
    echo "- frames/$b — sha256=$(sha256sum "$f" | cut -d' ' -f1)"
  done
} > "$OUT/MANIFEST.md"
echo "packet: $OUT"
find "$OUT" -maxdepth 2 -type f | sort
