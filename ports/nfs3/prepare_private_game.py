#!/usr/bin/env python3
"""Prepare owner-local NFS III static-recompilation inputs.

Only the Modern Patch v1.6.1 nfs3.exe is read by the lifter. The game folder and
all generated C are kept outside tracked source, under the ignored repository
_work/ directory. Never upload that directory or its generated contents.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import subprocess
import sys
from pathlib import Path

UPSTREAM = "https://github.com/Buyukcaglar/NFS3"
UPSTREAM_REV = "d6216f7537b73c4f757730504f47842c2e1920f3"
EXPECTED_EXE_BYTES = 1_698_304
EXPECTED_EXE_SHA1 = "7cffdefea76042c5bdc29b3f44c916ce5fbfc87c"


class PrepareError(Exception):
    pass


def is_within(path: Path, parent: Path) -> bool:
    try:
        path.relative_to(parent)
        return True
    except ValueError:
        return False


def validate_game_dir(game_dir: str | Path, repo_root: Path) -> dict:
    repo_root = repo_root.resolve()
    candidate = Path(game_dir).expanduser()
    try:
        game = candidate.resolve(strict=True)
    except OSError as exc:
        raise PrepareError(f"Game folder cannot be opened: {exc}") from exc

    if game == repo_root or is_within(game, repo_root):
        raise PrepareError("Keep the commercial game folder outside the Git repository.")
    if not game.is_dir():
        raise PrepareError("The selected path is not a directory.")

    for name in ("fedata", "gamedata"):
        entry = game / name
        if entry.is_symlink() or not entry.is_dir():
            raise PrepareError(f"Required game directory is missing or unsafe: {name}/")

    exe = game / "nfs3.exe"
    if exe.is_symlink() or not exe.is_file():
        raise PrepareError("Required file nfs3.exe is missing or is not a regular file.")
    size = exe.stat().st_size
    if size != EXPECTED_EXE_BYTES:
        raise PrepareError(
            f"Wrong nfs3.exe size: {size} bytes; expected {EXPECTED_EXE_BYTES}. "
            "Use the Modern Patch v1.6.1 executable."
        )
    sha1 = hashlib.sha1()
    sha256 = hashlib.sha256()
    with exe.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            sha1.update(chunk)
            sha256.update(chunk)
    if sha1.hexdigest() != EXPECTED_EXE_SHA1:
        raise PrepareError(
            "nfs3.exe SHA-1 does not match the pinned Modern Patch v1.6.1 build. "
            f"Got {sha1.hexdigest()}."
        )
    return {
        "game_dir": game,
        "exe": exe,
        "exe_bytes": size,
        "exe_sha1": sha1.hexdigest(),
        "exe_sha256": sha256.hexdigest(),
    }


def validate_work_dir(work_dir: str | Path, repo_root: Path) -> Path:
    repo_root = repo_root.resolve()
    private_root = (repo_root / "_work").resolve()
    candidate = Path(work_dir).expanduser()
    if not candidate.is_absolute():
        candidate = repo_root / candidate
    candidate = candidate.resolve()
    if candidate == private_root or not is_within(candidate, private_root):
        raise PrepareError("Generated files must stay below the ignored repository _work/ directory.")
    if candidate.exists() and candidate.is_symlink():
        raise PrepareError("The private work directory must not be a symlink.")
    return candidate


def prepare(game: dict, work_dir: Path, repo_root: Path, files: int) -> dict:
    lifter = repo_root / "tools" / "lifter" / "lift.py"
    if not lifter.is_file():
        raise PrepareError("Pinned upstream lifter is missing from tools/lifter/lift.py.")

    probe = subprocess.run(
        [sys.executable, "-I", "-c", "import capstone, pefile"],
        cwd=repo_root,
        capture_output=True,
        text=True,
    )
    if probe.returncode:
        raise PrepareError(
            "The isolated Python environment needs capstone and pefile. "
            "Install them in the active Python environment with: "
            "python3 -m pip install capstone pefile"
        )

    work_dir.mkdir(parents=True, exist_ok=True)
    gen_dir = work_dir / "gen"
    if gen_dir.is_symlink():
        raise PrepareError("The generated-code directory must not be a symlink.")
    gen_dir.mkdir(parents=True, exist_ok=True)

    command = [
        sys.executable, "-I", str(lifter), str(game["exe"]), str(gen_dir),
        "--prefix", "nfs3", "--files", str(files),
    ]
    result = subprocess.run(command, cwd=repo_root)
    if result.returncode:
        raise PrepareError(f"The upstream lifter failed with exit code {result.returncode}.")

    table = gen_dir / "nfs3_table.c"
    declarations = gen_dir / "nfs3_lifted.h"
    generated = sorted(list(gen_dir.glob("nfs3_*.c")) + list(gen_dir.glob("nfs3_*.h")))
    if not table.is_file() or not declarations.is_file() or len(generated) < 3:
        raise PrepareError("Lifter output is incomplete: expected nfs3_table.c, nfs3_lifted.h and function files.")
    if "const X86Module nfs3_module" not in table.read_text(encoding="utf-8"):
        raise PrepareError("Generated module table does not export nfs3_module.")

    output_hashes = {}
    output_bytes = 0
    for path in generated:
        digest = hashlib.sha256()
        size = 0
        with path.open("rb") as stream:
            for chunk in iter(lambda: stream.read(1024 * 1024), b""):
                digest.update(chunk)
                size += len(chunk)
        output_hashes[path.name] = digest.hexdigest()
        output_bytes += size

    lift_manifest = gen_dir / "nfs3_lift_manifest.json"
    if not lift_manifest.is_file():
        raise PrepareError("The upstream lifter did not produce nfs3_lift_manifest.json.")

    manifest = {
        "upstream": UPSTREAM,
        "upstream_revision": UPSTREAM_REV,
        "input_executable": "nfs3.exe",
        "input_bytes": game["exe_bytes"],
        "input_sha1": game["exe_sha1"],
        "input_sha256": game["exe_sha256"],
        "generated_file_count": len(generated),
        "generated_bytes": output_bytes,
        "generated_sha256": output_hashes,
        "game_data_copied": False,
        "generated_code_private": True,
    }
    manifest_path = work_dir / "private-build-manifest.json"
    temp_path = manifest_path.with_suffix(".json.tmp")
    temp_path.write_text(json.dumps(manifest, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    temp_path.replace(manifest_path)
    return manifest


def main() -> int:
    repo_root = Path(__file__).resolve().parents[2]
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--game-dir", required=True, help="Owner-provided NFS III game folder (outside this repository)")
    parser.add_argument("--work-dir", default="_work/nfs3-private", help="Private output directory below repository _work/")
    parser.add_argument("--files", type=int, default=96, help="Number of C translation units requested from the lifter")
    parser.add_argument("--check-only", action="store_true", help="Validate the game folder without generating translated code")
    args = parser.parse_args()
    if not 1 <= args.files <= 256:
        parser.error("--files must be between 1 and 256")

    try:
        game = validate_game_dir(args.game_dir, repo_root)
        work_dir = validate_work_dir(args.work_dir, repo_root)
        if args.check_only:
            print("NFS III game folder verified: Modern Patch v1.6.1 executable and required data directories.")
            print(f"Executable SHA-1: {game['exe_sha1']}")
            print("No game files were copied.")
            return 0
        manifest = prepare(game, work_dir, repo_root, args.files)
    except (OSError, PrepareError) as exc:
        print(f"NFS III private preparation failed: {exc}", file=sys.stderr)
        return 1

    print("NFS III private static-recompilation inputs prepared.")
    print(f"Generated files: {manifest['generated_file_count']} ({manifest['generated_bytes']:,} bytes)")
    print(f"Private output: {work_dir}")
    print("Do not commit or upload _work/: it contains translated code derived from the commercial executable.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
