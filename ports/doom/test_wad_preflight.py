# SPDX-License-Identifier: GPL-2.0-or-later
import os
import struct
import tempfile
import unittest
from pathlib import Path
from wad_preflight import inspect, MAX_BYTES, MAX_LUMPS

def wad(magic=b"IWAD", count=2, offset=16, pos=12, length=4):
    return (struct.pack("<4sii", magic, count, offset) + b"data"
            + struct.pack("<ii8s", pos, length, b"TEST")
            + struct.pack("<ii8s", 0, 0, b"MARKER"))

class PreflightTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.path = Path(self.tmp.name) / "test.wad"
    def tearDown(self):
        self.tmp.cleanup()
    def check(self, data):
        self.path.write_bytes(data)
        return inspect(self.path)
    def test_valid(self):
        self.assertEqual(self.check(wad())["lumps"], 2)
    def test_invalid(self):
        for data in [b"", wad()[:11], wad(b"PWAD"), wad(count=0),
                     wad(count=-1), wad(count=MAX_LUMPS+1),
                     wad(offset=-1), wad(offset=11), wad(offset=48),
                     wad(pos=-1), wad(pos=0), wad(pos=48), wad(length=-1),
                     wad(length=2**31-1), wad()[:-1]]:
            with self.subTest(data=data), self.assertRaises(ValueError):
                self.check(data)
    def test_size_cap(self):
        self.path.write_bytes(wad())
        with self.path.open("r+b") as f:
            f.truncate(MAX_BYTES+1)
        with self.assertRaises(ValueError):
            inspect(self.path)
    def test_nonregular(self):
        with self.assertRaises((ValueError, OSError)):
            inspect(Path(self.tmp.name))
    @unittest.skipUnless(hasattr(os, "mkfifo"), "FIFO requires POSIX")
    def test_fifo(self):
        os.mkfifo(self.path)
        with self.assertRaises(ValueError):
            inspect(self.path)

if __name__ == "__main__":
    unittest.main()
