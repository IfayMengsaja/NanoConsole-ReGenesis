#!/usr/bin/env python3
"""Validate and privately stage an owner-supplied NFS III Modern Patch 1.6.1 game.

The original game folder remains untouched and outside this repository.
The staged copy and translated code live only below ignored _work/.
"""
from __future__ import annotations
import argparse
import hashlib
import json
import shutil
import subprocess
import sys
from pathlib import Path

UPSTREAM = "https://github.com/Buyukcaglar/NFS3"
UPSTREAM_REV = "d6216f7537b73c4f757730504f47842c2e1920f3"
EXPECTED_EXE_SHA256 = "240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6"

class PrepareError(Exception):
    pass

def inside(path: Path, parent: Path) -> bool:
    try:
        path.relative_to(parent)
        return True
    except ValueError:
        return False

def sha256_file(path: Path) -> tuple[str, int]:
    h = hashlib.sha256()
    size = 0
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            h.update(chunk)
            size += len(chunk)
    return h.hexdigest(), size

def child(root: Path, name: str) -> Path | None:
    found = [p for p in root.iterdir() if p.name.lower() == name.lower()]
    return found[0] if len(found) == 1 else None

def validate_game_dir(game_dir: str | Path, repo_root: Path,
                      expected_sha256: str = EXPECTED_EXE_SHA256,
                      allow_private_staging: bool = False) -> dict:
    candidate = Path(game_dir).expanduser()
    if candidate.is_symlink():
        raise PrepareError("Game directory must not be a symlink.")
    try:
        game = candidate.resolve(strict=True)
    except OSError as exc:
        raise PrepareError(f"Cannot open game directory: {exc}") from exc
    repo_root = repo_root.resolve()
    private_root = repo_root / "_work"
    is_private_staging = inside(game, private_root.resolve())
    if (game == repo_root or inside(game, repo_root)) and not (
        allow_private_staging and is_private_staging
    ):
        raise PrepareError("Keep original commercial game data outside the Git repository.")
    if not game.is_dir():
        raise PrepareError("Selected path is not a directory.")
    for name in ("fedata", "gamedata"):
        p = child(game, name)
        if p is None or p.is_symlink() or not p.is_dir():
            raise PrepareError(f"Missing or unsafe {name}/ directory.")
    exe = child(game, "nfs3.exe")
    if exe is None or exe.is_symlink() or not exe.is_file():
        raise PrepareError("Missing regular nfs3.exe.")
    digest, size = sha256_file(exe)
    if digest != expected_sha256:
        raise PrepareError(
            "nfs3.exe is not the pinned Modern Patch v1.6.1 build. "
            f"Expected {expected_sha256}; got {digest}."
        )
    return {"game_dir": game, "exe": exe, "exe_bytes": size, "exe_sha256": digest}

def find_patch_folder(patch_dir: str | Path,
                      expected_sha256: str = EXPECTED_EXE_SHA256) -> Path:
    root = Path(patch_dir).expanduser()
    if root.is_symlink() or not root.is_dir():
        raise PrepareError("Patch directory must be an extracted, real directory.")
    matches = []
    for p in root.rglob("*"):
        if p.is_symlink():
            raise PrepareError(f"Patch contains a symlink: {p}")
        if p.is_file() and p.name.lower() == "nfs3.exe":
            matches.append(p)
    if len(matches) != 1:
        raise PrepareError(f"Expected exactly one nfs3.exe in patch; found {len(matches)}.")
    digest, _ = sha256_file(matches[0])
    if digest != expected_sha256:
        raise PrepareError(
            "Patch executable fingerprint mismatch. "
            f"Expected {expected_sha256}; got {digest}."
        )
    return matches[0].parent

def copy_tree_safe(src: Path, dst: Path) -> None:
    if src.is_symlink() or not src.is_dir():
        raise PrepareError(f"Unsafe source directory: {src}")
    for p in src.rglob("*"):
        if p.is_symlink():
            raise PrepareError(f"Symlink in game data is not accepted: {p}")
    shutil.copytree(src, dst)

def validate_work_dir(work_dir: str | Path, repo_root: Path) -> Path:
    repo_root = repo_root.resolve()
    private = repo_root / "_work"
    if private.is_symlink():
        raise PrepareError("Repository _work must not be a symlink.")
    candidate = Path(work_dir).expanduser()
    if not candidate.is_absolute():
        candidate = repo_root / candidate
    if candidate.is_symlink():
        raise PrepareError("Work directory must not be a symlink.")
    resolved = candidate.resolve()
    if not inside(resolved, private.resolve()):
        raise PrepareError("Work output must remain below ignored _work/.")
    return resolved

def stage_game(game_dir: str | Path, patch_dir: str | Path, work_dir: Path,
               repo_root: Path, expected_sha256: str = EXPECTED_EXE_SHA256) -> dict:
    game = Path(game_dir).expanduser().resolve(strict=True)
    repo_root = repo_root.resolve()
    if game == repo_root or inside(game, repo_root):
        raise PrepareError("Keep commercial game data outside the repository.")
    patch_root = find_patch_folder(patch_dir, expected_sha256)
    staged = work_dir / "game"
    if staged.exists():
        shutil.rmtree(staged)
    staged.mkdir(parents=True)
    for name in ("fedata", "gamedata"):
        src = child(game, name)
        if src is None:
            raise PrepareError(f"Original game is missing {name}/.")
        copy_tree_safe(src, staged / name)
    for src in patch_root.rglob("*"):
        if src.is_symlink():
            raise PrepareError(f"Patch symlink is not accepted: {src}")
        rel = src.relative_to(patch_root)
        dst = staged / rel
        if src.is_dir():
            dst.mkdir(parents=True, exist_ok=True)
        elif src.is_file():
            dst.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(src, dst)
    return validate_game_dir(staged, repo_root, expected_sha256, allow_private_staging=True)

def check_upstream(root: Path) -> None:
    if not (root / ".git").is_dir():
        raise PrepareError("Pinned upstream checkout missing; run scripts/fetch-nfs3-upstream.sh.")
    head = subprocess.run(["git", "-C", str(root), "rev-parse", "HEAD"],
                           check=True, capture_output=True, text=True).stdout.strip()
    dirty = subprocess.run(["git", "-C", str(root), "status", "--porcelain"],
                            check=True, capture_output=True, text=True).stdout.strip()
    if head != UPSTREAM_REV or dirty:
        raise PrepareError(f"Upstream must be clean at {UPSTREAM_REV}; found {head}.")

def prepare(game: dict, work: Path, upstream: Path, files: int) -> dict:
    check_upstream(upstream)
    lifter = upstream / "tools/lifter/lift.py"
    if not lifter.is_file():
        raise PrepareError("Pinned upstream tools/lifter/lift.py is missing.")
    probe = subprocess.run([sys.executable, "-I", "-c", "import capstone, pefile"],
                           capture_output=True, text=True)
    if probe.returncode:
        raise PrepareError("Install lifter dependencies: python3 -m pip install capstone pefile")
    out = work / "gen"
    out.mkdir(parents=True, exist_ok=True)
    run = subprocess.run([sys.executable, "-I", str(lifter), str(game["exe"]),
                          str(out), "--prefix", "nfs3", "--files", str(files)])
    if run.returncode:
        raise PrepareError(f"Upstream lifter failed with exit code {run.returncode}.")
    table = out / "nfs3_table.c"
    manifest = out / "nfs3_lift_manifest.json"
    generated = sorted(list(out.glob("nfs3_*.c")) + list(out.glob("nfs3_*.h")))
    if not table.is_file() or not manifest.is_file() or len(generated) < 3:
        raise PrepareError("Lifter output is incomplete.")
    if "const X86Module nfs3_module" not in table.read_text(encoding="utf-8"):
        raise PrepareError("Generated module table is invalid.")
    hashes, total = {}, 0
    for p in generated:
        digest, size = sha256_file(p)
        hashes[p.name] = digest
        total += size
    result = {
        "upstream": UPSTREAM, "upstream_revision": UPSTREAM_REV,
        "input_executable": "nfs3.exe", "input_bytes": game["exe_bytes"],
        "input_sha256": game["exe_sha256"], "generated_file_count": len(generated),
        "generated_bytes": total, "generated_sha256": hashes,
        "game_data_copied": False, "generated_code_private": True,
    }
    target = work / "private-build-manifest.json"
    temp = target.with_suffix(".json.tmp")
    temp.write_text(json.dumps(result, indent=2, sort_keys=True) + "\n", encoding="utf-8")
    temp.replace(target)
    return result

def main() -> int:
    repo = Path(__file__).resolve().parents[2]
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--game-dir", required=True, help="Original PC game folder with FEDATA/GAMEDATA")
    ap.add_argument("--patch-dir", help="Extracted Modern Patch 1.6.1 folder")
    ap.add_argument("--work-dir", default="_work/nfs3-private")
    ap.add_argument("--files", type=int, default=96)
    ap.add_argument("--check-only", action="store_true")
    args = ap.parse_args()
    if not 1 <= args.files <= 256:
        ap.error("--files must be 1..256")
    try:
        work = validate_work_dir(args.work_dir, repo)
        game = (stage_game(args.game_dir, args.patch_dir, work, repo)
                if args.patch_dir else validate_game_dir(args.game_dir, repo))
        if args.check_only:
            print("Verified Modern Patch v1.6.1 executable and FEDATA/GAMEDATA.")
            print(f"SHA-256: {game['exe_sha256']} ({game['exe_bytes']:,} bytes)")
            print("No game files were uploaded or copied into tracked source.")
            return 0
        manifest = prepare(game, work, repo / "_work/upstream/NFS3", args.files)
        print(f"Private lifting input ready: {manifest['generated_file_count']} generated files.")
        print("Do not commit or upload _work/: it contains translated commercial game code/data.")
        return 0
    except (OSError, PrepareError, subprocess.CalledProcessError) as exc:
        print(f"NFS3 preparation failed: {exc}", file=sys.stderr)
        return 1

if __name__ == "__main__":
    raise SystemExit(main())
