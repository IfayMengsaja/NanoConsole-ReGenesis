/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef REGENESIS_GAME_H
#define REGENESIS_GAME_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
enum {
    RG_NFS3_GAME_OK = 0,
    RG_NFS3_GAME_BAD_PATH = 1,
    RG_NFS3_GAME_BAD_ROOT = 2,
    RG_NFS3_GAME_EXE_MISSING = 3,
    RG_NFS3_GAME_EXE_SIZE_RESERVED = 4,
    RG_NFS3_GAME_EXE_HASH = 5,
    RG_NFS3_GAME_FEDATA_MISSING = 6,
    RG_NFS3_GAME_GAMEDATA_MISSING = 7,
    RG_NFS3_GAME_IO_ERROR = 8
};
/* Path to a directory containing the Modern Patch v1.6.1 nfs3.exe, fedata/
 * and gamedata/. The executable is checked against the upstream SHA-256 pin.
 * Returns one RG_NFS3_GAME_* code. The reserved size code remains for ABI
 * stability; current validation uses the SHA-256 fingerprint instead. */
int32_t rg_nfs3_validate_game_dir(const char *path);
#ifdef __cplusplus
}
#endif
#endif
