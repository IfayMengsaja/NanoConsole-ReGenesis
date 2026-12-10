#!/usr/bin/env bash
# Build an alpha with an actual mGBA core. Network needed on the build machine only.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
REV="$(cat "$ROOT/scripts/mgba-revision.txt")"
[[ "$REV" =~ ^[0-9a-f]{40}$ ]]
bash "$ROOT/scripts/check-toolchain.sh"
mkdir -p "$ROOT/build"
SRC="${1:-$ROOT/build/mgba-source-$REV}"
if [[ ! -d "$SRC" ]]; then
  git clone https://github.com/mgba-emu/mgba.git "$SRC"
  git -C "$SRC" checkout --detach "$REV"
fi
bash "$ROOT/scripts/build-mgba.sh" "$SRC" "$REV"
REQUIRE_MGBA=1 bash "$ROOT/scripts/build-apk.sh"
# Corresponding upstream source and notices for review before redistribution.
mkdir -p "$ROOT/dist"
git -C "$SRC" archive --format=tar.gz --prefix=mgba/ "$REV" > "$ROOT/dist/mgba-source.tar.gz"
cp "$ROOT/build/core-notices/"* "$ROOT/dist/"
