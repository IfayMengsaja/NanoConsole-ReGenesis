#!/usr/bin/env python3
"""Fail-closed structure and ELF checks; does not replace apksigner/zipalign or device tests."""
import argparse
import struct
import sys
import zipfile
from pathlib import PurePosixPath

PAGE = 16384
REQUIRED = {'AndroidManifest.xml', 'classes.dex', 'lib/arm64-v8a/libregenesis.so', 'lib/arm64-v8a/libdiagnostic_core.so'}

def check_elf(stream, size):
    header = stream.read(64)
    if len(header) != 64 or header[:7] != b'\x7fELF\x02\x01\x01':
        raise ValueError('Expected ELF64 little endian')
    etype, machine, version, _, phoff, _, _, ehsize, phsize, phnum, *_ = struct.unpack_from('<HHIQQQIHHHHHH', header, 16)
    if (etype, machine, version, ehsize, phsize) != (3, 183, 1, 64, 56):
        raise ValueError('Expected AArch64 ET_DYN with valid headers')
    if not 0 < phnum <= 1024 or phoff < 64 or phoff + phnum * phsize > size:
        raise ValueError('Invalid program header table')
    stream.seek(phoff)
    loads = 0
    for _ in range(phnum):
        kind, flags, offset, vaddr, _, filesz, memsz, align = struct.unpack('<IIQQQQQQ', stream.read(phsize))
        if kind != 1:
            continue
        loads += 1
        if align < PAGE or align & (align - 1) or offset % align != vaddr % align:
            raise ValueError('PT_LOAD alignment/congruence invalid for 16 KiB')
        if filesz > memsz or offset + filesz > size:
            raise ValueError('PT_LOAD exceeds file or memory extent')
    if not loads:
        raise ValueError('No loadable ELF segments')

def verify(apk, require_mgba=False, require_prboom=False):
    required = REQUIRED | ({'lib/arm64-v8a/libmgba_libretro.so'} if require_mgba else set())
    if require_prboom: required.add('lib/arm64-v8a/libprboom_libretro.so')
    with zipfile.ZipFile(apk) as z:
        names = z.namelist()
        if len(names) != len(set(names)):
            raise ValueError('Duplicate ZIP member')
        if required - set(names):
            raise ValueError(f'Missing APK members: {required - set(names)}')
        for entry in z.infolist():
            name = entry.filename
            p = PurePosixPath(name)
            if p.is_absolute() or '..' in p.parts or '\\' in name:
                raise ValueError('Unsafe ZIP path')
            if entry.flag_bits & 1:
                raise ValueError('Encrypted APK member')
            if name in required and entry.file_size == 0:
                raise ValueError(f'Empty member: {name}')
            if not name.startswith('lib/') or not name.endswith('.so'):
                continue
            if len(p.parts) != 3 or p.parts[1] != 'arm64-v8a':
                raise ValueError(f'Unexpected ABI/path: {name}')
            with z.open(entry) as stream:
                check_elf(stream, entry.file_size)
            print(f'OK: {name}')
        if z.testzip():
            raise ValueError('CRC failure')

if __name__ == '__main__':
    try:
        parser = argparse.ArgumentParser()
        parser.add_argument("apk")
        parser.add_argument("--require-mgba", action="store_true")
        parser.add_argument("--require-prboom", action="store_true")
        args = parser.parse_args()
        verify(args.apk, args.require_mgba, args.require_prboom)
    except (IndexError, OSError, ValueError, zipfile.BadZipFile, struct.error) as e:
        raise SystemExit(f'APK verification failed: {e}')
    print('APK structure OK; not a device/gameplay test')
