#!/usr/bin/env python3
"""Build a reproducible, navigable handover from the exact tracked source snapshot."""
import argparse, hashlib, json, re, subprocess
from pathlib import Path
def git(root,*args):return subprocess.check_output(["git","-C",str(root),*args])
def role(p):
    if p.startswith(".github/"):return "GitHub Actions: build/test orchestration. Verify run ID, exact commit, step outcome, artifacts; never treat build as device execution."
    if p.startswith("docs/test-logs/"):return "Historical test log. Evidence for the specific run only; check provenance and differences from current snapshot."
    if p.startswith("docs/"):return "Maintainer documentation: requirements, runbook, architecture, validation, historical status. Compare against current code and CI."
    if p.startswith("native/tests/"):return "C++ host regression or real-core fixture. Check test assertions, mock vs actual core, and failure propagation."
    if p.startswith("native/include/"):return "C/C++ boundary declaration; check layout, ownership, ABI, bounds and matching implementation."
    if p.startswith("native/src/"):return "C++ runtime: libretro session/JNI/rendering/policy. Verify lifecycle, buffer bounds, error paths and Android vs host behavior."
    if p.startswith("android/"):return "Primary Android app: Java/Gradle/manifest. Verify permissions, lifecycle, process isolation, SAF, core availability and device testing."
    if p.startswith("runtime/tests/"):return "Rust C ABI integration fixture; tests bounded reads, checksums, error handling and ownership."
    if p.startswith("runtime/include/"):return "Stable C ABI declaration for Rust runtime. Match exact ABI/layout and lifetime with caller."
    if p.startswith("runtime/src/"):return "Rust implementation; review allocation, concurrency, FFI, error propagation, data preservation and unit tests."
    if p.startswith("ports/nfs3/tests/"):return "NFS III private preparation/preservation regression; uses local fixtures, not commercial gameplay."
    if p.startswith("ports/nfs3/android/"):return "Standalone NFS III synthetic Android probe. Not full game or main APK."
    if p.startswith("ports/nfs3/"):return "NFS III experimental host/ARM64 adapter or probe; original lifted game and assets absent."
    if p.startswith("ports/doom/"):return "DOOM IWAD/preflight or integration documentation; no commercial data included."
    if p.startswith("ports/open-racing/"):return "CC0 reference fixture only; must not replace original NFS III content."
    if p.startswith("scripts/"):return "Build/test/inspection automation. Run on pinned toolchain; check exit status and artifact, not only stdout."
    if p.startswith("tests/"):return "Synthetic Java/assembly test fixture. Not a retail game."
    if p.startswith("examples/"):return "Synthetic example data, not real-device benchmark."
    return "Root project metadata, license, history or instructions; review before release."
specific={
"MainActivity.java":"Launcher, file picker, game worker, AudioTrack, frame presentation, telemetry, touchscreen, external ports. Inspect lifecycle and save paths.",
"DoomActivity.java":"Private :doom activity extends primary frontend; runtime isolation and separate control mode.",
"NativeBridge.java":"JNI method signatures and library load; match android_jni.cpp exactly.",
"Session.hpp":"Session ownership and Profile enum; callback declarations, framebuffer/audio vectors and lifecycle.",
"session.cpp":"dlopen/dlsym Libretro ABI, option negotiation, logging, controller, frame conversion, audio and persistence. Validate real-core gate.",
"android_jni.cpp":"JNI bridge to Session; managed/native ownership, UTF conversion, Bitmap and audio transfer.",
"asset_pack.rs":"RGPKv001 block index, zlib, CRC, lazy decode buffers, read_at, verify/extract and tests. 256 KiB block.",
"asset_reader.rs":"Bounded process-wide handles, immutable local files, C ABI and per-handle reader state.",
"asset_stdio.c":"Linux fopencookie / Android funopen64 bridge; single file opt-in raw/pack mapping.",
"audio_ring.rs":"Fixed SPSC ring with atomic cursor coordination; no allocation in callback, overflow/underrun counters.",
"render_queue.rs":"Bounded render worker transport and ordered tickets, queue shutdown and sticky error.",
"input.rs":"Keyboard and two logical pad state, touch merge, queue, focus release and split routing.",
"game_folder.rs":"Private NFS III executable fingerprint and directory guard.",
"original_import.py":"Owner-local ISO/BIN/CUE or installed folder; original extraction, patch change report and private output. Trusted input only.",
"preserve_assets.py":"Lossless directory archive and restoration, original bytes/checksum preserved, new destination only.",
"prepare_private_game.py":"Verify pinned Modern Patch, copy owner data privately, invoke upstream lifter and hash generated output.",
"prepare_asset_kernel.py":"Generate exact pinned Win32 file API overlay with RGPK hook and checked reads/seeks/views.",
"runtime_link_probe.c":"Synthetic test using real upstream HLE exports and guest memory; not guest entry.",
"probe_missing_lifted.c":"Fail-fast placeholders for missing commercial-lifted symbols. Never include in playable build.",
"net_offline.c":"Network backend for offline probe, rejects socket operations; not multiplayer implementation.",
"gfx_backend.c":"Thread-owned EGL surface and upstream gfx.h adaptation, queue/present/lifetime.",
"gles_draw.c":"GLES shader and VBO draw pipeline, original raster state translation.",
"gles_texture.c":"RGBA8 mip allocation, explicit budget, upload and sampler state; no lossy compression.",
"gles_target.c":"RGBA/D24 render target, transactional resize, frame lock and letterbox.",
"plat_android.c":"POSIX arena, monotonic clock, file metadata, threads/semaphores; no game data.",
"audio_android.c":"AAudio callback lifecycle and Rust PCM queue; check underrun/drop counters.",
"input_android.c":"Input ABI bridge. Upstream wheelfx_force for combined runtime, mock only in standalone.",
"window_jni.c":"JNI synthetic window rendering/audio test; lifecycle, native window ownership.",
"RenderActivity.java":"Separate NFS probe surface/executor, controls and telemetry.",
"AndroidInputBridge.java":"Android KeyEvent/MotionEvent conversion to Rust logical input.",
"TouchControlsView.java":"Multitouch virtual gamepad; test focus and pointer cancellation.",
"prboom_core_test.cpp":"Real host Freedoom smoke and baseline/mapped 600 frames; not device benchmark.",
"WadPreflight.java":"64 MiB standalone IWAD structural validation at Android import.",
"wad_preflight.py":"Host equivalent WAD bounds checks.",
"build-playable.sh":"Fetch/build pinned mGBA, optional PrBoom and notices then APK verification.",
"build-runtime-link.sh":"Link actual NFS public runtime against platform adapters and probe-only placeholders.",
"verify-apk.py":"APK path/duplicate/ABI/ELF alignment validation; not gameplay proof.",
"pack_assets.py":"CC0 test pack selection, safe archive paths and Rust compression verification."
}
pat=re.compile(r"^\s*(?:(?:pub(?:\([^)]*\))?\s+|unsafe\s+|static\s+|inline\s+|extern\s+|public\s+|private\s+|protected\s+|final\s+|virtual\s+|constexpr\s+|async\s+|JNIEXPORT\s+)*)(?:fn\s+\w+|def\s+\w+|class\s+\w+|struct\s+\w+|enum\s+\w+|impl\s+|trait\s+|[A-Za-z_][\w:<>&* ]+\s+\w+\s*\([^;]*\)\s*(?:\{|:|$))")
def kind(s):
    t=s.strip()
    if not t:return None
    if pat.match(t):return "deklarasi/fungsi (review kontrak dan call sites)"
    if re.match(r"^(#include|use |import |from |#define|package |extern )",t):return "dependensi/kontrak"
    if re.search(r"\b(assert|require|check|assert_eq!|assert!|self\.assert\w+)\s*\(",t):return "assertion/gate; failure harus terlihat"
    if re.search(r"\b(throw|raise|abort|panic!|return Err|exit\(|except|catch)\b",t):return "jalur error/terminasi"
    if re.search(r"\b(malloc|calloc|realloc|free|resize|reserve|new |Vec::|Box::|allocate|close|open|fopen|read_exact|write_all|dlopen|dlsym)\b",t):return "resource/IO; cek ownership, ukuran, error"
    if re.search(r"\b(Atomic|mutex|pthread|lock|unlock|Ordering|thread|synchronized|volatile)\b",t,re.I):return "concurrency/lifecycle; cek ordering dan shutdown"
    if re.match(r"^(if\b|else\b|for\b|while\b|switch\b|case\b|match\b)",t):return "control flow; cek boundary"
    return None
def fence(lines):
    n=max([len(x) for s in lines for x in re.findall(r"\x60+",s)]+[2])+1
    return "\x60"*max(3,n)
def main():
    ap=argparse.ArgumentParser();ap.add_argument("--source",type=Path,required=True);ap.add_argument("--handover",type=Path,required=True);ap.add_argument("--output",type=Path,required=True);a=ap.parse_args()
    evidence=json.loads((a.handover/"evidence.json").read_text())
    actual=git(a.source,"rev-parse","HEAD").decode().strip()
    if actual!=evidence["snapshot"]:raise SystemExit("wrong snapshot")
    entries=[]
    for item in git(a.source,"ls-tree","-rlz","HEAD").split(b"\0"):
        if not item:continue
        meta,p=item.split(b"\t",1);mode,typ,sha,size=meta.decode().split()
        if typ!="blob":raise SystemExit("unexpected nonblob")
        p=p.decode();raw=git(a.source,"show",actual+":"+p)
        if len(raw)!=int(size):raise SystemExit("size mismatch "+p)
        if hashlib.sha1(b"blob "+str(len(raw)).encode()+b"\0"+raw).hexdigest()!=sha:raise SystemExit("Git blob mismatch "+p)
        lines=raw.decode("utf-8").splitlines()
        entries.append((p,mode,sha,raw,lines))
    assert len(entries)==evidence["tracked_files"]
    assert sum(len(e[3]) for e in entries)==evidence["tracked_bytes"]
    out=[(a.handover/"MASTER.md").read_text().rstrip(),"","## L. Evidence inventory — all fetched commit history and CI runs","",
         "UTC timestamps, exact SHAs and canonical links. This is a captured history page, not live monitoring.",""]
    for c in evidence["commits"]:out.extend(["### Commit "+c["sha"],"- UTC: "+c["date"],"- Message: "+c["message"].replace("\n"," "),"- URL: "+c["url"],""])
    out.extend(["## M. Workflow runs","","| Run | Workflow | Result | Commit | Updated UTC |","|---|---|---|---|---|"])
    for r in evidence["runs"]:out.append(f'| [{r["number"]}]({r["url"]}) | {r["name"]} | {r["status"]}/{r["conclusion"]} | {r["sha"]} | {r["updated"]} |')
    out.extend(["","## N. Artifacts",""])
    for x in evidence["artifacts"]:out.extend(["### "+x["name"],"- ID: "+str(x["id"]),"- Run: "+str(x["run"]),"- Bytes (artifact ZIP): "+str(x["bytes"]),"- Digest: "+str(x["digest"]),"- Head: "+x["sha"],"- Expiry: "+x["expires"],"- Download: "+x["url"],""])
    out.extend(["## O. Complete repository tree and verification","",f"Files: {len(entries)}; source bytes: {sum(len(e[3]) for e in entries)}; source lines (splitlines): {sum(len(e[4]) for e in entries)}.","","| Path | Mode | Bytes | Lines | Git blob SHA-1 |","|---|---|---:|---:|---|"])
    for p,m,h,b,ls in entries:out.append(f"| {p} | {m} | {len(b)} | {len(ls)} | {h} |")
    out.extend(["","## P. File-by-file dossier","",
                "Each entry includes a role, specific notes for known components, exact Git/SHA-256 checksums, source anchors and original line-numbered code. The machine-generated anchor labels identify review topics, not proof that the function is correct. Original source is the authoritative implementation.",""])
    for i,(p,m,h,b,ls) in enumerate(entries,1):
        name=Path(p).name
        out.extend([f"### P.{i:03d} — {p}","",f"- Source: https://github.com/IfayMengsaja/NanoConsole-ReGenesis/blob/{actual}/{p}",f"- Git blob: {h}",f"- SHA-256: {hashlib.sha256(b).hexdigest()}",f"- Size: {len(b)} bytes; lines: {len(ls)}; mode: {m}.","- Role: "+role(p),"- Specific: "+specific.get(name,"Consult exact source and upstream contracts. Do not infer implementation from filename."),""])
        # Explicit anchor index makes long files searchable without speculative semantic claims.
        anchors=[(j,kind(s),s.strip()) for j,s in enumerate(ls,1) if kind(s)]
        if anchors:
            out.extend(["**Review anchors**",""])
            for j,k,s in anchors:
                # Code inline escaped by HTML entity for safe Markdown display.
                out.append(f"- L{j:04d} — {k}: <code>{s.replace('&','&amp;').replace('<','&lt;').replace('>','&gt;')}</code>")
            out.append("")
        out.extend(["**Source listing (line numbers added; raw bytes are in source directory):**","",fence(ls)])
        out.extend(f"{j:05d} | {s}" for j,s in enumerate(ls,1))
        out.extend([fence(ls),""])
    out.extend(["## Q. Continuation prompt (ready to copy)","",
                "You are continuing NanoConsole-ReGenesis from pinned commit "+actual+". Read this dossier and exact source. Preserve original game assets byte-for-byte, all gameplay, physics, AI, audio, missions and modes. Work incrementally, verify Git HEAD and CI, fix errors from logs, keep GBA/DOOM stable, and never claim physical performance without measurement. Prioritize NFS III transparent RGPK filesystem, original owner-provided ISO import, private full static recompilation, and real Android device tests. Research each other game separately; keep commercial data outside public Git. Use Rust for bounded memory/IO and C/C++ for necessary engine ABI, retain exact arithmetic. Deliver tested changes, evidence, limitations and next steps. Do not fabricate source or remove tests. Record decisions and results in versioned documentation.",""])
    a.output.parent.mkdir(parents=True,exist_ok=True)
    text="\n".join(out)+"\n"
    a.output.write_text(text,encoding="utf-8")
    count=len(text.splitlines())
    report={"source_commit":actual,"tracked_files":len(entries),"source_bytes":sum(len(e[3]) for e in entries),"source_lines":sum(len(e[4]) for e in entries),"markdown_lines":count,"markdown_bytes":a.output.stat().st_size,"sha256":hashlib.sha256(a.output.read_bytes()).hexdigest(),"note":"Includes complete numbered source appendix and automatic review anchors; not 10,000 manually written analysis lines."}
    (a.output.parent/"REPORT-METADATA.json").write_text(json.dumps(report,indent=2)+"\n")
    print(json.dumps(report,indent=2))
    if count<10000:raise SystemExit("Dossier under requested 10k lines; no filler added")
if __name__=="__main__":main()
