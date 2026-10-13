/*
 * test_bf_routine.c - R0542 (ADR-0081 D8.6, RATIFIED by Francesco 2026-10-12, "R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c.";
 * specs/denise_core1_board.md 4.3): THE [BF] ROUTINE IS ONE CODE ON THE HOST AND THE BOARD. The board's own bh_frame_row / bh_frame_end /
 * bh_frame_emit (src/hal/rpi4/board_hash.c, compiled here with AM_CORES_FRAME_HASH as in the H and W images) and the REAL exporter's
 * on_line / on_frame (tools/refexport/refexport.c, included here with RX_NEW_MACHINE as refexport_new builds it, so its static sink is
 * the exporter's own text) are fed the same synthetic rows - R0522's recipe of rows in fields, here with units 1..456 and the full
 * 904/908/912, a row at vpos 0, rows whose flags bit 0 is set (the RESET stamp: vpos taken as 0) and clear - and each [BF] line must carry
 * the exporter's frame_hash and frame_lines for its field, its ordinal from 0, and a check that is FNV-1a 64 of its text before the last
 * space (the rule tools/board_compare.sh step 6 applies).
 * MUTANTS (each must FAIL the run; tests/host/mutate_bf.sh runs them): --mutant=wrong-colour (one colour word of one row differs in the
 * board's input), --mutant=check-off-by-one (the emitted line's check is off by one byte: the step-6 rule must call it damaged); the third,
 * the vpos rule dropped from bh_frame_row, edits board_hash.c in a scratch copy.
 */
#define RX_NEW_MACHINE 1
#include "refexport.c"
#include "board_hash.h"
#include "uart0.h"

#ifndef AM_CORES_FRAME_HASH
#error "test_bf_routine compiles the board's [BF] routine: it needs AM_CORES_FRAME_HASH, as the H image"
#endif

static unsigned g_pass, g_fail;
#define CHECK(c, ...) do { if (c) { g_pass++; printf("  [PASS] "); } else { g_fail++; printf("  [FAIL] "); } printf(__VA_ARGS__); printf("\n"); } while (0)

/* the uart0 seam board_hash.c calls: a wire that keeps every byte */
static char g_wire[1 << 20]; static size_t g_wn;
uint32_t uart0_tx_room(void) { return 1u << 16; }
uint32_t uart0_tx_drain(void) { return 0u; }
void uart0_tx_flush(void) { }
void uart0_putc(char c) { if (g_wn + 1u < sizeof g_wire) g_wire[g_wn++] = c; }

static uint64_t fnv(const char *p, size_t n) { uint64_t h = 0xcbf29ce484222325ull; while (n--) { h ^= (unsigned char)*p++; h *= 0x100000001b3ull; } return h; }

int main(int argc, char **argv)
{
    static uint16_t col[912];
    static rx_state_t S;   /* the exporter's state: its on_line folds into S.frame_hash / S.frame_lines */
    const char *mut = argc > 1 && !strncmp(argv[1], "--mutant=", 9) ? argv[1] + 9 : "";
    unsigned field, r, nfields = 8, ok_all = 1, rows_total = 0, reset_rows = 0, vpos0 = 0;
    uint32_t seed = 0x12345678u;
    printf("=== R0542 test_bf_routine: the board's [BF] routine against the exporter's on_line (ADR-0081 D8.6)%s%s ===\n", *mut ? "; MUTANT " : "", mut);
    S.frame_hash = RX_FNV_INIT; S.frame_lines = 0;
    for (field = 0; field < nfields; field++) {
        unsigned nrows = 40u + field * 9u;
        for (r = 0; r < nrows; r++) {
            am_display_line_t l; unsigned i, units;
            units = (r == nrows - 1u) ? (904u + 4u * (field % 3u)) : 1u + ((r * 61u + field * 17u) % 456u);
            for (i = 0; i < units; i++) { seed = seed * 1664525u + 1013904223u; col[i] = (uint16_t)((seed >> 12) & 0xFFFu); }
            memset(&l, 0, sizeof l);
            l.colour = col; l.units = (uint16_t)units; l.vpos = (uint16_t)(r == 0u ? 0u : 20u + r); l.flags = (uint8_t)((r % 11u) == 5u ? 1u : 0u);
            l.frame = field; l.serial = (uint64_t)field * 1000u + r;
            if (l.flags & 1u) reset_rows++;
            if (l.vpos == 0u) vpos0++;
            on_line(&S, &l);                                                     /* the exporter */
            if (!strcmp(mut, "wrong-colour") && field == 3u && r == 7u) col[2] ^= 0x010u;
            bh_frame_row(l.vpos, l.units, l.flags, l.colour);                    /* the board */
            rows_total++;
        }
        on_frame(&S);
        bh_frame_end();
        if (!bh_frame_pending()) { CHECK(0, "field %u: bh_frame_end set no flag", field); ok_all = 0; }
        g_wn = 0;
        bh_frame_emit();
        bh_flush();
        g_wire[g_wn] = 0;
        {
            unsigned long n = 0, lines = 0; char hs[32] = "", cs[32] = ""; char *nl = strchr(g_wire, '\r'); size_t pre;
            if (nl) *nl = 0;
            if (!strcmp(mut, "check-off-by-one")) { size_t L = strlen(g_wire); if (L) g_wire[L - 1] = (char)(g_wire[L - 1] == '0' ? '1' : '0'); }
            pre = (size_t)(strrchr(g_wire, ' ') - g_wire);
            if (sscanf(g_wire, "[BF] %lu %31s %lu %31s", &n, hs, &lines, cs) != 4) { CHECK(0, "field %u: not a [BF] line: %s", field, g_wire); ok_all = 0; continue; }
            {
                char want[17]; snprintf(want, sizeof want, "%016llx", (unsigned long long)S.frame_hash);
                char wc[17]; snprintf(wc, sizeof wc, "%016llx", (unsigned long long)fnv(g_wire, pre));
                int good = n == field && !strcmp(hs, want) && lines == S.frame_lines && strlen(hs) == 16u && !strcmp(cs, wc);
                if (!good) ok_all = 0;
                CHECK(good, "field %u: [BF] %lu %s %lu - exporter %s %u, check %s (the text's %s)", field, n, hs, lines, want, (unsigned)S.frame_lines, cs, wc);
            }
            if (bh_frame_pending()) { CHECK(0, "field %u: the flag was not cleared by bh_frame_emit", field); ok_all = 0; }
        }
        S.frame_hash = RX_FNV_INIT; S.frame_lines = 0;                          /* refexport.c's loop, after its F line */
    }
    CHECK(ok_all && reset_rows > 0u && vpos0 == nfields, "the routine equals the exporter over %u fields, %u rows (%u with the RESET stamp, %u at vpos 0)", nfields, rows_total, reset_rows, vpos0);
    printf("test_bf_routine: %u checks, %u failures\n", g_pass + g_fail, g_fail);
    return g_fail ? 1 : 0;
}
