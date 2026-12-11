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
#ifdef __cplusplus
}
#endif
#endif
