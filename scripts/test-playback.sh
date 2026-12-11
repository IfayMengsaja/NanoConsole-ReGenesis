#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="$(mktemp -d)"; trap 'rm -rf "$OUT"' EXIT
SRC="$ROOT/android/app/src/main/java/org/regenesis/console"
javac --release 17 -d "$OUT" "$SRC/PlaybackClock.java" "$SRC/AudioPump.java" "$ROOT/tests/java/org/regenesis/console/PlaybackTest.java"
java -cp "$OUT" org.regenesis.console.PlaybackTest

javac --release 17 -d "$OUT" "$SRC/WadPreflight.java" "$ROOT/tests/java/org/regenesis/console/WadPreflightTest.java"
java -cp "$OUT" org.regenesis.console.WadPreflightTest
