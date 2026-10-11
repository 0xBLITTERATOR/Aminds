/* H1 probe: can core 0 read the WORKER thread's CPU-time clock, and does a descheduled worker's clock stand still?
 * The worker burns CPU for 300 ms while pinned to CPU 1 together with a competing busy thread pinned to the same CPU
 * (so it is preempted about half the time); core 0 (CPU 0) samples wall time and the worker's CPU clock. */
#define _GNU_SOURCE
#include <pthread.h>
#include <sched.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>
static volatile int stop; static volatile uint64_t sink;
static void pin(int c){ cpu_set_t s; CPU_ZERO(&s); CPU_SET(c,&s); pthread_setaffinity_np(pthread_self(),sizeof s,&s); }
static void *busy(void *a){ pin(1); while(!stop) sink++; return a; }
static uint64_t ns(clockid_t c){ struct timespec t; clock_gettime(c,&t); return (uint64_t)t.tv_sec*1000000000ull+(uint64_t)t.tv_nsec; }
int main(void){ pthread_t w,x; clockid_t cid; pin(0);
  pthread_create(&w,0,busy,0); pthread_create(&x,0,busy,0); pthread_getcpuclockid(w,&cid);
  uint64_t w0=ns(CLOCK_MONOTONIC), c0=ns(cid); uint64_t t0=ns(CLOCK_MONOTONIC); unsigned n=0; uint64_t tc=0;
  while(ns(CLOCK_MONOTONIC)-w0<400000000ull){ uint64_t a=ns(CLOCK_MONOTONIC); (void)ns(cid); tc+=ns(CLOCK_MONOTONIC)-a; n++; usleep(1000);} 
  uint64_t w1=ns(CLOCK_MONOTONIC), c1=ns(cid); stop=1; pthread_join(w,0); pthread_join(x,0); (void)t0;
  printf("wall elapsed %llu ms; worker CPU clock advanced %llu ms (two busy threads share CPU 1); mean cost of one worker-clock read %llu ns over %u reads\n",
    (unsigned long long)((w1-w0)/1000000),(unsigned long long)((c1-c0)/1000000),(unsigned long long)(tc/n),n);
  return 0; }
