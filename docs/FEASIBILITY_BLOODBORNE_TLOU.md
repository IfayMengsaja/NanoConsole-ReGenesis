# Feasibility: Bloodborne and The Last of Us on 2–4 GB phones

Status: research note. Nothing here is implemented or measured.

## Why these games are heavy

- **CPU architecture.** Both are PS4 (x86-64) or PS3 (Cell) titles. Android runs ARM64, so every instruction must be emulated, recompiled ahead of time, or translated (FEX). Translation adds CPU cost and code-cache memory.
- **Unified memory.** A PS4 has 8 GB shared by CPU and GPU. A phone's GPU memory comes out of the same RAM that Android and the app also use, so a 4 GB phone often has under 2 GB truly free.
- **GPU API gap.** PS4 shaders (GCN) must be translated to Vulkan/SPIR-V. Shader compilation causes stutter and cache growth. Mali drivers are a known weak point.
- **Streaming.** Open-world assets are read constantly. Slow storage makes frame time worse regardless of RAM.
- **Disk size.** Disk compression saves storage only. It does not reduce resident memory, VRAM or CPU cost.

## What can be done without touching game content

| Idea | Helps | Does not help | Rule |
|---|---|---|---|
| Lossless pack (RGPK) | disk space | RAM, GPU | bytes must hash identical |
| Lazy buffers, bounded caches | RAM peaks | CPU cost | measure PSS before and after |
| Lower internal resolution, 30 FPS cap | GPU, RAM | image sharpness | output only; never change simulation tick |
| Shader cache on disk | stutter | first-run cost | cache must be disposable |
| Texture re-encode, LOD edits | RAM, VRAM | — | **not allowed** without your explicit approval |

## Gate before any claim

A title counts as "runs on 4 GB" only with: your own legal dump, a named device, 30–60 minute soak, peak PSS/RSS, p95 frame time, thermal state, and a save/reload test. Without a device or the content, the status is **blocked**, not done.

## Current position

ReGenesis launches separately installed experimental ports for these titles (see `docs/EXTERNAL_PORTS.md`). Performance on 2–4 GB devices is unproven and no promise is made.
