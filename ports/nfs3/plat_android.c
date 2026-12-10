// SPDX-License-Identifier: GPL-2.0-or-later
/* Initial Android/POSIX platform service implementation for the pinned NFS3 runtime.
 * No lifted game code. This is a standalone port component, not a game executable. */
#define _POSIX_C_SOURCE 200809L
#include "plat.h"
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <pthread.h>
#include <sched.h>
#include <semaphore.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

extern int x86_det;
extern uint64_t rt_det_us;
void *plat_alloc_arena(uint32_t size) { return calloc(1, size); }

uint64_t plat_ticks_us(void) {
    if (x86_det) return rt_det_us;
    struct timespec ts;
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) abort();
    return (uint64_t)ts.tv_sec * 1000000u + (uint64_t)ts.tv_nsec / 1000u;
}
uint32_t plat_ticks_ms(void) { return (uint32_t)(plat_ticks_us()/1000u); }
void plat_sleep_ms(uint32_t ms) {
    if (x86_det) { rt_det_us += (uint64_t)ms*1000u; return; }
    struct timespec ts = { (time_t)(ms/1000), (long)(ms%1000)*1000000L };
    while (nanosleep(&ts,&ts) != 0) { if (errno != EINTR) abort(); }
}
int plat_mkdir(const char *p) { return mkdir(p,0700); }
int plat_rmdir(const char *p) { return rmdir(p); }
int plat_is_dir(const char *p) {
    struct stat st;
    if (stat(p,&st) != 0) return -1;
    return S_ISDIR(st.st_mode) ? 1 : 0;
}
struct PlatDir { DIR *dir; };
PlatDir *plat_opendir(const char *path) {
    DIR *d=opendir(path);
    if (!d) return NULL;
    PlatDir *p=malloc(sizeof *p);
    if (!p) { closedir(d); return NULL; }
    p->dir=d; return p;
}
int plat_readdir(PlatDir *d,char *name,uint32_t namesz,uint32_t *size,int *is_dir) {
    if (!d || !name || !namesz || !size || !is_dir) return 0;
    struct dirent *e;
    while ((e=readdir(d->dir)) != NULL) {
        size_t n=strlen(e->d_name);
        if (n>=namesz) continue; /* Never return a truncated filename. */
        memcpy(name,e->d_name,n+1);
        *size=0; *is_dir=0;
        struct stat st;
        if (fstatat(dirfd(d->dir),e->d_name,&st,0)==0) {
            *is_dir=S_ISDIR(st.st_mode)?1:0;
            if (st.st_size>0) *size=(uint64_t)st.st_size>UINT32_MAX?UINT32_MAX:(uint32_t)st.st_size;
        }
        return 1;
    }
    return 0;
}
void plat_closedir(PlatDir *d) { if(d){closedir(d->dir);free(d);} }

/* The upstream interface has no semaphore-destroy operation. The owning game process
 * must terminate to reclaim outstanding guest scheduler semaphores. */
struct PlatSem { sem_t sem; };
PlatSem *plat_sem_new(void) {
    PlatSem *s=malloc(sizeof *s);
    if(!s) return NULL;
    if(sem_init(&s->sem,0,0)!=0){free(s);return NULL;}
    return s;
}
void plat_sem_wait(PlatSem *s) {
    if(!s) abort();
    while(sem_wait(&s->sem)!=0){if(errno!=EINTR)abort();}
}
void plat_sem_post(PlatSem *s) { if(!s || sem_post(&s->sem)!=0)abort(); }
typedef struct { void (*fn)(void *); void *arg; } ThreadStart;
static void *trampoline(void *arg) {
    ThreadStart s=*(ThreadStart*)arg;
    free(arg);s.fn(s.arg);return NULL;
}
int plat_thread_start(void (*fn)(void*),void *arg,uint32_t stack_size) {
    if(!fn)return -1;
    pthread_attr_t a;
    if(pthread_attr_init(&a)!=0)return -1;
    int rc=pthread_attr_setdetachstate(&a,PTHREAD_CREATE_DETACHED);
    if(!rc&&stack_size){
        long page=sysconf(_SC_PAGESIZE);
        if(page<=0)rc=EINVAL;
        else{
            size_t n=stack_size;
            long min_stack=sysconf(_SC_THREAD_STACK_MIN);
            if(min_stack>0&&n<(size_t)min_stack)n=(size_t)min_stack;
            if(n>SIZE_MAX-(size_t)page)rc=EINVAL;
            else { n=((n+(size_t)page-1)/(size_t)page)*(size_t)page; rc=pthread_attr_setstacksize(&a,n); }
        }
    }
    ThreadStart *s=NULL;
    if(!rc){s=malloc(sizeof *s);if(!s)rc=ENOMEM;}
    if(!rc){s->fn=fn;s->arg=arg;pthread_t t;rc=pthread_create(&t,&a,trampoline,s);}
    if(rc)free(s);
    pthread_attr_destroy(&a);
    return rc ? -1:0;
}
void plat_thread_exit(void){pthread_exit(NULL);}
int plat_worker_start(void (*fn)(void*),void *arg,uint32_t stack_size){return plat_thread_start(fn,arg,stack_size);}
/* Optional spinning helper is disabled until physical profiling establishes a benefit. */
int plat_helper_start(void (*fn)(void*),void *arg,uint32_t stack_size){(void)fn;(void)arg;(void)stack_size;return -1;}
int plat_cpu_id(void){return -1;}
void plat_relax(void){sched_yield();}
