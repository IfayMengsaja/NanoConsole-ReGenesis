#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Import a trusted, owner-local original NFS III disc or installed folder.
Never execute an installer, download game data, or modify the input.
Use the pinned upstream disc parser; retain original bytes separately from port staging.
"""
import argparse
import hashlib
import importlib.util
import json
import re
import shutil
import tempfile
from pathlib import Path
from prepare_private_game import check_upstream, find_patch_folder, validate_game_dir

def sha(path):
    with path.open("rb") as f:
        return hashlib.file_digest(f,"sha256").hexdigest()

def manifest(root):
    result={}
    for p in sorted(root.rglob("*")):
        if p.is_symlink(): raise ValueError("symlink: "+str(p))
        if p.is_dir(): continue
        if not p.is_file(): raise ValueError("nonregular file")
        name=p.relative_to(root).as_posix()
        result[name]={"bytes":p.stat().st_size,"sha256":sha(p)}
    return result

def data_root(root):
    matches=[]
    for p in [root,*[q for q in root.rglob("*") if q.is_dir()]]:
        names={q.name.casefold():q for q in p.iterdir() if q.is_dir()}
        if {"fedata","gamedata"} <= names.keys(): matches.append(p)
    if len(matches)!=1: raise ValueError("expected exactly one FEDATA/GAMEDATA parent")
    return matches[0]

def cue_track(path):
    # Upstream parser reads from LBA zero; reject unsupported layouts.
    content=path.read_text(encoding="latin1")
    refs=re.findall(r'^\s*FILE\s+"([^"]+)"\s+BINARY\s*$',content,re.M|re.I)
    tracks=re.findall(r'^\s*TRACK\s+\d+\s+(\S+)\s*$',content,re.M|re.I)
    idx=re.findall(r'^\s*INDEX\s+(\d+)\s+(\d+:\d+:\d+)\s*$',content,re.M|re.I)
    if len(refs)!=1 or len(tracks)!=1 or tracks[0].upper() not in ("MODE1/2352","MODE1/2048","MODE2/2352","MODE2/2336") or idx!=[("01","00:00:00")]:
        raise ValueError("only one data track at zero offset supported")
    name=refs[0]
    if Path(name).name!=name or "/" in name or "\\" in name or ":" in name:
        raise ValueError("CUE must refer to a neighboring file")
    binary=path.parent/name
    if binary.is_symlink() or not binary.is_file(): raise ValueError("missing regular BIN")
    return binary,tracks[0].upper()

def import_original(source,output,upstream,patch=None):
    if source.is_symlink(): raise ValueError("source symlink")
    source=source.resolve(strict=True)
    output=output.resolve()
    if output.exists() or output==source or source in output.parents or output in source.parents:
        raise ValueError("new disjoint output required")
    check_upstream(upstream)
    patch_root=find_patch_folder(patch) if patch is not None else None
    output.parent.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory(prefix=".nfs3-import-",dir=output.parent) as work:
        stage=Path(work)/"edition";stage.mkdir()
        original=stage/"original"
        sources={}
        if source.is_dir():
            before=manifest(source)
            shutil.copytree(source,original)
            if manifest(original)!=before or manifest(source)!=before: raise ValueError("copy mismatch")
        else:
            if source.suffix.lower() not in (".iso",".bin",".cue"):
                raise ValueError("expected ISO/BIN/CUE or installed folder; never execute installer")
            binary,mode=cue_track(source) if source.suffix.lower()==".cue" else (source,None)
            for p in {source,binary}:
                if not p.is_file() or p.stat().st_size>1024**3: raise ValueError("disc input exceeds 1 GiB cap")
                sources[p.name]=sha(p)
            spec=importlib.util.spec_from_file_location("pinned_disc",upstream/"tools/import_disc.py")
            mod=importlib.util.module_from_spec(spec);spec.loader.exec_module(mod)
            image=mod.Image(str(binary),mode)
            try:
                original.mkdir()
                iso=mod.Iso(image)
                iso.extract(str(original))
            finally: image.f.close()
            for p in {source,binary}:
                if sha(p)!=sources[p.name]:raise ValueError("source changed")
            before=manifest(original)
        root=data_root(original)
        report={"input":source.name,"disc_sha256":sources,"original_files":before,
                "original_data_root":root.relative_to(original).as_posix(),"port_staged":False}
        if patch_root is not None:
            # Upstream assembles its compatibility patch in a separate tree.
            spec=importlib.util.spec_from_file_location("pinned_disc",upstream/"tools/import_disc.py")
            mod=importlib.util.module_from_spec(spec);spec.loader.exec_module(mod)
            # Normalize names only in the port working copy; retain all originals.
            normalized=stage/"normalized";normalized.mkdir()
            for p in sorted(root.rglob("*")):
                rel=p.relative_to(root).as_posix().lower()
                dst=normalized/rel
                if p.is_dir():dst.mkdir(parents=True,exist_ok=True)
                else:
                    if dst.exists():raise ValueError("case collision")
                    dst.parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(p,dst)
            baseline=manifest(normalized)
            game=stage/"game"
            mod.assemble(str(normalized),str(game),"english",str(patch_root))
            shutil.rmtree(normalized)
            after=manifest(game)
            report["patch_changed_original_data"]=[k for k in baseline if k.startswith(("fedata/","gamedata/")) and baseline[k]!=after.get(k)]
            report["patch_added_data"]=[k for k in after if k.startswith(("fedata/","gamedata/")) and k not in baseline]
            report["port_staged"]=True
            report["preservation_gate_pass"]=not report["patch_changed_original_data"]
            report["game_files"]=after
        if manifest(original)!=before:raise ValueError("original copy changed")
        (stage/"import-report.json").write_text(json.dumps(report,indent=2)+"\n",encoding="utf-8")
        stage.rename(output)
    return report

def main():
    repo=Path(__file__).resolve().parents[2]
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("source",type=Path);p.add_argument("output",type=Path)
    p.add_argument("--patch-dir",type=Path,help="optional extracted Modern Patch 1.6.1; separate port copy")
    a=p.parse_args()
    out=a.output.resolve()
    if not out.is_relative_to(repo/"_work") or (repo/"_work").is_symlink():
        p.error("output must be in private ignored _work/")
    r=import_original(a.source,out,repo/"_work/upstream/NFS3",a.patch_dir)
    print("Original files preserved:",len(r["original_files"]))
    if r["port_staged"]:
        print("Patch changed original data:",len(r["patch_changed_original_data"]))
        if not r["preservation_gate_pass"]:
            p.exit(2,"Review patch differences in private report before game build. Original preserved.\n")
if __name__=="__main__":main()
