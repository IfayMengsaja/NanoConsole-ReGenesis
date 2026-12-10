#!/usr/bin/env bash
# Build optional core from a reviewed local source checkout. No automatic binaries/downloads.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SRC="${1:?Usage: build-mgba.sh /path/to/reviewed/mgba <40-character-commit>}"
REV="${2:?Supply reviewed full commit SHA}"
[[ "$REV" =~ ^[a-f0-9]{40}$ && "$(git -C "$SRC" rev-parse HEAD)" == "$REV" ]] || { echo 'Commit mismatch' >&2; exit 1; }
[[ -z "$(git -C "$SRC" status --porcelain)" ]] || { echo 'Source checkout must be clean' >&2; exit 1; }
SDK="${ANDROID_SDK_ROOT:-${ANDROID_HOME:-}}"; [[ -n "$SDK" ]] || exit 1
NDK="$SDK/ndk/28.1.13356709"
OUT="$ROOT/build/mgba-arm64-$REV"
cmake -S "$SRC" -B "$OUT" -DCMAKE_TOOLCHAIN_FILE="$NDK/build/cmake/android.toolchain.cmake" -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-26 -DCMAKE_BUILD_TYPE=Release -DBUILD_QT=OFF -DBUILD_SDL=OFF -DBUILD_LIBRETRO=ON -DLIBMGBA_ONLY=ON -DSKIP_LIBRARY=ON -DDISABLE_DEPS=ON -DBUILD_LTO=OFF -DM_CORE_GBA=ON -DM_CORE_GB=OFF
cmake --build "$OUT" --target mgba_libretro --parallel 2
CORE="$(find "$OUT" -type f -name mgba_libretro.so -print -quit)"
[[ -n "$CORE" && -s "$CORE" ]]
mkdir -p "$ROOT/cores/arm64-v8a" "$ROOT/build/core-notices"
cp "$CORE" "$ROOT/cores/arm64-v8a/libmgba_libretro.so"
cp "$SRC/LICENSE" "$ROOT/build/core-notices/mgba-LICENSE"
printf '%s\n' "$REV" > "$ROOT/build/core-notices/mgba-revision.txt"
mkdir -p "$ROOT/android/app/src/main/assets/core-notices"
cp "$ROOT/build/core-notices/"* "$ROOT/android/app/src/main/assets/core-notices/"
echo 'Optional core staged. Before redistribution, include license and corresponding source as required by upstream.'
