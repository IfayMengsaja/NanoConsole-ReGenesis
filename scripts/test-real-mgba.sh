#!/usr/bin/env bash
# Mandatory real-core integration test in CI; never substitutes a mock core.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
REV="$(cat "$ROOT/scripts/mgba-revision.txt")"
[[ "$REV" =~ ^[0-9a-f]{40}$ ]]
SRC="${1:-$ROOT/build/mgba-source-$REV}"
mkdir -p "$ROOT/build"
if [[ ! -d "$SRC" ]]; then
  git clone https://github.com/mgba-emu/mgba.git "$SRC"
  git -C "$SRC" checkout --detach "$REV"
fi
[[ "$(git -C "$SRC" rev-parse HEAD)" == "$REV" && -z "$(git -C "$SRC" status --porcelain)" ]] || { echo 'mGBA checkout mismatch or modified' >&2; exit 1; }
OUT="$ROOT/build/mgba-host-$REV"
cmake -S "$SRC" -B "$OUT" -DCMAKE_BUILD_TYPE=Release -DBUILD_LIBRETRO=ON -DSKIP_LIBRARY=ON -DLIBMGBA_ONLY=OFF -DDISABLE_DEPS=ON -DBUILD_QT=OFF -DBUILD_SDL=OFF -DBUILD_GL=OFF -DBUILD_GLES2=OFF -DBUILD_GLES3=OFF -DUSE_DEBUGGERS=OFF -DENABLE_SCRIPTING=OFF -DM_CORE_GBA=ON -DM_CORE_GB=OFF
cmake --build "$OUT" --target mgba_libretro --parallel 2
CORE="$(find "$OUT" -type f -name mgba_libretro.so -print -quit)"
[[ -n "$CORE" && -s "$CORE" ]]
bash "$ROOT/scripts/build-homebrew.sh"
cmake -S "$ROOT/native" -B "$ROOT/build/host" -DCMAKE_BUILD_TYPE=Release
cmake --build "$ROOT/build/host" --target real_core_test --parallel 2
SAVE="$(mktemp -d "$ROOT/build/mgba-real-save.XXXXXX")"
trap 'rm -rf "$SAVE"' EXIT
"$ROOT/build/host/real_core_test" "$CORE" "$ROOT/build/homebrew/color_probe.gba" "$SAVE"
