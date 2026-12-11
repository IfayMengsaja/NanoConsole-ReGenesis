# Port source survey

Source checkouts live outside this repository (local `ports-research/`, shallow clones, never committed here). This page records what each upstream says about itself, read from its own README and GitHub metadata on 2026-12-11. Nothing below was built or run by ReGenesis; ReGenesis only launches separately installed apps.

| Game | Upstream | License (GitHub) | What it is | Fit for a 2-4 GB Android phone |
|---|---|---|---|---|
| The Last of Us Remastered (PS4) | erickmendes22/tlou-remastered-android | GPL-2.0 | Android build running the PS4 x86-64 code through FEX translation, Vulkan renderer, ARM64 Bionic runtime. Needs Android 11+, Vulkan, your own PS4 dump, executable version 01.00 | Tested on one flagship (Snapdragon 8 Elite, Adreno 830). Authors say other devices are still being expanded. No low-RAM claim |
| Bloodborne | Supermedo/bloodborne_pc | GPL-2.0 | Windows 10/11 PC port, not Android. Needs your own decrypted dump, about 6 GB free memory (RAM + page file) | Not applicable to Android as published |
| Metal Gear Solid 2 HD | luisxl15/METAL-GEAR-SOLID-2-Sons-of-Liberty-for-Android | GPL-3.0 | ARM32 to ARM64 static recompilation of the NVIDIA SHIELD version, Adreno and Mali builds, Android 8+, OpenGL ES 3.2. Extracts about 7 GB from your own OBBs | Storage heavy; RAM not stated |
| Metal Gear Solid 3 HD Undub | kingjinxy/Metal-Gear-Solid-3-HD-Undub-PS3 | none | Python tool for PS3 data, not an Android port | Not a game build |
| God of War HD Collection | luisxl15/GOD-OF-WAR-HD-COLLECTION-ANDROID-PORT | none | Android port repository; launched as an external app by ReGenesis | Not measured |
| God Hand | God-Hand-Rearmed/God-Hand-Rearmed | GPL-3.0 | Native PC port by static recompilation of the PS2 game, "No game data included" | PC project; Android not stated |
| DOOM (1993) | id-Software/DOOM | GPL-2.0 | Original source release (Linux). ReGenesis already runs DOOM through PrBoom (libretro), not this tree | n/a |
| NFS Underground | codepdbh/nfsu1-recompiled | none | PC game statically recompiled for Windows and Android, your own copy required | Not measured |
| NFS Underground 2 | codepdbh/nfsu2-recompiled | none | Recompilation of SPEED2.EXE; a separate Android port repo exists (mininxd/NFSU2-Revived-Android, 1.6 GB, not cloned) | Not measured |
| NFS Most Wanted | RumiHasegawa/nfsmwpc-recompiled-v0.1.0, RanggaCasper/MostWanted-Android (Xbox build, GPL-3.0) | none / GPL-3.0 | Static recompilation to C/C++, Vulkan, SDL3 | Not measured |
| NFS Carbon | codepdbh/nfscarbonpc-androidevolved, Chizuui/Carbon-Android (Xbox build, MIT) | none / MIT | Static recompilation of NFSC.exe 1.4 to ARM64/ARMv7 | Not measured |

Repositories without a license file give no right to copy or redistribute their code. ReGenesis does not copy any of them.

## What this means for the 2 GB goal

- The Android ports above are separate apps with their own memory behaviour. Their READMEs give no RAM figure for low-end phones. Only TLOU names a tested device, and it is a flagship.
- Lossless asset packs (RGPK, packed directory) cut storage. They do not reduce the memory a translated x86 game, shader cache or GPU textures need.
- A claim that any of these runs in 2-4 GB needs a named device, your own legal dump, peak PSS and frame-time numbers. Until then the launcher lists them as "external ports".

## Sources

- https://github.com/erickmendes22/tlou-remastered-android
- https://github.com/Supermedo/bloodborne_pc
- https://github.com/luisxl15/METAL-GEAR-SOLID-2-Sons-of-Liberty-for-Android
- https://github.com/kingjinxy/Metal-Gear-Solid-3-HD-Undub-PS3
- https://github.com/luisxl15/GOD-OF-WAR-HD-COLLECTION-ANDROID-PORT
- https://github.com/God-Hand-Rearmed/God-Hand-Rearmed
- https://github.com/id-Software/DOOM
- https://github.com/codepdbh/nfsu1-recompiled, https://github.com/codepdbh/nfsu2-recompiled, https://github.com/codepdbh/nfscarbonpc-androidevolved
- https://github.com/RumiHasegawa/nfsmwpc-recompiled-v0.1.0, https://github.com/RanggaCasper/MostWanted-Android, https://github.com/Chizuui/Carbon-Android
