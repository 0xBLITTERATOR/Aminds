/*
 * rcm_diag.c - R0541 Gate 3 evidence (non-normative; NOT built by the project): where the worker's largest per-replay CPU time (rcm)
 * comes from. A cores run of one title (no delays, the CPU-time deadline), with a third link-time wrap - of am_lock_take - that measures
 * the worker's own CPU time spent acquiring the collision lock (core 1 takes it with holder 2). Built by hand against the cores library:
 *   gcc -std=c17 -O2 -D_GNU_SOURCE -DAM_CORES -DR0541_LIB_FLAGS='"diag"' -I include -I releases/R0528_Presentation/tests/host \
 *       -I releases/R0541_Denise_Core1/tests/host -I tools/refexport rcm_diag.c tools/refexport/rx_cores.c <build>/libaminds_machine_cores.a \
 *       -pthread -Wl,--wrap=am_denise_replay,--wrap=am_denise_process_reset_only,--wrap=am_lock_take -o rcm_diag
 *   ./rcm_diag <title 0|1|2> <fields>
 * Recorded (docs/gate3/rcm_diag.out): Capricorn One, 1,500 fields, a quiet host, twice - rcm 132,875 and 121,291 ns, of which the worker's
 * lock acquisition alone reached 92,584 and 74,875 ns (64 and 61 of 468,000 acquisitions above 10 us).
 */
#define _GNU_SOURCE
#define HX_WITH_RX 1
#include "cores_harness.h"
#include <time.h>
static am_machine_t M; static am_present_log_t LOG; static am_disk_medium_t MED; static hx_rec_t R;
static _Thread_local int in_lock; static _Atomic uint64_t lock_max, lock_n, lock_over10;
static uint64_t cpu(void) { struct timespec t; clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t); return t.tv_sec * 1000000000ull + t.tv_nsec; }
static uint64_t wall(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1000000000ull + t.tv_nsec; }
void __real_am_lock_take(_Atomic uint32_t *l, uint32_t me);
void __wrap_am_lock_take(_Atomic uint32_t *l, uint32_t me) {
  if (me != 2u) { __real_am_lock_take(l, me); return; }
  uint64_t t0 = cpu(); __real_am_lock_take(l, me); uint64_t d = cpu() - t0;
  atomic_fetch_add(&lock_n, 1); if (d > 10000) atomic_fetch_add(&lock_over10, 1);
  uint64_t c = atomic_load(&lock_max); while (d > c && !atomic_compare_exchange_weak(&lock_max, &c, d)) {}
}
int main(int argc, char **argv) {
  int t = argc > 1 ? atoi(argv[1]) : 1; unsigned f = argc > 2 ? atoi(argv[2]) : 1500;
  rx_cores_cfg_t cfg; uint64_t steps = 0;
  if (!hx_load_rom() || !hx_load_adf(t, &MED)) return 2;
  hx_rec_init(&R, 0);
  if (!hx_boot(&M, hx_rom, hx_rom_len, &MED) || !hx_attach(&M, &R, &LOG)) return 2;
  rx_cores_cfg_default(&cfg); cfg.delay_mode = RX_DELAY_NONE; cfg.deadline = RX_DEADLINE_CPU;
  if (!hx_cores_begin(&M, &cfg)) return 2;
  while (M.bus.fields_closed < f) { if (am_machine_step(&M) != AM_OK) return 3; steps++; }
  printf("rcm %llu ns; worker lock-take: n %llu, max CPU %llu ns, over 10 us %llu\n", (unsigned long long)rx_cores_rcm_ns(), (unsigned long long)lock_n, (unsigned long long)lock_max, (unsigned long long)lock_over10);
  hx_cores_end(&M); return 0;
}
