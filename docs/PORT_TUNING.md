# Port tuning for 4 GB phones (source audit)

Scope: changes to the **open-source ports' own code**. Game data is never fetched, hosted or described here; every port needs the user's own legally obtained files. Findings come from a read-only audit of shallow clones (file:line in the upstream repos); the items marked *inferred* were not confirmed by running anything. Nothing below has been compiled or run on a phone yet.

## Patches in this repo (`patches/ports/`)

| Patch | Upstream licence | Change |
|---|---|---|
| `mostwanted-android-lowram-textures.patch` | GPL-3.0 | Texture cache keeps 512 textures / 192 MiB instead of 1024 / 384 MiB when physical RAM is 4.5 GiB or less. Larger phones keep the original values. |
| `carbon-android-lowram-textures.patch` | MIT | Same change. |

Why: without BC support (many Mali and PowerVR GPUs) DXT textures are decoded to BGRA, 4 to 8 times larger; the upstream comment says a thousand of them ran a phone out of memory. The sweep evicts least-recently-used textures, so a smaller budget costs re-uploads, not correctness. Status: **not compiled** (no NDK here; the upstream build also needs the user's game files). Apply with `git apply` in the upstream repo, build, and measure PSS on the phone.

## Suggestions for ports with no stated licence (no patch is distributed)

Redistributing changes to code without a licence is not permitted, so these are notes only; send them to the maintainers or apply locally.

- **God of War collection** (`runtime/vitart`): audio cache `kCacheBudget` 256 MiB (`hle_ngs.cpp:311`) could be about 64 MiB (least-recently-used, evicted audio is decoded again). Upload ring 256 MiB (`gxm_vk.cpp:391`) could be 128 MiB, but it must stay above twice the largest single upload (`:544-546`) *(inferred)*.
- **NFS Underground / Underground 2 / Most Wanted PC / Carbon PC**: the GPU probe is advisory (the launcher offers "play anyway"); the real gate is DXVK 1.9.2 enabling features unconditionally. Extending the `prepare.py` relaxation list (`nfsu2/ports/dxvk_android/prepare.py:52-56`) to more features is the main lever; do not relax `occlusionQueryPrecise`. Which features DXVK forces was *inferred* because the DXVK source was not in the clone. A 32-bit build exists (`-PnfsAbi=armeabi-v7a`).
- **Metal Gear Solid 2 (Android)**: needs GLES 3.2; a Mali build flavour exists. PowerVR is also tile-based, so that flavour is the first thing to try there *(inferred)*.

## Not feasible on a 4 GB phone

- **Bloodborne / The Last of Us (shadPS4-based)**: hard Vulkan 1.3 plus push descriptors, vertex attribute divisor and robustness2 requirements; Bloodborne has no Android target in its repo. These are real dependencies, not vendor checks, and the PS4 memory model does not fit 4 GB without changing game behaviour *(inferred)*. They stay "reference / needs a high-end device" in the launcher.

## How to check on a device

Use the port's own driver probe, then `scripts/profile-memory.py` for PSS (see `docs/EXTERNAL_PORTS.md`). Frame timing needs a separate Perfetto run.
