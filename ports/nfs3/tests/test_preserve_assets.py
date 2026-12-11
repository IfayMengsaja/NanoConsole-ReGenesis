import os,random,sys,tempfile,unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from preserve_assets import process,scan,hashfile
class Tests(unittest.TestCase):
    @unittest.skipUnless(os.getenv("RG_PACK_TEST_BIN"),"Rust packer required")
    def test_roundtrip(self):
        with tempfile.TemporaryDirectory() as d:
            root=Path(d);src=root/"src";src.mkdir();(src/"empty").mkdir()
            (src/"car.viv").write_bytes(b"abc"*200000)
            (src/"track.frd").write_bytes(random.Random(42).randbytes(65536))
            (src/"empty.bin").touch()
            before={n:hashfile(src/n) for n in scan(src)[1]}
            rg=os.environ["RG_PACK_TEST_BIN"];bundle=root/"pack";out=root/"restored"
            process("pack",src,bundle,rg);process("restore",bundle,out,rg)
            self.assertEqual(scan(src),scan(out));self.assertEqual(before,{n:hashfile(out/n) for n in scan(out)[1]})
            self.assertEqual(before,{n:hashfile(src/n) for n in scan(src)[1]})
            obj=next((bundle/"objects").iterdir());obj.write_bytes(b"corrupt")
            with self.assertRaises(ValueError):process("restore",bundle,root/"bad",rg)
            self.assertFalse((root/"bad").exists())
if __name__=="__main__":unittest.main()
