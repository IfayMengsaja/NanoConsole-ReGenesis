# v0.4 alpha test report — 2026-12-10

Executed locally: C++ Release 8/8 tests passed, ASan+UBSan 8/8 passed, shell syntax, Python syntax, manifest XML and host JNI syntax with a declaration-only bitmap header passed. See `test-logs/*v04.txt`. The diagnostic core runs synthetic frames, not commercial game content. The quality CSV test is synthetic. No actual Android GPU, PSS, thermal or frame pacing benchmarks were performed.

Rust compiler/cargo not installed; Rust tests skipped. Android build script exited 1 because Android SDK path/toolchain unavailable. No APK generated. Java frontend not compiled against Android SDK, Android JNI not linked/tested with NDK, not tested on device. God of War external launch/config export unverified on device; NFS/God Hand engine integration not done. Upstream God of War license/permission unresolved, no upstream source copied. GitHub publication not done. Not stable or ready for distribution.
