#!/usr/bin/env python3
"""Measure tracked first-party source, without counting vendored generated assets or build output."""
import pathlib, subprocess, collections
root=pathlib.Path(__file__).resolve().parents[1]
extensions={".rs":"Rust",".c":"C",".cpp":"C++",".h":"C/C++ header",".hpp":"C/C++ header",".java":"Java",".S":"Assembly"}
totals=collections.Counter()
prod=collections.Counter()
for name in subprocess.check_output(["git","-C",str(root),"ls-files","-z"]).decode().split("\0"):
    p=root/name
    lang=extensions.get(p.suffix)
    if not lang or not p.is_file(): continue
    size=p.stat().st_size
    totals[lang]+=size
    if not any(x in name for x in ("/tests/","/androidTest/","_probe.c","_test.cpp","/test-")):
        prod[lang]+=size
for title,counts in (("All tracked source (including tests and headers)",totals),("Approximate production source (inline Rust tests included)",prod)):
    total=sum(counts.values())
    print(title)
    for lang,n in counts.most_common(): print(f"  {lang:14} {n:8} bytes {100*n/total:6.2f}%")
    print(f"  Rust share: {100*counts['Rust']/total:.2f}% (target 80-90%, not a performance metric)")
