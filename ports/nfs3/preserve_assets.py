#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Private lossless tree archive. Never deletes or modifies source."""
import argparse, hashlib, json, shutil, subprocess, tempfile
from pathlib import Path, PurePosixPath

def hashfile(p):
    with p.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()

def rel(s):
    p=PurePosixPath(s)
    if not p.parts or p.is_absolute() or ".." in p.parts or p.as_posix()!=s or "\\" in s or ":" in s:raise ValueError("unsafe path")
    return Path(*p.parts)

def scan(root):
    dirs=[];files=[]
    if not root.is_dir() or root.is_symlink():raise ValueError("real directory required")
    for p in sorted(root.rglob("*")):
        n=p.relative_to(root).as_posix();rel(n)
        if p.is_symlink():raise ValueError("symlink")
        if p.is_dir():dirs.append(n)
        elif p.is_file():files.append(n)
        else:raise ValueError("nonregular entry")
    return dirs,files

def run(rg,*args):subprocess.run([rg,*map(str,args)],check=True,stdout=subprocess.DEVNULL)

def process(action,source,output,rg):
    source=source.resolve(strict=True);output=output.resolve()
    if output.exists() or source==output or source in output.parents or output in source.parents:raise ValueError("new disjoint destination required")
    dirs,names=scan(source);output.parent.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory(dir=output.parent,prefix=".rg-preserve-") as temp:
        stage=Path(temp)/"result";stage.mkdir()
        if action=="pack":
            rows=[]
            for i,n in enumerate(names):
                p=source/rel(n);h=hashfile(p);size=p.stat().st_size
                obj=stage/"objects";obj.mkdir(exist_ok=True)
                dst=obj/f"{i:08d}.rgpack"
                run(rg,"pack",p,dst)
                fmt="rgpk"
                if dst.stat().st_size>=size:
                    dst.unlink();dst=dst.with_suffix(".raw");shutil.copyfile(p,dst);fmt="raw"
                    if hashfile(dst)!=h:raise ValueError("raw mismatch")
                else:run(rg,"verify",dst,p)
                if hashfile(p)!=h:raise ValueError("source changed")
                rows.append(dict(path=n,format=fmt,bytes=size,sha256=h,stored_bytes=dst.stat().st_size,stored_sha256=hashfile(dst)))
            if scan(source)!=(dirs,names):raise ValueError("source changed")
            (stage/"manifest.json").write_text(json.dumps(dict(schema=1,directories=dirs,files=rows),indent=2)+"\n")
            print("Original bytes",sum(x["bytes"] for x in rows),"stored payload",sum(x["stored_bytes"] for x in rows))
        else:
            m=json.loads((source/"manifest.json").read_text())
            if m["schema"]!=1:raise ValueError("unsupported schema")
            names=m["directories"]+[r["path"] for r in m["files"]]
            if len(names)!=len(set(names)):raise ValueError("duplicate path")
            for n in m["directories"]:(stage/rel(n)).mkdir(parents=True,exist_ok=True)
            for i,r in enumerate(m["files"]):
                if r["format"] not in ("raw","rgpk"):raise ValueError("unknown format")
                src=source/"objects"/(f"{i:08d}"+(".rgpack" if r["format"]=="rgpk" else ".raw"))
                if src.stat().st_size!=r["stored_bytes"] or hashfile(src)!=r["stored_sha256"]:raise ValueError("stored checksum")
                dst=stage/rel(r["path"]);dst.parent.mkdir(parents=True,exist_ok=True)
                if r["format"]=="rgpk":run(rg,"unpack",src,dst)
                else:shutil.copyfile(src,dst)
                if dst.stat().st_size!=r["bytes"] or hashfile(dst)!=r["sha256"]:raise ValueError("restored checksum")
            if set(scan(stage)[0])!=set(m["directories"]):raise ValueError("directory mismatch")
            print("Verified restored files",len(m["files"]))
        stage.rename(output)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("action",choices=["pack","restore"]);p.add_argument("source",type=Path);p.add_argument("output",type=Path);p.add_argument("--rgpack",type=Path,required=True)
    a=p.parse_args();repo=Path(__file__).resolve().parents[2];out=a.output.resolve()
    if out.is_relative_to(repo) and not out.is_relative_to(repo/"_work"):p.error("private output outside repo or ignored _work/")
    process(a.action,a.source,out,str(a.rgpack.resolve(strict=True)))
if __name__=="__main__":main()
