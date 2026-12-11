#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT
export CARGO_TARGET_DIR="$ROOT/runtime/target"
cargo build --locked --release --manifest-path "$ROOT/runtime/Cargo.toml" --lib --bin rg-pack
RG_PACK_TEST_BIN="$CARGO_TARGET_DIR/release/rg-pack" python3 -m unittest discover -s "$ROOT/ports/nfs3/tests" -p 'test_preserve_assets.py' -v
python3 - "$WORK/raw.bin" <<'PY'
import random, sys
r = random.Random(0)
with open(sys.argv[1], "wb") as f:
    f.write(b"A" * 262144)
    f.write(r.randbytes(262144))
    f.write(b"BC" * 131072)
    f.write(b"X" * 37)
PY
"$CARGO_TARGET_DIR/release/rg-pack" pack "$WORK/raw.bin" "$WORK/fixture.rgpack"
"$CARGO_TARGET_DIR/release/rg-pack" verify "$WORK/fixture.rgpack" "$WORK/raw.bin"
"$CARGO_TARGET_DIR/release/rg-pack" unpack "$WORK/fixture.rgpack" "$WORK/restored.bin"
cmp "$WORK/raw.bin" "$WORK/restored.bin"
python3 - "$WORK/fixture.rgpack" "$WORK/bad.rgpack" "$WORK/raw.bin" <<'PY'
import pathlib,sys
p=pathlib.Path(sys.argv[1])
b=bytearray(p.read_bytes()); b[28] ^= 1
pathlib.Path(sys.argv[2]).write_bytes(b)
raw=pathlib.Path(sys.argv[3]).stat().st_size
print(f"Synthetic fixture: {raw} original bytes, {len(b)} packed bytes; not a commercial game benchmark")
PY
cc -std=c11 -O2 -Wall -Wextra -Werror -I"$ROOT/runtime/include" \
 "$ROOT/runtime/tests/asset_reader_probe.c" "$CARGO_TARGET_DIR/release/libregenesis_runtime.a" \
 -lz -ldl -pthread -lm -lrt -lutil -o "$WORK/probe"
"$WORK/probe" "$WORK/raw.bin" "$WORK/fixture.rgpack" "$WORK/bad.rgpack"
cc -std=c11 -O2 -Wall -Wextra -Werror -I"$ROOT/runtime/include" \
 "$ROOT/runtime/asset_stdio.c" "$ROOT/runtime/tests/asset_stdio_probe.c" \
 "$CARGO_TARGET_DIR/release/libregenesis_runtime.a" -lz -ldl -pthread -lm -lrt -lutil -o "$WORK/stdio-probe"
# Packed directory: CLI round trip, directory override through the stdio bridge, then a damaged source must fail.
mkdir -p "$WORK/tree/Data/Cars"
cp "$WORK/raw.bin" "$WORK/tree/Data/Cars/Car.BIN"
printf 'config' > "$WORK/tree/CONFIG.TXT"
"$CARGO_TARGET_DIR/release/rg-pack" pack-dir "$WORK/tree" "$WORK/tree.rgv"
"$CARGO_TARGET_DIR/release/rg-pack" verify-dir "$WORK/tree.rgv" "$WORK/tree"
printf 'z' > "$WORK/tree/LATE.TXT"
"$WORK/stdio-probe" "$WORK/raw.bin" "$WORK/fixture.rgpack" "$WORK/bad.rgpack" "$WORK/tree" "$WORK/tree.rgv" "Data/Cars/Car.BIN"
rm "$WORK/tree/LATE.TXT"
printf 'x' >> "$WORK/tree/CONFIG.TXT"
if "$CARGO_TARGET_DIR/release/rg-pack" verify-dir "$WORK/tree.rgv" "$WORK/tree"; then echo "verify-dir accepted a changed file" >&2; exit 1; fi
# Optional Android cross-link only, no physical-device execution.
if [[ $# == 1 ]]; then
    SDK="${ANDROID_SDK_ROOT:-${ANDROID_HOME:-}}"
    CC="$SDK/ndk/28.1.13356709/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android26-clang"
    [[ -x "$CC" ]]
    "$CC" -std=c11 -O2 -Wall -Wextra -Werror -I"$ROOT/runtime/include" -fPIE -pie -Wl,-z,max-page-size=16384 \
       "$ROOT/runtime/tests/asset_reader_probe.c" "$CARGO_TARGET_DIR/aarch64-linux-android/release/libregenesis_runtime.a" \
       -lz -ldl -llog -lm -pthread -o "$1/asset-reader-android"
    "$CC" -std=c11 -O2 -Wall -Wextra -Werror -I"$ROOT/runtime/include" -fPIE -pie -Wl,-z,max-page-size=16384 \
       "$ROOT/runtime/asset_stdio.c" "$ROOT/runtime/tests/asset_stdio_probe.c" \
       "$CARGO_TARGET_DIR/aarch64-linux-android/release/libregenesis_runtime.a" \
       -lz -ldl -llog -lm -pthread -o "$1/asset-stdio-android"
    cp "$WORK/raw.bin" "$WORK/fixture.rgpack" "$WORK/bad.rgpack" "$1/"
fi
