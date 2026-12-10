# Contributing

This is an alpha development repository. Use small PRs; document source revisions, license provenance, test environments and actual results. Never commit proprietary game assets, BIOS, secrets or binary patches with unclear distribution rights. Preserve original game logic, content and timing. Optimization must be reversible and validated against an unmodified baseline. Any change to visual fidelity must be optional or profile-controlled and documented.

PR gates: host C++ tests, Rust tests, Android build and package checks; device and game feature tests before release. Prefer measurable data (PSS, frame-time p95/p99, audio underruns, sustained speed, thermal state). Add regressions for bugs. For porting priorities see `docs/PORTS.md`. For NFS MW Unlimited compare PC build versions and do not reuse x86 binary patches directly on ARM64; God Hand Rearmed requires a renderer/runtime port, not an arbitrary Libretro core.
