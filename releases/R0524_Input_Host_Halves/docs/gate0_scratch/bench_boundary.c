/* R0524 Gate 0 SCRATCH: cost of one EMPTY boundary, original port against the
 * patched one (same build recipe as diff_port.c, CAP 4096, -O2). On the
 * arm64 host: 2.05 ns and 2.99 ns per call. */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <time.h>
#include <string.h>
#include "aminds/am_input_port.h"
am_status_t orig_boundary(am_input_port_t *, am_machine_t *, int, uint32_t);
void orig_init(am_input_port_t *, am_kbd_model_t *, am_pointing_model_t *);
static am_input_port_t P, Q; static am_kbd_model_t K, K2; static am_pointing_model_t T, T2; static am_machine_t M;
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec * 1e-9; }
int main(void)
{
    unsigned long i, N = 200000000UL; double t0, t1, t2; unsigned acc = 0;
    am_kbd_model_init(&K); am_pointing_model_init(&T); am_kbd_model_init(&K2); am_pointing_model_init(&T2);
    orig_init(&P, &K, &T); am_input_port_init(&Q, &K2, &T2);
    for (int rep = 0; rep < 3; rep++) {
        t0 = now(); for (i = 0; i < N; i++) acc += orig_boundary(&P, &M, 0, 0u); t1 = now();
        for (i = 0; i < N; i++) acc += am_input_port_boundary(&Q, &M, 0, 0u); t2 = now();
        printf("empty boundary: orig %.2f ns, take %.2f ns (acc %u)\n", (t1 - t0) / N * 1e9, (t2 - t1) / N * 1e9, acc);
    }
    return 0;
}
