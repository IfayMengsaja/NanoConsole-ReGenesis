#!/usr/bin/env bash
# Capture local diagnostics from the separately installed upstream port, not an FPS benchmark.
set -euo pipefail
command -v adb >/dev/null || { echo 'Install Android platform-tools' >&2; exit 1; }
PKG=com.luisxl.gowcollection
OUT="${1:-gow-device-snapshot-$(date +%Y%m%d-%H%M%S).txt}"
adb get-state >/dev/null
adb shell pm path "$PKG" | grep -q '^package:' || { echo 'Upstream port not installed' >&2; exit 1; }
# No serial number, account data, or game files requested. Review output before publishing.
(set -o noclobber; {
  echo 'ReGenesis device snapshot (not a benchmark)'; date -u
  adb shell getprop ro.product.model
  adb shell getprop ro.build.version.sdk
  adb shell getprop ro.product.cpu.abilist
  adb shell cat /proc/meminfo | head -n 5
  adb shell dumpsys meminfo "$PKG"
  adb shell dumpsys meminfo "$PKG:jogo"
  adb shell dumpsys thermalservice
} > "$OUT")
echo "Saved $OUT. Capture during gameplay; use Perfetto for presentation intervals and report CPU/GPU timing separately."
