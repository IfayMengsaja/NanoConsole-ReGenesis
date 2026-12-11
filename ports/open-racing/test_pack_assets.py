import unittest
import zipfile
from pathlib import PurePosixPath
from pack_assets import safe_path, chosen
class Tests(unittest.TestCase):
    def test_paths(self):
        self.assertEqual(safe_path(zipfile.ZipInfo("Models/car.obj")),PurePosixPath("Models/car.obj"))
        for name in ("../escape","/root","C:/file","a\\b"):
            with self.subTest(name=name),self.assertRaises(ValueError):safe_path(zipfile.ZipInfo(name))
        i=zipfile.ZipInfo("link");i.external_attr=0o120777<<16
        with self.assertRaises(ValueError):safe_path(i)
    def test_selection(self):
        self.assertTrue(chosen(PurePosixPath("Models/car.obj"),"car-kit"))
        self.assertTrue(chosen(PurePosixPath("Models/Textures/car.png"),"car-kit"))
        self.assertFalse(chosen(PurePosixPath("Models/car.fbx"),"car-kit"))
        self.assertFalse(chosen(PurePosixPath("Isometric/car.png"),"racing-kit"))
        self.assertTrue(chosen(PurePosixPath("PNG/car.png"),"racing-2d"))
if __name__=="__main__":unittest.main()
