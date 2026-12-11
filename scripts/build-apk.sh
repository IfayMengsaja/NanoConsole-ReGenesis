#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SDK="${ANDROID_SDK_ROOT:-${ANDROID_HOME:-}}"
[[ -n "$SDK" ]] || { echo 'Set ANDROID_SDK_ROOT to your Android SDK' >&2; exit 1; }
export ANDROID_HOME="$SDK" ANDROID_SDK_ROOT="$SDK"
NDK="$SDK/ndk/28.1.13356709"
case "$(uname -s)-$(uname -m)" in Linux-x86_64) HOST=linux-x86_64;; Darwin-*) HOST=darwin-x86_64;; *) echo 'Use Linux x86_64 (WSL2 on Windows) or macOS with compatible NDK' >&2; exit 1;; esac
BIN="$NDK/toolchains/llvm/prebuilt/$HOST/bin"
for p in cargo rustup gradle java python3; do command -v "$p" >/dev/null || { echo "Missing $p" >&2; exit 1; }; done
[[ -x "$BIN/aarch64-linux-android26-clang" ]] || { echo "Install NDK 28.1.13356709" >&2; exit 1; }
[[ -d "$SDK/platforms/android-35" && -d "$SDK/cmake/3.22.1" ]] || { echo 'Install platform android-35 and CMake 3.22.1' >&2; exit 1; }
bash "$ROOT/scripts/check-toolchain.sh"
export CARGO_TARGET_AARCH64_LINUX_ANDROID_LINKER="$BIN/aarch64-linux-android26-clang"
export CARGO_TARGET_DIR="$ROOT/runtime/target"
rustup target add aarch64-linux-android
cargo build --manifest-path "$ROOT/runtime/Cargo.toml" --locked --release --lib --target aarch64-linux-android
# Local testing APK signed by Android debug key. No commercial assets included.
gradle -p "$ROOT/android" --no-daemon assembleDebug
APK="$ROOT/android/app/build/outputs/apk/debug/app-debug.apk"
[[ -s "$APK" ]] || { echo 'APK not found' >&2; exit 1; }
# Publish only after all checks; failed builds must not replace a verified artifact.
mkdir -p "$ROOT/dist"
STAGE=$(mktemp -d "$ROOT/dist/.verify.XXXXXX")
trap 'rm -rf "$STAGE"' EXIT
NAME=NanoConsole-ReGenesis-alpha-arm64.apk
cp "$APK" "$STAGE/$NAME"
"$SDK/build-tools/35.0.0/zipalign" -c -P 16 -v 4 "$STAGE/$NAME"
"$SDK/build-tools/35.0.0/apksigner" verify --verbose "$STAGE/$NAME"
VERIFY_ARGS=()
if [[ "${REQUIRE_MGBA:-0}" == 1 ]]; then VERIFY_ARGS+=(--require-mgba); fi
if [[ "${REQUIRE_PRBOOM:-0}" == 1 ]]; then VERIFY_ARGS+=(--require-prboom); fi
python3 "$ROOT/scripts/verify-apk.py" "$STAGE/$NAME" "${VERIFY_ARGS[@]}"
(cd "$STAGE"; if command -v sha256sum >/dev/null; then sha256sum "$NAME" > SHA256SUMS; else shasum -a 256 "$NAME" > SHA256SUMS; fi)
mv "$STAGE/$NAME" "$ROOT/dist/$NAME"
mv "$STAGE/SHA256SUMS" "$ROOT/dist/SHA256SUMS"
echo "APK: $ROOT/dist/$NAME"
