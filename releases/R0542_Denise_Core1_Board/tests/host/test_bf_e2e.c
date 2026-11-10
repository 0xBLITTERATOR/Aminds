/*
 * test_bf_e2e.c - R0542 (ADR-0081 D8.8, RATIFIED by Francesco 2026-10-12, "R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c."; specs/
 * denise_core1_board.md 4.3, Gate 2's C8): THE HOST END-TO-END TEST OF [BF]'s GRAIN AND ORDINALS. It passes before run sheet (b) is written.
 *
 * It drives the real machine as the H image's Kickstart stage does (src/hal/rpi4/guest.c guest_run_kickstart, with main.c's on_start, field
 * and drain): the ROM loaded, the line attached, the reset, the banner, the display and audio sinks attached, the presentation log started,
 * NO window declared (ADR-0081 D8.3), on the cores schedule the cores started (here the host worker of tools/refexport/rx_cores.c, the
 * one the exporter's cores mode and R0541's proofs use) - then the power-on insert and its [BM], the models bound; then the step loop:
 * am_machine_step, the [BF] flag tested after EVERY step, the boundary (the key and [BK], the port's boundary, the models' hash, the
 * barriers and their [BH] lines, the rebase), the drain every 32 steps. The [BF] routine is NOT a copy: this file compiles the board's own
 * src/hal/rpi4/board_hash.c (with AM_CORES_FRAME_HASH, as the H image does) and its display sink is a stand-in for fb_on_line's tap - the
 * same row pointer handed to bh_frame_row as the tap's first statement, and on_frame -> bh_frame_end. The capture (the bytes "on the wire",
 * banner included) then goes through the REAL tools/board_compare.sh, whose step 6 compares each [BF] n with the exporter's F line n (hash
 * and lines); the verdict must be PASS over the fields with a "BF: k lines equal" line. Runs: State of the Art and Capricorn One, the first
 * 400 fields at least - here 3,100 (ROM and diskettes read in place, never copied), each on the serial schedule and on the cores host schedule. State of
 * the Art's first 400 fields hold 64 F lines whose frame_lines is not 312 or 313 (the golden manifest); the test counts them in the
 * compared [BF] lines and requires at least one. A third run, R, uses a synthetic ROM (R0528's synth_rom.h helpers, R0522's recipe: the
 * cold-start prologue, a delay, a RESET instruction in the middle of a field, then a parked loop; written to the scratch directory and
 * read from there by board_compare.sh) so that a row carries the RESET stamp (flags bit 0) at a vpos other than 0 - the case the [BF]
 * routine's vpos rule exists for, which no hands-off boot of the two titles reaches; the run requires the stand-in tap to have seen such a
 * row (counted), on both schedules, 30 fields. The default length is 3,100 fields, sitting (b)'s own stop (SPEC 7): the host runs a
 * field in under a millisecond, so the test covers every field a sitting compares (--fields N for a shorter development run).
 *
 * MUTANTS (a run that must FAIL; R0542's tests/host/mutate_bf.sh runs them, and the two that edit board_hash.c - the ordinal off by one,
 * the vpos rule dropped - on a scratch copy of the routine):
 *   [R0555 / ADR-0085 D3 (RATIFIED 2026-11-09): flag-per-line is no longer equivalent - without the wrap wait on_frame can arrive in a step
 *    that closes no line; mutate_bf.sh counts it among the kills. The text below is kept.]
 *   --mutant=flag-per-line   the flag tested only at a line boundary instead of after every step - EQUIVALENT, declared: with the
 *                            presentation log a field's on_frame is delivered right after its last row, in the step that closes that row's
 *                            line (on the cores schedule the wrapping step waits for its records first, ADR-0080 D7.4), so the per-line
 *                            test sees the flag at the same step; kept to show it (mutate_bf.sh reports it apart)
 *   --mutant=flag-at-drain   the flag tested only at the drain, every 32 steps (a coarser grain: the next field's rows reach the wrong [BF])
 *   --mutant=sinks-before-reset  the sinks attached before am_machine_reset - EQUIVALENT, declared: the reset of a machine that has never
 *                            stepped delivers no row and no on_frame (its reset-only record carries no row), so the attach order around it
 *                            changes nothing the sinks receive; kept to show it
 *   --mutant=tap-after-window    the tap placed after fb_on_line's window returns (a row outside the PAL window is not folded)
 *   --mutant=window-declared     the stage declares the PAL window in the H image (R-BF-WINDOW's own failure mode, ADR-0081 D8.3)
 * Usage: test_bf_e2e [--fields N] [--title sota|capricorn|reset|all] [--schedule serial|cores|both] [--mutant=NAME]
 * Each run is a child process (board_hash.c keeps its state in statics, as the board does). Scratch files under a mkdtemp directory in
 * TMPDIR (default /tmp), removed at the end. No ROM, ADF or capture byte is printed.
 */
#define _GNU_SOURCE
#define HX_WITH_RX 1
#include "cores_harness.h"
#include "aminds/am_cores.h"
#include "aminds/am_memory.h"
#include "aminds/am_kbd_model.h"
#include "aminds/am_pointing_model.h"
#include "aminds/am_input_port.h"
#include "aminds/am_input_record.h"
#include "aminds/am_chipset.h"
#include "board_hash.h"
#include "uart0.h"
#include "am_build_identity.h"
#include <unistd.h>
#include <sys/wait.h>

#ifndef AM_CORES_FRAME_HASH
#error "test_bf_e2e compiles the board's [BF] routine: it needs AM_CORES_FRAME_HASH, as the H image"
#endif

#define FIELD_US 19967u   /* main.c's AM_KS_FIELD_US (= refexport.c's RX_FIELD_US) */
#define DRAIN_EVERY 32u   /* guest.c */

/* ==== the uart0 seam board_hash.c calls (R0522's test_board_method.c: a ring emptied one byte per drain call, a wire) ==== */
#define RING 4096u
static char     g_ring[RING];
static uint32_t g_rh, g_rt;
static char    *g_wire; static size_t g_wire_n, g_wire_cap;
static void wire_put(char c)
{
    if (g_wire_n + 1u >= g_wire_cap) { g_wire_cap = g_wire_cap ? g_wire_cap * 2u : (1u << 22); g_wire = realloc(g_wire, g_wire_cap); if (!g_wire) exit(70); }
    g_wire[g_wire_n++] = c;
}
static void wire_take(uint32_t n) { while (n-- && g_rt != g_rh) wire_put(g_ring[g_rt++ % RING]); }
uint32_t uart0_tx_room(void)  { return RING - (g_rh - g_rt); }
uint32_t uart0_tx_drain(void) { wire_take(64u); return g_rh - g_rt; }
void     uart0_tx_flush(void) { wire_take(0xFFFFFFFFu); }
void     uart0_putc(char c)
{
    if (g_rh - g_rt >= RING) wire_take(1u);   /* the synchronous stall: lossless */
    g_ring[g_rh++ % RING] = c;
}
static void direct_puts(const char *s) { for (; *s; s++) { if (*s == '\n') uart0_putc('\r'); uart0_putc(*s); } }
static void wait_hook(void *ctx) { (void)ctx; }
static void reprime(void) { }
static uint64_t now_us(void *ctx) { (void)ctx; return 0u; }

/* ==== the run ==== */
enum { MU_NONE = 0, MU_FLAG_PER_LINE, MU_FLAG_AT_DRAIN, MU_SINKS_BEFORE_RESET, MU_TAP_AFTER_WINDOW, MU_WINDOW_DECLARED };
static int g_mutant = MU_NONE;
static am_machine_t        M;
static am_present_log_t    LOG;
static am_disk_medium_t    MED;
static am_kbd_model_t      KBD;
static am_pointing_model_t PTR;
static am_input_port_t     PORT;
static am_line_t           LINE;
static am_display_sink_t   DS;
static am_audio_sink_t     AS;

static void on_barrier(void *ctx, uint32_t frame, uint16_t vpos, uint64_t li, uint64_t hash) { (void)ctx; (void)vpos; bh_barrier(frame, li, hash); }
/* the stand-in for fb_on_line's tap: its first statement hands the row to bh_frame_row; fb_on_frame calls bh_frame_end */
static unsigned long g_reset_rows;   /* rows with the RESET stamp at a vpos other than 0, seen by the tap */
static void tap_on_line(void *ctx, const am_display_line_t *line)
{
    (void)ctx;
    if ((line->flags & 1u) != 0u && line->vpos != 0u) g_reset_rows++;
    if (g_mutant == MU_TAP_AFTER_WINDOW) {   /* the tap after fb_on_line's two window returns */
        if (line->vpos < AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE) return;
        if ((uint32_t)(line->vpos - AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE) >= AM_CHIPSET_PAL_STD_WINDOW_LINES) return;
    }
    if (line != NULL) bh_frame_row(line->vpos, line->units, line->flags, line->colour);
}
static void tap_on_frame(void *ctx) { (void)ctx; bh_frame_end(); }
static void null_sample(void *ctx, int16_t a, int16_t b) { (void)ctx; (void)a; (void)b; }

static int sha16(const char *path, char out[17])
{
    char cmd[2048]; FILE *p; int ok;
    snprintf(cmd, sizeof cmd, "sha256sum '%s'", path);
    p = popen(cmd, "r"); if (!p) return 0;
    ok = fscanf(p, "%16s", out) == 1; pclose(p);
    return ok;
}
static int write_file(const char *path, const void *p, size_t n)
{
    FILE *f = fopen(path, "wb");
    if (!f) return 0;
    if (fwrite(p, 1, n, f) != n) { fclose(f); return 0; }
    return fclose(f) == 0;
}

static char g_romr[700];   /* run R's synthetic ROM, in the scratch directory */
static int write_rom_r(void)
{
    asm_t a;
    rom_init(&a, hx_rom); rom_delay(&a, 14000u);
    w16(&a, 0x4E70);   /* reset: the RESET instruction, in the middle of a field */
    rom_park(&a);
    hx_rom_len = 262144u;
    return write_file(g_romr, hx_rom, 262144u);
}
static const char *rom_of(int title) { return title == 2 ? g_romr : HX_ROM_PATH; }
static const char *adf_of(int title) { return hx_title_adf(title == 2 ? 0 : title); }
static const char *name_of(int title) { return title == 2 ? "run_r_reset" : hx_title_name(title); }

/* the board's loop for `fields` fields; returns 0 on success, else a code */
static int harness(int title, int cores, uint64_t fields, const char *cap_path)
{
    char line[512], sha[17] = "", bm[AM_INREC_LINE_MAX];
    const char *adf = adf_of(title);
    am_line_watch_t watch; uint64_t steps = 0, mark_cck;
    rx_cores_cfg_t cfg;

    if (title == 2) { if (!write_rom_r()) return 9; }
    else if (!hx_load_rom()) return 10;
    if (!sha16(rom_of(title), sha)) return 11;
    memset(&M, 0, sizeof M);
    if (am_machine_init(&M) != AM_OK) return 12;
    if (am_memory_load_rom(&M.memory, hx_rom, hx_rom_len) != AM_OK) return 13;
    memset(&LINE, 0, sizeof LINE); LINE.on_barrier = on_barrier;   /* guest.c: the attach between the load and the reset */
    if (am_line_attach(&M, &LINE) != AM_OK) return 14;
    DS.on_line = tap_on_line; DS.on_frame = tap_on_frame; DS.ctx = NULL;
    AS.on_sample = null_sample; AS.ctx = NULL;
    if (g_mutant == MU_SINKS_BEFORE_RESET) {
        if (am_machine_attach_display_sink(&M, &DS) != AM_OK || am_machine_attach_audio_sink(&M, &AS) != AM_OK) return 15;
    }
    if (am_machine_reset(&M) != AM_OK) return 16;
    snprintf(line, sizeof line, "\n=== Aminds IMAGE: r0542-bf-e2e [layout=default kickstart=yes music=on stages=off smp=on smp-cores=on disk=%s board-hash=on id=%s] ===\n",
             strrchr(adf, '/') + 1, AM_BUILD_ID);
    direct_puts(line);
    snprintf(line, sizeof line, "\n=== Aminds R0449 - Kickstart 1.3 cold start === ROM 262144 bytes, sha256 %s... (checked at configure time), reset PC=$%08X\n", sha, (unsigned)M.cpu.pc);
    direct_puts(line);
    if (g_mutant != MU_SINKS_BEFORE_RESET) {
        if (am_machine_attach_display_sink(&M, &DS) != AM_OK || am_machine_attach_audio_sink(&M, &AS) != AM_OK) return 17;
    }
    if (am_machine_present_start(&M, &LOG) != AM_OK) return 18;
    if (g_mutant == MU_WINDOW_DECLARED &&
        am_machine_present_window(&M, AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE, AM_CHIPSET_PAL_STD_WINDOW_LINES,
                                  AM_CHIPSET_PAL_STD_WINDOW_FIRST_PERIOD, AM_CHIPSET_PAL_STD_WINDOW_PERIODS) != AM_OK) return 19;
    if (cores) {   /* guest.c: the cores start after the window block, before on_start */
        hx_cfg(&cfg, RX_DELAY_NONE, 0u);
        if (!hx_cores_begin(&M, &cfg)) return 20;
    }
    /* ks_on_start: the power-on insert and its [BM], then the models */
    if (!hx_load_adf(title == 2 ? 0 : title, &MED)) return 21;
    if (am_machine_disk_insert(&M, &MED) != AM_OK) return 22;
    if (am_inrec_bm_format(bm, sizeof bm, am_machine_medium_id(&M), 0u) <= 0) return 23;
    direct_puts(bm); direct_puts("\n");
    am_kbd_model_init(&KBD); am_kbd_bind(&KBD, &M.chipset.cia_a);
    am_input_port_init(&PORT, &KBD, NULL);
    am_pointing_model_init(&PTR); am_pointing_bind(&PTR, &M.chipset, AM_PTR_PORT, AM_SW_PORT);
    PORT.ptr = &PTR;
    bh_set_hooks(wait_hook, NULL, reprime, now_us, FIELD_US);
    am_line_watch_init(&watch, &M);
    mark_cck = M.timing.cck;
    while (M.bus.fields_closed < fields) {
        unsigned b;
        if (am_machine_step(&M) != AM_OK) return 30;
        steps++;
        if (g_mutant != MU_FLAG_PER_LINE && g_mutant != MU_FLAG_AT_DRAIN && bh_frame_pending()) bh_frame_emit();   /* guest.c (ADR-0081 D8.2) */
        b = am_line_watch_step(&watch, &M);
        if (b & AM_LINE_WATCH_LINE) {
            int field = (b & AM_LINE_WATCH_FIELD) ? 1 : 0; am_status_t st;
            if (g_mutant == MU_FLAG_PER_LINE && bh_frame_pending()) bh_frame_emit();
            bh_boundary_key(watch.fields, M.timing.vpos);
            st = am_input_port_boundary(&PORT, &M, field, field ? FIELD_US : 0u);
            LINE.model_hash = am_pointing_model_hash(&PTR, am_kbd_model_hash(&KBD, AM_LINE_FNV_INIT));
            if (st != AM_OK) return 31;
            if (am_machine_line_barriers(&M, &LINE) != AM_OK) return 32;
            bh_barriers_done();
            am_line_watch_rebase(&watch, &M);
        }
        if (M.timing.cck < mark_cck) am_line_watch_rebase(&watch, &M);
        mark_cck = M.timing.cck;
        if ((steps % DRAIN_EVERY) == 0u) {
            if (g_mutant == MU_FLAG_AT_DRAIN && bh_frame_pending()) bh_frame_emit();
            bh_drain(); bh_wait(); (void)uart0_tx_drain();
        }
    }
    if (cores) {
        printf("    cores run: fqw %llu ww %llu wws %llu mw %llu, replays %llu\n", (unsigned long long)M.bus.fqw, (unsigned long long)M.bus.ww,
               (unsigned long long)M.bus.wait_spun[AM_CORES_W_WRAP], (unsigned long long)M.bus.mw, (unsigned long long)rx_cores_replays());
        if (!hx_cores_end(&M)) return 40;
    }
    bh_flush();
    if (!write_file(cap_path, g_wire, g_wire_n)) return 41;
    printf("    rows with the RESET stamp at a vpos other than 0, seen by the tap: %lu\n", g_reset_rows);
    if (title == 2 && g_reset_rows == 0u) return 42;   /* run R exists to exercise the vpos rule */
    return 0;
}

static int run_child(int title, int cores, uint64_t fields, const char *cap)
{
    pid_t pid; int st = 0;
    fflush(stdout);
    pid = fork();
    if (pid < 0) return -1;
    if (pid == 0) { int rc = harness(title, cores, fields, cap); fflush(stdout); _exit(rc); }
    if (waitpid(pid, &st, 0) < 0 || !WIFEXITED(st)) return -1;
    return WEXITSTATUS(st);
}

static char g_tmp[512];
static int tool(const char *cap, const char *rom, const char *adf, char *out, size_t outn)
{
    char cmd[4096]; FILE *p; size_t k = 0; int st;
    snprintf(cmd, sizeof cmd, "TMPDIR='%s' REFEXPORT_NEW='%s' ORACLE='%s' AMINDS_BOARD_COMPARE_ALLOW_DIRTY=1 bash '%s' '%s' '%s' '%s' 2>&1",
             g_tmp, R0542_REFEXPORT_NEW, R0542_ORACLE, R0542_TOOL, cap, rom, adf);
    p = popen(cmd, "r"); if (!p) return -1;
    while (k + 1 < outn && fgets(out + k, (int)(outn - k), p)) k += strlen(out + k);
    out[k] = 0;
    st = pclose(p);
    return WIFEXITED(st) ? WEXITSTATUS(st) : -1;
}

/* the [BF] lines of a capture whose frame_lines is not 312 or 313, among the first `k` */
static unsigned odd_fields(const char *cap, unsigned long k)
{
    FILE *f = fopen(cap, "rb"); char l[512]; unsigned n = 0; unsigned long i = 0;
    if (!f) return 0;
    while (fgets(l, sizeof l, f) && i < k) {
        unsigned long nn, lines; char h[32];
        if (sscanf(l, "[BF] %lu %31s %lu", &nn, h, &lines) == 3) { if (lines != 312u && lines != 313u) n++; i++; }
    }
    fclose(f);
    return n;
}

int main(int argc, char **argv)
{
    uint64_t fields = 3100u; int t0 = 0, t1 = 2, s0 = 0, s1 = 1, i, t, s;
    char out[16384], cap[700];
    for (i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--fields") && i + 1 < argc) fields = strtoull(argv[++i], NULL, 10);
        else if (!strcmp(argv[i], "--title") && i + 1 < argc) {
            i++;
            if (!strcmp(argv[i], "sota")) { t0 = t1 = 0; } else if (!strcmp(argv[i], "capricorn")) { t0 = t1 = 1; } else if (!strcmp(argv[i], "reset")) { t0 = t1 = 2; }
            else if (!strcmp(argv[i], "all")) { t0 = 0; t1 = 2; } else { printf("--title sota|capricorn|reset|all\n"); return 2; }
        }
        else if (!strcmp(argv[i], "--schedule") && i + 1 < argc) { i++; s0 = strcmp(argv[i], "cores") ? 0 : 1; s1 = strcmp(argv[i], "serial") ? 1 : 0; if (!strcmp(argv[i], "both")) { s0 = 0; s1 = 1; } }
        else if (!strncmp(argv[i], "--mutant=", 9)) {
            const char *m = argv[i] + 9;
            g_mutant = !strcmp(m, "flag-per-line") ? MU_FLAG_PER_LINE : !strcmp(m, "flag-at-drain") ? MU_FLAG_AT_DRAIN : !strcmp(m, "sinks-before-reset") ? MU_SINKS_BEFORE_RESET
                     : !strcmp(m, "tap-after-window") ? MU_TAP_AFTER_WINDOW : !strcmp(m, "window-declared") ? MU_WINDOW_DECLARED : -1;
            if (g_mutant < 0) { printf("unknown mutant %s\n", m); return 2; }
        } else { printf("usage: test_bf_e2e [--fields N] [--title sota|capricorn|reset|all] [--schedule serial|cores|both] [--mutant=NAME]\n"); return 2; }
    }
    snprintf(g_tmp, sizeof g_tmp, "%s/r0542_bf_e2e_XXXXXX", getenv("TMPDIR") ? getenv("TMPDIR") : "/tmp");
    if (!mkdtemp(g_tmp)) { printf("cannot make a scratch directory\n"); return 1; }
    snprintf(g_romr, sizeof g_romr, "%s/run_r_reset.rom", g_tmp);
    printf("=== R0542 test_bf_e2e: [BF]'s grain and ordinals end to end, through tools/board_compare.sh (ADR-0081 D8.8); build %s; %llu fields%s%s ===\n",
           AM_BUILD_ID, (unsigned long long)fields, g_mutant ? "; MUTANT " : "", g_mutant ? argv[argc - 1] + 9 : "");
    for (t = t0; t <= t1; t++) {
        for (s = s0; s <= s1; s++) {
            int st, rc; unsigned long n = 0, k = 0, u = 0; const char *p; unsigned odd;
            uint64_t f = t == 2 ? (fields < 30u ? fields : 30u) : fields;
            snprintf(cap, sizeof cap, "%s/%s_%s.cap", g_tmp, name_of(t), s ? "cores" : "serial");
            st = run_child(t, s, f, cap);
            HX_CHECK(st == 0, "%s, %s schedule: the H stage's loop ran %llu fields as the board does (harness status %d)%s", name_of(t), s ? "cores" : "serial", (unsigned long long)f, st,
                     t == 2 ? ", and the tap saw a row with the RESET stamp at a vpos other than 0" : "");
            if (st != 0) continue;
            rc = tool(cap, rom_of(t), adf_of(t), out, sizeof out);
            p = strstr(out, "PASS over "); if (p) n = strtoul(p + 10, NULL, 10);
            p = strstr(out, "BF: "); if (p) { k = strtoul(p + 4, NULL, 10); p = strstr(p, "equal, "); if (p) u = strtoul(p + 7, NULL, 10); }
            odd = odd_fields(cap, k);
            printf("%s", out);
            HX_CHECK(rc == 0 && n + 1u >= f && k + 1u >= f && p != NULL,
                     "%s, %s schedule: tools/board_compare.sh PASS over %lu fields, every [BF] the host script determines equal to the exporter's F line of its ordinal (BF: %lu lines equal, %lu not compared), exit %d",
                     name_of(t), s ? "cores" : "serial", n, k, u, rc);
            if (t == 0) HX_CHECK(odd > 0u, "%s, %s schedule: the compared [BF] lines include %u fields whose frame_lines is not 312 or 313 (the wrapping step closed lines of the next field)",
                                 name_of(t), s ? "cores" : "serial", odd);
            remove(cap);
        }
    }
    {   char cmd[700]; snprintf(cmd, sizeof cmd, "rm -rf '%s'", g_tmp); if (system(cmd) != 0) printf("  (could not remove %s)\n", g_tmp); }
    return hx_finish("test_bf_e2e");
}
