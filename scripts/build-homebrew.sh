#!/usr/bin/env bash
# Build original test cartridge, not a commercial game.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
OUT="${1:-$ROOT/build/homebrew}"
mkdir -p "$OUT"
clang --target=arm-none-eabi -mcpu=arm7tdmi -marm -c "$ROOT/tests/homebrew/color_probe.S" -o "$OUT/color_probe.o"
ld.lld -Ttext=0x08000000 -e _start "$OUT/color_probe.o" -o "$OUT/color_probe.elf"
llvm-objcopy -O binary --only-section=.text "$OUT/color_probe.elf" "$OUT/color_probe.gba"
python3 - "$OUT/color_probe.gba" <<'PY'
from pathlib import Path
import sys
p=Path(sys.argv[1]); b=bytearray(p.read_bytes())
assert b[3]==0xea and b[0xa0:0xac]==b'RG COLORTEST' and b[0xb2]==0x96
assert int.from_bytes(b[:4], 'little')==0xea00002e
b[0xbd]=(-sum(b[0xa0:0xbd])-0x19)&255
# Pad above multiboot size to ensure cartridge detection; no BIOS logo.
assert len(b)< 262144
b.extend(bytes(524288-len(b)))
p.write_bytes(b)
assert (sum(b[0xa0:0xbe])+0x19)&255==0
print(f'Original GBA fixture: {p} ({len(b)} bytes); header OK')
PY
