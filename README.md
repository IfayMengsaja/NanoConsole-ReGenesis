# NanoConsole ReGenesis

Offline-first native retro gaming platform for ARM64 Android devices, designed around a 4 GB RAM hardware target. Rust, C++, Java and JNI. The objective is maximum sustainable visual quality without removing original gameplay features.

## Status

Development alpha v0.8. The full source archive has been prepared outside GitHub and must be imported into this repository before the build workflow can run. This initial commit is not the application source or an APK release.

Host regression tests and the original GBA homebrew compilation passed in the previous development environment; real mGBA execution, Android compilation, physical-device tests, and commercial game engine integration remain unverified.

## Release gates

1. Import the full v0.8 source tree, including `.github/workflows/ci.yml`.
2. Run host tests and the pinned mGBA homebrew integration test.
3. Build and verify the ARM64 APK using GitHub Actions.
4. Install on a physical Android device and measure sustained gameplay, PSS, frame timing, audio and thermal behavior.
5. Review upstream licenses and demonstrate feature parity before publishing any commercial-game port.

No commercial ROM, BIOS, game executable, proprietary assets, account keys or licenses are distributed. External ports require separate installation and lawful game data. Proposed license for original ReGenesis code: GPL-2.0-or-later, subject to review of third-party components.

Do not treat alpha benchmarks or targets as device measurements. No stable release is claimed.
