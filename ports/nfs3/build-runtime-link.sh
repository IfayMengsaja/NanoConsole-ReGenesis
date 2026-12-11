#!/usr/bin/env bash
# Compile and link the actual public upstream runtime, no generated/lifted game.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
SRC="$(realpath "${1:?pinned upstream}")"
OUT="$(realpath "${2:?probe output}")"
REV=d6216f7537b73c4f757730504f47842c2e1920f3
[[ "$(git -C "$SRC" rev-parse HEAD)" == "$REV" && -z "$(git -C "$SRC" status --porcelain)" ]]
PORT="$ROOT/ports/nfs3"
RUST="$ROOT/runtime/target"
SDK="${ANDROID_SDK_ROOT:-${ANDROID_HOME:-}}"
CC="$SDK/ndk/28.1.13356709/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android26-clang"
COMMON=(-DRG_NFS3_FULL_RUNTIME -O2 -std=gnu11 -ffp-contract=off -fno-fast-math -frounding-math -fno-strict-aliasing -I"$SRC/src/x86" -I"$SRC/src/runtime" -I"$SRC/src/thrash" -I"$SRC/src/platform" -I"$SRC/src/online" -I"$ROOT/runtime/include")
SOURCES=("$PORT/runtime_link_probe.c" "$PORT/probe_missing_lifted.c" "$PORT/net_offline.c" "$SRC/src/x86/x86.c"
 "$SRC/src/runtime/core.c" "$SRC/src/runtime/galloc.c" "$SRC/src/runtime/sched.c"
 "$OUT/win_kernel_asset.c" "$SRC/src/runtime/win_misc.c" "$SRC/src/runtime/win_sock.c"
 "$SRC/src/runtime/win_user.c" "$SRC/src/runtime/win_module.c" "$SRC/src/runtime/dinput.c"
 "$SRC/src/runtime/native.c" "$SRC/src/runtime/autopilot.c" "$SRC/src/thrash/thrash.c"
 "$SRC/src/sound/eacsnd.c" "$PORT/plat_android.c" "$PORT/input_android.c"
 "$PORT/gfx_backend.c" "$PORT/gles_draw.c" "$PORT/gles_texture.c" "$PORT/gles_target.c"
 "$ROOT/runtime/asset_stdio.c")
cc "${COMMON[@]}" "${SOURCES[@]}" "$PORT/audio_host_mock.c" "$RUST/release/libregenesis_runtime.a" -ldl -pthread -lm -lrt -lutil -lz -lEGL -lGLESv2 -o "$OUT/runtime-link-host"
timeout 60 "$OUT/runtime-link-host" "$OUT" | tee "$OUT/runtime-link-host.log"
grep -Fq 'NFS3_RUNTIME_LINK_PASS' "$OUT/runtime-link-host.log"
"$CC" "${COMMON[@]}" -fPIE -pie -Wl,-z,max-page-size=16384 "${SOURCES[@]}" "$PORT/audio_android.c" "$RUST/aarch64-linux-android/release/libregenesis_runtime.a" -ldl -pthread -lm -lz -llog -landroid -laaudio -lEGL -lGLESv3 -o "$OUT/runtime-link-android"
"${CC%/*}/llvm-readelf" -h "$OUT/runtime-link-android" | grep -E 'Machine:.*AArch64'
echo 'Public NFS3 runtime linked on host and ARM64; no game entry or lifted code.'
