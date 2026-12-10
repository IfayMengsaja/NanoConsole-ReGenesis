# Android device validation (ARM64)
Build #3 (1795d7c) successfully compiled and verified the alpha APK on CI; no physical Android execution was performed. Subsequent CI builds also compile a separate signed instrumentation APK. It contains only the original GBA probe ROM, not commercial game assets. Download both artifacts from the same successful run: NanoConsole-ReGenesis-alpha-arm64 and NanoConsole-ReGenesis-device-test. Extract them, connect an ARM64 Android device with USB debugging enabled, and run:

```bash
bash test-device.sh /path/to/NanoConsole-ReGenesis-alpha-arm64.apk /path/to/NanoConsole-ReGenesis-device-test.apk device-probe-report.txt
```

The instrumentation runs 720 emulated frames in an isolated cache directory. It verifies Rust/JNI, mGBA session creation, Android Bitmap color conversion, A button transitions, stereo PCM callback delivery and session reopen. It does not play the PCM on the Android audio device or measure actual frame presentation, thermals, battery or sustained gameplay. A snapshot PSS is informational only. It does not read or overwrite user saves. Instrumentation starts/stops the app process; close active gameplay first. The two APKs must have matching signing certificates. Debug keys may differ between CI runs; do not uninstall an existing app without first backing up saves. The script never uninstalls or clears app data.

For manual testing open the app, import color_probe.gba from the test artifact, hold A (red), release A (green), pause/resume and stop. Then use legally obtained ROMs; test audio playback and controller, airplane mode, sustained memory and frame-time on 4 GB devices. External NFS and God of War engines remain separate and must be profiled individually. No physical-device compatibility is claimed before execution.
