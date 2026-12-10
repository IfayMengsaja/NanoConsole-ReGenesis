# v0.5 validation — host only

- Release C++: 8/8 CTest cases passed (including extended session regressions).
- ASan + UBSan, Clang Debug: 8/8 passed with leak detection enabled.
- Python ADB memory parser: 5/5 unit tests passed with synthetic fixtures.
- New session coverage: ROM mapped as read-only file-backed memory for in-memory cores, valid through deinit; another thread cannot initialize a second core while the first is active; unchanged battery save timestamp is stable; invalid timing cannot overwrite valid save; wrong-sized save is preserved and initialization fails.
- File sync + same-directory rename + directory sync reduce save-loss risk, not a guarantee of crash/power-loss durability on every filesystem. Session API must be called and destroyed on its owning thread. Mapped ROM must remain immutable for the session lifetime (Android imports into private temporary storage); cores must respect const data. File-backed pages still use RAM and a core may allocate its own copy.
- ADB parser tests are not device measurements; no Android build, renderer integration, game performance or gameplay test was completed.
- APK attempt failed before compilation because ANDROID_SDK_ROOT is not set and no Android toolchain is installed. Rust tests not run because Cargo is absent. No APK published. No GitHub repository publication performed.

Actual logs: `docs/test-logs/host-release-v05.txt`, `host-sanitizer-v05.txt`, `profile-memory-v05.txt`, `android-build-v05.txt`.
