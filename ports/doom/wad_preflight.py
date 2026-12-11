#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Bounded structural preflight for a standalone Doom-format IWAD.
Not an engine, malware scanner, or proof of game compatibility.
"""
import argparse
import json
import os
import stat
import struct

MAX_BYTES = 64 * 1024 * 1024
MAX_LUMPS = 131072

def inspect(path):
    fd = os.open(path, os.O_RDONLY | os.O_NONBLOCK)
    with os.fdopen(fd, "rb") as f:
        info = os.fstat(f.fileno())
        size = info.st_size
        if not stat.S_ISREG(info.st_mode) or not 12 <= size <= MAX_BYTES:
            raise ValueError("expected regular IWAD of 12 bytes to 64 MiB")
        head = f.read(12)
        if len(head) != 12:
            raise ValueError("truncated header")
        magic, count, offset = struct.unpack("<4sii", head)
        if magic != b"IWAD":
            raise ValueError("standalone IWAD required; PWAD/ZIP not supported")
        if not 1 <= count <= MAX_LUMPS or not 12 <= offset <= size or count * 16 > size - offset:
            raise ValueError("invalid lump directory")
        f.seek(offset)
        for index in range(count):
            entry = f.read(16)
            if len(entry) != 16:
                raise ValueError("truncated directory")
            pos, length, name = struct.unpack("<ii8s", entry)
            # Empty marker lumps may have a meaningless offset.
            if length < 0 or (length and (pos < 12 or pos > size or length > size - pos)):
                raise ValueError(f"invalid lump extent at index {index}")
        return {"format": "IWAD", "bytes": size, "lumps": count,
                "directory_offset": offset, "structural_preflight": "pass"}

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("iwad")
    args = parser.parse_args()
    try:
        result = inspect(args.iwad)
    except (OSError, ValueError) as exc:
        parser.exit(1, f"Rejected: {exc}\n")
    print(json.dumps(result, sort_keys=True))

if __name__ == "__main__":
    main()
