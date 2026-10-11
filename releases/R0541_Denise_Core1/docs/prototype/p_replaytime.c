#include <time.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "aminds/am_denise.h"
am_status_t __real_am_denise_replay(am_denise_t *, const am_den_record_t *);
uint16_t __real_am_denise_take_merge(am_denise_t *, uint64_t, am_den_key_t[16]);
static uint64_t rp_n, rp_max, rp_sum, mg_n, mg_max, cl_ov; static uint64_t samp[1u<<22]; static unsigned ns;
static uint64_t now(void){ struct timespec t; clock_gettime(CLOCK_MONOTONIC_RAW,&t); return (uint64_t)t.tv_sec*1000000000ull+(uint64_t)t.tv_nsec; }
am_status_t __wrap_am_denise_replay(am_denise_t *d, const am_den_record_t *r){ uint64_t a=now(); am_status_t s=__real_am_denise_replay(d,r); uint64_t b=now()-a; rp_n++; rp_sum+=b; if(b>rp_max)rp_max=b; if(ns<(1u<<22))samp[ns++]=b; return s; }
uint16_t __wrap_am_denise_take_merge(am_denise_t *d, uint64_t u, am_den_key_t k[16]){ uint64_t a=now(); uint16_t s=__real_am_denise_take_merge(d,u,k); uint64_t b=now()-a; mg_n++; if(b>mg_max)mg_max=b; return s; }
static int cmp(const void*a,const void*b){uint64_t x=*(const uint64_t*)a,y=*(const uint64_t*)b;return x<y?-1:x>y;}
__attribute__((destructor)) static void rep(void){ qsort(samp,ns,8,cmp); (void)cl_ov;
 printf("replay: n=%llu mean=%llu ns p50=%llu p99=%llu p99.99=%llu max=%llu ns; take_merge: n=%llu max=%llu ns\n",(unsigned long long)rp_n,(unsigned long long)(rp_n?rp_sum/rp_n:0),(unsigned long long)samp[ns/2],(unsigned long long)samp[ns*99/100],(unsigned long long)samp[(ns*9999)/10000],(unsigned long long)rp_max,(unsigned long long)mg_n,(unsigned long long)mg_max); }
