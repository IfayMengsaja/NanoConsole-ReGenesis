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
# Optional combined alpha; Linux CI requires both real cores.
if [[ "${WITH_DOOM:-0}" == 1 ]]; then
  bash "$ROOT/scripts/build-prboom-probe.sh"
  PRREV="$(cat "$ROOT/scripts/prboom-revision.txt")"
  PRDIST="$ROOT/build/prboom-probe-$PRREV/dist"
  cp "$PRDIST/libprboom_libretro.so" "$ROOT/cores/arm64-v8a/"
  cp "$PRDIST/prboom-COPYING" "$PRDIST/prboom-revision.txt" "$ROOT/build/core-notices/"
  cp "$PRDIST/prboom-COPYING" "$PRDIST/prboom-revision.txt" "$ROOT/android/app/src/main/assets/core-notices/"
  mkdir -p "$ROOT/dist"
  cp "$PRDIST/prboom-source.tar.gz" "$ROOT/dist/"
else
  rm -f "$ROOT/cores/arm64-v8a/libprboom_libretro.so"
fi
REQUIRE_MGBA=1 REQUIRE_PRBOOM="${WITH_DOOM:-0}" bash "$ROOT/scripts/build-apk.sh"
# Corresponding upstream source and notices for review before redistribution.
mkdir -p "$ROOT/dist"
git -C "$SRC" archive --format=tar.gz --prefix=mgba/ "$REV" > "$ROOT/dist/mgba-source.tar.gz"
cp "$ROOT/build/core-notices/"* "$ROOT/dist/"
