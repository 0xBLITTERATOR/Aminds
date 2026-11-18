/*
 * rom_crossing.c - R0529 T-ROM (ADR-0071 D12; specs/swap_interval.md Sec 6): KICKSTART 1.3 AS THE GUEST, BEFORE AND AFTER, BY HASHES.
 * A Gate 4 HOST INSTRUMENT, not ctest (minutes of host time): Gate 0's X2 and X3 re-run through the REAL driver text.
 *
 * WHAT RUNS. The real machine with the real Kickstart 1.3 ROM, stepped field by field; at every field-closing boundary the
 * board's own driver statements (ks_swap_boundary, the gesture, am_disk_io_publish, ks_persist), where ks_card_write, ks_card_load,
 * ks_persist, ks_disk_swap and ks_swap_boundary are the text EXTRACTED AT BUILD TIME from the tree's own main.c
 * (extract_swap_driver.sh), the real am_disk_io.c, am_disk_swap.c and am_disk_select.c, and a FAKE CARD in memory under the extracted
 * adapters (so nothing on the host is ever written). "Before" is R0525's frozen ks_disk_swap, pinned by hash in R0525's own
 * tests/host/ref/ (eject, write-back, load and insert at one boundary: zero Amiga time); "after" is the new swap.
 *
 * HANDLING: the ROM and the incoming diskette B ("Bubble Bobble.adf", a non-DOS game image) are read IN PLACE; the outgoing diskette A
 * is a SCRATCH COPY of Wb13_1.adf whose s/startup-sequence was rewritten by R0462's adf_startup_edit.py (run_rom_crossing.sh), so
 * that the guest writes four small files; nothing under /home/francesco/Amiga_* is written; hashes and sector POSITIONS only, no byte
 * of any ADF or of the ROM is printed.
 *
 *   rom_crossing <rom> <A_x3.adf> <A_idle.adf> <B.adf> <Wb13_1.adf> [before|after|idle|poll|all]
 *
 * before (X3's numbers must reproduce, the machine being deterministic; a different number is a finding): B changed / byte-identical
 *   to what the guest wrote to A, at k = 3, 5, 8, 14, 40 fields after the snapshot: 9/8, 6/6, 3/3, 2/0, 3/0.
 * after: 0/0 for every N from 26 upward - at N = 26 and N = 100 over twenty-five consecutive values of k (k = 3..27, all of them inside
 *   the guest's WRITE-BURST state: the snapshot is at field 711 and the first write is armed at field 712), and at N = 27, 40, 50, 75,
 *   120 at k = 3, 5, 8, 14, 40.
 * idle (C6, Gate 0 S4.4 (4)): from an idle snapshot (field 6,000, the delayed-write scratch image, the guest's motor off, DF0 polled
 *   every 25 fields) the swap at N = 26 at twenty-five consecutive phases (k = 0..24); each asserts (i) the guest selects DF0 at least
 *   once during the interval and (ii) B is untouched by the guest's later writes. The delay's effect on the poll is [inferred] and is
 *   ASSERTED: a control run without a swap measures the guest's DF0 selects over 1,500 fields from the snapshot (min = max = 25) and
 *   a period other than 25 stops the sweep.
 * poll: X2's idle-poll pin on the committed tree: Wb13_1.adf in place, 6,000 fields of boot, DF0 selected at an interval of exactly 25
 *   fields over 1,500 idle fields; AM_DISK_SWAP_POLL_FIELDS must equal the measured period.
 */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stddef.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/mman.h>
#include <time.h>
#include <stdarg.h>
#include "aminds/am_machine.h"
#include "aminds/am_memory.h"
#include "aminds/am_disk_medium.h"
#include "aminds/am_drive.h"
#include "aminds/am_disk_io.h"
#include "aminds/am_disk_swap.h"
#include "am_storage_rpi4.h"
#include "am_disk_select.h"

#ifndef DSW_UNIT_C
#define DSW_UNIT_C "hal/am_disk_swap.c"
#endif
#ifndef DIO_UNIT_C
#define DIO_UNIT_C "hal/am_disk_io.c"
#endif
#ifndef DSEL_UNIT_C
#define DSEL_UNIT_C "hal/rpi4/am_disk_select.c"
#endif
#ifndef SWAP_DRIVER_INC
#error "SWAP_DRIVER_INC must name the driver text extract_swap_driver.sh wrote"
#endif
#ifndef SWAP_BASE_INC
#error "SWAP_BASE_INC must name R0525's pinned ks_disk_swap text"
#endif

#define AM_KS_FIELD_US   19967u
#define AM_SD_OK         0
#define NSEC             1760u
#define SECT             512u
#define ROM_BYTES        262144u

/* ================================================================== what main.c supplies */
static struct { struct { int code; } last_error; } g_sd;
static int      g_d8_window_open;
static uint32_t g_d8_window_swaps;
static uint64_t g_now;
static uint32_t g_gov;
static unsigned g_lines_requested, g_lines_inserted;
static void uart0_puts(const char *s)
{
    if (strstr(s, "disk change requested") != NULL) { g_lines_requested++; }
    if (strstr(s, "[R0479] inserted:") != NULL) { g_lines_inserted++; }
}
static void put_dec(uint64_t v) { (void)v; }
static void gov_prime(void) { g_gov++; }
static void ks_sd_error(const char *w) { (void)w; }
static uint64_t ks_now_us(void *ctx) { (void)ctx; return g_now; }
static am_disk_select_t g_sel;
static am_disk_select_t *kbd_input_disk_select(void) { return &g_sel; }

/* ---- the fake card: two files, A (scratch) and B, in memory ---- */
static struct {
    uint8_t file[2][AM_DISK_MEDIUM_BYTES];
    uint8_t pristine[2][AM_DISK_MEDIUM_BYTES];
    int     cur;
} card;
static am_storage_blockdev_t g_ks_bd;
static am_storage_env_t g_ks_env;
static int t_write_sectors(const am_storage_blockdev_t *bd, const am_storage_medium_view_t *v, uint32_t first, uint32_t count)
{
    (void)bd;
    if (card.cur < 0) { return 5; }
    memcpy(&card.file[card.cur][(size_t)first * SECT], v->bytes + (size_t)first * SECT, (size_t)count * SECT);
    return AM_STORAGE_OK;
}
static int t_load(const am_storage_blockdev_t *bd, const am_storage_env_t *env, const char *name,
                  const am_storage_medium_view_t *v, uint64_t t)
{
    (void)bd; (void)env; (void)t;
    card.cur = name[0] - 'A';
    memcpy(v->bytes, card.file[card.cur], AM_DISK_MEDIUM_BYTES);
    return AM_STORAGE_OK;
}
#define am_storage_write_sectors t_write_sectors
#define am_storage_load          t_load

/* ================================================================== the units and the two swaps' text */
#include DSW_UNIT_C
#include DIO_UNIT_C
#include DSEL_UNIT_C
static am_disk_io_t g_disk_io;
static am_disk_medium_t g_disk_medium;
static am_disk_swap_t g_swap;
static am_machine_t g_machine;
#define ks_disk_swap new_ks_disk_swap
#include "am_disk_outcome.h"   /* R0564 (ADR-0086 D7.2; spec 10.3, C-7): ks_disk_swap returns an am_dm_outcome_t */
#include SWAP_DRIVER_INC
#undef ks_disk_swap
#define ks_disk_swap base_ks_disk_swap
#include SWAP_BASE_INC
#undef ks_disk_swap

static uint8_t g_rom[ROM_BYTES];
static const char *k_names[2] = { "A.ADF", "B.ADF" };

static int read_file(const char *path, uint8_t *dst, size_t n)
{
    FILE *f = fopen(path, "rb");
    size_t got;
    if (f == NULL) { perror(path); return 0; }
    got = fread(dst, 1u, n, f);
    (void)fclose(f);
    return got == n;
}

/* ================================================================== the machine, the boundary, the watch */
typedef struct { uint8_t sel; } pinsnap_t;
static uint8_t g_prev_sel;
static unsigned g_sel_count;                         /* DF0 selects (SEL0 falls) since cleared */
static uint32_t g_sel_frames[8192];
static unsigned g_n_sel_frames;
static int g_record_sel_frames;
static int g_busy_interval;                          /* the new side's interval is open */
static unsigned g_sel_in_interval;

static void watch(void)
{
    uint8_t s = (uint8_t)((g_machine.drive.prev_pins & AM_DRIVE_PIN_SEL0) == 0u);
    if (s && !g_prev_sel) {
        g_sel_count++;
        if (g_busy_interval) { g_sel_in_interval++; }
        if (g_record_sel_frames && g_n_sel_frames < 8192u) { g_sel_frames[g_n_sel_frames++] = g_machine.timing.frame; }
    }
    g_prev_sel = s;
}
static void step_to_next_field(void)
{
    uint32_t f = g_machine.timing.frame;
    while (g_machine.timing.frame == f) {
        if (am_machine_step(&g_machine) != AM_OK) { puts("  [FAIL] am_machine_step failed"); exit(4); }
        watch();
    }
}
static void gesture(void)
{
    am_kbd_event_t e;
    e.kind = AM_KBD_EV_BREAK; e.code = AM_DISK_SELECT_CTRL;   (void)am_disk_select_event(&g_sel, e);
    e.code = AM_DISK_SELECT_LALT;                              (void)am_disk_select_event(&g_sel, e);
    e.code = AM_DISK_SELECT_LAMIGA;                            (void)am_disk_select_event(&g_sel, e);
    e.kind = AM_KBD_EV_MAKE; e.code = AM_DISK_SELECT_CTRL;     (void)am_disk_select_event(&g_sel, e);
    e.code = AM_DISK_SELECT_LALT;                              (void)am_disk_select_event(&g_sel, e);
    e.code = AM_DISK_SELECT_LAMIGA;                            (void)am_disk_select_event(&g_sel, e);
}
/* ks_field's disk statements (the harness's transcription; the order is pinned in main.c by the check's R10 (f)) */
static void do_boundary(int new_side)
{
    const char *want = NULL;
    g_now += 1000u;
    if (new_side) { ks_swap_boundary(&g_machine); }
    if (am_disk_select_take(kbd_input_disk_select(), &want) != 0) {
        if (new_side) { new_ks_disk_swap(&g_machine, want); } else { base_ks_disk_swap(&g_machine, want); }
    }
    am_disk_io_publish(&g_disk_io, &g_machine);
    ks_persist();
    g_busy_interval = new_side && am_disk_swap_busy(&g_swap);
}
static void run_fields(int new_side, uint32_t n)
{
    uint32_t i;
    for (i = 0u; i < n; i++) { step_to_next_field(); do_boundary(new_side); }
}
static void run_to_frame(int new_side, uint32_t frame)
{
    while (g_machine.timing.frame < frame) { step_to_next_field(); do_boundary(new_side); }
}

static int boot(const uint8_t *a_bytes, const uint8_t *b_bytes)
{
    memcpy(card.file[0], a_bytes, AM_DISK_MEDIUM_BYTES); memcpy(card.pristine[0], a_bytes, AM_DISK_MEDIUM_BYTES);
    memcpy(card.file[1], b_bytes, AM_DISK_MEDIUM_BYTES); memcpy(card.pristine[1], b_bytes, AM_DISK_MEDIUM_BYTES);
    card.cur = -1;
    memset(&g_machine, 0, sizeof g_machine);
    if (am_machine_init(&g_machine) != AM_OK || am_memory_load_rom(&g_machine.memory, g_rom, ROM_BYTES) != AM_OK || am_machine_reset(&g_machine) != AM_OK) { return 0; }
    memset(&g_disk_medium, 0, sizeof g_disk_medium);
    memset(&g_disk_io, 0, sizeof g_disk_io);
    memset(&g_swap, 0, sizeof g_swap);
    memset(&g_sd, 0, sizeof g_sd);
    g_now = 0u; g_gov = 0u; g_d8_window_open = 1; g_d8_window_swaps = 0u; g_lines_requested = g_lines_inserted = 0u;
    am_disk_select_init(&g_sel);
    (void)am_disk_select_add(&g_sel, k_names[0]);
    (void)am_disk_select_add(&g_sel, k_names[1]);
    am_disk_io_init(&g_disk_io, &g_disk_medium, &g_ks_card, (uint64_t)AM_KS_FIELD_US);
    if (am_disk_swap_init(&g_swap, AM_DISK_SWAP_INTERVAL_FIELDS) != AM_DISK_SWAP_OK) { return 0; }
    if (am_disk_io_load(&g_disk_io, "A.ADF", 0u) != 0) { return 0; }
    if (am_disk_io_insert(&g_disk_io, &g_machine) != AM_OK) { return 0; }
    (void)am_disk_select_set_current(&g_sel, "A.ADF");
    g_prev_sel = (uint8_t)((g_machine.drive.prev_pins & AM_DRIVE_PIN_SEL0) == 0u);
    g_busy_interval = 0;
    return 1;
}

/* ---- the snapshot: everything a scenario restores ---- */
static struct {
    am_machine_t m; am_disk_medium_t med; am_disk_io_t io; am_disk_swap_t sw; am_disk_select_t sel;
    uint8_t file[2][AM_DISK_MEDIUM_BYTES];
    uint32_t gov; uint64_t now; uint8_t prev_sel; int cur;
} g_snap;
static void snapshot_take(void)
{
    memcpy(&g_snap.m, &g_machine, sizeof g_machine); memcpy(&g_snap.med, &g_disk_medium, sizeof g_disk_medium);
    memcpy(&g_snap.io, &g_disk_io, sizeof g_disk_io); memcpy(&g_snap.sw, &g_swap, sizeof g_swap); memcpy(&g_snap.sel, &g_sel, sizeof g_sel);
    memcpy(g_snap.file, card.file, sizeof card.file);
    g_snap.gov = g_gov; g_snap.now = g_now; g_snap.prev_sel = g_prev_sel; g_snap.cur = card.cur;
}
static void snapshot_restore(void)
{
    memcpy(&g_machine, &g_snap.m, sizeof g_machine); memcpy(&g_disk_medium, &g_snap.med, sizeof g_disk_medium);
    memcpy(&g_disk_io, &g_snap.io, sizeof g_disk_io); memcpy(&g_swap, &g_snap.sw, sizeof g_swap); memcpy(&g_sel, &g_snap.sel, sizeof g_sel);
    memcpy(card.file, g_snap.file, sizeof card.file);
    g_gov = g_snap.gov; g_now = g_snap.now; g_prev_sel = g_snap.prev_sel; card.cur = g_snap.cur;
    g_busy_interval = 0; g_sel_count = 0u; g_sel_in_interval = 0u; g_lines_requested = g_lines_inserted = 0u; g_record_sel_frames = 0;
}

static unsigned diff_sectors(const uint8_t *x, const uint8_t *y) { unsigned s, n = 0u; for (s = 0u; s < NSEC; s++) { if (memcmp(x + s * SECT, y + s * SECT, SECT) != 0) { n++; } } return n; }
static unsigned g_ctrl_a[AM_DISK_MEDIUM_BYTES / sizeof(unsigned)];   /* the control run's A file (the guest's writes) */
#define CTRL_A ((const uint8_t *)g_ctrl_a)

/* the result of one scenario, in shared memory */
typedef struct { int done; unsigned b_changed, b_eq_ctrl, a_changed, sel_in_interval, requested, inserted, selects_total; uint32_t gov; } res_t;

static uint32_t g_f_end;
static void run_scenario(int new_side, uint32_t k, uint32_t n, res_t *r, int do_swap)
{
    unsigned s, bc = 0u, eq = 0u;
    snapshot_restore();
    if (am_disk_swap_init(&g_swap, n) != AM_DISK_SWAP_OK) { puts("  [FAIL] the interval is below the floor"); exit(5); }
    run_fields(new_side, k);                                  /* k boundaries after the snapshot */
    if (do_swap) { gesture(); }
    step_to_next_field(); do_boundary(new_side);               /* the boundary at which the gesture is taken: frame = snapshot + k + 1 (as X3's to_boundary) */
    run_to_frame(new_side, g_f_end);                          /* X3 measured the medium right after the step that closed boundary f_end; the write-through at that boundary has run */
    for (s = 0u; s < NSEC; s++) {
        if (memcmp(&card.file[1][s * SECT], &card.pristine[1][s * SECT], SECT) != 0) {
            bc++;
            if (memcmp(&card.file[1][s * SECT], CTRL_A + s * SECT, SECT) == 0) { eq++; }   /* X3's rule: equal to A's sector at the same LBA in the control run */
        }
    }
    r->b_changed = bc; r->b_eq_ctrl = eq; r->a_changed = diff_sectors(card.file[0], card.pristine[0]);
    r->sel_in_interval = g_sel_in_interval; r->requested = g_lines_requested; r->inserted = g_lines_inserted; r->selects_total = g_sel_count; r->gov = g_gov;
    r->done = 1;
}

/* ---- a group of jobs, sharded across four forked children ---- */
typedef struct { int new_side; uint32_t k, n; } job_t;
#define MAXJOBS 128
static job_t g_jobs[MAXJOBS];
static unsigned g_njobs;
static res_t *g_res;
static void run_jobs(void)
{
    pid_t pid[4];
    int sh, st;
    (void)fflush(stdout);
    for (sh = 0; sh < 4; sh++) {
        pid[sh] = fork();
        if (pid[sh] == 0) {
            unsigned j;
            for (j = (unsigned)sh; j < g_njobs; j += 4u) { run_scenario(g_jobs[j].new_side, g_jobs[j].k, g_jobs[j].n, &g_res[j], 1); }
            _exit(0);
        }
    }
    for (sh = 0; sh < 4; sh++) { (void)waitpid(pid[sh], &st, 0); }
}

static int g_failed;
static void result(int ok, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    printf("  [%s] ", ok ? "PASS" : "FAIL");
    (void)vprintf(fmt, ap);
    printf("\n");
    va_end(ap);
    if (!ok) { g_failed++; }
}

/* the control: no swap, to f_end; records A's file as the guest wrote it */
static void control_run(void)
{
    res_t r;
    snapshot_restore();
    run_fields(1, 0u);
    run_to_frame(1, g_f_end);
    memcpy(g_ctrl_a, card.file[0], AM_DISK_MEDIUM_BYTES);
    (void)r;
}

static uint32_t snapshot_at_x3(const uint8_t *a, const uint8_t *b, uint32_t *first_write)
{
    uint32_t last = 0u, f_w = 0u, f_snap;
    if (!boot(a, b)) { puts("  [FAIL] boot failed"); exit(3); }
    while (g_machine.timing.frame < 3200u && f_w == 0u) {
        if (am_machine_step(&g_machine) != AM_OK) { puts("  [FAIL] step failed"); exit(4); }
        watch();
        if (g_machine.chipset.dsk_active != 0u && (g_machine.chipset.dsk_len & 0x4000u) != 0u) { f_w = g_machine.timing.frame; }
        if (g_machine.timing.frame != last) { last = g_machine.timing.frame; do_boundary(1); }
    }
    *first_write = f_w;
    /* restart the machine and run it to the snapshot: the boundary 2 fields before the first write is armed (X3's rule) */
    if (!boot(a, b)) { puts("  [FAIL] boot failed"); exit(3); }
    f_snap = f_w - 2u;
    run_to_frame(1, f_snap);
    step_to_next_field(); do_boundary(1);
    return g_machine.timing.frame;
}

int main(int argc, char **argv)
{
    static uint8_t a_x3[AM_DISK_MEDIUM_BYTES], a_idle[AM_DISK_MEDIUM_BYTES], b_img[AM_DISK_MEDIUM_BYTES], wb[AM_DISK_MEDIUM_BYTES];
    const char *mode = (argc > 6) ? argv[6] : "all";
    int do_before, do_after, do_idle, do_poll;
    struct timespec t0, t1;
    unsigned j, k;
    if (argc < 6) { fprintf(stderr, "usage: rom_crossing <rom> <A_x3.adf> <A_idle.adf> <B.adf> <Wb13_1.adf> [before|after|idle|poll|all]\n"); return 2; }
    if (!read_file(argv[1], g_rom, ROM_BYTES) || !read_file(argv[2], a_x3, AM_DISK_MEDIUM_BYTES) || !read_file(argv[3], a_idle, AM_DISK_MEDIUM_BYTES)
            || !read_file(argv[4], b_img, AM_DISK_MEDIUM_BYTES) || !read_file(argv[5], wb, AM_DISK_MEDIUM_BYTES)) { return 2; }
    do_before = !strcmp(mode, "before") || !strcmp(mode, "all");
    do_after  = !strcmp(mode, "after")  || !strcmp(mode, "all");
    do_idle   = !strcmp(mode, "idle")   || !strcmp(mode, "all");
    do_poll   = !strcmp(mode, "poll")   || !strcmp(mode, "all");
    g_res = (res_t *)mmap(NULL, sizeof(res_t) * MAXJOBS, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (g_res == (res_t *)MAP_FAILED) { puts("  [FAIL] cannot map the result table"); return 2; }
    clock_gettime(CLOCK_MONOTONIC, &t0);
    printf("=== R0529 T-ROM: Kickstart 1.3 as the guest of a swap, before (R0525's frozen swap) and after (ADR-0071), by hashes and positions ===\n");

    if (do_poll) {   /* X2's pin */
        uint32_t mn = 0xFFFFFFFFu, mx = 0u;
        if (!boot(wb, b_img)) { puts("  [FAIL] boot failed"); return 3; }
        run_fields(1, 6000u);
        g_n_sel_frames = 0u; g_record_sel_frames = 1;
        run_fields(1, 1500u);
        g_record_sel_frames = 0;
        for (j = 1u; j < g_n_sel_frames; j++) { uint32_t d = g_sel_frames[j] - g_sel_frames[j - 1u]; if (d < mn) { mn = d; } if (d > mx) { mx = d; } }
        printf("  X2 pin: booted 6000 fields, then 1500 idle fields: DF0 selected %u times, interval min %u max %u fields\n", g_n_sel_frames, (unsigned)mn, (unsigned)mx);
        result(g_n_sel_frames > 2u && mn == mx && mx == 25u, "X2's idle poll of DF0 is exactly 25 fields on the committed tree (min = max = 25)");
        result(mx == (uint32_t)AM_DISK_SWAP_POLL_FIELDS, "AM_DISK_SWAP_POLL_FIELDS (%u) equals the measured period (%u): a change that moves the poll returns the floor to Gate 1", (unsigned)AM_DISK_SWAP_POLL_FIELDS, (unsigned)mx);
    }

    if (do_before || do_after) {
        uint32_t f_snap, f_w;
        f_snap = snapshot_at_x3(a_x3, b_img, &f_w);
        printf("  X3 setup: the guest arms its first write at field %u; snapshot at field %u (Gate 0: 712 and 711)\n", (unsigned)f_w, (unsigned)f_snap);
        result(f_w == 712u && f_snap == 711u, "the snapshot and the first write are Gate 0's (711 and 712): the machine is deterministic");
        g_f_end = 3200u;
        snapshot_take();
        control_run();
        printf("  control (no swap) to field %u: A differs from its pristine image in %u sector(s) (the guest's writes)\n", (unsigned)g_f_end, diff_sectors(CTRL_A, card.pristine[0]));
        if (do_before) {
            static const unsigned ks[5] = { 3u, 5u, 8u, 14u, 40u }, exp_c[5] = { 9u, 6u, 3u, 2u, 3u }, exp_e[5] = { 8u, 6u, 3u, 0u, 0u };
            g_njobs = 0u;
            for (j = 0u; j < 5u; j++) { g_jobs[g_njobs].new_side = 0; g_jobs[g_njobs].k = ks[j]; g_jobs[g_njobs].n = 26u; g_njobs++; }
            memset(g_res, 0, sizeof(res_t) * MAXJOBS);
            run_jobs();
            for (j = 0u; j < 5u; j++) {
                printf("  before k=%u: B changed %u, byte-identical to the guest's writes to A %u (Gate 0: %u / %u); requested lines %u, inserted lines %u\n",
                       ks[j], g_res[j].b_changed, g_res[j].b_eq_ctrl, exp_c[j], exp_e[j], g_res[j].requested, g_res[j].inserted);
                result(g_res[j].done && g_res[j].b_changed == exp_c[j] && g_res[j].b_eq_ctrl == exp_e[j], "BEFORE (R0525's frozen swap, zero Amiga time), k = %u: B changed / identical = %u / %u, Gate 0's numbers reproduce", ks[j], exp_c[j], exp_e[j]);
            }
        }
        if (do_after) {
            static const unsigned lk[5] = { 3u, 5u, 8u, 14u, 40u }, ln[5] = { 27u, 40u, 50u, 75u, 120u };
            unsigned bad = 0u, total, a_nonzero = 0u;
            g_njobs = 0u;
            for (k = 3u; k <= 27u; k++) { g_jobs[g_njobs].new_side = 1; g_jobs[g_njobs].k = k; g_jobs[g_njobs].n = 26u; g_njobs++; }
            for (k = 3u; k <= 27u; k++) { g_jobs[g_njobs].new_side = 1; g_jobs[g_njobs].k = k; g_jobs[g_njobs].n = 100u; g_njobs++; }
            for (j = 0u; j < 5u; j++) { g_jobs[g_njobs].new_side = 1; g_jobs[g_njobs].k = lk[j]; g_jobs[g_njobs].n = ln[j]; g_njobs++; }
            total = g_njobs;
            memset(g_res, 0, sizeof(res_t) * MAXJOBS);
            run_jobs();
            for (j = 0u; j < total; j++) {
                res_t *r = &g_res[j];
                int ok = r->done && r->b_changed == 0u && r->b_eq_ctrl == 0u && r->requested == 1u && r->inserted == 1u;
                if (!ok) { bad++; printf("    after: N=%u k=%u: B changed %u, identical %u, requested %u, inserted %u (done %d)\n", g_jobs[j].n, g_jobs[j].k, r->b_changed, r->b_eq_ctrl, r->requested, r->inserted, r->done); }
                if (r->a_changed != 0u) { a_nonzero++; }
            }
            printf("  after: %u scenarios, B changed in %u of them; the outgoing A holds the guest's committed sectors up to the eject in %u of them (information)\n", total, bad, a_nonzero);
            result(bad == 0u, "AFTER (ADR-0071): B changed / identical = 0 / 0 for every N from 26 upward - N = 26 and N = 100 over twenty-five consecutive k (3..27, inside the write-burst state), and N = 27, 40, 50, 75, 120 at k = 3, 5, 8, 14, 40 (%u scenarios)", total);
        }
    }

    if (do_idle) {
        uint32_t f_snap = 6000u, mn = 0xFFFFFFFFu, mx = 0u;
        unsigned bad = 0u, no_sel = 0u;
        if (!boot(a_idle, b_img)) { puts("  [FAIL] boot failed"); return 3; }
        run_to_frame(1, f_snap);
        step_to_next_field(); do_boundary(1);
        snapshot_take();
        g_f_end = 9800u;
        /* the control: the delayed image without a swap, DF0 selects over 1,500 fields from the snapshot */
        snapshot_restore();
        g_n_sel_frames = 0u; g_record_sel_frames = 1;
        run_fields(1, 1500u);
        g_record_sel_frames = 0;
        for (j = 1u; j < g_n_sel_frames; j++) { uint32_t d = g_sel_frames[j] - g_sel_frames[j - 1u]; if (d < mn) { mn = d; } if (d > mx) { mx = d; } }
        printf("  idle control (the delayed scratch image, no swap): from field %u, DF0 selected %u times in 1500 fields, interval min %u max %u\n", (unsigned)f_snap, g_n_sel_frames, (unsigned)mn, (unsigned)mx);
        result(g_n_sel_frames > 2u && mn == mx && mx == 25u, "the delay leaves trackdisk's poll as X2 measured it: DF0 selected every 25 fields (min = max = 25) over 1,500 fields from the snapshot");
        if (!(g_n_sel_frames > 2u && mn == mx && mx == 25u)) { puts("  the idle-phase sweep is stopped: the delayed image does not poll at 25 fields"); goto done; }
        control_run();
        printf("  idle control to field %u (no swap): A differs from its pristine image in %u sector(s)\n", (unsigned)g_f_end, diff_sectors(CTRL_A, card.pristine[0]));
        g_njobs = 0u;
        for (k = 0u; k <= 24u; k++) { g_jobs[g_njobs].new_side = 1; g_jobs[g_njobs].k = k; g_jobs[g_njobs].n = 26u; g_njobs++; }
        memset(g_res, 0, sizeof(res_t) * MAXJOBS);
        run_jobs();
        for (j = 0u; j < g_njobs; j++) {
            res_t *r = &g_res[j];
            if (r->sel_in_interval < 1u) { no_sel++; }
            if (!(r->done && r->b_changed == 0u && r->requested == 1u && r->inserted == 1u)) { bad++; printf("    idle phase k=%u: B changed %u, requested %u, inserted %u\n", g_jobs[j].k, r->b_changed, r->requested, r->inserted); }
            printf("    idle phase k=%u: DF0 selected %u time(s) during the 26-field interval; B changed %u; A's own later writes: A differs from its pristine image in %u sector(s) (control %u)\n",
                   g_jobs[j].k, r->sel_in_interval, r->b_changed, r->a_changed, diff_sectors(CTRL_A, card.pristine[0]));
        }
        result(no_sel == 0u, "IDLE-PHASE SWEEP (i): the guest selects DF0 at least once during the 26-field interval at every one of the 25 phases (k = 0..24)");
        result(bad == 0u, "IDLE-PHASE SWEEP (ii): B is untouched at every phase - a crossing of 0 for the guest's later writes (the first write is armed after the last phase's insert)");
    }
done:
    clock_gettime(CLOCK_MONOTONIC, &t1);
    printf("%s: %d failure(s); %.0f s\n", g_failed == 0 ? "[PASS] R0529 T-ROM" : "[FAIL] R0529 T-ROM", g_failed, (double)(t1.tv_sec - t0.tv_sec) + (double)(t1.tv_nsec - t0.tv_nsec) / 1e9);
    return g_failed == 0 ? 0 : 1;
}
