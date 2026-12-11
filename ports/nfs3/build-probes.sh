#!/usr/bin/env bash
# Build public NFS3 service/graphics/audio probes and validate the upstream input.h adapter; no game assets.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
SRC="${1:?Pass pinned NFS3 checkout}"
OUT="${2:-$ROOT/build/nfs3-probes}"
REV=d6216f7537b73c4f757730504f47842c2e1920f3
[[ "$(git -C "$SRC" rev-parse HEAD)" == "$REV" && -z "$(git -C "$SRC" status --porcelain)" ]]
mkdir -p "$OUT"; OUT="$(cd "$OUT" && pwd)"
export CARGO_TARGET_DIR="$ROOT/runtime/target"
cargo test --locked --manifest-path "$ROOT/runtime/Cargo.toml"
cargo build --locked --release --manifest-path "$ROOT/runtime/Cargo.toml"
RUST_HOST="$CARGO_TARGET_DIR/release/libregenesis_runtime.a"
RUST_HOST_LINK=("$RUST_HOST" -ldl -pthread -lm -lrt -lutil -lz)
CFLAGS=(-O2 -std=gnu11 -ffp-contract=off -fno-fast-math -frounding-math)
X87=("$SRC/tools/tests/x87_round_test.c" "$SRC/src/x86/x86.c" "-I$SRC/src/x86" -lm)
PLAT=("$ROOT/ports/nfs3/plat_android.c" "$ROOT/ports/nfs3/platform_probe.c" "-I$SRC/src/runtime" -pthread)
cc "${CFLAGS[@]}" "${X87[@]}" -o "$OUT/x87-host"
cc "${CFLAGS[@]}" -Wall -Wextra -Werror "${PLAT[@]}" -o "$OUT/platform-host"
INPUT=("$ROOT/ports/nfs3/input_android.c" "$ROOT/ports/nfs3/input_adapter_probe.c" "-I$SRC/src/runtime")
cc "${CFLAGS[@]}" -Wall -Wextra -Werror "${INPUT[@]}" "${RUST_HOST_LINK[@]}" -o "$OUT/input-adapter-host"
GLES=("$ROOT/ports/nfs3/gles_draw.c" "$ROOT/ports/nfs3/gles_probe.c" "$ROOT/ports/nfs3/gles_texture.c" "$ROOT/ports/nfs3/gles_target.c" "$ROOT/ports/nfs3/queue_probe.c" "$ROOT/ports/nfs3/gfx_backend.c" "$ROOT/ports/nfs3/backend_probe.c" -pthread "-I$SRC/src/thrash")
cc "${CFLAGS[@]}" -Wall -Wextra -Werror "${GLES[@]}" "${RUST_HOST_LINK[@]}" -lEGL -lGLESv2 -lm -o "$OUT/gles-host"
EGL_PLATFORM=surfaceless LIBGL_ALWAYS_SOFTWARE=1 timeout 60 "$OUT/gles-host" | tee "$OUT/gles-host.log"
cc "${CFLAGS[@]}" -Wall -Wextra -Werror "$ROOT/ports/nfs3/pcm_probe.c" "${RUST_HOST_LINK[@]}" -o "$OUT/pcm-host"
timeout 30 "$OUT/pcm-host" | tee "$OUT/pcm-host.log"
AUDIO_MODULE_HOST=("$SRC/src/sound/eacsnd.c" "$ROOT/ports/nfs3/audio_module_probe.c" "$ROOT/ports/nfs3/audio_host_mock.c" "-I$SRC/src/runtime" "-I$SRC/src/x86")
cc "${CFLAGS[@]}" -Wall -Wextra -Werror -DAUDIO_MODULE_HOST_MOCK "${AUDIO_MODULE_HOST[@]}" "${RUST_HOST_LINK[@]}" -o "$OUT/audio-module-host"
timeout 30 "$OUT/audio-module-host" | tee "$OUT/audio-module-host.log"
timeout 180 "$OUT/x87-host" | tee "$OUT/x87-host.log"
timeout 30 "$OUT/platform-host" "$OUT" | tee "$OUT/platform-host.log"
timeout 30 "$OUT/input-adapter-host" | tee "$OUT/input-adapter-host.log"
SDK="${ANDROID_SDK_ROOT:-${ANDROID_HOME:-}}"
[[ -n "$SDK" ]]
BIN="$SDK/ndk/28.1.13356709/toolchains/llvm/prebuilt/linux-x86_64/bin"
CC="$BIN/aarch64-linux-android26-clang"
[[ -x "$CC" ]]
export CARGO_TARGET_AARCH64_LINUX_ANDROID_LINKER="$CC"
rustup target add aarch64-linux-android
cargo build --locked --release --lib --target aarch64-linux-android --manifest-path "$ROOT/runtime/Cargo.toml"
RUST_ANDROID="$CARGO_TARGET_DIR/aarch64-linux-android/release/libregenesis_runtime.a"
ARM=(-fPIE -pie -Wl,-z,max-page-size=16384)
bash "$ROOT/scripts/test-asset-reader.sh" "$OUT" | tee "$OUT/asset-reader-host.log"
# Compile the actual upstream kernel replacement with the experimental RGPK hook.
python3 "$ROOT/ports/nfs3/prepare_asset_kernel.py" "$SRC" "$OUT/win_kernel_asset.c"
KERNEL_INC=("-I$SRC/src/runtime" "-I$SRC/src/x86" "-I$ROOT/runtime/include")
cc "${CFLAGS[@]}" "${KERNEL_INC[@]}" -c "$OUT/win_kernel_asset.c" -o "$OUT/win_kernel_asset-host.o"
"$CC" "${CFLAGS[@]}" "${KERNEL_INC[@]}" -c "$OUT/win_kernel_asset.c" -o "$OUT/win_kernel_asset-android.o"
echo 'Pinned upstream Win32 file API overlay: host and ARM64 compiled; not linked into game.'
bash "$ROOT/ports/nfs3/build-runtime-link.sh" "$SRC" "$OUT"
"$CC" "${CFLAGS[@]}" "${ARM[@]}" "${X87[@]}" -o "$OUT/x87-android"
"$CC" "${CFLAGS[@]}" "${ARM[@]}" -Wall -Wextra -Werror "${PLAT[@]}" -o "$OUT/platform-android"
"$CC" "${CFLAGS[@]}" "${ARM[@]}" -Wall -Wextra -Werror "${GLES[@]}" "$RUST_ANDROID" -lz -ldl -llog -lEGL -lGLESv3 -landroid -lm -o "$OUT/gles-android"
"$CC" "${CFLAGS[@]}" "${ARM[@]}" -Wall -Wextra -Werror "${INPUT[@]}" "$RUST_ANDROID" -lz -ldl -llog -lm -pthread -o "$OUT/input-adapter-android"
"$CC" "${CFLAGS[@]}" "${ARM[@]}" -Wall -Wextra -Werror "$ROOT/ports/nfs3/audio_android.c" "$ROOT/ports/nfs3/audio_probe.c" "-I$SRC/src/runtime" "$RUST_ANDROID" -lz -ldl -llog -laaudio -pthread -lm -o "$OUT/audio-android"
"$CC" "${CFLAGS[@]}" "${ARM[@]}" -Wall -Wextra -Werror "$SRC/src/sound/eacsnd.c" "$ROOT/ports/nfs3/audio_module_probe.c" "$ROOT/ports/nfs3/audio_android.c" "-I$SRC/src/runtime" "-I$SRC/src/x86" "$RUST_ANDROID" -lz -ldl -llog -laaudio -landroid -pthread -lm -o "$OUT/audio-module-android"
for f in "$OUT/x87-android" "$OUT/platform-android" "$OUT/gles-android" "$OUT/audio-android" "$OUT/audio-module-android" "$OUT/input-adapter-android" "$OUT/asset-reader-android" "$OUT/asset-stdio-android"; do
    "$BIN/llvm-readelf" -h "$f" | grep -E 'Machine:.*AArch64'
done
cp "$SRC/LICENSE" "$OUT/NFS3-LICENSE"
printf '%s\n' "$REV" > "$OUT/NFS3-revision.txt"
(cd "$OUT"; sha256sum x87-android platform-android gles-android audio-android audio-module-android input-adapter-android asset-reader-android asset-stdio-android runtime-link-android raw.bin fixture.rgpack bad.rgpack > SHA256SUMS)
echo 'Android probes compiled, not executed. The upstream eacsnd module is linked to AAudio; no lifted game code or playable NFS3 binary is produced.'
