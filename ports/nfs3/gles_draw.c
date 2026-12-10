// SPDX-License-Identifier: GPL-2.0-or-later
/* Screen-space shader and draw-state component for the NFS3 gfx.h contract.
 * Reference semantics: Buyukcaglar/NFS3 src/platform/pc/gfx_gl.c (MIT),
 * revision d6216f7537b73c4f757730504f47842c2e1920f3. */
#include "gles_draw.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#define MAX_VERTEX_BYTES (8u*1024u*1024u)
static const char *vs =
"#version 300 es\n"
"layout(location=0) in vec4 pos;layout(location=1) in vec4 diffuse;layout(location=2) in vec4 specular;layout(location=3) in vec2 uv;\n"
"uniform vec2 scale;out highp vec4 c;out highp vec4 sp;out highp vec2 t;\n"
"void main(){float w=pos.w>0.0?1.0/pos.w:1.0;vec2 p=vec2(pos.x*scale.x-1.0,1.0-pos.y*scale.y);"
"gl_Position=vec4(p*w,(pos.z*2.0-1.0)*w,w);c=diffuse.bgra;sp=specular.bgra;t=uv;}\n";
static const char *fs =
"#version 300 es\nprecision highp float;precision highp int;\n"
"in highp vec4 c;in highp vec4 sp;in highp vec2 t;out vec4 outColor;\n"
"uniform sampler2D tex;uniform int textured,texop,fog,spec,atest,afunc;uniform float aref;uniform vec3 fogcol;\n"
"void main(){vec4 p=c;if(textured!=0){vec4 x=texture(tex,t);"
"if(texop==0)p=x*p;else if(texop==1)p=x;else if(texop==2)p=vec4(x.rgb+p.rgb,x.a*p.a);"
"else if(texop==3)p=vec4(x.rgb*p.rgb*2.0,x.a*p.a);else p=vec4(x.rgb*p.rgb*4.0,x.a*p.a);}"
"if(spec!=0)p.rgb+=sp.rgb;if(atest!=0){float a=floor(p.a*255.0+0.5);"
"bool pass=afunc==0?false:afunc==1?a<aref:afunc==2?a==aref:afunc==3?a<=aref:afunc==4?a>aref:afunc==5?a!=aref:afunc==6?a>=aref:true;"
"if(!pass)discard;}if(fog!=0)p.rgb=mix(fogcol,p.rgb,sp.a);outColor=clamp(p,0.0,1.0);}\n";
static GLuint compile(GLenum type,const char *source){
    GLuint id=glCreateShader(type);if(!id)return 0;
    glShaderSource(id,1,&source,NULL);glCompileShader(id);
    GLint ok=0;glGetShaderiv(id,GL_COMPILE_STATUS,&ok);
    if(!ok){char log[2048]={0};glGetShaderInfoLog(id,sizeof log,NULL,log);fprintf(stderr,"GLES shader: %s\n",log);glDeleteShader(id);return 0;}
    return id;
}
void rg_gles_close(RgGles *g){
    if(!g)return;
    if(g->vao)glDeleteVertexArrays(1,&g->vao);
    if(g->vbo)glDeleteBuffers(1,&g->vbo);
    if(g->program)glDeleteProgram(g->program);
    memset(g,0,sizeof *g);
}
int rg_gles_init(RgGles *g){
    if(!g)return 0;
    memset(g,0,sizeof *g);
    GLuint v=compile(GL_VERTEX_SHADER,vs),f=compile(GL_FRAGMENT_SHADER,fs);
    if(!v||!f){if(v)glDeleteShader(v);if(f)glDeleteShader(f);return 0;}
    g->program=glCreateProgram();
    glAttachShader(g->program,v);glAttachShader(g->program,f);glLinkProgram(g->program);
    glDeleteShader(v);glDeleteShader(f);
    GLint ok=0;glGetProgramiv(g->program,GL_LINK_STATUS,&ok);
    if(!ok){char log[2048]={0};glGetProgramInfoLog(g->program,sizeof log,NULL,log);fprintf(stderr,"GLES link: %s\n",log);rg_gles_close(g);return 0;}
    glUseProgram(g->program);
    glUniform1i(glGetUniformLocation(g->program,"tex"),0);
#define U(x) g->x=glGetUniformLocation(g->program,#x)
    U(scale);U(textured);U(texop);U(fog);U(fogcol);U(spec);U(atest);U(afunc);U(aref);
#undef U
    glGenVertexArrays(1,&g->vao);glBindVertexArray(g->vao);
    glGenBuffers(1,&g->vbo);glBindBuffer(GL_ARRAY_BUFFER,g->vbo);
    glVertexAttribPointer(0,4,GL_FLOAT,GL_FALSE,sizeof(GfxVertex),(void*)offsetof(GfxVertex,x));
    glVertexAttribPointer(1,4,GL_UNSIGNED_BYTE,GL_TRUE,sizeof(GfxVertex),(void*)offsetof(GfxVertex,color));
    glVertexAttribPointer(2,4,GL_UNSIGNED_BYTE,GL_TRUE,sizeof(GfxVertex),(void*)offsetof(GfxVertex,spec));
    glVertexAttribPointer(3,2,GL_FLOAT,GL_FALSE,sizeof(GfxVertex),(void*)offsetof(GfxVertex,u));
    for(unsigned i=0;i<4;i++)glEnableVertexAttribArray(i);
    if(glGetError()!=GL_NO_ERROR||!g->vao||!g->vbo){rg_gles_close(g);return 0;}
    return 1;
}
int rg_gles_draw(RgGles *g,const GfxState *s,int prim,const GfxVertex *v,uint32_t n,GLuint texture,unsigned width,unsigned height){
    static const GLenum cmp[]={GL_NEVER,GL_LESS,GL_EQUAL,GL_LEQUAL,GL_GREATER,GL_NOTEQUAL,GL_GEQUAL,GL_ALWAYS};
    static const GLenum src[]={GL_SRC_ALPHA,GL_SRC_ALPHA,GL_ZERO,GL_DST_COLOR},dst[]={GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA,GL_ZERO};
    static const GLenum mode[]={GL_TRIANGLES,GL_LINES,GL_POINTS};
    if(!g||!g->program||!s||!v||!n||n>MAX_VERTEX_BYTES/sizeof *v||!width||!height||prim<0||prim>GFX_POINTS||
       s->depth_func>7||s->alpha_func>7||s->blend_fn>3||s->texop>4||(s->tex!=0&&!texture))return 0;
    size_t bytes=(size_t)n*sizeof *v;
    glUseProgram(g->program);glBindVertexArray(g->vao);glBindBuffer(GL_ARRAY_BUFFER,g->vbo);
    if(bytes>g->capacity){size_t next=4096;while(next<bytes)next*=2;glBufferData(GL_ARRAY_BUFFER,(GLsizeiptr)next,NULL,GL_STREAM_DRAW);if(glGetError()!=GL_NO_ERROR)return 0;g->capacity=next;}
    glBufferSubData(GL_ARRAY_BUFFER,0,(GLsizeiptr)bytes,v);
    if(s->blend){glEnable(GL_BLEND);glBlendEquation(GL_FUNC_ADD);glBlendFunc(src[s->blend_fn],dst[s->blend_fn]);}else glDisable(GL_BLEND);
    if(s->depth_test){glEnable(GL_DEPTH_TEST);glDepthFunc(cmp[s->depth_func]);}else glDisable(GL_DEPTH_TEST);
    glDepthMask(s->depth_test&&s->depth_write&&!gfx_light_pass(s)?GL_TRUE:GL_FALSE);
    if(gfx_light_pass(s)){glEnable(GL_POLYGON_OFFSET_FILL);glPolygonOffset(-GFX_LIGHT_DEPTH_SLOPE,-GFX_LIGHT_DEPTH_OFFSET);}else glDisable(GL_POLYGON_OFFSET_FILL);
    glUniform2f(g->scale,2.0f/width,2.0f/height);
    glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,texture);
    glUniform1i(g->textured,s->tex!=0);glUniform1i(g->texop,s->texop);
    glUniform1i(g->fog,s->fog);glUniform1i(g->spec,s->specular);
    glUniform1i(g->atest,s->alpha_test);glUniform1i(g->afunc,s->alpha_func);glUniform1f(g->aref,s->alpha_ref);
    glUniform3f(g->fogcol,((s->fog_color>>16)&255)/255.f,((s->fog_color>>8)&255)/255.f,(s->fog_color&255)/255.f);
    glDrawArrays(mode[prim],0,(GLsizei)n);
    return glGetError()==GL_NO_ERROR;
}
