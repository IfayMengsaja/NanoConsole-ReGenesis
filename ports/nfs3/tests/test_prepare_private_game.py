import hashlib
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from prepare_private_game import (
    EXPECTED_EXE_SHA256, PrepareError, find_patch_folder, stage_game,
    validate_game_dir, validate_work_dir,
)

class PrivateGamePreparationTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.base = Path(self.tmp.name)
        self.repo = self.base / "repo"
        self.repo.mkdir()
        self.game = self.base / "owner-game"
        self.game.mkdir()
        (self.game / "FEDATA").mkdir()
        (self.game / "GAMEDATA").mkdir()
        self.exe = b"synthetic test fixture, not a commercial game"
        (self.game / "NFS3.EXE").write_bytes(self.exe)
        self.digest = hashlib.sha256(self.exe).hexdigest()

    def tearDown(self):
        self.tmp.cleanup()

    def test_accepts_test_fixture_with_injected_hash(self):
        result = validate_game_dir(self.game, self.repo, self.digest)
        self.assertEqual(result["exe_sha256"], self.digest)

    def test_rejects_wrong_executable_hash(self):
        with self.assertRaises(PrepareError):
            validate_game_dir(self.game, self.repo)

    def test_rejects_missing_data_directory(self):
        (self.game / "GAMEDATA").rmdir()
        with self.assertRaises(PrepareError):
            validate_game_dir(self.game, self.repo, self.digest)

    def test_rejects_game_inside_repository(self):
        inside = self.repo / "game"
        inside.mkdir()
        (inside / "fedata").mkdir()
        (inside / "gamedata").mkdir()
        (inside / "nfs3.exe").write_bytes(self.exe)
        with self.assertRaises(PrepareError):
            validate_game_dir(inside, self.repo, self.digest)

    def test_work_dir_must_be_private(self):
        self.assertEqual(validate_work_dir("_work/out", self.repo),
                         (self.repo / "_work/out").resolve())
        with self.assertRaises(PrepareError):
            validate_work_dir("ports/nfs3/out", self.repo)

    def test_finds_patch_with_pinned_hash(self):
        patch = self.base / "patch"
        patch.mkdir()
        (patch / "nfs3.exe").write_bytes(self.exe)
        self.assertEqual(find_patch_folder(patch, self.digest), patch)
        with self.assertRaises(PrepareError):
            find_patch_folder(patch)

    def test_stages_patch_without_mutating_original(self):
        patch = self.base / "patch"
        patch.mkdir()
        (patch / "nfs3.exe").write_bytes(self.exe)
        (patch / "fedata").mkdir()
        (patch / "fedata" / "new-menu.dat").write_bytes(b"patch")
        work = self.repo / "_work/private"
        result = stage_game(self.game, patch, work, self.repo, self.digest)
        self.assertEqual(result["exe_sha256"], self.digest)
        self.assertTrue((work / "game/fedata/new-menu.dat").is_file())
        self.assertTrue((self.game / "FEDATA").is_dir())
        self.assertFalse((self.game / "nfs3.exe").exists())

    def test_pin_matches_upstream_reference(self):
        self.assertEqual(EXPECTED_EXE_SHA256,
            "240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6")

if __name__ == "__main__":
    unittest.main()
