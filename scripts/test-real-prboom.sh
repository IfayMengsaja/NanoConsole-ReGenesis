#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0-or-later
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
REV="$(cat "$ROOT/scripts/prboom-revision.txt")"
[[ "$REV" =~ ^[0-9a-f]{40}$ ]]
WAD="$(realpath "${1:?Usage: test-real-prboom.sh /path/to/freedoom2.wad}")"
python3 "$ROOT/ports/doom/wad_preflight.py" "$WAD"
mkdir -p "$ROOT/build"
SRC="$ROOT/build/prboom-host-$REV"
if [[ ! -d "$SRC" ]]; then
  git clone https://github.com/libretro/libretro-prboom.git "$SRC"
  git -C "$SRC" checkout --detach "$REV"
fi
[[ "$(git -C "$SRC" rev-parse HEAD)" == "$REV" && -z "$(git -C "$SRC" status --porcelain)" ]]
CFLAGS="${CFLAGS:-} -g" make -C "$SRC" platform=unix -j2
CORE="$SRC/prboom_libretro.so"
[[ -s "$CORE" ]]
OUT="$ROOT/build/prboom-smoke"
mkdir -p "$OUT"
cmake -S "$ROOT/native" -B "$OUT/host" -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build "$OUT/host" --target prboom_core_test --parallel 2
failed=0
for mode in baseline mapped; do
  SAVE="$(mktemp -d "$OUT/save-$mode.XXXXXX")"
  # Core exit(0) must not be misclassified as success: require final marker.
  # GNU time reports peak RSS for host comparison only.
  if (cd "$SAVE"; timeout 120s /usr/bin/time -v "$OUT/host/prboom_core_test" "$CORE" "$WAD" "$SAVE" "$mode") 2>&1 | tee "$OUT/$mode.log" && grep -Fx "PRBOOM_SMOKE_PASS $mode" "$OUT/$mode.log"; then
    continue
  fi
  failed=1
  if command -v gdb >/dev/null; then
    DEBUG_SAVE="$(mktemp -d "$OUT/debug-$mode.XXXXXX")"
    (cd "$DEBUG_SAVE"; timeout 120s gdb -batch -ex 'set pagination off' -ex run -ex 'thread apply all bt full' --args "$OUT/host/prboom_core_test" "$CORE" "$WAD" "$DEBUG_SAVE" "$mode") > "$OUT/$mode-backtrace.log" 2>&1 || true
    tail -n 120 "$OUT/$mode-backtrace.log"
  fi
done
exit "$failed"
