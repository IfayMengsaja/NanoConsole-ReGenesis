#!/usr/bin/env bash
# Build the public NFS3 x87 test and our Android service adapter; no game input.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
SRC="${1:?Pass pinned NFS3 checkout}"
OUT="${2:-$ROOT/build/nfs3-probes}"
REV=d6216f7537b73c4f757730504f47842c2e1920f3
[[ "$(git -C "$SRC" rev-parse HEAD)" == "$REV" && -z "$(git -C "$SRC" status --porcelain)" ]]
mkdir -p "$OUT"; OUT="$(cd "$OUT" && pwd)"
CFLAGS=(-O2 -std=gnu11 -ffp-contract=off -fno-fast-math -frounding-math)
X87=("$SRC/tools/tests/x87_round_test.c" "$SRC/src/x86/x86.c" "-I$SRC/src/x86" -lm)
PLAT=("$ROOT/ports/nfs3/plat_android.c" "$ROOT/ports/nfs3/platform_probe.c" "-I$SRC/src/runtime" -pthread)
cc "${CFLAGS[@]}" "${X87[@]}" -o "$OUT/x87-host"
cc "${CFLAGS[@]}" -Wall -Wextra -Werror "${PLAT[@]}" -o "$OUT/platform-host"
timeout 180 "$OUT/x87-host" | tee "$OUT/x87-host.log"
timeout 30 "$OUT/platform-host" "$OUT" | tee "$OUT/platform-host.log"
SDK="${ANDROID_SDK_ROOT:-${ANDROID_HOME:-}}"
[[ -n "$SDK" ]]
BIN="$SDK/ndk/28.1.13356709/toolchains/llvm/prebuilt/linux-x86_64/bin"
CC="$BIN/aarch64-linux-android26-clang"
[[ -x "$CC" ]]
ARM=(-fPIE -pie -Wl,-z,max-page-size=16384)
"$CC" "${CFLAGS[@]}" "${ARM[@]}" "${X87[@]}" -o "$OUT/x87-android"
"$CC" "${CFLAGS[@]}" "${ARM[@]}" -Wall -Wextra -Werror "${PLAT[@]}" -o "$OUT/platform-android"
for f in "$OUT/x87-android" "$OUT/platform-android"; do
    "$BIN/llvm-readelf" -h "$f" | grep -E 'Machine:.*AArch64'
done
cp "$SRC/LICENSE" "$OUT/NFS3-LICENSE"
printf '%s\n' "$REV" > "$OUT/NFS3-revision.txt"
(cd "$OUT"; sha256sum x87-android platform-android > SHA256SUMS)
echo 'Android probes compiled, not executed. No playable NFS3 binary produced.'
