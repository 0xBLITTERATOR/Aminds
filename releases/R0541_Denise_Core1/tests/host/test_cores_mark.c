/*
 * test_cores_mark.c - R0541 T-MARK, the equivalence on which D7.3 rests (specs/denise_core1_host.md 3.4; ADR-0080 D7.1-D7.3, N3, RATIFIED
 * by Francesco 2026-10-11, "A-Q2: (a); A-Q1: sì a tutti i gruppi."; mutant 16). Linked with aminds_machine_cores (the serial schedule:
 * the cores are never started) and with -Wl,--wrap=am_denise_ring_mark: am_denise_ring_mark is called from exactly one place, the log's
 * append (bus_pres_push_row), so the wrap runs AT THE APPEND, on core 0, and compares the row's mark with the expression the old code
 * evaluated there - eof bit 0 == (timing.vpos == 0 && timing.hpos == 0), and bits 1-2 == timing.lace / timing.lof when bit 0 is set
 * (0 otherwise) - for EVERY row appended to the log.
 * Inputs: the first 1,500 fields of State of the Art, Capricorn One and Workbench 1.3 (the ROM and the diskettes read in place from
 * /home/francesco/Amiga_ROM and /home/francesco/Amiga_Floppy, never copied; a missing file FAILS the test - ADR-0079's rule, a missing
 * input is not a skip) and R0522's run B.
 */
#include "cores_harness.h"

static am_machine_t M;
static am_present_log_t LOG;
static unsigned char ROM[262144];
static am_disk_medium_t MED;
static hx_rec_t R;
static uint64_t g_n, g_bad, g_marked;

int __real_am_denise_ring_mark(const am_denise_t *den);
int __wrap_am_denise_ring_mark(const am_denise_t *den);
int __wrap_am_denise_ring_mark(const am_denise_t *den)
{
    int mk = __real_am_denise_ring_mark(den);
    int at00 = M.timing.vpos == 0u && M.timing.hpos == 0u;
    int want = at00 ? (1 | (M.timing.lace ? 2 : 0) | (M.timing.lof ? 4 : 0)) : 0;
    g_n++;
    if (mk & 1) g_marked++;
    if (mk != want) { if (g_bad < 5u) printf("    row %llu: mark %d, the timing at the append says %d (vpos %u hpos %u)\n", (unsigned long long)g_n, mk, want, (unsigned)M.timing.vpos, (unsigned)M.timing.hpos); g_bad++; }
    return mk;
}

static int run_title(int t, uint64_t fields)
{
    hx_rec_init(&R, 0);
    if (!hx_load_adf(t, &MED)) return 0;
    if (!hx_boot(&M, hx_rom, hx_rom_len, &MED) || !hx_attach(&M, &R, &LOG)) return 0;
    return hx_run_fields(&M, &R, fields, 0) != 0u && hx_detach(&M);
}

int main(void)
{
    int t;
    printf("=== R0541 T-MARK: the row's mark equals the timing's expression at every append (library: %s) ===\n", R0541_LIB_FLAGS);
    rom_run_b(ROM); hx_rec_init(&R, 0); g_n = g_bad = g_marked = 0;
    HX_CHECK(hx_boot(&M, ROM, sizeof ROM, NULL) && hx_attach(&M, &R, &LOG) && hx_run_fields(&M, &R, 12u, 0) != 0u && hx_detach(&M),
             "run B: 12 fields on the serial schedule");
    HX_CHECK(g_n == R.n_line && g_bad == 0u && g_marked == 12u, "run B: every one of the %llu rows appended carries the mark the timing gives at its append (%llu marked: one a field)",
             (unsigned long long)g_n, (unsigned long long)g_marked);
    if (!hx_load_rom()) { HX_CHECK(0, "the Kickstart ROM is required (a missing input fails, never skips)"); return hx_finish("T-MARK"); }
    for (t = 0; t < 3; t++) {
        g_n = g_bad = g_marked = 0;
        HX_CHECK(run_title(t, 1500u), "%s: the first 1,500 fields on the serial schedule (ROM and diskette read in place)", hx_title_name(t));
        HX_CHECK(g_n > 0u && g_n == R.n_line && g_bad == 0u && g_marked > 0u && g_marked == R.n_frame,
                 "%s: every one of the %llu rows appended carries the mark the timing gives at its append (%llu marked, as many as on_frame calls: a field whose last row has no units has no marker on either rule)",
                 hx_title_name(t), (unsigned long long)g_n, (unsigned long long)g_marked);
    }
    return hx_finish("T-MARK");
}
