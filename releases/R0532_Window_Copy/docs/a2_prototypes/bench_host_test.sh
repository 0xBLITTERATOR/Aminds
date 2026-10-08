#!/usr/bin/env bash
# R0532 A2 rev 2 - HOST TEST OF THE COPY BENCH (A2.D2 (c)): the function is EXTRACTED from the tree's guest.c (not paraphrased),
# compiled on the host against stubs for the UART and the cycle counter, and run on a machine fresh from am_machine_init and on
# the real am_present_log_t. It must (1) run, (2) change NO byte of the machine or the log, (3) print its line with the alignments
# the layout implies, (4) with a mutant that copies the OTHER way round (a non-zero source) be seen to change bytes - the check
# of (2) can fail.
# usage: bench_host_test.sh <tree with iii.patch AND bench.patch applied>  (the bench is an OPTION, not in the base; A2.D2 (c))
set -eu
TREE="$(cd "$1" && pwd)"; W="$(mktemp -d "${TMPDIR:-/tmp}/r0532_bench.XXXXXX")"; trap 'rm -rf "$W"' EXIT
awk '/^#define KS_BENCH_DEN_PASSES/{p=1} p{print} p&&/^}$/{exit}' "$TREE/src/hal/rpi4/guest.c" > "$W/bench_fn.inc"
[ -s "$W/bench_fn.inc" ] || { echo "ERROR: could not extract the bench"; exit 2; }
cat > "$W/h.c" <<'EOC'
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#include "aminds/am_machine.h"
#include "aminds/am_present.h"
#include "aminds/am_denise.h"
#define AM_PMU_RPI4_COUNTERS 6u
static unsigned g_ks_win_per0 = 258u, g_ks_win_pers = 640u;
static int snap_ok = 1;
static int am_pmu_rpi4_snapshot(uint64_t *c, uint64_t ev[AM_PMU_RPI4_COUNTERS]) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); *c = (uint64_t)t.tv_sec * 1000000000ull + (uint64_t)t.tv_nsec; (void)ev; return snap_ok; }
static void uart0_puts(const char *s) { fputs(s, stdout); }
static void put_dec_width(uint64_t v, int w) { (void)w; printf("%llu", (unsigned long long)v); }
struct am_present_log;
#include "bench_fn.inc"
static am_present_log_t g_log;
int main(int argc, char **argv) {
    am_machine_t *m = aligned_alloc(16, (sizeof *m + 15) & ~(size_t)15);
    am_machine_t *ref = aligned_alloc(16, (sizeof *m + 15) & ~(size_t)15);
    static am_present_log_t refl;
    if (!m || !ref) return 9;
    if (am_machine_init(m) != AM_OK) return 8;
    memcpy(ref, m, sizeof *m); memcpy(&refl, &g_log, sizeof g_log);
    if (argc > 1) { memset(&m->denise.den_line[1][3], 0x5a, 8); memcpy(ref, m, sizeof *m); } /* mutant 'a non-zero source': the bench would then change the ring */
    ks_copy_bench(m, &g_log);
    int d1 = memcmp(m, ref, sizeof *m) != 0, d2 = memcmp(&g_log, &refl, sizeof g_log) != 0;
    printf("machine changed: %d   log changed: %d\n", d1, d2);
    snap_ok = 0; ks_copy_bench(m, &g_log);   /* the void path prints and returns */
    return (d1 || d2) ? 1 : 0;
}
EOC
gcc -std=gnu11 -O2 -Wall -Werror -I"$TREE/include" -I"$W" "$W/h.c" "$TREE"/src/machine/*.c -o "$W/h" 2>&1 | head -20 || true
[ -x "$W/h" ] || { echo "ERROR: build failed"; exit 2; }
echo "== the bench on a fresh machine"; "$W/h"; rc=$?
echo "== mutant: a non-zero source (must change a byte, i.e. the test can fail)"; "$W/h" mut && echo "   *** MUTANT SURVIVED (no change seen)" || echo "   killed (exit $?)"
