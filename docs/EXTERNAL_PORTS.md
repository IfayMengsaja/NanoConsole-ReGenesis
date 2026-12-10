# External native ports — v0.5 alpha

ReGenesis opens explicitly selected, separately installed Android packages. It does not embed their code, automatically install APKs, bypass licenses, change external processes or inject into their renderers. The ports must be obtained from their maintainers, with lawful game data. Package presence is not authentication or proof of compatibility. Check the publisher and signature before installing. The launcher itself has no INTERNET permission; the external applications may have their own network features. Test them in airplane mode after legitimate setup.

| Title | Package ID | Verified source tree revision |
|---|---|---|
| NFS Underground | com.nfsu1.androidevolved | [b7fc9cc](https://github.com/codepdbh/nfsu1-recompiled/blob/b7fc9ccca6608549d416ef85030315ad2a51238a/android/app/build.gradle) |
| NFS Underground 2 | com.nfsu2.androidevolved | [71d6c7f](https://github.com/codepdbh/nfsu2-recompiled/blob/71d6c7f8ce08b7797ad09ab1071a3b6073756bc6/android/app/build.gradle) |
| NFS Most Wanted PC | com.nfsmw.androidevolved | [df00a1a](https://github.com/codepdbh/nfsmwpc-recompiled/blob/df00a1abce60b791db8209984b44007905cd6d2a/android/app/build.gradle) |
| NFS Carbon PC | com.nfscarbon.androidevolved | [2087dc1](https://github.com/codepdbh/nfscarbonpc-androidevolved/blob/2087dc10cfcbecacb90d5d1fafe9356ffd90b126/android/app/build.gradle) |
| God of War Collection | com.luisxl.gowcollection | [upstream build](https://github.com/luisxl15/GOD-OF-WAR-HD-COLLECTION-ANDROID-PORT/blob/main/android/app/build.gradle.kts) |

The four NFS builds specify minSdk 29. Their default ABI is arm64-v8a. Most Wanted PC is NOT the Unlimited patch; feature migration remains pending. NFS III and God Hand are also pending. Do not use a shared package ID for unrelated ports; the alternative Carbon repository uses a default ID overlapping an alternative Most Wanted port. No upstream code is copied here.

NFS II SE has an older Android port but its wrapper does not include cockpit or night driving in its accelerated path; do not declare complete feature parity. See https://github.com/zaps166/NFSIISE. God of War uses VitaRT and Vulkan: see docs/GOD_OF_WAR.md. No license to redistribute the God of War engine has been established. An independent candidate for research is https://github.com/sp00nznet/vitarecomp; it is not an implemented GoW replacement and requires license/API/compatibility evaluation.

## Real-device memory measurements

With ADB available and the game already running, collect 120 samples at 30-second intervals (~1 hour):

```sh
python3 scripts/profile-memory.py gow gow-1x-memory.csv --samples 120 --interval 30
python3 scripts/profile-memory.py nfsu2 nfsu2-memory.csv --samples 120 --interval 30
```

Use a new output path for each run; existing files are not overwritten. If a process is absent or output is ambiguous, the tool exits nonzero and retains an explicitly incomplete CSV. It does not fabricate missing samples. The output sums recognized per-process TOTAL PSS, including `:jogo` and other subprocesses. This is a process-footprint estimate, not total GPU residency. Memory dumps can themselves perturb performance; keep them infrequent, and conduct separate frame timing runs. Android documentation: https://developer.android.com/games/optimize/memory-monitoring.

Start at original internal resolution, 30 FPS (when supported), default game logic and original textures. Compare the same scenes at higher quality, including loading, sustained combat/police chases, menus, cutscenes and saves. Keep PSS within the advisory 850 MiB cap or one quarter of visible RAM, whichever is smaller, and available memory above max(512 MiB, 20% of visible RAM). This is a conservative project gate, not a universal Android limit. Collect true presentation timestamps via Perfetto or in-engine instrumentation, monitor thermal status, validate gameplay parity, and repeat with Adreno/Mali. Never infer FPS from memory dumps. Avoid promising no stutter based on a host test.
