/* r0545 scratch: poor-man's PC sampler (no perf on this host). LD_PRELOAD; SAMPLE_HZ env, SAMPLE_OUT file. */
#define _GNU_SOURCE
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ucontext.h>
#include <stdint.h>
#include <unistd.h>
#include <pthread.h>
static uint64_t *buf; static size_t n, cap; static timer_t tm; static pid_t target;
static void h(int s, siginfo_t *i, void *u) { ucontext_t *c = u; (void)s; (void)i;
    if (n < cap) buf[n++] = (uint64_t)c->uc_mcontext.pc; }
__attribute__((constructor)) static void init(void) {
    const char *hz = getenv("SAMPLE_HZ"); long f = hz ? atol(hz) : 4000; struct sigaction sa; struct sigevent se; struct itimerspec it;
    cap = 8u << 20; buf = malloc(cap * sizeof *buf);
    memset(&sa, 0, sizeof sa); sa.sa_sigaction = h; sa.sa_flags = SA_SIGINFO | SA_RESTART; sigaction(SIGRTMIN, &sa, 0);
    memset(&se, 0, sizeof se); se.sigev_notify = SIGEV_SIGNAL; se.sigev_signo = SIGRTMIN;
    timer_create(CLOCK_MONOTONIC, &se, &tm);   /* thread CPU clock: only counts while this thread runs */
    memset(&it, 0, sizeof it); it.it_interval.tv_nsec = 1000000000L / f; it.it_value = it.it_interval;
    timer_settime(tm, 0, &it, 0);
}
__attribute__((destructor)) static void fini(void) {
    const char *o = getenv("SAMPLE_OUT"); FILE *fp; char l[512]; FILE *m; struct itimerspec z; memset(&z, 0, sizeof z); timer_settime(tm, 0, &z, 0);
    if (!o) return; fp = fopen(o, "w"); if (!fp) return;
    m = fopen("/proc/self/maps", "r"); while (m && fgets(l, sizeof l, m)) fprintf(fp, "M %s", l); if (m) fclose(m);
    for (size_t k = 0; k < n; k++) fprintf(fp, "S %llx\n", (unsigned long long)buf[k]);
    fclose(fp);
}
