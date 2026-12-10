#!/usr/bin/env bash
# Build the separate instrumentation APK using the same debug signing key as the app.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SDK="${ANDROID_SDK_ROOT:-${ANDROID_HOME:-}}"
[[ -n "$SDK" && -s "$ROOT/dist/NanoConsole-ReGenesis-alpha-arm64.apk" ]]
bash "$ROOT/scripts/build-homebrew.sh"
mkdir -p "$ROOT/build/device-test-assets"
cp "$ROOT/build/homebrew/color_probe.gba" "$ROOT/build/device-test-assets/"
gradle -p "$ROOT/android" --no-daemon assembleDebugAndroidTest
TEST="$ROOT/android/app/build/outputs/apk/androidTest/debug/app-debug-androidTest.apk"
[[ -s "$TEST" ]]
SIGN="$SDK/build-tools/35.0.0/apksigner"
"$SIGN" verify --verbose "$TEST"
appcert=$("$SIGN" verify --print-certs "$ROOT/dist/NanoConsole-ReGenesis-alpha-arm64.apk" | grep 'certificate SHA-256 digest:')
testcert=$("$SIGN" verify --print-certs "$TEST" | grep 'certificate SHA-256 digest:')
[[ -n "$appcert" && "$appcert" == "$testcert" ]] || { echo 'Test APK signer mismatch' >&2; exit 1; }
OUT="$ROOT/build/device-test-dist"
mkdir -p "$OUT"
cp "$TEST" "$OUT/NanoConsole-ReGenesis-device-test.apk"
cp "$ROOT/build/homebrew/color_probe.gba" "$OUT/"
cp "$ROOT/scripts/test-device.sh" "$OUT/"
(cd "$OUT"; sha256sum NanoConsole-ReGenesis-device-test.apk color_probe.gba > SHA256SUMS)
echo 'Device-test APK compiled and signed; actual Android execution is pending.'
