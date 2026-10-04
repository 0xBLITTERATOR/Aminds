/*
 * x2_rom_poll.c - R0529 Gate 0, experiment X2 (scratch; NOT a test, NOT tree code).
 *
 * WHAT IT MEASURES: what the Kickstart 1.3 ROM's own trackdisk/DOS code does,
 * in AMIGA TIME, with the drive (a) idle with a diskette in, (b) EMPTY for T
 * fields, then reinserted. The question is the one Gate 0 could not answer from
 * the documents: how soon after a removal does the guest notice (the corpus
 * documents NO polling period; see gate0_research.md S3).
 *
 * EVIDENCE CLASS, stated here so it cannot be read as more: this is the ROM's
 * code running on the PROJECT'S MODEL, i.e. a measurement of what that code
 * does when the model's drive says so. It is NOT an observation of original
 * hardware and is NOT admitted as hardware evidence (GATE0_RESEARCH_PROTOCOL
 * admits only original-hardware observation; emulator captures are circular).
 * It is used for one thing: to size an interval that a Gate 2 reviewer can
 * re-run, and it is [inferred] for the real machine.
 *
 * HANDLING: the ROM and the ADF are read IN PLACE (argv); nothing is copied,
 * nothing is written to them (the model's medium is in RAM), no byte of either
 * is printed. The trace prints frames and counts only.
 *
 * USE: x2_rom_poll <kickstart.rom> <disk.adf> <T-fields,...> [idle_frames]
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_machine.h"
#include "aminds/am_disk_medium.h"
#include "aminds/am_drive.h"

static am_machine_t m;
static am_disk_medium_t med;
static uint8_t rom[262144];

#define FRAME_CCK 70944u   /* PAL: 227 x 312.5 [for the printout only; the frame counter is the machine's] */

typedef struct { uint32_t frame; uint8_t sel, motor, stp, chng, cyl, present; } snap_t;

static snap_t prev;
static unsigned ev_sel, ev_step, ev_motor_on, ev_motor_off, ev_chng_clr, ev_chng_set;
static int trace_on;
static uint32_t t0_frame;

static snap_t take(void)
{
    snap_t s;
    s.frame = m.timing.frame;
    s.sel = (m.drive.prev_pins & AM_DRIVE_PIN_SEL0) == 0u;     /* 1 = DF0 selected */
    s.stp = (m.drive.prev_pins & AM_DRIVE_PIN_STEP) == 0u;
    s.motor = m.drive.motor;
    s.chng = m.drive.chng;
    s.cyl = m.drive.cyl;
    s.present = m.drive.medium != NULL;
    return s;
}

static void log_ev(const char *what, const snap_t *s)
{
    if (trace_on) {
        printf("    +%5u fields  %-26s (cyl %u, motor %u, chng %u, medium %u)\n",
               (unsigned)(s->frame - t0_frame), what, s->cyl, s->motor, s->chng, s->present);
    }
}

static void watch(void)
{
    snap_t s = take();
    if (s.sel && !prev.sel)       { ev_sel++;        log_ev("DF0 selected (SEL0 falls)", &s); }
    if (s.stp && !prev.stp && s.sel) { ev_step++;    log_ev("STEP pulse (selected)", &s); }
    if (s.motor && !prev.motor)   { ev_motor_on++;   log_ev("motor ON", &s); }
    if (!s.motor && prev.motor)   { ev_motor_off++;  log_ev("motor OFF", &s); }
    if (!s.chng && prev.chng)     { ev_chng_clr++;   log_ev("CHNG latch CLEARED", &s); }
    if (s.chng && !prev.chng)     { ev_chng_set++;   log_ev("CHNG latch SET", &s); }
    prev = s;
}

/* run to the next field boundary (the machine's own frame counter), watching */
static void run_fields(uint32_t n)
{
    uint32_t target = m.timing.frame + n;
    while (m.timing.frame < target) {
        if (am_machine_step(&m) != AM_OK) { puts("step failed"); exit(4); }
        watch();
    }
}

static void to_boundary(void)
{
    uint32_t f = m.timing.frame;
    while (m.timing.frame == f) {
        if (am_machine_step(&m) != AM_OK) { puts("step failed"); exit(4); }
        watch();
    }
}

static int boot(const char *romp, const char *adfp)
{
    FILE *f = fopen(romp, "rb"); size_t got;
    if (!f) { perror("rom"); return 0; }
    got = fread(rom, 1, sizeof rom, f); fclose(f);
    if (got != sizeof rom) { puts("rom size"); return 0; }
    f = fopen(adfp, "rb"); if (!f) { perror("adf"); return 0; }
    got = fread(med.bytes, 1, sizeof med.bytes, f); fclose(f);
    if (got != sizeof med.bytes) { puts("adf size"); return 0; }
    med.generation = 0u;
    memset(&m, 0, sizeof m);
    if (am_machine_init(&m) != AM_OK) return 0;
    if (am_memory_load_rom(&m.memory, rom, (uint32_t)sizeof rom) != AM_OK) return 0;
    if (am_machine_reset(&m) != AM_OK) return 0;
    if (am_machine_disk_insert(&m, &med) != AM_OK) return 0;
    prev = take();
    return 1;
}

static am_machine_t saved_m;
static am_disk_medium_t saved_med;
static uint32_t sel_frames[4096];
static unsigned n_sel_frames;

/* a variant of watch() that also remembers the field of every DF0 select */
static void watch_rec(void)
{
    snap_t s = take();
    if (s.sel && !prev.sel && n_sel_frames < 4096u) { sel_frames[n_sel_frames++] = s.frame; }
    prev = s;
}

static void run_fields_rec(uint32_t n)
{
    uint32_t target = m.timing.frame + n;
    while (m.timing.frame < target) {
        if (am_machine_step(&m) != AM_OK) { puts("step failed"); exit(4); }
        watch_rec();
    }
}

/* first field (relative to t0) at which each thing happened after t0, or -1 */
typedef struct { int first_sel, first_step, chng_clr, first_motor, steps, selects; } react_t;
static react_t R;
static uint32_t Rt0;

static void watch_react(void)
{
    snap_t s = take();
    int rel = (int)(s.frame - Rt0);
    if (s.sel && !prev.sel) { R.selects++; if (R.first_sel < 0) R.first_sel = rel; }
    if (s.stp && !prev.stp && s.sel) { R.steps++; if (R.first_step < 0) R.first_step = rel; }
    if (!s.chng && prev.chng && R.chng_clr < 0) R.chng_clr = rel;
    if (s.motor && !prev.motor && R.first_motor < 0) R.first_motor = rel;
    prev = s;
}

static void run_react(uint32_t n)
{
    uint32_t target = m.timing.frame + n;
    while (m.timing.frame < target) {
        if (am_machine_step(&m) != AM_OK) { puts("step failed"); exit(4); }
        watch_react();
    }
}

int main(int argc, char **argv)
{
    uint32_t idle = 1500u;
    uint32_t boot_frames = 6000u;
    char *list, *tok;
    unsigned i;
    uint32_t mn = 0xFFFFFFFFu, mx = 0u;

    if (argc < 4) { fprintf(stderr, "usage: %s rom adf T1,T2,...\n", argv[0]); return 2; }
    printf("X2: the ROM's trackdisk in Amiga time (50 Hz fields) on the model. Counts and fields only.\n");
    if (!boot(argv[1], argv[2])) { puts("boot failed"); return 3; }
    run_fields(boot_frames);
    printf("booted %u fields: pc=$%08X motor %u cyl %u\n", (unsigned)m.timing.frame, m.cpu.pc, m.drive.motor, m.drive.cyl);

    /* the idle poll: the field of every DF0 select over `idle` fields, motor off */
    n_sel_frames = 0u;
    run_fields_rec(idle);
    printf("idle %u fields (%.0f s), diskette in, motor off: DF0 selected %u times\n", idle, idle / 50.0, n_sel_frames);
    for (i = 1u; i < n_sel_frames; i++) {
        uint32_t d = sel_frames[i] - sel_frames[i - 1u];
        if (d < mn) mn = d;
        if (d > mx) mx = d;
    }
    printf("  interval between consecutive selects: min %u, max %u fields (%.2f s .. %.2f s)\n", mn, mx, mn / 50.0, mx / 50.0);
    printf("  first 8 intervals (fields):");
    for (i = 1u; i < n_sel_frames && i < 9u; i++) printf(" %u", sel_frames[i] - sel_frames[i - 1u]);
    printf("\n");

    memcpy(&saved_m, &m, sizeof m);
    memcpy(&saved_med, &med, sizeof med);

    list = strdup(argv[3]);
    for (tok = strtok(list, ","); tok != NULL; tok = strtok(NULL, ",")) {
        uint32_t T = (uint32_t)atoi(tok);
        uint32_t f0;
        int sel_empty, step_empty;

        memcpy(&m, &saved_m, sizeof m);
        memcpy(&med, &saved_med, sizeof med);
        prev = take();
        to_boundary();
        (void)am_machine_disk_eject(&m);
        prev = take();
        f0 = m.timing.frame;

        /* while empty */
        R.first_sel = R.first_step = R.chng_clr = R.first_motor = -1; R.steps = R.selects = 0; Rt0 = f0;
        if (T > 0u) { run_react(T); }
        sel_empty = R.selects; step_empty = R.steps;
        printf("\nT = %3u fields (%.2f s) empty: during it the guest selected DF0 %d times (first at +%d), stepped %d times\n",
               T, T / 50.0, sel_empty, R.first_sel, step_empty);

        (void)am_machine_disk_insert(&m, &med);
        prev = take();
        R.first_sel = R.first_step = R.chng_clr = R.first_motor = -1; R.steps = R.selects = 0; Rt0 = m.timing.frame;
        run_react(1500u);
        printf("   after the insert: first DF0 select +%d, first step +%d, CHNG cleared +%d, motor on +%d fields; %d selects, %d steps in 1500 fields\n",
               R.first_sel, R.first_step, R.chng_clr, R.first_motor, R.selects, R.steps);
    }
    return 0;
}
