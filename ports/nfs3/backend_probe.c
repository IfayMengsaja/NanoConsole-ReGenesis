// SPDX-License-Identifier: GPL-2.0-or-later
#include "gfx_backend.h"
#include <stdio.h>
#include <stdlib.h>
static void require(int ok,const char *msg){if(!ok){fprintf(stderr,"gfx adapter FAIL: %s\n",msg);exit(1);}}
void rg_backend_probe(void){
    require(rg_gfx_configure(64,64),"configure");
    uint32_t w=0,h=0,frame[64*64];
    gfx_open(&w,&h);require(w==64&&h==64&&rg_gfx_ok(),"open");
    gfx_clear(0,0,64,64,0xff0000ff,1,1);
    gfx_viewport(0,0,32,32);
    GfxState s={0};
    GfxVertex v[3]={{0,0,.5f,1,0xffff0000,0xff000000,0,0},{128,0,.5f,1,0xffff0000,0xff000000,0,0},{0,128,.5f,1,0xffff0000,0xff000000,0,0}};
    gfx_draw(&s,GFX_TRIS,v,3);gfx_read(frame);
    require(rg_gfx_ok()&&frame[0]==0xffff0000&&frame[63*64+63]==0xff0000ff,"scissor and draw");
    gfx_viewport(0,0,64,64);
    int tex=gfx_tex_new(1,1,1);uint32_t color=0xff2060a0;
    require(tex>0,"texture id");gfx_tex_upload(tex,0,1,1,&color);
    s.tex=tex;s.texop=GFX_TEX_DECAL;gfx_draw(&s,GFX_TRIS,v,3);gfx_read(frame);
    require(rg_gfx_ok()&&frame[32*64+32]==color,"texture draw");
    gfx_tex_free(tex);
    gfx_target(32,16,2,0,16);gfx_clear(0,0,32,16,0xff00ff00,1,1);
    for(unsigned i=0;i<32;i++)frame[i]=0xffff0000;
    gfx_write_rows(frame,0,1);gfx_read(frame);
    require(rg_gfx_ok()&&frame[0]==0xffff0000&&frame[32]==0xff00ff00,"mode frame locks");
    gfx_present(1);require(rg_gfx_ok(),"mode present");
    gfx_target(0,0,0,0,0);gfx_read(frame);
    require(rg_gfx_ok()&&frame[32*64+32]==color,"display retained across mode");
    gfx_present(0);require(rg_gfx_ok(),"display present");
    gfx_close();
    gfx_open(&w,&h);require(rg_gfx_ok(),"reopen");
    gfx_tex_free(9999);require(!rg_gfx_ok(),"sticky command failure");
    gfx_close();
    puts("NFS3 gfx API adapter PASS: viewport, clear, draw, texture, mode, frame locks, present, reopen and failure.");
}
