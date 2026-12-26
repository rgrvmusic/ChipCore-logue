#!/bin/bash
# Build the ChipCore drumlogue units.
#
# The unified unit is bin/chipcore.drmlgunit; the eleven fixed-chip units are
# bin/chipcore_<chip>.drmlgunit. All twelve are Linux ARMv7-A .drmlgunit units
# built with the logue SDK drumlogue container.

set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
LOGUE="$ROOT/logue"
IMAGE="${IMAGE:-ghcr.io/gbraad-logue/logue-sdk/dev-env:latest}"
SDK="${LOGUE_SDK_PATH:-$HOME/Projects/logue/logue-sdk}"

if [ ! -d "$SDK/platform/drumlogue" ]; then
  echo "drumlogue platform not found: $SDK/platform/drumlogue" >&2
  exit 1
fi

python3 "$LOGUE/tools/gen_units.py"

mkdir -p "$ROOT/bin"
chmod 777 "$ROOT" "$LOGUE" "$LOGUE/units" "$ROOT/bin" 2>/dev/null || true
chmod 777 "$LOGUE"/units/* 2>/dev/null || true

podman run --rm \
  -v "$SDK/platform:/workspace:rw" \
  -v "$ROOT:/chipcore:rw" \
  -h logue-sdk \
  "$IMAGE" \
  /app/cmd_entry bash -c '
set -e
source /app/drumlogue/environment >/dev/null 2>&1
for d in /chipcore/logue/units/*/; do
  [ -f "$d/config.mk" ] || continue
  echo "== $(basename "$d")"
  cd "$d"
  make clean >/dev/null
  make install 2>&1 | tail -n 8
done
'

ls -lh "$ROOT/bin"/*.drmlgunit
