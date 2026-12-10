#!/usr/bin/env bash
# Requires a connected ARM64 Android device with USB debugging; no uninstall/clear.
set -euo pipefail
APP="${1:?Usage: bash test-device.sh MAIN.apk TEST.apk [report.txt]}"
TEST="${2:?Specify matching test APK from the same CI run}"
REPORT="${3:-device-probe-report.txt}"
[[ -f "$APP" && -f "$TEST" ]]
[[ "$(adb get-state)" == device ]]
ABI="$(adb shell getprop ro.product.cpu.abilist | tr -d '\r')"
[[ ",$ABI," == *,arm64-v8a,* ]] || { echo 'ARM64 Android userspace required' >&2; exit 1; }
[[ ! -e "$REPORT" ]] || { echo 'Choose a new report path' >&2; exit 1; }
adb install -r "$APP"
adb install -r "$TEST"
{
  echo "Android: $(adb shell getprop ro.build.version.release | tr -d '\r')"
  echo "ABI: $ABI"
  adb shell cat /proc/meminfo | grep -E '^(MemTotal|MemAvailable):'
  adb shell am instrument -w -r org.regenesis.console.test/org.regenesis.console.DeviceProbe
} | tee "$REPORT"
grep -q 'RG_DEVICE_PROBE_PASS' "$REPORT"
grep -Eq '^INSTRUMENTATION_CODE: -1[[:space:]]*$' "$REPORT"
if grep -q 'RG_DEVICE_PROBE_FAIL' "$REPORT"; then exit 1; fi
echo 'Device probe passed. This is not a real-time performance benchmark.'
