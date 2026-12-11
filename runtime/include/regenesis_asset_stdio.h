/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef RG_ASSET_STDIO_H
#define RG_ASSET_STDIO_H
#include <stdio.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Explicit immutable RGPK input. fclose releases its Rust reader. */
FILE *rg_asset_fopen(const char *path);
/* Experimental one-file NFS3 read-only override. Both environment variables
 * must be configured before the game starts and never changed during play.
 * RAW is the exact resolved host path; PACK is its offline-verified RGPK.
 * Keep the original in place. Writes and unselected reads use ordinary fopen. */
FILE *rg_nfs3_fopen(const char *path, const char *mode);
/* Directory override (experimental, same rules): RG_NFS3_GAME_DIR is the resolved original game root and
 * RG_NFS3_PACK_DIR a directory made by `rg-pack pack-dir` from it. A "rb" open of GAME_DIR/<file> is served from
 * the pack when the file is packed; the original must still exist with the same length. Files that are not
 * packed (saves, configs) use ordinary fopen. A damaged or mismatched pack fails with EIO, never raw fallback. */
#ifdef __cplusplus
}
#endif
#endif
