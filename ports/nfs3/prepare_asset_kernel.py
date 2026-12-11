#!/usr/bin/env python3
"""Generate an experimental win_kernel.c copy from the exact pinned upstream.
No upstream checkout is modified. This is not a full-game build."""
import argparse
import pathlib
import subprocess

REV = "d6216f7537b73c4f757730504f47842c2e1920f3"

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("upstream", type=pathlib.Path)
    p.add_argument("output", type=pathlib.Path)
    a = p.parse_args()
    root = a.upstream.resolve(strict=True)
    out = a.output.resolve()
    if out.is_relative_to(root):
        p.error("output must be outside upstream checkout")
    rev = subprocess.check_output(["git","-C",str(root),"rev-parse","HEAD"],text=True).strip()
    if rev != REV:
        p.error("wrong upstream revision")
    source = subprocess.check_output(["git","-C",str(root),"show",REV+":src/runtime/win_kernel.c"],text=True)
    edits = [
        ('#include "rt.h"', '#include "rt.h"\n#include "regenesis_asset_stdio.h"'),
        ('case 3: f = fopen(host, (access & 0x40000000u) ? "r+b" : "rb"); break;',
         'case 3: f = rg_nfs3_fopen(host, (access & 0x40000000u) ? "r+b" : "rb"); break;'),
        ('if (pread) ST32(pread, (uint32_t)got);',
         'if (x->p && ferror((FILE *)x->p)) { if (pread) ST32(pread, 0); rt_last_error(30); RET(5, 0); }\n    if (pread) ST32(pread, (uint32_t)got);'),
        ('fseek((FILE *)x->p, dist, method == 0 ? SEEK_SET : method == 1 ? SEEK_CUR : SEEK_END);',
         'if (method > 2 || fseek((FILE *)x->p, dist, method == 0 ? SEEK_SET : method == 1 ? SEEK_CUR : SEEK_END) != 0) { rt_last_error(131); RET(4, INVALID); }'),
        ('if (!n || n > m->size - off) n = m->size - off;',
         'if (off > m->size) { rt_last_error(87); RET(5, 0); }\n    if (!n || n > m->size - off) n = m->size - off;'),
        ('fseek((FILE *)f->p, (long)off, SEEK_SET);\n            if (fread(X86_PTR(v), 1, n, (FILE *)f->p) != n) API_TRACE("MapViewOfFile: short read");\n            fseek((FILE *)f->p, pos, SEEK_SET);',
         'int ok = pos >= 0 && fseek((FILE *)f->p, (long)off, SEEK_SET) == 0;\n            if (ok) ok = fread(X86_PTR(v), 1, n, (FILE *)f->p) == n && !ferror((FILE *)f->p);\n            if (pos >= 0 && fseek((FILE *)f->p, pos, SEEK_SET) != 0) ok = 0;\n            if (!ok) { gfree(v); rt_last_error(30); RET(5, 0); }'),
    ]
    for old,new in edits:
        if source.count(old) != 1:
            p.error("upstream edit anchor changed: "+old[:80])
        source = source.replace(old,new,1)
    out.parent.mkdir(parents=True,exist_ok=True)
    out.write_text(source,encoding="utf-8")
    print("Pinned win_kernel.c asset overlay generated; no game code or assets")

if __name__=="__main__":
    main()
