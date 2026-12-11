# NanoConsole ReGenesis — dokumen serah-terima teknis
Snapshot referensi: `2123166a254ec2754eced65c92027235c9c1150b` (main, 11 Desember 2026).
Tree Git: `f6c85b5ae56138eea24aab0d3b8d1849e3bc8007`.
Repository: https://github.com/IfayMengsaja/NanoConsole-ReGenesis
Bahasa: Indonesia. Status proyek: alpha eksperimental, bukan konsol dengan semua game sudah playable.
Dokumen ini menggabungkan analisis manual, bukti CI, katalog file otomatis, indeks deklarasi, source listing lengkap dari snapshot, dan roadmap.
Bagian indeks otomatis tidak dianggap review semantik baris-per-baris. Kode sumber merupakan lampiran referensi yang dapat diverifikasi hash Git.
Semua target RAM/FPS adalah sasaran sampai diverifikasi pada perangkat fisik. Jangan menyamakan kompilasi dengan gameplay.

## A. Permintaan awal dan evolusi kebutuhan
Teks prompt pertama persis tidak berhasil diperoleh dari riwayat proyek. Berikut **rekonstruksi, bukan kutipan asli**, berdasarkan ringkasan percakapan "Game Console Android Ringan" tanggal 10 Desember 2026:
> Buat NanoConsole Android dengan tampilan retro, offline, ringan dan responsif, berbasis Rust/C++ untuk HP RAM 4 GB dan lebih rendah. Optimalkan ukuran, penggunaan RAM, kompatibilitas dan performa tanpa menghapus fitur; sertakan arsitektur, teknologi, source tree, implementasi, pengujian, compiler/build APK dan repository open-source. Integrasikan game Need for Speed, God Hand, God of War dan game lain yang relevan. Pertahankan kualitas serta gameplay original. Teliti dan kembangkan optimasi untuk perangkat low-end.
Evolusi permintaan:
- Awal: aplikasi konsol Android offline, responsif, mampu menangani program/game besar.
- 10 Desember: retro UI, target RAM 4 GB, arsitektur dan tahapan implementasi.
- Penambahan NFS III, Most Wanted Unlimited, God Hand Rearmed, seri NFS lain.
- God of War HD Collection, kualitas visual tinggi tetapi ringan.
- Bloodborne PC, DOOM original, The Last of Us Android; pengguna kemudian meminta TLOU versi 2013 non-remastered.
- Optimasi dengan Rust atau C++, kompresi dan restrukturisasi engine.
- Aset pengganti CC0 hanya boleh menjadi fixture pengujian, bukan mengganti game original.
- Aset original boleh closed source, melalui ISO/BIN/CUE/installer yang dapat digunakan secara sah.
- Pengguna secara eksplisit melarang perubahan isi atau mekanisme inti game.
- Permintaan terakhir: serahkan semua source dan laporan sangat detail, termasuk kegagalan serta langkah berikut.
Jangan menyebut rekonstruksi di atas sebagai transkrip. Tidak ada file lampiran pertama yang berhasil dipulihkan di sesi handover.

## B. Ringkasan status eksekutif
- APK utama v0.9 alpha: workflow #85 sukses pada snapshot ini. APK gabungan memiliki mGBA dan PrBoom; ini bukan bukti hardware.
- GBA: real core host tests, mock, homebrew fixture, battery save dan Java playback path. Tidak ada ROM komersial disertakan.
- DOOM: PrBoom ARM64 dan host Freedoom smoke sukses; UI DoomActivity di proses privat :doom; IWAD lokal diperlukan.
- NFS III: runtime publik, file API overlay, Rust RGPK, input/audio/graphics adapters dan cross-link ARM64. Belum menjalankan lifted game entry atau satu balapan asli.
- NFS III #69: langkah host tests + ARM64 cross-compilation dan upload probe lulus; final Android window probe APK gagal karena HTTP 429 dependency resolution, bukan kegagalan runtime-link.
- NFS III window probe lama #66 berhasil; bukan full game.
- Open racing pack CC0 #2 sukses, semata fixture.
- God of War: external launcher/preset editor; tidak mengandung native full game.
- NFS Underground, Underground 2, Most Wanted, Carbon, God Hand, Metal Gear Solid, Bloodborne, TLOU: kandidat riset atau external routing; tidak ada bukti full game di APK.
- Tidak ada data EA, Sony, FromSoftware, ROM, ISO komersial, generated lifted C komersial, kredensial atau signing key dalam snapshot publik.
- Jangan menjanjikan Bloodborne/TLOU pada 2–4 GB; game tersebut menuntut CPU/GPU/arsitektur yang berbeda. Kompresi disk tidak otomatis menyelesaikan RAM, VRAM, GPU API atau emulasi.

## C. Arsitektur dan batas komponen
Android Java: MainActivity menangani SAF, UI, pemilihan core, audio/video loop, status telemetry, lifecycle. DoomActivity turunan MainActivity memisahkan proses native. NativeBridge JNI membatasi peran Java dan C++.
C++ native: Session memuat shared library via dlopen/dlsym, mengatur callback libretro, mengonversi framebuffer, PCM, tombol, state save, dan lifecycle. Diagnostic core adalah fixture, bukan game.
Rust runtime: policy helpers, RGPK reader, audio SPSC, render queue, input, validasi folder. Rust bukan pengganti otomatis seluruh C++/Java.
NFS III: upstream static recompilation menerjemahkan PE Modern Patch ke C. Host services mereplikasi kontrak Win32; game code/data tidak tersedia di source publik. GLES adapter mengimplementasikan gfx.h, AAudio dan input.h. Public probe berisi fail-fast untuk lifted symbols yang tidak ada; jangan link ke full game.
Batas distribusi: app-private saves, pengguna memasok konten sendiri, tidak ada auto-download copyrighted game. Core dan lisensinya harus disertakan sesuai kewajiban upstream. Jaga source upstream pinned; review lisensi aset, driver, dependensi secara terpisah.
Target Android utama ARM64 API 26+; device ARMv7/32-bit tidak otomatis kompatibel. Beberapa external port bisa membutuhkan API lebih tinggi, Vulkan/driver tertentu. Penggunaan SDK/NDK membutuhkan host Linux/toolchain; runtime offline setelah pemasangan.
Satu game aktif pada satu waktu; proses terpisah mengisolasi crash native tetapi bisa menambah PSS. Jangan menganggap process isolation sebagai sandbox keamanan terhadap input jahat.

## D. Original game preservation
Invariant: hash file aset original harus sama sebelum dan setelah kompresi/dekompresi. Jangan buang mobil, tracks, audio, cutscene, bahasa, AI, event, collision, physics, save format, mode, atau input asli.
Original disc importer: ISO/BIN/CUE trusted local, single zero-offset data track untuk CUE. Batas 1 GiB. Menggunakan parser upstream yang belum hardened untuk image hostile. Folder installer hasil instalasi didukung; EXE/MSI langsung belum.
Original/ menyimpan ekstraksi, game/ copy terpisah dengan Modern Patch opsional, import-report.json menandai perubahan. File ISO tetap milik pengguna. Nama file dari ISO dapat dinormalisasi upstream; ini bukan byte-perfect disc recreation. Multi-track, audio CD, installer CAB/Z, Joliet edge cases perlu diuji.
Modern Patch versi 1.6.1 executable SHA-256: 240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6.
Patch dapat mengubah data; gate exit 2 jika byte FEDATA/GAMEDATA existing berubah. Patch tambahan juga harus direview. Gate bukan bukti fisika/gameplay identik.
Private pack archive: setiap regular file dan empty directory, metadata path dan hash, pilih raw jika kompresi tidak menguntungkan. Restorasi ke direktori baru, tolak symlink, path traversal, checksum mismatch; sumber tidak dihapus. Tidak menyimpan permission/timestamp atau disc sector metadata.
RGPKv001: magic 8 byte, u64 logical length, 16-byte index per block (offset u64, stored length u32, CRC32 u32), chunk 256 KiB, zlib level 3, raw apabila tidak lebih kecil; indeks di disk. Decode satu blok ke buffer, compare setiap byte saat pack/verify, CRC setiap block saat read. Batas file 128 GiB di codec tidak berarti device sanggup menyimpan sebanyak itu.
Rust asset reader C ABI: 8 live handles, private immutable input, handle satu caller/thread, close tepat sekali. Lazy allocation encoded/decoded mulai snapshot ini. Peak nominal dua buffer 256 KiB per active packed handle, bukan process PSS.
stdio bridge fopencookie Linux, funopen64 Android: seek/read/tell/EOF, corruption gagal eksplisit. Override env RG_NFS3_ASSET_RAW dan RG_NFS3_ASSET_PACK saat path tepat dan mode rb. Original raw masih dibutuhkan untuk panjang. Tidak memberi penghematan instalasi jika keduanya disimpan. Full multi-file virtual FS belum.
Next FS: map path canonical ke pack entry + logical metadata; write/save tetap raw; enumeration/file size/seek/mapping/close harus konsisten; test case-fold, path traversal, duplicate names, concurrent handle limit, corrupt/truncated index, same bytes, save writes, packed-only boot; jangan hapus original sebelum roundtrip + gameplay terbukti.
Archive pack offline dapat menurunkan disk, tidak otomatis menurunkan GPU textures, resident set, decompression CPU atau latency. Ukur peak RAM dan frame time secara terpisah.

## E. DOOM evidence and debugging
Upstream PrBoom ref ab781e69a8bdb1e8b086df960b09a786f69850f1. Original id Software DOOM source sebagai referensi. Freedoom fixture, bukan original commercial WAD.
ARM64/API26 core, 16 KiB ELF alignment/export validation. Main APK contains optional core by WITH_DOOM=1; runtime detects missing shared library.
Baseline: 320x200 RGB565, render threads OFF (1), mmap disabled. Mapped: same, mmap enabled. Test host baseline 600 frame/294 unique/600 audio nonzero, peak RSS 74920 KiB, p95 1.01162 ms; mapped 600/294/600, RSS 74972 KiB, p95 1.01591 ms. Run 48692984291. Host fixture only; no device FPS or savings. Baseline default based on measured comparison.
First workflow #2 malformed YAML fixed a70693b. #3 SIGSEGV 139 before completion, logging/controller API and GDB diagnostics added 3a792ef. #4 passed both modes; root cause not isolated to one change.
Touch controls mapping uses classic Libretro IDs (D-pad, use, fire, run, map, menu, weapon prev/next). Save from game menu; battery.srm path is GBA only. Stable game.wad basename and hash save dir; separate process. Need real level completion, save reload, pause/resume, invalid IWAD, lifecycle, quit/menu test and controller accuracy.
WAD structural gate 64 MiB, 131072 lumps, IWAD only. Does not prove malicious inputs safe or semantic game validity. No PWAD, ZIP mods or arbitrary content claimed.
UI illustration from chat was conceptual, not a real screenshot. Actual app source is authoritative.

## F. NFS III technical milestones
- Pinned upstream Buyukcaglar/NFS3 d6216f7537b73c4f757730504f47842c2e1920f3, MIT upstream only.
- Initial POSIX adapter zero-filled arena, clock, metadata, semaphore, threads; x87 exact arithmetic tests, no fast-math or fused operations.
- GLES draw: screen-space vertex, fog, depth, blending, alpha, texture ops. Texture manager RGBA8 + mip completeness; nominal default 64 MiB, row staging 8 KiB. VBO maximum 8 MiB. No silent draw truncation.
- Offscreen target RGBA8/D24 8 bytes/pixel, budget and transactional resize. Letterbox and frame locks. Row readback can stall; do not remove needed readback without profiling.
- Render worker queue fixed 64 slots, bounded payload, copied descriptors and ordered completion. Rust migration, sync command borrowed data remains valid until return. Queue metadata/driver allocations excluded; callback stuck GPU cannot be force interrupted.
- Android window EGL native window acquire/release and synthetic 2x2 texture probe. Pause/rotate/resume serialized, no live gameplay recovery proven.
- AAudio stereo I16 11025/22050/44100; Rust SPSC 16384 frames 64 KiB. Nonblocking producer, drop newest count; underrun zero fill count. Real upstream eacsnd probe generates synthetic 440 Hz callbacks; not real game music.
- Rust input state two pads, touch merge, independent key queues (256), focus-loss release, split screen. Android gamepad/touch mapping. Rumble, wheel feedback and IME unavailable.
- Static lift: original owner game + Modern Patch executable, hash pin, capstone/pefile, ignored _work; no generated game code in Git. Preserve x87 rounding and stdcall calling convention.
- Combined HLE probe: actual CreateFileA, ReadFile, SetFilePointer, GetFileSize, MapViewOfFile, UnmapViewOfFile. Synthetic raw/packed comparison across block; corruption rejects; networking offline mock. Seven lifted-only symbols intentionally abort; not playable implementation.
- #67 missing seven nfs3_ symbols; #68 duplicate wheelfx_force. #69 uses upstream dinput implementation and combined host link PASS, ARM64 probes upload success. Separate APK build then failed from Maven Central HTTP 429. Retry identical run when service allows; do not change game code to mask external outage.
- Scope of NFS III first full-game build: private lifted sources; omit probe_missing_lifted.c, net_offline.c only if offline intentionally selected; choose platform backend; runtime entry thread stack, lifecycle and user root; register thrash/eacsnd; ensure executable and module match; test no unresolved symbols; load original assets; menu, race, all modes, audio, save. Need physical device validation.

## G. Resource budget and profiling plan
Targets: RAM 2/3/4 GB profiles, proposed internal 640x360 / 800x450 / 960x540; 30 FPS target on low end, higher only measured. Never change simulation tick to meet FPS. Dynamic resolution changes output only; preserve all files and gameplay. Pixel budget for two color/depth targets at same size ~16 bytes/pixel before driver overhead. Actual device can have much less available memory than installed RAM.
Advisory external port gate: PSS <= min(850 MiB, visible RAM/4); available >= max(512 MiB, 20% visible RAM), 120 samples every 30 sec. These are policy thresholds, not measured requirements or guaranteed allocation budgets.
Measure cold/warm launches, peak PSS/RSS, GPU allocation if available, p50/p95/p99 frame time, fps, thermal, audio drops/underruns, file reads/seek and cache hit rates; log content hash, ABI, Android version, GPU, memory tier, build SHA, settings, duration, sample count.
A/B tests identical save/replay/track, same resolution & options, same power state, alternating order; report failed and slow runs. Separate CI host from Android physical evidence. Never claim 60 FPS from advertised rate alone.
Use ADB dumpsys meminfo package, thermalservice, logcat; record device permissions and avoid private user data. Test offline airplane mode. Do not root, disable security controls or overclock as default.
Memory optimizations preserving bytes: bounded caches, lazy buffer allocation, reuse, streaming, on-demand decompression, resource lifetime, zero-copy where ABI safe, reduced copies, thread count profile, render target size, shader caching. GPU lossy texture re-encode/LOD model edits not allowed without explicit user approval. ETC2/ASTC theoretical savings from earlier chat are not implemented nor accepted as default.

## H. Source links and provenance
- Main repository: https://github.com/IfayMengsaja/NanoConsole-ReGenesis
- Source snapshot: https://github.com/IfayMengsaja/NanoConsole-ReGenesis/tree/2123166a254ec2754eced65c92027235c9c1150b
- NFS III native port: https://github.com/Buyukcaglar/NFS3/tree/d6216f7537b73c4f757730504f47842c2e1920f3
- VEG Modern Patch: https://veg.by/en/projects/nfs3/
- PCGamingWiki: https://www.pcgamingwiki.com/wiki/Need_for_speed_3_hot_pursuit
- Redump disc metadata: https://redump.info/disc/110166 (checksum reference, not download)
- GOG Dreamlist: https://www.gog.com/dreamlist/game/need-for-speed-iii-hot-pursuit (not game sale)
- Physical media listing source: https://www.ebay.com/ (availability may change)
- BetaArchive database: https://www.betaarchive.com/ (catalog/access conditions, not permission to redistribute)
- mGBA: https://github.com/mgba-emu/mgba/tree/26b7884bc25a5933960f3cdcd98bac1ae14d42e2
- DOOM: https://github.com/id-Software/DOOM
- PrBoom: https://github.com/libretro/libretro-prboom/tree/ab781e69a8bdb1e8b086df960b09a786f69850f1
- Libretro docs: https://docs.libretro.com/library/prboom/
- Freedoom: https://github.com/freedoom/freedoom (CI distro fixture 0.13.0-1)
- God of War external port: https://github.com/luisxl15/GOD-OF-WAR-HD-COLLECTION-ANDROID-PORT (review license; not bundled)
- User-requested Bloodborne candidate: https://github.com/Supermedo/bloodborne_pc (research candidate; no verified Android build)
- User-requested TLOU candidate: https://github.com/erickmendes22/tlou-remastered-android (not non-remastered; no verified native build)
- CC0 test assets: https://kenney.nl/assets/racing-kit ; https://kenney.nl/assets/car-kit ; https://opengameart.org/content/racing-pack
- Android memory: https://developer.android.com/games/optimize/memory-reduction
- Android texture optimization: https://developer.android.com/games/optimize/textures
- Source lists in repository docs are included verbatim in file appendix. A link is not proof of a game license, availability, safety, compatibility or redistribution grant.
- No legal complete game download has been verified. Disc/installer must be owner-supplied; do not use a random ISO as trusted input.
- Source licenses: LICENSE and THIRD_PARTY.md are authoritative for project notices; upstream dependencies have separate terms. Full source archive not full commercial game archive.

## I. Build and recovery runbook
Follow docs/BUILD.md for authoritative environment and scripts. Android SDK API 35, NDK 28.1.13356709, CMake 3.22.1, Gradle 8.10.2, JDK 17; confirm scripts for exact versions. Host Linux, cargo locked, zlib dev, GNU awk for PrBoom, Mesa GLES/EGL for NFS probes. Network only required build-time downloads.
1. Fetch pinned source: git clone https://github.com/IfayMengsaja/NanoConsole-ReGenesis.git ; git checkout 2123166a254ec2754eced65c92027235c9c1150b
2. bash scripts/check-toolchain.sh ; bash scripts/test-host.sh
3. WITH_DOOM=1 bash scripts/build-playable.sh
4. Verify APK scripts/verify-apk.py and CI artifact manifest. Sign debug only; release signing needs own key. Never publish signing key.
5. bash scripts/fetch-nfs3-upstream.sh ; bash ports/nfs3/build-probes.sh _work/upstream/NFS3
6. bash ports/nfs3/build-window-apk.sh _work/upstream/NFS3 (synthetic probe; no commercial code).
7. python3 ports/nfs3/original_import.py /private/NFS3.iso _work/nfs3-edition ; review import-report.json.
8. Build Rust rg-pack: cargo build --locked --release --manifest-path runtime/Cargo.toml --bin rg-pack.
9. python3 ports/nfs3/preserve_assets.py pack _work/nfs3-edition/original _work/nfs3-archive --rgpack runtime/target/release/rg-pack.
10. python3 ports/nfs3/preserve_assets.py restore _work/nfs3-archive _work/nfs3-restored --rgpack runtime/target/release/rg-pack.
11. For real private game: prepare_private_game.py --game-dir /private/game --patch-dir /private/patch (read --help). Must review source changes and original game version first. Do not upload _work.
12. Device install with adb install on compatible ARM64 device only; inspect docs/DEVICE_VALIDATION.md, instrument test APK and smoke scripts. No actual physical device connected here.
13. If HTTP 429, retry same job later, check cached Gradle dependencies and mirrors only official trusted repositories. Do not disable integrity checks. If repeat, verify settings.gradle repository configuration and dependency lock/checksum.
14. If unresolved symbol, inspect nm/readelf and exact function ABI; never silently stub gameplay. If segfault, get tombstone/GDB/backtrace, reproduction, isolate module; retain failure gate.
15. Source ZIP lacks git history; clone for full history. Artifact ZIP build size differs from extracted APK size.

## J. Roadmap prioritized
P0: run #69 window APK again; verify no change to host/ARM64 gate. Record actual failure/success; verify artifact hashes. Run GBA/DOOM on real ARM64 phone, test touchscreen, game save, offline, lifecycle. Fix no false success.
P0: original disc acquisition locally; preserve original, hash media, verify edition; do not change content. Test importer on synthetic ISO and trusted real disc (only if owner provides).
P0: implement transparent compressed asset filesystem multi-file mapping and raw write separation, metadata parity, packed-only tests, file handle budget. Preserve original until tested.
P1: private NFS III full build integration and entry, ABI compile and link without fail-fast stubs. Original race menu/career, track, controls, police, audio, replay, save, all content. Test frame pacing on 2/3/4 GB.
P1: Android runtime memory profile, no loss of gameplay content; profile renderer and texture lifetimes, audio callbacks, resource leaks; measure peak PSS/thermal.
P2: assess each NFS game separately. NFSU1/2/MW/Carbon distinct assets and engines; do not assume NFS3 code works for them. Review upstream license, ABI and game input requirement.
P2: God Hand, God of War and MGS: verify native or external backend, supported package, API/driver and lawful assets. Preset editor is not engine port.
P3: Bloodborne and TLOU 2013: research actual source/engine availability, x64/PS3/PS4 architecture, GPU backend, streaming, shader and runtime constraints. Define feasibility gate; do not claim can run smoothly on 4 GB without actual proof. Preserve original files and game mechanics.
P3: UI polish, accessible controls, per-game metadata, install/import UX, error messages, offline launch, license UI, user-selectable reversible profiles.
P4: release pipeline reproducible builds, dependency checksums, SBOM, device matrix, signing/release notes, integrity audit. Separate commercial content. Establish regression gates per engine.
Acceptance criteria for each: build + automated tests + real content boot + controls/audio/video/save + 30-60 min soak + performance target verified. If no device/content, status is blocked, not done.
Risks: upstream version drift, Android GPU drivers, memory pressure, JNI lifecycle, storage access, game binary compatibility, legal distribution, Gradle network throttling, API/version gaps, stale external package identifiers, lack of device tests.
Do not remove tests or report test placeholders as passing. Preserve known-good APK and artifacts from previous successful runs; use isolated branches and fast-forward lease.

## K. Explicit known limitations and decisions
No commercial assets supplied; not possible to fully validate original game. CC0 assets remain fixtures. Native full NFS III absent; seven probe-only stubs are not full game.
Original importer currently trusts local images; not hardened. Patch gate checks existing asset bytes but does not prove executable gameplay equivalent. Preserve report privately. Archive not transparent FS yet.
No measurement on actual HP RAM 2/3/4 GB; prior host benchmark does not transfer. No guarantee of Bloodborne/TLOU. No background work represented as done.
Main branch untouched during handover. Handover branch is documentation/package snapshot only.
Exact original prompt and first attachment not recovered. Reconstructed summary labeled above.
Snapshot includes all 189 tracked files; excludes ignored build/cache/private data and hidden historical conversations. CI artifacts downloaded separately only if available.
No local source transfer via GitHub direct network in ChatGPT container; GitHub-hosted archive is exact snapshot and generated ZIP is primary deliverable.
No changes to gameplay or source undertaken in handover; next engineering action is transparent filesystem and physical validation, not falsely completed.
