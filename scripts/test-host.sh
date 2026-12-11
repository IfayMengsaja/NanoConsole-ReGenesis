#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cmake -S "$ROOT/native" -B "$ROOT/build/host" -DCMAKE_BUILD_TYPE=Release
cmake --build "$ROOT/build/host" --parallel 2
ctest --test-dir "$ROOT/build/host" --output-on-failure
python3 -m unittest discover -s "$ROOT/ports/doom" -p 'test_*.py'
python3 "$ROOT/scripts/test-profile-memory.py"
python3 "$ROOT/scripts/test-verify-apk.py"
bash "$ROOT/scripts/test-playback.sh"
if command -v cargo >/dev/null; then cargo test --manifest-path "$ROOT/runtime/Cargo.toml" --locked; bash "$ROOT/scripts/test-asset-reader.sh"; else echo 'Rust tests NOT RUN: cargo missing'; if [[ "${REQUIRE_RUST:-0}" == 1 ]]; then exit 1; fi; fi
