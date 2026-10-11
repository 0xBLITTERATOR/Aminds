/*
 * rx_cores.h - R0541 (specs/denise_core1_host.md 2.6 and section 3's shared harness; ADR-0080 D10.6, D11 (6), D12.3, RATIFIED by
 * Francesco 2026-10-11, "A-Q2: (a); A-Q1: sì a tutti i gruppi."): the HOST cores schedule - a pthread worker that runs
 * am_cores_worker_run between waits on &cores->P.pub (the R0536 monitor protocol in inline assembly on aarch64, a spin with sched_yield
 * elsewhere), the clock hooks (the worker thread's own CPU-time clock, D10.6 (a); a grant clock for a held worker), the per-replay delay
 * and the `rcm` reading by LINK-TIME WRAPS of am_denise_replay and am_denise_process_reset_only (C-D: nothing in src/machine), the
 * progress watchdog and its classifier (D10.6 (d), C-A). One implementation, linked by `refexport_cores` and by R0541's cores tests;
 * every executable that links it is linked with -Wl,--wrap=am_denise_replay,--wrap=am_denise_process_reset_only (CS10).
 * Test/tool code: never part of src/machine, never in a board image.
 */
#ifndef AMINDS_RX_CORES_H
#define AMINDS_RX_CORES_H
#include <stdio.h>
#include <stdint.h>
#include "aminds/am_machine.h"

enum { RX_DELAY_NONE = 0, RX_DELAY_ORACLE = 1, RX_DELAY_LIVE = 2, RX_DELAY_LOCKSTEP = 3, RX_DELAY_HOOK = 4 };
enum { RX_DEADLINE_NONE = 0, RX_DEADLINE_CPU = 1, RX_DEADLINE_CUSTOM = 2 };

typedef struct rx_cores_cfg {
    int      delay_mode;        /* RX_DELAY_*: NONE; ORACLE (p 1/1024, uniform (0, 10 ms], D10.6 (c)); LIVE (T-LIVE-1's distribution);
                                 * LOCKSTEP (a replay only on a grant, one grant per call of core 0's clock hook: the worker is the
                                 * slower side by construction, "a whole step"); HOOK (cfg.pre_replay before each replay) */
    uint64_t seed;              /* the delay generator's seed (xorshift64), printed */
    int      deadline;          /* RX_DEADLINE_*: NONE (delta 0, never: T-LIVE); CPU (the worker's CPU-time clock, D10.6); CUSTOM */
    uint64_t delta, delta_lock; /* ticks (ns for CPU); 0 = the host defaults Delta_h 1 s and Delta_lock_h 100 ms */
    am_cores_clock_t custom;    /* RX_DEADLINE_CUSTOM */
    int      pin;               /* 1: core 0's thread and the worker on distinct CPUs (fewer than two CPUs: INVALID) */
    int      worker_cpu;        /* -1: the next CPU after core 0's; else this CPU (T-STALL (g1) shares it with a busy thread) */
    unsigned watchdog_s;        /* the progress watchdog, seconds of wall time without progress; 0 = none */
    void   (*pre_replay)(void *ctx);
    void    *pre_ctx;
} rx_cores_cfg_t;

void     rx_cores_cfg_default(rx_cores_cfg_t *cfg);
void     rx_cores_set_delay_seed(uint64_t seed);       /* refexport_cores' --cores-delay-seed N: RX_DELAY_ORACLE with that seed */
int      rx_cores_start(am_machine_t *m, const rx_cores_cfg_t *cfg, FILE *log);   /* 0 ok, 2 INVALID (CPUs), else refused */
int      rx_cores_start_default(am_machine_t *m, FILE *log);                      /* the exporter's: CPU deadline, watchdog 60 s */
void     rx_cores_stop(FILE *log);                     /* after am_machine_cores_stop: join the worker, stop the watchdog */
uint64_t rx_cores_rcm_ns(void);                        /* the worker's largest per-replay CPU time */
uint64_t rx_cores_replays(void);
uint64_t rx_cores_delays(void);
uint64_t rx_cores_delay_max_ns(void);
int      rx_cores_clock_failed(void);                  /* rule (8): sticky */
void     rx_cores_grant(uint64_t n);                   /* LOCKSTEP: grant n replays (also done by the grant clock) */
int      rx_cores_worker_cpu(void);
int      rx_cores_core0_cpu(void);
const char *rx_cores_lib_line(void);
/* TEST ONLY (T-STALL (g3g)): make the worker's clock id invalid, and read the CPU-time hook as core 0 would */
void     rx_cores_test_break_clock(void);
uint64_t rx_cores_test_now(void);

/* D10.6 (d), C-A: the watchdog's classification, a pure function of one sample (T-STALL (g3) runs it over a table) */
typedef struct rx_sample {
    int      had_work;          /* replayed_serial < pub */
    uint64_t a, c0, delta_h;    /* the worker's and core 0's CPU-time advance since the last progress; Delta_h (same unit) */
    char     w1, w2, z1, z2;    /* the worker's state at expiry and 1 s later, core 0's likewise ('R','S','D','T','Z'; 0 = unreadable) */
    int      quiet;             /* the 1-minute load average below half the online CPUs */
    unsigned prior_invalid;     /* INVALID verdicts of this run before this one (rule 7) */
    int      clock_failed;      /* rule (8) */
    unsigned wait;              /* core 0's active wait (am_bus_t.wait_active), for the name of a FAIL */
} rx_sample_t;
enum { RX_V_FAIL = 1, RX_V_HARNESS_FAIL = 2, RX_V_INVALID = 3, RX_V_INVALID_FINAL = 4 };
int rx_classify(const rx_sample_t *s, char *why, size_t why_n);
#endif
