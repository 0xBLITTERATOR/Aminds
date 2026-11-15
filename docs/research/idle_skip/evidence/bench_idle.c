/* r0558 Gate 0 scratch harness, derived from r0545 bench_bus.c: adds a field-tagged PC sampler (SAMPLE_HZ, SAMPLE_OUT) and per-window step counts.
 * r0545 text:  Lean runner for the NEW machine in the board's
 * shipped posture: am_machine_step loop, display + audio sinks attached with trivial bodies, presentation log started,
 * no line/barrier hashing, ROM and ADF read in place. Prints host ms per window and a final-state digest.
 * usage: bench_bus <rom> <adf> <fields> [window=250] [-d  (also digest rows+audio, slower)] */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "aminds/am_machine.h"
#include "aminds/am_memory.h"
#include "aminds/am_timing.h"
#include "aminds/am_chipset.h"
#include "aminds/am_display_sink.h"
#include "aminds/am_audio_sink.h"
#include "aminds/am_kbd_model.h"
#include "aminds/am_pointing_model.h"
#include "aminds/am_disk_medium.h"
#include "aminds/am_present.h"
#include "aminds/am_bus.h"
#include "idle_instr.h"
void idle_set_window(unsigned); void idle_dump(FILE *, unsigned);
#ifndef WINF
#define WINF 50
#endif

#include <signal.h>
#include <ucontext.h>
#include <stdint.h>
static volatile uint32_t g_field; static uint32_t *sf; static uint64_t *sp_; static size_t sn, scap; static timer_t stm;
static void shandler(int s, siginfo_t *i, void *u) { ucontext_t *c = u; (void)s; (void)i; if (sn < scap) { sf[sn] = g_field; sp_[sn++] = (uint64_t)c->uc_mcontext.pc; } }
static void sampler_start(void) { const char *hz = getenv("SAMPLE_HZ"); long f = hz ? atol(hz) : 0; struct sigaction sa; struct sigevent se; struct itimerspec it;
    if (f <= 0) return; scap = 16u << 20; sf = malloc(scap * 4); sp_ = malloc(scap * 8);
    memset(&sa, 0, sizeof sa); sa.sa_sigaction = shandler; sa.sa_flags = SA_SIGINFO | SA_RESTART; sigaction(SIGRTMIN, &sa, 0);
    memset(&se, 0, sizeof se); se.sigev_notify = SIGEV_SIGNAL; se.sigev_signo = SIGRTMIN; timer_create(CLOCK_MONOTONIC, &se, &stm);
    memset(&it, 0, sizeof it); it.it_interval.tv_nsec = 1000000000L / f; it.it_value = it.it_interval; timer_settime(stm, 0, &it, 0); }
static void sampler_stop(void) { const char *o = getenv("SAMPLE_OUT"); FILE *fp; char l[512]; FILE *m; struct itimerspec z; size_t k; memset(&z, 0, sizeof z);
    if (!sn) return; timer_settime(stm, 0, &z, 0); if (!o) return; fp = fopen(o, "w"); if (!fp) return;
    m = fopen("/proc/self/maps", "r"); while (m && fgets(l, sizeof l, m)) fprintf(fp, "M %s", l); if (m) fclose(m);
    for (k = 0; k < sn; k++) fprintf(fp, "S %u %llx\n", sf[k], (unsigned long long)sp_[k]); fclose(fp); }
#ifdef R0545_STATS
uint64_t r0545_s[64];
#endif
static int idle_sample = 1;
static am_machine_t m; static am_disk_medium_t med; static uint8_t rom[262144]; static am_present_log_t plog;
static am_kbd_model_t kbd; static am_pointing_model_t ptr;
static uint64_t field_done, nsamp, dig = 1469598103934665603ULL, tdig = 1469598103934665603ULL, nrec; static int want_dig, want_trace;
static am_bus_trace_record_t trec[4096]; static am_bus_trace_t tr;
static void drain_trace(void) { uint32_t k; for (k = 0; k < tr.count; k++) { const unsigned char *p = (const unsigned char *)&trec[k]; size_t q; for (q = 0; q < sizeof trec[k]; q++) tdig = (tdig ^ p[q]) * 1099511628211ULL; } nrec += tr.count; tr.count = 0; }
static uint16_t fb[320][912];
static void on_line(void *c, const am_display_line_t *l) { unsigned n = l->units > 912 ? 912 : l->units; (void)c;
    if (l->vpos < 320) memcpy(fb[l->vpos], l->colour, n * 2);
    if (want_dig) { const unsigned char *p = (const unsigned char *)l->colour; size_t k; uint16_t v = l->vpos; unsigned char *q = (unsigned char *)&v;
        dig = (dig ^ q[0]) * 1099511628211ULL; dig = (dig ^ q[1]) * 1099511628211ULL; for (k = 0; k < (size_t)l->units * 2; k++) dig = (dig ^ p[k]) * 1099511628211ULL; } }
static void on_frame(void *c) { (void)c; field_done = 1; }
static void on_sample(void *c, int16_t l, int16_t r) { (void)c; nsamp++; if (want_dig) { dig = (dig ^ (uint16_t)l) * 1099511628211ULL; dig = (dig ^ (uint16_t)r) * 1099511628211ULL; } }
static double now_ms(void) { struct timespec ts; clock_gettime(getenv("WALL") ? CLOCK_MONOTONIC : CLOCK_PROCESS_CPUTIME_ID, &ts); return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6; }
static uint64_t h64(uint64_t h, const void *p, size_t n) { const unsigned char *b = p; while (n--) h = (h ^ *b++) * 1099511628211ULL; return h; }
int main(int argc, char **argv)
{
    FILE *f; uint32_t fields, win = 250, field = 0, next; double t0, tt0; am_display_sink_t ds; am_audio_sink_t as; uint64_t steps = 0;
    if (argc < 4) return 2;
    f = fopen(argv[1], "rb"); if (!f || fread(rom, 1, sizeof rom, f) != sizeof rom) return 2; fclose(f);
    f = fopen(argv[2], "rb"); if (!f || fread(med.bytes, 1, sizeof med.bytes, f) != sizeof med.bytes) return 2; fclose(f);
    fields = (uint32_t)atol(argv[3]); if (argc > 4 && argv[4][0] != '-') win = (uint32_t)atol(argv[4]);
    want_dig = (argc > 4 && !strcmp(argv[argc - 1], "-d")); want_trace = (argc > 4 && !strcmp(argv[argc - 1], "-t"));
    if (am_machine_init(&m) != AM_OK) return 3;
    if (am_memory_load_rom(&m.memory, rom, sizeof rom) != AM_OK) return 3;
    if (am_machine_reset(&m) != AM_OK) return 3;
    if (am_machine_disk_insert(&m, &med) != AM_OK) return 3;
    am_kbd_model_init(&kbd); am_kbd_bind(&kbd, &m.chipset.cia_a);
    am_pointing_model_init(&ptr); am_pointing_bind(&ptr, &m.chipset, AM_PTR_PORT, AM_SW_PORT);
    memset(&ds, 0, sizeof ds); ds.on_line = on_line; ds.on_frame = on_frame; (void)am_machine_attach_display_sink(&m, &ds);
    memset(&as, 0, sizeof as); as.on_sample = on_sample; (void)am_machine_attach_audio_sink(&m, &as);
    (void)am_machine_present_start(&m, &plog);
    if (want_trace) { (void)am_bus_trace_attach(&m.bus, &tr, trec, 4096u); }
    idle_active = getenv("IDLE_ON") != NULL; { const char *sm = getenv("IDLE_SAMPLE"); idle_sample = sm ? atoi(sm) : 1; } next = win; t0 = tt0 = now_ms(); sampler_start();
    while (field < fields) {
        if (am_machine_step(&m) != AM_OK) { printf("step failed at field %u\n", field); return 4; }
        steps++;
        if (want_trace) { drain_trace(); }
        if (field_done) { field_done = 0; field++; idle_set_window(field / WINF); if (idle_sample > 1) { idle_active = (field % idle_sample) == 0; } g_field = field; am_kbd_model_tick(&kbd, 20000u); am_pointing_model_field(&ptr);
            if (field >= next) { double t1 = now_ms(); printf("fields %5u-%5u host_ms=%8.1f steps=%llu\n", next - win, next, t1 - t0, (unsigned long long)steps); t0 = t1; next += win; } }
    }
    sampler_stop();
    { const char *o = getenv("IDLE_OUT"); FILE *fo = o ? fopen(o, "w") : NULL; if (fo) { idle_dump(fo, fields / WINF + 2); fclose(fo); } }
#if defined(R0545_LAZY_CIA) || defined(R0545_LAZY_AUD)
    am_chipset_aud_flush(&m.chipset); am_cia_sync(&m.chipset.cia_a); am_cia_sync(&m.chipset.cia_b);   /* the R0545 prototype is lazy: materialise before the digest */
#endif
    {   double tt = now_ms() - tt0; uint64_t h = 1469598103934665603ULL;
        
        h = h64(h, m.cpu.d, sizeof m.cpu.d); h = h64(h, m.cpu.a, sizeof m.cpu.a); h = h64(h, &m.cpu.pc, sizeof m.cpu.pc); h = h64(h, &m.cpu.sr, sizeof m.cpu.sr);
        h = h64(h, &m.timing.cck, sizeof m.timing.cck); h = h64(h, &m.chipset.intreq, 2); h = h64(h, &m.chipset.intena, 2); h = h64(h, &m.chipset.dmacon, 2);
        h = h64(h, &m.chipset.cia_a.ta, sizeof m.chipset.cia_a.ta); h = h64(h, &m.chipset.cia_a.tb, sizeof m.chipset.cia_a.tb);
        h = h64(h, &m.chipset.cia_b.ta, sizeof m.chipset.cia_b.ta); h = h64(h, &m.chipset.cia_b.tb, sizeof m.chipset.cia_b.tb);
        h = h64(h, m.chipset.aud_percnt, sizeof m.chipset.aud_percnt); h = h64(h, m.chipset.aud_state, sizeof m.chipset.aud_state); h = h64(h, &m.chipset.cia_a.icr_data, 1); h = h64(h, &m.chipset.cia_b.icr_data, 1);
        printf("TOTAL fields %u host_ms %.1f ms_per_field %.4f steps %llu samples %llu state %016llx stream %016llx trace %016llx records %llu dropped %u\n", fields, tt, tt / fields,
               (unsigned long long)steps, (unsigned long long)nsamp, (unsigned long long)h, (unsigned long long)dig, (unsigned long long)tdig, (unsigned long long)nrec, (unsigned)tr.dropped); }
#ifdef PROTO
    { extern unsigned long long g_isk_tries, g_isk_hits, g_isk_clocks, g_isk_vfail; printf("SKIP tries %llu hits %llu clocks_skipped %llu verify_fail %llu\n", g_isk_tries, g_isk_hits, g_isk_clocks, g_isk_vfail); }
#ifdef ISK_WHY
    { extern unsigned long long g_isk_why[64]; int q; printf("WHY"); for (q = 1; q <= 15; q++) printf(" %d=%llu", q, g_isk_why[q]); printf("\n"); }
#endif
#endif
#ifdef R0545_STATS
    { int i; printf("STATS"); for (i = 0; i < 30; i++) printf(" %d=%llu", i, (unsigned long long)r0545_s[i]); printf("\n"); }
#endif
    return 0;
}
