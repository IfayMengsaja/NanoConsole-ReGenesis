# Port matrix — research snapshot 2026-12-10

No upstream source is vendored or built here. Pin reviewed commits, audit licenses and use game data obtained lawfully. The projects below are candidates, not verified compatibility claims.

| Game | Candidate upstream | Next action |
|---|---|---|
| NFS II SE | https://github.com/zaps166/NFSIISE | Verify existing ARMv7 Android wrapper, then evaluate 64-bit migration. |
| NFS III | https://github.com/Buyukcaglar/NFS3 | Baseline PC/Vita build; add Android platform backend, GLES/EGL and audio. |
| NFS High Stakes / Porsche | https://github.com/sanyokkua/nfs-classics-pc-recompile | Review macOS ARM64 lifter/runtime; do not assume Metal renderer works on Android. |
| NFS Underground | https://github.com/codepdbh/nfsu1-recompiled | Baseline Android native build. |
| NFS Underground 2 | https://github.com/codepdbh/nfsu2-recompiled | Baseline Android native build; use matching game edition. |
| NFS Most Wanted PC | https://github.com/codepdbh/nfsmwpc-recompiled | Baseline PC-derived Android build. |
| MW Unlimited | https://github.com/XssentialPilar/Need-For-Speed-Most-Wanted-2005-Unlimited | Port source features to matching guest functions, not x86 DLL injection. |
| MW Xbox alternative | https://github.com/RanggaCasper/MostWanted-Android | Separate title/version; not a drop-in base for PC patch. |
| NFS Carbon | https://github.com/codepdbh/nfscarbonpc-androidevolved | Audit offline mode and baseline native build. |
| God Hand Rearmed | https://github.com/God-Hand-Rearmed/God-Hand-Rearmed | Verify upstream runtime and feature parity; Android port requires renderer/PS2 runtime work. |
| God of War I & II (Vita Collection) | https://github.com/luisxl15/GOD-OF-WAR-HD-COLLECTION-ANDROID-PORT | External launcher and preset editor source; no embedded engine. See GOD_OF_WAR.md. |
| PSP NFS variants | https://github.com/hrydgard/ppsspp | Separate PSP games, not equivalent to PC/PS2 originals. |
| PS2 fallback | https://github.com/jpd002/Play- | Test original PS2 title on Android; not equivalent to Rearmed. |

## Architecture decisions
- Separate adapters for each game, no universal binary ABI across upstreams. Use existing platform code first; avoid duplicating SDL and graphics runtimes.
- ARM64 first, API 29 baseline for modern native ports. Legacy ARM32 only where supported. Verify 4/16 KiB page size and graphics capability per title.
- Keep only one active game process. Launcher can terminate or stop drawing during gameplay. Use app-private writable saves and user-selected game data. No online dependency in offline profiles.
- Keep the source data intact; optional derived assets are indexed by game version and hashes. Limit caches, use per-asset lossless chunk compression when useful, avoid double compression, and preserve audio/cutscene timings. Compressed textures require renderer/format support and visual validation.
- Fixed game simulation timing; adjust render scale separately, only for supported adapters. No reduction in enemy count, police behavior, physics, track content or career mode. Network features cannot be made usable without connectivity; preserve where possible as optional upstream functionality or local multiplayer.
- Per-game validation: boot, career, menus, save/reload, controls, FMV, music, stress scenes, feature parity. Split screen requires separate GPU/CPU benchmark; preserve option, report limits honestly.

## Test gates
Measure PSS and frame-time p50/p95/p99 with adb/Perfetto on real 4 GB devices. Use 30 min warm gameplay and 60 min soak. Aim for sustained original speed, with a render cap of 30 FPS only when safe for game timing. Treat 80 MB launcher PSS and 700 MB gameplay PSS as initial goals, not guaranteed budgets. Compare installed size including game data and caches. Never mark untested features as working.

## Reference implementations
- https://github.com/ran-j/PS2Recomp
- https://github.com/TGP482/XboxXBERecomp
- https://github.com/sp00nznet/pcrecomp
- https://github.com/PCSX2/pcsx2
- https://github.com/dolphin-emu/dolphin
- https://github.com/doitsujin/dxvk
- https://github.com/zeux/meshoptimizer
- https://github.com/BinomialLLC/basis_universal
- https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator
- https://developer.android.com/games/optimize
- https://developer.android.com/games/sdk/frame-pacing
