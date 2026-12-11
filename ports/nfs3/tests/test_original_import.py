import sys, tempfile, unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from original_import import cue_track, manifest, data_root
class Tests(unittest.TestCase):
    def test_cue(self):
        with tempfile.TemporaryDirectory() as d:
            root=Path(d);(root/"disc.bin").write_bytes(b"test")
            p=root/"disc.cue"
            for name,index,ok in [("disc.bin","00:00:00",True),("disc.bin","00:02:00",False),("../disc.bin","00:00:00",False)]:
                p.write_text(f'FILE "{name}" BINARY\n TRACK 01 MODE1/2352\n INDEX 01 {index}\n')
                if ok:self.assertEqual(cue_track(p),(root/"disc.bin","MODE1/2352"))
                else:
                    with self.assertRaises(ValueError):cue_track(p)
    def test_manifest(self):
        with tempfile.TemporaryDirectory() as d:
            root=Path(d);(root/"FEDATA").mkdir();(root/"GAMEDATA").mkdir()
            (root/"FEDATA/car.viv").write_bytes(b"unchanged")
            self.assertEqual(data_root(root),root)
            self.assertEqual(manifest(root)["FEDATA/car.viv"]["bytes"],9)
            (root/"bad").symlink_to(root/"FEDATA")
            with self.assertRaises(ValueError):manifest(root)
if __name__=="__main__":unittest.main()
