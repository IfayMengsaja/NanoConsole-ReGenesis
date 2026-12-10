#!/usr/bin/env bash
# Run on a physical device after installing SDK platform-tools and enabling USB debugging.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
PKG=org.regenesis.console
adb get-state
adb install -r "$ROOT/dist/NanoConsole-ReGenesis-alpha-arm64.apk"
adb shell am start -W -n "$PKG/.MainActivity"
adb shell dumpsys meminfo "$PKG"
echo 'Manually tap Tes kontrol; test direction, A (tone), Start, Stop; verify background/resume and airplane mode.'
echo 'Then import a legally obtained GBA ROM only if mGBA is packaged. Check logcat and report the result.'
