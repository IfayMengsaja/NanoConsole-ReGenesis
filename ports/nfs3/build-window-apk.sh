#!/usr/bin/env bash
set -euo pipefail
PORT="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$PORT/../.." && pwd)"
SRC="$(cd "${1:?Pinned NFS3 checkout}" && pwd)"
[[ "$(git -C "$SRC" rev-parse HEAD)" == d6216f7537b73c4f757730504f47842c2e1920f3 && -z "$(git -C "$SRC" status --porcelain)" ]]
SDK="${ANDROID_SDK_ROOT:-${ANDROID_HOME:-}}"
[[ -n "$SDK" ]]
export CARGO_TARGET_DIR="$ROOT/runtime/target"
export CARGO_TARGET_AARCH64_LINUX_ANDROID_LINKER="$SDK/ndk/28.1.13356709/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android26-clang"
rustup target add aarch64-linux-android
cargo build --locked --release --lib --target aarch64-linux-android --manifest-path "$ROOT/runtime/Cargo.toml"
RUST_LIB="$CARGO_TARGET_DIR/aarch64-linux-android/release/libregenesis_runtime.a"
mkdir -p "$PORT/android/app/build/generated/probe-notices"
cp "$SRC/LICENSE" "$PORT/android/app/build/generated/probe-notices/NFS3-LICENSE"
gradle -p "$PORT/android" --no-daemon -Pnfs3Source="$SRC" -PrustLib="$RUST_LIB" assembleDebug
APK="$PORT/android/app/build/outputs/apk/debug/app-debug.apk"
[[ -s "$APK" ]]
"$SDK/build-tools/35.0.0/zipalign" -c -P 16 -v 4 "$APK"
"$SDK/build-tools/35.0.0/apksigner" verify --verbose "$APK"
python3 - "$APK" <<'PY'
import sys,zipfile
with zipfile.ZipFile(sys.argv[1]) as z:
    assert z.testzip() is None
    assert 'lib/arm64-v8a/libnfs3window.so' in z.namelist()
    assert all(x.startswith('lib/arm64-v8a/') for x in z.namelist() if x.startswith('lib/') and x.endswith('.so'))
    assert 'assets/NFS3-LICENSE' in z.namelist()
PY
OUT="$ROOT/build/nfs3-window-dist"
mkdir -p "$OUT"
cp "$APK" "$OUT/ReGenesis-NFS3-GPU-Probe.apk"
cp "$SRC/LICENSE" "$OUT/NFS3-LICENSE"
(cd "$OUT"; sha256sum ReGenesis-NFS3-GPU-Probe.apk > SHA256SUMS)
echo 'Window probe APK built and verified; physical execution not yet tested.'
