// SPDX-License-Identifier: GPL-2.0-or-later
// Public link probe ONLY. Never link into a playable/private game build.
#include "rt.h"
#include <stdlib.h>
#include <stdio.h>
#define MISSING(name) void name(Cpu *c){(void)c;fprintf(stderr,"Unexpected lifted game call: " #name "\n");abort();}
MISSING(nfs3_004e03b0)
MISSING(nfs3_004c11b0)
MISSING(nfs3_004c20e0)
MISSING(nfs3_004c12e0)
MISSING(nfs3_004bbe40)
MISSING(nfs3_004bbde0)
MISSING(nfs3_004e0210)
