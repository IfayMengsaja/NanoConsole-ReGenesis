#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Prepare freely licensed reference assets, not original NFS III assets.
Retain one representation (OBJ/MTL/PNG) and notices; pack profitable files with Rust RGPK.
"""
import argparse
import hashlib
import json
import shutil
import stat
import subprocess
import tempfile
import zipfile
from pathlib import Path, PurePosixPath

MAX_ZIP = 32 * 1024 * 1024
MAX_ENTRY = 16 * 1024 * 1024
MAX_TOTAL = 128 * 1024 * 1024
MAX_ENTRIES = 10000

def digest(p):
    h = hashlib.sha256()
    with p.open("rb") as f:
        for block in iter(lambda: f.read(65536), b""):
            h.update(block)
    return h.hexdigest()

def safe_path(info):
    name = info.filename
    p = PurePosixPath(name)
    mode = (info.external_attr >> 16) & 0xffff
    if (not name or "\\" in name or p.is_absolute() or ".." in p.parts
            or any(":" in part for part in p.parts)
            or not p.parts or stat.S_ISLNK(mode)
            or (stat.S_IFMT(mode) not in (0, stat.S_IFREG, stat.S_IFDIR))):
        raise ValueError("unsafe archive entry: " + name)
    return p

def chosen(p, kit):
    suffix = p.suffix.lower()
    if suffix in (".txt", ".md") and any(s in p.name.lower() for s in ("license", "licence", "readme", "credit")):
        return True
    if kit == "racing-2d":
        return suffix == ".png" and not any(s in p.name.lower() for s in ("preview", "sample"))
    if suffix in (".obj", ".mtl"):
        return True
    # Keep texture folders and model-adjacent PNGs, omit alternate preview renders.
    return suffix == ".png" and not any(s in part.lower() for part in p.parts for s in ("isometric", "topdown", "top down", "preview", "sample", "render"))

def prepare(source, archive, output, rgpack):
    if archive.stat().st_size > MAX_ZIP:
        raise ValueError("compressed input exceeds cap")
    entries = []
    seen = set()
    with zipfile.ZipFile(archive) as z, tempfile.TemporaryDirectory() as work:
        infos = z.infolist()
        if len(infos) > MAX_ENTRIES or sum(i.file_size for i in infos) > MAX_TOTAL:
            raise ValueError("archive size/count exceeds cap")
        tmp = Path(work)
        for info in infos:
            p = safe_path(info)
            key = str(p).casefold()
            if key in seen:
                raise ValueError("duplicate or case-colliding archive path: " + str(p))
            seen.add(key)
            if info.is_dir():
                continue
            if info.file_size > MAX_ENTRY:
                raise ValueError("entry exceeds cap")
            if not chosen(p, source["id"]):
                continue
            raw = tmp / "raw"
            packed = tmp / "packed"
            with z.open(info) as src, raw.open("wb") as dest:
                shutil.copyfileobj(src, dest, length=65536)
            if raw.stat().st_size != info.file_size:
                raise ValueError("unexpected extracted length")
            subprocess.run([rgpack, "pack", str(raw), str(packed)], check=True, stdout=subprocess.DEVNULL)
            use_pack = packed.stat().st_size < raw.stat().st_size
            target = output / source["id"] / ("rgpk" if use_pack else "raw") / Path(*p.parts)
            target.parent.mkdir(parents=True, exist_ok=True)
            if use_pack:
                target = target.with_name(target.name + ".rgpack")
            shutil.copyfile(packed if use_pack else raw, target)
            entries.append({"original":str(p), "stored":target.relative_to(output).as_posix(),
                            "format":"RGPKv001" if use_pack else "raw",
                            "original_bytes":raw.stat().st_size,"stored_bytes":target.stat().st_size,
                            "sha256_original":digest(raw),"sha256_stored":digest(target)})
            raw.unlink(); packed.unlink()
    if not entries or not any(e["original"].lower().endswith(".png" if source["id"]=="racing-2d" else ".obj") for e in entries):
        raise ValueError("expected asset type missing")
    return dict(source,archive_sha256=digest(archive),archive_bytes=archive.stat().st_size,entries=entries,
                selected_bytes=sum(e["original_bytes"] for e in entries),stored_bytes=sum(e["stored_bytes"] for e in entries))

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--archives",type=Path,required=True)
    p.add_argument("--output",type=Path,required=True)
    p.add_argument("--rgpack",type=Path,required=True)
    a=p.parse_args()
    sources=json.loads(Path(__file__).with_name("sources.json").read_text())
    a.output.mkdir(parents=True,exist_ok=False)
    reports=[]
    for source in sources:
        reports.append(prepare(source,a.archives/(source["id"]+".zip"),a.output,str(a.rgpack.resolve(strict=True))))
    summary={"schema":1,"purpose":"Open racing reference assets, not original NFS III data","packs":reports}
    (a.output/"manifest.json").write_text(json.dumps(summary,indent=2)+"\n")
    (a.output/"NOTICE.txt").write_text("Assets by Kenney (CC0 1.0). See manifest.json for sources and SHA-256. Not Electronic Arts game data.\nhttps://creativecommons.org/publicdomain/zero/1.0/\n")
    for r in reports:
        print(f'{r["id"]}: selected={r["selected_bytes"]} stored={r["stored_bytes"]} assets={len(r["entries"])}')
if __name__=="__main__":
    main()
