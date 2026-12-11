#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0-or-later
# Experimental standalone core build. Never packages game data or changes the main APK.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
REV="$(cat "$ROOT/scripts/prboom-revision.txt")"
[[ "$REV" =~ ^[a-f0-9]{40}$ ]]
SDK="${ANDROID_SDK_ROOT:-${ANDROID_HOME:-}}"
[[ -n "$SDK" ]]
NDK="$SDK/ndk/28.1.13356709"
[[ -x "$NDK/ndk-build" ]]
mkdir -p "$ROOT/build"
SRC="${1:-$ROOT/build/prboom-source-$REV}"
if [[ ! -d "$SRC" ]]; then
  git clone https://github.com/libretro/libretro-prboom.git "$SRC"
  git -C "$SRC" checkout --detach "$REV"
fi
SRC="$(cd "$SRC" && pwd)"
[[ "$(git -C "$SRC" rev-parse HEAD)" == "$REV" && -z "$(git -C "$SRC" status --porcelain)" ]]
OUT="$ROOT/build/prboom-probe-$REV"
mkdir -p "$OUT"
"$NDK/ndk-build" -C "$SRC" NDK_PROJECT_PATH="$SRC" APP_BUILD_SCRIPT="$SRC/jni/Android.mk" APP_ABI=arm64-v8a APP_PLATFORM=android-26 APP_OPTIM=release NDK_OUT="$OUT/obj" NDK_LIBS_OUT="$OUT/libs" -j2
CORE="$OUT/libs/arm64-v8a/libretro.so"
[[ -s "$CORE" ]]
READELF="$NDK/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-readelf"
"$READELF" -h "$CORE" | grep -q 'AArch64'
"$READELF" -lW "$CORE" | gawk '$1=="LOAD" {n++; if ($NF !~ /^0x[0-9a-fA-F]+$/ || strtonum($NF)<16384) bad=1} END {exit !(n && !bad)}'
"$READELF" --dyn-syms --wide "$CORE" > "$OUT/symbols.txt"
for sym in retro_api_version retro_init retro_deinit retro_set_environment retro_set_video_refresh retro_set_audio_sample retro_set_audio_sample_batch retro_set_input_poll retro_set_input_state retro_get_system_info retro_get_system_av_info retro_load_game retro_unload_game retro_run retro_get_memory_data retro_get_memory_size; do
  grep -E "[[:space:]]${sym}(@[^[:space:]]*)?$" "$OUT/symbols.txt" | grep -vq ' UND '
done
mkdir -p "$OUT/dist"
cp "$CORE" "$OUT/dist/libprboom_libretro.so"
cp "$SRC/COPYING" "$OUT/dist/prboom-COPYING"
git -C "$SRC" archive --format=tar.gz --prefix=prboom/ "$REV" > "$OUT/dist/prboom-source.tar.gz"
printf '%s\n' "$REV" > "$OUT/dist/prboom-revision.txt"
(cd "$OUT/dist" && sha256sum libprboom_libretro.so prboom-source.tar.gz prboom-COPYING prboom-revision.txt > SHA256SUMS)
echo "Experimental ARM64 core staged in $OUT/dist (not integrated into launcher)."
