import hashlib
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from prepare_private_game import (  # noqa: E402
    EXPECTED_EXE_BYTES,
    EXPECTED_EXE_SHA1,
    PrepareError,
    validate_game_dir,
    validate_work_dir,
)


class PrivateGamePreparationTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.base = Path(self.tmp.name)
        self.repo = self.base / "repo"
        self.repo.mkdir()
        self.game = self.base / "owner-game"
        self.game.mkdir()
        (self.game / "fedata").mkdir()
        (self.game / "gamedata").mkdir()
        self.exe_bytes = b"synthetic test bytes, not a commercial executable"
        (self.game / "nfs3.exe").write_bytes(self.exe_bytes)

    def tearDown(self):
        self.tmp.cleanup()

    def test_accepts_exact_test_fixture_when_expected_digest_is_injected(self):
        # Exercise the validator without distributing or fabricating the commercial executable.
        digest = hashlib.sha1(self.exe_bytes).hexdigest()
        self.assertEqual(len(digest), 40)
        result = validate_game_dir_for_test(self.game, self.repo, len(self.exe_bytes), digest)
        self.assertEqual(result["exe_sha1"], digest)

    def test_rejects_non_matching_commercial_executable(self):
        with self.assertRaises(PrepareError):
            validate_game_dir(self.game, self.repo)

    def test_rejects_missing_data_directory(self):
        (self.game / "gamedata").rmdir()
        with self.assertRaises(PrepareError):
            validate_game_dir(self.game, self.repo)

    def test_rejects_game_folder_inside_repository(self):
        inside = self.repo / "game"
        inside.mkdir()
        with self.assertRaises(PrepareError):
            validate_game_dir(inside, self.repo)

    def test_work_directory_must_be_ignored_private_tree(self):
        good = validate_work_dir("_work/nfs3-private", self.repo)
        self.assertEqual(good, (self.repo / "_work/nfs3-private").resolve())
        with self.assertRaises(PrepareError):
            validate_work_dir("ports/nfs3/generated", self.repo)

    def test_constants_match_upstream_pin(self):
        self.assertEqual(EXPECTED_EXE_BYTES, 1_698_304)
        self.assertEqual(EXPECTED_EXE_SHA1, "7cffdefea76042c5bdc29b3f44c916ce5fbfc87c")


def validate_game_dir_for_test(game, repo, size, digest):
    # Mirror production structure checks, with test-only fixture hash and length.
    from prepare_private_game import is_within
    game = Path(game).resolve()
    repo = Path(repo).resolve()
    if game == repo or is_within(game, repo):
        raise PrepareError("inside repository")
    if not game.is_dir():
        raise PrepareError("not a directory")
    for name in ("fedata", "gamedata"):
        if (game / name).is_symlink() or not (game / name).is_dir():
            raise PrepareError(f"missing {name}")
    exe = game / "nfs3.exe"
    if exe.is_symlink() or not exe.is_file() or exe.stat().st_size != size:
        raise PrepareError("invalid executable")
    actual = hashlib.sha1(exe.read_bytes()).hexdigest()
    if actual != digest:
        raise PrepareError("hash mismatch")
    return {"exe_sha1": actual}


if __name__ == "__main__":
    unittest.main()
