import importlib.util
import io
import pathlib
import struct
import tempfile
import unittest
import warnings
import zipfile
spec = importlib.util.spec_from_file_location('verify_apk', pathlib.Path(__file__).with_name('verify-apk.py'))
v = importlib.util.module_from_spec(spec); spec.loader.exec_module(v)

def elf(machine=183, align=16384, offset=0, vaddr=0, filesz=120, memsz=120, etype=3):
    h = b'\x7fELF\x02\x01\x01' + bytes(9) + struct.pack('<HHIQQQIHHHHHH', etype,machine,1,0,64,0,0,64,56,1,0,0,0)
    return h + struct.pack('<IIQQQQQQ',1,5,offset,vaddr,0,filesz,memsz,align)

class Tests(unittest.TestCase):
    def test_valid_elf(self): v.check_elf(io.BytesIO(elf()),120)
    def test_wrong_arch(self):
        with self.assertRaises(ValueError): v.check_elf(io.BytesIO(elf(machine=62)),120)
    def test_wrong_type(self):
        with self.assertRaises(ValueError): v.check_elf(io.BytesIO(elf(etype=2)),120)
    def test_small_alignment(self):
        with self.assertRaises(ValueError): v.check_elf(io.BytesIO(elf(align=4096)),120)
    def test_bad_congruence(self):
        with self.assertRaises(ValueError): v.check_elf(io.BytesIO(elf(vaddr=4096)),120)
    def test_segment_bounds(self):
        with self.assertRaises(ValueError): v.check_elf(io.BytesIO(elf(filesz=121,memsz=121)),120)
    def test_truncated(self):
        with self.assertRaises(ValueError): v.check_elf(io.BytesIO(elf()[:63]),63)
    def apk(self, extras=(), missing=None, require_mgba=False, require_prboom=False):
        with tempfile.TemporaryDirectory() as tmp:
            p=pathlib.Path(tmp)/'fixture.zip'
            with zipfile.ZipFile(p,'w') as z:
                for name in v.REQUIRED:
                    if name != missing: z.writestr(name,elf() if name.endswith('.so') else b'fixture')
                for name, value in extras: z.writestr(name,value)
            v.verify(p, require_mgba, require_prboom)
    def test_zip_valid(self): self.apk()
    def test_mgba_required_missing(self):
        with self.assertRaises(ValueError): self.apk(require_mgba=True)
    def test_mgba_required_present(self):
        self.apk([('lib/arm64-v8a/libmgba_libretro.so',elf())],require_mgba=True)
    def test_prboom_required_missing(self):
        with self.assertRaises(ValueError): self.apk(require_prboom=True)
    def test_prboom_required_present(self):
        self.apk([('lib/arm64-v8a/libprboom_libretro.so',elf())],require_prboom=True)
    def test_missing(self):
        with self.assertRaises(ValueError): self.apk(missing='classes.dex')
    def test_duplicate(self):
        with warnings.catch_warnings():
            warnings.simplefilter('ignore')
            with self.assertRaises(ValueError): self.apk([('classes.dex',b'duplicate')])
    def test_other_abi(self):
        with self.assertRaises(ValueError): self.apk([('lib/x86_64/libx.so',elf())])
    def test_unsafe_path(self):
        with self.assertRaises(ValueError): self.apk([('../outside',b'x')])
if __name__=='__main__': unittest.main()
